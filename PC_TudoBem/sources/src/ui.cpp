// TUDO BEM?: paper, text and buttons in the look of a woodcut; the pointer of the gamepad
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"

namespace I = Input;

namespace TB {
#ifdef __ANDROID__
bool touchUI = true;
#else
bool touchUI = false;
#endif
namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }
static void report(const char* what, const std::string& s, float over) {
  static std::set<std::string> told;
  if (SDL_getenv("TB_CHECK_TEXT") && told.insert(s).second) std::fprintf(stderr, "TEXT %s smaller by %.0f%%: \"%s\"\n", what, over * 100, s.c_str());
}

/* ---------- text ---------- */
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, const char* shade) {
  ctx.font(700, size, Family::Display); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  if (shade && (size > 48 || std::string(color) == OCHRE)) {   // a printed shadow, only for large letters
    float d = std::max(1.5f, size * 0.055f);
    ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(size * 0.09f); ctx.strokeStyle(shade);
    ctx.strokeText(s, x, y); ctx.strokeText(s, x + d, y + d); ctx.fillStyle(shade); ctx.fillText(s, x + d, y + d);
  }
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight, const char* what) {
  ctx.font(weight, size, Family::Sans);
  float w = (float)ctx.measureText(s);
  if (w <= maxW || w <= 0) return size;
  float k = std::max(0.6f, maxW / w);
  report(what, s, 1 - k);
  return size * k;
}
void plain(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight, float maxW) {
  if (maxW > 0) size = fit(ctx, s, maxW, size, weight, "line");
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color, Align align, int weight, bool middle, bool draw) {
  std::vector<std::string> ls;
  float sz = size, lh = 0;
  for (;;) {
    ls.clear();
    lh = sz * 1.32f;
    ctx.font(weight, sz, Family::Sans);
    std::istringstream paras(s);
    std::string p;
    bool wide = false;
    while (std::getline(paras, p)) {
      std::string line, wd;
      std::istringstream in(p);
      while (in >> wd) {
        if (ctx.measureText(wd) > w) wide = true;
        std::string t = line.empty() ? wd : line + " " + wd;
        if (!line.empty() && ctx.measureText(t) > w) { ls.push_back(line); line = wd; } else line = t;
      }
      ls.push_back(line);
    }
    if ((ls.size() * lh <= h + 1 && !wide) || sz < size * 0.6f) break;
    sz -= 0.5f;
  }
  if (sz < size) report("box", s, 1 - sz / size);
  float th = ls.size() * lh, yy = y + (middle ? (h - th) / 2 : 0) + lh / 2;
  if (draw) {
    ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color);
    float xx = align == Align::Center ? x + w / 2 : align == Align::Right ? x + w : x;
    for (auto& l : ls) { ctx.fillText(l, xx, yy); yy += lh; }
  }
  return y + (middle ? (h - th) / 2 : 0) + th;
}

/* ---------- shapes with carved edges ---------- */
// the outline depends only on the size, so that it does not flicker
static const BLPath& rough(float w, float h, float amp) {
  static std::map<uint64_t, BLPath> cache;
  uint64_t key = ((uint64_t)(w * 4) << 40) ^ ((uint64_t)(h * 4) << 16) ^ (uint64_t)(amp * 10);
  BLPath& p = cache[key];
  if (!p.is_empty()) return p;
  int seed = (int)(w * 7 + h * 13), n = 0;
  auto j = [&] { return (float)(U::hash(n++, seed) - 0.5) * 2 * amp; };
  float c = std::min(7.f, std::min(w, h) * 0.2f);
  std::vector<BLPoint> v;
  auto side = [&](float x0, float y0, float x1, float y1) {
    float len = std::hypot(x1 - x0, y1 - y0);
    int k = std::max(1, (int)(len / 13));
    for (int i = 0; i <= k; i++) { float t = (float)i / k; v.push_back(BLPoint(x0 + (x1 - x0) * t + j(), y0 + (y1 - y0) * t + j())); }
  };
  side(c, 0, w - c, 0); side(w, c, w, h - c); side(w - c, h, c, h); side(0, h - c, 0, c);
  p.move_to(v[0]);
  for (size_t i = 1; i < v.size(); i++) p.line_to(v[i]);
  p.close();
  return p;
}
void shape(Canvas& ctx, float x, float y, float w, float h, const char* fill, const char* stroke, float line, float amp) {
  const BLPath& p = rough(w, h, amp);
  ctx.c.save();
  ctx.c.translate(x, y);
  if (fill) { ctx.fillStyle(fill); ctx.c.fill_path(p); }
  if (stroke && line > 0) { ctx.strokeStyle(stroke); ctx.lineWidth(line); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.c.stroke_path(p); }
  ctx.c.restore();
}
void paper(Canvas& ctx, float x, float y, float w, float h, const char* tint, float shadow, float line) {
  const BLPath& p = rough(w, h, 1.6f);
  if (shadow > 0) { ctx.c.save(); ctx.c.translate(x + shadow, y + shadow); ctx.fillStyle(rgba(34, 24, 16, 0.55f)); ctx.c.fill_path(p); ctx.c.restore(); }
  ctx.c.save();
  ctx.c.translate(x, y);
  const Img& im = Gfx::image("bg/papier.jpg");
  if (im.ok()) { BLPattern pat(im.img, BL_EXTEND_MODE_REFLECT); pat.translate(-(double)((int)(x * 3) % 400), -(double)((int)(y * 5) % 300)); ctx.c.set_fill_style(pat); ctx.c.fill_path(p); }
  else { ctx.fillStyle(CREAM); ctx.c.fill_path(p); }
  if (tint) { ctx.fillStyle(tint); ctx.c.fill_path(p); }
  ctx.strokeStyle(INK); ctx.lineWidth(line); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.c.stroke_path(p);
  ctx.c.restore();
}
void heart(Canvas& ctx, float x, float y, float r, bool filled) {
  ctx.beginPath(); ctx.moveTo(x, y + r * 0.95f);
  ctx.bezierCurveTo(x - r * 1.5f, y - r * 0.05f, x - r * 0.95f, y - r * 1.15f, x, y - r * 0.4f);
  ctx.bezierCurveTo(x + r * 0.95f, y - r * 1.15f, x + r * 1.5f, y - r * 0.05f, x, y + r * 0.95f);
  ctx.closePath();
  ctx.fillStyle(filled ? RED : "rgba(107,85,64,0.22)"); ctx.fill();
  ctx.strokeStyle(INK); ctx.lineWidth(std::max(1.5f, r * 0.16f)); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
}
void hearts(Canvas& ctx, float cx, float y, float r, int n, int of) { for (int i = 0; i < of; i++) heart(ctx, cx + (i - (of - 1) / 2.f) * r * 2.5f, y, r, i < n); }
void star(Canvas& ctx, float x, float y, float r, bool filled) {
  ctx.beginPath();
  for (int i = 0; i < 10; i++) { float a = -U::PI / 2 + i * U::PI / 5, q = i & 1 ? r * 0.46f : r; float px = x + std::cos(a) * q, py = y + std::sin(a) * q; if (i) ctx.lineTo(px, py); else ctx.moveTo(px, py); }
  ctx.closePath();
  ctx.fillStyle(filled ? OCHRE : "rgba(107,85,64,0.22)"); ctx.fill();
  ctx.strokeStyle(INK); ctx.lineWidth(std::max(1.5f, r * 0.14f)); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
}
void stars(Canvas& ctx, float cx, float y, float r, int n, int of) { for (int i = 0; i < of; i++) star(ctx, cx + (i - (of - 1) / 2.f) * r * 2.4f, y, r, i < n); }
void speakerIcon(Canvas& ctx, float x, float y, float s, const char* col, bool on) {
  ctx.fillStyle(col); ctx.beginPath();
  ctx.moveTo(x - s * 0.5f, y - s * 0.18f); ctx.lineTo(x - s * 0.25f, y - s * 0.18f); ctx.lineTo(x + s * 0.05f, y - s * 0.45f); ctx.lineTo(x + s * 0.05f, y + s * 0.45f); ctx.lineTo(x - s * 0.25f, y + s * 0.18f); ctx.lineTo(x - s * 0.5f, y + s * 0.18f); ctx.closePath(); ctx.fill();
  ctx.strokeStyle(col); ctx.lineWidth(s * 0.09f); ctx.lineCap(BL_STROKE_CAP_ROUND);
  for (int i = 0; i < 2; i++) if (!on || i <= (int)(Main::clock() * 5) % 3) { ctx.beginPath(); ctx.arc(x + s * 0.08f, y, s * (0.24f + i * 0.2f), -0.8, 0.8); ctx.stroke(); }
  ctx.lineCap(BL_STROKE_CAP_BUTT);
}
void lock(Canvas& ctx, float x, float y, float s, const char* col) {
  ctx.fillStyle(col); ctx.beginPath(); ctx.roundRect(x - s * 0.36f, y - s * 0.08f, s * 0.72f, s * 0.55f, s * 0.06f); ctx.fill();
  ctx.strokeStyle(col); ctx.lineWidth(s * 0.12f); ctx.beginPath(); ctx.arc(x, y - s * 0.1f, s * 0.23f, U::PI, U::TAU); ctx.stroke();
}
void tick(Canvas& ctx, float x, float y, float s, const char* col) {
  ctx.strokeStyle(col); ctx.lineWidth(s * 0.2f); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.lineJoin(BL_STROKE_JOIN_ROUND);
  ctx.beginPath(); ctx.moveTo(x - s * 0.4f, y); ctx.lineTo(x - s * 0.1f, y + s * 0.32f); ctx.lineTo(x + s * 0.45f, y - s * 0.38f); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
}

/* ---------- buttons ---------- */
struct Reg { int id; float x, y, w, h; bool enabled; };
static std::vector<Reg> last, cur;
static int focusId = -1;
static bool padUsed = false;
static int mainId = -1, mainNow = -1;   // the red button of the last and of this frame: where the keyboard starts
void beginFrame() { Lex::begin(); last.swap(cur); cur.clear(); mainId = mainNow; mainNow = -1; }
void clearFrame() { cur.clear(); }
void region(int id, float x, float y, float w, float h, bool en) { cur.push_back({id, x, y, w, h, en}); }
void focus(int id) { focusId = id; }
static const Reg* under(const std::vector<Reg>& v) { for (auto it = v.rbegin(); it != v.rend(); ++it) if (inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) return &*it; return nullptr; }
int hovered() {
  if (I::touch && !(I::mouse.buttons & 1)) return -1;   // a lifted finger points at nothing
  if (padUsed || I::lastDevice == "keyboard") return focusId;
  if (const Reg* r = under(cur)) return r->enabled ? r->id : -1;
  if (const Reg* r = under(last)) return r->enabled ? r->id : -1;
  return -1;
}
bool pressed(int id) { return (I::mouse.buttons & 1) && hovered() == id; }
static const Reg* byId(int id) { for (auto& r : last) if (r.id == id) return &r; return nullptr; }
int clicked() {
  if (I::mouse.clicked) {
    if (const Reg* r = under(last)) { if (r->enabled) { focusId = r->id; return r->id; } return -1; }
    if (I::touch) {
      // fingers are less exact than a mouse: a tap that just misses goes to the nearest button
      const Reg* best = nullptr; float bd = 12 * 12;
      for (auto& r : last) {
        float dx = std::max({r.x - I::mouse.x, 0.f, I::mouse.x - r.x - r.w}), dy = std::max({r.y - I::mouse.y, 0.f, I::mouse.y - r.y - r.h}), d = dx * dx + dy * dy;
        if (r.enabled && d < bd) { bd = d; best = &r; }
      }
      if (best) { focusId = best->id; return best->id; }
    }
    return -1;
  }
  if (I::mouse.moved && I::lastDevice == "mouse") { padUsed = false; const Reg* r = under(last); if (r && r->enabled) focusId = r->id; }
  if (last.empty()) return -1;
  // keyboard and D-pad: arrows move the focus to the nearest button in that direction, Enter presses it
  const Reg* f = byId(focusId);
  if ((!f || !f->enabled) && I::lastDevice == "keyboard") {
    const Reg* m = byId(mainId);
    if (!m || !m->enabled) for (auto& r : last) if (r.enabled && r.id != 9100) { m = &r; break; }
    if (m) { focusId = m->id; f = m; }
  }
  int dx = I::hit("right") - I::hit("left"), dy = I::hit("down") - I::hit("up");
  if (dx || dy) {
    I::lastDevice = "keyboard";
    if (!f || !f->enabled) { for (auto& r : last) if (r.enabled) { focusId = r.id; break; } }
    else {
      float cx = f->x + f->w / 2, cy = f->y + f->h / 2, best = 1e9; int bi = -1;
      for (auto& r : last) {
        if (!r.enabled || r.id == f->id) continue;
        float ox = r.x + r.w / 2 - cx, oy = r.y + r.h / 2 - cy, along = ox * dx + oy * dy;
        if (along <= 4) continue;
        float score = along + std::fabs(dx ? oy : ox) * 2.5f;
        if (score < best) { best = score; bi = r.id; }
      }
      if (bi >= 0) { focusId = bi; A::sfx("move", 0.5f); }
    }
  }
  if (I::hit("confirm") && f && f->enabled) return f->id;
  return -1;
}
void padPointer(float dt) {
  // the left stick of the first gamepad moves the pointer; A is a click (the D-pad moves the focus)
  if (I::pads.empty()) return;
  const auto& p = I::pads[0];
  float ax = std::fabs(p.axes[0]) > 0.18f ? p.axes[0] : 0, ay = std::fabs(p.axes[1]) > 0.18f ? p.axes[1] : 0;
  if (ax || ay) {
    float sp = 640 * dt;
    I::mouse.x = U::clamp(I::mouse.x + ax * std::fabs(ax) * sp, 0, W);
    I::mouse.y = U::clamp(I::mouse.y + ay * std::fabs(ay) * sp, 0, H);
    I::mouse.moved = true; I::mouse.inside = true; I::touch = false;
    I::lastDevice = "mouse";
    padUsed = true;
  }
}
void cursor(Canvas& ctx) {
  if (I::lastDevice == "keyboard" && !I::touch) for (auto& r : cur) if (r.id == focusId && r.enabled) {   // the frame around the chosen button
    shape(ctx, r.x - 6, r.y - 6, r.w + 12, r.h + 12, nullptr, INK, 8, 1.2f);
    shape(ctx, r.x - 6, r.y - 6, r.w + 12, r.h + 12, nullptr, OCHRE, 4, 1.2f);
    break;
  }
  if (I::pads.empty() || !padUsed || I::lastDevice != "mouse") return;
  float x = I::mouse.x, y = I::mouse.y;
  ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + 4, y + 22); ctx.lineTo(x + 10, y + 15); ctx.lineTo(x + 20, y + 17); ctx.closePath();
  ctx.fillStyle(CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
}
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style, bool enabled, float size) {
  region(id, x, y, w, h, enabled);
  if (style == PRIMARY && enabled) mainNow = id;
  bool hov = enabled && hovered() == id, down = enabled && pressed(id);
  const char *bg = TEAL, *hi = "#2c8584", *fg = CREAM;
  switch (style) {
    case PRIMARY: bg = RED; hi = "#cf5636"; break;
    case QUIET: bg = "#ecd3a2"; hi = "#fbe9c6"; fg = INK; break;
    case TILE: bg = "#fbeccb"; hi = "#ffffff"; fg = INK; break;
    case RIGHT: bg = LEAF; hi = LEAF; break;
    case WRONGS: bg = "#8a4a3a"; hi = "#8a4a3a"; break;
    case DARK: bg = "#3a2f28"; hi = "#54453b"; break;
    default: break;
  }
  float o = down ? 3.f : 0.f;
  if (!enabled && style != RIGHT && style != WRONGS) { bg = "#cdb48a"; fg = "#8b7355"; }
  if (enabled && !down) shape(ctx, x + 4, y + 4, w, h, "rgba(34,24,16,0.6)", nullptr, 0);
  shape(ctx, x + o, y + o, w, h, hov ? hi : bg, enabled || style == RIGHT || style == WRONGS ? INK : "#8b7355", hov ? 3.5f : 2.6f);
  size = fit(ctx, label, w - 18, size, 800, "button");
  ctx.font(800, size, Family::Sans); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  ctx.fillStyle(fg); ctx.fillText(label, x + w / 2 + o, y + h / 2 + o + 1);
  return hov;
}
void backButton(Canvas& ctx) {
  button(ctx, BACK_ID, 18, 16, 56, 52, "", QUIET);
  float o = pressed(BACK_ID) ? 3.f : 0.f, x = 46 + o, y = 42 + o;
  ctx.strokeStyle(INK); ctx.lineWidth(5); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.lineJoin(BL_STROKE_JOIN_ROUND);
  ctx.beginPath(); ctx.moveTo(x + 13, y); ctx.lineTo(x - 12, y); ctx.moveTo(x - 2, y - 11); ctx.lineTo(x - 13, y); ctx.lineTo(x - 2, y + 11); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
}
bool backPressed(int c) { return c == BACK_ID || I::hit("back") || I::pad.pressed.count(9); }
}  // namespace UI
}  // namespace TB
