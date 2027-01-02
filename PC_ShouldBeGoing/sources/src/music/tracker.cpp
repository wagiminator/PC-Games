// Amiga style tracker: patterns of rows, channels that play one sample each, and the well known ProTracker effects.
#include "generator.h"
#include "bank.h"
#include "space.h"
#include "parts.h"
#include <map>
#include <sstream>

namespace Gen {
namespace {
const int SR = 44100;
struct Cell { int note = -1, ins = -1, vol = -1, fx = 0, arg = 0; };              // note -2: key off; fx 0..15, 0 with arg 0: none
struct Pattern { std::vector<std::vector<Cell>> rows; };
struct Song {
  std::string title; std::shared_ptr<const Bank> bank; int bpm = 125, speed = 6, channels = 4, restart = 0; bool once = false, paula = false;
  float swing = 0, echoT = 0, echoF = 0, hallT = 0, gain = 1; std::vector<float> pan; struct Slot { int first; float second, tune; }; std::map<int, Slot> ins; std::vector<Pattern> pat; std::vector<int> order;
};
struct Voice {                                                                   // one sounding sample
  const Inst* in = nullptr; const Zone* z = nullptr; double p = 0, p2 = 0; float env = 0, rel = 0, lp = 0, lp2 = 0; bool held = false, on = false;
};
struct Chan {
  Voice v, tail; float tailVol = 0, tailPan = 0; double tailInc = 0;            // the note before fades out within a few milliseconds
  int ins = 0, take = 0, vol = 64; float tune = 0, note = 60, slide = 0, target = 60, pan = 0, cur = 0; int porta = 0, vibS = 0, vibD = 0, volS = 0, up = 0, down = 0, trem = 0, trS = 0, trD = 0; int vibP = 0; Cell c;
};

class Tracker : public Generator {
  Song s_; std::vector<Chan> ch_; Echo echo_; Hall hall_; Limiter lim_; int ord_ = 0, row_ = 0, tick_ = 0, speed_, bpm_, jumpO_ = -1, jumpR_ = -1; double left_ = 0; bool over_ = false; int64_t tailLeft_ = SR * 2; double len_ = 0; int sounding_ = 0;

  void start(Chan& c, int note) {
    auto it = s_.ins.find(c.ins); if (it == s_.ins.end()) return;
    if (c.v.on) { c.tail = c.v; c.tail.held = false; c.tail.rel = std::exp(-6.9f / (0.012f * SR)); c.tailVol = c.cur; c.tailPan = c.pan; c.tailInc = inc(c, c.v); }
    const Inst& I = s_.bank->ins[it->second.first]; c.note = (float)note; c.tune = it->second.tune; c.slide = 0; c.vibP = 0; c.v = Voice(); c.v.in = &I; c.v.z = &I.pick(c.take++, (float)note); c.v.on = c.v.held = true; c.v.rel = std::exp(-6.9f / std::max(1.f, I.rel * SR));
    c.v.lp = c.v.lp2 = 0;
  }
  static double inc(const Chan& c, const Voice& v, float extra = 0) { return std::pow(2.0, (c.note + c.tune + c.slide + extra - v.z->root) / 12.0); }
  void row() {
    const Pattern& p = s_.pat[s_.order[ord_]];
    for (int i = 0; i < s_.channels; i++) {
      Chan& c = ch_[i]; c.c = p.rows[row_][i]; const Cell& k = c.c; int x = k.arg >> 4, y = k.arg & 15;
      if (k.ins >= 0) { c.ins = k.ins; c.vol = 64; }
      bool wait = k.fx == 14 && x == 13;
      if (k.note == -2) c.v.held = false;
      else if (k.note >= 0 && !wait) { if ((k.fx == 3 || k.fx == 5) && c.v.on) c.target = (float)k.note; else start(c, k.note); }
      if (k.vol >= 0) c.vol = k.vol;
      switch (k.fx) {
        case 1: if (k.arg) c.up = k.arg; break;
        case 2: if (k.arg) c.down = k.arg; break;
        case 3: if (k.arg) c.porta = k.arg; break;
        case 4: if (x) c.vibS = x; if (y) c.vibD = y; break;
        case 7: if (x) c.trS = x; if (y) c.trD = y; break;
        case 8: c.pan = k.arg / 127.5f - 1; break;
        case 9: if (c.v.on) c.v.p = c.v.p2 = std::min(k.arg * 256, c.v.z->len - 1); break;
        case 5: case 6: case 10: if (k.arg) c.volS = k.arg; break;
        case 11: jumpO_ = k.arg; break;
        case 12: c.vol = std::min(64, k.arg); break;
        case 13: jumpR_ = x * 10 + y; break;
        case 14: if (x == 10) c.vol = std::min(64, c.vol + y); if (x == 11) c.vol = std::max(0, c.vol - y); if (x == 1) c.slide += y / 16.f; if (x == 2) c.slide -= y / 16.f; break;
        case 15: if (k.arg >= 32) bpm_ = k.arg; else if (k.arg) speed_ = k.arg; break;
      }
    }
  }
  void tick() {
    if (tick_ == 0) row();
    for (auto& c : ch_) {
      const Cell& k = c.c; int x = k.arg >> 4, y = k.arg & 15; float extra = 0; int vol = c.vol;
      if (tick_ > 0) {
        if (k.fx == 1) c.slide += c.up / 16.f;
        if (k.fx == 2) c.slide -= c.down / 16.f;
        if (k.fx == 3 || k.fx == 5) { float d = c.target - c.note - c.slide, st = c.porta / 16.f; if (std::fabs(d) <= st) { c.note = c.target; c.slide = 0; } else c.slide += d > 0 ? st : -st; }
        if (k.fx == 5 || k.fx == 6 || k.fx == 10) { c.vol = std::clamp(c.vol + (c.volS >> 4) - (c.volS & 15), 0, 64); vol = c.vol; }
        if (k.fx == 14 && x == 9 && y && tick_ % y == 0 && c.v.on) { int n = (int)c.note; start(c, n); }
      }
      if (k.fx == 14 && x == 12 && tick_ == y) c.vol = vol = 0;
      if (k.fx == 14 && x == 13 && tick_ == y && k.note >= 0) start(c, k.note);
      if (k.fx == 0 && k.arg) { int a = tick_ % 3; extra = a == 1 ? (float)x : a == 2 ? (float)y : 0.f; }
      if (k.fx == 4 || k.fx == 6) { extra = std::sin(c.vibP * 0.0981748f) * c.vibD / 16.f; c.vibP = (c.vibP + c.vibS) & 63; }
      if (k.fx == 7) { vol = std::clamp(vol + int(std::sin(c.trem * 0.0981748f) * c.trD * 4), 0, 64); c.trem = (c.trem + c.trS) & 63; }
      auto it = s_.ins.find(c.ins); float g = it == s_.ins.end() ? 1 : it->second.second; float v = vol / 64.f; c.cur = v * v * g; if (s_.paula) c.cur = v * g;
      bend_[&c - &ch_[0]] = c.v.on ? inc(c, c.v, extra) : 0;
    }
    double t = SR * 2.5 / bpm_; if (s_.swing > 0) t *= row_ & 1 ? 1 - s_.swing : 1 + s_.swing; left_ += t;
    if (++tick_ >= speed_) {
      tick_ = 0; row_++;
      if (jumpO_ >= 0 || jumpR_ >= 0) { ord_ = jumpO_ >= 0 ? jumpO_ : ord_ + 1; row_ = std::max(0, jumpR_); jumpO_ = jumpR_ = -1; }
      else if (row_ >= (int)s_.pat[s_.order[ord_]].rows.size()) { row_ = 0; ord_++; }
      if (ord_ >= (int)s_.order.size()) { if (s_.once) over_ = true; ord_ = s_.restart; }
      if (row_ >= (int)s_.pat[s_.order[ord_]].rows.size()) row_ = 0;
    }
  }
  std::vector<double> bend_;
  // a voice's next sample; `w` is the second, detuned reading of a wide instrument
  float read(Voice& v, double step, float& w) {
    const Zone& z = *v.z; float o; w = 0;
    if (s_.paula) { int a = (int)v.p; if (z.loopB && a >= z.loopB) a -= z.loopB - z.loopA; int q = a < z.len ? s_.bank->pcm[z.start + a] : 0; o = float(q >> 8) / 128.f; }
    else { const int16_t* x = s_.bank->pcm.data() + z.start; o = sampleAt(x, z, v.p); if (v.in->wide) { w = sampleAt(x, z, v.p2); v.p2 += step * 1.0104; if (z.loopB) while (v.p2 >= z.loopB) v.p2 -= z.loopB - z.loopA; } }
    v.p += v.in->wide && !s_.paula ? step * 0.9948 : step; if (z.loopB) while (v.p >= z.loopB) v.p -= z.loopB - z.loopA;
    else if (v.p >= z.len) v.on = false;
    if (v.held) v.env = std::min(1.f, v.env + 1 / std::max(1.f, v.in->att * SR)); else { v.env *= v.rel; if (v.env < 1e-4f) v.on = false; }
    float f = s_.paula ? 0.5f : std::min(1.f, 6.2831853f * v.in->bright / SR); if (f < 1) { v.lp += (o - v.lp) * f; o = v.lp; if (v.in->wide) { v.lp2 += (w - v.lp2) * f; w = v.lp2; } }
    o *= v.env; w *= v.env; return o;
  }
 public:
  explicit Tracker(Song s) : s_(std::move(s)), ch_(s_.channels), echo_(s_.echoT > 0 ? s_.echoT : 0.01f, s_.echoF, SR), hall_(s_.hallT > 0 ? s_.hallT : 0.5f, 0.5f, 0.8f, SR), lim_(SR), speed_(s_.speed), bpm_(s_.bpm), bend_(s_.channels, 0.0) {
    for (int i = 0; i < s_.channels; i++) ch_[i].pan = i < (int)s_.pan.size() ? s_.pan[i] : (i % 4 == 0 || i % 4 == 3 ? -0.6f : 0.6f);
    double t = 0; for (int o : s_.order) t += s_.pat[o].rows.size() * s_.speed * 2.5 / s_.bpm; len_ = t;
  }
  size_t render(float* out, size_t n) override {
    for (size_t i = 0; i < n; i++) {
      if (!over_) { while (left_ <= 0 && !over_) tick(); left_ -= 1; if (over_) for (auto& c : ch_) c.v.held = false; } else if (--tailLeft_ <= 0) return i;
      float L = 0, R = 0, sL = 0, sR = 0; sounding_ = 0;
      for (int k = 0; k < s_.channels; k++) {
        Chan& c = ch_[k];
        auto mix = [&](Voice& v, double step, float vol, float pan) {
          float w, o = read(v, step, w) * vol; w *= vol; sounding_++;
          float sp = v.in->wide && !s_.paula ? v.in->spread : 0, p1 = std::clamp(pan + v.in->pan - sp, -1.f, 1.f), g = v.in->vol;
          float l = o * g * std::sqrt(0.5f - 0.5f * p1), r = o * g * std::sqrt(0.5f + 0.5f * p1);
          if (sp > 0) { float p2 = std::clamp(pan + v.in->pan + sp, -1.f, 1.f); l = (l + w * g * std::sqrt(0.5f - 0.5f * p2)) * 0.75f; r = (r + w * g * std::sqrt(0.5f + 0.5f * p2)) * 0.75f; }
          L += l; R += r; sL += l * v.in->send; sR += r * v.in->send;
        };
        if (c.v.on) mix(c.v, bend_[k], c.cur, c.pan);
        if (c.tail.on) mix(c.tail, c.tailInc, c.tailVol, c.tailPan);
      }
      if (s_.echoT > 0) { float a, b; echo_.run(sL, sR, a, b); L += a; R += b; sL += a * 0.4f; sR += b * 0.4f; }
      if (s_.hallT > 0) { float a, b; hall_.run(sL, sR, a, b); L += a * 0.5f; R += b * 0.5f; }
      L *= s_.gain; R *= s_.gain; lim_.run(L, R); out[2 * i] = L; out[2 * i + 1] = R;
    }
    return n;
  }
  int rate() const override { return SR; }
  double length() const override { return len_; }
  int voices() const override { return sounding_; }
};
}  // namespace

std::unique_ptr<Generator> openTracker(const std::string& file, std::string* error) {
  auto f = reading(file); std::string line; int no = 0; Song s; std::map<std::string, int> names; std::vector<std::string> order;
  auto fail = [&](const std::string& m) { if (error) *error = file + ":" + std::to_string(no) + ": " + m; return std::unique_ptr<Generator>(); };
  if (!f) return fail("not found");
  Pattern* p = nullptr;
  while (std::getline(f, line)) {
    no++; size_t cm = line.find(';'); if (cm != std::string::npos) line.erase(cm);
    std::istringstream is(line); std::string k; if (!(is >> k)) continue;
    if (line.find('|') != std::string::npos || (p && k.size() == 3 && (k == "..." || k == "===" || k[1] == '-' || k[1] == '#'))) {
      if (!p) return fail("a row outside a pattern");
      std::vector<Cell> row; std::istringstream rs(line); std::string part;
      while (std::getline(rs, part, '|')) {
        Cell c; std::istringstream cs(part); std::string t;
        while (cs >> t) {
          if (t[0] == '.') continue;
          size_t i = 0; int n;
          if (t == "===") c.note = -2;
          else if (t[0] == 'v') c.vol = std::min(64, std::atoi(t.c_str() + 1));
          else if (t.size() == 3 && (t[1] == '-' || t[1] == '#')) { std::string q = t; if (q[1] == '-') q.erase(1, 1); n = noteNumber(q, i); if (n < 0) return fail("no note: " + t); c.note = n; }
          else if (t.size() == 3) { char* e; long h = std::strtol(t.c_str(), &e, 16); if (*e) return fail("no effect: " + t); c.fx = int(h >> 8); c.arg = int(h & 255); }
          else { c.ins = std::atoi(t.c_str()); if (!s.ins.count(c.ins)) return fail("unknown instrument " + t); }
        }
        row.push_back(c);
      }
      if ((int)row.size() > s.channels) return fail("more channels than declared"); row.resize(s.channels); p->rows.push_back(row); continue;
    }
    if (k == "title") { std::getline(is, s.title); }
    else if (k == "bank") { std::vector<std::string> all; std::string n; while (is >> n) all.push_back(n); if (all.empty()) return fail("bank without a name"); s.bank = findBanks(file, all, error); if (!s.bank) return nullptr; }
    else if (k == "bpm") is >> s.bpm; else if (k == "speed") is >> s.speed; else if (k == "channels") is >> s.channels;
    else if (k == "swing") is >> s.swing; else if (k == "gain") is >> s.gain; else if (k == "echo") is >> s.echoT >> s.echoF; else if (k == "hall") is >> s.hallT;
    else if (k == "sound") { std::string v; is >> v; s.paula = v == "paula"; }
    else if (k == "pan") { float v; while (is >> v) s.pan.push_back(v / 100); }
    else if (k == "ins") { int n; std::string nm; float g = 1, tu = 0; is >> n >> nm >> g >> tu; if (!s.bank) return fail("name the bank first"); int q = s.bank->find(nm); if (q < 0) return fail("the bank has no " + nm); s.ins[n] = {q, g, tu}; }
    else if (k == "pattern") { std::string nm; is >> nm; names[nm] = (int)s.pat.size(); s.pat.emplace_back(); p = &s.pat.back(); }
    else if (k == "order") { std::string nm; while (is >> nm) order.push_back(nm); }
    else if (k == "once") s.once = true;
    else return fail("cannot read: " + k);
  }
  for (auto& nm : order) { if (nm == "restart") { s.restart = (int)s.order.size(); continue; } if (!names.count(nm)) return fail("no pattern " + nm); s.order.push_back(names[nm]); }
  if (!s.bank) return fail("no bank"); if (s.order.empty()) return fail("no order"); if (s.bpm < 20 || s.speed < 1 || s.channels < 1 || s.channels > 64) return fail("bad bpm, speed or channels");
  for (auto& q : s.pat) if (q.rows.empty()) return fail("an empty pattern"); if (s.restart >= (int)s.order.size()) s.restart = 0;
  return std::make_unique<Tracker>(std::move(s));
}
}  // namespace Gen
