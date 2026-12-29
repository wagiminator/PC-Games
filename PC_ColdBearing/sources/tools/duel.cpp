// lets two captains fight without pictures: duel N [skill A] [skill B]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "../src/sim.h"
std::mt19937 U::rngEngine{1}; float U::stepK = 1;
using namespace Sea;
int main(int c, char** v) {
  int n = c > 1 ? atoi(v[1]) : 50, a = c > 2 ? atoi(v[2]) : 1, b = c > 3 ? atoi(v[3]) : 1;
  int draw = 0; Skill sa = CAPTAINS[a]; if (c > 14) { float q[11]; for (int i = 0; i < 11; i++) q[i] = (float)atof(v[4 + i]); sa = {q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7], (int)q[8], q[9], q[10]}; }
  int win[3] = {}; double T = 0, pings[2] = {}, shots[2] = {}, hits[2] = {}, first = 0; auto t0 = std::chrono::steady_clock::now(); double err = 0, sp = 0; long m = 0; int nan = 0;
  for (int i = 0; i < n; i++) {
    World w; w.begin(1000 + i); Captain A(0, sa, i * 2 + 1); Captain B(1, CAPTAINS[b], i * 2 + 2); A.begin(w); B.begin(w);
    while (!w.over && w.t < 1200) { w.step(0.1f); A.think(w, 0.1f); B.think(w, 0.1f);
      if (std::fmod(w.t, 5) < 0.1f) { err += len(B.mean - w.boat[0].pos); sp += B.spread; m++; if (std::isnan(w.boat[0].pos.x) || std::isnan(B.mean.x)) nan++; } }
    win[w.over && w.winner >= 0 ? w.winner : 2]++; draw += !w.over; T += w.t; float f = 0;
    for (auto& q : w.notes) { if (q.what == PING_OUT) pings[q.side]++; if (q.what == FIRED) shots[q.side]++; if (q.what == HIT) { hits[1 - q.side]++; if (!f) f = q.t; } }
    first += f;
  }
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  printf("A(%d) %d  B(%d) %d  draw %d (%d open) | avg %.0f s, first hit %.0f s | pings %.1f/%.1f shots %.1f/%.1f hits %.2f/%.2f | B: err %.2f spread %.2f nan %d | %.4f ms per step\n", a, win[0], b, win[1], win[2], draw, T / n, first / n, pings[0] / n, pings[1] / n, shots[0] / n, shots[1] / n, hits[0] / n, hits[1] / n, err / m, sp / m, nan, ms / (T * 10));
}
