// COLD BEARING: after the battle both logbooks lie on the table
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace CB {
using namespace UI;
using namespace Sea;
using Paper::sx; using Paper::sy; using Paper::K; using Paper::MX; using Paper::MY;

namespace {
struct Debrief : State {
  float u = 0, end = 1, near_ = 99, nearT = 0; int shots[2] = {}, pings[2] = {}, hits[2] = {}; bool grab = false;
  void enter(const Arg&) override {
    if (battle.w.chart.d.empty()) battle.w.begin(1);
    const World& w = battle.w; end = std::max(1.f, w.overT); u = 0; near_ = 99; grab = false;
    for (int s = 0; s < 2; s++) shots[s] = pings[s] = hits[s] = 0;
    for (auto& n : w.notes) { if (n.what == FIRED) shots[n.side]++; if (n.what == PING_OUT) pings[n.side]++; if (n.what == HIT) hits[1 - n.side]++; }
    size_t k = std::min(w.boat[0].track.size(), w.boat[1].track.size());
    for (size_t i = 0; i < k; i++) { float d = len(w.boat[0].track[i].p - w.boat[1].track[i].p); if (d < near_) { near_ = d; nearT = w.boat[0].track[i].t; } }
    if (battle.level < 3 && w.over && w.winner >= 0 && !Test::autoplay) { std::string key = (w.winner == 0 ? "win" : "lost") + std::to_string(battle.level); Store::set(key, Store::getNum(key, 0) + 1); }
    A::music("title", 1.5f); I::clearHeld(); focus(1);
  }
  void update(double dt) override { if (!grab) u = std::min(end, u + (float)dt * end / 22); }
  void input(double) override {
    if (I::mouse.clicked && inRect(I::mouse.x, I::mouse.y, 16, 640, 900, 70)) grab = true;
    if (grab) { u = U::clamp((I::mouse.x - 30) / 872, 0, 1) * end; if (!(I::mouse.buttons & 1)) grab = false; }
    int c = clicked();
    if (c == 1) { A::sfx("tick", 0.6f); Main::setState("room", {"", "", battle.level}); }
    else if (c == 2 || I::hit("back")) { A::sfx("tick", 0.6f); Main::setState("title"); }
    else if (c == 3) u = 0;
  }
  static void freighter(Canvas& ctx, float x, float y, float course, BLRgba32 c) {      // from above: hull, hatches, bridge at the stern
    ctx.save(); ctx.translate(x, y); ctx.rotate(course * U::PI / 180);
    ctx.beginPath(); ctx.moveTo(0, -19); ctx.bezierCurveTo(5, -14, 6, -9, 6, -4); ctx.lineTo(6, 15); ctx.lineTo(4, 18); ctx.lineTo(-4, 18); ctx.lineTo(-6, 15); ctx.lineTo(-6, -4); ctx.bezierCurveTo(-6, -9, -5, -14, 0, -19); ctx.closePath();
    ctx.fillStyle(c); ctx.fill(); ctx.fillStyle(rgba(233, 221, 189, 0.85f)); for (int i = 0; i < 3; i++) ctx.fillRect(-3, -10 + i * 6.5f, 6, 4.5f); ctx.fillRect(-4.5f, 10.5f, 9, 3.5f); ctx.restore();
  }
  static void whale(Canvas& ctx, float x, float y, float course, BLRgba32 c) {
    ctx.save(); ctx.translate(x, y); ctx.rotate(course * U::PI / 180);
    ctx.beginPath(); ctx.moveTo(0, -12); ctx.bezierCurveTo(6, -11, 6.5, -2, 4, 3); ctx.bezierCurveTo(2.5, 7, 1.2, 9, 1, 11); ctx.lineTo(7, 15); ctx.lineTo(0, 13.5); ctx.lineTo(-7, 15); ctx.lineTo(-1, 11); ctx.bezierCurveTo(-1.2, 9, -2.5, 7, -4, 3); ctx.bezierCurveTo(-6.5, -2, -6, -11, 0, -12); ctx.closePath();
    ctx.moveTo(4.5, -3); ctx.lineTo(10, 3); ctx.lineTo(4, 1.5); ctx.closePath(); ctx.moveTo(-4.5, -3); ctx.lineTo(-10, 3); ctx.lineTo(-4, 1.5); ctx.closePath();
    ctx.fillStyle(c); ctx.fill(); ctx.restore();
  }
  // freighters, whales, decoys and torpedoes with the way they really went
  void others(Canvas& ctx, const BLRgba32* col) {
    const BLRgba32 sea = rgba(31, 92, 92, 0.95f), wh = rgba(60, 74, 130, 0.95f);
    for (auto& q : battle.w.traces) {
      if (q.m.empty() || q.m[0].t > u) continue;
      size_t i = 0; while (i + 1 < q.m.size() && q.m[i + 1].t <= u) i++;
      const Mark &a = q.m[i], &b = q.m[std::min(i + 1, q.m.size() - 1)]; bool gone = u > q.m.back().t + 1;
      float f = b.t > a.t ? U::clamp((u - a.t) / (b.t - a.t), 0, 1) : 0; V p = a.p + (b.p - a.p) * f;
      size_t h = i > 3 ? i - 3 : 0; float c = len(b.p - q.m[h].p) > 0.0005f ? bearing(q.m[h].p, b.p) : 0, x = sx(p.x), y = sy(p.y);
      if (q.kind == FISH) {
        BLRgba32 k = col[q.owner]; ctx.globalAlpha(gone ? 0.4 : 0.9); ctx.strokeStyle(k); ctx.lineWidth(1.1);
        for (size_t j = 0; j + 1 <= i; j++) if (j % 3 != 2) { ctx.beginPath(); ctx.moveTo(sx(q.m[j].p.x), sy(q.m[j].p.y)); ctx.lineTo(sx(q.m[j + 1].p.x), sy(q.m[j + 1].p.y)); ctx.stroke(); }
        if (!gone) { V d = heading(c); ctx.lineWidth(3.4); ctx.beginPath(); ctx.moveTo(x - d.x * 7, y - d.y * 7); ctx.lineTo(x + d.x * 7, y + d.y * 7); ctx.stroke(); }
        ctx.globalAlpha(1); continue;
      }
      BLRgba32 k = q.kind == MERCHANT ? sea : q.kind == WHALE ? wh : col[std::max(0, q.owner)];
      ctx.globalAlpha(gone ? 0.35 : 0.6); Paper::track(ctx, q.m, u, k, 1.3f); ctx.globalAlpha(1);
      if (gone) continue;
      if (q.kind == MERCHANT) freighter(ctx, x, y, c, k); else if (q.kind == WHALE) whale(ctx, x, y, c, k);
      else { ctx.strokeStyle(k); ctx.lineWidth(1.5); for (int r = 0; r < 3; r++) { ctx.beginPath(); ctx.arc(x, y, 3 + r * 4, 0, U::TAU); ctx.stroke(); } }
      ctx.font(700, 13, Family::Chart); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(k); ctx.fillText(q.kind == MERCHANT ? T("freighter", "Frachter") : q.kind == WHALE ? T("whale", "Wal") : T("decoy", "Köder"), x + 15, y - 9);
    }
  }
  void draw(Canvas& ctx) override {
    const World& w = battle.w; Paper::draw(ctx, w.chart);
    ctx.save(); ctx.clipRect(MX, MY, MW * K, MH * K);
    for (auto& p : w.chart.wrecks) { float x = sx(p.x), y = sy(p.y); ctx.strokeStyle(rgba(29, 42, 48, 0.75f)); ctx.lineWidth(1.4); ctx.beginPath(); ctx.moveTo(x - 8, y); ctx.lineTo(x + 8, y); ctx.moveTo(x - 5, y - 4); ctx.lineTo(x - 5, y + 4); ctx.moveTo(x, y - 6); ctx.lineTo(x, y + 6); ctx.moveTo(x + 5, y - 4); ctx.lineTo(x + 5, y + 4); ctx.stroke(); ctx.font(700, 12, Family::Chart); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(rgba(29, 42, 48, 0.8f)); ctx.fillText(T("wreck", "Wrack"), x, y + 14); }
    const BLRgba32 col[2] = {rgba(29, 42, 48, 0.95f), rgba(184, 50, 31, 0.95f)};
    others(ctx, col);
    for (int s = 0; s < 2; s++) Paper::track(ctx, w.boat[s].track, u, col[s], 2.2f);
    for (auto& n : w.notes) {
      if (n.t > u) continue;
      float x = sx(n.pos.x), y = sy(n.pos.y), age = u - n.t;
      if (n.what == PING_OUT) { ctx.strokeStyle(col[n.side]); ctx.lineWidth(1.4); ctx.beginPath(); ctx.arc(x, y, 5, 0, U::TAU); ctx.stroke(); float r = age * SOUND * K; if (r < 420) { ctx.globalAlpha(1 - r / 420); ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.stroke(); ctx.globalAlpha(1); } }
      else if (n.what == FIRED && w.traces.empty()) { V d = n.to - n.pos; float l = len(d), f = std::min(1.f, age * FISH_SPEED / std::max(0.1f, l)); ctx.strokeStyle(col[n.side]); ctx.lineWidth(1.1); ctx.globalAlpha(age > 90 ? 0.4 : 0.85); Paper::dashes(ctx, x, y, x + d.x * K * f, y + d.y * K * f, 7, 4); ctx.globalAlpha(1); }
      else if (n.what == HIT || n.what == BOOM) { ctx.fillStyle(n.side >= 0 ? rgba(200, 70, 20, 0.85f) : rgba(80, 70, 60, 0.7f)); ctx.beginPath(); for (int i = 0; i < 16; i++) { float a = i * U::TAU / 16, r = i % 2 ? 7.f : 16.f; if (i) ctx.lineTo(x + std::cos(a) * r, y + std::sin(a) * r); else ctx.moveTo(x + r, y); } ctx.closePath(); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(1.2); ctx.stroke(); }
      else if (n.what == BAIT_OUT) { ctx.fillStyle(col[n.side]); ctx.beginPath(); ctx.arc(x, y, 3, 0, U::TAU); ctx.fill(); }
    }
    for (int s = 0; s < 2; s++) {
      auto& t = w.boat[s].track; if (t.empty()) continue;
      size_t i = 0; while (i + 1 < t.size() && t[i + 1].t <= u) i++;
      size_t j = std::min(i + 1, t.size() - 1), h = i ? i - 1 : 0; float f = t[j].t > t[i].t ? U::clamp((u - t[i].t) / (t[j].t - t[i].t), 0, 1) : 0; V p = t[i].p + (t[j].p - t[i].p) * f;
      Paper::boat(ctx, p, len(t[j].p - t[h].p) > 0.0005f ? bearing(t[h].p, t[j].p) : 0, s ? REDP : INK, 1.1f, t[i].band == BELOW);
    }
    ctx.restore();
    // the time
    text(ctx, T("Drag the slider to look at any moment", "Schieb den Regler, um jeden Augenblick anzusehen"), 30, 652, 15, DIM, Align::Left, 500);
    text(ctx, clockText(u) + " / " + clockText(end), 902, 652, 16, CREAM, Align::Right, 600);
    ctx.fillStyle("#0b1112"); ctx.beginPath(); ctx.roundRect(30, 680, 872, 8, 4); ctx.fill(); ctx.fillStyle(AMBER); ctx.beginPath(); ctx.roundRect(30, 680, std::max(4.f, 872 * u / end), 8, 4); ctx.fill();
    for (auto& n : w.notes) if (n.what == HIT || n.what == FIRED) { ctx.fillStyle(n.what == HIT ? css("#ff7a5c") : n.side ? rgba(255, 122, 92, 0.6f) : rgba(233, 221, 189, 0.6f)); ctx.fillRect(30 + 872 * std::min(1.f, n.t / end) - 1, n.what == HIT ? 670 : 675, n.what == HIT ? 3 : 2, n.what == HIT ? 28 : 18); }
    ctx.fillStyle(CREAM); ctx.beginPath(); ctx.arc(30 + 872 * u / end, 684, 10, 0, U::TAU); ctx.fill();
    // the numbers
    const float X = 934, PWID = 334;
    panel(ctx, X, 8, PWID, 504, 8);
    label(ctx, w.winner == 0 ? T("ENEMY SUNK", "GEGNER VERSENKT") : w.winner == 1 ? T("WE WERE SUNK", "WIR WURDEN VERSENKT") : T("DRAW", "UNENTSCHIEDEN"), X + PWID / 2, 42, 28, w.winner == 1 ? "#ff8a70" : AMBER, Align::Center, 310);
    text(ctx, std::string(T("against ", "gegen ")) + captainName(battle.level), X + PWID / 2, 74, 18, CREAM, Align::Center, 500, 310);
    float y = 118; label(ctx, T("WE", "WIR"), X + 222, y, 15, CREAM, Align::Center); label(ctx, T("ENEMY", "GEGNER"), X + 294, y, 15, "#ff8a70", Align::Center);
    auto row = [&](const char* n, const std::string& a, const std::string& b) { y += 36; text(ctx, n, X + 18, y, 18, "#c9cdbf", Align::Left, 500, 170); text(ctx, a, X + 222, y, 19, CREAM, Align::Center, 700); text(ctx, b, X + 294, y, 19, CREAM, Align::Center, 700); };
    row(T("Torpedoes fired", "Torpedos"), std::to_string(shots[0]), std::to_string(shots[1])); row(T("Hits", "Treffer"), std::to_string(hits[0]), std::to_string(hits[1])); row(T("Pings", "Pings"), std::to_string(pings[0]), std::to_string(pings[1]));
    char b[160]; std::string n; std::snprintf(b, sizeof b, T("Closest at %s: %.1f km apart", "Am nächsten um %s: %.1f km entfernt"), clockText(nearT).c_str(), near_); n = b; if (!english) { size_t q = n.find('.'); if (q != std::string::npos) n[q] = ','; }
    text(ctx, n, X + 18, y + 46, 17, "#c9cdbf", Align::Left, 500, 300);
    y += 84; ctx.strokeStyle(rgba(242, 169, 59, 0.3f)); ctx.lineWidth(1); ctx.beginPath(); ctx.moveTo(X + 18, y); ctx.lineTo(X + PWID - 18, y); ctx.stroke();
    auto key = [&](int k, const char* s) { y += 24; float x = X + 36; ctx.strokeStyle(CREAM); ctx.fillStyle(CREAM); ctx.lineWidth(2);
      if (k == 0) { ctx.beginPath(); ctx.moveTo(x - 16, y); ctx.lineTo(x + 16, y); ctx.stroke(); } if (k == 1) Paper::dashes(ctx, x - 16, y, x + 16, y, 6, 4); if (k == 2) { ctx.beginPath(); ctx.arc(x, y, 5, 0, U::TAU); ctx.stroke(); } if (k == 3) { ctx.lineWidth(1.1); Paper::dashes(ctx, x - 16, y + 5, x + 16, y - 5, 7, 4); }
      if (k == 4) { ctx.fillStyle(rgba(230, 96, 40, 1)); ctx.beginPath(); for (int i = 0; i < 12; i++) { float a = i * U::TAU / 12, r = i % 2 ? 4.5f : 10; if (i) ctx.lineTo(x + std::cos(a) * r, y + std::sin(a) * r); else ctx.moveTo(x + r, y); } ctx.closePath(); ctx.fill(); }
      if (k == 5) { ctx.lineWidth(1.4); for (int r = 0; r < 3; r++) { ctx.beginPath(); ctx.arc(x, y, 2 + r * 3, 0, U::TAU); ctx.stroke(); } }
      if (k == 6) freighter(ctx, x, y, 90, css("#5aa7a2"));
      if (k == 7) whale(ctx, x + 2, y, 90, css("#8f9fe0"));
      text(ctx, s, X + 66, y, 16, "#c9cdbf", Align::Left, 500, 250); };
    y -= 4; key(0, T("above the layer", "über der Schicht")); key(1, T("below the layer", "unter der Schicht")); key(2, "Ping"); key(3, T("torpedo", "Torpedo")); key(4, T("hit", "Treffer")); key(5, T("decoy", "Köder")); key(6, T("freighter", "Frachter")); key(7, T("whale", "Wal"));
    button(ctx, 3, X, 520, PWID, 46, T("WATCH AGAIN", "NOCHMAL ANSEHEN"), NORMAL, true, 18);
    button(ctx, 1, X, 578, PWID, 60, T("NEW BATTLE", "NEUES GEFECHT"), PRIMARY, true, 24);
    button(ctx, 2, X, 650, PWID, 46, T("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 18);
  }
};
}  // namespace
void initDebrief() { registerState("debrief", new Debrief); }
}  // namespace CB
