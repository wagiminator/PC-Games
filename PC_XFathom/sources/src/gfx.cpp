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
Img smoke, vignette, ray;
int loadDone = 0, loadTotal = 0;
static const float W = U::W, H = U::H;

// name -> logical size; the files hold half the logical resolution (one Amiga pixel = 2 logical pixels)
static const std::vector<std::tuple<const char*, int, int>> SPR = {
  {"hull0", 80, 34}, {"hull1", 100, 38}, {"hull2", 104, 50}, {"hull3", 130, 54}, {"fish", 58, 40}, {"dart", 66, 22}, {"jelly", 54, 56},
  {"mine", 50, 48}, {"crab", 74, 42}, {"squid", 64, 36}, {"sub", 134, 58}, {"torp", 34, 14}, {"carrier", 76, 44}, {"eelhead", 56, 32},
  {"eel", 42, 24}, {"drone", 34, 22}, {"orb", 34, 32}, {"urchin", 60, 56}, {"hivepod", 62, 56}, {"guard", 38, 44}, {"turret", 54, 30},
  {"vent", 70, 42}, {"warden", 150, 62}, {"freighter", 104, 50}, {"raptor", 72, 28}, {"diver", 56, 34}, {"lancer", 68, 12}, {"seeker", 42, 34},
  {"blade", 50, 48}, {"swarm", 34, 22}, {"pod", 34, 28}, {"pod2", 34, 26}, {"p_gem", 22, 24}, {"p_energy", 38, 20}, {"p_power", 38, 20},
  {"p_nova", 38, 20}, {"p_pod", 38, 20}, {"b_missile", 20, 10}, {"b_depth", 18, 20}, {"pincer", 126, 72}, {"serpHead", 124, 66}, {"serpSeg", 60, 60},
  {"levTurret", 72, 24}, {"angler", 420, 154}, {"anglerOpen", 420, 158}, {"crabLegA", 110, 22}, {"crabLegB", 110, 18}, {"crabArm", 130, 26},
  {"levDoorTop", 120, 28}, {"levDoorBot", 120, 26}, {"coral0", 130, 126}, {"coral1", 130, 120}, {"coral2", 130, 72}, {"coral3", 104, 130},
  {"wreck0", 104, 130}, {"wreck1", 130, 98}, {"wreck2", 130, 70}, {"wreck3", 130, 118}, {"lava0", 130, 128}, {"lava1", 96, 130}, {"lava2", 130, 44},
  {"lava3", 78, 130}, {"hive0", 86, 130}, {"hive1", 130, 86}, {"hive2", 76, 130}, {"hive3", 130, 48}, {"foundry0", 74, 130}, {"foundry1", 130, 86},
  {"foundry2", 66, 130}, {"foundry3", 88, 130}, {"crystal0", 126, 130}, {"crystal1", 130, 120}, {"crystal2", 130, 38}, {"crystal3", 82, 130},
  {"ice0", 112, 130}, {"ice1", 130, 60}, {"ice2", 130, 114}, {"ice3", 90, 130}, {"core0", 94, 130}, {"core1", 130, 86}, {"core2", 126, 130},
  {"core3", 130, 52}, {"bossCrab", 340, 192}, {"bossHive", 312, 330}, {"bossLev", 520, 196}, {"bossPrism", 240, 324}, {"bossKraken", 290, 204},
  {"bossOmega", 246, 330}, {"logo", 640, 214},
};
static const std::map<std::string, std::array<int, 2>> BGSIZE = {
  {"coralFar", {1120, 720}}, {"coralMid", {1120, 720}}, {"wreckFar", {1120, 720}}, {"wreckMid", {1120, 720}}, {"lavaFar", {1120, 720}}, {"lavaMid", {1120, 720}}, {"hiveFar", {1120, 720}}, {"hiveMid", {1120, 720}}, {"foundryFar", {1120, 720}}, {"foundryMid", {1120, 720}}, {"crystalFar", {1120, 720}}, {"crystalMid", {1120, 720}}, {"iceFar", {1120, 720}}, {"iceMid", {1120, 720}}, {"coreFar", {1120, 720}}, {"coreMid", {1120, 720}}, {"title", {1280, 720}}, {"shop", {1280, 720}}, {"end1", {1280, 720}}, {"end2", {1280, 720}}, {"end3", {1280, 720}}, {"end4", {1280, 720}}, {"coralTex", {256, 256}}, {"wreckTex", {256, 256}}, {"lavaTex", {256, 256}}, {"hiveTex", {256, 256}}, {"foundryTex", {256, 256}}, {"crystalTex", {256, 256}}, {"iceTex", {256, 256}}, {"coreTex", {256, 256}}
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
  // the eight underwater themes: the first zone and the deep zone (deepgfx.js)
  struct TD { const char* key; Rgb edge, plank; int seed; float rays; bool lava, veins; float dark; const char* fore; Rgb foreRgb; const char* haze; };
  const std::vector<TD> TH = {
    {"coral", Rgb(130, 240, 215), Rgb(200, 245, 255), 3, 0.09f, false, false, 0, "", Rgb(), "rgba(20,90,140,0.2)"},
    {"wreck", Rgb(180, 200, 170), Rgb(170, 215, 205), 5, 0.045f, false, false, 0.18f, "", Rgb(), "rgba(6,28,34,0.35)"},
    {"lava", Rgb(255, 130, 40), Rgb(255, 160, 90), 7, 0, true, false, 0, "", Rgb(), "rgba(40,8,6,0.3)"},
    {"hive", Rgb(255, 100, 225), Rgb(235, 160, 255), 9, 0.03f, false, true, 0, "", Rgb(), "rgba(28,8,40,0.32)"},
    {"foundry", Rgb(255, 150, 60), Rgb(255, 190, 120), 13, 0.025f, false, false, 0, "ember", Rgb(255, 150, 60), "rgba(6,16,30,0.38)"},
    {"crystal", Rgb(120, 255, 240), Rgb(160, 255, 240), 15, 0.04f, false, true, 0, "glint", Rgb(160, 255, 250), "rgba(4,28,40,0.32)"},
    {"ice", Rgb(230, 248, 255), Rgb(235, 245, 255), 17, 0.07f, false, false, 0, "snow", Rgb(240, 248, 255), "rgba(50,80,120,0.25)"},
    {"core", Rgb(255, 40, 80), Rgb(255, 120, 140), 19, 0, false, true, 0, "ember", Rgb(255, 70, 100), "rgba(20,2,6,0.38)"},
  };
  for (auto& t : TH) {
    Theme th;
    th.key = t.key; th.deco = t.key; th.edge = t.edge; th.plank = t.plank; th.seed = t.seed; th.rays = t.rays; th.lava = t.lava; th.veins = t.veins;
    th.dark = t.dark; th.fore = t.fore; th.foreRgb = t.foreRgb; th.haze = css(t.haze);
    THEMES[t.key] = th;
  }
  loadTotal = (int)SPR.size() + 8;
  const std::regex decoRe("^(coral|wreck|lava|hive|foundry|crystal|ice|core)(\\d)$");
  for (auto& [k, w, h] : SPR) {
    Img im;
    loadDone++;
    if (!loadPng(dir + "/spr/" + k + ".png", im, (float)w, (float)h, true)) continue;
    std::cmatch m;
    if (std::regex_match(k, m, decoRe)) {
      Img d = im;
      if (std::string(k) == "lava1") { d.vent = true; d.ventX = 0.448f; d.ventY = 0.565f; }  // the little volcano: its crater smokes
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
      if (name == "smoke") smoke = im; else if (name == "vignette") vignette = im; else if (name == "ray") ray = im;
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

/* ---------- plankton and the particles of the deep zone's foreground ---------- */
struct Plank { float x, y, z, s, p; };
static std::vector<Plank> plankton, foreP;
static void initPlankton() {
  if (!plankton.empty()) return;
  for (int i = 0; i < 150; i++) plankton.push_back({U::random() * W, U::random() * H, 0.15f + U::random() * 0.9f, 0.6f + U::random() * 1.6f, U::random() * U::TAU});
  for (int i = 0; i < 46; i++) foreP.push_back({U::random() * W, U::random() * H, 1.3f + U::random() * 0.8f, 1 + U::random() * 2.2f, U::random() * U::TAU});
}
static float pmod(float a, float m) { return std::fmod(std::fmod(a, m) + m, m); }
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
// embers, glints or snow in front of everything (the fastest layer of the deep zone)
static void foreParticles(Canvas& ctx, const Theme& th, float camX, float t) {
  const std::string& kind = th.fore;
  bool snow = kind == "snow";
  ctx.comp(snow ? Comp::SourceOver : Comp::Lighter);
  for (auto& p : foreP) {
    float x = pmod(p.x - camX * p.z * 0.7f, W), y;
    if (snow) { y = std::fmod(p.y + t * 40 * p.z, H); x = pmod(x + std::sin(t + p.p) * 20 + W, W); }
    else if (kind == "ember") y = pmod(p.y - t * 50 * p.z, H);
    else y = pmod(p.y + std::sin(t * 0.7f + p.p) * 16 + H, H);
    float a = kind == "glint" ? 0.3f + 0.5f * std::max(0.f, std::sin(t * 3 + p.p * 5)) : 0.55f;
    ctx.fillStyle(rgba(th.foreRgb, a));
    ctx.fillRect(x, y, p.s * p.z, p.s * p.z);
  }
  ctx.comp(Comp::SourceOver);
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
  initPlankton();
  Layers& L = layers(th.key);
  if (L.far.ok()) tileLayer(ctx, L.far, camX, 0.06f);
  // light rays from the surface
  if (th.rays > 0 && ray.ok()) {
    ctx.comp(Comp::Lighter);
    for (int i = 0; i < 5; i++) {
      float x = pmod(i * 293 - camX * 0.06f + std::sin(t * 0.3f + i) * 40, W + 300) - 150;
      ctx.save(); ctx.translate(x, 0); ctx.c.apply_transform(BLMatrix2D(1, 0, 0.35 + std::sin((float)i) * 0.1, 1, 0, 0));
      ctx.globalAlpha(th.rays * 0.6f * (0.6f + 0.4f * std::sin(t * 0.7f + i * 1.7f)));
      ctx.drawImage(ray, -40 - i * 6, 0, 80 + i * 12, H * 0.95f);
      ctx.restore();
    }
    ctx.globalAlpha(1); ctx.comp(Comp::SourceOver);
  }
  if (th.lava) {
    ctx.fillStyle(linear(0, H * 0.45, 0, H).stop(0, "rgba(255,80,20,0)").stop(1, rgba(255, 90, 20, 0.12f + 0.06f * std::sin(t * 2))));
    ctx.fillRect(0, H * 0.45f, W, H * 0.55f);
  }
  if (L.mid.ok()) tileLayer(ctx, L.mid, camX, 0.24f);
  drawPlankton(ctx, th, camX, t);
}

// smoke rising from the crater of a little volcano: pixel-art puffs that grow, drift and fade, and a glowing vent
static std::vector<Img> PUFFS;
static Img ventGlow;
static void initPuffs() {
  if (!PUFFS.empty()) return;
  for (int r = 2; r <= 8; r++) {
    int n = 2 * r + 3;
    Img im; im.w = im.h = (float)n; im.pix = true;
    im.img.create(n, n, BL_FORMAT_PRGB32);
    BLContext g(im.img);
    g.clear_all();
    float ctr = n / 2.f;
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
      float dx = x + 0.5f - ctr, dy = y + 0.5f - ctr, d = std::hypot(dx, dy);
      if (d > r + 1) continue;
      const char* c = d > r ? "#4a4650" : dx + dy > r * 0.55f ? "#8d8995" : dx + dy < -r * 0.7f ? "#e6e2ea" : "#bdb8c4";
      g.fill_rect(BLRect(x, y, 1, 1), css(c));
    }
    g.end();
    PUFFS.push_back(im);
  }
  ventGlow.w = ventGlow.h = 32;
  ventGlow.img.create(32, 32, BL_FORMAT_PRGB32);
  BLContext g(ventGlow.img);
  g.clear_all();
  g.set_fill_style(radial(16, 16, 0, 16, 16, 16).stop(0, "rgba(255,170,60,0.9)").stop(0.5, "rgba(255,90,20,0.35)").stop(1, "rgba(255,60,0,0)").g);
  g.fill_rect(BLRect(0, 0, 32, 32));
  g.end();
}
static void ventSmoke(Canvas& ctx, float vx, float vy, float sc, float t, int i) {
  initPuffs();
  const int N = 9;
  const float Lc = 3.2f, ph = U::hash(i, 91) * Lc;
  ctx.save();
  ctx.comp(Comp::Lighter);
  ctx.globalAlpha(0.45f + 0.25f * std::sin(t * 5 + i));
  ctx.drawImage(ventGlow, vx - 12 * sc, vy - 10 * sc, 24 * sc, 18 * sc);
  ctx.comp(Comp::SourceOver);
  ctx.smoothing(false);
  for (int k = 0; k < N; k++) {
    float u = pmod((t + ph) / Lc + (float)k / N, 1);
    const Img& im = PUFFS[std::min(PUFFS.size() - 1, (size_t)std::floor(u * PUFFS.size() * 0.999f))];
    float s = im.w * 2 * sc;
    float px = vx + u * u * 34 * sc + std::sin(u * 6 + i + k * 1.7f) * 4 * sc, py = vy - 4 * sc - u * 74 * sc;  // drifts off with the current
    ctx.globalAlpha(std::min(1.f, (1 - u) * 1.8f) * std::min(1.f, u * 8));
    ctx.drawImage(im, std::round(px - s / 2), std::round(py - s / 2), s, s);
  }
  ctx.restore();
}

void drawTerrain(Canvas& ctx, const Theme& th, float camX, const Terr& terr, float t, const std::function<void(Canvas&)>&) {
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
    // bitmap rock: the texture moves with the terrain, fixed to the screen vertically
    const Img& pt = fl ? L.patFloor : L.patCeil;
    if (pt.ok()) {
      BLPattern pat(pt.img, BL_EXTEND_MODE_REPEAT, BLMatrix2D::make_translation(-std::round(std::fmod(camX, 256.f)), 0));
      ctx.save();
      ctx.smoothing(false);
      ctx.fillStyle(pat); ctx.fill();
      ctx.restore();
    }
    // edge: dark rim, light line and glow
    ctx.beginPath(); ctx.moveTo(pts[0], pts[1]);
    for (size_t i = 2; i < pts.size(); i += 2) ctx.lineTo(pts[i], pts[i + 1]);
    ctx.strokeStyle("rgba(0,0,0,0.55)"); ctx.lineWidth(6); ctx.stroke();
    ctx.strokeStyle(rgba(th.edge, 0.7f)); ctx.lineWidth(2); ctx.stroke();
    ctx.comp(Comp::Lighter);
    ctx.strokeStyle(rgba(th.edge, th.lava ? 0.22f + 0.08f * std::sin(t * 3) : 0.1f)); ctx.lineWidth(th.lava ? 16 : 9); ctx.stroke();
    if (th.veins) {
      ctx.strokeStyle(rgba(th.edge, 0.18f + 0.12f * std::sin(t * 2.5f))); ctx.lineWidth(2);
      ctx.beginPath();
      for (size_t i = 0; i < pts.size(); i += 12) {
        float x = pts[i], y = pts[i + 1], d = fl ? 1.f : -1.f, h = U::hash((int)std::floor((x + camX) / 48), 7);
        ctx.moveTo(x, y + d * 6); ctx.quadraticCurveTo(x + 16, y + d * (30 + h * 30), x + 4, y + d * (60 + h * 60));
      }
      ctx.stroke();
    }
    ctx.comp(Comp::SourceOver);
    // decorations: the whole foot sits in the rock (on a slope the deepest point of the edge under it)
    auto it = deco.find(th.deco);
    if (it == deco.end() || it->second.empty()) continue;
    const auto& decos = it->second;
    const float sp = 120;
    int seed = th.seed * 11 + (fl ? 0 : 5);
    for (int i = (int)std::floor((camX - 120) / sp); i <= (camX + W + 120) / sp; i++) {
      float h = U::hash(i, seed);
      if (h > (fl ? 0.6f : 0.35f)) continue;
      if (!fl && th.key == "wreck") continue;  // ship wrecks do not hang from the ceiling
      float wx = i * sp + U::hash(i, seed + 1) * 60, x = wx - camX;
      const Img& d = decos[(size_t)std::floor(U::hash(i, seed + 2) * decos.size()) % decos.size()];
      float sc = 0.6f + U::hash(i, seed + 3) * 0.45f;
      float w = d.w * sc, hh = d.h * sc;
      float y = fn(wx);
      for (float s = -w * 0.36f; s <= w * 0.36f; s += 4) { float v = fn(wx + s); y = fl ? std::max(y, v) : std::min(y, v); }
      ctx.smoothing(false);
      if (fl) { ctx.drawImage(d, x - w / 2, y - hh + 6, w, hh); if (d.vent) ventSmoke(ctx, x - w / 2 + d.ventX * w, y - hh + 6 + d.ventY * hh, sc, t, i); }
      else { ctx.save(); ctx.translate(x, y - 6); ctx.scale(1, -1); ctx.drawImage(d, -w / 2, -hh, w, hh); ctx.restore(); }
      ctx.smoothing(true);
    }
  }
}

void drawOverlay(Canvas& ctx, const Theme& th, float camX, float t) {
  initPlankton();
  if (!th.fore.empty()) foreParticles(ctx, th, camX, t);
  ctx.drawImage(vignette, 0, 0, W, H);
  if (th.dark > 0) { ctx.fillStyle(rgba(0, 0, 0, th.dark)); ctx.fillRect(0, 0, W, H); }
}
}  // namespace Gfx

/* ---------- particles ---------- */
namespace Fx {
std::vector<P> list;
float shake = 0, flash = 0;
Rgb flashRGB(255, 255, 255);
std::string speck = "air";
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
    g.set_stroke_width(1); g.stroke_circle(c, css("rgba(220,250,255,0.9)"));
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
