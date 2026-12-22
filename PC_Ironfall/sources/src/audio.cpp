// Sound with miniaudio as the output device and a mixer of its own that follows the browser version's Web Audio graph:
//   effects, running sounds, announcer -> effect volume -> compressor --> output
//   music (mastered already) -> music volume ---------------------------> output
// The tunes are unpacked whole by a thread of their own and looped to the sample; the loop points lie in equal surroundings.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_ENCODING
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <numeric>
#include <random>
#include <thread>
#include <vector>
#include "core.h"
#include "gen_atlas.h"
#include "store.h"

namespace A {
int musicLvl = 8, sfxLvl = 8;
bool muted = false, voiceOn = true;
static const float VOICE = 1.8f;  // the announcer stands out above the effects
static const int SR = 48000;
static std::string dir;
static bool ok = false, offline = false;
static ma_device device;
static bool deviceOn = false;

/* ---------- compressor: DynamicsCompressorNode with Chrome's curve, knee, adaptive release and makeup gain ---------- */
static double db2lin(double d) { return std::pow(10.0, d / 20); }
static double lin2db(double l) { return l > 0 ? 20 * std::log10(l) : -1000; }
struct Compressor {
  double threshold, knee, ratio, attack, release;
  double linThr = 0, kneeThr = 0, kneeThrDb = 0, yKneeDb = 0, K = 1, slope = 1, makeup = 1;
  double detector = 1, gain = 1, maxAttackDb = -1, kA = 0, kB = 0, kC = 0, kD = 0, kE = 0, envRate = 1, scaledDesired = 1;
  std::vector<float> delay[2];
  size_t dpos = 0;
  int divPos = 0;
  Compressor(double t, double k, double r, double a, double rel) : threshold(t), knee(k), ratio(r), attack(a), release(rel) {
    linThr = db2lin(threshold); slope = 1 / ratio;
    auto kneeCurve = [&](double v, double k) { return v < linThr ? v : linThr + (1 - std::exp(-k * (v - linThr))) / k; };
    auto slopeAt = [&](double x, double k) { if (x < linThr) return 1.0; double x2 = x * 1.001; return (lin2db(kneeCurve(x2, k)) - lin2db(kneeCurve(x, k))) / (lin2db(x2) - lin2db(x)); };
    double x = db2lin(threshold + knee), mn = 0.1, mxk = 10000, kk = 5;
    for (int i = 0; i < 15; i++) { if (slopeAt(x, kk) < slope) mxk = kk; else mn = kk; kk = std::sqrt(mn * mxk); }
    K = kk; kneeThr = db2lin(threshold + knee); kneeThrDb = threshold + knee; yKneeDb = lin2db(kneeCurve(kneeThr, kk));
    makeup = std::pow(1 / curve(1), 0.6);
    // the adaptive release curve: a polynomial through four release zones
    double rf = release * SR, y1 = rf * 0.09, y2 = rf * 0.16, y3 = rf * 0.42, y4 = rf * 0.98;
    kA = 0.9999999999999998 * y1 + 1.8432219684323923e-16 * y2 - 1.9373394351676423e-16 * y3 + 8.824516011816245e-18 * y4;
    kB = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - 0.9141194204840429 * y3 + 0.1623677525612032 * y4;
    kC = 0.5334142869106424 * y1 - 1.272736789213631 * y2 + 0.9258856042207512 * y3 - 0.18656310191776226 * y4;
    kD = 0.08783463138207234 * y1 - 0.1694162967925622 * y2 + 0.08588057951595272 * y3 - 0.00429891410546283 * y4;
    kE = -0.042416883008123074 * y1 + 0.1115693827987602 * y2 - 0.09764676325265872 * y3 + 0.028494263462021576 * y4;
    for (auto& d : delay) d.assign((size_t)(0.006 * SR), 0.f);
  }
  double curve(double x) const { if (x < kneeThr) return x < linThr ? x : linThr + (1 - std::exp(-K * (x - linThr))) / K; return db2lin(yKneeDb + slope * (lin2db(x) - kneeThrDb)); }
  void process(float& l, float& r) {
    if (divPos == 0) {
      double desired = std::max(1e-9, std::min(1.0, detector));
      scaledDesired = std::asin(desired) / (0.5 * U::PI);
      double diffDb = lin2db(gain / scaledDesired);
      if (scaledDesired > gain) {
        maxAttackDb = -1;
        double x = 0.25 * (std::max(-12.0, std::min(0.0, std::isfinite(diffDb) ? diffDb : -1)) + 12), x2 = x * x;
        envRate = db2lin(5 / (kA + kB * x + kC * x2 + kD * x2 * x + kE * x2 * x2));
      } else {
        if (!std::isfinite(diffDb)) diffDb = 1;
        if (maxAttackDb == -1 || maxAttackDb < diffDb) maxAttackDb = diffDb;
        envRate = 1 - std::pow(0.25 / std::max(0.5, maxAttackDb), 1 / (std::max(0.001, attack) * SR));
      }
    }
    divPos = (divPos + 1) % 32;
    double in = std::max(std::fabs(l), std::fabs(r)), att = in <= 0.0001 ? 1 : curve(in) / in;
    if (att > detector) detector += (att - detector) * (db2lin(std::max(2.0, -lin2db(att)) / (0.0025 * SR)) - 1); else detector = att;
    detector = std::min(1.0, detector);
    if (envRate < 1) gain += (scaledDesired - gain) * envRate; else gain = std::min(1.0, gain * envRate);
    double total = makeup * std::sin(0.5 * U::PI * gain);
    float a = delay[0][dpos], b = delay[1][dpos];
    delay[0][dpos] = l; delay[1][dpos] = r;
    dpos = (dpos + 1) % delay[0].size();
    l = (float)(a * total); r = (float)(b * total);
  }
};

/* ---------- unpacking: MP3 -> samples at the rate of the mixer ---------- */
// changes the sampling rate with a windowed sinc filter
static std::vector<float> resample(const std::vector<float>& in, int ch, int from) {
  if (from == SR) return in;
  const int g = std::gcd(from, SR), L = SR / g, M = from / g, HALF = 16;
  const double cut = std::min(1.0, (double)SR / from) * 0.97;
  std::vector<float> tab((size_t)L * HALF * 2);
  for (int p = 0; p < L; p++) {
    double sum = 0;
    for (int k = 0; k < HALF * 2; k++) {
      double x = (k - HALF + 1) - (double)p / L, w = 0.5 + 0.5 * std::cos(U::PI * x / (HALF + 0.5)), v = x == 0 ? cut : std::sin(U::PI * x * cut) / (U::PI * x);
      sum += tab[(size_t)p * HALF * 2 + k] = (float)(std::fabs(x) > HALF + 0.5 ? 0 : v * w);
    }
    for (int k = 0; k < HALF * 2; k++) tab[(size_t)p * HALF * 2 + k] /= (float)sum;
  }
  const int64_t n = (int64_t)in.size() / ch, m = n * L / M;
  std::vector<float> out((size_t)m * ch);
  for (int64_t i = 0; i < m; i++) {
    const int64_t pos = i * M, base = pos / L;
    const float* t = &tab[(size_t)(pos % L) * HALF * 2];
    for (int c = 0; c < ch; c++) {
      float s = 0;
      for (int k = 0; k < HALF * 2; k++) { int64_t q = base + k - HALF + 1; if (q >= 0 && q < n) s += t[k] * in[(size_t)q * ch + c]; }
      out[(size_t)i * ch + c] = s;
    }
  }
  return out;
}
static bool decode(const std::string& file, std::vector<float>& out, int& ch) {
  size_t size = 0;
  void* data = SDL_LoadFile(file.c_str(), &size);
  if (!data) return false;
  ma_decoder_config cfg = ma_decoder_config_init(ma_format_f32, 0, 0);
  ma_decoder dec;
  bool good = false;
  if (ma_decoder_init_memory(data, size, &cfg, &dec) == MA_SUCCESS) {
    ma_format f; ma_uint32 c, sr;
    ma_decoder_get_data_format(&dec, &f, &c, &sr, nullptr, 0);
    std::vector<float> raw;
    std::vector<float> buf(4096 * c);
    ma_uint64 got = 0;
    while (ma_decoder_read_pcm_frames(&dec, buf.data(), 4096, &got) == MA_SUCCESS && got > 0) raw.insert(raw.end(), buf.begin(), buf.begin() + (size_t)got * c);
    ma_decoder_uninit(&dec);
    ch = (int)c;
    out = resample(raw, ch, (int)sr);
    good = !out.empty();
  }
  SDL_free(data);
  return good;
}

/* ---------- the mixer (everything below is shared with the audio thread and guarded by mx) ---------- */
static std::mutex mx;
struct Buf { std::vector<float> s; size_t to = 0; };  // mono; "to" is the end of a running sound
static std::map<std::string, std::shared_ptr<Buf>> bufs;
struct Voice { std::shared_ptr<Buf> b; double pos, rate; float g; };
static std::vector<Voice> voices;
static Voice announcer{nullptr, 0, 1, 0};
struct Loop { std::string name; std::shared_ptr<Buf> b; size_t pos = 0; double t = 0; float g = 0, v = 1; bool out = false; };
static std::vector<Loop> loops;
struct Track { std::vector<int16_t> s; int64_t n = 0, a = 0, b = 0; };  // stereo; loop from a to b
struct Song { std::string name; std::shared_ptr<Track> tr; int64_t pos = 0; double g = 1, fade = 0; bool once = false; };
static std::shared_ptr<Song> cur;
static std::vector<std::shared_ptr<Song>> old;
static double musicG = 0, sfxG = 0, masterG = 1, musicGoal = 0, sfxGoal = 0, masterGoal = 1;
static std::unique_ptr<Compressor> comp;
static std::mt19937 rng{std::random_device{}()};
static std::atomic<int64_t> frames{0};

static void mixFrames(float* out, int n) {
  std::lock_guard<std::mutex> l(mx);
  const double smooth = 1 - std::exp(-1.0 / (0.006 * SR));
  const float fade = (float)std::exp(-1.0 / (0.05 * SR));
  auto play = [](Voice& v) {
    const size_t p = (size_t)v.pos;
    const auto& s = v.b->s;
    if (p + 1 >= s.size()) return 0.f;
    const float f = (float)(v.pos - p);
    v.pos += v.rate;
    return (s[p] + (s[p + 1] - s[p]) * f) * v.g;
  };
  for (int i = 0; i < n; i++) {
    float fx = 0;
    for (auto& v : voices) fx += play(v);
    if (announcer.b) fx += play(announcer);
    for (auto& p : loops) { fx += p.b->s[p.pos] * p.g * p.v; if (++p.pos >= p.b->to) p.pos = 0; if (p.out) p.v *= fade; }
    float ml = 0, mr = 0;
    auto song = [&](Song& s) {
      if (!s.tr) return;
      if (s.pos >= s.tr->n) return;
      const int16_t* q = &s.tr->s[(size_t)s.pos * 2];
      ml += (float)(q[0] * s.g); mr += (float)(q[1] * s.g);
      if (++s.pos == s.tr->b && !s.once) s.pos = s.tr->a;
      if (s.fade > 0) s.g = std::max(0.0, s.g - s.fade);
    };
    if (cur) song(*cur);
    for (auto& o : old) song(*o);
    musicG += (musicGoal - musicG) * smooth; sfxG += (sfxGoal - sfxG) * smooth; masterG += (masterGoal - masterG) / (0.02 * SR);
    float L = fx * (float)(sfxG * masterG), R = L;
    comp->process(L, R);
    const float mg = (float)(musicG / 32768.0);
    out[i * 2] = (float)U::clamp(L + ml * mg, -1, 1); out[i * 2 + 1] = (float)U::clamp(R + mr * mg, -1, 1);
  }
  frames += n;
  voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.pos + 1 >= v.b->s.size(); }), voices.end());
  if (announcer.b && announcer.pos + 1 >= announcer.b->s.size()) announcer.b.reset();
  loops.erase(std::remove_if(loops.begin(), loops.end(), [](const Loop& p) { return p.out && p.v < 1e-3f; }), loops.end());
  old.erase(std::remove_if(old.begin(), old.end(), [](const std::shared_ptr<Song>& s) { return s->g <= 0; }), old.end());
}
static void callback(ma_device*, void* out, const void*, ma_uint32 n) { mixFrames((float*)out, (int)n); }

/* ---------- the loader thread ---------- */
static std::thread loader;
static std::condition_variable cv;
static std::mutex jm;
static std::deque<std::string> jobs;  // "sfx" or the name of a tune
static bool quitting = false;
static std::map<std::string, std::shared_ptr<Track>> tracks;  // (guarded by mx)
static std::list<std::string> order;                          // the tune used last stands at the end
static std::set<std::string> waiting;
static void touchTrack(const std::string& n) {
  order.remove(n); order.push_back(n);
  for (auto it = order.begin(); order.size() > 3 && it != order.end();) if (cur && *it == cur->name) ++it; else { tracks.erase(*it); it = order.erase(it); }
}
static std::shared_ptr<Track> loadTrack(const std::string& name) {
  std::vector<float> s;
  int ch = 2;
  if (!decode(dir + "/music/" + name + ".mp3", s, ch)) { std::fprintf(stderr, "tune missing: %s\n", name.c_str()); return nullptr; }
  auto t = std::make_shared<Track>();
  t->n = (int64_t)s.size() / ch;
  t->s.resize((size_t)t->n * 2);
  for (int64_t i = 0; i < t->n; i++) for (int c = 0; c < 2; c++) t->s[(size_t)i * 2 + c] = (int16_t)std::lround(U::clamp(s[(size_t)i * ch + (ch > 1 ? c : 0)], -1, 1) * 32767);
  t->b = -1;
  for (auto& l : GEN_LOOPS) if (name == l.n) { t->a = std::llround(l.a * SR); t->b = t->a + std::llround((l.b - l.a) * SR); }
  if (t->b > t->n) t->b = t->n;
  return t;
}
static std::vector<std::string> sfxNames;
static void loadSfx() {
  for (auto& file : sfxNames) {
    { std::lock_guard<std::mutex> l(jm); if (quitting) return; }
    const std::string n = file.substr(0, file.size() - 4);
    std::vector<float> s;
    int ch = 1;
    if (!decode(dir + "/sfx/" + file, s, ch)) { std::fprintf(stderr, "sound missing: %s\n", n.c_str()); continue; }
    auto b = std::make_shared<Buf>();
    const size_t m = s.size() / ch;
    b->s.resize(m);
    for (size_t i = 0; i < m; i++) { float v = 0; for (int c = 0; c < ch; c++) v += s[i * ch + c]; b->s[i] = v / ch; }
    b->to = m;
    if (file.back() == '3') {
      // MP3 puts silence (about 50 ms) in front of and behind every sound: finds the first and the last sound
      float pk = 0;
      for (size_t i = 0; i < m; i += 4) pk = std::max(pk, std::fabs(b->s[i]));
      size_t a = 0, z = m - 1;
      while (a < m && std::fabs(b->s[a]) < pk * 0.012f) a++;
      while (z > a && std::fabs(b->s[z]) < pk * 0.004f) z--;
      a = a > (size_t)(0.001 * SR) ? a - (size_t)(0.001 * SR) : 0;
      if (a < m) { b->s.erase(b->s.begin(), b->s.begin() + (long)a); b->to = z + 1 - a; }
    }
    std::lock_guard<std::mutex> l(mx);
    bufs[n] = b;
  }
}
static void doJob(const std::string& j) {
  if (j == "sfx") { loadSfx(); return; }
  auto t = loadTrack(j);
  std::lock_guard<std::mutex> l(mx);
  waiting.erase(j);
  if (!t) { t = std::make_shared<Track>(); }
  tracks[j] = t; touchTrack(j);
  if (cur && cur->name == j && !cur->tr) cur->tr = t;
}
static void loaderMain() {
  for (;;) {
    std::string j;
    { std::unique_lock<std::mutex> l(jm); cv.wait(l, [] { return quitting || !jobs.empty(); }); if (quitting) return; j = jobs.front(); jobs.pop_front(); }
    doJob(j);
  }
}
static void enqueue(const std::string& j, bool first = false) { if (offline) { doJob(j); return; } { std::lock_guard<std::mutex> l(jm); if (first) jobs.push_front(j); else jobs.push_back(j); } cv.notify_all(); }

/* ---------- volume ---------- */
static void vols() { std::lock_guard<std::mutex> l(mx); musicGoal = muted ? 0 : musicLvl / 8.0 * 0.9; sfxGoal = sfxLvl * 0.5 / 8; masterGoal = muted ? 0 : 1; }
void setMusicLvl(int n) { musicLvl = n; Store::set("musicLvl", (double)n); vols(); }
void setSfxLvl(int n) { sfxLvl = n; Store::set("sfxLvl", (double)n); vols(); }
bool toggleMute() { muted = !muted; vols(); return muted; }
bool ready() { return ok; }

/* ---------- effects ---------- */
struct M { const char* sample; double rate, gain; };
// name: recording, speed, loudness; the names that are missing here were made by the game's own synthesizer and are played as they are
static const std::map<std::string, M> MAP = {
  {"spread", {"spread", 1, 0.3}}, {"laser", {"laser", 1, 0.32}}, {"bounce", {"bounce", 1, 0.3}}, {"flame", {"flame", 1, 0.26}}, {"homing", {"missile", 1.25, 0.28}}, {"line", {"line", 1, 0.95}}, {"gyro", {"gyro", 1, 0.55}},
  {"hit", {"hit", 1, 0.25}}, {"clang", {"clang", 1, 0.2}}, {"eshot", {"eshot", 1, 0.3}}, {"eshot2", {"eshot2", 1, 0.32}}, {"missile", {"missile", 1, 0.4}}, {"mine", {"mine", 1, 0.45}}, {"zap", {"zap", 1, 0.32}}, {"charge", {"charge", 1, 0.55}},
  {"boom", {"boom", 1.05, 0.5}}, {"kill", {"boom", 1.05, 0.95}}, {"boomBig", {"boomBig", 1, 1.15}}, {"boomHuge", {"boomHuge", 1, 1.12}}, {"crumble", {"crumble", 1, 0.45}}, {"splash", {"splash", 1, 0.5}}, {"gate", {"gate", 1, 0.8}}, {"switch", {"blockOpen", 1.2, 0.5}}, {"crack", {"crumble", 1.7, 0.2}},
  {"stomp", {"stomp", 1, 0.9}}, {"crusher", {"crusher", 1, 0.55}}, {"portal", {"portal", 1, 0.8}}, {"roar", {"roar", 1, 0.9}}, {"alarm", {"alarm", 1, 0.55}},
  {"playerHit", {"playerHit", 1, 0.7}}, {"playerDie", {"playerDie", 1, 0.9}}, {"power", {"power", 1, 0.55}}, {"pickup", {"pickup", 1, 0.45}}, {"energy", {"power", 1.2, 0.45}}, {"shield", {"power", 0.85, 0.5}}, {"extra", {"extra", 1, 0.6}},
  {"bubble", {"bubble", 1, 0.5}}, {"shock", {"shock", 1, 0.5}}, {"torpedo", {"torpedo", 1, 0.55}}, {"growl", {"growl", 1, 0.55}}, {"line2", {"missile", 1.5, 0.4}},
  {"diamond", {"diamond", 1, 0.26}}, {"blockOpen", {"blockOpen", 1, 0.5}}, {"checkpoint", {"checkpoint", 1, 0.6}},
};
// the shortest pause between two of the same sound
static const std::map<std::string, double> GAP = {{"spread", 0.05}, {"laser", 0.05}, {"bounce", 0.06}, {"flame", 0.06}, {"homing", 0.12}, {"beam", 0.075}, {"hit", 0.04}, {"clang", 0.06}, {"eshot", 0.06}, {"eshot2", 0.08}, {"boom", 0.05}, {"kill", 0.05}, {"diamond", 0.035}, {"block", 0.06}, {"mine", 0.1}, {"land", 0.12}, {"sizzle", 0.2}, {"tick", 0.2}};
static std::map<std::string, double> last;
static double now() { return offline ? frames / (double)SR : SDL_GetTicks() / 1000.0; }
static double detune() { if (offline) return 1; return 0.97 + std::uniform_real_distribution<double>(0, 0.06)(rng); }
void sfx(const std::string& name) {
  if (!ok || muted) return;
  const double t = now();
  auto ga = GAP.find(name);
  auto la = last.find(name);
  if (la != last.end() && t - la->second < (ga == GAP.end() ? 0.025 : ga->second)) return;
  last[name] = t;
  if (name == "beam") { loop("beam", true); return; }
  auto it = MAP.find(name);
  const M m = it == MAP.end() ? M{name.c_str(), 1, 1} : it->second;
  std::lock_guard<std::mutex> l(mx);
  auto b = bufs.find(m.sample);
  if (b == bufs.end()) return;
  if (voices.size() >= 64) voices.erase(voices.begin());
  voices.push_back({b->second, 0, it == MAP.end() ? 1 : m.rate * detune(), (float)m.gain});
}
void loop(const char* name, bool on) {
  if (!ok) return;
  std::lock_guard<std::mutex> l(mx);
  for (auto& p : loops) if (!p.out && p.name == name) { p.t = on ? now() : -1; return; }
  if (!on) return;
  auto b = bufs.find(name);
  if (b == bufs.end()) return;
  Loop p; p.name = name; p.b = b->second; p.t = now(); p.g = p.name == "jet" ? 0.3f : 0.5f;
  loops.push_back(p);
}
static void loopWatch() { const double t = now(); std::lock_guard<std::mutex> l(mx); for (auto& p : loops) if (t - p.t > 0.18) p.out = true; }

/* ---------- the announcer ---------- */
void setVoice(bool on) { voiceOn = on; Store::setBool("voice", on); }
void say(const std::string& key, double gapMs, bool force) {
  static double at = -1e9;
  if (!ok || !voiceOn || muted) return;
  const double t = now();
  if (!force && (t - at) * 1000 < (gapMs ? gapMs : 700)) return;
  at = t;
  std::lock_guard<std::mutex> l(mx);
  auto b = bufs.find(key);
  if (b != bufs.end()) announcer = {b->second, 0, detune(), VOICE};
}

/* ---------- music ---------- */
bool prepared(const std::string& name) { std::lock_guard<std::mutex> l(mx); return !ok || tracks.count(name); }
static bool wantTrack(const std::string& name) {  // true if it has to be unpacked first
  std::lock_guard<std::mutex> l(mx);
  if (tracks.count(name)) { touchTrack(name); return false; }
  return waiting.insert(name).second;
}
void prepare(const std::string& name) { if (ok && wantTrack(name)) enqueue(name); }
void stopMusic(double fade) {
  std::lock_guard<std::mutex> l(mx);
  if (!cur) return;
  if (cur->tr) { cur->fade = 1.0 / (std::max(0.01, fade) * SR); old.push_back(cur); }
  cur.reset();
}
static void start(const std::string& name, bool once) {
  stopMusic();
  auto s = std::make_shared<Song>();
  s->name = name; s->once = once;
  { std::lock_guard<std::mutex> l(mx); cur = s; auto t = tracks.find(name); if (t != tracks.end()) { s->tr = t->second; touchTrack(name); return; } if (!ok || !waiting.insert(name).second) return; }
  enqueue(name, true);
}
void playSong(const std::string& name) {
  { std::lock_guard<std::mutex> l(mx); if (cur && !cur->once && cur->name == name) return; }
  start(name, false);
}
void jingle(const std::string& name) { start(name, true); }

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicLvl = (int)U::clamp(Store::getNum("musicLvl", 8), 0, 10); sfxLvl = (int)U::clamp(Store::getNum("sfxLvl", 8), 0, 10); voiceOn = Store::getBool("voice", true);
  comp = std::make_unique<Compressor>(-12, 30, 4, 0.004, 0.2);
  int n = 0;
  char** files = SDL_GlobDirectory((dir + "/sfx").c_str(), "*", 0, &n);
  for (int i = 0; i < n; i++) { const std::string f = files[i]; if (f.size() > 4) sfxNames.push_back(f); }
  SDL_free(files);
  offline = SDL_getenv("IF_AUDIO_WAV") != nullptr;
  vols();
  musicG = musicGoal; sfxG = sfxGoal;
  if (!offline) {
    // (no lock is held here: some sound systems already ask for the first samples while the device starts)
    ma_device_config dc = ma_device_config_init(ma_device_type_playback);
    dc.playback.format = ma_format_f32; dc.playback.channels = 2; dc.sampleRate = SR; dc.dataCallback = callback; dc.pUserData = nullptr; dc.pulse.pStreamNamePlayback = "Ironfall";
    if (ma_device_init(nullptr, &dc, &device) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
    deviceOn = true;
    if (ma_device_start(&device) != MA_SUCCESS) { ma_device_uninit(&device); deviceOn = false; std::fprintf(stderr, "audio device does not start\n"); return false; }
    loader = std::thread(loaderMain);
  }
  ok = true;
  // the tune asked for before the sound was ready comes first, then the effects
  std::string want;
  { std::lock_guard<std::mutex> l(mx); if (cur && !cur->tr) { want = cur->name; waiting.insert(want); } }
  if (!want.empty()) enqueue(want);
  enqueue("sfx");
  return true;
}
void shutdown() {
  if (deviceOn) { ma_device_uninit(&device); deviceOn = false; }
  { std::lock_guard<std::mutex> l(jm); quitting = true; }
  cv.notify_all();
  if (loader.joinable()) loader.join();
  ok = false;
}
// once per picture: running sounds nobody asks for any more fade out. Test runs: renders the sound of a stretch of time into a WAV file (IF_AUDIO_WAV)
void pump(double dt, bool end) {
  loopWatch();
  static std::vector<float> all;
  static double acc = 0;
  if (!offline) return;
  acc += dt * SR;
  const int n = (int)acc;
  acc -= n;
  const size_t at = all.size();
  all.resize(at + (size_t)n * 2);
  mixFrames(&all[at], n);
  if (!end) return;
  FILE* f = std::fopen(SDL_getenv("IF_AUDIO_WAV"), "wb");
  if (!f) return;
  const uint32_t bytes = (uint32_t)(all.size() * 4), riff = 36 + bytes, sixteen = 16, sr = SR, br = SR * 8;
  const uint16_t fmt = 3, ch = 2, ba = 8, bits = 32;
  std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&sixteen, 4, 1, f); std::fwrite(&fmt, 2, 1, f); std::fwrite(&ch, 2, 1, f); std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
  std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f); std::fwrite(all.data(), 4, all.size(), f);
  std::fclose(f);
}
}  // namespace A
