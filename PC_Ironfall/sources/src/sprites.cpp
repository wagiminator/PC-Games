// IRONFALL (native): the suit, items and projectiles (sprites.js)
#include "game.h"

namespace IR { namespace Spr {
using Gfx::glowAt;
using Gfx::Op;
using U::clamp;
static constexpr double PX = As::PX;
static constexpr int FALL = 4;  // running frame with the legs apart, used while falling
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }

/* ---------- player: legs and upper body are two bitmaps that meet at the belt ---------- */
static const char* torso(double la) { const double d = la * 180 / U::PI; return d < -68 ? "u" : d < -20 ? "uf" : d <= 20 ? "f" : d <= 62 ? "df" : "d"; }
void player(Canvas& g, double x, double y, const PlayerOpt& o) {
  const double face = o.face;
  const bool flip = face < 0;
  if (o.state == "gyro") {
    glowAt(g, 0x78dcff, x, y - 18, 44, 0.5 + 0.2 * std::sin(o.t * 20));
    Gfx::spr(g, "gyroball", x, y - 18, Op().R(o.roll));
    return;
  }
  std::string leg = "leg_i";
  double waist = 24.75;
  if (o.state == "run") { const int n = (int)As::WAIST.size(); int k = (int)std::floor(o.run * n) % n; if (o.back) k = n - 1 - k; leg = "leg_r" + std::to_string(k); waist = As::WAIST[k]; }
  else if (o.state == "swim") { const int k = (int)std::floor(o.run * 14) % 14; leg = "leg_s" + std::to_string(k < 8 ? k : 14 - k); waist = 21; }
  else if (o.state == "jump") { leg = o.vy > 120 ? "leg_r" + std::to_string(FALL) : "leg_j"; waist = 24; }
  else if (o.state == "crouch") { leg = "leg_k"; waist = 13.5; }
  else waist += std::sin(o.t * 2.4) > 0.3 ? 0 : -0.62;
  double la = face > 0 ? o.aim : U::PI - o.aim;
  la = std::atan2(std::sin(la), std::cos(la));
  const double wy = y - waist * PX;
  const Op w = Op().F(flip).Wh(o.flash ? 1 : 0);
  if (o.jet || (o.state == "jump" && o.vy < -200)) {
    // the backpack burns: a flame in pixel rows straight below its nozzle
    const double bx = x - face * 17.6, by = wy - 7;
    const int n = (o.jet ? 11 : 6) + (int)std::floor(U::wild() * (o.jet ? 6 : 4));
    for (int q = 0; q < n; q++) {
      const double f = 1 - (double)q / n, h = std::max(1.0, U::round(2.6 * std::sqrt(f)));
      struct { uint32_t c; double k; } L[] = {{0xff6a20, h}, {0xffd060, h - 1}, {0xffffff, h - 2}};
      for (auto& l : L) if (l.k > 0 && (l.k == h || f > (l.k == h - 1 ? 0.3 : 0.55))) { g.fillStyle(col(l.c)); g.fillRect(bx - l.k * PX, by + q * PX, l.k * 2 * PX, PX + 0.1); }
    }
    glowAt(g, 0xff963c, bx, by + 7, o.jet ? 30 : 17, 0.7, true);
  }
  Gfx::spr(g, leg, x, wy, w);
  Gfx::spr(g, std::string("tor_") + torso(la), x, wy, w);
  if (o.muzzle > 0) {
    const double sy = y - (o.state == "crouch" ? 33.5 : o.state == "swim" ? 45 : 51), mx = x + std::cos(o.aim) * 42, my = sy + std::sin(o.aim) * 42;
    glowAt(g, o.muzzleRGB ? o.muzzleRGB : 0xffdc8c, mx, my, 26 * o.muzzle, 1, true);
    g.fillStyle(col(0xffffff));
    const double q = U::round(4 * o.muzzle) * 1.6;
    g.fillRect(mx - q, my - 1.6, q * 2, 3.2); g.fillRect(mx - 1.6, my - q, 3.2, q * 2);
  }
}

/* ---------- items ---------- */
static uint32_t itemRGB(const std::string& t) {
  static const std::map<std::string, uint32_t> M = {{"w_spread", 0xff5a46}, {"w_laser", 0x5096ff}, {"w_bounce", 0x5aff6e}, {"w_flame", 0xffaa3c}, {"w_homing", 0xd278ff}, {"power", 0xffdc5a}, {"line", 0x78ffff}, {"gyro", 0xc8e6ff},
    {"shield", 0x78aaff}, {"bigdiamond", 0xff6ef0}, {"health", 0x6eff82}, {"life", 0x78e6ff}, {"time", 0xffe682}};
  auto it = M.find(t);
  return it == M.end() ? 0 : it->second;
}
void item(Canvas& g, const Item& it, double t) {
  const double bob = std::sin(t * 4 + it.p) * 3;
  if (it.life < 3 && (int)std::floor(t * 10) % 2) return;
  if (uint32_t c = itemRGB(it.type)) glowAt(g, c, it.x, it.y + bob, 34 + 4 * std::sin(t * 6), 0.5);
  Gfx::spr(g, "it_" + it.type, it.x, it.y + bob);
  if (it.type == "diamond" || it.type == "bigdiamond") {
    const double s = std::fmod(t * 1.3 + it.p, 2);
    if (s < 0.3) { const double q = (1 - std::fabs(s - 0.15) / 0.15) * 8; g.fillStyle(col(0xffffff)); g.fillRect(it.x + 3 - q, it.y - 5 + bob, q * 2, 1.6); g.fillRect(it.x + 2.2, it.y - 4.2 + bob - q, 1.6, q * 2); }
  }
}

/* ---------- projectiles ---------- */
// a round shot in three colours, built from pixel rows
static void ball(Canvas& g, double x, double y, double r, uint32_t c1, uint32_t c2, uint32_t c3) {
  struct { double q; uint32_t c; } L[] = {{r, c1}, {r * 0.68, c2}, {r * 0.36, c3}};
  for (auto& l : L) {
    g.fillStyle(col(l.c));
    for (int j = -(int)std::ceil(l.q / 1.6); j <= l.q / 1.6; j++) { const double yy = j * 1.6, w = std::sqrt(std::max(0.0, l.q * l.q - yy * yy)); if (w > 0.6) { const double ww = std::max(1.6, U::round(w / 1.6) * 1.6); g.fillRect(x - ww, y + yy, ww * 2, 1.7); } }
  }
}
void pbullet(Canvas& g, const PBullet& b) {
  switch (b.kind) {
    case PK::spread: glowAt(g, 0xff6e3c, b.x, b.y, 15, 0.8); ball(g, b.x, b.y, 4.8 + b.lvl * 0.5, 0xe03010, 0xffa030, 0xffffff); break;
    case PK::laser: {
      const double a = std::atan2(b.vy, b.vx), len = 40 + b.lvl * 8, w = 3.2 + b.lvl * 1.6;
      g.save(); g.translate(b.x, b.y); g.rotate(a);
      g.fillStyle(rgba(40, 110, 255, 0.55f)); g.fillRect(-len, -w * 1.5, len + 8, w * 3);
      g.fillStyle(col(0x58c8ff)); g.fillRect(-len + 5, -w * 0.8, len + 5, w * 1.6);
      g.fillStyle(col(0xffffff)); g.fillRect(-len + 12, -w * 0.35, len + 2, w * 0.7);
      g.restore(); glowAt(g, 0x50aaff, b.x, b.y, 24, 0.6);
      break;
    }
    case PK::bounce: glowAt(g, 0x5aff78, b.x, b.y, 17, 0.8); ball(g, b.x, b.y, 6 + b.lvl * 0.5, 0x0a7020, 0x40e060, 0xe8ffe8); break;
    case PK::flame: {
      const double f = clamp(1 - b.life / (b.max ? b.max : 1), 0, 1);
      const int k = std::min(12, 2 + (int)std::floor(f * 10));
      Gfx::spr(g, "boom" + std::to_string(k), b.x, b.y, Op().S(0.62 + f * 0.75 + b.lvl * 0.06).R(std::floor(std::fmod(b.x + b.y, 4)) * U::PI / 2).A(0.95));
      glowAt(g, 0xff781e, b.x, b.y, 26 + f * 30, 0.45 * (1 - f));
      break;
    }
    case PK::homing: {
      const double a = std::atan2(b.vy, b.vx);
      Gfx::spr(g, "it_rocket", b.x, b.y, Op().R(a));
      glowAt(g, 0xffb4ff, b.x - std::cos(a) * 16, b.y - std::sin(a) * 16, 13, 0.9, true);
      break;
    }
    default: break;
  }
}
void mine(Canvas& g, const Mine& b) { Gfx::spr(g, "it_mine", b.x, b.y - 2); if ((int)std::floor(b.t * (b.t > 0.8 ? 16 : 6)) % 2) glowAt(g, 0xff3c28, b.x, b.y - 5, 16, 1, true); }
static uint32_t dark(uint32_t c, double k) { auto f = [&](int s) { return (uint32_t)std::min(255.0, U::round(((c >> s) & 255) * k)) << s; }; return f(16) | f(8) | f(0); }
void ebullet(Canvas& g, const EBullet& b) {
  switch (b.kind) {
    case EK::bolt: {
      const double a = std::atan2(b.vy, b.vx);
      const uint32_t rgb = b.rgb >= 0 ? (uint32_t)b.rgb : 0xff503c;
      g.save(); g.translate(b.x, b.y); g.rotate(a);
      g.fillStyle(col(dark(rgb, 0.6))); g.fillRect(-14, -4.8, 24, 9.6); g.fillStyle(col(rgb)); g.fillRect(-12, -3.2, 24, 6.4); g.fillStyle(col(0xffffff)); g.fillRect(-6, -1.6, 16, 3.2);
      g.restore(); glowAt(g, rgb, b.x, b.y, 20, 0.6);
      break;
    }
    case EK::missile: {
      static const Tint red{0xff3a10, 1, "red", false};
      const double a = std::atan2(b.vy, b.vx);
      Gfx::spr(g, "it_rocket", b.x, b.y, Op().R(a).Ti(&red));
      glowAt(g, 0xffaa3c, b.x - std::cos(a) * 16, b.y - std::sin(a) * 16, 14, 0.9, true);
      break;
    }
    case EK::bomb: ball(g, b.x, b.y, 8, 0x0c0c12, 0x3a3e4a, 0x9aa2b0); glowAt(g, 0xff7828, b.x, b.y - 9, 9, 0.9, true); break;
    case EK::shard: {
      const double a = std::atan2(b.vy, b.vx);
      auto poly = [&](double x, double y) { g.beginPath(); g.moveTo(x, 0); g.lineTo(0, -y); g.lineTo(-x + (x > 14 ? 1 : 2), 0); g.lineTo(0, y); g.closePath(); g.fill(); };
      g.save(); g.translate(b.x, b.y); g.rotate(a);
      g.fillStyle(col(0x2a1050)); poly(15, 6.5); g.fillStyle(col(0xc070ff)); poly(13, 4.5); g.fillStyle(col(0xffffff)); g.fillRect(-4, -2.4, 9, 1.6);
      g.restore(); glowAt(g, 0xdc8cff, b.x, b.y, 15, 0.6);
      break;
    }
    case EK::spore: glowAt(g, 0xa0ff50, b.x, b.y, 18, 0.6); ball(g, b.x, b.y, 7, 0x285a08, 0x8ae030, 0xf0ffc0); break;
    case EK::fire: Gfx::spr(g, "boom" + std::to_string(2 + (int)std::floor(b.t * 16) % 4), b.x, b.y, Op().S(0.55)); glowAt(g, 0xff6e1e, b.x, b.y, 24, 0.6); break;
    default: { const uint32_t rgb = b.rgb >= 0 ? (uint32_t)b.rgb : 0xff5ac8; glowAt(g, rgb, b.x, b.y, b.r * 3, 0.8); ball(g, b.x, b.y, b.r + 1.2, dark(rgb, 0.45), rgb, 0xffffff); }
  }
}
} }  // namespace IR::Spr
