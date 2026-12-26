// AVIATION GENERAL (native): drawing (counterpart of js/draw.js)
#include "draw.h"
#include <chrono>
#include <cmath>
#include <cstring>
#include <list>
#include <map>
#include <memory>
#include <unordered_map>

namespace AG {
namespace D {
using namespace G;
static const double SQ3 = std::sqrt(3.0);
double clock = 0;

BLRgba32 rgba(const std::string& hex, double a) {
  unsigned n = (unsigned)std::strtoul(hex.c_str() + 1, nullptr, 16);
  return BLRgba32((n >> 16) & 255, (n >> 8) & 255, n & 255, (uint32_t)std::lround(std::max(0.0, std::min(1.0, a)) * 255));
}
const std::string& side(const std::string& s) { return NATIONS.at(s).col; }
int shownStr(Unit& u) {
  if (u.strHold.empty()) return u.str;
  const std::pair<int, double>* best = nullptr;
  for (auto& h : u.strHold) if (h.second > clock && (!best || h.second < best->second)) best = &h;
  if (!best) { u.strHold.clear(); return u.str; }
  return best->first;
}

/* ---------- geometry ---------- */
double cx(int i) { return R * 1.5 * col(i) + R; }
double cy(int i) { return R * SQ3 * (row(i) + 0.5 * (col(i) & 1)) + (R * SQ3) / 2; }
double worldW() { return R * 1.5 * G::W + R * 0.5; }
double worldH() { return R * SQ3 * (G::H + 0.5); }
void hexPath(Canvas& c, double x, double y, double r) {
  c.beginPath();
  for (int k = 0; k < 6; k++) { double a = (M_PI / 3) * k; c.lineTo(x + r * std::cos(a), y + r * std::sin(a)); }
  c.closePath();
}
int pick(double wx, double wy) {
  double x = wx - R, y = wy - (R * SQ3) / 2;
  double q = ((2.0 / 3) * x) / R, r = ((-1.0 / 3) * x + (SQ3 / 3) * y) / R;
  double cxx = q, cz = r, cyy = -cxx - cz;
  double rx = std::floor(cxx + 0.5), ry = std::floor(cyy + 0.5), rz = std::floor(cz + 0.5);
  double dx = std::fabs(rx - cxx), dy = std::fabs(ry - cyy), dz = std::fabs(rz - cz);
  if (dx > dy && dx > dz) rx = -ry - rz; else if (dy > dz) ry = -rx - rz; else rz = -rx - ry;
  int ix = (int)rx, iz = (int)rz;
  return idx(ix, iz + ((ix - (ix & 1)) >> 1));
}

/* ---------- text and widgets ---------- */
void text(Canvas& c, const std::string& s, double x, double y, double size, const std::string& col, Align align, int weight, Family f) {
  c.font(weight, size, f); c.textAlign(align); c.textBaseline(Baseline::Middle); c.fillStyle(col); c.fillText(s, x, y);
}
std::vector<std::string> wrap(Canvas& c, const std::string& s, double size, double w, int weight) {
  c.font(weight, size, Family::Body);
  std::vector<std::string> out;
  size_t p = 0;
  while (true) {
    size_t nl = s.find('\n', p);
    std::string para = s.substr(p, nl == std::string::npos ? std::string::npos : nl - p);
    std::string line;
    size_t q = 0;
    while (true) {
      size_t sp = para.find(' ', q);
      std::string word = para.substr(q, sp == std::string::npos ? std::string::npos : sp - q);
      std::string t = line.empty() ? word : line + " " + word;
      if (c.measureText(t) > w && !line.empty()) { out.push_back(line); line = word; } else line = t;
      if (sp == std::string::npos) break;
      q = sp + 1;
    }
    out.push_back(line);
    if (nl == std::string::npos) break;
    p = nl + 1;
  }
  return out;
}
double para(Canvas& c, const std::string& s, double x, double y, double size, double w, const std::string& col, double lh) {
  auto L = wrap(c, s, size, w);
  for (size_t k = 0; k < L.size(); k++) text(c, L[k], x, y + k * size * lh + size / 2, size, col);
  return L.size() * size * lh;
}
void button(Canvas& c, const Button& b, bool hover) {
  c.fillStyle(b.disabled ? "#20262d" : hover ? C::btnHi : !b.col.empty() ? b.col.c_str() : C::btn);
  c.fillRect(b.x, b.y, b.w, b.h);
  c.strokeStyle(b.disabled ? "#333b44" : hover ? C::accent : C::edge); c.lineWidth(1.5); c.strokeRect(b.x + 0.5, b.y + 0.5, b.w - 1, b.h - 1);
  text(c, b.label, b.x + b.w / 2, b.y + b.h / 2 + 1, b.size, b.disabled ? "#69737d" : C::text, Align::Center, 700);
}

/* ---------- pictures ---------- */
static std::string dataPath;
// sprites in three sizes (256, 128, 64 px): the browser draws them with mipmaps, bilinear scaling alone would flicker
struct Sprite { Img lv[3]; Img top; bool hasTop = false; };
static std::map<std::string, Sprite> sprites;
static std::map<std::string, std::unique_ptr<Img>> dbPics;
static Img titleImg;
static bool readImg(Img& im, const std::string& file) {
  if (im.img.read_from_file(file.c_str()) != BL_SUCCESS) return false;
  im.img.convert(BL_FORMAT_PRGB32);
  im.w = (float)im.img.width(); im.h = (float)im.img.height();
  return true;
}
static void half(const BLImage& src, BLImage& dst) {
  int w = std::max(1, src.width() / 2), h = std::max(1, src.height() / 2);
  dst.create(w, h, BL_FORMAT_PRGB32);
  BLImageData s, d;
  src.get_data(&s); dst.make_mutable(&d);
  for (int y = 0; y < h; y++) {
    const uint8_t* r0 = (const uint8_t*)s.pixel_data + (size_t)(2 * y) * s.stride;
    const uint8_t* r1 = (const uint8_t*)s.pixel_data + (size_t)std::min(2 * y + 1, s.size.h - 1) * s.stride;
    uint8_t* o = (uint8_t*)d.pixel_data + (size_t)y * d.stride;
    for (int x = 0; x < w; x++) {
      int x0 = 2 * x * 4, x1 = std::min(2 * x + 1, s.size.w - 1) * 4;
      for (int k = 0; k < 4; k++) o[x * 4 + k] = (uint8_t)((r0[x0 + k] + r0[x1 + k] + r1[x0 + k] + r1[x1 + k] + 2) >> 2);
    }
  }
}
bool load(const std::string& dataDir) {
  dataPath = dataDir;
  bool ok = readImg(titleImg, dataDir + "/title.jpg");
  std::vector<std::string> ids = SPRITES;
  for (auto& id : ids) {
    Sprite s;
    if (!readImg(s.lv[0], dataDir + "/units/" + id + ".png")) { ok = false; continue; }
    for (int k = 1; k < 3; k++) { half(s.lv[k - 1].img, s.lv[k].img); s.lv[k].w = s.lv[0].w; s.lv[k].h = s.lv[0].h; }
    // parts above the rotor (the Tiger's mast-mounted sight): cut out once, drawn again on top of the disc
    auto it = ROTORS.find(id);
    if (it != ROTORS.end()) for (auto& ro : it->second) if (ro.top) {
      BLImage t(256, 256, BL_FORMAT_PRGB32);
      BLContext g(t);
      g.clear_all();
      BLPath p;
      p.add_circle(BLCircle(ro.tx, ro.ty, ro.tr));
      if (ro.mast) p.add_rect(BLRect(ro.tx - ro.mast, ro.ty, 2 * ro.mast, ro.y - ro.ty));
      g.set_fill_style(BLRgba32(0xFFFFFFFF));
      g.fill_path(p);
      g.set_comp_op(BL_COMP_OP_SRC_IN);
      g.blit_image(BLRect(0, 0, 256, 256), s.lv[0].img);
      g.end();
      s.top.img = t; s.top.w = 256; s.top.h = 256; s.hasTop = true;
    }
    sprites[id] = std::move(s);
  }
  return ok;
}
static const Sprite* spriteOf(const std::string& tid) { auto it = sprites.find(tid); return it == sprites.end() ? nullptr : &it->second; }
const Img* sprite(const std::string& tid) { auto s = spriteOf(tid); return s ? &s->lv[0] : nullptr; }
const Img* dbPicture(const std::string& id) {
  static const std::vector<std::string> DBPIC = {"tiger", "lkh", "lkh_rkt", "nh90", "ka52", "mi8", "ah64e", "uh60m", "z10", "z20"};
  if (std::find(DBPIC.begin(), DBPIC.end(), id) == DBPIC.end()) return sprite(id);
  auto it = dbPics.find(id);
  if (it == dbPics.end()) {
    auto im = std::make_unique<Img>();
    if (!readImg(*im, dataPath + "/db/" + id + ".png")) im.reset();
    it = dbPics.emplace(id, std::move(im)).first;
  }
  return it->second ? it->second.get() : sprite(id);
}
const Img& title() { return titleImg; }

/* ======================= the map, rendered once per battle ======================= */
static BLImage mapLv[3];  // the map canvas and two halvings (for zoomed out views)
static double mapK = 1;
static int mapVersion = 0;
static Img mapSmallImg;
static const Scenario* mapFor = nullptr;
static void labels(Canvas& c) {
  for (int i = 0; i < N; i++) {
    const Hex& h = S->hex[i];
    if (h.name.empty()) continue;
    std::string up = h.name;
    // upper case, with the umlauts of the German names
    std::string o;
    for (size_t k = 0; k < up.size(); k++) {
      unsigned char ch = (unsigned char)up[k];
      if (ch == 0xC3 && k + 1 < up.size()) { unsigned char n = (unsigned char)up[k + 1]; o += (char)0xC3; o += (char)(n >= 0xA0 && n <= 0xBE && n != 0xB7 ? n - 0x20 : n); k++; }
      else o += (char)std::toupper(ch);
    }
    c.font(700, 12, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle);
    c.lineWidth(3); c.strokeStyle("rgba(255,255,255,0.75)"); c.lineJoin(BL_STROKE_JOIN_MITER_CLIP); c.strokeText(o, cx(i), cy(i) - R * 0.62);
    c.fillStyle("#4a4f55"); c.fillText(o, cx(i), cy(i) - R * 0.62);
  }
}
void renderMap() {
  double k = std::min(2.0, 3600 / worldW());
  int w = (int)std::ceil(worldW() * k), h = (int)std::ceil(worldH() * k);
  BLImage cv(w, h, BL_FORMAT_PRGB32);
  Canvas c;
  c.begin(cv, k, 2);
  c.c.fill_all(BLRgba32(0xFF1B2026));
  Img photo;
  if (readImg(photo, dataPath + "/" + S->scen->photo.substr(5))) {
    c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    c.c.blit_image(BLRect(0, 0, worldW(), worldH()), photo.img);
  }
  c.lineWidth(1); c.strokeStyle("rgba(40,50,40,0.22)");
  for (int i = 0; i < N; i++) { hexPath(c, cx(i), cy(i), R); c.stroke(); }
  labels(c);
  c.end();
  mapLv[0] = cv;
  half(mapLv[0], mapLv[1]);
  half(mapLv[1], mapLv[2]);
  mapK = k;
  mapVersion++;
  mapFor = S->scen;
  // the briefing's small map: about 760 pixels wide, halved until it gets there
  BLImage s = mapLv[2];
  while (s.width() > 1520) { BLImage t; half(s, t); s = t; }
  mapSmallImg.img = s; mapSmallImg.w = (float)worldW(); mapSmallImg.h = (float)worldH(); mapSmallImg.dropScaled();
}
bool mapReady() { return !mapLv[0].is_empty() && S && mapFor == S->scen; }
const Img& mapSmall() { return mapSmallImg; }

/* ---------- sharper map when zoomed in ----------
   The map canvas holds about two pixels per world unit. Zoomed in further, the visible part is rebuilt in tiles of
   3 or 4 pixels per unit and sharpened with an unsharp mask (the browser's SVG convolution filter: a 3×3 kernel
   0 −a 0 / −a 1+4a −a / 0 −a 0 with a = 0.55, edges duplicated). Finished tiles are cached, new ones are made from the
   middle of the screen outwards within a time budget per frame. */
static const int TILE = 128, PAD = 4, MAXTILES = 48;
static const double BUDGET = 10;  // ms per frame for new tiles
struct Tile { BLImage img; Img im; int d = 3; SDL_Texture* tex = nullptr; };
static std::list<std::pair<std::string, Tile>> tiles;  // most recently used last
static int tilesFor = -1;
static SDL_Renderer* gpuR = nullptr;
static void dropTile(Tile& t) { if (t.tex) SDL_DestroyTexture(t.tex); t.tex = nullptr; }
static void clearTiles() { for (auto& [k, t] : tiles) dropTile(t); tiles.clear(); }
static Tile makeTile(int tx, int ty, int d) {
  double k = mapK;
  double wx = tx * TILE - PAD, wy = ty * TILE - PAD, ws = TILE + 2 * PAD;
  int n = (int)std::ceil(ws * d);
  BLImage up(n, n, BL_FORMAT_PRGB32);
  {
    BLContext g(up);
    g.fill_all(BLRgba32(0xFF1B2026));
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    // the source rectangle (wx·k … ) of the map canvas onto the whole tile
    double s = d / k;
    g.translate(-wx * d, -wy * d);
    g.scale(s, s);
    g.blit_image(BLPoint(0, 0), mapLv[0]);
    g.end();
  }
  // the unsharp mask, alpha kept
  BLImage out(n, n, BL_FORMAT_PRGB32);
  BLImageData si, so;
  up.get_data(&si); out.make_mutable(&so);
  const double a = 0.55, c0 = 1 + 4 * a;
  for (int y = 0; y < n; y++) {
    const uint8_t* rm = (const uint8_t*)si.pixel_data + (size_t)std::max(0, y - 1) * si.stride;
    const uint8_t* r0 = (const uint8_t*)si.pixel_data + (size_t)y * si.stride;
    const uint8_t* rp = (const uint8_t*)si.pixel_data + (size_t)std::min(n - 1, y + 1) * si.stride;
    uint8_t* o = (uint8_t*)so.pixel_data + (size_t)y * so.stride;
    for (int x = 0; x < n; x++) {
      int xl = std::max(0, x - 1) * 4, xr = std::min(n - 1, x + 1) * 4, xc = x * 4;
      for (int ch = 0; ch < 3; ch++) {
        double v = c0 * r0[xc + ch] - a * (r0[xl + ch] + r0[xr + ch] + rm[xc + ch] + rp[xc + ch]);
        o[xc + ch] = (uint8_t)std::max(0.0, std::min(255.0, std::round(v)));
      }
      o[xc + 3] = r0[xc + 3];
    }
  }
  Tile t; t.img = out; t.d = d; t.im.img = out; t.im.w = (float)n; t.im.h = (float)n;
  return t;
}
// the tiles wanted for the visible world rectangle, the middle first; made within the budget
static bool tilesComplete = true;
static std::vector<std::pair<std::array<int, 2>, Tile*>> wantTiles(double x0, double y0, double x1, double y1, int d) {
  tilesComplete = true;
  if (tilesFor != mapVersion) { clearTiles(); tilesFor = mapVersion; }
  double ww = mapLv[0].width() / mapK, wh = mapLv[0].height() / mapK, mx = (x0 + x1) / 2, my = (y0 + y1) / 2;
  struct W { int tx, ty; double dist; };
  std::vector<W> want;
  for (int ty = std::max(0, (int)std::floor(y0 / TILE)); ty * TILE < std::min(y1, wh); ty++)
    for (int tx = std::max(0, (int)std::floor(x0 / TILE)); tx * TILE < std::min(x1, ww); tx++)
      want.push_back({tx, ty, std::hypot((tx + 0.5) * TILE - mx, (ty + 0.5) * TILE - my)});
  std::stable_sort(want.begin(), want.end(), [](const W& a, const W& b) { return a.dist < b.dist; });
  auto t0 = std::chrono::steady_clock::now();
  int made = 0;
  std::vector<std::pair<std::array<int, 2>, Tile*>> out;
  for (auto& w : want) {
    std::string key = std::to_string(w.tx) + "," + std::to_string(w.ty) + "," + std::to_string(d);
    auto it = std::find_if(tiles.begin(), tiles.end(), [&](auto& e) { return e.first == key; });
    if (it == tiles.end()) {
      if (made && std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() > BUDGET) { tilesComplete = false; continue; }
      tiles.emplace_back(key, makeTile(w.tx, w.ty, d)); made++;
      if ((int)tiles.size() > MAXTILES) { dropTile(tiles.front().second); tiles.pop_front(); }
      it = std::prev(tiles.end());
    } else tiles.splice(tiles.end(), tiles, it);
    out.push_back({{w.tx, w.ty}, &it->second});
  }
  return out;
}
// The CPU scales the map only when the view changes (a turn-based game mostly stands still): the visible part is kept
// as a picture at the resolution of the screen and copied 1:1 while the camera stays where it is.
static BLImage viewCache;
static double viewKey[7] = {0};
void drawMap(Canvas& c, double x0, double y0, double x1, double y1, double px) {
  if (mapLv[0].is_empty()) return;
  BLMatrix2D m = c.c.final_transform();
  double dx0 = m.m00 * x0 + m.m20, dy0 = m.m11 * y0 + m.m21;
  int iw = (int)std::ceil((x1 - x0) * m.m00 + 1), ih = (int)std::ceil((y1 - y0) * m.m11 + 1);
  double key[7] = {m.m00, m.m11, m.m20, m.m21, (double)iw, (double)ih, (double)mapVersion};
  bool same = std::equal(key, key + 7, viewKey) && !viewCache.is_empty();
  if (!same) {
    double ox = std::floor(dx0), oy = std::floor(dy0);
    viewCache.create(iw, ih, BL_FORMAT_PRGB32);
    BLContext g(viewCache);
    g.fill_all(BLRgba32(0xFF1B2026));
    BLMatrix2D t = m; t.m20 -= ox; t.m21 -= oy;
    g.set_transform(t);
    double k = mapK;
    int lv = px * 2 < k * 0.5 ? 2 : px * 2 < k ? 1 : 0;
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, mapLv[0].width() / k, mapLv[0].height() / k), mapLv[lv]);
    bool complete = true;
    if (px >= k * 1.15) {
      int d = px > 3 ? 4 : 3;
      for (auto& [p, tl] : wantTiles(x0, y0, x1, y1, d)) {
        int pp = PAD * tl->d;
        g.blit_image(BLRect(p[0] * TILE, p[1] * TILE, TILE, TILE), tl->img, BLRectI(pp, pp, TILE * tl->d, TILE * tl->d));
      }
      complete = tilesComplete;
    }
    g.end();
    // with tiles still missing the next frame draws again
    if (complete) std::copy(key, key + 7, viewKey); else viewKey[6] = -1;
  }
  c.save();
  c.c.reset_transform();
  c.c.blit_image(BLPointI((int)std::floor(dx0), (int)std::floor(dy0)), viewCache);
  c.restore();
}

/* ---------- the map on the graphics card ---------- */
bool gpu = false;
static int maxTex = 0;
struct GTex { SDL_Texture* t = nullptr; int w = 0, h = 0; };
static GTex gMap[3];
static int gMapVersion = -1;
struct GpuReq { bool active = false; double mx, my, mw, mh, camx, camy, z; };
static GpuReq req;
bool gpuInit(SDL_Renderer* r) {
  gpuR = r;
  const char* name = SDL_GetRendererName(r);
  if (!name || !std::strcmp(name, "software")) { gpu = false; return false; }
  maxTex = (int)SDL_GetNumberProperty(SDL_GetRendererProperties(r), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 2048);
  gpu = true;
  return true;
}
void gpuReset() { gMapVersion = -1; }
static SDL_Texture* texOf(const BLImage& img) {
  SDL_Texture* t = SDL_CreateTexture(gpuR, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, img.width(), img.height());
  if (!t) return nullptr;
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
  SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
  BLImageData d;
  img.get_data(&d);
  SDL_UpdateTexture(t, nullptr, d.pixel_data, (int)d.stride);
  return t;
}
void gpuTestMode() { maxTex = 16384; }  // test runs: leave the map out as with a graphics card (to time the CPU part)
void gpuRequest(double mx, double my, double mw, double mh, double camx, double camy, double z) {
  // the map must fit into a texture, else the CPU draws it
  if (!gpu || mapLv[0].is_empty() || mapLv[0].width() > maxTex || mapLv[0].height() > maxTex) { req.active = false; return; }
  req = {true, mx, my, mw, mh, camx, camy, z};
}
bool gpuActive() { return req.active; }
void gpuSkip() { req.active = false; }
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst) {
  if (!req.active) return;
  req.active = false;
  if (gMapVersion != mapVersion) {
    for (auto& t : gMap) { if (t.t) SDL_DestroyTexture(t.t); t = GTex(); }
    for (int k = 0; k < 3; k++) { gMap[k].t = texOf(mapLv[k]); gMap[k].w = mapLv[k].width(); gMap[k].h = mapLv[k].height(); }
    gMapVersion = mapVersion;
  }
  double sc = dst.w / U::W;  // output pixels per logical pixel
  auto X = [&](double lx) { return (float)(dst.x + lx * sc); };
  auto Y = [&](double ly) { return (float)(dst.y + ly * sc); };
  SDL_Rect clip{(int)std::lround(X(req.mx)), (int)std::lround(Y(req.my)), (int)std::lround(req.mw * sc), (int)std::lround(req.mh * sc)};
  SDL_SetRenderClipRect(r, &clip);
  SDL_SetRenderDrawColor(r, 0x1b, 0x20, 0x26, 255);
  SDL_FRect bg{(float)clip.x, (float)clip.y, (float)clip.w, (float)clip.h};
  SDL_RenderFillRect(r, &bg);
  double z = req.z, px = z * sc, k = mapK;
  auto WX = [&](double wx) { return X(req.mx + (wx - req.camx) * z); };
  auto WY = [&](double wy) { return Y(req.my + (wy - req.camy) * z); };
  int lv = px < k * 0.5 ? 2 : px < k ? 1 : 0;
  if (gMap[lv].t) {
    SDL_FRect mr{WX(0), WY(0), (float)(mapLv[0].width() / k * z * sc), (float)(mapLv[0].height() / k * z * sc)};
    SDL_RenderTexture(r, gMap[lv].t, nullptr, &mr);
  }
  if (px >= k * 1.15) {
    int d = px > 3 ? 4 : 3;
    double x0 = req.camx, y0 = req.camy, x1 = req.camx + req.mw / z, y1 = req.camy + req.mh / z;
    for (auto& [p, t] : wantTiles(x0, y0, x1, y1, d)) {
      if (!t->tex) t->tex = texOf(t->img);
      if (!t->tex) continue;
      SDL_FRect sr{(float)(PAD * t->d), (float)(PAD * t->d), (float)(TILE * t->d), (float)(TILE * t->d)};
      SDL_FRect dr{WX(p[0] * TILE), WY(p[1] * TILE), (float)(TILE * z * sc), (float)(TILE * z * sc)};
      SDL_RenderTexture(r, t->tex, &sr, &dr);
    }
  }
  SDL_SetRenderClipRect(r, nullptr);
}

/* ======================= markers drawn over the map every frame ======================= */
void blown(Canvas& c, int i) {
  double x = cx(i), y = cy(i);
  c.fillStyle("rgba(60,50,40,0.75)"); c.beginPath(); c.ellipse(x, y, R * 0.55, R * 0.32, 0, 0, U::TAU); c.fill();
  c.strokeStyle("#ff4b3a"); c.lineWidth(4); c.beginPath(); c.moveTo(x - 10, y - 10); c.lineTo(x + 10, y + 10); c.moveTo(x + 10, y - 10); c.lineTo(x - 10, y + 10); c.stroke();
}
void bridge(Canvas& c, int i, const std::string& kind) {
  if (kind == "fixed") return;  // the photo maps show the fixed bridges
  // orient the deck along the land neighbours on opposite sides
  std::vector<int> land; for (int j : nb(i)) if (!S->hex[j].river) land.push_back(j);
  double ang = 0;
  if (land.size() >= 2) {
    double best = 0;
    for (int a : land) for (int b : land) { double d = std::hypot(cx(a) - cx(b), cy(a) - cy(b)); if (d > best) { best = d; ang = std::atan2(cy(b) - cy(a), cx(b) - cx(a)); } }
  }
  c.save(); c.translate(cx(i), cy(i)); c.rotate(ang);
  double L = R * 1.25, w = kind == "assault" ? 11 : 13;
  c.fillStyle("rgba(0,0,0,0.25)"); c.fillRect(-L / 2 + 2, -w / 2 + 3, L, w);
  c.fillStyle(kind == "assault" ? "#6d7556" : "#bdb6aa"); c.fillRect(-L / 2, -w / 2, L, w);
  c.strokeStyle(kind == "assault" ? "#3b4230" : "#7a7469"); c.lineWidth(2); c.strokeRect(-L / 2, -w / 2, L, w);
  if (kind == "assault") for (double s = -L / 2 + 5; s < L / 2; s += 6) { c.beginPath(); c.moveTo(s, -w / 2); c.lineTo(s, w / 2); c.lineWidth(1); c.stroke(); }
  c.restore();
}
// the browser writes "⏱" before the turns left; no font of the game has it, so a small stopwatch is drawn instead
static void stopwatch(Canvas& c, double x, double y, double s) {
  c.strokeStyle("#333"); c.lineWidth(1.2 * s);
  c.beginPath(); c.arc(x, y + 0.6 * s, 3.6 * s, 0, U::TAU); c.stroke();
  c.beginPath(); c.moveTo(x, y + 0.6 * s); c.lineTo(x + 1.6 * s, y - 1.0 * s); c.moveTo(x - 1.2 * s, y - 4.4 * s); c.lineTo(x + 1.2 * s, y - 4.4 * s); c.stroke();
}
void mine(Canvas& c, int i, const Mine& m, bool own) {
  double x = cx(i), y = cy(i) + R * 0.45;
  const std::string& col = side(m.side);
  c.save(); c.globalAlpha(own ? 0.9 : 0.95);
  for (int s = -1; s <= 1; s++) {
    c.beginPath(); c.moveTo(x + s * 11 - 5, y + 4); c.lineTo(x + s * 11, y - 5); c.lineTo(x + s * 11 + 5, y + 4); c.closePath();
    c.fillStyle(m.lane ? "#f0e6c8" : col); c.fill(); c.strokeStyle("#fff"); c.lineWidth(1.2); c.stroke();
  }
  if (m.remote) {
    std::string n = std::to_string(std::max(0, m.expires - S->turn));
    c.font(700, 11, Family::Body);
    double w = c.measureText(n), sw = 9;
    stopwatch(c, x - (w + sw) / 2 + sw / 2 - 0.5, y - 13, 1);
    text(c, n, x - (w + sw) / 2 + sw + w / 2, y - 13, 11, "#333", Align::Center, 700);
  }
  if (m.lane) text(c, "LANE", x, y - 12, 10, "#333", Align::Center, 700);
  c.restore();
}
void objective(Canvas& c, int i, const Hex& h) {
  double x = cx(i) + R * 0.42, y = cy(i) - R * 0.35;
  const std::string& col = side(h.obj->owner);
  c.strokeStyle("#333"); c.lineWidth(2); c.beginPath(); c.moveTo(x, y + 16); c.lineTo(x, y - 14); c.stroke();
  c.fillStyle(col); c.beginPath(); c.moveTo(x, y - 14); c.lineTo(x + 17, y - 9); c.lineTo(x, y - 4); c.closePath(); c.fill();
  c.strokeStyle("#fff"); c.lineWidth(1.2); c.stroke();
  text(c, "★", x + 6, y - 9, 8, "#fff", Align::Center, 700);
}

/* ======================= units ======================= */
// main rotor blades over a picture: spinning with a blurred disc in flight, still when landed
void rotors(Canvas& c, const std::vector<Rotor>& list, double sc, double t, bool still, double seed) {
  for (auto& ro : list) {
    double hx = (ro.x - 128) * sc, hy = (ro.y - 128) * sc, r = ro.r * sc, ry = ro.ry;
    int dir = ro.dir ? ro.dir : 1;
    c.save(); c.translate(hx, hy); c.scale(1, ry);  // the rotor plane, seen at an angle
    if (!still) {
      // in flight: a translucent, motion-blurred disc as on photos, with faint sweeping blade streaks
      Grad g = radial(0, 0, r * 0.08, 0, 0, r);
      g.stop(0, "rgba(40,42,38,0.30)").stop(0.55, "rgba(40,42,38,0.15)").stop(0.93, "rgba(40,42,38,0.20)").stop(1, "rgba(40,42,38,0)");
      c.fillStyle(g); c.beginPath(); c.arc(0, 0, r, 0, U::TAU); c.fill();
      c.strokeStyle("rgba(225,200,90,0.22)"); c.lineWidth(std::max(1.0, 2.2 * sc / ry));  // painted tips blur into a ring
      c.beginPath(); c.arc(0, 0, r * 0.965, 0, U::TAU); c.stroke();
      double base = dir * (t * 7 + seed);
      for (int b = 0; b < ro.n; b++) {
        double a = base + (U::TAU / ro.n) * b, sw = 0.55 * dir;
        Grad sg = conic(a - sw, 0, 0);
        c.beginPath(); c.moveTo(0, 0); c.arc(0, 0, r * 0.95, std::min(a - sw, a), std::max(a - sw, a)); c.closePath();
        double f = std::fabs(sw) / U::TAU;
        if (dir > 0) { sg.stop(0, "rgba(30,32,28,0)").stop(f * 0.85, "rgba(30,32,28,0.16)").stop(f, "rgba(30,32,28,0.04)"); }
        else { sg.stop(0, "rgba(30,32,28,0.04)").stop(f * 0.15, "rgba(30,32,28,0.16)").stop(f, "rgba(30,32,28,0)"); }
        sg.stop(std::min(1.0, f + 0.001), "rgba(30,32,28,0)");
        c.fillStyle(sg);
        c.fill();
      }
    } else {
      // on the ground: still blades, tapered, grey with a painted tip
      for (int b = 0; b < ro.n; b++) {
        double a = 0.35 + seed + (U::TAU / ro.n) * b, w = std::max(1.6, 7 * sc);
        c.save(); c.rotate(a);
        c.fillStyle("rgba(0,0,0,0.18)"); c.fillRect(r * 0.08 + 1.5, -w / 2 + 2, r * 0.9, w);  // a faint shadow on the fuselage
        c.beginPath(); c.moveTo(r * 0.06, -w * 0.45); c.lineTo(r, -w * 0.5); c.lineTo(r, w * 0.5); c.lineTo(r * 0.06, w * 0.55); c.closePath();
        Grad bg = linear(0, -w / 2, 0, w / 2); bg.stop(0, "#6a6e66").stop(0.45, "#4b4f48").stop(1, "#30332e");
        c.fillStyle(bg); c.fill();
        c.fillStyle("#d9b843"); c.fillRect(r * 0.93, -w * 0.5, r * 0.07, w);
        c.restore();
      }
    }
    c.fillStyle("#2a2d29"); c.beginPath(); c.arc(0, 0, std::max(2.0, 7 * sc), 0, U::TAU); c.fill();
    c.fillStyle("#555a52"); c.beginPath(); c.arc(-1 * sc, -1.5 * sc, std::max(1.0, 3.5 * sc), 0, U::TAU); c.fill();
    c.restore();
  }
}

// the picture of the right size: 256, 128 or 64 pixels
static const Img& level(const Sprite& s, Canvas& c, double w) {
  const BLMatrix2D m = c.c.final_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10)), dev = w * k;
  return dev > 128 ? s.lv[0] : dev > 64 ? s.lv[1] : s.lv[2];
}

// one unit, centred at x,y in world units, scale s
void unit(Canvas& c, Unit& u, double x, double y, double s, const UnitOpt& o) {
  double Rs = R * s;
  const Type& T = *u.type;
  const std::string& col = side(u.side);
  bool air = isFlying(u);
  double t = o.time;
  c.save();
  // party plate
  if (o.plates) {
    if (T.isAir) { c.beginPath(); c.arc(x, y, Rs * 0.62, 0, U::TAU); }
    else hexPath(c, x, y, Rs * 0.84);
    c.fillStyle(rgba(col, o.dim ? 0.18 : 0.42)); c.fill();
    c.lineWidth(1.6 * s); c.strokeStyle(o.dim ? "rgba(255,255,255,0.45)" : "rgba(255,255,255,0.9)");
    if (T.isAir) c.lineDash({4 * s, 3 * s});
    c.stroke(); c.lineDash({});
  }
  if (air) { c.fillStyle("rgba(0,0,0,0.16)"); c.beginPath(); c.ellipse(x + 6 * s, y + 12 * s, 16 * s, 6 * s, 0, 0, U::TAU); c.fill(); }
  const Sprite* sp = spriteOf(T.farp && !farpReady(u) ? "farp_mob_" + u.side : u.tid);  // each army has its own trucks
  int face = u.side == S->scen->player ? 1 : -1;
  c.translate(x, y - (air ? 4 * s : 0));
  if (o.dim) c.globalAlpha(0.55);
  if (sp) {
    double w = Rs * (T.isAir ? 1.75 : T.mob == "foot" ? 1.35 : 1.55);
    c.scale(face, 1);
    const Img& im = level(*sp, c, w);
    // the canvas's shadow: offset and blur in device pixels; the offset turns with the picture
    if (o.plates) c.drawImageShadowDev(im, -w / 2, -w / 2, w, w, BLRgba32(0, 0, 0, 140), 5 * s, 2 * s * face, (air ? 9 : 3) * s);
    c.drawImage(im, -w / 2, -w / 2, w, w);
    auto rot = ROTORS.find(u.tid);
    if (rot != ROTORS.end()) {
      rotors(c, rot->second, w / 256, t, u.landed, u.id);
      // parts above the rotor (the Tiger's mast-mounted sight) are drawn again on top of the disc
      if (sp->hasTop) c.drawImage(sp->top, -w / 2, -w / 2, w, w);
    }
    c.scale(face, 1);
  }
  c.restore();
  // strength and status
  double bx = x + Rs * 0.18, by = y + Rs * 0.38;
  c.fillStyle("#fff"); c.fillRect(bx, by, 20 * s, 13 * s);
  c.strokeStyle(col); c.lineWidth(1.5); c.strokeRect(bx, by, 20 * s, 13 * s);
  { int v = shownStr(u); text(c, std::to_string(v), bx + 10 * s, by + 7 * s, 11 * s, v <= 3 ? "#c0392b" : "#111", Align::Center, 700); }
  double sx = x - Rs * 0.55;
  auto flag = [&](const std::string& txt, const char* bg) { c.fillStyle(bg); c.fillRect(sx, by, 13 * s, 13 * s); text(c, txt, sx + 6.5 * s, by + 7 * s, 10 * s, "#fff", Align::Center, 700); sx += 14 * s; };
  if (o.own) {
    if (T.isAir && T.fuel && u.fuel <= T.move) flag("F", "#d35400");
    if (T.ammo && u.ammo <= 0) flag("A", "#c0392b");
    if (u.landed) flag(u.grounded ? "!" : "L", u.grounded ? "#c0392b" : "#566573");
    if (u.cargo) flag("+", "#1e8449");
    if (u.entrench > 0 && !T.isAir) flag(std::to_string(u.entrench), "#7d6e4f");
  }
  for (int k = 0; k < stars(u); k++) text(c, "★", x - Rs * 0.2 + k * 8 * s, y - Rs * 0.58, 9 * s, "#f5c542", Align::Center, 700);
  // an attack helicopter that has already fired this turn: a struck-through crosshair
  if (o.own && T.isAir && !T.cap && u.attacked && !u.landed) {
    double fx = x + Rs * 0.5, fy = y - Rs * 0.52, r = 10 * s;
    c.save();
    c.fillStyle("#a0281e"); c.strokeStyle("#fff"); c.lineWidth(1.5 * s);
    c.beginPath(); c.arc(fx, fy, r, 0, U::TAU); c.fill(); c.stroke();
    c.lineWidth(1.3 * s);
    c.beginPath(); c.arc(fx, fy, r * 0.5, 0, U::TAU);
    c.moveTo(fx - r * 0.8, fy); c.lineTo(fx + r * 0.8, fy); c.moveTo(fx, fy - r * 0.8); c.lineTo(fx, fy + r * 0.8); c.stroke();
    c.lineWidth(2.2 * s); c.beginPath(); c.moveTo(fx - r * 0.7, fy + r * 0.7); c.lineTo(fx + r * 0.7, fy - r * 0.7); c.stroke();
    c.restore();
  }
}

/* ======================= effects ======================= */
static double lerp(double a, double b, double t) { return a + (b - a) * t; }
void fx(Canvas& c, const Fx& f, double now) {
  double age = now - f.t0;
  if (age < 0) return;
  double x0 = cx(f.from), y0 = cy(f.from) - (f.fromAir ? 10 : 0), x1 = cx(f.to), y1 = cy(f.to) - (f.toAir ? 14 : 0);
  double dur = f.dur ? f.dur : (f.kind == "shell" ? 0.55 : f.kind == "aa" ? 0.3 : f.kind == "shot" ? 0.15 : 0.35);
  double p = std::max(0.0, std::min(1.0, age / dur));
  bool shell = f.kind == "shell";
  double x = lerp(x0, x1, p), y = lerp(y0, y1, p) - (shell ? std::sin(p * M_PI) * 60 : 0);
  if (age > dur + 0.25) return;
  if (p < 1) {
    if (f.kind == "shot") { c.strokeStyle("#ffe27a"); c.lineWidth(2.5); c.beginPath(); c.moveTo(lerp(x0, x1, std::max(0.0, p - 0.35)), lerp(y0, y1, std::max(0.0, p - 0.35))); c.lineTo(x, y); c.stroke(); }
    else {
      const char* trail = f.kind == "drone" ? "rgba(60,60,60,0.5)" : f.kind == "aa" ? "rgba(255,255,255,0.8)" : "rgba(240,240,240,0.75)";
      c.strokeStyle(trail); c.lineWidth(f.kind == "aa" ? 2 : 2.5); c.beginPath();
      for (int k = 0; k <= 10; k++) { double q = (p * k) / 10, yy = lerp(y0, y1, q) - (shell ? std::sin(q * M_PI) * 60 : 0); if (k == 0) c.moveTo(lerp(x0, x1, q), yy); else c.lineTo(lerp(x0, x1, q), yy); }
      c.stroke();
      c.fillStyle(f.kind == "drone" ? "#333" : "#ff9a3c"); c.beginPath(); c.arc(x, y, f.kind == "drone" ? 4 : 3, 0, U::TAU); c.fill();
    }
  }
}
void boom(Canvas& c, const Boom& b, double now) {
  double age = now - b.t0;
  if (age < 0 || age > 1.1) return;
  double x = cx(b.i), y = cy(b.i) - (b.air ? 14 : 0), s = b.size ? b.size : 1;
  double r = (8 + age * 50) * s;
  c.fillStyle(BLRgba32(255, (uint32_t)std::lround(std::max(0.0, std::min(255.0, std::floor(200 - age * 150 + 0.5)))), 60, (uint32_t)std::lround(std::max(0.0, 0.85 - age) * 255))); c.beginPath(); c.arc(x, y, r * 0.6, 0, U::TAU); c.fill();
  c.fillStyle(BLRgba32(90, 90, 90, (uint32_t)std::lround(std::max(0.0, 0.5 - age * 0.45) * 255))); c.beginPath(); c.arc(x + age * 10, y - age * 20, r * 0.8, 0, U::TAU); c.fill();
}
}  // namespace D
}  // namespace AG
