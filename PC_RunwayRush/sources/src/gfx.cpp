// RUNWAY RUSH (native): the painted sprites (counterpart of js/sprites.js and spr() in js/game.js).
// Every frame of the atlas is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level
// closest above its size on screen, so that the planes high in the sky and the small icons stay smooth.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include "paths.h"
#include "game.h"

namespace RR {
namespace Gfx {
struct Frame { int atlas = 0; float sx, sy, sw, sh, r[4]; std::vector<BLImage> mips; };
static std::unordered_map<std::string, Frame> F;
static Img bgs[3];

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
    in >> kind;
    if (kind != "frame") continue;
    Frame fr;
    in >> name >> fr.atlas >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.r[0] >> fr.r[1] >> fr.r[2] >> fr.r[3];
    BLImage crop((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
    BLContext g(crop);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), atlas, BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
    g.end();
    fr.mips = mipChain(crop);
    F[name] = std::move(fr);
  }
  for (int i = 0; i < 3; i++) {
    char b[32]; std::snprintf(b, sizeof b, "/img/bg%d.png", i);
    Img& im = bgs[i];
    if (im.img.read_from_file((dir + b).c_str()) == BL_SUCCESS) { im.img.convert(BL_FORMAT_PRGB32); im.w = (float)im.img.width(); im.h = (float)im.img.height(); }
  }
  return !F.empty();
}
bool hasFrame(const std::string& key) { return F.count(key) > 0; }
const float* rect(const std::string& key) { auto it = F.find(key); return it == F.end() ? nullptr : it->second.r; }
const Img& bg(int i) { return bgs[std::max(0, std::min(2, i))]; }

void spr(Canvas& c, const std::string& key) {
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  const BLImage& im = level(f.mips, c.c.final_transform(), f.sw, f.sh, f.r[2], f.r[3]);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(f.r[0], f.r[1], f.r[2], f.r[3]), im);
}
}  // namespace Gfx
}  // namespace RR
