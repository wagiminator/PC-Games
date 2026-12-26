#include "canvas.h"
#include <atomic>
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

Grad conic(double a0, double x, double y) {
  Grad g;
  g.g = BLGradient(BLConicGradientValues(x, y, a0, 1.0));
  return g;
}

/* ---------- fonts ---------- */
struct Faces {
  BLFontFace face[1], fallback;
  bool ok = false;
  BLBitSet cover[1];
};
static Faces faces;
static std::map<std::pair<const void*, int>, BLFont> fontCache;

bool loadFonts(const std::string& dir) {
  faces.ok = faces.face[0].create_from_file((dir + "/PressStart2P.ttf").c_str()) == BL_SUCCESS;
  faces.face[0].get_character_coverage(&faces.cover[0]);
  return faces.ok;
}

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
    case Comp::DestinationOut: c.set_comp_op(BL_COMP_OP_DST_OUT); break;
    case Comp::DestinationIn: c.set_comp_op(BL_COMP_OP_DST_IN); break;
    case Comp::Multiply: c.set_comp_op(BL_COMP_OP_MULTIPLY); break;
  }
}

// Blend2D keeps a dash array but does not dash strokes: the path is cut into dashes here (curves flattened first)
void Canvas::lineDash(std::initializer_list<double> d) { st_.dash.assign(d.begin(), d.end()); }
static void flatten(const BLPath& p, std::vector<std::vector<BLPoint>>& out) {
  const BLPoint* v = p.vertex_data();
  const uint8_t* cmd = p.command_data();
  size_t n = p.size();
  BLPoint start{0, 0}, cur{0, 0};
  for (size_t i = 0; i < n; i++) {
    switch (cmd[i]) {
      case BL_PATH_CMD_MOVE: out.push_back({v[i]}); start = cur = v[i]; break;
      case BL_PATH_CMD_ON: if (out.empty()) out.push_back({cur}); out.back().push_back(v[i]); cur = v[i]; break;
      case BL_PATH_CMD_QUAD: {
        BLPoint a = cur, b = v[i], e = v[i + 1];
        for (int k = 1; k <= 12; k++) { double t = k / 12.0, u = 1 - t; out.back().push_back(BLPoint(u * u * a.x + 2 * u * t * b.x + t * t * e.x, u * u * a.y + 2 * u * t * b.y + t * t * e.y)); }
        cur = e; i += 1; break;
      }
      case BL_PATH_CMD_CUBIC: {
        BLPoint a = cur, b = v[i], c2 = v[i + 1], e = v[i + 2];
        for (int k = 1; k <= 16; k++) { double t = k / 16.0, u = 1 - t; out.back().push_back(BLPoint(u * u * u * a.x + 3 * u * u * t * b.x + 3 * u * t * t * c2.x + t * t * t * e.x, u * u * u * a.y + 3 * u * u * t * b.y + 3 * u * t * t * c2.y + t * t * t * e.y)); }
        cur = e; i += 2; break;
      }
      case BL_PATH_CMD_CLOSE: if (!out.empty()) out.back().push_back(start); cur = start; break;
      default: break;
    }
  }
}
void Canvas::stroke() {
  double total = 0;
  for (double d : st_.dash) total += d;
  if (st_.dash.empty() || total <= 0) { c.stroke_path(path); return; }
  std::vector<double> pat = st_.dash;
  if (pat.size() % 2) pat.insert(pat.end(), st_.dash.begin(), st_.dash.end());  // an odd list is repeated, as in the canvas
  std::vector<std::vector<BLPoint>> polys;
  flatten(path, polys);
  BLPath dashed;
  for (auto& pl : polys) {
    // every subpath starts the pattern anew, shifted by lineDashOffset
    size_t k = 0; double left = pat[0]; bool on = true;
    double period = 0; for (double d : pat) period += d;
    double off = std::fmod(st_.dashOff, period); if (off < 0) off += period;
    while (off > 1e-9) { double st = std::min(off, left); off -= st; left -= st; if (left <= 1e-9) { k = (k + 1) % pat.size(); left = pat[k]; on = !on; } }
    for (size_t i = 1; i < pl.size(); i++) {
      BLPoint a = pl[i - 1], b = pl[i];
      double len = std::hypot(b.x - a.x, b.y - a.y), pos = 0;
      while (len - pos > 1e-9) {
        double step = std::min(left, len - pos);
        BLPoint p0(a.x + (b.x - a.x) * pos / len, a.y + (b.y - a.y) * pos / len), p1(a.x + (b.x - a.x) * (pos + step) / len, a.y + (b.y - a.y) * (pos + step) / len);
        if (on) {
          BLPoint last;
          if (dashed.size() && dashed.get_last_vertex(&last) == BL_SUCCESS && std::fabs(last.x - p0.x) < 1e-9 && std::fabs(last.y - p0.y) < 1e-9) dashed.line_to(p1);
          else { dashed.move_to(p0); dashed.line_to(p1); }
        }
        pos += step; left -= step;
        if (left <= 1e-9) { k = (k + 1) % pat.size(); left = pat[k]; on = !on; }
      }
    }
  }
  c.stroke_path(dashed);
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

void Canvas::addRoundRect(BLPath& p, double x, double y, double w, double h, double tl, double tr, double br, double bl) {
  const double Q = U::PI / 2;
  if (tl > 0) { p.move_to(x, y + tl); p.arc_to(x + tl, y + tl, tl, tl, U::PI, Q); } else p.move_to(x, y);
  if (tr > 0) { p.line_to(x + w - tr, y); p.arc_to(x + w - tr, y + tr, tr, tr, -Q, Q); } else p.line_to(x + w, y);
  if (br > 0) { p.line_to(x + w, y + h - br); p.arc_to(x + w - br, y + h - br, br, br, 0, Q); } else p.line_to(x + w, y + h);
  if (bl > 0) { p.line_to(x + bl, y + h); p.arc_to(x + bl, y + h - bl, bl, bl, Q, Q); } else p.line_to(x, y + h);
  p.close();
}

void Canvas::clipRect(double x, double y, double w, double h) { c.clip_to_rect(BLRect(x, y, w, h)); }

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
  if (std::fabs(sw - iw) > 0.01 || std::fabs(sh - ih) > 0.01 || iw * ih < 96 * 96 || iw * ih > 1000000 * scale_ * scale_) return false;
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
  if (make) {
    BLContext g(*const_cast<BLImage*>(img));
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.set_pattern_quality(pix ? BL_PATTERN_QUALITY_NEAREST : BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, iw, ih), im.img);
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
  // negative sizes mirror the picture
  if (dw < 0 || dh < 0) {
    c.save();
    c.translate(dx + (dw < 0 ? dw : 0), dy + (dh < 0 ? dh : 0));
    if (dw < 0) { c.translate(-dw, 0); c.scale(-1, 1); dw = -dw; }
    if (dh < 0) { c.translate(0, -dh); c.scale(1, -1); dh = -dh; }
    c.blit_image(BLRect(0, 0, dw, dh), im.img);
    c.restore();
  } else {
    c.blit_image(BLRect(dx, dy, dw, dh), im.img);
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
  int fi = (int)st_.fam;
  const BLFontFace& main = faces.face[fi];
  const BLBitSet& cover = faces.cover[fi];
  const BLFontFace& fbFace = faces.fallback;
  // split into runs of the main face and the fallback face
  struct Run { std::string text; bool fb; };
  std::vector<Run> runs;
  size_t i = 0;
  while (i < s.size()) {
    size_t a = i;
    uint32_t cp = nextCp(s, i);
    bool fb = !cover.has_bit(cp) && !faces.fallback.is_empty();
    if (runs.empty() || runs.back().fb != fb || st_.spacing != 0) runs.push_back({std::string(), fb});
    runs.back().text.append(s, a, i - a);
  }
  double total = 0;
  std::vector<double> adv;
  BLGlyphBuffer gb;
  for (auto& r : runs) {
    BLFont& f = fontFor(r.fb ? fbFace : main, st_.size);
    gb.set_utf8_text(r.text.data(), r.text.size());
    f.shape(gb);
    BLTextMetrics tm;
    f.get_text_metrics(gb, tm);
    adv.push_back(tm.advance.x + st_.spacing);
    total += tm.advance.x + st_.spacing;
  }
  if (st_.spacing != 0) {
    // the width with the kerning of the whole text, plus the spacing after every character
    double sp = st_.spacing, w = 0;
    st_.spacing = 0;
    textRuns(s, 0, 0, 0, &w);
    st_.spacing = sp;
    total = w + runs.size() * sp;
  }
  if (width) *width = total;
  if (!draw) return;
  // baselines as Chrome places them: "top" is the top of the em square and "middle" its middle, from the ascent and
  // descent scaled so that together they make one em (NormalizedTypoAscentAndDescent in Blink)
  const BLFontDesignMetrics& dm = main.design_metrics();
  double sum = (double)dm.ascent + dm.descent;
  double na = sum > 0 ? st_.size * dm.ascent / sum : st_.size * 0.8, nd = st_.size - na;
  double bx = st_.align == Align::Center ? x - total / 2 : st_.align == Align::Right ? x - total : x;
  double by = st_.base == Baseline::Middle ? y + (na - nd) / 2 : st_.base == Baseline::Top ? y + na : y;
  if (st_.spacing != 0) {
    // each character at the advance of the text before it (with its kerning) plus the spacing so far
    std::string prefix;
    double sp = st_.spacing;
    st_.spacing = 0;
    for (size_t k = 0; k < runs.size(); k++) {
      double px = 0;
      if (!prefix.empty()) textRuns(prefix, 0, 0, 0, &px);
      BLFont& f = fontFor(runs[k].fb ? fbFace : main, st_.size);
      BLPoint pt(bx + px + k * sp, by);
      if (draw == 2) c.stroke_utf8_text(pt, f, runs[k].text.data(), runs[k].text.size());
      else c.fill_utf8_text(pt, f, runs[k].text.data(), runs[k].text.size());
      prefix += runs[k].text;
    }
    st_.spacing = sp;
    return;
  }
  for (size_t k = 0; k < runs.size(); k++) {
    BLFont& f = fontFor(runs[k].fb ? fbFace : main, st_.size);
    if (draw == 2) c.stroke_utf8_text(BLPoint(bx, by), f, runs[k].text.data(), runs[k].text.size());
    else c.fill_utf8_text(BLPoint(bx, by), f, runs[k].text.data(), runs[k].text.size());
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
  const BLMatrix2D& m = c.final_transform();
  BLVar fs;
  if (stroke) c.get_stroke_style(fs); else c.get_fill_style(fs);
  BLRgba32 col;
  // to_rgba32 also answers BL_SUCCESS for gradients and patterns (with a meaningless colour): ask for the type first
  bool solid = !fs.is_gradient() && !fs.is_pattern() && fs.to_rgba32(&col) == BL_SUCCESS;
  double lw = stroke ? c.stroke_width() : 0;
  int mode = stroke ? 2 : 1;
  // cached when the text is drawn without rotation or scaling of its own (the picture may have any resolution)
  double k = scale_;
  if (!solid || m.m01 != 0 || m.m10 != 0 || std::fabs(m.m00 - k) > 1e-9 || std::fabs(m.m11 - k) > 1e-9) { textRuns(s, x, y, mode, nullptr); return; }
  char kb[140];
  std::snprintf(kb, sizeof kb, "|%d|%d|%.2f|%d|%08x|%d|%.2f|%.4f|%.2f", (int)st_.fam, st_.weight, st_.size, (int)st_.base, col.value, mode, lw, k, st_.spacing);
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
    tmp.st_.align = Align::Left;
    if (stroke) {
      tmp.c.set_stroke_style(col);
      tmp.c.set_stroke_width(lw);
      tmp.c.set_stroke_join(c.stroke_join());
      tmp.c.set_stroke_caps(BL_STROKE_CAP_ROUND);
    } else tmp.c.set_fill_style(col);
    double oy = st_.base == Baseline::Middle ? ih / 2 : st_.base == Baseline::Top ? pad : std::floor(ih * 0.72);  // whole pixels keep the letters sharp
    tmp.textRuns(s, pad / k, oy / k, mode, nullptr);
    tmp.end();
    if (textCache.size() > 240) {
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

/* ---------- light without alpha ---------- */
static BLPattern lightOf(uint32_t rgb) {
  static std::unordered_map<uint32_t, BLImage> dots;
  auto it = dots.find(rgb);
  if (it == dots.end()) {
    BLImage im(1, 1, BL_FORMAT_PRGB32);
    BLImageData d;
    im.make_mutable(&d);
    *(uint32_t*)d.pixel_data = rgb & 0xFFFFFFu;
    it = dots.emplace(rgb, im).first;
  }
  return BLPattern(it->second, BL_EXTEND_MODE_REPEAT);
}
void Canvas::lightFill(uint32_t rgb) { c.set_fill_style(lightOf(rgb)); }
void Canvas::lightStroke(uint32_t rgb) { c.set_stroke_style(lightOf(rgb)); }
