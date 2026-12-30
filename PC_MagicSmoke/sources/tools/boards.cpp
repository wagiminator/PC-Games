// makes many boards of every size, solves them by thinking only and prints what they need
#include <chrono>
#include <cstdio>
#include "../src/board.h"
std::mt19937 U::rngEngine{1}; float U::stepK = 1;
using namespace MS;
int main() {
  Size S[] = {{4, 3, 2, 2, 0, 0, 0}, {5, 4, 3, 4, 0, 0, 1}, {6, 4, 3, 6, 2, 0, 2}, {6, 5, 4, 8, 2, 2, 2}, {7, 5, 3, 10, 3, 3, 3}};
  for (auto& s : S) {
    int lv[4] = {}, steps = 0, parts = 0, wrong = 0, deg[8] = {}, kinds[7] = {}; double worst = 0, sum = 0; int N = 300;
    for (int i = 0; i < N; i++) {
      auto t0 = std::chrono::steady_clock::now(); Board b; b.make(i + 1, s); double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); sum += ms; worst = std::max(worst, ms);
      parts += (int)b.parts.size(); for (auto& p : b.parts) { deg[p.links.size()]++; kinds[p.kind]++; }
      while (!b.done()) { Step q = b.think(); if (q.safe.empty() && q.bad.empty()) { wrong++; break; } lv[q.level]++; steps++; for (int k : q.bad) { if (!b.parts[k].bad) wrong++; b.parts[k].mark = true; } for (int k : q.safe) if (!b.measure(k, nullptr)) wrong++; }
    }
    printf("%dx%d: parts %.1f faults %d | steps %.1f (one reading %.1f, two %.1f, all %.1f) | legs", s.cols, s.rows, (double)parts / N, s.bad, (double)steps / N, (double)lv[1] / N, (double)lv[2] / N, (double)lv[3] / N);
    for (int i = 1; i < 8; i++) printf(" %.1f", (double)deg[i] / N); printf(" | %.1f ms, worst %.0f ms | wrong %d\n", sum / N, worst, wrong);
  }
}
