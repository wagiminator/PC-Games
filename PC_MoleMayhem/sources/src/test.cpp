// MOLE MAYHEM (native): test runs – still scenes for the comparison with the browser version, and a short status line.
#include "game.h"
#include "states.h"

namespace MM {
namespace Test {
bool autoOn = false;
void frame() {}
Str info() {
  if (!match) return "no match";
  G::Sim& s = *match;
  Str o = "turn " + std::to_string(s.turnN) + ", phase " + s.phase;
  for (auto& t : s.teams) {
    int hp = 0, n = 0;
    for (auto& m : t->moles) if (!m->dead) { n++; hp += std::max(0, m->hp); }
    o += ", " + t->name + " " + std::to_string(n) + "/" + std::to_string(hp);
  }
  if (s.over) o += s.winner ? ", winner " + s.winner->name : ", nobody won";
  return o;
}
// the same steps as the browser's comparison script: start a match of four human teams (so nobody acts), give the moles
// fixed names, let the match run, then freeze it with a fixed camera
static void run(double seconds) { State* p = ::Main::get("play"); int n = (int)std::lround(seconds * 60); for (int i = 0; i < n; i++) p->update(1.0 / 60); }
void scene(int n) {
  static const char* THEME[4] = {"meadow", "desert", "arctic", "volcano"};
  static const char* NAMES[4] = {"Red Diggers", "Blue Burrowers", "Green Gophers", "Yellow Tunnelers"};
  G::Cfg cfg;
  cfg.seed = 7 + (n - 1) * 14;
  cfg.theme = THEME[(n - 1) % 4];
  for (int i = 0; i < 4; i++) cfg.teams.push_back({i, NAMES[i], "human", ""});
  cfg.moles = 3; cfg.hp = 100; cfg.turnTime = 45; cfg.mines = true; cfg.sudden = 12; cfg.retreat = 4;
  Arg a; a.cfg = std::make_shared<const G::Cfg>(cfg);
  ::Main::setState("play", a);
  G::Sim& s = *match;
  for (size_t i = 0; i < s.moles.size(); i++) s.moles[i]->name = G::MOLE_NAMES[i];
  run(2);
  G::Mole& c = *s.cur;
  if (n == 1) { s.charging = true; s.power = 0.6; freezePlay(c.x, c.y - 80, 1.1); }
  else if (n == 2) freezePlay(1200, 560, 0.54);
  else if (n == 3) {
    G::explode(c.x + 120, c.y - 10, 46, 50);
    run(2);
    s.fx.clear(); s.texts.clear();
    freezePlay(c.x, c.y - 60, 0.9);
  } else {
    auto o = std::make_shared<G::Obj>();
    o->id = 999; o->type = "crate"; o->kind = "health"; o->x = c.x - 150; o->y = c.y - 200; o->chute = true;
    s.objs.push_back(o);
    s.weapon = "grenade"; s.aim = -0.7;
    run(1);
    freezePlay(c.x, c.y - 100, 1.0);
  }
  Str o;
  for (auto& m : s.moles) { char b[96]; std::snprintf(b, sizeof b, "%s%s,%g,%g,%d,%s", o.empty() ? "" : " | ", m->name.c_str(), m->x, m->y, m->hp, m->st.c_str()); o += b; }
  char b[96]; std::snprintf(b, sizeof b, " wind %d phase %s turnT %.2f", s.wind, s.phase.c_str(), s.turnT);
  std::printf("%s%s\n", o.c_str(), b);
}
}  // namespace Test
}  // namespace MM
