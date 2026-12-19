// FEATHER FRENZY (native): the browser version's Web Audio synthesizer, ported (js/audio.js).
//
// Graph as in the browser:
//   music voices -> music bus (music volume * 0.5) -> master -> compressor -> output
//   lead voice   -> echo (delay 3/4 beat, feedback 0.33, out 0.3) -> music bus
//   music voices -> reverb (convolver, generated noise impulse response 1.8 s) -> 0.28 -> music bus
//   effects      -> effect bus (effect volume) -> master;  some effects -> reverb -> 0.3 -> effect bus
// Both reverbs use the same impulse response, so they share one convolver here: its input is the sum of both sends,
// each scaled by its bus volume (the browser scales after the reverb; the difference is the tail of a volume change).
#include "synth.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <map>
#include <mutex>
#include <optional>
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
  Ev ev[12];
  int n = 0;
  void add(int type, double t, float v, float tau = 0) {
    // Chrome replaces an event of the same type at the same time
    for (int k = 0; k < n; k++) if (ev[k].type == type && ev[k].t == t) { ev[k] = {type, t, v, tau}; return; }
    if (n >= 12) return;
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
  bool fm = false; Param fmDepth;  // FM: osc[1] modulates the frequency of osc[0] and is not heard itself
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
  // impulse response as in A.init(): noise * (1 - i/len)^2.6, two channels, 1.8 s; normalized like ConvolverNode
  int len = (int)std::floor(SR * 1.8);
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
static void voiceLead(double t, float midi, double dur, const std::string& kind, float vol = 1) {
  float f = mtof(midi);
  Voice& v = newVoice(t, t + dur + 0.6);
  bool soft = kind == "soft", saw = kind == "saw";
  v.add(saw ? SAW : soft ? TRI : SQUARE, f);
  Osc& o2 = v.add(soft ? SINE : SAW, f);
  o2.det = std::pow(2.f, 9 / 1200.f);
  // vibrato that fades in, as on the classic tracker leads
  v.lfo = true; v.lfoF = 5.6f;
  v.lfoDepth.base = 0; v.lfoDepth.set(0, t); v.lfoDepth.lin(f * 0.012f, t + std::min(0.35, dur));
  v.ft = LOWPASS; v.fq = 2;
  v.ff.set(soft ? 1800.f : 1200.f, t);
  v.ff.lin(soft ? 2400.f : 3800.f, t + 0.03);
  v.ff.target(soft ? 1600.f : 2200.f, t + 0.05, 0.2f);
  float lvl = (soft ? 0.11f : saw ? 0.07f : 0.06f) * vol;
  env(v.g, t, 0.008, lvl, dur * 0.9, 0.07, lvl * 0.75f);
  v.mus = 1; v.dly = 1; v.rev = 1;
}
// plucked metallic lead and an FM bell
static void voicePluck(double t, float midi, double dur, float vol = 1) {
  float f = mtof(midi);
  Voice& v = newVoice(t, t + dur + 0.1);
  v.add(SQUARE, f);
  Osc& o2 = v.add(SAW, f * 2);
  o2.det = std::pow(2.f, 6 / 1200.f);
  v.ft = LOWPASS; v.fq = 6;
  v.ff.set(6000, t); v.ff.exp(700, t + std::min(0.35, dur));
  v.g.set(0.0001f, t); v.g.lin(0.075f * vol, t + 0.004); v.g.exp(0.002f, t + std::max(0.12, dur * 0.95));
  v.mus = 1; v.dly = 1; v.rev = 1;
}
static void voiceFM(double t, float midi, double dur, float vol = 1) {
  float f = mtof(midi);
  Voice& v = newVoice(t, t + dur + 0.35);
  v.add(SINE, f);         // carrier
  v.add(SINE, f * 3.5f);  // modulator: its output, times the depth, moves the carrier's frequency
  v.fm = true;
  v.fmDepth.set(f * 4, t); v.fmDepth.exp(f * 0.3f, t + dur);
  v.g.set(0.0001f, t); v.g.lin(0.12f * vol, t + 0.005); v.g.exp(0.002f, t + dur + 0.3);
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
static void kick(double t, float vol = 0.9f) {
  Voice& v = newVoice(t, t + 0.32);
  Osc& o = v.add(SINE, 160);
  o.f.set(160, t); o.f.exp(42, t + 0.12);
  v.g.set(vol, t); v.g.exp(0.001f, t + 0.3);
  v.mus = 1;
}
static void snare(double t, float vol = 1) {
  Voice& n = newVoice(t, t + 0.2);
  n.noise = true; n.ft = BANDPASS; n.ff.base = 1900; n.fq = 0.8f;
  n.g.set(0.32f * vol, t); n.g.exp(0.001f, t + 0.17);
  n.mus = 1; n.rev = 1;
  Voice& v = newVoice(t, t + 0.12);
  Osc& o = v.add(TRI, 220);
  o.f.set(220, t); o.f.exp(140, t + 0.08);
  v.g.set(0.25f * vol, t); v.g.exp(0.001f, t + 0.1);
  v.mus = 1;
}
static void hat(double t, bool open) {
  double d = open ? 0.18 : 0.04;
  Voice& v = newVoice(t, t + d + 0.02);
  v.noise = true; v.ft = HIGHPASS; v.ff.base = 7500; v.fq = 1;
  v.g.set(open ? 0.07f : 0.06f, t); v.g.exp(0.001f, t + d);
  v.mus = 1;
}
static void lead(const std::string& kind, double t, float midi, double dur) {
  if (kind == "pluck") voicePluck(t, midi, dur);
  else if (kind == "fm") voiceFM(t, midi, dur);
  else voiceLead(t, midi, dur, kind);
}

/* ---------- songs (audio.js): a chord progression, a bass and drum pattern, arpeggio, pad and a tune, looped ---------- */
struct Drums { std::string k, s, h; };
static const std::map<std::string, Drums> DR = {
  {"rock", {"x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.xo"}},
  {"drive", {"x...x...x...x...", "....x.......x..x", ".xx..xx..xx..xxo"}},
  {"calm", {"x.........x.....", "....x.......x...", "x...x...x...x..."}},
  {"half", {"x.......x.......", "........x.......", "x.x.x.x.x.x.x.x."}},
};
struct SongDef { float bpm; const char* drums; const char* bass; int arp; bool pad; const char* lead; const char* chords; const char* mel; };
static const std::map<std::string, SongDef> SONGS = {
  // a lively folk tune for the title screen
  {"title", {132, "rock", "R...5...R.R.5...", 1, false, "square", "D D G A D D G A Bm Bm G G D A D D",
    "a5:2 d6:2 f#6:2 a6:2 f#6:2 d6:2 e6:2 f#6:2 g6:4 f#6:2 e6:2 d6:4 e6:4 "
    "f#6:2 a6:2 d7:2 a6:2 f#6:2 d6:2 a5:2 d6:2 g6:4 b6:4 a6:2 g6:2 f#6:2 e6:2 "
    "f#6:4 d6:4 b5:4 d6:4 g6:2 f#6:2 e6:2 d6:2 b5:8 "
    "d6:2 f#6:2 a6:2 f#6:2 e6:2 c#6:2 a5:4 d6:12 r:4"}},
  {"select", {110, "calm", "R...5...R...5.O.", 2, true, "pluck", "G G C D G Em C D",
    "d6:2 g6:2 b6:4 a6:2 g6:2 e6:4 g6:4 e6:2 c6:2 a5:4 d6:8 "
    "b5:2 d6:2 g6:4 e6:4 g6:4 c6:2 e6:2 g6:4 a6:4 f#6:4 d6:8"}},
  {"results", {96, "half", "R.......5.......", 2, true, "fm", "C Am F G C Am F G",
    "e6:4 g6:4 c7:8 a6:4 g6:4 e6:8 f6:4 a6:4 c7:4 a6:4 g6:16 "
    "e6:4 c6:4 g5:8 a5:4 c6:4 e6:8 d6:4 f6:4 a6:4 f6:4 g6:16"}},
  {"moor", {120, "calm", "R...5...R.R.5...", 2, false, "pluck", "D D G G D D A A Bm Bm G G D A D D",
    "f#6:2 a6:2 d7:2 a6:2 f#6:4 d6:4 g6:2 b6:2 d7:2 b6:2 g6:8 "
    "f#6:2 a6:2 d7:2 f#7:2 e7:4 c#7:4 a6:2 c#7:2 e7:2 c#7:2 a6:8 "
    "b6:2 a6:2 f#6:2 d6:2 b5:8 g6:2 f#6:2 e6:2 d6:2 b5:8 "
    "a5:2 d6:2 f#6:2 a6:2 g6:4 e6:4 d6:12 r:4"}},
  {"farm", {138, "rock", "R.5.R.5.R.5.O.5.", 0, false, "square", "G G C G G G D D G G C C G D G G",
    "g5:2 b5:2 d6:2 b5:2 g5:2 b5:2 d6:4 e6:2 g6:2 e6:2 c6:2 d6:8 "
    "b5:2 d6:2 g6:2 d6:2 b5:4 g5:4 a5:2 b5:2 c6:2 d6:2 a5:8 "
    "g5:2 b5:2 d6:2 g6:2 e6:4 c6:4 e6:2 g6:2 e6:2 c6:2 a5:8 "
    "b5:2 d6:2 b5:2 g5:2 a5:2 f#5:2 d5:4 g5:12 r:4"}},
  {"forest", {104, "half", "R.......R.5.....", 2, true, "fm", "Em Em C C G G D D Em Em C C Am B Em Em",
    "e6:4 g6:4 b6:4 g6:4 c7:4 b6:4 g6:8 d7:4 b6:4 g6:4 b6:4 a6:4 f#6:4 d6:8 "
    "e6:4 g6:4 b6:4 e7:4 e7:4 c7:4 g6:8 a6:4 c7:4 e7:4 c7:4 b6:4 a6:4 g6:2 f#6:2 e6:16"}},
  {"lake", {100, "calm", "R.......5.......", 2, true, "pluck", "F F Dm Dm Bb Bb C C F F Dm Dm Bb C F F",
    "c6:4 f6:4 a6:4 c7:4 a6:4 f6:4 d6:8 bb5:4 d6:4 f6:4 bb6:4 g6:8 e6:8 "
    "f6:4 a6:4 c7:8 d7:4 c7:4 a6:8 bb6:4 a6:4 g6:4 f6:4 g6:4 e6:4 f6:8"}},
  {"castle", {116, "drive", "R..R..5.R..R..O.", 1, true, "saw", "Dm Dm Bb Bb C C A A Dm Dm Bb Bb Gm A Dm Dm",
    "d6:2 f6:2 a6:4 g6:2 f6:2 e6:4 d6:4 f6:4 bb6:4 a6:4 g6:2 f6:2 g6:4 e6:4 c6:8 "
    "c#6:4 e6:4 a6:8 d6:2 f6:2 a6:4 d7:4 a6:4 bb6:4 a6:4 g6:4 f6:4 "
    "g6:4 bb6:4 d7:4 bb6:4 a6:4 e6:4 c#6:4 e6:4 d6:16"}},
  {"winter", {92, "calm", "R.......5...R...", 2, true, "fm", "A A F#m F#m D D E E A A F#m F#m D E A A",
    "e6:4 a6:4 c#7:4 e7:4 c#7:4 a6:4 f#6:8 d6:4 f#6:4 a6:4 d7:4 b6:8 g#6:8 "
    "a6:4 c#7:4 e7:8 f#7:4 e7:4 c#7:8 d7:4 c#7:4 b6:4 a6:4 b6:4 g#6:4 a6:8"}},
  {"village", {126, "rock", "R...5...R...O...", 1, false, "pluck", "Am Am F F C C G G Am Am F F Dm E Am Am",
    "a5:2 c6:2 e6:2 a6:2 g6:2 e6:2 c6:4 f6:2 a6:2 c7:2 a6:2 f6:8 "
    "e6:2 g6:2 c7:2 g6:2 e6:4 c6:4 d6:2 g6:2 b6:2 g6:2 d6:8 "
    "c6:2 e6:2 a6:2 e6:2 c6:4 a5:4 f6:2 e6:2 d6:2 c6:2 a5:8 "
    "d6:2 f6:2 a6:2 f6:2 e6:2 g#6:2 b6:4 a6:12 r:4"}},
  {"night", {88, "half", "R.......R.....5.", 2, true, "soft", "Cm Cm Ab Ab Eb Eb G G Cm Cm Ab Ab Fm G Cm Cm",
    "g5:4 c6:4 eb6:8 d6:4 c6:4 g5:8 ab5:4 c6:4 eb6:4 ab6:4 g6:16 "
    "eb6:4 g6:4 c7:8 bb6:4 ab6:4 g6:8 f6:4 ab6:4 g6:4 f6:4 eb6:4 d6:4 c6:8"}},
};
// test runs: songs with one instrument each, to compare with the browser
void addTestSongs() {}

static const int NOTE[7] = {9, 11, 0, 2, 4, 5, 7};  // a b c d e f g
static int noteToMidi(const std::string& n) {
  if (n.size() < 2 || n[0] < 'a' || n[0] > 'g') return -1;
  int m = NOTE[n[0] - 'a'];
  size_t i = 1;
  if (n[i] == '#') { m++; i++; } else if (n[i] == 'b') { m--; i++; }
  if (i >= n.size()) return -1;
  return 12 * (n[i] - '0' + 1) + m;
}
struct Chord { int pc; std::vector<int> iv; };
static Chord parseChord(const std::string& s) {
  static const int PC[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
  int pc = PC[s[0] - 'A'];
  size_t i = 1;
  if (i < s.size() && s[i] == '#') { pc++; i++; } else if (i < s.size() && s[i] == 'b') { pc--; i++; }
  std::string q = s.substr(i);
  static const std::map<std::string, std::vector<int>> QUAL = {{"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"maj7", {0, 4, 7, 11}}, {"m7", {0, 3, 7, 10}}, {"7", {0, 4, 7, 10}}, {"sus4", {0, 5, 7}}, {"dim", {0, 3, 6}}};
  auto it = QUAL.find(q);
  return {(pc + 12) % 12, it == QUAL.end() ? QUAL.at("") : it->second};
}
static std::vector<std::string> split(const char* s) {
  std::vector<std::string> out;
  std::string tok;
  for (const char* p = s;; p++) {
    if (*p == ' ' || *p == 0) { if (!tok.empty()) out.push_back(tok); tok.clear(); if (!*p) break; }
    else tok += *p;
  }
  return out;
}
struct Song {
  const SongDef* def = nullptr;
  Drums drums;
  std::vector<Chord> chords;
  std::map<int, std::pair<int, int>> melody;  // step -> (midi or -1, length in steps)
  int melLen = 1;
};
static std::map<std::string, Song> prepared;
static const Song* prepare(const std::string& name) {
  auto it = prepared.find(name);
  if (it != prepared.end()) return &it->second;
  auto d = SONGS.find(name);
  if (d == SONGS.end()) return nullptr;
  Song s;
  s.def = &d->second;
  s.drums = DR.at(d->second.drums);
  for (auto& c : split(d->second.chords)) s.chords.push_back(parseChord(c));
  int pos = 0;
  for (auto& tok : split(d->second.mel)) {
    size_t c = tok.find(':');
    std::string n = tok.substr(0, c);
    int dur = c == std::string::npos ? 1 : std::max(1, std::atoi(tok.c_str() + c + 1));
    if (n != "r") s.melody[pos] = {noteToMidi(n), dur};
    pos += dur;
  }
  s.melLen = std::max(1, pos);
  return &(prepared[name] = s);
}

static const Song* song = nullptr;
static std::string songName;
static long step = 0;
static double nextTime = 0;

static void scheduleStep(const Song& s, long stp, double t, double sd) {
  const SongDef& d = *s.def;
  int st = (int)(stp % 16), bar = (int)((stp / 16) % (long)s.chords.size());
  const Chord& ch = s.chords[bar];
  auto at = [&](const std::string& p) { return st < (int)p.size() ? p[st] : '.'; };
  if (at(s.drums.k) == 'x') kick(t, 0.9f);
  if (at(s.drums.s) == 'x') snare(t);
  if (at(s.drums.h) == 'x') hat(t, false);
  else if (at(s.drums.h) == 'o') hat(t, true);
  char b = d.bass[st];
  if (b != '.') {
    int root = 36 + ch.pc;
    if (root > 43) root -= 12;
    int m = b == 'O' ? root + 12 : b == '5' ? root + 7 : b == 'b' ? root + 1 : root;
    voiceBass(t, (float)m, sd * 1.5);
  }
  if (d.arp) {
    std::vector<int> tones = ch.iv;
    tones.push_back(12);
    int per = d.arp == 2 ? 1 : 2;  // notes per 16th
    for (int k = 0; k < per; k++) {
      int idx = (int)((stp * per + k) % (long)tones.size());
      voiceArp(t + k * sd / per, (float)(60 + ch.pc + tones[idx] + (ch.pc > 6 ? -12 : 0)), sd / per);
    }
  }
  if (d.pad && st == 0) {
    std::vector<float> m;
    for (int i = 0; i < 3; i++) m.push_back((float)(48 + ch.pc + ch.iv[i]));
    voicePad(t, m, sd * 16);
  }
  auto ev = s.melody.find((int)(stp % s.melLen));
  if (ev != s.melody.end() && ev->second.first >= 0) lead(d.lead, t, (float)ev->second.first, ev->second.second * sd);
}
static void sequence(double until) {
  if (!song) return;
  double sd = 60.0 / song->def->bpm / 4;
  if (nextTime < now - 0.25) nextTime = now + 0.05;
  while (nextTime < until) {
    scheduleStep(*song, step, nextTime, sd);
    nextTime += sd;
    step++;
  }
}
static void doPlaySong(const std::string& name) {
  if (songName == name) return;
  songName = name;
  song = prepare(name);
  if (!song) return;
  step = 0;
  nextTime = now + 0.1;
  delayTime = 60.0 / song->def->bpm * 0.75;
}
static void doStopMusic() { song = nullptr; songName.clear(); }

/* ---------- sound effects ---------- */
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
static void notes(double t, std::initializer_list<float> lst, int type, double stp, float vol, double dur = 0) {
  int i = 0;
  for (float m : lst) { osc(t + i * stp, type, mtof(m), mtof(m), dur > 0 ? dur : stp * 1.6, vol); i++; }
}
static void doSfx(const std::string& n, double t) {
  if (n == "shot") { noise(t, 0.35, LOWPASS, 5000, 300, 0.8f, 0.55f, 0.25f); osc(t, SINE, 120, 40, 0.18, 0.55f); noise(t, 0.05, HIGHPASS, 3000, 2000, 1, 0.25f); }
  else if (n == "empty") { osc(t, SQUARE, 1800, 1600, 0.025, 0.05f); noise(t, 0.03, BANDPASS, 2500, 2000, 4, 0.08f); }
  else if (n == "shell") { osc(t, SQUARE, 900, 700, 0.03, 0.04f); noise(t, 0.05, BANDPASS, 1800, 1200, 3, 0.07f); }
  else if (n == "pump") { noise(t, 0.08, BANDPASS, 1200, 700, 2, 0.18f); noise(t + 0.12, 0.07, BANDPASS, 1600, 900, 2, 0.2f); osc(t + 0.12, SQUARE, 300, 200, 0.04, 0.05f); }
  else if (n == "squawk") { float f = 1 + rnd() * 0.25f; osc(t, SAW, 1500 * f, 700 * f, 0.18, 0.08f); osc(t + 0.05, SQUARE, 1200 * f, 500 * f, 0.15, 0.05f); noise(t, 0.1, BANDPASS, 2000, 1200, 3, 0.05f); }
  else if (n == "cluck") { osc(t, SQUARE, 700, 500, 0.05, 0.04f); osc(t + 0.09, SQUARE, 760, 520, 0.05, 0.035f); }
  else if (n == "thud") { osc(t, SINE, 140, 60, 0.12, 0.25f); noise(t, 0.08, LOWPASS, 700, 200, 1, 0.12f); }
  else if (n == "wood") { osc(t, TRI, 420, 260, 0.08, 0.15f); noise(t, 0.06, BANDPASS, 900, 600, 3, 0.12f); }
  else if (n == "metal") { osc(t, TRI, 2100, 1900, 0.25, 0.08f); osc(t, SQUARE, 1330, 1300, 0.15, 0.025f); }
  else if (n == "ding") { osc(t, SINE, 880, 880, 1.6, 0.12f); osc(t, SINE, 1760, 1760, 1.6, 0.05f); osc(t, SINE, 2640, 2640, 1.6, 0.03f); }
  else if (n == "splash") { noise(t, 0.45, LOWPASS, 3000, 400, 1, 0.25f, 0.2f); osc(t, SINE, 300, 120, 0.12, 0.08f); }
  else if (n == "moo") { osc(t, SAW, 140, 110, 0.9, 0.12f); osc(t, SAW, 142, 112, 0.9, 0.06f); }
  else if (n == "baa") { for (int i = 0; i < 6; i++) osc(t + i * 0.07, SAW, 380, 360, 0.07, 0.05f); }
  else if (n == "hoot") { osc(t, SINE, 420, 380, 0.25, 0.12f); osc(t + 0.35, SINE, 400, 330, 0.45, 0.12f); }
  else if (n == "honk") { osc(t, SQUARE, 330, 300, 0.2, 0.08f); osc(t + 0.25, SQUARE, 330, 290, 0.25, 0.08f); }
  else if (n == "meow") { osc(t, TRI, 600, 900, 0.15, 0.08f); osc(t + 0.15, TRI, 900, 500, 0.3, 0.08f); }
  else if (n == "neigh") { for (int i = 0; i < 8; i++) osc(t + i * 0.05, SAW, 700.f - i * 40, 650.f - i * 40, 0.06, 0.06f); }
  else if (n == "squeak") { osc(t, SINE, 1800, 2600, 0.08, 0.06f); osc(t + 0.1, SINE, 2000, 2800, 0.08, 0.05f); }
  else if (n == "engine") { osc(t, SAW, 70, 90, 2.4, 0.07f); noise(t, 2.4, LOWPASS, 400, 300, 1, 0.08f); }
  else if (n == "sputter") { for (int i = 0; i < 6; i++) noise(t + i * 0.12, 0.06, LOWPASS, 800, 300, 1, 0.2f); osc(t, SAW, 90, 40, 0.8, 0.08f); }
  else if (n == "pop") { noise(t, 0.12, HIGHPASS, 1200, 600, 1, 0.35f); osc(t, SINE, 900, 200, 0.06, 0.15f); }
  else if (n == "bonus") notes(t, {72, 76, 79, 84, 88}, SQUARE, 0.06, 0.05f);
  else if (n == "golden") notes(t, {84, 88, 91, 96, 100, 103}, SINE, 0.045, 0.07f, 0.3);
  else if (n == "penalty") { osc(t, SQUARE, 300, 150, 0.35, 0.08f); osc(t + 0.05, SQUARE, 220, 110, 0.35, 0.06f); }
  else if (n == "tick") osc(t, SQUARE, 1500, 1500, 0.03, 0.05f);
  else if (n == "timeup") { osc(t, SQUARE, 440, 440, 0.25, 0.08f); osc(t + 0.3, SQUARE, 440, 440, 0.25, 0.08f); osc(t + 0.6, SQUARE, 330, 330, 0.7, 0.1f); }
  else if (n == "go") notes(t, {67, 72, 79}, SQUARE, 0.08, 0.07f);
  else if (n == "whoosh") noise(t, 0.5, BANDPASS, 300, 2400, 1.5f, 0.18f);
  else if (n == "clank") { osc(t, SQUARE, 600, 500, 0.12, 0.06f); osc(t, TRI, 2600, 2400, 0.3, 0.05f); noise(t, 0.1, HIGHPASS, 3000, 3000, 1, 0.08f); }
  else if (n == "crack") { noise(t, 0.12, HIGHPASS, 2000, 1000, 1, 0.25f); osc(t, SQUARE, 200, 80, 0.06, 0.05f); }
  else if (n == "crunch") noise(t, 0.2, LOWPASS, 2500, 600, 1, 0.2f);
  else if (n == "boing") { osc(t, SINE, 200, 600, 0.12, 0.15f); osc(t + 0.12, SINE, 600, 300, 0.2, 0.1f); }
  else if (n == "chime") notes(t, {96, 100, 103, 108}, SINE, 0.06, 0.05f, 0.6);
  else if (n == "rustle") noise(t, 0.35, BANDPASS, 3000, 1500, 0.8f, 0.12f);
  else if (n == "flap") { for (int i = 0; i < 3; i++) noise(t + i * 0.08, 0.05, LOWPASS, 900, 400, 1, 0.08f); }
  else if (n == "menuOk") notes(t, {76, 83}, SQUARE, 0.06, 0.05f);
  else if (n == "menuBack") notes(t, {76, 69}, SQUARE, 0.06, 0.05f);
  else if (n == "menuMove") osc(t, SQUARE, 980, 980, 0.03, 0.03f);
  else if (n == "deny") osc(t, SQUARE, 180, 140, 0.15, 0.06f);
}
// short jingles (music is stopped while they play)
static void doJingle(const std::string& name) {
  doStopMusic();
  double t = now + 0.05;
  static const std::map<std::string, std::vector<std::pair<int, double>>> SEQ = {
    {"clear", {{72, 0.12}, {76, 0.12}, {79, 0.12}, {84, 0.36}, {83, 0.12}, {84, 0.6}}},
    {"fail", {{69, 0.3}, {65, 0.3}, {62, 0.3}, {57, 0.9}}},
    {"record", {{72, 0.15}, {72, 0.15}, {72, 0.15}, {76, 0.45}, {74, 0.15}, {76, 0.15}, {79, 0.9}, {84, 1.2}}},
    {"unlock", {{67, 0.1}, {71, 0.1}, {74, 0.1}, {79, 0.1}, {83, 0.1}, {86, 0.5}}},
  };
  auto it = SEQ.find(name);
  if (it == SEQ.end()) return;
  for (auto& [m, d] : it->second) { voiceLead(t, (float)m, d * 0.95, "square"); voiceLead(t, (float)(m - 12), d * 0.95, "soft"); t += d; }
}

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
    float da = 0, db = 0;
    if (v.fm) { da = v.fmDepth.at(ta); db = v.fmDepth.at(tb); }
    for (int i = 0; i < n; i++) {
      double tt = t0 + (s0 + i) * dtS;
      if (tt < v.t0 || tt >= v.t1) continue;
      float u = (float)((tt - ta) / (tb - ta));
      float mod = 0;
      if (v.lfo) { mod = (la + (lb - la) * u) * (float)std::sin(v.lfoPh * 2 * M_PI); v.lfoPh += v.lfoF * dtS; if (v.lfoPh >= 1) v.lfoPh -= 1; }
      float x = 0;
      if (v.fm) {
        Osc& m = v.osc[1];
        double mf = fb[1] * u + fa[1] * (1 - u);
        mod = (da + (db - da) * u) * (float)std::sin(m.ph * 2 * M_PI);
        m.ph += mf * dtS; m.ph -= std::floor(m.ph);
      }
      for (int k = 0; k < (v.fm ? 1 : v.nosc); k++) {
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
      case 0: doPlaySong(c.name); break;
      case 1: doStopMusic(); break;
      case 2: doSfx(c.name, now + 0.005); break;
      case 3: doJingle(c.name); break;
      case 4: musicVol = c.v; break;
      case 5: sfxVol = c.v; break;
      case 6: muted = c.v > 0.5f; break;
    }
  }
  taken.clear();
  double tEnd = now + (double)frames / SR;
  sequence(tEnd);
  for (auto* b : {&bMus, &bDly, &bRev, &bSfx, &bRevS}) b->assign(frames, 0.f);
  for (Voice& v : voices) renderVoice(v, frames, now);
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
    Rev::process(bRev[i] * 0.28f * gm + bRevS[i] * 0.3f * gs, rl, rr);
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
