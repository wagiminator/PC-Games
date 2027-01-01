// NOTHING ON TONIGHT, channel 14: live from the moon. Every shot pushes the camera back, the sky hangs on a rope, and the moon is not amused
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { GROUND = 1, STAR, EARTH, JUMPER, GOLFER, FLAG, COW, ALIEN, ROVER, ROCKET, SATELLITE, LANDER, CHEESE, DRIFTER, EYE, FACE, BALL, CREW, SWEEPER, FAN, COSTUME, NEXTDOOR, BEETLE };
struct Lane { float y, s; int pts; }; const Lane LANE[4] = {{436, 0.14f, 20}, {496, 0.21f, 16}, {590, 0.31f, 12}, {688, 0.44f, 10}};

struct Lunar : Show {
  float spawn = 0, skyT = 0, alienT = 0, flash = 0, quake = 0, cowT = 0, eyeT = 0, landT = 0; int stars = 0, beetles = 0, n = 0, pokes = 0; bool down = false, face = false, told[6] = {}, crew = false;
  Lunar() : Show(MOON, "moon") {}
  float g(const Act& a) const { return (down ? 1000.f : 92.f) * (0.5f + 0.7f * a.s); }
  void begin() override {
    spawn = 1; skyT = 0; alienT = 8; flash = quake = 0; cowT = 12; eyeT = 0; landT = 17; stars = beetles = n = pokes = 0; down = face = crew = false; for (bool& b : told) b = false; cam = 800;
    Act& gr = add(GROUND, 1440, 0, 0.5f); gr.depth = 380; static const float sx[10] = {180, 470, 760, 1010, 1290, 1560, 1830, 2130, 2420, 2700}; for (int i = 0; i < 10; i++) { Act& s = add(STAR, sx[i] + U::rand(-40, 40), U::rand(70, 250), U::rand(0.17f, 0.25f)); s.depth = 100; s.t = U::rand(6); }
    Act& e = add(EARTH, 1960, 170, 0.30f); e.depth = 99; Act& f = add(FLAG, 1180, LANE[2].y, 0.35f); f.depth = LANE[2].y; Act& go = add(GOLFER, 1700, LANE[3].y - 10, 0.38f); go.depth = LANE[3].y - 10; go.wait = 3.5f; go.dir = -1; Act& c = add(COW, 620, LANE[1].y, 0.22f); c.depth = LANE[1].y; c.dir = 1;
    Act& ch = add(CHEESE, 2260, LANE[1].y + 20, 0.2f); ch.depth = LANE[1].y; jumper(2, 1480); jumper(1, 1050); int d = host ? 1 : std::min(4, luggage.grannies); for (int i = 0; i < d + (host ? 0 : std::min(3, luggage.statues)); i++) drifter(i < d ? 0 : 1, U::rand(300, 2600));
    say("com_step", 3);
  }
  std::vector<std::string> script() override { return {T("The cheese is further away than we were promised.", "Der Käse ist weiter weg, als man uns versprochen hat."), T("Please do not lean out of the universe.", "Bitte nicht aus dem Weltall lehnen."), T("Mission control, somebody has hung the stars too low.", "Bodenstation, jemand hat die Sterne zu tief gehängt.")}; }
  const char* silentCard() override { return T("In space nobody can hear the cow.", "Im Weltall hört niemand die Kuh."); }
  float loudness() override { return left > 0 && (face || (down && skyT < 12)) ? 1.f : 0.f; }
  void jumper(int lane, float x) { Act& a = add(JUMPER, x, LANE[lane].y, LANE[lane].s); a.mult = lane; a.dir = U::random() < 0.5f ? 1 : -1; a.vx = a.dir * U::rand(30, 90); a.vy = -U::rand(90, 190); a.depth = LANE[lane].y; }
  void drifter(int type, float x) { Act& a = add(DRIFTER, x, U::rand(120, 380), U::rand(0.13f, 0.24f)); a.type = type; a.vx = U::rand(14, 40) * (U::random() < 0.5f ? -1 : 1); a.vy = U::rand(-8, 8); a.spin = U::rand(-0.5f, 0.5f); a.depth = 300; a.mult = U::randi(0, 2); }
  void plan(float dt) override {
    flash = std::max(0.f, flash - dt * 2.5f); quake = std::max(0.f, quake - dt); if (down) skyT += dt; if (over > 0) return;
    if (!down && (stars >= 7 || left < 52)) curtain();
    if (down && !crew && skyT > 1.3f) { crew = true; say("dir_cut", 5); float e = cam + W / 2; for (int i = 0; i < 4; i++) { bool right = i & 1; Act& a = add(i == 2 ? SWEEPER : i == 3 ? FAN : CREW, right ? cam + W + 150 + i * 40 : cam - 150 - i * 40, LANE[2].y + 30 * (i % 3) - 20, i == 3 ? 0.32f : 0.36f); a.type = i; a.wait = e + (right ? 1 : -1) * (150 + i * 90); a.depth = a.y; } }
    if (down && crew && skyT > 7 && !told[3]) { told[3] = true; say("dir_grav", 3); }
    int men = 0, drift_ = 0; for (auto& a : acts) { if (a.kind == JUMPER && a.st == 0) men++; if (a.kind == DRIFTER) drift_++; }
    if ((spawn -= dt) <= 0 && men < (rush() ? 12 : 6)) { spawn = rush() ? U::rand(0.3f, 0.7f) : U::rand(1.4f, 2.6f); jumper(U::pick(std::vector<int>{0, 0, 0, 1, 1, 1, 2, 2, 3}), offscreen(140)); }
    if (!down && drift_ < 3 && U::chance(0.002f)) drifter(U::randi(0, 2), offscreen(160));
    if ((alienT -= dt) <= 0) { alienT = U::rand(6, 9); int l = U::pick(std::vector<int>{0, 1, 1, 2, 2, 3}); Act& a = add(ALIEN, U::clamp(cam + U::rand(140, W - 140), 120, WORLD - 120), LANE[l].y, LANE[l].s * 1.05f); a.mult = l; a.depth = LANE[l].y + 1; a.dir = U::random() < 0.5f ? 1 : -1; a.wait = 1.6f; }
    if ((cowT -= dt) <= 0) { cowT = U::rand(12, 16); int l = U::pick(std::vector<int>{0, 1, 1, 2, 3}); float x = offscreen(160); Act& c = add(COW, x, LANE[l].y, LANE[l].s * 1.05f); c.dir = x < cam ? 1 : -1; c.depth = LANE[l].y; }
    n++; if (std::fmod(now, 9.f) < dt) { int k = (int)(now / 9) % 3, dir = U::random() < 0.5f ? 1 : -1; if (k == 0) { Act& r = add(ROVER, dir > 0 ? cam - 200 : cam + W + 200, LANE[3].y + 6, 0.46f); r.dir = dir; r.depth = LANE[3].y + 6; } else if (!down) { Act& r = add(k == 1 ? ROCKET : SATELLITE, dir > 0 ? cam - 200 : cam + W + 200, U::rand(110, 260), k == 1 ? 0.24f : 0.26f); r.dir = dir; r.depth = 320; if (k == 1) fx("gust", 0.5f, r.x, 1.3f); } }
    if (!down && (landT -= dt) <= 0) { landT = 24; Act& l = add(LANDER, U::clamp(cam + U::rand(250, W - 250), 300, 2600), -260, 0.42f); l.depth = 590; l.vy = 90; }
    if (eyeT > 0 && (eyeT -= dt) <= 0 && !face) { Act& e = add(EYE, U::clamp(cam + U::rand(240, W - 240), 260, 2620), U::rand(470, 640), 0.28f); e.depth = 395; if (!told[0]) { told[0] = true; say("com_look", 2); } eyeT = U::rand(7, 10); }
    const float when[3] = {73, 52, 30}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 704, 0.15f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 705; }
    if (!face && left < 28) { face = true; Act& f = add(FACE, 1440, 960, 1.15f); f.hp = 9; f.depth = 350; f.x = cam + W / 2; say("moo_real", 5); note("the moon, in person", "der Mond, persönlich"); }
  }
  void curtain() {                                            // the sky comes down, and there is a studio behind it
    down = true; skyT = 0; fx("winch", 0.8f, -1e9f, 0.8f); fx("whoosh", 1, -1e9f, 0.6f); shake = 0.8f; note("the sky, on the floor", "der Himmel, am Boden"); pops.push_back({cam + W / 2, 260, 0, T("OOPS!", "HOPPLA!"), "#ffffff", 76});
    for (auto& a : acts) { if (a.kind == STAR || a.kind == EARTH || a.kind == ROCKET || a.kind == SATELLITE || a.kind == DRIFTER) { if (a.st != 9) { a.st = 9; a.vy = U::rand(-60, 60); a.spin += U::rand(-2, 2); a.depth = std::max(a.depth, 420.f); } } if (a.kind == JUMPER && a.st == 0) a.vy = std::max(a.vy, 100.f); }
    Act& p = add(NEXTDOOR, 1060, 410, 0.42f); p.depth = 200; Act& q = add(NEXTDOOR, 1720, 400, 0.30f); q.type = 1; q.depth = 201;
  }
  void out(Act& a, float up) { a.st = 9; a.t = 0; a.vy = -up * (down ? 1.9f : 0.5f); a.vx = U::rand(-70, 70); a.spin = U::rand(1, 3) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += (down ? 1000 : a.kind == JUMPER || a.kind == COW || a.kind == DRIFTER ? -60 : 130) * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420 || a.y < -500) a.dead = true; return; }
    a.wait = a.kind == CREW || a.kind == SWEEPER || a.kind == FAN ? a.wait : a.wait - dt;
    switch (a.kind) {
      case GROUND: break;
      case JUMPER: { float gr = LANE[a.mult].y; a.vy += g(a) * dt; a.y += a.vy * dt; a.x += a.vx * dt; if (a.y > gr && a.vy > 0) { a.y = gr; a.vy = down ? -U::rand(140, 330) : -U::rand(80, 210); if (seen(a.x)) { burst(a.x, gr, 3, 5, rgba(220, 210, 170, 1), 40, 20); fx("plop", 0.18f, a.x, 0.6f); } if (a.x < 60) a.vx = std::fabs(a.vx); if (a.x > WORLD - 60) a.vx = -std::fabs(a.vx); } a.dir = a.vx > 0 ? 1 : -1; break; }
      case GOLFER: if (a.wait <= 0) { if (!a.a) { a.a = 1; fx("golf", 0.8f, a.x); if (seen(a.x)) { Act& b = add(BALL, a.x - 70, a.y - 90, 0.06f); b.vx = (cam + W / 2 + U::rand(-320, 320) - b.x) / 1.6f; b.vy = (U::rand(160, 420) - b.y) / 1.6f; b.depth = 899; } } if (a.wait < -0.8f) { a.wait = U::rand(3, 5); a.a = 0; } } break;
      case BALL: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.05f + 0.55f * a.t); a.rot += 9 * dt; if (a.t > 1.6f) { a.dead = true; smash(a.x - cam, a.y); fx("glass", 1, a.x); shake = std::max(shake, 0.6f); pops.push_back({a.x, a.y - 60, 0, T("FORE!", "ACHTUNG, BALL!"), "#ffffff", 56}); note("a hole in one, in the screen", "ein Hole-in-one in der Scheibe"); } break;
      case COW: a.x += a.dir * 34 * dt; if (std::fmod(a.t, 4.5f) < dt && seen(a.x)) { fx("moo", 0.6f, a.x, 1.1f - 0.3f * a.s); if (!told[1]) { told[1] = true; say("com_cow", 2); } } if (a.x < -300 || a.x > WORLD + 300) a.dead = true; break;
      case ALIEN: if (a.st == 0) { if (a.wait <= 0 && !a.a) { a.a = 1; if (seen(a.x)) { flash = 1; fx("camera", 0.9f, a.x); } a.wait = 1.4f; } else if (a.wait <= 0) { a.st = 2; a.t = 0; } } else if (a.st == 2) { a.x += a.dir * 170 * dt; if (!seen(a.x, 260)) a.dead = true; } break;
      case ROVER: a.x += a.dir * 330 * dt; if (U::chance(0.5f) && seen(a.x)) burst(a.x - a.dir * 120, a.y - 6, 1, 5, rgba(220, 210, 170, 1), 50, 50); if (std::fmod(a.t, 0.9f) < dt && seen(a.x, 100)) fx("engine", 0.4f, a.x); if (!seen(a.x, 420)) a.dead = true; break;
      case ROCKET: if (a.st == 0) a.x += a.dir * 270 * dt; else { a.rot += a.spin * dt; a.spin += U::rand(-14, 14) * dt; a.x += std::cos(a.rot) * a.dir * 620 * dt; a.y += std::sin(a.rot) * a.dir * 620 * dt; if (a.y < 60 || a.y > 430) a.spin = a.y < 60 ? 5.f * a.dir : -5.f * a.dir; if (U::chance(0.6f)) burst(a.x, a.y, 1, 5, rgba(255, 230, 190, 1), 60, 20); if (a.t > 3.4f) { points(a.x, a.y, 15); fx("crash", 0.6f, a.x, 1.5f); burst(a.x, a.y, 26, 0, rgba(255, 200, 90, 1), 480); a.dead = true; return; } } if (!seen(a.x, 500)) a.dead = true; break;
      case SATELLITE: a.x += a.dir * 52 * dt; if (!seen(a.x, 400)) a.dead = true; break;
      case LANDER: if (a.st == 0) { a.y += a.vy * dt; if (U::chance(0.5f)) burst(a.x, a.y - 30, 1, 5, rgba(255, 240, 200, 1), 40, -160); if (a.y > 590) { a.y = 590; a.st = 1; a.t = 0; fx("thud", 0.7f, a.x); burst(a.x, 590, 14, 5, rgba(220, 210, 170, 1), 190, 20); jumper(2, a.x); } } else if (a.t > 7) { a.vy -= 200 * dt; a.y += a.vy * dt - 90 * dt; if (a.y < -300) a.dead = true; } break;
      case DRIFTER: a.x += a.vx * dt; a.y += a.vy * dt; a.rot += a.spin * dt; if (a.y < 90) a.vy = std::fabs(a.vy); if (a.y > 400) a.vy = -std::fabs(a.vy); if (a.x < -300 || a.x > WORLD + 300) a.dead = true; break;
      case EYE: if (a.t > 4.5f) a.dead = true; break;
      case FACE: if (a.st == 0) { a.y = std::max(300.f, a.y - 260 * dt); if (std::fmod(a.t, 0.3f) < dt) shake = std::max(shake, 0.4f); if (a.y <= 300) { a.st = 1; a.t = 0; } } else { a.x += U::clamp(cam + W / 2 + 200 * std::sin(a.age * 0.5f) - a.x, -130, 130) * dt; if (a.st == 1 && a.t > 2.4f) { a.st = 2; a.t = 0; fx("gust", 1, a.x, 0.7f); shake = 1; quake = 1; if (U::random() < 0.7f) say(U::random() < 0.4f ? "moo_object" : U::random() < 0.5f ? "moo_rubbish" : "moo_sleep", 3); for (int i = 0; i < 2; i++) jumper(1 + i, a.x + U::rand(-260, 260)); } else if (a.st == 2 && a.t > 1.3f) { a.st = 1; a.t = 0; } else if (a.st == 3 && a.t > 0.7f) { a.st = 1; a.t = 0.6f; } } break;
      case COSTUME: a.x += a.dir * 210 * dt; if (!seen(a.x, 300)) a.dead = true; break;
      case CREW: case SWEEPER: case FAN: { float d = a.wait - a.x; if (std::fabs(d) > 12) { a.x += (d > 0 ? 1 : -1) * 290 * dt; a.dir = d > 0 ? 1 : -1; a.a = 1; } else a.a = 0; if (a.kind == FAN && !a.a) { drift += (cam + W / 2 > a.x ? 1 : -1) * 60 * dt; if (std::fmod(a.age, 2.f) < dt) fx("gust", 0.25f, a.x, 1.2f); } break; }
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = a.dir < 0; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case GROUND: p.k = 0.5f; p.flip = false; p.stand = false; p.img = "moon"; p.dy = 500 + (quake > 0 ? 3 * std::sin(quake * 60) : 0); break;
      case STAR: p.flip = false; p.stand = false; p.img = "star"; if (a.st != 9) p.rot = 0.06f * std::sin(a.age * 1.4f + a.t) + 0.0001f; break;
      case EARTH: p.flip = false; p.stand = false; p.img = "earth"; break;
      case JUMPER: p.img = a.st == 9 ? "as_hit" : "as_jump"; if (a.st != 9) p.rot = U::clamp(a.vy / 900, -0.3f, 0.3f); break;
      case GOLFER: p.flip = a.dir > 0; p.img = a.st == 9 ? "as_hit" : "as_golf"; if (a.st != 9) p.rot = a.wait < 0.4f && a.wait > -0.2f ? 0.16f * std::sin((0.4f - a.wait) * 10) : 0; break;
      case FLAG: p.flip = false; p.img = a.st == 9 ? "as_hit" : "as_flag"; break;
      case COW: p.img = "cow_moon"; if (a.st != 9) { p.dy = -16 * std::fabs(std::sin(a.t * (down ? 5 : 2.2f))); p.rot = 0.05f * std::sin(a.t * 2.2f); } break;
      case ALIEN: p.img = a.st == 0 ? "ali" : "ali_hit"; p.flip = a.st == 0 ? a.dir < 0 : a.dir > 0; if (a.st == 2) p.dy = -20 * std::fabs(std::sin(a.t * 11)); break;
      case ROVER: p.img = "rover"; if (a.st != 9) { p.dy = -7 * std::fabs(std::sin(a.t * 12)); p.rot = 0.05f * std::sin(a.t * 9); } break;
      case ROCKET: p.stand = false; p.img = "rocket"; if (a.st == 0) p.dy = 6 * std::sin(a.age * 4); break;
      case SATELLITE: p.flip = false; p.stand = false; p.img = "satellite"; if (a.st != 9) p.rot = 0.12f * std::sin(a.age * 0.7f); break;
      case LANDER: p.flip = false; p.img = "lander"; if (a.st == 0) p.rot = 0.05f * std::sin(a.age * 2); break;
      case CHEESE: p.flip = false; p.img = "cheese"; break;
      case DRIFTER: p.flip = false; p.stand = false; { static const char* G[3] = {"g0", "h0", "o0"}; static const char* S[3] = {"st_throw", "st_shy", "st_arm"}; static const char* P[3] = {"p_duck", "pi_hit", "p_bike"}; p.img = a.type == 0 ? G[a.mult] : a.type == 1 ? S[a.mult] : P[a.mult]; } break;
      case EYE: { p.flip = false; p.stand = false; p.img = "mo_eye"; float u = U::clamp(a.t / 0.3f, 0, 1) * U::clamp((4.5f - a.t) / 0.3f, 0, 1); if (std::fmod(a.t, 1.7f) < 0.12f) u *= 0.15f; p.sx = 1.0001f; p.sy = std::max(0.04f, u); break; }
      case FACE: p.flip = false; p.stand = false; p.img = a.st == 9 || a.st == 3 ? "mo_hit" : a.st == 2 ? "mo_shout" : "mo_sulk"; if (a.st == 2) p.rot = 0.03f * std::sin(a.t * 40); if (a.st == 3) p.rot = 0.08f * std::sin(a.t * 30); break;
      case BALL: p.flip = false; p.stand = false; p.img = "egg"; p.sx = 1; p.sy = 0.78f; break;
      case CREW: p.img = a.type == 1 ? "camman" : "dir"; p.flip = a.type == 1 ? a.x > cam + W / 2 : a.dir < 0; p.dy = a.type == 0 || a.a ? -16 * std::fabs(std::sin(a.age * 9)) : 0; break;
      case SWEEPER: p.flip = false; p.img = "sweeper"; p.rot = a.a ? 0.05f * std::sin(a.age * 12) : 0.02f * std::sin(a.age * 2); break;
      case FAN: p.flip = false; p.img = "fan"; if (!a.a) p.dy = std::sin(a.age * 60); break;
      case COSTUME: p.flip = false; p.img = "mooncos"; p.dy = -10 * std::fabs(std::sin(a.t * 14)); p.rot = 0.07f * std::sin(a.t * 14); break;
      case NEXTDOOR: p.flip = false; p.img = a.type ? "knit" : a.st == 1 ? "pre_duck" : "pre"; if (!a.type) p.rot = 0.02f * std::sin(a.age * 2); break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st != 9 && a.kind != GROUND && !(a.kind == FACE && (a.st == 0 || a.st == 3)) && !(a.kind == ALIEN && a.st == 2 && a.t < 0.1f); }
  void dust(float x, float y) { burst(x, y, 12, 5, rgba(226, 216, 176, 1), 130, 60); }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case STAR: { points(a.x, y + 20, 20, "#fff6c0"); fx("chime", 0.6f, a.x, 1.4f); stars++; burst(x, y, 10, 0, rgba(230, 236, 250, 1), 200); out(a, 60); if (stars == 1) note("a star on a piece of string", "ein Stern am Bindfaden"); return; }
      case EARTH: points(a.x, y + 20, 60, "#9fe8ff"); fx("boing", 1, a.x, 0.6f); out(a, 200); a.vx = U::random() < 0.5f ? 160 : -160; note("the earth, shot down", "die Erde, abgeschossen"); return;
      case JUMPER: points(a.x, y - 30, LANE[a.mult].pts); fx("yelp", 0.8f, a.x, 1.2f); dust(x, y); out(a, 260); return;
      case GOLFER: points(a.x, y - 40, 25); fx("yelp", 0.9f, a.x); { float ax = a.x, ay = a.y, as = a.s; out(a, 300); Act& o = add(GOLFER, U::rand(400, 2500), ay, as); o.dir = o.x < ax ? 1 : -1; o.wait = 9; o.depth = ay; o.dir = -1; } return;
      case FLAG: points(a.x, y - 40, 20); fx("yelp", 0.9f, a.x, 0.9f); out(a, 300); note("a fried egg, in the name of humanity", "ein Spiegelei im Namen der Menschheit"); return;
      case COW: points(a.x, y - 40, 30); fx("moo", 1, a.x, 1.5f); luggage.cows += host ? 0 : 1; out(a, 260); note("a cow in orbit", "eine Kuh in der Umlaufbahn"); return;
      case ALIEN: if (a.st == 0) { points(a.x, y - 40, 20); a.st = 2; a.t = 0; fx("yelp", 0.8f, a.x, 1.8f); } else { points(a.x, y - 40, 35); fx("yelp", 0.9f, a.x, 2.1f); out(a, 420); note("a tourist from very far away", "ein Tourist von sehr weit weg"); } return;
      case ROVER: points(a.x, y - 40, 35); fx("crash", 0.7f, a.x, 1.3f); burst(x, y, 16, 3, rgba(190, 150, 80, 1), 360); out(a, 420); return;
      case ROCKET: if (a.st == 0) { points(a.x, y + 30, 30); a.st = 1; a.t = 0; a.spin = 3; fx("wheeze", 1, a.x, 1.8f); } else { points(a.x, y + 30, 40); fx("crash", 0.7f, a.x, 1.5f); burst(x, y, 30, 0, rgba(255, 200, 90, 1), 520); a.dead = true; note("a rocket let out like a balloon", "eine Rakete wie ein Luftballon"); } return;
      case SATELLITE: points(a.x, y + 30, 35); fx("glass", 0.6f, a.x, 1.5f); burst(x, y, 20, 3, rgba(240, 240, 250, 1), 300); out(a, 120); note("the washing of a satellite", "die Wäsche eines Satelliten"); return;
      case LANDER: points(a.x, y - 40, 45); fx("crash", 0.9f, a.x); burst(x, y, 30, 3, rgba(230, 180, 70, 1), 460); out(a, 480); return;
      case CHEESE: points(a.x, y - 40, 40); fx("quack", 0.8f, a.x, 2.2f); burst(x, y, 20, 3, rgba(250, 210, 80, 1), 320); out(a, 320); note("proof: it is cheese", "der Beweis: Es ist Käse"); return;
      case DRIFTER: points(a.x, y - 30, a.type == 1 ? 40 : 30); fx(a.type == 0 ? "boing" : "plonk", 0.8f, a.x, 1.2f); a.vx = (a.x - x) * 6 + U::rand(-60, 60); a.vy = -140; a.spin *= 3; if (++a.hp > 3) out(a, 200); if (a.type == 0) note("a granny in zero gravity", "eine Oma in der Schwerelosigkeit"); return;
      case EYE: points(a.x, y - 30, 45); say("moo_eye", 4); fx("splat", 0.7f, a.x, 0.7f); quake = 1.4f; shake = 0.9f; a.dead = true; note("the eye of the moon", "das Auge des Mondes"); for (auto& o : acts) if (o.kind == JUMPER && o.st == 0) o.vy = -U::rand(160, 300) * (down ? 1.8f : 1); return;
      case FACE: a.hp--; a.st = 3; a.t = 0; points(a.x + U::rand(-90, 90), y - 30, 30, "#ffd0ff"); fx("thud", 1, a.x, 0.6f); dust(x, y); shake = std::max(shake, 0.6f); if (a.hp == 5) say("moo_eye", 4); if (a.hp <= 0) { float ax = a.x, ay = a.y; points(ax, ay - 200, 250, "#ffd0ff"); out(a, 300); a.depth = 360; a.spin = 0.9f; fx("crash", 1, ax, 0.5f); shake = 1.6f; Act& m = add(COSTUME, ax, LANE[2].y, 0.6f); m.dir = 1; m.depth = LANE[2].y; note("a small man inside the moon", "ein kleiner Mann im Mond"); } return;
      case BALL: points(a.x, y - 30, 30); fx("golf", 1, a.x, 1.3f); a.dead = true; burst(x, y, 10, 0, BLRgba32(0xFFFFFFFF), 300); return;
      case CREW: case SWEEPER: points(a.x, y - 40, a.type == 0 ? 35 : 25); fx("yelp", 0.9f, a.x, 0.9f); if (a.type == 0) { say("dir_again", 4); note("a director, recast", "ein Regisseur, umbesetzt"); } out(a, 480); return;
      case FAN: points(a.x, y - 40, 25); fx("glass", 0.6f, a.x, 0.8f); burst(x, y, 20, 3, rgba(120, 126, 136, 1), 420); out(a, 420); return;
      case COSTUME: points(a.x, y - 40, 60, "#a8ffb0"); fx("yelp", 1, a.x, 1.4f); out(a, 520); return;
      case NEXTDOOR: points(a.x, y - 30, 40, "#a8ffb0"); fx("boing", 0.8f, a.x); if (a.type) out(a, 420); else { a.st = 1; } note("the weather, next door", "das Wetter, gleich nebenan"); return;
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  void bang(float x, float y, bool) override { if (!down) drift += (cam + W / 2 - x) * 1.1f; }   // no gravity, but recoil
  bool scenery(float x, float y) override {
    if (y < 400) return false; dust(x, y); pokes++; points(x, y - 20, 1); fx("thud", 0.4f, x, 0.7f); quake = std::max(quake, 0.3f); if (pokes == 1) { say("moo_ow", 3); eyeT = 1.6f; note("a moon that says ow", "ein Mond, der Au sagt"); } return true;
  }
  void finish() override { say("moo_end", 9); }
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q;
    if (down) c.drawImage(pic("studio", "world"), x, 0, WORLD, H); float fall = down ? 900 * skyT * skyT : 0;
    if (fall < 760) {                                         // black cloth
      if (!down) { c.fillStyle("#040408"); c.fillRect(-20, -20, W + 40, 460); } else { c.fillStyle("#040408"); c.beginPath(); c.moveTo(-20, 760); for (int i = 0; i <= 44; i++) c.lineTo(-20 + i * 30, fall - 20 + 26 * std::sin(i * 0.9f) * std::min(1.f, skyT * 3) + 40 * std::sin(i * 0.31f + 1)); c.lineTo(W + 20, 760); c.closePath(); c.fill(); }
      c.strokeStyle(rgba(70, 72, 100, 0.25f)); c.lineWidth(2); for (int i = 0; i < 12; i++) { float fx_ = i * 260 - std::fmod(cam, 260.f); c.beginPath(); c.moveTo(fx_, std::max(0.f, fall)); c.quadraticCurveTo(fx_ + 14, fall + 200, fx_ - 6, fall + 420); c.stroke(); } }
    c.strokeStyle(rgba(200, 200, 190, 0.5f)); c.lineWidth(1.3); for (auto& a : acts) if ((a.kind == STAR || a.kind == EARTH) && a.st != 9 && seen(a.x, 60)) { c.beginPath(); c.moveTo(a.x - cam, -10); c.lineTo(a.x - cam, a.y - (a.kind == STAR ? 255 : 220) * a.s); c.stroke(); }
  }
  void front(Canvas& c) override { if (flash > 0) { c.fillStyle(rgba(255, 255, 255, 0.85f * flash)); c.fillRect(-20, -20, W + 40, H + 40); } }
};
}  // namespace
Show* makeMoon() { return new Lunar; }
}  // namespace NT
