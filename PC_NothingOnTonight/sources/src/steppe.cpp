// NOTHING ON TONIGHT, channel 4: the shy giants of the steppe
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
namespace {
enum Kind { PIANO = 1, MOVERS, TUBA, HARP, ACCORDION, BIRD, BEETLE, ORGAN, TREE, NARRATOR, PLANT, BALL };
enum Type { BLACK = 0, BROWN, WHITE, TOY };
struct Lane { float y, s; int pts; };
const Lane LANE[6] = {{392, 0.15f, 25}, {422, 0.23f, 20}, {455, 0.34f, 15}, {596, 0.60f, 8}, {650, 0.78f, 6}, {700, 0.98f, 5}};
const float K = 0.70f, TREEX = 610, SUNX = 905, SUNY = 322;
// Fuer Elise, as semitones from A4: one note for every hit in a row
const int ELISE[] = {7, 6, 7, 6, 7, 2, 5, 3, 0, -9, -5, 0, 2, -5, -1, 2, 3};

struct Steppe : Show {
  float spawn = 0, flock = 0, sun = 0, dark = 0, organT = 0; int tune = 0, moverN = 0, beetles = 0, herdN = 0; bool ran = false, organ = false, heard = false, toldTuba = false, toldMovers = false, toldHit = false, elise = false, dusk = false, endTalk = false;
  Steppe() : Show(0, "steppe") {}

  /* ---------- cast ---------- */
  Act& piano(int lane, float x, int type, int dir, int st) { Act& a = add(PIANO, x, LANE[lane].y, LANE[lane].s); a.type = type; a.mult = lane; a.dir = dir; a.st = st; a.t = U::rand(6); a.wait = U::rand(1, 3); if (type == TOY) a.s *= 0.8f; if (type == BROWN) a.hp = 2; return a; }
  bool onLake(float x, float y) { return y > 462 && y < 548 && x > 1230 && x < 2380; }
  void begin() override {
    spawn = 0; flock = 3; sun = 0; dark = 0; organT = 0; tune = 0; moverN = beetles = herdN = 0; ran = organ = heard = toldTuba = toldMovers = toldHit = elise = dusk = endTalk = false;
    Act& t = add(TREE, TREEX, 604, 0.86f); t.hp = 999; Act& n = add(NARRATOR, TREEX + 92, 356, 0.34f); n.depth = 605;
    struct P { const char* n; float x, y, k; }; static const P plants[] = {{"mound", 2080, 590, 0.24f}, {"bush", 300, 470, 0.11f}, {"bush", 1120, 618, 0.24f}, {"bush", 2540, 640, 0.3f}, {"mound", 1010, 430, 0.06f}, {"bush", 2660, 436, 0.07f}, {"grass", 420, 628, 0.2f}, {"grass", 1500, 640, 0.22f}, {"grass", 2290, 660, 0.24f}, {"grass", 90, 668, 0.3f}};
    for (auto& p : plants) { Act& a = add(PLANT, p.x, p.y, p.k); a.type = p.n[0] == 'm' ? 0 : p.n[0] == 'b' ? 1 : 2; }
    Act& tuba = add(TUBA, 1610, 566, 0.5f); tuba.wait = 3; Act& h = add(HARP, 1940, 470, 0.34f); h.dir = 1; Act& h2 = add(HARP, 2290, 462, 0.28f); h2.dir = -1;
    piano(3, 1290, BLACK, -1, 1); piano(3, 1060, TOY, -1, 0); piano(1, 1120, BLACK, 1, 1); piano(1, 1450, WHITE, 1, 0); piano(0, 1250, BLACK, -1, 0); piano(0, 1680, BLACK, 1, 1); piano(2, 420, BROWN, 1, 1); piano(4, 2300, BROWN, -1, 1);
    say("nar_intro", 3);
  }
  std::vector<std::string> script() override { return {T("Here, where no film crew has ever been, live the shy giants of the steppe.", "Hier, wo noch nie ein Filmteam war, leben die scheuen Riesen der Steppe."), T("Their natural enemy is the furniture removal company.", "Ihr natürlicher Feind ist die Möbelspedition."), T("In spring they shed their keys and grow new ones.", "Im Frühling werfen sie die Tasten ab und bekommen neue."), T("An adult concert grand eats forty kilograms of sheet music a day.", "Ein ausgewachsener Konzertflügel frisst täglich vierzig Kilogramm Notenpapier.")}; }
  const char* silentCard() override { return T("The herd suspects nothing.", "Die Herde ahnt nichts."); }
  float loudness() override { return (organ && left > 0) || (left < 52 && left > 39) ? 1.f : 0.f; }

  void plan(float dt) override {
    if (over > 0) return;
    int herd = 0; bool tubaHere = false, movers = false, teller = false; for (auto& a : acts) { if (a.kind == PIANO && a.st < 8) herd++; if (a.kind == TUBA) tubaHere = true; if (a.kind == MOVERS) movers = true; if (a.kind == NARRATOR) teller = true; }
    if (!heard && left < 80) { heard = true; say("nar_herd", 2); }
    spawn -= dt; if (spawn <= 0 && herd < (rush() ? 11 : 7)) { spawn = U::rand(0.5f, 1.2f); herdN++; int lane = U::pick(std::vector<int>{0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4}); float x = offscreen(160); if (onLake(x, LANE[lane].y)) x += 1200 * (x < 1800 ? -1 : 1) * 0.9f; int type = herdN % 7 == 3 ? WHITE : herdN % 5 == 4 ? BROWN : BLACK; int dir = x < cam ? 1 : -1; if (U::random() < 0.25f) dir = -dir; Act& p = piano(lane, x, type, dir, U::random() < 0.25f && lane > 1 ? 4 : 0); if (type == BLACK && herdN % 3 == 0 && lane > 1) { float px = p.x - p.dir * 250 * p.s, ps = p.s; Act& c = piano(lane, px, TOY, dir, 0); c.s = ps * 0.8f; } }
    flock -= dt; if (flock <= 0) { flock = U::rand(6, 9); int dir = U::random() < 0.5f ? 1 : -1; float x = dir > 0 ? cam - 120 : cam + W + 120, y = U::rand(90, 240), s = U::rand(0.14f, 0.26f); for (int i = 0; i < 5; i++) { Act& b = add(BIRD, x - dir * (std::abs(i - 2) * 70 + U::rand(20)), y + (i - 2) * 38, s); b.dir = dir; b.vx = dir * U::rand(150, 175); b.t = U::rand(3); b.depth = 360; } }
    if (std::fmod(now, 11.f) < dt) { int dir = U::random() < 0.5f ? 1 : -1; Act& k = add(ACCORDION, dir > 0 ? cam - 200 : cam + W + 200, U::rand(625, 690), U::rand(0.24f, 0.46f)); k.dir = dir; }
    if (!tubaHere && std::fmod(now, 17.f) < dt) { Act& t = add(TUBA, 1610, 566, 0.5f); t.wait = 2.5f; }
    if (!teller && std::fmod(now, 9.f) < dt) { Act& n = add(NARRATOR, TREEX + 92, 356, 0.34f); n.depth = 605; }
    if (!movers && ((moverN == 0 && left < 74) || (moverN > 0 && std::fmod(now, 13.f) < dt))) for (auto& a : acts) if (a.kind == PIANO && a.type == BLACK && a.st < 3 && a.mult >= 3 && a.x > cam - 500 && a.x < cam + W + 500) { int id = a.id; bool left_ = a.x - cam > W / 2; float x = left_ ? cam - 160 : cam + W + 160, y = a.y, s = a.s; Act& m = add(MOVERS, x, y + 1, s * 0.66f); m.type = id; m.dir = left_ ? 1 : -1; moverN++; if (!toldMovers) { toldMovers = true; say("nar_movers", 2); } break; }
    const float when[3] = {77, 55, 33}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 682, 0.15f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 705; }
    if (!ran && left < 51) { ran = true; say("nar_run", 3); note("a stampede", "eine Stampede"); }
    if (ran && left > 43) { shake = std::max(shake, 0.25f); if (std::fmod(now, 0.42f) < dt) { fx("gallop", 0.8f, cam + U::rand(W), U::rand(0.85f, 1.15f)); int lane = U::randi(1, 5); int type = U::random() < 0.18f ? TOY : U::random() < 0.2f ? WHITE : U::random() < 0.25f ? BROWN : BLACK; Act& p = piano(lane, cam + W + U::rand(150, 320), type, -1, 3); p.hp = 1; p.wait = 99; } }
    if (!organ && left < 27) { organ = true; Act& o = add(ORGAN, std::min(WORLD - 150, cam + W + 330), 610, 0.82f); o.hp = 7; o.depth = 611; say("nar_organ", 4); note("the great organ, filmed for the first time", "die große Orgel, zum ersten Mal gefilmt"); }
    /* the sun */
    if (dusk) { sun += dt * (sun < 1 ? 1.3f : 0); dark = std::min(1.f, dark + dt * 1.2f); if ((organT += dt) > 12) { dusk = false; organT = 0; A::sfx("winch", power == MUTE ? 0 : 0.8f); } }
    else { sun = std::max(0.f, sun - dt * 0.45f); if (sun < 0.5f) dark = std::max(0.f, dark - dt * 1.4f); }
  }

  void away(Act& a) { if (a.x < -420 || a.x > WORLD + 420 || a.y > H + 520 || a.y < -500) a.dead = true; }
  void out(Act& a, float up = 430) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-60, 60); a.spin = U::rand(1.5f, 4) * (U::random() < 0.5f ? -1 : 1); a.depth = 940; fx("fall", 0.5f, a.x, U::rand(0.9f, 1.15f)); }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1150 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 200 && a.kind == PIANO && !a.a) { a.a = 1; fx("crash", 0.45f, a.x, U::rand(0.85f, 1.2f)); } if (a.y > H + 420) a.dead = true; return; }
    switch (a.kind) {
      case PIANO: {
        float walk = (24 + 46 * a.s) * (a.type == TOY ? 1.2f : 1), run = (110 + 430 * a.s) * (a.type == WHITE ? 1.35f : 1);
        if (a.st == 5) { a.rot = 0.03f * std::sin(a.t * 30); if (a.t > 0.55f) { float k = a.t - 0.55f; a.s += dt * (1.1f + k * 2.6f); a.x += (cam + W / 2 - a.x) * dt * 2.4f; a.y += (790 - a.y) * dt * 2.2f; a.depth = 930; if (a.s > 2.7f) { a.dead = true; smash(U::clamp(a.x - cam, 260, W - 260) + U::rand(-90, 90), U::rand(250, 430)); A::sfx("glass", power == MUTE ? 0 : 1); fx("crash", 1, a.x, 0.7f); shake = 1; pops.push_back({cam + W / 2, 300, 0, T("CRACK!", "KRACKS!"), "#ffffff", 76}); note("a cracked screen", "ein Sprung in der Scheibe"); } } return; }
        a.wait -= dt;
        if (a.st == 0) { a.x += a.dir * walk * dt; if (a.wait <= 0) { a.st = onLake(a.x, a.y) ? 0 : 1; a.wait = U::rand(2, 4.5f); } }
        else if (a.st == 1) { if (a.wait <= 0) { a.st = 2; a.wait = U::rand(0.6f, 1.2f); } }
        else if (a.st == 2) { if (a.wait <= 0) { a.st = a.a > 0 ? 3 : 0; a.a = 0; a.wait = a.st == 3 ? U::rand(1.6f, 3) : U::rand(2, 5); } }
        else if (a.st == 3) { a.x += a.dir * run * dt; if (a.s > 0.5f && U::chance(0.16f)) burst(a.x - a.dir * 60 * a.s, a.y - 4, 1, 5, rgba(214, 170, 110, 1), 20, 20); if (onLake(a.x, a.y) && U::chance(0.5f)) burst(a.x, a.y - 4, 2, 4, rgba(220, 236, 250, 0.9f), 120, 160); if (a.wait <= 0) { a.st = 0; a.wait = U::rand(2, 4); } }
        else if (a.st == 4) { if (a.wait <= -12) { a.st = 2; a.wait = 1; } }
        away(a); break; }
      case MOVERS: {
        if (a.st == 0) { Act* p = find(a.type); a.x += a.dir * (95 + 60 * a.s) * dt; if (!p || p->st >= 5) { a.st = 2; break; } if ((p->x - a.x) * a.dir < 30) { int id = p->id; for (auto& q : acts) if (q.id == id) q.dead = true; a.st = 1; a.t = 0; fx("heave", 0.8f, a.x); if (cam + W / 2 > a.x) a.dir = -1; else a.dir = 1; } }
        else if (a.st == 1) { if (a.t > 0.5f) a.x += a.dir * 130 * dt; if (!seen(a.x, 200)) { a.dead = true; note("one piano, removed by professionals", "ein Klavier, fachgerecht abtransportiert"); } } else { a.x += a.dir * 150 * dt; if (!seen(a.x, 260)) a.dead = true; } break; }
      case TUBA: {
        if (a.st == 8) { a.vy -= 520 * dt; a.y += a.vy * dt; a.x += std::sin(a.t * 9) * 90 * dt; a.rot = 0.12f * std::sin(a.t * 11); burst(a.x, a.y, 3, 4, rgba(205, 228, 250, 0.95f), 90, -260); if (a.y < -320) a.dead = true; break; }
        a.wait -= dt; if (a.wait <= 0) { a.st = !a.st; a.wait = a.st ? 2.2f : 3.6f; if (a.st) { fx("tuba", seen(a.x, 200) ? 0.8f : 0.25f, a.x, U::rand(0.94f, 1.06f)); if (!toldTuba && seen(a.x)) { toldTuba = true; say("nar_tuba", 1); } } }
        if (a.st && seen(a.x, 200)) burst(a.x + 58, a.y - 196, 3, 4, rgba(210, 230, 250, 0.95f), 120, 420); break; }
      case HARP: a.x += a.dir * 20 * dt; if (a.x < 1500 || a.x > 2500) a.dir = a.x < 1500 ? 1 : -1; break;
      case ACCORDION: a.x += a.dir * (std::fmod(a.t, 1.2f) > 0.6f ? 120 : 0) * dt; away(a); break;
      case BIRD: a.x += a.vx * dt; a.y += std::sin(a.t * 2.4f) * 16 * dt; if (!seen(a.x, 700)) a.dead = true; break;
      case BALL: a.vy += 900 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > a.wait) { a.y = a.wait; a.vy *= -0.4f; a.vx *= 0.6f; a.spin *= 0.5f; } if (a.t > 3) a.dead = true; break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      case ORGAN: { bool stepping = std::fmod(a.t, 1.1f) < 0.55f; a.wait = std::max(0.f, a.wait - dt); if (a.wait <= 0) a.x -= (stepping ? 92 : 22) * dt; if (std::fmod(a.t, 1.1f) < dt && seen(a.x, 400)) { shake = std::max(shake, 0.42f); fx("stomp", 0.9f, a.x); } if (U::chance(0.06f)) burst(a.x + U::rand(-120, 120), a.y - 400, 1, 5, rgba(255, 255, 255, 1), 30, 60); if (a.x < -500) a.dead = true; break; }
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = K * a.s; p.flip = a.dir > 0; p.rot = a.rot; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case PIANO: {
        bool br = a.type == BROWN, wh = a.type == WHITE, toy = a.type == TOY; const char* walk = br ? "up_stand" : wh ? "white" : toy ? "toy1" : "pi_alert"; const char* r1 = br ? "up_run" : wh ? "white" : toy ? "toy2" : "pi_run1"; const char* r2 = br ? "up_stand" : wh ? "white" : toy ? "toy1" : "pi_run2";
        if (a.st == 9) { p.img = br ? "up_run" : wh ? "white" : toy ? "toy2" : "pi_hit"; break; }
        if (a.st == 5) { p.img = a.t < 0.55f ? "up_stand" : std::fmod(a.t, 0.2f) < 0.1f ? "up_run" : "up_stand"; p.dy = -std::fabs(std::sin(a.t * 16)) * 22 * a.s; break; }
        if (a.st == 0) { bool odd = std::fmod(a.t, 0.7f) < 0.35f; p.img = odd ? walk : br ? "up_run" : toy ? "toy2" : wh ? "white" : "pi_run1"; p.dy = -std::fabs(std::sin(a.t * U::PI / 0.35f)) * 5 * a.s; }
        else if (a.st == 1) { p.img = br || wh || toy ? walk : "pi_graze"; if (br || wh || toy) p.dy = 0; }
        else if (a.st == 2) { p.img = a.a > 0 && !br && !wh && !toy ? "pi_rear" : walk; }
        else if (a.st == 3) { bool odd = std::fmod(a.t, 0.26f) < 0.13f; p.img = odd ? r1 : r2; p.dy = -std::fabs(std::sin(a.t * U::PI / 0.13f * 0.5f)) * 26 * a.s; if (a.s > 0.5f) p.rot = 0.05f * std::sin(a.t * U::TAU / 0.26f); }
        else p.img = br || wh || toy ? walk : "pi_sleep"; break; }
      case MOVERS: p.flip = a.dir < 0; p.k = K * a.s * 1.25f; p.img = a.st == 9 ? "mov_hit" : a.st == 1 ? "mov_carry" : "mov_sneak"; p.dy = a.st == 9 ? 0 : -std::fabs(std::sin(a.t * (a.st == 1 ? 7 : 4))) * 7; break;
      case TUBA: p.flip = false; p.img = a.st == 1 ? "tuba2" : a.st == 0 ? "tuba1" : "tuba2"; if (a.st == 1) p.dy = 3 * std::sin(a.t * 40); break;
      case HARP: p.img = "harp"; p.dy = -std::fabs(std::sin(a.t * 3)) * 4; break;
      case ACCORDION: p.img = a.st == 9 || std::fmod(a.t, 1.2f) > 0.6f ? "acc2" : "acc1"; if (a.st == 9) { p.sx = 1 + 1.4f * std::max(0.f, 1 - a.t * 2.2f); p.sy = 1.0001f; } break;
      case BIRD: p.flip = a.dir < 0; p.stand = false; p.img = std::fmod(a.t, 0.34f) < 0.17f ? "bird1" : "bird2"; break;
      case BALL: p.stand = false; p.img = "bird2"; p.sx = 0.55f; p.sy = 0.5f; break;
      case BEETLE: p.img = "beetle"; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      case ORGAN: p.flip = false; p.img = "organ"; if (a.st != 9) { p.dy = -std::fabs(std::sin(a.t * U::PI / 1.1f)) * 12; p.rot = 0.02f * std::sin(a.t * U::PI / 0.55f) + (a.wait > 0 ? 0.05f * std::sin(a.t * 50) : 0); } break;
      case TREE: p.flip = false; p.img = "tree"; if (a.wait > 0) p.rot = 0; break;
      case NARRATOR: p.flip = false; p.img = a.st == 9 ? "nar_fall" : "nar_tree"; p.stand = false; break;
      case PLANT: p.k = a.s; p.flip = false; p.img = a.type == 0 ? "mound" : a.type == 1 ? "bush" : "grass"; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st < 8 && a.kind != PLANT && a.kind != TREE && a.kind != BALL; }

  /* ---------- hits ---------- */
  void melody(Act& a) { int n = (int)(sizeof ELISE / sizeof *ELISE); int semi = ELISE[tune % n]; A::sfx(semi >= 0 ? "note_hi" : "note_lo", power == MUTE ? 0 : 1, 0, std::pow(2.f, (semi >= 0 ? semi - 3 : semi + 5) / 12.f)); tune++; if (tune == 9) { points(a.x, a.y - 120, 90, "#9fe8ff"); pops.push_back({cam + W / 2, 250, 0, T("FÜR ELISE!", "FÜR ELISE!"), "#9fe8ff", 64}); note("nine bars of Beethoven, shot by hand", "neun Töne Beethoven, von Hand geschossen"); if (!elise) { elise = true; say("nar_elise", 3); } } }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case PIANO: {
        int base = LANE[a.mult].pts; if (a.type == TOY) { points(a.x, y - 30, -30); out(a, 520); fx("sour", 0.9f, a.x); tune = 0; say("nar_calf", 2); note("one little one, and nobody is proud of it", "ein Kleines, und niemand ist stolz darauf"); stow(TOY); for (auto& o : acts) if (o.kind == PIANO && o.id != a.id && o.st < 3 && std::fabs(o.x - a.x) < 700) { o.st = 2; o.a = 1; o.wait = 0.3f; } return; }
        if (a.type == BROWN && a.hp-- > 1 && a.st != 5) { a.st = 5; a.t = 0; points(a.x, y - 30, 5); fx("snort", 1, a.x); return; }
        double v = a.st == 5 ? 60 : base * (a.type == WHITE ? 2.5 : 1) * (a.st == 3 ? 1.5 : 1) * (dark > 0.5f ? 2 : 1); points(a.x, y - 30, std::round(v)); stow(a.type); melody(a); fx("plonk", 0.6f, a.x, U::rand(0.85f, 1.2f)); burst(x, y, (int)(5 + 12 * a.s), 1, rgba(250, 248, 238, 1), 220 + 260 * a.s, 260); if (a.type == BROWN) burst(x, y, 6, 3, rgba(120, 74, 40, 1), 260); out(a, 260 + 260 * a.s); if (!toldHit) { toldHit = true; say("nar_hit", 2); } return; }
      case MOVERS: points(a.x, y - 40, a.st == 1 ? 45 : 30); fx("yelp", 0.9f, a.x); if (a.st == 1) { int dir = -a.dir; float ax = a.x, as = a.s / 0.66f; int lane = 3; for (int i = 3; i < 6; i++) if (std::fabs(LANE[i].s - as) < 0.05f) lane = i; Act m = a; out(m, 560); m.t = 0; Act& p = piano(lane, ax, BLACK, dir, 3); p.wait = 3; note("one piano, freed", "ein Klavier, befreit"); for (auto& q : acts) if (q.id == m.id) q = m; return; } out(a, 560); return;
      case TUBA: points(a.x, y - 40, 40); a.st = 8; a.t = 0; a.vy = -60; a.depth = 935; wet = 1; fx("tuba", 1, a.x, 1.5f); fx("splash", 1, a.x); note("a tuba in space", "eine Tuba im Weltall"); return;
      case HARP: points(a.x, y - 40, 20); fx("harp", 0.9f, a.x); burst(x, y, 8, 2, rgba(240, 200, 90, 1), 260); out(a, 360); return;
      case ACCORDION: points(a.x, y - 40, 20); fx("wheeze", 1, a.x); out(a, 480); a.spin *= 0.3f; return;
      case BIRD: { points(a.x, y - 30, a.s < 0.19f ? 20 : 12); fx("paper", 0.9f, a.x); burst(x, y, 9, 3, rgba(238, 228, 200, 1), 220, 100); float ax = a.x, ay = a.y, s = a.s, vx = a.vx; a.dead = true; int id = a.id; Act& b = add(BALL, ax, ay, s); b.vx = vx * 0.5f; b.vy = -140; b.spin = U::rand(-12, 12); b.wait = U::rand(420, 640); b.depth = 800; (void)id; return; }
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      case ORGAN: { static const int STEP[8] = {0, 3, 5, 7, 8, 10, 12, 12}; a.hp--; a.wait = 0.35f; points(a.x + U::rand(-60, 60), y - 30, 30, "#ffd0ff"); A::sfx("organ", power == MUTE ? 0 : 0.9f, 0, std::pow(2.f, (float)STEP[std::max(0, std::min(7, 6 - a.hp))] / 12.f)); burst(x, y, 12, 5, rgba(255, 255, 255, 1), 120, 200); shake = std::max(shake, 0.5f); if (a.hp <= 0) { points(a.x, a.y - 260, 250, "#ffd0ff"); stow(4); out(a, 620); a.spin = 0.7f; A::sfx("organ", power == MUTE ? 0 : 1, 0, 0.5f); shake = 1.4f; for (auto& o : acts) if (o.kind == PIANO && o.st < 4) { o.st = 2; o.a = 1; o.wait = 0.2f; } } return; }
      case NARRATOR: points(a.x, y - 30, 50, "#a8ffb0"); out(a, 240); a.spin = 1.2f; say("nar_fall", 4); fx("whoosh", 0.7f, a.x); burst(a.x, a.y, 10, 3, rgba(90, 120, 60, 1), 200); note("the narrator himself", "der Sprecher höchstpersönlich"); return;
      default: return;
    }
  }
  void bang(float x, float y, bool hit) override {
    if (!hit) tune = 0; if (power == MUTE) return;            // one miss, and the melody starts again; nobody hears a silent film
    for (auto& a : acts) if (a.kind == PIANO && (a.st < 3 || a.st == 4) && std::fabs(a.x - x) < 330 && std::fabs(a.y - y) < 260 && U::random() < 0.62f) { a.st = 2; a.a = 1; a.wait = U::rand(0.15f, 0.5f); a.dir = a.x < x ? -1 : 1; }
  }
  bool scenery(float x, float y) override {
    float sx = SUNX + (cam - 800) * 0.15f, dx = x - sx, dy = y - (SUNY + sun * sun * 160); if (!dusk && sun < 0.1f && dx * dx + dy * dy < 54 * 54) { dusk = true; organT = 0; points(x, y - 60, 100, "#ffb050"); A::sfx("gong", power == MUTE ? 0 : 1); say("nar_sun", 3); note("the sun", "die Sonne"); return true; }
    for (auto& a : acts) if (a.kind == TREE) { Img& im = pic("tree"); float k = K * a.s, u = (x - a.x) / (im.w * k) + 0.5f, v = (y - a.y) / (im.h * k) + 1; if (alphaAt(im, u * im.w, v * im.h) > 60) { burst(x, y, 9, 3, rgba(110, 120, 50, 1), 160, 60); fx("leaves", 0.7f, x); if (U::random() < 0.5f) { Act& b = add(BIRD, x, y - 20, 0.16f); b.dir = U::random() < 0.5f ? 1 : -1; b.vx = b.dir * 210; b.depth = 700; } return true; } }
    return false;
  }
  void finish() override { say("nar_end", 9); }

  /* ---------- picture ---------- */
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q; c.drawImage(pic("steppe", "world"), x, 0, WORLD, H);
    float sx = SUNX + (cam - 800) * 0.15f - cam, sy = SUNY + sun * sun * 160; if (sun < 0.98f && sx > -400 && sx < W + 400) { c.save(); c.clipRect(0, 0, W, 367); c.comp(Comp::Lighter); c.fillStyle(radial(sx, sy, 10, sx, sy, 330).stop(0, rgba(255, 190, 90, 0.55f)).stop(0.3, rgba(255, 140, 50, 0.22f)).stop(1, rgba(255, 110, 30, 0))); c.fillRect(sx - 340, sy - 340, 680, 680); c.comp(Comp::SourceOver); c.fillStyle(radial(sx, sy - 10, 5, sx, sy, 50).stop(0, "#fffbe0").stop(0.7, "#ffe08a").stop(1, "#ffb648")); c.beginPath(); c.arc(sx, sy, 48, 0, U::TAU); c.fill(); c.restore(); }
  }
  void before(Canvas& c) override {
    static const float gx[] = {30, 260, 455, 700, 930, 1160, 1420, 1610, 1850, 2090, 2330, 2560, 2790, 3020, 3260, 3480}; const double q = c.scale();
    for (int i = 0; i < 16; i++) { float x = gx[i] - cam * 1.28f + 200, k = 0.26f + 0.12f * (float)U::hash(i, 5); Img& im = pic(i % 2 ? "grass" : "grass~", ("g" + std::to_string(i)).c_str()); double w = std::round(im.w * k * q) / q, h = std::round(im.h * k * q) / q; if (x < -w || x > W + w) continue; c.drawImage(im, std::round((x - w / 2) * q) / q, std::round((H + 26 + 24 * (float)U::hash(i, 6) - h) * q) / q, w, h); }
  }
  void front(Canvas& c) override {
    if (dark <= 0) return; c.comp(Comp::Multiply); c.fillStyle(rgba((int)(255 - 205 * dark), (int)(255 - 190 * dark), (int)(255 - 120 * dark), 1)); c.fillRect(-20, -20, W + 40, H + 40); c.comp(Comp::SourceOver);
    c.fillStyle(rgba(255, 255, 255, 0.8f * dark)); for (int i = 0; i < 70; i++) { float x = std::fmod((float)U::hash(i, 1) * 1700 - cam * 0.5f + 3400, 1700.f) - 200, y = (float)U::hash(i, 2) * 300, r = 0.8f + 1.3f * (float)U::hash(i, 3); c.fillRect(x, y, r, r); }
    c.comp(Comp::Lighter); for (auto& a : acts) if ((a.kind == PIANO || a.kind == ORGAN) && a.st < 8 && seen(a.x, 100)) { float k = K * a.s, x = a.x - cam + a.dir * 120 * k, y = a.y - 205 * k, r = 120 * k; c.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(190, 225, 255, 0.85f * dark)).stop(0.3, rgba(110, 170, 255, 0.35f * dark)).stop(1, rgba(60, 100, 255, 0))); c.fillRect(x - r, y - r, 2 * r, 2 * r); } c.comp(Comp::SourceOver);
  }
};
}  // namespace
Show* makeSteppe() { return new Steppe; }
}  // namespace NT
