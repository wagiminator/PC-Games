// measures the table: ./bot <games> <table> – a player with human reactions plays balls and counts what gets hit
#include <cstdio>
#include <cstdlib>
#include <map>
#include "../src/core.h"
#include "../src/table.h"
std::mt19937 U::rngEngine{1}; float U::stepK = 1;
int main(int c, char** v) {
  int n = c > 1 ? atoi(v[1]) : 200, which = c > 2 ? atoi(v[2]) : 0; std::map<int, int> hits; int hole[4] = {}; double total = 0; int stuck = 0; std::vector<float> T; int doors[6] = {}; double fast = 0; int shots = 0, stairsHit = 0; std::map<int,int> drain; std::map<std::pair<int,int>,int> lies;
  for (int g = 0; g < n; g++) {
    Table t(which); t.add(Table::start()); t.balls[0].v = {0, -U::rand(960, 1230)}; float time = 0, react[2] = {}, hold[2] = {}; bool done = false; int lane = 0; float slow = 0;
    while (!done && time < 180) {
      Ball& b = t.balls[0];
      if (b.held) { t.release(b, t.holes[b.hole].out * U::rand(0.93f, 1.07f)); }
      for (int f = 0; f < 2; f++) {
        V2 o = b.p - t.flip[f].p; float along = o.x * t.flip[f].side; bool near = along > 14 && along < 74 && o.y > -34 + along * 0.4f && o.y < 40 && b.v.y > -60;
        if (hold[f] > 0) { hold[f] -= 1 / 60.f; if (hold[f] <= 0) t.flip[f].up = false; }
        else if (near) { if (react[f] <= 0) react[f] = U::rand(0.005f, 0.07f); react[f] -= 1 / 60.f; if (react[f] <= 0) { t.flip[f].up = true; hold[f] = 0.16f; shots++; } } else react[f] = 0;
      }
      t.events.clear(); if (std::fmod(time, 12.f) < 1 / 60.f) t.turn(); t.step(1 / 60.f); time += 1 / 60.f; if (len(b.v) < 12 && !b.held && !t.waiting(b)) { if ((slow += 1 / 60.f) > 1.2f) { slow = 0; lies[{(int)b.p.x / 6 * 6, (int)b.p.y / 6 * 6}]++; } } else slow = 0; fast = std::max(fast, (double)len(t.balls[0].v));
      for (auto& e : t.events) { hits[e.what]++; if (e.what == HIT_DOOR) doors[e.id]++; if (e.what == IN_HOLE) hole[e.id]++; if (e.what == OUTLANE) lane = 1 + e.id; if (e.what == DRAIN) { done = true; drain[lane]++; } if (e.what == HIT_FLIPPER) lane = 0; }
      if (b.p.x < 0 || b.p.x > 500 || b.p.y < 0 || std::isnan(b.p.x)) { printf("out of the table %f %f\n", b.p.x, b.p.y); break; }
      if (time > 6 && t.waiting(t.balls[0])) { t.balls[0].v.y = -U::rand(960, 1230); }
    }
    if (!done) stuck++; total += time; T.push_back(time);
  }
  std::sort(T.begin(), T.end()); const char* N[] = {"bumper", "sling", "door", "wall", "flipper", "hole", "left", "right", "spin", "lane", "inlane", "outlane", "drain"};
  printf("%d balls, mean %.1f s, median %.1f s, 10%% below %.1f, over 180 s: %d, top speed %.0f, shots/ball %.1f\n", n, total / n, T[n / 2], T[n / 10], stuck, fast, shots / (double)n);
  for (auto& [k, x] : lies) printf("  lies still at %d,%d: %d\n", k.first, k.second, x);
  for (auto& [k, x] : hits) printf("  %-8s %.2f per minute\n", N[k], x / (total / 60)); printf("  pockets %.2f %.2f desk %.2f crank %.2f\n", hole[0] / (total / 60), hole[1] / (total / 60), hole[2] / (total / 60), hole[3] / (total / 60)); printf("  doors"); for (int d : doors) printf(" %.2f", d / (total / 60)); printf("\n  lost: middle %d, left %d, right %d\n", drain[0], drain[1], drain[2]);
}
