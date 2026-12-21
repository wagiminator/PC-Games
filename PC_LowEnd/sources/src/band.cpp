// LOW END: the band. The instruments are synthesized once at start: plucked strings with the Karplus-Strong
// algorithm (tuned with a fractional allpass, so that the tuner and the ear trainer can trust them), drums from
// oscillators and filtered noise. The sequencer starts voices at the exact sample; the mixer runs the bass through
// the effects chain of the pedalboard together with the live bass from the input.
#include "band.h"
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include "audio.h"
#include "bassin.h"
#include "core.h"

namespace Band {
float vol[BUSES] = {0.8f, 0.7f, 0.9f, 1.0f, 0.6f};
bool mute[BUSES] = {false, false, false, false, false};
float master = 0.9f;
Faults faults;

namespace {
const double PI = 3.14159265358979323846;
std::mutex mx;

/* ---------- small DSP pieces ---------- */
struct Biquad {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  float run(float x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float)y; }
  void set(double nb0, double nb1, double nb2, double a0, double na1, double na2) { b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0; }
  // RBJ cookbook
  void lowpass(double f, double q = 0.707) { double w = 2 * PI * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * q); set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
  void highpass(double f, double q = 0.707) { double w = 2 * PI * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * q); set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
  void bandpass(double f, double q) { double w = 2 * PI * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * q); set(al, 0, -al, 1 + al, -2 * c, 1 - al); }
  void peak(double f, double q, double db) { double A = std::pow(10, db / 40), w = 2 * PI * f / RATE, c = std::cos(w), al = std::sin(w) / (2 * q); set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
  void lowshelf(double f, double db) { double A = std::pow(10, db / 40), w = 2 * PI * f / RATE, c = std::cos(w), s = std::sin(w), al = s / 2 * std::sqrt(2), sa = 2 * std::sqrt(A) * al;
    set(A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa); }
  void highshelf(double f, double db) { double A = std::pow(10, db / 40), w = 2 * PI * f / RATE, c = std::cos(w), s = std::sin(w), al = s / 2 * std::sqrt(2), sa = 2 * std::sqrt(A) * al;
    set(A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa); }
};
struct Rand { uint32_t s; explicit Rand(uint32_t x) : s(x ? x : 1) {} float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s / 4294967296.f) * 2 - 1; } };
double mtof(double m) { return 440.0 * std::pow(2.0, (m - 69) / 12); }

/* ---------- plucked strings (Karplus-Strong) ---------- */
// f: frequency, dur: seconds, t60: decay of the fundamental, damp: 0.5 = classic two-point average (darker), less = brighter,
// pos: pluck position (0..0.5), seed: noise
std::vector<float> pluck(double f, double dur, double t60, double damp, double pos, uint32_t seed, float exciteLp = 0.5f) {
  int n = (int)(dur * RATE);
  std::vector<float> y(n, 0.f);
  double period = RATE / f;
  double total = period - damp;            // the loop filter delays by `damp` samples
  int D = (int)std::floor(total - 0.1);
  double frac = total - D;                  // fractional rest by a first-order allpass (delay ≈ (1-a)/(1+a))
  double a = (1 - frac) / (1 + frac);
  std::vector<float> line(D);
  Rand r(seed);
  // excitation: lowpassed noise, with the comb of the pluck position
  std::vector<float> ex(D);
  float lp = 0;
  for (int i = 0; i < D; i++) { lp += exciteLp * (r() - lp); ex[i] = lp; }
  int P = std::max(1, (int)(D * pos));
  for (int i = 0; i < D; i++) line[i] = ex[i] - (i >= P ? ex[i - P] : 0.f) * 0.9f;
  // remove DC
  double mean = 0; for (float v : line) mean += v; mean /= D; for (auto& v : line) v -= (float)mean;
  double g = std::pow(10.0, -3.0 / (t60 * f));
  float prev = 0, apX = 0, apY = 0;
  int idx = 0;
  for (int k = 0; k < n; k++) {
    float out = line[idx];
    float lpo = (float)((1 - damp) * out + damp * prev); prev = out;
    float ap = (float)(a * (lpo - apY) + apX); apX = lpo; apY = ap;
    line[idx] = (float)(g * ap);
    idx = (idx + 1) % D;
    y[k] = out;
  }
  return y;
}
void normalize(std::vector<float>& v, float peak) { float m = 1e-6f; for (float x : v) m = std::max(m, std::fabs(x)); for (auto& x : v) x *= peak / m; }
void fadeTail(std::vector<float>& v, double sec) { int n = (int)(sec * RATE); for (int i = 0; i < n && i < (int)v.size(); i++) v[v.size() - 1 - i] *= (float)i / n; }

/* ---------- the instruments ---------- */
const int LO = 23, HI = 72;          // MIDI range of the pitched instruments (B0 .. C5)
std::vector<float> bank[INSTS][HI + 1];
const std::vector<float>& sampleOf(int inst, int note) {
  static const std::vector<float> empty;
  if (inst >= BASS) { note = std::clamp(note, LO, HI); return bank[inst][note]; }
  return bank[inst][0];
}
void makeBass(bool pick) {
  for (int m = LO; m <= HI; m++) {
    double f = mtof(m);
    auto v = pluck(f, pick ? 2.2 : 2.6, pick ? 2.0 : 2.8, pick ? 0.35 : 0.5, pick ? 0.12 : 0.22, 1000 + m * 7 + pick, pick ? 0.8f : 0.35f);
    // pickup and cabinet: a little low-mid warmth, the top rolled off
    Biquad lp, pk, hp;
    lp.lowpass(pick ? 3800 : 1900, 0.7); pk.peak(110, 0.8, 2.5); hp.highpass(28);
    // the finger's thump / the pick's click
    Rand r(77 + m);
    float th = 0;
    for (size_t i = 0; i < v.size(); i++) {
      float t = (float)i / RATE;
      if (t < 0.012f) { th += 0.2f * (r() - th); v[i] += th * (pick ? 0.5f : 0.25f) * (1 - t / 0.012f); }
      v[i] = hp.run(pk.run(lp.run(v[i])));
    }
    normalize(v, 0.8f);
    // low notes keep a little more level (they sound weaker)
    float k = 1.0f + 0.25f * std::clamp((40 - m) / 17.f, 0.f, 1.f);
    for (auto& x : v) x *= k * 0.8f;
    fadeTail(v, 0.3);
    bank[pick ? BASS_PICK : BASS][m] = std::move(v);
  }
}
float dist(float x, float drive) { x *= drive; return (float)(std::tanh(x + 0.15) - std::tanh(0.15)); }
void makeGuitar() {
  for (int m = 40; m <= 64; m++) {
    // power chord: root, fifth, octave, distorted through a cabinet
    for (int mute = 0; mute < 2; mute++) {
      double dur = mute ? 0.3 : 1.6;
      std::vector<float> sum((size_t)(dur * RATE), 0.f);
      int iv[3] = {0, 7, 12};
      for (int s = 0; s < 3; s++) {
        auto v = pluck(mtof(m + iv[s]), dur, mute ? 0.12 : 2.5, mute ? 0.55 : 0.3, 0.15, 3000 + m * 13 + s * 101 + mute, 0.9f);
        size_t off = (size_t)(s * 0.004 * RATE);
        for (size_t i = 0; i + off < sum.size(); i++) sum[i + off] += v[i];
      }
      normalize(sum, 1);
      Biquad hp, lp, pk, lp2;
      hp.highpass(110); lp.lowpass(4200, 0.8); pk.peak(1600, 1.0, 4); lp2.lowpass(6500);
      for (auto& x : sum) x = lp2.run(lp.run(pk.run(hp.run(dist(x, 9)))));
      normalize(sum, 0.55f);
      fadeTail(sum, mute ? 0.05 : 0.25);
      bank[mute ? GTR_MUTE : GTR_POWER][m] = std::move(sum);
    }
    // clean strummed chords: major, minor, seventh
    for (int q = 0; q < 3; q++) {
      int iv[4][4] = {{0, 7, 12, 16}, {0, 7, 12, 15}, {0, 7, 10, 16}};
      std::vector<float> sum((size_t)(1.8 * RATE), 0.f);
      for (int s = 0; s < 4; s++) {
        auto v = pluck(mtof(m + iv[q][s]), 1.8, 1.6, 0.3, 0.18, 5000 + m * 17 + s * 31 + q * 7, 0.7f);
        size_t off = (size_t)(s * 0.011 * RATE);
        for (size_t i = 0; i + off < sum.size(); i++) sum[i + off] += v[i] * (1 - s * 0.08f);
      }
      Biquad hp, lp; hp.highpass(140); lp.lowpass(5200);
      for (auto& x : sum) x = lp.run(hp.run(x));
      normalize(sum, 0.4f);
      fadeTail(sum, 0.25);
      bank[GTR_MAJ + q][m] = std::move(sum);
    }
  }
}
// six square waves of the classic metallic cymbal sound
float metal(double t) {
  static const double F[6] = {205.3, 304.4, 369.6, 522.7, 540.0, 800.0};
  float s = 0; for (double f : F) s += std::sin(2 * PI * f * 1.73 * t) > 0 ? 1.f : -1.f;
  return s / 6;
}
void makeDrums() {
  Rand r(42);
  auto make = [&](int inst, double dur, auto fn) { std::vector<float> v((size_t)(dur * RATE)); for (size_t i = 0; i < v.size(); i++) v[i] = fn((double)i / RATE); bank[inst][0] = std::move(v); };
  // kick: a falling sine with a beater click
  { double ph = 0; Biquad c; c.highpass(2500);
    make(KICK, 0.6, [&](double t) { double f = 48 + 110 * std::exp(-t / 0.035); ph += 2 * PI * f / RATE; float body = (float)(std::sin(ph) * std::exp(-t / 0.28)); float click = t < 0.004 ? c.run(r()) * 0.6f : c.run(0) ; return std::tanh(1.6f * body) * 0.9f + click; }); }
  // snare: two tones and a burst of filtered noise
  { Biquad bp, hp; bp.bandpass(3500, 0.6); hp.highpass(900);
    make(SNARE, 0.4, [&](double t) { float tone = (float)((std::sin(2 * PI * 185 * t) + 0.6 * std::sin(2 * PI * 330 * t)) * std::exp(-t / 0.06)); float nz = hp.run(bp.run(r()) + r() * 0.3f) * (float)std::exp(-t / 0.13); return 0.55f * tone + 1.1f * nz; });
    auto v = bank[SNARE][0]; normalize(v, 0.85f); bank[SNARE][0] = v;
    std::vector<float> g(v.begin(), v.begin() + (size_t)(0.15 * RATE)); for (size_t i = 0; i < g.size(); i++) g[i] *= 0.3f * (float)std::exp(-(double)i / RATE / 0.05); bank[GHOST][0] = g; }
  // hats, crash, ride: metal and noise, high-passed
  { Biquad hp; hp.highpass(7000, 0.8); make(HAT, 0.12, [&](double t) { return hp.run(metal(t) * 0.7f + r() * 0.5f) * (float)std::exp(-t / 0.025) * 0.9f; }); }
  { Biquad hp; hp.highpass(6500, 0.8); make(HAT_OPEN, 0.6, [&](double t) { return hp.run(metal(t) * 0.7f + r() * 0.5f) * (float)std::exp(-t / 0.22) * 0.75f; }); }
  { Biquad hp, lp; hp.highpass(4000, 0.7); lp.lowpass(12000);
    make(CRASH, 2.4, [&](double t) { float a = (float)(std::exp(-t / 0.9) * (1 - std::exp(-t / 0.004))); return lp.run(hp.run(metal(t * 1.13) * 0.6f + r() * 0.8f)) * a * 0.8f; }); }
  { Biquad hp; hp.highpass(5000, 0.7);
    make(RIDE, 1.4, [&](double t) { float bell = (float)(std::sin(2 * PI * 2350 * t) * std::exp(-t / 0.25) * 0.25); return hp.run(metal(t * 0.91) * 0.5f + r() * 0.25f) * (float)std::exp(-t / 0.5) * 0.55f + bell; }); }
  // toms: falling sines
  for (int k = 0; k < 2; k++) { double ph = 0; double f0 = k ? 95 : 160;
    make(k ? TOM_LO : TOM_HI, 0.7, [&](double t) { ph += 2 * PI * f0 * (1 + 0.5 * std::exp(-t / 0.04)) / RATE; return (float)(std::sin(ph) * std::exp(-t / 0.22) * 0.8) + r() * (float)std::exp(-t / 0.01) * 0.2f; }); }
  // stick and metronome
  make(STICK, 0.05, [&](double t) { return (float)(std::sin(2 * PI * 1900 * t) * std::exp(-t / 0.006)) * 0.6f + r() * (float)std::exp(-t / 0.003) * 0.3f; });
  make(CLICK, 0.05, [&](double t) { return (float)(std::sin(2 * PI * 1000 * t) * std::exp(-t / 0.01)) * 0.7f; });
  make(CLICK_HI, 0.05, [&](double t) { return (float)(std::sin(2 * PI * 1600 * t) * std::exp(-t / 0.012)) * 0.8f; });
}

/* ---------- the effects chain ---------- */
struct ChainProc {
  Chain c;
  float env = 0;                                 // compressor
  Biquad odTone[4], fzTone[4], fzPre[4], octLp[4], octLp2[4];
  float octState[4] = {}, octPrev[4] = {}, octEnv[4] = {};
  std::vector<float> chBuf[4]; int chIdx[4] = {}; double chPh[4] = {};
  Biquad lo, mi, hi, cab;
  float compEnv[4] = {};
  void setup(const Chain& nc) {
    c = nc;
    for (int i = 0; i < 4; i++) {
      const Slot& s = c.slot[i];
      odTone[i].lowpass(700 + s.k[1] * 5000);
      fzPre[i].highpass(60);
      fzTone[i].lowpass(500 + s.k[1] * 4500);
      octLp[i].lowpass(220); octLp2[i].lowpass(260);
      if (chBuf[i].empty()) chBuf[i].assign(2048, 0.f);
    }
    lo.lowshelf(90, (c.bass - 0.5f) * 30);
    mi.peak(550, 0.9, (c.mid - 0.5f) * 30);
    hi.highshelf(2800, (c.treble - 0.5f) * 30);
    cab.lowpass(5500, 0.7);
  }
  float run(float x) {
    for (int i = 0; i < 4; i++) {
      const Slot& s = c.slot[i];
      if (s.type < 0 || !s.on) continue;
      switch (s.type) {
        case COMP: {   // k0 sustain (threshold), k1 level, k2 attack
          float a = std::fabs(x);
          float at = 0.0005f + s.k[2] * 0.004f;
          compEnv[i] += (a > compEnv[i] ? at : 0.00008f) * (a - compEnv[i]);
          float th = 0.4f - s.k[0] * 0.37f;
          float g = compEnv[i] > th ? std::pow(th / compEnv[i], 0.75f) : 1.f;
          x *= g * (1 + s.k[0] * 2.5f) * (0.4f + s.k[1] * 1.2f);
          break;
        }
        case DRIVE: {  // k0 drive, k1 tone, k2 blend
          float wet = odTone[i].run((float)std::tanh(x * (1 + s.k[0] * 14)) * 0.7f);
          x = x * (1 - s.k[2]) + wet * s.k[2] * 1.4f;
          break;
        }
        case FUZZ: {   // k0 fuzz, k1 tone, k2 level
          float v = fzPre[i].run(x) * (8 + s.k[0] * 60);
          v = v > 0 ? std::min(v, 0.6f) : std::max(v, -0.4f);
          x = fzTone[i].run(v) * (0.5f + s.k[2] * 1.2f);
          break;
        }
        case OCTAVE: { // k0 sub level, k1 dry level, k2 (unused: tracking)
          float l = octLp2[i].run(octLp[i].run(x));
          if ((l > 0) != (octPrev[i] > 0) && l > 0) octState[i] = -octState[i] + (octState[i] == 0 ? 1 : 0);   // flip on every upward crossing
          if (octState[i] == 0) octState[i] = 1;
          octPrev[i] = l;
          octEnv[i] += 0.002f * (std::fabs(l) - octEnv[i]);
          float sub = octState[i] * octEnv[i] * 2.2f;
          x = x * s.k[1] * 1.3f + sub * s.k[0] * 1.6f;
          break;
        }
        case CHORUS: { // k0 rate, k1 depth, k2 mix
          auto& b = chBuf[i]; int n = (int)b.size();
          b[chIdx[i]] = x;
          chPh[i] += (0.2 + s.k[0] * 3) / RATE;
          double d = (6 + 6 * s.k[1] * (1 + std::sin(2 * PI * chPh[i]))) * RATE / 1000;
          double p = chIdx[i] - d; while (p < 0) p += n;
          int i0 = (int)p; float f = (float)(p - i0);
          float del = b[i0 % n] * (1 - f) + b[(i0 + 1) % n] * f;
          chIdx[i] = (chIdx[i] + 1) % n;
          x = x * (1 - s.k[2] * 0.5f) + del * s.k[2] * 0.8f;
          break;
        }
      }
    }
    // the amp: preamp saturation, three bands, a speaker that rolls off the top
    float g = 1 + c.gain * 6;
    x = (float)std::tanh(x * g) / (0.6f + 0.4f * std::min(g, 2.5f) / 2.5f);
    x = cab.run(hi.run(mi.run(lo.run(x))));
    return x * c.level * 1.4f;
  }
};
ChainProc proc;
bool chainDirty = false; Chain pending;

/* ---------- voices and the sequencer ---------- */
struct Voice { const std::vector<float>* s = nullptr; double pos = 0, rate = 1; float gain = 1, pan = 0; int bus = 0; int64_t start = 0, stop = -1; float rel = 1; bool on = false; };
const int NV = 96;
Voice voices[NV];
Track tr; bool running = false; int64_t startFrame = 0; double fromBeat = 0;
int64_t rendered = 0;   // the next frame the callback renders
std::vector<std::pair<int64_t, Ev>> extra;   // notes scheduled from the game
float peaks[BUSES] = {};
std::vector<float> busBuf[BUSES];
// reverb (Schroeder) on drums and guitar
struct Comb { std::vector<float> b; int i = 0; float fb, damp, z = 0; float run(float x) { float y = b[i]; z = y * (1 - damp) + z * damp; b[i] = x + z * fb; i = (i + 1) % (int)b.size(); return y; } };
struct Allp { std::vector<float> b; int i = 0; float run(float x) { float y = b[i]; float o = -x + y; b[i] = x + y * 0.5f; i = (i + 1) % (int)b.size(); return o; } };
Comb combs[4]; Allp alls[2];
float humPh = 0; Biquad boomEq; float boomFor = -1;

double framesPerBeat() { return RATE * 60.0 / tr.bpm; }
double swingBeat(double b) {
  if (tr.swing <= 0) return b;
  double w = std::floor(b), f = b - w, m = 0.5 + tr.swing * 0.5;
  return w + (f < 0.5 ? f / 0.5 * m : m + (f - 0.5) / 0.5 * (1 - m));
}
void spawn(const Ev& e, int64_t at, double lenFrames) {
  int inst = e.inst;
  int note = e.note;
  double rate = 1;
  int bus = busOf(inst);
  if (bus == GUITAR && faults.guitarCents != 0) rate = std::pow(2.0, faults.guitarCents / 1200.0);
  if (bus == BASSBUS && faults.bassCents != 0 && note < faults.bassBelow) rate = std::pow(2.0, faults.bassCents / 1200.0);
  const auto& s = sampleOf(inst, note);
  if (s.empty()) return;
  // a free voice, else the oldest
  int best = 0; int64_t oldest = INT64_MAX;
  for (int i = 0; i < NV; i++) { if (!voices[i].on) { best = i; oldest = -1; break; } if (voices[i].start < oldest) { oldest = voices[i].start; best = i; } }
  // a new bass note cuts the ringing one (one string at a time)
  if (bus == BASSBUS) for (auto& v : voices) if (v.on && v.bus == BASSBUS && v.stop < 0) v.stop = at + 60;
  Voice& v = voices[best];
  v.s = &s; v.pos = 0; v.rate = rate; v.gain = e.vel; v.bus = bus; v.start = at; v.rel = 1; v.on = true;
  v.stop = lenFrames > 0 ? at + (int64_t)lenFrames : -1;
  v.pan = inst == HAT || inst == HAT_OPEN ? 0.3f : inst == RIDE ? -0.3f : inst == CRASH ? -0.25f : inst == TOM_HI ? 0.2f : inst == TOM_LO ? -0.2f : bus == GUITAR ? 0 : 0;
}
}  // namespace

int busOf(int inst) { return inst >= GTR_POWER ? GUITAR : inst >= BASS ? BASSBUS : inst >= CLICK ? CLICKS : DRUMS; }
const char* pedalName(int p) {
  static const char* N[PEDALS] = {"COMP", "DRIVE", "FUZZ", "OCTAVE", "CHORUS"};
  return p >= 0 && p < PEDALS ? N[p] : "";
}

void init() {
  makeDrums();
  makeBass(false); makeBass(true);
  makeGuitar();
  int cl[4] = {1557, 1617, 1491, 1422}, al[2] = {225, 556};
  for (int i = 0; i < 4; i++) { combs[i].b.assign(cl[i] * 2, 0.f); combs[i].fb = 0.78f; combs[i].damp = 0.3f; }
  for (int i = 0; i < 2; i++) alls[i].b.assign(al[i] * 2, 0.f);
  proc.setup(Chain());
}

void play(const Track& t, double from) {
  std::lock_guard<std::mutex> l(mx);
  tr = t; running = true; fromBeat = from;
  startFrame = rendered + (int64_t)(0.06 * RATE) - (int64_t)(from * framesPerBeat());
  extra.clear();
  for (auto& v : voices) if (v.on && v.bus != LIVE) v.stop = rendered + 200;
}
void replace(const Track& t) {
  std::lock_guard<std::mutex> l(mx);
  if (!running) { tr = t; return; }
  // keep the beat: move the start so that the current beat stays where it is
  double b = (rendered - startFrame) / framesPerBeat();
  tr = t;
  startFrame = rendered - (int64_t)(b * framesPerBeat());
}
void stop(float fade) {
  std::lock_guard<std::mutex> l(mx);
  running = false; extra.clear();
  for (auto& v : voices) if (v.on) v.stop = rendered + (int64_t)(fade * RATE);
}
bool playing() { return running; }
static bool pausedB = false;
void setPaused(bool p) {
  std::lock_guard<std::mutex> l(mx);
  if (p == pausedB) return;
  pausedB = p;
  if (p) for (auto& v : voices) if (v.on && v.bus != LIVE) v.stop = rendered + 400;
}
const Track& track() { return tr; }
double beatAtFrame(double f) { return (f - startFrame) / framesPerBeat(); }
double frameOfBeat(double b) { return startFrame + b * framesPerBeat(); }
double beat() { return beatAtFrame(A::heardFrame()); }
double seconds() { return beat() * 60.0 / tr.bpm; }
int loops() { return tr.loop && tr.length > 0 ? (int)std::floor(std::max(0.0, beat()) / tr.length) : 0; }

void note(int inst, int midi, float vel, double sec) {
  std::lock_guard<std::mutex> l(mx);
  Ev e; e.inst = inst; e.note = midi; e.vel = vel;
  extra.push_back({rendered + 32, e});
  extra.back().second.len = sec;   // seconds here
  extra.back().second.tag = -2;    // marks seconds
}
void noteAt(int inst, int midi, double b, float vel, double len) {
  std::lock_guard<std::mutex> l(mx);
  Ev e; e.inst = inst; e.note = midi; e.vel = vel; e.len = len;
  extra.push_back({startFrame + (int64_t)(swingBeat(b) * framesPerBeat()), e});
}
void setChain(const Chain& c) { std::lock_guard<std::mutex> l(mx); pending = c; chainDirty = true; }
const Chain& chain() { return chainDirty ? pending : proc.c; }
float meter(int bus) { return peaks[bus]; }

void render(float* out, int n, int64_t first) {
  std::lock_guard<std::mutex> l(mx);
  rendered = first;
  if (chainDirty) { proc.setup(pending); chainDirty = false; }
  for (int b = 0; b < BUSES; b++) { busBuf[b].assign((size_t)n * 2, 0.f); }
  int64_t end = first + n;
  // the track's events in this block (paused: the start moves with the clock, the beat stands still)
  if (running && pausedB) startFrame += n;
  if (running && !pausedB) {
    double fpb = framesPerBeat();
    double len = tr.length;
    double b0 = (first - startFrame) / fpb - 0.5, b1 = (end - startFrame) / fpb + 0.5;   // a margin for swing and the drummer's rush
    int l0 = tr.loop ? (int)std::floor(std::max(0.0, b0) / len) : 0, l1 = tr.loop ? (int)std::floor(std::max(0.0, b1) / len) : 0;
    for (int lp = l0; lp <= l1; lp++) {
      for (const Ev& e : tr.ev) {
        double eb = swingBeat(e.beat);
        if (busOf(e.inst) == DRUMS && faults.drumRush != 0) eb -= faults.drumRush * std::fmod(e.beat, 16.0) / 4;
        double fb = (lp * len + eb) * fpb + startFrame;
        int64_t f = (int64_t)std::floor(fb);
        if (f < first || f >= end) continue;
        if (!tr.loop && e.beat >= len) continue;
        Ev ee = e;
        if (busOf(e.inst) == BASSBUS && faults.wrongNoteBeat >= 0 && (int)std::floor(e.beat + 1e-6) == faults.wrongNoteBeat) ee.note += 1;
        spawn(ee, f, e.len > 0 ? e.len * fpb : 0);
      }
    }
    if (!tr.loop && (first - startFrame) / fpb > len + 4) running = false;
  }
  for (size_t i = 0; i < extra.size();) {
    if (extra[i].first < end) {
      const Ev& e = extra[i].second;
      double lenF = e.tag == -2 ? e.len * RATE : e.len * framesPerBeat();
      spawn(e, std::max(first, extra[i].first), lenF);
      extra.erase(extra.begin() + i);
    } else i++;
  }
  // voices
  for (auto& v : voices) {
    if (!v.on) continue;
    float* b = busBuf[v.bus].data();
    const auto& s = *v.s;
    float pl = std::min(1.f, 1 - v.pan), pr = std::min(1.f, 1 + v.pan);
    for (int i = 0; i < n; i++) {
      int64_t f = first + i;
      if (f < v.start) continue;
      if (v.stop >= 0 && f >= v.stop) { v.rel -= 1.f / 480; if (v.rel <= 0) { v.on = false; break; } }
      int p = (int)v.pos;
      if (p + 1 >= (int)s.size()) { v.on = false; break; }
      float fr = (float)(v.pos - p);
      float x = (s[p] * (1 - fr) + s[p + 1] * fr) * v.gain * v.rel;
      b[i * 2] += x * pl; b[i * 2 + 1] += x * pr;
      v.pos += v.rate;
    }
  }
  // the bass: synth and live through the chain
  float* bb = busBuf[BASSBUS].data();
  float* lb = busBuf[LIVE].data();
  std::vector<float> live(n, 0.f);
  BassIn::monitorRead(live.data(), n);
  if (faults.boom != boomFor) { boomEq.lowshelf(110, faults.boom); boomFor = faults.boom; }
  for (int i = 0; i < n; i++) {
    float syn = mute[BASSBUS] ? 0 : bb[i * 2] * vol[BASSBUS];
    float liv = mute[LIVE] ? 0 : live[i] * vol[LIVE];
    float x = proc.run(syn + liv);
    if (faults.boom != 0) x = boomEq.run(x);
    if (faults.hum > 0) { humPh += 50.f / RATE; if (humPh > 1) humPh -= 1; x += faults.hum * (0.6f * std::sin(6.2832f * humPh) + 0.3f * std::sin(12.566f * humPh) + 0.15f * std::sin(18.85f * humPh)); }
    lb[i * 2] = lb[i * 2 + 1] = x;
  }
  // mix, with a little room on drums and guitar
  float pk[BUSES] = {};
  for (int i = 0; i < n; i++) {
    float L = 0, R = 0, send = 0;
    for (int b = 0; b < BUSES; b++) {
      if (b == BASSBUS) continue;   // inside LIVE now
      float g = b == LIVE ? 1 : (mute[b] ? 0 : vol[b]);
      float l = busBuf[b][i * 2] * g, r = busBuf[b][i * 2 + 1] * g;
      // the guitar is double-tracked: a little wider
      if (b == GUITAR) { float m = (l + r) * 0.5f; l = m * 0.95f; r = m * 0.95f; }
      L += l; R += r;
      pk[b == LIVE ? BASSBUS : b] = std::max(pk[b == LIVE ? BASSBUS : b], std::fabs(l));
      if (b == DRUMS || b == GUITAR) send += (l + r) * 0.5f;
    }
    float wet = 0;
    for (auto& c : combs) wet += c.run(send * 0.12f);
    for (auto& a : alls) wet = a.run(wet);
    L += wet * 0.5f; R += wet * 0.5f;
    out[i * 2] += (float)std::tanh(L * master) ;
    out[i * 2 + 1] += (float)std::tanh(R * master);
  }
  for (int b = 0; b < BUSES; b++) peaks[b] = std::max(pk[b], peaks[b] * 0.85f);
  peaks[LIVE] = BassIn::level();
}
}  // namespace Band
