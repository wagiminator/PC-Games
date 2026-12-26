// DEEP DINER (native): the painted sprites (counterpart of js/gfx.js and js/sprites.js).
// Every frame of the atlas is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level
// closest above its size on screen, so that small fish stay smooth instead of flickering.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include "paths.h"
#include "game.h"

namespace DD {
namespace Gfx {
struct Frame { int atlas = 0; float sx, sy, sw, sh, dx, dy, dw, dh; std::vector<BLImage> mips; };
static std::unordered_map<std::string, Frame> F;
struct Floor { BLImage img; float w = 0, h = 0, top = 0; Img scaled; };
static Floor floors[5];
static BLImage wreck, ice;

static std::vector<BLImage> mipChain(const BLImage& src) {
  std::vector<BLImage> m{src};
  while (m.back().width() > 4 && m.back().height() > 4) {
    const BLImage& last = m.back();
    int w = (last.width() + 1) / 2, h = (last.height() + 1) / 2;
    BLImage im(w, h, BL_FORMAT_PRGB32);
    BLContext g(im);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, w, h), last);
    g.end();
    m.push_back(im);
  }
  return m;
}
// the level for drawing the picture (sw x sh pixels) at dw x dh units under the current transform
static const BLImage& level(const std::vector<BLImage>& mips, const BLMatrix2D& m, float sw, float sh, float dw, float dh) {
  double kx = std::hypot(m.m00, m.m01), ky = std::hypot(m.m10, m.m11);
  double ratio = std::min(sw / std::max(1e-6, std::fabs(dw) * kx), sh / std::max(1e-6, std::fabs(dh) * ky));
  int l = ratio >= 2 ? (int)std::floor(std::log2(ratio)) : 0;
  return mips[std::min<size_t>(l, mips.size() - 1)];
}
// a scaled copy of a picture, made from its mipmap chain (bilinear from the level just above the size)
static BLImage scaledCopy(const BLImage& src, int w, int h) {
  auto mips = mipChain(src);
  const BLImage* from = &mips[0];
  for (auto& mm : mips) if (mm.width() >= w && mm.height() >= h) from = &mm;
  BLImage out(w, h, BL_FORMAT_PRGB32);
  BLContext g(out);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  g.blit_image(BLRect(0, 0, w, h), *from);
  g.end();
  return out;
}

bool load(const std::string& dir) {
  std::ifstream f(osPath(dir + "/gen/frames.txt"));
  if (!f) return false;
  BLImage atlas;
  if (atlas.read_from_file((dir + "/img/atlas0.png").c_str()) != BL_SUCCESS) return false;
  atlas.convert(BL_FORMAT_PRGB32);
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string kind, name;
    in >> kind;
    if (kind == "floor") {
      int i; std::string file; float top;
      in >> i >> file >> top;
      if (i < 0 || i >= 5) continue;
      Floor& fl = floors[i];
      if (fl.img.read_from_file((dir + "/img/" + file).c_str()) != BL_SUCCESS) continue;
      fl.img.convert(BL_FORMAT_PRGB32);
      fl.w = (float)fl.img.width(); fl.h = (float)fl.img.height(); fl.top = top;
      // drawn across the width of the screen: scaled at the resolution of the screen when first drawn
    } else if (kind == "frame") {
      Frame fr;
      in >> name >> fr.atlas >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.dx >> fr.dy >> fr.dw >> fr.dh;
      BLImage crop((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
      BLContext g(crop);
      g.set_comp_op(BL_COMP_OP_SRC_COPY);
      g.blit_image(BLPointI(0, 0), atlas, BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
      g.end();
      fr.mips = mipChain(crop);
      F[name] = std::move(fr);
    }
  }
  wreck.read_from_file((dir + "/img/wreck.png").c_str());
  wreck.convert(BL_FORMAT_PRGB32);
  ice.read_from_file((dir + "/img/ice.png").c_str());
  ice.convert(BL_FORMAT_PRGB32);
  return !F.empty();
}
bool hasFrame(const std::string& key) { return F.count(key) > 0; }

static void sprAt(Canvas& c, const Frame& f, float dx, float dy, float dw, float dh) {
  const BLImage& im = level(f.mips, c.c.final_transform(), f.sw, f.sh, dw, dh);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(dx, dy, dw, dh), im);
}
void spr(Canvas& c, const std::string& key) {
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  sprAt(c, f, f.dx, f.dy, f.dw, f.dh);
}
static void glow(Canvas& c, const char* col, float rx, float ry, float r) {
  c.save();
  c.strokeStyle(col);
  c.globalAlpha(0.42);
  c.lineWidth(std::max(2.5f, r * 0.09f) + 5);
  c.beginPath(); c.ellipse(0, 0, rx, ry, 0, 0, U::TAU); c.stroke();
  c.restore();
}

/* ---------- fish ---------- */
void fish(Canvas& c, const Fish& f, float t, const char* gl) {
  const Species& sp = *f.sp;
  const std::string& key = sp.key;
  float r = f.r, L = r * (sp.lng > 0 ? sp.lng : 1), Hh = r * 0.62f * sp.tall;
  c.save();
  c.translate(f.x, f.y); c.scale(f.face, 1); c.rotate(f.tilt);
  if (key == "shrimp" || key == "seahorse") {
    if (gl) glow(c, gl, r * 1.05f, r * 0.75f, r);
    if (key == "shrimp") c.transform(1, 0, 0, 1 + std::sin(t * 8 + f.ph) * 0.05, 0, 0);
    else c.rotate(std::sin(t * 2 + f.ph) * 0.08);
    c.scale(r, r); spr(c, key); c.restore();
    return;
  }
  float p = f.puffed;
  if (p > 0.5f) {
    if (gl) glow(c, gl, r * 1.45f, r * 1.5f, r);
    float k = 0.75f + p * 0.25f; c.scale(r * k, r * k); spr(c, "puffer_puffed"); c.restore();
    return;
  }
  if (p > 0) { float k = 1 + p * 0.6f; c.scale(k, k * 1.25f); }
  if (gl) glow(c, gl, L * 1.03f, Hh * 1.06f, r);
  // the tail wags around its joint
  float wag = std::sin(t * f.wagSpeed + f.ph) * 0.35f;
  c.save(); c.translate(-L * 0.92f, 0); c.rotate(wag); c.translate(L * 0.92f, 0); c.scale(r, r); spr(c, key + "_tail"); c.restore();
  // body, mouth open while eating
  c.save(); c.scale(r, r); spr(c, f.mouth > 0.35f ? key + "_open" : key + "_body");
  if (f.player && f.crown) spr(c, "crown");
  c.restore();
  if (sp.lure) {
    float lx = L * 1.3f, ly = -Hh * 1.2f;
    c.fillStyle(radial(lx, ly, 0, lx, ly, r * 0.9f).stop(0, rgba(255, 255, 180, 0.55f + std::sin(t * 3) * 0.15f)).stop(1, rgba(255, 255, 120, 0)));
    c.beginPath(); c.arc(lx, ly, r * 0.9f, 0, U::TAU); c.fill();
  }
  c.restore();
}

/* ---------- hazards and treasure ---------- */
void jelly(Canvas& c, float x, float y, float r, float ph, float t) {
  float pulse = 1 + std::sin(t * 3 + ph) * 0.12f;
  c.save(); c.translate(x, y);
  c.transform(pulse, 0, std::sin(t * 2 + ph) * 0.08, 1 / std::sqrt(pulse), 0, 0);
  c.scale(r, r); spr(c, "jelly"); c.restore();
}
static const float LAMP[2] = {0.07f, -0.24f};
void mine(Canvas& c, float mx, float my, float r, float ph, float t) {
  float y = my + std::sin(t * 1.5f + ph) * 6;
  // chain down to the sea floor
  c.save(); c.strokeStyle("#2a2a34"); c.lineWidth(3);
  for (float yy = y + r; yy < FLOOR + 20; yy += 9) { c.beginPath(); c.ellipse(mx, yy + 4, 3, 5, 0, 0, U::TAU); c.stroke(); }
  c.restore();
  c.save(); c.translate(mx, y); c.scale(r, r); spr(c, "mine"); c.restore();
  if (std::sin(t * 6) > 0) {
    float lx = mx + LAMP[0] * r, ly = y + LAMP[1] * r;
    c.fillStyle(radial(lx, ly, 0, lx, ly, r * 0.7f).stop(0, "rgba(255,60,40,0.9)").stop(1, "rgba(255,40,20,0)"));
    c.beginPath(); c.arc(lx, ly, r * 0.7f, 0, U::TAU); c.fill();
  }
}
void oyster(Canvas& c, float x, float y, float open, bool pearl, float t) {
  c.save(); c.translate(x, y);
  spr(c, "oyster_base");
  if (pearl && open > 0.3f) {
    spr(c, "pearl");
    c.fillStyle("rgba(255,255,255,0.8)"); float s = std::sin(t * 5) * 3 + 4; c.fillRect(10, -20, 2, s);
  }
  c.translate(-30, 0); c.rotate(-open * 0.9f); c.translate(30, 0);
  spr(c, "oyster_lid");
  c.restore();
}

/* ---------- sea floor, backdrops, seaweed ---------- */
// painted seabed strip: its solid ground line sits just above the old sand line
void floor(Canvas& c, int wi) {
  Floor& fl = floors[wi];
  if (fl.img.is_empty()) return;
  float k = W / fl.w, top = FLOOR - 18 - fl.top * k;
  double K = c.scale();
  if (fl.scaled.img.is_empty() || fl.scaled.w != W || std::fabs(fl.scaled.img.width() - W * K) > 0.5) {
    fl.scaled.img = scaledCopy(fl.img, (int)std::lround(W * K), (int)std::lround(fl.h * k * K));
    fl.scaled.w = W; fl.scaled.h = (float)(fl.scaled.img.height() / K); fl.scaled.dropScaled();
  }
  c.drawImage(fl.scaled, 0, top, W, std::max(fl.h * k, H - top + 2));
}
// the clawed frog: one sprite per pose, anchored at its centre of mass
void frog(Canvas& c, float x, float y, float r, float face, float rot, bool sitting, float ft, const std::string& pose, const char* gl) {
  auto it = F.find(pose);
  if (it == F.end()) return;
  const Frame& f = it->second;
  c.save(); c.translate(x, y); c.scale(face, 1); c.rotate(rot);
  if (sitting) c.scale(1, 1 + std::sin(ft * 3) * 0.02);  // breathing
  if (gl) glow(c, gl, r * f.dw * 0.5f, r * f.dh * 0.42f, r);
  sprAt(c, f, f.dx * r, f.dy * r, f.dw * r, f.dh * r);
  c.restore();
}
// painted far scenery, baked into the static background: the wreck and the icebergs
void releaseBackdrops() { wreck.reset(); ice.reset(); }
void backdrop(Canvas& g, int wi) {
  if (wi == 2 && !wreck.is_empty()) {
    float w = 860, h = w * wreck.height() / wreck.width();
    Img cv;
    cv.img = scaledCopy(wreck, (int)std::lround(w * g.scale()), (int)std::lround(h * g.scale()));
    cv.w = w; cv.h = h;
    {
      BLContext t(cv.img);
      t.set_comp_op(BL_COMP_OP_SRC_ATOP);
      t.fill_all(css("rgba(12,40,70,0.36)"));  // sink it into the distance
      t.end();
    }
    g.save(); g.translate(800, FLOOR - 25); g.rotate(-0.05); g.drawImage(cv, -w / 2, -h, w, h); g.restore();
  } else if (wi == 3 && !ice.is_empty()) {
    float h = (W * ice.height() / ice.width()) * 0.8f;
    Img im;
    im.img = scaledCopy(ice, (int)std::lround(W * g.scale()), (int)std::lround(h * g.scale()));
    im.w = W; im.h = h;
    g.save(); g.globalAlpha(0.92); g.drawImage(im, 0, 22, W, h); g.restore();
  }
}
static const char* PLANT[5] = {"plant_grass", "plant_kelp", "plant_brown", nullptr, "plant_purple"};
// each plant is pre-rendered once at its screen size (the back row of the kelp forest also darkened),
// then drawn in sheared bands so the stem bends smoothly without steps
static std::unordered_map<std::string, BLImage> plantCache;
static const BLImage& plantImage(const Frame& f, const std::string& key, float w, float h, bool far, double K) {
  std::string k = key + "|" + std::to_string((int)std::lround(h)) + "|" + (far ? "1" : "0") + "|" + std::to_string((int)std::lround(K * 100));
  auto it = plantCache.find(k);
  if (it != plantCache.end()) return it->second;
  if (plantCache.size() > 64) plantCache.clear();
  w *= (float)K; h *= (float)K;  // at the resolution of the screen
  BLImage cv((int)std::ceil(w) + 2, (int)std::ceil(h) + 2, BL_FORMAT_PRGB32);
  BLContext g(cv);
  g.clear_all();
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  BLMatrix2D id = BLMatrix2D::make_identity();
  g.blit_image(BLRect(1, 1, w, h), level(f.mips, id, f.sw, f.sh, w, h));
  if (far) { g.set_comp_op(BL_COMP_OP_SRC_ATOP); g.fill_all(css("rgba(6,40,40,0.5)")); }
  g.end();
  return plantCache[k] = cv;
}
void kelp(Canvas& c, float x, float y, float h, float t, int i, int wi) {
  const char* key = PLANT[wi];
  if (!key) return;
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  bool far = wi == 1 && i % 2;  // the kelp forest gets a smaller, darker back row
  if (far) h *= 0.62f;
  float w = h * (f.sw / f.sh);
  const float K = (float)c.scale();
  const BLImage& im = plantImage(f, key, w, h, far, K);
  float iw = (float)im.width(), ih = (float)im.height();  // pixels: K per logical pixel
  float amp = std::min(26.f, h * 0.12f), bh = (h + 2) / 8;
  const int N = 8;
  auto off = [&](float u) { return std::sin(t * 1.1f + i * 1.7f + u * 2.4f) * amp * u * u; };  // u: 0 at the root, 1 at the tip
  c.save(); c.translate(x, y); if (i % 2) c.scale(-1, 1);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  for (int k = 0; k < N; k++) {
    float y0 = -(h + 1) + k * bh, u1 = 1 - (float)k / N, u0 = 1 - (float)(k + 1) / N;  // band from the tip downwards
    float o1 = off(u1), o0 = off(u0), sh = (o0 - o1) / bh;
    // rows k*bh .. k*bh + bh (+1 overlap) of the picture, drawn 1:1 at y0 in the sheared frame
    int s0 = (int)std::floor(k * bh * K), s1 = std::min((int)ih, (int)std::ceil((k * bh + bh + (k < N - 1 ? 1 : 0)) * K));
    if (s1 <= s0) continue;
    c.save(); c.transform(1, 0, sh, 1, o1 - sh * y0, 0);
    c.c.blit_image(BLRect(-iw / K / 2, -(h + 1) + s0 / K, iw / K, (s1 - s0) / K), im, BLRectI(0, s0, (int)iw, s1 - s0));
    c.restore();
  }
  c.restore();
}
}  // namespace Gfx
}  // namespace DD
