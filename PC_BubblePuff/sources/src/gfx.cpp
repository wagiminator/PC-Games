// BUBBLE PUFF (native): the painted sprites (counterpart of js/gfx.js and js/sprites.js).
// Every frame of the atlas is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level
// closest above its size on screen. Tinted copies (angry monsters, the golden dragon of the cheat, the blue dragon of
// player 2) and the flashing boss are made once per sprite, pixel by pixel with the canvas blend formulas.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include "paths.h"
#include "game.h"

namespace BP {
namespace Gfx {
struct Frame { float sx, sy, sw, sh, r[4]; BLImage crop; std::vector<BLImage> mips; };
static std::unordered_map<std::string, Frame> F;
static std::unordered_map<std::string, std::vector<BLImage>> tinted;
static std::vector<std::vector<std::string>> mapRows;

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
    int at;
    in >> kind;
    if (kind != "frame") continue;
    Frame fr;
    in >> name >> at >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.r[0] >> fr.r[1] >> fr.r[2] >> fr.r[3];
    fr.crop.create((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
    BLContext g(fr.crop);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), atlas, BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
    g.end();
    fr.mips = mipChain(fr.crop);
    F[name] = std::move(fr);
  }
  // the rounds: 21 rows of the left half per map, maps separated by an empty line
  std::ifstream mf(osPath(dir + "/gen/maps.txt"));
  std::vector<std::string> cur;
  while (std::getline(mf, line)) {
    if (line.empty()) { if (!cur.empty()) mapRows.push_back(cur); cur.clear(); }
    else cur.push_back(line);
  }
  if (!cur.empty()) mapRows.push_back(cur);
  return !F.empty() && !mapRows.empty();
}
bool hasFrame(const std::string& key) { return F.count(key) > 0; }
const float* rect(const std::string& key) { auto it = F.find(key); return it == F.end() ? nullptr : it->second.r; }
const std::vector<std::vector<std::string>>& maps() { return mapRows; }

/* ---------- tints ---------- */
static float lum(float r, float g, float b) { return 0.3f * r + 0.59f * g + 0.11f * b; }
// SetLum of the W3C compositing spec (the "color" blend mode: hue and saturation of the source, luminosity of the backdrop)
static void setLum(float& r, float& g, float& b, float l) {
  float d = l - lum(r, g, b);
  r += d; g += d; b += d;
  float L = lum(r, g, b), n = std::min({r, g, b}), x = std::max({r, g, b});
  if (n < 0) { r = L + (r - L) * L / (L - n); g = L + (g - L) * L / (L - n); b = L + (b - L) * L / (L - n); }
  if (x > 1) { r = L + (r - L) * (1 - L) / (x - L); g = L + (g - L) * (1 - L) / (x - L); b = L + (b - L) * (1 - L) / (x - L); }
}
static const float ANGRY[3] = {1, 42 / 255.f, 64 / 255.f}, GOLD[3] = {1, 200 / 255.f, 26 / 255.f};
// player 2: the green tones turned blue (hue + 105°), belly, spikes and eyes stay (blueShift in gfx.js)
static void blueShift(float& r, float& g, float& b) {
  float mx = std::max({r, g, b}), mn = std::min({r, g, b}), l = (mx + mn) / 2, dd = mx - mn;
  if (dd < 0.08f) return;
  float hue = mx == r ? std::fmod((g - b) / dd, 6.f) : mx == g ? (b - r) / dd + 2 : (r - g) / dd + 4;
  hue *= 60; if (hue < 0) hue += 360;
  if (hue < 65 || hue > 170) return;
  float s = dd / (1 - std::fabs(2 * l - 1)), nh = hue + 105, c = (1 - std::fabs(2 * l - 1)) * s, x = c * (1 - std::fabs(std::fmod(nh / 60, 2.f) - 1)), m = l - c / 2;
  int k = (int)std::floor(nh / 60) % 6;
  const float rgb[6][3] = {{c, x, 0}, {x, c, 0}, {0, c, x}, {0, x, c}, {x, 0, c}, {c, 0, x}};
  r = rgb[k][0] + m; g = rgb[k][1] + m; b = rgb[k][2] + m;
}
static BLImage makeTint(const BLImage& src, Tint tint) {
  BLImage out;
  out.create(src.width(), src.height(), BL_FORMAT_PRGB32);
  BLImageData a, o;
  src.get_data(&a);
  out.make_mutable(&o);
  for (int y = 0; y < a.size.h; y++) {
    const uint32_t* s = (const uint32_t*)((const uint8_t*)a.pixel_data + (size_t)y * a.stride);
    uint32_t* d = (uint32_t*)((uint8_t*)o.pixel_data + (size_t)y * o.stride);
    for (int x = 0; x < a.size.w; x++) {
      uint32_t p = s[x];
      float ab = (p >> 24) / 255.f;
      if (ab <= 0) { d[x] = 0; continue; }
      // unpremultiplied backdrop colour, as getImageData gives it (8 bits)
      float cb[3] = {std::round(((p >> 16) & 255) / ab) / 255.f, std::round(((p >> 8) & 255) / ab) / 255.f, std::round((p & 255) / ab) / 255.f};
      for (float& c : cb) c = std::min(1.f, c);
      float r, g, b, al;
      if (tint == Tint::P2) { r = cb[0]; g = cb[1]; b = cb[2]; blueShift(r, g, b); al = ab; }
      else if (tint == Tint::Bright) { r = std::min(1.f, cb[0] * 2.5f); g = std::min(1.f, cb[1] * 2.5f); b = std::min(1.f, cb[2] * 2.5f); al = ab; }
      else {
        const float* cs = tint == Tint::Angry ? ANGRY : GOLD;
        float as = tint == Tint::Gold ? 0.8f : 0.85f;
        // fillRect with the tint, globalAlpha as, blend mode "color", over the sprite
        float br = cs[0], bg = cs[1], bb = cs[2];
        setLum(br, bg, bb, lum(cb[0], cb[1], cb[2]));
        float pr[3], ao = as + ab * (1 - as);
        const float B[3] = {br, bg, bb};
        for (int k = 0; k < 3; k++) pr[k] = as * ((1 - ab) * cs[k] + ab * B[k]) + (1 - as) * ab * cb[k];  // premultiplied
        r = pr[0] / ao; g = pr[1] / ao; b = pr[2] / ao; al = ao;
        if (tint == Tint::Angry) {
          // fillRect #ffd6dc with "multiply", alpha 1
          const float m[3] = {1, 214 / 255.f, 220 / 255.f};
          float c2[3] = {r, g, b};
          for (int k = 0; k < 3; k++) c2[k] = (1 - al) * m[k] + al * m[k] * c2[k];
          r = c2[0]; g = c2[1]; b = c2[2]; al = 1;
        }
        al *= ab;  // destination-in with the sprite itself
      }
      auto q = [&](float c) { return (uint32_t)std::lround(std::min(1.f, std::max(0.f, c)) * al * 255); };
      d[x] = ((uint32_t)std::lround(al * 255) << 24) | (q(r) << 16) | (q(g) << 8) | q(b);
    }
  }
  return out;
}

static void drawFrame(Canvas& c, const Frame& f, const std::vector<BLImage>& mips) {
  const BLImage& im = level(mips, c.c.final_transform(), f.sw, f.sh, f.r[2], f.r[3]);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(f.r[0], f.r[1], f.r[2], f.r[3]), im);
}
bool spr(Canvas& c, const std::string& key, Tint tint) {
  auto it = F.find(key);
  if (it == F.end()) return false;
  const Frame& f = it->second;
  if (tint == Tint::None) { drawFrame(c, f, f.mips); return true; }
  std::string id = key + "|" + std::to_string((int)tint);
  auto t = tinted.find(id);
  if (t == tinted.end()) t = tinted.emplace(id, mipChain(makeTint(f.crop, tint))).first;
  drawFrame(c, f, t->second);
  return true;
}
}  // namespace Gfx
}  // namespace BP
