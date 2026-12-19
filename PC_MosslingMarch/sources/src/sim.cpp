// MOSSLING MARCH (native): the simulation of one level (js/game.js) – release, walking, falling, the eight skills,
// hazards, the exit and the clock. One tick is 1/16 s, distances are terrain cells.
#include <algorithm>
#include "game.h"

namespace ML {
namespace G {
static const int STEP_UP = 6, MAX_FALL = 64, FLOAT_AFTER = 16, BOMB_TICKS = 80, BRICKS = 12, BODY = 10;
const Strs SKILLS = {"climb", "float", "bomb", "block", "build", "bash", "mine", "dig"};
static bool ground(const Str& st) { return st == "walk" || st == "shrug" || st == "build" || st == "bash" || st == "mine" || st == "dig"; }
bool gone(const Str& st) { return st == "exit" || st == "splat" || st == "drown" || st == "dead" || st == "saved"; }
static void emit(Sim& s, const Str& type, Moss* m = nullptr, int n = 0) { if (s.on) s.on(type, m, n); }

std::shared_ptr<Sim> start(const Level& lv) {
  auto sp = std::make_shared<Sim>();
  Sim& s = *sp;
  s.lv = &lv; s.t = T::create(lv);
  s.rate = s.minRate = lv.rate; s.time = (float)lv.time;
  for (auto& k : SKILLS) { auto it = lv.skills.find(k); s.skills[k] = it == lv.skills.end() ? 0 : it->second; }
  return sp;
}
// ticks between two releases for a release rate of 1..99
int interval(int rate) { return (int)std::floor((99 - rate) / 1.6) + 4; }

static bool solid(const Sim& s, int x, int y) { return T::solid(*s.t, x, y); }
static void setSt(Moss& m, const Str& st) { m.st = st; m.t = 0; }
static void startFall(Moss& m) { setSt(m, "fall"); m.fall = 0; }

static void spawn(Sim& s) {
  auto m = std::make_shared<Moss>();
  m->id = s.nextId++; m->x = s.lv->ex; m->y = s.lv->ey; m->dir = s.lv->edir ? s.lv->edir : s.lv->dir ? s.lv->dir : 1; m->st = "fall";
  s.ms.push_back(m);
  s.released++;
  emit(s, "spawn");
}
static bool blockerAhead(const Sim& s, const Moss& m, int nx) {
  for (auto& bp : s.ms) {
    const Moss& b = *bp;
    if (&b == &m || b.st != "block") continue;
    if (std::abs(b.x - nx) <= 4 && (b.x - m.x) * m.dir > 0 && std::abs(b.y - m.y) <= 8) return true;
  }
  return false;
}
static void walk(Sim& s, Moss& m) {
  int nx = m.x + m.dir;
  if (blockerAhead(s, m, nx)) { m.dir = -m.dir; return; }
  if (solid(s, nx, m.y)) {
    int up = 1;
    while (up <= STEP_UP && solid(s, nx, m.y - up)) up++;
    if (up <= STEP_UP) { m.x = nx; m.y -= up; return; }
    if (m.climb && nx >= 0 && nx < s.t->w) { setSt(m, "climb"); return; }
    m.dir = -m.dir;
    return;
  }
  m.x = nx;
  int d = 0;
  while (d < 4 && !solid(s, m.x, m.y + 1 + d)) d++;
  if (d >= 4) { m.y += 3; startFall(m); m.fall = 3; }
  else m.y += d;
}
static void land(Sim& s, Moss& m) {
  if (m.fall > MAX_FALL) { setSt(m, "splat"); emit(s, "splat", &m); return; }
  setSt(m, "walk");
}
static void fall(Sim& s, Moss& m) {
  for (int i = 0; i < 3; i++) {
    if (solid(s, m.x, m.y + 1)) { land(s, m); return; }
    m.y++; m.fall++;
    if (m.y > s.t->h + 12) { m.st = "dead"; emit(s, "lost", &m); return; }
  }
  if (m.flt && m.fall >= FLOAT_AFTER) { setSt(m, "float"); emit(s, "float", &m); }
}
static void floatStep(Sim& s, Moss& m) {
  int n = m.t % 2 ? 1 : 2;
  for (int i = 0; i < n; i++) {
    if (solid(s, m.x, m.y + 1)) { setSt(m, "walk"); return; }
    m.y++;
    if (m.y > s.t->h + 12) { m.st = "dead"; emit(s, "lost", &m); return; }
  }
  // drift slightly with the wind of the level
  if (s.lv->wind && m.t % 6 == 0 && !solid(s, m.x + s.lv->wind, m.y)) m.x += s.lv->wind;
}
static void climb(Sim& s, Moss& m) {
  if (!solid(s, m.x + m.dir, m.y) && !solid(s, m.x + m.dir, m.y - 1)) {
    // over the top
    m.x += m.dir; m.y -= 1;
    setSt(m, "walk");
    return;
  }
  if (solid(s, m.x, m.y - BODY)) { m.dir = -m.dir; m.x += m.dir; startFall(m); return; }
  if (m.t % 2 == 0) m.y -= 1;
}
static void build(Sim& s, Moss& m) {
  if (m.t % 6 != 1) return;
  // stop at walls in front or a ceiling
  if (solid(s, m.x + m.dir, m.y - 1) || solid(s, m.x + m.dir * 2, m.y - 1) || solid(s, m.x + m.dir * 2, m.y - 6) || solid(s, m.x, m.y - BODY)) {
    m.dir = -m.dir; setSt(m, "walk"); return;
  }
  for (int k = 0; k < 6; k++) T::addBrick(*s.t, m.x + m.dir * k, m.y);
  m.x += m.dir * 2; m.y -= 1;
  m.bricks--;
  emit(s, "brick", &m, m.bricks);
  if (m.bricks <= 0) { setSt(m, "shrug"); emit(s, "shrug", &m); }
}
static void debris(Sim& s, int x, int y, int n) {
  if (s.fx.size() > 220) return;
  for (int i = 0; i < n; i++) s.fx.push_back({(float)x, (float)y, U::rand(-1, 1), U::rand(-1.6f, -0.4f), U::randi(8, 16), "#c8a070", true});
}
// after moving: stand, step down a little, or start to fall
static bool groundOrStep(Sim& s, Moss& m) {
  int d = 0;
  while (d < 4 && !solid(s, m.x, m.y + 1 + d)) d++;
  if (d >= 4) { startFall(m); return false; }
  m.y += d;
  return true;
}
static void bash(Sim& s, Moss& m) {
  if (m.t % 2) return;
  int x0 = m.dir > 0 ? m.x + 1 : m.x - 5, x1 = m.dir > 0 ? m.x + 5 : m.x - 1;
  if (T::blocked(*s.t, x0, m.y - BODY + 1, x1, m.y, m.dir)) { emit(s, "clank", &m); setSt(m, "walk"); return; }
  int n = 0;
  for (int y = m.y - BODY + 1; y <= m.y; y++) for (int x = x0; x <= x1; x++) if (T::erase(*s.t, x, y, m.dir) > 0) n++;
  if (n) debris(s, m.x + m.dir * 4, m.y - 4, 2);
  m.x += m.dir;
  if (!groundOrStep(s, m)) return;
  // stop when nothing is left to bash
  bool any = false;
  for (int k = 1; k <= 8 && !any; k++)
    for (int y = m.y - BODY + 1; y <= m.y; y++) if (solid(s, m.x + m.dir * k, y)) { any = true; break; }
  if (!any && m.t > 6) setSt(m, "walk");
}
static void mine(Sim& s, Moss& m) {
  if (m.t % 3) return;
  int x0 = m.dir > 0 ? m.x + 1 : m.x - 4, x1 = m.dir > 0 ? m.x + 4 : m.x - 1;
  if (T::blocked(*s.t, x0, m.y - BODY + 2, x1, m.y + 1, m.dir) || T::blocked(*s.t, m.x + m.dir, m.y + 1, m.x + m.dir, m.y + 1, m.dir)) { emit(s, "clank", &m); setSt(m, "walk"); return; }
  int n = 0;
  for (int y = m.y - BODY + 2; y <= m.y + 1; y++) for (int x = x0; x <= x1; x++) if (T::erase(*s.t, x, y, m.dir) > 0) n++;
  if (n) debris(s, m.x + m.dir * 3, m.y, 2);
  m.x += m.dir; m.y += 1;
  groundOrStep(s, m);
}
static void dig(Sim& s, Moss& m) {
  if (m.t % 2) return;
  if (T::blocked(*s.t, m.x - 1, m.y + 1, m.x + 1, m.y + 1, 0)) { emit(s, "clank", &m); setSt(m, "walk"); return; }
  int n = 0;
  for (int x = m.x - 4; x <= m.x + 4; x++) if (T::erase(*s.t, x, m.y + 1, 0) > 0) n++;
  if (!n) { startFall(m); return; }
  debris(s, m.x, m.y + 1, 1);
  m.y += 1;
  if (!solid(s, m.x, m.y + 1) && !solid(s, m.x - 2, m.y + 1) && !solid(s, m.x + 2, m.y + 1)) startFall(m);
}
static void explode(Sim& s, Moss& m) {
  int cx = m.x, cy = m.y - 5, r = 13;
  for (int y = cy - r; y <= cy + r; y++)
    for (int x = cx - r; x <= cx + r; x++)
      if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) T::erase(*s.t, x, y, 0);
  static const char* COLS[4] = {"#ffd04a", "#ff8a2a", "#f06a2a", "#fff2b0"};
  for (int i = 0; i < 26; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.6f, 2.6f);
    s.fx.push_back({(float)cx, (float)cy, std::cos(a) * v, std::sin(a) * v - 1, U::randi(14, 30), COLS[std::min(3, (int)(U::random() * 4))], false});
  }
  m.st = "dead";
  emit(s, "boom", &m);
}
static void updateFx(Sim& s) {
  for (auto& p : s.fx) { p.x += p.vx; p.y += p.vy; p.vy += 0.25f; p.life--; }
  s.fx.erase(std::remove_if(s.fx.begin(), s.fx.end(), [](const Fx& p) { return p.life <= 0; }), s.fx.end());
}
// hazards and the exit
static void checkCell(Sim& s, Moss& m) {
  const Level& lv = *s.lv;
  if (m.st != "climb" && std::abs(m.x - lv.xx) <= 3 && m.y <= lv.xy && m.y >= lv.xy - 8) { setSt(m, "exit"); m.bomb = -1; emit(s, "exit", &m); return; }
  for (auto& h : lv.hazards)
    if (m.x >= h.x && m.x < h.x + h.w && m.y >= h.y && m.y < h.y + h.h) { setSt(m, "drown"); m.bomb = -1; m.hz = h.kind; emit(s, "drown", &m); return; }
}
static void step(Sim& s, Moss& m) {
  m.anim++;
  m.t++;
  if (gone(m.st)) {
    // short animations before a mossling leaves the level
    int len = m.st == "exit" ? 12 : m.st == "splat" ? 16 : m.st == "drown" ? 20 : 0;
    if (m.t >= len) {
      if (m.st == "exit") { m.st = "saved"; s.saved++; emit(s, "saved", &m); }
      else m.st = "dead";
    }
    return;
  }
  // the fuse
  if (m.bomb >= 0 && --m.bomb < 0) { explode(s, m); return; }
  const Str& st = m.st;
  if (st == "walk") walk(s, m);
  else if (st == "fall") fall(s, m);
  else if (st == "float") floatStep(s, m);
  else if (st == "climb") climb(s, m);
  else if (st == "block") { if (!solid(s, m.x, m.y + 1)) startFall(m); }
  else if (st == "shrug") { if (m.t >= 12) setSt(m, "walk"); }
  else if (st == "build") build(s, m);
  else if (st == "bash") bash(s, m);
  else if (st == "mine") mine(s, m);
  else if (st == "dig") dig(s, m);
  if (!gone(m.st)) checkCell(s, m);
}

/* ---------- the tick ---------- */
void update(Sim& s) {
  if (s.over) return;
  s.tick++;
  // the hatch opens during the first second and a half
  if (s.hatch < 24) { s.hatch++; if (s.hatch == 6) emit(s, "hatch"); }
  else if (!s.nuke && s.released < s.lv->count) {
    if (--s.relT <= 0) { spawn(s); s.relT = interval(s.rate); }
  }
  // a mossling spawned during the loop is stepped in the same tick, as in the browser (for … of sees new elements)
  for (size_t i = 0; i < s.ms.size(); i++) { auto m = s.ms[i]; step(s, *m); }
  s.ms.erase(std::remove_if(s.ms.begin(), s.ms.end(), [](const std::shared_ptr<Moss>& m) { return m->st == "dead" || m->st == "saved"; }), s.ms.end());
  updateFx(s);
  if (s.hatch >= 24) s.time -= TICK;
  // over when nobody is left – blockers without a fuse would wait forever
  bool done = (s.released >= s.lv->count || s.nuke);
  for (auto& m : s.ms) if (!(m->st == "block" && m->bomb < 0)) { done = false; break; }
  if (done || s.time <= 0) {
    s.over = true;
    s.res.win = s.saved >= s.lv->need; s.res.saved = s.saved; s.res.timeUp = s.time <= 0 && !done;
    emit(s, "over");
  }
  if (!s.over && s.afterTick) s.afterTick(s);
}

/* ---------- player actions ---------- */
bool canAssign(const Moss* m, const Str& skill) {
  if (!m || gone(m->st)) return false;
  if (skill == "climb") return !m->climb;
  if (skill == "float") return !m->flt;
  if (skill == "bomb") return m->bomb < 0;
  if (skill == "block") return ground(m->st);
  if (skill == "build") return ground(m->st) && !(m->st == "build" && m->bricks > 2);
  if (skill == "bash" || skill == "mine" || skill == "dig") return ground(m->st) && m->st != skill;
  return false;
}
bool assign(Sim& s, Moss* m, const Str& skill) {
  if (s.over || s.skills[skill] <= 0 || !canAssign(m, skill)) return false;
  s.skills[skill]--; s.used++;
  if (skill == "climb") m->climb = true;
  else if (skill == "float") m->flt = true;
  else if (skill == "bomb") m->bomb = BOMB_TICKS;
  else if (skill == "build") { setSt(*m, "build"); m->bricks = BRICKS; }
  else setSt(*m, skill);
  emit(s, "assign", m, skill == "bomb" ? 1 : 0);
  return true;
}
void setRate(Sim& s, int r) { s.rate = std::max(s.minRate, std::min(99, r)); }
void nuke(Sim& s) {
  if (s.nuke || s.over) return;
  s.nuke = true;
  for (size_t i = 0; i < s.ms.size(); i++) { Moss& m = *s.ms[i]; if (!gone(m.st) && m.bomb < 0) m.bomb = 20 + (int)i * 2; }
  emit(s, "nuke");
}
// who is under the cursor (cell coordinates); prefers mosslings the skill can be given to
Moss* pick(Sim& s, float cx, float cy, const Str& skill) {
  Moss* best = nullptr;
  float bs = INFINITY;
  for (auto& mp : s.ms) {
    Moss& m = *mp;
    if (gone(m.st)) continue;
    float dx = std::fabs(m.x - cx), dy = cy - (m.y - 5);
    if (dx > 6 || std::fabs(dy) > 9) continue;
    float sc = dx + std::fabs(dy) * 0.5f;
    if (!skill.empty() && !canAssign(&m, skill)) sc += 100;
    if (sc < bs) { bs = sc; best = &m; }
  }
  return best;
}
int alive(const Sim& s) { int n = 0; for (auto& m : s.ms) if (!gone(m->st)) n++; return n; }
}  // namespace G
}  // namespace ML
