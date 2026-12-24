// LOW END: the real bass. The capture callback writes into a ring buffer; the audio callback reads it back for
// monitoring (through the effects chain); the main thread analyses it: note onsets where the signal jumps above
// everything of the last period (so the slow wave of a low string does not count as a new note), pitch with the
// YIN algorithm on a copy decimated to 12 kHz (the lowest string, B0 at 31 Hz, still fits two periods).
#include "bassin.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include "audio.h"
#include "band.h"
#include "core.h"
#include "miniaudio.h"
#include "store.h"

namespace BassIn {
float monitor = 0.8f;
double offsetFrames = 0;

namespace {
const int RATE = Band::RATE;
const int RING = 1 << 18;
float ring[RING];
std::atomic<int64_t> written{0};
// output frame minus captured frames: how the two timelines lie to each other. Callbacks may come late or in bursts,
// never early, so the smallest value of the last one to two seconds is the true one.
std::atomic<int64_t> shift{0};
int64_t shiftCur = INT64_MAX, shiftPrev = INT64_MAX, shiftFrames = 0;   // callback thread
std::atomic<bool> shiftReset{true};
void mapTime(int64_t output, int64_t captured, int n) {
  if (shiftReset.exchange(false)) { shiftCur = shiftPrev = INT64_MAX; shiftFrames = 0; }
  shiftCur = std::min(shiftCur, output - captured);
  shift.store(std::min(shiftCur, shiftPrev));
  if ((shiftFrames += n) >= Band::RATE) { shiftPrev = shiftCur; shiftCur = INT64_MAX; shiftFrames = 0; }
}
int64_t monRead = 0;
int64_t analysed = 0;
bool ctxOk = false, devOk = false;
std::atomic<bool> fakeMode{false};
ma_context ctx;
ma_device dev;
ma_device_info* infos = nullptr; ma_uint32 nInfos = 0;
int devIndex = -1; std::string devName;

// test input: synthesized plucks, one string (a new note stops the one before)
std::mutex fakeMx;
struct FakeVoice { double startOut; int midi; };
std::vector<FakeVoice> fakes;
std::vector<float> fakeSample[128];

// analysis
struct BQ { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void lp(double f) { double w = 2 * 3.14159265 * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * 0.707), a0 = 1 + al; b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; z1 = z2 = 0; }
  void hp(double f) { double w = 2 * 3.14159265 * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * 0.707), a0 = 1 + al; b0 = (1 + c) / 2 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0; z1 = z2 = 0; }
  float run(float x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float)y; } };
BQ dec1, dec2, hpf;
const int DEC = 4, DRATE = RATE / DEC, DEC_KEEP = 8192;
std::vector<float> decBuf;            // decimated samples, the last DEC_KEEP
int64_t decStart = -1;                // decimated index of decBuf[0] (capture index / DEC)
// onsets
const int HOP = 64;                   // 1.33 ms
const int REF_FROM = 47, REF_TO = 20; // reference window: 63 … 27 ms ago, longer than one period of B0
float GATE = 0.008f;                  // follows the noise of the input: a quiet cable is heard as well
const float JUMP = 1.5f;
std::deque<float> hopMax, hopHF;      // peak of each hop: whole signal, above 500 Hz (the click of a pluck)
float curHop = 0, curHF = 0; int hopN = 0; float ref = 1, refHF = 1;
const float JUMP_HF = 2.5f;
std::deque<float> floors; float floorNow = 1; int floorN = 0;   // the quietest moments of the last seconds
int64_t lastOnset = -1000000;
// A note plucked again while the string still rings is as loud as before. But a ringing string repeats itself period by
// period, and a new pluck breaks that: watch how well the signal matches itself one period ago.
struct Again {
  double period = 0;                  // of the ringing note, in decimated samples (0: none)
  int age = 0;                        // hops since the period was last confirmed
  int steady = 0;                     // hops the signal has been repeating itself
  int64_t rise = -1;                  // the mismatch began to grow here
  bool broken = false; int64_t at = 0; int hops = 0;   // the repetition broke here, and hops since then
  double sum = 0;                     // of the mismatch since then
  float before = 0, low = 1e9f;       // level before, and the lowest since
  std::deque<float> peaks;            // peak of each hop, decimated signal
  int64_t next = -1;                  // the next hop to look at (decimated index)
  int count = 0;
  void restart() { period = 0; age = steady = hops = 0; broken = false; rise = -1; }
} again;
std::deque<int64_t> pending;          // onsets waiting for enough samples for the pitch
std::deque<Note> notes;
float lvl = 0, curPitch = 0, smoothPitch = 0;

void resetAnalysis() {
  analysed = written.load();
  decBuf.clear(); decStart = -1; dec1.lp(2400); dec2.lp(2400);
  hopMax.clear(); hopHF.clear(); curHop = 0; curHF = 0; hopN = 0; ref = 1; refHF = 1; hpf.hp(500);
  lastOnset = -1000000; pending.clear(); notes.clear();
  again = Again(); floors.clear(); floorNow = 1; floorN = 0; GATE = 0.008f;
  lvl = 0; curPitch = 0; smoothPitch = 0;
}

double heardOf(int64_t c) {
  return (double)(shift.load() + c) - A::latencyFrames() - offsetFrames;
}

// YIN on decBuf from decimated index d0 over W samples; returns MIDI (0: none), cl = clarity 0..1
float pitchAt(int64_t d0, int W, float& cl) {
  cl = 0;
  int tmin = DRATE / 420, tmax = DRATE / 29;
  int64_t i0 = d0 - decStart;
  if (i0 < 0 || i0 + W + tmax + 1 > (int64_t)decBuf.size()) return 0;
  const float* x = decBuf.data() + i0;
  static std::vector<float> d; d.assign(tmax + 2, 0.f);
  double run = 0;
  d[0] = 1;
  for (int t = 1; t <= tmax + 1; t++) {
    double s = 0;
    for (int i = 0; i < W; i++) { float e = x[i] - x[i + t]; s += e * e; }
    run += s;
    d[t] = run > 0 ? (float)(s * t / run) : 1.f;
  }
  int best = -1;
  for (int t = tmin; t <= tmax; t++)
    if (d[t] < 0.15f) { while (t + 1 <= tmax && d[t + 1] < d[t]) t++; best = t; break; }
  if (best < 0) {   // no clear dip: the deepest one, if it is good enough
    float m = 1e9f;
    for (int t = tmin; t <= tmax; t++) if (d[t] < m) { m = d[t]; best = t; }
    if (m > 0.35f) return 0;
  }
  double tau = best;
  if (best > tmin && best < tmax) {
    double a = d[best - 1], b = d[best], c = d[best + 1], den = a - 2 * b + c;
    if (den > 1e-9) tau += 0.5 * (a - c) / den;
  }
  cl = std::clamp(1.f - d[best], 0.f, 1.f);
  double f = (double)DRATE / tau;
  return (float)(69 + 12 * std::log2(f / 440.0));
}

void newOnset(int64_t c) {
  if (c - lastOnset > RATE * 0.07) { lastOnset = c; pending.push_back(c); }
  // the same pluck, now known to have begun earlier
  else if (c < lastOnset && lastOnset - c < RATE * 0.035 && !pending.empty() && pending.back() == lastOnset) pending.back() = lastOnset = c;
}

void lookAgain() {
  Again& g = again;
  const int H = HOP / DEC;            // 16 decimated samples: 1.33 ms
  const int64_t end = decStart + (int64_t)decBuf.size();
  if (g.next < decStart + 2 * DRATE / 29) g.next = decStart + 2 * DRATE / 29;
  for (; g.next + H <= end; g.next += H) {
    const float* x = decBuf.data() + (g.next - decStart);
    float pk = 0; for (int i = 0; i < H; i++) pk = std::max(pk, std::fabs(x[i]));
    g.peaks.push_back(pk); if (g.peaks.size() > 48) g.peaks.pop_front();
    // the period of what rings now, from the last 60 ms
    if (++g.count % 6 == 0 && !g.broken) {
      const int W = 360; float cl = 0, m = 0;
      int64_t d0 = g.next + H - (W + DRATE / 29 + 2);
      if (d0 >= decStart && pk > 0) m = pitchAt(d0, W, cl);
      if (m > 20 && cl > 0.8f) { g.period = DRATE / (440.0 * std::pow(2.0, (m - 69) / 12.0)); g.age = 0; }
    }
    if (++g.age > 40) { g.period = 0; g.steady = 0; }
    // difference to one period ago, over 5 ms, against the level of a whole period
    // (the best of a few near periods: strings are not exactly periodic and the pitch moves a little)
    double ratio = 0, level = 0;
    if (g.period > 0) {
      const int N = 64;
      double all = 0, best = 1e18; const int T0 = (int)g.period;
      for (int q = -4; q <= 4; q++) {
        double pd = g.period + q * 0.5; int T = (int)pd; float fr = (float)(pd - T); double diff = 0;
        for (int i = H - N; i < H; i++) diff += std::fabs(x[i] - (x[i - T] * (1 - fr) + x[i - T - 1] * fr));
        best = std::min(best, diff);
      }
      for (int i = H - N - T0; i < H - N; i++) all += std::fabs(x[i]);
      level = all / T0; ratio = (best / N) / (level + 1e-6);
    }
    if (g.broken) {
      g.hops++; g.sum += ratio;
      float last3 = 0; for (size_t k = g.peaks.size() < 4 ? 0 : g.peaks.size() - 4; k < g.peaks.size(); k++) last3 = std::max(last3, g.peaks[k]);
      bool dip = g.low < 0.35f * g.before;
      if (dip && pk > GATE * 0.4f && pk > 2.5f * g.low && pk > 0.15f * g.before) {   // silenced by the finger, then plucked
        newOnset(g.next * DEC); g.restart();
        continue;
      }
      g.low = std::min(g.low, last3);
      if (!dip && g.hops == 9) {      // no pause at all: the string was plucked where the repetition broke
        float now = 0; for (size_t k = g.peaks.size() - 9; k < g.peaks.size(); k++) now = std::max(now, g.peaks[k]);
        if (g.sum > 0.5 * 9 && now > 0.6f * g.before && g.low >= 0.35f * g.before) { newOnset(g.at * DEC); g.restart(); continue; }
      }
      if (g.hops > 60) g.restart();   // just let go
      continue;
    }
    if (g.period <= 0) continue;
    if (level < GATE * 0.15) { g.steady = 0; continue; }
    if (ratio < 0.3) g.rise = -1; else if (g.rise < 0) g.rise = g.next;
    if (ratio < 0.45) { g.steady++; continue; }
    if (g.steady > 12 && ratio > 0.6) {
      g.broken = true; g.sum = 0; g.at = g.next - g.rise < 24 * H ? g.rise : g.next; g.hops = 0; g.low = 1e9f; g.before = 0;
      for (size_t k = 0; k + 3 < g.peaks.size(); k++) g.before = std::max(g.before, g.peaks[k]);
      g.steady = 0;
    } else if (ratio > 0.6) g.steady = 0;
  }
}

void capture(ma_device*, void*, const void* in, ma_uint32 n) {
  const float* s = (const float*)in;
  int64_t w = written.load();
  for (ma_uint32 i = 0; i < n; i++) ring[(w + i) & (RING - 1)] = s ? s[i] : 0.f;
  written.store(w + n);
  mapTime((int64_t)A::nowFrame(), w + n, (int)n);
}

const std::vector<float>& sampleFor(int midi) {
  auto& v = fakeSample[midi];
  if (v.empty()) {
    double f = 440.0 * std::pow(2.0, (midi - 69) / 12.0);
    int n = RATE * 3 / 2;
    v.resize(n);
    uint32_t r = 12345u + midi;
    for (int i = 0; i < n; i++) {
      double t = (double)i / RATE, w = 2 * 3.14159265 * f * t;
      r ^= r << 13; r ^= r >> 17; r ^= r << 5;
      double click = t < 0.006 ? ((r / 4294967296.0) * 2 - 1) * 0.12 * (1 - t / 0.006) : 0;
      double tone = std::sin(w) + 0.5 * std::sin(2 * w) + 0.25 * std::sin(3 * w) + 0.1 * std::sin(5 * w);
      v[i] = (float)(0.3 * std::exp(-t * 2.5) * tone * std::min(1.0, t * 400) + click);
    }
  }
  return v;
}
}  // namespace

std::vector<std::string> devices() {
  std::vector<std::string> out;
  if (!ctxOk) {
    if (ma_context_init(nullptr, 0, nullptr, &ctx) != MA_SUCCESS) return out;
    ctxOk = true;
  }
  if (ctx.backend == ma_backend_null) return out;
  ma_device_info* play; ma_uint32 nPlay;
  if (ma_context_get_devices(&ctx, &play, &nPlay, &infos, &nInfos) != MA_SUCCESS) { infos = nullptr; nInfos = 0; }
  for (ma_uint32 i = 0; i < nInfos; i++) out.push_back(infos[i].name);
  // the null backend's pretend device is no input
  if (nInfos == 1 && std::string(infos[0].name).find("generate zero samples") != std::string::npos) { out.clear(); nInfos = 0; }
  return out;
}

void close() {
  if (devOk) { ma_device_uninit(&dev); devOk = false; }
  devIndex = -1; devName.clear();
  resetAnalysis();
}

bool open(int i) {
  close();
  if (i < 0 || !ctxOk || i >= (int)nInfos) return false;
  ma_device_config cfg = ma_device_config_init(ma_device_type_capture);
  cfg.capture.pDeviceID = &infos[i].id;
  cfg.capture.format = ma_format_f32;
  cfg.capture.channels = 1;
  cfg.sampleRate = RATE;
  cfg.periodSizeInFrames = 256;
  cfg.periods = 3;
  cfg.dataCallback = capture;
  if (ma_device_init(&ctx, &cfg, &dev) != MA_SUCCESS) return false;
  if (ma_device_start(&dev) != MA_SUCCESS) { ma_device_uninit(&dev); return false; }
  shiftReset.store(true);
  devOk = true; devIndex = i; devName = infos[i].name;
  monRead = written.load();
  resetAnalysis();
  return true;
}

bool active() { return devOk || fakeMode.load(); }
int device() { return devIndex; }
std::string deviceName() { return devName; }
bool faking() { return fakeMode.load(); }

void loadSettings() {
  monitor = (float)Store::getNum("monitor", 0.8);
  offsetFrames = Store::getNum("inOffset", 0);
  std::string want = Store::getStr("inDevice", "");
  if (want.empty()) return;
  auto d = devices();
  for (int i = 0; i < (int)d.size(); i++) if (d[i] == want) { open(i); break; }
}
void saveSettings() {
  Store::set("monitor", (double)monitor);
  Store::set("inOffset", offsetFrames);
  Store::set("inDevice", devName);
}

void fake(int midi, double atFrame) {
  midi = std::clamp(midi, 20, 100);
  sampleFor(midi);
  if (!fakeMode.load()) { fakeMode.store(true); resetAnalysis(); }
  std::lock_guard<std::mutex> g(fakeMx);
  // LE_FAKE_DELAY: milliseconds the test input lags behind, like a real cable
  static const double delay = std::getenv("LE_FAKE_DELAY") ? std::atof(std::getenv("LE_FAKE_DELAY")) * RATE / 1000 : 0;
  // LE_FAKE_JITTER: and is played by a human (milliseconds, evenly spread both ways)
  static const double jitter = std::getenv("LE_FAKE_JITTER") ? std::atof(std::getenv("LE_FAKE_JITTER")) * RATE / 1000 : 0;
  fakes.push_back({atFrame + A::latencyFrames() + delay + jitter * (std::rand() / (double)RAND_MAX * 2 - 1), midi});
}

void produce(int frames, long long first) {
  if (!fakeMode.load()) return;
  std::lock_guard<std::mutex> g(fakeMx);
  int64_t w = written.load();
  for (int k = 0; k < frames; k++) {
    double f = (double)(first + k);
    const FakeVoice* cur = nullptr; const FakeVoice* prev = nullptr;
    for (auto& v : fakes) {
      if (v.startOut > f) continue;
      if (!cur || v.startOut > cur->startOut) { prev = cur; cur = &v; }
      else if (!prev || v.startOut > prev->startOut) prev = &v;
    }
    float s = 0;
    if (cur) {
      auto& a = fakeSample[cur->midi];
      double k1 = f - cur->startOut;
      if (k1 < a.size()) s += a[(size_t)k1];
      if (prev) {
        auto& b = fakeSample[prev->midi];
        double k2 = f - prev->startOut;
        if (k1 < 240 && k2 < b.size()) s += b[(size_t)k2] * (float)(1 - k1 / 240);
      }
    }
    ring[(w + k) & (RING - 1)] = s;
  }
  written.store(w + frames);
  mapTime(first + frames, w + frames, frames);
  // forget voices that have been replaced for a while
  if (fakes.size() > 4) {
    std::sort(fakes.begin(), fakes.end(), [](const FakeVoice& a, const FakeVoice& b) { return a.startOut < b.startOut; });
    double now = (double)(first + frames);
    while (fakes.size() > 2 && fakes[1].startOut + 480 < now) fakes.erase(fakes.begin());
  }
}

void monitorRead(float* dst, int n) {
  int64_t w = written.load();
  bool fk = fakeMode.load();
  if (!devOk && !fk) { std::fill(dst, dst + n, 0.f); monRead = w; return; }
  int64_t lagMax = fk ? n : 2048;
  if (monRead > w || w - monRead > lagMax + n) monRead = std::max<int64_t>(0, w - (fk ? n : 512));
  for (int i = 0; i < n; i++) dst[i] = monRead < w ? ring[(monRead++) & (RING - 1)] * monitor : 0.f;
}

void update() {
  if (!active()) { lvl *= 0.9f; curPitch = 0; return; }
  int64_t w = written.load();
  if (w - analysed > RING / 2) analysed = w - RING / 2;   // fell far behind: skip
  float peak = 0;
  for (int64_t c = analysed; c < w; c++) {
    float x = ring[c & (RING - 1)], ax = std::fabs(x);
    peak = std::max(peak, ax);
    // decimate (anti-alias low-pass twice, keep every 4th sample)
    float y = dec2.run(dec1.run(x));
    if (c % DEC == 0) {
      if (decStart < 0) decStart = c / DEC;
      decBuf.push_back(y);
    }
    // onset: louder than everything in the reference window
    // (or the click of the pluck: a repeated note on a ringing string hardly gets louder)
    float ah = std::fabs(hpf.run(x));
    if (ax > JUMP * ref + GATE || (ah > JUMP_HF * refHF + GATE / 2 && ax > GATE)) newOnset(c);
    curHop = std::max(curHop, ax); curHF = std::max(curHF, ah);
    if (++hopN == HOP) {
      hopMax.push_back(curHop); hopHF.push_back(curHF); curHop = curHF = 0; hopN = 0;
      while ((int)hopMax.size() > REF_FROM) { hopMax.pop_front(); hopHF.pop_front(); }
      ref = refHF = 0;
      int n = (int)hopMax.size();
      for (int h = std::max(0, n - REF_FROM); h < n - REF_TO; h++) { ref = std::max(ref, hopMax[h]); refHF = std::max(refHF, hopHF[h]); }
      // the gate: three times the quietest 36 ms of the last twenty seconds
      floorNow = std::min(floorNow, n < REF_FROM ? 1.f : ref);
      if (++floorN == 375) { floors.push_back(floorNow); if (floors.size() > 40) floors.pop_front(); floorNow = 1; floorN = 0; }
      float fl = floorNow; for (float f : floors) fl = std::min(fl, f);
      GATE = std::clamp(3 * fl, 0.0015f, 0.008f);
      if (n < REF_FROM) ref = refHF = 1;   // just started: no onsets until the window is filled
    }
  }
  analysed = w;
  if ((int)decBuf.size() > DEC_KEEP) { int cut = (int)decBuf.size() - DEC_KEEP; decBuf.erase(decBuf.begin(), decBuf.begin() + cut); decStart += cut; }
  lvl = std::max(peak, lvl * 0.9f);
  lookAgain();
  // pitches for the onsets once enough has arrived
  while (!pending.empty()) {
    int64_t on = pending.front();
    int64_t d0 = (on + RATE / 80) / DEC;   // skip the first 12 ms of the attack
    int W = 420;
    if (d0 + W + DRATE / 29 + 2 > decStart + (int64_t)decBuf.size()) break;
    pending.pop_front();
    float cl = 0, m = pitchAt(d0, W, cl);
    if (std::getenv("LE_DEBUG_IN")) std::fprintf(stderr, "onset %.0f midi %.2f clarity %.2f\n", heardOf(on), m, cl);
    if (m > 20 && cl > 0.5f) notes.push_back({heardOf(on), m, lvl});
  }
  // the tuner: the newest samples
  float cl = 0, m = 0;
  int W = 700;
  int64_t need = W + DRATE / 29 + 2;
  if ((int64_t)decBuf.size() > need && lvl > GATE * 2) m = pitchAt(decStart + (int64_t)decBuf.size() - need, W, cl);
  if (m > 20 && cl > 0.6f) { smoothPitch = std::fabs(m - smoothPitch) > 0.5f ? m : smoothPitch + 0.3f * (m - smoothPitch); curPitch = smoothPitch; }
  else if (lvl < GATE) curPitch = 0;
}
bool pop(Note& n) { if (notes.empty()) return false; n = notes.front(); notes.pop_front(); return true; }
void clearNotes() { notes.clear(); }
double decidedFrame() {
  double now = A::heardFrame();
  if (!active()) return now;
  double d = heardOf(pending.empty() ? analysed : pending.front()) - 1;
  return std::clamp(d, now - RATE * 0.8, now);   // an input that stopped delivering does not stop the game
}
float pitch() { return curPitch; }
float level() { return lvl; }
}  // namespace BassIn
