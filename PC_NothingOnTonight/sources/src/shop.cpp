// NOTHING ON TONIGHT, channel 11: teleshopping. Whatever is hit becomes two, and the price goes down until somebody cries
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "show.h"

namespace NT {
using namespace UI;
namespace {
enum Kind { GOOD = 1, HOST, GIRL, PHONE, BUZZER, PARCEL, GNASH, ROBOT, TENOR, BEETLE, HEART };
enum Good { DUCK = 0, BLENDER, VACUUM, KNIVES, BANANA, FISH, GNOME, HAIR, CACTUS, BROOMS, TOASTER, BIKE, GOODS };
const char* const PIC[GOODS] = {"p_duck", "p_blender", "p_vac", "p_knives", "p_banana", "p_fish", "p_gnome", "p_hair", "p_cactus", "p_broom", "p_toast", "p_bike"};
const float BELT = 502, STAGE = 462, FLOOR = 694, SIZE[4] = {0.29f, 0.22f, 0.16f, 0.12f}; const int ELISE[] = {7, 6, 7, 6, 7, 2, 5, 3, 0};

struct Shop : Show {
  float spawn = 0, phoneT = 0, lampT = 0, water = 0, rainT = 0, sayT = 0, soldT = 0; int price = 999, next = 0, beetles = 0, sold = 0, rain = 0; bool robot = false, paying = false, buzzer = false, crying = false, told[5] = {}, heart = false;
  Shop() : Show(SHOP, "shop") {}
  void begin() override {
    spawn = 1.2f; phoneT = 6; lampT = water = rainT = soldT = 0; sayT = 13; price = 999; next = U::randi(0, 11); beetles = sold = rain = 0; robot = paying = buzzer = crying = heart = false; for (bool& b : told) b = false;
    Act& h = add(HOST, 1440, STAGE, 0.43f); h.depth = 200; Act& g = add(GIRL, 830, STAGE, 0.40f); g.depth = 199; for (int i = 0; i < 4; i++) good(next++ % GOODS, 0, 700 + i * 420, BELT, 0);
    if (!host && luggage.deaths >= 5) { Act& t = add(TENOR, 420, BELT, 0.34f); t.depth = 305; }
    say("hos_intro", 3);
  }
  std::vector<std::string> script() override { return {T("Order now and get a second one, a third one and a lawyer!", "Jetzt bestellen und ein zweites, ein drittes und einen Anwalt dazu!"), T("It slices, it dices, it waters the plants and rings your mother!", "Schneidet, hobelt, gießt die Blumen und ruft Ihre Mutter an!"), T("Batteries, sense and purpose not included!", "Batterien, Sinn und Zweck nicht enthalten!")}; }
  const char* silentCard() override { return T("He says it costs almost nothing. His face says something else.", "Er sagt, es kostet fast nichts. Sein Gesicht sagt etwas anderes."); }
  float loudness() override { return (robot || paying) && left > 0 ? 1.f : 0.f; }
  Act& good(int type, int gen, float x, float y, float vy) { Act& g = add(GOOD, x, y, SIZE[std::min(gen, 3)]); g.type = type; g.mult = gen; g.vy = vy; g.st = vy != 0 || y < BELT ? 1 : 0; g.depth = 300 + gen * 4 + (g.id % 4); g.dir = 1; return g; }
  int goods() const { int n = 0; for (auto& a : acts) n += a.kind == GOOD && a.st < 8; return n; }
  void plan(float dt) override {
    lampT = std::max(0.f, lampT - dt); soldT = std::max(0.f, soldT - dt); if (crying) water = std::min(0.34f, water + dt * 0.033f); if (over > 0) return;
    spawn -= dt; if (spawn <= 0 && goods() < (rush() ? 13 : 7)) { spawn = rush() ? U::rand(0.6f, 1.1f) : U::rand(1.5f, 2.6f); Act& g = good(next++ % GOODS, 0, U::clamp(cam + U::rand(60, W - 260), 220, 2400), -140, 60); g.a = 0; }
    if ((phoneT -= dt) <= 0) { phoneT = U::rand(6, 9); Act& p = add(PHONE, U::clamp(cam + U::rand(140, W - 140), 100, WORLD - 100), FLOOR + U::rand(-6, 14), 0.30f); p.depth = 700; }
    if ((sayT -= dt) <= 0) { sayT = U::rand(11, 15); say(U::random() < 0.5f ? "hos_wait" : "hos_only", 1); }
    for (auto& a : acts) if (a.kind == TENOR && !told[4] && seen(a.x)) { told[4] = true; say("hos_tenor", 2); }
    if (!buzzer && left < 54) { buzzer = true; Act& b = add(BUZZER, U::clamp(cam + W / 2 + U::rand(-300, 300), 300, 2500), FLOOR - 4, 0.42f); b.depth = 702; fx("chime", 0.8f, b.x); }
    if (!heart && left < 66) { heart = true; Act& b = add(HEART, U::rand(300, 2500), FLOOR - 20, 0.34f); b.depth = 690; }
    if (rain > 0 && (rainT -= dt) <= 0) { rainT = 0.16f; rain--; Act& p = add(PARCEL, cam + U::rand(60, W - 60), -80, U::rand(0.15f, 0.26f)); p.vy = U::rand(60, 200); p.spin = U::rand(-2, 2); p.depth = 800; p.wait = U::rand(600, 690); }
    const float when[3] = {74, 46, 31}; if (beetles < 3 && left < when[beetles]) { beetles++; int dir = U::random() < 0.5f ? 1 : -1; Act& b = add(BEETLE, dir > 0 ? cam - 60 : cam + W + 60, 704, 0.14f); b.dir = dir; b.type = powers++ % POWERS; b.depth = 705; }
    if (!robot && left < 27) { robot = true; Act& r = add(ROBOT, std::min(WORLD + 160, cam + W + 260), FLOOR + 4, 0.86f); r.hp = 9; r.depth = 720; say("hos_robot", 5); note("the All-in-One Nine Thousand", "der Alles-in-Einem Neuntausend"); }
    if (!crying && left < 15) { crying = true; say("hos_cry", 4); for (auto& a : acts) if (a.kind == HOST) { a.st = 3; a.t = 0; } note("a presenter in tears, up to the knees", "ein Moderator in Tränen, knietief"); }
  }
  void cheaper(float by) {
    price -= (int)by; soldT = 0.5f; if (price < 400 && !told[0]) { told[0] = true; say("hos_price", 3); }
    if (price <= 0 && !paying) { paying = true; say("hos_zero", 4); points(1440, 250, 120, "#a8ffb0"); fx("cash", 1, 1440); pops.push_back({cam + W / 2, 330, 0, T("WE PAY YOU!", "WIR ZAHLEN DRAUF!"), "#a8ffb0", 62}); note("a shop that pays its customers", "ein Laden, der seine Kunden bezahlt"); }
  }
  void split(Act a, float x) {                                // two for the price of one
    const int gen = a.mult + 1; for (int i = 0; i < 2; i++) { Act& g = good(a.type, gen, a.x + (i ? 26 : -26) * a.s * 2, std::min(a.y, BELT - 1.f) - 20, -U::rand(430, 620)); g.vx = (i ? 1 : -1) * U::rand(70, 170) + (a.x - x); }
    if (!told[1]) { told[1] = true; say("hos_two", 2); } if (goods() >= 16) note("sixteen of them at the same time", "sechzehn Stück auf einmal");
  }
  void burstDuck(Act& a) { float x = a.x, y = a.y; a.dead = true; points(x, y - 200, 90, "#a8ffb0"); fx("pop", 1, x, 0.5f); fx("crash", 0.5f, x, 1.6f); shake = 1.1f; burst(x, y - 120, 70, 3, rgba(255, 214, 40, 1), 620, 260); note("the largest duck in the world", "die größte Ente der Welt"); }
  void out(Act& a, float up = 480) { a.st = 9; a.t = 0; a.vy = -up; a.vx = U::rand(-120, 120); a.spin = U::rand(2, 6) * (U::random() < 0.5f ? -1 : 1); a.depth = 930; }
  void move(Act& a, float dt) override {
    if (a.st == 9) { a.vy += 1100 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.y > H + 420) a.dead = true; return; }
    a.wait -= dt;
    switch (a.kind) {
      case GOOD: {
        for (auto& v : acts) if (v.kind == GOOD && v.type == VACUUM && v.st == 5 && v.id != a.id && a.type != VACUUM && !(a.type == DUCK && a.hp > 1)) { float dx = v.x - a.x, dy = v.y - 60 - a.y, d = std::sqrt(dx * dx + dy * dy) + 1; if (d < 620) { a.x += dx / d * (900 - d) * 0.8f * dt; a.y += dy / d * (700 - d) * 0.5f * dt; if (d < 64 + 90 * v.s) { a.dead = true; v.hp++; v.s = std::min(1.1f, v.s + 0.05f); points(v.x, v.y - 260 * v.s, 6); fx("plop", 0.6f, v.x, 0.7f + 0.06f * v.hp); return; } } }
        if (a.st == 5) { if (std::fmod(a.t, 0.8f) < dt) fx("vacuum", 0.8f, a.x); a.rot = 0.04f * std::sin(a.t * 50); if (a.t > 4) { int n = std::max(3, a.hp); float x = a.x, y = a.y; a.dead = true; points(x, y - 180, 30); fx("crash", 0.7f, x, 1.5f); shake = 0.9f; burst(x, y - 80, 40, 5, rgba(200, 190, 180, 1), 420, 200); for (int i = 0; i < std::min(n, 10); i++) { int t; do t = U::randi(0, GOODS - 1); while (t == VACUUM || t == DUCK); Act& g = good(t, 2, x, y - 90, -U::rand(500, 900)); g.vx = U::rand(-420, 420); } } return; }
        float ground = a.type == DUCK && a.hp > 3 ? BELT - 4 * std::sin(a.age * 2) : BELT; bool onBelt = a.x > 167 && a.x < 2713;
        if (a.st == 1) { a.vy += 1300 * dt; a.y += a.vy * dt; a.x += a.vx * dt; a.rot += a.spin * dt; if (a.vy > 0 && a.y >= ground && onBelt && a.y < ground + 60) { a.y = ground; a.rot = 0; a.spin = 0; if (a.vy > 260) { a.vy *= -0.3f; a.vx *= 0.5f; } else { a.st = 0; a.vy = 0; } if (seen(a.x)) fx("plop", 0.3f, a.x, 0.8f + 0.25f * a.mult); } if (a.y > H + 200) a.dead = true; }
        else { a.x += (a.type == HAIR ? 300 : 74) * dt; if (a.x > 2713) { a.st = 1; a.vy = 10; a.vx = 120; a.spin = 2; } }
        if (!seen(a.x, 1700)) a.dead = true; break; }
      case HOST: if (a.st == 0) { a.x += a.dir * 60 * dt; if (a.x < 1180) a.dir = 1; if (a.x > 1720) a.dir = -1; } else if (a.st == 1 && a.t > 1.6f) { a.st = crying ? 3 : 0; a.t = 0; } else if (a.st == 3 && U::chance(0.35f)) for (int s = -1; s <= 1; s += 2) burst(a.x + s * 40, a.y - 170, 1, 4, rgba(160, 215, 255, 0.95f), 190, 160); break;
      case GIRL: if (a.st == 1) { a.rot = std::min(1.5f, a.rot + dt * 5); if (a.t > 2.6f) { a.st = 0; a.rot = 0; fx("boing", 0.5f, a.x, 1.4f); } } break;
      case PHONE: if (std::fmod(a.t, 1.3f) < dt && a.st == 0) fx("ring", 0.55f, a.x); if (a.t > (a.st ? 1.4f : 5)) a.dead = true; break;
      case PARCEL: a.vy += 700 * dt; a.y += a.vy * dt; a.rot += a.spin * dt; if (a.y > a.wait + a.age * 0) { if (a.vy > 200) { a.vy *= -0.3f; a.spin = 0; a.rot = 0; } else a.vy = 0; a.y = std::min(a.y, 700.f); } if (a.t > 5) a.dead = true; break;
      case GNASH: a.vy += 800 * dt; a.y += a.vy * dt; a.x += a.vx * dt; if (a.y > FLOOR + 6) { a.y = FLOOR + 6; a.vy = -U::rand(260, 420); a.vx = U::rand(-160, 160); fx("clack", 0.6f, a.x); } if (a.t > 7) a.dead = true; break;
      case ROBOT: { float want = cam + W / 2 + 240 * std::sin(a.age * 0.55f), d = want - a.x; a.x += U::clamp(d, -130, 130) * dt * 1.2f; if (std::fmod(a.t, 0.62f) < dt && seen(a.x, 200)) { fx("stomp", 0.45f, a.x, 1.7f); shake = std::max(shake, 0.14f); } if (a.a <= 0) a.a = 1.6f; a.a -= dt; if (a.a <= 0 && goods() < 14 && a.age > 2) { int t; do t = U::randi(0, GOODS - 1); while (t == DUCK || t == VACUUM); Act& g = good(t, 1, a.x - 150, a.y - 360, -U::rand(300, 560)); g.vx = U::rand(-320, 320); g.spin = U::rand(-4, 4); g.depth = 721; fx("whoosh", 0.5f, a.x, 1.3f); } break; }
      case TENOR: a.x += 74 * dt; if (a.x > 2713) out(a, 100); if (std::fmod(a.t, 3.1f) < dt && seen(a.x)) fx("aah", 0.3f, a.x, 1.1f); break;
      case BEETLE: a.x += a.dir * (185 + 60 * std::sin(a.t * 3)) * dt; if (!seen(a.x, 200) && a.t > 2) a.dead = true; break;
      default: break;
    }
  }
  bool pose(const Act& a, Pose& p) override {
    p.k = a.s; p.rot = a.rot; p.flip = false; if (a.st == 9) p.stand = false;
    switch (a.kind) {
      case GOOD: p.img = PIC[a.type]; if (a.st == 1) p.stand = true; if (a.type == VACUUM && a.st == 5) p.dy = -3 * std::fabs(std::sin(a.t * 40)); if (a.type == FISH && a.wait > 0) p.rot = 0.12f * std::sin(a.age * 30); if (a.type == DUCK && a.hp > 1) { float u = std::min(1.f, a.t * 3); if (u < 1) { p.sx = 1 + 0.06f * (1 - u) * std::sin(a.t * 30); p.sy = 2.0002f - p.sx; } } break;
      case HOST: p.img = a.st == 1 ? (a.hp <= -2 ? "host_mess" : "host_panic") : a.st == 3 ? "host_cry" : a.hp <= -4 ? "host_mess" : "host"; if (a.st == 0) { p.dy = -5 * std::fabs(std::sin(a.age * 7)); p.rot = 0.03f * std::sin(a.age * 3.5f); } else p.dy = 2 * std::sin(a.age * 40); break;
      case GIRL: p.img = "girl"; if (a.st == 0) p.rot = 0.02f * std::sin(a.age * 2); break;
      case PHONE: p.img = a.st ? "phone_off" : "phone"; if (!a.st) p.rot = std::fmod(a.t, 1.3f) < 0.7f ? 0.05f * std::sin(a.t * 60) : 0; break;
      case BUZZER: p.img = "buzzer"; if (a.st) { p.sx = 1.0001f; p.sy = 0.86f; } break;
      case HEART: p.img = "heart"; if (a.wait > 0) { p.sx = 1.0001f; p.sy = 1 - 0.3f * std::fabs(std::sin(a.wait * 8)); } break;
      case PARCEL: p.img = "parcels"; break;
      case GNASH: p.img = "teeth"; p.rot = 0.3f * std::sin(a.t * 24); break;
      case ROBOT: p.img = a.hp <= 4 || a.st == 9 ? "robot_bad" : "robot"; if (a.st != 9) { p.dy = -9 * std::fabs(std::sin(a.t * U::PI / 0.62f)); p.rot = 0.04f * std::sin(a.t * U::PI / 0.62f) + (a.wait > 0 ? 0.06f * std::sin(a.age * 50) : 0); } break;
      case TENOR: p.img = a.st == 9 ? "ten_hit" : "ten_stab"; if (a.st != 9) p.rot = 0.05f * std::sin(a.age * 3); break;
      case BEETLE: p.img = "beetle"; p.flip = a.dir > 0; p.dy = -std::fabs(std::sin(a.t * 22)) * 4; break;
      default: return false;
    }
    return true;
  }
  bool target(const Act& a) override { return a.st != 9 && !(a.kind == PHONE && a.st) && !(a.kind == BUZZER && a.st) && !(a.kind == GIRL && a.st) && a.y > -60; }
  float gun() override { return paying ? 1.5f : 1; }
  void struck(Act& a, float x, float y) override {
    switch (a.kind) {
      case GOOD: {
        cheaper(a.mult ? 9 : 19); if (a.type == DUCK) { a.hp++; a.t = 0; a.s *= 1.42f; points(a.x, y - 40, 4 + a.hp * 2); fx("quack", 1, a.x, 1.5f - 0.15f * a.hp); if (a.hp == 4) say("hos_duck", 4); if (a.hp > 6) burstDuck(a); return; }
        if (a.type == VACUUM && a.st != 5) { points(a.x, y - 40, 10); a.st = 5; a.t = 0; a.hp = 1; a.rot = 0; a.y = BELT; fx("button", 1, a.x); say("hos_vac", 3); note("a vacuum cleaner with an appetite", "ein Staubsauger mit Appetit"); return; }
        points(a.x, y - 30, a.mult == 0 ? 6 : a.mult == 1 ? 9 : 14); fx("pop", 0.7f, a.x, 0.8f + 0.25f * a.mult);
        if (a.type == KNIVES && a.mult < 2) { for (int i = 0; i < 2; i++) smash(U::rand(240, W - 240), U::rand(140, 460)); A::sfx("glass", power == MUTE || host ? 0 : 0.7f, 0, 1.4f); pops.push_back({cam + W / 2, 300, 0, T("THWACK!", "ZACK ZACK!"), "#ffffff", 60}); note("a set of knives in the screen", "ein Messerset in der Scheibe"); }
        if (a.type == FISH) { int s = ELISE[(a.id + a.mult) % 9]; A::sfx(s >= 0 ? "note_hi" : "note_lo", power == MUTE || host ? 0 : 1, 0, std::pow(2.f, (s >= 0 ? s - 3 : s + 5) / 12.f)); a.wait = 1; note("a fish that knows Beethoven", "ein Fisch, der Beethoven kann"); }
        if (a.type == GNOME && lampT <= 0) { lampT = 2.6f; fx("button", 1, a.x, 0.7f); note("a garden gnome with its light off", "ein Gartenzwerg ohne Licht"); }
        if (a.type == TOASTER) { float tx = a.x, ty = a.y; Act c = a; a.dead = true; Act& g = add(GNASH, tx, ty - 90, 0.14f); g.vy = -520; g.vx = U::rand(-120, 120); g.depth = 760; fx("boing", 0.7f, tx); if (c.mult < 2) split(c, x); return; }
        burst(x, y, 6, 3, rgba(U::randi(150, 255), U::randi(120, 255), U::randi(90, 255), 1), 240); if (a.mult >= 2) { out(a); return; } { Act c = a; a.dead = true; split(c, x); } return; }
      case HOST: if (a.st == 1) { points(a.x, y - 30, 5); return; } a.hp--; points(a.x, y - 40, 25, "#a8ffb0"); fx("yelp", 0.9f, a.x, 1.2f); a.st = 1; a.t = 0; cheaper(70); if (a.hp == -2) note("a hairdo that gives up", "eine Frisur, die aufgibt"); return;
      case GIRL: points(a.x, y - 40, 15); a.st = 1; a.t = 0; fx("thud", 0.6f, a.x, 1.3f); note("an assistant made of cardboard", "eine Assistentin aus Pappe"); return;
      case PHONE: { int n = goods(); a.st = 1; a.t = 0; sold++; double v = std::min(120, 12 + 5 * n); points(a.x, y - 60, v, "#a8ffb0"); fx("cash", 1, a.x); pops.push_back({a.x, y - 130, 0, T("SOLD!", "VERKAUFT!"), "#a8ffb0", 46}); say("hos_phone", 3); cheaper(-60); return; }
      case BUZZER: points(a.x, y - 40, 20); a.st = 1; fx("siren", 0.5f, a.x, 1.5f); fx("applause", 0.9f); rain = 22; rainT = 0; pops.push_back({cam + W / 2, 260, 0, T("EVERYTHING MUST GO!", "ALLES MUSS RAUS!"), "#ffe27a", 58}); note("everything must go", "alles muss raus"); return;
      case HEART: points(a.x, y - 40, 10); a.wait = 0.5f; fx("boing", 0.9f, a.x, 0.7f); { float ax = a.x; Act& g = good(U::randi(0, GOODS - 1), 1, ax, FLOOR - 160, -700); g.vx = U::rand(-60, 60); } return;
      case PARCEL: points(a.x, y - 30, 12); fx("paper", 0.8f, a.x); burst(x, y, 14, 3, rgba(U::randi(150, 255), U::randi(60, 200), U::randi(60, 200), 1), 320); a.dead = true; return;
      case GNASH: points(a.x, y - 30, 20); fx("clack", 1, a.x, 1.5f); out(a, 520); return;
      case TENOR: points(a.x, y - 40, 60, "#a8ffb0"); fx("aah", 1, a.x, 1.4f); out(a, 420); note("a tenor at half price", "ein Tenor zum halben Preis"); return;
      case ROBOT: { a.hp--; a.wait = 0.4f; points(a.x + U::rand(-70, 70), y - 30, 30, "#ffd0ff"); fx("thud", 1, a.x, 1.6f); fx("glass", 0.4f, a.x, 2); burst(x, y, 10, 0, rgba(255, 220, 90, 1), 380); burst(x, y, 4, 3, rgba(150, 156, 170, 1), 320); if (a.hp > 0) return; float ax = a.x, ay = a.y; points(ax, ay - 420, 250, "#ffd0ff"); out(a, 640); a.spin = 1.4f; fx("crash", 1, ax, 0.9f); shake = 1.5f; burst(ax, ay - 200, 60, 0, rgba(255, 200, 80, 1), 700, 300); for (int i = 0; i < 8; i++) { int t; do t = U::randi(0, GOODS - 1); while (t == DUCK || t == VACUUM); Act& g = good(t, 2, ax, ay - 250, -U::rand(300, 900)); g.vx = U::rand(-460, 460); } return; }
      case BEETLE: { points(a.x, y - 30, 15, "#fff0a0"); int p = a.type; a.dead = true; burst(x, y, 16, 0, rgba(255, 214, 90, 1), 320); start(p); return; }
      default: return;
    }
  }
  void finish() override { say("hos_end", 9); int n = 0; for (auto& a : acts) if (a.kind == GOOD && a.mult == 0 && n++ < 3) luggage.goods.push_back(a.type); while (luggage.goods.size() < 3) luggage.goods.push_back((int)luggage.goods.size() * 2 + 1); }
  void behind(Canvas& c) override {
    const double q = c.scale(); double x = -std::round(cam * q) / q; c.drawImage(pic("shop", "world"), x, 0, WORLD, H);
    float px = 1437 - cam, py = 280; if (px > -150 && px < W + 150) { float k = 1 + 0.16f * soldT; std::string s = price > 0 ? std::to_string(price) + ",–" : "–" + std::to_string(-price) + ",–"; label(c, s, px, py - 4, 44 * k, price > 0 ? "#d8203a" : "#1f9a4a", Align::Center, 176); text(c, price > 0 ? T("only", "nur") : T("we pay", "wir zahlen"), px, py - 46, 22, "#7a4a2a", Align::Center, 700, 130); text(c, T("while it breaks", "solange es kaputt geht"), px, py + 36, 17, "#7a4a2a", Align::Center, 600, 150); }
    float lx = 402 - cam; if (lx > -170 && lx < W + 170) { text(c, T("only", "nur noch"), lx, 234, 26, "#7a4a2a", Align::Center, 700, 170); label(c, std::to_string(goods()), lx, 282, 64, "#d8203a", Align::Center, 170); text(c, T("left", "Stück"), lx, 330, 26, "#7a4a2a", Align::Center, 700, 170); }
    float sx = 1018 - cam; if (sx > -140 && sx < W + 140) { text(c, T("sold", "verkauft"), sx, 268, 18, "#7a4a2a", Align::Center, 700, 90); label(c, std::to_string(sold), sx, 300, 40, "#d8203a", Align::Center, 90); }
  }
  void front(Canvas& c) override {
    if (lampT > 0) { float u = std::min(1.f, lampT * 4) * std::min(1.f, (2.6f - lampT) * 8 + 0.1f); c.fillStyle(rgba(6, 4, 26, 0.8f * u)); c.fillRect(-20, -20, W + 40, H + 40); }
    if (water > 0) { float top = H - water * H; for (int k = 0; k < 2; k++) { c.fillStyle(k ? rgba(70, 150, 235, 0.42f) : rgba(150, 215, 255, 0.35f)); c.beginPath(); c.moveTo(-20, H + 20); for (int i = 0; i <= 44; i++) c.lineTo(-20 + i * 30, top + k * 9 + 6 * std::sin(i * 0.5f + now * (2.2f + k)) + 4 * std::sin(i * 0.23f - now * 1.3f)); c.lineTo(W + 20, H + 20); c.closePath(); c.fill(); } Img& d = pic("p_duck", "w"); for (int i = 0; i < 4; i++) { float x = std::fmod(200 + i * 390 + now * 26 - cam * 0.4f + 6000, 1500.f) - 100; c.drawImage(d, x, top - 46 + 6 * std::sin(x * 0.02f + now * 2.2f), 64, 76); } }
  }
};
}  // namespace
Show* makeShop() { return new Shop; }
}  // namespace NT
