// SID style synthesizer: three voices with envelopes, pulse width, wave tables and a filter, 50 frames per second.
// A tune is generated while it plays (a few hundred microseconds of CPU per second of music).
#include "sid.h"
#include "parts.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace Sid {
static const double ATT[16] = {2, 8, 16, 24, 38, 56, 68, 80, 100, 250, 500, 800, 1000, 3000, 5000, 8000};
static const double DEC[16] = {6, 24, 48, 72, 114, 168, 204, 240, 300, 750, 1500, 2400, 3000, 9000, 15000, 24000};
static const double FRAME_HZ = 50, TAU2 = 6.283185307179586;
static double mtof(double m) { return 440 * std::pow(2.0, (m - 69) / 12); }
enum { OFF, ATTACK, DECAY, SUSTAIN, RELEASE };

/* ---------- loading the exported note data (tools/export_tunes.js) ---------- */
static std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  for (char ch : s) { if (ch == sep) { out.push_back(cur); cur.clear(); } else cur += ch; }
  out.push_back(cur);
  return out;
}
static Ev parseEv(const std::string& tok) {
  Ev e;
  auto p = split(tok, ':'); p.resize(4); if (p[1].empty()) p[1] = "0";
  switch (p[0][0]) {
    case 'I': e.k = Ev::INS; e.ins = p[1]; break;
    case 'F': e.k = Ev::FX; e.fx = p[1][0]; e.v = std::atof(p[2].c_str()); break;
    case 'R': e.k = Ev::REST; e.len = std::atoi(p[1].c_str()); break;
    case 'H': e.k = Ev::HOLD; e.len = std::atoi(p[1].c_str()); break;
    case 'D': e.k = Ev::DRUM; e.drum = p[1][0]; e.len = std::atoi(p[2].c_str()); break;
    case 'A': e.k = Ev::NOTE; e.note = std::atoi(p[1].c_str()); for (auto& a : split(p[2], ',')) e.arp.push_back(std::atoi(a.c_str())); e.len = std::atoi(p[3].c_str()); break;
    default: e.k = Ev::NOTE; e.slide = p[0][0] == 'S'; e.note = std::atoi(p[1].c_str()); e.len = std::atoi(p[2].c_str()); break;
  }
  return e;
}
// the readable notation of `pat` lines:  e5:3 note  ~d#6:2 slide  Am4:3 chord  Em5+1:2 chord with the octave (Em+5)
// r:4 rest  -:2 hold  K:1 drum  @lead instrument  !c0.4 cutoff  !s0.004 sweep  !r0.6 resonance
static bool readNote(const std::string& t, size_t& i, int& n) {
  static const int N[7] = {9, 11, 0, 2, 4, 5, 7};
  if (i >= t.size()) return false;
  int c = t[i] | 32; if (c < 'a' || c > 'g') return false;
  n = N[c - 'a']; i++; if (i < t.size() && t[i] == '#') { n++; i++; }
  return true;
}
static bool octave(const std::string& t, size_t i, int& o) { if (i + 1 != t.size() || t[i] < '0' || t[i] > '9') return false; o = t[i] - '0'; return true; }
static bool parseText(const std::string& raw, int transpose, const std::map<char, std::string>& drums, Ev& e) {
  static const std::map<std::string, std::vector<int>> CH = {{"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"7", {0, 4, 7, 10}}, {"m7", {0, 3, 7, 10}}, {"maj7", {0, 4, 7, 11}}, {"sus4", {0, 5, 7}}, {"sus2", {0, 2, 7}}, {"dim", {0, 3, 6}}, {"aug", {0, 4, 8}}, {"5", {0, 7}}, {"m6", {0, 3, 7, 9}}, {"add9", {0, 4, 7, 14}}, {"m9", {0, 3, 7, 14}}};
  if (raw[0] == '@') { e.k = Ev::INS; e.ins = raw.substr(1); return true; }
  if (raw[0] == '!' && raw.size() > 2) { e.k = Ev::FX; e.fx = raw[1]; e.v = std::atof(raw.c_str() + 2); return true; }
  size_t c = raw.find(':'); std::string t = raw.substr(0, c); e.len = c == std::string::npos ? 1 : std::atoi(raw.c_str() + c + 1); if (e.len < 1 || t.empty()) return false;
  if (t == "r") { e.k = Ev::REST; return true; }
  if (t == "-") { e.k = Ev::HOLD; return true; }
  if (t.size() == 1 && drums.count(t[0])) { e.k = Ev::DRUM; e.drum = t[0]; return true; }
  size_t i = 0; int n, o; e.k = Ev::NOTE; if (t[0] == '~') { e.slide = true; i = 1; }
  bool chord = i < t.size() && t[i] >= 'A' && t[i] <= 'G'; if (!readNote(t, i, n)) return false;
  if (chord) {
    bool up = t.size() > 1 && t[t.size() - 2] == '+'; std::string q = t.substr(i, t.size() - 1 - (up ? 1 : 0) - i); if (!CH.count(q) || !octave(t, t.size() - 1, o)) return false;
    e.arp = CH.at(q); if (up) e.arp.push_back(12);
  } else if (!octave(t, i, o)) return false;
  e.note = n + 12 * (o + 1) + transpose; return true;
}
bool Bank::load(const std::string& file) {
  auto f = Gen::reading(file);
  if (!f) return false;
  std::string line;
  Tune* t = nullptr;
  std::map<std::string, std::string> pat;       // patterns of the readable notation
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream is(line);
    std::string kind, name;
    is >> kind;
    if (kind == "ins" || kind == "tune") {
      is >> name;
      std::string kv;
      Ins ins;
      Tune tu;
      tu.name = name;
      while (is >> kv) {
        size_t eq = kv.find('=');
        if (eq == std::string::npos) continue;
        std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
        double d = std::atof(v.c_str());
        if (kind == "ins") {
          if (v.empty()) continue; if (k == "wave") ins.wave = v[0];
          else if (k == "a") ins.a = (int)d; else if (k == "d") ins.d = (int)d; else if (k == "s") ins.s = (int)d; else if (k == "r") ins.r = (int)d;
          else if (k == "pw") ins.pw = d; else if (k == "pws") ins.pws = d; else if (k == "pwMin") ins.pwMin = d; else if (k == "pwMax") ins.pwMax = d;
          else if (k == "vib") ins.vib = d; else if (k == "vibSpeed") ins.vibSpeed = d; else if (k == "vibDelay") ins.vibDelay = d;
          else if (k == "vol") ins.vol = d; else if (k == "glide") ins.glide = d; else if (k == "arpSpeed") ins.arpSpeed = d;
          else if (k == "flt") ins.flt = d != 0; else if (k == "hr") ins.hr = d != 0; else if (k == "reset") ins.reset = d != 0;
          else if (k == "arp") { for (auto& a : split(v, ',')) ins.arp.push_back(std::atoi(a.c_str())); }
          else if (k == "wt") {
            for (auto& st : split(v, ';')) {
              auto q = split(st, ','); q.resize(4); if (q[0].empty()) q[0] = "p";
              WtStep w;
              w.wave = q[0][0];
              w.note = q[1] == "_" ? 0 : std::atof(q[1].c_str());
              w.pw = q[2] == "_" ? -1 : std::atof(q[2].c_str());
              w.rel = q[3] == "1";
              ins.wt.push_back(w);
            }
          }
        } else {
          if (k == "speed") tu.speed = (int)d; else if (k == "vol") tu.vol = d; else if (k == "once") tu.once = d != 0;
          else if (k == "cut") tu.cut = d; else if (k == "res") tu.res = d; else if (k == "mode") tu.mode = v; else if (k == "sweep") tu.sweep = d;
          else if (k == "start") { auto s = split(v, ','); for (int i = 0; i < 3 && i < (int)s.size(); i++) tu.start[i] = s[i] == "_" ? "" : s[i]; }
          else if (k == "drums") { for (auto& dv : split(v, ',')) { auto q = split(dv, ':'); if (q.size() == 2 && !q[0].empty()) tu.drums[q[0][0]] = q[1]; } }
        }
      }
      auto nib = [](int& x) { x = std::clamp(x, 0, 15); };
      nib(ins.a); nib(ins.d); nib(ins.s); nib(ins.r); tu.speed = std::clamp(tu.speed, 1, 100);
      if (kind == "ins") this->ins[name] = ins;
      else { tunes[name] = tu; t = &tunes[name]; }
    } else if (kind == "pat") {                 // pat name notes...   (more lines with the same name go on)
      is >> name; std::string rest; std::getline(is, rest); pat[name] += rest + " ";
    } else if ((kind == "first" || kind == "play") && t) {   // first 0 pattern pattern+12*2 ...   once, then `play` in a loop
      int c; std::string item; if (!(is >> c) || c < 0 || c > 2) return false;
      while (is >> item) {
        int rep = 1, tr = 0; size_t q = item.find('*'); if (q != std::string::npos) { rep = std::atoi(item.c_str() + q + 1); item.erase(q); }
        q = item.find_last_of("+-"); if (q != std::string::npos && q > 0) { tr = std::atoi(item.c_str() + q); item.erase(q); }
        if (!pat.count(item)) { std::fprintf(stderr, "%s: no pattern %s\n", file.c_str(), item.c_str()); return false; }
        for (int r = 0; r < rep; r++) { std::istringstream ps(pat[item]); std::string tok; while (ps >> tok) { Ev e; if (!parseText(tok, tr, t->drums, e)) { std::fprintf(stderr, "%s: cannot read %s\n", file.c_str(), tok.c_str()); return false; } (kind == "first" ? t->intro : t->body)[c].push_back(e); } }
      }
    } else if ((kind == "intro" || kind == "body") && t) {
      int c = -1;
      if (!(is >> c) || c < 0 || c > 2) return false;
      std::string tok;
      auto& list = kind == "intro" ? t->intro[c] : t->body[c];
      while (is >> tok) list.push_back(parseEv(tok));
    }
  }
  for (auto it = tunes.begin(); it != tunes.end();) {       // a tune without notes would never end
    long rows = 0; for (auto& ev : {&it->second.intro, &it->second.body}) for (auto& l : *ev) for (auto& e : l) { e.len = std::clamp(e.len, 0, 4096); rows += e.len; }
    long body = 0; for (auto& l : it->second.body) for (auto& e : l) body += e.len;
    if (rows <= 0 || (body <= 0 && !it->second.once)) it = tunes.erase(it); else ++it;
  }
  return !tunes.empty();
}

/* ---------- playing ---------- */
static int rowsOf(const std::vector<Ev>& ev) { int n = 0; for (auto& e : ev) n += e.len; return n; }

Player::Player(const Bank& bank, const Tune& tune, double sr) : bank_(bank), tune_(tune), sr_(sr) {
  int introRows = 0, bodyRows = 0;
  for (int c = 0; c < 3; c++) {
    introRows = std::max(introRows, rowsOf(tune.intro[c]));
    bodyRows = std::max(bodyRows, rowsOf(tune.body[c]));
    chans_[c] = tune.intro[c];
    chans_[c].insert(chans_[c].end(), tune.body[c].begin(), tune.body[c].end());
    loopIdx_[c] = tune.intro[c].size();
    cur_[c] = tune.start[c];
  }
  frames_ = (introRows + bodyRows) * tune.speed;
  loopFrame_ = introRows * tune.speed;
  spf_ = sr / FRAME_HZ;
  endFrame_ = frames_ + (tune.once ? (int)std::ceil(1.6 * FRAME_HZ) : 0);
  vol_ = tune.vol;
  cut_ = tune.cut; res_ = tune.res; sweep_ = tune.sweep;
  mode_ = tune.mode == "bp" ? 1 : tune.mode == "hp" ? 2 : 0;
  lengthSec_ = frames_ / FRAME_HZ + (tune.once ? 1.6 : 0);
}

void Player::trigger(Voice& v, const Ins* ins, double note, const std::vector<int>* arp, bool slide) {
  v.ins = ins;
  v.a = 1 / (ATT[ins->a] / 1000); v.d = DEC[ins->d] / 1000; v.s = ins->s / 15.0; v.r = DEC[ins->r] / 1000;
  v.wave = ins->wave; v.flt = ins->flt; v.vol = ins->vol; v.wt = ins->wt.empty() ? nullptr : &ins->wt; v.drum = !ins->wt.empty();
  if (slide && v.base != 0) { v.slideFrom = v.base; v.slideT = 0; v.slideLen = ins->glide > 0 ? (int)ins->glide : 6; } else v.slideLen = 0;
  v.base = note;
  v.arp = arp ? arp : (ins->arp.empty() ? nullptr : &ins->arp);
  v.frame = 0; v.vibT = 0;
  if (!slide || v.stage == OFF || v.stage == RELEASE) {
    v.pw = ins->pw < 0 ? 0.5 : ins->pw; v.pwDir = 1;
    v.stage = ATTACK; v.gate = true;
    if (ins->hr) v.env = std::min(v.env, 0.02);  // hard restart: the envelope starts from (almost) silence
    if (ins->reset) v.ph = 0;
  }
}
void Player::release(Voice& v) { if (v.stage != OFF) v.stage = RELEASE; v.gate = false; }

// once per 50 Hz frame: arpeggio, wave table, vibrato, slide and pulse width
void Player::frameUpdate(Voice& v) {
  const Ins* ins = v.ins;
  if (!ins || v.stage == OFF) return;
  double n = v.base;
  char wave = v.wave;
  if (v.wt) {
    const WtStep& st = (*v.wt)[std::min((size_t)v.frame, v.wt->size() - 1)];
    wave = st.wave; n = st.note > 20 ? st.note : v.base + st.note;
    if (st.pw >= 0) v.pw = st.pw;
    if (v.frame >= (int)v.wt->size() - 1 && st.rel) release(v);
  } else if (v.arp && v.arp->size() > 1) {
    int sp = ins->arpSpeed > 0 ? (int)ins->arpSpeed : 1;
    n += (*v.arp)[(v.frame / sp) % v.arp->size()];
  }
  if (v.slideLen) {
    v.slideT++;
    double k = std::min(1.0, (double)v.slideT / v.slideLen);
    n = v.slideFrom + (n - v.base) + (v.base - v.slideFrom) * k;
    if (k >= 1) v.slideLen = 0;
  }
  if (ins->vib != 0 && v.frame >= ins->vibDelay) {
    v.vibT += 1 / FRAME_HZ;
    n += std::sin(v.vibT * TAU2 * (ins->vibSpeed != 0 ? ins->vibSpeed : 5.5)) * ins->vib * std::min(1.0, (v.frame - ins->vibDelay) / 12);
  }
  if (ins->pws != 0) {
    v.pw += ins->pws * v.pwDir;
    double lo = ins->pwMin < 0 ? 0.08 : ins->pwMin, hi = ins->pwMax < 0 ? 0.92 : ins->pwMax;
    if (v.pw > hi) { v.pw = hi; v.pwDir = -1; }
    if (v.pw < lo) { v.pw = lo; v.pwDir = 1; }
  }
  v.curWave = wave;
  v.f = mtof(n);
  v.frame++;
}

const Ev* Player::nextTimed(int c, size_t k) const {
  const auto& ev = chans_[c];
  for (size_t n = 0; n < ev.size() + 2; n++) {
    if (k >= ev.size()) { if (tune_.once) return nullptr; k = loopIdx_[c]; }
    if (ev[k].k != Ev::INS && ev[k].k != Ev::FX) return &ev[k];
    k++;
  }
  return nullptr;
}

// the work of one 50 Hz frame before its samples: the rows of the patterns, gates and the filter
void Player::stepFrame() {
  if (!tune_.once && fr_ >= frames_) {
    // the loop: on from the first row after the intro
    fr_ = loopFrame_;
    for (int c = 0; c < 3; c++) { pos_[c].i = loopIdx_[c]; pos_[c].left = 0; }
  }
  const int speed = tune_.speed, fr = fr_;
  if (fr < frames_ && fr % speed == 0) {
    for (int c = 0; c < 3; c++) {
      const auto& ev = chans_[c];
      Pos& p = pos_[c];
      Voice& v = v_[c];
      while (p.left <= 0 && p.i < ev.size()) {
        const Ev& e = ev[p.i++];
        if (e.k == Ev::INS) { cur_[c] = e.ins; continue; }
        if (e.k == Ev::FX) { if (e.fx == 'c') cut_ = e.v; else if (e.fx == 's') sweep_ = e.v; else if (e.fx == 'r') res_ = e.v; continue; }
        if (e.k == Ev::REST) release(v);
        else if (e.k == Ev::DRUM) {
          auto d = tune_.drums.find(e.drum);
          auto I = d == tune_.drums.end() ? bank_.ins.end() : bank_.ins.find(d->second);
          if (I != bank_.ins.end()) trigger(v, &I->second, v.base != 0 ? v.base : 48, nullptr, false);
        } else if (e.k == Ev::NOTE) {
          auto I = bank_.ins.find(cur_[c]);
          if (I != bank_.ins.end()) trigger(v, &I->second, e.note, e.arp.empty() ? nullptr : &e.arp, e.slide);
        }
        p.left = e.len;
      }
      p.left--;
      // a fresh note after this row (also across the loop point)? Then the gate goes off in the row's last frame.
      const Ev* nx = p.left == 0 ? nextTimed(c, p.i) : nullptr;
      p.hr = nx && (nx->k == Ev::NOTE || nx->k == Ev::DRUM) && !nx->slide;
    }
  }
  for (int c = 0; c < 3; c++) {
    Voice& v = v_[c];
    if (fr < frames_ && pos_[c].hr && fr % speed == speed - 1 && v.ins && v.ins->hr && v.stage != OFF) { release(v); v.r = 0.004; }
    if (fr == frames_ - 1 && tune_.once) release(v);
    frameUpdate(v);
  }
  cut_ = std::max(0.01, std::min(0.98, cut_ + sweep_));
  // filter (Chamberlin state variable); cutoff 0..1 maps to about 30 Hz..12 kHz
  double fc = 30 * std::pow(400.0, cut_);
  F_ = 2 * std::sin(3.141592653589793 * std::min(fc, sr_ / 6) / sr_);
  Q_ = 1.6 - res_ * 1.45;
  // samples in this frame, rounded like the original's running sample position
  double n0 = std::round(sample_), n1 = std::round(sample_ + spf_);
  frameLeft_ = (size_t)(n1 - n0);
  sample_ += spf_;
  fr_++;
}

static inline double polyblep(double t, double dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1; }
  if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
  return 0;
}

size_t Player::render(float* out, size_t n) {
  const double dt = 1 / sr_;
  size_t done = 0;
  while (done < n) {
    if (frameLeft_ == 0) {
      if (tune_.once && fr_ >= endFrame_) { ended_ = true; break; }
      stepFrame();
      if (frameLeft_ == 0) continue;
    }
    size_t m = std::min(frameLeft_, n - done);
    double lp = lp_, bp = bp_;
    for (size_t i = 0; i < m; i++) {
      double dry = 0, wet = 0;
      for (int c = 0; c < 3; c++) {
        Voice& v = v_[c];
        if (v.stage == OFF) continue;
        if (v.stage == ATTACK) { v.env += v.a * dt; if (v.env >= 1) { v.env = 1; v.stage = DECAY; } }
        else if (v.stage == DECAY) { v.env -= (v.env - v.s) * std::min(1.0, (dt / v.d) * 5); if (v.env - v.s < 0.001) { v.env = v.s; v.stage = SUSTAIN; } }
        else if (v.stage == RELEASE) { v.env -= v.env * std::min(1.0, (dt / v.r) * 5); if (v.env < 0.0005) { v.env = 0; v.stage = OFF; continue; } }
        double inc = v.f * dt;
        v.ph += inc; if (v.ph >= 1) v.ph -= 1;
        double s;
        char w = v.curWave ? v.curWave : v.wave;
        if (w == 'p') { double pw = v.pw; s = ((v.ph < pw ? 1 : -1) + polyblep(v.ph, inc) - polyblep(std::fmod(v.ph - pw + 1, 1.0), inc)) * 0.85; }
        else if (w == 's') s = 2 * v.ph - 1 - polyblep(v.ph, inc);
        else if (w == 't') s = 4 * std::fabs(v.ph - 0.5) - 1;
        else if (w == 'n') {
          v.nzPh += inc * 8;
          while (v.nzPh >= 1) {
            v.nzPh -= 1;
            uint32_t b = ((v.lfsr >> 22) ^ (v.lfsr >> 17)) & 1;
            v.lfsr = ((v.lfsr << 1) | b) & 0x7fffff;
            v.nz = ((v.lfsr >> 15) & 0xff) / 127.5 - 1;
          }
          s = v.nz;
        } else s = 0;
        s *= v.env * v.vol;
        if (v.flt) wet += s; else dry += s;
      }
      lp += F_ * bp;
      double hp = wet - lp - Q_ * bp;
      bp += F_ * hp;
      double fo = mode_ == 0 ? lp : mode_ == 1 ? bp : hp;
      double o = (dry + fo) * vol_;
      o = o > 1.4 ? 1.4 : o < -1.4 ? -1.4 : o;
      out[done + i] = (float)(o - (o * o * o) * 0.16);  // gentle saturation, never above 1
    }
    lp_ = lp; bp_ = bp;
    frameLeft_ -= m;
    done += m;
  }
  return done;
}
}  // namespace Sid
