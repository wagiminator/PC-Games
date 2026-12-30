// ODD STEPS: the creature below the sand. It only hears when somebody steps, and it learns.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

struct Listener {
  int memory = 7; float width = 0.11f, habit = 0.75f;                        // for how many steps it remembers a pause, how broad a ring that leaves (in parts of the pause)
  std::vector<float> x;                                       // the logarithms of the last pauses between two steps, all of them for the habits
  struct Hoof { float x; int age; }; std::vector<Hoof> hoofs;   // the steps of a companion: they fade after three steps
  void hoof(float sec) { hoofs.push_back({std::log(std::clamp(sec, 0.15f, 2.6f)), 0}); }
  void hear(float sec) { for (auto& h : hoofs) h.age++; hoofs.erase(std::remove_if(hoofs.begin(), hoofs.end(), [](const Hoof& h) { return h.age > 2; }), hoofs.end()); x.push_back(std::log(std::clamp(sec, 0.15f, 2.6f))); if (x.size() > 40) x.erase(x.begin()); }
  // how firmly it expects the next step after so many seconds, 0 to 1. Every pause leaves a ring that fades from step to step:
  // so the gaps grow narrow, and only what was used longest ago is free again. What followed on a similar pause before
  // stays for much longer: so it learns limping, waltzes and going round in circles as well.
  float expects(float sec) const {
    int n = (int)x.size(); if (n < 1) return 0; float q = std::log(std::clamp(sec, 0.15f, 2.6f)), prev = x.back(), free = 1;
    for (int j = n - 1; j >= 0; j--) {
      int age = n - 1 - j; float a = age < memory ? 0.92f * std::pow(1 - age / (float)memory, 0.55f) : 0;
      if (j > 0 && age < memory * 3) { float d = (prev - x[j - 1]) / 0.09f; a = std::max(a, habit * std::exp(-0.5f * d * d) * (1 - age / (memory * 3.f))); }
      if (a <= 0) continue; float e = (q - x[j]) / width; free *= 1 - a * std::exp(-0.5f * e * e);
    }
    for (auto& h : hoofs) { float e = (q - h.x) / width; free *= 1 - 0.80f * (1 - h.age / 3.f) * std::exp(-0.5f * e * e); }
    return 1 - free;
  }
  void forget() { x.clear(); hoofs.clear(); }
};
struct Ease { int memory; float width, habit, gain, calm, water; };   // what a level of difficulty changes: steps less, then factors
static const Ease EASE[3] = {{-2, 0.80f, 0.35f, 0.62f, 0.090f, 1.30f}, {-1, 0.90f, 0.55f, 0.80f, 0.060f, 1.15f}, {0, 1, 0.75f, 1, 0.035f, 1}};
struct Ear {                                                  // what a step does to its attention, 0 to 1
  static constexpr float QUIET = 0.22f; float gain = 0.30f, calm = 0.035f;
  float step(float expected, bool drum, bool hurried) const {
    float d = expected > QUIET ? gain * (expected - QUIET) / (1 - QUIET) : -calm * (1 - expected / QUIET);
    if (drum) d = std::max(0.f, d) * 1.6f + 0.05f;
    if (hurried) d += 0.06f;
    return d;
  }
};
