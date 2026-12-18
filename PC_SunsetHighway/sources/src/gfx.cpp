// SUNSET HIGHWAY (native): sprites, landscapes and sky (counterpart of gfx.js and assets.js)
#include "gfx.h"
#include <cstdio>
#include <regex>

std::mt19937 U::rngEngine{std::random_device{}()};
float U::stepK = 1;
std::string U::fmt(double n) {
  long long v = (long long)std::floor(n);
  bool neg = v < 0;
  std::string s = std::to_string(neg ? -v : v), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return neg ? "-" + o : o;
}

namespace Gfx {
std::map<std::string, Theme> THEMES;
std::map<std::string, Img> bmp;
std::map<std::string, Spr> spr;
int deck[3] = {34, 32, 34};

const Img* B(const std::string& k) { auto it = bmp.find(k); return it == bmp.end() ? nullptr : &it->second; }
Spr* S(const std::string& k) { auto it = spr.find(k); return it == spr.end() ? nullptr : &it->second; }

/* ---------- bitmaps (assets.js): name -> pixels in the 640 x 360 frame buffer ---------- */
static const char* SPR_FILES[] = {"palm", "palm2", "umbrella", "tower", "cactus", "rock", "mesa", "skull", "pine", "snowfir", "snowman", "chalet", "log", "deer",
  "building", "building2", "lamp", "neon", "redpillar", "arch", "windmill", "cow", "barn", "hay", "autumn", "birch", "bench", "hut", "cliff", "deadtree",
  "lavarock", "warn", "billboard", "billboard2", "curveL", "curveR", "crowd", "flagman", "sails", "tumble", "gullA", "gullB", "cloud0", "cloud1", "cloud2",
  "flag", "car_blue0", "car_blue1", "car_blue2", "car_yellow0", "car_yellow1", "car_yellow2", "car_white0", "car_white1", "car_white2", "car_green0",
  "car_green1", "car_green2", "truck0", "truck1", "truck2", "van0", "van1", "van2", "player0", "player1", "player2", "drv_drive", "drv_fist", "drv_slapped",
  "drv_cheer", "pas_sit", "pas_cheer", "pas_slap", "pas_point", "drv_fly", "drv_dazed", "pas_scared", "pas_fly", "pas_dazed", "pas_wave", "drv_cheer2",
  "drv_point", "drv_sit", "drv_hit", "pas_cheer2", "pas_wave2", "pas_sit2", "pas_throw", "startgate", "cpgate", "goalgate", "logo"};
static const char* BG_FILES[] = {"title", "radio", "pan_sea", "pan_dunes", "pan_mesas", "pan_sandhills", "pan_mountains", "pan_treeline", "pan_peaks",
  "pan_snowhills", "pan_skyline", "pan_citylow", "pan_redcliffs", "pan_redhills", "pan_farmhills", "pan_fields", "pan_lake", "pan_autumnline",
  "pan_sunsetsea", "pan_cliffs", "pan_volcano", "pan_ashhills"};

static bool loadPng(const std::string& path, Img& out) {
  BLImage im;
  if (im.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing %s\n", path.c_str()); return false; }
  if (im.format() != BL_FORMAT_PRGB32) im.convert(BL_FORMAT_PRGB32);
  out.img = im; out.w = (float)im.width(); out.h = (float)im.height();
  return true;
}

/* ---------- roadside sprites (gfx.js): width in world units, lights, animations ---------- */
struct DefRow { const char* key; float ww; std::vector<Glow> glow; const char* anim; bool car; };
static const std::vector<DefRow> DEFS = {
  {"palm", 1400, {}, "", false}, {"palm2", 1200, {}, "", false}, {"umbrella", 700, {}, "", false}, {"tower", 900, {}, "", false},
  {"cactus", 600, {}, "", false}, {"rock", 1100, {}, "", false}, {"mesa", 2600, {}, "", false}, {"skull", 600, {}, "", false},
  {"pine", 1200, {}, "", false}, {"snowfir", 1200, {}, "", false}, {"snowman", 500, {}, "", false}, {"chalet", 1800, {}, "", false},
  {"log", 900, {}, "", false}, {"deer", 500, {}, "", false},
  {"building", 2600, {{0.5f, 0.3f, Rgb(255, 220, 140), 0.6f}}, "", false}, {"building2", 2400, {}, "", false},
  {"lamp", 400, {{0.77f, 0.12f, Rgb(255, 230, 150), 1}}, "", false}, {"neon", 1100, {{0.5f, 0.25f, Rgb(255, 90, 220), 1}}, "", false},
  {"redpillar", 1300, {}, "", false}, {"arch", 3200, {}, "", false}, {"windmill", 1600, {}, "mill", false}, {"cow", 700, {}, "cow", false},
  {"barn", 2000, {}, "", false}, {"hay", 700, {}, "", false}, {"autumn", 1300, {}, "", false}, {"birch", 900, {}, "", false},
  {"bench", 500, {}, "", false}, {"hut", 1500, {}, "", false}, {"cliff", 2600, {}, "", false}, {"deadtree", 1000, {}, "", false},
  {"lavarock", 1100, {{0.5f, 0.5f, Rgb(255, 110, 30), 0.6f}}, "", false}, {"warn", 500, {}, "", false},
  {"billboard", 2400, {}, "", false}, {"billboard2", 2400, {}, "", false}, {"curveL", 600, {}, "", false}, {"curveR", 600, {}, "", false},
  {"crowd", 1800, {}, "crowd", false}, {"flagman", 600, {}, "flag", false}, {"post", 300, {}, "", false},
  {"car_blue", 1150, {}, "", true}, {"car_yellow", 1150, {}, "", true}, {"car_white", 1150, {}, "", true}, {"car_green", 1050, {}, "", true},
  {"truck", 1500, {}, "", true}, {"van", 1250, {}, "", true},
};

/* ---------- themes ---------- */
struct ThemeRow {
  const char* key; const char* sky[2]; const char* ground[2]; const char* rumble[2]; const char* road[2]; const char* lane; const char* far; const char* near;
  std::vector<std::pair<std::string, float>> sprites; const char* critter; float clouds; bool stars, ash;
};
static const std::vector<ThemeRow> TROWS = {
  {"beach", {"#2a8ae8", "#a8e0ff"}, {"#e8d090", "#dcc47e"}, {"#ffffff", "#d82a3a"}, {"#808088", "#78787f"}, "#ffffff", "sea", "dunes",
   {{"palm", 5}, {"palm2", 3}, {"umbrella", 2}, {"tower", 1}, {"billboard", 1}}, "gull", 1, false, false},
  {"desert", {"#3a9ae0", "#ffe0a0"}, {"#e8b060", "#dca052"}, {"#ffffff", "#e0402a"}, {"#8a7a70", "#827268"}, "#ffe040", "mesas", "sandhills",
   {{"cactus", 5}, {"rock", 3}, {"mesa", 1}, {"skull", 1}, {"billboard2", 1}}, "tumble", 0.3f, false, false},
  {"forest", {"#4a9ae0", "#d8f0ff"}, {"#3a8a3a", "#348034"}, {"#ffffff", "#2a2a2a"}, {"#6a6a70", "#64646a"}, "#ffffff", "mountains", "treeline",
   {{"pine", 8}, {"log", 1}, {"deer", 1}, {"billboard", 0.5f}}, "", 1, false, false},
  {"alps", {"#3a7ad0", "#e8f4ff"}, {"#f4f8ff", "#e4ecf8"}, {"#e02a2a", "#ffffff"}, {"#6a6a74", "#62626c"}, "#ffe040", "peaks", "snowhills",
   {{"snowfir", 7}, {"snowman", 1}, {"chalet", 1}}, "", 1, false, false},
  {"city", {"#1a1a4a", "#6a3a7a"}, {"#3a3a44", "#34343e"}, {"#ffffff", "#ffd020"}, {"#55555e", "#505058"}, "#ffffff", "skyline", "citylow",
   {{"lamp", 5}, {"building", 3}, {"building2", 3}, {"neon", 2}, {"billboard2", 1}}, "", 0, true, false},
  {"canyon", {"#4aa0e8", "#ffd8b0"}, {"#c86a3a", "#be6034"}, {"#ffffff", "#7a2a1a"}, {"#7a6a64", "#72625c"}, "#ffffff", "redcliffs", "redhills",
   {{"redpillar", 4}, {"arch", 1}, {"cactus", 2}, {"rock", 3}}, "tumble", 0.5f, false, false},
  {"farm", {"#4ab0f0", "#e0f8ff"}, {"#7ac040", "#e0c050"}, {"#ffffff", "#d82a2a"}, {"#7a7a80", "#727278"}, "#ffffff", "farmhills", "fields",
   {{"windmill", 2}, {"cow", 3}, {"barn", 1}, {"hay", 3}, {"billboard", 0.5f}}, "cowmoo", 1, false, false},
  {"autumn", {"#5a9ad8", "#f0e0c8"}, {"#a8902a", "#9c8426"}, {"#ffffff", "#c84a1a"}, {"#707078", "#68686f"}, "#ffffff", "lake", "autumnline",
   {{"autumn", 6}, {"birch", 3}, {"bench", 1}}, "", 1, false, false},
  {"coast", {"#3a2a7a", "#ff9a5a"}, {"#c89a6a", "#bc8e60"}, {"#ffffff", "#8a2aa0"}, {"#6a6070", "#625868"}, "#ffe0a0", "sunsetsea", "cliffs",
   {{"palm", 4}, {"hut", 1}, {"cliff", 1}, {"palm2", 2}}, "gull", 0.6f, false, false},
  {"volcano", {"#2a1a2a", "#a04a3a"}, {"#3a2a2a", "#342424"}, {"#ff6a1a", "#2a1a1a"}, {"#5a5058", "#544a52"}, "#ff9a40", "volcano", "ashhills",
   {{"deadtree", 4}, {"lavarock", 4}, {"warn", 1}}, "", 0, false, true},
};

// evening and night versions of the panoramas, as the canvas filters "brightness(0.8) sepia(0.25)" and
// "brightness(0.45) saturate(0.8)" make them (applied once, to the unpremultiplied colours)
static Img filtered(const Img& src, int kind) {
  Img o;
  o.img.create(src.pw(), src.ph(), BL_FORMAT_PRGB32);
  o.w = src.w; o.h = src.h;
  BLImageData s, d;
  const_cast<BLImage&>(src.img).get_data(&s);
  o.img.make_mutable(&d);
  float m[9];
  if (kind == 1) {
    const float a = 0.25f, b = 0.8f, k = 1 - a;
    const float S[9] = {0.393f + 0.607f * k, 0.769f - 0.769f * k, 0.189f - 0.189f * k, 0.349f - 0.349f * k, 0.686f + 0.314f * k, 0.168f - 0.168f * k,
                        0.272f - 0.272f * k, 0.534f - 0.534f * k, 0.131f + 0.869f * k};
    for (int i = 0; i < 9; i++) m[i] = S[i] * b;
  } else {
    const float sv = 0.8f, b = 0.45f;
    const float S[9] = {0.213f + 0.787f * sv, 0.715f - 0.715f * sv, 0.072f - 0.072f * sv, 0.213f - 0.213f * sv, 0.715f + 0.285f * sv, 0.072f - 0.072f * sv,
                        0.213f - 0.213f * sv, 0.715f - 0.715f * sv, 0.072f + 0.928f * sv};
    for (int i = 0; i < 9; i++) m[i] = S[i] * b;
  }
  for (int y = 0; y < src.ph(); y++) {
    const uint32_t* sp = (const uint32_t*)((const uint8_t*)s.pixel_data + y * s.stride);
    uint32_t* dp = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride);
    for (int x = 0; x < src.pw(); x++) {
      uint32_t p = sp[x], A = p >> 24;
      if (!A) { dp[x] = 0; continue; }
      float r = ((p >> 16) & 255) * 255.f / A, g = ((p >> 8) & 255) * 255.f / A, b = (p & 255) * 255.f / A;
      float R = U::clamp(m[0] * r + m[1] * g + m[2] * b, 0, 255), G = U::clamp(m[3] * r + m[4] * g + m[5] * b, 0, 255), Bc = U::clamp(m[6] * r + m[7] * g + m[8] * b, 0, 255);
      uint32_t ri = (uint32_t)std::lround(R * A / 255), gi = (uint32_t)std::lround(G * A / 255), bi = (uint32_t)std::lround(Bc * A / 255);
      dp[x] = (A << 24) | (ri << 16) | (gi << 8) | bi;
    }
  }
  return o;
}

// panoramas per theme: far and near, each for day, sunset and night
struct Pan { Img far[3], near[3]; };
static std::map<std::string, Pan> pans;

struct Cloud { float x, y, w; };
static std::vector<Cloud> clouds;
struct Star { float x, y, s; };
static std::vector<Star> stars;

bool init(const std::string& dataDir) {
  bool ok = true;
  for (const char* k : SPR_FILES) ok &= loadPng(dataDir + "/spr/" + k + ".png", bmp[k]);
  for (const char* k : BG_FILES) ok &= loadPng(dataDir + "/bg/" + k + ".png", bmp[k]);
  static const std::regex noFlip("billboard|neon|skull|hut|curve|warn|deer");
  for (auto& d : DEFS) {
    Spr s;
    s.key = d.key;
    s.def.ww = d.ww; s.def.glow = d.glow; s.def.anim = d.anim; s.def.car = d.car;
    s.flipOk = !std::regex_search(d.key, noFlip);
    if (d.car) { for (int i = 0; i < 3; i++) s.frames[i] = B(std::string(d.key) + std::to_string(i)); s.img = s.frames[0]; }
    else s.img = B(d.key);
    spr[d.key] = s;
  }
  // bitmap gates span the whole road; the posts beside them are then only there for the collisions
  for (const char* g : {"startgate", "cpgate", "goalgate"}) { Spr s; s.key = g; s.img = B(g); s.def.ww = 7800; spr[g] = s; }
  spr["post"].hidden = true;
  for (auto& r : TROWS) {
    Theme t;
    t.key = r.key;
    for (int i = 0; i < 2; i++) { t.sky[i] = css(r.sky[i]); t.skyHex[i] = r.sky[i]; t.ground[i] = css(r.ground[i]); t.rumble[i] = css(r.rumble[i]); t.road[i] = css(r.road[i]); }
    t.lane = css(r.lane); t.far = r.far; t.near = r.near; t.sprites = r.sprites; t.critter = r.critter; t.clouds = r.clouds; t.stars = r.stars; t.ash = r.ash;
    THEMES[r.key] = t;
    Pan& p = pans[r.key];
    const Img* f = B("pan_" + t.far);
    const Img* n = B("pan_" + t.near);
    if (f) { p.far[0] = *f; p.far[1] = filtered(*f, 1); p.far[2] = filtered(*f, 2); }
    if (n) { p.near[0] = *n; p.near[1] = filtered(*n, 1); p.near[2] = filtered(*n, 2); }
  }
  for (int i = 0; i < 9; i++) clouds.push_back({U::rand() * 1280, 20 + U::rand() * 70, 40 + U::rand() * 70});
  for (int i = 0; i < 80; i++) stars.push_back({U::rand() * LW, U::rand() * LH * 0.5f, U::rand() < 0.2f ? 2.f : 1.f});
  return ok;
}

const Img& tint(Rgb col) {
  static std::map<int, Img> cache;
  auto it = cache.find(col.key());
  if (it != cache.end()) return it->second;
  Img& im = cache[col.key()];
  im.img.create(32, 32, BL_FORMAT_PRGB32);
  im.w = im.h = 32;
  BLContext g(im.img);
  g.clear_all();
  BLGradient gr(BLRadialGradientValues(16, 16, 16, 16, 16));
  gr.add_stop(0, rgba(col, 1)); gr.add_stop(0.35, rgba(col, 0.45f)); gr.add_stop(1, rgba(col, 0));
  g.set_fill_style(gr);
  g.fill_rect(BLRect(0, 0, 32, 32));
  g.end();
  return im;
}

// the green fork sign: "◄ LEFT STAGE" above, "RIGHT STAGE ►" below
Spr* forkSign(const std::string& key, const std::string& a, const std::string& b) {
  if (Spr* s = S(key)) return s;
  Img& im = bmp[key];
  im.img.create(130, 70, BL_FORMAT_PRGB32);
  im.w = 130; im.h = 70;
  {
    BLContext z(im.img); z.clear_all(); z.end();
  }
  Canvas g;
  g.begin(im.img, 1.0);
  g.fillStyle("#555"); g.fillRect(30, 40, 4, 30); g.fillRect(96, 40, 4, 30);
  g.fillStyle("#1a7a3a"); g.fillRect(0, 0, 130, 42);
  g.strokeStyle("#fff"); g.lineWidth(2); g.strokeRect(3, 3, 124, 36);
  auto up = [](std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; };
  g.fillStyle("#fff"); g.font(700, 9, Family::Mono); g.textAlign(Align::Left);
  g.fillText("\u25C4 " + up(a), 8, 17);
  g.textAlign(Align::Right);
  g.fillText(up(b) + " \u25BA", 122, 32);
  g.end();
  Spr s;
  s.key = key; s.img = &im; s.def.ww = 2600;
  return &(spr[key] = s);
}

static BLRgba32 mixc(BLRgba32 a, BLRgba32 b, float t) {
  auto ch = [&](int sh) { int x = (a.value >> sh) & 255, y = (b.value >> sh) & 255; return (uint32_t)std::lround(x + (y - x) * t); };
  return BLRgba32(ch(16), ch(8), ch(0), 255);
}
BLRgba32 mix(const char* a, const char* b, float t) { return mixc(css(a), css(b), t); }

void drawSky(Canvas& g, const std::string& key, int tod, float horizon, float skyX, float t, float alpha) {
  const Theme& th = THEMES.at(key);
  g.globalAlpha(alpha);
  BLRgba32 top = th.sky[0], bot = th.sky[1];
  if (tod == 1) { top = mix(th.skyHex[0], "#4a2a7a", 0.6f); bot = mix(th.skyHex[1], "#ff8a40", 0.7f); }
  if (tod == 2) { top = css("#05061a"); bot = mix(th.skyHex[1], "#1a1440", 0.8f); }
  Grad gr = linear(0, 0, 0, horizon);
  gr.stop(0, top).stop(1, bot);
  g.fillStyle(gr);
  g.fillRect(0, 0, LW, horizon + 2);
  if (th.stars || tod == 2) {
    g.fillStyle("#ffffff");
    for (auto& s : stars) if (s.y < horizon - 10) { g.globalAlpha(alpha * (0.5f + 0.5f * std::sin(t * 3 + s.x))); g.fillRect(s.x, s.y, s.s, s.s); }
    g.globalAlpha(alpha);
  }
  // sun / moon
  float sx = LW * 0.72f - std::fmod(skyX * 0.05f, (float)LW), sy = tod == 1 ? horizon - 34 : tod == 2 ? 50 : 46;
  if (tod == 2) {
    g.fillStyle("#f0f0d0"); g.beginPath(); g.arc(sx, sy, 12, 0, U::TAU); g.fill();
    g.fillStyle(top); g.beginPath(); g.arc(sx + 5, sy - 3, 10, 0, U::TAU); g.fill();
  } else {
    g.fillStyle(tod == 1 ? "#ffd060" : "#fff8c0"); g.beginPath(); g.arc(sx, sy, tod == 1 ? 32 : 16, 0, U::TAU); g.fill();
    // (the original mixes an "rgb(...)" string here, which reads as black: half way from black to #ff6a2a)
    if (tod == 1) { g.fillStyle(BLRgba32(128, 53, 21, 255)); for (int i = 0; i < 5; i++) g.fillRect(sx - 34, sy + 6 + i * 6, 68, 2 + i * 0.5); }
  }
  if (th.clouds > 0 && tod != 2) {
    for (size_t i = 0; i < clouds.size(); i++) {
      if ((float)i / clouds.size() >= th.clouds) continue;
      const Cloud& c = clouds[i];
      float x = std::fmod(std::fmod(c.x - skyX * 0.1f + t * 4, 1280.f) + 1280, 1280.f) - 100;
      if (x > LW + 60) continue;
      const Img* cs = B("cloud" + std::to_string(i % 3));
      if (!cs) continue;
      if (tod == 1) g.globalAlpha(alpha * 0.85f);
      float h = c.w * cs->h / cs->w;
      g.drawImage(*cs, x - c.w / 2, c.y - h / 2, c.w, h);
      g.globalAlpha(alpha);
    }
  }
  Pan& P = pans[key];
  const Img* lay[2] = {&P.far[tod], &P.near[tod]};
  const float par[2] = {0.25f, 0.6f};
  for (int k = 0; k < 2; k++) {
    const Img& img = *lay[k];
    if (!img.ok()) continue;
    float iw = img.w, y = horizon - img.h + 2;
    for (float x = std::fmod(std::fmod(-skyX * par[k], iw) + iw, iw) - iw; x < LW; x += iw) g.drawImage(img, std::floor(x), y);
  }
  g.globalAlpha(1);
}
}  // namespace Gfx
