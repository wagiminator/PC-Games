// Orchestra: staves of notes with dynamics, played with looped recordings of real instruments in a concert hall.
#include "generator.h"
#include "bank.h"
#include "parts.h"
#include "space.h"
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <map>
#include <sstream>

namespace Gen {
namespace {
const int SR = 44100;
struct Note { double beat, len; int ins, pitch; float v0, v1, from = -1, to = 9; int64_t t = 0; int dur = 0; };       // v: 0..1; from, to: sounds between these tensions
struct Tempo { double beat, bpm; bool ramp; };
struct Score { std::string title; std::shared_ptr<const Bank> bank; std::vector<Note> notes; std::vector<Tempo> tempo; float hallT = 2.6f, damp = 0.34f, size = 1.35f, wet = 0.55f, gain = 0.62f; double end = 0, loopA = 0, loopB = -1; bool once = false; std::vector<float> pan, mix; std::vector<std::pair<std::string, double>> marks; std::vector<float> speeds, loud; };

double seconds(const std::vector<Tempo>& t, double beat) {
  double s = 0;
  for (size_t i = 0; i < t.size(); i++) {
    double a = t[i].beat, b = i + 1 < t.size() ? t[i + 1].beat : 1e18; if (beat <= a) break;
    double e = std::min(beat, b), v0 = t[i].bpm;
    if (i + 1 < t.size() && t[i + 1].ramp) { double v1 = t[i + 1].bpm, k = (v1 - v0) / (b - a); s += std::fabs(k) < 1e-9 ? (e - a) * 60 / v0 : 60 / k * std::log((v0 + k * (e - a)) / v0); }
    else s += (e - a) * 60 / v0;
  }
  return s;
}
struct Voice { const Zone* z; const Inst* in; double p, inc; float g0, dg, gl, gr, env, att, rel, lp, fc, dfc, from, to, lg; double age; int dur; };
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
float window(float from, float to, float t) { return (from <= 0 ? 1.f : ramp(from - 0.6f, from, t)) * (to > 8 ? 1.f : 1 - ramp(to, to + 0.6f, t)); }
float along(const std::vector<float>& v, float t) { if (v.empty()) return 1; t = std::clamp(t, 0.f, float(v.size() - 1)); size_t i = std::min((size_t)t, v.size() - 1), j = std::min(i + 1, v.size() - 1); return v[i] + (v[j] - v[i]) * (t - i); }

class Orchestra : public Generator {
  Score s_; std::vector<Voice> v_; Hall hall_; Limiter lim_; std::vector<int> take_; size_t next_ = 0, loopN_ = 0; double now_ = 0; int64_t end_, loopA_ = 0, loopB_ = -1; double len_; std::atomic<float> want_{0}; float mood_ = 0, speed_ = 1, loud_ = 1; int block_ = 0; unsigned seed_ = 7;
  float rnd() { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 8) / 8388608.f - 1; }
  void start(const Note& q) {
    const float lg = window(q.from, q.to, mood_); if (lg < 0.004f) return;
    int n = q.ins; while (s_.bank->ins[n].loud >= 0 && q.v0 > s_.bank->ins[n].above) n = s_.bank->ins[n].loud;   // other samples for loud notes
    const Inst& I = s_.bank->ins[n]; const Zone& z = I.pick(take_[q.ins]++, (float)q.pitch); bool still = I.z[0].size() == 1 && !z.loopB && z.root == 60;   // unpitched percussion
    const Zone* other = I.right >= 0 ? &s_.bank->ins[I.right].pick(0, (float)q.pitch) : nullptr; const bool two = I.wide || other; const float same = rnd() * 2;
    float touch = 0;
    for (int d = 0; d <= (int)two; d++) {
      if (!d || !other) touch = rnd() * 0.025f;
      Voice o{}; float cents = other ? same : I.wide ? (d ? 9.f : -9.f) + rnd() * 2 : rnd() * 3; o.z = d && other ? other : &z; o.in = &I; o.inc = still ? 1 + rnd() * 0.004 : std::pow(2.0, (q.pitch - z.root + cents / 100) / 12.0);
      float a = I.vol * s_.mix[q.ins] * (two ? 0.7f : 1.f), pan = std::clamp((s_.pan[q.ins] < 5 ? s_.pan[q.ins] : I.pan) + (q.pitch - 60) / 48.f * I.keys + (two ? (d ? I.spread : -I.spread) : 0.f), -1.f, 1.f), v0 = std::clamp(q.v0 + touch, 0.05f, 1.f), v1 = std::clamp(q.v1, 0.05f, 1.f);
      auto cut = [&](float v) { return 1 - std::exp(-6.2831853f * std::min(I.bright * std::pow(2.f, (v - 1) * 3.f), 20000.f) / SR); };
      o.from = q.from; o.to = q.to; o.lg = lg; o.dur = q.dur; o.g0 = a * v0 * v0; o.dg = (a * v1 * v1 - o.g0) / std::max(1, q.dur); o.fc = cut(v0); o.dfc = (cut(v1) - o.fc) / std::max(1, q.dur);
      o.gl = std::sqrt(0.5f - 0.5f * pan); o.gr = std::sqrt(0.5f + 0.5f * pan); o.att = 1 / std::max(1.f, I.att * SR); o.rel = std::exp(-6.9f / std::max(1.f, I.rel * SR)); v_.push_back(o);
    }
  }
 public:
  explicit Orchestra(Score s) : s_(std::move(s)), hall_(s_.hallT, s_.damp, s_.size, SR), lim_(SR), take_(s_.bank->ins.size(), 0) {
    for (auto& q : s_.notes) { q.t = (int64_t)(seconds(s_.tempo, q.beat) * SR); q.dur = std::max(1, int(seconds(s_.tempo, q.beat + q.len) * SR - q.t)); if (q.beat > 0) q.t = std::max<int64_t>(0, q.t + int64_t(rnd() * 0.005f * SR)); }
    std::stable_sort(s_.notes.begin(), s_.notes.end(), [](const Note& a, const Note& b) { return a.t < b.t; });
    len_ = seconds(s_.tempo, s_.end); end_ = (int64_t)((len_ + s_.hallT + 1) * SR); v_.reserve(256);
    if (!s_.once) { double b = s_.loopB > 0 ? s_.loopB : s_.end; loopA_ = (int64_t)(seconds(s_.tempo, s_.loopA) * SR); loopB_ = (int64_t)(seconds(s_.tempo, b) * SR); len_ = double(loopB_) / SR; while (loopN_ < s_.notes.size() && s_.notes[loopN_].t < loopA_ - SR / 100) loopN_++; }
  }
  // tension follows quickly when it rises and slowly when it falls; tempo, loudness and the staves that play follow the tension
  void feel() {
    const float w = want_.load(std::memory_order_relaxed), step = 64.f / SR; mood_ = w > mood_ ? std::min(w, mood_ + step * 1.5f) : std::max(w, mood_ - step * 0.35f);
    speed_ = along(s_.speeds, mood_); loud_ = along(s_.loud, mood_);
    for (auto& o : v_) o.lg += (window(o.from, o.to, mood_) - o.lg) * 0.02f;
  }
  size_t render(float* out, size_t n) override {
    for (size_t i = 0; i < n; i++, now_ += speed_) {
      if (--block_ < 0) { block_ = 63; feel(); }
      if (loopB_ > 0 && now_ >= loopB_) { now_ -= loopB_ - loopA_; next_ = loopN_; }        // what sounds goes on sounding
      if (s_.once && now_ >= end_) return i;
      while (next_ < s_.notes.size() && s_.notes[next_].t <= now_) start(s_.notes[next_++]);
      float L = 0, R = 0, sL = 0, sR = 0; const int16_t* pcm = s_.bank->pcm.data();
      for (size_t k = 0; k < v_.size();) {
        Voice& o = v_[k]; const Zone& z = *o.z; float s = sampleAt(pcm + z.start, z, o.p);
        if (o.age < o.dur) { o.env = std::min(1.f, o.env + o.att); o.fc += o.dfc * speed_; o.g0 += o.dg * speed_; } else o.env *= o.rel;
        o.lp += (s - o.lp) * o.fc; s = o.lp * o.env * o.g0 * o.lg; float l = s * o.gl, r = s * o.gr; L += l; R += r; sL += l * o.in->send; sR += r * o.in->send;
        o.age += speed_; o.p += o.inc; if (z.loopB) while (o.p >= z.loopB) o.p -= z.loopB - z.loopA;
        if ((!z.loopB && o.p >= z.len) || (o.age > o.dur && o.env < 1e-4f)) { v_[k] = v_.back(); v_.pop_back(); } else k++;
      }
      float a, b; hall_.run(sL, sR, a, b); L = (L + a * s_.wet) * s_.gain * loud_; R = (R + b * s_.wet) * s_.gain * loud_; lim_.run(L, R); out[2 * i] = L; out[2 * i + 1] = R;
    }
    return n;
  }
  int rate() const override { return SR; }
  double length() const override { return len_; }
  int voices() const override { return (int)v_.size(); }
  double position() const override { return now_ / SR; }
  void tension(float t, bool now) override { want_ = std::max(0.f, t); if (now) { mood_ = std::max(0.f, t); feel(); } }
  float tension() const override { return mood_; }
  std::vector<std::pair<std::string, double>> marks() const override { std::vector<std::pair<std::string, double>> r; for (auto& m : s_.marks) r.push_back({m.first, seconds(s_.tempo, m.second)}); return r; }
  bool from(const std::string& mark) override { for (auto& m : s_.marks) if (m.first == mark) { now_ = std::floor(seconds(s_.tempo, m.second) * SR); next_ = 0; while (next_ < s_.notes.size() && s_.notes[next_].t < now_ - SR / 100) next_++; return true; } return false; }
};

const std::map<std::string, float> DYN = {{"ppp", .30f}, {"pp", .40f}, {"p", .50f}, {"mp", .60f}, {"mf", .70f}, {"f", .82f}, {"ff", .93f}, {"fff", 1.f}};
struct Ramp { double a, b; float v0, v1; };
struct Stave { float from = -1, to = 9; double pos = 0; float v = .7f; std::vector<Ramp> ramps; int tr = 0; double len = 1; };
float dynAt(const Stave& s, double b) { for (auto& r : s.ramps) if (b < r.b) return b <= r.a ? r.v0 : r.v0 + (r.v1 - r.v0) * float((b - r.a) / (r.b - r.a)); return s.v; }
}  // namespace

std::unique_ptr<Generator> openOrchestra(const std::string& file, const std::string& mark, std::string* error) {
  auto f = reading(file); std::string line; int no = 0; Score s; std::map<std::string, Stave> staves;
  auto fail = [&](const std::string& m) { if (error) *error = file + ":" + std::to_string(no) + ": " + m; return std::unique_ptr<Generator>(); };
  if (!f) return fail("not found");
  while (std::getline(f, line)) {
    no++; size_t cm = line.find(';'); if (cm != std::string::npos) line.erase(cm);
    size_t colon = line.find(": "); std::istringstream is(line); std::string k; if (!(is >> k)) continue;
    if (colon == std::string::npos || k.back() != ':') {                          // settings
      if (k == "title") std::getline(is, s.title);
      else if (k == "bank") { std::vector<std::string> all; std::string n; while (is >> n) all.push_back(n); if (all.empty()) return fail("bank without a name"); s.bank = findBanks(file, all, error); if (!s.bank) return nullptr; s.mix.assign(s.bank->ins.size(), 1.f); s.pan.assign(s.bank->ins.size(), 9.f); }
      else if (k == "tempo") { std::string t; double at = 0; bool ramp = false; while (is >> t) { if (t[0] == '@') { size_t r = t.find('~'); at = std::atof(t.c_str() + 1); ramp = r != std::string::npos; if (ramp) { s.tempo.push_back({at, std::atof(t.c_str() + r + 1), true}); } } else s.tempo.push_back({at, std::atof(t.c_str()), false}); } }
      else if (k == "hall") is >> s.hallT >> s.damp >> s.size >> s.wet; else if (k == "gain") is >> s.gain; else if (k == "once") s.once = true;
      else if (k == "loop") is >> s.loopA >> s.loopB; else if (k == "mark") { double b; std::string n; is >> b >> n; s.marks.push_back({n, b}); }
      else if (k == "mix") { std::string t; while (is >> t) { size_t e = t.find('='); int i = s.bank && e != std::string::npos ? s.bank->find(t.substr(0, e)) : -1; if (i < 0) return fail("cannot mix " + t); s.mix[i] = (float)std::atof(t.c_str() + e + 1); } }
      else if (k == "pan") { std::string t; while (is >> t) { size_t e = t.find('='); int i = s.bank && e != std::string::npos ? s.bank->find(t.substr(0, e)) : -1; if (i < 0) return fail("cannot place " + t); s.pan[i] = (float)std::atof(t.c_str() + e + 1); } }
      else if (k == "tension") { std::string what; is >> what; auto& v = what == "tempo" ? s.speeds : s.loud; if (what != "tempo" && what != "loud") return fail("tension tempo or tension loud"); float x; v.clear(); while (is >> x) { if (x < 0.1f || x > 4) return fail("tension"); v.push_back(x); } }
      else return fail("cannot read: " + k);
      continue;
    }
    if (!s.bank) return fail("name the bank first");
    k.pop_back(); std::vector<std::pair<int, int>> who; std::istringstream ks(k); std::string w; float from = -1, to = 9;
    while (std::getline(ks, w, ',')) { int off = 0; size_t q = w.find_first_of("+-"); if (q != std::string::npos) { off = std::atoi(w.c_str() + q); w.erase(q); } size_t h = w.find('/'); if (h != std::string::npos) { if (h + 2 < w.size() && w[h + 1] == 't' && std::isdigit((unsigned char)w[h + 2])) { from = (float)std::atof(w.c_str() + h + 2); size_t m = w.find('~', h); if (m != std::string::npos) to = (float)std::atof(w.c_str() + m + 1); } w.erase(h); } int i = s.bank->find(w); if (i < 0) return fail("the bank has no " + w); who.push_back({i, off}); }
    Stave& st = staves[k]; st.from = from; st.to = to; std::vector<std::string> tok; std::string t; is.clear(); is.str(line.substr(colon + 2)); while (is >> t) tok.push_back(t);
    for (int guard = 0; guard < 9; guard++) {                                     // write out ( ... )x4, inner brackets first
      int a = -1, b = -1; for (int i = 0; i < (int)tok.size(); i++) { if (tok[i] == "(") a = i; else if (tok[i][0] == ')') { b = i; break; } }
      if (b < 0) break; if (a < 0) return fail("bracket"); int n = std::max(1, std::atoi(tok[b].c_str() + std::min<size_t>(2, tok[b].size()))); if (n > 999) return fail("too many repeats");
      std::vector<std::string> in(tok.begin() + a + 1, tok.begin() + b), all; for (int i = 0; i < n; i++) all.insert(all.end(), in.begin(), in.end()); tok.erase(tok.begin() + a, tok.begin() + b + 1); tok.insert(tok.begin() + a, all.begin(), all.end());
    }
    for (auto& x : tok) {
      if (x == "|") continue;
      if (DYN.count(x)) { st.v = DYN.at(x); st.ramps.clear(); continue; }
      if (x[0] == 'v' && x.size() > 1 && std::isdigit((unsigned char)x[1])) { st.v = std::clamp((float)std::atof(x.c_str() + 1) / 100, 0.05f, 1.f); st.ramps.clear(); continue; }
      if (x[0] == '@') { st.pos = std::atof(x.c_str() + 1); st.ramps.clear(); continue; }
      if (x[0] == 't' && x.size() > 1 && (x[1] == '+' || x[1] == '-' || x[1] == '0')) { st.tr = std::atoi(x.c_str() + 1); continue; }
      size_t c = x.find(':'); double len = c == std::string::npos ? st.len : std::atof(x.c_str() + c + 1); std::string h = x.substr(0, c);
      if (h[0] == '<' || h[0] == '>') { const std::string dy = h.substr(1); const bool nu = dy.size() > 1 && dy[0] == 'v' && std::isdigit((unsigned char)dy[1]); if (!nu && !DYN.count(dy)) return fail("no dynamic: " + x); double a = !st.ramps.empty() ? std::max(st.pos, st.ramps.back().b) : st.pos; float to = nu ? std::clamp((float)std::atof(dy.c_str() + 1) / 100.f, 0.01f, 1.f) : DYN.at(dy); st.ramps.push_back({a, a + len, st.v, to}); st.v = to; continue; }
      if (len <= 0) return fail("length of " + x); st.len = len;
      if (h == "r") { st.pos += len; continue; }
      int times = 1; size_t m = h.find('*'); if (m != std::string::npos) { times = std::max(1, std::atoi(h.c_str() + m + 1)); h.erase(m); }
      double gate = 0.97; float acc = 0; while (!h.empty() && (h.back() == '.' || h.back() == '_' || h.back() == '!')) { if (h.back() == '.') gate = 0.5; else if (h.back() == '_') gate = 1.04; else acc = 0.12f; h.pop_back(); }
      std::vector<int> ps; for (size_t i = 0; i < h.size();) { int p = noteNumber(h, i); if (p < 0) return fail("no note: " + x); ps.push_back(p + st.tr); if (i < h.size()) { if (h[i] != '+') return fail("no note: " + x); i++; } }
      if (ps.empty()) return fail("no note: " + x);
      for (int i = 0; i < times; i++) { double b = st.pos + len * i / times, l = len / times * gate; for (auto& q : who) for (int p : ps) s.notes.push_back({b, l, q.first, p + q.second, std::min(1.f, dynAt(st, b) + acc), dynAt(st, b + l), st.from, st.to}); }
      st.pos += len;
    }
    s.end = std::max(s.end, st.pos);
  }
  if (!s.bank) return fail("no bank"); if (s.notes.empty()) return fail("no notes"); if (s.tempo.empty()) s.tempo.push_back({0, 100, false});
  for (auto& t : s.tempo) if (t.bpm < 10 || t.bpm > 400) return fail("tempo"); for (size_t i = 1; i < s.tempo.size(); i++) if (s.tempo[i].ramp && s.tempo[i].beat <= s.tempo[i - 1].beat) s.tempo[i].ramp = false;   // a ramp without length is a jump
  if (s.tempo[0].beat > 0) s.tempo.insert(s.tempo.begin(), {0, s.tempo[0].bpm, false});
  if (s.loopB > 0 && s.loopB <= s.loopA) return fail("loop");
  auto o = std::make_unique<Orchestra>(std::move(s)); if (!mark.empty() && !o->from(mark)) return fail("no mark " + mark); return o;
}
}  // namespace Gen
