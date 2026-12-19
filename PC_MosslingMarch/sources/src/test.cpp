// MOSSLING MARCH (native): test helpers – an autopilot that plays the solutions stored with the levels, and a still
// scene for the comparison with the browser.
#include <cstdio>
#include "game.h"
#include "input.h"
#include "states.h"

namespace ML {
State* makePlay();
float& playCam();
void playPick(const Str& k);
namespace Test {
bool autoOn = false;
static G::Sim* attached = nullptr;
static std::vector<int> doneN;
// levels.js keeps a solution for every level: give `skill` to a mossling in state `st` at cell x (± tol), facing dir,
// at height y (± ytol), n times, not before tick `after`. All steps watch at the same time; each gives at most one job
// per tick.
static void tick(G::Sim& s) {
  const auto& sol = s.lv->sol;
  if (doneN.size() != sol.size()) doneN.assign(sol.size(), 0);
  for (size_t i = 0; i < sol.size(); i++) {
    const SolStep& st = sol[i];
    if (doneN[i] >= st.n || s.tick < st.after) continue;
    for (auto& mp : s.ms) {
      G::Moss& m = *mp;
      if (m.st != st.st || std::abs(m.x - st.x) > st.tol) continue;
      if (st.dir && m.dir != st.dir) continue;
      if (st.y >= 0 && std::abs(m.y - st.y) > st.ytol) continue;
      if (!G::canAssign(&m, st.skill)) continue;
      playPick(st.skill);
      if (G::assign(s, &m, st.skill)) doneN[i]++;
      break;
    }
  }
}
void frame() {
  if (!autoOn) return;
  if (::Main::state == "play" && G::cur && G::cur.get() != attached) {
    attached = G::cur.get(); doneN.clear();
    G::cur->afterTick = tick;
  }
  if (::Main::state == "play" && G::cur) {
    // follow the mosslings with the camera
    G::Sim& s = *G::cur;
    float sum = 0; int n = 0;
    for (auto& m : s.ms) if (!G::gone(m->st)) { sum += m->x; n++; }
    if (n) playCam() = U::clamp(sum / n - View::VIEW / 2, 0, std::max(0.f, s.lv->w - View::VIEW));
  }
}
// the solutions of all levels without screens, as in the browser comparison: saved mosslings and ticks per level
void solveAll() {
  for (auto& lv : LEVELS) {
    auto s = G::start(lv);
    doneN.clear();
    s->afterTick = tick;
    int n = 0;
    while (!s->over && n < 20000) { G::update(*s); n++; }
    std::printf("%s: saved %d of %d (need %d), over after %d ticks, win %d\n", lv.name.c_str(), s->saved, lv.count, lv.need, s->tick, (int)s->res.win);
  }
}
Str info() {
  char b[200];
  if (!G::cur) return "no level";
  const G::Sim& s = *G::cur;
  std::snprintf(b, sizeof b, "level %s: released %d saved %d/%d need %d, time %.0f, over %d win %d", s.lv->name.c_str(), s.released, s.saved, s.lv->count, s.lv->need,
                s.time, (int)s.over, (int)s.res.win);
  return b;
}
// a still scene: the level with the mosslings at fixed places in several poses
void scene(int level) {
  Arg a; a.idx = level;
  ::Main::setState("play", a);
  G::Sim& s = *G::cur;
  s.hatch = 24;
  const Level& lv = *s.lv;
  struct P { const char* st; int dx, dir, t; bool climb, flt; int bomb; };
  const P ps[] = {{"walk", 0, 1, 3, false, false, -1}, {"walk", 14, -1, 6, false, false, 40}, {"fall", 30, 1, 2, false, false, -1}, {"build", 46, 1, 1, false, false, -1},
                  {"block", 62, 1, 5, false, false, -1}, {"dig", 78, 1, 3, false, false, -1}, {"bash", 94, 1, 2, true, false, -1}, {"float", 110, 1, 4, false, true, -1}};
  int id = 1;
  for (auto& p : ps) {
    auto m = std::make_shared<G::Moss>();
    m->id = id++; m->st = p.st; m->dir = p.dir; m->t = p.t; m->anim = p.t; m->climb = p.climb; m->flt = p.flt; m->bomb = p.bomb;
    m->x = lv.ex + p.dx;
    m->y = lv.ey;
    // stand on the ground below the hatch (fallers and floaters stay in the air)
    if (Str(p.st) != "fall" && Str(p.st) != "float") while (m->y < T::H - 1 && !T::solid(*s.t, m->x, m->y + 1)) m->y++;
    else m->y += 20;
    s.ms.push_back(m);
  }
  s.released = (int)s.ms.size();
  Input::mouse.x = 640; Input::mouse.y = 700;
}
}  // namespace Test
}  // namespace ML
