// NOTHING ON TONIGHT, channel 1: close of transmission. A test card, every other programme at once, and the hen that has been sitting on the sofa all night
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { ANNOUNCER = 1, CHICK, EGG, PEEK, BOSS, BEETLE };
struct Spot { float x, y, s, depth; }; const Spot SPOT[6] = {{1440, 556, 0.64f, 300}, {1170, 552, 0.60f, 300}, {1700, 552, 0.60f, 300}, {690, 700, 0.66f, 310}, {1925, 232, 0.26f, 200}, {2330, 606, 0.52f, 210}};
const char* const BARS[8] = {"#f2f2ec", "#e8d820", "#20c8d8", "#28b838", "#c83cc0", "#d02c28", "#2c38c0", "#141418"}; const int STEP[8] = {12, 10, 9, 7, 5, 4, 2, 0};

struct Finale : Show {
  float zapT = 0, chickT = 0, peekT = 0, setCam = 0, bar[8] = {}, barV[8] = {}, fx_ = 0, beam = 0, title = 0; int phase = 0, next = 0, order[7] = {}, effect = -1, zaps = 0, fallen = 0, beetles = 0; bool asleep = false, told[4] = {};
  Finale() : Show(FINALE, "finale") {}
  void begin() override {
    zapT = 0; chickT = 3; peekT = 4; fx_ = beam = title = 0; phase = next = zaps = fallen = beetles = 0; effect = -1; asleep = false; ahead("sofa"); for (bool& b : told) b = false; for (int i = 0; i < 8; i++) bar[i] = barV[i] = 0; for (int i = 0; i < 7; i++) order[i] = i; for (int i = 6; i > 0; i--) std::swap(order[i], order[U::randi(0, i)]); ahead(WALL[order[0]]); henAt = 9; cam = 800;
    Act& a = add(ANNOUNCER, cam + 640, 556, 0.46f); a.depth = 100; say("ann_intro", 5);
  }
  std::vector<std::string> script() override { return {T("Go to bed! The pillow misses you!", "Gehen Sie ins Bett! Das Kissen vermisst Sie!"), T("This disturbance is sponsored by a hen.", "Diese Störung wird Ihnen präsentiert von einem Huhn."), T("Good night, good morning, whatever.", "Gute Nacht, guten Morgen, was auch immer.")}; }
  const char* silentCard() override { return T("Meanwhile, on your own sofa …", "Unterdessen, auf Ihrem eigenen Sofa …"); }
  float loudness() override { return phase > 0 && left > 0 && !asleep ? 1.f : 0.f; }
  bool steers() const override { return phase > 0; }
  int style() const override { return phase == 1 && guest ? guest->style() : effect == 1 ? (int)FLIP : effect == 3 ? (int)TILES : 0; }
  float gun() override { return phase == 1 && guest ? guest->gun() : 1; }
  Act* boss() { for (auto& a : acts) if (a.kind == BOSS) return &a; return nullptr; }
  void zap() {                                                // the next programme, whether anybody wants it or not
    if (guest) guest->leave(); guest = shows[order[next++ % 7]]; cam = U::rand(400, WORLD - W - 400); guest->visit(this, U::rand(30, 66)); setCam = cam = guest->cam; tidy(); ahead(WALL[order[next % 7]]); opening = 0.45f; zapT = 5.8f; title = 1.6f; A::sfx("switch", 0.7f, 0, 1.5f); zaps++; if (zaps == 7) note("all seven programmes at once", "alle sieben Sendungen auf einmal"); if (zaps == 2 && !told[0]) { told[0] = true; say("ann_set", 3); }
  }
  void sofa() { if (guest) { guest->leave(); guest = nullptr; } phase = 2; opening = 0.6f; A::sfx("switch", 1); cam = 800; drift = 0; for (auto& a : acts) if (a.kind != BEETLE) a.dead = true; Act& b = add(BOSS, SPOT[0].x, SPOT[0].y, SPOT[0].s); b.hp = 14 - std::min(6, luggage.hens); b.depth = SPOT[0].depth; b.wait = 1.8f; say("ann_sofa", 5); note("your own living room, from the other side", "Ihr eigenes Wohnzimmer, von der anderen Seite"); }
  void plan(float dt) override {
    beam = std::max(0.f, beam - dt); title = std::max(0.f, title - dt); if (effect >= 0 && (fx_ -= dt) <= 0) effect = -1; for (int i = 0; i < 8; i++) if (bar[i] > 0) { barV[i] += 1300 * dt; bar[i] += barV[i] * dt; } if (over > 0) return;
    if (phase == 0) { cam = 800; if (left < 78) { phase = 1; for (auto& a : acts) if (a.kind == ANNOUNCER) a.dead = true; say("ann_feathers", 5); zap(); } }
    if (phase == 1) { if (guest) { cam = U::clamp(cam + guest->cam - setCam, 0, WORLD - W); setCam = guest->cam = cam; } if (left < 34.5f) sofa(); else if ((zapT -= dt) <= 0) zap(); }
    if (phase == 0) return;
    if ((chickT -= dt) <= 0 && !asleep) { chickT = U::rand(1.3f, 2.6f) * (phase == 2 ? 1.2f : 1); int dir = U::random() < 0.5f ? 1 : -1; Act& c = add(CHICK, dir > 0 ? cam - 90 : cam + W + 90, U::rand(640, 712), U::rand(0.15f, 0.28f)); c.dir = dir; c.depth = 860; c.wait = U::rand(0.7f, 2.2f); }
    if (phase == 1 && (peekT -= dt) <= 0) { peekT = U::rand(4, 6.5f); Act& p = add(PEEK, 0, U::rand(210, 430), 0.62f); p.dir = U::random() < 0.5f ? 1 : -1; p.depth = 2400; fx("cluck", 0.5f); }
    const float when[2] = {64, 44}; if (beetles < 2 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 704, 0.15f); b.dir = dir; b.type = U::randi(0, 3); b.depth = 861; }
  }
  void egg(float x, float y) { Act& e = add(EGG, x, y, 0.05f); e.vx = (cam + W / 2 + U::rand(-420, 420) - x) / 1.25f; e.vy = (U::rand(170, 480) - y) / 1.25f; e.spin = U::rand(-9, 9); e.depth = 899; fx("whoosh", 0.6f, x, 1.3f); }
  void hop(Act& a) { int k; do k = U::randi(0, 5); while (std::fabs(SPOT[k].x - a.x) < 20); a.type = k; a.x = SPOT[k].x; a.y = SPOT[k].y; a.s = SPOT[k].s; a.depth = SPOT[k].depth; a.st = 0; a.t = 0; a.rot = 0; a.wait = U::rand(1.1f, 1.9f); if (!seen(a.x, -80)) fx("cluck", 0.7f, a.x, 1.1f); }
  void feathers(float x, float y, int n) { burst(x, y, n, 3, rgba(176, 88, 40, 1), 420, 200); burst(x, y, n / 3, 3, rgba(236, 206, 170, 1), 360, 200); }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1100 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420) a.dead = true; return; }
    a.wait -= dt;
    switch (a.kind) {
      case ANNOUNCER: if (a.st == 0 && a.age > 11) { a.st = 1; fx("snore", 0.6f, a.x, 1.5f); } break;
      case CHICK: a.x += a.dir * 240 * dt; if (std::fmod(a.t, 0.9f) < dt && seen(a.x)) fx("chirp", 0.4f, a.x, U::rand(0.9f, 1.2f)); if (a.wait <= 0 && !a.a) { a.a = 1; if (seen(a.x, -60) && U::random() < 0.45f) egg(a.x, a.y - 90 * a.s * 3); } if (!seen(a.x, 260)) a.dead = true; break;
      case PEEK: { float u = U::clamp(a.age / 0.35f, 0, 1) * U::clamp((2.7f - a.age) / 0.35f, 0, 1); a.x = cam + (a.dir > 0 ? W - 88 + 200 * (1 - u) : 88 - 200 * (1 - u)); if (a.age > 1.2f && !a.a) { a.a = 1; egg(a.x - a.dir * 90, a.y); } if (a.age > 2.7f) a.dead = true; break; }
      case EGG: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.08f + 0.6f * a.t); a.rot += a.spin * dt; if (a.t > 1.25f) { a.dead = true; fx("splat", 1, a.x, 1.1f); splat(a.x - cam, a.y, 0); note("breakfast on the screen", "Frühstück auf dem Bildschirm"); } break;
      case BOSS:
        if (asleep) break;
        if (a.st == 0) { if (a.wait <= 0) { a.st = 1; a.t = 0; beam = 0.35f; fx("zap", 1, a.x, 0.55f); int e = U::randi(0, 4); if (e == 4) { a.st = 3; break; } if (e == 0) { shells = 0; pops.push_back({cam + W / 2, 330, 0, T("BATTERIES GONE!", "BATTERIEN WEG!"), "#ffb08a", 50}); } else { effect = e; fx_ = e == 1 ? 3.f : 2.6f; if (e == 2) { opening = 0.7f; effect = -1; A::sfx("switch", 0.8f, 0, 1.3f); } } if (e == 1) note("a hen that turns the world upside down", "ein Huhn, das die Welt auf den Kopf stellt"); } }
        else if (a.st == 1) { if (std::fabs(a.t - 0.5f) < dt * 0.51f) { fx("cluck", 1, a.x, 0.9f); egg(a.x, a.y - 300 * a.s); } if (a.t > 1.2f) hop(a); }
        else if (a.st == 2) { if (a.t > 0.55f) { hop(a); if (a.hp <= (14 - std::min(6, luggage.hens)) / 2 && !told[2]) { told[2] = true; a.st = 3; } } }   // at half time she loses her temper
        else if (a.st == 3) { if (a.t > 0.8f) { a.st = 4; a.t = 0; a.depth = 900; fx("squawk", 1, a.x, 0.7f); } }
        else if (a.st == 4) { a.s += dt * (0.7f + 1.5f * a.t); a.x += (cam + W / 2 - a.x) * 2.2f * dt; a.y += (760 - a.y) * 1.8f * dt; if (a.t > 1.15f) { smash(U::rand(380, 900), U::rand(220, 420)); fx("glass", 1, a.x); shake = 1.2f; feathers(a.x, 360, 40); pops.push_back({cam + W / 2, 320, 0, T("SQUAWK!", "GAAACK!"), "#ffffff", 84}); note("a hen in your face", "ein Huhn im Gesicht"); hop(a); } }
        break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = false; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case ANNOUNCER: p.img = a.st ? "ann_sleep" : "ann"; break;
      case CHICK: p.img = "chick"; p.flip = a.dir < 0; if (a.st != 9) { p.dy = -14 * std::fabs(std::sin(a.t * 15)); p.rot = 0.07f * std::sin(a.t * 15); } break;
      case EGG: p.stand = false; p.img = "egg"; break;
      case PEEK: p.stand = false; p.img = "hen_peek"; p.flip = a.dir < 0; p.rot = a.dir * 0.05f * std::sin(a.age * 3); break;
      case BOSS: if (asleep) { p.img = "hen_sleep"; p.dy = -2 * std::sin(a.age * 2); break; } p.img = a.st == 0 ? "hen" : a.st == 1 ? "hen_laugh" : a.st == 2 ? "hen_hit" : a.st == 3 ? "hen_rage" : "hen_fly"; if (a.st == 0 && a.t < 0.25f) { p.sx = 1.0001f; p.sy = U::backOut(a.t / 0.25f); if (p.sy < 0.05f) p.sy = 0.05f; } if (a.st == 1) { p.dy = -9 * std::fabs(std::sin(a.t * 16)); } if (a.st == 2) p.rot = 0.15f * std::sin(a.t * 26); if (a.st == 3) { p.rot = 0.05f * std::sin(a.t * 46); } if (a.st == 4) p.rot = 0.06f * std::sin(a.t * 22) + 0.0001f; break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st != 9 && !(a.kind == BOSS && (asleep || a.st == 2 || (a.st == 0 && a.t < 0.15f))) && !(a.kind == ANNOUNCER && a.st); }
  void out(Act& a, float up) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-110, 110); a.spin = U::rand(2, 6) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case ANNOUNCER: points(a.x, y - 60, 30); a.st = 1; fx("snore", 0.8f, a.x, 1.5f); note("an announcer, off duty", "eine Ansagerin im Feierabend"); return;
      case CHICK: points(a.x, y - 30, 16); fx("chirp", 1, a.x, 1.5f); burst(x, y, 12, 3, rgba(255, 220, 80, 1), 260); burst(x, y, 6, 3, rgba(250, 246, 236, 1), 300); out(a, 520); return;
      case EGG: points(a.x, y - 30, 22); fx("splat", 0.8f, a.x, 1.5f); burst(x, y, 14, 0, rgba(255, 200, 40, 1), 320); burst(x, y, 10, 3, rgba(250, 248, 240, 1), 320); a.dead = true; return;
      case PEEK: points(a.x - a.dir * 60, y - 30, 40, "#ffd0a0"); luggage.hens++; feathers(x, y, 24); fx("squawk", 0.9f, a.x); a.dead = true; note("the hen, caught in the act", "das Huhn, auf frischer Tat ertappt"); return;
      case BOSS: {
        const double v = a.st == 4 ? 60 : a.st == 3 ? 40 : 30; points(a.x + U::rand(-70, 70), y - 40, v, "#ffd0a0"); a.hp--; feathers(x, y, 26); fx("squawk", 0.9f, a.x, U::rand(0.9f, 1.15f)); shake = std::max(shake, 0.4f); if (a.hp > 0) { if (a.st == 4) { a.s = SPOT[0].s; a.y = 560; } a.st = 2; a.t = 0; return; }
        float ax = a.x, ay = a.y; points(ax, ay - 300, 300 + 10 * std::floor(left), "#ffd0ff"); asleep = true; a.x = SPOT[0].x; a.y = SPOT[0].y + 4; a.s = 0.66f; a.depth = 300; a.rot = 0; a.st = 0; a.t = 1; feathers(ax, ay - 160, 70); shake = 1.6f; fx("crash", 0.6f, ax, 1.5f); cam = 800; effect = -1; say("ann_off", 6); note("a hen, sent to bed", "ein Huhn, ins Bett geschickt"); left = std::min(left, 3.2f); return; }
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  static float barX(int i) { return 392 + i * 62; }
  bool scenery(float x, float y) override {
    if (phase == 1) return guest && guest->fire(x - cam, y); if (phase != 0) return false; float sx = x - cam;
    for (int i = 0; i < 8; i++) if (bar[i] <= 0 && sx > barX(i) && sx < barX(i) + 62 && y > 150 && y < 296) { bar[i] = 0.1f; barV[i] = 20; points(x, y - 30, 12); A::sfx("note_hi", power == MUTE ? 0 : 0.9f, 0, std::pow(2.f, (STEP[i] - 3) / 12.f)); if (++fallen == 8) { points(x, 250, 80, "#9fe8ff"); note("a test card without colours", "ein Testbild ohne Farben"); } return true; }
    return false;
  }
  void finish() override { if (Act* b = boss()) if (!asleep) { b->st = 1; b->t = 0; } say("ann_end", 9); }
  void hud(Canvas& c) override {
    if (phase == 1 && guest && title > 0) { const Programme& p = GUIDE[guest->ch]; std::string s = std::to_string(p.number) + "  " + (english ? p.osdEn : p.osdDe); c.globalAlpha(std::min(1.f, title * 2)); hand(c, s, W / 2 + 3, 133, 66, "#00200a", Align::Center, 900); hand(c, s, W / 2, 130, 66, SCREEN, Align::Center, 900); c.globalAlpha(1); }
    if (phase == 2 && !asleep) if (Act* b = boss()) { int full = 14 - std::min(6, luggage.hens); (void)full; for (int i = 0; i < b->hp; i++) { c.fillStyle("#00000080"); c.beginPath(); c.ellipse(528 + i * 19, 70, 9, 11, 0, 0, U::TAU); c.fill(); c.fillStyle("#ffe9c8"); c.beginPath(); c.ellipse(528 + i * 19, 69, 6.5, 8.5, 0, 0, U::TAU); c.fill(); } }
  }
  void behind(Canvas& c) override {
    const double q = c.scale(); if (phase == 1 && guest) { guest->world(c); return; }
    if (phase == 2) { c.drawImage(pic("sofa", "world"), -std::round(cam * q) / q, 0, WORLD, H); float f = 0.07f + 0.05f * std::sin(now * 7.3f) + 0.03f * std::sin(now * 17); c.comp(Comp::Lighter); c.fillStyle(rgba(120, 150, 255, f)); c.fillRect(-20, -20, W + 40, H + 40); c.comp(Comp::SourceOver); return; }
    c.fillStyle("#74787c"); c.fillRect(-20, -20, W + 40, H + 40); c.fillStyle("#d8dce0"); for (int i = 0; i <= 20; i++) c.fillRect(i * 64 - 1, 0, 3, H); for (int i = 0; i <= 11; i++) c.fillRect(0, i * 64 + 7, W, 3);
    for (int i = 0; i < 20; i++) { c.fillStyle(i & 1 ? "#101014" : "#f0f0ec"); c.fillRect(i * 64, 0, 64, 10); c.fillRect(i * 64, H - 10, 64, 10); }
    c.fillStyle("#9a9ea2"); c.beginPath(); c.arc(640, 360, 300, 0, U::TAU); c.fill(); c.strokeStyle("#f4f4f0"); c.lineWidth(5); c.stroke();
    c.fillStyle("#101014"); c.fillRect(440, 86, 400, 54); label(c, T("NOTHING ON TONIGHT", "HEUTE LÄUFT NICHTS"), 640, 114, 27, "#f0f0ec", Align::Center, 370);
    c.fillStyle("#24262a"); c.fillRect(392, 150, 496, 146); for (int i = 0; i < 8; i++) { if (bar[i] > 0) continue; c.fillStyle(BARS[i]); c.fillRect(barX(i), 150, 62.5, 146); }
    c.fillStyle("#3a4048"); c.fillRect(372, 306, 536, 250); for (int i = 0; i < 8; i++) { int v = 20 + i * 31; c.fillStyle(rgba(v, v, v, 1)); c.fillRect(barX(i), 566, 62.5, 44); }
    int s = (int)now % 60; char b[16]; std::snprintf(b, sizeof b, "4:59:%02d", std::min(59, 44 + s)); hand(c, b, 640, 632, 34, "#101014", Align::Center);
  }
  void front(Canvas& c) override {
    if (phase == 0) for (int i = 0; i < 8; i++) if (bar[i] > 0 && bar[i] < 800) { c.save(); c.translate(barX(i) + 31, 223 + bar[i]); c.rotate(bar[i] * 0.0022f * (i & 1 ? 1 : -1)); c.fillStyle(BARS[i]); c.fillRect(-31, -73, 62, 146); c.restore(); }
    if (beam > 0) if (Act* b = boss()) { float x = b->x - cam - 60 * b->s, y = b->y - 200 * b->s, u = beam / 0.35f; c.comp(Comp::Lighter); c.fillStyle(radial(x, y, 2, x, y, 420 * (1.4f - u)).stop(0, rgba(255, 90, 70, 0.9f * u)).stop(0.3, rgba(255, 60, 40, 0.35f * u)).stop(1, rgba(255, 40, 30, 0))); c.fillRect(-20, -20, W + 40, H + 40); c.comp(Comp::SourceOver); }
    if (over > 2.7f) {                                        // the picture falls together into a line, and the line into a dot
      float u = U::clamp((over - 2.7f) / 0.35f, 0, 1), v = U::clamp((over - 3.05f) / 0.5f, 0, 1), w = U::clamp((over - 3.55f) / 1.1f, 0, 1), h = (1 - u) * H * 0.5f; c.fillStyle("#000"); c.fillRect(-20, -20, W + 40, H / 2 - h + 20); c.fillRect(-20, H / 2 + h, W + 40, H / 2 - h + 20); float lw = W * 0.5f * (1 - v) + 3; if (u >= 0.5f && w < 1) { c.fillStyle(rgba(235, 245, 255, (1 - w) * std::min(1.f, u * 1.5f))); c.beginPath(); c.roundRect(W / 2 - lw, H / 2 - 3, lw * 2, 6, 3); c.fill(); c.fillStyle(radial(W / 2, H / 2, 0, W / 2, H / 2, 46).stop(0, rgba(220, 235, 255, 0.8f * (1 - w) * v)).stop(1, rgba(160, 200, 255, 0))); c.fillRect(W / 2 - 46, H / 2 - 46, 92, 92); } }
  }
};
}  // namespace
Show* makeFinale() { return new Finale; }
}  // namespace NT
