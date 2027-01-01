// NOTHING ON TONIGHT: the same picture by other painters. Works on the finished scene, row by row, in place
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
#include "game.h"

namespace NT {
static inline int lum(uint32_t q) { return (int)(((q >> 16 & 255) * 77 + (q >> 8 & 255) * 150 + (q & 255) * 29) >> 8); }
static inline uint32_t rgb(int r, int g, int b) { auto k = [](int v) { return (uint32_t)(v < 0 ? 0 : v > 255 ? 255 : v); }; return 0xFF000000u | k(r) << 16 | k(g) << 8 | k(b); }
static inline uint32_t mul(uint32_t q, int k) { return 0xFF000000u | ((q >> 16 & 255) * k >> 8) << 16 | ((q >> 8 & 255) * k >> 8) << 8 | ((q & 255) * k >> 8); }
static void brush(uint32_t* p, intptr_t row, int w, int h, double q, int style);
void paint(Canvas& c, int style, float t) {
  if (style <= OIL || style >= STYLES) return;
  c.pixels([&](uint32_t* full, intptr_t fullRow, int fw, int fh) {
    if (style == FLIP) { for (int y = 0; y < fh / 2; y++) std::swap_ranges(full + y * fullRow, full + y * fullRow + fw, full + (fh - 1 - y) * fullRow); return; }
    /* on large screens every second (or third) pixel is enough for a brush this coarse, and it takes a quarter of the time */
    const int step = c.scale() >= 2.6 ? 3 : c.scale() >= 1.4 ? 2 : 1, w = (fw + step - 1) / step, h = (fh + step - 1) / step; const double q = c.scale() / step; static std::vector<uint32_t> small; uint32_t* p = full; intptr_t row = fullRow;
    if (step > 1) { small.resize((size_t)w * h); p = small.data(); row = w; for (int y = 0; y < h; y++) { const uint32_t* a = full + (intptr_t)y * step * fullRow; uint32_t* b = p + (intptr_t)y * w; for (int x = 0; x < w; x++) b[x] = a[x * step]; } }
    brush(p, row, w, h, q, style);
    if (step > 1) for (int y = 0; y < h; y++) { uint32_t* a = full + (intptr_t)y * step * fullRow; const uint32_t* b = p + (intptr_t)y * w; if (step == 2) { const int n = fw / 2; for (int x = 0; x < n; x++) a[2 * x] = a[2 * x + 1] = b[x]; if (fw & 1) a[fw - 1] = b[n]; } else for (int x = 0; x < fw; x++) a[x] = b[x / step]; for (int k = 1; k < step && y * step + k < fh; k++) std::memcpy(a + k * fullRow, a, (size_t)fw * 4); }
  });
}
static void brush(uint32_t* p, intptr_t row, int w, int h, double q, int style) {
    if (style == SKETCH || style == NEON) {                   // the lines are where neighbours differ; the row below is still untouched
      const int d = std::max(1, (int)std::lround(q * 1.3)), hatch = std::max(5, (int)std::lround(q * 7)); std::vector<int16_t> L(w), N(w);
      for (int y = 0; y < h; y++) {
        uint32_t* a = p + y * row; const uint32_t* b = p + std::min(h - 1, y + d) * row; for (int x = 0; x < w; x++) { L[x] = (int16_t)lum(a[x]); N[x] = (int16_t)lum(b[x]); }
        if (style == SKETCH) for (int x = 0; x < w; x++) { int e = std::abs(L[x] - L[std::min(w - 1, x + d)]) + std::abs(L[x] - N[x]), v = 250 - std::min(215, e * 4); if (L[x] < 105 && (x + y) % hatch < hatch / 4 + 1) v -= 62; if (L[x] < 52 && (x - y + 99999) % hatch < hatch / 4 + 1) v -= 62; a[x] = rgb(v, v - 2, v - 10); }
        else for (int x = 0; x < w; x++) { uint32_t o = a[x]; int e = std::min(255, (std::abs(L[x] - L[std::min(w - 1, x + d)]) + std::abs(L[x] - N[x])) * 5), r = o >> 16 & 255, g = o >> 8 & 255, u = o & 255, top = std::max({r, g, u, 1}), low = std::min({r, g, u}), s = std::max(24, top - low); a[x] = rgb(e * (r - low) / s * 5 / 4 + e / 6 + r / 14, e * (g - low) / s * 5 / 4 + e / 9 + g / 16, e * (u - low) / s * 5 / 4 + e / 3 + u / 9 + 10); }
      }
      return;
    }
    const int z = std::max(4, (int)std::lround(q * (style == TILES ? 15 : style == DOTS ? 10 : 7))); std::vector<uint32_t> col(w / z + 3);
    if (style == POP) {                                       // few colours, and dots for the shades
      std::vector<uint8_t> T(z * z); for (int y = 0; y < z; y++) for (int x = 0; x < z; x++) { double u = (x + 0.5) / z - 0.5, v = (y + 0.5) / z - 0.5; T[y * z + x] = (uint8_t)std::min(255.0, std::sqrt(u * u + v * v) * 255 * 1.38); }
      uint8_t lev[256]; for (int i = 0; i < 256; i++) lev[i] = (uint8_t)(i < 50 ? 16 : i < 110 ? 92 : i < 178 ? 178 : 255);
      for (int y = 0; y < h; y++) { uint32_t* a = p + y * row; const uint32_t* b = p + std::min(h - 1, y + 2) * row; const int sh = (y / z) & 1 ? z / 2 : 0; for (int x = 0; x < w; x++) { uint32_t o = a[x]; int l = lum(o), e = std::abs(l - lum(b[x])) + std::abs(l - lum(a[std::min(w - 1, x + 2)])); if (e > 74) { a[x] = 0xFF17131Cu; continue; } int r = o >> 16 & 255, g = o >> 8 & 255, u = o & 255; r = l + (r - l) * 2; g = l + (g - l) * 2; u = l + (u - l) * 2; auto k = [&](int v) { return (uint32_t)lev[v < 0 ? 0 : v > 255 ? 255 : v]; }; uint32_t n = 0xFF000000u | k(r) << 16 | k(g) << 8 | k(u); if (T[(y % z) * z + (x + sh) % z] < 190 - l) n = mul(n, 150); a[x] = n; } }
      return;
    }
    for (int cy = 0; cy * z < h; cy++) {                      // pointillism and mosaic: one colour for every cell, taken from its middle
      const int y0 = cy * z, mid = std::min(h - 1, y0 + z / 2), sh = style == DOTS && (cy & 1) ? z / 2 : 0;
      for (size_t i = 0; i < col.size(); i++) { uint32_t o = p[mid * row + std::min<int>(w - 1, std::max<int>(0, (int)i * z - sh + z / 2))]; int j = (int)(U::hash((int)i + cy * 977, 5) * 46) - 23, r = (int)(o >> 16 & 255) + j, g = (int)(o >> 8 & 255) + j / 2, b = (int)(o & 255) - j; if (style == DOTS) { int l = lum(o); r = l + (r - l) * 3 / 2 + 12; g = l + (g - l) * 3 / 2 + 12; b = l + (b - l) * 3 / 2 + 12; } col[i] = rgb(r, g, b); }
      for (int y = y0; y < std::min(h, y0 + z); y++) { uint32_t* a = p + y * row; const int v = y - y0;
        if (style == TILES) for (int x = 0; x < w; x++) { int u = x % z; uint32_t o = col[x / z]; const int rim = std::max(1, z / 12); a[x] = u < rim || v < rim ? 0xFFB9AE98u : u < rim * 2 || v < rim * 2 ? rgb((int)(o >> 16 & 255) + 34, (int)(o >> 8 & 255) + 34, (int)(o & 255) + 34) : u > z - rim * 2 || v > z - rim * 2 ? mul(o, 196) : o; }
        else for (int x = 0; x < w; x++) { int i = (x + sh) / z, u = (x + sh) % z, dx = 2 * u - z + 1, dy = 2 * v - z + 1; a[x] = dx * dx + dy * dy < z * z * 93 / 100 ? col[i] : mul(col[i], 176); } }
    }
}
}  // namespace NT
