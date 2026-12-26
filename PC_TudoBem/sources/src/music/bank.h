// A bank: many short mono samples in one Ogg Vorbis file, and a text file that says which instrument uses which piece.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Gen {
struct Zone { float root = 60; int start = 0, len = 0, loopA = 0, loopB = 0; };   // loopB 0: plays once
struct Inst {
  std::string name;
  float vol = 1, pan = 0, send = 0, att = 0.003f, rel = 0.1f, bright = 16000, spread = 0, keys = 0;         // keys: low notes left, high notes right
  int loud = -1; float above = 0.70f;           // the instrument that plays the notes louder than this instead
  int right = -1;                               // stereo samples: the instrument with the right channel
  bool wide = false;                            // two slightly detuned voices left and right
  std::vector<std::vector<Zone>> z;             // [take][zone]: takes alternate when a note repeats
  const Zone& pick(int take, float note) const;
};
struct Bank {
  std::vector<Inst> ins;
  std::vector<int16_t> pcm;                     // 44.1 kHz
  int find(const std::string& name) const;
  static std::shared_ptr<const Bank> get(const std::string& file, std::string* error);
  static std::shared_ptr<const Bank> join(const Bank& a, const Bank& b);   // all instruments of a, and those of b that a does not have
};
// one sample, read with cubic interpolation and looped
inline float sampleAt(const int16_t* x, const Zone& z, double p) {
  int a = (int)p; float f = float(p - a);
  auto at = [&](int k) -> float { if (z.loopB && k >= z.loopB) k -= z.loopB - z.loopA; return k < 0 || k >= z.len ? 0.f : x[k] * (1.f / 32768); };
  float y0 = at(a - 1), y1 = at(a), y2 = at(a + 1), y3 = at(a + 2);
  float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
  return ((c3 * f + c2) * f + c1) * f + y1;
}
}  // namespace Gen
