#include "canvas.h"
#include <atomic>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <map>
#include <memory>

/* ---------- colours ---------- */
static int hexv(char ch) { return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : ch >= 'A' && ch <= 'F' ? ch - 'A' + 10 : 0; }

BLRgba32 css(const char* s) {
  if (!s) return BLRgba32(0);
  while (*s == ' ') s++;
  if (s[0] == '#') {
    size_t n = std::strlen(s + 1);
    if (n == 3) return BLRgba32(hexv(s[1]) * 17, hexv(s[2]) * 17, hexv(s[3]) * 17, 255);
    if (n >= 6) return BLRgba32(hexv(s[1]) * 16 + hexv(s[2]), hexv(s[3]) * 16 + hexv(s[4]), hexv(s[5]) * 16 + hexv(s[6]), 255);
    return BLRgba32(0);
  }
  if (!std::strncmp(s, "rgb", 3)) {
    const char* p = std::strchr(s, '(');
    if (!p) return BLRgba32(0);
    double v[4] = {0, 0, 0, 1};
    p++;
    for (int i = 0; i < 4 && *p && *p != ')'; i++) {
      char* e;
      v[i] = std::strtod(p, &e);
      p = e;
      while (*p == ' ' || *p == ',') p++;
    }
    auto c8 = [](double x) { return (uint32_t)U::clamp((float)std::lround(x), 0, 255); };
    return BLRgba32(c8(v[0]), c8(v[1]), c8(v[2]), c8(U::clamp((float)v[3], 0, 1) * 255));
  }
  if (!std::strcmp(s, "transparent")) return BLRgba32(0);
  return BLRgba32(0, 0, 0, 255);
}


Grad linear(double x0, double y0, double x1, double y1) {
  Grad g;
  g.g = BLGradient(BLLinearGradientValues(x0, y0, x1, y1));
  return g;
}
Grad radial(double x0, double y0, double r0, double x1, double y1, double r1) {
  // the canvas goes from the start circle (x0, y0, r0) to the end circle (x1, y1, r1);
  // in Blend2D the end circle is the main one and the start circle the focal one
  Grad g;
  g.g = BLGradient(BLRadialGradientValues(x1, y1, x0, y0, r1, r0));
  return g;
}

/* ---------- fonts ---------- */
struct Faces {
  // Italiana (titles, numbers), Barlow Semi Condensed 500 / 600 / 700 (text), Cormorant Garamond (stories)
  BLFontFace face[2][3], fallback;
  bool ok = false;
  BLBitSet cover[2][3];
};
static Faces faces;
static std::map<std::pair<const void*, int>, BLFont> fontCache;

BLArray<uint8_t> loadBytes(const std::string& path) {
  BLArray<uint8_t> a;
  size_t n = 0;
  if (void* p = SDL_LoadFile(path.c_str(), &n)) { a.append_data((const uint8_t*)p, n); SDL_free(p); }
  return a;
}
static BLResult loadFace(BLFontFace& f, const std::string& path) {
  BLFontData d;
  BLResult r = d.create_from_data(loadBytes(path));
  return r != BL_SUCCESS ? r : f.create_from_data(d, 0);
}
bool loadFonts(const std::string& dir) {
  const char* names[2][3] = {{"LilitaOne-400.ttf", "LilitaOne-400.ttf", "LilitaOne-400.ttf"}, {"Fredoka-500.ttf", "Fredoka-600.ttf", "Fredoka-700.ttf"}};
  bool ok = true;
  for (int f = 0; f < 2; f++)
    for (int i = 0; i < 3; i++) {
      ok &= loadFace(faces.face[f][i], dir + "/" + names[f][i]) == BL_SUCCESS;
      faces.face[f][i].get_character_coverage(&faces.cover[f][i]);
    }
  // symbols the font does not have (★): the browser falls back to a system font, here DejaVu Sans Bold
  loadFace(faces.fallback, dir + "/DejaVuSans-Bold-symbols.ttf");
  faces.ok = ok;
  return ok;
}

static int weightIndex(Family f, int w) { return f != Family::Sans ? 0 : w >= 700 ? 2 : w >= 600 ? 1 : 0; }

static BLFont& fontFor(const BLFontFace& face, double size) {
  int key = (int)std::lround(size * 64);
  auto k = std::make_pair((const void*)&face, key);
  auto it = fontCache.find(k);
  if (it != fontCache.end()) return it->second;
  BLFont f;
  f.create_from_face(face, (float)size);
  return fontCache.emplace(k, f).first->second;
}

/* ---------- context ---------- */
void Canvas::begin(BLImage& img, double scale, int threads) {
  BLContextCreateInfo ci{};
  ci.thread_count = (uint32_t)threads;
  c.begin(img, ci);
  target_ = &img;
  scale_ = scale;
  // the resolution as part of the user transform (not Blend2D's meta transform), so that a reset of the transform gives
  // device pixels for copying cached pictures 1:1; setTransform and resetTransform put the scale back in front
  c.scale(scale, scale);
  st_ = State();
  stack_.clear();
  alpha_ = 1;
  c.set_comp_op(BL_COMP_OP_SRC_OVER);
  c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
}
void Canvas::end() { c.end(); }
void Canvas::rows(const std::function<void(uint32_t*, int, int, int)>& fn) {
  c.flush(BL_CONTEXT_FLUSH_SYNC); BLImageData d; if (!target_ || target_->get_data(&d) != BL_SUCCESS) return;
  for (int y = 0; y < d.size.h; y++) fn((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride), y, d.size.w, d.size.h);
}

void Canvas::pixels(const std::function<void(uint32_t*, intptr_t, int, int)>& fn) { c.flush(BL_CONTEXT_FLUSH_SYNC); BLImageData d; if (target_ && target_->get_data(&d) == BL_SUCCESS) fn((uint32_t*)d.pixel_data, d.stride / 4, d.size.w, d.size.h); }

void Canvas::save() {
  st_.alpha = alpha_;
  stack_.push_back(st_);
  c.save();
}
void Canvas::restore() {
  if (stack_.empty()) return;
  st_ = stack_.back();
  stack_.pop_back();
  alpha_ = st_.alpha;
  c.restore();
}

void Canvas::comp(Comp op) {
  switch (op) {
    case Comp::SourceOver: c.set_comp_op(BL_COMP_OP_SRC_OVER); break;
    case Comp::Lighter: c.set_comp_op(BL_COMP_OP_PLUS); break;
    case Comp::SourceAtop: c.set_comp_op(BL_COMP_OP_SRC_ATOP); break;
    case Comp::DestinationIn: c.set_comp_op(BL_COMP_OP_DST_IN); break;
    case Comp::Multiply: c.set_comp_op(BL_COMP_OP_MULTIPLY); break;
    case Comp::DestinationOut: c.set_comp_op(BL_COMP_OP_DST_OUT); break;
  }
}

void Canvas::lineDash(std::initializer_list<double> d) {
  BLArray<double> a;
  for (double v : d) a.append(v);
  c.set_stroke_dash_array(a);
}

void Canvas::lineTo(double x, double y) {
  if (path.is_empty()) path.move_to(x, y); else path.line_to(x, y);
}
void Canvas::quadraticCurveTo(double cx, double cy, double x, double y) {
  if (path.is_empty()) path.move_to(cx, cy);
  path.quad_to(cx, cy, x, y);
}
void Canvas::bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y) {
  if (path.is_empty()) path.move_to(c1x, c1y);
  path.cubic_to(c1x, c1y, c2x, c2y, x, y);
}

void Canvas::arc(double x, double y, double r, double a0, double a1, bool ccw) {
  double sweep = a1 - a0;
  if (!ccw) { if (sweep >= U::TAU) sweep = U::TAU; else if (sweep < 0) sweep = std::fmod(sweep, (double)U::TAU) + U::TAU; }
  else { if (sweep <= -U::TAU) sweep = -U::TAU; else if (sweep > 0) sweep = std::fmod(sweep, (double)U::TAU) - U::TAU; }
  // the canvas connects the current point to the start of the arc with a line
  path.arc_to(x, y, r, r, a0, sweep, path.is_empty());
}

void Canvas::ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1) {
  double sweep = a1 - a0;
  if (sweep >= U::TAU) sweep = U::TAU;
  else if (sweep < 0) sweep = std::fmod(sweep, (double)U::TAU) + U::TAU;
  if (rot == 0) { path.arc_to(x, y, rx, ry, a0, sweep, path.is_empty()); return; }
  BLPath e;
  e.arc_to(0, 0, rx, ry, a0, sweep, true);
  BLMatrix2D m = BLMatrix2D::make_rotation(rot);
  m.post_translate(x, y);
  if (path.is_empty()) { path.add_path(e, m); return; }
  // connect with a line like the canvas does
  BLPath t;
  t.add_path(e, m);
  BLPoint p0;
  t.get_last_vertex(&p0);
  const BLPoint* v = t.vertex_data();
  path.line_to(v[0].x, v[0].y);
  for (size_t i = 1; i < t.size(); i++) {
    uint8_t cmd = t.command_data()[i];
    if (cmd == BL_PATH_CMD_ON) path.line_to(v[i].x, v[i].y);
    else if (cmd == BL_PATH_CMD_CUBIC) { path.cubic_to(v[i].x, v[i].y, v[i + 1].x, v[i + 1].y, v[i + 2].x, v[i + 2].y); i += 2; }
    else if (cmd == BL_PATH_CMD_QUAD) { path.quad_to(v[i].x, v[i].y, v[i + 1].x, v[i + 1].y); i += 1; }
  }
}

void Canvas::roundRect(double x, double y, double w, double h, double r) {
  if (w < 0) { x += w; w = -w; }
  if (h < 0) { y += h; h = -h; }
  r = std::min(r, std::min(w, h) / 2);
  path.add_round_rect(BLRoundRect(x, y, w, h, r));
}

void Canvas::clipRect(double x, double y, double w, double h) { c.clip_to_rect(BLRect(x, y, w, h)); }

const BLImage& Img::nextLarger(double dw) const {                    // the smallest version that is at least dw wide (device pixels)
  dw = std::fabs(dw); if (pix || dw < 1 || dw * 2 > img.width()) return img; if (!halves) halves = std::make_shared<std::vector<BLImage>>(); size_t n = 0; for (double w = img.width(); w >= dw * 2 && n < 6; w /= 2) n++;
  while (halves->size() < n) {
    const BLImage& a = halves->empty() ? img : halves->back(); int w = (a.width() + 1) / 2, h = (a.height() + 1) / 2; BLImage b(w, h, BL_FORMAT_PRGB32); BLImageData s, d; a.get_data(&s); b.make_mutable(&d);
    for (int y = 0; y < h; y++) { const uint32_t* r0 = (const uint32_t*)((const uint8_t*)s.pixel_data + std::min(2 * y, a.height() - 1) * s.stride); const uint32_t* r1 = (const uint32_t*)((const uint8_t*)s.pixel_data + std::min(2 * y + 1, a.height() - 1) * s.stride); uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride);
      for (int x = 0; x < w; x++) { int x0 = 2 * x, x1 = std::min(2 * x + 1, a.width() - 1); uint32_t p[4] = {r0[x0], r0[x1], r1[x0], r1[x1]}, rb = 0x00020002, ag = 0x00020002; for (uint32_t q : p) rb += q & 0x00FF00FF, ag += (q >> 8) & 0x00FF00FF; o[x] = ((rb >> 2) & 0x00FF00FF) | (((ag >> 2) & 0x00FF00FF) << 8); } }
    halves->push_back(std::move(b));
  }
  return (*halves)[n - 1];
}
/* A smaller copy in which every point of the original counts: each new point is the mean of the area it covers.
   (Taking only the four nearest points, as a fast drawing does, leaves out every second one and makes edges ragged.) */
static void shrink(const BLImage& from, BLImage& to, int w, int h) {
  const int W0 = from.width(), H0 = from.height(); BLImageData s, d; from.get_data(&s); to.create(w, h, BL_FORMAT_PRGB32); to.make_mutable(&d);
  struct Span { int a, n; }; std::vector<Span> sx((size_t)w); std::vector<float> wx; const float kx = (float)W0 / w, ky = (float)H0 / h;
  for (int x = 0; x < w; x++) { const float a = x * kx, b = std::min((float)W0, a + kx); const int i0 = (int)a, i1 = std::min(W0, (int)std::ceil(b)); sx[(size_t)x] = {i0, i1 - i0}; for (int i = i0; i < i1; i++) wx.push_back((std::min(b, i + 1.f) - std::max(a, (float)i)) / kx); }
  std::vector<float> row((size_t)w * 4), sum((size_t)w * 4); int have = -1;
  auto line = [&](int y) { if (y == have) return; have = y; const uint8_t* p = (const uint8_t*)s.pixel_data + (intptr_t)y * s.stride; const float* f = wx.data(); float* o = row.data(); for (int x = 0; x < w; x++, o += 4) { float c[4] = {}; const uint8_t* q = p + sx[(size_t)x].a * 4; for (int i = 0; i < sx[(size_t)x].n; i++, q += 4, f++) for (int k = 0; k < 4; k++) c[k] += q[k] * *f; for (int k = 0; k < 4; k++) o[k] = c[k]; } };
  for (int y = 0; y < h; y++) {
    const float a = y * ky, b = std::min((float)H0, a + ky); std::fill(sum.begin(), sum.end(), 0.5f);
    for (int j = (int)a; j < std::min(H0, (int)std::ceil(b)); j++) { line(j); const float f = (std::min(b, j + 1.f) - std::max(a, (float)j)) / ky; for (size_t i = 0; i < sum.size(); i++) sum[i] += row[i] * f; }
    uint8_t* o = (uint8_t*)d.pixel_data + (intptr_t)y * d.stride; for (size_t i = 0; i < sum.size(); i++) o[i] = (uint8_t)std::min(255.f, sum[i]);
  }
}
struct Big { uint32_t id = 0; bool pix = false; uint64_t used = 0; BLImage img; };
static thread_local Big bigs[4];  // (loaders draw in threads of their own)
static thread_local uint64_t bigClock = 0;
// Large pictures drawn axis-aligned at a fixed size (backgrounds, panels, bosses) are scaled once and then
// copied 1:1, which costs a fraction of scaling them every frame.
bool Canvas::blitScaled(const Img& im, double dx, double dy, double dw, double dh) {
  const BLMatrix2D& m = c.final_transform();
  if (m.m01 != 0 || m.m10 != 0 || m.m00 <= 0 || m.m11 <= 0) return false;
  double sw = dw * m.m00, sh = dh * m.m11;
  int iw = (int)std::lround(sw), ih = (int)std::lround(sh);
  if (std::fabs(sw - iw) > 0.01 || std::fabs(sh - ih) > 0.01 || iw * ih < 96 * 96 || iw * ih > 9000000) return false;   // (up to a whole 4K screen)
  double x = m.m00 * dx + m.m20, y = m.m11 * dy + m.m21;
  bool pix = !st_.smooth;
  // smooth pictures only when they sit on whole pixels, so that nothing moves in steps
  if (!pix && (std::fabs(x - std::round(x)) > 0.01 || std::fabs(y - std::round(y)) > 0.01)) return false;
  if (iw == im.pw() && ih == im.ph() && (pix || (std::fabs(x - std::round(x)) < 0.01 && std::fabs(y - std::round(y)) < 0.01))) {
    c.save(); c.reset_transform(); c.blit_image(BLPointI((int)std::floor(x + 0.5), (int)std::floor(y + 0.5)), im.img); c.restore();
    return true;
  }
  const BLImage* img = &im.scaled;
  bool make = false;
  if (iw * ih > 1000000) {
    // pictures of the size of the screen take much memory: only the ones used last are kept
    Big* b = &bigs[0];
    for (Big& q : bigs) if (q.id == im.bigId && q.id) { b = &q; break; } else if (q.used < b->used) b = &q;
    if (b->id != im.bigId || !b->id || b->img.width() != iw || b->img.height() != ih || b->pix != pix) {
      static std::atomic<uint32_t> ids{0};
      b->id = im.bigId = ++ids; b->pix = pix; make = true;
      b->img.create(iw, ih, BL_FORMAT_PRGB32);
    }
    b->used = ++bigClock;
    img = &b->img;
  } else if (im.scaled.width() != iw || im.scaled.height() != ih || im.scaledPix != pix) {
    im.scaledPix = pix; make = true;
    im.scaled.create(iw, ih, BL_FORMAT_PRGB32);
  }
  if (make && !pix && iw < im.pw() && ih < im.ph() && !(iw * 4 >= im.pw() * 3 && iw * ih > 1000000)) shrink(im.img, *const_cast<BLImage*>(img), iw, ih);
  else if (make) {
    BLContext g(*const_cast<BLImage*>(img));
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.set_pattern_quality(pix ? BL_PATTERN_QUALITY_NEAREST : BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, iw, ih), pix ? im.img : im.nextLarger(iw));
    g.end();
  }
  c.save(); c.reset_transform(); c.blit_image(BLPointI((int)std::floor(x + 0.5), (int)std::floor(y + 0.5)), *img); c.restore();
  return true;
}

void Canvas::drawImage(const Img& im, double dx, double dy, double dw, double dh) {
  if (!im.ok() || dw == 0 || dh == 0) return;
  if (dw > 0 && dh > 0 && blitScaled(im, dx, dy, dw, dh)) return;
  bool pix = !st_.smooth;
  c.set_pattern_quality(pix ? BL_PATTERN_QUALITY_NEAREST : BL_PATTERN_QUALITY_BILINEAR);
  const BLMatrix2D& fm = c.final_transform(); const double on = std::fabs(dw) * std::hypot(fm.m00, fm.m01), high = std::fabs(dh) * std::hypot(fm.m10, fm.m11); const BLImage* use = &im.img;
  if (!pix && on < im.pw() * 0.985 && on >= 4 && high >= 4 && on * high < 1000000) {        // a copy of exactly this size; while it grows or shrinks, the next larger one will do
    const int iw = (int)std::lround(on), ih = (int)std::lround(high); const bool fits = !im.scaledPix && std::abs(im.scaled.width() - iw) <= std::max(1.0, iw * 0.02) && std::abs(im.scaled.height() - ih) <= std::max(1.0, ih * 0.02);
    if (!fits && std::abs(im.wanted - iw) <= std::max(1, iw / 100)) { im.scaledPix = false; shrink(im.img, im.scaled, iw, ih); im.wanted = iw; use = &im.scaled; } else { use = fits ? &im.scaled : &im.nextLarger(on); im.wanted = iw; }
    if (use == &im.scaled && dw > 0 && dh > 0 && fm.m01 == 0 && fm.m10 == 0 && fm.m00 > 0 && fm.m11 > 0 && std::fabs(use->width() - on) < 0.75 && std::fabs(use->height() - high) < 0.75) {   // not turned, not squeezed: point by point
      const int x = (int)std::lround(fm.m00 * dx + fm.m20), y = (int)std::lround(fm.m11 * dy + fm.m21); c.save(); c.reset_transform(); c.blit_image(BLPointI(x, y), *use); c.restore(); return; }
  } else if (!pix) use = &im.nextLarger(on);
  const BLImage& from = *use;
  // negative sizes mirror the picture
  if (dw < 0 || dh < 0) {
    c.save();
    c.translate(dx + (dw < 0 ? dw : 0), dy + (dh < 0 ? dh : 0));
    if (dw < 0) { c.translate(-dw, 0); c.scale(-1, 1); dw = -dw; }
    if (dh < 0) { c.translate(0, -dh); c.scale(1, -1); dh = -dh; }
    c.blit_image(BLRect(0, 0, dw, dh), from);
    c.restore();
  } else {
    c.blit_image(BLRect(dx, dy, dw, dh), from);
  }
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}

void Canvas::drawImage(const Img& im, double sx, double sy, double sw, double sh, double dx, double dy, double dw, double dh) {
  if (!im.ok()) return;
  // the source rectangle is given in pixels of the picture file, as with the canvas
  double kx = 1, ky = 1;
  int x0 = (int)std::floor(sx * kx), y0 = (int)std::floor(sy * ky);
  int x1 = (int)std::ceil((sx + sw) * kx), y1 = (int)std::ceil((sy + sh) * ky);
  x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(im.pw(), x1); y1 = std::min(im.ph(), y1);
  if (x1 <= x0 || y1 <= y0) return;
  bool pix = !st_.smooth;
  c.set_pattern_quality(pix ? BL_PATTERN_QUALITY_NEAREST : BL_PATTERN_QUALITY_BILINEAR);
  c.blit_image(BLRect(dx, dy, dw, dh), im.img, BLRectI(x0, y0, x1 - x0, y1 - y0));
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}

/* ---------- text ---------- */
// decode one UTF-8 code point
static uint32_t nextCp(const std::string& s, size_t& i) {
  unsigned char ch = (unsigned char)s[i++];
  if (ch < 0x80) return ch;
  int n = ch >= 0xF0 ? 3 : ch >= 0xE0 ? 2 : 1;
  uint32_t cp = ch & (0x3F >> n);
  for (int k = 0; k < n && i < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i++] & 0x3F);
  return cp;
}

void Canvas::textRuns(const std::string& s, double x, double y, int draw, double* width) {
  if (!faces.ok) { if (width) *width = 0; return; }
  int fi = (int)st_.fam, wi = weightIndex(st_.fam, st_.weight);
  const BLFontFace& main = faces.face[fi][wi];
  const BLBitSet& cover = faces.cover[fi][wi];
  const BLFontFace& fbFace = faces.fallback;
  // split into runs: the main face, the fallback face, subscript digits (₀..₉, drawn small and lowered with the
  // main face) and vowels with a macron (ā: the plain vowel with a bar drawn above). The ʻokina becomes ‘.
  struct Run { std::string text; int kind; };   // 0 main, 1 fallback, 2 subscript, 3 macron vowel
  std::vector<Run> runs;
  size_t i = 0;
  while (i < s.size()) {
    size_t a = i;
    uint32_t cp = nextCp(s, i);
    int kind; std::string t;
    static const char* MAC = "aAeEiIoOuU";
    if (cp >= 0x2080 && cp <= 0x2089) { kind = 2; t = std::string(1, (char)('0' + (cp - 0x2080))); }
    else if (cp >= 0x100 && cp <= 0x16B && (cp == 0x100 || cp == 0x101 || cp == 0x112 || cp == 0x113 || cp == 0x12A || cp == 0x12B || cp == 0x14C || cp == 0x14D || cp == 0x16A || cp == 0x16B) && !cover.has_bit(cp)) {
      int idx = cp == 0x100 ? 1 : cp == 0x101 ? 0 : cp == 0x112 ? 3 : cp == 0x113 ? 2 : cp == 0x12A ? 5 : cp == 0x12B ? 4 : cp == 0x14C ? 7 : cp == 0x14D ? 6 : cp == 0x16A ? 9 : 8;
      kind = 3; t = std::string(1, MAC[idx]);
    } else if (cp == 0x2BB && !cover.has_bit(cp)) { kind = 0; t = "\xE2\x80\x98"; }
    else { kind = !cover.has_bit(cp) && !faces.fallback.is_empty() ? 1 : 0; t.assign(s, a, i - a); }
    if (runs.empty() || runs.back().kind != kind || kind == 3) runs.push_back({std::string(), kind});
    runs.back().text += t;
  }
  double total = 0;
  std::vector<double> adv;
  BLGlyphBuffer gb;
  auto sizeOf = [&](int kind) { return kind == 2 ? st_.size * 0.68 : st_.size; };
  for (auto& r : runs) {
    BLFont& f = fontFor(r.kind == 1 ? fbFace : main, sizeOf(r.kind));
    gb.set_utf8_text(r.text.data(), r.text.size());
    f.shape(gb);
    BLTextMetrics tm;
    f.get_text_metrics(gb, tm);
    adv.push_back(tm.advance.x);
    total += tm.advance.x;
  }
  if (width) *width = total;
  if (!draw) return;
  BLFont& mf = fontFor(main, st_.size);
  const BLFontMetrics& fm = mf.metrics();
  double bx = st_.align == Align::Center ? x - total / 2 : st_.align == Align::Right ? x - total : x;
  double by = st_.base == Baseline::Middle ? y + (fm.ascent - fm.descent) / 2 : st_.base == Baseline::Top ? y + fm.ascent : y;
  double xh = fm.x_height > 0 ? fm.x_height : st_.size * 0.5, capH = fm.cap_height > 0 ? fm.cap_height : st_.size * 0.7;
  for (size_t k = 0; k < runs.size(); k++) {
    BLFont& f = fontFor(runs[k].kind == 1 ? fbFace : main, sizeOf(runs[k].kind));
    double yy = by + (runs[k].kind == 2 ? st_.size * 0.24 : 0);
    if (draw == 2) c.stroke_utf8_text(BLPoint(bx, yy), f, runs[k].text.data(), runs[k].text.size());
    else c.fill_utf8_text(BLPoint(bx, yy), f, runs[k].text.data(), runs[k].text.size());
    if (runs[k].kind == 3 && draw == 1) {
      bool upper = runs[k].text[0] >= 'A' && runs[k].text[0] <= 'Z';
      double top = by - (upper ? capH : xh) - st_.size * 0.14, th = std::max(1.0, st_.size * 0.075);
      c.fill_rect(BLRect(bx + adv[k] * 0.18, top - th, adv[k] * 0.64, th));
    }
    bx += adv[k];
  }
}

double Canvas::measureText(const std::string& s) {
  double w = 0;
  textRuns(s, 0, 0, 0, &w);
  return w;
}

/* Texts are rendered once into small pictures and copied from there while they stay the same (HUD, menus),
   like a browser keeps its glyph caches; this spares shaping and rasterizing them every frame. */
struct TextEntry { BLImage img; double ox, oy, w; uint64_t used; };
static std::unordered_map<std::string, TextEntry> textCache;
static uint64_t textClock = 0;

void Canvas::fillText(const std::string& s, double x, double y) { drawText(s, x, y, false); }
void Canvas::strokeText(const std::string& s, double x, double y) { drawText(s, x, y, true); }

void Canvas::drawText(const std::string& s, double x, double y, bool stroke) {
  if (s.empty()) return;
  if (!stroke && st_.shadowBlur > 0 && st_.shadowCol.a() > 0) drawShadowText(s, x, y);
  const BLMatrix2D& m = c.final_transform();
  BLVar fs;
  if (stroke) c.get_stroke_style(fs); else c.get_fill_style(fs);
  BLRgba32 col;
  bool solid = fs.to_rgba32(&col) == BL_SUCCESS;
  double lw = stroke ? c.stroke_width() : 0;
  int mode = stroke ? 2 : 1;
  // cached when the text is drawn without rotation or scaling of its own (the picture may have any resolution)
  double k = scale_;
  if (!solid || m.m01 != 0 || m.m10 != 0 || std::fabs(m.m00 - k) > 1e-9 || std::fabs(m.m11 - k) > 1e-9) { textRuns(s, x, y, mode, nullptr); return; }
  char kb[140];
  std::snprintf(kb, sizeof kb, "|%d|%d|%.2f|%d|%08x|%d|%.2f|%.4f", (int)st_.fam, st_.weight, st_.size, (int)st_.base, col.value, mode, lw, k);
  std::string key = s + kb;
  auto it = textCache.find(key);
  if (it == textCache.end()) {
    double w = measureText(s);
    int pad = 3 + (int)std::ceil(lw * k / 2), iw = (int)std::ceil(w * k) + pad * 2, ih = (int)std::ceil(st_.size * 1.7 * k) + pad * 2;
    if (iw <= 0 || iw > 8192 || ih > 2048) { textRuns(s, x, y, mode, nullptr); return; }
    BLImage img(iw, ih, BL_FORMAT_PRGB32);
    Canvas tmp;
    tmp.begin(img, k, 0);
    tmp.c.clear_all();
    tmp.st_ = st_;
    tmp.st_.shadowBlur = 0;
    tmp.st_.align = Align::Left;
    if (stroke) {
      tmp.c.set_stroke_style(col);
      tmp.c.set_stroke_width(lw);
      tmp.c.set_stroke_join(c.stroke_join());
      tmp.c.set_stroke_caps(BL_STROKE_CAP_ROUND);
    } else tmp.c.set_fill_style(col);
    double oy = st_.base == Baseline::Middle ? ih / 2.0 : st_.base == Baseline::Top ? (double)pad : ih * 0.72;
    tmp.textRuns(s, pad / k, oy / k, mode, nullptr);
    tmp.end();
    if (textCache.size() > 600) {
      std::vector<std::pair<uint64_t, std::string>> v;
      for (auto& e : textCache) v.push_back({e.second.used, e.first});
      std::sort(v.begin(), v.end());
      for (size_t i = 0; i < v.size() / 2; i++) textCache.erase(v[i].second);
    }
    it = textCache.emplace(key, TextEntry{img, (double)pad, oy, w, 0}).first;
  }
  TextEntry& e = it->second;
  e.used = ++textClock;
  double bx = st_.align == Align::Center ? x - e.w / 2 : st_.align == Align::Right ? x - e.w : x;
  double px = m.m00 * bx + m.m20 - e.ox, py = m.m11 * y + m.m21 - e.oy;
  c.save(); c.reset_transform();
  c.blit_image(BLPointI((int)std::floor(px + 0.5), (int)std::floor(py + 0.5)), e.img);
  c.restore();
}

/* A blurred copy of the text (canvas shadowBlur: a gaussian with sigma = blur / 2), made off-screen at device
   resolution in the shadow colour and kept in a small cache, since the same texts come back every frame. */
struct ShadowEntry { BLImage img; double ox, oy, k; uint64_t used; };
static std::unordered_map<std::string, ShadowEntry> shadowCache;
static uint64_t shadowClock = 0;

static void boxBlurA8(std::vector<uint8_t>& a, int w, int h, int r) {
  if (r < 1) return;
  std::vector<uint8_t> t(a.size());
  const int n = 2 * r + 1;
  for (int pass = 0; pass < 3; pass++) {
    for (int y = 0; y < h; y++) {
      const uint8_t* row = &a[(size_t)y * w];
      int acc = 0;
      for (int x = -r; x <= r; x++) acc += row[std::min(std::max(x, 0), w - 1)];
      for (int x = 0; x < w; x++) {
        t[(size_t)y * w + x] = (uint8_t)(acc / n);
        acc += row[std::min(x + r + 1, w - 1)] - row[std::max(x - r, 0)];
      }
    }
    for (int x = 0; x < w; x++) {
      int acc = 0;
      for (int y = -r; y <= r; y++) acc += t[(size_t)std::min(std::max(y, 0), h - 1) * w + x];
      for (int y = 0; y < h; y++) {
        a[(size_t)y * w + x] = (uint8_t)(acc / n);
        acc += t[(size_t)std::min(y + r + 1, h - 1) * w + x] - t[(size_t)std::max(y - r, 0) * w + x];
      }
    }
  }
}

void Canvas::drawShadowText(const std::string& s, double x, double y) {
  BLMatrix2D m = c.final_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10));
  if (k <= 0) return;
  char kb[200];
  std::snprintf(kb, sizeof kb, "|%d|%d|%.2f|%.2f|%.3f|%08x", (int)st_.fam, st_.weight, st_.size, st_.shadowBlur, k, st_.shadowCol.value);
  std::string key = s + kb;
  auto it = shadowCache.find(key);
  if (it == shadowCache.end()) {
    double w = measureText(s);
    double sigma = st_.shadowBlur / 2 * k, pad = std::ceil(sigma * 3 + 2);
    int iw = (int)std::ceil(w * k + pad * 2), ih = (int)std::ceil(st_.size * 1.6 * k + pad * 2);
    if (iw <= 0 || ih <= 0 || iw > 4096 || ih > 2048) return;
    BLImage img(iw, ih, BL_FORMAT_PRGB32);
    {
      Canvas tmp;
      tmp.c.begin(img);
      tmp.c.clear_all();
      tmp.st_ = st_;
      tmp.st_.shadowBlur = 0;
      tmp.st_.align = Align::Left;
      tmp.st_.base = Baseline::Middle;
      tmp.c.scale(k, k);
      tmp.c.set_fill_style(BLRgba32(0xFFFFFFFF));
      tmp.textRuns(s, pad / k, ih / 2.0 / k, true, nullptr);
      tmp.c.end();
    }
    BLImageData d;
    img.make_mutable(&d);
    std::vector<uint8_t> a((size_t)iw * ih);
    for (int yy = 0; yy < ih; yy++) {
      const uint32_t* row = (const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)yy * d.stride);
      for (int xx = 0; xx < iw; xx++) a[(size_t)yy * iw + xx] = (uint8_t)(row[xx] >> 24);
    }
    // three box passes approximate the gaussian
    int r = (int)std::lround(std::sqrt(12 * sigma * sigma / 3 + 1) / 2);
    boxBlurA8(a, iw, ih, r);
    const BLRgba32 sc = st_.shadowCol;
    for (int yy = 0; yy < ih; yy++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)yy * d.stride);
      for (int xx = 0; xx < iw; xx++) {
        uint32_t al = a[(size_t)yy * iw + xx] * sc.a() / 255;
        row[xx] = (al << 24) | ((sc.r() * al / 255) << 16) | ((sc.g() * al / 255) << 8) | (sc.b() * al / 255);
      }
    }
    if (shadowCache.size() > 96) {
      std::vector<std::pair<uint64_t, std::string>> v;
      for (auto& e : shadowCache) v.push_back({e.second.used, e.first});
      std::sort(v.begin(), v.end());
      for (size_t i = 0; i < v.size() / 2; i++) shadowCache.erase(v[i].second);
    }
    it = shadowCache.emplace(key, ShadowEntry{img, pad, ih / 2.0, k, 0}).first;
  }
  it->second.used = ++shadowClock;
  const ShadowEntry& e = it->second;
  double w = measureText(s);
  double bx = st_.align == Align::Center ? x - w / 2 : st_.align == Align::Right ? x - w : x;
  double by = y;  // the game draws all glowing texts with the middle baseline
  c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.blit_image(BLRect(bx - e.ox / e.k, by - e.oy / e.k, e.img.width() / e.k, e.img.height() / e.k), e.img);
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}

/* ---------- the glitch of Patch Zero: strips of the picture copied sideways ---------- */
void Canvas::copyStrip(double y, double h, double dx) {
  if (!target_) return;
  const BLMatrix2D& m = c.final_transform();
  if (m.m01 != 0 || m.m10 != 0) return;
  int W = target_->width(), H = target_->height();
  int sy = (int)std::floor(m.m21 + y * m.m11), sh = (int)std::ceil(h * m.m11);
  int sx = (int)std::floor(m.m20), sw = (int)std::ceil(1280 * m.m00);
  sy = std::max(0, sy); sh = std::min(sh, H - sy); sx = std::max(0, sx); sw = std::min(sw, W - sx);
  if (sh <= 0 || sw <= 0) return;
  c.flush(BL_CONTEXT_FLUSH_SYNC);
  BLImage strip(sw, sh, BL_FORMAT_PRGB32);
  {
    BLContext g(strip);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), *target_, BLRectI(sx, sy, sw, sh));
    g.end();
  }
  c.save(); c.reset_transform();
  c.blit_image(BLPointI((int)std::lround(sx + dx * m.m00), sy), strip);
  c.restore();
}

/* ---------- shadowBlur on pictures and strokes: a blurred, coloured silhouette (gaussian with sigma = blur / 2) ---------- */
struct BlurEntry { BLImage img; double ox, oy; uint64_t used; };
static std::unordered_map<std::string, BlurEntry> blurCache;
static uint64_t blurClock = 0;
// alpha of src -> blurred and coloured into a new picture with pad pixels around
static BLImage blurred(const BLImage& src, int pad, double sigma, BLRgba32 col) {
  int iw = src.width() + pad * 2, ih = src.height() + pad * 2;
  BLImage out(iw, ih, BL_FORMAT_PRGB32);
  std::vector<uint8_t> a((size_t)iw * ih, 0);
  BLImageData s;
  src.get_data(&s);
  for (int y = 0; y < src.height(); y++) {
    const uint32_t* row = (const uint32_t*)((const uint8_t*)s.pixel_data + (size_t)y * s.stride);
    for (int x = 0; x < src.width(); x++) a[(size_t)(y + pad) * iw + x + pad] = (uint8_t)(row[x] >> 24);
  }
  int r = (int)std::lround(std::sqrt(12 * sigma * sigma / 3 + 1) / 2);
  boxBlurA8(a, iw, ih, r);
  BLImageData d;
  out.make_mutable(&d);
  for (int y = 0; y < ih; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    for (int x = 0; x < iw; x++) {
      uint32_t al = a[(size_t)y * iw + x] * col.a() / 255;
      row[x] = (al << 24) | ((col.r() * al / 255) << 16) | ((col.g() * al / 255) << 8) | (col.b() * al / 255);
    }
  }
  return out;
}
static void trimBlurCache() {
  if (blurCache.size() <= 48) return;
  std::vector<std::pair<uint64_t, std::string>> v;
  for (auto& e : blurCache) v.push_back({e.second.used, e.first});
  std::sort(v.begin(), v.end());
  for (size_t i = 0; i < v.size() / 2; i++) blurCache.erase(v[i].second);
}

void Canvas::drawImageShadow(const Img& im, double dx, double dy, double dw, double dh, BLRgba32 col, double blur) {
  if (!im.ok()) return;
  const BLMatrix2D& m = c.final_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10));
  int iw = (int)std::lround(dw * k), ih = (int)std::lround(dh * k);
  if (iw <= 0 || ih <= 0 || iw > 4096 || ih > 4096) return;
  char kb[160];
  std::snprintf(kb, sizeof kb, "img|%p|%d|%d|%.1f|%08x", (const void*)&im, iw, ih, blur, col.value);
  auto it = blurCache.find(kb);
  if (it == blurCache.end()) {
    double sigma = blur / 2 * k;
    int pad = (int)std::ceil(sigma * 3 + 2);
    BLImage sc(iw, ih, BL_FORMAT_PRGB32);
    BLContext g(sc);
    g.clear_all();
    g.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
    g.blit_image(BLRect(0, 0, iw, ih), im.img);
    g.end();
    trimBlurCache();
    it = blurCache.emplace(kb, BlurEntry{blurred(sc, pad, sigma, col), pad / k, pad / k, 0}).first;
  }
  it->second.used = ++blurClock;
  const BlurEntry& e = it->second;
  c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.blit_image(BLRect(dx - e.ox, dy - e.oy, e.img.width() / k, e.img.height() / k), e.img);
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}

// shadowBlur on a filled path (the current path): the silhouette (with the fill's alpha) blurred in the shadow colour
void Canvas::fillShadow(const std::string& key, BLRgba32 col, double blur, double alpha) {
  BLBox bb;
  if (path.get_bounding_box(&bb) != BL_SUCCESS) return;
  const BLMatrix2D& m = c.final_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10));
  double x0 = bb.x0, y0 = bb.y0, w = bb.x1 - bb.x0, h = bb.y1 - bb.y0;
  char kb[200];
  std::snprintf(kb, sizeof kb, "fill|%s|%.1f|%.1f|%.1f|%.3f|%08x|%.3f", key.c_str(), w, h, blur, k, col.value, alpha);
  auto it = blurCache.find(kb);
  if (it == blurCache.end()) {
    int iw = (int)std::ceil(w * k) + 1, ih = (int)std::ceil(h * k) + 1;
    if (iw <= 0 || ih <= 0 || iw > 4096 || ih > 4096) return;
    BLImage sh(iw, ih, BL_FORMAT_PRGB32);
    BLContext g(sh);
    g.clear_all();
    g.scale(k, k);
    g.translate(-x0, -y0);
    g.set_fill_style(BLRgba32(255, 255, 255, (uint32_t)std::lround(std::max(0.0, std::min(1.0, alpha)) * 255)));
    g.fill_path(path);
    g.end();
    double sigma = blur / 2 * k;
    int pad = (int)std::ceil(sigma * 3 + 2);
    trimBlurCache();
    it = blurCache.emplace(kb, BlurEntry{blurred(sh, pad, sigma, col), pad / k, pad / k, 0}).first;
  }
  it->second.used = ++blurClock;
  const BlurEntry& e = it->second;
  c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.blit_image(BLRect(x0 - e.ox, y0 - e.oy, e.img.width() / k, e.img.height() / k), e.img);
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}
void Canvas::strokeShadow(const std::string& key, BLRgba32 col, double blur) {
  BLBox bb;
  if (path.get_bounding_box(&bb) != BL_SUCCESS) return;
  double lw = c.stroke_width();
  const BLMatrix2D& m = c.final_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10));
  double x0 = bb.x0 - lw, y0 = bb.y0 - lw, w = bb.x1 - bb.x0 + 2 * lw, h = bb.y1 - bb.y0 + 2 * lw;
  char kb[200];
  std::snprintf(kb, sizeof kb, "str|%s|%.1f|%.1f|%.2f|%.1f|%.3f|%08x", key.c_str(), w, h, lw, blur, k, col.value);
  auto it = blurCache.find(kb);
  if (it == blurCache.end()) {
    int iw = (int)std::ceil(w * k), ih = (int)std::ceil(h * k);
    if (iw <= 0 || ih <= 0 || iw > 4096 || ih > 4096) return;
    BLImage sh(iw, ih, BL_FORMAT_PRGB32);
    BLContext g(sh);
    g.clear_all();
    g.scale(k, k);
    g.translate(-x0, -y0);
    g.set_stroke_width(lw);
    g.set_stroke_style(BLRgba32(0xFFFFFFFF));
    g.stroke_path(path);
    g.end();
    double sigma = blur / 2 * k;
    int pad = (int)std::ceil(sigma * 3 + 2);
    trimBlurCache();
    it = blurCache.emplace(kb, BlurEntry{blurred(sh, pad, sigma, col), pad / k, pad / k, 0}).first;
  }
  it->second.used = ++blurClock;
  const BlurEntry& e = it->second;
  c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.blit_image(BLRect(x0 - e.ox, y0 - e.oy, e.img.width() / k, e.img.height() / k), e.img);
  c.set_pattern_quality(st_.smooth ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST);
}
