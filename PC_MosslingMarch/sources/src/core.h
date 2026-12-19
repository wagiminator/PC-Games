// MOSSLING MARCH (native): small helpers shared by all modules – the counterpart of the U part of util.js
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
inline bool chance(float p) { return random() < p; }
template <class T> const T& pick(const std::vector<T>& v) { return v[std::min(v.size() - 1, (size_t)std::floor(random() * v.size()))]; }
inline float ease(float t) { return t < 0 ? 0 : t > 1 ? 1 : t * t * (3 - 2 * t); }
template <class T> std::vector<T>& shuffle(std::vector<T>& a) {
  for (int i = (int)a.size() - 1; i > 0; i--) { int j = (int)std::floor(random() * (i + 1)); std::swap(a[i], a[j]); }
  return a;
}
template <class T> bool has(const std::vector<T>& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
inline bool has(const std::vector<std::string>& v, const char* x) { return std::find(v.begin(), v.end(), std::string(x)) != v.end(); }
// 1234567 -> "1,234,567"
std::string fmt(double n);

// xorshift generator as in U.rng(seed)
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed ? seed : 1) {}
  float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s / 4294967296.0); }
};
}  // namespace U
