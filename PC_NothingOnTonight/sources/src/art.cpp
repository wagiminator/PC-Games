// NOTHING ON TONIGHT, channel 13: an arts programme. Empty canvas, full buckets, statues that only keep still while one is looking
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { FRAME = 1, STATUE, ARM, CRITIC, CLEANER, GUARD, PUTTO, RUNNER, VASE, BUCKET, EXHIBIT, NOBLE, BEETLE, HEART };
const float FLOOR = 684, CX0 = 1190, CX1 = 1690, CY0 = 205, CY1 = 543; const float HANG[4] = {353, 860, 2025, 2527}; const char* const PAINTING[7] = {"", "f_pop", "f_dots", "f_sketch", "f_tiles", "f_neon", "f_flip"};
const int COL[3][3] = {{214, 34, 30}, {30, 84, 206}, {246, 190, 30}}; const char* const RUN[5] = {"pear", "grapes", "lobster", "lady", "rider"}; const char* const PRODUCT[12] = {"p_duck", "p_blender", "p_vac", "p_knives", "p_banana", "p_fish", "p_gnome", "p_hair", "p_cactus", "p_broom", "p_toast", "p_bike"};
struct Blot { float x, y, r; int c, seed; float age; };

struct Gallery : Show {
  std::vector<Blot> blots; float styleT = 0, runT = 0, puttoT = 0, cleanT = 0, soldT = 0, lastBlot = 0; int look_ = 0, colour = 0, beetles = 0, sales = 0, used = 0, runs = 0; bool noble = false, told[7] = {};
  Gallery() : Show(ART, "art") {}
  void begin() override {
    blots.clear(); styleT = soldT = lastBlot = 0; runT = 4; puttoT = 9; cleanT = 11; look_ = OIL; colour = U::randi(0, 2); beetles = sales = used = runs = 0; noble = false; for (bool& b : told) b = false; cam = 800;
    int o = U::randi(0, 5); for (int i = 0; i < 4; i++) { Act& f = add(FRAME, HANG[i], 405, 0.46f); f.type = 1 + (o + i) % 6; f.depth = 50; }
    for (float x : {640.f, 1830.f, 2290.f}) { Act& s = add(STATUE, x, FLOOR - 26, 0.42f); s.type = U::randi(0, 2); s.dir = U::random() < 0.5f ? 1 : -1; s.depth = 640 + x * 0.001f; s.hp = 2; }
    Act& c = add(CRITIC, 1080, FLOOR, 0.47f); c.depth = 690; Act& g = add(GUARD, 2660, FLOOR + 6, 0.43f); g.depth = 692; for (int i = 0; i < 4; i++) { Act& v = add(VASE, 150 + i * 72, FLOOR - 6, 0.30f); v.depth = 660 + i; }
    for (int i = 0; i < 3; i++) { Act& b = add(BUCKET, 1220 + i * 205, FLOOR + 8, 0.24f); b.type = i; b.depth = 700; }
    std::vector<int> g2 = luggage.goods; if (g2.empty() || host) g2 = {BANANA, 10, 6}; static const float ex[3] = {1000, 2160, 500}; for (size_t i = 0; i < 3 && i < g2.size(); i++) { Act& e = add(EXHIBIT, ex[i], FLOOR - 96, 0.22f); e.type = i == 0 ? (int)BANANA : g2[i]; e.depth = 650; }
    say("cri_intro", 3);
  }
  enum { BANANA = 4 };
  std::vector<std::string> script() override { return {T("The artist has clearly suffered, and so has the carpet.", "Der Künstler hat offensichtlich gelitten, und der Teppich auch."), T("What we see here is nothing, but very expensive nothing.", "Was wir hier sehen, ist nichts, aber sehr teures Nichts."), T("The emptiness between the nails asks us for money.", "Die Leere zwischen den Nägeln bittet uns um Geld.")}; }
  const char* silentCard() override { return T("The critic explains the picture. The picture does not agree.", "Der Kritiker erklärt das Bild. Das Bild ist anderer Meinung."); }
  float loudness() override { return noble && left > 0 ? 1.f : 0.f; }
  int style() const override { return look_; }
  Act* who(int kind) { for (auto& a : acts) if (a.kind == kind) return &a; return nullptr; }
  void newStyle(int s, float t) { look_ = s; styleT = t; fx("gong", 0.45f, -1e9f, 1.2f + 0.12f * s); }
  void plan(float dt) override {
    if (styleT > 0 && (styleT -= dt) <= 0) look_ = OIL; soldT = std::max(0.f, soldT - dt); lastBlot += dt; for (auto& b : blots) b.age += dt; if (over > 0) return;
    if ((runT -= dt) <= 0) { runT = rush() ? U::rand(0.5f, 1.1f) : U::rand(2.2f, 3.6f); int dir = U::random() < 0.5f ? 1 : -1, t = runs++ % 5; Act& r = add(RUNNER, dir > 0 ? cam - 160 : cam + W + 160, FLOOR + U::rand(-4, 26), (t > 2 ? 0.34f : 0.21f) * U::rand(0.8f, 1.15f)); r.type = t; r.dir = dir; r.depth = 694 + U::rand(6); }
    if ((puttoT -= dt) <= 0) { puttoT = rush() ? U::rand(1, 2) : U::rand(4, 7); int dir = U::random() < 0.5f ? 1 : -1; Act& p = add(PUTTO, dir > 0 ? cam - 120 : cam + W + 120, U::rand(110, 300), U::rand(0.13f, 0.22f)); p.dir = dir; p.depth = 760; p.wait = U::rand(1.4f, 2.6f); }
    if ((cleanT -= dt) <= 0 && !who(CLEANER)) { cleanT = U::rand(15, 19); int dir = cam + W / 2 > 1440 ? 1 : -1; Act& c = add(CLEANER, dir > 0 ? 900 : 2000, FLOOR + 2, 0.48f); c.dir = dir; c.depth = 696; }
    const float when[3] = {71, 49, 30}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 704, 0.14f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 705; }
    if (!noble && left < 26) { noble = true; Act& n = add(NOBLE, cam + W / 2 > 1440 ? cam - 260 : cam + W + 260, FLOOR + 24, 0.96f); n.hp = 9; n.depth = 720; say("cri_master", 5); note("a masterpiece on the run", "ein Meisterwerk auf der Flucht"); }
  }
  void paintAt(float x, float y, float r) {
    blots.push_back({x, y, r, colour, U::randi(0, 9999), 0}); if (blots.size() > 70) blots.erase(blots.begin()); used |= 1 << colour; lastBlot = 0; fx("splat", 0.6f, x, U::rand(0.9f, 1.3f)); burst(x, y, 6, 0, rgba(COL[colour][0], COL[colour][1], COL[colour][2], 1), 260);
    if (Act* c = who(CRITIC)) if (c->st == 0) { c->st = 1; c->t = 0; } if (!told[0]) { told[0] = true; say("cri_blot", 3); }
    if (blots.size() >= 14 && used == 7) { sales++; soldT = 2.6f; points(1440, 360, 150, "#a8ffb0"); fx("cash", 1, 1440); fx("applause", 0.8f); pops.push_back({1440, 250, 0, T("SOLD!", "VERKAUFT!"), "#a8ffb0", 70}); say("cri_four", 4); note("a painting for four million", "ein Gemälde für vier Millionen"); blots.clear(); used = 0; }
  }
  void wet(float x, float r) { if (Act* c = who(CRITIC)) if (std::fabs(c->x - x) < r && c->st != 2) { c->st = 2; c->t = 0; points(c->x, 420, 25, "#a8ffb0"); say("cri_part", 3); note("a critic who is part of the work", "ein Kritiker als Teil des Werks"); } }
  void out(Act& a, float up = 460) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-90, 90); a.spin = U::rand(1.5f, 4) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1100 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420) a.dead = true; return; }
    a.wait -= dt;
    switch (a.kind) {
      case FRAME: if (a.st == 1) { if (a.t > 0.35f && !a.a) { a.a = 1; a.type = 1 + a.type % 6; } if (a.t > 0.7f) { a.st = 0; a.a = 0; } } break;
      case STATUE:                                            // moves, but only while nobody is looking
        if (a.st == 0) { if (!seen(a.x, 120)) { if (a.a < 1) { a.a = 1; a.wait = 0.4f; } if (a.wait <= 0) { a.wait = U::rand(0.8f, 2); a.type = U::randi(0, 2); a.dir = U::random() < 0.5f ? 1 : -1; a.x = U::clamp(a.x + U::rand(-260, 260), 520, 2400); if (a.x > 1120 && a.x < 1760) a.x = a.x < 1440 ? 1110 : 1770; a.mult++; } } else if (a.a > 0) { a.a = 0; if (a.mult && !told[1] && seen(a.x, -200)) { told[1] = true; say("cri_move", 2); note("a statue that moves when nobody looks", "eine Statue, die sich heimlich bewegt"); } } }
        else if (a.st == 1 && a.t > 1.4f) { a.st = 2; a.t = 0; a.dir = a.x < cam + W / 2 ? -1 : 1; }
        else if (a.st == 2) { a.x += a.dir * 300 * dt; if (!seen(a.x, 260)) { a.st = 0; a.hp = 2; a.a = 1; a.type = U::randi(0, 2); } }
        break;
      case ARM: a.vy += 900 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > FLOOR) { a.y = FLOOR; a.vy *= -0.4f; a.vx *= 0.6f; a.spin *= 0.5f; } if (a.t > 3) a.dead = true; break;
      case CRITIC: if (a.st == 0) { if (std::fmod(a.t, 5.f) > 2.6f) a.x += a.dir * 52 * dt; if (a.x < 960) a.dir = 1; if (a.x > 1860) a.dir = -1; } else if (a.t > (a.st == 1 ? 1.5f : 4)) { a.st = 0; a.t = 0; } break;
      case CLEANER: {
        if (a.st == 0) { a.x += a.dir * 130 * dt; if (std::fabs(a.x - (a.dir > 0 ? 1300 : 1600)) < 8) { a.st = 1; a.t = 0; say("cle_go", 2); } }
        else if (a.st == 1) { if (std::fmod(a.t, 0.32f) < dt && !blots.empty()) { blots.erase(blots.begin() + U::randi(0, (int)blots.size() - 1)); fx("wipe", 0.5f, a.x, U::rand(0.9f, 1.15f)); } if (a.t > 4) { a.st = 2; a.t = 0; if (!told[2]) { told[2] = true; say("cri_stop", 3); } note("a retrospective, wiped off", "eine Retrospektive, abgewischt"); } }
        else { a.x += a.dir * (a.st == 3 ? 330 : 150) * dt; if (!seen(a.x, 260) || a.x < -200 || a.x > WORLD + 200) a.dead = true; }
        break; }
      case GUARD: if (a.st == 1) { if (a.t < dt * 1.5f) fx("whistle", 0.7f, a.x); if (a.t > 2.6f) { a.st = 0; a.wait = 5; } } else if (std::fmod(a.age, 3.f) < dt && seen(a.x)) fx("snore", 0.35f, a.x); break;
      case PUTTO: a.x += a.dir * (a.wait > -0.5f && a.wait < 0.5f ? 40 : 190) * dt; a.y += std::sin(a.age * 3.4f) * 34 * dt; if (a.wait <= 0 && !a.a && seen(a.x, -60)) { a.a = 1; Act& h = add(HEART, a.x + a.dir * 70, a.y - 6, 0.06f); h.vx = (cam + W / 2 + U::rand(-300, 300) - h.x) / 1.1f; h.vy = (U::rand(200, 430) - h.y) / 1.1f; h.depth = 899; fx("arrow", 0.8f, a.x); } if (!seen(a.x, 300)) a.dead = true; break;
      case HEART: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.1f + 0.9f * a.t); if (a.t > 1.1f) { a.dead = true; fx("glass", 0.8f, a.x, 1.3f); smash(a.x - cam, a.y); pops.push_back({a.x, a.y - 60, 0, T("ZING!", "ZACK!"), "#ffb0c8", 56}); note("an arrow of love in the screen", "ein Liebespfeil in der Scheibe"); } break;
      case RUNNER: a.x += a.dir * (a.type == 2 ? 130 : a.type == 4 ? 210 : 250) * dt; if (a.type == 4 && std::fmod(a.t, 0.55f) < dt && seen(a.x)) fx("gallop", 0.25f, a.x, 1.3f); if (!seen(a.x, 300)) a.dead = true; break;
      case VASE: if (a.st == 1) { a.rot += a.dir * (1.2f + 4 * std::fabs(a.rot)) * dt; if (std::fabs(a.rot) > 1.1f) { float x = a.x, y = a.y; int d = a.dir; a.dead = true; fx("glass", 0.9f, x, 1.25f); points(x + d * 60, y - 60, 20 + 10 * a.mult); burst(x + d * 90, y - 30, 20, 3, rgba(230, 238, 250, 1), 340, 200); burst(x + d * 90, y - 30, 8, 3, rgba(50, 90, 180, 1), 300, 200); for (auto& o : acts) if (o.kind == VASE && !o.st && (o.x - x) * d > 0 && std::fabs(o.x - x) < 100) { o.st = 1; o.dir = d; o.rot = d * 0.06f; o.mult = a.mult + 1; if (o.mult == 3) note("four vases with one shot", "vier Vasen mit einem Schuss"); } } } break;
      case BUCKET: if (a.st == 1 && a.t > 1.2f) a.st = 0; break;
      case NOBLE: { float want = cam + W / 2 + 330 * std::sin(a.age * 0.6f), d = want - a.x; a.x += U::clamp(d, -190, 190) * dt * 1.1f; if (std::fmod(a.t, 0.5f) < dt && seen(a.x, 200)) { fx("stomp", 0.5f, a.x, 1.4f); shake = std::max(shake, 0.2f); } break; }
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = a.dir < 0; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case FRAME: p.flip = false; p.stand = false; p.img = PAINTING[a.type]; if (a.st == 1) { p.sx = std::max(0.03f, std::fabs(std::cos(a.t / 0.7f * U::PI))); } break;
      case STATUE: { static const char* S[3] = {"st_throw", "st_sneak", "st_shy"}; p.img = a.st == 0 ? S[a.type] : a.st == 9 ? "st_arm" : "st_arm"; if (a.st == 0 && a.hp < 2) p.img = "st_arm"; if (a.st == 1) p.rot = 0.05f * std::sin(a.t * 30); if (a.st == 2) { p.img = "st_shy"; p.dy = -12 * std::fabs(std::sin(a.t * 15)); p.rot = 0.08f * std::sin(a.t * 15); } break; }
      case ARM: p.stand = false; p.img = "st_hand"; break;
      case CRITIC: p.img = a.st == 0 ? "cri" : a.st == 1 ? "cri_joy" : "cri_wet"; if (a.st == 1) p.dy = -14 * std::fabs(std::sin(a.t * 9)); break;
      case CLEANER: p.img = a.st == 2 ? "cle_carry" : "cle"; p.flip = a.st == 1 ? a.x > 1440 : a.dir < 0; if (a.st == 1) p.rot = 0.06f * std::sin(a.t * 19); else p.dy = -5 * std::fabs(std::sin(a.t * 8)); break;
      case GUARD: p.flip = true; p.img = a.st == 1 ? "gua_up" : a.st == 9 ? "gua_up" : "gua_sleep"; if (!a.st) { p.dy = -1.5f * std::sin(a.age * 2); } break;
      case PUTTO: p.stand = false; p.img = a.st == 9 ? "putto_hit" : "putto"; if (a.st != 9) p.rot = 0.06f * std::sin(a.age * 9); break;
      case HEART: p.stand = false; p.img = "heart"; p.rot = 0.2f * std::sin(a.t * 12) + 0.001f; break;
      case RUNNER: p.img = RUN[a.type]; p.dy = -std::fabs(std::sin(a.t * (a.type == 4 ? 8 : 13))) * 13; p.rot = a.st == 9 ? a.rot : 0.07f * std::sin(a.t * 13); break;
      case VASE: p.flip = false; p.img = "vase"; break;
      case BUCKET: { static const char* B[3] = {"b_red", "b_blue", "b_yellow"}; p.flip = a.type == 2; p.img = B[a.type]; if (a.st == 1) { p.sx = 1 + 0.2f * (1.2f - a.t); p.sy = 1.0001f; } break; }
      case EXHIBIT: p.flip = false; p.img = PRODUCT[a.type]; break;
      case NOBLE: p.flip = false; p.img = a.hp <= 5 ? "noble_bad" : "noble"; if (a.st != 9) { p.dy = -12 * std::fabs(std::sin(a.t * U::PI / 0.5f)); p.rot = 0.05f * std::sin(a.t * U::PI / 0.5f) + (a.wait > 0 ? 0.06f * std::sin(a.age * 50) : 0); } break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st != 9 && a.kind != ARM && !(a.kind == FRAME && a.st) && !(a.kind == VASE && a.st) && !(a.kind == BUCKET && a.st); }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case FRAME: points(a.x, y - 30, 25, "#9fe8ff"); a.st = 1; a.t = 0; a.a = 0; fx("paper", 0.8f, a.x); newStyle(a.type, a.type == FLIP ? 7.f : 12.f); say("cri_style", 2); { static const char* NE[7] = {"", "a pop art period", "a period of dots", "a pencil period", "a mosaic period", "a neon period", "a headstand"}; static const char* ND[7] = {"", "eine Pop-Art-Phase", "eine Pünktchenphase", "eine Bleistiftphase", "eine Mosaikphase", "eine Neonphase", "ein Kopfstand"}; note(NE[look_], ND[look_]); } return;
      case STATUE: {
        if (a.st == 2) { points(a.x, y - 40, 35); fx("boing", 0.8f, a.x); luggage.statues += host ? 0 : 1; out(a, 520); return; }
        if (a.st == 1) { points(a.x, y - 40, 5); return; } points(a.x, y - 40, 20); a.hp = 1; a.st = 1; a.t = 0; fx("plonk", 0.5f, a.x, 1.9f); fx("glass", 0.35f, a.x, 0.7f); burst(x, y, 12, 3, rgba(236, 232, 222, 1), 260); float ax = a.x, ay = a.y; if (!told[3]) { told[3] = true; say("cri_arm", 3); } note("a statue, now genuinely antique", "eine Statue, jetzt wirklich antik"); Act& r = add(ARM, ax + 40, ay - 220, 0.56f); r.vy = -320; r.vx = U::rand(-160, 160); r.spin = U::rand(-7, 7); r.depth = 760; return; }
      case CRITIC: points(a.x, y - 40, 20); fx("splat", 0.9f, a.x); burst(x, y, 18, 0, rgba(COL[colour][0], COL[colour][1], COL[colour][2], 1), 320); if (a.st != 2) { a.st = 2; a.t = 0; say("cri_part", 2); } return;
      case CLEANER: points(a.x, y - 40, a.st == 1 ? 40 : 20); fx("splash", 0.9f, a.x); burst(x, y, 18, 4, rgba(190, 220, 240, 1), 320, 200); if (a.st != 3) say(U::random() < 0.5f ? "cle_mop" : "cle_kid", 3); a.st = 3; a.t = 0; return;
      case GUARD: points(a.x, y - 40, 15); if (a.st == 1) { out(a, 420); fx("yelp", 0.8f, a.x); note("a guard, off duty", "ein Wärter im Feierabend"); } else { a.st = 1; a.t = 0; } return;
      case PUTTO: points(a.x, y - 30, 30); fx("yelp", 0.7f, a.x, 1.9f); burst(x, y, 12, 3, rgba(250, 246, 236, 1), 240); out(a, 200); return;
      case HEART: points(a.x, y - 30, 25); fx("pop", 0.8f, a.x, 1.3f); burst(x, y, 16, 0, rgba(255, 120, 170, 1), 320); a.dead = true; return;
      case RUNNER: { static const int P[5] = {14, 14, 20, 22, 30}; points(a.x, y - 40, P[a.type]); fx(a.type < 3 ? "splat" : "yelp", 0.8f, a.x, a.type == 3 ? 1.6f : 1.1f); static const int C[5][3] = {{170, 200, 60}, {120, 60, 140}, {220, 60, 30}, {250, 248, 240}, {140, 90, 50}}; burst(x, y, 16, a.type == 3 ? 3 : 0, rgba(C[a.type][0], C[a.type][1], C[a.type][2], 1), 320); out(a, 520); if (a.type == 2) note("a still life that is not still", "ein Stillleben, das nicht stillhält"); return; }
      case VASE: points(a.x, y - 30, 10); a.st = 1; a.t = 0; a.mult = 0; a.dir = x < a.x ? 1 : -1; if (a.x < 190) a.dir = 1; a.rot = a.dir * 0.08f; fx("note_hi", 0.5f, a.x, 1.6f); return;
      case BUCKET: points(a.x, y - 30, 8); a.st = 1; a.t = 0; colour = a.type; fx("splash", 0.9f, a.x); burst(x, y, 26, 0, rgba(COL[colour][0], COL[colour][1], COL[colour][2], 1), 520, 420); { float bx = a.x; for (int i = 0; i < 2; i++) paintAt(U::clamp(bx + U::rand(-150, 150), CX0 + 40, CX1 - 40), U::rand(CY0 + 50, CY1 - 50), U::rand(36, 62)); wet(bx, 120); } return;
      case EXHIBIT: points(a.x, y - 30, 20); fx("applause", 0.4f, a.x); burst(x, y, 10, 3, rgba(255, 230, 120, 1), 260); if (a.type == BANANA) say("cri_slicer", 3); note("a product of everyday use, suddenly art", "ein Alltagsgegenstand, plötzlich Kunst"); out(a, 460); return;
      case NOBLE: a.hp--; a.wait = 0.4f; points(a.x + U::rand(-70, 70), y - 30, 30, "#ffd0ff"); fx("plonk", 0.9f, a.x, 0.8f + 0.06f * a.hp); burst(x, y, 12, 3, rgba(214, 170, 60, 1), 340); newStyle(a.hp > 0 ? 1 + (a.hp * 5) % 5 : (int)OIL, 2.2f); if (a.hp <= 0) { float ax = a.x, ay = a.y; points(ax, ay - 420, 250, "#ffd0ff"); out(a, 640); a.spin = 1.3f; fx("crash", 1, ax); shake = 1.4f; fx("applause", 1); } return;
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  void bang(float x, float y, bool hit) override { for (auto& a : acts) if (a.kind == GUARD && a.st == 0 && a.wait <= 0 && std::fabs(a.x - x) < 420) { a.st = 1; a.t = 0; } }
  bool scenery(float x, float y) override {
    if (x < CX0 || x > CX1 || y < CY0 || y > CY1) return false; int n = 0; for (int i = 0; i < 3; i++) n += (used | 1 << colour) >> i & 1; points(x, y - 30, 3 * n); paintAt(x, y, U::rand(24, 50)); if (Act* c = who(CRITIC)) if (std::fabs(c->x - x) < 60 && y > 480) wet(x, 60); return true;
  }
  void finish() override { say("cri_end", 9); }
  void hud(Canvas& c) override { std::string s = T("WORTH ", "WERT ") + std::string(viewers(blots.size() * (used == 7 ? 280 : 90))) + " €"; hand(c, s, 46, 82, 28, "#00200a", Align::Left, 420); hand(c, s, 44, 80, 28, "#ffe27a", Align::Left, 420); }
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q; c.drawImage(pic("gallery", "world"), x, 0, WORLD, H);
    if (CX1 > cam && CX0 < cam + W) { c.save(); c.clipRect(CX0 - cam, CY0, CX1 - CX0, CY1 - CY0);
      for (auto& b : blots) { float bx = b.x - cam, in = U::backOut(U::clamp(b.age / 0.14f, 0, 1)), r = b.r * in; BLRgba32 k = rgba(COL[b.c][0], COL[b.c][1], COL[b.c][2], 0.96f); c.fillStyle(k); c.beginPath(); c.arc(bx, b.y, r * 0.7f, 0, U::TAU); c.fill(); for (int i = 0; i < 11; i++) { float a = i * U::TAU / 11 + (float)U::hash(i, b.seed), l = r * (0.55f + 0.95f * (float)U::hash(i, b.seed + 3)), z = r * (0.07f + 0.17f * (float)U::hash(i, b.seed + 5)); c.beginPath(); c.ellipse(bx + std::cos(a) * l, b.y + std::sin(a) * l, z * 1.7f, z, a, 0, U::TAU); c.fill(); } for (int i = 0; i < 2; i++) { float dx = (i - 0.5f) * r * 0.7f; c.beginPath(); c.roundRect(bx + dx - 3, b.y, 6, r * 0.6f + std::min(b.age, 3.f) * 26 * (0.4f + (float)U::hash(i, b.seed + 9)), 3); c.fill(); } }
      c.restore(); }
    float tx = 1440 - cam; if (tx > -200 && tx < W + 200) { c.fillStyle("#8f6f2c"); c.beginPath(); c.roundRect(tx - 92, 556, 184, 34, 4); c.fill(); c.fillStyle("#e6c980"); c.beginPath(); c.roundRect(tx - 89, 559, 178, 28, 3); c.fill(); text(c, soldT > 0 ? T("SOLD", "VERKAUFT") : sales ? T("Untitled, no. ", "Ohne Titel, Nr. ") + std::to_string(sales + 1) : T("Untitled. Unpainted, too.", "Ohne Titel. Ohne Bild."), tx, 574, 17, soldT > 0 ? "#b01818" : "#3a2a10", Align::Center, 700, 170); }
    for (auto& a : acts) if (a.kind == EXHIBIT && a.st != 9 && seen(a.x, 100)) { float ex = a.x - cam; c.fillStyle(linear(ex - 52, 0, ex + 52, 0).stop(0, "#cfc8b8").stop(0.5, "#f4efe2").stop(1, "#a9a190")); c.fillRect(ex - 52, FLOOR - 98, 104, 104); c.fillStyle("#fbf8ee"); c.fillRect(ex - 57, FLOOR - 104, 114, 10); }
  }
};
}  // namespace
Show* makeArt() { return new Gallery; }
}  // namespace NT
