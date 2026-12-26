// DINO HAVEN (native): the painted sprites (counterpart of js/sprites.js and spr() in js/render.js).
// Every frame of the atlas is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level
// closest above its size on screen, so that dinosaurs, guests and trees stay smooth when the view is zoomed out.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include "paths.h"
#include "game.h"

namespace DH {
namespace Gfx {
struct Frame { int atlas = 0; float sx, sy, sw, sh, r[4]; std::vector<BLImage> mips; };
static std::unordered_map<std::string, Frame> F;
static BLImage ground[4];
static Img startImg;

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
  std::vector<BLImage> atlas;  // atlas0.png, atlas1.png ...
  for (BLImage im; im.read_from_file((dir + "/img/atlas" + std::to_string(atlas.size()) + ".png").c_str()) == BL_SUCCESS; im = BLImage()) { im.convert(BL_FORMAT_PRGB32); atlas.push_back(im); }
  if (atlas.empty()) return false;
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string kind, name;
    in >> kind;
    if (kind != "frame") continue;
    Frame fr;
    in >> name >> fr.atlas >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.r[0] >> fr.r[1] >> fr.r[2] >> fr.r[3];
    if (fr.atlas < 0 || fr.atlas >= (int)atlas.size()) return false;
    BLImage crop((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
    BLContext g(crop);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), atlas[fr.atlas], BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
    g.end();
    fr.mips = mipChain(crop);
    F[name] = std::move(fr);
  }
  BLImage g;
  if (g.read_from_file((dir + "/img/ground.png").c_str()) == BL_SUCCESS) {
    g.convert(BL_FORMAT_PRGB32);
    for (int q = 0; q < 4; q++) {
      ground[q].create(512, 512, BL_FORMAT_PRGB32);
      BLContext c(ground[q]);
      c.set_comp_op(BL_COMP_OP_SRC_COPY);
      c.blit_image(BLPointI(0, 0), g, BLRectI(q * 512, 0, 512, 512));
      c.end();
    }
  }
  if (startImg.img.read_from_file((dir + "/img/start.png").c_str()) == BL_SUCCESS) { startImg.img.convert(BL_FORMAT_PRGB32); startImg.w = W; startImg.h = H; }
  return !F.empty();
}
bool hasFrame(const std::string& key) { return F.count(key) > 0; }
const float* rect(const std::string& key) { auto it = F.find(key); return it == F.end() ? nullptr : it->second.r; }
void picture(Canvas& c, const std::string& file, double dx, double dy, double dw, double dh) {
  static std::vector<std::pair<std::string, std::vector<BLImage>>> kept;  // the last ones shown
  auto it = std::find_if(kept.begin(), kept.end(), [&](auto& p) { return p.first == file; });
  if (it == kept.end()) {
    BLImage im;
    if (im.read_from_file(file.c_str()) != BL_SUCCESS) { im.create(1, 1, BL_FORMAT_PRGB32); BLContext g(im); g.clear_all(); g.end(); std::fprintf(stderr, "missing picture %s\n", file.c_str()); }
    im.convert(BL_FORMAT_PRGB32);
    if (kept.size() >= 3) kept.erase(kept.begin());
    kept.push_back({file, mipChain(im)});
    it = kept.end() - 1;
  }
  const BLImage& im = level(it->second, c.c.final_transform(), it->second[0].width(), it->second[0].height(), (float)dw, (float)dh);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(dx, dy, dw, dh), im);
}
const BLImage& groundTex(int q) { return ground[q & 3]; }
const Img& start() { return startImg; }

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
}  // namespace DH
