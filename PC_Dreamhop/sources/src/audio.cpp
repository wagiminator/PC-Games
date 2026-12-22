// Sound with miniaudio as the output device and a mixer of its own that follows the browser version's Web Audio graph:
//   effects, steady sounds -> effect volume -----------------------------> master -> limiter -> output
//   story teller -> compressor (quiet and loud words come closer) -> 1.5 -> effect volume
//   music -> music volume -> step back while the story teller speaks ----> master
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
double musicVol = 0.7, sfxVol = 0.8;
bool muted = false;
static const double VOICE = 1.5;  // loudness of the story teller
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
struct Buf { std::vector<float> s; };  // mono
static std::map<std::string, std::shared_ptr<Buf>> bufs;
struct Voice { std::shared_ptr<Buf> b; double pos, rate; float g; };
static std::vector<Voice> voices;
struct Track { std::vector<int16_t> s; int64_t n = 0, a = 0, b = 0; };  // stereo; loop from a to b
struct Song { std::string name; std::shared_ptr<Track> tr; int64_t pos = 0; double g = 1, fade = 0; bool out = false; };
static std::shared_ptr<Song> cur;
static std::vector<std::shared_ptr<Song>> old;
struct Teller { std::shared_ptr<Buf> b; int64_t pos = 0; double g = 1, fade = 0; } teller;
static double backV = 1, backT = 1, backK = 0.35;  // the music's step back: value, aim, time constant
static double musicG = 0, sfxG = 0, musicGoal = 0, sfxGoal = 0;
static double ambG = 0, ambGoal = 0, ambF = 900, ambFGoal = 900, z1 = 0, z2 = 0;
static size_t noisePos = 0;
static std::vector<float> noise;
static std::unique_ptr<Compressor> limiter, sayComp;
static bool duck = false;
static std::atomic<int64_t> frames{0};

static void mixFrames(float* out, int n) {
  std::lock_guard<std::mutex> l(mx);
  const double smooth = 1 - std::exp(-1.0 / (0.006 * SR));
  double b0 = 0, a1 = 0, a2 = 0;
  for (int i = 0; i < n; i++) {
    if ((i & 63) == 0) {  // steady sounds: noise through a band filter, its middle glides
      ambF += (ambFGoal - ambF) * (1 - std::exp(-64.0 / (0.2 * SR)));
      const double w = 2 * U::PI * ambF / SR, al = std::sin(w) / (2 * 0.8), A0 = 1 + al;
      b0 = al / A0; a1 = -2 * std::cos(w) / A0; a2 = (1 - al) / A0;
    }
    float fx = 0;
    for (auto& v : voices) {
      const size_t p = (size_t)v.pos;
      const auto& s = v.b->s;
      if (p + 1 >= s.size()) continue;
      const float f = (float)(v.pos - p);
      fx += (s[p] + (s[p + 1] - s[p]) * f) * v.g;
      v.pos += v.rate;
    }
    ambG += (ambGoal - ambG) / (0.25 * SR);
    if (ambG > 1e-5) {
      const double x = noise[noisePos], y = b0 * x + z1;
      z1 = -a1 * y + z2; z2 = -b0 * x - a2 * y;
      fx += (float)(y * ambG);
      if (++noisePos >= noise.size()) noisePos = 0;
    }
    float sl = 0, sr = 0;
    if (teller.b) {
      if (teller.pos < (int64_t)teller.b->s.size()) { sl = sr = (float)(teller.b->s[(size_t)teller.pos++] * teller.g); if (teller.fade > 0) { teller.g -= teller.fade; if (teller.g <= 0) teller.b.reset(); } }
      else { teller.b.reset(); backT = 1; backK = 0.35; }
    }
    sayComp->process(sl, sr);
    float ml = 0, mr = 0;
    auto song = [&](Song& s) {
      if (!s.tr) return;
      if (s.pos >= s.tr->n) return;
      const int16_t* q = &s.tr->s[(size_t)s.pos * 2];
      ml += (float)(q[0] * s.g); mr += (float)(q[1] * s.g);
      if (++s.pos == s.tr->b) s.pos = s.tr->a;
      if (s.fade > 0) s.g = std::max(0.0, s.g - s.fade);
    };
    if (cur) song(*cur);
    for (auto& o : old) song(*o);
    musicG += (musicGoal - musicG) * smooth; sfxG += (sfxGoal - sfxG) * smooth; backV += (backT - backV) / (backK * SR);
    const float mg = (float)(musicG * backV / 32768.0), sg = (float)sfxG;
    float L = ml * mg + (fx + sl * (float)VOICE) * sg, R = mr * mg + (fx + sr * (float)VOICE) * sg;
    limiter->process(L, R);
    out[i * 2] = L; out[i * 2 + 1] = R;
  }
  frames += n;
  voices.erase(std::remove_if(voices.begin(), voices.end(), [](const Voice& v) { return v.pos + 1 >= v.b->s.size(); }), voices.end());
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
  for (auto& n : sfxNames) {
    { std::lock_guard<std::mutex> l(jm); if (quitting) return; }
    std::vector<float> s;
    int ch = 1;
    if (!decode(dir + "/sfx/" + n + ".mp3", s, ch)) { std::fprintf(stderr, "sound missing: %s\n", n.c_str()); continue; }
    auto b = std::make_shared<Buf>();
    const size_t m = s.size() / ch;
    b->s.resize(m);
    for (size_t i = 0; i < m; i++) { float v = 0; for (int c = 0; c < ch; c++) v += s[i * ch + c]; b->s[i] = v / ch; }
    // MP3 puts some silence in front of every sound (about 35 ms): without it a jump sounds when it happens
    size_t i0 = 0;
    while (i0 < m && std::fabs(b->s[i0]) < 0.004f) i0++;
    i0 = i0 > (size_t)(0.002 * SR) ? i0 - (size_t)(0.002 * SR) : 0;
    if (i0 < m) b->s.erase(b->s.begin(), b->s.begin() + (long)i0);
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
static void vols() { std::lock_guard<std::mutex> l(mx); const double m = muted ? 0 : 1; musicGoal = m * musicVol * (duck ? 0.45 : 0.85); sfxGoal = m * sfxVol * 1.1; }
void setMusicVol(double v) { musicVol = v; Store::set("musicVol", v); vols(); }
void setSfxVol(double v) { sfxVol = v; Store::set("sfxVol", v); vols(); }
void toggleMute() { muted = !muted; Store::setBool("muted", muted); vols(); }
void setDuck(bool d) { if (duck != d) { duck = d; vols(); } }
bool ready() { return ok; }

/* ---------- effects ---------- */
struct M { const char* sample; double rate, vol, gap; };
// name: sample, pitch, volume, shortest pause between two of them
static const std::map<std::string, M> MAP = {
  {"jackbox", {"clock", 1.5, 0.6, 0}}, {"heart", {"life", 1.2, 0.8, 0}}, {"clink", {"bump", 1.9, 0.7, 0}}, {"hit", {"stomp", 1.5, 0.6, 0.05}}, {"load", {"bump", 0.8, 0.9, 0}}, {"lift", {"spring", 0.7, 0.6, 0}}, {"rumble", {"roll", 1, 1, 0}}, {"crack", {"crumble", 1.3, 0.9, 0}}, {"throw", {"whoosh", 1.5, 0.7, 0}}, {"spit", {"pop", 1.3, 0.7, 0}},
  {"pop2", {"pop", 1.6, 0.7, 0}}, {"drip", {"gem", 0.55, 0.12, 0}}, {"cartjump", {"jump", 0.8, 1, 0}}, {"pound", {"whoosh", 1.25, 0.9, 0}}, {"bonk", {"bump", 0.85, 0.8, 0}}, {"sprout", {"vine", 1.5, 0.7, 0}}, {"kick", {"bump", 1.4, 1, 0}}, {"dark", {"glow", 0.55, 0.6, 0}},
  {"tick", {"move", 0.8, 0.5, 0}}, {"bossin", {"laugh", 0.8, 1, 0}}, {"back", {"move", 0.7, 1, 0}}, {"jump", {"jump", 1, 0.55, 0}}, {"land", {"land", 1, 0.4, 0.1}}, {"gem", {"gem", 1, 0.45, 0.04}}, {"thud", {"thud", 1, 0.8, 0.1}}, {"shoot", {"shoot", 1, 0.4, 0.06}}, {"crumble", {"crumble", 1, 0.6, 0.12}}, {"brick", {"brick", 1, 0.7, 0.05}}, {"pop", {"pop", 1, 0.7, 0.05}},
  {"uhoh", {"v_uhoh", 1, 0.9, 0}}, {"yippee", {"v_yippee", 1, 0.9, 0}}, {"wheee", {"v_wheee", 1, 0.8, 0}}, {"here", {"v_here", 1, 0.9, 0}}, {"thunder", {"thunder", 1, 0.8, 0.2}}, {"move", {"move", 1, 0.7, 0}}, {"squeal", {"squeal", 0.7, 0.8, 0}},
};
static std::map<std::string, double> last;
static double now() { return offline ? frames / (double)SR : SDL_GetTicks() / 1000.0; }
static std::mt19937 rng{std::random_device{}()};
void sfx(const std::string& name, double vol) {
  if (!ok) return;
  auto it = MAP.find(name);
  const M m = it == MAP.end() ? M{name.c_str(), 1, 0.8, 0} : it->second;
  const double t = now();
  auto la = last.find(name);
  if (la != last.end() && t - la->second < (m.gap ? m.gap : 0.03)) return;
  std::lock_guard<std::mutex> l(mx);
  auto b = bufs.find(m.sample);
  if (b == bufs.end()) return;
  last[name] = t;
  if (voices.size() >= 64) voices.erase(voices.begin());
  voices.push_back({b->second, 0, m.rate * (m.sample[0] == 'v' ? 1 : 0.97 + std::uniform_real_distribution<double>(0, 0.06)(rng)), (float)(m.vol * vol)});
}

/* ---------- the story teller ---------- */
static void hushLocked() { if (!teller.b) return; teller.fade = 1.0 / (0.25 * SR); backT = 1; backK = 0.35; }
void hush() { std::lock_guard<std::mutex> l(mx); hushLocked(); }
void speak(const std::string& name) {
  std::lock_guard<std::mutex> l(mx);
  hushLocked();
  auto b = bufs.find(name);
  if (!ok || b == bufs.end()) return;
  teller = Teller{b->second, 0, 1, 0};
  backT = 0.5; backK = 0.12;
}
bool speaking() { std::lock_guard<std::mutex> l(mx); return teller.b && teller.fade == 0; }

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
void playSong(const std::string& name) {
  { std::lock_guard<std::mutex> l(mx); if (cur && cur->name == name) return; }
  stopMusic(0.35);
  auto s = std::make_shared<Song>();
  s->name = name;
  { std::lock_guard<std::mutex> l(mx); cur = s; auto t = tracks.find(name); if (t != tracks.end()) { s->tr = t->second; touchTrack(name); return; } if (!ok || !waiting.insert(name).second) return; }
  enqueue(name, true);
}
void ambient(const char* kind, double level) {
  std::lock_guard<std::mutex> l(mx);
  const std::string k = kind ? kind : "";
  ambFGoal = k == "wind" ? 500 + std::sin(frames / (double)SR * 1.3) * 200 : k == "deep" ? 160 : 900;
  ambGoal = kind ? level : 0;
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicVol = U::clamp(Store::getNum("musicVol", 0.7), 0, 1); sfxVol = U::clamp(Store::getNum("sfxVol", 0.8), 0, 1); muted = Store::getBool("muted", false);
  limiter = std::make_unique<Compressor>(-8, 30, 8, 0.003, 0.18);
  sayComp = std::make_unique<Compressor>(-26, 12, 3.5, 0.004, 0.16);
  noise.resize(SR * 2);
  { std::uniform_real_distribution<float> u(-1, 1); for (auto& v : noise) v = u(rng); }
  int n = 0;
  char** files = SDL_GlobDirectory((dir + "/sfx").c_str(), "*.mp3", 0, &n);
  for (int i = 0; i < n; i++) { std::string f = files[i]; sfxNames.push_back(f.substr(0, f.size() - 4)); }
  SDL_free(files);
  offline = SDL_getenv("DH_AUDIO_WAV") != nullptr;
  vols();
  musicG = musicGoal; sfxG = sfxGoal;
  if (!offline) {
    // (no lock is held here: some sound systems already ask for the first samples while the device starts)
    ma_device_config dc = ma_device_config_init(ma_device_type_playback);
    dc.playback.format = ma_format_f32; dc.playback.channels = 2; dc.sampleRate = SR; dc.dataCallback = callback; dc.pUserData = nullptr; dc.pulse.pStreamNamePlayback = "Dreamhop";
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
// test runs: renders the sound of a stretch of time into a WAV file (DH_AUDIO_WAV)
void pump(double dt, bool end) {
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
  FILE* f = std::fopen(SDL_getenv("DH_AUDIO_WAV"), "wb");
  if (!f) return;
  const uint32_t bytes = (uint32_t)(all.size() * 4), riff = 36 + bytes, sixteen = 16, sr = SR, br = SR * 8;
  const uint16_t fmt = 3, ch = 2, ba = 8, bits = 32;
  std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&sixteen, 4, 1, f); std::fwrite(&fmt, 2, 1, f); std::fwrite(&ch, 2, 1, f); std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
  std::fwrite("data", 1, 4, f); std::fwrite(&bytes, 4, 1, f); std::fwrite(all.data(), 4, all.size(), f);
  std::fclose(f);
}
}  // namespace A
