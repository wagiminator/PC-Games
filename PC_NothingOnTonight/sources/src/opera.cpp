// NOTHING ON TONIGHT, channel 9: opera. A tenor who has fourteen farewells in him, and cardboard as far as the eye can see
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { TENOR = 1, SOPRANO, SWAN, HORSE, HALF, FAR, DRAGON, SACK, LUSTRE, CONDUCTOR, PLAYER, PROMPTER, BOX, EATER, TOMATO, FLOWERS, BEETLE, DIVA };
const float FLOOR = 566, K = 0.48f, PIT = 742, MOONX = 1358, MOONY = 232;
struct Seat { float x, y; }; const Seat SEAT[12] = {{215, 292}, {215, 505}, {474, 131}, {474, 318}, {474, 492}, {2408, 124}, {2408, 318}, {2408, 492}, {2656, 290}, {2656, 502}, {215, 84}, {2656, 56}};

struct Opera : Show {
  float farT = 0, swanT = 0, sackT = 0, playT = 0, sopT = 0, dragonT = 0, moonY = 0, moonV = 0, curtain = 0, wrong = 0, boxT = 0; int deaths = 0, beetles = 0; bool moon = false, diva = false, told[6] = {}, allDead = false;
  Opera() : Show(OPERA, "opera") {}
  void begin() override {
    farT = 1; swanT = 7; sackT = 0; playT = 5; sopT = 15; dragonT = 20; moonY = moonV = curtain = wrong = 0; boxT = 2; deaths = beetles = 0; moon = diva = allDead = false; for (bool& b : told) b = false; cam = 800;
    Act& t = add(TENOR, 1420, FLOOR, K); t.depth = 600; Act& c = add(CONDUCTOR, 1440, PIT, 0.35f); c.depth = 700; Act& p = add(PROMPTER, 1170, 604, 0.22f); p.depth = 640; Act& l = add(LUSTRE, 1760, 150, 0.42f); l.hp = 3; l.depth = 560;
    for (float x : {1000.f, 2080.f}) { Act& s = add(SACK, x, 120, 0.25f); s.depth = 570; s.t = U::rand(5); }
    int n = host ? 2 : std::min(4, luggage.grannies); for (int i = 0; i < 12; i++) { int k = (i * 5 + 3) % 12; if (i >= 5 + n) break; Act& b = add(BOX, SEAT[k].x, SEAT[k].y, 0.18f); b.type = i < n ? 2 : i % 2; b.depth = 120; b.wait = U::rand(3, 12); b.t = U::rand(5); b.id += 0; }
    say("ten_intro", 3);
  }
  std::vector<std::string> script() override { return {T("I die, I die, I am nearly dead, hold my hat!", "Ich sterbe, ich sterbe, ich bin fast schon tot, halt mal den Hut!"), T("Cruel destiny! Who ordered the swan?", "Grausames Schicksal! Wer hat den Schwan bestellt?"), T("Farewell, my love, farewell, my soup, farewell, my second cousin!", "Leb wohl, Geliebte, leb wohl, Suppe, leb wohl, Großcousine!")}; }
  const char* silentCard() override { return T("He is singing. Be glad that you cannot hear it.", "Er singt. Seien Sie froh, dass man es nicht hört."); }
  float loudness() override { if (diva && left > 0) return 1; for (auto& a : acts) if (a.kind == SOPRANO) return 1; return wrong > 0 ? 1.f : 0.f; }
  Act* tenor() { for (auto& a : acts) if (a.kind == TENOR) return &a; return nullptr; }
  void aria(float x, int n) { static const int UP[14] = {0, 2, 4, 5, 7, 9, 11, 12, 11, 14, 12, 16, 14, 19}; fx("aah", 1, x, std::pow(2.f, UP[n % 14] / 12.f * 0.62f)); }
  void die(Act& t, double extra) {                            // once more, with feeling
    if (t.st != 0) return; t.st = 1; t.t = 0; deaths++; luggage.deaths = host ? luggage.deaths : deaths; aria(t.x, deaths - 1); points(t.x, t.y - 190, std::min(80, 8 + 5 * deaths) + extra);
    static const char* W[7] = {"ten_die", "ten_farewell", "ten_side", "ten_verse", "ten_mean", "ten_die", "ten_encore"}; say(W[(deaths - 1) % 7], 2);
    if (deaths == 5) note("five farewells", "fünf Abschiede"); if (deaths == 14) { points(t.x, t.y - 260, 250, "#ffd0ff"); pops.push_back({cam + NT::W / 2, 260, 0, T("LAST FAREWELL!", "LETZTER ABSCHIED!"), "#ffd0ff", 64}); note("all fourteen farewells", "alle vierzehn Abschiede"); fx("applause", 1); }
    const float tx = t.x; for (int i = 0; i < 3; i++) { Act& f = add(FLOWERS, tx + U::rand(-420, 420), PIT, 0.13f); f.type = U::random() < 0.5f; f.vy = -U::rand(620, 760); f.vx = (tx - f.x) * U::rand(0.55f, 0.9f); f.spin = U::rand(-6, 6); f.wait = FLOOR - U::rand(0, 24); f.depth = 690; }   // (t is no longer valid after this)
  }
  void plan(float dt) override {
    wrong = std::max(0.f, wrong - dt); if (moon && moonY < 470) { moonV += 900 * dt; moonY += moonV * dt; if (moonY >= 250 && moonV > 0) { moonY = 250; moonV *= -0.45f; fx("thud", 0.7f, MOONX); if (std::fabs(moonV) < 60) moonV = 0, moonY = 250.1f; } }
    if (over > 0) { curtain = std::min(1.f, curtain + dt * 0.7f); return; }
    if ((swanT -= dt) <= 0) { swanT = U::rand(8, 12); int dir = U::random() < 0.5f ? 1 : -1; bool horse = U::random() < 0.5f; Act& s = add(horse ? HORSE : SWAN, dir > 0 ? 560 : 2330, FLOOR + 6, horse ? 0.36f : 0.32f); s.dir = dir; s.depth = 590; if (!horse && !told[0]) { told[0] = true; say("ten_swan", 1); } }
    if ((dragonT -= dt) <= 0) { dragonT = U::rand(11, 15); Act& d = add(DRAGON, U::clamp(cam + U::rand(200, W - 200), 760, 2150), FLOOR + 190, 0.38f); d.depth = 610; d.dir = U::random() < 0.5f ? 1 : -1; }
    if ((playT -= dt) <= 0) { playT = U::rand(2.4f, 4.2f); float x = U::clamp(cam + U::rand(150, W - 150), 560, 2320); if (std::fabs(x - 1440) < 150) x += x < 1440 ? -170 : 170; Act& p = add(PLAYER, x, PIT + 190, 0.32f); p.type = U::random() < 0.5f; p.depth = 701; p.dir = x < 1440 ? 1 : -1; }
    if ((farT -= dt) <= 0) {                                  // the painted backdrop is inhabited, too
      farT = rush() ? U::rand(0.5f, 1) : U::rand(1.6f, 2.8f); int n = 0; for (auto& a : acts) n += a.kind == FAR; if (n < (rush() ? 9 : 5)) { int type = U::random() < 0.55f ? 0 : U::random() < 0.5f ? 1 : 2, dir = U::random() < 0.5f ? 1 : -1; Act& f = add(FAR, U::rand(1040, 1840), type == 0 ? U::rand(428, 476) : U::rand(150, 320), 1); f.type = type; f.dir = dir; f.s = type == 0 ? 0.05f + (f.y - 428) * 0.0008f : type == 1 ? U::rand(0.07f, 0.11f) : U::rand(0.13f, 0.18f); f.depth = 60; f.wait = U::rand(7, 12); }
    }
    if ((sackT -= dt) <= 0) { sackT = 9; int n = 0; for (auto& a : acts) n += a.kind == SACK; if (n < 3) { float sx = 0; for (int i = 0; i < 12; i++) { sx = U::rand(820, 2060); bool free = true; for (auto& a : acts) if (a.kind == SACK && std::fabs(a.x - sx) < 260) free = false; if (free) break; } Act& s = add(SACK, sx, -120, 0.25f); s.wait = 1; s.depth = 570; s.t = U::rand(5); } }
    if (!diva && (sopT -= dt) <= 0) { sopT = U::rand(13, 17); Act& s = add(SOPRANO, cam + W / 2 > 1440 ? 720 : 2170, FLOOR + 4, K); s.dir = s.x < 1440 ? 1 : -1; s.depth = 601; s.wait = s.x + s.dir * U::rand(160, 320); }
    if ((boxT -= dt) <= 0) { boxT = U::rand(3, 5); std::vector<int> v; for (auto& a : acts) if (a.kind == BOX && a.type == 1 && a.st == 0) v.push_back(a.id); if (!v.empty()) if (Act* b = find(U::pick(v))) { b->st = 2; b->t = 0; float x = b->x, y = b->y - 90; Act& t = add(TOMATO, x, y, 0.05f); t.vx = (cam + W / 2 + U::rand(-340, 340) - x) / 1.5f; t.vy = (U::rand(200, 460) - y) / 1.5f; t.depth = 898; fx("whoosh", 0.5f, x); } }
    const float when[3] = {70, 48, 30}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 600, 0.13f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 695; }
    if (!diva && left < 25) { diva = true; Act& d = add(DIVA, 1440, FLOOR + 420, 0.9f); d.hp = 8; d.depth = 650; say("ten_highc", 5); note("a goddess from the trapdoor", "eine Göttin aus der Versenkung"); }
  }
  void bonk(float x, float s) {                               // something heavy arrives on the stage
    fx("thud", 1, x, 0.7f); shake = std::max(shake, 0.5f * s); burst(x, FLOOR - 6, 10, 5, rgba(240, 226, 190, 1), 130, 40); std::vector<int> ids; for (auto& a : acts) if (std::fabs(a.x - x) < 95 * s && (a.kind == TENOR || a.kind == SWAN || a.kind == HORSE || a.kind == EATER || a.kind == SOPRANO)) ids.push_back(a.id);
    for (int id : ids) { Act* a = find(id); if (!a) continue; if (a->kind == TENOR) { if (a->st == 0) { note("a tenor under a sandbag", "ein Tenor unter dem Sandsack"); die(*a, 40); } } else if (a->kind == SOPRANO) { points(x, FLOOR - 240, 50); a->st = 9; a->vy = -420; a->spin = 3; a->depth = 930; } else struck(*a, a->x, a->y - 100); }
  }
  void crash(float x) { fx("glass", 1, x); A::sfx("crash", power == MUTE || host ? 0 : 0.7f, 0, 1.3f); }
  void out(Act& a, float up = 460) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-90, 90); a.spin = U::rand(1.5f, 4) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1100 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420) a.dead = true; return; }
    a.wait = a.kind == SOPRANO ? a.wait : a.wait - dt;
    switch (a.kind) {
      case TENOR:
        if (a.st == 0) { a.x += a.dir * 46 * dt; if (a.x < 1000) a.dir = 1; if (a.x > 1880) a.dir = -1; if (std::fmod(a.t, 3.7f) < dt && seen(a.x)) fx("aah", 0.28f, a.x, U::pick(std::vector<float>{1, 1.12f, 1.26f})); }
        else if (a.st == 1 && a.t > 0.7f) { a.st = 2; a.t = 0; } else if (a.st == 2 && a.t > 1.2f) { a.st = 3; a.t = 0; fx("thud", 0.8f, a.x); } else if (a.st == 3 && a.t > (deaths >= 14 ? 3.2f : 1.3f)) { a.st = 4; a.t = 0; fx("applause", 0.55f, a.x); } else if (a.st == 4 && a.t > 0.8f) { a.st = 0; a.t = 0; a.dir = U::random() < 0.5f ? 1 : -1; if (deaths >= 14) deaths = host ? 0 : 14; }
        break;
      case SOPRANO: case DIVA: {
        const bool big = a.kind == DIVA; if (big && a.st == 0) { a.y = std::max(FLOOR + 60.f, a.y - 190 * dt); if (a.y <= FLOOR + 60) { a.st = 1; a.t = 0; } break; }
        if (!big && a.st == 0) { a.x += a.dir * 120 * dt; if ((a.wait - a.x) * a.dir < 0) { a.st = 1; a.t = 0; fx("gust", 0.4f, a.x, 1.6f); } break; }
        if (a.st == 1 && a.t > (big ? 1.9f : 1.7f)) { a.st = 2; a.t = 0; fx("highc", 1, a.x); if (!told[1]) { told[1] = true; say("ten_highc", 2); } }
        else if (a.st == 2) { shake = std::max(shake, 0.18f); if (a.t > 0.75f && !a.a) { a.a = 1; smash(U::clamp(a.x - cam, 260, W - 260) + U::rand(-240, 240), U::rand(160, 430)); crash(a.x); pops.push_back({cam + W / 2, 330, 0, T("C!!!", "C!!!"), "#ffffff", 80}); for (auto& o : acts) if (o.kind == LUSTRE && o.st == 0) { o.hp = 1; } note("the high C", "das hohe C"); } if (a.t > 1.5f) { a.st = big ? 3 : 4; a.t = 0; a.a = 0; } }
        else if (a.st == 3) { if (a.t > 1.1f) { a.st = 1; a.t = 0; fx("gust", 0.5f, a.x, 1.5f); } } else if (a.st == 4) { a.x -= a.dir * 190 * dt; if (a.x < 480 || a.x > 2400) a.dead = true; }
        break; }
      case SWAN: a.x += a.dir * 150 * dt; if (std::fmod(a.t, 0.6f) < dt && seen(a.x)) fx("winch", 0.12f, a.x, 1.6f); if (a.x < 480 || a.x > 2400) a.dead = true; break;
      case HORSE: a.x += a.dir * 190 * dt; if (std::fmod(a.t, 0.5f) < dt && seen(a.x)) fx("gallop", 0.22f, a.x, 0.9f); if (a.x < 480 || a.x > 2400) a.dead = true; break;
      case FAR: a.x += a.dir * (a.type == 0 ? 22 : a.type == 1 ? 70 : 90) * dt; if (a.type) a.y += std::sin(a.age * 1.9f + a.id) * 20 * dt; if (a.x < 1020) a.dir = 1; if (a.x > 1860) a.dir = -1; if (a.wait <= 0) a.dead = true; break;
      case HALF: a.x += a.dir * 330 * dt; if (!seen(a.x, 300)) a.dead = true; break;
      case DRAGON: a.y = FLOOR + 190 - 210 * std::sin(U::clamp(a.t / 4.4f, 0, 1) * U::PI); a.x += a.dir * 34 * dt; if (a.t > 4.4f) a.dead = true; break;
      case SACK: if (a.st == 0) { if (a.y < 120) a.y = std::min(120.f, a.y + 120 * dt); } else { a.vy += 1700 * dt; a.y += a.vy * dt; if (a.y > FLOOR - 78) { float x = a.x; a.dead = true; burst(x, FLOOR - 20, 22, 5, rgba(226, 200, 140, 1), 260, 120); bonk(x, 1); } } break;
      case LUSTRE: if (a.st == 1) { a.vy += 1500 * dt; a.y += a.vy * dt; if (a.y > FLOOR - 90) { float x = a.x; a.dead = true; crash(x); burst(x, FLOOR - 60, 36, 0, rgba(255, 240, 190, 1), 560, 300); shake = 1.1f; say("ten_lustre", 4); note("the rented chandelier", "der gemietete Kronleuchter"); bonk(x, 1.5f); } } break;
      case CONDUCTOR: if (a.st == 1 && a.t > 3) { a.st = 0; a.t = 0; } break;
      case PLAYER: { float u = U::clamp(a.t / 0.3f, 0, 1) * U::clamp((3.1f - a.t) / 0.3f, 0, 1); a.y = PIT + 190 - 180 * U::backOut(u); if (std::fabs(a.t - 0.9f) < dt * 0.5f || std::fabs(a.t - 1.9f) < dt * 0.5f) { fx(a.type ? "drum" : "trombone", 0.55f, a.x); } if (a.t > 3.1f) a.dead = true; break; }
      case PROMPTER: a.y = 604 + (a.wait > 0 ? std::min(120.f, (6 - a.wait) * 260) * std::min(1.f, a.wait * 2) : 0); break;
      case BOX: if (a.st == 2 && a.t > 0.7f) a.st = 0; if (a.st == 1 && a.t > 4) { a.st = 0; } break;
      case EATER: if (a.t > 7) { a.dead = true; } break;
      case TOMATO: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.10f + a.t * 0.9f); a.rot += 7 * dt; if (a.t > 1.5f) { a.dead = true; fx("splat", 0.9f, a.x); if (!host || host->ch == FINALE) splat(a.x - cam, a.y, 1); note("a tomato, well aimed", "eine Tomate, gut gezielt"); } break;
      case FLOWERS: if (a.st == 0) { a.vy += 900 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.vy > 0 && a.y > a.wait) { a.y = a.wait; a.st = 1; a.t = 0; a.rot = a.rot > 0 ? 1.4f : -1.4f; } } else if (a.t > 5) a.dead = true; break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = a.dir < 0; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case TENOR: p.flip = a.st == 0 && a.dir < 0; p.img = a.st == 0 ? (deaths % 3 == 2 ? "ten_stab" : "ten_sing") : a.st == 1 ? "ten_hit" : a.st == 2 ? "ten_knee" : a.st == 3 ? "ten_dead" : "ten_bow"; if (a.st == 0) { p.rot = 0.05f * std::sin(a.age * 3.1f); p.dy = -2 * std::fabs(std::sin(a.age * 6)); } if (a.st == 1) p.rot = 0.12f * std::sin(a.t * 9); if (a.st == 3 && std::fmod(a.t, 0.9f) < 0.1f) p.dy = -5; break;
      case SOPRANO: p.flip = false; p.img = a.st == 9 ? "sop_fall" : a.st == 1 ? "sop_in" : a.st == 2 ? "sop_sing" : "sop_sing"; if (a.st == 1) { p.sx = p.sy = 1; p.k *= 1 + 0.10f * std::floor(a.t * 6) / 10; p.rot = 0.03f * std::sin(a.t * 34); } if (a.st == 2) p.rot = 0.04f * std::sin(a.t * 48); if (a.st == 4 || a.st == 0) p.dy = -5 * std::fabs(std::sin(a.age * 8)); break;
      case DIVA: p.flip = false; p.img = a.st == 9 ? "sop_fall" : a.st == 1 ? "sop_in" : "sop_sing"; p.rot = a.wait > 0 ? 0.07f * std::sin(a.age * 50) : a.st == 2 ? 0.03f * std::sin(a.t * 48) : 0.02f * std::sin(a.age * 2); break;
      case SWAN: p.img = "swan"; p.rot += a.st == 9 ? 0 : 0.03f * std::sin(a.t * 7); break;
      case HORSE: p.img = "horse"; p.dy = -7 * std::fabs(std::sin(a.t * 9)); p.rot = 0.03f * std::sin(a.t * 9); break;
      case FAR: p.stand = a.st != 9 && a.type == 0; p.img = a.type == 0 ? "swan" : a.type == 1 ? "dragon" : std::fmod(a.age, 0.34f) < 0.17f ? "bird1" : "bird2"; if (a.type == 2) p.flip = a.dir < 0; if (a.st != 9) { p.alpha = U::clamp(std::min(a.age, a.wait) * 1.5f, 0, 1); if (a.type == 1) p.rot = 0.16f * std::sin(a.age * 5) + 0.0001f; } break;
      case HALF: p.img = a.type ? "horse_f" : "horse_b"; p.flip = a.type ? a.dir < 0 : a.dir > 0; p.dy = -12 * std::fabs(std::sin(a.t * 15)); break;
      case DRAGON: p.img = "dragon"; p.rot = 0.13f * std::sin(a.t * 5); break;
      case SACK: p.flip = false; p.stand = false; p.img = "sack"; if (a.st == 0) p.rot = 0.05f * std::sin(a.age * 1.6f); break;
      case LUSTRE: p.flip = false; p.stand = false; p.img = "lustre"; p.rot = a.st ? a.rot : 0.05f * std::sin(a.age * 1.1f) * (4 - a.hp); break;
      case CONDUCTOR: p.flip = false; p.img = a.st ? "con_rage" : "con_back"; p.rot = (a.st ? 0.07f : 0.045f) * std::sin(a.age * (a.st ? 22 : 5.2f)); break;
      case PLAYER: p.img = a.type ? "timpani" : "trombone"; p.rot = 0.04f * std::sin(a.t * 9); if (a.type) p.flip = false; break;
      case PROMPTER: p.flip = false; p.img = "prompt"; break;
      case BOX: p.flip = a.x > 1440 ? a.type == 1 : a.type == 0; if (a.type == 2) { p.img = a.st == 1 ? "rage" : "knit"; p.k *= 1.15f; p.flip = a.x > 1440; } else p.img = a.type ? "old_lady" : "old_man"; if (a.st == 1) { p.rot = a.type == 2 ? 0 : 1.1f; p.dy = a.type == 2 ? -14 * std::fabs(std::sin(a.t * 9)) : 20; } else if (a.type == 2) p.dy = 12 - 2 * std::fabs(std::sin(a.age * 5)); break;
      case EATER: p.flip = false; p.img = "hand_eat"; p.stand = false; break;
      case TOMATO: p.stand = false; p.img = "tomato"; break;
      case FLOWERS: p.stand = false; p.img = a.type ? "roses" : "tomato"; p.k = a.type ? a.s * 1.7f : a.s; break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st != 9 && a.kind != FLOWERS && a.kind != HALF && !(a.kind == PROMPTER && a.wait > 0) && !(a.kind == BOX && a.st == 1) && !(a.kind == SACK && a.st) && !(a.kind == LUSTRE && a.st) && !(a.kind == SOPRANO && a.st == 4) && !(a.kind == DIVA && a.st == 0); }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case TENOR: if (a.st == 0) { die(a, 0); return; } if (a.st < 3) { points(a.x, y - 40, 5); a.t += 0.8f; aria(a.x, deaths + 2); return; } if (a.st == 3) { points(a.x, y - 60, 1); a.t = 0; say(U::random() < 0.5f ? "pro_dead" : "pro_verses", 3); fx("thud", 0.5f, a.x); note("somebody who was dead already", "einer, der schon tot war"); return; } points(a.x, y - 40, 20); a.st = 0; a.t = 0; die(a, 0); return;
      case SOPRANO: points(a.x, y - 40, a.st == 1 ? 45 : 20); fx("yelp", 0.9f, a.x, 1.5f); if (a.st == 1) { fx("fall", 0.5f, a.x, 1.4f); note("a high C, prevented", "ein hohes C, verhindert"); } out(a, 430); return;
      case DIVA: a.hp--; a.wait = 0.4f; points(a.x + U::rand(-90, 90), y - 30, 30, "#ffd0ff"); fx("gong", 0.5f, a.x, 1.3f + 0.06f * (8 - a.hp)); burst(x, y, 10, 0, rgba(255, 226, 140, 1), 300); if (a.st == 1) { a.st = 3; a.t = 0; a.a = 0; } if (a.hp <= 0) { points(a.x, a.y - 420, 250, "#ffd0ff"); out(a, 700); a.spin = 1.2f; fx("highc", 0.9f, a.x, 0.6f); shake = 1.4f; fx("applause", 1); } return;
      case FAR: points(a.x, y - 24, 16); fx(a.type == 1 ? "snort" : a.type == 2 ? "flap" : "wheeze", 0.6f, a.x, 1.7f); burst(x, y, 8, 3, a.type == 1 ? rgba(110, 170, 70, 1) : rgba(250, 248, 240, 1), 200); out(a, 260); a.depth = 61; note("scenery that is alive", "eine Kulisse, die lebt"); return;
      case SWAN: points(a.x, y - 40, 25); fx("wheeze", 0.9f, a.x, 1.3f); burst(x, y, 14, 3, rgba(250, 248, 240, 1), 280); out(a, 520); return;
      case HORSE: { points(a.x, y - 40, 30); fx("yelp", 0.9f, a.x); burst(x, y, 10, 3, rgba(190, 150, 90, 1), 260); float ax = a.x, ay = a.y, s = a.s; int d = a.dir; a.dead = true; for (int i = 0; i < 2; i++) { Act& h = add(HALF, ax + (i ? 60 : -60) * d, ay, s); h.type = i; h.dir = i ? d : -d; h.depth = 591 + i; } note("a horse in two halves", "ein Pferd in zwei Hälften"); return; }
      case DRAGON: points(a.x, y - 40, 20); fx("snort", 0.8f, a.x, 1.3f); out(a, 420); return;
      case SACK: points(a.x, y + 40, 5); a.st = 1; a.vy = 60; fx("whoosh", 0.7f, a.x); burst(a.x, 30, 5, 2, rgba(190, 160, 110, 1), 120); return;
      case LUSTRE: points(a.x, y + 30, 15); fx("glass", 0.5f, a.x, 1.7f); burst(x, y, 12, 0, rgba(255, 246, 210, 1), 260); if (--a.hp <= 0) { points(a.x, y + 90, 80, "#a8ffb0"); a.st = 1; a.vy = 40; a.spin = 0.6f; fx("fall", 0.6f, a.x); } return;
      case CONDUCTOR: if (a.st) { points(a.x, y - 40, 5); fx("sour", 0.6f, a.x, 1.3f); return; } points(a.x, y - 40, 20); a.st = 1; a.t = 0; wrong = 5; fx("sour", 1, a.x); note("a conductor in a temper", "ein Dirigent außer sich"); return;
      case PLAYER: points(a.x, y - 40, 15); fx(a.type ? "drum" : "trombone", 1, a.x, a.type ? 0.6f : 1.6f); out(a, 560); return;
      case PROMPTER: points(a.x, y - 40, 20); a.wait = 6; fx("thud", 0.6f, a.x); say("pro_text", 2); return;
      case BOX: points(a.x, y - 30, a.type == 2 ? 30 : 20); a.st = 1; a.t = 0; if (a.type == 2) { fx("boing", 0.8f, a.x); note("a granny in the royal box", "eine Oma in der Königsloge"); } else fx("yelp", 0.6f, a.x, a.type ? 1.6f : 1); return;
      case EATER: points(a.x, y - 40, 40); fx("yelp", 0.9f, a.x); out(a, 500); return;
      case TOMATO: points(a.x, y - 30, 20); fx("splat", 0.8f, a.x, 1.2f); burst(x, y, 20, 0, rgba(220, 50, 34, 1), 380); a.dead = true; return;
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  bool scenery(float x, float y) override {
    float dx = x - MOONX, dy = y - MOONY; if (!moon && dx * dx + dy * dy < 46 * 46) { moon = true; moonV = 0; points(x, y - 50, 80, "#ffe9a0"); fx("winch", 0.8f, x, 1.4f); note("the moon, which was only hooked on", "der Mond, der nur eingehängt war"); Act& e = add(EATER, MOONX + 2, MOONY + 4, 0.165f); e.depth = 10; return true; }
    return false;
  }
  void finish() override { say("ten_end", 9); for (auto& a : acts) if (a.kind == TENOR) { a.st = 3; a.t = -5; } }
  void hud(Canvas& c) override { std::string s = T("FAREWELL ", "ABSCHIED ") + std::to_string(std::max(1, std::min(14, deaths + 1))) + T(" OF 14", " VON 14"); hand(c, s, 46, 82, 28, "#00200a", Align::Left, 360); hand(c, s, 44, 80, 28, "#ffe27a", Align::Left, 360); }
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q; c.drawImage(pic("opera", "world"), x, 0, WORLD, H);
    if (moon) { float mx = MOONX - cam; c.fillStyle("#1c1510"); c.beginPath(); c.arc(mx, MOONY, 47, 0, U::TAU); c.fill(); Canvas& k = c; k.fillStyle("#d9c89a"); k.beginPath(); k.arc(mx + moonY * 0.18f, MOONY + moonY, 46, 0, U::TAU); k.fill(); k.fillStyle("#f6ecc6"); k.beginPath(); k.arc(mx + moonY * 0.18f, MOONY + moonY, 42, 0, U::TAU); k.fill(); k.fillStyle(rgba(190, 170, 120, 0.45f)); for (int i = 0; i < 5; i++) { k.beginPath(); k.arc(mx + moonY * 0.18f - 22 + 11 * i, MOONY + moonY - 14 + (i * 17) % 31, 5 + (i * 3) % 6, 0, U::TAU); k.fill(); } }
  }
  void front(Canvas& c) override {
    for (auto& a : acts) if ((a.kind == SOPRANO || a.kind == DIVA) && a.st == 1 && seen(a.x, 100)) { float u = a.t / 1.8f, x = a.x - cam, y = a.y - (a.kind == DIVA ? 440 : 250) * 0.9f, r = (a.kind == DIVA ? 150 : 95) * (1.3f - u * 0.6f); c.strokeStyle(rgba(255, 80, 60, 0.45f + 0.5f * u)); c.lineWidth(6); c.beginPath(); c.arc(x, y, r, -U::PI / 2, -U::PI / 2 + U::TAU * std::min(1.f, u)); c.stroke(); }
    if (curtain > 0) { float h = 660 * U::backOut(curtain) ; const double q = c.scale(); for (int i = 0; i < 32; i++) { double x = std::round(i * 40 * q) / q; c.fillStyle(linear(x, 0, x + 40, 0).stop(0, "#5c0d14").stop(0.45, "#b3202a").stop(1, "#6a1018")); c.fillRect(x, -20, 40 + 1 / q, h + 20); } c.fillStyle(linear(0, h - 26, 0, h + 8).stop(0, "#f0c860").stop(1, "#9a6a20")); c.fillRect(0, h - 26, W, 20); for (int i = 0; i < 128; i++) { c.fillStyle(i & 1 ? "#d8a83c" : "#f0cc6a"); c.fillRect(i * 10, h - 8, 9, 20 + 4 * std::sin(now * 3 + i * 0.5f)); } }
  }
};
}  // namespace
Show* makeOpera() { return new Opera; }
}  // namespace NT
