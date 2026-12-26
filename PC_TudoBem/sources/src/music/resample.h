// Plays a generator at the rate of the sound card: a windowed sinc with 24 taps, 256 places between two samples.
#pragma once
#include "generator.h"
#include <cmath>
#include <memory>
#include <vector>

namespace Gen {
class Resampler {
  static const int TAPS = 24, PHASES = 256; static constexpr double PI = 3.14159265358979323846;
  std::unique_ptr<Generator> g_; std::vector<float> in_, taps_; double at_ = TAPS / 2 - 1, step_; bool over_ = false;
  static double bessel(double x) { double s = 1, t = 1; for (int k = 1; k < 24; k++) { t *= x / (2 * k); s += t * t; } return s; }
 public:
  Resampler(std::unique_ptr<Generator> g, double rate) : g_(std::move(g)), in_(2 * TAPS, 0.f), taps_((PHASES + 1) * TAPS), step_(g_->rate() / rate) {
    const double cut = std::min(1.0, 1 / step_) * 0.94; in_.reserve(16384);
    for (int p = 0; p <= PHASES; p++) for (int i = 0; i < TAPS; i++) { double x = i - TAPS / 2 + 1 - p / double(PHASES), w = x / (TAPS / 2), s = std::fabs(x) < 1e-9 ? 1 : std::sin(PI * x * cut) / (PI * x * cut); taps_[p * TAPS + i] = std::fabs(w) >= 1 ? 0.f : float(cut * s * bessel(8 * std::sqrt(1 - w * w)) / bessel(8)); }
  }
  Generator& piece() { return *g_; }
  bool over() const { return over_; }
  // n frames, added to L and R (stride: distance of two samples), growing from gain by dg each frame; false when the piece had ended before
  bool mix(float* L, float* R, int stride, int n, float gain, float dg = 0) {
    if (over_) return false;
    int need = int(at_ + step_ * n) + TAPS + 2, have = (int)in_.size() / 2;
    if (need > have) { in_.resize(2 * need, 0.f); size_t got = g_->render(in_.data() + 2 * have, need - have); if (got < size_t(need - have)) over_ = true; }
    for (int i = 0; i < n; i++, gain += dg) {
      double x = at_ + step_ * i; int a = (int)x; double f = (x - a) * PHASES; int p = (int)f; float t = float(f - p); const float *s = in_.data() + 2 * (a - TAPS / 2 + 1), *u = taps_.data() + p * TAPS, *v = u + TAPS; float l = 0, r = 0;
      for (int j = 0; j < TAPS; j++) { float c = u[j] + (v[j] - u[j]) * t; l += s[2 * j] * c; r += s[2 * j + 1] * c; }
      L[i * stride] += l * gain; R[i * stride] += r * gain;
    }
    at_ += step_ * n; int used = int(at_) - TAPS / 2; if (used > 0) { in_.erase(in_.begin(), in_.begin() + 2 * used); at_ -= used; }
    return true;
  }
};
}  // namespace Gen
