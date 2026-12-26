#include "paths.h"
#include "phys.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "theme.h"

namespace IR {
using U::clamp;
using U::sign;
static inline int fl(double v) { return (int)std::floor(v); }

/* ---------- worlds and stages ---------- */
const World WORLDS[6] = {
  // the last entry: what comes in waves from the edge of the screen
  {"frontier", "Alien Frontier", "level1", {"wasp", "swarm", "swarm", "bomber", "gunship"}}, {"crystal", "Crystal Caverns", "level2", {"wasp", "orb"}}, {"hive", "Bio Hive", "level3", {"wasp", "wasp", "orb"}},
  {"factory", "Steel Foundry", "level4", {"jetpack", "swarm"}}, {"core", "Machine Core", "level5", {"lancer", "jetpack", "lancer", "swarm"}}, {"abyss", "Sunken City", "dive", {"piranha"}},
};
const std::vector<Stage> STAGES = {
  {0, 0, "Landing Zone", "Cross the canyon - through the sky or through the caves.", nullptr, nullptr, 0, "v_stage1"},
  {0, 1, "Sunset Ridge", "Climb the mountain. Something huge is waiting on its summit.", "fist", "ridge", 0.3, "v_stage2"},
  {1, 2, "The Big Fall", "Follow the chasm down to where the rocks begin to glow.", nullptr, nullptr, 0.8, "v_stage3"},
  {1, 3, "Drowned Temple", "Red switches open the gates. The widow sleeps below.", "widow", "temple", 1.1, "v_stage4"},
  {5, 10, "Sunken City", "The suit can dive. Two switches open the way through the drowned streets.", nullptr, nullptr, 1.3, "v_sunken"},
  {2, 4, "Hive Gate", "The walls are alive - and they are hungry.", nullptr, nullptr, 1.8, "v_stage5"},
  {2, 5, "Brood Chamber", "The corridors wind inwards, towards the heart of the swarm.", "hivemind", "brood", 2.2, "v_stage6"},
  {3, 6, "Steel Foundry", "Belts, presses and molten steel. Keep moving.", nullptr, nullptr, 2.7, "v_stage7"},
  {3, 7, "Assembly Tower", "Under the roof the factory builds its biggest war machine.", "titan", "tower", 3, "v_stage8"},
  {4, 8, "Reactor Run", "Jetpack on! Fly through the supply tunnel. Something huge guards its end.", "dreadnought", "fly", 3.2, "v_stage9"},
  {4, 8, "Core Access", "All the way up: fans, lifts and gates.", nullptr, nullptr, 3.6, "v_stage10"},
  {4, 9, "The Overmind", "End it.", "overmind", "brain", 4, "v_stage11"},
};

/* ---------- maps ---------- */
struct MapDef {
  int w, h, world, roof, jet, swim; double way;
  std::string t, b;
  std::vector<std::pair<std::string, std::vector<std::string>>> lines;
};
static std::vector<MapDef> MAPS;
bool Levels::load(const std::string& file) {
  std::ifstream f(osPath(file));
  if (!f) return false;
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream s(line);
    std::string k;
    s >> k;
    if (k == "map") { MapDef m; s >> m.w >> m.h >> m.world >> m.roof >> m.jet >> m.swim >> m.way; MAPS.push_back(m); }
    else if (MAPS.empty()) continue;
    else if (k == "t") s >> MAPS.back().t;
    else if (k == "b") s >> MAPS.back().b;
    else { std::vector<std::string> v; std::string q; while (s >> q) v.push_back(q); MAPS.back().lines.push_back({k, v}); }
  }
  return MAPS.size() == STAGES.size();
}
// runs of equal tiles: a letter (A = 0) and how often it comes
static std::vector<uint8_t> unpack(const std::string& s, int n) {
  std::vector<uint8_t> a((size_t)n, 0);
  size_t i = 0;
  for (size_t p = 0; p < s.size();) {
    const uint8_t id = (uint8_t)(s[p++] - 'A');
    int c = 0; bool num = false;
    while (p < s.size() && s[p] >= '0' && s[p] <= '9') { c = c * 10 + (s[p++] - '0'); num = true; }
    if (!num) c = 1;
    while (c-- > 0 && i < a.size()) a[i++] = id;
  }
  return a;
}
// distance of every rock tile to the nearest open tile (chamfer transform): deep rock is drawn darker
static void computeDepth(Level& lv) {
  const int w = lv.w, h = lv.h;
  auto rocky = [](int id) { return id == 1 || id == 2 || id == 7 || id == 15 || id == 12; };
  std::vector<float>& d = lv.depth;
  d.assign((size_t)w * h, 0.f);
  for (int i = 0; i < w * h; i++) d[i] = rocky(lv.tiles[i]) ? 99.f : 0.f;
  const double A = 1, D = 1.4;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    const int i = y * w + x; if (!d[i]) continue;
    double v = d[i];
    if (x > 0) v = std::min(v, d[i - 1] + A);
    if (y > 0) { v = std::min(v, d[i - w] + A); if (x > 0) v = std::min(v, d[i - w - 1] + D); if (x < w - 1) v = std::min(v, d[i - w + 1] + D); }
    d[i] = (float)v;
  }
  for (int y = h - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) {
    const int i = y * w + x; if (!d[i]) continue;
    double v = d[i];
    if (x < w - 1) v = std::min(v, d[i + 1] + A);
    if (y < h - 1) { v = std::min(v, d[i + w] + A); if (x < w - 1) v = std::min(v, d[i + w + 1] + D); if (x > 0) v = std::min(v, d[i + w - 1] + D); }
    d[i] = (float)v;
  }
}
std::shared_ptr<Level> Levels::build(int index) {
  const MapDef& M = MAPS[(size_t)index];
  auto lp = std::make_shared<Level>();
  Level& lv = *lp;
  lv.index = index; lv.stage = &STAGES[(size_t)index]; lv.w = M.w; lv.h = M.h; lv.theme = lv.stage->world;
  lv.roof = M.roof; lv.jet = M.jet; lv.swim = M.swim;
  lv.tiles = unpack(M.t, M.w * M.h); lv.back = unpack(M.b, M.w * M.h);
  auto px = [](double x) { return x * T + T / 2; };
  for (auto& [k, v] : M.lines) {
    auto n = [&v = v](size_t i) { return i < v.size() ? std::strtod(v[i].c_str(), nullptr) : 0.0; };
    if (k == "start") lv.start = {px(n(0)), n(1) * T};
    else if (k == "exit") { lv.hasExit = true; lv.exit = {px(n(0)), n(1) * T}; }
    else if (k == "arena") { lv.hasArena = true; lv.arena = {n(0) * T, (n(0) + n(2)) * T, n(1) * T, lv.stage->boss ? lv.stage->boss : ""}; }
    else if (k == "spawns") lv.spawns.push_back({v[0], px(n(1)), n(2) * T});
    else if (k == "items") lv.items.push_back({v[0], px(n(1)), px(n(2))});
    else if (k == "prizes") lv.prizes[(int)n(1) * M.w + (int)n(0)] = {v.size() > 2 ? v[2] : "diamonds", 3};
    else if (k == "cps") lv.checkpoints.push_back({px(n(0)), n(1) * T});
    else if (k == "mover") { Mover m; m.ax = v[0] == "x"; m.x0 = n(1); m.x1 = n(2); m.y0 = n(3); m.y1 = n(4); m.w = n(5); m.speed = n(6); lv.movers.push_back(m); }
    else if (k == "crushers") lv.crushers.push_back({n(0) * T, n(1) * T, n(2) * T, n(3) * T, n(4)});
    else if (k == "fans") lv.fans.push_back({n(0) * T, n(1) * T, (n(0) + n(2)) * T, n(3) * T});
    else if (k == "fields") lv.fields.push_back({px(n(0)), n(1) * T, n(2) * T, n(3)});
    else if (k == "currents") lv.currents.push_back({n(0) * T, n(1) * T, (n(0) + n(2)) * T, (n(1) + n(3)) * T, n(4), n(5)});
    else if (k == "switches") lv.switches.push_back({(int)n(0), px(n(1)), px(n(2)), false});
    else if (k == "gate") lv.gates[(int)n(0)].push_back({(int)n(1), (int)n(2), (int)n(3), (int)n(4)});
    else if (k == "deco") lv.deco.push_back({(int)n(0), n(1), n(2)});
    else if (k == "falls") lv.falls.push_back({n(0) * T, n(1) * T, n(2) * T, n(3) * T});
  }
  lv.goal = lv.hasExit ? lv.exit : Pt{(lv.arena.x0 + lv.arena.x1) / 2, lv.arena.floor};
  lv.time = U::round((220 + M.way * 0.85) / 10) * 10;
  lv.seen.assign((size_t)((M.w + 3) / 4) * ((M.h + 3) / 4), 0);
  computeDepth(lv);
  return lp;
}
void Levels::setTile(Level& lv, int x, int y, uint8_t id) {
  if (x < 0 || x >= lv.w || y < 0 || y >= lv.h) return;
  lv.tiles[(size_t)y * lv.w + x] = id;
  Theme::dirty(x, y);
}

/* ---------- tiles and bodies ---------- */
namespace P {
int tile(const Level& lv, int tx, int ty) {
  if (tx < 0 || tx >= lv.w) return TL::METAL;
  if (ty < 0) return lv.roof ? TL::ROCK : 0;
  if (ty >= lv.h) return TL::ROCK;
  return lv.tiles[(size_t)ty * lv.w + tx];
}
bool boxSolid(const Level& lv, double x0, double y0, double x1, double y1, int* ox, int* oy) {
  const int tx0 = fl(x0 / T), tx1 = fl((x1 - 0.01) / T), ty0 = fl(y0 / T), ty1 = fl((y1 - 0.01) / T);
  for (int ty = ty0; ty <= ty1; ty++) for (int tx = tx0; tx <= tx1; tx++) if (solid(tile(lv, tx, ty))) { if (ox) *ox = tx; if (oy) *oy = ty; return true; }
  return false;
}
MoveRes moveBody(const Level& lv, Body& b, double dt, const Opt& o) {
  MoveRes res;
  const double hw = b.w / 2;
  int hx = 0, hy = 0;
  // horizontal
  double nx = b.x + b.vx * dt;
  if (boxSolid(lv, nx - hw, b.y - b.h, nx + hw, b.y, &hx, &hy)) {
    if (b.vx > 0) nx = hx * T - hw - 0.01; else if (b.vx < 0) nx = (hx + 1) * T + hw + 0.01;
    res.wall = sign(b.vx); if (!res.wall) res.wall = 1;
    b.vx = 0;
    if (boxSolid(lv, nx - hw, b.y - b.h, nx + hw, b.y)) nx = b.x;  // safety
  }
  const Arena* a = o.arena;
  if (a && a->locked) {
    if (nx - hw < a->x0) { nx = a->x0 + hw; res.wall = -1; b.vx = 0; }
    if (nx + hw > a->x1) { nx = a->x1 - hw; res.wall = 1; b.vx = 0; }
  }
  b.x = nx;
  // vertical
  const double oldBottom = b.y;
  double ny = b.y + b.vy * dt;
  if (b.vy >= 0) {
    // only the area from the feet downwards counts as floor (a wall beside the body is no floor)
    const bool hit = boxSolid(lv, b.x - hw, oldBottom, b.x + hw, std::max(ny, oldBottom + 0.02), &hx, &hy);
    double floor = hit ? std::max(hy * T, oldBottom) : INFINITY;
    b.mover = nullptr;
    if (o.oneway && !(b.dropT > 0)) {
      const int ty0 = fl(oldBottom / T), ty1 = fl((ny - 0.01) / T);
      for (int ty = std::max(ty0, 0); ty <= ty1; ty++) {
        if (ty * T < oldBottom - 0.5) continue;
        for (int tx = fl((b.x - hw) / T); tx <= fl((b.x + hw - 0.01) / T); tx++) if (oneway(tile(lv, tx, ty))) floor = std::min(floor, ty * T);
      }
      if (o.movers) for (Mover& m : *o.movers) {
        if (b.x + hw > m.x && b.x - hw < m.x + m.w && oldBottom <= m.yy + 6 && ny >= m.yy) { if (m.yy < floor) { floor = m.yy; b.mover = &m; } }
      }
    }
    if (ny >= floor) { ny = floor; b.vy = 0; res.ground = true; }
  } else {
    // only the area from the head upwards counts as ceiling
    if (boxSolid(lv, b.x - hw, ny - b.h, b.x + hw, std::max(ny - b.h + 0.02, b.y - b.h), &hx, &hy)) { ny = std::min(b.y, (hy + 1) * T + b.h + 0.01); b.vy = 0; res.ceil = true; }
  }
  b.y = ny;
  return res;
}
// which conveyor is below the feet: -1, 0 or 1
static double conveyor(const Level& lv, double x, double y) {
  const int id = tile(lv, fl(x / T), fl((y + 2) / T));
  return id == TL::CONVL ? -1 : id == TL::CONVR ? 1 : 0;
}
const Area* fanAt(const Level& lv, double x, double y) {
  for (auto& f : lv.fans) if (x > f.x0 && x < f.x1 && y > f.y0 && y - 40 < f.y1) return &f;
  return nullptr;
}
static bool standsOnPlatform(const Level& lv, const Player& p) {
  const int ty = fl((p.y + 2) / T);
  bool any = false;
  for (int tx = fl((p.x - K::PW / 2) / T); tx <= fl((p.x + K::PW / 2 - 0.01) / T); tx++) {
    const int id = tile(lv, tx, ty);
    if (solid(id)) return false;
    if (oneway(id)) any = true;
  }
  return any || p.mover;
}
// one step of the player; lock = no walking, ball = gyroscope
Step stepPlayer(const Level& lv, Player& p, const Want& it, double dt, bool ball, const Arena* arena, std::vector<Mover>* movers, bool noJump) {
  const double w = ball ? K::GYRO_W : K::PW;
  double dir = it.lock ? 0 : (it.right ? 1 : 0) - (it.left ? 1 : 0);
  if (p.crouch) dir = 0;
  const double speed = ball ? K::GYRO_SPEED : K::RUN, acc = p.onGround ? K::ACC : K::AIR_ACC;
  if (dir) {
    p.vx += dir * acc * dt;
    if (std::fabs(p.vx) > speed) p.vx = sign(p.vx) * std::max(speed, std::fabs(p.vx) - acc * dt);
  } else {
    const double f = (p.onGround ? K::ACC * 1.2 : K::AIR_ACC * 0.35) * dt;
    p.vx = std::fabs(p.vx) <= f ? 0 : p.vx - sign(p.vx) * f;
  }
  // jumping (with coyote time and jump buffer)
  Step out;
  p.coyote = p.onGround ? 0.1 : p.coyote - dt;
  p.jumpBuf = it.jumpHit ? 0.13 : p.jumpBuf - dt;
  p.dropT -= dt;
  if (p.jumpBuf > 0 && p.coyote > 0 && !noJump) {
    if (it.down && p.onGround && standsOnPlatform(lv, p)) { p.dropT = 0.22; p.y += 2; out.dropped = true; }
    else { p.vy = ball ? -K::GYRO_JUMP : -K::JUMP_V; p.onGround = false; p.coyote = 0; out.jumped = true; }
    p.jumpBuf = 0;
  }
  if (!it.jump && p.vy < -300 && !ball && !p.fan) p.vy += K::GRAV * 1.6 * dt;  // short hop
  p.vy = std::min(K::MAX_FALL, p.vy + K::GRAV * dt);
  // floor fans carry the player up; holding down sinks slowly against the wind
  const Area* fan = fanAt(lv, p.x, p.y);
  p.fan = fan != nullptr;
  if (fan) {
    const double want = it.down ? 260 : p.y - 60 < fan->y0 ? -60 : -K::FAN_V;
    if (p.vy > want) p.vy = std::max(want, p.vy - 5200 * dt);
  }
  // moving platforms carry the player along
  if (p.mover && p.onGround) { p.x += p.mover->dx; p.y += p.mover->dy; }
  const double conv = p.onGround && !p.mover ? conveyor(lv, p.x, p.y) * K::CONV : 0;
  Body b;
  b.x = p.x; b.y = p.y; b.w = w; b.h = ball ? K::GYRO_H : p.crouch ? K::PH_CROUCH : K::PH; b.vx = p.vx + conv; b.vy = p.vy; b.dropT = p.dropT;
  const bool was = p.onGround;
  const double fallV = p.vy;
  const MoveRes r = moveBody(lv, b, dt, {arena, movers, true});
  p.x = b.x; p.y = b.y; p.vx = r.wall ? 0 : b.vx - conv; p.vy = b.vy; p.mover = b.mover;
  p.onGround = r.ground;
  if (r.ground && !was) out.landV = fallV;
  out.wall = r.wall; out.ground = r.ground; out.ceil = r.ceil;
  return out;
}
// moving platforms: along x between x0 and x1, or along y between y0 and y1
void stepMover(Mover& m, double dt) {
  m.t += dt;
  const double ox = m.x, oy = m.yy, span = std::max(40.0, m.ax ? m.x1 - m.x0 : m.y1 - m.y0), f = 0.5 - 0.5 * std::cos(((m.t * m.speed) / span) * U::PI);
  if (m.ax) { m.x = m.x0 + (m.x1 - m.x0) * f; m.yy = m.y0; } else { m.yy = m.y0 + (m.y1 - m.y0) * f; m.x = m.x0; }
  m.dx = m.x - ox; m.dy = m.yy - oy;
}
bool touch(const Level& lv, double x0, double y0, double x1, double y1, int id, int id2) {
  for (int ty = fl((y0 + 4) / T); ty <= fl((y1 - 2) / T); ty++) for (int tx = fl((x0 + 3) / T); tx <= fl((x1 - 3) / T); tx++) { const int t = tile(lv, tx, ty); if (t == id || t == id2) return true; }
  return false;
}
}  // namespace P
}  // namespace IR
