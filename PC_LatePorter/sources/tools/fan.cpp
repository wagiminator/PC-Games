// draws the shots of the left flipper: ./fan > fan.txt (polylines), plotted by fan.py
#include <cstdio>
#include "../src/core.h"
#include "../src/table.h"
std::mt19937 U::rngEngine{1}; float U::stepK = 1;
int main(int c, char** v) {
  int which = c > 1 ? v[1][0] - 48 : 0; Table g(which); for (auto& s : g.segs) printf("S %f %f %f %f %d\n", s.a.x, s.a.y, s.b.x, s.b.y, s.kind); for (auto& b : g.bumps) printf("C %f %f %f\n", b.c.x, b.c.y, b.r); for (auto& b : g.posts) printf("C %f %f %f\n", b.c.x, b.c.y, b.r); for (auto& b : g.holes) printf("H %f %f 10\n", b.c.x, b.c.y);
  for (int f = 0; f < 2; f++) { V2 p = g.flip[f].p, q = g.flip[f].tip(); printf("F %f %f %f %f\n", p.x, p.y, q.x, q.y); }
  for (int k = 0; k < 26; k++) {
    Table t(which); float al = 6 + k * 2.2f; V2 d = t.flip[0].tip() - t.flip[0].p; d = d * (1 / len(d)); V2 n{d.y, -d.x};
    t.add(t.flip[0].p + d * al + n * 19, d * 90); t.flip[0].up = true; printf("T %f", al);
    What end = DRAIN; for (int i = 0; i < 75; i++) { t.events.clear(); t.step(1 / 60.f); printf(" %.1f %.1f", t.balls[0].p.x, t.balls[0].p.y); bool stop = t.balls[0].held; for (auto& e : t.events) if (e.what == HIT_DOOR || e.what == HIT_BUMPER || e.what == LEFT_LANE || e.what == RIGHT_LANE || e.what == IN_HOLE || e.what == HIT_WALL) { stop = true; end = e.what; } if (stop) break; }
    printf("\n"); fprintf(stderr, "%.1f -> %d  ", al, (int)end);
  }
}
