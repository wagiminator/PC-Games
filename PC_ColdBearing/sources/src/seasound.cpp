// COLD BEARING: the sounds under water. Every source is a little machine of filtered noise and a few sines:
// a screw is noise that swells with every blade, and no two blades of a real screw are the same.
#include "seasound.h"
#include <cmath>
#include <cstdint>
#include "sim.h"

namespace {
const int RATE = 48000;
const float TAU = 6.2831853f;
struct White { uint32_t s = 2463534242u; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s * 4.6566e-10f; } };
struct Pole { float y = 0; float lp(float x, float a) { return y += (x - y) * a; } };
inline float coef(float hz) { return 1 - std::exp(-TAU * hz / RATE); }
struct Band {                      // state variable band pass
  float l = 0, b = 0;
  float run(float x, float f, float q) { l += f * b; float h = x - l - q * b; b += f * h; return b; }
};
inline float fcoef(float hz) { return 2 * std::sin(3.14159265f * hz / RATE); }

struct Voice {
  int id = -1, kind = -1; float gain = 0, pan = 0, rate = 1, dist = 0;
  double blade = 0, shaft = 0; float ph[4] = {}; Band b1, b2; Pole l1, l2, out; float ring = 0, knock = 0, song = 0;
  void reset(int i, int k) { *this = Voice(); id = i; kind = k; }
  float run(White& w) {
    const float dt = 1.f / RATE;
    float n = w(), o = 0;
    switch (kind) {
      case Sea::SCREW: case Sea::DECOY: {
        bool fake = kind == Sea::DECOY;
        double old = blade; blade += rate * dt; shaft += rate * dt / 5;
        float f = (float)(blade - std::floor(blade));
        static const float SIZE[5] = {1.f, 0.62f, 0.8f, 0.55f, 0.72f};
        float amp = fake ? 0.8f : SIZE[(int)std::floor(blade) % 5];
        float env = f < 0.12f ? f / 0.12f : std::exp(-(f - 0.12f) * (fake ? 7.5f : 4.2f));
        float swish = b1.run(n, fcoef(fake ? 760.f : 420.f), 0.7f), low = b2.run(n, fcoef(130), 0.5f);
        o = (swish * 1.5f + low * 1.1f) * env * amp * 2.1f;
        if (fake) { if (std::floor(old) != std::floor(blade)) ring = 1; ring *= 0.9994f; ph[0] += 1130 * dt; ph[0] -= std::floor(ph[0]); o += std::sin(TAU * ph[0]) * ring * 0.10f; }
        else { ph[0] += (46 + rate * 3) * dt; ph[0] -= std::floor(ph[0]); o += std::sin(TAU * ph[0]) * 0.10f * (0.6f + 0.4f * (float)std::sin(TAU * shaft)); }
        break;
      }
      case Sea::MERCHANT: {
        double old = blade; blade += rate * dt;
        float f = (float)(blade - std::floor(blade)), env = f < 0.25f ? f / 0.25f : std::exp(-(f - 0.25f) * 2.6f);
        float low = b1.run(n, fcoef(95), 0.35f), mid = b2.run(n, fcoef(260), 0.8f);
        if (std::floor(old) != std::floor(blade)) knock = ((int)std::floor(blade) % 4 == 0) ? 1.f : 0.45f;
        knock *= 0.99955f; ph[0] += 31.f * dt; ph[0] -= std::floor(ph[0]); ph[1] += 172.f * dt; ph[1] -= std::floor(ph[1]);
        o = low * env * 2.4f + mid * env * 1.1f + (2 * ph[0] - 1) * 0.10f + std::sin(TAU * ph[1]) * knock * 0.22f;
        break;
      }
      case Sea::FISH: {
        blade += 31 * dt * rate; float f = (float)(blade - std::floor(blade));
        float hiss = b1.run(n, fcoef(2300 * rate), 0.45f) * (0.45f + 0.55f * (1 - f));
        ph[0] += 910 * rate * dt; ph[0] -= std::floor(ph[0]); ph[1] += 1373 * rate * dt; ph[1] -= std::floor(ph[1]);
        o = hiss * 0.6f + (std::sin(TAU * ph[0]) * 0.10f + std::sin(TAU * ph[1]) * 0.055f) * (0.75f + 0.25f * f);
        break;
      }
      case Sea::WHALE: {
        // one phrase: a low call that bends up, a pause, a long falling answer
        song += dt; float t = song, f = 0, a = 0;
        auto arc = [](float x) { return x <= 0 || x >= 1 ? 0.f : std::sin(3.14159f * x); };
        if (t < 2.6f) { float x = t / 2.6f; f = 170 + 210 * x * x; a = arc(x); }
        else if (t > 3.4f && t < 6.8f) { float x = (t - 3.4f) / 3.4f; f = 430 - 220 * std::pow(x, 0.7f) + 9 * std::sin(TAU * 5 * t); a = arc(std::pow(x, 0.6f)); }
        else if (t > 7.6f && t < 10.4f) { float x = (t - 7.6f) / 2.8f; f = 210 + 60 * std::sin(3.14159f * x); a = arc(x) * 0.8f; }
        ph[0] += f * dt; ph[0] -= std::floor(ph[0]);
        float s = std::sin(TAU * ph[0]);
        o = (s + 0.28f * std::sin(2 * TAU * ph[0]) + 0.12f * std::sin(3 * TAU * ph[0])) * a * 0.30f;
        break;
      }
      default: break;
    }
    // distance and the layer take the highs away
    return out.lp(o, 0.03f + 0.55f * (1 - dist) * (1 - dist));
  }
};
// a small room of water: four delays that feed each other
struct Space {
  static constexpr int L[4] = {2473, 3301, 4211, 5237};
  std::vector<float> d[4]; int p[4] = {}; Pole f[4];
  Space() { for (int i = 0; i < 4; i++) d[i].assign(L[i], 0); }
  void run(float x, float& l, float& r) {
    float a[4]; for (int i = 0; i < 4; i++) a[i] = f[i].lp(d[i][p[i]], 0.28f);
    float s = (a[0] + a[1] + a[2] + a[3]) * 0.5f;
    for (int i = 0; i < 4; i++) { d[i][p[i]] = x + (a[i] - s) * 0.80f; if (++p[i] >= L[i]) p[i] = 0; }
    l += a[0] + a[2]; r += a[1] + a[3];
  }
};
constexpr int Space::L[4];

class SeaSound : public Gen::Generator {
  Ear& e; White w; Voice v[Ear::SLOTS]; Space space; Band s1, s2; Pole sl, sr, e1; float sea = 0, own = 0, engine = 0, ph = 0, ph2 = 0; double t = 0;
 public:
  explicit SeaSound(Ear& ear) : e(ear) {}
  int rate() const override { return RATE; }
  double length() const override { return 0; }
  int voices() const override { int n = 0; for (auto& q : v) n += q.gain > 0.001f; return n; }
  size_t render(float* out, size_t frames) override {
    for (size_t done = 0; done < frames;) {
      size_t n = std::min<size_t>(64, frames - done);
      struct Go { float g, dg, p; bool on; } go[Ear::SLOTS];
      for (int i = 0; i < Ear::SLOTS; i++) {
        auto& q = e.s[i]; Voice& x = v[i];
        int id = q.id.load(), kind = q.kind.load(); float want = q.gain.load();
        if (kind < 0 || (x.id != id && x.gain > 0.003f)) want = 0;       // another source: fade the old one first
        else if (x.id != id) x.reset(id, kind);
        x.rate += (q.rate.load() - x.rate) * 0.02f; x.pan += (q.pan.load() - x.pan) * 0.02f; x.dist += (q.dist.load() - x.dist) * 0.02f;
        float g = x.gain + (want - x.gain) * 0.012f;
        go[i] = {x.gain, (g - x.gain) / n, x.pan, g > 0.0004f || x.gain > 0.0004f}; x.gain = g;
      }
      float m = e.master.load(); sea += (e.sea.load() - sea) * 0.01f; own += (e.own.load() - own) * 0.01f; engine += (e.engine.load() - engine) * 0.01f;
      for (size_t k = 0; k < n; k++) {
        t += 1.0 / RATE;
        float n1 = w(), n2 = w(), slow = 0.75f + 0.25f * (float)std::sin(t * 0.37) * (float)std::sin(t * 0.13 + 1);
        float L = sl.lp(n1, 0.012f) * 1.25f * sea * slow, R = sr.lp(n2, 0.012f) * 1.25f * sea * slow;
        float flow = s1.run(n1, 0.09f, 1.1f) * own * 0.55f; L += flow; R += s2.run(n2, 0.09f, 1.1f) * own * 0.55f;
        if (engine > 0.002f) { ph += (38 + 62 * own) / RATE; if (ph >= 1) ph -= 1; ph2 += (38 + 62 * own) * 2.02f / RATE; if (ph2 >= 1) ph2 -= 1; float h = (std::sin(TAU * ph) + 0.35f * std::sin(TAU * ph2)) * engine * 0.06f; L += h; R += h; }
        float wet = 0;
        for (int i = 0; i < Ear::SLOTS; i++) if (go[i].on) {
          float x = v[i].run(w) * (go[i].g += go[i].dg), a = (go[i].p + 1) * 0.7854f;
          L += x * std::cos(a) * 1.3f; R += x * std::sin(a) * 1.3f; wet += x;
        }
        space.run(wet * 0.16f, L, R);
        *out++ = std::tanh(L * m); *out++ = std::tanh(R * m);
      }
      done += n;
    }
    return frames;
  }
};
}  // namespace
std::unique_ptr<Gen::Generator> makeSeaSound(Ear& ear) { return std::make_unique<SeaSound>(ear); }
