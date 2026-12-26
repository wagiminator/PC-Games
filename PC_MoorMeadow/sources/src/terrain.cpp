// MOOR MEADOW: the picture of the moor. Ground, ditches and water are mixed pixel by pixel from four painted
// textures, steered by the wetness, the moss, the ditches and the water of the cells (interpolated between the
// cell centres, so that the moor has soft edges). The plants are painted on top. All of it is kept in a picture at
// the resolution of the screen; when a cell changes, only the cells around it are painted again.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include "game.h"
#include "prof.h"
#include "states.h"

namespace MM {
namespace Gfx {
/* ---------- the textures ---------- */
enum { TX_DRY = 0, TX_MOSS, TX_WATER, TX_MUD, TX_N };
static BLImage texSrc[TX_N];
static std::vector<uint32_t> tex[TX_N];
static std::vector<uint8_t> noiseTex;
static int ts = 0;           // texture size in device pixels (one texture spans 4 cells)
static double texScale = 0;

static void loadTextures() {
  static const char* N[TX_N] = {"dry", "moss", "water", "mud"};
  for (int i = 0; i < TX_N; i++)
    if (texSrc[i].is_empty()) {
      if (texSrc[i].read_from_file((dataDir + "/tiles/" + N[i] + ".jpg").c_str()) != BL_SUCCESS) std::fprintf(stderr, "missing texture %s\n", N[i]);
      texSrc[i].convert(BL_FORMAT_PRGB32);
    }
}
static void prepareTextures(double s) {
  if (texScale == s) return;
  texScale = s;
  loadTextures();
  ts = std::max(16, (int)std::lround(4 * CELL * s));
  for (int i = 0; i < TX_N; i++) {
    tex[i].assign((size_t)ts * ts, 0xFF404040);
    if (texSrc[i].is_empty()) continue;
    BLImage im;
    im.create(ts, ts, BL_FORMAT_PRGB32);
    BLContext g(im);
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, ts, ts), texSrc[i]);
    g.end();
    BLImageData d;
    im.get_data(&d);
    for (int y = 0; y < ts; y++) std::memcpy(&tex[i][(size_t)y * ts], (uint8_t*)d.pixel_data + (size_t)y * d.stride, ts * 4);
  }
  // tileable value noise for ragged edges
  noiseTex.assign((size_t)ts * ts, 0);
  const int G = 8;
  float lat[G][G];
  uint32_t r = 12345;
  for (auto& row : lat) for (float& v : row) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; v = (r >> 8) / 16777216.f; }
  for (int y = 0; y < ts; y++)
    for (int x = 0; x < ts; x++) {
      float v = 0, a = 0.6f, n = 0;
      for (int o = 0; o < 3; o++) {
        int f = 2 << o;  // 2, 4, 8 cells of the lattice across the tile
        float gx = (float)x / ts * f, gy = (float)y / ts * f;
        int ix = (int)gx, iy = (int)gy;
        float fx = gx - ix, fy = gy - iy;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        auto L = [&](int i, int j) { return lat[((j % f) * 3 + o) % G][((i % f) * 5 + o * 3) % G]; };
        float va = U::lerp(L(ix, iy), L(ix + 1, iy), fx), vb = U::lerp(L(ix, iy + 1), L(ix + 1, iy + 1), fx);
        v += a * U::lerp(va, vb, fy); n += a; a *= 0.55f;
      }
      noiseTex[(size_t)y * ts + x] = (uint8_t)std::lround(U::clamp(v / n, 0, 1) * 255);
    }
}

/* ---------- the fields that steer the mix, with a border of one cell ---------- */
enum { F_WET = 0, F_MOSS, F_GREEN, F_DITCH, F_WATER, F_Z, F_N };
static float field[F_N][GH + 2][GW + 2];
static void computeFields(const World& w) {
  for (int y = -1; y <= GH; y++)
    for (int x = -1; x <= GW; x++) {
      const Cell& k = w.c[std::clamp(y, 0, GH - 1)][std::clamp(x, 0, GW - 1)];
      float* f[F_N];
      for (int i = 0; i < F_N; i++) f[i] = &field[i][y + 1][x + 1];
      *f[F_WET] = U::clamp((k.ms - 0.3f) / 0.6f, 0, 1);
      *f[F_MOSS] = k.veg == MOSS ? 0.45f + 0.55f * k.age : k.veg == COTTON || k.veg == SEDGE ? 0.12f : 0;
      *f[F_GREEN] = k.veg == SEDGE || k.veg == COTTON || k.veg == REED ? 1.f : k.veg == HEATHER ? 0.3f : 0;
      *f[F_DITCH] = k.ditch ? 1.f : 0;
      *f[F_WATER] = k.ditch ? U::clamp(k.d / 0.45f, 0, 1) : U::clamp(k.d / 0.18f, 0, 1);
      *f[F_Z] = k.z;
    }
}

// colour grading of the seasons: multiply, and the frost of the winter
struct Grade { float r, g, b, frost; };
static const Grade GRADE[4] = {{1.0f, 1.03f, 0.97f, 0}, {1.05f, 1.0f, 0.9f, 0}, {1.06f, 0.96f, 0.86f, 0}, {0.95f, 0.98f, 1.04f, 1}};

static inline float sstep(float a, float b, float v) { float t = U::clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline void unpack(uint32_t p, float& r, float& g, float& b) { r = (float)((p >> 16) & 255); g = (float)((p >> 8) & 255); b = (float)(p & 255); }

// paint the ground of a rectangle of the map picture (device pixels relative to the map)
static void composite(BLImageData& d, double s, int season, int px0, int py0, int px1, int py1) {
  const float cs = (float)(CELL * s);
  const Grade gr = GRADE[season];
  // the textures are shifted against each other so that their seams never meet
  const int off[TX_N] = {0, ts / 3, ts / 2, ts / 5};
  for (int py = py0; py < py1; py++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)py * d.stride);
    float gy = (py + 0.5f) / cs - 0.5f;
    int iy = (int)std::floor(gy);
    float fy = gy - iy;
    iy = std::clamp(iy, -1, GH - 1);
    int ty = py % ts;
    for (int px = px0; px < px1; px++) {
      float gx = (px + 0.5f) / cs - 0.5f;
      int ix = (int)std::floor(gx);
      float fx = gx - ix;
      ix = std::clamp(ix, -1, GW - 1);
      float v[F_N];
      for (int i = 0; i < F_N; i++) {
        float a = field[i][iy + 1][ix + 1], b = field[i][iy + 1][ix + 2], c = field[i][iy + 2][ix + 1], e = field[i][iy + 2][ix + 2];
        v[i] = (a + (b - a) * fx) + ((c + (e - c) * fx) - (a + (b - a) * fx)) * fy;
      }
      // the slope of the ground: light from the top left
      float z00 = field[F_Z][iy + 1][ix + 1], z10 = field[F_Z][iy + 1][ix + 2], z01 = field[F_Z][iy + 2][ix + 1], z11 = field[F_Z][iy + 2][ix + 2];
      float dzx = U::lerp(z10 - z00, z11 - z01, fy), dzy = U::lerp(z01 - z00, z11 - z10, fx);
      float shade = 1 + U::clamp((dzx + dzy) * 0.9f, -0.18f, 0.18f);
      int tx = px % ts;
      float n = noiseTex[(size_t)ty * ts + tx] / 255.f;
      float n2 = noiseTex[(size_t)((ty + ts / 2) % ts) * ts + (tx + ts / 3) % ts] / 255.f;
      auto T = [&](int i) { return tex[i][(size_t)((ty + off[i]) % ts) * ts + (tx + off[i] * 2) % ts]; };
      float r, g, b, mr, mg, mb;
      unpack(T(TX_DRY), r, g, b);
      // wet peat is darker
      float wv = v[F_WET] * 0.85f;
      r = U::lerp(r, r * 0.55f + 8, wv); g = U::lerp(g, g * 0.52f + 6, wv); b = U::lerp(b, b * 0.5f + 4, wv);
      // peat moss
      float mm = sstep(0.3f, 0.6f, v[F_MOSS] + (n - 0.5f) * 0.45f);
      if (mm > 0) { unpack(T(TX_MOSS), mr, mg, mb); r = U::lerp(r, mr, mm); g = U::lerp(g, mg, mm); b = U::lerp(b, mb, mm); }
      // sedge meadow: a little greener
      float gv = v[F_GREEN] * 0.45f * (1 - mm);
      r = U::lerp(r, r * 0.88f, gv); g = U::lerp(g, g * 1.06f + 6, gv); b = U::lerp(b, b * 0.82f, gv);
      r *= shade; g *= shade; b *= shade;
      // ditches with dark banks
      float dm = sstep(0.42f, 0.6f, v[F_DITCH] + (n2 - 0.5f) * 0.12f);
      float bank = sstep(0.18f, 0.44f, v[F_DITCH]) * (1 - dm);
      float bk = 1 - 0.38f * bank;
      r *= bk; g *= bk; b *= bk;
      if (dm > 0) { unpack(T(TX_MUD), mr, mg, mb); r = U::lerp(r, mr * 0.85f, dm); g = U::lerp(g, mg * 0.85f, dm); b = U::lerp(b, mb * 0.85f, dm); }
      // water, with a dark wet rim
      float wa = sstep(0.1f, 0.45f, v[F_WATER] + (n - 0.5f) * 0.22f);
      if (wa > 0) {
        float ring = wa * (1 - wa) * 4, rk = 1 - 0.22f * ring;
        r *= rk; g *= rk; b *= rk;
        unpack(T(TX_WATER), mr, mg, mb);
        float deep = 0.85f + 0.2f * (1 - v[F_WATER]) - 0.2f * dm;
        // a little of the pale sky in the open water
        float sky = 0.22f * (1 - dm);
        mr = U::lerp(mr, 150, sky) * deep; mg = U::lerp(mg, 170, sky) * deep; mb = U::lerp(mb, 182, sky) * deep;
        if (gr.frost > 0) { mr = U::lerp(mr, 178, 0.55f); mg = U::lerp(mg, 196, 0.55f); mb = U::lerp(mb, 212, 0.55f); }
        float a = wa * 0.94f;
        r = U::lerp(r, mr, a); g = U::lerp(g, mg, a); b = U::lerp(b, mb, a);
      }
      r *= gr.r; g *= gr.g; b *= gr.b;
      if (gr.frost > 0) {
        float f = (0.26f + 0.2f * n) * (1 - wa);
        r = U::lerp(r, 216, f); g = U::lerp(g, 224, f); b = U::lerp(b, 232, f);
      }
      uint32_t R = (uint32_t)U::clamp(r, 0, 255), G2 = (uint32_t)U::clamp(g, 0, 255), B = (uint32_t)U::clamp(b, 0, 255);
      row[px] = 0xFF000000u | R << 16 | G2 << 8 | B;
    }
  }
}

/* ---------- plants: what stands on a cell ---------- */
struct Inst { const char* name; float x, y, h; bool mirror; int tint; float rot; };
enum { TN_NONE = 0, TN_AUTUMN, TN_STRAW, TN_WINTER, TN_DEAD };
static void instances(const World& w, int x, int y, int season, std::vector<Inst>& out) {
  const Cell& k = w.c[y][x];
  uint32_t v = k.var;
  auto j = [&](int sh, float a) { return (((v >> sh) & 255) / 255.f - 0.5f) * 2 * a; };
  float cx = x * CELL + CELL / 2, cy = y * CELL + CELL * 0.72f;
  float g = 0.45f + 0.55f * k.age;
  bool mir = v & 1;
  if (k.ditch) {
    if (k.dam) {
      bool horiz = (x > 0 && w.c[y][x - 1].ditch) || (x < GW - 1 && w.c[y][x + 1].ditch);
      bool vert = (y > 0 && w.c[y - 1][x].ditch) || (y < GH - 1 && w.c[y + 1][x].ditch);
      bool sl = k.outlet && MAPDEF[w.map].sluice;
      // sized by their width across the ditch
      const Sprite& sp = sprite(sl ? "sluice" : "dam");
      float asp = sp.img.w > 0 ? sp.img.h / sp.img.w : 0.35f;
      float across = sl ? 54.f : 50.f;
      if (horiz && !vert) out.push_back({sl ? "sluice" : "dam", cx, y * CELL + CELL / 2, across * asp, false, 0, U::PI / 2});
      else out.push_back({sl ? "sluice" : "dam", cx, y * CELL + CELL * 0.5f + across * asp * 0.5f, across * asp, false, 0, 0});
    } else if (k.outlet && MAPDEF[w.map].sluice) {
      // the open sluice: its gate stands raised beside the ditch
      out.push_back({"sluice", cx + 2, y * CELL + CELL * 0.35f, 26.f, false, 0, 0});
    }
    return;
  }
  int tAut = season == AUTUMN ? TN_AUTUMN : season == WINTER ? TN_STRAW : TN_NONE;
  switch (k.veg) {
    case HEATHER:
      out.push_back({"heather", cx + j(8, 10), cy + j(16, 5), (16 + 9 * ((v >> 20) & 7) / 7.f) * g, mir, season == WINTER ? TN_WINTER : TN_NONE, 0});
      if (v % 4 == 0) out.push_back({"heather", cx + j(24, 10), cy - 10 + j(4, 3), 14 * g, !mir, season == WINTER ? TN_WINTER : TN_NONE, 0});
      break;
    case BIRCH:
      if (season == WINTER) out.push_back({"snag", cx + j(8, 6), cy + 4 + j(16, 3), 66 * g, mir, TN_WINTER, 0});
      else out.push_back({"birch", cx + j(8, 6), cy + 4 + j(16, 3), 74 * g, mir, k.stress > 30 ? TN_STRAW : tAut, 0});
      break;
    case WILLOW: out.push_back({"willow", cx + j(8, 6), cy + 4 + j(16, 3), 46 * g, mir, season == WINTER ? TN_WINTER : tAut, 0}); break;
    case SNAG: out.push_back({"snag", cx + j(8, 6), cy + 4 + j(16, 3), 64, mir, TN_DEAD, 0}); break;
    case SEDGE:
      out.push_back({"sedge", cx + j(8, 9), cy + j(16, 6), (19 + 9 * ((v >> 20) & 7) / 7.f) * g, mir, tAut, 0});
      if (v % 3 == 0) out.push_back({"sedge", cx + 9 + j(24, 5), cy + 7 + j(4, 3), 17 * g, !mir, tAut, 0});
      break;
    case COTTON: {
      const char* nm = season == WINTER || season == AUTUMN ? "sedge" : "cotton";
      out.push_back({nm, cx - 4 + j(8, 7), cy - 3 + j(16, 5), (22 + 8 * ((v >> 20) & 7) / 7.f) * g, mir, tAut, 0});
      if (v % 5 < 2) out.push_back({nm, cx + 9 + j(24, 5), cy + 7 + j(4, 3), 20 * g, !mir, tAut, 0});
      break;
    }
    case MOSS:
      if (k.d > 0.06f) break;
      if (v % 3 == 0) out.push_back({"moss", cx + j(8, 8), cy + j(16, 5), 18 * g, mir, season == WINTER ? TN_WINTER : TN_NONE, 0});
      if (w.species[SUNDEW] && v % 5 == 1) out.push_back({"sundew", cx + j(24, 9), cy - 6 + j(4, 4), 13, mir, TN_NONE, 0});
      break;
    case REED:
      out.push_back({"reed", cx - 7 + j(8, 5), cy - 4 + j(16, 4), 36 * g, mir, tAut, 0});
      if (v % 2) out.push_back({"reed", cx + 9 + j(24, 4), cy + 7 + j(4, 3), 30 * g, !mir, tAut, 0});
      break;
    default: break;
  }
  if (k.veg == NONE && k.stump > 0) out.push_back({"stump", cx + j(8, 6), cy + j(16, 4), 16, mir, TN_NONE, 0});
}

/* ---------- sprites prepared at device size, tinted and turned ---------- */
struct SprDev { BLImage img; double ax = 0, ay = 0; };
static std::map<std::string, SprDev> spr;
static double sprScale = 0;
static const SprDev& sprDev(const Inst& in, double s) {
  if (sprScale != s) { spr.clear(); sprScale = s; }
  const Sprite& src = sprite(in.name);
  int dh = std::max(2, (int)std::lround(in.h * s));
  char key[96];
  std::snprintf(key, sizeof key, "%s|%d|%d|%d|%d", in.name, dh, (int)in.mirror, in.tint, in.rot != 0);
  auto it = spr.find(key);
  if (it != spr.end()) return it->second;
  SprDev d;
  if (!src.img.ok()) return spr[key] = d;
  double k = (double)dh / src.img.h;
  int dw = std::max(2, (int)std::lround(src.img.w * k));
  bool rot = in.rot != 0;
  int W2 = rot ? dh : dw, H2 = rot ? dw : dh;
  d.img.create(W2, H2, BL_FORMAT_PRGB32);
  BLContext g(d.img);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.fill_all(BLRgba32(0));
  g.set_comp_op(BL_COMP_OP_SRC_OVER);
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  if (rot) { g.translate(W2 / 2.0, H2 / 2.0); g.rotate(U::PI / 2); g.translate(-dw / 2.0, -dh / 2.0); }
  if (in.mirror) { g.translate(dw, 0); g.scale(-1, 1); }
  g.blit_image(BLRect(0, 0, dw, dh), src.img.img);
  g.end();
  double ax = (in.mirror ? src.img.w - src.ax : src.ax) * k, ay = src.ay * k;
  if (rot) { d.ax = W2 / 2.0; d.ay = H2 / 2.0; } else { d.ax = ax; d.ay = ay; }
  if (in.tint) {
    // multiply the colours (premultiplied pixels: the factors stay below the alpha)
    static const float TT[5][3] = {{1, 1, 1}, {1.1f, 0.95f, 0.7f}, {1.12f, 1.0f, 0.72f}, {0.95f, 0.93f, 0.92f}, {0.82f, 0.8f, 0.78f}};
    const float* f = TT[in.tint];
    BLImageData id;
    d.img.make_mutable(&id);
    for (int y = 0; y < H2; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)id.pixel_data + (size_t)y * id.stride);
      for (int x = 0; x < W2; x++) {
        uint32_t p = row[x], a = p >> 24;
        if (!a) continue;
        float r = (float)((p >> 16) & 255), gg = (float)((p >> 8) & 255), b = (float)(p & 255);
        if (in.tint == TN_STRAW || in.tint == TN_WINTER || in.tint == TN_DEAD) {
          // dry: take some colour out first
          float l = 0.3f * r + 0.55f * gg + 0.15f * b;
          float k2 = in.tint == TN_STRAW ? 0.55f : 0.7f;
          r = U::lerp(r, l, k2); gg = U::lerp(gg, l, k2); b = U::lerp(b, l, k2);
        }
        uint32_t R = (uint32_t)std::min((float)a, r * f[0]), G2 = (uint32_t)std::min((float)a, gg * f[1]), B = (uint32_t)std::min((float)a, b * f[2]);
        row[x] = a << 24 | R << 16 | G2 << 8 | B;
      }
    }
  }
  return spr[key] = std::move(d);
}

/* ---------- the map picture ---------- */
struct Layer { BLImage img; double scale = 0; int season = -1; int rowsDone = 0; };
static Layer front, back;
static float fadeT = -1;     // cross-fade from the front to the back layer (seasons)
static bool cellDirty[GH][GW];
static int mapW = 0, mapH = 0;

static int cx0(int x, double s) { return (int)std::lround(x * CELL * s); }
static int cy0(int y, double s) { return (int)std::lround(y * CELL * s); }

// paint cells [x0,x1) x [y0,y1) of a layer: ground, then the plants that reach into them
static void paintCells(Layer& L, const World& w, int x0, int y0, int x1, int y1) {
  double s = L.scale;
  int px0 = cx0(x0, s), py0 = cy0(y0, s), px1 = cx0(x1, s), py1 = cy0(y1, s);
  BLImageData d;
  L.img.make_mutable(&d);
  composite(d, s, L.season, px0, py0, px1, py1);
  static std::vector<Inst> list;
  list.clear();
  // plants stand up to two cells above their cell and lean half a cell to the sides
  for (int y = std::max(0, y0 - 1); y < std::min(GH, y1 + 3); y++)
    for (int x = std::max(0, x0 - 1); x < std::min(GW, x1 + 1); x++) instances(w, x, y, L.season, list);
  std::stable_sort(list.begin(), list.end(), [](const Inst& a, const Inst& b) { return a.y < b.y; });
  BLContext g(L.img);
  g.clip_to_rect(BLRectI(px0, py0, px1 - px0, py1 - py0));
  for (auto& in : list) {
    const SprDev& sd = sprDev(in, s);
    if (sd.img.is_empty()) continue;
    g.blit_image(BLPointI((int)std::lround(in.x * s - sd.ax), (int)std::lround(in.y * s - sd.ay)), sd.img);
  }
  g.end();
}

static void build(Layer& L, const World& w, double s, int season) {
  L.scale = s; L.season = season;
  L.img.create(mapW, mapH, BL_FORMAT_PRGB32);
  L.rowsDone = 0;
}

void terrainReset() { front = Layer(); back = Layer(); fadeT = -1; std::memset(cellDirty, 0, sizeof cellDirty); }

static int visualSeason(const World& w) {
  // the picture turns a few seconds before the season ends
  return (int)(std::fmod(w.time + 3, YEAR) / SEASON) % 4;
}

static double lastScale = 0;
void terrainUpdate(const World& wc) {
  World& w = const_cast<World&>(wc);
  double s = lastScale;
  if (s <= 0) { w.dirty.clear(); return; }
  PROF("terrain");
  prepareTextures(s);
  mapW = cx0(GW, s); mapH = cy0(GH, s);
  int season = visualSeason(w);
  computeFields(w);
  if (front.scale != s || front.img.is_empty()) {
    build(front, w, s, season);
    paintCells(front, w, 0, 0, GW, GH);
    front.rowsDone = GH;
    back = Layer(); fadeT = -1;
    w.dirty.clear();
    std::memset(cellDirty, 0, sizeof cellDirty);
    return;
  }
  // a new season: paint it row by row into the back layer, then fade over
  if (season != front.season && back.img.is_empty()) build(back, w, s, season);
  for (int id : w.dirty) {
    int x = id % GW, y = id / GW;
    for (int yy = y - 1; yy <= y + 1; yy++)
      for (int xx = x - 1; xx <= x + 1; xx++)
        if (xx >= 0 && yy >= 0 && xx < GW && yy < GH) cellDirty[yy][xx] = true;
    for (int yy = y - 2; yy < y - 1; yy++)
      for (int xx = x - 1; xx <= x + 1; xx++)
        if (xx >= 0 && yy >= 0 && xx < GW && yy < GH) cellDirty[yy][xx] = true;
  }
  w.dirty.clear();
  auto t0 = std::chrono::steady_clock::now();
  auto spent = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
  if (!back.img.is_empty() && back.rowsDone < GH) {
    paintCells(back, w, 0, back.rowsDone, GW, back.rowsDone + 1);
    back.rowsDone++;
    if (back.rowsDone == GH) fadeT = 0;
  }
  int n = 0;
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      if (!cellDirty[y][x]) continue;
      if (n >= 6 && spent() > 3.0) return;
      cellDirty[y][x] = false;
      paintCells(front, w, x, y, x + 1, y + 1);
      if (!back.img.is_empty() && y < back.rowsDone) paintCells(back, w, x, y, x + 1, y + 1);
      n++;
    }
}

void terrainDraw(Canvas& ctx, const World& w, float t) {
  PROF("terrainDraw");
  double s = ctx.scale();
  lastScale = s;
  terrainUpdate(w);
  if (front.img.is_empty()) return;
  int ox = (int)std::lround(MX * s), oy = (int)std::lround(MY * s);
  ctx.c.save();
  ctx.c.reset_transform();
  ctx.c.blit_image(BLPointI(ox, oy), front.img);
  if (fadeT >= 0 && !back.img.is_empty()) {
    fadeT += (float)Main::drawTime;
    float a = U::clamp(fadeT / 1.6f, 0, 1);
    ctx.c.set_global_alpha(a * a * (3 - 2 * a));
    ctx.c.blit_image(BLPointI(ox, oy), back.img);
    if (a >= 1) { front = std::move(back); back = Layer(); fadeT = -1; }
  }
  ctx.c.restore();
  // little glints on open water
  if (w.season() != WINTER) {
    ctx.save();
    ctx.comp(Comp::Lighter);
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < GW; x++) {
        const Cell& k = w.c[y][x];
        if (k.d < (k.ditch ? 0.3f : 0.12f)) continue;
        float ph = (k.var & 1023) / 1023.f * 40;
        float a = std::sin(t * 0.9f + ph);
        if (a < 0.96f) continue;
        a = (a - 0.96f) / 0.04f;
        float gx = MX + x * CELL + 8 + ((k.var >> 10) & 31), gy = MY + y * CELL + 8 + ((k.var >> 15) & 23);
        ctx.fillStyle(rgba(255, 255, 240, a * 0.55f));
        ctx.beginPath(); ctx.ellipse(gx, gy, 5 * a + 1, 1.2f, 0, 0, U::TAU); ctx.fill();
      }
    ctx.restore();
  }
}

/* ---------- small map pictures for choosing a moor ---------- */
void miniMap(Canvas& ctx, const World& w, float x0, float y0, float cs) {
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      const Cell& k = w.c[y][x];
      Rgb c;
      if (k.ditch) c = k.dam ? Rgb(120, 86, 52) : Rgb(52, 44, 36);
      else if (k.d > 0.12f) c = Rgb(70, 96, 110);
      else {
        float wv = U::clamp((k.ms - 0.3f) / 0.6f, 0, 1);
        c = Rgb((int)U::lerp(150, 92, wv), (int)U::lerp(122, 80, wv), (int)U::lerp(84, 58, wv));
        if (k.veg == MOSS) c = Rgb(128, 150, 60);
        else if (k.veg == BIRCH) c = Rgb(96, 130, 58);
        else if (k.veg == SEDGE || k.veg == COTTON) c = Rgb((c.r + 110) / 2, (c.g + 132) / 2, (c.b + 80) / 2);
        else if (k.veg == HEATHER) c = Rgb((c.r + 132) / 2, (c.g + 96) / 2, (c.b + 118) / 2);
      }
      ctx.fillStyle(rgba(c.r, c.g, c.b, 1));
      ctx.fillRect(x0 + x * cs, y0 + y * cs, cs + 0.3f, cs + 0.3f);
    }
}
}  // namespace Gfx
}  // namespace MM
