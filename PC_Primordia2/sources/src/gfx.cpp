#include "paths.h"
#include "gfx.h"
#include <cstdio>
#include <fstream>
#include <sstream>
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

void Walls::both(float w, float& l, float& r) const {
  l = raw(*nl, w); r = raw(*nr, w + 777);
  const float max = 720 - 400;
  if (l + r > max) { float k = max / (l + r); l *= k; r *= k; }
}
Walls makeWalls(int seed, WallDef wd) {
  Walls w;
  w.nl = std::make_shared<U::Noise1>((uint32_t)seed);
  w.nr = std::make_shared<U::Noise1>((uint32_t)(seed * 5 + 1));
  w.wd = wd;
  return w;
}

namespace Gfx {
std::unordered_map<std::string, Img> spr, white, bg;
std::map<std::string, Theme> THEMES;
std::map<std::string, Tiles> tiles;
std::map<std::string, std::vector<Img>> deco;
Img smoke, vignette;
std::vector<std::array<float, 4>> PANEL_L = {{53, 141, 181, 71}, {53, 239, 181, 73}, {53, 338, 181, 72}, {53, 437, 181, 71}, {53, 536, 181, 73}};
std::vector<std::array<float, 4>> PANEL_R = {{49, 64, 186, 71}, {49, 164, 186, 471}};
int loadDone = 0, loadTotal = 0;

// name -> logical size; the files hold half the logical resolution (one Amiga pixel = 2 logical pixels)
static const std::vector<std::tuple<const char*, int, int>> SPR = {
  {"ship", 68, 66}, {"drone", 30, 30}, {"tribug", 44, 56}, {"ammo", 38, 54}, {"jelly", 46, 50}, {"fly", 62, 44}, {"spore", 46, 44}, {"sporelet", 16, 20},
  {"beetle", 60, 66}, {"wormseg", 40, 30}, {"wormhead", 42, 44}, {"eye", 50, 46}, {"egg", 76, 48}, {"nautilus", 72, 104}, {"darter", 18, 56}, {"bubble", 42, 42},
  {"seamine", 30, 30}, {"coin", 26, 26}, {"skimmer", 34, 62}, {"stalker", 32, 60}, {"needle", 18, 60}, {"hornet", 32, 22}, {"seeker", 36, 36}, {"crawler", 50, 36},
  {"warden", 126, 72}, {"ark", 84, 58}, {"claw", 80, 76}, {"gen", 58, 60}, {"p_power", 40, 20}, {"p_speed", 40, 20}, {"p_health", 40, 20}, {"p_weapon", 40, 22},
  {"p_over", 40, 20}, {"p_bomb", 40, 22}, {"p_life", 40, 20}, {"b_missile", 12, 24}, {"b_cannon", 22, 22}, {"tentacle", 64, 14}, {"jaw", 126, 90}, {"tusk", 60, 52},
  {"gunTurret", 54, 72}, {"addCannon", 14, 22}, {"addSide", 10, 26}, {"addLaser", 12, 22}, {"addRear", 16, 18}, {"addRack", 16, 16}, {"addMine", 12, 12},
  {"hatchL", 32, 60}, {"hatchR", 32, 60}, {"sentinel", 50, 34}, {"cinder", 50, 48}, {"pod", 30, 28}, {"mine", 24, 24}, {"brain", 102, 100}, {"eyeCore", 52, 52},
  {"ocean0", 80, 72}, {"ocean1", 80, 50}, {"ocean2", 80, 50}, {"ocean3", 74, 80}, {"fossil0", 80, 62}, {"fossil1", 80, 48}, {"fossil2", 80, 80}, {"spore0", 80, 74},
  {"spore1", 70, 80}, {"spore2", 80, 78}, {"core0", 76, 80}, {"core1", 76, 80}, {"ice0", 76, 80}, {"ice1", 80, 52}, {"ice2", 80, 74}, {"ice3", 80, 60},
  {"ember0", 80, 72}, {"ember1", 80, 76}, {"ember2", 80, 78}, {"machine0", 64, 80}, {"machine1", 80, 62}, {"machine2", 80, 50}, {"star0", 80, 76}, {"star1", 72, 80},
  {"bossAmmonex", 250, 250}, {"bossOssarius", 322, 240}, {"bossVenom", 320, 320}, {"bossOvermind", 330, 218}, {"bossMammoth", 300, 226}, {"bossDrake", 420, 238},
  {"bossColossus", 360, 202}, {"bossAstral", 296, 300}, {"logo", 620, 136}, {"obIce", 456, 48}, {"obEmber", 528, 48}, {"obMachine", 474, 48}, {"obStar", 580, 48},
};
static const std::vector<std::tuple<const char*, int, int>> BG = {
  {"title", 1280, 720}, {"shop", 1280, 720}, {"end1", 1280, 720}, {"end2", 1280, 720}, {"end3", 1280, 720}, {"end4", 1280, 720}, {"panelL", 280, 720}, {"panelR", 280, 720},
};
static const char* THEME_KEYS[] = {"ocean", "fossil", "spore", "core", "ice", "ember", "machine", "star"};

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

static std::string dataDir;
static uint64_t tileClock = 0;
static int tileKeep = 2;
void keepTiles(int n) { tileKeep = std::max(1, n); }
Tiles& tileSet(const std::string& key) {
  Tiles& T = tiles[key];
  T.used = ++tileClock;
  if (T.loaded) return T;
  for (auto& [part, sz] : T.parts) {
    Img im;
    if (!loadPng(dataDir + "/gen/tile_" + key + "_" + part + ".png", im, sz[0], sz[1], true)) continue;
    if (part == "far") T.far = im; else if (part == "mid") T.mid = im; else if (part == "tex") T.tex = im; else T.more.push_back(im);
  }
  T.loaded = true;
  T.patOk = false;
  // keep only the two ages used last
  int n = 0;
  for (auto& [k, t] : tiles) if (t.loaded) n++;
  while (n > tileKeep) {
    Tiles* old = nullptr;
    for (auto& [k, t] : tiles) if (t.loaded && (!old || t.used < old->used)) old = &t;
    *old = Tiles{false, 0, old->parts};
    n--;
  }
  return T;
}

bool init(const std::string& dir) {
  dataDir = dir;
  loadTotal = (int)(SPR.size() + BG.size()) + 40;
  // sprites drawn by code in the original, exported at texture resolution, and the baked layers
  std::ifstream idx(osPath(dir + "/gen/index.txt"));
  std::string kind, name;
  float w, h;
  while (idx >> kind >> name >> w >> h) {
    if (kind == "spr") { Img im; if (loadPng(dir + "/gen/spr_" + name + ".png", im, w, h, false)) spr[name] = im; }
    else if (kind.rfind("tile_", 0) == 0) tiles[name].parts[kind.substr(5)] = {w, h}; else if (kind == "misc") {
      Img im;
      if (loadPng(dir + "/gen/" + name + ".png", im, w, h, false)) { if (name == "smoke") smoke = im; else if (name == "vignette") vignette = im; }
    }
    loadDone++;
  }
  static const std::regex DK("^(ocean|fossil|spore|core|ice|ember|machine|star)(\\d)$");
  std::map<std::string, std::map<int, Img>> dk;
  for (auto& [k, lw, lh] : SPR) {
    Img im;
    loadDone++;
    if (!loadPng(dir + "/spr/" + k + ".png", im, (float)lw, (float)lh, true)) continue;
    std::cmatch m;
    if (std::regex_match(k, m, DK)) { dk[m[1].str()][std::stoi(m[2].str())] = im; continue; }
    spr[k] = im;
  }
  for (auto& [t, m] : dk) for (auto& [i, im] : m) deco[t].push_back(im);
  for (auto& [k, im] : spr) white[k] = whiteOf(im);
  for (auto& [k, lw, lh] : BG) { Img im; loadDone++; if (loadPng(dir + "/bg/" + k + ".png", im, (float)lw, (float)lh, true)) bg[k] = im; }

  // themes of the four early ages; the later ones are added by deepgfx
  auto th = [](const char* d, Rgb edge, int seed, Rgb spark) { Theme t; t.deco = d; t.edge = edge; t.seed = seed; t.spark = spark; t.par = {0.3f, 0.62f}; return t; };
  THEMES["ocean"] = th("ocean", Rgb(120, 240, 210), 3, Rgb(160, 255, 230));
  THEMES["fossil"] = th("fossil", Rgb(255, 220, 160), 5, Rgb(255, 220, 170));
  THEMES["spore"] = th("spore", Rgb(190, 255, 120), 7, Rgb(220, 255, 150));
  THEMES["core"] = th("core", Rgb(255, 110, 230), 9, Rgb(235, 170, 255));
  (void)THEME_KEYS;
  return !spr.empty() && !tiles.empty();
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

void lamp(Canvas& g, float x, float y, float r, Rgb c) {
  g.fillStyle(radial(x, y, 0, x, y, r * 2.4f).stop(0, rgba(c, 0.9f)).stop(0.35, rgba(c, 0.35f)).stop(1, rgba(c, 0)));
  g.beginPath(); g.arc(x, y, r * 2.4f, 0, U::TAU); g.fill();
  g.fillStyle(radial(x - r * 0.3f, y - r * 0.3f, 0, x - r * 0.3f, y - r * 0.3f, r).stop(0, "#fff").stop(0.5, rgba(c, 1)).stop(1, rgba(c, 0.8f)));
  g.beginPath(); g.arc(x, y, r, 0, U::TAU); g.fill();
}

bool has(const std::string& key) { auto it = spr.find(key); return it != spr.end() && it->second.pix; }
const Img* get(const std::string& key, bool wh) {
  auto& m = wh ? white : spr;
  auto it = m.find(key);
  return it == m.end() ? nullptr : &it->second;
}

void draw(Canvas& ctx, const std::string& key, float x, float y, float rot, float scale, bool wh, float alpha) {
  const Img* c = get(key, wh);
  if (!c) return;
  float w = c->w * scale, h = c->h * scale;
  if (alpha != 1) ctx.globalAlpha(alpha);
  if (rot != 0) { ctx.save(); ctx.translate(x, y); ctx.rotate(rot); ctx.drawImage(*c, -w / 2, -h / 2, w, h); ctx.restore(); }
  else ctx.drawImage(*c, x - w / 2, y - h / 2, w, h);
  if (alpha != 1) ctx.globalAlpha(1);
}

bool drawAt(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale, bool wh, float rot, bool flipX) {
  const Img* c = get(key, wh);
  if (!c) return false;
  float w = c->w * scale, h = c->h * scale;
  ctx.save(); ctx.translate(x, y); if (rot != 0) ctx.rotate(rot); if (flipX) ctx.scale(-1, 1);
  ctx.drawImage(*c, -ax * w, -ay * h, w, h);
  ctx.restore();
  return true;
}

void boss(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale, float flash, float rot) {
  drawAt(ctx, key, x, y, ax, ay, scale, false, rot);
  if (flash > 0) { ctx.globalAlpha(0.3); drawAt(ctx, key, x, y, ax, ay, scale, true, rot); ctx.globalAlpha(1); }
}

void segment(Canvas& ctx, const std::string& key, float x1, float y1, float x2, float y2, float thick, float a0, float a1, float flash) {
  const Img* c = get(key);
  if (!c) return;
  float len = std::hypot(x2 - x1, y2 - y1), w = len / (a1 - a0);
  ctx.save(); ctx.translate(x1, y1); ctx.rotate(std::atan2(y2 - y1, x2 - x1));
  ctx.drawImage(*c, -a0 * w, -thick / 2, w, thick);
  if (flash > 0) { ctx.globalAlpha(0.3); ctx.drawImage(*get(key, true), -a0 * w, -thick / 2, w, thick); }
  ctx.restore();
}

void glowAt(Canvas& ctx, Rgb rgb, float x, float y, float r, float a, bool hot) {
  ctx.globalAlpha(a);
  ctx.drawImage(glow(rgb, hot), x - r, y - r, r * 2, r * 2);
  ctx.globalAlpha(1);
}

/* ---------- backgrounds ---------- */
static void tileLayer(Canvas& ctx, const Img& img, float off, float alpha) {
  float th = img.h > 0 ? img.h : TH;
  float o = std::round(std::fmod(std::fmod(off, th) + th, th));
  if (alpha != 1) ctx.globalAlpha(alpha);
  ctx.drawImage(img, 0, o - th, TW, th);
  ctx.drawImage(img, 0, o, TW, th);
  if (o + th < 720) ctx.drawImage(img, 0, o + th, TW, th);
  ctx.globalAlpha(1);
}

void drawBackground(Canvas& ctx, const std::string& key, float dist, float t) {
  Tiles& T = tileSet(key);
  Theme& th = THEMES[key];
  const float par0 = 0.3f, par1 = 0.62f;  // bitmap layers
  tileLayer(ctx, T.far, dist * par0, 1);
  if (th.under) th.under(ctx, dist, t);
  if (T.mid.ok()) tileLayer(ctx, T.mid, dist * par1, 1);
  for (size_t i = 0; i < T.more.size(); i++) tileLayer(ctx, T.more[i], dist * (i + 2 < th.par.size() ? th.par[i + 2] : 0.8f), 1);
}

void drawWalls(Canvas& ctx, const std::string& key, float dist, const Walls& walls, float t) {
  Theme& th = THEMES[key];
  Tiles& T = tileSet(key);
  if (!T.patOk) { T.pat = BLPattern(T.tex.img, BL_EXTEND_MODE_REPEAT); T.patOk = true; }
  const float H = 720;
  std::vector<float> pts;
  for (int side = 0; side < 2; side++) {
    bool L = side == 0;
    pts.clear();
    for (float y = -16; y <= H + 16; y += 12) { pts.push_back(y); pts.push_back(L ? walls.L(dist + H - y) : walls.R(dist + H - y)); }
    auto edgeX = [&](size_t i) { return L ? pts[i + 1] : TW - pts[i + 1]; };
    float outer = L ? -10 : TW + 10;
    // drop shadow onto the background
    ctx.beginPath(); ctx.moveTo(outer, -16);
    for (size_t i = 0; i < pts.size(); i += 2) ctx.lineTo(edgeX(i) + (L ? 18 : -6), pts[i] + 18);
    ctx.lineTo(outer, H + 30); ctx.closePath();
    ctx.fillStyle("rgba(0,0,0,0.38)"); ctx.fill();
    // wall body: the bitmap rock moves with the walls, a shade darkens it towards the screen edge
    ctx.beginPath(); ctx.moveTo(outer, -16);
    for (size_t i = 0; i < pts.size(); i += 2) ctx.lineTo(edgeX(i), pts[i]);
    ctx.lineTo(outer, H + 16); ctx.closePath();
    T.pat.reset_transform();
    T.pat.translate(L ? 0 : 64, (double)((long long)std::round(dist) % 256));
    ctx.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
    ctx.fillStyle(T.pat); ctx.fill();
    ctx.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    ctx.fillStyle(linear(L ? 0 : TW, 0, L ? 170 : TW - 170, 0).stop(0, "rgba(0,0,0,0.62)").stop(1, "rgba(0,0,0,0.05)"));
    ctx.fill();
    // bevel edge
    ctx.beginPath(); ctx.moveTo(edgeX(0), pts[0]);
    for (size_t i = 2; i < pts.size(); i += 2) ctx.lineTo(edgeX(i), pts[i]);
    ctx.strokeStyle(rgba(th.edge, 0.75f)); ctx.lineWidth(2.5); ctx.stroke();
    ctx.comp(Comp::Lighter);
    ctx.strokeStyle(rgba(th.edge, 0.1f + 0.05f * std::sin(t * 2))); ctx.lineWidth(10); ctx.stroke();
    ctx.comp(Comp::SourceOver);
    // decorations along the edge
    auto& decos = deco[th.deco];
    if (decos.empty()) continue;
    const float sp = 110;
    int seed = th.seed * 13 + (L ? 0 : 7);
    for (int i = (int)std::floor((dist - 100) / sp); i <= (dist + H + 100) / sp; i++) {
      float hh = U::hash(i, seed);
      if (hh > 0.55f) continue;
      float wv = i * sp + U::hash(i, seed + 1) * 50, y = H - (wv - dist), wx = L ? walls.L(wv) : walls.R(wv);
      if (wx < 30) continue;
      const Img& d = decos[(size_t)std::floor(U::hash(i, seed + 2) * decos.size()) % decos.size()];
      float sc = 0.6f + U::hash(i, seed + 3) * 0.4f;
      float x = L ? wx - d.w * sc * 0.35f : TW - wx + d.w * sc * 0.35f;
      ctx.save(); ctx.translate(x, y); ctx.rotate(L ? U::PI / 2 : -U::PI / 2);
      ctx.drawImage(d, -d.w * sc / 2, -d.h * sc, d.w * sc, d.h * sc);
      ctx.restore();
    }
  }
}

struct Dust { float x, y, z, s; };
static std::vector<Dust> dust;
void drawForeground(Canvas& ctx, const std::string& key, float dist, float t) {
  Theme& th = THEMES[key];
  if (dust.empty()) for (int i = 0; i < 90; i++) dust.push_back({U::random() * TW, U::random() * 720, 0.3f + U::random() * 1.2f, 0.6f + U::random() * 1.8f});
  ctx.fillStyle(rgba(th.spark, 0.5f));
  for (auto& p : dust) {
    float y = std::fmod(std::fmod(p.y + dist * p.z * 0.9f + t * 20 * p.z, 720.f) + 720, 720.f);
    ctx.globalAlpha(0.2f + p.z * 0.35f);
    ctx.fillRect(p.x, y, p.s * p.z, p.s * p.z * (1 + p.z));
  }
  ctx.globalAlpha(1);
  if (th.fore) th.fore(ctx, dist, t);
  ctx.drawImage(vignette, 0, 0, TW, 720);
}
}  // namespace Gfx

/* ---------- particles ---------- */
namespace Fx {
std::vector<P> list;
float shake = 0, flash = 0;
Rgb flashRGB(255, 255, 255);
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

void explode(float x, float y, float size, ExplodeOpt o) {
  int n = std::min(70, 6 + (int)std::floor(size * 0.7f));
  glow(x, y, size * 2.2f, size * 3.2f, Rgb(255, 255, 240), 0.16f, true);
  glow(x, y, size * 5, size * 6, o.tint ? o.rgb : Rgb(255, 170, 90), 0.35f, false, 0.35f);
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
    P p; p.k = SPARK; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp; p.life = U::rand(0.25f, 0.6f); p.drag = 4; p.rgb = U::pick(FIRE3); p.w = U::rand(1.2f, 2.6f);
    add(p);
  }
  if (size > 14) {
    for (int i = 0; i < std::min(16.f, size / 5); i++) {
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
    P p; p.k = BUBBLE; p.x = x + U::rand(-size, size) * 0.3f; p.y = y + U::rand(-size, size) * 0.3f; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp;
    p.r = U::rand(1.5f, 5) * (size > 50 ? 1.6f : 1); p.life = U::rand(1, 2.6f); p.drag = 2.2f; p.p = U::rand(U::TAU);
    add(p);
  }
  { P p; p.k = RING; p.x = x; p.y = y; p.size = size * 0.3f; p.size2 = size * 3.6f; p.life = 0.5f; p.rgb = Rgb(200, 240, 255); p.w = std::max(2.f, size * 0.12f); add(p); }
  if (size > 40) { P p; p.k = RING; p.x = x; p.y = y; p.size = size * 0.2f; p.size2 = size * 6; p.life = 0.9f; p.rgb = Rgb(255, 200, 140); p.w = size * 0.08f; add(p); }
  if (!o.noShake) shake = std::max(shake, std::min(28.f, size * 0.16f));
  if (size > 45) { flash = std::max(flash, std::min(0.55f, size / 320)); flashRGB = Rgb(255, 240, 220); }
}

void hitSpark(float x, float y, Rgb rgb, int n) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), sp = U::rand(150, 420);
    P p; p.k = SPARK; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp; p.life = U::rand(0.1f, 0.25f); p.drag = 6; p.rgb = rgb; p.w = 1.5f;
    add(p);
  }
  glow(x, y, 10, 18, rgb, 0.1f, true);
}
void bubbles(float x, float y, int n, float spread) {
  for (int i = 0; i < n; i++) {
    P p; p.k = BUBBLE; p.x = x + U::rand(-spread, spread); p.y = y + U::rand(-spread, spread); p.vx = U::rand(-20, 20); p.vy = U::rand(-30, 10);
    p.r = U::rand(1, 3); p.life = U::rand(0.6f, 1.4f); p.drag = 2; p.p = U::rand(U::TAU);
    add(p);
  }
}
void text(float x, float y, const std::string& s, Rgb rgb, float size) {
  P p; p.k = TEXT; p.x = x; p.y = y; p.vy = -50; p.life = 0.9f; p.text = s; p.rgb = rgb; p.tsize = size; p.drag = 1.5f;
  add(p);
}

void update(float dt) {
  auto& L = list;
  for (int i = (int)L.size() - 1; i >= 0; i--) {
    if (i >= (int)L.size()) continue;
    P& p = L[i];
    if (p.delay > 0) { p.delay -= dt; continue; }
    p.life -= dt;
    if (p.life <= 0) { L[i] = std::move(L.back()); L.pop_back(); continue; }
    if (p.drag != 0) { float d = std::max(0.f, 1 - p.drag * dt); p.vx *= d; p.vy *= d; }
    if (p.g != 0) p.vy += p.g * dt;
    if (p.k == BUBBLE) { p.vy -= 90 * dt; p.x += std::sin(p.life * 9 + p.p) * 20 * dt; }
    else if (p.k == SMOKE) p.vy -= 15 * dt;
    p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.k == DEBRIS) {
      p.rot += p.vr * dt;
      p.st -= dt;
      if (p.st <= 0 && p.life > 0.3f) {
        p.st = 0.045f;
        float px = p.x, py = p.y, ps = p.s;
        P s; s.k = SMOKE; s.x = px; s.y = py; s.vy = -10; s.size = ps * 1.2f; s.size2 = ps * 3.5f; s.life = 0.6f; s.drag = 1;
        add(s);  // may reallocate: p is not used after this
        glow(px, py, ps * 1.6f, ps * 0.6f, Rgb(255, 140, 50), 0.2f);
      }
    }
  }
  shake = std::max(0.f, shake - dt * 40);
  flash = std::max(0.f, flash - dt * 1.6f);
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
      ctx.strokeStyle("rgba(220,250,255,0.9)"); ctx.lineWidth(1);
      ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.stroke();
      ctx.fillStyle("rgba(255,255,255,0.6)"); ctx.fillRect(p.x - p.r * 0.4f, p.y - p.r * 0.5f, 1.2, 1.2);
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
