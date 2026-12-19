// MOOR MEADOW: the moor – maps, water, plants, animals that come back, and the tools of the two rangers.
// Water: every cell has a peat surface z, water standing on it (d) and a wet peat body (m, the water table).
// Rain falls on every cell, water runs downhill on the surface and slowly through the peat; ditches lie 0.7 m
// below the surface and pull the water table down, the outlet carries their water away. A dam closes a ditch:
// the water rises behind it, and with it the water table of the peat around it.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "game.h"

namespace MM {
World world;

const char* VEG_NAME[VEG_N] = {"bare peat", "heather", "birch", "willow", "dead birch", "sedge", "cotton grass", "peat moss", "reed"};
const char* SEASON_NAME[4] = {"Spring", "Summer", "Autumn", "Winter"};
const char* SPECIES_NAME[SPECIES_N] = {"Moor frogs", "Sundew", "Dragonflies", "Curlews", "Cotton grass sea", "Cranes"};
const char* SPECIES_HINT[SPECIES_N] = {
  "come in spring or summer when there are shallow pools on the moor (8 or more)",
  "grows in a living carpet of peat moss (10 % of the moor)",
  "hunt over open water in summer (12 pools or flooded ditches)",
  "breed on a wide, wet and open moor (half of it wet, almost no birches)",
  "white tufts everywhere: cotton grass on 8 % of the moor, in spring or summer",
  "nest in spring in reeds by open water on a wet moor without many birches"};
const char* TOOL_NAME[TOOLS] = {"Dam", "Cut", "Gather moss", "Plant moss"};

const MapDef MAPDEF[MAPS] = {
  {"The Little Fen", "A small moor with one long ditch. A good place to learn: dam the ditches and the moss will follow.", 11, 0, 6, 2, false,
   {{G_WET, 0.5f}, {G_MOSS, 0.15f}, {G_SPECIES, FROG}}},
  {"Birch Hollow", "The drained peat has dried out and birches drink what is left. Cut them back and bring the water home.", 23, 1, 2, 2, false,
   {{G_BIRCH, 0.05f}, {G_MOSS, 0.2f}, {G_SPECIES, CURLEW}}},
  {"The Old Peat Cut", "Here peat was cut by hand for a hundred years. The old pits want to become pools again.", 37, 2, 6, 1, false,
   {{G_SINK, 0}, {G_COTTON, 0.1f}, {G_SPECIES, DRAGONFLY}}},
  {"Crane Fen", "A wide moor behind an old sluice. Make it wet enough, and the cranes might come to stay.", 41, 3, 6, 2, true,
   {{G_WET, 0.7f}, {G_MOSS, 0.3f}, {G_SPECIES, CRANES}}},
};

std::string goalShort(const Goal& g) {
  char b[64];
  switch (g.kind) {
    case G_WET: std::snprintf(b, sizeof b, "%d %% wet", (int)std::lround(g.target * 100)); break;
    case G_MOSS: std::snprintf(b, sizeof b, "%d %% peat moss", (int)std::lround(g.target * 100)); break;
    case G_BIRCH: std::snprintf(b, sizeof b, "%d %% birches at most", (int)std::lround(g.target * 100)); break;
    case G_COTTON: std::snprintf(b, sizeof b, "%d %% cotton grass", (int)std::lround(g.target * 100)); break;
    case G_SINK: std::snprintf(b, sizeof b, "a year storing CO2"); break;
    default: std::snprintf(b, sizeof b, "%s", SPECIES_NAME[(int)g.target]); break;
  }
  return b;
}
std::string goalText(const Goal& g) {
  char b[96];
  switch (g.kind) {
    case G_WET: std::snprintf(b, sizeof b, "%d %% of the moor wet", (int)std::lround(g.target * 100)); break;
    case G_MOSS: std::snprintf(b, sizeof b, "peat moss on %d %%", (int)std::lround(g.target * 100)); break;
    case G_BIRCH: std::snprintf(b, sizeof b, "birches on at most %d %%", (int)std::lround(g.target * 100)); break;
    case G_COTTON: std::snprintf(b, sizeof b, "cotton grass on %d %%", (int)std::lround(g.target * 100)); break;
    case G_SINK: std::snprintf(b, sizeof b, "a year that stores more CO2 than it releases"); break;
    default: std::snprintf(b, sizeof b, "%s return", SPECIES_NAME[(int)g.target]); break;
  }
  return b;
}

/* ---------- numbers of the water ---------- */
static const float CAP = 0.32f;           // water in a full peat body (m): 0.8 m deep, 40 % pores
static const float KS = 2.0f;             // surface flow
static const float KG = 0.12f;            // flow through the peat
static const float KD = 0.3f;            // peat <-> ditch
static const float INF = 0.02f;           // infiltration (m/s)
static const float EVAP[4] = {0.0006f, 0.0012f, 0.0004f, 0.0001f};
static const float GROW[4] = {1.0f, 0.9f, 0.4f, 0.05f};
static const float RAINP[4] = {0.35f, 0.2f, 0.45f, 0.4f};    // chance that the next weather is rain
static const float HEAVYP[4] = {0.25f, 0.35f, 0.3f, 0.1f};
static float vegEvap(int v) {
  static const float F[VEG_N] = {0.9f, 1.0f, 2.2f, 1.6f, 0.6f, 1.0f, 0.9f, 0.6f, 1.3f};
  return F[v];
}

float World::rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng >> 8) / 16777216.f; }
static uint32_t mix(uint32_t a) { a ^= a >> 16; a *= 0x7feb352d; a ^= a >> 15; a *= 0x846ca68b; a ^= a >> 16; return a; }

/* ---------- making a map ---------- */
static float noise2(uint32_t seed, float x, float y) {
  auto h = [&](int i, int j) { return (mix(seed * 9781u + (uint32_t)i * 6271u + (uint32_t)j * 92821u) >> 8) / 16777216.f; };
  int ix = (int)std::floor(x), iy = (int)std::floor(y);
  float fx = x - ix, fy = y - iy;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
  float a = h(ix, iy), b = h(ix + 1, iy), c = h(ix, iy + 1), d = h(ix + 1, iy + 1);
  return U::lerp(U::lerp(a, b, fx), U::lerp(c, d, fx), fy);
}
static float fbm2(uint32_t seed, float x, float y) {
  float s = 0, a = 0.5f, n = 0;
  for (int o = 0; o < 3; o++) { s += a * noise2(seed + o * 101, x, y); n += a; a *= 0.5f; x *= 2.03f; y *= 2.03f; }
  return s / n;
}

void World::generate(int mi) {
  map = mi;
  const MapDef& md = MAPDEF[mi];
  rng = md.seed * 2654435761u + 1;
  *this = World{};
  map = mi;
  rng = md.seed * 2654435761u + 1;
  wood = md.wood; moss = md.moss;
  auto ditchLine = [&](int x0, int y0, int x1, int y1) {
    int dx = x1 > x0 ? 1 : x1 < x0 ? -1 : 0, dy = y1 > y0 ? 1 : y1 < y0 ? -1 : 0;
    int x = x0, y = y0;
    while (true) { if (inside(x, y)) c[y][x].ditch = true; if (x == x1 && y == y1) break; x += dx; y += dy; }
  };
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = c[y][x];
      k.var = mix(md.seed * 7919u + (uint32_t)(y * GW + x) * 104729u);
      float n = fbm2(md.seed, x * 0.22f, y * 0.22f) - 0.5f;
      switch (md.shape) {
        case 0: k.z = 0.5f + 0.045f * x + 0.03f * std::fabs(y - 7) + 0.25f * n; break;
        case 1: k.z = 0.5f + 0.06f * (14 - y) + 0.02f * std::fabs(x - 15) + 0.3f * n; break;
        case 2: {
          k.z = 0.6f + 0.045f * (29 - x) + 0.02f * std::fabs(y - 7) + 0.2f * n;
          // the old pits: two fields of cut strips, each strip a little deeper
          if (x >= 3 && x <= 12 && y >= 1 && y <= 5 && x % 3 != 2) k.z -= 0.32f + 0.04f * (x % 3);
          if (x >= 16 && x <= 26 && y >= 9 && y <= 13 && y != 11) k.z -= 0.38f;
          break;
        }
        default: {
          // a raised bog with a wide hollow in the middle
          float dx = (x - 15) / 15.f, dy = (y - 7) / 7.5f;
          k.z = 0.6f + 0.04f * x + 0.35f * (dx * dx + dy * dy) + 0.25f * n;
          break;
        }
      }
    }
  switch (md.shape) {
    case 0:
      oy = 7; ox = 0;
      ditchLine(0, 7, 23, 7);
      for (int lx : {6, 12, 18}) { ditchLine(lx, 2, lx, 12); }
      break;
    case 1:
      ox = 15; oy = 14;
      ditchLine(15, 14, 15, 2);
      ditchLine(3, 4, 27, 4);
      ditchLine(3, 9, 27, 9);
      ditchLine(7, 9, 7, 13); ditchLine(23, 9, 23, 13);
      break;
    case 2:
      ox = 29; oy = 7;
      ditchLine(29, 7, 3, 7);
      for (int lx : {8, 14, 20, 26}) ditchLine(lx, 1, lx, 13);
      break;
    default:
      ox = 0; oy = 10;
      ditchLine(0, 10, 14, 10); ditchLine(14, 10, 14, 4); ditchLine(14, 4, 27, 4);
      ditchLine(5, 2, 5, 13); ditchLine(10, 2, 10, 13);
      ditchLine(19, 1, 19, 12); ditchLine(24, 1, 24, 12);
      break;
  }
  c[oy][ox].outlet = true;
  // the ditches follow the slope: their surface is the lowest around them, the outlet the lowest of all
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) { Cell& k = c[y][x]; k.m = 0.7f; k.ms = 0.7f; if (k.ditch) k.d = 0.1f; }
  // let a year and a half of weather settle the water, with the plants standing still
  for (float t = 0; t < YEAR * 2; t += 0.1f) { time = std::fmod(t, YEAR); weatherStep(0.1f); tick(0.1f); }
  time = 0;
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) c[y][x].ms = c[y][x].m;
  // plants after the wetness
  float birchDens = md.shape == 1 ? 0.42f : md.shape == 3 ? 0.16f : md.shape == 2 ? 0.1f : 0.07f;
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = c[y][x];
      if (k.ditch) continue;
      float w = k.ms, r = rnd();
      float clump = fbm2(md.seed + 555, x * 0.35f, y * 0.35f);  // birches stand in groves
      k.veg = NONE;
      if (w < 0.5f) { if (r < birchDens * 2.2f * clump) k.veg = BIRCH; else if (r < 0.3f) k.veg = HEATHER; else if (r < 0.36f) k.veg = SEDGE; }
      else if (w < 0.72f) { if (r < birchDens * 1.3f * clump) k.veg = BIRCH; else if (r < 0.3f) k.veg = HEATHER; else if (r < 0.55f) k.veg = SEDGE; else if (r < 0.6f) k.veg = WILLOW; }
      else { if (r < 0.45f) k.veg = SEDGE; else if (r < 0.6f) k.veg = COTTON; else if (r < 0.66f) k.veg = MOSS; }
      if (k.d > 0.3f) k.veg = rnd() < 0.3f ? REED : NONE;
      k.age = 0.6f + 0.4f * rnd();
    }
  // a remnant of the living moor: the wettest corner keeps a few cushions of peat moss to start from
  int bx = -1, by = -1; float best = -1;
  for (int y = 1; y < GH - 1; y++)
    for (int x = 1; x < GW - 1; x++) {
      Cell& k = c[y][x];
      if (k.ditch || k.d > 0.2f) continue;
      float s = k.ms + 0.002f * x;
      if (s > best) { best = s; bx = x; by = y; }
    }
  if (bx >= 0)
    for (int dy = -1; dy <= 1; dy++)
      for (int dx = -1; dx <= 1; dx++) {
        if (std::abs(dx) + std::abs(dy) > 1 && rnd() < 0.5f) continue;
        Cell& k = c[by + dy][bx + dx];
        if (!k.ditch) { k.veg = MOSS; k.age = 0.9f; k.m = std::max(k.m, 0.8f); k.ms = k.m; }
      }
  peatCells = 0;
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (!c[y][x].ditch) peatCells++;
  weather = 0; weatherT = 8; rain = rainWanted = 0; cloud = 0.2f;
  measure(0);
  co2Year = 0;
  markAll();
  notes.clear();
}

void World::markAll() {
  dirty.clear();
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { look[y][x] = lookOf(x, y); dirty.push_back(y * GW + x); }
}

/* ---------- weather ---------- */
void World::weatherStep(float dt) {
  int s = season();
  weatherT -= dt;
  if (weatherT <= 0) {
    int prev = weather;
    if (weather >= 2) { weather = rnd() < 0.5f ? 1 : 0; weatherT = 8 + 14 * rnd(); }
    else if (rnd() < RAINP[s]) { weather = rnd() < HEAVYP[s] ? 3 : 2; weatherT = 5 + 6 * rnd(); }
    else { weather = rnd() < 0.5f ? 1 : 0; weatherT = 6 + 12 * rnd(); }
    if (weather >= 2 && prev < 2) notes.push_back({N_RAIN, 0, 0, weather});
    if (weather < 2 && prev >= 2) notes.push_back({N_RAIN_END, 0, 0, 0});
  }
  rainWanted = weather == 3 ? 0.009f : weather == 2 ? 0.0042f : 0;
  rain += (rainWanted - rain) * std::min(1.f, dt * 0.6f);
  float cw = weather == 0 ? 0.15f : weather == 1 ? 0.55f : weather == 2 ? 0.8f : 1.f;
  cloud += (cw - cloud) * std::min(1.f, dt * 0.3f);
}

/* ---------- water: one step of dt game seconds ---------- */
void World::tick(float dt) {
  int s = season();
  static float dd[GH][GW], dv[GH][GW];
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { dd[y][x] = 0; dv[y][x] = 0; }
  // rain, evaporation, infiltration
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = c[y][x];
      k.d += rain * dt;
      float e = EVAP[s] * dt;
      if (k.d > 0.001f) { float ew = std::min(k.d, e * 1.1f); k.d -= ew; e -= ew / 1.1f; }
      if (!k.ditch) {
        float vol = k.m * CAP;
        vol -= std::max(0.f, e) * vegEvap(k.veg) * (0.2f + 0.8f * k.m);
        if (k.d > 0 && vol < CAP) { float q = std::min({k.d, INF * dt, CAP - vol}); vol += q; k.d -= q; }
        if (vol > CAP) { k.d += vol - CAP; vol = CAP; }
        k.m = std::max(0.f, vol / CAP);
      } else k.m = 1;
    }
  // surface water runs downhill
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& a = c[y][x];
      float ha = a.bottom() + a.d;
      for (int k = 0; k < 2; k++) {
        int nx = x + (k == 0), ny = y + (k == 1);
        if (!inside(nx, ny)) continue;
        Cell& b = c[ny][nx];
        float hb = b.bottom() + b.d;
        float q = (a.ditch && b.ditch ? 3.f : 1.f) * KS * dt * (ha - hb) * 0.5f;
        if (q > 0) q = std::min(q, a.d * 0.2f); else q = std::max(q, -b.d * 0.2f);
        dd[y][x] -= q; dd[ny][nx] += q;
      }
    }
  // water through the peat, and between peat and ditch
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& a = c[y][x];
      for (int k = 0; k < 2; k++) {
        int nx = x + (k == 0), ny = y + (k == 1);
        if (!inside(nx, ny)) continue;
        Cell& b = c[ny][nx];
        if (a.ditch && b.ditch) continue;
        if (!a.ditch && !b.ditch) {
          float q = KG * dt * (a.table() - b.table());
          if (q > 0) q = std::min(q, a.m * CAP * 0.2f); else q = std::max(q, -b.m * CAP * 0.2f);
          dv[y][x] -= q; dv[ny][nx] += q;
          continue;
        }
        // one is peat, the other a ditch (a dam lets nothing through)
        Cell& p = a.ditch ? b : a;
        Cell& dch = a.ditch ? a : b;
        if (dch.dam) continue;
        float (&pv)[GH][GW] = dv; float (&dw)[GH][GW] = dd;
        int px = a.ditch ? nx : x, py = a.ditch ? ny : y, qx = a.ditch ? x : nx, qy = a.ditch ? y : ny;
        float L = dch.bottom() + dch.d, T = p.table();
        float q;
        if (T > L) q = std::min(KD * dt * std::min(T - L, 0.8f), p.m * CAP * 0.2f);
        else q = -std::min({KD * dt * (L - T), dch.d * 0.2f, (1 - p.m) * CAP * 0.5f});
        pv[py][px] -= q; dw[qy][qx] += q;
      }
    }
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = c[y][x];
      k.d = std::max(0.f, k.d + dd[y][x]);
      if (!k.ditch) {
        float vol = k.m * CAP + dv[y][x];
        if (vol > CAP) { k.d += vol - CAP; vol = CAP; }
        k.m = U::clamp(vol / CAP, 0, 1);
      }
      // the outlet carries the ditch water away; at the edges of the map deep water spills over
      if (k.outlet && !k.dam) k.d *= std::exp(-4 * dt);
      else if (x == 0 || y == 0 || x == GW - 1 || y == GH - 1) { if (k.d > 0.3f) k.d -= (k.d - 0.3f) * std::min(1.f, 3 * dt); }
    }
}

/* ---------- plants ---------- */
void World::touch(int x, int y) {
  uint32_t l = lookOf(x, y);
  if (l != look[y][x]) { look[y][x] = l; dirty.push_back(y * GW + x); }
}
uint32_t World::lookOf(int x, int y) const {
  const Cell& k = c[y][x];
  float wet = U::clamp((k.ms - 0.3f) / 0.6f, 0, 1);
  float wat = k.ditch ? U::clamp(k.d / 0.45f, 0, 1) : U::clamp(k.d / 0.18f, 0, 1);
  uint32_t l = k.veg;
  l |= (uint32_t)std::min(3.f, k.age * 4) << 4;
  l |= (uint32_t)std::lround(wet * 6) << 6;
  l |= (uint32_t)std::lround(wat * 8) << 9;
  l |= (k.dam ? 1u : 0u) << 13;
  l |= (k.ditch ? 1u : 0u) << 14;
  l |= (k.stump > 0 ? 1u : 0u) << 15;
  l |= (species[SUNDEW] && k.veg == MOSS && k.var % 5 == 1 ? 1u : 0u) << 16;
  l |= (k.stress > 30 ? 1u : 0u) << 17;
  return l;
}

void World::growth(float dt) {
  int s = season();
  float g = GROW[s];
  static uint8_t nv[GH][GW];
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) nv[y][x] = c[y][x].veg;
  auto count = [&](int x, int y, int v, bool diag) {
    int n = 0;
    for (int dy = -1; dy <= 1; dy++)
      for (int dx = -1; dx <= 1; dx++) {
        if (!dx && !dy) continue;
        if (!diag && dx && dy) continue;
        int xx = x + dx, yy = y + dy;
        if (inside(xx, yy) && nv[yy][xx] == v && c[yy][xx].age > 0.45f) n++;
      }
    return n;
  };
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = c[y][x];
      k.ms += (k.m - k.ms) * std::min(1.f, dt * 0.12f);
      if (k.stump > 0) k.stump = std::max(0.f, k.stump - dt);
      if (k.cool > 0) k.cool = std::max(0.f, k.cool - dt);
      if (k.ditch) continue;
      float w = k.ms, d = k.d;
      bool flooded = d > 0.12f, deep = d > 0.3f;
      auto p = [&](float prob) { return rnd() < prob * dt; };
      auto become = [&](int v, float age) { k.veg = (uint8_t)v; k.age = age; k.stress = 0; };
      if (k.age < 1 && k.veg != NONE) k.age = std::min(1.f, k.age + 0.02f * g * dt);
      switch (k.veg) {
        case NONE:
          if (deep) { if (d < 0.6f && count(x, y, REED, false) && p(0.008f * g)) become(REED, 0.2f); }
          else if (flooded) { if (p((0.002f + 0.006f * count(x, y, REED, true)) * g)) become(REED, 0.2f); else if (d < 0.2f && p(0.01f * g)) become(SEDGE, 0.2f); }
          else if (w < 0.5f) {
            if (p((0.0012f * count(x, y, BIRCH, true) + 0.0001f) * g)) become(BIRCH, 0.15f);
            else if (p(0.0015f * g)) become(HEATHER, 0.2f);
          } else if (w < 0.78f) {
            if (p((0.01f + 0.015f * count(x, y, SEDGE, false)) * g)) become(SEDGE, 0.2f);
            else if (p(0.0006f * count(x, y, BIRCH, true) * g)) become(BIRCH, 0.15f);
          } else {
            int mn = count(x, y, MOSS, true);
            if (mn && k.cool <= 0 && p(0.016f * mn * g)) become(MOSS, 0.2f);
            else if (p(0.03f * g)) become(SEDGE, 0.2f);
            else if (p(0.01f * count(x, y, COTTON, true) * g)) become(COTTON, 0.2f);
          }
          break;
        case HEATHER:
          if (flooded && p(0.05f)) become(NONE, 1);
          else if (w > 0.75f && p(0.01f)) become(SEDGE, 0.3f);
          break;
        case BIRCH:
        case WILLOW: {
          bool hard = k.veg == BIRCH ? (w > 0.82f || flooded) : deep;
          if (hard) k.stress += dt; else k.stress = std::max(0.f, k.stress - 0.3f * dt);
          if (k.stress > (k.veg == BIRCH ? 60.f : 90.f)) { notes.push_back({N_BIRCH_DIES, x, y, k.veg}); become(SNAG, 1); }
          break;
        }
        case SNAG:
          if (p(0.004f)) become(w > 0.7f ? SEDGE : NONE, 0.3f);
          break;
        case SEDGE:
        case COTTON: {
          if (deep && p(0.03f)) { become(count(x, y, REED, false) ? REED : NONE, 0.2f); break; }
          int mn = count(x, y, MOSS, true);
          if (!flooded && w > 0.78f && mn && p(0.01f * mn * g)) { become(MOSS, 0.25f); break; }
          if (flooded && d < 0.6f && p((0.001f + 0.005f * count(x, y, REED, true)) * g)) { become(REED, 0.3f); break; }
          if (k.veg == SEDGE) {
            if (w < 0.45f && p(0.01f)) become(NONE, 1);
            else if (w > 0.8f && p((0.0015f + 0.004f * count(x, y, COTTON, true)) * g)) become(COTTON, 0.3f);
          } else if (w < 0.5f && p(0.01f)) become(SEDGE, 0.8f);
          break;
        }
        case MOSS:
          if (w < 0.6f) { k.age -= 0.02f * dt * (s == WINTER ? 0.3f : 1); if (k.age <= 0) become(NONE, 1); }
          else if (d > 0.45f && p(0.01f)) become(NONE, 1);
          else if (d > 0.2f && p((0.001f + 0.004f * count(x, y, REED, true)) * g)) become(REED, 0.3f);
          break;
        case REED:
          if ((d < 0.02f && w < 0.7f && p(0.01f)) || (d > 0.8f && p(0.02f))) become(NONE, 1);
          break;
      }
    }
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) touch(x, y);
}

/* ---------- figures, goals and the animals that come back ---------- */
void World::measure(float dt) {
  int wetN = 0, mossN = 0, birchN = 0, cottonN = 0, waterN = 0, reedN = 0, shallowN = 0;
  float out = 0, in = 0;
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      const Cell& k = c[y][x];
      if (k.ditch) { if (k.dam && false) waterN++; if (!k.outlet && k.d > 0.5f) waterN++; continue; }
      if (k.ms >= 0.75f || k.d > 0.04f) wetN++;
      if (k.veg == MOSS && k.age > 0.3f) { mossN++; in += 0.0035f * std::min(1.f, k.age * 1.5f); }
      if (k.veg == BIRCH) birchN++;
      if (k.veg == COTTON) cottonN++;
      if (k.veg == REED) reedN++;
      if ((k.veg == SEDGE || k.veg == COTTON || k.veg == REED) && k.ms > 0.7f) in += 0.0012f;
      if (k.d > 0.12f) waterN++;
      if (k.d > 0.04f && k.d < 0.5f) shallowN++;
      out += std::max(0.f, 0.7f - k.ms) * 0.0094f;
    }
  float pc = (float)std::max(1, peatCells);
  wet = wetN / pc; mossPct = mossN / pc; birchPct = birchN / pc; cottonPct = cottonN / pc;
  waterCells = (float)waterN; reedCells = (float)reedN; shallow = (float)shallowN;
  float rate = (out - in) * YEAR;
  co2Rate = dt > 0 ? co2Rate + (rate - co2Rate) * std::min(1.f, dt * 0.2f) : rate;
  co2Year += (out - in) * dt;
  if (dt <= 0) return;
  int s = season();
  // the animals: a condition that holds for a few seconds in the right season brings them
  bool cond[SPECIES_N] = {
    (s == SPRING || s == SUMMER) && shallowN >= 8,
    mossPct >= 0.10f,
    s == SUMMER && waterN >= 12,
    (s == SPRING || s == SUMMER) && wet >= 0.5f && birchPct <= 0.06f,
    (s == SPRING || s == SUMMER) && cottonPct >= 0.08f,
    s == SPRING && reedN >= 6 && waterN >= 12 && wet >= 0.6f && birchPct <= 0.1f};
  for (int i = 0; i < SPECIES_N; i++) {
    if (species[i]) continue;
    speciesHold[i] = cond[i] ? speciesHold[i] + dt : 0;
    if (speciesHold[i] > 4) { species[i] = true; speciesTime[i] = time; notes.push_back({N_SPECIES, 0, 0, i}); if (i == SUNDEW) for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) touch(x, y); }
  }
  const MapDef& md = MAPDEF[map];
  bool all = true;
  for (int i = 0; i < 3; i++) {
    if (!goalDone[i] && goalMet(md.goals[i])) { goalDone[i] = true; goalTime[i] = time; notes.push_back({N_GOAL, 0, 0, i}); }
    all = all && goalDone[i];
  }
  if (all && !finished) { finished = true; finishTime = time; notes.push_back({N_FINISHED, 0, 0, 0}); }
}

float World::progress(const Goal& g) const {
  switch (g.kind) {
    case G_WET: return U::clamp(wet / g.target, 0, 1);
    case G_MOSS: return U::clamp(mossPct / g.target, 0, 1);
    case G_COTTON: return U::clamp(cottonPct / g.target, 0, 1);
    case G_BIRCH: return birchPct <= g.target ? 1.f : U::clamp(1 - (birchPct - g.target) / 0.35f, 0, 0.99f);
    case G_SINK: return lastYearDone && co2Last < 0 ? 1.f : U::clamp(1 - co2Rate / 300.f, 0, 0.99f);
    default: return species[(int)g.target] ? 1.f : 0.f;
  }
}

void World::update(float dt) {
  int s0 = season(), y0 = year();
  time += dt;
  weatherStep(dt);
  tickAcc += dt;
  while (tickAcc >= 0.1f) { tick(0.1f); tickAcc -= 0.1f; }
  vegAcc += dt;
  if (vegAcc >= 1) { growth(vegAcc); measure(vegAcc); vegAcc = 0; }
  int s1 = season();
  if (s1 != s0) {
    notes.push_back({N_SEASON, 0, 0, s1});
    if (year() != y0) {
      co2Last = co2Year; co2Year = 0; lastYearDone = true;
      wood += SPRING_WOOD;
      notes.push_back({N_WOOD, 0, 0, SPRING_WOOD});
      measure(0.001f);
    }
  }
}

/* ---------- the tools ---------- */
std::string World::why(int tool, int x, int y) const {
  if (!inside(x, y)) return "-";
  const Cell& k = c[y][x];
  bool sl = k.outlet && MAPDEF[map].sluice;
  switch (tool) {
    case T_DAM:
      if (!k.ditch) return "-dams go across ditches";
      if (k.dam) return sl ? "-the sluice is closed" : "-there is a dam here already";
      if (wood < (sl ? SLUICE_WOOD : DAM_WOOD)) return sl ? "-closing the sluice takes 4 boards" : "-a dam takes 2 boards";
      return sl ? "close the old sluice (4 boards)" : "build a dam (2 boards)";
    case T_CUT:
      if (k.dam) return sl ? "open the sluice again (+2 boards)" : "take the dam down (+1 board)";
      if (k.veg == BIRCH) return k.age >= 0.5f ? "fell the birch (+1 board)" : "pull out the young birch";
      if (k.veg == WILLOW) return "cut the willow (+1 board)";
      if (k.veg == SNAG) return "clear the dead birch (+1 board)";
      return "-nothing to cut here";
    case T_GATHER:
      if (k.veg != MOSS) return "-no peat moss here";
      if (k.age < 0.5f) return "-this moss is still too young";
      if (moss >= MOSS_MAX) return "-the basket is full";
      return "gather peat moss (+2)";
    default:
      if (k.ditch) return "-not in a ditch";
      if (k.d > 0.35f) return "-the water is too deep";
      if (k.veg == MOSS) return "-moss grows here already";
      if (k.veg == BIRCH || k.veg == WILLOW || k.veg == SNAG || k.veg == REED) return std::string("-the ") + VEG_NAME[k.veg] + " is in the way";
      if (moss < 1) return "-no moss in the basket";
      return k.ms < 0.6f ? "plant moss – but it is too dry here" : "plant peat moss";
  }
}

std::string World::act(int tool, int x, int y) {
  std::string w = why(tool, x, y);
  if (w.empty() || w[0] == '-') return w.empty() ? "-" : w.substr(1);
  Cell& k = c[y][x];
  bool sl = k.outlet && MAPDEF[map].sluice;
  switch (tool) {
    case T_DAM: k.dam = true; wood -= sl ? SLUICE_WOOD : DAM_WOOD; dams++; if (sl) sluiceClosed = true; break;
    case T_CUT:
      if (k.dam) { k.dam = false; wood += sl ? 2 : 1; if (sl) sluiceClosed = false; dams--; break; }
      wood += k.veg == BIRCH && k.age < 0.5f ? 0 : 1;
      if (k.veg != SNAG) k.stump = 120;
      k.veg = NONE; k.age = 1; k.stress = 0; cut++;
      break;
    case T_GATHER: k.veg = NONE; k.age = 1; k.cool = 20; moss = std::min(MOSS_MAX, moss + 2); gathered++; break;
    default: k.veg = MOSS; k.age = 0.3f; moss--; planted++; break;
  }
  touch(x, y);
  return "";
}

std::string World::describe(int x, int y) const {
  if (!inside(x, y)) return "";
  const Cell& k = c[y][x];
  if (k.ditch) {
    std::string s = k.outlet ? (MAPDEF[map].sluice ? "the old sluice" : "where the ditch leaves the moor") : "ditch";
    if (k.dam) return s + (k.outlet && MAPDEF[map].sluice ? ", closed" : ", dammed");
    float f = k.d / 0.7f;
    return s + (f < 0.1f ? ", nearly dry" : f < 0.45f ? ", water low" : f < 0.85f ? ", half full" : ", full to the brim");
  }
  const char* wet = k.ms < 0.4f ? "dry" : k.ms < 0.6f ? "damp" : k.ms < 0.8f ? "moist" : "wet";
  std::string s;
  if (k.d > 0.3f) s = "open water";
  else if (k.d > 0.04f) s = std::string("shallow pool");
  else s = std::string(wet) + " peat";
  if (k.veg != NONE) s += std::string(", ") + VEG_NAME[k.veg] + (k.veg == BIRCH && k.stress > 20 ? " (drowning)" : "") + (k.veg == MOSS && k.ms < 0.6f ? " (drying out)" : "");
  return s;
}

/* ---------- saving ---------- */
std::string World::save() const {
  std::ostringstream o;
  o.precision(6);
  o << "mm1 " << map << ' ' << time << ' ' << wood << ' ' << moss << ' ' << sluiceClosed << ' ' << rng << ' ' << weather << ' ' << weatherT << ' ' << rain << ' ' << cloud << ' '
    << co2Year << ' ' << co2Last << ' ' << lastYearDone << ' ' << co2Rate << ' ' << finished << ' ' << finishTime << ' ' << dams << ' ' << cut << ' ' << planted << ' ' << gathered;
  for (int i = 0; i < 3; i++) o << ' ' << goalDone[i] << ' ' << goalTime[i];
  for (int i = 0; i < SPECIES_N; i++) o << ' ' << species[i] << ' ' << speciesTime[i];
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      const Cell& k = c[y][x];
      o << ' ' << k.z << ' ' << (k.ditch | k.dam << 1 | k.outlet << 2) << ' ' << k.d << ' ' << k.m << ' ' << k.ms << ' ' << (int)k.veg << ' ' << k.age << ' ' << k.stress << ' ' << k.stump << ' ' << k.cool << ' ' << k.var;
    }
  return o.str();
}
bool World::load(const std::string& s) {
  std::istringstream in(s);
  std::string tag;
  World w;
  in >> tag;
  if (tag != "mm1") return false;
  in >> w.map >> w.time >> w.wood >> w.moss >> w.sluiceClosed >> w.rng >> w.weather >> w.weatherT >> w.rain >> w.cloud >> w.co2Year >> w.co2Last >> w.lastYearDone >> w.co2Rate >> w.finished >> w.finishTime >> w.dams >> w.cut >> w.planted >> w.gathered;
  for (int i = 0; i < 3; i++) in >> w.goalDone[i] >> w.goalTime[i];
  for (int i = 0; i < SPECIES_N; i++) in >> w.species[i] >> w.speciesTime[i];
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      Cell& k = w.c[y][x];
      int f = 0, v = 0;
      in >> k.z >> f >> k.d >> k.m >> k.ms >> v >> k.age >> k.stress >> k.stump >> k.cool >> k.var;
      k.ditch = f & 1; k.dam = f & 2; k.outlet = f & 4; k.veg = (uint8_t)std::min(v, (int)VEG_N - 1);
      if (k.outlet) { w.ox = x; w.oy = y; }
    }
  if (!in || w.map < 0 || w.map >= MAPS) return false;
  w.peatCells = 0;
  for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (!w.c[y][x].ditch) w.peatCells++;
  *this = w;
  measure(0);
  markAll();
  return true;
}

/* ---------- a computer ranger for the test mode: dams, cuts birches, spreads moss ---------- */
bool World::autoAct(int& tool, int& tx, int& ty) {
  float best = -1e9f;
  auto consider = [&](int t, int x, int y, float score) { if (score > best && why(t, x, y)[0] != '-') { best = score; tool = t; tx = x; ty = y; } };
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      const Cell& k = c[y][x];
      if (k.ditch && !k.dam) {
        // no other dam within two cells
        bool nearDam = false;
        for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) if (inside(x + dx, y + dy) && c[y + dy][x + dx].dam) nearDam = true;
        if (!nearDam) consider(T_DAM, x, y, 10 - k.z * 3 + (k.outlet ? 5 : 0));
      }
      if (k.veg == BIRCH) consider(T_CUT, x, y, 5 + k.age);
      if (k.veg == SNAG) consider(T_CUT, x, y, 1);
      if (moss > 0 && !k.ditch && k.ms > 0.8f && (k.veg == NONE || k.veg == SEDGE || k.veg == COTTON || k.veg == HEATHER)) consider(T_PLANT, x, y, 4 + k.ms);
      if (moss < 3 && k.veg == MOSS && k.age > 0.8f) {
        int n = 0;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) if (inside(x + dx, y + dy) && c[y + dy][x + dx].veg == MOSS) n++;
        if (n >= 6) consider(T_GATHER, x, y, 3 + n * 0.1f);
      }
    }
  return best > -1e9f;
}
}  // namespace MM
