#include "planet.h"
#include <SDL3/SDL.h>
#include <array>
#include <future>
#include <map>
#include <memory>
#include "math3.h"
#define SIMPLEWEBP_IMPLEMENTATION
#include "simplewebp.h"

namespace SH {
Pic loadWebp(const std::string& file) {
  Pic p;
  size_t size = 0;
  void* data = SDL_LoadFile(file.c_str(), &size);
  if (!data) return p;
  simplewebp* wp = nullptr;
  if (simplewebp_load_from_memory(data, size, nullptr, &wp) == SIMPLEWEBP_NO_ERROR) {
    size_t w = 0, h = 0;
    simplewebp_get_dimensions(wp, &w, &h);
    p.px.resize(w * h * 4);
    if (simplewebp_decode(wp, p.px.data(), nullptr) == SIMPLEWEBP_NO_ERROR) { p.w = (int)w; p.h = (int)h; }
    else p.px.clear();
    simplewebp_unload(wp);
  }
  SDL_free(data);
  return p;
}
Img toImg(const Pic& p) {
  Img out;
  if (!p.ok()) return out;
  bool opaque = true;
  for (size_t i = 3; i < p.px.size() && opaque; i += 4) opaque = p.px[i] == 255;
  BLImageData d;
  out.img.create(p.w, p.h, opaque ? BL_FORMAT_XRGB32 : BL_FORMAT_PRGB32);
  out.img.make_mutable(&d);
  for (int y = 0; y < p.h; y++) {
    const uint8_t* s = &p.px[(size_t)y * p.w * 4];
    uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
    for (int x = 0; x < p.w; x++, s += 4) {
      uint32_t a = s[3];
      auto m = [&](uint32_t v) { v = v * a + 128; return (v + (v >> 8)) >> 8; };
      o[x] = a << 24 | m(s[0]) << 16 | m(s[1]) << 8 | m(s[2]);
    }
  }
  out.w = (float)p.w; out.h = (float)p.h;
  return out;
}

/* ---------- clouds and city lights (seamless 3D noise) ---------- */
struct Noise {
  uint8_t perm[512]; float vals[256];
  explicit Noise(uint32_t seed) {
    U::Rng r(seed);
    for (int i = 0; i < 256; i++) { perm[i] = (uint8_t)i; vals[i] = (float)r(); }
    for (int i = 255; i > 0; i--) { int j = (int)(r() * (i + 1)); std::swap(perm[i], perm[j]); }
    for (int i = 0; i < 256; i++) perm[i + 256] = perm[i];
  }
  float h(int x, int y, int z) const { return vals[perm[perm[perm[x & 255] + (y & 255)] + (z & 255)]]; }
  double operator()(double x, double y, double z) const {
    int xi = (int)std::floor(x), yi = (int)std::floor(y), zi = (int)std::floor(z);
    auto sm = [](double t) { return t * t * (3 - 2 * t); };
    double xf = sm(x - xi), yf = sm(y - yi), zf = sm(z - zi);
    double a = h(xi, yi, zi), b = h(xi + 1, yi, zi), c = h(xi, yi + 1, zi), d = h(xi + 1, yi + 1, zi);
    double e = h(xi, yi, zi + 1), f = h(xi + 1, yi, zi + 1), g = h(xi, yi + 1, zi + 1), k = h(xi + 1, yi + 1, zi + 1);
    double x1 = a + (b - a) * xf, x2 = c + (d - c) * xf, x3 = e + (f - e) * xf, x4 = g + (k - g) * xf;
    double y1 = x1 + (x2 - x1) * yf, y2 = x3 + (x4 - x3) * yf;
    return y1 + (y2 - y1) * zf;
  }
  double fbm(double x, double y, double z, int oct) const {
    double s = 0, a = 0.5, f = 1, norm = 0;
    for (int i = 0; i < oct; i++) { s += a * (*this)(x * f + i * 17.3, y * f + i * 5.1, z * f + i * 11.7); norm += a; a *= 0.5; f *= 2.03; }
    return s / norm;
  }
};
static uint8_t clamped(double v) { return v <= 0 ? 0 : v >= 255 ? 255 : (uint8_t)std::nearbyint(v); }
Pic paintAir(uint32_t seed, int W, int H, double clouds, double lights) {
  Pic out;
  out.w = W; out.h = H; out.px.assign((size_t)W * H * 4, 0);
  Noise n2(seed + 7), n3(seed + 99);
  auto rows = [&](int y0, int y1) {
    for (int y = y0; y < y1; y++) {
      double lat = ((double)y / (H - 1) - 0.5) * U::PI, cl = std::cos(lat), sl = std::sin(lat);
      for (int x = 0; x < W; x++) {
        double lon = ((double)x / W) * U::PI * 2, px = cl * std::cos(lon), pz = cl * std::sin(lon);
        uint8_t* o = &out.px[((size_t)y * W + x) * 4];
        if (clouds > 0) {
          double py = sl * 2.2, w = n2.fbm(px * 2, py * 2, pz * 2, 3) * 1.5, c = n3.fbm(px * 3 + w, py * 3 + w, pz * 3 + w, 6);
          o[0] = clamped(U::clamp((c - (1 - clouds * 0.62)) * 3, 0, 1) * 255);
        }
        if (lights != 0) {
          double land = n2.fbm(px * 5, sl * 5, pz * 5, 2);
          if (land > 0.5 && std::fabs(sl) < 0.85) { double c = n2.fbm(px * 85, sl * 85, pz * 85, 2); if (c > 0.63) o[1] = clamped((c - 0.63) * 1100 * lights * std::min(1.0, (land - 0.5) * 8)); }
        }
        o[3] = 255;
      }
    }
  };
  int n = std::clamp(SDL_GetNumLogicalCPUCores(), 1, 4);
  std::vector<std::future<void>> part;
  for (int i = 1; i < n; i++) part.push_back(std::async(std::launch::async, rows, H * i / n, H * (i + 1) / n));
  rows(0, H / n);
  for (auto& f : part) f.get();
  return out;
}

/* ---------- the same planet as a small turning picture in the menus ---------- */
// The ball is painted pixel by pixel into a small picture, blending between the points of the map so that it turns
// smoothly. All reduced maps are read at the start, so the picture is there as soon as a system is chosen.
static const int MW = 512, MH = 256;
static const double RING_IN = 1.45, RING_OUT = 2.4;
static std::map<std::string, Pic> small;
static std::future<std::map<std::string, Pic>> smallJob;
void loadPlanetIcons(const std::string& dir) {
  smallJob = std::async(std::launch::async, [dir] {
    std::map<std::string, Pic> m;
    for (const char* n : {"terran0", "terran1", "ocean0", "desert0", "desert1", "ice0", "jungle0", "jungle1", "volcanic0", "volcanic1", "toxic0", "toxic1", "barren0", "barren1", "ring0", "ring1", "ring2"}) {
      Pic p = loadWebp(dir + "/small_" + n + ".webp");
      if (p.ok()) m[n] = std::move(p);
    }
    return m;
  });
}
void dropPlanetIcons() { if (smallJob.valid()) smallJob.wait(); small.clear(); }
static const Pic* smallMap(const std::string& n) {
  if (smallJob.valid()) { if (smallJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return nullptr; small = smallJob.get(); }
  auto it = small.find(n);
  return it == small.end() ? nullptr : &it->second;
}
static Vec3 sunV() { return Vec3(-0.55, 0.45, 0.7).normalized(); }
// longitude, latitude, light and haze for every pixel of a ball of this size: the same for all planets
struct Ball { int S = 0; struct Dot { int o, v; float u, l, r, h; uint8_t a; }; std::vector<Dot> dot; std::vector<float> glow; };
static const Ball& ball(int px) {
  static std::map<int, Ball> balls;
  auto it = balls.find(px);
  if (it != balls.end()) return it->second;
  if (balls.size() >= 3) balls.clear();
  Ball& B = balls[px];
  const int S = B.S = 2 * px + 8; const double half = S / 2.0; const Vec3 sv = sunV();
  B.glow.assign((size_t)S * S, 0);
  const double cz = std::cos(0.3), sz = std::sin(0.3), cx = std::cos(0.28), sx = std::sin(0.28);
  for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) {
    double X = (x + 0.5 - half) / px, Y = (half - y - 0.5) / px, d = std::hypot(X, Y);
    int at = y * S + x;
    if (d > 1 + 1.5 / px) { B.glow[at] = (float)(std::max(0.0, 1 - (d - 1) * px / 4) * 0.5 * std::max(0.1, (X * sv.x + Y * sv.y) * 0.6 + 0.4)); continue; }
    double k = d > 1 ? 1 / d : 1, q = std::min(1.0, d), Z = std::sqrt(std::max(0.0, 1 - q * q)), a = X * k, b = Y * k, sun = a * sv.x + b * sv.y + Z * sv.z;
    // tilt of the axis, then longitude and latitude
    double y1 = b * cx - Z * sx, z1 = b * sx + Z * cx, x2 = a * cz + y1 * sz, y2 = -a * sz + y1 * cz;
    Ball::Dot D;
    D.o = at; D.u = (float)((std::atan2(x2, z1) / (U::PI * 2) + 1) * MW); D.v = std::min(MH - 1, (int)std::floor(std::acos(U::clamp(y2, -1, 1)) / U::PI * MH));
    D.l = (float)U::clamp(sun * 1.35, 0.03, 1.25); D.r = (float)(std::pow(1 - Z, 3) * 0.75); D.h = (float)(U::clamp(sun + 0.35, 0.05, 1) * 255);
    D.a = (uint8_t)(U::clamp((1 - d) * px + 0.5, 0, 1) * 255);
    B.dot.push_back(D);
  }
  return B;
}
static BLRgba32 prem(double r, double g, double b, double a) {  // 0..255 each
  auto c = [&](double v) { return (uint32_t)std::lround(U::clamp(v, 0, 255) * a / 255); };
  return BLRgba32(c(r), c(g), c(b), (uint32_t)std::lround(a));
}
struct Icon { std::string key; Img c, ring[2]; bool rings = false; };
static Icon icon;
static void paintIcon(Icon& I, const Ball& B, const System& s, const Pic& map, double t) {
  const Looks& L = s.looks;
  const PlanetType& T = PLANET_TYPES.at(s.ptype);
  const double hr = (T.atmo >> 16 & 255) / 255.0, hg = (T.atmo >> 8 & 255) / 255.0, hb = (T.atmo & 255) / 255.0;
  const float airy = s.ptype == "barren" ? 0.1f : 1.f;
  if (!I.c.ok()) { I.c.img.create(B.S, B.S, BL_FORMAT_PRGB32); I.c.w = I.c.h = (float)B.S; }
  BLImageData id;
  I.c.img.make_mutable(&id);
  auto at = [&](int o) { return (uint32_t*)((uint8_t*)id.pixel_data + (intptr_t)(o / B.S) * id.stride) + o % B.S; };
  for (int o = 0; o < B.S * B.S; o++) *at(o) = B.glow[o] > 0 ? prem(hr * 255, hg * 255, hb * 255, B.glow[o] * airy * 255).value : 0;
  const double m1 = L.mirror ? -1 : 1, sh = (std::fmod(L.turn - t * 0.02 * m1, 1) + 4) * MW;
  for (const Ball::Dot& D : B.dot) {
    double x = D.u * m1 + sh; int x0 = (int)x; double f = x - x0, e = 1 - f;
    const uint8_t* row = &map.px[(size_t)(L.flip ? MH - 1 - D.v : D.v) * MW * 4];
    const uint8_t *m = row + (x0 & (MW - 1)) * 4, *n = row + ((x0 + 1) & (MW - 1)) * 4;
    double rim = D.r * airy, h = rim * D.h, l = (T.glow ? std::max((double)D.l, 1.3 - m[3] / 196.0) : D.l) * (1 - rim), le = l * e, lf = l * f;
    *at(D.o) = prem(L.tint[0] * (m[0] * le + n[0] * lf) + hr * h, L.tint[1] * (m[1] * le + n[1] * lf) + hg * h, L.tint[2] * (m[2] * le + n[2] * lf) + hb * h, D.a).value;
  }
}
// the rings seen from above at an angle: far half, near half
static void paintRings(Icon& I, int px, const Pic& src) {
  const double flat = 0.26; const Vec3 sv = sunV();
  const int W = (int)std::ceil(px * RING_OUT * 2) + 4, H = (int)std::ceil(W * flat) + 4;
  // the strip reduced to 256 points
  std::vector<std::array<double, 4>> row(256);
  for (int i = 0; i < 256; i++) {
    double a = (double)i * src.w / 256, b = (double)(i + 1) * src.w / 256;
    int x0 = (int)a, x1 = std::max(x0 + 1, (int)b), n = 0;
    for (int y = 0; y < src.h; y++) for (int x = x0; x < x1 && x < src.w; x++, n++) for (int k = 0; k < 4; k++) row[i][k] += src.px[((size_t)y * src.w + x) * 4 + k];
    for (double& v : row[i]) v /= std::max(1, n);
  }
  BLImageData id[2];
  for (int i = 0; i < 2; i++) { I.ring[i].img.create(W, H, BL_FORMAT_PRGB32); I.ring[i].w = (float)W; I.ring[i].h = (float)H; I.ring[i].img.make_mutable(&id[i]); }
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    for (auto& d : id) ((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride))[x] = 0;
    double X = (x + 0.5 - W / 2.0) / px, Y = (y + 0.5 - H / 2.0) / px, Zr = Y / flat, r = (std::hypot(X, Zr) - RING_IN) / (RING_OUT - RING_IN);
    if (r < 0 || r >= 1) continue;
    const auto& m = row[(size_t)(r * 256)];
    Vec3 p(X, -Y, Zr);
    double t = p.dot(sv), s = t < 0 && (p - sv * t).length() < 1 ? 0.12 : 1;
    BLImageData& d = id[Y > 0 ? 1 : 0];
    ((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride))[x] = prem(m[0] * s, m[1] * s, m[2] * s, m[3]).value;
  }
  I.rings = true;
}
bool drawPlanet(Canvas& g, double x, double y, double r, const System& s, double t, double scale) {
  const Looks& L = s.looks;
  const Pic *map = smallMap(L.map), *row = L.ring.empty() ? nullptr : smallMap(L.ring);
  if (!map || map->w != MW || map->h != MH || (!L.ring.empty() && !row)) return false;
  double R = row ? r * 0.62 : r;
  int px = (int)std::lround(std::min(160.0, R * scale));
  std::string key = std::to_string(s.gi) + ":" + std::to_string(s.i) + ":" + std::to_string(px);
  if (icon.key != key) { icon = Icon(); icon.key = key; }
  const Ball& B = ball(px);
  paintIcon(icon, B, s, *map, t);
  if (row && !icon.rings) paintRings(icon, px, *row);
  icon.c.dropScaled();
  double k = R / px;
  g.save(); g.translate(x, y); if (row) g.rotate(-0.3); g.scale(k, k);
  auto half = [&](int i) { g.drawImage(icon.ring[i], -icon.ring[i].w / 2, -icon.ring[i].h / 2); };
  if (row) half(0);
  g.drawImage(icon.c, -B.S / 2.0, -B.S / 2.0);
  if (row) half(1);
  g.restore();
  return true;
}
}  // namespace SH
