// GARDEN SIEGE (native): drawing helpers (js/draw.js) with the painted small sprites of js/gfx.js, the lawn
// backgrounds (gfx.js buildBg: the painted area, checkered tiles, the pool) and the fog with holes around lanterns.
#include <cstdio>
#include "game.h"

namespace GS {
namespace D {
const char* OUT = "#22301a";

static void fs(Canvas& c, const Col& fill, const Col& stroke, float lw) {
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.arc(x, y, std::max(0.1f, r), 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void ellipse(Canvas& c, float x, float y, float rx, float ry, Col fill, Col stroke, float lw, float rot) {
  c.beginPath(); c.ellipse(x, y, std::max(0.1f, rx), std::max(0.1f, ry), rot, 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.roundRect(x, y, w, h, r);
  fs(c, fill, stroke, lw);
}
void poly(Canvas& c, const std::vector<float>& pts, Col fill, Col stroke, float lw) {
  c.beginPath(); c.moveTo(pts[0], pts[1]);
  for (size_t i = 2; i + 1 < pts.size(); i += 2) c.lineTo(pts[i], pts[i + 1]);
  c.closePath();
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.lineJoin(BL_STROKE_JOIN_ROUND); c.stroke(); }
}
void poly(Canvas& c, std::initializer_list<float> pts, Col fill, Col stroke, float lw) { poly(c, std::vector<float>(pts), fill, stroke, lw); }
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col, float lw) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(lw); c.strokeStyle(col.v); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
}
void shadow(Canvas& c, float x, float y, float w, float a) {
  c.fillStyle(rgba(0, 0, 0, a)); c.beginPath(); c.ellipse(x, y, w, w * 0.28f, 0, 0, U::TAU); c.fill();
}

TextOpt body(int weight) { TextOpt o; o.outline = false; o.font = Family::Body; o.weight = weight; return o; }
TextOpt plain() { TextOpt o; o.outline = false; return o; }
void text(Canvas& c, const Str& s, float x, float y, float size, Col col, Align align, TextOpt opt) {
  c.font(opt.font == Family::Body ? opt.weight : 400, size, opt.font);
  c.textAlign(align); c.textBaseline(opt.base);
  if (opt.outline) {
    c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(opt.lw > 0 ? opt.lw : std::max(3.f, size * 0.16f)); c.strokeStyle(opt.oc);
    c.strokeText(s, x, y);
  }
  c.fillStyle(col.v); c.fillText(s, x, y);
}
float para(Canvas& c, const Str& s, float x, float y, float w, float size, Col col, float lh) {
  c.font(700, size, Family::Body); c.textAlign(Align::Left); c.textBaseline(Baseline::Top); c.fillStyle(col.v);
  float yy = y;
  size_t a = 0;
  while (a <= s.size()) {
    size_t nl = s.find('\n', a);
    Str par = s.substr(a, nl == Str::npos ? Str::npos : nl - a);
    Str line;
    size_t b = 0;
    while (b <= par.size()) {
      size_t sp = par.find(' ', b);
      Str word = par.substr(b, sp == Str::npos ? Str::npos : sp - b);
      Str test = line.empty() ? word : line + " " + word;
      if (c.measureText(test) > w && !line.empty()) { c.fillText(line, x, yy); yy += size * lh; line = word; }
      else line = test;
      if (sp == Str::npos) break;
      b = sp + 1;
    }
    c.fillText(line, x, yy); yy += size * lh;
    if (nl == Str::npos) break;
    a = nl + 1;
  }
  return yy;
}

/* ---------- UI widgets ---------- */
void button(Canvas& c, const Btn& b, bool hover, Col color, bool disabled, float size) {
  float x = b.x, y = b.y, w = b.w, h = b.h;
  Col col = color.on ? color : Col(disabled ? "#9a9a8a" : "#6fbf3a");
  c.save();
  if (hover && !disabled) { c.translate(x + w / 2, y + h / 2); c.scale(1.05, 1.05); c.translate(-(x + w / 2), -(y + h / 2)); }
  rr(c, x + 3, y + 5, w, h, 14, "rgba(0,0,0,0.3)", nullptr, 0);
  rr(c, x, y, w, h, 14, col, OUT, 3.5f);
  rr(c, x + 5, y + 4, w - 10, h * 0.42f, 10, "rgba(255,255,255,0.22)", nullptr, 0);
  text(c, b.label, x + w / 2, y + h / 2 + 2, size > 0 ? size : std::min(30.f, h * 0.5f), disabled ? "#e8e8dc" : "#fff");
  c.restore();
}
void panel(Canvas& c, float x, float y, float w, float h, const char* col) {
  rr(c, x + 5, y + 8, w, h, 22, "rgba(0,0,0,0.35)", nullptr, 0);
  rr(c, x, y, w, h, 22, "#8a5a2b", OUT, 4);
  rr(c, x + 10, y + 10, w - 20, h - 20, 16, col, "#5d3a17", 2.5f);
}

/* ---------- small sprites (the painted ones of gfx.js) ---------- */
void sun(Canvas& c, float x, float y, float r, float t, bool) { Gfx::sprAt(c, "sun", x, y, r / 26, t * 0.5f); }
void coin(Canvas& c, float x, float y, const Str& kind, float t) {
  if (kind == "diamond") { Gfx::sprAt(c, "diamond", x, y, 1); return; }
  c.save(); c.translate(x, y); c.scale(std::max(0.12f, std::fabs(std::cos(t * 3))), 1); Gfx::spr(c, kind == "gold" ? "coin_gold" : "coin_silver"); c.restore();
}
void shovel(Canvas& c, float x, float y, float s) { Gfx::sprAt(c, "shovel", x, y, s); }
// the pointer of the native version: cream with a leaf-green stripe, a brown outline and a soft shadow; also drawn for
// keyboard and gamepad in place of the browser's small arrow
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2.5, 3); shape(); c.fillStyle("rgba(0,0,0,0.35)"); c.fill(); c.restore();
  shape(); c.fillStyle("#fffbe6"); c.fill();
  c.beginPath(); c.moveTo(4.6, 9); c.lineTo(4.6, 19.5); c.lineCap(BL_STROKE_CAP_ROUND); c.lineWidth(3); c.strokeStyle("#5fb336"); c.stroke();
  shape(); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle("#3a2a10"); c.stroke();
  c.restore();
}
void hand(Canvas& c, float x, float y) { pointer(c, x, y); }
void grave(Canvas& c, float x, float y) { Gfx::sprAt(c, "grave", x, y + 2); }
void crater(Canvas& c, float x, float y, float a) { c.save(); c.globalAlpha(c.globalAlpha() * a); Gfx::sprAt(c, "crater", x, y); c.restore(); }
void mower(Canvas& c, float x, float y, const Str& kind) { Gfx::sprAt(c, kind == "pool" ? "mower_pool" : kind == "roof" ? "mower_roof" : "mower", x, y); }
void vase(Canvas& c, float x, float y, const Str& kind) { Gfx::sprAt(c, kind == "plant" ? "vase_plant" : kind == "zombie" ? "vase_zombie" : "vase_normal", x, y); }
void brain(Canvas& c, float x, float y) { Gfx::sprAt(c, "brain", x, y, 0.95f); }
void packetFrame(Canvas& c, float x, float y, float w, float h, bool enabled) {
  rr(c, x, y, w, h, 7, enabled ? "#f2e6b7" : "#bcb39a", "#5a4520", 2.5f);
  rr(c, x + 4, y + 4, w - 8, h - 26, 5, enabled ? "#a7d97b" : "#8f9f84", nullptr, 0);
}

/* ---------- a seed packet (game.js D.packet) ---------- */
void packet(Canvas& c, const Str& id, float x, float y, PacketOpt o) {
  float w = o.w > 0 ? o.w : 62, h = o.h > 0 ? o.h : 86;
  c.save();
  if (o.selected) c.translate(0, -6);
  packetFrame(c, x, y, w, h, o.enabled);
  c.save(); c.clipRect(x + 4, y + 4, w - 8, h - 26);
  if (o.zombie) { if (!Gfx::fitZombie(c, id, x + 4, y + 4, w - 8, h - 26, false)) G::drawPlantIcon(c, id, x + w / 2, y + h - 16, 0.38f, true); }
  else G::drawPlantIcon(c, id, x + w / 2, y + h - 26, P(id).wide ? 0.28f : 0.42f);
  c.restore();
  if (o.showCost) {
    int cost = o.cost >= 0 ? o.cost : P(id).cost;
    text(c, std::to_string(cost), x + w / 2, y + h - 11, 15, o.enabled ? "#2a2a1a" : "#5a5a4a", Align::Center, body(900));
  }
  if (o.cd > 0) { c.fillStyle(rgba(0, 0, 0, 0.45f)); c.fillRect(x + 2, y + 2, w - 4, (h - 4) * o.cd); }
  if (!o.enabled && !(o.cd > 0)) { c.fillStyle(rgba(0, 0, 0, 0.25f)); c.fillRect(x + 2, y + 2, w - 4, h - 4); }
  if (o.selected) rr(c, x - 2, y - 2, w + 4, h + 4, 8, nullptr, "#fff", 3);
  c.restore();
}

/* ---------- backgrounds (gfx.js) ---------- */
static std::map<Str, Img> bgImgs;  // painted areas and the pool water
static std::map<Str, std::unique_ptr<Img>> bgCache;
static bool loadImg(Img& im, const Str& file) {
  if (im.img.read_from_file(file.c_str()) != BL_SUCCESS) return false;
  im.img.convert(BL_FORMAT_PRGB32);
  im.w = (float)im.img.width(); im.h = (float)im.img.height();
  return true;
}
bool loadBackgrounds(const Str& dir) {
  bool ok = true;
  for (const char* n : {"day", "night", "pool", "fog", "roof"}) ok &= loadImg(bgImgs[n], dir + "/img/bg_" + n + ".png");
  ok &= loadImg(bgImgs["water"], dir + "/img/water.png");
  return ok;
}
static void buildBg(Canvas& c, const Str& area, int rows) {
  bool night = area == "night" || area == "fog", roof = area == "roof";
  c.drawImage(bgImgs[area], 0, 0, W, H);
  const Geo& G0 = geoOf(rows, area);
  // checkered lawn tiles on top of the painted lawn
  for (int r = 0; r < rows; r++)
    for (int col = 0; col < 9; col++) {
      if (G0.water[r]) continue;
      float x = G0.x0 + col * G0.cw, y = G0.y0 + r * G0.ch;
      bool light = (r + col) % 2 == 0;
      c.fillStyle(roof ? (light ? rgba(255, 230, 200, 0.07f) : rgba(60, 20, 0, 0.07f)) : light ? rgba(255, 255, 200, night ? 0.045f : 0.09f) : rgba(0, 40, 0, night ? 0.07f : 0.06f));
      c.fillRect(x, y, G0.cw, G0.ch);
    }
  int r0 = -1, r1 = -1;
  for (int r = 0; r < rows; r++) if (G0.water[r]) { if (r0 < 0) r0 = r; r1 = r; }
  if (r0 >= 0) {
    float x = G0.x0, y = G0.y0 + r0 * G0.ch, w = 9 * G0.cw, h = (r1 - r0 + 1) * G0.ch;
    c.save(); c.clipRect(x, y, w, h);
    const Img& wi = bgImgs["water"];
    const float ts = 230;
    if (wi.ok()) for (float yy = y; yy < y + h; yy += ts) for (float xx = x; xx < x + w; xx += ts) c.drawImage(wi, xx, yy, ts, ts);
    if (night) { c.fillStyle(rgba(8, 18, 60, 0.55f)); c.fillRect(x, y, w, h); }
    c.fillStyle(linear(0, y, 0, y + 26).stop(0, rgba(0, 30, 60, 0.35f)).stop(1, rgba(0, 30, 60, 0)));
    c.fillRect(x, y, w, 26);
    c.restore();
    c.lineJoin(BL_STROKE_JOIN_ROUND);
    c.strokeStyle("#3a4a52"); c.lineWidth(14); c.strokeRect(x - 6, y - 6, w + 12, h + 12);
    c.strokeStyle(night ? "#9aa6b8" : "#eef2f4"); c.lineWidth(10); c.strokeRect(x - 6, y - 6, w + 12, h + 12);
  }
}
// the lawn and the house, drawn once at the resolution of the screen
void background(Canvas& c, const Str& area, int rows) {
  double k = c.scale();
  Str key = area + std::to_string(rows) + "|" + std::to_string((int)std::lround(k * 1000));
  auto it = bgCache.find(key);
  if (it == bgCache.end()) {
    Str keep = "day5|" + std::to_string((int)std::lround(k * 1000));  // the title's lawn stays
    for (auto i = bgCache.begin(); i != bgCache.end();) { if (i->first != keep) i = bgCache.erase(i); else ++i; }
    auto im = std::make_unique<Img>();
    im->img.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
    im->w = W; im->h = H;
    Canvas g;
    g.begin(im->img, k, 0);
    g.c.fill_all(BLRgba32(0xFF000000));
    buildBg(g, area, rows);
    g.end();
    it = bgCache.emplace(key, std::move(im)).first;
  }
  c.drawImage(*it->second, 0, 0, W, H);
}

/* ---------- fog over the right part of the lawn, with holes around lanterns ---------- */
// The browser clips with an even-odd path (the fog area minus circles). Blend2D clips to rectangles only, so the fog
// is painted into a layer, the holes are cut out of the layer, and the layer is drawn over the board.
static BLImage fogLayer;
void fog(Canvas& c, float t) {
  if (!G::spec.fogCols || G::fogClear > 0) return;
  const Geo& geo = *G::geo;
  float x0 = geo.x0 + (9 - G::spec.fogCols) * geo.cw, y0 = geo.y0 - 6, h = H - y0;
  float lx = x0 - 90, lw = W - lx;
  double k = c.scale();  // the layer at the resolution of the screen
  int iw = (int)std::ceil(lw * k), ih = (int)std::ceil(h * k);
  if (fogLayer.width() != iw || fogLayer.height() != ih) fogLayer.create(iw, ih, BL_FORMAT_PRGB32);
  {
    Canvas g;
    g.begin(fogLayer, k, 0);
    g.c.clear_all();
    g.translate(-lx, -y0);
    g.fillStyle(linear(x0 - 90, 0, x0 + 30, 0).stop(0, rgba(190, 200, 220, 0)).stop(1, rgba(190, 200, 220, 0.66f)));
    g.fillRect(lx, y0, lw, h);
    for (int i = 0; i < 24; i++) {
      float x = x0 + std::fmod(i * 97 + t * 14, W - x0 + 40) - 10, y = y0 + 40 + std::fmod((float)(i * 53), h - 60);
      circle(g, x, y, 70 + (i % 4) * 18, "rgba(215,222,236,0.35)", nullptr, 0);
    }
    g.c.set_comp_op(BL_COMP_OP_DST_OUT);
    g.fillStyle(BLRgba32(0xFFFFFFFF));
    for (auto& [px, py] : G::lanterns) { g.beginPath(); g.arc(px, py - 40, 160, 0, U::TAU); g.fill(); }
    g.end();
  }
  c.c.blit_image(BLRect(lx, y0, iw / k, ih / k), fogLayer);
}
}  // namespace D
}  // namespace GS
