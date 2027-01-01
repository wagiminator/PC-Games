// NOTHING ON TONIGHT, channel 7: the weather. Made of felt, wool and cardboard, and mostly grannies
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
namespace {
enum Kind { GRANNY = 1, CREW, BAG, FALLING, PRESENTER, TOUPEE, SYMBOL, SKIER, BEETLE, UROMA, BROLLY, HOLE, TEETH };
enum Sky { FAIR = -1, SUN = 0, SNOW, BOLT, WIND };
const float KG = 1.0f, FLOOR = 664, SHEET = 572;              // the floor, and the height of the jumping sheet
const char* const FLOAT[4] = {"g0", "h0", "o0", "ice"}; const char* const DROP[4] = {"g1", "h1", "o1", "g1"};

struct Weather : Show {
  float spawn = 0, skyT = 0, pianoT = 0, scarf = 0, flash = 0, hatT = 0, duck = 0, ski = 0, quake = 0, hole = 0, holeX = 0, done = 0; int sky = FAIR, dropped = 0, fell = 0, beetles = 0; bool warned = false, uroma = false, pianos = false, knitTold = false, uromaDone = false; std::vector<int> load;
  Weather() : Show(1, "weather") {}
  void begin() override {
    spawn = 2.5f; skyT = pianoT = scarf = flash = hatT = duck = ski = quake = hole = done = 0; sky = FAIR; dropped = fell = beetles = 0; warned = uroma = pianos = knitTold = uromaDone = false;
    load = carry; if (Test::carry >= 0) { load.clear(); for (int i = 0; i < Test::carry; i++) load.push_back(i % 5); } while (load.size() < 4) load.push_back((int)load.size() % 3); if (load.size() > 26) load.resize(26);   // what was shot out of channel 4 has to come down somewhere
    Act& p = add(PRESENTER, 1060, FLOOR - 6, 0.64f); p.hp = 1; Act& c = add(CREW, 1700, 690, 0.62f); c.depth = 690; static const float sx[4] = {1262, 1400, 1510, 1634}, sy[4] = {262, 420, 250, 400}; for (int i = 0; i < 4; i++) { Act& s = add(SYMBOL, sx[i], sy[i], 0.2f); s.type = i; s.depth = 100; s.t = i; }
    say("pre_intro", 3);
  }
  std::vector<std::string> script() override { return {T("Tomorrow will be mostly grannies.", "Morgen wird es überwiegend Omas geben."), T("In the south scattered umbrellas, in the evening handbags down to low altitudes.", "Im Süden vereinzelt Regenschirme, gegen Abend Handtaschen bis in tiefe Lagen."), T("The outlook remains knitted.", "Die Aussichten bleiben gestrickt."), T("Please take the piano in overnight.", "Bitte holen Sie nachts das Klavier herein.")}; }
  const char* silentCard() override { return T("Not one of the ladies hears the presenter screaming.", "Keine der Damen hört den Ansager schreien."); }
  float loudness() override { return warned && left > 0 ? 1.f : 0.f; }

  Act& granny(float x, float y, float s, int type) { Act& g = add(GRANNY, x, y, s); g.type = type; g.vy = U::rand(46, 74) * (sky == SUN ? 0.6f : 1) * (warned ? 1.25f : 1); g.wait = U::rand(U::TAU); g.dir = U::random() < 0.5f ? 1 : -1; g.hp = 1; g.depth = 500 + s * 300; return g; }
  static float ground(float s) { return FLOOR - 66 + s * 150; }   // the small ones are further back
  static float size() { float r = U::random(); return r < 0.6f ? U::rand(0.15f, 0.22f) : r < 0.88f ? U::rand(0.24f, 0.33f) : U::rand(0.36f, 0.45f); }
  void plan(float dt) override {
    flash = std::max(0.f, flash - dt * 2.2f); skyT -= dt; if (skyT <= 0) sky = FAIR; duck = std::max(0.f, duck - dt); quake = std::max(0.f, quake - dt); if (hole > 0) hole += dt;
    int knitting = 0, flying = 0; bool hat = false; for (auto& a : acts) { if (a.kind == GRANNY && a.st == 3) knitting++; if (a.kind == GRANNY && a.st < 3) flying++; if (a.kind == TOUPEE) hat = true; }
    if (over <= 0) {
      if (done > 0) { done -= dt; scarf = std::max(0.f, scarf - dt * 0.5f); } else scarf = U::clamp(scarf + (knitting ? std::min(knitting, 5) * 0.011f : -0.02f) * dt, 0, 0.46f);
      if (scarf >= 0.46f) { done = 1.2f; fx("applause", 0.8f); pops.push_back({cam + W / 2, 360, 0, T("FINISHED!", "FERTIG!"), "#ffe27a", 70}); note("a scarf for the whole family", "ein Schal für die ganze Familie"); for (auto& a : acts) if (a.kind == GRANNY && a.st == 3) up(a, U::rand(520, 700)); }
      if (scarf > 0.12f && !knitTold) { knitTold = true; say("pre_knit", 2); }
      spawn -= dt; if (spawn <= 0 && flying < (warned ? rush() ? 9 : 5 : rush() ? 6 : 4) && knitting < 5) { spawn = warned ? U::rand(0.45f, 0.85f) : U::rand(1.1f, 2.1f) * (left > 70 ? 1.2f : 1); granny(U::clamp(cam + U::rand(-60, W + 60), 90, WORLD - 90), -120, size(), sky == SUN && U::random() < 0.6f ? 3 : U::randi(0, 2)); }
      if (!pianos && left < 78) { pianos = true; if (!load.empty()) say("pre_pianos", 3); }
      if (pianos && dropped < (int)load.size() && !uroma && (pianoT -= dt) <= 0) { pianoT = std::max(0.9f, 46.f / load.size()) * U::rand(0.7f, 1.3f); int t = load[dropped++]; Act& p = add(FALLING, U::clamp(cam + U::rand(120, W - 120), 200, WORLD - 200), -230, t == 4 ? 0.42f : U::rand(0.3f, 0.44f)); p.type = t; p.vy = 40; p.spin = U::rand(-1.1f, 1.1f); p.depth = 760; fx("fall", 0.45f, p.x, 0.8f); }
      if (sky == SNOW && (ski -= dt) <= 0) { ski = U::rand(0.9f, 1.5f); int dir = U::random() < 0.5f ? 1 : -1; Act& s = add(SKIER, dir > 0 ? cam - 140 : cam + W + 140, FLOOR + U::rand(-8, 34), U::rand(0.22f, 0.40f)); s.dir = dir; fx("whoosh", 0.4f, s.x); }
      const float when[3] = {72, 50, 32}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 694, 0.13f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 890; }
      if (!warned && left < 34) { warned = true; say("pre_warn", 4); A::sfx("siren", power == MUTE ? 0 : 0.7f); note("a severe granny warning", "eine amtliche Omawarnung"); }
      if (!uroma && left < 24) { uroma = true; Act& u = add(UROMA, U::clamp(cam + W / 2, 500, WORLD - 500), -330, 0.95f); u.hp = 8; u.vy = 62; u.depth = 895; say("pre_uroma", 5); }
    }
    for (auto& a : acts) if (a.kind == PRESENTER && a.st == 3) { if (!hat) hatT -= dt * 3; if ((hatT -= dt) <= 0) { a.st = 0; a.x = 1060; a.y = FLOOR - 6; a.s = 0.64f; } }
  }

  void crash(Act& p) {                                        // a piano comes down
    fx("crash", 0.9f, p.x, U::rand(0.8f, 1.1f)); shake = std::max(shake, 0.6f); burst(p.x, FLOOR - 20, 12, 1, rgba(250, 248, 238, 1), 420, 320); burst(p.x, FLOOR, 7, 5, rgba(245, 235, 215, 1), 120, 30); p.y = FLOOR; p.rot = 0; p.st = 1; p.t = 0; p.dir = p.x < cam + W / 2 ? -1 : 1; if (U::random() < 0.4f) p.dir = -p.dir; fell++;
    for (auto& a : acts) { if (a.kind == PRESENTER && a.st != 3 && a.st != 2 && std::fabs(a.x - p.x) < 130) { a.st = 2; a.t = 0; say("pre_flat", 4); fx("accordion", 0.9f, a.x); if (p.mult) points(a.x, 380, 60, "#a8ffb0"); note("the presenter, folded", "der Ansager, zusammengefaltet"); } if (a.kind == GRANNY && a.st == 3 && std::fabs(a.x - p.x) < 200) up(a, 560); }
  }
  void up(Act& g, float v) { g.st = 1; g.t = 0; g.vy = -v; g.vx = U::rand(-70, 70); g.spin = U::rand(2, 5) * (U::random() < 0.5f ? -1 : 1); }
  void move(Act& a, float dt) override {
    float gust = sky == WIND ? 330 : 0;
    switch (a.kind) {
      case GRANNY:
        if (a.st == 0) { a.y += a.vy * dt; a.x += (std::sin(a.age * 1.3f + a.wait) * 34 + gust * (0.6f + a.s)) * dt; a.rot = 0.13f * std::sin(a.age * 1.3f + a.wait + 0.6f) + (gust ? 0.3f : 0); if (gust && a.x > WORLD + 120) a.x = cam - 200;
          if (a.y > ground(a.s)) { a.st = 3; a.t = 0; a.rot = 0; fx("plop", 0.6f, a.x); if (U::random() < 0.4f) say(U::random() < 0.5f ? "gra_eaten" : U::random() < 0.5f ? "gra_channel" : "gra_jacket", 1); } }
        else if (a.st == 1) { a.vy += 640 * dt; a.y += a.vy * dt; a.x += (a.vx + gust * 0.5f) * dt; a.rot += a.spin * dt;
          if (a.y < -260 && a.mult >= 3) { a.dead = true; if (a.hp > 1) points(U::clamp(a.x, cam + 80, cam + W - 80), 110, 50, "#a8ffb0"); note("a granny in orbit", "eine Oma in der Umlaufbahn"); return; }
          if (a.vy > 0 && a.y > ground(a.s)) { shake = std::max(shake, 0.25f); fx("thud", 0.9f, a.x, U::rand(0.8f, 1)); burst(a.x, a.y, 5, 2, a.type == 1 ? rgba(190, 40, 40, 1) : a.type == 2 ? rgba(70, 120, 60, 1) : rgba(160, 130, 190, 1), 160); a.y = ground(a.s); a.rot = 0; a.t = 0; a.mult = 0; a.hp = 1; if (U::random() < 0.55f) { a.st = 4; say(U::random() < 0.5f ? "gra_man" : "gra_hip", 1); } else a.st = 3; } }
        else if (a.st == 4) { if (a.t > 0.9f && !a.a) { a.a = 1; Act& b = add(BAG, a.x, a.y - 190 * a.s, 0.1f); b.vx = (cam + W / 2 + U::rand(-260, 260) - a.x) / 1.25f; b.vy = (U::rand(240, 400) - b.y) / 1.25f; b.depth = 899; b.type = U::random() < 0.3f; fx("whoosh", 0.8f, a.x, 0.8f); } if (a.t > 1.5f) { a.st = 3; a.t = 0; a.a = 0; } }
        else if (a.st == 3) { if (quake > 0.9f) up(a, U::rand(620, 820)); if (U::chance(0.02f) && seen(a.x)) fx("knit", 0.25f, a.x); }
        break;
      case CREW: {                                            // the two with the jumping sheet run to whoever comes down next
        const Act* g = nullptr; float best = 1e9f; for (auto& o : acts) if (o.kind == GRANNY && o.st == 1 && o.vy > -120 && o.y < SHEET) { float d = SHEET - o.y; if (d < best) { best = d; g = &o; } }
        if (g) { float t = (-g->vy + std::sqrt(std::max(0.f, g->vy * g->vy + 2 * 640 * (SHEET - g->y)))) / 640, want = g->x + g->vx * t, d = want - a.x, v = U::clamp(d * 9, -560, 560); a.x += v * dt; a.a = std::fabs(v) > 40 ? 1 : 0; if (std::fabs(d) > 4) a.dir = d > 0 ? 1 : -1; } else a.a = 0; a.wait = std::max(0.f, a.wait - dt * 3);
        for (auto& o : acts) if (o.kind == GRANNY && o.st == 1 && o.vy > 0 && std::fabs(o.y - SHEET) < 22 && std::fabs(o.x - a.x) < 92) { o.vy = -U::rand(720, 820); o.vx = U::rand(-110, 110); o.spin = -o.spin; o.mult++; o.y = SHEET - 23; a.wait = 1; fx("boing", 1, o.x, 0.9f + 0.12f * std::min(o.mult, 6)); if (o.hp > 1) points(o.x, o.y - 60, 6 * std::min(o.mult, 6)); if (o.mult == 2) say("gra_whee", 1); if (o.mult == 3) say("gra_again", 1); }
        break; }
      case BAG: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.5f + a.t * 1.5f); a.rot += 9 * dt; if (a.t > 1.25f) { a.dead = true; smash(a.x - cam, a.y); A::sfx("glass", power == MUTE ? 0 : 1); shake = 1; pops.push_back({a.x, a.y - 60, 0, T("SMACK!", "KLATSCH!"), "#ffffff", 64}); note("a handbag in the screen", "eine Handtasche in der Scheibe"); } break;
      case FALLING:
        if (a.st == 0) { a.vy = std::min(a.vy + 190 * dt, 460.f); a.y += a.vy * dt; a.x += (a.vx + gust * 0.25f) * dt; a.rot += a.spin * dt; if (a.vy > 0) for (auto& o : acts) if (o.kind == PRESENTER && o.st == 0 && std::fabs(o.x - a.x) < 190 && a.y > 60) duck = 0.6f; if (a.y > FLOOR - 40 && a.vy > 0) crash(a); }
        else if (a.st == 1) { if (a.t > 0.8f) a.x += a.dir * 420 * dt; if (std::fmod(a.t, 0.5f) < dt && seen(a.x)) fx("gallop", 0.35f, a.x); if (!seen(a.x, 400)) a.dead = true; }
        else { a.vy += 900 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 300 || a.y < -500) a.dead = true; }
        break;
      case PRESENTER: if (a.st == 0 || a.st == 1) { a.st = duck > 0 ? 1 : 0; } else if (a.st == 2 && a.t > 4) { a.st = 0; a.t = 0; fx("boing", 0.8f, a.x); } else if (a.st == 3) { a.x = 568; a.y = 492; a.s = 0.42f; } if (quake > 0.9f && a.st < 2) { a.st = 2; a.t = 0; } break;
      case TOUPEE: a.vy += 90 * dt; a.vy = std::min(a.vy, 70.f); a.y += (a.vy + 50 * std::sin(a.age * 3)) * dt; a.x += (a.vx + 130 * std::cos(a.age * 2.1f) + gust) * dt; a.vx *= 1 - 0.4f * dt; a.rot = 0.5f * std::sin(a.age * 3); if (a.y > FLOOR + 10 || a.x > WORLD + 200) a.dead = true; break;
      case SYMBOL: a.wait = std::max(0.f, a.wait - dt); break;
      case SKIER: a.x += a.dir * 520 * dt; a.y += 0; if (U::chance(0.4f)) burst(a.x - a.dir * 50, a.y, 1, 5, rgba(255, 255, 255, 1), 30, 40); if (!seen(a.x, 320)) a.dead = true; break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      case BROLLY: a.vy += 60 * dt; a.y += a.vy * dt; a.x += (a.vx + gust) * dt; a.rot += a.spin * dt; if (a.y < -200 || a.y > H + 200 || a.t > 5) a.dead = true; break;
      case TEETH: a.vy += 700 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > FLOOR + 20) { a.y = FLOOR + 20; a.vy *= -0.6f; fx("clack", 0.6f, a.x); } if (a.t > 4) a.dead = true; break;
      case UROMA:
        a.wait = std::max(0.f, a.wait - dt); if (a.st == 0) { a.y = std::min(a.y + a.vy * dt, 330.f); a.x += std::sin(a.age * 0.8f) * 46 * dt; a.rot = 0.08f * std::sin(a.age) + (a.wait > 0 ? 0.1f * std::sin(a.age * 45) : 0); if (a.age > 4 && a.age - dt <= 4) say("gra_uroma", 4); }
        else if (a.st == 1) { a.vy += 900 * dt; a.y += a.vy * dt; a.rot += a.spin * dt; if (a.y > FLOOR - 60 && a.vy > 0) { if (a.mult++ == 0) { quake = 1; shake = 1.6f; fx("crash", 1, a.x, 0.5f); A::sfx("stomp", 1); burst(a.x, FLOOR, 22, 5, rgba(245, 235, 215, 1), 320, 60); a.vy = -1050; a.y = FLOOR - 61; a.spin = -3; } else { shake = 1.8f; fx("crash", 1, a.x, 0.4f); hole = 0.01f; holeX = a.x; a.dead = true; burst(a.x, FLOOR, 30, 3, rgba(214, 196, 160, 1), 460, 420); note("a great-grandmother, through the floor", "eine Uroma, durch den Studioboden"); } } }
        break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s * KG; p.rot = a.rot; p.stand = false;
    switch (a.kind) {
      case GRANNY: if (a.st == 0) p.img = FLOAT[a.type]; else if (a.st == 1) p.img = a.mult && a.vy < -100 ? "ball" : DROP[a.type]; else if (a.st == 3) { p.img = "knit"; p.stand = true; float u = U::clamp(a.t / 0.35f, 0, 1); p.sy = U::backOut(u); p.sx = u < 1 ? 2 - p.sy : p.sy; if (u >= 1) { p.sx = p.sy = 1; p.dy = -2 * std::fabs(std::sin(a.age * 5)); } } else { p.img = "rage"; p.stand = true; p.rot = 0.12f * std::sin(a.t * 22); } break;
      case CREW: p.img = "crew"; p.stand = true; p.sx = 1.0001f; p.sy = 1 + 0.25f * a.wait * std::sin(a.wait * 9); p.dy = a.a ? -std::fabs(std::sin(a.age * 15)) * 8 : 0; if (!a.a && a.wait <= 0) p.sx = p.sy = 1; p.flip = a.dir < 0; break;
      case BAG: p.img = a.type ? "teeth" : "bag"; p.k = a.s * (a.type ? 0.66f : 0.56f); break;
      case FALLING: { static const char* T0[5] = {"pi_hit", "up_run", "white", "toy2", "organ"}; static const char* R1[5] = {"pi_run1", "up_run", "white", "toy1", "organ"}; static const char* R2[5] = {"pi_run2", "up_stand", "white", "toy2", "organ"}; int t = std::min(4, a.type); if (a.st == 1) { p.stand = true; p.flip = a.dir > 0; if (a.t < 0.8f) { p.img = t == 0 ? "pi_sleep" : T0[t]; p.rot = 0; p.dy = 4 * std::sin(a.t * 40); } else { p.img = std::fmod(a.t, 0.26f) < 0.13f ? R1[t] : R2[t]; p.dy = -std::fabs(std::sin(a.t * 12)) * 12; } } else p.img = T0[t]; break; }
      case PRESENTER: p.stand = true; p.img = a.st == 0 ? "pre" : a.st == 1 ? "pre_duck" : a.st == 2 ? "pre_flat" : "pre_bald"; if (a.st == 0) p.rot = 0.02f * std::sin(a.age * 2.2f); if (a.st == 1) p.dy = 3 * std::sin(a.age * 30); if (a.st == 2) { p.sx = 1.0001f; p.sy = 0.72f + 0.06f * std::sin(a.age * 6); } if (a.st == 3) p.dy = 2 * std::sin(a.age * 24); break;
      case TOUPEE: p.img = "toupee"; break;
      case SYMBOL: { static const char* S[4] = {"s_sun", "s_snow", "s_bolt", "s_wind"}; p.img = S[a.type]; bool on = a.wait <= 0; p.alpha = on ? 1 : 0.3f; if (on) { p.rot = 0.12f * std::sin(a.age * 2.4f + a.type); } break; }
      case SKIER: p.stand = true; p.img = "ski"; p.flip = a.dir < 0; p.rot = 0.05f * std::sin(a.age * 9); p.dy = -std::fabs(std::sin(a.age * 2.6f)) * 46; break;
      case BEETLE: p.stand = true; p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      case UROMA: p.img = a.st ? "uro1" : "uro0"; break;
      case BROLLY: p.img = "brolly"; break;
      case TEETH: p.img = "teeth"; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { if (a.kind == GRANNY) return a.y > -200; if (a.kind == SYMBOL) return a.wait <= 0; if (a.kind == PRESENTER) return a.st < 2; if (a.kind == FALLING) return a.st < 2; if (a.kind == UROMA) return a.st == 0; return a.kind == TOUPEE || a.kind == SKIER || a.kind == BEETLE || a.kind == BAG || a.kind == CREW; }
  void loseUmbrella(Act& g) { float gx = g.x, gy = g.y, gs = g.s; int id = g.id; g.st = 1; g.t = 0; g.vy = -150; g.vx = U::rand(-60, 60); g.spin = U::rand(1.5f, 4) * (U::random() < 0.5f ? -1 : 1); g.depth = 770; bool red = g.type == 1; static const BLRgba32 col[4] = {rgba(250, 200, 50, 1), rgba(200, 40, 40, 1), rgba(50, 100, 190, 1), rgba(110, 200, 170, 1)}; burst(gx, gy - 190 * gs, 9, 3, col[g.type], 230); if (red) { Act b = add(BROLLY, gx, gy - 150 * gs, gs * 0.8f); b.vy = -260; b.vx = U::rand(-60, 160); b.spin = U::rand(-5, 5); b.depth = 768; acts.back() = b; } (void)id; }
  void struck(Act& ref, float x, float y) override {
    const int id = ref.id; Act a = ref; auto put = [&] { for (auto& o : acts) if (o.id == id) o = a; };
    switch (a.kind) {
      case GRANNY: if (!host && a.hp < 2) luggage.grannies++; a.hp = 2;                                  // from now on every jump counts; those who fall by themselves earn nothing
        if (a.st == 0) { points(a.x, y - 40, std::round(6 / a.s * 0.5f + (a.type == 3 ? 20 : 4))); fx("flap", 0.9f, a.x); loseUmbrella(a); put(); if (U::random() < 0.5f) say(U::random() < 0.4f ? "gra_umbrella" : U::random() < 0.5f ? "gra_never" : "gra_hip", 1); return; }
        if (a.st == 1) { a.mult++; a.vy = -560; a.vx = U::clamp((a.x - x) * 5, -220, 220); a.spin = -a.spin * 1.2f; a.t = 0; points(a.x, y - 40, 12 * std::min(a.mult, 6), "#9fe8ff"); fx("boing", 0.8f, a.x, 1.1f + 0.12f * std::min(a.mult, 6)); if (a.mult >= 2) { note("granny football", "Omafußball"); say(a.mult % 2 ? "gra_again" : "gra_whee", 1); } put(); return; }
        points(a.x, y - 40, a.st == 4 ? 20 : 10); scarf = std::max(0.f, scarf - 0.07f); fx("boing", 0.9f, a.x, 0.8f); burst(a.x, a.y - 60, 16, 2, rgba(U::randi(120, 255), U::randi(80, 200), U::randi(40, 120), 1), 380, 320); up(a, 700); a.a = 0; put(); return;
      case FALLING: points(a.x, y - 30, a.st == 1 ? 15 : 10 + 10 * a.mult); fx("plonk", 0.9f, a.x, U::rand(0.8f, 1.25f)); burst(x, y, 8, 1, rgba(250, 248, 238, 1), 300, 200); if (a.st == 1 || a.mult >= 3) { a.st = 9; a.vy = -820; a.vx = U::rand(-120, 120); a.spin = U::rand(-7, 7); } else { a.mult++; a.vy = -330; a.vx = U::clamp((a.x - x) * 3, -160, 160); a.spin = U::rand(-3, 3); } put(); return;
      case PRESENTER: { points(a.x, y - 40, 35, "#a8ffb0"); fx("yelp", 0.9f, a.x, 1.15f); a.st = 3; a.t = 0; hatT = 10; float hx = a.x; put(); Act& t = add(TOUPEE, hx, 340, 0.22f); t.vy = -260; t.vx = U::rand(40, 160); t.depth = 780; say("pre_hair", 3); note("a hairpiece", "ein Haarteil"); return; }
      case TOUPEE: points(a.x, y - 30, 50, "#a8ffb0"); fx("meow", 0.9f, a.x, 1.2f); burst(x, y, 14, 2, rgba(96, 58, 30, 1), 260); a.vy = -260; a.vx = U::rand(-200, 200); if (++a.mult >= 3) { a.dead = true; note("the hairpiece, finished off", "das Haarteil, endgültig"); } put(); return;
      case SYMBOL: a.wait = 15; put(); weather(a.type); return;
      case SKIER: points(a.x, y - 30, 25); fx("boing", 0.8f, a.x, 1.3f); { float ax = a.x, ay = a.y, as = a.s; int dir = a.dir; a.dead = true; put(); Act& g = granny(ax, ay - 90, as, 2); g.hp = 2; g.st = 1; g.vy = -640; g.vx = dir * 200; g.spin = dir * 6; } return;
      case BEETLE: points(a.x, y - 30, 15, "#fff0a0"); a.dead = true; put(); burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(a.type); return;
      case BAG: points(a.x, y - 30, 30); fx("thud", 0.9f, a.x); a.dead = true; put(); { Act& t = add(TEETH, a.x, a.y, 0.12f); t.vy = -380; t.vx = U::rand(-120, 120); t.spin = 7; t.depth = 800; } burst(x, y, 10, 3, rgba(30, 30, 34, 1), 280); return;
      case CREW: points(a.x, y - 30, -5); fx("yelp", 0.7f, a.x, 1.3f); a.wait = 1; put(); return;
      case UROMA: { a.hp--; a.wait = 0.4f; points(a.x + U::rand(-60, 60), y - 30, 30, "#ffd0ff"); fx("flap", 1, a.x, 0.7f); static const int C[4][3] = {{214, 90, 60}, {70, 120, 190}, {230, 180, 70}, {90, 160, 120}}; for (int i = 0; i < 4; i++) burst(a.x + U::rand(-120, 120), a.y - 170, 4, 3, rgba(C[i][0], C[i][1], C[i][2], 1), 300); if (a.hp <= 0) { a.st = 1; a.t = 0; a.vy = -240; a.spin = 1.3f; points(a.x, a.y - 200, 200, "#ffd0ff"); say("gra_never", 5); uromaDone = true; } put(); return; }
      default: return;
    }
  }
  bool veil(float x, float y) override {                      // a shot into the scarf: dropped stitches
    if (scarf < 0.02f || y < H - scarf * H + 14) return false; scarf = std::max(0.f, scarf - 0.055f); points(x, y - 20, 3); fx("knit", 0.9f, x, 0.7f); static const int C[4][3] = {{200, 69, 58}, {232, 178, 62}, {63, 143, 134}, {240, 226, 196}}; for (auto& k : C) burst(x, y, 5, 2, rgba(k[0], k[1], k[2], 1), 360, 300); return true;
  }
  void weather(int s) {
    sky = s; skyT = s == BOLT ? 1.5f : 10; points(cam + W / 2, 160, 10);
    if (s == SUN) { say("pre_sun", 3); fx("chime", 0.8f); note("fine weather, by remote control", "schönes Wetter, per Fernbedienung"); }
    if (s == SNOW) { say("pre_snow", 3); ski = 0; fx("chime", 0.6f, -1e9f, 0.7f); note("winter in the studio", "Winter im Studio"); }
    if (s == WIND) { say("pre_wind", 3); fx("gust", 1); for (auto& a : acts) if (a.kind == PRESENTER && a.st < 2) { a.st = 3; a.t = 0; hatT = 10; Act t = add(TOUPEE, a.x, 340, 0.22f); t.vy = -240; t.vx = 260; t.depth = 780; acts.back() = t; break; } }
    if (s == BOLT) { say("pre_bolt", 3); flash = 1; shake = 1; A::sfx("thunder", power == MUTE ? 0 : 1); int n = 0; std::vector<int> ids; for (auto& a : acts) if (a.kind == GRANNY && a.st == 0 && seen(a.x, 40)) ids.push_back(a.id); for (int id : ids) { Act* g = find(id); if (!g) continue; Act c = *g; points(c.x, c.y - 60, 8); c.hp = 2; loseUmbrella(c); if (Act* h = find(id)) *h = c; n++; } if (n > 4) note("five umbrellas with one stroke of lightning", "fünf Schirme mit einem Blitz"); }
  }
  void finish() override { say("pre_end", 9); }

  /* ---------- picture ---------- */
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q; c.drawImage(pic("studio", "world"), x, 0, WORLD, H);
    for (int i = 0; i < 2; i++) if (sky == SUN && i == 0) { c.comp(Comp::Lighter); c.fillStyle(rgba(70, 48, 0, 0.5f * U::clamp(skyT, 0, 1))); c.fillRect(-20, -20, W + 40, H + 40); c.comp(Comp::SourceOver); }
    if (hole > 0) { float hx = holeX - cam, open = U::backOut(U::clamp(hole * 2.5f, 0, 1)); c.save(); c.translate(hx, FLOOR + 8); c.scale(open, open * 0.62f); c.fillStyle("#120c12"); c.beginPath(); for (int i = 0; i <= 22; i++) { float a = i * U::TAU / 22, r = 150 + (i % 2 ? 22 : -6); i ? c.lineTo(std::cos(a) * r, std::sin(a) * r) : c.moveTo(std::cos(a) * r, std::sin(a) * r); } c.closePath(); c.fill(); c.restore();
      if (hole > 1.4f && hole < 6.2f) { float u = U::clamp((hole - 1.4f) / 0.7f, 0, 1) * U::clamp((6.2f - hole) / 0.4f, 0, 1), blink = std::fmod(hole, 1.9f) < 0.13f ? 0.12f : 1; Img& im = pic("eye"); c.save(); c.translate(hx, FLOOR + 8); c.globalAlpha(u); c.drawImage(im, -105 * u, -66 * u * blink, 210 * u, 132 * u * blink); c.globalAlpha(1); c.restore(); if (hole > 2 && hole - 1 / 60.f <= 2) fx("cluck", 1, holeX); } }
  }
  void front(Canvas& c) override {
    if (sky == SNOW) { float u = U::clamp(skyT, 0, 1); c.fillStyle(rgba(255, 255, 255, 0.92f * u)); for (int i = 0; i < 130; i++) { float z = 0.5f + (float)U::hash(i, 1), x = std::fmod((float)U::hash(i, 2) * 2600 - cam * z + std::sin(now * 1.3f + i) * 30 + 9000, 1400.f) - 60, y = std::fmod((float)U::hash(i, 3) * 800 + now * 130 * z, 800.f) - 40; c.beginPath(); c.arc(x, y, 2.4f + 3.2f * z, 0, U::TAU); c.fill(); } }
    if (sky == WIND) { c.strokeStyle(rgba(255, 255, 255, 0.5f * U::clamp(skyT, 0, 1))); c.lineWidth(3); for (int i = 0; i < 16; i++) { float x = std::fmod((float)U::hash(i, 4) * 1900 + now * (900 + 500 * (float)U::hash(i, 5)), 1900.f) - 300, y = 60 + (float)U::hash(i, 6) * 560; c.beginPath(); c.moveTo(x, y); c.bezierCurveTo(x + 60, y - 12, x + 120, y + 14, x + 190, y); c.stroke(); } }
    if (scarf > 0.004f) knitted(c, H - scarf * H);
    if (warned && over <= 0) { c.fillStyle(rgba(190, 24, 20, std::fmod(now, 1.f) < 0.5f ? 0.92f : 0.75f)); c.fillRect(-20, 92, W + 40, 34); std::string s = T("+++ SEVERE GRANNY WARNING +++ keep windows closed +++ bring in cakes +++ do not say you have eaten already ", "+++ AMTLICHE OMAWARNUNG +++ Fenster geschlossen halten +++ Kuchen hereinholen +++ nicht sagen, dass Sie schon gegessen haben "); c.font(700, 23, Family::Sans); float w = (float)c.measureText(s), x = -std::fmod(now * 150, w); c.textAlign(Align::Left); c.textBaseline(Baseline::Middle); c.fillStyle("#fff4d8"); for (; x < W; x += w) c.fillText(s, x, 110); }
    if (flash > 0) { c.fillStyle(rgba(255, 255, 255, flash * (std::fmod(flash, 0.3f) > 0.14f ? 1 : 0.4f))); c.fillRect(-20, -20, W + 40, H + 40); }
  }
  void knitted(Canvas& c, float top) {                        // what the ladies are making in front of the lens
    static Img wool; if (!wool.ok()) { wool.img.create(1440, 660, BL_FORMAT_PRGB32); wool.w = 1440; wool.h = 660; Canvas k; k.begin(wool.img, 1); k.c.clear_all(); static const char* C[6] = {"#c8453a", "#e8b23e", "#3f8f86", "#f0e2c4", "#5a5fa8", "#dd7a3a"}; for (int y = 0; y < 42; y++) for (int x = 0; x < 73; x++) { float px = x * 20 - 8, py = y * 15 + 8 + 7 * std::sin(x * 0.5f); k.strokeStyle(rgba(0, 0, 0, 0.35f)); k.lineWidth(11); k.lineCap(BL_STROKE_CAP_ROUND); k.beginPath(); k.moveTo(px, py); k.lineTo(px + 9, py + 13); k.lineTo(px + 18, py); k.stroke(); k.strokeStyle(C[(y / 4) % 6]); k.lineWidth(8.5); k.beginPath(); k.moveTo(px, py); k.lineTo(px + 9, py + 13); k.lineTo(px + 18, py); k.stroke(); } k.end(); }
    const double q = c.scale(); double y = std::round((top + 3 * std::sin(now * 2)) * q) / q; c.drawImage(wool, -60, y, 1440, 660); 
    float w1 = 9 * std::sin(now * 9); for (int i = 0; i < 2; i++) { float ax = i ? 1060 : 210, ay = y + 20 - 70 * (i ? 0.9f : 1), bx = i ? 610 : 655, by = y + 12 + (i ? -w1 : w1); c.lineCap(BL_STROKE_CAP_ROUND); for (int p = 0; p < 2; p++) { c.strokeStyle(p ? "#e3bd84" : "#8f6636"); c.lineWidth(p ? 3 : 9); c.beginPath(); c.moveTo(ax, ay - p * 2); c.lineTo(bx, by - p * 2); c.stroke(); } c.fillStyle(i ? "#3f8f86" : "#c8453a"); c.beginPath(); c.arc(ax, ay, 13, 0, U::TAU); c.fill(); c.fillStyle(rgba(255, 255, 255, 0.45f)); c.beginPath(); c.arc(ax - 4, ay - 5, 3.5f, 0, U::TAU); c.fill(); }
  }
};
}  // namespace
Show* makeWeather() { return new Weather; }
}  // namespace NT
