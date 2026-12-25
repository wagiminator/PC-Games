// DINO HAVEN (native): the sound effects of the browser version, ported from Web Audio (js/audio.js and js/sound.js),
// and the last stage of all sounds.
//
// Graph as in the browser:
//   effects -> effect bus (effect volume) -> master -> compressor -> output
//   some effects -> reverb (convolver, generated noise impulse response 2.6 s) -> 0.45 -> effect bus
//   orchestra (music.cpp) -> music bus (music volume) -> master
#include "synth.h"
#include "music.h"
#include <algorithm>
#include <cmath>
#include <complex>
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
  int ft = NOFILTER; Param ff; float fq = 1;
  float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  Param g;
  float sfx = 0, revS = 0;  // send gains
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
static std::vector<float> bMusL, bMusR, bSfx, bRevS;
static float musicVol = 0.7f, sfxVol = 0.8f, gm = 0.7f, gs = 0.8f;
static bool muted = false;
static float masterG = 1;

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

#include "sfx.inc"

/* ---------- commands from the game thread ---------- */
struct Cmd { int kind; std::string name; float v; };
static std::mutex mtx;
static std::vector<Cmd> queue, taken;
static void post(int kind, const std::string& name = "", float v = 0) { std::lock_guard<std::mutex> l(mtx); queue.push_back({kind, name, v}); }
void sfx(const std::string& name) { post(0, name); }
void setMusicVol(float v) { post(1, "", v); }
void setSfxVol(float v) { post(2, "", v); }
void setMuted(bool m) { post(3, "", m ? 1.f : 0.f); }

void init(int sampleRate) {
  SR = sampleRate;
  Rev::init();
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
    if (v.ft != NOFILTER) coeffs(v, v.ff.at(ta));
    float fa[6], fb[6];
    for (int k = 0; k < v.nosc; k++) { fa[k] = v.osc[k].f.at(ta); fb[k] = v.osc[k].f.at(tb); }
    for (int i = 0; i < n; i++) {
      double tt = t0 + (s0 + i) * dtS;
      if (tt < v.t0 || tt >= v.t1) continue;
      float u = (float)((tt - ta) / (tb - ta));
      float x = 0;
      for (int k = 0; k < v.nosc; k++) {
        Osc& o = v.osc[k];
        double f = (fa[k] + (fb[k] - fa[k]) * u) * o.det;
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
      case 0: doSfx(c.name, now + 0.005); break;
      case 1: musicVol = c.v; break;
      case 2: sfxVol = c.v; break;
      case 3: muted = c.v > 0.5f; break;
    }
  }
  taken.clear();
  double tEnd = now + (double)frames / SR;
  for (auto* b : {&bMusL, &bMusR, &bSfx, &bRevS}) b->assign(frames, 0.f);
  Music::mix(bMusL.data(), bMusR.data(), frames);
  for (Voice& v : voices) renderVoice(v, frames, now);
  voices.erase(std::remove_if(voices.begin(), voices.end(), [&](const Voice& v) { return v.t1 <= tEnd; }), voices.end());

  float tgm = musicVol, tgs = sfxVol;
  for (int i = 0; i < frames; i++) {
    gm += (tgm - gm) * 0.002f; gs += (tgs - gs) * 0.002f;
    float rl, rr;
    Rev::process(bRevS[i] * 0.45f * gs, rl, rr);
    float l = bMusL[i] * gm + bSfx[i] * gs + rl, r = bMusR[i] * gm + bSfx[i] * gs + rr;
    // mute: setTargetAtTime(0 or 1, now, 0.02)
    masterG += ((muted ? 0.f : 1.f) - masterG) * (1 - std::exp(-1.f / (0.02f * SR)));
    l *= masterG; r *= masterG;
    Comp::process(l, r);
    out[i * 2] = l;
    out[i * 2 + 1] = r;
  }
  frameNo += frames;
  now = (double)frameNo / SR;
}
}  // namespace Synth
