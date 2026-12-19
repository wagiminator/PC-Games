// BUBBLE PUFF (native): the browser version's Web Audio synthesizer, ported (js/audio.js and js/sound.js).
//
// Graph as in the browser:
//   music voices -> music bus (music volume * 0.5) -> master -> compressor -> output
//   lead voice   -> echo (delay 3/4 beat, feedback 0.33, out 0.3) -> music bus
//   music voices -> reverb (convolver, generated noise impulse response 2.6 s) -> 0.35 -> music bus
//   effects      -> effect bus (effect volume) -> master;  some effects -> reverb -> 0.45 -> effect bus
// Both reverbs use the same impulse response, so they share one convolver here: its input is the sum of both sends,
// each scaled by its bus volume (the browser scales after the reverb; the difference is the tail of a volume change).
#include "synth.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <sstream>
#include <set>
#include <deque>
#include <map>
#include <mutex>
#include <vector>
#include "core.h"

namespace Synth {

static int SR = 48000;
static double now = 0;      // audio time at the start of the current block (ctx.currentTime)
static uint64_t frameNo = 0;
static uint32_t rngState = 0x9E3779B9u;
static float rnd() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return (float)(rngState / 4294967296.0); }
static float mtof(float m) { return 440.f * std::pow(2.f, (m - 69) / 12.f); }

/* ---------- AudioParam with the Web Audio automation events ---------- */
struct Param {
  enum { SET, LIN, EXP, TARGET };
  struct Ev { int type; double t; float v; float tau; };
  float base = 1;
  Ev ev[8];
  int n = 0;
  void add(int type, double t, float v, float tau = 0) {
    // Chrome replaces an event of the same type at the same time
    for (int k = 0; k < n; k++) if (ev[k].type == type && ev[k].t == t) { ev[k] = {type, t, v, tau}; return; }
    if (n >= 8) return;
    int i = n;
    while (i > 0 && ev[i - 1].t > t) { ev[i] = ev[i - 1]; i--; }
    ev[i] = {type, t, v, tau};
    n++;
  }
  void set(float v, double t) { add(SET, t, v); }
  void lin(float v, double t) { add(LIN, t, v); }
  void exp(float v, double t) { add(EXP, t, v); }
  void target(float v, double t, float tau) { add(TARGET, t, v, tau); }
  float at(double t) const {
    float v = base;
    double t0 = 0;
    for (int i = 0; i < n; i++) {
      const Ev& e = ev[i];
      if (e.type == LIN || e.type == EXP) {
        if (t < e.t) {
          double span = e.t - t0;
          if (span <= 0) return e.v;
          double f = std::max(0.0, (t - t0) / span);
          if (e.type == LIN) return (float)(v + (e.v - v) * f);
          if (v <= 0 || e.v <= 0) return v;
          return (float)(v * std::pow((double)e.v / v, f));
        }
        v = e.v; t0 = e.t;
      } else {
        if (t < e.t) return v;
        if (e.type == SET) { v = e.v; t0 = e.t; continue; }
        // a ramp after a target curve starts at the target's time and value
        if (i + 1 < n && (ev[i + 1].type == LIN || ev[i + 1].type == EXP)) { t0 = e.t; continue; }
        double tn = i + 1 < n ? ev[i + 1].t : 1e30;
        if (t < tn) return (float)(e.v + (v - e.v) * std::exp(-(t - e.t) / e.tau));
        v = (float)(e.v + (v - e.v) * std::exp(-(tn - e.t) / e.tau));
        t0 = tn;
      }
    }
    return v;
  }
};

/* ---------- voices: oscillators and/or noise -> optional biquad -> gain -> sends ---------- */
enum Wave { SINE, SQUARE, SAW, TRI };
enum FType { NOFILTER, LOWPASS, HIGHPASS, BANDPASS };
struct Osc { int wave = SINE; Param f; float det = 1; double ph = 0; };
struct Voice {
  double t0 = 0, t1 = 0;
  Osc osc[6];
  int nosc = 0;
  bool noise = false;
  bool lfo = false; float lfoF = 0; Param lfoDepth; double lfoPh = 0;
  int ft = NOFILTER; Param ff; float fq = 1;
  float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  Param g;
  float mus = 0, dly = 0, rev = 0, sfx = 0, revS = 0;  // send gains
  Osc& add(int wave, float f) { Osc& o = osc[nosc++]; o.wave = wave; o.f.base = f; return o; }
};
static std::vector<Voice> voices;
static Voice& newVoice(double t0, double t1) {
  voices.emplace_back();
  Voice& v = voices.back();
  v.t0 = t0; v.t1 = t1;
  v.ff.base = 350;
  return v;
}

static inline float blep(double t, double dt) {
  if (t < dt) { t /= dt; return (float)(t + t - t * t - 1); }
  if (t > 1 - dt) { t = (t - 1) / dt; return (float)(t * t + t + t + 1); }
  return 0;
}
// Chrome scales its band-limited saw and square so that the peak with the Gibbs overshoot is 1
static const float GIBBS = 1 / 1.17898f;
// band-limited waves with the browser's phase: every wave starts at 0 (square at +1) and rises
static inline float wave(int w, double ph, double dt) {
  switch (w) {
    case SINE: return (float)std::sin(ph * 2 * M_PI);
    case SQUARE: { float v = ph < 0.5 ? 1.f : -1.f; v += blep(ph, dt); double p2 = ph + 0.5; if (p2 >= 1) p2 -= 1; v -= blep(p2, dt); return v * GIBBS; }
    case SAW: { double p2 = ph + 0.5; if (p2 >= 1) p2 -= 1; return ((float)(2 * p2 - 1) - blep(p2, dt)) * GIBBS; }
    default: return (float)(ph < 0.25 ? 4 * ph : ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4);
  }
}

// biquad coefficients as in the Web Audio specification (lowpass/highpass: Q in dB)
static void coeffs(Voice& v, float f) {
  float nyq = SR * 0.5f;
  f = U::clamp(f, 1, nyq * 0.999f);
  double w = 2 * M_PI * f / SR, s = std::sin(w), c = std::cos(w), al, b0, b1, b2, a0, a1, a2;
  if (v.ft == BANDPASS) {
    al = s / (2 * std::max(1e-4f, v.fq));
    b0 = al; b1 = 0; b2 = -al;
  } else {
    al = s / (2 * std::pow(10.0, v.fq / 20.0));
    if (v.ft == LOWPASS) { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; }
    else { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; }
  }
  a0 = 1 + al; a1 = -2 * c; a2 = 1 - al;
  v.b0 = (float)(b0 / a0); v.b1 = (float)(b1 / a0); v.b2 = (float)(b2 / a0); v.a1 = (float)(a1 / a0); v.a2 = (float)(a2 / a0);
}

/* ---------- buses ---------- */
static std::vector<float> bMus, bDly, bRev, bSfx, bRevS;
static float musicVol = 0.7f, sfxVol = 0.8f, gm = 0.35f, gs = 0.8f;
static bool muted = false;
static float masterG = 1;
static double delayTime = 0.35;
static std::vector<float> dline;
static size_t dpos = 0;

/* ---------- reverb: uniformly partitioned FFT convolution (overlap-save), block B ---------- */
namespace Rev {
static const int B = 512, N = 2 * B, K = B + 1;
static int P = 0, cur = 0;
static std::vector<float> hRe[2], hIm[2], xRe, xIm;  // P * K each
static std::vector<float> inBuf, outL, outR, hist;   // hist: last 2B input samples
static int inFill = 0, outPos = 0;
static std::vector<std::complex<float>> tw, work;
static std::vector<int> rev;
static void fft(std::complex<float>* a, bool inv) {
  for (int i = 0; i < N; i++) if (i < rev[i]) std::swap(a[i], a[rev[i]]);
  for (int len = 2; len <= N; len <<= 1) {
    int step = N / len;
    for (int i = 0; i < N; i += len)
      for (int j = 0; j < len / 2; j++) {
        std::complex<float> w = tw[j * step];
        if (inv) w = std::conj(w);
        std::complex<float> u = a[i + j], v = a[i + j + len / 2] * w;
        a[i + j] = u + v; a[i + j + len / 2] = u - v;
      }
  }
}
static void init() {
  tw.resize(N / 2); for (int i = 0; i < N / 2; i++) tw[i] = std::polar(1.f, (float)(-2 * M_PI * i / N));
  rev.resize(N); int bits = 0; while ((1 << bits) < N) bits++;
  for (int i = 0; i < N; i++) { int r = 0; for (int b = 0; b < bits; b++) if (i & (1 << b)) r |= 1 << (bits - 1 - b); rev[i] = r; }
  work.resize(N);
  // impulse response as in A.init(): noise * (1 - i/len)^2.6, two channels, 2.6 s; normalized like ConvolverNode
  int len = (int)std::floor(SR * 2.6);
  std::vector<float> ir[2];
  double power = 0;
  for (int c = 0; c < 2; c++) {
    ir[c].resize(len);
    for (int i = 0; i < len; i++) { ir[c][i] = (float)((rnd() * 2 - 1) * std::pow(1 - (double)i / len, 2.6)); power += (double)ir[c][i] * ir[c][i]; }
  }
  power = std::sqrt(power / (2.0 * len));
  double scale = 0.00125 / std::max(power, 0.000125) * (44100.0 / SR);
  P = (len + B - 1) / B;
  for (int c = 0; c < 2; c++) {
    hRe[c].assign((size_t)P * K, 0); hIm[c].assign((size_t)P * K, 0);
    for (int p = 0; p < P; p++) {
      for (int i = 0; i < N; i++) work[i] = 0;
      for (int i = 0; i < B && p * B + i < len; i++) work[i] = (float)(ir[c][p * B + i] * scale);
      fft(work.data(), false);
      for (int k = 0; k < K; k++) { hRe[c][(size_t)p * K + k] = work[k].real(); hIm[c][(size_t)p * K + k] = work[k].imag(); }
    }
  }
  xRe.assign((size_t)P * K, 0); xIm.assign((size_t)P * K, 0);
  inBuf.assign(B, 0); outL.assign(B, 0); outR.assign(B, 0); hist.assign(N, 0);
  inFill = 0; outPos = 0; cur = 0;
}
static std::vector<float> yRe, yIm;
static void block() {
  // input spectrum of the last 2B samples
  std::copy(hist.begin() + B, hist.end(), hist.begin());
  std::copy(inBuf.begin(), inBuf.end(), hist.begin() + B);
  for (int i = 0; i < N; i++) work[i] = hist[i];
  fft(work.data(), false);
  cur = (cur + 1) % P;
  float* xr = &xRe[(size_t)cur * K];
  float* xi = &xIm[(size_t)cur * K];
  for (int k = 0; k < K; k++) { xr[k] = work[k].real(); xi[k] = work[k].imag(); }
  yRe.assign(K, 0); yIm.assign(K, 0);
  for (int c = 0; c < 2; c++) {
    std::fill(yRe.begin(), yRe.end(), 0.f); std::fill(yIm.begin(), yIm.end(), 0.f);
    float* yr = yRe.data();
    float* yi = yIm.data();
    for (int p = 0; p < P; p++) {
      int q = (cur - p + P) % P;
      const float* ar = &xRe[(size_t)q * K];
      const float* ai = &xIm[(size_t)q * K];
      const float* br = &hRe[c][(size_t)p * K];
      const float* bi = &hIm[c][(size_t)p * K];
      for (int k = 0; k < K; k++) { yr[k] += ar[k] * br[k] - ai[k] * bi[k]; yi[k] += ar[k] * bi[k] + ai[k] * br[k]; }
    }
    for (int k = 0; k < K; k++) work[k] = {yr[k], yi[k]};
    for (int k = K; k < N; k++) work[k] = std::conj(work[N - k]);
    fft(work.data(), true);
    std::vector<float>& o = c ? outR : outL;
    for (int i = 0; i < B; i++) o[i] = work[B + i].real() / N;
  }
}
// one sample in, one stereo sample out (B samples later)
static inline void process(float x, float& l, float& r) {
  l = outL[outPos]; r = outR[outPos];
  inBuf[inFill++] = x;
  if (++outPos == B) outPos = 0;
  if (inFill == B) { block(); inFill = 0; }
}
}  // namespace Rev

/* ---------- compressor: Chrome's DynamicsCompressorKernel with the game's settings (threshold -12 dB, knee 30 dB,
   ratio 4, attack 4 ms, release 200 ms, 6 ms look-ahead, makeup gain, adaptive release), sample for sample ---------- */
namespace Comp {
static float linThr, kneeThrDb, kneeThr, yKneeThrDb, slope, K, masterGain;
static float kA, kB, kC, kD, kE, attackFrames, satReleaseFrames;
static float detector = 0, gain = 1, maxAttackDiffDb = -1, envRate = 1, scaledDesired = 1;
static int divPos = 0;
static std::vector<float> preL, preR;
static int rd = 0, wr = 0;
static const int PRE_MASK = 1023;
static inline float toDb(float x) { return x > 0 ? 20 * std::log10(x) : -1000.f; }
static inline float fromDb(float d) { return std::pow(10.f, d / 20); }
static float knee(float x, float k) { return x < linThr ? x : linThr + (1 - std::exp(-k * (x - linThr))) / k; }
static float saturate(float x, float k) {
  if (x < kneeThr) return knee(x, k);
  return fromDb(yKneeThrDb + slope * (toDb(x) - kneeThrDb));
}
static float slopeAt(float x, float k) {
  if (x < linThr) return 1;
  float x2 = x * 1.001f;
  return (toDb(knee(x2, k)) - toDb(knee(x, k))) / (toDb(x2) - toDb(x));
}
static void init() {
  const float thr = -12, kneeDb = 30, ratio = 4, attack = 0.004f, release = 0.2f, preDelay = 0.006f;
  linThr = fromDb(thr);
  slope = 1 / ratio;
  float x = fromDb(thr + kneeDb), mn = 0.1f, mx = 10000, k = 5;
  for (int i = 0; i < 15; i++) { if (slopeAt(x, k) < slope) mx = k; else mn = k; k = std::sqrt(mn * mx); }
  K = k;
  kneeThrDb = thr + kneeDb;
  kneeThr = fromDb(kneeThrDb);
  yKneeThrDb = toDb(knee(kneeThr, K));
  masterGain = std::pow(1 / saturate(1, K), 0.6f);
  attackFrames = std::max(0.001f, attack) * SR;
  float rf = SR * release;
  satReleaseFrames = 0.0025f * SR;
  float y1 = rf * 0.09f, y2 = rf * 0.16f, y3 = rf * 0.42f, y4 = rf * 0.98f;
  kA = 0.9999999999999998f * y1 + 1.8432219684323923e-16f * y2 - 1.9373394351676423e-16f * y3 + 8.824516011816245e-18f * y4;
  kB = -1.5788320352845888f * y1 + 2.3305837032074286f * y2 - 0.9141194204840429f * y3 + 0.1623677525612032f * y4;
  kC = 0.5334142869106424f * y1 - 1.272736789213631f * y2 + 0.9258856042207512f * y3 - 0.18656310191776226f * y4;
  kD = 0.08783463138207234f * y1 - 0.1694162967925622f * y2 + 0.08588057951595272f * y3 - 0.00429891410546283f * y4;
  kE = -0.042416883008123074f * y1 + 0.1115693827987602f * y2 - 0.09764676325265872f * y3 + 0.028494263462021576f * y4;
  preL.assign(PRE_MASK + 1, 0); preR.assign(PRE_MASK + 1, 0);
  rd = 0; wr = std::min(PRE_MASK - 1, (int)(preDelay * SR));
}
// envelope rate for the next 32 frames
static void division() {
  if (std::isnan(detector) || std::isinf(detector)) detector = 1;
  scaledDesired = std::asin(std::min(1.f, detector)) / (float)(M_PI / 2);
  bool releasing = scaledDesired > gain;
  float diffDb = toDb(gain / scaledDesired);
  if (releasing) {
    maxAttackDiffDb = -1;
    if (std::isnan(diffDb) || std::isinf(diffDb)) diffDb = -1;
    float x = 0.25f * (U::clamp(diffDb, -12, 0) + 12), x2 = x * x;
    float frames = kA + kB * x + kC * x2 + kD * x2 * x + kE * x2 * x2;
    envRate = fromDb(5 / frames);
  } else {
    if (std::isnan(diffDb) || std::isinf(diffDb)) diffDb = 1;
    if (maxAttackDiffDb == -1 || maxAttackDiffDb < diffDb) maxAttackDiffDb = diffDb;
    envRate = 1 - std::pow(0.25f / std::max(0.5f, maxAttackDiffDb), 1 / attackFrames);
  }
}
static inline void process(float& l, float& r) {
  if (divPos == 0) division();
  if (++divPos == 32) divPos = 0;
  preL[wr] = l; preR[wr] = r;
  float in = std::max(std::fabs(l), std::fabs(r));
  float att = in <= 0.0001f ? 1 : saturate(in, K) / in;
  float attDb = std::max(2.f, -toDb(att));
  float satRate = fromDb(attDb / satReleaseFrames) - 1;
  detector += (att - detector) * (att > detector ? satRate : 1);
  detector = std::min(1.f, detector);
  if (envRate < 1) gain += (scaledDesired - gain) * envRate;
  else gain = std::min(1.f, gain * envRate);
  float g = masterGain * std::sin((float)(M_PI / 2) * gain);
  l = preL[rd] * g; r = preR[rd] * g;
  rd = (rd + 1) & PRE_MASK; wr = (wr + 1) & PRE_MASK;
}
}  // namespace Comp
bool noComp = false;  // test: without the compressor

/* ---------- music voices (audio.js) ---------- */
static void env(Param& g, double t, double a, float peak, double hold, double rel, float sustain) {
  g.set(0.0001f, t);
  g.lin(peak, t + a);
  g.target(sustain, t + a, (float)(hold * 0.3 + 0.01));
  g.target(0.0001f, t + a + hold, (float)rel);
}
static void voiceLead(double t, float midi, double dur, const std::string& kind) {
  float f = mtof(midi);
  Voice& v = newVoice(t, t + dur + 0.6);
  bool soft = kind == "soft", saw = kind == "saw", koto = kind == "koto";
  Osc& o1 = v.add(saw ? SAW : soft ? TRI : SQUARE, f);
  Osc& o2 = v.add(soft ? SINE : SAW, f);
  o2.det = std::pow(2.f, 9 / 1200.f);
  v.lfo = true; v.lfoF = 5.6f;
  v.lfoDepth.base = 0; v.lfoDepth.set(0, t); v.lfoDepth.lin(f * 0.012f, t + std::min(0.35, dur));
  v.ft = LOWPASS; v.fq = 2;
  v.ff.set(soft ? 1800.f : 1200.f, t);
  v.ff.lin(soft ? 2400.f : 3800.f, t + 0.03);
  v.ff.target(soft ? 1600.f : 2200.f, t + 0.05, 0.2f);
  float lvl = soft ? 0.11f : saw ? 0.07f : 0.06f;
  if (koto) {
    o1.wave = TRI; o2.wave = SAW; o2.det = std::pow(2.f, 3 / 1200.f);
    v.ff.set(5000, t); v.ff.exp(700, t + 0.3);  // replaces the first set value, as in Chrome
    lvl = 0.1f;
    v.g.set(0.0001f, t); v.g.lin(lvl, t + 0.003);
    v.g.target(0.0001f, t + 0.01, (float)std::min(0.5, dur * 0.6));
  } else env(v.g, t, 0.008, lvl, dur * 0.9, 0.07, lvl * 0.75f);
  (void)o1;
  v.mus = 1; v.dly = 1; v.rev = 1;
}
static void voiceArp(double t, float midi, double dur) {
  Voice& v = newVoice(t, t + dur);
  v.add(SQUARE, mtof(midi));
  v.g.set(0.028f, t); v.g.exp(0.001f, t + dur * 0.95);
  v.mus = 1; v.rev = 1;
}
static void voiceBass(double t, float midi, double dur) {
  Voice& v = newVoice(t, t + dur + 0.3);
  v.add(SAW, mtof(midi));
  v.add(SQUARE, mtof(midi - 12));
  v.ft = LOWPASS; v.fq = 7;
  v.ff.set(1500, t); v.ff.exp(260, t + 0.16);
  v.g.set(0.0001f, t); v.g.lin(0.2f, t + 0.005);
  v.g.target(0.0001f, t + dur * 0.7, 0.04f);
  v.mus = 1;
}
static void voicePad(double t, const std::vector<float>& midis, double dur) {
  Voice& v = newVoice(t, t + dur + 0.8);
  v.ft = LOWPASS; v.ff.base = 900; v.fq = 0.7f;
  v.g.set(0.0001f, t); v.g.lin(0.05f, t + dur * 0.3);
  v.g.target(0.0001f, t + dur * 0.85, 0.15f);
  for (float m : midis) for (float d : {-8.f, 8.f}) { Osc& o = v.add(SAW, mtof(m)); o.det = std::pow(2.f, d / 1200.f); }
  v.mus = 1; v.rev = 1;
}
static void kick(double t, bool music, float vol = 0.9f) {
  Voice& v = newVoice(t, t + 0.32);
  Osc& o = v.add(SINE, 160);
  o.f.set(160, t); o.f.exp(42, t + 0.12);
  v.g.set(vol, t); v.g.exp(0.001f, t + 0.3);
  (music ? v.mus : v.sfx) = 1;
}
static void snare(double t) {
  Voice& n = newVoice(t, t + 0.2);
  n.noise = true; n.ft = BANDPASS; n.ff.base = 1900; n.fq = 0.8f;
  n.g.set(0.32f, t); n.g.exp(0.001f, t + 0.17);
  n.mus = 1; n.rev = 1;
  Voice& v = newVoice(t, t + 0.12);
  Osc& o = v.add(TRI, 220);
  o.f.set(220, t); o.f.exp(140, t + 0.08);
  v.g.set(0.25f, t); v.g.exp(0.001f, t + 0.1);
  v.mus = 1;
}
static void hat(double t, bool open) {
  double d = open ? 0.18 : 0.04;
  Voice& v = newVoice(t, t + d + 0.02);
  v.noise = true; v.ft = HIGHPASS; v.ff.base = 7500; v.fq = 1;
  v.g.set(open ? 0.07f : 0.06f, t); v.g.exp(0.001f, t + d);
  v.mus = 1;
}

/* ---------- songs (sound.js) ---------- */
struct Drums { const char* k; const char* s; const char* h; };
static const std::map<std::string, Drums> DR = {
  {"drive", {"x...x...x...x...", "....x.......x..x", ".xx..xx..xx..xxo"}},
  {"funk", {"x..x..x...x..x..", "....x.......x...", "xxxxxxxxxxxxxxxx"}},
  {"calm", {"x.........x.....", "....x.......x...", "x...x...x...x..."}},
  {"taiko", {"x..x....x.x.x...", "......x.......x.", "................"}},
  {"epic", {"x.x.x.x.x.x.x.x.", "....x..x....x.xx", "xxxxxxxxxxxxxxxx"}},
  {"rock", {"x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.xo"}},
  {"bounce", {"x.......x.......", "....x.......x...", "x.x.x.x.x.x.x.x."}},
  {"techno", {"x...x...x...x...", "....x.......x...", "..x...x...x...x."}},
  {"breaks", {"x.....x...x.....", "....x.......x..x", "x.xxx.xxx.xxx.xx"}},
  {"none", {"................", "................", "................"}},
  {"waltz", {"x...........", "....x...x...", "............"}},
};
struct SongDef { float bpm; const char* drums; const char* bass; int arp; bool pad; const char* lead; const char* chords; const char* mel; };
static std::map<std::string, SongDef> SONGS = {
  {"title", {132, "bounce", "R.R.5.R.R.R.5.O.", 1, false, "square", "C Am F G C Am F G",
    "g5:2 c6:2 e6:2 g6:2 e6:2 c6:2 d6:4 a5:2 c6:2 e6:4 c6:4 a5:4 f5:2 a5:2 c6:2 f6:2 e6:2 d6:2 b5:2 g5:2 a5:2 b5:2 d6:4 g5:4 r:4 " "e6:2 g6:2 c7:4 b6:2 a6:2 g6:4 e6:2 c6:2 a5:4 c6:4 a6:4 g6:2 f6:2 e6:2 d6:2 c6:4 d6:2 e6:2 d6:8 r:8"}},
  {"candy", {140, "bounce", "R.O.R.O.5.O.R.O.", 1, false, "square", "F C Dm Bb F C Bb C",
    "a5:2 c6:2 f6:2 a6:2 g6:4 e6:4 f6:2 e6:2 d6:2 c6:2 a5:4 r:4 bb5:2 d6:2 f6:2 d6:2 c6:4 a5:4 g5:2 a5:2 bb5:2 c6:2 e6:8 " "f6:2 r:2 f6:2 e6:2 d6:4 c6:4 bb5:2 c6:2 d6:2 f6:2 a6:8 g6:2 f6:2 e6:2 d6:2 c6:4 bb5:4 a5:4 g5:4 f5:8"}},
  {"jungle", {124, "funk", "R..R..R.5..5..O.", 0, true, "koto", "Am Am G G F F E E",
    "a5:2 c6:2 e6:2 c6:2 a5:2 e5:2 a5:4 g5:2 b5:2 d6:2 b5:2 g5:4 d5:4 f5:2 a5:2 c6:2 f6:2 e6:4 c6:4 e6:2 d6:2 b5:2 g#5:2 e5:8 " "c6:4 b5:2 a5:2 e6:4 d6:2 c6:2 b5:2 g5:2 d6:4 b5:4 a5:2 c6:2 f6:4 e6:2 d6:2 c6:4 b5:2 a5:2 g#5:4 b5:4 e6:8"}},
  {"ice", {116, "calm", "R...5...R...5...", 2, true, "soft", "G Em C D G Em C D",
    "d6:4 b5:2 g5:2 d6:4 g6:4 e6:4 c6:2 e6:2 g6:8 c6:4 e6:2 c6:2 a5:4 c6:4 d6:4 f#6:4 a6:8 " "b6:4 a6:2 g6:2 d6:4 b5:4 c6:2 e6:2 g6:4 e6:4 c6:2 d6:2 e6:4 c6:2 a5:2 d6:4 f#6:4 g6:8"}},
  {"volcano", {152, "rock", "RRORRORRRRORRORO", 1, false, "saw", "Em C D B Em C Am B",
    "e5:2 g5:2 b5:2 e6:2 d6:4 b5:4 c6:2 e6:2 g6:4 f#6:4 d6:4 a5:2 d6:2 f#6:4 e6:2 d6:2 b5:4 d#6:4 f#6:8 " "g6:2 f#6:2 e6:2 d6:2 e6:4 b5:4 c6:2 d6:2 e6:4 g6:4 e6:4 a6:2 g6:2 f#6:2 e6:2 d#6:4 f#6:4 b6:8"}},
  {"castle", {110, "taiko", "R..R....R..5....", 2, true, "saw", "Dm Bb C A Dm Bb Gm A",
    "d5:2 f5:2 a5:2 d6:2 c#6:4 a5:4 bb5:2 a5:2 g5:2 f5:2 e5:8 f5:2 a5:2 c6:2 f6:2 e6:4 c6:4 c#6:2 e6:2 a6:4 g6:2 f6:2 e6:8 " "d6:4 f6:2 e6:2 d6:4 bb5:4 c6:2 e6:2 g6:4 f6:2 e6:2 d6:4 bb5:2 g5:2 a5:4 c#6:4 d6:8 r:8"}},
  {"boss", {168, "epic", "R.RO.RR.R.RO.R5.", 1, false, "saw", "Cm Ab Bb G Cm Ab Fm G",
    "c6:2 eb6:2 g6:2 c7:2 bb6:4 g6:4 ab6:2 g6:2 f6:2 eb6:2 f6:8 g6:2 r:2 g6:2 ab6:2 b6:4 d7:4 c7:8 r:8"}},
  {"hurry", {190, "drive", "R.O.R.O.R.O.5.O.", 1, false, "square", "Am F G E",
    "a5:2 c6:2 e6:2 a6:2 g6:2 e6:2 c6:2 e6:2 f6:2 e6:2 d6:2 c6:2 b5:2 g#5:2 e5:4"}},
  {"ending", {120, "calm", "R...5...R...5...", 2, true, "square", "C F G C Am F G C",
    "c6:4 e6:4 g6:8 f6:4 a6:4 c7:8 b6:4 g6:4 d6:8 c6:16 a5:4 c6:4 e6:8 f6:4 e6:4 d6:8 b5:4 d6:4 g6:8 c7:16"}},
};

// test runs: songs with one instrument each, to compare with the browser
void addTestSongs() {
  const char* none = "................";
  SONGS["t_arp"] = {78, "none", none, 2, false, "soft", "Cm Ab Fm G", "r:64"};
  SONGS["t_pad"] = {78, "none", none, 0, true, "soft", "Cm Ab Fm G", "r:64"};
  SONGS["t_lead"] = {78, "none", none, 0, false, "soft", "Cm Ab Fm G", "g5:8 eb5:8 c5:12 r:4 ab5:8 g5:4 f5:4 d5:16"};
  SONGS["t_bass"] = {78, "none", "R.......R...b...", 0, false, "soft", "Cm Ab Fm G", "r:64"};
}
static const int NOTE[7] = {9, 11, 0, 2, 4, 5, 7};  // a b c d e f g
static int noteToMidi(const std::string& n) {
  if (n.size() < 2 || n[0] < 'a' || n[0] > 'g') return -1;
  size_t i = 1;
  int acc = 0;
  if (n[i] == '#') { acc = 1; i++; } else if (n[i] == 'b' && i + 1 < n.size()) { acc = -1; i++; }
  if (i >= n.size() || !std::isdigit((unsigned char)n[i])) return -1;
  return 12 * ((n[i] - '0') + 1) + NOTE[n[0] - 'a'] + acc;
}
struct Chord { int pc; std::vector<int> iv; };
static Chord parseChord(const std::string& s) {
  int pc = NOTE[std::tolower((unsigned char)s[0]) - 'a'];
  size_t i = 1;
  if (i < s.size() && s[i] == '#') { pc++; i++; } else if (i < s.size() && s[i] == 'b') { pc--; i++; }
  std::string q = s.substr(i);
  static const std::map<std::string, std::vector<int>> QUAL = {{"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"maj7", {0, 4, 7, 11}}, {"m7", {0, 3, 7, 10}},
                                                              {"7", {0, 4, 7, 10}}, {"sus4", {0, 5, 7}}, {"dim", {0, 3, 6}}};
  auto it = QUAL.find(q);
  return {(pc + 12) % 12, it == QUAL.end() ? QUAL.at("") : it->second};
}
struct Song {
  float bpm; Drums drums; std::string bass; int arp; bool pad; std::string lead;
  std::vector<Chord> chords;
  std::map<int, std::pair<int, int>> melody;  // step -> (midi, duration in steps)
  int melLen = 0, bar = 16;
};
static std::map<std::string, Song> prepared;
static const Song* prepare(const std::string& name) {
  auto it = prepared.find(name);
  if (it != prepared.end()) return &it->second;
  auto d = SONGS.find(name);
  if (d == SONGS.end()) return nullptr;
  const SongDef& def = d->second;
  Song s;
  s.bpm = def.bpm; s.drums = DR.at(def.drums); s.bass = def.bass; s.arp = def.arp; s.pad = def.pad; s.lead = def.lead;
  std::string tok;
  for (const char* p = def.chords;; p++) {
    if (*p == ' ' || !*p) { if (!tok.empty()) s.chords.push_back(parseChord(tok)); tok.clear(); if (!*p) break; } else tok += *p;
  }
  int pos = 0;
  for (const char* p = def.mel;; p++) {
    if (*p == ' ' || !*p) {
      if (!tok.empty()) {
        size_t c = tok.find(':');
        std::string n = tok.substr(0, c);
        int dur = c == std::string::npos ? 1 : std::max(1, std::atoi(tok.c_str() + c + 1));
        if (n != "r") s.melody[pos] = {noteToMidi(n), dur};
        pos += dur;
      }
      tok.clear();
      if (!*p) break;
    } else tok += *p;
  }
  s.melLen = pos;
  s.bar = 16;
  return &(prepared[name] = s);
}

static const Song* song = nullptr;
static std::string songName;
static long step = 0;
static double nextTime = 0;

static void scheduleStep(const Song& s, long stp, double t, double sd) {
  int BL = s.bar, st = (int)(stp % BL), bar = (int)((stp / BL) % (long)s.chords.size());
  const Chord& ch = s.chords[bar];
  if (s.drums.k[st] == 'x') kick(t, true);
  if (s.drums.s[st] == 'x') snare(t);
  if (s.drums.h[st] == 'x') hat(t, false);
  else if (s.drums.h[st] == 'o') hat(t, true);
  char b = s.bass[st];
  if (b != '.') {
    int root = 36 + ch.pc;
    if (root > 43) root -= 12;
    int m = b == 'O' ? root + 12 : b == '5' ? root + 7 : b == 'b' ? root + 6 : root;
    voiceBass(t, (float)m, sd * 1.5);
  }
  if (s.arp) {
    std::vector<int> tones = ch.iv;
    tones.push_back(12);
    int per = s.arp == 2 ? 1 : 2;
    for (int k = 0; k < per; k++) {
      int idx = (int)((stp * per + k) % (long)tones.size());
      voiceArp(t + k * sd / per, (float)(60 + ch.pc + tones[idx] + (ch.pc > 6 ? -12 : 0)), sd / per);
    }
  }
  if (s.pad && st == 0) {
    std::vector<float> m;
    for (int i = 0; i < 3; i++) m.push_back((float)(48 + ch.pc + ch.iv[i]));
    voicePad(t, m, sd * BL);
  }
  auto ev = s.melody.find((int)(stp % s.melLen));
  if (ev != s.melody.end() && ev->second.first >= 0) voiceLead(t, (float)ev->second.first, ev->second.second * sd, s.lead);
}
static void sequence(double until) {
  if (!song) return;
  double sd = 60.0 / song->bpm / 4;
  if (nextTime < now - 0.25) nextTime = now + 0.05;
  while (nextTime < until) { scheduleStep(*song, step, nextTime, sd); nextTime += sd; step++; }
}
static void doPlaySong(const std::string& name) {
  if (songName == name) return;
  songName = name;
  song = prepare(name);
  step = 0;
  nextTime = now + 0.1;
  if (song) delayTime = 60.0 / song->bpm * 0.75;
}
static void doStopMusic() { song = nullptr; songName.clear(); }

/* ---------- sound effects (sound.js) ---------- */
static Voice& osc(double t, int type, float f0, float f1, double dur, float vol, bool lin = false) {
  Voice& v = newVoice(t, t + dur + 0.02);
  Osc& o = v.add(type, f0);
  o.f.set(f0, t);
  if (f1 != f0) { if (lin) o.f.lin(f1, t + dur); else o.f.exp(std::max(1.f, f1), t + dur); }
  v.g.set(vol, t); v.g.exp(0.0008f, t + dur);
  v.sfx = 1;
  return v;
}
static void noise(double t, double dur, int type, float f0, float f1, float q, float vol, float rev = 0) {
  Voice& v = newVoice(t, t + dur + 0.05);
  v.noise = true; v.ft = type; v.fq = q;
  v.ff.set(f0, t); v.ff.exp(std::max(20.f, f1), t + dur);
  v.g.set(vol, t); v.g.exp(0.0008f, t + dur);
  v.sfx = 1; v.revS = rev;
}
static void notes(double t, std::initializer_list<float> list, int type, double stp, float vol, double dur = 0) {
  int i = 0;
  for (float m : list) { osc(t + i * stp, type, mtof(m), mtof(m), dur > 0 ? dur : stp * 1.6, vol); i++; }
}
static void doSfx(const std::string& n, double t) {
  if (n == "blow") { osc(t, SINE, 300, 900, 0.12, 0.12); noise(t, 0.1, BANDPASS, 1500, 3000, 3, 0.05); }
  else if (n == "pop") { osc(t, SINE, 900, 300, 0.07, 0.18); noise(t, 0.05, HIGHPASS, 3000, 5000, 1, 0.08); }
  else if (n == "capture") { osc(t, SQUARE, 500, 1200, 0.15, 0.06); osc(t + 0.05, SINE, 800, 1600, 0.15, 0.08); }
  else if (n == "kill") { osc(t, SQUARE, 1200, 200, 0.4, 0.07); notes(t + 0.05, {84, 88, 91}, SQUARE, 0.05, 0.05, 0.12); }
  else if (n == "fruit") notes(t, {79, 84, 88}, SQUARE, 0.05, 0.07, 0.1);
  else if (n == "jump") osc(t, SQUARE, 300, 700, 0.12, 0.06);
  else if (n == "bounce") osc(t, SINE, 400, 1000, 0.15, 0.12);
  else if (n == "hurt") { osc(t, SAW, 800, 100, 0.6, 0.1); for (int i = 0; i < 4; i++) osc(t + i * 0.12, SQUARE, 600 - i * 100, 500 - i * 100, 0.1, 0.06); }
  else if (n == "letter") notes(t, {76, 81, 86}, SQUARE, 0.06, 0.07, 0.15);
  else if (n == "extend") notes(t, {72, 76, 79, 84, 88, 91, 96, 100}, SQUARE, 0.06, 0.08, 0.2);
  else if (n == "hurry") { for (int i = 0; i < 4; i++) osc(t + i * 0.15, SQUARE, 1200, 1200, 0.08, 0.06); }
  else if (n == "zap") { noise(t, 0.4, BANDPASS, 3000, 800, 4, 0.25); osc(t, SAW, 1500, 100, 0.4, 0.06); }
  else if (n == "bossHit") { noise(t, 0.2, LOWPASS, 2000, 200, 1, 0.4); osc(t, SQUARE, 200, 80, 0.2, 0.12); }
  else if (n == "boom") { noise(t, 1.2, LOWPASS, 3000, 50, 1, 0.8, 0.6); osc(t, SINE, 90, 20, 1.0, 0.7); }
  else if (n == "shoot") { noise(t, 0.15, BANDPASS, 1200, 400, 2, 0.12); }
  else if (n == "power") notes(t, {72, 79, 84, 91}, SQUARE, 0.05, 0.07, 0.15);
  else if (n == "menuMove") osc(t, SQUARE, 880, 880, 0.03, 0.04);
  else if (n == "menuOk") { osc(t, SQUARE, 880, 880, 0.05, 0.05); osc(t + 0.05, SQUARE, 1320, 1320, 0.08, 0.05); }
  else if (n == "menuBack") { osc(t, SQUARE, 600, 600, 0.05, 0.05); osc(t + 0.05, SQUARE, 400, 400, 0.08, 0.05); }
  else if (n == "secret") notes(t, {72, 79, 84, 88, 91, 96, 100}, SINE, 0.06, 0.07, 0.4);
  else if (n == "secretOff") notes(t, {84, 79, 72, 67}, SINE, 0.07, 0.07, 0.3);
}
static void doJingle(const std::string& name) {
  doStopMusic();
  double t = now + 0.05;
  static const std::map<std::string, std::vector<std::pair<int, double>>> SEQ = {
    {"clear", {{72, 0.12}, {76, 0.12}, {79, 0.12}, {84, 0.36}, {83, 0.12}, {84, 0.6}}},
    {"gameover", {{69, 0.4}, {65, 0.4}, {62, 0.4}, {57, 1.2}}},
    {"rank", {{72, 0.15}, {76, 0.15}, {79, 0.15}, {84, 0.45}, {79, 0.15}, {84, 0.9}}},
  };
  auto it = SEQ.find(name);
  if (it == SEQ.end()) return;
  for (auto& [m, d] : it->second) { voiceLead(t, (float)m, d * 0.95, "square"); voiceLead(t, (float)(m - 12), d * 0.95, "soft"); t += d; }
}

/* ---------- the C64-style chip of sid.js ----------
   Three voices that keep running: one sawtooth and one triangle oscillator, a looping noise buffer and a pulse made
   of the sawtooth minus a delayed copy of it (delay = width / frequency). Per voice a gain for every waveform and an
   ADSR envelope (setTargetAtTime). Voice 1 (bass and drums) runs through a resonant low-pass filter. Everything is
   set in 50 Hz frames with setValueAtTime, as in the browser, and the events keep their exact times here. */
namespace Chip {
static const double FR = 1.0 / 50;
struct SetQ {
  std::deque<std::pair<double, float>> q;
  float v;
  explicit SetQ(float v0 = 0) : v(v0) {}
  void set(double t, float x) {
    auto it = q.end();
    while (it != q.begin() && (it - 1)->first > t) --it;
    if (it != q.begin() && (it - 1)->first == t) { (it - 1)->second = x; return; }  // same time: replaces
    q.insert(it, {t, x});
  }
  void cancel(double t) { while (!q.empty() && q.back().first >= t) q.pop_back(); }
  // apply the events up to time t; true if the value changed
  bool at(double t) { bool ch = false; while (!q.empty() && q.front().first <= t) { v = q.front().second; q.pop_front(); ch = true; } return ch; }
};
struct Target { double t; float v; double tau; };
struct Env {
  std::deque<Target> q;
  float g = 0, tv = 0; double k = 0; bool active = false;
  void target(double t, float v, double tau) {
    auto it = q.end();
    while (it != q.begin() && (it - 1)->t > t) --it;
    if (it != q.begin() && (it - 1)->t == t) { *(it - 1) = {t, v, tau}; return; }
    q.insert(it, {t, v, tau});
  }
  void cancel(double t) { while (!q.empty() && q.back().t >= t) q.pop_back(); }
  float step(double t) {
    while (!q.empty() && q.front().t <= t) { tv = q.front().v; k = std::exp(-1.0 / (q.front().tau * SR)); active = true; q.pop_front(); }
    if (active) g = (float)(tv + (g - tv) * k);
    return g;
  }
};
static const float WAVEG[4] = {0.36f, 0.3f, 0.62f, 0.34f};  // pulse, saw, tri, noise
enum { PULSE, SAWW, TRIW, NOISE };
struct V {
  SetQ freq{440}, delay{0}, rate{1}, wave{-1};
  Env env;
  double ph = 0, nz = 0;
  std::vector<float> hist; size_t hp = 0;  // the sawtooth for the delay line
  int waveSched = -1;  // the waveform the scheduler last set (v.wave), -1 = none
};
struct Biq {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void set(bool low, double f, double qdb) {
    f = std::min(std::max(f, 1.0), SR * 0.4995);
    double w = 2 * M_PI * f / SR, s = std::sin(w), c = std::cos(w), al = s / (2 * std::pow(10.0, qdb / 20.0)), a0 = 1 + al;
    if (low) { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; } else { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; }
    b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  float run(float x) { double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return (float)y; }
};
static V v[3];
static SetQ filtF{2000};
static Biq filt, hpf;
static std::vector<float> noiseBuf;
static bool ready = false;
static void init() {
  noiseBuf.resize(SR);
  for (auto& x : noiseBuf) x = rnd() * 2 - 1;
  for (auto& x : v) { x.hist.assign((size_t)(SR * 0.1) + 4, 0.f); }
  filt.set(true, 2000, 5);
  hpf.set(false, 28, 1);
  ready = true;
}
static float mtofD(double m) { return (float)(440.0 * std::pow(2.0, (m - 69) / 12.0)); }
static void frame(V& x, double t, double midi, int wave, double pw, float noiseRate = 0) {
  float f = mtofD(midi);
  x.freq.set(t, f);
  x.delay.set(t, (float)std::min(0.099, pw / f));
  if (noiseRate) x.rate.set(t, noiseRate);
  if (x.waveSched != wave) { x.wave.set(t, (float)wave); x.waveSched = wave; }
}
static void gate(V& x, double t, double tOff, float peak, double atk, double dec, float sus, double rel) {
  x.env.target(t, peak, atk);
  x.env.target(t + atk * 3, peak * sus, dec);
  x.env.target(tOff, 0, rel);
}
static void silence(double t) {
  for (auto& x : v) { x.freq.cancel(t); x.delay.cancel(t); x.rate.cancel(t); x.wave.cancel(t); x.env.cancel(t); x.waveSched = -1; x.env.target(t, 0, 0.015); }
  filtF.cancel(t);
}
/* instruments */
static double pwLead(double t) { return 0.5 + 0.32 * std::sin(t * 2 * M_PI * 0.55); }
static double pwArp(double t) { return 0.5 + 0.22 * std::sin(t * 2 * M_PI * 1.4 + 1); }
static void lead(double t, double dur, double midi) {
  V& x = v[0];
  int n = (int)std::ceil(dur / FR);
  for (int k = 0; k < n; k++) {
    double tk = t + k * FR, vib = k > 9 ? std::sin((k - 9) * 0.78) * 0.28 * std::min(1.0, (k - 9) / 8.0) : 0;  // vibrato after 10 frames
    frame(x, tk, midi + vib, PULSE, pwLead(tk));
  }
  gate(x, t, t + std::max(FR, dur - 0.018), 1, 0.003, 0.14, 0.62f, 0.035);
}
struct ChordC { int pc; std::vector<int> iv; };
static void arp(double t, double dur, const ChordC& ch) {
  V& x = v[2];
  int n = (int)std::ceil(dur / FR), base = 60 + ch.pc - (ch.pc > 7 ? 12 : 0);
  for (int k = 0; k < n; k++) { double tk = t + k * FR; frame(x, tk, base + ch.iv[k % 3], PULSE, pwArp(tk)); }  // 50 Hz arpeggio
  gate(x, t, t + std::max(FR, dur - 0.012), 0.75f, 0.002, 0.09, 0.5f, 0.03);
}
static void bassNote(double t, double dur, int midi, int from = 0) {
  V& x = v[1];
  int n = (int)std::ceil(dur / FR);
  for (int k = from; k < n; k++) {
    double tk = t + k * FR; frame(x, tk, midi, PULSE, 0.42);
    filtF.set(tk, (float)(380 + 2400 * std::exp(-(k - from) / 3.2)));  // filter sweep, the squelchy chip bass
  }
}
struct DrumStep { int wave; int midi; float nr; };
static const std::vector<DrumStep> KICK = {{NOISE, 60, 0.9f}, {PULSE, 58, 0}, {PULSE, 51, 0}, {PULSE, 45, 0}, {PULSE, 40, 0}};
static const std::vector<DrumStep> SNARE = {{NOISE, 60, 1}, {PULSE, 55, 0}, {NOISE, 60, 0.75f}, {NOISE, 60, 0.6f}, {NOISE, 60, 0.5f}, {NOISE, 60, 0.42f}, {NOISE, 60, 0.36f}};
static void drum(double t, double dur, const std::vector<DrumStep>& tab, int root) {
  V& x = v[1];
  for (size_t k = 0; k < tab.size(); k++) { double tk = t + k * FR; frame(x, tk, tab[k].midi, tab[k].wave, 0.5, tab[k].nr); filtF.set(tk, 9000); }
  if (root >= 0) { bassNote(t, dur, root, (int)tab.size()); gate(x, t, t + std::max(FR, dur - 0.012), 1, 0.001, 0.12, 0.6f, 0.025); }  // the kick ends in the bass note
  else gate(x, t, t + std::min(dur - 0.01, tab.size() * FR), 0.9f, 0.001, 0.1, 0.9f, 0.02);
}
/* songs */
struct CSong {
  float bpm; int bar = 16;
  std::vector<std::vector<ChordC>> chords;  // one or two chords per bar
  std::map<int, std::pair<double, int>> mel;  // step -> (midi, steps)
  int melLen = 1;
  std::string bass, arp;
};
static CSong prepC(float bpm, int bar, const std::string& chords, const std::string& mel, const std::string& bass, const std::string& arpPat, int lt) {
  CSong s; s.bpm = bpm; s.bar = bar; s.bass = bass; s.arp = arpPat;
  std::istringstream cs(chords); std::string tok;
  while (cs >> tok) {
    std::vector<ChordC> bar2; std::string part; std::istringstream ps(tok);
    while (std::getline(ps, part, ',')) { Chord c = parseChord(part); bar2.push_back({c.pc, c.iv}); }
    s.chords.push_back(bar2);
  }
  std::istringstream ms(mel); int pos = 0;
  while (ms >> tok) {
    size_t c = tok.find(':');
    std::string n = tok.substr(0, c);
    int d = c == std::string::npos ? 1 : std::max(1, std::atoi(tok.c_str() + c + 1));
    if (n != "r") s.mel[pos] = {noteToMidi(n) + lt, d};
    pos += d;
  }
  s.melLen = std::max(1, pos);
  return s;
}
// an older song definition of sound.js, mapped onto the three chip voices
static CSong fromOld(const SongDef& def) {
  const int BL = 16;
  const Drums& d = DR.at(def.drums ? def.drums : "none");
  std::string bass;
  for (int i = 0; i < BL; i++) {
    char b = i < (int)std::strlen(def.bass) ? def.bass[i] : '.';
    bass += d.k[i] == 'x' ? 'K' : d.s[i] == 'x' ? 'S' : std::string("RO5b").find(b) != std::string::npos ? b : '.';
  }
  std::string arpPat = def.arp ? std::string("x.x.x.x.x.x.x.x.") : def.pad ? "x" + std::string(BL - 2, '.') + "-" : std::string("..x-..x-..x-..x-");
  return prepC(def.bpm, BL, def.chords, def.mel, bass, arpPat, -12);
}
// the main theme (original)
static const std::string A1 = "g4:2 g4:1 r:1 c5:2 e5:2 d5:2 c5:2 g4:4  a4:2 a4:1 r:1 c5:2 e5:2 d5:4 c5:4  f4:2 a4:2 c5:2 f5:2 e5:2 d5:2 c5:2 a4:2  b4:2 d5:2 g5:4 f5:2 e5:2 d5:4 "
                              "g4:2 g4:1 r:1 c5:2 e5:2 g5:2 e5:2 c5:4  a5:2 g5:2 e5:2 c5:2 d5:2 e5:2 c5:4 ";
static const std::string A_END1 = "d5:2 f5:2 a5:2 f5:2 g5:2 b5:2 d6:4  c6:4 g5:2 e5:2 c5:4 r:4 ";
static const std::string A_END2 = "f5:2 e5:2 d5:2 c5:2 b4:2 d5:2 g5:4  c6:2 r:2 c6:2 b5:2 c6:4 r:4 ";
static const std::string Bp = "a5:4 g5:2 f5:2 c5:4 a4:4  b4:2 d5:2 g5:2 b5:2 a5:4 g5:4  e5:2 g5:2 b5:4 a5:2 g5:2 e5:4  c6:2 b5:2 a5:2 e5:2 c5:4 e5:4 "
                              "f5:2 e5:2 f5:2 a5:2 c6:4 a5:4  g5:2 f5:2 g5:2 b5:2 d6:4 b5:4  e6:2 d6:2 c6:2 g5:2 e5:2 g5:2 c6:4  b5:2 a5:2 g5:2 f5:2 d5:2 b4:2 g4:4 ";
static const std::string CA = "C Am F G C Am Dm,G C ", CB = "F G Em Am F G C G7 ";
static CSong theme(float bpm) { return prepC(bpm, 16, CA + CA + CB + CA, A1 + A_END1 + A1 + A_END2 + Bp + A1 + A_END2, "K.O.S.O.R.O.S.O.", "..x-..x-..x-..x-", 0); }
static std::map<std::string, CSong> cache;
static const CSong* song(const std::string& name) {
  auto it = cache.find(name);
  if (it != cache.end()) return &it->second;
  static const std::set<std::string> THEME = {"title", "candy", "jungle", "ice", "volcano", "castle"};  // the theme in every world
  if (THEME.count(name) || name == "theme") return &(cache[name] = theme(156));
  if (name == "hurry") return &(cache[name] = theme(200));
  auto d = SONGS.find(name);
  if (d == SONGS.end()) return nullptr;
  return &(cache[name] = fromOld(d->second));
}
/* player */
static const CSong* cur = nullptr;
static long stepN = 0;
static double nextT = 0;
static std::string playing;
static int runLen(const std::string& pat, int i, int BL) { int n = 1; while (i + n < BL && pat[i + n] == '.') n++; return n; }
static void play(const CSong* s, double t) { silence(t); cur = s; stepN = 0; nextT = t + 0.06; }
static void stop(double t) { cur = nullptr; silence(t); }
static void until(double tEnd) {
  if (!cur) return;
  const CSong& s = *cur;
  double sd = 60.0 / s.bpm / 4;
  while (nextT < tEnd) {
    double t = nextT;
    int BL = s.bar, st = (int)(stepN % BL), bar = (int)((stepN / BL) % (long)s.chords.size());
    const auto& cs = s.chords[bar];
    const ChordC& ch = cs.size() > 1 && st >= BL / 2 ? cs[1] : cs[0];
    auto ev = s.mel.find((int)(stepN % s.melLen));
    if (ev != s.mel.end() && ev->second.first >= 0) lead(t, ev->second.second * sd, ev->second.first);
    char b = st < (int)s.bass.size() ? s.bass[st] : '.';
    if (b != '.') {
      int root = 36 + ch.pc; if (root > 43) root -= 12;
      double dur = runLen(s.bass, st, BL) * sd;
      if (b == 'K') drum(t, dur, KICK, root);
      else if (b == 'S') drum(t, dur, SNARE, -1);
      else { int m = b == 'O' ? root + 12 : b == '5' ? root + 7 : b == 'b' ? root + 6 : root; bassNote(t, dur, m); gate(v[1], t, t + std::max(FR, dur - 0.012), 1, 0.001, 0.12, 0.6f, 0.025); }
    }
    char a = st < (int)s.arp.size() ? s.arp[st] : '.';
    if (a == 'x') arp(t, runLen(s.arp, st, BL) * sd, ch);
    nextT += sd; stepN++;
  }
}
static void playSong(const std::string& name) {
  if (playing == name) return;
  playing = name;
  const CSong* s = song(name);
  if (!s) stop(now); else play(s, now);
}
static void stopMusic() { playing.clear(); stop(now); }
// a short tune on the lead voice (game over)
static void jingle(const std::string& name) {
  static const std::map<std::string, std::vector<std::pair<int, double>>> J = {
    {"clear", {{72, 0.12}, {76, 0.12}, {79, 0.12}, {84, 0.36}, {83, 0.12}, {84, 0.6}}},
    {"gameover", {{69, 0.4}, {65, 0.4}, {62, 0.4}, {57, 1.2}}},
    {"rank", {{72, 0.15}, {76, 0.15}, {79, 0.15}, {84, 0.45}, {79, 0.15}, {84, 0.9}}},
  };
  auto it = J.find(name);
  if (it == J.end()) return;
  playing.clear();
  stop(now);
  double x = now + 0.03;
  for (auto& [m, d] : it->second) { lead(x, d * 0.95, m - 12); x += d; }
}
// the chip's sound of this block, added to the music bus (out gain 0.42, high-pass 28 Hz against the DC of the pulses)
static void render(float* mus, int frames, double t0) {
  if (!ready) init();
  const double dtS = 1.0 / SR;
  const size_t HN = v[0].hist.size();
  for (int i = 0; i < frames; i++) {
    double t = t0 + i * dtS;
    if (filtF.at(t)) filt.set(true, filtF.v, 5);
    float sum = 0, bassIn = 0;
    for (int k = 0; k < 3; k++) {
      V& x = v[k];
      x.freq.at(t); x.delay.at(t); x.rate.at(t); x.wave.at(t);
      double f = x.freq.v, dph = std::min(0.49, std::fabs(f) * dtS);
      float saw = wave(SAW, x.ph, dph), tri = wave(TRI, x.ph, dph);
      x.ph += f * dtS; x.ph -= std::floor(x.ph);
      // the delay line: the sawtooth delayed by the pulse width, linear interpolation
      x.hist[x.hp] = saw;
      double dS = x.delay.v * SR;
      double rp = (double)x.hp - dS;
      while (rp < 0) rp += HN;
      size_t i0 = (size_t)rp % HN, i1 = (i0 + 1) % HN;
      double fr = rp - std::floor(rp);
      float delayed = dS < 1e-9 ? saw : (float)(x.hist[i0] * (1 - fr) + x.hist[i1] * fr);
      x.hp = (x.hp + 1) % HN;
      // the looping noise buffer at its playback rate
      size_t n0 = (size_t)x.nz % noiseBuf.size(), n1 = (n0 + 1) % noiseBuf.size();
      float nfr = (float)(x.nz - std::floor(x.nz)), noise = noiseBuf[n0] * (1 - nfr) + noiseBuf[n1] * nfr;
      x.nz += x.rate.v; if (x.nz >= noiseBuf.size()) x.nz -= noiseBuf.size();
      int w = (int)x.wave.v;
      float s = w == PULSE ? (saw - delayed) * WAVEG[0] : w == SAWW ? saw * WAVEG[1] : w == TRIW ? tri * WAVEG[2] : w == NOISE ? noise * WAVEG[3] : 0.f;
      float e = x.env.step(t);
      if (k == 1) bassIn = s * e; else sum += s * e;
    }
    float out = (sum + filt.run(bassIn)) * 0.42f;
    mus[i] += hpf.run(out);
  }
}
}  // namespace Chip

/* ---------- commands from the game thread ---------- */
struct Cmd { int kind; std::string name; float v; };
static std::mutex mtx;
static std::vector<Cmd> queue, taken;
static void post(int kind, const std::string& name = "", float v = 0) { std::lock_guard<std::mutex> l(mtx); queue.push_back({kind, name, v}); }
void playSong(const std::string& name) { post(0, name); }
void stopMusic() { post(1); }
void sfx(const std::string& name) { post(2, name); }
void jingle(const std::string& name) { post(3, name); }
void setMusicVol(float v) { post(4, "", v); }
void setSfxVol(float v) { post(5, "", v); }
void setMuted(bool m) { post(6, "", m ? 1.f : 0.f); }
double time() { return now; }

void init(int sampleRate) {
  SR = sampleRate;
  Rev::init();
  dline.assign((size_t)(SR * 1.6), 0);
  Comp::init();
  voices.reserve(256);
}

/* ---------- rendering ---------- */
static const int SUB = 16;  // parameters are evaluated every 16 samples and interpolated in between
static void renderVoice(Voice& v, int frames, double t0) {
  const double dtS = 1.0 / SR;
  for (int s0 = 0; s0 < frames; s0 += SUB) {
    int n = std::min(SUB, frames - s0);
    double ta = t0 + s0 * dtS, tb = ta + n * dtS;
    if (tb <= v.t0 || ta >= v.t1) continue;
    ta = std::max(ta, v.t0);  // parameters before the start keep their default values: never interpolate from those
    float ga = v.g.at(ta), gb = v.g.at(tb);
    float la = 0, lb = 0;
    if (v.lfo) { la = v.lfoDepth.at(ta); lb = v.lfoDepth.at(tb); }
    if (v.ft != NOFILTER) coeffs(v, v.ff.at(ta));
    float fa[6], fb[6];
    for (int k = 0; k < v.nosc; k++) { fa[k] = v.osc[k].f.at(ta); fb[k] = v.osc[k].f.at(tb); }
    for (int i = 0; i < n; i++) {
      double tt = t0 + (s0 + i) * dtS;
      if (tt < v.t0 || tt >= v.t1) continue;
      float u = (float)((tt - ta) / (tb - ta));
      float mod = 0;
      if (v.lfo) { mod = (la + (lb - la) * u) * (float)std::sin(v.lfoPh * 2 * M_PI); v.lfoPh += v.lfoF * dtS; if (v.lfoPh >= 1) v.lfoPh -= 1; }
      float x = 0;
      for (int k = 0; k < v.nosc; k++) {
        Osc& o = v.osc[k];
        double f = (fa[k] + (fb[k] - fa[k]) * u + mod) * o.det;
        double dph = std::min(0.49, std::fabs(f) * dtS);
        x += wave(o.wave, o.ph, dph);
        o.ph += f * dtS;
        o.ph -= std::floor(o.ph);
      }
      if (v.noise) x += rnd() * 2 - 1;
      if (v.ft != NOFILTER) {
        float y = v.b0 * x + v.b1 * v.x1 + v.b2 * v.x2 - v.a1 * v.y1 - v.a2 * v.y2;
        v.x2 = v.x1; v.x1 = x; v.y2 = v.y1; v.y1 = y; x = y;
      }
      x *= ga + (gb - ga) * u;
      int j = s0 + i;
      if (v.mus) bMus[j] += x * v.mus;
      if (v.dly) bDly[j] += x * v.dly;
      if (v.rev) bRev[j] += x * v.rev;
      if (v.sfx) bSfx[j] += x * v.sfx;
      if (v.revS) bRevS[j] += x * v.revS;
    }
  }
}

void render(float* out, int frames) {
  {
    std::lock_guard<std::mutex> l(mtx);
    taken.swap(queue);
  }
  for (Cmd& c : taken) {
    switch (c.kind) {
      case 0: Chip::playSong(c.name); break;
      case 1: Chip::stopMusic(); break;
      case 2: doSfx(c.name, now + 0.005); break;
      case 3: Chip::jingle(c.name); break;
      case 4: musicVol = c.v; break;
      case 5: sfxVol = c.v; break;
      case 6: muted = c.v > 0.5f; break;
    }
  }
  taken.clear();
  double tEnd = now + (double)frames / SR;
  Chip::until(tEnd);
  for (auto* b : {&bMus, &bDly, &bRev, &bSfx, &bRevS}) b->assign(frames, 0.f);
  for (Voice& v : voices) renderVoice(v, frames, now);
  Chip::render(bMus.data(), frames, now);
  voices.erase(std::remove_if(voices.begin(), voices.end(), [&](const Voice& v) { return v.t1 <= tEnd; }), voices.end());

  float tgm = musicVol * 0.5f, tgs = sfxVol;
  size_t dl = dline.size();
  for (int i = 0; i < frames; i++) {
    gm += (tgm - gm) * 0.002f; gs += (tgs - gs) * 0.002f;
    // echo of the lead voice
    size_t dsmp = (size_t)std::lround(delayTime * SR);
    float d = dline[(dpos + dl - dsmp) % dl];
    dline[dpos] = bDly[i] + 0.33f * d;
    dpos = (dpos + 1) % dl;
    float mus = bMus[i] + 0.3f * d;
    float rl, rr;
    Rev::process(bRev[i] * 0.35f * gm + bRevS[i] * 0.45f * gs, rl, rr);
    float dry = mus * gm + bSfx[i] * gs;
    float l = dry + rl, r = dry + rr;
    // mute: setTargetAtTime(0 or 1, now, 0.02)
    masterG += ((muted ? 0.f : 1.f) - masterG) * (1 - std::exp(-1.f / (0.02f * SR)));
    l *= masterG; r *= masterG;
    if (!noComp) Comp::process(l, r);
    out[i * 2] = l;
    out[i * 2 + 1] = r;
  }
  frameNo += frames;
  now = (double)frameNo / SR;
}
}  // namespace Synth
