// NOTHING ON TONIGHT: small helpers shared by all modules – the counterpart of util.js
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <random>
#include <functional>
#include <algorithm>

namespace U {
constexpr float W = 1280, H = 720;
constexpr float PI = 3.14159265358979323846f;
constexpr float TAU = PI * 2;

extern std::mt19937 rngEngine;
// Math.random()
inline float random() { return std::uniform_real_distribution<float>(0.f, 1.f)(rngEngine); }
inline float clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float rand(float a = 1) { return random() * a; }
inline float rand(float a, float b) { return a + random() * (b - a); }
inline int randi(int a, int b) { return (int)std::floor(rand((float)a, (float)b + 1)); }
extern float stepK;  // step length / (1/60 s)
inline bool chance(float p) { return random() < p * stepK; }
template <class T> const T& pick(const std::vector<T>& v) { return v[(size_t)std::floor(random() * v.size()) % v.size()]; }
inline float dist2(float ax, float ay, float bx, float by) { float dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }
inline float angDiff(float a, float b) { return std::atan2(std::sin(a - b), std::cos(a - b)); }
inline float sign(float v) { return v > 0 ? 1.f : v < 0 ? -1.f : 0.f; }
// 1234567 -> "1,234,567"
std::string fmt(double n);

// xorshift generator as in U.rng(seed)
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
  double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; }
};
// deterministic hash of an integer to [0, 1)
inline double hash(int i, int seed = 0) {
  int32_t h = (int32_t)((uint32_t)i * 374761393u + (uint32_t)seed * 668265263u);
  h = (int32_t)((uint32_t)(h ^ (int32_t)((uint32_t)h >> 13)) * 1274126177u);
  h ^= (int32_t)((uint32_t)h >> 16);
  return (uint32_t)h / 4294967296.0;
}
// smooth 1D value noise
struct Noise1 {
  std::vector<float> vals;
  explicit Noise1(uint32_t seed) : vals(1024) { Rng r(seed); for (auto& v : vals) v = (float)r(); }
  float operator()(float x) const {
    float i = std::floor(x), f = x - i, t = f * f * (3 - 2 * f);
    int ii = (int)i;
    float a = vals[ii & 1023], b = vals[(ii + 1) & 1023];
    return a + (b - a) * t;
  }
};
inline float fbm(const Noise1& n, float x, int oct = 3) {
  float s = 0, a = 0.5f, f = 1, norm = 0;
  for (int i = 0; i < oct; i++) { s += a * n(x * f + i * 31.7f); norm += a; a *= 0.5f; f *= 2.03f; }
  return s / norm;
}
inline float backOut(float x) { float q = x - 1; return 1 + 2.7f * q * q * q + 1.7f * q * q; }   // a little too far and back
}  // namespace U

// "r,g,b" colour triple as used by the glow and particle code
struct Rgb {
  uint8_t r = 255, g = 255, b = 255;
  constexpr Rgb() = default;
  constexpr Rgb(int r_, int g_, int b_) : r((uint8_t)r_), g((uint8_t)g_), b((uint8_t)b_) {}
  int key() const { return (r << 16) | (g << 8) | b; }
  bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
};
// parse "255,230,160"
Rgb rgbOf(const char* s);
