// PEARL PANIC (native): test runs – an autopilot that plays the levels, still scenes for the comparison with the browser
// version, and a short status line.
#include "game.h"
#include "states.h"

namespace PP {
void freezePlay();
namespace Test {
bool autoOn = false;
static int tick = 0;
Str info() {
  if (!G::s) return "no level";
  G::Sim& s = *G::s;
  char b[200];
  int n = 0;
  for (auto& tr : s.tracks) n += (int)tr.balls.size();
  std::snprintf(b, sizeof b, "level %d, score %d, lives %d, pearls %d, t %.1f%s", s.idx + 1, s.score, s.lives, n, s.t, s.over ? (s.over->win ? ", cleared" : ", lost") : "");
  return b;
}
// the autopilot: aims at a pearl of the shot's colour that has a neighbour of the same colour, leading it a little
static void autopilot() {
  G::Sim& s = *G::s;
  if (s.over || s.dying || s.shooter.cool > 0) return;
  auto best = [&](int c, double& bx, double& by) {
    double bestD = 1e9;
    bool found = false;
    for (auto& tr : s.tracks) {
      auto& b = tr.balls;
      for (size_t i = 0; i < b.size(); i++) {
        if (b[i].c != c || b[i].vd < 20) continue;
        bool pair = (i > 0 && b[i - 1].c == c && b[i].d - b[i - 1].d <= G::DIA + 0.5) || (i + 1 < b.size() && b[i + 1].c == c && b[i + 1].d - b[i].d <= G::DIA + 0.5);
        G::Pos p = G::pos(tr, b[i].vd);
        if (p.x < 20 || p.x > W - 20 || p.y < 20 || p.y > H - 20) continue;
        // the first pearl along the line must be this one
        double ang = std::atan2(p.y - s.shooter.y, p.x - s.shooter.x);
        G::Ray r = G::ray(s.shooter.x + std::cos(ang) * 48, s.shooter.y + std::sin(ang) * 48, ang);
        double dist = std::hypot(p.x - s.shooter.x, p.y - s.shooter.y);
        if (r.hit && r.d + 48 < dist - G::DIA) continue;
        // the danger of the front pearls counts most
        double score = (pair ? 0 : 1000) - b[i].d / tr.path.len * 500 + dist * 0.1;
        if (score < bestD) { bestD = score; bx = p.x; by = p.y; found = true; }
      }
    }
    return found;
  };
  double x = 0, y = 0;
  if (best(s.shooter.cur, x, y)) { G::aimAt(x, y); G::fire(); }
  else if (best(s.shooter.next, x, y)) G::swap();
  else {
    // no pair in reach: get rid of the pearl somewhere harmless, but only while there is a chain
    bool any = false;
    for (auto& tr : s.tracks) if (!tr.balls.empty()) any = true;
    if (any) { G::aimAt(s.shooter.x + 200, s.shooter.y - 400); G::fire(); }
  }
}
void frame() {
  if (!autoOn) return;
  tick++;
  if (::Main::state == "play" && G::s && tick % 12 == 0) autopilot();
  if (::Main::state == "results" && tick % 120 == 0) {
    State* r = ::Main::get("results");
    (void)r;
    // go on: the next level after a win, the same level after a loss
    int idx = G::s ? G::s->idx : 0;
    bool win = G::s && G::s->over && G::s->over->win;
    Arg a; a.idx = win ? idx + 1 : idx;
    if (a.idx < (int)LEVELS.size()) ::Main::setState("play", a);
  }
}
static void run(double seconds) { State* p = ::Main::get("play"); int n = (int)std::lround(seconds * 60); for (int i = 0; i < n; i++) p->update(1.0 / 60); }
// the same steps as the browser's comparison script: start the level, let it run 4 s without shooting, fix the colours
// of the shooter's pearls (the browser picks them with Math.random) and freeze the scene
void scene(int n) {
  Arg a; a.idx = n - 1;
  ::Main::setState("play", a);
  run(4);
  G::Sim& s = *G::s;
  s.shooter.cur = s.tracks[0].balls.front().c;
  s.shooter.next = s.tracks[0].balls.back().c;
  s.shooter.ang = -0.6;
  freezePlay();
  Str o;
  for (auto& tr : s.tracks) {
    char b[120];
    std::snprintf(b, sizeof b, "%s%zu pearls, first %.2f last %.2f, spawned %d", o.empty() ? "" : " | ", tr.balls.size(), tr.balls.empty() ? 0 : tr.balls.front().d, tr.balls.empty() ? 0 : tr.balls.back().d, tr.spawned);
    o += b;
  }
  std::printf("%s\n", o.c_str());
}
}  // namespace Test
}  // namespace PP
