// how do different walkers fare? ./walkers
#include <cstdio>
#include <random>
#include "../src/listener.h"
std::mt19937 R(1); float U(float a, float b) { return std::uniform_real_distribution<float>(a, b)(R); } float N(float s) { return std::normal_distribution<float>(0, s)(R); }
struct Stage { const char* n; int paces, mem; float width, gain, water, drum, sink; };
int main() {
  Stage S[] = {{"1", 36, 5, .11f, .31f, 30, 0, 0}, {"2", 48, 6, .11f, .29f, 40, .18f, 0}, {"3", 56, 6, .115f, .30f, 47, .08f, .10f}};
  const char* W[] = {"even, human", "limping", "waltz", "tries to be random", "rings, slow eye", "rings, good", "rings, very good"};
  for (int e = 0; e < 3; e++) for (auto s : S) { const Ease& z = EASE[e]; s.water *= z.water; printf("%s, stage %s\n", e == 0 ? "easy" : e == 1 ? "normal" : "hard", s.n);
    for (int w = 0; w < 7; w++) { int ok = 0, dry = 0; double paces = 0, sec = 0, g = 0; const int M = 800;
      for (int m = 0; m < M; m++) {
        Listener L; L.memory = s.mem + z.memory; L.width = s.width * z.width; L.habit = z.habit; Ear E; E.gain = s.gain * z.gain; E.calm = z.calm; float d = 0, t = 0, o = 0; int k = 0;
        while (k < s.paces) {
          bool dr = U(0, 1) < s.drum, si = U(0, 1) < s.sink; float p = .6f * std::exp(N(.07f)); if (w == 1) p = (k % 2 ? .4f : .9f) * std::exp(N(.06f)); if (w == 2) p = (k % 3 ? .45f : .9f) * std::exp(N(.06f)); if (w == 3) { o = -.35f * o + N(.32f); p = .62f * std::exp(o); }
          if (w >= 4) { // looks for the quietest moment, the sooner the better
            float err = w == 4 ? .085f : w == 5 ? .05f : .028f, best = 9; float left = (s.water - t) / (s.paces - k), hurry = left < .85f ? .5f : .22f; for (float q = .32f; q < (si ? .85f : 2.f); q += .02f) { float c = L.expects(q) * 1.2f + q * hurry; if (c < best) { best = c; p = q; } } p = std::max(.22f, p + N(err)); }
          float f = L.expects(p); d = std::max(0.f, d + E.step(f, dr, p < .28f) + (si ? std::max(0.f, p - .85f) * .5f : 0)); L.hear(p); t += p; k++; g += f; if (d >= 1 || t > s.water) break; }
        if (k == s.paces && d < 1 && t <= s.water) ok++; else if (t > s.water) dry++; paces += k; sec += t; }
      printf("  %-18s crosses %3d%%  dry %3d%%  paces %4.1f  pause %.2f  expected %.2f\n", W[w], ok * 100 / M, dry * 100 / M, paces / M, sec / paces, g / paces); } }
}
