// Room, echo and a soft limiter for the sample based generators.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace Gen {
class Hall {                                    // eight delay lines, mixed with each other and slowly moving
  static const int N = 8;
  std::vector<float> d_[N], pre_; int w_[N]{}, len_[N], pw_ = 0; float lp_[N]{}, g_[N], ph_ = 0, step_, damp_;
 public:
  Hall(float seconds, float damp, float size, float sr) : step_(6.2831853f * 0.37f / sr), damp_(damp) {
    const int L[N] = {1557, 1867, 2203, 2539, 2903, 3251, 3637, 4001};
    for (int i = 0; i < N; i++) { len_[i] = int(L[i] * size); d_[i].assign(len_[i] + 64, 0.f); g_[i] = std::pow(10.f, -3.f * len_[i] / (std::max(0.1f, seconds) * sr)); }
    pre_.assign(int(0.022f * sr) + 1, 0.f);
  }
  void run(float inL, float inR, float& oL, float& oR) {
    float x[N], m = 0.5f * (inL + inR); std::swap(m, pre_[pw_]); if (++pw_ == (int)pre_.size()) pw_ = 0;
    if ((ph_ += step_) > 6.2831853f) ph_ -= 6.2831853f;
    float s0 = std::sin(ph_), c0 = std::cos(ph_);
    static const float cs[N] = {1, .7071f, 0, -.7071f, -1, -.7071f, 0, .7071f}, sn[N] = {0, .7071f, 1, .7071f, 0, -.7071f, -1, -.7071f};
    for (int i = 0; i < N; i++) {
      int sz = (int)d_[i].size(); float r = w_[i] - len_[i] + 12 + 10 * (s0 * cs[i] + c0 * sn[i]); if (r < 0) r += sz;
      int a = (int)r, b = a + 1; if (a >= sz) a -= sz; if (b >= sz) b -= sz; float f = r - std::floor(r);
      lp_[i] += (d_[i][a] * (1 - f) + d_[i][b] * f - lp_[i]) * damp_; x[i] = lp_[i] * g_[i];
    }
    oL = x[0] + x[2] - x[4] + x[6]; oR = x[1] + x[3] - x[5] + x[7];
    for (int s = 1; s < N; s *= 2) for (int i = 0; i < N; i += 2 * s) for (int j = i; j < i + s; j++) { float a = x[j], b = x[j + s]; x[j] = a + b; x[j + s] = a - b; }
    for (int i = 0; i < N; i++) { d_[i][w_[i]] = x[i] * 0.35355339f + m * 0.5f + (i & 1 ? inR : inL) * 0.35f + 1e-18f; if (++w_[i] == (int)d_[i].size()) w_[i] = 0; }
  }
};
class Echo {                                    // crossing from side to side
  std::vector<float> d_; size_t p_ = 0; float fb_;
 public:
  Echo(float seconds, float feedback, float sr) : d_(std::max(1, int(seconds * sr)) * 2, 0.f), fb_(feedback) {}
  void run(float inL, float inR, float& oL, float& oR) { oL = d_[p_]; oR = d_[p_ + 1]; d_[p_] = inR + oR * fb_; d_[p_ + 1] = inL + oL * fb_; if ((p_ += 2) == d_.size()) p_ = 0; }
};
class Limiter {                                 // keeps loud passages below 1 without clipping, and removes what is below 25 Hz
  float env_ = 0, hl_ = 0, hr_ = 0, k_, rel_;
 public:
  explicit Limiter(float sr) : k_(154.f / sr), rel_(std::exp(-1.7f / sr)) {}
  void run(float& l, float& r) {
    hl_ += (l - hl_) * k_; hr_ += (r - hr_) * k_; l -= hl_; r -= hr_;
    float pk = std::max(std::fabs(l), std::fabs(r)); env_ = pk > env_ ? env_ + (pk - env_) * 0.01f : env_ * rel_;
    if (env_ > 0.6f) { float g = std::pow(0.6f / env_, 0.6f); l *= g; r *= g; }
    l = std::tanh(l * 0.95f); r = std::tanh(r * 0.95f);
  }
};
}  // namespace Gen
