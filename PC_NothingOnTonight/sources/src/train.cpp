// NOTHING ON TONIGHT, channel 16: murder in the dining car. Everybody did it, and now and then the light goes out
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { SUSPECT = 1, DOG, CORPSE, PARROT, TUREEN, CASE, BRAKE, SOUP, NOODLE, GUEST, BEETLE, OUTSIDE };
enum Who { COUNTESS = 0, BUTLER, COLONEL, COOK, WAITER, TWINS, WHO };
const char* const CALM[WHO] = {"cou", "but", "col", "cook", "wai", "twins"}; const char* const GUILTY[WHO] = {"cou_c", "but_c", "col_c", "cook_c", "wai_cat", "twins"};
const float TABLE[9] = {193, 504, 817, 1128, 1441, 1752, 2064, 2377, 2688}; const float FLOOR = 676, K = 0.45f;
struct Says { const char *en, *de; };
const float WINDOW[9][2] = {{103, 283}, {413, 595}, {725, 908}, {1037, 1219}, {1350, 1532}, {1662, 1843}, {1973, 2156}, {2286, 2468}, {2599, 2778}};
const char* const PASSING[6][2] = {{"pi_run1", "pi_run2"}, {"g0", "g0"}, {"cow_moon", "cow_moon"}, {"hen_fly", "hen_fly"}, {"bird1", "bird2"}, {"o0", "o0"}}; const float HIGH[6] = {62, 74, 58, 60, 26, 74};   // who overtakes the train
const Says CONFESS[] = {{"It was me!", "Ich war es!"}, {"Me too!", "Ich auch!"}, {"I only held the candle!", "Ich habe nur die Kerze gehalten!"}, {"He had my seat!", "Er saß auf meinem Platz!"}, {"I am not even on this train!", "Ich bin gar nicht in diesem Zug!"}, {"I did it twice!", "Ich war es sogar zweimal!"}, {"He put ice in his wine!", "Er tat Eis in den Wein!"}, {"I confess, whatever it was!", "Ich gestehe, egal was!"}, {"I also cheated at chess!", "Ich habe auch beim Schach betrogen!"}, {"It was an accident. Four times.", "Es war ein Unfall. Viermal."}, {"I have no ticket!", "Ich habe keine Fahrkarte!"}, {"The cat made me do it!", "Die Katze hat mich angestiftet!"}};

struct Train : Show {
  float passT = 0, spawn = 0, darkT = 0, nextDark = 0, lit = 0, brakeT = 0, slide = 0, accuse = 0, tunnel = 0, runs = 0; int moves = 0, said = 0, beetles = 0, suspectId = 0, confessions = 0, bodies = 1, nextWho = 0; bool soup = false, dark_ = false, told[6] = {};
  Train() : Show(TRAIN, "train") {}
  void begin() override {
    passT = 1; spawn = 2; darkT = 0; nextDark = 13; lit = brakeT = slide = tunnel = runs = 0; accuse = 5; said = U::randi(0, 11); beetles = suspectId = confessions = 0; bodies = 1; nextWho = 0; moves = U::randi(0, 3); soup = dark_ = false; for (bool& b : told) b = false; cam = 800;
    for (int i = 0; i < 4; i++) person(i, 480 + i * 620 + U::rand(-50, 50)); Act& d = add(DOG, 1290, FLOOR + 14, 0.39f); d.depth = FLOOR + 14; corpse(1620); Act& p = add(PARROT, 2210, FLOOR - 18, 0.34f); p.depth = 640; Act& b = add(BRAKE, 1284, 318, 0.26f); b.depth = 60;
    static const int T0[3] = {1, 4, 7}; for (int i = 0; i < 3; i++) { Act& t = add(TUREEN, TABLE[T0[i]] + 34, 505, 0.16f); t.depth = 90; }
    if (!host) { for (int i = 0; i < std::min(2, luggage.cows); i++) { Act& g = add(GUEST, 900 + i * 1200, FLOOR - 8, 0.40f); g.depth = 650; g.type = i; } }
    say("ins_intro", 3);
  }
  Act& person(int w, float x) { Act& a = add(SUSPECT, x, FLOOR + U::rand(-14, 20), K); a.type = w; a.depth = a.y; a.dir = U::random() < 0.5f ? 1 : -1; a.wait = U::rand(1, 4); return a; }
  void place(Act& a, float x) {                               // every body in a position of its own; the one on the hook belongs on a pillar
    int n = 0; for (auto& o : acts) if (o.kind == CORPSE && o.id < a.id) n++; a.type = (moves + n * 2 + (n == 2)) % 4; a.y = a.type == 3 ? 560 : FLOOR - 10; for (int i = 0; i < 14; i++) { a.x = U::clamp(i ? cam + U::rand(110, W - 110) : x, 130, WORLD - 130); if (a.type == 3) { static const float P[7] = {348, 660, 972, 1597, 1908, 2221, 2533}; float b = 1e9f, at = a.x; for (float p : P) if (std::fabs(p - a.x) < b) b = std::fabs(p - a.x), at = p; a.x = at; } bool free = true; for (auto& o : acts) if (o.kind == CORPSE && o.id != a.id && std::fabs(o.x - a.x) < 230) free = false; if (free) break; }
  }
  void corpse(float x) { Act& a = add(CORPSE, x, FLOOR - 10, K); a.depth = 655; a.dir = U::random() < 0.5f ? 1 : -1; place(a, x); }
  std::vector<std::string> script() override { return {T("Nobody leaves this carriage until somebody feels guilty!", "Niemand verlässt diesen Waggon, bevor sich jemand schuldig fühlt!"), T("The murder weapon was a candlestick, a goose and bad manners!", "Die Tatwaffe war ein Kerzenständer, eine Gans und schlechtes Benehmen!"), T("I accuse the mustard!", "Ich verdächtige den Senf!")}; }
  const char* silentCard() override { return T("Everybody has an alibi. It is the same one.", "Alle haben ein Alibi. Es ist dasselbe."); }
  float loudness() override { return (soup || dark_) && left > 0 ? 1.f : 0.f; }
  bool dark() const override { return dark_; }
  float gun() override { return dark_ ? 2 : 1; }
  void plan(float dt) override {
    runs += dt; lit = std::max(0.f, lit - dt); brakeT = std::max(0.f, brakeT - dt); slide *= std::exp(-2.2f * dt); if (over > 0) { dark_ = false; return; }
    /* the tunnel */
    if (!dark_ && (nextDark -= dt) <= 0 && left > 31) { dark_ = true; darkT = 4.8f; fx("traindark", 0.9f); if (!told[0]) { told[0] = true; say("ins_dark", 4); } note("five seconds in the dark", "fünf Sekunden im Dunkeln"); for (int i = 0; i < 5; i++) { Act& a = person(U::randi(0, WHO - 1), U::clamp(cam + 110 + i * 265 + U::rand(-70, 70), 100, WORLD - 100)); a.mult = 7; a.wait = U::rand(0, 3); } }   // in the dark there are always more of them
    if (dark_ && (darkT -= dt) <= 0) {                        // light: everything is somewhere else
      dark_ = false; nextDark = U::rand(9, 12); fx("button", 1); fx("yelp", 0.7f, -1e9f, 1.5f); for (auto& a : acts) { if (a.kind == SUSPECT && a.st == 0 && a.mult == 7) { a.dead = true; continue; } if (a.kind == SUSPECT && a.st == 0) { a.x = U::clamp(cam + U::rand(-500, W + 500), 130, WORLD - 130); a.dir = -a.dir; } }
      moves++; for (auto& a : acts) if (a.kind == CORPSE && a.st < 2) place(a, cam + U::rand(120, W - 120));
      if (bodies < 3) { bodies++; corpse(U::clamp(cam + U::rand(120, W - 120), 130, WORLD - 130)); } if (!told[1]) { told[1] = true; say("ins_corpse", 3); note("a body that moved house", "eine Leiche, die umgezogen ist"); }
    }
    if ((spawn -= dt) <= 0) { spawn = rush() ? U::rand(0.5f, 1) : U::rand(1.5f, 2.6f); int n = 0; for (auto& a : acts) n += a.kind == SUSPECT && a.st == 0; if (n < (rush() ? 8 : 3)) { float x = offscreen(130); Act& a = person(nextWho++ % WHO, U::clamp(x, -120, WORLD + 120)); a.dir = x < cam ? 1 : -1; a.wait = 0; } if (U::random() < 0.28f) { float x = offscreen(150); Act& c = add(CASE, x, FLOOR + 24, 0.31f); c.dir = x < cam ? 1 : -1; c.depth = FLOOR + 24; } }
    if ((passT -= dt) <= 0) { passT = rush() ? U::rand(0.4f, 0.9f) : U::rand(0.9f, 1.8f); int n = 0; for (auto& a : acts) n += a.kind == OUTSIDE; if (n < (rush() ? 9 : 6)) { int dir = U::random() < 0.5f ? 1 : -1; Act& o = add(OUTSIDE, dir > 0 ? cam - 80 : cam + W + 80, 0, 1); o.type = U::randi(0, 5); o.dir = dir; o.vx = dir * U::rand(85, 190); o.y = o.type == 0 || o.type == 2 ? 466 : o.type == 4 ? U::rand(365, 420) : U::rand(430, 458); o.s = HIGH[o.type] / std::max(1.f, (float)pic(PASSING[o.type][0]).h) * U::rand(0.85f, 1.1f); o.depth = 20; } }
    if ((accuse -= dt) <= 0) { accuse = U::rand(5, 7); std::vector<int> v; for (auto& a : acts) if (a.kind == SUSPECT && a.st == 0 && seen(a.x, -60) && a.id != suspectId) v.push_back(a.id); if (!v.empty()) { suspectId = U::pick(v); say(suspectId && U::random() < 0.5f ? "ins_you" : "ins_oryou", 1); fx("gong", 0.25f, -1e9f, 1.8f); } }
    const float when[3] = {72, 50, 31}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 706, 0.14f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 707; }
    if (!soup && left < 27) { soup = true; if (dark_) darkT = 0; float best = 1e9f, tx = 1441; for (float t : TABLE) if (std::fabs(t - cam - W / 2) < best) { best = std::fabs(t - cam - W / 2); tx = t; } Act& s = add(SOUP, tx, 520, 0.24f); s.hp = 9; s.depth = 710; s.wait = 0; say("ins_soup", 5); note("the soup", "die Suppe"); }
  }
  void out(Act& a, float up = 480) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-90, 90); a.spin = U::rand(1.5f, 4) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1100 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420) a.dead = true; return; }
    a.wait -= dt; if (std::fabs(slide) > 8 && a.kind != OUTSIDE && a.kind != BRAKE && a.kind != TUREEN && a.kind != SOUP) { a.x = U::clamp(a.x + slide * dt * (0.7f + 0.5f * (float)U::hash(a.id, 3)), 90, WORLD - 90); a.rot = a.kind == NOODLE ? a.rot : U::clamp(slide / 1500, -0.6f, 0.6f); } else if (a.kind != NOODLE && a.kind != SOUP) a.rot = 0;
    switch (a.kind) {
      case SUSPECT:
        if (a.st == 0) { if (a.wait <= 0) { a.x += a.dir * (dark_ ? 190 : 58) * dt; if (a.wait < -3) { a.wait = U::rand(1.5f, 4); if (U::random() < 0.4f) a.dir = -a.dir; } } if (a.x < -300 || a.x > WORLD + 300) a.dead = true; }
        else if (a.st == 1) { if (a.t > 1.5f) { a.st = 2; a.t = 0; fx("whoosh", 0.6f, a.x, 0.8f); } }
        else { a.y -= (200 + 900 * a.t) * dt; if (a.y < -60) a.dead = true; }      // arrested, through the roof
        break;
      case OUTSIDE: a.x += (a.vx + slide * 0.3f) * dt; if (a.type == 1 || a.type > 2) a.y += std::sin(a.age * 2.6f + a.id) * 12 * dt; if (!seen(a.x, 400)) a.dead = true; break;
      case DOG: if (a.st == 1) { if (a.t > 2.2f) { a.st = 0; a.t = 0; } } else if (Act* s = find(suspectId)) { float d = s->x - a.x; a.dir = d > 0 ? 1 : -1; if (std::fabs(d) > 230) a.x += a.dir * 210 * dt, a.a = 1; else a.a = 0; } else a.a = 0; break;
      case CORPSE: if (a.st == 1 && a.t > 0.8f) { a.st = 0; a.type = 2; } if (a.st == 0 && a.type == 2) { a.y = FLOOR - 10; a.x += a.dir * (seen(a.x, -40) ? 26 : 150) * dt; if (a.x < 130 || a.x > WORLD - 130) a.dir = -a.dir; } break;
      case CASE: a.x += a.dir * 150 * dt; if (!seen(a.x, 420)) a.dead = true; break;
      case PARROT: if (a.st == 1 && a.t > 1.2f) a.st = 0; break;
      case GUEST: if (std::fmod(a.t, 5.f) < dt && seen(a.x)) fx("moo", 0.35f, a.x, 0.9f); break;
      case SOUP: a.s = std::min(1.12f, 0.24f + a.age * 0.5f); a.y = std::min(FLOOR + 30.f, 520 + a.age * 120); if (a.st == 1) { if (a.t > 2.2f) { a.st = 2; a.t = 0; fx("whoosh", 1, a.x, 0.6f); } } else if (a.st == 2) { a.y -= (200 + 900 * a.t) * dt + 120 * a.age; a.vy += dt; if (a.t > 1.6f) a.dead = true; } else { a.x += U::clamp(cam + W / 2 + 260 * std::sin(a.age * 0.5f) - a.x, -100, 100) * dt; if (a.age > 2 && a.a <= 0) { a.a = U::rand(0.9f, 1.7f); Act& n = add(NOODLE, a.x + U::rand(-140, 140), a.y - 380, 0.05f); n.vx = (cam + W / 2 + U::rand(-420, 420) - n.x) / 1.5f; n.vy = (U::rand(160, 470) - n.y) / 1.5f; n.depth = 899; fx("splat", 0.5f, a.x, 0.7f); } a.a -= dt; } break;
      case NOODLE: a.x += a.vx * dt; a.y += a.vy * dt; a.s += dt * (0.06f + 0.5f * a.t); a.rot += 8 * dt; if (a.t > 1.5f) { a.dead = true; fx("splat", 1, a.x, 0.8f); if (!host || host->ch == FINALE) splat(a.x - cam, a.y, 2); note("soup on the screen", "Suppe auf dem Bildschirm"); } break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = a.dir < 0; if (a.st == 9) p.stand = false; const bool flashy = dark_ && lit > 0;
    switch (a.kind) {
      case SUSPECT: p.img = a.st ? GUILTY[a.type] : CALM[a.type]; if (a.st == 0 && a.wait <= 0) { p.dy = -6 * std::fabs(std::sin(a.t * 7)); p.rot += 0.04f * std::sin(a.t * 7); } if (a.st == 1) p.dy = -14 * std::fabs(std::sin(a.t * 14)); if (flashy && a.st == 0) { p.img = GUILTY[a.type]; p.rot += 0.5f * std::sin(a.id * 7.f); p.dy = -60 * (float)U::hash(a.id, 9); } break;   // what they get up to in the dark
      case OUTSIDE: { const bool odd = std::fmod(a.age, 0.3f) < 0.15f; p.img = PASSING[a.type][odd]; p.flip = a.type == 0 ? a.dir > 0 : a.dir < 0; if (a.st != 9) { p.alpha = 0; if (a.type == 0 || a.type == 2) p.dy = -9 * std::fabs(std::sin(a.age * 12)); } break; }   // (drawn in behind(), on the other side of the glass)
      case DOG: p.img = a.st == 1 || a.st == 9 ? "dog_shock" : suspectId && a.a <= 0 && find(suspectId) ? "dog" : "dog_think"; if (a.a > 0 && !a.st) { p.dy = -7 * std::fabs(std::sin(a.age * 12)); p.img = "dog"; } break;
      case CORPSE: { static const char* C[4] = {"co_lie", "co_sit", "co_sneak", "co_hang"}; p.img = C[a.type]; if (a.type == 2) p.dy = -4 * std::fabs(std::sin(a.age * 5)); if (a.st == 1) p.dy = -18 * std::fabs(std::sin(a.t * 12)); break; }
      case PARROT: p.flip = false; p.img = "parrot"; if (a.st) p.rot = 0.1f * std::sin(a.t * 30); break;
      case TUREEN: p.flip = false; p.img = "tureen"; p.rot = 0.02f * std::sin(a.age * 5) * (std::fmod(a.age, 4.f) < 1 ? 1 : 0); break;
      case CASE: p.img = "case"; p.dy = -8 * std::fabs(std::sin(a.t * 10)); p.rot += 0.04f * std::sin(a.t * 10); break;
      case BRAKE: p.flip = false; p.stand = false; p.img = "brake"; p.rot = brakeT > 11 ? 0.3f * std::sin(brakeT * 30) : 0; break;
      case GUEST: p.img = "cow_moon"; p.flip = a.type; break;
      case SOUP: p.flip = false; p.img = a.st ? "soup_c" : "soup"; p.rot = a.wait > 0 ? 0.06f * std::sin(a.age * 50) : 0.03f * std::sin(a.age * 2.6f); break;
      case NOODLE: p.stand = false; p.img = "tomato"; break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.rot = 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  static bool pane(float x) { for (auto& w : WINDOW) if (x > w[0] && x < w[1]) return true; return false; }
  bool target(const Act& a) override { if (a.kind == OUTSIDE && (dark_ || !pane(a.x))) return false; return a.st != 9 && !(a.kind == SUSPECT && a.st) && !(a.kind == SOUP && (a.st || a.age < 1.2f)) && !(a.kind == BRAKE && brakeT > 0); }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case SUSPECT: {
        const bool prime = a.id == suspectId; points(a.x, y - 40, prime ? 45 : 16, prime ? "#a8ffb0" : "#ffe27a"); a.st = 1; a.t = 0; a.rot = 0; confessions++; const Says& w = CONFESS[said++ % 12]; pops.push_back({a.x, a.y - 300, -0.9f, english ? w.en : w.de, "#ffffff", 31}); fx("yelp", 0.5f, a.x, a.type == COUNTESS || a.type == TWINS ? 1.6f : 1);
        static const char* V[6] = {"cou_me", "cou_chew", "cou_stab", "but_me", "but_always", "but_tuesday"}; if (a.type == COUNTESS || a.type == TWINS) say(V[U::randi(0, 2)], 2); else if (U::random() < 0.6f) say(V[U::randi(3, 5)], 2); if (prime) { suspectId = 0; accuse = 1.2f; note("the prime suspect", "der Hauptverdächtige"); } if (a.type == WAITER) note("a cat under a silver dome", "eine Katze unter der Silberglocke"); if (confessions == 8) { say("ins_one", 4); note("eight confessions for one murder", "acht Geständnisse für einen Mord"); } return; }
      case OUTSIDE: { points(a.x, y - 30, 22); fx(a.type == 0 ? "plonk" : a.type == 2 ? "moo" : a.type == 1 || a.type == 5 ? "yelp" : "cluck", 0.8f, a.x, 1.3f); burst(x, y, 9, 3, rgba(240, 236, 220, 1), 260); a.s *= 1.01f; out(a, 300); a.depth = 21; note("somebody overtaking the train on foot", "jemand, der den Zug zu Fuß überholt"); return; }
      case DOG: points(a.x, y - 40, 30); a.st = 1; a.t = 0; fx("bark", 1, a.x); say("ins_confess", 4); note("an inspector full of evidence", "ein Kommissar voller Beweise"); return;
      case CORPSE: points(a.x, y - 30, 15); fx("yelp", 0.5f, a.x, 0.7f); a.st = 1; a.t = 0; pops.push_back({a.x, a.y - 250, -0.5f, T("Ouch.", "Aua."), "#ffffff", 31}); if (++a.mult >= 3) { out(a); points(a.x, y - 90, 40); note("a body, killed again", "eine Leiche, noch mal ermordet"); } return;
      case PARROT: points(a.x, y - 40, 15); fx("squawk", 1, a.x); a.st = 1; a.t = 0; burst(x, y, 12, 3, rgba(200, 40, 40, 1), 260); pops.push_back({a.x, a.y - 250, -0.5f, T("It was the parrot!", "Der Papagei war's!"), "#ffffff", 31}); if (++a.mult >= 3) { out(a, 380); note("the only witness", "der einzige Zeuge"); } return;
      case TUREEN: points(a.x, y - 30, 20); fx("glass", 0.8f, a.x, 1.2f); fx("splat", 0.7f, a.x); burst(x, y, 30, 0, rgba(190, 40, 34, 1), 440, 260); a.dead = true; return;
      case CASE: points(a.x, y - 40, 22); fx("thud", 0.9f, a.x); burst(x, y, 22, 3, rgba(220, 220, 224, 1), 420, 260); burst(x, y, 8, 3, rgba(200, 40, 40, 1), 380, 260); out(a, 420); note("a suitcase on the run", "ein Koffer auf der Flucht"); return;
      case BRAKE: points(a.x, y + 40, 40); brakeT = 13; slide = (U::random() < 0.5f ? 1 : -1) * 1500.f; drift += slide * 0.35f; shake = 1.3f; fx("brake", 1, a.x); say("ins_brake", 4); note("the emergency brake", "die Notbremse"); return;
      case GUEST: points(a.x, y - 40, 35); fx("moo", 1, a.x, 1.5f); out(a, 420); note("a cow with a return ticket", "eine Kuh mit Rückfahrkarte"); return;
      case SOUP: a.hp--; a.wait = 0.4f; points(a.x + U::rand(-90, 90), y - 30, 30, "#ffd0ff"); fx("splat", 1, a.x, 0.6f + 0.04f * a.hp); burst(x, y, 16, 0, rgba(200, 44, 36, 1), 420); burst(x, y, 5, 2, rgba(250, 226, 170, 1), 420); if (a.hp <= 0) { points(a.x, a.y - 420, 250, "#ffd0ff"); a.st = 1; a.t = 0; pops.push_back({a.x, 190, -0.8f, T("It was me! All of it!", "Ich war es! Alles!"), "#ffffff", 50}); fx("gong", 1, a.x); } return;
      case NOODLE: points(a.x, y - 30, 20); fx("splat", 0.8f, a.x, 1.4f); burst(x, y, 20, 0, rgba(220, 60, 40, 1), 380); a.dead = true; return;
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  void bang(float, float, bool) override { lit = 0.16f; }     // the flash of the remote control
  void finish() override { dark_ = false; say("ins_end", 9); }
  void hud(Canvas& c) override { std::string s = T("CONFESSIONS ", "GESTÄNDNISSE ") + std::to_string(confessions); hand(c, s, 46, 82, 28, "#00200a", Align::Left, 360); hand(c, s, 44, 80, 28, "#ffe27a", Align::Left, 360); }
  void behind(Canvas& c) override {
    /* the night outside */
    c.fillStyle(dark_ ? "#050507" : "#0d1320"); c.fillRect(-20, 300, W + 40, 200); float speed = 760;
    if (!dark_) { c.fillStyle("#d9dde4"); c.beginPath(); c.arc(W * 0.72f - cam * 0.05f, 366, 15, 0, U::TAU); c.fill(); for (int l = 0; l < 3; l++) { c.fillStyle(l == 0 ? "#1b2336" : l == 1 ? "#141a28" : "#0a0d15"); float o = runs * speed * (0.10f + 0.18f * l) + cam; c.beginPath(); c.moveTo(-20, 500); for (int i = 0; i <= 54; i++) { float x = -20 + i * 25.f, w = (x + o) * (0.006f + 0.004f * l); c.lineTo(x, 424 + 18 * l + 17 * std::sin(w) + 9 * std::sin(w * 2.7f + l)); } c.lineTo(W + 20, 500); c.closePath(); c.fill(); }
      c.fillStyle("#05060a"); for (int i = 0; i < 4; i++) { float x = std::fmod(i * 420.f - runs * speed * 1.5f - cam, 1680.f); if (x < -60) x += 1680; c.fillRect(x, 320, 7, 180); c.fillRect(x - 18, 344, 43, 4); } for (int i = 0; i < 5; i++) { float x = std::fmod(i * 510.f - runs * speed * 0.42f - cam * 0.5f, 2550.f); if (x < -60) x += 2550; c.fillStyle(rgba(255, 214, 120, 0.85f)); c.fillRect(x, 447 + (i * 7) % 14, 5, 5); c.fillRect(x + 11, 449 + (i * 7) % 14, 5, 5); } }
    else for (int i = 0; i < 4; i++) { float x = std::fmod(i * 480.f - runs * speed * 2.6f - cam, 1920.f); if (x < -200) x += 1920; c.fillStyle(linear(x, 0, x + 190, 0).stop(0, rgba(255, 210, 130, 0)).stop(0.5, rgba(255, 210, 130, 0.5f)).stop(1, rgba(255, 210, 130, 0))); c.fillRect(x, 348, 190, 16); }
    for (auto& a : acts) if (a.kind == OUTSIDE && a.st != 9 && seen(a.x, 90) && !dark_) { Pose p; pose(a, p); Img& im = pic(p.img); float h = im.h * p.k, w = im.w * p.k; c.save(); c.translate(a.x - cam, a.y + p.dy - h / 2); if (p.flip) c.scale(-1, 1); c.drawImage(im, -w / 2, -h / 2, w, h); c.restore(); }
    const double q = c.scale(); double x = -std::round(cam * q) / q, jolt = std::round(1.2f * std::max(0.f, std::sin(runs * 9) - 0.6f) * q) / q; c.drawImage(pic("train", "world"), x, jolt, WORLD, H);
  }
  void front(Canvas& c) override {
    if (Act* s = find(suspectId)) if (!dark_ && s->st == 0 && seen(s->x, 60)) { float x = s->x - cam, y = s->y + 3, u = 0.5f + 0.5f * std::sin(now * 7); c.strokeStyle(rgba(216, 30, 30, 0.95f)); c.lineWidth(5); c.beginPath(); c.ellipse(x, y, 84 + 6 * u, 15, 0, 0, U::TAU); c.stroke(); label(c, "?", x, s->y - 320 - 8 * u, 50, "#e02424", Align::Center); }
    if (!dark_) return; c.fillStyle(rgba(2, 2, 6, lit > 0 ? 0.12f : 0.975f)); c.fillRect(-20, -20, W + 40, H + 40); if (lit > 0) return;
    for (auto& a : acts) { if (a.st == 9 || !seen(a.x, 40)) continue; float h = 0, w = 13, r = 7.5f; switch (a.kind) { case SUSPECT: h = (a.type == COOK ? 205 : a.type == BUTLER ? 258 : a.type == COLONEL ? 218 : 228) * K / 0.52f; break; case DOG: h = 163; w = 15; break; case CASE: h = 95; w = 16; r = 9; break; case GUEST: h = 138; break; case CORPSE: h = a.type == 0 ? 44 : 182; break; case TUREEN: h = 50; w = 12; break; case PARROT: h = 152; w = 9; r = 6; break; case BEETLE: h = 22; w = 6; r = 3.5f; break; case OUTSIDE: continue; default: continue; }
      for (int k = 0; k < (a.type == TWINS && a.kind == SUSPECT ? 2 : 1); k++) { float x = a.x - cam + (a.type == TWINS && a.kind == SUSPECT ? (k ? 40 : -40) : 0), y = a.y - h; if (a.kind == CORPSE) { c.strokeStyle("#f6f6e8"); c.lineWidth(3.4); for (int s = -1; s <= 1; s += 2) { c.beginPath(); c.moveTo(x + s * w - 6, y - 6); c.lineTo(x + s * w + 6, y + 6); c.moveTo(x + s * w + 6, y - 6); c.lineTo(x + s * w - 6, y + 6); c.stroke(); } continue; }
        float blink = std::fmod(a.age + a.id * 0.37f, 2.3f) < 0.12f ? 0.1f : 1; for (int s = -1; s <= 1; s += 2) { c.fillStyle(a.kind == TUREEN ? "#ff8a70" : "#fdfdf0"); c.beginPath(); c.ellipse(x + s * w, y, r, r * 1.2f * blink, 0, 0, U::TAU); c.fill(); if (blink > 0.5f) { c.fillStyle("#07070b"); c.beginPath(); c.arc(x + s * w + a.dir * 2.5f, y + 1, r * 0.45f, 0, U::TAU); c.fill(); } } } }
  }
};
}  // namespace
Show* makeTrain() { return new Train; }
}  // namespace NT
