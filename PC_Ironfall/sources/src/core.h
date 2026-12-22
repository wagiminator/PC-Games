// IRONFALL (native): small helpers shared by all modules – the counterpart of the U part of util.js.
// The simulation works in doubles like JavaScript, so that it follows the browser version step by step.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <random>
#include <string>
#include <vector>

namespace U {
constexpr float W = 1280, H = 720;
constexpr double PI = 3.14159265358979323846;
constexpr double TAU = PI * 2;

// Math.random(): a Mersenne twister; test runs (--seed) use the xorshift generator below instead, so that the
// browser version can be given the same numbers
double random();
void seedRandom(uint32_t seed);
inline double clamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }
inline double rand(double a = 1) { return random() * a; }
inline double rand(double a, double b) { return a + random() * (b - a); }
inline int randi(int a, int b) { return (int)std::floor(rand((double)a, (double)b + 1)); }
inline bool chance(double p) { return random() < p; }
template <class T> const T& pick(const std::vector<T>& v) { return v[(size_t)std::floor(random() * v.size())]; }
inline double dist2(double ax, double ay, double bx, double by) { const double dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }
inline double angDiff(double a, double b) { return std::atan2(std::sin(a - b), std::cos(a - b)); }
inline double sign(double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline double round(double v) { const double f = std::floor(v); return v - f >= 0.5 ? f + 1 : f; }  // Math.round
// random numbers for the drawing only: the rules must not depend on how often a picture is drawn
double wild(double a = 0, double b = 1);
inline double ease(double t) { return t < 0 ? 0 : t > 1 ? 1 : t * t * (3 - 2 * t); }
// 1234567 -> "1,234,567"
std::string fmt(double n);
// Math.hypot as V8 computes it (scaled, with Kahan summation)
inline double hypot(double a, double b) {
  a = std::fabs(a); b = std::fabs(b);
  double mx = std::max(a, b);
  if (std::isinf(mx)) return INFINITY;
  if (std::isnan(a) || std::isnan(b)) return NAN;
  if (mx == 0) return 0;
  double sum = 0, comp = 0;
  for (double v : {a, b}) { double n = v / mx, summand = n * n - comp, pre = sum + summand; comp = (pre - sum) - summand; sum = pre; }
  return std::sqrt(sum) * mx;
}

// deterministic hash of an integer to [0, 1), as U.hash in the browser version
inline double hash(int i, int seed = 0) {
  int32_t h = (int32_t)(uint32_t)(int64_t)((double)i * 374761393 + (double)seed * 668265263);
  uint32_t v = (uint32_t)(h ^ (int32_t)((uint32_t)h >> 13)) * 1274126177u;
  v ^= v >> 16;
  return v / 4294967296.0;
}

// xorshift generator as in U.rng(seed)
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
  double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; }
};
}  // namespace U
