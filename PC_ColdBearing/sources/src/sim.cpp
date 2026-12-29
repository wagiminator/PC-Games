// COLD BEARING: the sea, the boats and the way sound travels
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <queue>

namespace Sea {
const float SPEED[4] = {0, 0.014f, 0.028f, 0.050f};
static const float TURN[4] = {2.f, 4.5f, 6.f, 7.f};      // degrees per second at that speed
static const float NOISE[4] = {0.02f, 0.12f, 0.5f, 2.f};
float gearNoise(int g, int band) { return NOISE[g] * (band == BELOW && g == FULL ? 0.65f : 1); }   // deep down the screw makes no bubbles

/* ---------- the chart ---------- */
static float noise2(const U::Rng&, float x, float y, int seed) {
  int xi = (int)std::floor(x), yi = (int)std::floor(y);
  float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  auto h = [&](int a, int b) { return (float)U::hash(a * 5333 + b * 97, seed); };
  return U::lerp(U::lerp(h(xi, yi), h(xi + 1, yi), fx), U::lerp(h(xi, yi + 1), h(xi + 1, yi + 1), fx), fy);
}
void Chart::make(uint32_t s, int islands) {
  seed = s; d.assign(GX * GY, 0); wrecks.clear();
  std::mt19937 g(s * 7919u + 13);
  auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(g); };
  U::Rng dummy(1);
  int ns = (int)(s % 100000);
  auto fbm = [&](float x, float y, int o) { float v = 0, a = 0.5f, n = 0; for (int i = 0; i < o; i++) { v += a * noise2(dummy, x, y, ns + i * 17); n += a; a *= 0.5f; x *= 2.1f; y *= 2.1f; } return v / n; };
  struct Isle { V p; float r, h; };
  std::vector<Isle> is;
  for (int tries = 0; (int)is.size() < islands && tries < 300; tries++) {
    Isle i{{rnd(2.6f, MW - 2.6f), rnd(0.9f, MH - 0.9f)}, rnd(0.5f, 1.15f), rnd(120, 190)};
    bool ok = true; for (auto& o : is) ok &= len(o.p - i.p) > o.r + i.r + 0.9f;
    if (ok) is.push_back(i);
  }
  int banks = islands ? 2 : 0;                                   // shallow water without land
  for (int k = 0; k < banks; k++) is.push_back({{rnd(2, MW - 2), rnd(1, MH - 1)}, rnd(0.9f, 1.4f), rnd(75, 95)});
  for (int y = 0; y < GY; y++)
    for (int x = 0; x < GX; x++) {
      V p{(x + 0.5f) * MW / GX, (y + 0.5f) * MH / GY};
      float v = 85 + 110 * fbm(p.x * 0.45f, p.y * 0.45f, 4);
      float wx = (fbm(p.x * 1.1f + 40, p.y * 1.1f, 3) - 0.5f) * 1.1f, wy = (fbm(p.x * 1.1f, p.y * 1.1f + 70, 3) - 0.5f) * 1.1f;
      for (auto& i : is) {
        float q = len(V{p.x + wx, p.y + wy} - i.p) / i.r;
        v -= i.h * std::exp(-q * q * 1.6f) * (0.85f + 0.3f * fbm(p.x * 2.2f, p.y * 2.2f, 3));
      }
      d[y * GX + x] = v;
    }
  open_.assign(PX * PY, 1);
  for (int y = 0; y < PY; y++) for (int x = 0; x < PX; x++) {
    V c{(x + 0.5f) * MW / PX, (y + 0.5f) * MH / PY};
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (depth({c.x + i * 0.06f, c.y + j * 0.06f}) < 16) open_[y * PX + x] = 0;
  }
  for (int tries = 0; wrecks.size() < 3 && tries < 400 && islands; tries++) {
    V p{rnd(1.5f, MW - 1.5f), rnd(0.8f, MH - 0.8f)};
    bool ok = depth(p) > 45; for (auto& w : wrecks) ok &= len(w - p) > 2;
    if (ok) wrecks.push_back(p);
  }
}
float Chart::depth(V p) const {
  float x = U::clamp(p.x / MW * GX - 0.5f, 0, GX - 1.001f), y = U::clamp(p.y / MH * GY - 0.5f, 0, GY - 1.001f);
  int xi = (int)x, yi = (int)y; x -= xi; y -= yi;
  const float* q = &d[yi * GX + xi];
  return U::lerp(U::lerp(q[0], q[1], x), U::lerp(q[GX], q[GX + 1], x), y);
}
bool Chart::clear(V a, V b, float need) const {
  float l = len(b - a); int n = std::max(1, (int)(l / 0.06f));
  for (int i = 0; i <= n; i++) if (depth(a + (b - a) * ((float)i / n)) < need) return false;
  return true;
}
bool Chart::free(V p) const { return inside(p, 0.15f) && depth(p) > 16; }
std::vector<V> Chart::way(V a, V b) const {
  b = {U::clamp(b.x, 0.2f, MW - 0.2f), U::clamp(b.y, 0.2f, MH - 0.2f)};
  if (clear(a, b, 15)) return {b};
  auto cell = [](V p) { return std::min(PY - 1, std::max(0, (int)(p.y / MH * PY))) * PX + std::min(PX - 1, std::max(0, (int)(p.x / MW * PX))); };
  auto mid = [](int c) { return V{(c % PX + 0.5f) * MW / PX, (c / PX + 0.5f) * MH / PY}; };
  auto nearest = [&](V p) { int c = cell(p); if (open_[c]) return c; int best = -1; float bd = 1e9; for (int i = 0; i < PX * PY; i++) if (open_[i]) { float q = len(mid(i) - p); if (q < bd) { bd = q; best = i; } } return best; };
  int s = nearest(a), e = nearest(b);
  if (s < 0 || e < 0) return {};
  if (e != cell(b)) b = mid(e);
  std::vector<float> g(PX * PY, 1e9f); std::vector<int> from(PX * PY, -1);
  using Q = std::pair<float, int>;
  std::priority_queue<Q, std::vector<Q>, std::greater<Q>> open;
  g[s] = 0; open.push({0, s});
  while (!open.empty()) {
    int c = open.top().second; open.pop();
    if (c == e) break;
    int x = c % PX, y = c / PX;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
      int nx = x + i, ny = y + j, n = ny * PX + nx;
      if ((!i && !j) || nx < 0 || ny < 0 || nx >= PX || ny >= PY || !open_[n]) continue;
      if (i && j && (!open_[y * PX + nx] || !open_[ny * PX + x])) continue;
      float q = g[c] + (i && j ? 1.414f : 1);
      if (q < g[n]) { g[n] = q; from[n] = c; open.push({q + std::hypot((float)(nx - e % PX), (float)(ny - e / PX)), n}); }
    }
  }
  if (from[e] < 0 && e != s) return {};
  std::vector<V> raw{b};
  for (int c = from[e]; c >= 0 && c != s; c = from[c]) raw.push_back(mid(c));
  std::reverse(raw.begin(), raw.end());
  std::vector<V> out; V at = a;                    // straight lines where there is room
  for (size_t i = 0; i < raw.size();) {
    size_t last = i; for (size_t j = i; j < raw.size(); j++) if (clear(at, raw[j], 14)) last = j;
    out.push_back(raw[last]); at = raw[last]; i = last + 1;
  }
  return out;
}

/* ---------- sound ---------- */
float World::level(V src, int sb, float n, V at, int band) const {
  float r = std::max(0.15f, len(src - at)), s = n / (r * r);
  if (sb != band) s *= 0.15f;
  if (!chart.clear(src, at, 5)) s *= 0.03f;
  return s;
}
static float selfNoise(float speed) { float q = speed / SPEED[HALF]; return 0.045f * q * q * (q > 1 ? q : 1); }
float World::floorOf(int side) const { const Boat& b = boat[side]; return (b.band == ABOVE ? 0.013f : 0.010f) + selfNoise(b.speed); }
float World::audible(int side) const { const Boat& b = boat[side]; float f = (b.band == ABOVE ? 0.013f : 0.010f) + selfNoise(SPEED[SLOW]); return std::sqrt(b.noise / f); }

void World::listen(int side) {
  const Boat& b = boat[side];
  struct Src { int id, kind; V p; int band; float n; bool own; };
  std::vector<Src> src;
  const Boat& o = boat[1 - side];
  if (o.hull > 0) src.push_back({1 - side, SCREW, o.pos, o.band, o.noise, false});
  for (auto& f : fish) src.push_back({f.id, FISH, f.pos, f.band, 3.f, f.owner == side});
  for (auto& f : baits) src.push_back({f.id, DECOY, f.pos, f.band, 0.75f, f.owner == side});
  if (ship.on) src.push_back({50, MERCHANT, ship.pos, ABOVE, 3.f, false});
  if (cow.song > 0) src.push_back({51, WHALE, cow.pos, cow.band, 0.5f, false});
  float fl = floorOf(side);
  std::vector<float> s, br;
  for (auto& q : src) { s.push_back(level(q.p, q.band, q.n, b.pos, b.band)); br.push_back(bearing(b.pos, q.p)); }
  heard[side].clear();
  float* sp = spectrum[side];
  for (int i = 0; i < BINS; i++) sp[i] = 0;
  for (size_t i = 0; i < src.size(); i++) {
    float f = fl;                                                  // a loud neighbour drowns what is beside it
    for (size_t j = 0; j < src.size(); j++) if (j != i) { float d = turn(br[i], br[j]) / 9; f += s[j] * 0.12f * std::exp(-d * d); }
    float snr = s[i] / f, err = 0.7f + 2.5f / std::max(0.6f, snr), m = norm(br[i] + gauss(std::min(4.f, err)));
    if (snr > 0.8f) heard[side].push_back({src[i].id, src[i].kind, m, snr, br[i], src[i].own});
    float amp = s[i] / fl, width = 2.4f + std::min(4.f, amp * 0.12f);
    for (int k = 0; k < BINS; k++) { float d = turn(m, k * 2.f) / width; if (std::fabs(d) < 4) sp[k] += amp * std::exp(-d * d); }
  }
  for (int k = 0; k < BINS; k++) sp[k] = sp[k] + 0.42f * std::fabs(gauss(1));
}

/* ---------- orders ---------- */
void World::begin(uint32_t seed, int islands) {
  *this = World();
  rng.seed(seed);
  chart.make(seed, islands);
  for (int s = 0; s < 2; s++) {
    Boat& b = boat[s];
    for (int tries = 0; tries < 500; tries++) {
      b.pos = {s ? rnd(MW - 3.2f, MW - 1.2f) : rnd(1.2f, 3.2f), rnd(1, MH - 1)};
      if (chart.depth(b.pos) > 40 && chart.free(b.pos)) break;
    }
    b.course = b.want = s ? 270 : 90; b.speed = SPEED[SLOW]; b.noise = gearNoise(SLOW, ABOVE);
  }
  for (int tries = 0; tries < 500; tries++) { cow.pos = {rnd(3, MW - 3), rnd(1, MH - 1)}; if (chart.depth(cow.pos) > 60) break; }
  cow.course = rnd(0, 360); cow.next = rnd(15, 50);
  shipT = rnd(35, 70);
}
bool World::ping(int s) {
  Boat& b = boat[s];
  if (b.pingCool > 0 || b.hull <= 0) return false;
  b.pingCool = PING_COOL;
  rings.push_back({nextId++, s, b.pos, 0, b.band, 15});
  notes.push_back({t, s, PING_OUT, b.pos, b.pos});
  tell(s, {PING_OUT, b.pos});
  later.push_back({t + 2 * PING_SAME / SOUND + 0.3f, s, {ECHO_END, b.pos}});
  return true;
}
bool World::fire(int s, V at, int band) {
  Boat& b = boat[s];
  if (!b.ready() || b.hull <= 0) return false;
  b.tube[b.tube[0] <= 0 ? 0 : 1] = RELOAD; b.fish--;
  Fish f{nextId++, s, b.pos, bearing(b.pos, at), band};
  f.aim = at; f.aimRun = len(at - b.pos);
  fish.push_back(f);
  notes.push_back({t, s, FIRED, b.pos, at});
  tell(s, {FIRED, b.pos, f.course, 0, f.id, band});
  if (level(b.pos, b.band, 4, boat[1 - s].pos, boat[1 - s].band) > floorOf(1 - s)) tell(1 - s, {LAUNCH, {}, norm(bearing(boat[1 - s].pos, b.pos) + gauss(3)), 0, f.id});
  return true;
}
bool World::bait(int s) {
  Boat& b = boat[s];
  if (b.decoys <= 0 || b.hull <= 0) return false;
  b.decoys--;
  baits.push_back({nextId++, s, b.pos, norm(b.course + (rnd(0, 1) < 0.5f ? -50 : 50)), b.band});
  notes.push_back({t, s, BAIT_OUT, b.pos, b.pos});
  tell(s, {BAIT_OUT, b.pos});
  return true;
}
void World::dive(int s, int band) {
  Boat& b = boat[s];
  if (b.wantBand == band) return;
  if (band == BELOW && !chart.deep(b.pos)) { tell(s, {SHOAL, b.pos, 0, 0}); return; }
  b.diveT = b.diveT > 0 ? DIVE - b.diveT : DIVE; b.wantBand = band;
}
void World::goTo(int s, V p) { boat[s].route = chart.way(boat[s].pos, p); }
void World::steer(int s, float c) { boat[s].route.clear(); boat[s].want = norm(c); }

/* ---------- movement ---------- */
void World::moveBoat(int s, float dt) {
  Boat& b = boat[s];
  if (b.hull <= 0) { b.noise = 0; return; }
  if (!b.route.empty()) {
    if (len(b.route[0] - b.pos) < (b.route.size() > 1 ? 0.16f : 0.09f)) b.route.erase(b.route.begin());
    if (!b.route.empty()) b.want = bearing(b.pos, b.route[0]);
  }
  float target = b.topSpeed(b.gear);
  b.speed += U::clamp(target - b.speed, -0.0045f * dt, 0.0036f * dt);
  float q = b.speed / SPEED[FULL], rate = b.speed < 0.002f ? 0 : 3.5f + 5 * std::sqrt(q);
  b.course = norm(b.course + U::clamp(turn(b.course, b.want), -rate * dt, rate * dt));
  V next = b.pos + heading(b.course) * (b.speed * dt), look = b.pos + heading(b.course) * 0.2f;
  if (b.gear != STOP && b.speed > 0.001f && (!chart.inside(look, 0.05f) || chart.depth(look) < 12)) {
    bool towards = std::fabs(turn(b.course, b.want)) < 40;       // still turning away: let him
    if (towards) { b.gear = STOP; b.route.clear(); tell(s, {chart.inside(look, 0.05f) ? GROUND : EDGE, b.pos}); }
  }
  if (chart.inside(next, 0.05f) && chart.depth(next) > 8) b.pos = next; else b.speed = 0;
  if (b.speed < 0.002f && b.gear != STOP && std::fabs(turn(b.course, b.want)) > 1) b.course = norm(b.course + U::clamp(turn(b.course, b.want), -3 * dt, 3 * dt));
  // depth
  if (b.diveT > 0) {
    float before = b.diveT; b.diveT = std::max(0.f, b.diveT - dt);
    if (before > DIVE / 2 && b.diveT <= DIVE / 2) b.band = b.wantBand;
    if (b.diveT <= 0) { b.band = b.wantBand; tell(s, {DIVED, b.pos, 0, (float)b.band}); }
  }
  if (b.wantBand == BELOW && chart.depth(b.pos) < LAYER + 2) { b.diveT = b.band == BELOW ? DIVE : 0; b.wantBand = ABOVE; tell(s, {SHOAL, b.pos, 0, 1}); }
  // noise: between the steps of the telegraph, louder while blowing tanks or damaged
  float g = b.speed / (b.hull < 2 ? 0.8f : 1); int lo = STOP; while (lo < HALF && g > SPEED[lo + 1]) lo++;
  float f = U::clamp((g - SPEED[lo]) / (SPEED[lo + 1] - SPEED[lo]), 0, 1);
  b.noise = U::lerp(gearNoise(lo, b.band), gearNoise(lo + 1, b.band), f);
  if (b.diveT > 0) b.noise += 0.07f;
  if (b.hull < 2) b.noise = b.noise * 1.5f + 0.03f;
  for (float& x : b.tube) if (x > 0) { x -= dt; if (x <= 0) { x = 0; if (b.loaded() > 0) tell(s, {LOADED, b.pos}); } }
  b.pingCool = std::max(0.f, b.pingCool - dt); b.safe = std::max(0.f, b.safe - dt);
}
void World::boom(V p, int victim, int band) {
  notes.push_back({t, victim, victim >= 0 ? HIT : BOOM, p, p});
  for (int s = 0; s < 2; s++) tell(s, {BOOM, p, bearing(boat[s].pos, p), level(p, band, 30, boat[s].pos, boat[s].band), victim});
  if (victim < 0) return;
  Boat& b = boat[victim];
  if (--b.hull <= 0) { over = true; winner = 1 - victim; overT = t; tell(victim, {SUNK, p, 0, 1}); tell(1 - victim, {SUNK, p}); }
  else { b.safe = 4; tell(victim, {HIT, p, 0, 1}); tell(1 - victim, {HIT, p}); }
}
void World::moveFish(float dt) {
  for (auto& f : fish) {
    f.t += dt;
    Boat& o = boat[1 - f.owner];
    float bn = 0, bd = 99; V tp; bool locked = false; int hitBoat = 0; size_t hitBait = 0;
    auto consider = [&](V p, int band, float n, int isBoat, size_t bi) {
      if (band != f.band) return;
      float r = len(p - f.pos), reach = std::min(1.0f, 0.36f + 0.48f * std::sqrt(n));
      if (r > reach || (r > 0.08f && std::fabs(turn(f.course, bearing(f.pos, p))) > 75) || !chart.clear(f.pos, p, 5)) return;
      float q = (n + 0.05f) / (r * r + 0.001f);
      if (q > bn) { bn = q; bd = r; tp = p; locked = true; hitBoat = isBoat; hitBait = bi; }
    };
    if (f.run > 0.4f) {
      if (o.hull > 0 && o.safe <= 0) consider(o.pos, o.band, o.noise, 1, 0);
      for (size_t i = 0; i < baits.size(); i++) if (baits[i].owner != f.owner) consider(baits[i].pos, baits[i].band, baits[i].life > 0 ? 0.75f : 0, 0, i);
    }
    if (locked && !f.lock) tell(f.owner, {FISH_LOCK, f.pos, 0, 0, f.id});
    f.lock = locked;
    if (locked) f.course = norm(f.course + U::clamp(turn(f.course, bearing(f.pos, tp)), -48 * dt, 48 * dt));
    f.pos = f.pos + heading(f.course) * (FISH_SPEED * dt); f.run += FISH_SPEED * dt;
    if (locked && len(tp - f.pos) < 0.055f) {
      f.dead = true;
      if (hitBoat) boom(f.pos, 1 - f.owner, f.band); else { baits.erase(baits.begin() + hitBait); boom(f.pos, -1, f.band); }
    } else if (f.run > FISH_RUN || !chart.inside(f.pos, -0.1f) || chart.depth(f.pos) < 4) { f.dead = true; tell(f.owner, {FISH_OUT, f.pos, 0, 0, f.id}); }
    (void)bd;
  }
  fish.erase(std::remove_if(fish.begin(), fish.end(), [](const Fish& f) { return f.dead; }), fish.end());
}
void World::moveRings(float dt) {
  for (auto& r : rings) {
    r.r += SOUND * dt;
    int s = r.owner;
    auto target = [&](int bit, V p, int band, bool boatT, float size) {
      if (r.seen & (1u << bit)) return;
      float d = len(p - r.pos);
      if (d > r.r) return;
      r.seen |= 1u << bit;
      bool los = chart.clear(r.pos, p, 5), same = band == r.band;
      if (boatT && (los ? d < (same ? 14 : 8) : d < 1.5f)) {
        V me = boat[1 - s].pos;
        float g = norm(bearing(me, r.pos) + gauss(1.2f)), dist = d * (1 + gauss(0.11f));
        tell(1 - s, {PINGED, me + heading(g) * dist, g, dist, r.id});
      }
      if (los && d < (same ? PING_SAME : PING_CROSS)) {
        float e = 0.03f + 0.012f * d;
        Ev ev{ECHO, {p.x + gauss(e), p.y + gauss(e)}, bearing(r.pos, p), U::clamp((same ? 1 : 0.45f) * size * (1.15f - d / 9), 0.15f, 1), r.id, same};
        later.push_back({t + d / SOUND, s, ev});
      }
    };
    if (boat[1 - s].hull > 0) target(0, boat[1 - s].pos, boat[1 - s].band, true, 1);
    for (size_t i = 0; i < chart.wrecks.size(); i++) target(1 + (int)i, chart.wrecks[i], chart.depth(chart.wrecks[i]) > LAYER ? BELOW : ABOVE, false, 0.9f);
    if (ship.on) target(8, ship.pos, ABOVE, false, 1.2f);
    target(9, cow.pos, cow.band, false, 0.5f);
    for (size_t i = 0; i < baits.size() && i < 8; i++) if (baits[i].owner != s) target(10 + baits[i].id % 20, baits[i].pos, baits[i].band, false, 0.8f);
  }
  rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& r) { return r.r > r.max; }), rings.end());
}
void World::trace(int id, int kind, int owner, V p, int band) {
  Trace* q = nullptr; for (auto it = traces.rbegin(); it != traces.rend() && !q; ++it) if (it->id == id && it->kind == kind) q = &*it;
  if (!q || t - q->m.back().t > 5) { traces.push_back({id, kind, owner, {}}); q = &traces.back(); }   // the next freighter gets a line of its own
  q->m.push_back({t, p, band});
}
void World::step(float dt) {
  t += dt;
  for (int s = 0; s < 2; s++) moveBoat(s, dt);
  if (!over) moveFish(dt);
  if (!over && fish.empty() && boat[0].fish + boat[1].fish == 0) { over = true; overT = t; winner = boat[0].hull == boat[1].hull ? -1 : boat[0].hull > boat[1].hull ? 0 : 1; }
  moveRings(dt);
  for (auto& b : baits) { b.life -= dt; V n = b.pos + heading(b.course) * (0.02f * dt); if (chart.free(n)) b.pos = n; else b.course = norm(b.course + 100); }
  baits.erase(std::remove_if(baits.begin(), baits.end(), [](const Bait& b) { return b.life <= 0; }), baits.end());
  // a freighter on its way
  if (traffic) {
    if (!ship.on && (shipT -= dt) <= 0) {
      bool h = rnd(0, 1) < 0.7f; V a, b;
      if (h) { bool l = rnd(0, 1) < 0.5f; a = {l ? 0.25f : MW - 0.25f, rnd(1, MH - 1)}; b = {MW - a.x, rnd(1, MH - 1)}; }
      else { bool l = rnd(0, 1) < 0.5f; a = {rnd(3, MW - 3), l ? 0.25f : MH - 0.25f}; b = {rnd(3, MW - 3), MH - a.y}; }
      ship.route = chart.free(a) && chart.free(b) ? chart.way(a, b) : std::vector<V>();
      if (ship.route.empty()) shipT = 1; else { ship.on = true; ship.pos = a; ship.course = bearing(a, ship.route[0]); }
    }
    if (ship.on) {
      if (len(ship.route[0] - ship.pos) < 0.12f) ship.route.erase(ship.route.begin());
      if (ship.route.empty()) { ship.on = false; shipT = rnd(50, 120); }
      else {
        ship.course = norm(ship.course + U::clamp(turn(ship.course, bearing(ship.pos, ship.route[0])), -12 * dt, 12 * dt));
        ship.pos = ship.pos + heading(ship.course) * (ship.speed * dt);
      }
    }
    cow.course = norm(cow.course + rnd(-20, 20) * dt);
    V n = cow.pos + heading(cow.course) * (0.007f * dt);
    if (chart.inside(n, 0.5f) && chart.depth(n) > 40) cow.pos = n; else cow.course = norm(cow.course + 60);
    if (cow.band == BELOW && !chart.deep(cow.pos)) cow.band = ABOVE;
    if (cow.song > 0) { cow.song -= dt; if (cow.song <= 0) { cow.next = rnd(45, 110); if (chart.deep(cow.pos)) cow.band = rnd(0, 1) < 0.5f ? ABOVE : BELOW; } }
    else if ((cow.next -= dt) <= 0) cow.song = 11;
  }
  for (size_t i = 0; i < later.size();) if (later[i].t <= t) { Later l = later[i]; later.erase(later.begin() + i); tell(l.side, l.ev); } else i++;
  if ((hearT -= dt) <= 0) { hearT += 0.25f; listen(0); listen(1); }
  if ((trackT -= dt) <= 0) { trackT += 1; for (auto& b : boat) if (b.hull > 0) b.track.push_back({t, b.pos, b.band});
    if (!over) {
      if (ship.on) trace(50, MERCHANT, -1, ship.pos, ABOVE);
      if (traffic) trace(51, WHALE, -1, cow.pos, cow.band);
      for (auto& f : fish) trace(f.id, FISH, f.owner, f.pos, f.band);
      for (auto& f : baits) trace(f.id, DECOY, f.owner, f.pos, f.band);
    }
  }
}
}  // namespace Sea
