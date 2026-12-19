// AVIATION GENERAL (native): a small audio graph with the semantics of the Web Audio API (see webaudio.h)
#include "webaudio.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <random>

namespace WA {
double sampleRate = 48000;
static std::recursive_mutex mx;
std::recursive_mutex& lock() { return mx; }
static std::atomic<uint64_t> framesDone{0};
double currentTime() { return framesDone.load() / sampleRate; }
static std::mt19937 rng(12345);
double random() { return std::uniform_real_distribution<double>(0, 1)(rng); }
const std::vector<float>& noiseBuffer() {
  static std::vector<float> b;
  if (b.empty()) { b.resize((size_t)(sampleRate * 1.5)); for (auto& v : b) v = (float)(random() * 2 - 1); }
  return b;
}

/* ---------- parameters ---------- */
void Param::add(const Ev& e) {
  // events in time order; at the same time, in the order they were added
  auto it = std::upper_bound(ev.begin(), ev.end(), e.t, [](double t, const Ev& x) { return t < x.t; });
  ev.insert(it, e);
}
double Param::at(double t) const {
  if (ev.empty() || t < ev[0].t) return value;
  size_t i = 0;
  while (i + 1 < ev.size() && ev[i + 1].t <= t) i++;
  if (i + 1 < ev.size() && ev[i + 1].type != 0) {
    const Ev &a = ev[i], &b = ev[i + 1];
    double f = b.t > a.t ? (t - a.t) / (b.t - a.t) : 1;
    if (b.type == 1) return a.v + (b.v - a.v) * f;
    if (a.v * b.v <= 0) return a.v;
    return a.v * std::pow(b.v / a.v, f);
  }
  return ev[i].v;
}
void Param::block(double t0, float* out, uint64_t blk) {
  if (ev.empty()) std::fill(out, out + BLOCK, (float)value);
  else {
    // the curve at every sample; constant stretches are filled at once
    double last = ev.back().t;
    for (int i = 0; i < BLOCK; i++) {
      double t = t0 + i / sampleRate;
      if (t >= last) { float v = (float)ev.back().v; std::fill(out + i, out + BLOCK, v); break; }
      out[i] = (float)at(t);
    }
  }
  for (auto& m : mod) {
    const float* const* p = m->pull(blk, t0);
    for (int i = 0; i < BLOCK; i++) out[i] += p[0][i];
  }
}

/* ---------- nodes ---------- */
void Node::connect(const NodeP& dst) { dst->in.push_back(self.lock()); }
void Node::connect(Param& p) { p.mod.push_back(self.lock()); }
const float* const* Node::pull(uint64_t blk, double t0) {
  if (rendered != blk) { rendered = blk; process(t0, blk); }
  static thread_local const float* ptr[2];
  ptr[0] = out[0]; ptr[1] = out[channels > 1 ? 1 : 0];
  return ptr;
}
bool Node::done(double t) const {
  if (persistent) return false;
  for (auto& n : in) if (!n->done(t)) return false;
  return true;
}
int Node::mix(uint64_t blk, double t0, float sum[2][BLOCK]) {
  int ch = 1;
  for (auto& n : in) { n->pull(blk, t0); ch = std::max(ch, n->channels); }
  std::fill(sum[0], sum[0] + BLOCK, 0.f);
  std::fill(sum[1], sum[1] + BLOCK, 0.f);
  for (auto& n : in) {
    const float* a = n->out[0];
    const float* b = n->out[n->channels > 1 ? 1 : 0];
    for (int i = 0; i < BLOCK; i++) { sum[0][i] += a[i]; sum[1][i] += b[i]; }
  }
  // inputs that have ended leave the graph (busses live for ever and would gather them)
  if (persistent) in.erase(std::remove_if(in.begin(), in.end(), [&](const NodeP& n) { return n->done(t0); }), in.end());
  return ch;
}

// Chrome normalizes its built-in band-limited waves to a peak of 1; the overshoot of square and sawtooth (about 1.18)
// costs them some level
static double blep(double t, double dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1; }
  if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
  return 0;
}
void Osc::process(double t0, uint64_t blk) {
  channels = 1;
  float f[BLOCK];
  frequency.block(t0, f, blk);
  int wave = type == "sine" ? 0 : type == "square" ? 1 : type == "sawtooth" ? 2 : 3;
  for (int i = 0; i < BLOCK; i++) {
    double t = t0 + i / sampleRate;
    if (t < startT || t >= stopT) { out[0][i] = 0; continue; }
    double dt = std::min(0.5, std::fabs(f[i]) / sampleRate), v;
    switch (wave) {
      case 0: v = std::sin(2 * M_PI * phase); break;
      case 1: { double p2 = std::fmod(phase + 0.5, 1.0); v = ((phase < 0.5 ? 1 : -1) + blep(phase, dt) - blep(p2, dt)) * 0.848; break; }
      case 2: { double p = std::fmod(phase + 0.5, 1.0); v = (2 * p - 1 - blep(p, dt)) * 0.848; break; }
      default: { double p = std::fmod(phase + 0.25, 1.0); v = 1 - 4 * std::fabs(p - 0.5); break; }
    }
    out[0][i] = (float)v;
    phase += f[i] / sampleRate;
    phase -= std::floor(phase);
  }
}
void Noise::process(double t0, uint64_t) {
  channels = 1;
  const auto& buf = noiseBuffer();
  for (int i = 0; i < BLOCK; i++) {
    double t = t0 + i / sampleRate;
    if (t < startT || t >= stopT) { out[0][i] = 0; continue; }
    if (!begun) { begun = true; pos = (size_t)(offset * sampleRate) % buf.size(); }
    if (pos >= buf.size()) { if (loop) pos = 0; else { out[0][i] = 0; continue; } }
    out[0][i] = buf[pos++];
  }
}
void Biquad::process(double t0, uint64_t blk) {
  float sum[2][BLOCK];
  channels = mix(blk, t0, sum);
  float fr[BLOCK], q[BLOCK];
  frequency.block(t0, fr, blk);
  Q.block(t0, q, blk);
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  int kind = type == "lowpass" ? 0 : type == "highpass" ? 1 : 2;
  bool vary = frequency.automated() || Q.automated();
  double nyq = sampleRate / 2;
  for (int i = 0; i < BLOCK; i++) {
    if (i == 0 || (vary && (i & 3) == 0)) {
      double cutoff = std::max(0.0, std::min(1.0, fr[i] / nyq)), qq = q[i];
      double B0, B1, B2, A0, A1, A2;
      if (kind == 2) {
        if (cutoff <= 0 || cutoff >= 1) { B0 = 0; B1 = 0; B2 = 0; A0 = 1; A1 = 0; A2 = 0; }
        else if (qq <= 0) { B0 = 1; B1 = 0; B2 = 0; A0 = 1; A1 = 0; A2 = 0; }
        else { double w = M_PI * cutoff, al = std::sin(w) / (2 * qq), k = std::cos(w); B0 = al; B1 = 0; B2 = -al; A0 = 1 + al; A1 = -2 * k; A2 = 1 - al; }
      } else if (cutoff >= 1) {
        if (kind == 0) { B0 = 1; B1 = B2 = 0; } else { B0 = B1 = B2 = 0; }
        A0 = 1; A1 = A2 = 0;
      } else if (cutoff <= 0) {
        if (kind == 0) { B0 = B1 = B2 = 0; } else { B0 = 1; B1 = B2 = 0; }
        A0 = 1; A1 = A2 = 0;
      } else {
        // Q of lowpass and highpass is a resonance in dB
        double res = std::pow(10.0, qq * 0.05), w = M_PI * cutoff, al = std::sin(w) / (2 * res), k = std::cos(w);
        double beta = kind == 0 ? (1 - k) / 2 : (1 + k) / 2;
        B0 = beta; B1 = kind == 0 ? 2 * beta : -2 * beta; B2 = beta; A0 = 1 + al; A1 = -2 * k; A2 = 1 - al;
      }
      b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    for (int c = 0; c < channels; c++) {
      double x = sum[c][i], y = b0 * x + z[c][0];
      z[c][0] = b1 * x - a1 * y + z[c][1];
      z[c][1] = b2 * x - a2 * y;
      out[c][i] = (float)y;
    }
  }
}
void Gain::process(double t0, uint64_t blk) {
  float sum[2][BLOCK];
  channels = mix(blk, t0, sum);
  if (!gain.automated()) {
    float g = (float)gain.value;
    for (int c = 0; c < channels; c++) for (int i = 0; i < BLOCK; i++) out[c][i] = sum[c][i] * g;
  } else {
    float g[BLOCK];
    gain.block(t0, g, blk);
    for (int c = 0; c < channels; c++) for (int i = 0; i < BLOCK; i++) out[c][i] = sum[c][i] * g[i];
  }
}
bool Gain::done(double t) const {
  if (!Node::done(t)) return false;
  for (auto& m : gain.mod) if (!m->done(t)) return false;
  return true;
}
void Panner::process(double t0, uint64_t blk) {
  float sum[2][BLOCK];
  int ch = mix(blk, t0, sum);
  float p[BLOCK];
  pan.block(t0, p, blk);
  channels = 2;
  for (int i = 0; i < BLOCK; i++) {
    double x = std::max(-1.0, std::min(1.0, (double)p[i]));
    if (ch == 1) {
      double a = (x + 1) / 2 * M_PI / 2;
      out[0][i] = (float)(sum[0][i] * std::cos(a));
      out[1][i] = (float)(sum[0][i] * std::sin(a));
    } else {
      double a = (x <= 0 ? x + 1 : x) * M_PI / 2, gl = std::cos(a), gr = std::sin(a);
      if (x <= 0) { out[0][i] = (float)(sum[0][i] + sum[1][i] * gl); out[1][i] = (float)(sum[1][i] * gr); }
      else { out[0][i] = (float)(sum[0][i] * gl); out[1][i] = (float)(sum[1][i] + sum[0][i] * gr); }
    }
  }
}

/* ---------- convolution: uniformly partitioned, in the frequency domain (overlap-save, 512-sample parts) ---------- */
using cpx = std::complex<float>;
static void fft(std::vector<cpx>& a, bool inv) {
  size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; i++) {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(a[i], a[j]);
  }
  for (size_t len = 2; len <= n; len <<= 1) {
    double ang = 2 * M_PI / len * (inv ? 1 : -1);
    cpx wl((float)std::cos(ang), (float)std::sin(ang));
    for (size_t i = 0; i < n; i += len) {
      cpx w(1);
      for (size_t k = 0; k < len / 2; k++) {
        cpx u = a[i + k], v = a[i + k + len / 2] * w;
        a[i + k] = u + v; a[i + k + len / 2] = u - v;
        w *= wl;
      }
    }
  }
  if (inv) for (auto& x : a) x /= (float)n;
}
struct Convolver::Impl {
  static const int P = 512, F = 1024, BINS = 513;
  std::vector<std::vector<cpx>> H[2];   // spectra of the parts of the response
  std::vector<std::vector<cpx>> X;      // spectra of the last input blocks (newest first)
  std::vector<float> prev = std::vector<float>(P, 0.f), cur;
  std::vector<float> outQ[2];
  size_t outPos = 0;
  long silent = 1 << 30, irLen = 0;
};
void Convolver::setBuffer(const std::vector<float>& l, const std::vector<float>& r) {
  impl = std::make_shared<Impl>();
  Impl& m = *impl;
  // Chrome's normalization: 1 / RMS power over both channels, then −58 dB and the sample-rate factor 44100 / rate
  double power = 0;
  for (float v : l) power += v * v;
  for (float v : r) power += v * v;
  power = std::sqrt(power / (2.0 * l.size()));
  if (!std::isfinite(power) || power < 0.000125) power = 0.000125;
  double scale = 1 / power * std::pow(10.0, -58 * 0.05) * 44100 / sampleRate;
  m.irLen = (long)l.size();
  int parts = (int)((l.size() + Impl::P - 1) / Impl::P);
  for (int c = 0; c < 2; c++) {
    const auto& src = c ? r : l;
    for (int p = 0; p < parts; p++) {
      std::vector<cpx> a(Impl::F, cpx(0));
      for (int i = 0; i < Impl::P; i++) { size_t k = (size_t)p * Impl::P + i; if (k < src.size()) a[i] = cpx((float)(src[k] * scale), 0); }
      fft(a, false);
      a.resize(Impl::BINS);
      m.H[c].push_back(std::move(a));
    }
  }
  m.X.assign(parts, std::vector<cpx>(Impl::BINS, cpx(0)));
  for (auto& q : m.outQ) q.assign(Impl::P, 0.f);  // one part of latency
  m.outPos = 0;
}
void Convolver::process(double t0, uint64_t blk) {
  float sum[2][BLOCK];
  int ch = mix(blk, t0, sum);
  channels = 2;
  if (!impl) { std::fill(out[0], out[0] + BLOCK, 0.f); std::fill(out[1], out[1] + BLOCK, 0.f); return; }
  Impl& m = *impl;
  bool quiet = true;
  for (int i = 0; i < BLOCK; i++) {
    float x = ch > 1 ? (sum[0][i] + sum[1][i]) * 0.5f : sum[0][i];
    if (x != 0) quiet = false;
    m.cur.push_back(x);
  }
  m.silent = quiet ? m.silent + BLOCK : 0;
  for (int i = 0; i < BLOCK; i++) {
    out[0][i] = m.outQ[0][m.outPos + i];
    out[1][i] = m.outQ[1][m.outPos + i];
  }
  m.outPos += BLOCK;
  if ((int)m.cur.size() < Impl::P) return;
  // a whole part has come in: its spectrum, the sum over all parts of the response, back to time
  std::vector<float> outNew[2];
  if (m.silent > m.irLen + 2 * Impl::P) {
    // nothing heard for longer than the response: no work, silence
    for (auto& o : outNew) o.assign(Impl::P, 0.f);
    for (auto& x : m.X) std::fill(x.begin(), x.end(), cpx(0));
  } else {
    std::vector<cpx> a(Impl::F);
    for (int i = 0; i < Impl::P; i++) { a[i] = cpx(m.prev[i], 0); a[i + Impl::P] = cpx(m.cur[i], 0); }
    fft(a, false);
    m.X.pop_back();
    m.X.insert(m.X.begin(), std::vector<cpx>(a.begin(), a.begin() + Impl::BINS));
    for (int c = 0; c < 2; c++) {
      std::vector<cpx> y(Impl::F, cpx(0));
      for (size_t p = 0; p < m.X.size(); p++) {
        const cpx* x = m.X[p].data();
        const cpx* h = m.H[c][p].data();
        for (int k = 0; k < Impl::BINS; k++) y[k] += x[k] * h[k];
      }
      for (int k = 1; k < Impl::BINS - 1; k++) y[Impl::F - k] = std::conj(y[k]);
      fft(y, true);
      outNew[c].resize(Impl::P);
      for (int i = 0; i < Impl::P; i++) outNew[c][i] = y[Impl::P + i].real();
    }
  }
  m.prev.assign(m.cur.begin(), m.cur.begin() + Impl::P);
  m.cur.erase(m.cur.begin(), m.cur.begin() + Impl::P);
  for (int c = 0; c < 2; c++) {
    m.outQ[c].erase(m.outQ[c].begin(), m.outQ[c].begin() + m.outPos);
    m.outQ[c].insert(m.outQ[c].end(), outNew[c].begin(), outNew[c].end());
  }
  m.outPos = 0;
}

/* ---------- the limiter: DynamicsCompressorNode ---------- */
static double db2lin(double d) { return std::pow(10.0, d / 20); }
static double lin2db(double l) { return l > 0 ? 20 * std::log10(l) : -1000; }
double Compressor::curve(double x) const {
  auto kneeCurve = [&](double v, double k) { return v < linThr ? v : linThr + (1 - std::exp(-k * (v - linThr))) / k; };
  if (x < kneeThr) return kneeCurve(x, K);
  return db2lin(yKneeDb + slope * (lin2db(x) - kneeThrDb));
}
void Compressor::setup() {
  linThr = db2lin(threshold); slope = 1 / ratio;
  auto kneeCurve = [&](double v, double k) { return v < linThr ? v : linThr + (1 - std::exp(-k * (v - linThr))) / k; };
  auto slopeAt = [&](double x, double k) {
    if (x < linThr) return 1.0;
    double x2 = x * 1.001;
    return (lin2db(kneeCurve(x2, k)) - lin2db(kneeCurve(x, k))) / (lin2db(x2) - lin2db(x));
  };
  double x = db2lin(threshold + knee), mn = 0.1, mxk = 10000, k = 5;
  for (int i = 0; i < 15; i++) { if (slopeAt(x, k) < slope) mxk = k; else mn = k; k = std::sqrt(mn * mxk); }
  K = k;
  kneeThr = db2lin(threshold + knee); kneeThrDb = threshold + knee;
  yKneeDb = lin2db(kneeCurve(kneeThr, k));
  makeup = std::pow(1 / curve(1), 0.6);
  // the adaptive release curve of Chrome's compressor: a polynomial through four release zones
  double rf = release * sampleRate, y1 = rf * 0.09, y2 = rf * 0.16, y3 = rf * 0.42, y4 = rf * 0.98;
  kA = 0.9999999999999998 * y1 + 1.8432219684323923e-16 * y2 - 1.9373394351676423e-16 * y3 + 8.824516011816245e-18 * y4;
  kB = -1.5788320352845888 * y1 + 2.3305837032074286 * y2 - 0.9141194204840429 * y3 + 0.1623677525612032 * y4;
  kC = 0.5334142869106424 * y1 - 1.272736789213631 * y2 + 0.9258856042207512 * y3 - 0.18656310191776226 * y4;
  kD = 0.08783463138207234 * y1 - 0.1694162967925622 * y2 + 0.08588057951595272 * y3 - 0.00429891410546283 * y4;
  kE = -0.042416883008123074 * y1 + 0.1115693827987602 * y2 - 0.09764676325265872 * y3 + 0.028494263462021576 * y4;
  for (auto& d : delay) d.assign((size_t)(0.006 * sampleRate), 0.f);
  ready = true;
}
// DynamicsCompressorKernel of Chrome: per division of 32 frames a target gain from the detector, approached with an
// attack rate from the largest compression so far or an adaptive release; the detector follows the static curve of
// the undelayed input, the output is the signal delayed by 6 ms
void Compressor::process(double t0, uint64_t blk) {
  if (!ready) setup();
  float sum[2][BLOCK];
  mix(blk, t0, sum);
  channels = 2;
  const double attackFrames = std::max(0.001, attack) * sampleRate, satReleaseFrames = 0.0025 * sampleRate;
  for (int i = 0; i < BLOCK; i++) {
    if (divPos == 0) {
      double desired = std::max(1e-9, std::min(1.0, detector));
      scaledDesired = std::asin(desired) / (0.5 * M_PI);
      bool releasing = scaledDesired > gain;
      double diffDb = lin2db(gain / scaledDesired);
      if (releasing) {
        maxAttackDb = -1;
        if (!std::isfinite(diffDb)) diffDb = -1;
        double x = std::max(-12.0, std::min(0.0, diffDb));
        x = 0.25 * (x + 12);
        double x2 = x * x, x3 = x2 * x, x4 = x2 * x2;
        double frames = kA + kB * x + kC * x2 + kD * x3 + kE * x4;
        envRate = db2lin(5 / frames);
      } else {
        if (!std::isfinite(diffDb)) diffDb = 1;
        if (maxAttackDb == -1 || maxAttackDb < diffDb) maxAttackDb = diffDb;
        double eff = std::max(0.5, maxAttackDb);
        envRate = 1 - std::pow(0.25 / eff, 1 / attackFrames);
      }
    }
    divPos = (divPos + 1) % 32;
    double in = std::max(std::fabs(sum[0][i]), std::fabs(sum[1][i]));
    double shaped = curve(in), att = in <= 0.0001 ? 1 : shaped / in;
    double attDb = std::max(2.0, -lin2db(att));
    double satRate = db2lin(attDb / satReleaseFrames) - 1;
    detector += (att - detector) * (att > detector ? satRate : 1);
    detector = std::min(1.0, detector);
    if (envRate < 1) gain += (scaledDesired - gain) * envRate;
    else { gain *= envRate; gain = std::min(1.0, gain); }
    double total = makeup * std::sin(0.5 * M_PI * gain);
    for (int c = 0; c < 2; c++) {
      float d = delay[c][dpos];
      delay[c][dpos] = sum[c][i];
      out[c][i] = (float)(d * total);
    }
    dpos = (dpos + 1) % delay[0].size();
  }
}

/* ---------- output ---------- */
static NodeP dest;
static void (*hook)(double) = nullptr;
static uint64_t blockN = 0;
static float pending[2][BLOCK];
static int pendingPos = BLOCK;
void setDestination(const NodeP& n) { dest = n; }
void setHook(void (*fn)(double)) { hook = fn; }
void render(float* o, int frames) {
  std::lock_guard<std::recursive_mutex> l(mx);
  for (int f = 0; f < frames; f++) {
    if (pendingPos >= BLOCK) {
      double t0 = blockN * (double)BLOCK / sampleRate;
      if (hook) hook(t0);
      if (dest) { auto p = dest->pull(blockN, t0); std::copy(p[0], p[0] + BLOCK, pending[0]); std::copy(p[1], p[1] + BLOCK, pending[1]); }
      else { std::fill(pending[0], pending[0] + BLOCK, 0.f); std::fill(pending[1], pending[1] + BLOCK, 0.f); }
      blockN++;
      pendingPos = 0;
      framesDone = blockN * BLOCK;
    }
    o[2 * f] = pending[0][pendingPos];
    o[2 * f + 1] = pending[1][pendingPos];
    pendingPos++;
  }
}
}  // namespace WA
