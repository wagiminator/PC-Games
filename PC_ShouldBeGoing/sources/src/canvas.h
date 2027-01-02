// SHOULD BE GOING: a 2D drawing context with the semantics of the HTML canvas, on top of Blend2D.
// The game code was written for the canvas; keeping its model (current path, save/restore, globalAlpha,
// composite operations, gradients in user space, text alignment) lets it be ported almost line by line.
#pragma once
#include <blend2d/blend2d.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include "core.h"

// Blend2D sets itself up in a static initializer of its own. Visual Studio and macOS run that one after those of the
// game, so that global pictures, fonts and canvases would be built from an empty library and crash on first use.
// This makes every file that includes the header start the library first (it counts the calls).
static struct BlendFirst { BlendFirst() { bl_runtime_init(); } } blendFirst;

// A bitmap with its logical size; pix marks pixel art (the game switches smoothing off to draw it, as in the original)
struct Img {
  BLImage img;
  float w = 0, h = 0;
  bool pix = false;
  // copy at the size it is drawn on screen, so that it can be copied 1:1 (built on first use)
  mutable BLImage scaled;
  mutable bool scaledPix = false;
  mutable int wanted = 0;      // the width asked for last time: a copy is made only when a size is asked for twice
  mutable uint32_t bigId = 0;  // copies of more than a million pixels lie in a small store of their own (canvas.cpp)
  // the picture at half, a quarter, an eighth of its size, made when first needed; copies share them. Drawn from the next larger
  // one, a small picture keeps smooth edges wherever it stands and however it is turned
  mutable std::shared_ptr<std::vector<BLImage>> halves;
  const BLImage& nextLarger(double dw) const;
  void dropScaled() const { scaled.reset(); bigId = 0; }
  bool ok() const { return !img.is_empty(); }
  int pw() const { return img.width(); }
  int ph() const { return img.height(); }
};

// CSS colour strings: #rgb, #rrggbb, rgb(r,g,b), rgba(r,g,b,a)
BLRgba32 css(const char* s);
inline BLRgba32 css(const std::string& s) { return css(s.c_str()); }
inline BLRgba32 rgba(int r, int g, int b, float a) { return BLRgba32(r, g, b, (uint32_t)std::lround(U::clamp(a, 0, 1) * 255)); }

enum class Align { Left, Center, Right };
enum class Baseline { Alphabetic, Middle, Top };
enum class Comp { SourceOver, Lighter, SourceAtop, DestinationIn, Multiply, DestinationOut };

struct Grad {
  BLGradient g;
  Grad& stop(double o, BLRgba32 c) { g.add_stop(o, c); return *this; }
  Grad& stop(double o, const char* c) { g.add_stop(o, css(c)); return *this; }
};
Grad linear(double x0, double y0, double x1, double y1);
// radial gradient between two circles as in createRadialGradient(x0, y0, r0, x1, y1, r1)
Grad radial(double x0, double y0, double r0, double x1, double y1, double r1);

// Fonts used by the game; weight picks the face
enum class Family { Display, Sans };  // Lilita One, Fredoka
bool loadFonts(const std::string& dir);
// a data file as it is; on Android the files lie inside the app package, where only SDL can read them
BLArray<uint8_t> loadBytes(const std::string& path);

class Canvas {
 public:
  BLContext c;
  BLPath path;

  // begin drawing into img; scale = pixels per logical pixel
  void begin(BLImage& img, double scale, int threads = 0);
  // drawImage(ctx.canvas, ...): copy a strip of what has been drawn so far (logical y, height) shifted by dx
  void copyStrip(double y, double h, double dx);
  // shadowBlur on a picture: a blurred silhouette under it (cached per picture and size)
  void drawImageShadow(const Img& im, double dx, double dy, double dw, double dh, BLRgba32 col, double blur);
  // shadowBlur on a stroked path (the current path): cached under key, the path must keep its shape
  void strokeShadow(const std::string& key, BLRgba32 col, double blur);
  // shadowBlur on a filled path (the current path), cached under key; alpha: the fill's alpha
  void fillShadow(const std::string& key, BLRgba32 col, double blur, double alpha = 1);
  void end();
  // what has been drawn so far, pixel by pixel (device resolution): fn(row of 0xAARRGGBB, its number, width, height)
  void rows(const std::function<void(uint32_t*, int, int, int)>& fn);
  void pixels(const std::function<void(uint32_t* first, intptr_t perRow, int w, int h)>& fn);   // all of them at once
  double scale() const { return scale_; }

  // state
  void save();
  void restore();
  void setTransform(double a, double b, double cc, double d, double e, double f) { c.set_transform(BLMatrix2D(a * scale_, b * scale_, cc * scale_, d * scale_, e * scale_, f * scale_)); }
  void resetTransform() { c.set_transform(BLMatrix2D::make_scaling(scale_, scale_)); }
  void translate(double x, double y) { c.translate(x, y); }
  void rotate(double a) { c.rotate(a); }
  void scale(double x, double y) { c.scale(x, y); }
  void transform(double a, double b, double cc, double d, double e, double f) { c.apply_transform(BLMatrix2D(a, b, cc, d, e, f)); }
  void globalAlpha(double a) { alpha_ = a; c.set_global_alpha(a); }
  double globalAlpha() const { return alpha_; }
  void comp(Comp op);
  void smoothing(bool on) { st_.smooth = on; c.set_pattern_quality(on ? BL_PATTERN_QUALITY_BILINEAR : BL_PATTERN_QUALITY_NEAREST); }
  void fillStyle(BLRgba32 col) { c.set_fill_style(col); }
  void fillStyle(const char* col) { c.set_fill_style(css(col)); }
  void fillStyle(const std::string& col) { c.set_fill_style(css(col)); }
  void fillStyle(const Grad& g) { c.set_fill_style(g.g); }
  void fillStyle(const BLPattern& p) { c.set_fill_style(p); }
  void strokeStyle(BLRgba32 col) { c.set_stroke_style(col); }
  void strokeStyle(const char* col) { c.set_stroke_style(css(col)); }
  void strokeStyle(const std::string& col) { c.set_stroke_style(css(col)); }
  void strokeStyle(const Grad& g) { c.set_stroke_style(g.g); }
  void lineWidth(double w) { c.set_stroke_width(w); }
  void lineCap(BLStrokeCap cap) { c.set_stroke_caps(cap); }
  void lineJoin(BLStrokeJoin j) { c.set_stroke_join(j); }
  void lineDash(std::initializer_list<double> d);

  // path
  void beginPath() { path.clear(); }
  void moveTo(double x, double y) { path.move_to(x, y); }
  void lineTo(double x, double y);
  void quadraticCurveTo(double cx, double cy, double x, double y);
  void bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y);
  void closePath() { path.close(); }
  void arc(double x, double y, double r, double a0, double a1, bool ccw = false);
  void ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1);
  void rect(double x, double y, double w, double h) { path.add_rect(x, y, w, h); }
  void roundRect(double x, double y, double w, double h, double r);
  void fill() { c.fill_path(path); }
  void fillEvenOdd() { c.set_fill_rule(BL_FILL_RULE_EVEN_ODD); c.fill_path(path); c.set_fill_rule(BL_FILL_RULE_NON_ZERO); }
  void stroke() { c.stroke_path(path); }
  // only rectangular clips are supported (all the game needs, apart from one rounded picture frame)
  void clipRect(double x, double y, double w, double h);

  // shortcuts
  void fillRect(double x, double y, double w, double h) { c.fill_rect(BLRect(x, y, w, h)); }
  void strokeRect(double x, double y, double w, double h) { c.stroke_rect(BLRect(x, y, w, h)); }

  // images (drawImage)
  void drawImage(const Img& im, double dx, double dy, double dw, double dh);
  void drawImage(const Img& im, double dx, double dy) { drawImage(im, dx, dy, im.w, im.h); }
  // source rectangle in pixels of the picture file
  void drawImage(const Img& im, double sx, double sy, double sw, double sh, double dx, double dy, double dw, double dh);

  // text
  void font(int weight, double size, Family fam = Family::Display) { st_.weight = weight; st_.size = size; st_.fam = fam; }
  void textAlign(Align a) { st_.align = a; }
  void textBaseline(Baseline b) { st_.base = b; }
  double measureText(const std::string& s);
  void fillText(const std::string& s, double x, double y);
  void strokeText(const std::string& s, double x, double y);  // with the current stroke style, width and join
  // shadowBlur/shadowColor for text: a blurred copy under the text
  void shadow(BLRgba32 col, double blur) { st_.shadowCol = col; st_.shadowBlur = blur; }

 private:
  struct State {
    int weight = 700; double size = 16; Family fam = Family::Display;
    Align align = Align::Left; Baseline base = Baseline::Alphabetic;
    bool smooth = true;
    BLRgba32 shadowCol = BLRgba32(0); double shadowBlur = 0;
    double alpha = 1;
  };
  State st_;
  std::vector<State> stack_;
  double alpha_ = 1, scale_ = 1;
  BLImage* target_ = nullptr;
  bool blitScaled(const Img& im, double dx, double dy, double dw, double dh);
  void textRuns(const std::string& s, double x, double y, int draw, double* width);  // draw: 0 measure, 1 fill, 2 stroke
  void drawText(const std::string& s, double x, double y, bool stroke);
  void drawShadowText(const std::string& s, double x, double y);
};
