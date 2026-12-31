// ALL AS USUAL: the end of the story. The burglar is at home, and now an old lady with a very long arm comes for the loot.
#include <algorithm>
#include <cmath>
#include <vector>
#include "arm.h"
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace AU {
using namespace UI;
namespace {
constexpr float HX = 640, HY = 262, DAY = 150, PANEL = 634, SIGHT = 150;
enum { B_RESUME = 2, B_QUIT };
struct Puff { float x, y, t; std::string s; const char* col; float size; };
struct Place { int is, real; bool mirrored, gone; float since; };       // what stands there; the genuine piece; a forgery is the same piece the wrong way round
enum Mood { WAIT, OUT, SWAP, HOME_ };
struct Den : State {
  Place p[SLOTS]; float t = 0, clock = 0, hx = HX, hy = HY, wait = 5, busy = 0, frozen = 0, startled = 0, dazed = 0, smirk = 0, tipT = 0, woe = 0; int target = -1, carry = NONE; bool carryMirrored = false, paused = false, over = false; Mood mood = WAIT; Arm limb; std::vector<Puff> puffs; Img shade; uint32_t rnd = 1; int side = -1, back = 0, wrong = 0;
  float R() { rnd = rnd * 1664525u + 1013904223u; return (rnd >> 8) / 16777216.f; }
  const Slot& slot(int s) const { return HOME[HOMES].slot[s]; }
  void grip(int s, float& x, float& y) const { x = slot(s).x; float h = THING[p[s].is].h; y = slot(s).kind == WALL ? slot(s).y + 60 : slot(s).y - h * (slot(s).kind == TALL ? 0.55f : 0.72f); }
  bool genuine(int s) const { return p[s].is == p[s].real && !p[s].mirrored; }
  int kept() const { int n = 0; for (int s = 0; s < SLOTS; s++) n += !p[s].gone; return n; }
  void puff(float x, float y, const std::string& s, const char* col, float size) { puffs.push_back({x, y, 0, s, col, size}); }

  void enter(const Arg&) override {
    tidy(); home = HOMES; static const int loot[SLOTS] = {gem(1, 7), gem(2, 1), gem(0, 2), gem(3, 3), gem(1, 6), gem(2, 5), gem(0, 6), gem(3, 7)}; for (int s = 0; s < SLOTS; s++) p[s] = {loot[s], loot[s], false, false, 0};
    t = clock = busy = frozen = startled = dazed = smirk = tipT = woe = 0; wait = 5; hx = HX; hy = HY; target = -1; carry = NONE; carryMirrored = paused = over = false; mood = WAIT; limb = Arm(); puffs.clear(); back = wrong = 0; rnd = Test::seed ? Test::seed * 7919u + 1 : (uint32_t)(SDL_GetTicksNS() >> 10) | 1; result = Loot(); A::music("", 0); A::band(HOME[HOMES].tune); focus(-1);
    if (Test::level == 1) for (int s = 0; s < SLOTS; s++) p[s].is = fake(p[s].real / THINGS, slotOf(p[s].real), 1); if (Test::level == 2) finish(); if (Test::level == 3) for (int s = 0; s < SLOTS; s += 2) p[s].mirrored = true;
  }
  float hard() const { return U::clamp(clock / DAY, 0, 1); }
  bool seen(float x, float y, float r = SIGHT) const { return dazed <= 0 && I::mouse.y < PANEL && std::hypot(I::mouse.x - x, I::mouse.y - y) < r; }
  void lady(float dt) {
    startled -= dt; smirk -= dt; float speed = (330 + 70 * ease + 210 * hard());
    if (mood == WAIT) {
      if ((wait -= dt) > 0 || clock > DAY - 5) return; std::vector<int> v; for (int s = 0; s < SLOTS; s++) { float x, y; grip(s, x, y); if (genuine(s) && !p[s].gone && !seen(x, y, 240)) v.push_back(s); } if (v.empty()) { wait = 0.5f; return; }
      target = v[(int)(R() * v.size()) % v.size()]; int r = p[target].real; carryMirrored = false; float forge = clock < 40 ? 0 : clock < 90 ? 0.25f : 0.6f; if (R() < forge) carry = r, carryMirrored = true; else carry = fake(r / THINGS, slotOf(r), R() < (clock < 45 ? 0.8f : 0.3f)); mood = OUT; A::sfx("swish1", 0.55f, slot(target).x < HX ? -0.8f : 0.8f); return;
    }
    // caught in the act she holds still and hopes to pass for a coat hook
    if (std::hypot(hx - HX, hy - HY) > 90 && seen(hx, hy, SIGHT * 0.8f)) { if (frozen <= 0) A::voice("lady/hm"); frozen = 0.5f; }
    if ((frozen -= dt) > 0) return; if (busy > 0) { busy -= dt; return; } float tx = HX, ty = HY; if (mood == OUT) grip(target, tx, ty); float d = std::hypot(tx - hx, ty - hy), k = std::min(d, speed * dt); if (d > 0.1f) hx += (tx - hx) / d * k, hy += (ty - hy) / d * k; if (d > 6) return;
    if (mood == OUT) { std::swap(p[target].is, carry); std::swap(p[target].mirrored, carryMirrored); p[target].since = 0; busy = 0.25f; mood = HOME_; A::sfx("put", 0.35f, slot(target).x < HX ? -0.8f : 0.8f); }
    else { mood = WAIT; if (target >= 0 && !genuine(target)) smirk = 2; carry = NONE; carryMirrored = false; wait = (3.6f - 0.7f * ease) * (1 - 0.55f * hard()) * (0.7f + 0.6f * R()); target = -1; }
  }
  void click() {
    float mx = I::mouse.x, my = I::mouse.y; if (std::hypot(mx - hx, my - hy) < 62 && std::hypot(hx - HX, hy - HY) > 60) {   // got her by the sleeve
      A::sfx("boing", 0.9f); A::voice("lady/ooh"); startled = 1.6f; frozen = 0; puff(hx, hy - 50, T("Gotcha!", "Hab dich!"), RED, 32); if (mood == HOME_ && target >= 0) { std::swap(p[target].is, carry); std::swap(p[target].mirrored, carryMirrored); back++; } mood = WAIT; carry = NONE; carryMirrored = false; target = -1; hx = HX; hy = HY; wait = 3.5f; return; }
    for (int s = 0; s < SLOTS; s++) { const Slot& q = slot(s); float h = THING[p[s].is].h, w = q.kind == TALL ? 60 : 56, y0 = q.kind == WALL ? q.y - 10 : q.y - h - 8, y1 = q.kind == WALL ? q.y + 165 : q.y + 12; if (std::fabs(mx - q.x) > w || my < y0 || my > y1 || p[s].gone) continue; float x, y; grip(s, x, y); y = std::max(100.f, y - h * 0.4f);
      if (!genuine(s)) { p[s].is = p[s].real; p[s].mirrored = false; back++; if (mood == HOME_ && target == s) carry = NONE, carryMirrored = false, target = -1; A::sfx("j_swipe", 0.8f); puff(x, y, T("Give that back!", "Her damit!"), "#2f7f7c", 28); smirk = 0; startled = 0.9f; }
      else { wrong++; dazed = 2.2f; A::sfx("j_hmm", 0.8f); puff(x, y, T("No, that one is real.", "Nein, das ist echt."), PLUM, 25); } return; }
  }
  void finish() { over = true; int n = kept(); result = Loot(); result.count = n; for (int s = 0; s < SLOTS; s++) if (!p[s].gone) result.money += THING[p[s].real].price; Store::set("best4", std::max(Store::getNum("best4", 0), (double)n)); A::band(""); Main::setState("finale"); }
  void bot(float dt) { static float w = 0, a = 0; w -= dt; a += dt; I::mouse.clicked = false; int s = (int)(a / 0.8f) % SLOTS; static const int order[SLOTS] = {0, 1, 2, 3, 4, 5, 6, 7}; float x, y; grip(order[s], x, y); I::mouse.x = x; I::mouse.y = y; if (w <= 0 && dazed <= 0 && !genuine(order[s]) && !p[order[s]].gone && std::fmod(a, 0.8f) > 0.6f) { w = 0.5f; click(); } }
  void input(double) override {
    if (over) return; if (paused) { int c = clicked(); if (c == B_RESUME || I::hit("back") || I::hit("pause")) { paused = false; focus(-1); } else if (c == B_QUIT) { A::band(""); Main::setState("route"); } return; }
    if (I::hit("back") || I::hit("pause")) { pause(); return; } if (I::mouse.clicked && dazed <= 0 && I::mouse.y < PANEL) click();
  }
  void pause() { if (over) return; paused = true; focus(B_RESUME); }
  void update(double ddt) override {
    float dt = (float)ddt; t += dt; if (paused || over) { A::mix(0.12f, 0, 0); return; } if (Test::autoplay) bot(dt); clock += dt; dazed -= dt; woe -= dt; tipT += dt; lady(dt); limb.follow(HX, hx, dt); if (std::fabs(I::mouse.x - HX) > 40) side = I::mouse.x < HX ? -1 : 1;
    for (int s = 0; s < SLOTS; s++) if (!genuine(s) && !p[s].gone && !(mood == HOME_ && target == s) && (p[s].since += dt) > 16 - 3 * ease) { p[s].gone = true; woe = 2.4f; float x, y; grip(s, x, y); puff(x, std::max(110.f, y - 50), T("Gone for good!", "Endgültig weg!"), RED, 30); A::sfx("cash", 0.6f); A::voice(R() < 0.5f ? "lady/usual" : "lady/egg"); }
    for (auto& q : puffs) q.t += dt; puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& q) { return q.t > 1.6f; }), puffs.end()); A::mix(p[3].gone ? 0 : 0.85f, p[3].gone ? 0.9f : 0, 0); if (clock >= DAY || kept() == 0) finish();
  }

  void thing(Canvas& c, int s) { const Slot& q = slot(s); if (!p[s].mirrored) { drawThing(c, p[s].is, q.x, q.y); return; } c.save(); c.translate(q.x, 0); c.scale(-1, 1); drawThing(c, p[s].is, 0, q.y, 1, 0.0021f); c.restore(); }
  void darkness(Canvas& c) {
    const float mx = I::mouse.x, my = I::mouse.y, rub = U::clamp(dazed * 2, 0, 1); auto lit = [](float x, float y, float cx, float cy, float in, float out) { float dx = x - cx, dy = y - cy, q = dx * dx + dy * dy; if (q >= out * out) return 0.f; q = std::sqrt(q); return q < in ? 1 : 1 - (q - in) / (out - in); };
    darken(c, shade, 0.86f, BLRgba32(30, 24, 44), [&](float X, float Y) { return std::max((1 - rub) * lit(X, Y, mx, my, SIGHT * 0.72f, SIGHT * 1.1f), 0.55f * lit(X, Y, HX, 480, 60, 190)); });
  }
  void draw(Canvas& c) override {
    int none[SLOTS]; std::fill(none, none + SLOTS, NONE); drawRoom(c, HOMES, none); for (int s = 0; s < SLOTS; s++) thing(c, s); float d = std::hypot(hx - HX, hy - HY); if (mood != WAIT || d > 5) { if (carry != NONE) { const Thing& h = THING[carry]; float k = 0.5f + 0.5f * U::clamp(d / 170, 0, 1); c.save(); c.translate(hx, 0); if (carryMirrored) c.scale(-1, 1); drawThing(c, carry, 0, h.kind == WALL ? hy - 40 * k : hy + h.h * k * (h.kind == TALL ? 0.55f : 0.72f), k, 0.0021f, "hand"); c.restore(); } limb.draw(c, HX, hx, hy, carry != NONE || busy > 0, t, Sleeve::WOOL); }
    hangingLady(c, startled > 0 || frozen > 0 ? "w_shock" : smirk > 0 ? "w_laugh" : "w_sly", HX, 0);
    const float K = 300 / 696.f; Img& im = pic(woe > 0 || dazed > 0 ? "d_woe" : std::fabs(I::mouse.x - HX) < 90 ? "d_read" : "d_left"); float w = im.w * K, h = im.h * K; bool turn = side > 0 && im.w != pic("d_read").w; c.drawImage(im, turn ? HX + w / 2 : HX - w / 2, 646 - h, turn ? -w : w, h);
    darkness(c); for (auto& q : puffs) { float k = q.t < 0.14f ? q.t / 0.14f : 1, x = U::clamp(q.x, 130, W - 130); c.globalAlpha(U::clamp((1.6f - q.t) * 2.5f, 0, 1)); for (int i = 0; i < 8; i++) label(c, q.s, x + 2.4f * std::cos(i * U::PI / 4), q.y - 30 * q.t + 2.4f * std::sin(i * U::PI / 4), q.size * (0.4f + 0.6f * k), "#fffaf0", Align::Center); label(c, q.s, x, q.y - 30 * q.t, q.size * (0.4f + 0.6f * k), q.col, Align::Center); c.globalAlpha(1); }
    c.fillStyle("#7b5232"); c.fillRect(0, PANEL, W, H - PANEL); c.fillStyle("#946642"); c.fillRect(0, PANEL + 5, W, 78); c.fillStyle(INK); c.fillRect(0, PANEL - 3, W, 4); label(c, T("Still yours:", "Noch da:"), 30, 676, 26, "#fff3d2"); for (int s = 0; s < SLOTS; s++) { float x = 236 + s * 78; c.fillStyle(rgba(43, 29, 26, 0.32f)); c.beginPath(); c.roundRect(x - 35, PANEL + 9, 70, 68, 8); c.fill(); const Thing& th = THING[p[s].real]; Img& q = p[s].gone ? blurred(p[s].real, true) : pic(th.img, "row"); bool tall = th.kind == TALL; float k = tall ? 50 / q.w : std::min(60 / q.h, 60 / q.w), qw = q.w * k, qh = q.h * k, top = tall ? PANEL + 14 : PANEL + 43 - qh / 2; c.save(); c.clipRect(x - 35, PANEL + 9, 70, 68); if (p[s].gone) { c.globalAlpha(0.45f); c.drawImage(q, 0, 0, q.w, q.h, x - qw / 2, top, qw, qh); c.globalAlpha(1); c.strokeStyle(RED); c.lineWidth(6); c.beginPath(); c.moveTo(x - 24, PANEL + 20); c.lineTo(x + 24, PANEL + 66); c.moveTo(x + 24, PANEL + 20); c.lineTo(x - 24, PANEL + 66); c.stroke(); } else c.drawImage(q, x - qw / 2, top, qw, qh); c.restore(); }
    char b[16]; int left = std::max(0, (int)std::ceil(DAY - clock)); std::snprintf(b, sizeof b, "%d:%02d", left / 60, left % 60); label(c, T("Bedtime in", "Bettzeit in"), 1036, 676, 24, "#fff3d2", Align::Right); label(c, b, 1060, 676, 36, left < 15 ? "#ffb0a0" : "#fff3d2");
    if (tipT < 20) { c.globalAlpha(U::clamp((20 - tipT) * 2, 0, 1)); paper(c, 14, 14, 470, 86, "#fff7cf", -0.006f); box(c, T("Something is moving behind your back. You only see what you point at. Click whatever has been swapped, or grab the arm itself!", "Hinter deinem Rücken tut sich was. Du siehst nur, wohin du zeigst. Klick an, was vertauscht ist, oder pack gleich den Arm!"), 26, 18, 446, 78, 22, INK, Align::Left, true, Family::Hand); c.globalAlpha(1); }
    if (paused) { c.fillStyle(rgba(30, 16, 20, 0.62f)); c.fillRect(0, 0, W, H); paper(c, 440, 220, 400, 270); label(c, T("Hold your breath", "Luft anhalten"), 640, 276, 40, INK, Align::Center, 360); button(c, B_RESUME, 500, 326, 280, 56, T("Carry on", "Weiter"), PRIMARY, true, 25); button(c, B_QUIT, 500, 400, 280, 50, T("Give up", "Aufgeben"), QUIET, true, 22); }
  }
};
Den* den = nullptr;
}  // namespace
void initDen() { registerState("den", den = new Den); }
void pauseDen() { den->pause(); }
std::string denInfo() { return "den " + std::to_string((int)den->clock) + " kept " + std::to_string(den->kept()) + " back " + std::to_string(den->back) + " wrong " + std::to_string(den->wrong); }
}  // namespace AU
