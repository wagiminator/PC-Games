// ALL AS USUAL: the endless arm and the head that hangs upside down from the window frame
#include "arm.h"
#include <algorithm>
#include <cmath>
#include "game.h"

namespace AU {
void Arm::follow(float x0, float x, float) { if (x < x0 - 60) side = -1; else if (x > x0 + 60) side = 1; }
/* The sleeve is one ribbon from the frame to the wrist: it leaves the frame where the free hand was, comes into the wrist in the
   direction of the hand and lies over its rim, so that there is no seam between the two. */
void Arm::draw(Canvas& c, float x0, float x, float y, bool grab, float t, Sleeve sleeve) {
  const bool wool = sleeve == Sleeve::WOOL; const float ox = x0 + side * 34, oy = FRAME - 26, d = std::hypot(x - ox, y - oy), sag = std::min(70.f, 12 + d * 0.12f) + std::min(5.f, d * 0.02f) * std::sin(t * 2.3f);
  Img& im = pic(wool ? (grab ? "w_fist" : "w_hand") : grab ? "fist" : "hand"); const float k = wool ? 0.165f : 0.2386f, wristY = (wool ? (grab ? 0.51f : 0.42f) : grab ? 0.605f : 0.635f) * im.h, reachBy = (wool ? (grab ? 0.42f : 0.41f) : grab ? 0.50f : 0.46f) * im.w * k;   // from the wrist to the middle of the hand
  // where the hand comes from: along the line from a point below the frame, so it tilts gently and never folds back
  float ax = ox + (x - ox) * 0.45f, ay = oy + 40 + (y - oy) * 0.42f + sag, ex = x - ax, ey = y - ay, el = std::max(1.f, std::hypot(ex, ey)); ex /= el; ey /= el; const float px = x - ex * reachBy, py = y - ey * reachBy;
  const float b1x = ox + (px - ox) * 0.08f, b1y = oy + std::min(60.f, 20 + d * 0.16f), pull = std::min(170.f, std::hypot(px - ox, py - oy) * 0.42f), b2x = px - ex * pull, b2y = py - ey * pull;
  auto at = [&](float u, float& X, float& Y) { float v = 1 - u, a = v * v * v, b = 3 * v * v * u, e = 3 * v * u * u, f = u * u * u; X = a * ox + b * b1x + e * b2x + f * px; Y = a * oy + b * b1y + e * b2y + f * py; };
  float len = 0, X, Y, lx = ox, ly = oy; for (int i = 1; i <= 24; i++) { at(i / 24.f, X, Y); len += std::hypot(X - lx, Y - ly); lx = X; ly = Y; }
  c.save(); c.clipRect(0, FRAME, W, H);
  c.save(); c.translate(px, py); c.rotate(std::atan2(ey, ex) + U::PI); if (ex > 0) c.scale(1, -1); c.drawImage(im, -im.w * k + (wool ? 0 : 3), -wristY * k, im.w * k, im.h * k); c.restore();
  const float wide = wool ? 27 : 29; const int n = std::max(16, (int)(len / 7)); auto ribbon = [&](float from, float to) { c.beginPath(); int m = std::max(2, (int)((to - from) * n) + 1); for (int i = 0; i <= m; i++) { at(from + (to - from) * i / m, X, Y); i ? c.lineTo(X, Y) : c.moveTo(X, Y); } };
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_BUTT); ribbon(0, 1); c.strokeStyle(INK); c.lineWidth(wide + 5.5f); c.stroke(); const float end = 1 - 2.6f / std::max(30.f, len); ribbon(0, end); c.strokeStyle(wool ? "#e0705a" : "#f4efe2"); c.lineWidth(wide); c.stroke();
  // stripes counted from the wrist, so that they do not run along the arm while it grows
  if (!wool) { c.strokeStyle("#2c2b30"); const float w = 15; for (float s = 13; s < len; s += 2 * w) ribbon(std::max(0.f, 1 - (s + w) / len), std::max(0.f, 1 - s / len)), c.stroke(); }
  else { c.strokeStyle(rgba(150, 50, 44, 0.75f)); c.lineWidth(2); for (float s = 9; s < len; s += 11) { float u = 1 - s / len, X2, Y2; if (u < 0.01f) break; at(u, X, Y); at(u - 0.01f, X2, Y2); float dx = X - X2, dy = Y - Y2, l = std::max(0.01f, std::hypot(dx, dy)); dx /= l; dy /= l; c.beginPath(); c.moveTo(X - dy * wide * 0.44f - dx * 4, Y + dx * wide * 0.44f - dy * 4); c.lineTo(X, Y); c.lineTo(X + dy * wide * 0.44f - dx * 4, Y - dx * wide * 0.44f - dy * 4); c.stroke(); } }
  c.restore();
}
/* The picture shows him peeping over an edge, the hands on it. Upside down that edge is the window frame: the face ends exactly
   at it, the fingers reach over it. The hand that is busy elsewhere is left out. */
void hangingHead(Canvas& c, const char* face, float x, float hide, float bob, int gone) {
  Img& im = pic(face); const float k = 0.2687f, w = im.w * k, edge = (im.h - 43) * k, y0 = FRAME - hide + bob;   // 43: the line lies this far above the lower rim of the picture
  auto part = [&](float px0, float px1, float py0, float py1) { c.save(); c.clipRect(x - w / 2 + px0 * w, py0, (px1 - px0) * w, py1 - py0); c.translate(x, y0 + edge); c.scale(1, -1); c.drawImage(im, -w / 2, 0, w, im.h * k); c.restore(); };
  const float grip = y0 + 10.2f;                               // fingers up to here, moustache from here on
  part(0.345f, 0.655f, FRAME, 300); for (int s : {-1, 1}) { float a = s < 0 ? 0 : 0.655f, b = s < 0 ? 0.345f : 1; part(a, b, std::max(FRAME, gone == s ? y0 + 15.5f : grip), 300); if (gone != s && hide <= 0) part(a, b, FRAME - 12, grip); }
}
void hangingLady(Canvas& c, const char* face, float x, float hide) {
  Img& im = pic(face); const float k = 0.27f, w = im.w * k, h = im.h * k; c.save(); c.clipRect(x - 140, FRAME, 280, 330); c.translate(x, FRAME - 14 - hide + h); c.scale(1, -1); c.drawImage(im, -w / 2, 0, w, h); c.restore();
}
}  // namespace AU
