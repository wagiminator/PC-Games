// DINO HAVEN (native): test scenes and a building script for the test mode (not part of the browser version).
// The script lays out a small park the way a player would (paths, an enclosure with water and a feeder, a hatchery,
// shops at the path, rangers, dinosaurs) and writes every step to DH_PLAN_OUT, so that the browser version can build
// exactly the same park for comparisons.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include "game.h"
#include "render.h"
#include "sim.h"
#include "states.h"
#include <SDL3/SDL.h>

namespace DH {
namespace Test {
using namespace Sim;
void startLevel(int level, bool sandbox);
void setSpeed(int s);
void camera(double i, double j, double z) { R::cam.z = z; R::centerOn(i, j); }
static std::ofstream plan;
static bool act(const std::string& key, int i, int j, bool flip = false) {
  Check r = apply(key, i, j, flip);
  if (r.ok && plan) plan << "apply " << key << " " << i << " " << j << " " << flip << "\n";
  return r.ok;
}
static bool hireOne(const std::string& role) {
  Check r = hire(role);
  if (r.ok && plan) plan << "hire " << role << "\n";
  return r.ok;
}
// is the rectangle all land and free (decoration allowed)?
static bool freeRect(int i0, int j0, int w, int h) {
  Park& s = *S();
  for (int j = j0; j < j0 + h; j++) for (int i = i0; i < i0 + w; i++) {
    if (!inMap(i, j)) return false;
    int k = idx(i, j);
    if (!s.terr[k] || s.path[k] || s.fence[k] || s.occ[k]) return false;
  }
  return true;
}
// a ring of fences (w x h outside size) somewhere near (ci, cj); returns its corner
static bool enclosure(int ci, int cj, int w, int h, int& oi, int& oj, const std::string& fence = "fence_w") {
  for (int r = 0; r < 30; r++)
    for (int dj = -r; dj <= r; dj++) for (int di = -r; di <= r; di++) {
      if (std::max(std::abs(di), std::abs(dj)) != r) continue;
      int i0 = ci + di, j0 = cj + dj;
      if (!freeRect(i0 - 1, j0 - 1, w + 2, h + 2)) continue;
      for (int i = i0; i < i0 + w; i++) { act(fence, i, j0); act(fence, i, j0 + h - 1); }
      for (int j = j0 + 1; j < j0 + h - 1; j++) { act(fence, i0, j); act(fence, i0 + w - 1, j); }
      oi = i0; oj = j0;
      return true;
    }
  return false;
}
// a building of size n next to the path tile (pi, pj), on one of its sides
static bool besidePath(const std::string& key, int pi, int pj) {
  const Item& it = item(key);
  int n = it.n, o = (n - 1) / 2;
  const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (auto& d : D) {
    // the centre tile so that the footprint touches the path tile with one side
    int ci = pi + d[0] * (d[0] > 0 ? 1 + o : n - o), cj = pj + d[1] * (d[1] > 0 ? 1 + o : n - o);
    if (check(key, ci, cj).ok && act(key, ci, cj)) return true;
  }
  return false;
}
// a route over free land from (i0, j0) towards the middle of the island (breadth-first, at most len tiles)
static std::vector<std::array<int, 2>> landRoute(int i0, int j0, int len) {
  Park& s = *S();
  int c = (N - 1) / 2;
  std::vector<int> prev(N * N, -2), q{idx(i0, j0)};
  prev[q[0]] = -1;
  int best = q[0]; double bd = 1e9;
  for (size_t h = 0; h < q.size(); h++) {
    int k = q[h], i = k % N, j = k / N;
    double d = std::hypot(i - c, j - c);
    if (d < bd) { bd = d; best = k; }
    const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (auto& dd : D) {
      int x = i + dd[0], y = j + dd[1];
      if (!inMap(x, y)) continue;
      int n = idx(x, y);
      if (prev[n] != -2 || !s.terr[n] || s.occ[n] || s.fence[n]) continue;
      // keep a tile of land on both sides, so that shops fit next to the path
      int land = 0;
      for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (inMap(x + a, y + b) && s.terr[idx(x + a, y + b)]) land++;
      if (land < 9) continue;
      prev[n] = k; q.push_back(n);
    }
  }
  std::vector<std::array<int, 2>> r;
  for (int k = best; k >= 0 && prev[k] != -1; k = prev[k]) r.push_back({k % N, k / N});
  std::reverse(r.begin(), r.end());
  if ((int)r.size() > len) r.resize(len);
  return r;
}
// the park of the building script on the current island
static void buildPark() {
  Park& s = *S();
  const char* out = SDL_getenv("DH_PLAN_OUT");
  if (out) plan.open(out);
  const Entrance& e = s.entrance;
  auto path = landRoute(e.si - 9, e.sj, 18);
  for (auto& p : path) act("path", p[0], p[1]);
  // shops along the path, the hatchery and the ranger station further on
  const char* along[6] = {"food", "drinks", "toilet", "hatchery", "ranger_st", "bench"};
  size_t at = 1;
  for (auto* key : along) {
    while (at < path.size() && !besidePath(key, path[at][0], path[at][1])) at++;
    at += 2;
  }
  // an enclosure near the end of the path with water and a feeder
  auto end = path.empty() ? std::array<int, 2>{e.si - 9, e.sj} : path.back();
  int oi, oj;
  if (enclosure(end[0] - 4, end[1] - 4, 9, 8, oi, oj)) {
    act("dig", oi + 2, oj + 2); act("dig", oi + 3, oj + 2); act("dig", oi + 2, oj + 3);
    act("feed_h", oi + 6, oj + 5);
    act("jungle", oi + 6, oj + 2); act("fern", oi + 2, oj + 5); act("palm", oi + 4, oj + 5);
    recalc();
    for (int n = 0; n < 4; n++) act("galli", oi + 4 + (n % 2), oj + 3 + n / 2);
    for (int n = 0; n < 2; n++) act("trike", oi + 3 + n, oj + 5);
  }
  hireOne("ranger"); hireOne("cleaner");
  if (plan) plan << "done\n";
  plan.close();
  if (SDL_getenv("DH_PLAN_LOG")) std::printf("built: %zu buildings, %zu dinos, money %s\n", s.buildings.size(), s.dinos.size(), U::fmt(s.money).c_str());
}
// every species side by side in one large enclosure
static void parade() {
  startLevel(-1, true);
  Park& s = *S();
  const int c = N / 2;
  for (int j = c - 17; j <= c + 17; j++) for (int i = c - 17; i <= c + 17; i++) {
    const int k = idx(i, j);
    s.terr[k] = 1; s.deco[k] = 0; s.path[k] = 0;
    if (i == c - 17 || i == c + 17 || j == c - 17 || j == c + 17) { s.fence[k] = 2; s.fhp[k] = 320; }
  }
  s.dinos.clear();
  recalc();
  for (size_t n = 0; n < SPECIES.size(); n++) {
    const double sx = ((int)(n % 6) - 2.5) * 205 / 32, sy = ((int)(n / 6) - 1.5) * 150 / 16;
    auto d = addDino(SPECIES[n].key, c + 0.5 + (sx + sy) / 2, c + 0.5 + (sy - sx) / 2);
    d->age = 9999; d->t = 99999; d->dir = 0;
  }
  s.stepsDone = true;
  camera(c + 0.5, c + 0.5, 1);
}
void scene(int n) {
  if (n == 2) { parade(); return; }
  startLevel(0, false);
  if (n >= 1) buildPark();
  const Entrance& e = S()->entrance;
  camera(e.si - 14, e.sj - 8, 1);
}
// events of the test mode (--at): storm, loose, caught, won, failed, title
void event(const std::string& what) {
  if (what == "title") { Main::setState("title"); return; }
  if (!S()) return;
  if (what == "storm") S()->storm = 14;
  if (what == "won" || what == "failed") S()->over = what;
  if (what == "loose" && !S()->dinos.empty()) S()->dinos[0]->escaped = true;
  if (what == "caught") for (auto& d : S()->dinos) d->escaped = false;
}
// the script builds once at the start; then the park runs on its own
void autopilot(float) {
  static bool done = false;
  if (!done && S() && !S()->demo && Main::state == "play") { done = true; buildPark(); }
}
}  // namespace Test
}  // namespace DH
