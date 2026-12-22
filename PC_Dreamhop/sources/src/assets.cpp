#include "assets.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include "gen_atlas.h"
#include "gfx.h"
#define SIMPLEWEBP_IMPLEMENTATION
#define SIMPLEWEBP_DISABLE_STDIO
#include "simplewebp.h"

namespace DH { namespace As {
const std::vector<std::vector<int>>& GROUPS = GEN_GROUPS;
Cap CAP[5];
static std::string dir;
static std::vector<Sprite> spr;
static std::unordered_map<std::string, int> byName;
static std::unordered_map<std::string, std::vector<int>> anim;

struct Entry { bool done = false; Img img; };
static std::map<std::string, std::unique_ptr<Entry>> pics;  // main thread only
struct Job { std::string name; Img img; };
static std::mutex mx;
static std::condition_variable cv;
static std::deque<std::string> todo;
static std::deque<Job> finished;
static std::thread worker;
static bool quit = false;
static int open_ = 0;

// a WebP file -> Blend2D's premultiplied pixels (without alpha channel where there is no transparency)
static bool decode(const std::string& file, Img& out) {
  size_t size = 0;
  void* data = SDL_LoadFile(file.c_str(), &size);
  if (!data) return false;
  simplewebp* wp = nullptr;
  bool ok = false;
  if (simplewebp_load_from_memory(data, size, nullptr, &wp) == SIMPLEWEBP_NO_ERROR) {
    size_t w = 0, h = 0;
    simplewebp_get_dimensions(wp, &w, &h);
    std::vector<uint8_t> px(w * h * 4);
    if (simplewebp_decode(wp, px.data(), nullptr) == SIMPLEWEBP_NO_ERROR) {
      bool opaque = true;
      for (size_t i = 3; i < px.size() && opaque; i += 4) opaque = px[i] == 255;
      BLImageData d;
      out.img.create((int)w, (int)h, opaque ? BL_FORMAT_XRGB32 : BL_FORMAT_PRGB32);
      out.img.make_mutable(&d);
      for (size_t y = 0; y < h; y++) {
        const uint8_t* s = &px[y * w * 4];
        uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
        for (size_t x = 0; x < w; x++, s += 4) {
          uint32_t a = s[3];
          auto m = [&](uint32_t v) { v = v * a + 128; return (v + (v >> 8)) >> 8; };
          o[x] = a == 255 ? 0xFF000000u | (uint32_t)s[0] << 16 | (uint32_t)s[1] << 8 | s[2] : a << 24 | m(s[0]) << 16 | m(s[1]) << 8 | m(s[2]);
        }
      }
      out.w = (float)w; out.h = (float)h; out.id = Back::newId();
      ok = true;
    }
    simplewebp_unload(wp);
  }
  SDL_free(data);
  return ok;
}
static void work() {
  for (;;) {
    std::string n;
    {
      std::unique_lock<std::mutex> l(mx);
      cv.wait(l, [] { return quit || !todo.empty(); });
      if (quit) return;
      n = todo.front(); todo.pop_front();
    }
    Job j;
    j.name = n;
    if (!decode(dir + "/img/" + n + ".webp", j.img)) std::fprintf(stderr, "picture missing: %s\n", n.c_str());
    { std::lock_guard<std::mutex> l(mx); finished.push_back(std::move(j)); }
    cv.notify_all();
  }
}

void init(const std::string& d) {
  dir = d;
  for (auto& f : GEN_FR) { byName[f.n] = (int)spr.size(); spr.push_back({f.n, f.page, f.x, f.y, f.w, f.h, f.ax, f.ay}); }
  for (auto& a : GEN_AN) { auto& v = anim[a.n]; for (int i = 0; i < a.count; i++) v.push_back(find(a.n + std::to_string(i))); }
  for (int i = 0; i < 5; i++) CAP[i] = {GEN_CAP[i][0], GEN_CAP[i][1], GEN_CAP[i][2]};
  worker = std::thread(work);
}
void shutdown() {
  { std::lock_guard<std::mutex> l(mx); quit = true; }
  cv.notify_all();
  if (worker.joinable()) worker.join();
  pics.clear();
}
int find(const std::string& name) { auto it = byName.find(name); return it == byName.end() ? -1 : it->second; }
const Sprite& sprite(int id) { return spr[id]; }
int count() { return (int)spr.size(); }
int frames(const std::string& name) { auto it = anim.find(name); return it == anim.end() ? 0 : (int)it->second.size(); }
int frame(const std::string& name, double t, double fps) {
  auto it = anim.find(name);
  if (it == anim.end() || it->second.empty()) return find(name + "0");
  int n = (int)it->second.size(), i = (int)std::fmod(std::floor(t * fps), n);
  return it->second[(i + n) % n];
}

void load(const std::string& name) {
  auto& e = pics[name];
  if (e) return;
  e = std::make_unique<Entry>();
  open_++;
  { std::lock_guard<std::mutex> l(mx); todo.push_back(name); }
  cv.notify_all();
}
void group(int g) { for (int i : GROUPS[g]) load("atlas" + std::to_string(i)); }
bool has(const std::string& name) { auto it = pics.find(name); return it != pics.end() && it->second->done; }
const Img* img(const std::string& name) { auto it = pics.find(name); return it != pics.end() && it->second->done && it->second->img.ok() ? &it->second->img : nullptr; }
const Img* page(int i) {
  static std::vector<std::string> names;
  while ((int)names.size() <= i) names.push_back("atlas" + std::to_string(names.size()));
  return img(names[i]);
}
void keep(const std::set<std::string>& names) {
  for (auto it = pics.begin(); it != pics.end();) {
    const std::string& n = it->first;
    bool atlas = n.rfind("atlas", 0) == 0, sky = n.rfind("sky", 0) == 0;
    int i = atlas ? std::atoi(n.c_str() + 5) : -1;
    bool common = atlas && (i == 0 || i == 1);
    if ((atlas || sky) && !common && it->second->done && !names.count(n)) it = pics.erase(it); else ++it;
  }
}
void pump() {
  for (;;) {
    Job j;
    { std::lock_guard<std::mutex> l(mx); if (finished.empty()) return; j = std::move(finished.front()); finished.pop_front(); }
    open_--;
    auto it = pics.find(j.name);
    if (it != pics.end()) { it->second->img = std::move(j.img); it->second->done = true; }
  }
}
int pending() { return open_; }
void waitAll() {
  while (open_ > 0) {
    { std::unique_lock<std::mutex> l(mx); cv.wait(l, [] { return !finished.empty(); }); }
    pump();
  }
}
} }  // namespace DH::As
