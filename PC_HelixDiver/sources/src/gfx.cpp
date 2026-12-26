#include "paths.h"
#include "gfx.h"
#include <cstdio>
#include <fstream>
#include <regex>

std::mt19937 U::rngEngine{std::random_device{}()};
float U::stepK = 1;

std::string U::fmt(double n) {
  long long v = (long long)std::floor(n);
  bool neg = v < 0;
  std::string s = std::to_string(neg ? -v : v), o;
  int c = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++c % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return neg ? "-" + o : o;
}

namespace Gfx {
std::unordered_map<std::string, Img> spr, white, bg;
std::map<std::string, Theme> THEMES;
std::map<std::string, std::vector<Img>> deco;
Img smoke, vignette, vignetteRed;
float bpm = 70;
int loadDone = 0, loadTotal = 0;
static const float W = U::W, H = U::H;

// name -> logical size; the files hold half the logical resolution (one Amiga pixel = 2 logical pixels)
static const std::vector<std::tuple<const char*, int, int>> SPR = {
  {"hull0", 80, 38}, {"hull1", 100, 34}, {"hull2", 104, 54}, {"hull3", 130, 54}, {"fish", 64, 26}, {"dart", 42, 28}, {"jelly", 52, 52},
  {"mine", 50, 48}, {"crab", 74, 40}, {"squid", 72, 34}, {"sub", 118, 84}, {"torp", 40, 14}, {"carrier", 80, 64}, {"drone", 30, 28},
  {"urchin", 62, 62}, {"turret", 62, 42}, {"pod", 34, 28}, {"pod2", 34, 28}, {"p_gem", 16, 30}, {"p_energy", 38, 18}, {"p_power", 38, 18},
  {"p_nova", 38, 18}, {"p_pod", 38, 18}, {"b_missile", 30, 10}, {"b_depth", 18, 18}, {"blood0", 130, 106}, {"blood1", 130, 78}, {"blood2", 126, 130},
  {"blood3", 130, 120}, {"rbc0", 46, 46}, {"rbc1", 46, 40}, {"rbc2", 14, 44}, {"platelet", 40, 30}, {"spore", 26, 26}, {"clotglob", 40, 32},
  {"antibody", 40, 36}, {"clotCore", 132, 128}, {"clotPlate0", 112, 102}, {"clotPlate1", 112, 98}, {"clotPlate2", 112, 94}, {"heart0", 112, 130},
  {"heart1", 92, 130}, {"heart2", 130, 88}, {"heart3", 124, 130}, {"valveH", 130, 208}, {"valveV", 110, 254}, {"h_spark", 30, 28}, {"h_shard", 26, 20},
  {"h_crawler", 74, 44}, {"h_mine", 58, 56}, {"h_shield", 84, 76}, {"h_cyst", 58, 72}, {"h_jelly", 64, 48}, {"h_lancet", 72, 32},
  {"pace_body", 380, 276}, {"pace_shut", 130, 124}, {"pace_open", 140, 110}, {"pace_arm", 200, 40}, {"lung0", 102, 130}, {"lung1", 126, 130},
  {"lung2", 120, 130}, {"lung3", 118, 130}, {"l_mucus", 120, 152}, {"l_bubble", 30, 30}, {"l_tar", 30, 24}, {"l_dust", 16, 14}, {"l_coccus", 30, 20},
  {"l_tarslug", 84, 32}, {"l_puff", 68, 48}, {"l_pollen", 46, 44}, {"l_mite", 64, 44}, {"l_smoke", 86, 52}, {"bel_body", 430, 336},
  {"bel_open", 100, 70}, {"bel_shut", 100, 66}, {"bel_strand", 174, 44}, {"liver0", 114, 130}, {"liver1", 94, 130}, {"liver2", 110, 130},
  {"liver3", 118, 130}, {"w_web", 76, 80}, {"w_bile", 14, 26}, {"w_spiderling", 32, 20}, {"w_stone", 18, 18}, {"v_kupffer", 104, 66},
  {"v_fluke", 74, 38}, {"v_gallstone", 58, 48}, {"v_toxin", 48, 26}, {"v_fat", 72, 72}, {"v_leech", 86, 30}, {"sw_body", 310, 170},
  {"sw_head", 116, 70}, {"sw_leg", 96, 34}, {"sw_knot", 54, 42}, {"gut0", 110, 130}, {"gut1", 112, 130}, {"gut2", 130, 92}, {"gut3", 122, 130},
  {"g_tile", 56, 60}, {"g_core", 110, 100}, {"g_lacto", 26, 22}, {"g_mucus", 34, 22}, {"g_tapehead", 70, 50}, {"g_tapeseg", 52, 30},
  {"g_salmo", 74, 40}, {"g_rota", 50, 48}, {"g_goblet", 64, 70}, {"g_spore", 50, 34}, {"bio_mound", 516, 220}, {"bio_tendril", 208, 60},
  {"bio_pod", 120, 80}, {"bio_spire", 60, 92}, {"lymph0", 108, 130}, {"lymph1", 118, 130}, {"lymph2", 120, 130}, {"lymph3", 130, 122},
  {"y_hist", 26, 26}, {"y_comp", 40, 40}, {"y_perf", 32, 10}, {"y_net", 90, 64}, {"y_tcell", 60, 40}, {"y_bcell", 90, 62}, {"y_dendrite", 90, 76},
  {"y_nk", 56, 38}, {"y_mast", 64, 48}, {"y_neutro", 60, 52}, {"tri_t", 170, 118}, {"tri_b", 170, 134}, {"tri_m", 180, 100}, {"tri_shield", 170, 164},
  {"marrow0", 102, 130}, {"marrow1", 130, 126}, {"marrow2", 118, 130}, {"marrow3", 130, 118}, {"m_strut", 70, 134}, {"m_splinter", 32, 12},
  {"m_disc", 28, 22}, {"m_slag", 16, 24}, {"m_stem", 44, 42}, {"m_soldier", 64, 42}, {"m_osteo", 84, 46}, {"m_mega", 100, 72}, {"m_launcher", 60, 46},
  {"m_chrome", 48, 34}, {"forge_body", 450, 220}, {"forge_core", 110, 106}, {"forge_vent", 90, 38}, {"forge_tube", 130, 44}, {"brain0", 116, 130},
  {"brain1", 118, 130}, {"brain2", 112, 130}, {"brain3", 110, 130}, {"n_glitch", 28, 26}, {"n_vesicle", 24, 24}, {"n_spark", 28, 22},
  {"n_code", 16, 26}, {"n_astro", 90, 66}, {"n_synapse", 60, 60}, {"n_corrupt", 60, 56}, {"n_microglia", 60, 38}, {"n_prion", 60, 46},
  {"n_wasp", 34, 24}, {"tx_array", 380, 412}, {"tx_node", 80, 62}, {"tx_eye", 110, 68}, {"tx_cable", 142, 60}, {"polyp0", 140, 126},
  {"polyp1", 140, 126}, {"polyp2", 140, 126}, {"clotMass", 430, 760}, {"logo", 680, 128},
};
static const std::map<std::string, std::array<int, 2>> BGSIZE = {
  {"bloodFar", {1120, 720}}, {"bloodMid", {1096, 720}}, {"heartFar", {1120, 720}}, {"heartMid", {1096, 720}}, {"lungFar", {1120, 720}}, {"lungMid", {1096, 720}}, {"liverFar", {1120, 720}}, {"liverMid", {1096, 720}}, {"gutFar", {1120, 720}}, {"gutMid", {1096, 720}}, {"lymphFar", {1120, 720}}, {"lymphMid", {1096, 720}}, {"marrowFar", {1120, 720}}, {"marrowMid", {1096, 720}}, {"brainFar", {1120, 720}}, {"brainMid", {1096, 720}}, {"title", {1280, 720}}, {"end1", {1280, 720}}, {"end2", {1280, 720}}, {"end3", {1280, 720}}, {"shop", {1280, 720}}, {"bloodTex", {256, 256}}, {"heartTex", {256, 256}}, {"lungTex", {256, 256}}, {"liverTex", {256, 256}}, {"gutTex", {256, 256}}, {"lymphTex", {256, 256}}, {"marrowTex", {256, 256}}, {"brainTex", {256, 256}}
};

static std::string dataDir;
static bool loadPng(const std::string& path, Img& out, float w, float h, bool pix) {
  BLImage im;
  if (im.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing %s\n", path.c_str()); return false; }
  if (im.format() != BL_FORMAT_PRGB32) im.convert(BL_FORMAT_PRGB32);
  out.img = im; out.w = w; out.h = h; out.pix = pix;
  return true;
}

// white silhouette for hit flashes (source-atop with white)
static Img whiteOf(const Img& c) {
  Img w;
  w.w = c.w; w.h = c.h; w.pix = c.pix;
  w.img.create(c.pw(), c.ph(), BL_FORMAT_PRGB32);
  BLImageData s, d;
  c.img.get_data(&s);
  w.img.make_mutable(&d);
  for (int y = 0; y < c.ph(); y++) {
    const uint32_t* a = (const uint32_t*)((const uint8_t*)s.pixel_data + (size_t)y * s.stride);
    uint32_t* b = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    for (int x = 0; x < c.pw(); x++) { uint32_t al = a[x] >> 24; b[x] = (al << 24) | (al << 16) | (al << 8) | al; }
  }
  return w;
}
// a copy with something painted over it where it is opaque (canvas: source-atop)
static Img atop(const Img& src, const std::function<void(BLContext&, int, int)>& paint) {
  Img o = src;
  o.img = BLImage(src.pw(), src.ph(), BL_FORMAT_PRGB32);
  o.dropScaled();
  BLContext g(o.img);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.blit_image(BLPointI(0, 0), src.img);
  g.set_comp_op(BL_COMP_OP_SRC_ATOP);
  paint(g, src.pw(), src.ph());
  g.end();
  return o;
}

void setHull(int i) {
  std::string k = "hull" + std::to_string(i);
  if (spr.count(k)) { spr["ship"] = spr[k]; white["ship"] = white[k]; }
}

bool init(const std::string& dir) {
  dataDir = dir;
  // themes of the body (the sister games' ocean themes are not used here)
  struct TD { const char* key; Rgb edge, plank; int seed; bool beat; const char* speck; std::map<std::string, std::string> map; const char* haze; };
  const std::vector<TD> TH = {
    {"blood", Rgb(255, 140, 150), Rgb(255, 190, 190), 3, true, "blood", {}, "rgba(30,0,6,0.4)"},
    {"heart", Rgb(255, 130, 150), Rgb(255, 190, 200), 4, true, "blood", {}, "rgba(30,0,12,0.42)"},
    {"lung", Rgb(255, 210, 235), Rgb(240, 230, 255), 6, false, "air", {{"rbc0", "l_bubble"}, {"rbc1", "l_bubble"}, {"rbc2", "l_dust"}, {"platelet", "l_dust"}}, "rgba(36,14,54,0.5)"},
    {"liver", Rgb(235, 205, 120), Rgb(230, 220, 150), 8, false, "bile", {{"platelet", "w_bile"}}, "rgba(26,14,0,0.42)"},
    {"gut", Rgb(255, 190, 170), Rgb(255, 220, 200), 5, false, "bile", {{"rbc0", "l_dust"}, {"rbc1", "l_dust"}, {"rbc2", "l_dust"}, {"platelet", "l_dust"}}, "rgba(50,10,10,0.5)"},
    {"lymph", Rgb(240, 225, 255), Rgb(245, 240, 255), 7, false, "lymph", {{"rbc0", "y_comp"}, {"rbc1", "y_comp"}, {"rbc2", "l_dust"}, {"platelet", "l_dust"}}, "rgba(30,20,60,0.55)"},
    {"marrow", Rgb(245, 225, 200), Rgb(255, 220, 200), 9, true, "blood", {}, "rgba(30,4,4,0.58)"},
    {"brain", Rgb(200, 190, 255), Rgb(220, 220, 255), 11, false, "air", {{"rbc0", "l_dust"}, {"rbc1", "l_dust"}, {"rbc2", "n_spark"}, {"platelet", "l_dust"}}, "rgba(10,6,30,0.45)"},
  };
  for (auto& t : TH) {
    Theme th;
    th.key = t.key; th.deco = t.key; th.edge = t.edge; th.plank = t.plank; th.seed = t.seed; th.cells = true; th.beat = t.beat; th.embed = true;
    th.speck = t.speck; th.cellMap = t.map; th.haze = css(t.haze);
    THEMES[t.key] = th;
  }
  loadTotal = (int)SPR.size() + 8;
  const std::regex decoRe("^(blood|heart|lung|liver|gut|lymph|marrow|brain)(\\d)$");
  for (auto& [k, w, h] : SPR) {
    Img im;
    loadDone++;
    if (!loadPng(dir + "/spr/" + k + ".png", im, (float)w, (float)h, true)) continue;
    std::cmatch m;
    if (std::regex_match(k, m, decoRe)) {
      // growths of the vessel wall: graded into the wall's light – darker and redder towards the root
      Img d = atop(im, [](BLContext& g, int pw, int ph) {
        g.fill_rect(BLRect(0, 0, pw, ph), css("rgba(70,8,22,0.22)"));
        Grad gr = linear(0, 0, 0, ph);
        gr.stop(0, "rgba(40,0,10,0)").stop(0.55, "rgba(40,0,10,0.1)").stop(1, "rgba(30,0,8,0.75)");
        g.fill_rect(BLRect(0, 0, pw, ph), gr.g);
      });
      auto& v = deco[m[1].str()];
      size_t i = (size_t)std::stoi(m[2].str());
      if (v.size() <= i) v.resize(i + 1);
      v[i] = d;
      continue;
    }
    spr[k] = im;
    white[k] = whiteOf(im);
  }
  for (auto& [k, v] : deco) v.erase(std::remove_if(v.begin(), v.end(), [](const Img& i) { return !i.ok(); }), v.end());
  // sprites drawn by code in the original, exported at texture resolution, and the smoke and vignettes
  std::ifstream idx(osPath(dir + "/gen/index.txt"));
  std::string kind, name;
  float w, h;
  while (idx >> kind >> name >> w >> h) {
    Img im;
    if (kind == "spr") {
      if (loadPng(dir + "/gen/spr_" + name + ".png", im, w, h, false)) { spr[name] = im; white[name] = whiteOf(im); }
    } else if (kind == "misc") {
      if (!loadPng(dir + "/gen/" + name + ".png", im, w, h, false)) continue;
      if (name == "smoke") smoke = im; else if (name == "vignette") vignette = im; else if (name == "vignetteRed") vignetteRed = im;
    }
    loadDone++;
  }
  setHull(1);
  return !spr.empty();
}

/* ---------- the layers of a theme, loaded lazily; only the two used last stay in memory ---------- */
static std::map<std::string, Layers> layerMap;
static uint64_t layerClock = 0;
Layers& layers(const std::string& key) {
  Layers& L = layerMap[key];
  L.used = ++layerClock;
  if (L.loaded) return L;
  L.loaded = true;
  auto th = THEMES.find(key);
  BLRgba32 haze = th != THEMES.end() ? th->second.haze : BLRgba32(0);
  // the haze between the middle layer and the playfield is baked into both layers (as in the original)
  for (int part = 0; part < 2; part++) {
    std::string k = key + (part ? "Mid" : "Far");
    auto sz = BGSIZE.find(k);
    if (sz == BGSIZE.end()) continue;
    Img im;
    if (!loadPng(dataDir + "/bg/" + k + ".png", im, (float)sz->second[0], (float)sz->second[1], true)) continue;
    Img b = atop(im, [haze](BLContext& g, int pw, int ph) { g.fill_rect(BLRect(0, 0, pw, ph), haze); });
    (part ? L.mid : L.far) = b;
  }
  // rock texture: 256 x 720 tiles, getting darker away from the edge (floor: downwards, ceiling: upwards)
  Img tex;
  if (loadPng(dataDir + "/bg/" + key + "Tex.png", tex, 256, 256, true)) {
    for (int down = 1; down >= 0; down--) {
      Img t;
      t.w = 256; t.h = H; t.pix = true;
      t.img.create(256, (int)H, BL_FORMAT_PRGB32);
      BLContext g(t.img);
      g.clear_all();
      g.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
      for (int y = 0; y < H; y += 256) g.blit_image(BLRect(0, y, 256, 256), tex.img);
      Grad gr = down ? linear(0, H * 0.62, 0, H) : linear(0, H * 0.38, 0, 0);
      gr.stop(0, "rgba(0,0,0,0)").stop(0.35, "rgba(0,0,0,0.25)").stop(1, "rgba(0,0,0,0.6)");
      g.fill_rect(BLRect(0, 0, 256, H), gr.g);
      g.end();
      (down ? L.patFloor : L.patCeil) = t;
    }
  }
  int n = 0;
  for (auto& [k, l] : layerMap) if (l.loaded) n++;
  while (n > 2) {
    Layers* old = nullptr;
    for (auto& [k, l] : layerMap) if (l.loaded && (!old || l.used < old->used)) old = &l;
    *old = Layers();
    n--;
  }
  return L;
}

static std::map<std::string, Img> pictures;
const Img* picture(const std::string& key) {
  auto it = pictures.find(key);
  if (it != pictures.end()) return it->second.ok() ? &it->second : nullptr;
  Img im;
  loadPng(dataDir + "/bg/" + key + ".png", im, W, H, true);
  // the ending's pictures are only needed once: keep at most the title, the shop and one more
  if (pictures.size() > 3) for (auto i = pictures.begin(); i != pictures.end();) { if (i->first != "title" && i->first != "shop") i = pictures.erase(i); else ++i; }
  return pictures.emplace(key, im).first->second.ok() ? &pictures[key] : nullptr;
}

float beat(float t) {
  float BEAT = 60 / bpm, ph = std::fmod(std::fmod(t, BEAT) + BEAT, BEAT);
  auto k = [&](float c, float w) { return ph < c ? 0.f : std::exp(-(ph - c) / w) * std::min(1.f, (ph - c) / 0.035f); };
  return std::min(1.f, k(0, 0.09f) + 0.6f * k(0.27f, 0.08f));
}

/* ---------- glow sprites ---------- */
static std::unordered_map<int, Img> glowCache;
const Img& glow(Rgb c, bool hot) {
  int key = c.key() | (hot ? 1 << 24 : 0);
  auto it = glowCache.find(key);
  if (it != glowCache.end()) return it->second;
  Img im;
  im.w = im.h = 64;
  im.img.create(64, 64, BL_FORMAT_PRGB32);
  BLContext g(im.img);
  g.clear_all();
  Grad gr = radial(32, 32, 0, 32, 32, 32);
  if (hot) gr.stop(0, BLRgba32(255, 255, 255, 255)).stop(0.14, rgba(c, 1)).stop(0.42, rgba(c, 0.35f)).stop(1, rgba(c, 0));
  else gr.stop(0, rgba(c, 1)).stop(0.22, rgba(c, 0.7f)).stop(0.55, rgba(c, 0.2f)).stop(1, rgba(c, 0));
  g.set_fill_style(gr.g);
  g.fill_rect(BLRect(0, 0, 64, 64));
  g.end();
  return glowCache.emplace(key, im).first->second;
}

bool has(const std::string& key) { auto it = spr.find(key); return it != spr.end() && it->second.pix; }
const Img* get(const std::string& key, bool wh) {
  auto& m = wh ? white : spr;
  auto it = m.find(key);
  return it == m.end() ? nullptr : &it->second;
}
// darker copy of a sprite (made once)
static std::map<std::string, Img> darkCache;
const Img* dark(const std::string& key, float a) {
  auto it = darkCache.find(key);
  if (it != darkCache.end()) return &it->second;
  const Img* s = get(key);
  if (!s) return nullptr;
  Img d = atop(*s, [a](BLContext& g, int pw, int ph) { g.fill_rect(BLRect(0, 0, pw, ph), BLRgba32(0, 0, 0, (uint32_t)std::lround(a * 255))); });
  return &(darkCache[key] = d);
}

void draw(Canvas& ctx, const std::string& key, float x, float y, float rot, float scale, bool wh, float alpha) {
  const Img* c = get(key, wh);
  if (!c) return;
  float w = c->w * scale, h = c->h * scale;
  if (alpha != 1) ctx.globalAlpha(alpha);
  if (c->pix) ctx.smoothing(false);
  if (rot != 0) { ctx.save(); ctx.translate(x, y); ctx.rotate(rot); ctx.drawImage(*c, -w / 2, -h / 2, w, h); ctx.restore(); }
  else ctx.drawImage(*c, x - w / 2, y - h / 2, w, h);
  if (c->pix) ctx.smoothing(true);
  if (alpha != 1) ctx.globalAlpha(1);
}

bool drawAt(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale, bool wh, float rot, bool flipX) {
  const Img* c = get(key, wh);
  if (!c) return false;
  float w = c->w * scale, h = c->h * scale;
  ctx.save(); ctx.translate(x, y); if (rot != 0) ctx.rotate(rot); if (flipX) ctx.scale(-1, 1);
  if (c->pix) ctx.smoothing(false);
  ctx.drawImage(*c, -ax * w, -ay * h, w, h);
  ctx.restore();
  return true;
}

void boss(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale, float flash, float rot) {
  drawAt(ctx, key, x, y, ax, ay, scale, false, rot);
  if (flash > 0) { ctx.globalAlpha(0.22); drawAt(ctx, key, x, y, ax, ay, scale, true, rot); ctx.globalAlpha(1); }
}

void segment(Canvas& ctx, const std::string& key, float x1, float y1, float x2, float y2, float thick, float a0, float a1, float flash, bool dk) {
  const Img* c = dk ? dark(key) : get(key);
  if (!c) return;
  float len = std::hypot(x2 - x1, y2 - y1), w = len / (a1 - a0);
  ctx.save(); ctx.translate(x1, y1); ctx.rotate(std::atan2(y2 - y1, x2 - x1));
  ctx.smoothing(false);
  ctx.drawImage(*c, -a0 * w, -thick / 2, w, thick);
  if (flash > 0) { ctx.globalAlpha(0.22); ctx.drawImage(*get(key, true), -a0 * w, -thick / 2, w, thick); }
  ctx.restore();
}

void glowAt(Canvas& ctx, Rgb rgb, float x, float y, float r, float a, bool hot) {
  ctx.globalAlpha(a);
  ctx.drawImage(glow(rgb, hot), x - r, y - r, r * 2, r * 2);
  ctx.globalAlpha(1);
}

/* ---------- drifting cells: a layer between the middle layer and the playfield, and a few big blurred ones in front ---------- */
struct Cell { float x, y, z; std::string k; float r, vr, p; };
static std::vector<Cell> CELLS, FRONT;
struct Plank { float x, y, z, s, p; };
static std::vector<Plank> plankton;
static void initCells() {
  if (!CELLS.empty()) return;
  for (int i = 0; i < 34; i++) {
    Cell c;
    c.x = U::random() * (W + 200); c.y = U::random() * H; c.z = 0.32f + U::random() * 0.4f;
    c.k = U::random() < 0.08f ? "platelet" : "rbc" + std::to_string(U::random() < 0.6f ? 0 : U::random() < 0.6f ? 1 : 2);
    c.r = U::random() * U::TAU; c.vr = (U::random() - 0.5f) * 0.8f; c.p = U::random() * U::TAU;
    CELLS.push_back(c);
  }
  std::sort(CELLS.begin(), CELLS.end(), [](const Cell& a, const Cell& b) { return a.z < b.z; });
  for (int i = 0; i < 4; i++) {
    Cell c;
    c.x = i * (W + 600) / 4 + U::random() * 200; c.y = U::random() * H; c.z = 1.5f + U::random() * 0.5f;
    c.k = "rbc" + std::to_string(i % 2); c.r = U::random() * U::TAU; c.vr = (U::random() - 0.5f) * 0.4f; c.p = U::random() * U::TAU;
    FRONT.push_back(c);
  }
  for (int i = 0; i < 150; i++) plankton.push_back({U::random() * W, U::random() * H, 0.15f + U::random() * 0.9f, 0.6f + U::random() * 1.6f, U::random() * U::TAU});
}
static float pmod(float a, float m) { return std::fmod(std::fmod(a, m) + m, m); }
static void drawCells(Canvas& ctx, const Theme& th, const std::vector<Cell>& list, float camX, float t, float alpha, float span, bool smooth) {
  float bt = beat(t);
  for (auto& c : list) {
    auto mi = th.cellMap.find(c.k);
    const Img* im = get(mi != th.cellMap.end() ? mi->second : c.k);
    if (!im) continue;
    // the plasma flows towards the player; each heartbeat pushes it on a little
    float x = pmod(c.x - camX * c.z - t * 55 * c.z - bt * 6 * c.z, span) - 100;
    float y = c.y + std::sin(t * 0.6f + c.p) * 14 * c.z;
    float sc = c.z * (smooth ? 1 : 1.25f);
    ctx.globalAlpha(alpha * (smooth ? 1 : 0.35f + c.z * 0.8f));
    ctx.smoothing(smooth);
    ctx.save(); ctx.translate(x, y); ctx.rotate(c.r + t * c.vr);
    ctx.drawImage(*im, -im->w * sc / 2, -im->h * sc / 2, im->w * sc, im->h * sc);
    ctx.restore();
  }
  ctx.globalAlpha(1); ctx.smoothing(true);
}
static void drawPlankton(Canvas& ctx, const Theme& th, float camX, float t) {
  ctx.fillStyle(rgba(th.plank, 0.55f));
  for (auto& p : plankton) {
    float x = pmod(p.x - camX * p.z * 0.6f - t * 8 * p.z, W);
    float y = std::fmod(p.y + std::sin(t * 0.8f + p.p) * 8 - t * 6 * p.z + H * 10, H);
    ctx.globalAlpha(0.25f + p.z * 0.55f);
    float s = 2 + (p.z > 0.7f ? 2 : 0);
    ctx.fillRect(std::round(x / 2) * 2, std::round(y / 2) * 2, s, s);
  }
  ctx.globalAlpha(1);
}

// a bitmap layer that repeats horizontally, moving with the parallax factor par
static void tileLayer(Canvas& ctx, const Img& im, float camX, float par) {
  float w = im.w * (H / im.h);
  float x = -std::fmod(camX * par, w);
  if (x > 0) x -= w;
  ctx.smoothing(false);
  for (; x < W; x += w) ctx.drawImage(im, std::floor(x), 0, std::ceil(w) + 1, H);
  ctx.smoothing(true);
}
void drawBackground(Canvas& ctx, const Theme& th, float camX, float t) {
  initCells();
  Layers& L = layers(th.key);
  if (L.far.ok()) tileLayer(ctx, L.far, camX, 0.06f);
  if (L.mid.ok()) tileLayer(ctx, L.mid, camX, 0.24f);
  if (th.cells) drawCells(ctx, th, CELLS, camX, t, 0.8f, W + 200, false);
  drawPlankton(ctx, th, camX, t);
}

// decorations of one side; "sink" buries their foot in the wall (the wall is drawn over it afterwards)
static void drawDecos(Canvas& ctx, const Theme& th, float camX, const std::function<float(float)>& fn, bool fl, float sink) {
  auto it = deco.find(th.deco);
  if (it == deco.end() || it->second.empty()) return;
  const auto& decos = it->second;
  const float sp = 120;
  int seed = th.seed * 11 + (fl ? 0 : 5);
  for (int i = (int)std::floor((camX - 120) / sp); i <= (camX + W + 120) / sp; i++) {
    float h = U::hash(i, seed);
    if (h > (fl ? 0.6f : 0.35f)) continue;
    float wx = i * sp + U::hash(i, seed + 1) * 60, x = wx - camX;
    const Img& d = decos[(size_t)std::floor(U::hash(i, seed + 2) * decos.size()) % decos.size()];
    float sc = 0.6f + U::hash(i, seed + 3) * 0.45f;
    float w = d.w * sc, hh = d.h * sc;
    // the whole foot sits in the rock: on a slope, take the deepest point of the edge under it
    float y = fn(wx);
    for (float s = -w * 0.36f; s <= w * 0.36f; s += 4) { float v = fn(wx + s); y = fl ? std::max(y, v) : std::min(y, v); }
    float dy = sink != 0 ? hh * sink : 6;
    ctx.smoothing(false);
    if (fl) ctx.drawImage(d, x - w / 2, y - hh + dy, w, hh);
    else { ctx.save(); ctx.translate(x, y - dy); ctx.scale(1, -1); ctx.drawImage(d, -w / 2, -hh, w, hh); ctx.restore(); }
    ctx.smoothing(true);
  }
}

void drawTerrain(Canvas& ctx, const Theme& th, float camX, const Terr& terr, float t, const std::function<void(Canvas&)>& under) {
  // inside the body the growths and rooted creatures come out of the wall: drawn first, the wall covers their roots
  if (th.embed) {
    if (terr.floor) drawDecos(ctx, th, camX, terr.floor, true, 0.3f);
    if (terr.ceil) drawDecos(ctx, th, camX, terr.ceil, false, 0.3f);
    if (under) under(ctx);
  }
  Layers& L = layers(th.key);
  static std::vector<float> pts;
  for (int side = 0; side < 2; side++) {
    const auto& fn = side == 0 ? terr.floor : terr.ceil;
    if (!fn) continue;
    bool fl = side == 0;
    pts.clear();
    for (float x = -12; x <= W + 12; x += 8) { pts.push_back(x); pts.push_back(fn(camX + x)); }
    ctx.beginPath(); ctx.moveTo(-12, fl ? H + 10 : -10);
    for (size_t i = 0; i < pts.size(); i += 2) ctx.lineTo(pts[i], pts[i + 1]);
    ctx.lineTo(W + 12, fl ? H + 10 : -10); ctx.closePath();
    // bitmap rock: the texture moves with the terrain
    const Img& pt = fl ? L.patFloor : L.patCeil;
    if (pt.ok()) {
      BLPattern pat(pt.img, BL_EXTEND_MODE_REPEAT, BLMatrix2D::make_translation(-std::round(std::fmod(camX, 256.f)), 0));
      ctx.save();
      ctx.smoothing(false);
      ctx.fillStyle(pat); ctx.fill();
      ctx.restore();
    }
    // edge: a soft fleshy lip, a light line and a glow
    ctx.beginPath(); ctx.moveTo(pts[0], pts[1]);
    for (size_t i = 2; i < pts.size(); i += 2) ctx.lineTo(pts[i], pts[i + 1]);
    ctx.strokeStyle("rgba(60,4,16,0.45)"); ctx.lineWidth(10); ctx.stroke();
    ctx.strokeStyle("rgba(150,50,70,0.5)"); ctx.lineWidth(4); ctx.stroke();
    ctx.strokeStyle(rgba(th.edge, 0.7f)); ctx.lineWidth(2); ctx.stroke();
    ctx.comp(Comp::Lighter);
    ctx.strokeStyle(rgba(th.edge, th.beat ? 0.08f + 0.2f * beat(t) : 0.1f)); ctx.lineWidth(th.beat ? 12 : 9); ctx.stroke();
    ctx.comp(Comp::SourceOver);
  }
}

void drawOverlay(Canvas& ctx, const Theme& th, float camX, float t) {
  initCells();
  if (th.cells) drawCells(ctx, th, FRONT, camX, t, 0.22f, W + 600, true);
  ctx.drawImage(vignette, 0, 0, W, H);
  if (th.beat) { ctx.globalAlpha(0.1f + 0.35f * beat(t)); ctx.drawImage(vignetteRed, 0, 0, W, H); ctx.globalAlpha(1); }
}
}  // namespace Gfx

/* ---------- particles ---------- */
namespace Fx {
std::vector<P> list;
float shake = 0, flash = 0;
Rgb flashRGB(255, 255, 255);
std::string speck = "blood";
static const std::vector<Rgb> FIRE = {Rgb(255, 250, 215), Rgb(255, 214, 110), Rgb(255, 150, 50), Rgb(255, 96, 30), Rgb(220, 50, 20)};
static const std::vector<Rgb> FIRE3 = {Rgb(255, 250, 215), Rgb(255, 214, 110), Rgb(255, 150, 50)};

void clear() { list.clear(); shake = 0; flash = 0; }
void add(P p) {
  if (list.size() >= MAX) return;
  p.max = p.life;
  list.push_back(std::move(p));
}
void glow(float x, float y, float size, float size2, Rgb rgb, float life, bool hot, float a, float vx, float vy, float drag) {
  P p; p.k = GLOW; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.size = size; p.size2 = size2; p.rgb = rgb; p.life = life; p.hot = hot; p.a = a; p.drag = drag;
  add(p);
}
void bubble(float x, float y, float vx, float vy, float r, float life, float drag, float ph) {
  P p; p.k = BUBBLE; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.r = r; p.life = life; p.drag = drag; p.p = ph;
  add(p);
}
void smokePuff(float x, float y, float vx, float vy, float size, float size2, float life, float drag) {
  P p; p.k = SMOKE; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.size = size; p.size2 = size2; p.life = life; p.drag = drag;
  add(p);
}
void ring(float x, float y, float size, float size2, float life, Rgb rgb, float w) {
  P p; p.k = RING; p.x = x; p.y = y; p.size = size; p.size2 = size2; p.life = life; p.rgb = rgb; p.w = w;
  add(p);
}
void spark(float x, float y, float vx, float vy, float life, float drag, Rgb rgb, float w) {
  P p; p.k = SPARK; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.life = life; p.drag = drag; p.rgb = rgb; p.w = w;
  add(p);
}

void explode(float x, float y, float size, ExplodeOpt o) {
  int n = std::min(40, 6 + (int)std::floor(size * 0.5f));
  glow(x, y, size * 2.2f, size * 3.2f, Rgb(255, 255, 240), 0.16f, true);
  glow(x, y, std::min(170.f, size * 5), std::min(210.f, size * 6), o.tint ? o.rgb : Rgb(255, 170, 90), 0.35f, false, 0.35f);
  for (int i = 0; i < n * 0.6f; i++) {
    float a = U::rand(U::TAU), sp = U::rand(0.2f, 1) * size * 3.2f;
    float s1 = U::rand(0.35f, 0.8f) * size, s2 = U::rand(0.9f, 1.6f) * size;
    Rgb c = o.tint && U::random() < 0.5f ? o.rgb : U::pick(FIRE);
    float life = U::rand(0.35f, 0.9f);
    bool hot = U::random() < 0.4f;
    glow(x + std::cos(a) * size * 0.2f, y + std::sin(a) * size * 0.2f, s1, s2, c, life, hot, 1, std::cos(a) * sp, std::sin(a) * sp, 3.2f);
  }
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), sp = U::rand(5, 15) * std::min(size, 50.f);
    spark(x, y, std::cos(a) * sp, std::sin(a) * sp, U::rand(0.25f, 0.6f), 4, U::pick(FIRE3), U::rand(1.2f, 2.6f));
  }
  if (size > 14) {
    for (int i = 0; i < std::min(9.f, size / 6); i++) {
      float a = U::rand(U::TAU), sp = U::rand(80, 260) * std::min(2.f, size / 40 + 0.5f);
      P p; p.k = DEBRIS; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp - 60; p.life = U::rand(1, 2.2f); p.drag = 1.2f; p.g = 140;
      p.rot = U::rand(U::TAU); p.vr = U::rand(-9, 9); p.s = U::rand(2.5f, 6) * std::min(2.f, size / 30 + 0.6f); p.st = 0;
      add(p);
    }
  }
  for (int i = 0; i < n * 0.45f; i++) {
    float a = U::rand(U::TAU), sp = U::rand(10, 60);
    P p; p.k = SMOKE; p.x = x + U::rand(-size, size) * 0.4f; p.y = y + U::rand(-size, size) * 0.4f; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp - 25;
    p.size = size * U::rand(0.5f, 0.8f); p.size2 = size * U::rand(1.6f, 2.6f); p.life = U::rand(0.9f, 1.8f); p.drag = 1.5f; p.delay = 0.08f;
    add(p);
  }
  for (int i = 0; i < n * 0.7f; i++) {
    float a = U::rand(U::TAU), sp = U::rand(20, 160) * std::min(2.f, size / 30 + 0.4f);
    bubble(x + U::rand(-size, size) * 0.3f, y + U::rand(-size, size) * 0.3f, std::cos(a) * sp, std::sin(a) * sp, U::rand(1.5f, 5) * (size > 50 ? 1.6f : 1), U::rand(1, 2.6f), 2.2f, U::rand(U::TAU));
  }
  ring(x, y, size * 0.3f, size * 3.6f, 0.5f, Rgb(200, 240, 255), std::max(2.f, size * 0.12f));
  if (size > 40) ring(x, y, size * 0.2f, size * 6, 0.9f, Rgb(255, 200, 140), size * 0.08f);
  if (o.shake) shake = std::max(shake, std::min(28.f, size * 0.16f));
  if (size > 45) { flash = std::max(flash, std::min(0.55f, size / 320)); flashRGB = Rgb(255, 240, 220); }
}

void hitSpark(float x, float y, Rgb rgb, int n) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), sp = U::rand(150, 420);
    spark(x, y, std::cos(a) * sp, std::sin(a) * sp, U::rand(0.1f, 0.25f), 6, rgb, 1.5f);
  }
  glow(x, y, 10, 18, rgb, 0.1f, true);
}
void bubbles(float x, float y, int n, float spread) {
  for (int i = 0; i < n; i++) bubble(x + U::rand(-spread, spread), y + U::rand(-spread, spread), U::rand(-20, 20), U::rand(-30, 10), U::rand(1, 3), U::rand(0.6f, 1.4f), 2, U::rand(U::TAU));
}
void text(float x, float y, const std::string& s, Rgb rgb, float size) {
  P p; p.k = TEXT; p.x = x; p.y = y; p.vy = -50; p.life = 0.9f; p.text = s; p.rgb = rgb; p.tsize = size; p.drag = 1.5f;
  add(p);
}

void update(float dt) {
  auto& L = list;
  bool air = speck == "air";
  for (int i = (int)L.size() - 1; i >= 0; i--) {
    if (i >= (int)L.size()) continue;
    P& p = L[i];
    if (p.delay > 0) { p.delay -= dt; continue; }
    p.life -= dt;
    if (p.life <= 0) { L[i] = std::move(L.back()); L.pop_back(); continue; }
    if (p.drag != 0) { float d = std::max(0.f, 1 - p.drag * dt); p.vx *= d; p.vy *= d; }
    if (p.g != 0) p.vy += p.g * dt;
    if (p.k == BUBBLE) {
      if (air) { p.vy -= 90 * dt; p.x += std::sin(p.life * 9 + p.p) * 20 * dt; }
      else { p.vx -= 40 * dt; p.y += std::sin(p.life * 7 + p.p) * 10 * dt; }
    } else if (p.k == SMOKE) p.vy -= 15 * dt;
    p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.k == DEBRIS) {
      p.rot += p.vr * dt;
      p.st -= dt;
      if (p.st <= 0 && p.life > 0.3f) {
        p.st = 0.09f;
        float px = p.x, py = p.y, ps = p.s;
        smokePuff(px, py, 0, -10, ps * 1.3f, ps * 3.5f, 0.6f, 1);  // may reallocate: p is not used after this
        if (U::random() < 0.4f) glow(px, py, ps * 1.6f, ps * 0.6f, Rgb(255, 140, 50), 0.2f);
      }
    }
  }
  shake = std::max(0.f, shake - dt * 40);
  flash = std::max(0.f, flash - dt * 1.6f);
}

// a speck of a burst (pre-drawn per radius): a drop with a light rim and a highlight, or an air bubble
static std::map<std::string, Img> bubbleCache;
static const Img& bubbleImg(int r) {
  std::string key = speck + std::to_string(r);
  auto it = bubbleCache.find(key);
  if (it != bubbleCache.end()) return it->second;
  Img im;
  int n = 2 * r + 2;
  im.w = im.h = (float)n;
  im.img.create(n, n, BL_FORMAT_PRGB32);
  BLContext g(im.img);
  g.clear_all();
  BLCircle c(r + 1, r + 1, r);
  if (speck == "air") {
    g.set_stroke_width(1); g.stroke_circle(c, css("rgba(240,235,255,0.9)"));
    g.fill_rect(BLRect(r + 1 - r * 0.4, r + 1 - r * 0.5, 1.2, 1.2), css("rgba(255,255,255,0.6)"));
  } else {
    const char* col[3] = {"rgba(120,6,18,0.95)", "rgba(255,90,100,0.8)", "rgba(255,200,200,0.7)"};
    if (speck == "bile") { col[0] = "rgba(90,110,10,0.95)"; col[1] = "rgba(220,230,90,0.8)"; col[2] = "rgba(255,255,200,0.7)"; }
    if (speck == "lymph") { col[0] = "rgba(200,190,225,0.9)"; col[1] = "rgba(250,245,255,0.8)"; col[2] = "rgba(255,255,255,0.8)"; }
    g.fill_circle(c, css(col[0]));
    g.set_stroke_width(1); g.stroke_circle(c, css(col[1]));
    g.fill_rect(BLRect(r + 1 - r * 0.4, r + 1 - r * 0.5, 1.2, 1.2), css(col[2]));
  }
  g.end();
  return bubbleCache.emplace(key, im).first->second;
}

void draw(Canvas& ctx) {
  // normal blended particles
  for (auto& p : list) {
    if (p.delay > 0) continue;
    float f = p.life / p.max;
    if (p.k == SMOKE) {
      float s = U::lerp(p.size2, p.size, f);
      ctx.globalAlpha(std::min(1.f, f * 1.4f) * 0.8f);
      ctx.drawImage(Gfx::smoke, p.x - s, p.y - s, s * 2, s * 2);
    } else if (p.k == DEBRIS) {
      ctx.globalAlpha(std::min(1.f, f * 3));
      ctx.save(); ctx.translate(p.x, p.y); ctx.rotate(p.rot);
      ctx.fillStyle("#2c3038"); ctx.fillRect(-p.s, -p.s * 0.6f, p.s * 2, p.s * 1.2f);
      ctx.fillStyle(rgba(255, 120 + (int)(100 * f), 40, f)); ctx.fillRect(-p.s * 0.6f, -p.s * 0.3f, p.s * 1.2f, p.s * 0.6f);
      ctx.restore();
    } else if (p.k == BUBBLE) {
      ctx.globalAlpha(std::min(1.f, f * 2) * 0.7f);
      int r = std::max(1, std::min(8, (int)std::lround(p.r)));
      const Img& b = bubbleImg(r);
      ctx.drawImage(b, p.x - r - 1, p.y - r - 1);
    } else if (p.k == TEXT) {
      ctx.globalAlpha(std::min(1.f, f * 2));
      ctx.font(700, p.tsize); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
      ctx.fillStyle(rgba(p.rgb, 1)); ctx.fillText(p.text, p.x, p.y);
    }
  }
  // additive particles
  ctx.comp(Comp::Lighter);
  for (auto& p : list) {
    if (p.delay > 0) continue;
    float f = p.life / p.max;
    if (p.k == GLOW) {
      float s = U::lerp(p.size2, p.size, f);
      ctx.globalAlpha(f * p.a);
      ctx.drawImage(Gfx::glow(p.rgb, p.hot), p.x - s, p.y - s, s * 2, s * 2);
    } else if (p.k == SPARK) {
      ctx.globalAlpha(f);
      ctx.strokeStyle(rgba(p.rgb, 1)); ctx.lineWidth(p.w);
      ctx.beginPath(); ctx.moveTo(p.x, p.y); ctx.lineTo(p.x - p.vx * 0.035f, p.y - p.vy * 0.035f); ctx.stroke();
    } else if (p.k == RING) {
      float s = U::lerp(p.size2, p.size, f * f);
      ctx.globalAlpha(f * 0.8f);
      ctx.strokeStyle(rgba(p.rgb, 1)); ctx.lineWidth(p.w * f + 0.5f);
      ctx.beginPath(); ctx.arc(p.x, p.y, s, 0, U::TAU); ctx.stroke();
    }
  }
  ctx.globalAlpha(1);
  ctx.comp(Comp::SourceOver);
}
}  // namespace Fx
