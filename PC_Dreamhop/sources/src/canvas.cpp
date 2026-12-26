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
  // 0: Lilita One (titles, numbers), 1: Fredoka 600 (texts)
  BLFontFace face[2], fallback;
  bool ok = false;
  BLBitSet cover[2];
};
static Faces faces;
static std::map<std::pair<const void*, int>, BLFont> fontCache;

bool loadFonts(const std::string& dir) {
  const char* names[2] = {"LilitaOne.ttf", "Fredoka-600.ttf"};
  bool ok = true;
  for (int f = 0; f < 2; f++) {
    ok &= faces.face[f].create_from_file((dir + "/" + names[f]).c_str()) == BL_SUCCESS;
    faces.face[f].get_character_coverage(&faces.cover[f]);
  }
  // symbols neither font has (arrows, dots, triangles, a heart): the browser falls back to a system font, here DejaVu Sans Bold
  faces.fallback.create_from_file((dir + "/DejaVuSans-Bold-symbols.ttf").c_str());
  faces.ok = ok;
  return ok;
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
  if (!stroke && st_.shadowBlur > 0 && st_.shadowCol.a() > 0) drawShadowText(s, x, y);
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
  std::snprintf(kb, sizeof kb, "|%d|%d|%.2f|%.2f|%.3f|%08x|%.2f", (int)st_.fam, st_.weight, st_.size, st_.shadowBlur, k, st_.shadowCol.value, st_.spacing);
  std::string key = s + kb;
  auto it = shadowCache.find(key);
  if (it == shadowCache.end()) {
    double w = measureText(s);
    // shadowBlur is not affected by the transform: the glow keeps its size in device pixels at every resolution
    double sigma = st_.shadowBlur / 2, pad = std::ceil(sigma * 3 + 2);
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

void Canvas::drawImageShadowDev(const Img& im, double dx, double dy, double dw, double dh, BLRgba32 col, double blurDev, double offXDev, double offYDev) {
  if (!im.ok() || col.a() == 0) return;
  BLMatrix2D m = c.user_transform();
  double k = std::sqrt(std::abs(m.m00 * m.m11 - m.m01 * m.m10));
  if (k <= 0) return;
  BLMatrix2D m2 = m;
  m2.m20 += offXDev; m2.m21 += offYDev;
  c.save();
  c.set_transform(m2);
  drawImageShadow(im, dx, dy, dw, dh, col, std::max(0.01, blurDev / k));
  c.restore();
}

static std::unordered_map<const void*, BLImage> blackCache;
void Canvas::drawImageBlack(const Img& im, double dx, double dy, double dw, double dh) {
  if (!im.ok()) return;
  auto it = blackCache.find(&im);
  if (it == blackCache.end()) {
    BLImage b;
    b.assign_deep(im.img);
    b.convert(BL_FORMAT_PRGB32);
    BLImageData d;
    b.make_mutable(&d);
    for (int y = 0; y < d.size.h; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
      for (int x = 0; x < d.size.w; x++) row[x] &= 0xFF000000u;
    }
    it = blackCache.emplace(&im, b).first;
  }
  c.blit_image(BLRect(dx, dy, dw, dh), it->second);
}
