// SHOULD BE GOING: pictures
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <chrono>
#include <future>
#include <map>
#include <SDL3/SDL.h>
#include "game.h"

namespace WG {
struct Kept { Img im; Uint64 used = 0; };
static std::map<std::string, Kept> all; std::string picAlso;
/* Called when a screen opens: pictures that have not been shown for a while make room. */
void tidy() { Uint64 now = SDL_GetTicks(); for (auto it = all.begin(); it != all.end();) it = now - it->second.used > 3000 ? all.erase(it) : std::next(it); }
void trimCopies() { Uint64 now = SDL_GetTicks(); for (auto it = all.begin(); it != all.end();) it = it->first.back() != '@' && now - it->second.used > 2500 ? all.erase(it) : std::next(it); }
/* The wide pictures take a tenth of a second to unpack: that is done in the background, before they are wanted. */
static std::map<std::string, std::future<BLImage>> coming;
void ahead(const std::string& name) {
  if (all.count(name + '@') || coming.count(name)) return; coming[name] = std::async(std::launch::async, [name] { BLImage im; for (const char* e : {".png", ".jpg"}) { auto d = loadBytes(dataDir + "/img/" + name + e); if (!d.is_empty() && im.read_from_data(d) == BL_SUCCESS) { im.convert(BL_FORMAT_PRGB32); break; } } return im; });
}
void drop(const std::string& name) { all.erase(name + '@'); }
void forget() { for (auto it = coming.begin(); it != coming.end();) it = it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready ? coming.erase(it) : std::next(it); }
static bool loadPicture(const std::string& name, BLImage& im) {
  auto c = coming.find(name); if (c != coming.end()) { im = c->second.get(); coming.erase(c); if (!im.is_empty()) return true; }
  for (const char* e : {".png", ".jpg"}) { auto d = loadBytes(dataDir + "/img/" + name + e); if (!d.is_empty() && im.read_from_data(d) == BL_SUCCESS) { im.convert(BL_FORMAT_PRGB32); return true; } } return false;
}
Img& pic(const std::string& name, const char* use) {
  std::string key = name + '@' + use; if (*use && !picAlso.empty()) key += picAlso; auto it = all.find(key);
  if (it != all.end()) { it->second.used = SDL_GetTicks(); return it->second.im; }
  all[key].used = SDL_GetTicks(); Img& im = all[key].im;
  if (*use) {                                                 // shares the picture, but keeps a copy at its own size
    const Img& o = pic(name); if (!o.halves) o.halves = std::make_shared<std::vector<BLImage>>();
    im.img = o.img; im.halves = o.halves; im.w = o.w; im.h = o.h; return im;
  }
  if (name.back() == '~') {                                    // mirrored
    const Img& o = pic(name.substr(0, name.size() - 1)); const int w = o.pw(), h = o.ph(); im.img.create(w, h, BL_FORMAT_PRGB32); BLImageData a, b; o.img.get_data(&a); im.img.make_mutable(&b);
    for (int y = 0; y < h; y++) { const uint32_t* p = (const uint32_t*)((const uint8_t*)a.pixel_data + (intptr_t)y * a.stride); uint32_t* q = (uint32_t*)((uint8_t*)b.pixel_data + (intptr_t)y * b.stride); for (int x = 0; x < w; x++) q[x] = p[w - 1 - x]; }
    im.w = o.w; im.h = o.h; im.halves = std::make_shared<std::vector<BLImage>>(); return im;
  }
  {
    if (loadPicture(name, im.img)) { auto m = loadBytes(dataDir + "/img/" + name + "_a.png"); BLImage mask;
      if (!m.is_empty() && mask.read_from_data(m) == BL_SUCCESS && mask.width() == im.img.width() && mask.height() == im.img.height()) {   // a grey picture beside it says what is solid
        mask.convert(BL_FORMAT_PRGB32); BLImageData a, b; mask.get_data(&a); im.img.make_mutable(&b);
        for (int y = 0; y < a.size.h; y++) { const uint32_t* p = (const uint32_t*)((const uint8_t*)a.pixel_data + (intptr_t)y * a.stride); uint32_t* q = (uint32_t*)((uint8_t*)b.pixel_data + (intptr_t)y * b.stride); for (int x = 0; x < a.size.w; x++) { uint32_t k = p[x] & 255, o = q[x]; if (k == 255) continue; q[x] = k << 24 | ((o >> 16 & 255) * k / 255) << 16 | ((o >> 8 & 255) * k / 255) << 8 | (o & 255) * k / 255; } }
      }
      const float k = m.is_empty() ? 1.f : 1.5f; im.w = im.img.width() / k; im.h = im.img.height() / k; im.halves = std::make_shared<std::vector<BLImage>>(); return im; }
  }
  std::fprintf(stderr, "missing picture %s\n", name.c_str()); im.img.create(1, 1, BL_FORMAT_PRGB32); im.w = im.h = 1; return im;
}
void picture(Canvas& c, const char* name) { c.drawImage(pic(name), 0, 0, W, H); }
void fit(Canvas& c, const char* name, float x, float y, float w, float h, const char* use, float turn, bool stand) {
  Img& im = pic(name, use); float k = std::min(w / im.w, h / im.h), a = im.w * k, b = im.h * k;
  if (turn == 0) { c.drawImage(im, x - a / 2, stand ? y - b : y - b / 2, a, b); return; }
  c.save(); c.translate(x, stand ? y - b / 2 : y); c.rotate(turn); c.drawImage(im, -a / 2, -b / 2, a, b); c.restore();
}

}  // namespace WG
