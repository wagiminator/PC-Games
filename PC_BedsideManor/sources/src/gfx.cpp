// BEDSIDE MANOR (native): the painted sprites (counterpart of js/sprites.js and spr() in js/render.js).
// Every frame of the atlas pages is cut out once and halved step by step (a mipmap chain); a sprite is drawn from
// the level closest above its size on screen, so that people and furniture stay smooth when the view is zoomed out.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <array>
#include <unordered_map>
#include "paths.h"
#include "game.h"

namespace BM {
namespace Gfx {
struct Frame { int atlas = 0; float sx, sy, sw, sh, r[4]; std::vector<BLImage> mips; };
static std::unordered_map<std::string, Frame> F;
static BLImage floors[6];
static Img titleImg;
static std::unordered_map<std::string, std::array<float, 2>> HIPS, NOSE;
static std::unordered_map<std::string, std::array<float, 3>> FIX;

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
  constexpr int PAGES = 6;
  BLImage atlas[PAGES];
  for (int n = 0; n < PAGES; n++) {
    if (atlas[n].read_from_file((dir + "/img/atlas" + std::to_string(n) + ".png").c_str()) != BL_SUCCESS) return false;
    atlas[n].convert(BL_FORMAT_PRGB32);
  }
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string kind, name;
    in >> kind >> name;
    if (kind == "hips") { std::array<float, 2> h; in >> h[0] >> h[1]; HIPS[name] = h; continue; }
    if (kind == "nose") { std::array<float, 2> h; in >> h[0] >> h[1]; NOSE[name] = h; continue; }
    if (kind == "fix") { std::array<float, 3> x; in >> x[0] >> x[1] >> x[2]; FIX[name] = x; continue; }
    if (kind != "frame") continue;
    Frame fr;
    in >> fr.atlas >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.r[0] >> fr.r[1] >> fr.r[2] >> fr.r[3];
    BLImage crop((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
    BLContext g(crop);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), atlas[fr.atlas % PAGES], BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
    g.end();
    fr.mips = mipChain(crop);
    F[name] = std::move(fr);
  }
  BLImage g;
  if (g.read_from_file((dir + "/img/floors.png").c_str()) == BL_SUCCESS) {
    g.convert(BL_FORMAT_PRGB32);
    for (int q = 0; q < 6; q++) {
      floors[q].create(256, 256, BL_FORMAT_PRGB32);
      BLContext c(floors[q]);
      c.set_comp_op(BL_COMP_OP_SRC_COPY);
      c.blit_image(BLPointI(0, 0), g, BLRectI(q * 256, 0, 256, 256));
      c.end();
    }
  }
  if (titleImg.img.read_from_file((dir + "/img/title.png").c_str()) == BL_SUCCESS) { titleImg.img.convert(BL_FORMAT_PRGB32); titleImg.w = W; titleImg.h = H; }
  return !F.empty();
}
const float* nose(const std::string& key) { auto it = NOSE.find(key); return it == NOSE.end() ? nullptr : it->second.data(); }
const float* hips(const std::string& key) { auto it = HIPS.find(key); return it == HIPS.end() ? nullptr : it->second.data(); }
const float* fix(const std::string& spr) { auto it = FIX.find(spr); return it == FIX.end() ? nullptr : it->second.data(); }
bool hasFrame(const std::string& key) { return F.count(key) > 0; }
const float* rect(const std::string& key) { auto it = F.find(key); return it == F.end() ? nullptr : it->second.r; }
const float* size(const std::string& key) { auto it = F.find(key); return it == F.end() ? nullptr : &it->second.sw; }
const BLImage& floorTex(int q) { return floors[std::max(0, std::min(5, q))]; }
const Img& title() { return titleImg; }

// people in strange colours: made once for each picture and kept
const std::string& tinted(const std::string& key, const std::string& how) {
  static std::unordered_map<std::string, std::string> names;
  std::string id = key + "#" + how; auto known = names.find(id); if (known != names.end()) return known->second;
  auto it = F.find(key); if (it == F.end()) return names[id] = key;
  Frame fr = it->second; int w = (int)fr.sw, h = (int)fr.sh;
  BLImage im(w, h, BL_FORMAT_PRGB32); BLImageData in, out; it->second.mips[0].get_data(&in); im.make_mutable(&out);
  for (int y = 0; y < h; y++) {
    const uint32_t* a = (const uint32_t*)((const uint8_t*)in.pixel_data + y * in.stride); uint32_t* b = (uint32_t*)((uint8_t*)out.pixel_data + y * out.stride);
    for (int x = 0; x < w; x++) {
      uint32_t v = a[x], al = v >> 24; if (!al) { b[x] = 0; continue; }
      double q = 255.0 / al, r = ((v >> 16) & 255) * q, g = ((v >> 8) & 255) * q, bl = (v & 255) * q, l = r * 0.3 + g * 0.59 + bl * 0.11;
      if (how == "gray") r = g = bl = l;
      else if (how == "ice") { r = r * 0.42 + (60 + l * 0.6) * 0.58; g = g * 0.42 + (120 + l * 0.52) * 0.58; bl = bl * 0.42 + (165 + l * 0.35) * 0.58; }
      else if (how == "rust") {
        double k = std::sin(x * 0.21 + std::sin(y * 0.13) * 2) + std::sin(y * 0.17 + std::sin(x * 0.11) * 2.2) > 0.35 ? 0.78 : 0.26;
        r = r * (1 - k) + (40 + l * 0.75) * k; g = g * (1 - k) + (16 + l * 0.38) * k; bl = bl * (1 - k) + (6 + l * 0.14) * k;
      } else { double s = std::sin((y + x * 0.35 + std::sin(x * 0.12) * 5) * 0.5) > 0 ? 100 + l * 0.6 : l * 0.36; r = r * 0.3 + s * 0.7; g = g * 0.3 + s * 0.7; bl = bl * 0.3 + s * 0.7; }
      auto c8 = [&](double c) { return (uint32_t)std::lround(std::min(255.0, std::max(0.0, c)) * al / 255); };
      b[x] = (al << 24) | (c8(r) << 16) | (c8(g) << 8) | c8(bl);
    }
  }
  fr.mips = mipChain(im); F[id] = std::move(fr);
  return names[id] = id;
}

void spr(Canvas& c, const std::string& key) {
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  const BLImage& im = level(f.mips, c.c.final_transform(), f.sw, f.sh, f.r[2], f.r[3]);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(f.r[0], f.r[1], f.r[2], f.r[3]), im);
}
void drawFrame(Canvas& c, const std::string& key, double dx, double dy, double dw, double dh) {
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  const BLImage& im = level(f.mips, c.c.final_transform(), f.sw, f.sh, (float)dw, (float)dh);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(dx, dy, dw, dh), im);
}
}  // namespace Gfx
}  // namespace BM
