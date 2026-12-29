// COLD BEARING: the control room – chart, hydrophone, orders. The player gets exactly what his boat hears, nothing more.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "store.h"

namespace I = Input;

namespace CB {
using namespace UI;
using namespace Sea;
using Paper::sx; using Paper::sy; using Paper::K; using Paper::MX; using Paper::MY;

Battle battle;
namespace Test { int level = 1, seed = 0; bool autoplay = false; std::function<std::string()> info; }

const char* captainName(int i) {
  switch (i) { case 0: return "Barnaby Finch"; case 1: return "Ingrid Holm"; case 2: return "Silas Grey"; default: return T("Training", "Ausbildung"); }
}

namespace {
constexpr float PX0 = 934, PW = 334;                         // the instruments
constexpr float WX = 942, WY = 40, WW = 318, WH = 158;       // the waterfall
constexpr int ROWS = 100;

struct Line { V from; float brg, t; bool snapped; };
struct Blip { V p; float s, t; bool same; };
struct Guess { bool on = false; V p; float course = 0, v = 0, t = 0; V at(float now) const { return p + heading(course) * (v * (now - t)); } };
struct Seen { V p; float brg, dist, t; };                    // the enemy's ping
struct Flash { V p; float t; bool big; };
struct Msg { float t; std::string s; int kind; };
struct Contact { int id, kind; float brg, since, last, snr; bool told = false, lost = false; };
enum Id { B_PING = 1, B_FISH, B_LAYER, B_BAIT, B_FAST, B_ERASE, B_BAND, B_GEAR = 20, B_CHART = 30, B_FALL, B_CONT = 40, B_HELP, B_MENU, B_CLOSE };

struct Room : State {
  std::unique_ptr<Captain> foe, self;                        // self plays for the player in test runs
  std::vector<Line> lines; std::vector<Blip> blips; std::vector<Seen> seen; std::vector<Flash> flashes; std::deque<Msg> log;
  std::vector<Contact> contacts;
  Guess guess;
  BLImage fall; float fallT = 0;
  float beam = 90, endT = 0, alarmT = 0, alarmBrg = 0, sndT = 0, pressT = 0, hurt = 0, creakT = 20;
  bool aim = false, fast = false, pause = false, help = false, drag = false; int aimBand = ABOVE; float dx0 = 0, dy0 = 0;
  int step = 0; float stepT = 0, held = 0; V stepPos; int hits = 0; bool firstEcho = false;   // training
  int wfMark = -1;

  World& w() { return battle.w; }
  Boat& me() { return battle.w.boat[0]; }

  void enter(const Arg& a) override {
    battle.level = a.level; battle.running = true;
    battle.seed = Test::seed ? (uint32_t)Test::seed : (uint32_t)U::randi(1, 90000);
    if (a.level == 3) battle.seed = 4;
    w().begin(battle.seed, a.level == 3 ? 2 : 4);
    lines.clear(); blips.clear(); seen.clear(); flashes.clear(); log.clear(); contacts.clear(); guess = {};
    fall.create(BINS, ROWS, BL_FORMAT_PRGB32); { BLContext c(fall); c.fill_all(BLRgba32(0xFF0D0A06)); c.end(); }
    beam = 90; endT = alarmT = hurt = 0; aim = fast = pause = help = drag = false; aimBand = ABOVE; step = 0; stepT = held = 0; hits = 0; firstEcho = false; wfMark = -1; creakT = 20;
    foe.reset(); self.reset();
    if (a.level < 3) { foe = std::make_unique<Captain>(1, CAPTAINS[a.level], battle.seed * 7 + 1); foe->begin(w()); }
    else {
      w().traffic = false; me().pos = {2.7f, 5.5f}; me().gear = HALF; me().speed = SPEED[HALF];
      Boat& o = w().boat[1]; o.pos = {6.4f, 5.6f}; o.course = o.want = 180; o.gear = HALF; o.hull = 9;
      stepPos = me().pos;
    }
    if (Test::autoplay && a.level < 3) { self = std::make_unique<Captain>(0, CAPTAINS[2], battle.seed * 5 + 3); self->begin(w()); }
    say(T("Somewhere in the east there is another boat. Find it before it finds you.", "Irgendwo im Osten ist ein anderes Boot. Finde es, bevor es dich findet."), 0);
    A::music(""); A::sea(true); A::say("start");
    I::clearHeld();
  }
  void say(const std::string& s, int kind = 0) { log.push_back({w().t, s, kind}); if (log.size() > 40) log.pop_front(); }
  void leave() { A::sea(false); A::hush(); battle.running = false; }

  /* ---------- orders ---------- */
  void gear(int g) {
    if (g < STOP || g > FULL || g == me().gear) return;
    me().gear = g; A::sfx("telegraph", 0.55f);
    static const char* EN[] = {"Stop engines.", "Slow ahead.", "Half ahead.", "Full ahead! They will hear us for miles."};
    static const char* DE[] = {"Maschinen stopp.", "Schleichfahrt.", "Halbe Fahrt.", "Volle Fahrt! Das hört man meilenweit."};
    say(T(EN[g], DE[g]));
  }
  void ping() {
    if (w().ping(0)) { A::sfx("ping", 0.9f); fast = false; } else A::sfx("deny", 0.4f);
  }
  void fire(V at) {
    if (len(at - me().pos) >= FISH_RUN) { A::sfx("deny", 0.4f); say(T("Too far for a torpedo.", "Zu weit für einen Torpedo.")); return; }
    if (!w().chart.clear(me().pos, at, 5)) { A::sfx("deny", 0.4f); say(T("There is land in between.", "Da liegt Land dazwischen.")); return; }
    if (w().fire(0, at, aimBand)) { A::sfx("launch", 0.9f); A::say("fired"); aim = false; char b[120]; std::snprintf(b, sizeof b, T("Torpedo away, course %s, %s the layer.", "Torpedo los, Kurs %s, %s der Schicht."), deg(bearing(me().pos, at)).c_str(), aimBand ? T("below", "unter") : T("above", "über")); say(b); }
    else { A::sfx("deny", 0.4f); say(T("No tube is loaded.", "Kein Rohr geladen.")); }
  }
  // a bearing: the pencil takes the noise next to the pointer
  void takeBearing(float b) {
    const Contact* best = nullptr; float bs = 0;
    for (auto& c : contacts) if (!c.lost && w().t - c.last < 1.5f) { float d = std::fabs(turn(b, c.brg)); if (d < 8 && c.snr / (1 + d) > bs) { bs = c.snr / (1 + d); best = &c; } }
    lines.push_back({me().pos, best ? best->brg : b, w().t, best != nullptr});
    if (lines.size() > 14) lines.erase(lines.begin());
    A::sfx("pencil", 0.6f);
    say(std::string(best ? T("Bearing marked: ", "Peilung eingetragen: ") : T("Line drawn, nothing to hear there: ", "Linie gezogen, dort ist nichts zu hören: ")) + deg(lines.back().brg));
  }
  void layer() {
    int b = 1 - me().wantBand;
    if (b == BELOW && !w().chart.deep(me().pos)) { A::sfx("deny", 0.4f); say(T("Too shallow here to dive below the layer.", "Hier ist es zu flach, um unter die Schicht zu tauchen."), 1); return; }
    w().dive(0, b); A::sfx("ballast", 0.7f); say(b ? T("Diving below the layer.", "Wir tauchen unter die Schicht.") : T("Rising above the layer.", "Wir steigen über die Schicht."));
  }

  void input(double dt) override {
    if (help) { int c = clicked(); if (c == B_CLOSE || I::hit("back") || I::pad.pressed.count(9)) help = false; return; }
    if (pause) {
      int c = clicked();
      if (c == B_CONT || I::hit("back") || I::pad.pressed.count(9)) { pause = false; A::ear.master = A::muted ? 0 : A::sfxVol; }
      else if (c == B_HELP) help = true;
      else if (c == B_MENU) { leave(); Main::setState("title"); }
      return;
    }
    if (w().over) { if (endT > 2 && (I::mouse.clicked || I::hit("confirm") || I::hit("back"))) endT = 99; return; }
    bool wasAim = aim;
    if (I::hit("back") && aim) aim = false;
    else if (I::hit("pause") || I::pad.pressed.count(9)) { pauseGame(); return; }
    Boat& b = me();
    int c = clicked(false);
    if (I::keyHit({"KeyW", "ArrowUp"}) || I::pad.pressed.count(12)) gear(b.gear + 1);
    if (I::keyHit({"KeyS", "ArrowDown"}) || I::pad.pressed.count(13)) gear(b.gear - 1);
    if (I::keyHeld({"KeyA", "ArrowLeft"}) || I::pad.buttons[14]) w().steer(0, b.course - 25);
    if (I::keyHeld({"KeyD", "ArrowRight"}) || I::pad.buttons[15]) w().steer(0, b.course + 25);
    if (I::keyHit({"Space"}) || I::pad.pressed.count(3) || c == B_PING) ping();
    if (I::keyHit({"KeyE", "KeyQ"}) || I::pad.pressed.count(4) || c == B_LAYER) { if (aim) { aimBand = 1 - aimBand; A::sfx("tick", 0.6f); } else layer(); }
    if (I::keyHit({"KeyT"}) || I::pad.pressed.count(2) || c == B_FISH) { if (aim) aim = false; else if (b.fish > 0) { aim = true; drag = false; A::sfx("tick", 0.6f); } else A::sfx("deny", 0.4f); }
    if (c == B_BAND) { aimBand = 1 - aimBand; A::sfx("tick", 0.6f); }
    if (I::keyHit({"KeyC"}) || I::pad.pressed.count(5) || c == B_BAIT) { if (w().bait(0)) { A::sfx("launch", 0.5f, 0, 1.5f); say(T("Decoy out. It sounds like a boat at half speed.", "Köder ausgesetzt. Er klingt wie ein Boot bei halber Fahrt.")); } else A::sfx("deny", 0.4f); }
    if (I::keyHit({"Tab"}) || I::pad.pressed.count(7) || c == B_FAST) { fast = !fast; A::sfx("tick", 0.6f); }
    if (I::keyHit({"KeyX"}) || I::pad.pressed.count(8) || c == B_ERASE) { lines.clear(); guess.on = false; seen.clear(); A::sfx("pencil", 0.5f, 0, 0.7f); }
    if (I::mouse.wheel) { if (aim) { aimBand = 1 - aimBand; A::sfx("tick", 0.6f); } else gear(b.gear - (I::mouse.wheel > 0 ? 1 : -1)); }
    if (c >= B_GEAR && c < B_GEAR + 4) gear(c - B_GEAR);
    float mx = I::mouse.x, my = I::mouse.y;
    bool onChart = inRect(mx, my, MX, MY, MW * K, MH * K), onFall = inRect(mx, my, WX, WY, WW, WH);
    V p = Paper::sea(mx, my);
    if (onChart && len(p - b.pos) > 0.08f) beam = bearing(b.pos, p); else if (onFall) beam = (mx - WX) / WW * 360;
    if (c == B_CHART) { if (aim) fire(p); else { w().goTo(0, p); if (b.route.empty()) { A::sfx("deny", 0.4f); say(T("There is no way there.", "Dorthin führt kein Weg.")); } else { if (b.gear == STOP) gear(SLOW); A::sfx("tick", 0.4f); } } }
    if (c == B_FALL) takeBearing(beam);
    if (I::mouse.rclicked) {
      if (wasAim) aim = false;                                  // on the gamepad B is "back" as well
      else if (onFall) takeBearing(beam);
      else if (onChart) { drag = true; dx0 = mx; dy0 = my; pressT = 0; }
    }
    if (drag) {
      pressT += (float)dt;
      if (!(I::mouse.buttons & 4)) {
        drag = false; float l = std::hypot(mx - dx0, my - dy0);
        if (l > 12) { guess.on = true; guess.p = Paper::sea(dx0, dy0); guess.course = bearing({dx0, dy0}, {mx, my}); guess.v = guessSpeed(l); guess.t = w().t; A::sfx("pencil", 0.6f, 0, 0.85f); }
        else if (guess.on && std::hypot(sx(guess.at(w().t).x) - dx0, sy(guess.at(w().t).y) - dy0) < 12) guess.on = false;
        else takeBearing(bearing(b.pos, Paper::sea(dx0, dy0)));
      }
    }
  }
  // the arrow shows the way of one minute
  static float guessSpeed(float px) { return std::min(SPEED[FULL], px / K / 60); }

  /* ---------- what the crew hears ---------- */
  void events() {
    while (!w().events[0].empty()) {
      Ev e = w().events[0].front(); w().events[0].pop_front();
      if (self) botEvents.push_back(e);
      float t = w().t, pan = std::sin(turn(beam, e.brg) * U::PI / 180) * 0.8f;
      switch (e.what) {
        case PINGED: seen.push_back({e.pos, e.brg, e.val, t}); if (seen.size() > 4) seen.erase(seen.begin()); A::sfx("pinged", U::clamp(1.25f - e.val / 14, 0.45f, 1.1f), pan); A::say("pinged", true); say(std::string(T("SONAR! He has pinged us from ", "SONAR! Er hat uns angepeilt, aus ")) + deg(e.brg), 2); fast = false; break;
        case ECHO: blips.push_back({e.pos, e.val, t, e.band != 0}); if (blips.size() > 40) blips.erase(blips.begin()); A::sfx("echo", 0.35f + e.val * 0.6f, pan, e.band ? 1.f : 0.94f); fast = false; echoN++; break;
        case ECHO_END: { char s[96]; if (echoN) std::snprintf(s, sizeof s, echoN == 1 ? T("One echo.", "Ein Echo.") : T("%d echoes. One of them may be him.", "%d Echos. Eines davon könnte er sein."), echoN); else std::snprintf(s, sizeof s, "%s", T("No echo.", "Kein Echo.")); say(s); echoN = 0; firstEcho = true; break; }
        case PING_OUT: echoN = 0; break;
        case LAUNCH: A::sfx("launch_far", 0.8f, pan); A::say("launch", true); say(std::string(T("Torpedo launched! Bearing ", "Torpedo gestartet! Peilung ")) + deg(e.brg), 2); alarmT = 6; alarmBrg = e.brg; fast = false; break;
        case BOOM: flashes.push_back({e.pos, t, e.id >= 0}); A::sfx(e.id == 0 ? "hit" : "boom", e.id == 0 ? 1.1f : U::clamp(0.5f + e.val * 0.03f, 0.5f, 1), pan); if (e.id < 0) say(T("Explosion! It was only a decoy.", "Explosion! Es war nur ein Köder."), 1); fast = false; break;
        case HIT: if (e.val == 1) { hurt = 1; A::say("hit", true); say(T("We are hit! Damaged screw: we are louder and slower now.", "Treffer bei uns! Schraube beschädigt: Wir sind jetzt lauter und langsamer."), 2); } else { hits++; A::say("got", true); say(T("Hit! He is damaged. One more.", "Treffer! Er ist beschädigt. Noch einer."), 1); } break;
        case SUNK: fast = false; if (e.val == 1) hurt = 1; break;
        case LOADED: A::sfx("loaded", 0.6f); say(T("Tube loaded.", "Rohr geladen.")); break;
        case GROUND: A::sfx("telegraph", 0.5f); A::say("ground"); say(T("Land ahead! Engines stopped.", "Land voraus! Maschinen gestoppt."), 1); fast = false; break;
        case EDGE: A::sfx("telegraph", 0.5f); say(T("Edge of the chart. Engines stopped.", "Kartenrand. Maschinen gestoppt."), 1); fast = false; break;
        case SHOAL: say(T("The water gets shallow. We rise above the layer.", "Es wird flach. Wir steigen über die Schicht."), 1); A::sfx("ballast", 0.6f); break;
        case DIVED: say(e.val == 1 ? T("Below the layer.", "Unter der Schicht.") : T("Above the layer.", "Über der Schicht.")); break;
        case FISH_LOCK: A::say("lock"); say(T("Our torpedo has found something!", "Unser Torpedo hat etwas gefunden!"), 1); break;
        case FISH_OUT: say(T("Our torpedo has run out.", "Unser Torpedo ist ausgelaufen.")); break;
        default: break;
      }
    }
  }
  std::vector<Ev> botEvents; int echoN = 0;
  void listen() {
    float t = w().t;
    for (auto& h : w().heard[0]) {
      if (h.own) continue;
      Contact* c = nullptr; for (auto& q : contacts) if (q.id == h.id) c = &q;
      if (!c) { contacts.push_back({h.id, h.kind, h.brg, t, t, h.snr}); c = &contacts.back(); }
      if (c->lost) { c->lost = false; c->told = false; c->since = t; c->brg = h.brg; }
      c->brg = norm(c->brg + turn(c->brg, h.brg) * 0.16f); c->last = t; c->snr = h.snr;
      if (h.kind == FISH && h.snr > 3) { alarmT = std::max(alarmT, 0.6f); alarmBrg = c->brg; }
      if (!c->told && t - c->since > (h.kind == FISH ? 0.2f : 1.6f) && h.snr > 1.25f) {
        c->told = true; fast = false; std::string d = deg(c->brg);
        switch (h.kind) {
          case SCREW: case DECOY: A::say("contact"); say(std::string(T("Screws, bearing ", "Schraubengeräusch in ")) + d, 1); break;
          case MERCHANT: A::say("freighter"); say(std::string(T("A freighter, slow and heavy, bearing ", "Ein Frachter, langsam und schwer, in ")) + d); break;
          case WHALE: A::say("whale"); say(std::string(T("A whale sings, bearing ", "Ein Wal singt, in ")) + d); break;
          case FISH: A::say("torpedo", true); say(std::string(T("Fast screws: TORPEDO, bearing ", "Schnelle Schrauben: TORPEDO in ")) + d, 2); break;
        }
      }
    }
    for (auto& c : contacts) if (!c.lost && t - c.last > (c.kind == FISH ? 2 : 9)) { c.lost = true; if (c.told && c.kind < FISH) say(std::string(T("Contact lost, last bearing ", "Kontakt verloren, zuletzt in ")) + deg(c.brg)); }
    contacts.erase(std::remove_if(contacts.begin(), contacts.end(), [&](const Contact& c) { return c.lost && t - c.last > 120; }), contacts.end());
  }
  void waterfall() {
    BLImageData d; fall.make_mutable(&d);
    uint8_t* px = (uint8_t*)d.pixel_data;
    std::memmove(px + d.stride, px, (size_t)d.stride * (ROWS - 1));
    uint32_t* o = (uint32_t*)px; const float* sp = w().spectrum[0];
    for (int i = 0; i < BINS; i++) {
      float a = U::clamp(std::log2(1 + sp[i]) / 4.6f, 0, 1), r, g, b;
      if (a < 0.45f) { float q = a / 0.45f; r = U::lerp(13, 150, q); g = U::lerp(10, 78, q); b = U::lerp(6, 14, q); } else { float q = (a - 0.45f) / 0.55f; r = U::lerp(150, 255, q); g = U::lerp(78, 232, q); b = U::lerp(14, 170, q); }
      o[i] = 0xFF000000u | (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)b;
    }
  }
  // the loudspeaker: loud where the hydrophone points, faint everywhere else
  void sound() {
    Ear& e = A::ear; const Boat& b = me();
    e.master = w().over || A::muted ? 0 : A::sfxVol;
    struct Q { const Heard* h; float g; }; std::vector<Q> v;
    for (auto& h : w().heard[0]) {
      float d = turn(beam, h.trueBrg), lobe = 0.13f + 0.87f * std::exp(-d * d / 420), g = U::clamp(0.20f + 0.42f * std::log10(std::max(0.8f, h.snr)), 0, 1.15f) * lobe;
      if (h.own) g *= 0.35f;
      v.push_back({&h, g});
    }
    std::sort(v.begin(), v.end(), [](const Q& a, const Q& c) { return a.g > c.g; });
    bool used[Ear::SLOTS] = {}, done[32] = {};
    for (size_t i = 0; i < v.size() && i < 32; i++) for (int k = 0; k < Ear::SLOTS; k++) if (!done[i] && e.s[k].kind >= 0 && e.s[k].id == v[i].h->id) { set(e.s[k], *v[i].h, v[i].g); used[k] = done[i] = true; }
    for (size_t i = 0; i < v.size() && i < 32; i++) if (!done[i]) for (int k = 0; k < Ear::SLOTS; k++) if (!used[k]) { set(e.s[k], *v[i].h, v[i].g); used[k] = true; break; }
    for (int k = 0; k < Ear::SLOTS; k++) if (!used[k]) e.s[k].gain = 0;
    float q = b.speed / SPEED[FULL];
    e.sea = (b.band == ABOVE ? 0.55f : 0.34f); e.own = q * q; e.engine = b.speed > 0.001f ? 0.35f + 0.65f * q : 0;
  }
  void set(Ear::Slot& s, const Heard& h, float g) {
    s.id = h.id; s.kind = h.kind; s.gain = g; s.pan = std::sin(turn(beam, h.trueBrg) * U::PI / 180) * 0.85f;
    const Boat& o = w().boat[1]; float rate = 1; int band = ABOVE; V p = me().pos;
    if (h.kind == SCREW) { rate = 0.4f + o.speed / SPEED[SLOW] * 1.8f; band = o.band; p = o.pos; }
    else if (h.kind == DECOY) { rate = 4.0f; for (auto& q : w().baits) if (q.id == h.id) { band = q.band; p = q.pos; } }
    else if (h.kind == MERCHANT) { rate = 1.35f; p = w().ship.pos; }
    else if (h.kind == WHALE) { band = w().cow.band; p = w().cow.pos; }
    else for (auto& q : w().fish) if (q.id == h.id) { band = q.band; p = q.pos; rate = 1 + 0.25f * U::clamp(1 - len(q.pos - me().pos) / 3, 0, 1); }
    s.rate = rate; s.dist = U::clamp(len(p - me().pos) / 11 + (band != me().band ? 0.4f : 0), 0, 0.88f);
  }

  /* ---------- training ---------- */
  void train(float dt) {
    if (battle.level != 3 || w().over) return;
    Boat &b = me(), &o = w().boat[1];
    if (o.route.empty()) w().goTo(1, o.pos.y > 6.4f ? V{6.5f, 5.4f} : V{6.0f, 7.3f});
    if (o.gear == STOP) o.gear = HALF;
    if (b.fish < 2) b.fish = 8;
    b.hull = 2; stepT += dt;
    float tb = bearing(b.pos, o.pos);
    auto next = [&] { step++; stepT = 0; held = 0; stepPos = b.pos; A::sfx("done", 0.6f); };
    switch (step) {
      case 0: if (!b.route.empty() && len(b.pos - stepPos) > 0.25f) next(); break;
      case 1: if (b.gear <= SLOW) next(); break;
      case 2: { bool hears = false; for (auto& h : w().heard[0]) hears |= h.id == 1; if (hears && std::fabs(turn(beam, tb)) < 9) held += dt; if (held > 2.5f) next(); break; }
      case 3: if (!lines.empty() && lines.back().snapped) next(); break;
      case 4: if (lines.size() >= 2 && lines.back().snapped) { for (size_t i = 0; i + 1 < lines.size(); i++) if (lines[i].snapped && std::fabs(turn(lines[i].brg, lines.back().brg)) > 7) { next(); break; } } break;
      case 5: if (firstEcho && stepT > 3) next(); else if (stepT < 0.1f) firstEcho = false; break;
      case 6: if (guess.on && len(guess.at(w().t) - o.pos) < 1.6f) next(); break;
      case 7: if (hits > 0) next(); break;
      case 8: if (b.band == BELOW && b.diveT <= 0) next(); break;
      case 9: if (stepT > 16) next(); break;
      default: leave(); Store::setBool("trained", true); Main::setState("title"); break;
    }
  }
  void autoTrain() {                                          // test runs: does what the text asks for
    Boat &b = me(), &o = w().boat[1]; float tb = bearing(b.pos, o.pos); if (stepT < 1.5f) return;
    switch (step) {
      case 0: if (b.route.empty()) w().goTo(0, {3.4f, 6.4f}); break;
      case 1: gear(SLOW); break;
      case 2: beam = tb; break;
      case 3: if (lines.empty() || !lines.back().snapped) { beam = tb; takeBearing(tb); } break;
      case 4: if (b.route.empty()) w().goTo(0, {3.6f, 7.4f}); if (std::fabs(turn(lines[0].brg, tb)) > 12 && std::fmod(stepT, 2) < 0.02f) takeBearing(tb); break;
      case 5: ping(); break;
      case 6: guess.on = true; guess.p = o.pos; guess.course = o.course; guess.v = o.speed; guess.t = w().t; break;
      case 7: if (w().fish.empty() && b.ready()) { V at = o.pos; for (int i = 0; i < 5; i++) at = o.pos + heading(o.course) * (o.speed * len(at - b.pos) / FISH_SPEED); aimBand = ABOVE; fire(at); } break;
      case 8: if (b.wantBand == ABOVE) layer(); break;
    }
  }
  std::string stepText() {
    switch (step) {
      case 0: return T("Click on the chart: the boat sails there. (A and D steer by hand.)", "Klick auf die Karte: Das Boot fährt dorthin. (Mit A und D steuerst du von Hand.)");
      case 1: return T("The dashed circle shows how far away others can hear you. Slow down with S or the telegraph on the right and watch it shrink.", "Der gestrichelte Kreis zeigt, wie weit man dich hört. Werde mit S oder dem Maschinentelegrafen rechts langsamer und sieh, wie er schrumpft.");
      case 2: return T("Somebody is out there. The hydrophone points where the mouse points. Sweep around the boat until you hear his screw, then hold still.", "Da draußen ist jemand. Das Horchgerät zeigt dorthin, wo die Maus ist. Dreh dich ums Boot, bis du seine Schraube hörst, dann stillhalten.");
      case 3: return T("Right-click in that direction. The pencil draws the bearing: he is somewhere on this line, but you do not know how far.", "Rechtsklick in diese Richtung. Der Stift zieht die Peilung: Irgendwo auf dieser Linie ist er, aber wie weit, weißt du nicht.");
      case 4: return T("Sail a good way across that line, listen again and right-click again. Where the two lines cross, there he is.", "Fahr ein gutes Stück quer zu dieser Linie, horche noch einmal und mach wieder einen Rechtsklick. Wo sich die Linien kreuzen, da ist er.");
      case 5: return T("Now the loud way: SPACE sends a ping. Every echo gets a cross, wrecks and whales as well. In a real battle everybody would now know where you are.", "Jetzt der laute Weg: Die LEERTASTE schickt einen Ping. Jedes Echo wird ein Kreuz, auch Wracks und Wale. Im Gefecht wüsste jetzt jeder, wo du bist.");
      case 6: return T("Drag with the right button from the place where he is to where he is going. This is your guess: it sails on by itself.", "Zieh mit der rechten Maustaste von dort, wo er ist, in seine Fahrtrichtung. Das ist deine Vermutung: Sie fährt von selbst weiter.");
      case 7: return T("Press T, then click where he will be when the torpedo arrives; the small ring on his course helps. He is ABOVE the layer.", "Drück T und klick dorthin, wo er sein wird, wenn der Torpedo ankommt. Der kleine Ring auf seinem Kurs hilft. Er fährt ÜBER der Schicht.");
      case 8: return T("Hit! Now hide: E dives below the layer. Sound hardly gets through it. Tinted water is too shallow for that.", "Treffer! Jetzt versteck dich: Mit E tauchst du unter die Schicht. Da kommt kaum Schall durch. Getöntes Wasser ist dafür zu flach.");
      default: return T("Torpedoes stay on their side of the layer, too. If one comes for you: change depth, drop a decoy with C and get out of its way. You are ready.", "Auch Torpedos bleiben auf ihrer Seite der Schicht. Kommt einer auf dich zu: Tiefe wechseln, mit C einen Köder aussetzen und weg. Du bist bereit.");
    }
  }

  void update(double ddt) override {
    float dt = (float)ddt;
    if (pause || help) { A::ear.master = 0; return; }
    int n = fast && !w().over ? 4 : 1;
    for (int i = 0; i < n && !(i && !fast); i++) {
      bool before = w().over;
      w().step(dt);
      events();
      if (foe) foe->think(w(), dt); else w().events[1].clear();
      if (self) { std::deque<Ev> k(botEvents.begin(), botEvents.end()); botEvents.clear(); w().events[0].swap(k); self->think(w(), dt); w().events[0].clear(); }
      if ((fallT -= dt) <= 0) { fallT += 0.25f; waterfall(); listen(); }
      if (w().over && !before) { A::sfx("sunk", 1); A::ear.master = 0; A::say(w().winner == 0 ? "won" : w().winner == 1 ? "lost" : "draw", true); aim = drag = false; }
    }
    if (w().over && (endT += dt) > 7) { A::sea(false); battle.running = false; Main::setState("debrief", {"", "", battle.level}); return; }
    sound(); if (Test::autoplay && battle.level == 3) autoTrain(); train(dt);
    if (Main::state != "room") return;
    alarmT = std::max(0.f, alarmT - dt); hurt = std::max(0.f, hurt - dt * 0.5f);
    if (alarmT > 0 && (sndT -= dt) <= 0 && !w().over) { sndT = 1.6f; A::sfx("alarm", 0.35f); }
    if ((creakT -= dt) <= 0) { creakT = U::rand(18, 50); if (me().band == BELOW) A::sfx("creak" + std::to_string(U::randi(1, 3)), U::rand(0.25f, 0.5f), U::rand(-0.6f, 0.6f), U::rand(0.9f, 1.1f)); }
    if (self) beam = foeBearing();
    float t = w().t;
    lines.erase(std::remove_if(lines.begin(), lines.end(), [&](const Line& l) { return t - l.t > 240; }), lines.end());
    seen.erase(std::remove_if(seen.begin(), seen.end(), [&](const Seen& l) { return t - l.t > 150; }), seen.end());
    flashes.erase(std::remove_if(flashes.begin(), flashes.end(), [&](const Flash& l) { return t - l.t > 25; }), flashes.end());
  }
  float foeBearing() { for (auto& c : contacts) if (!c.lost && c.kind == SCREW) return c.brg; return beam; }

  /* ---------- pictures ---------- */
  void drawChart(Canvas& ctx) {
    PROF("chart");
    const Boat& b = me(); float t = w().t, bx = sx(b.pos.x), by = sy(b.pos.y), real = (float)Main::clock();
    ctx.save(); ctx.clipRect(MX, MY, MW * K, MH * K);
    // old echoes stay as a small mark: what never moves is a wreck
    for (auto& q : blips) {
      float age = t - q.t, x = sx(q.p.x), y = sy(q.p.y), a = age < 60 ? 1 - age / 60 * 0.72f : 0.28f, r = 4 + 5 * q.s;
      ctx.strokeStyle(rgba(168, 44, 26, a)); ctx.lineWidth(age < 60 ? 2.2 : 1.3);
      ctx.beginPath(); ctx.moveTo(x - r, y - r); ctx.lineTo(x + r, y + r); ctx.moveTo(x + r, y - r); ctx.lineTo(x - r, y + r); ctx.stroke();
      if (age < 1.6f) { ctx.strokeStyle(rgba(190, 50, 30, 1 - age / 1.6f)); ctx.lineWidth(2); ctx.beginPath(); ctx.arc(x, y, r + age * 26, 0, U::TAU); ctx.stroke(); }
      if (age < 90) { ctx.font(700, 12, Family::Chart); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(rgba(120, 30, 18, a)); ctx.fillText(clockText(q.t), x + r + 3, y - 2); }
    }
    // the pencil: bearings
    for (auto& l : lines) {
      float age = t - l.t, a = U::clamp(1 - age / 240, 0.12f, 1) * (l.snapped ? 0.9f : 0.45f); V d = heading(l.brg); float x = sx(l.from.x), y = sy(l.from.y);
      ctx.strokeStyle(rgba(31, 79, 134, a)); ctx.lineWidth(l.snapped ? 1.8 : 1.2);
      ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + d.x * 1200, y + d.y * 1200); ctx.stroke();
      ctx.beginPath(); ctx.arc(x, y, 3, 0, U::TAU); ctx.fillStyle(rgba(31, 79, 134, a)); ctx.fill();
      ctx.font(700, 13, Family::Chart); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillText(deg(l.brg) + "  " + clockText(l.t), x + d.x * 62 + 5, y + d.y * 62 - 7);
    }
    // where the enemy's ping came from
    for (auto& s : seen) {
      float a = U::clamp(1 - (t - s.t) / 150, 0, 1), x = sx(b.pos.x), y = sy(b.pos.y); (void)x; (void)y;
      V o = s.p + heading(s.brg + 180) * s.dist; float c0 = (s.brg - 90 - 5) * U::PI / 180, c1 = (s.brg - 90 + 5) * U::PI / 180;
      ctx.strokeStyle(rgba(184, 50, 31, 0.9f * a)); ctx.lineWidth(1.6); Paper::dashes(ctx, sx(o.x), sy(o.y), sx(s.p.x), sy(s.p.y), 7, 5);
      ctx.beginPath(); ctx.arc(sx(o.x), sy(o.y), s.dist * 0.88f * K, c0, c1); ctx.arc(sx(o.x), sy(o.y), s.dist * 1.12f * K, c1, c0, true); ctx.closePath(); ctx.fillStyle(rgba(184, 50, 31, 0.22f * a)); ctx.fill(); ctx.stroke();
      ctx.font(700, 13, Family::Chart); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(rgba(120, 30, 18, a)); ctx.fillText(std::string("PING ") + clockText(s.t), sx(s.p.x), sy(s.p.y));
    }
    // the guess sails on
    if (guess.on) drawGuess(ctx, guess.at(t), guess.course, guess.v, 1);
    if (drag && std::hypot(I::mouse.x - dx0, I::mouse.y - dy0) > 12) { float l = std::hypot(I::mouse.x - dx0, I::mouse.y - dy0); drawGuess(ctx, Paper::sea(dx0, dy0), bearing({dx0, dy0}, {I::mouse.x, I::mouse.y}), guessSpeed(l), 0.75f); }
    for (auto& f : flashes) { float age = t - f.t, x = sx(f.p.x), y = sy(f.p.y), q = U::clamp(1 - age / 25, 0, 1); ctx.fillStyle(rgba(60, 24, 14, 0.5f * q)); ctx.beginPath(); for (int i = 0; i < 16; i++) { float a = i * U::TAU / 16, r = (i % 2 ? 7 : 15) * std::min(1.f, age * 5); if (i) ctx.lineTo(x + std::cos(a) * r, y + std::sin(a) * r); else ctx.moveTo(x + r, y); } ctx.closePath(); ctx.fill(); if (age < 1.5f) { ctx.strokeStyle(rgba(170, 40, 20, 1 - age / 1.5f)); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(x, y, age * 60, 0, U::TAU); ctx.stroke(); } }
    // our own way, course and noise
    Paper::track(ctx, b.track, t, rgba(29, 42, 48, 0.5f), 1.3f);
    if (!b.route.empty()) { ctx.strokeStyle(rgba(29, 42, 48, 0.6f)); ctx.lineWidth(1.3); float x = bx, y = by; for (auto& p : b.route) { Paper::dashes(ctx, x, y, sx(p.x), sy(p.y), 6, 5); x = sx(p.x); y = sy(p.y); } ctx.beginPath(); ctx.arc(x, y, 4, 0, U::TAU); ctx.stroke(); }
    float loud = w().audible(0) * K;
    ctx.strokeStyle(rgba(29, 42, 48, 0.55f)); ctx.lineWidth(1.2); Paper::dashCircle(ctx, bx, by, loud, 5, 7);
    // the beam of the hydrophone and the noise around the boat
    { float a0 = (beam - 90 - 10) * U::PI / 180, a1 = (beam - 90 + 10) * U::PI / 180, r = 170;
      ctx.beginPath(); ctx.moveTo(bx, by); ctx.arc(bx, by, r, a0, a1); ctx.closePath(); ctx.fillStyle(radial(bx, by, 0, bx, by, r).stop(0, rgba(190, 110, 20, 0.34f)).stop(1, rgba(190, 110, 20, 0))); ctx.fill();
      ctx.strokeStyle(rgba(29, 42, 48, 0.35f)); ctx.lineWidth(1); ctx.beginPath(); ctx.arc(bx, by, 26, 0, U::TAU); ctx.stroke();
      const float* sp = w().spectrum[0];
      for (int lv = 0; lv < 3; lv++) {                          // three strengths, three strokes: cheap and clear
        ctx.beginPath(); bool any = false;
        for (int i = 0; i < BINS; i++) { float v = U::clamp(std::log2(1 + sp[i]) / 4.6f, 0, 1); int q = v > 0.62f ? 2 : v > 0.42f ? 1 : v > 0.26f ? 0 : -1; if (q != lv) continue; float a = (i * 2 - 90) * U::PI / 180, l = 26 + v * 24; ctx.moveTo(bx + std::cos(a) * 26, by + std::sin(a) * 26); ctx.lineTo(bx + std::cos(a) * l, by + std::sin(a) * l); any = true; }
        if (any) { ctx.strokeStyle(rgba(lv == 2 ? 190 : 170, lv == 2 ? 40 : 86, 18, lv == 2 ? 0.95f : lv ? 0.8f : 0.4f)); ctx.lineWidth(1.8); ctx.stroke(); }
      }
    }
    { V d = heading(b.course); ctx.strokeStyle(INK); ctx.lineWidth(1.4); ctx.beginPath(); ctx.moveTo(bx + d.x * 14, by + d.y * 14); ctx.lineTo(bx + d.x * (18 + b.speed / SPEED[FULL] * 46), by + d.y * (18 + b.speed / SPEED[FULL] * 46)); ctx.stroke(); }
    if (b.hull > 0) Paper::boat(ctx, b.pos, b.course, INK, 1, b.band == BELOW);
    // pings on their way
    for (auto& r : w().rings) if (r.owner == 0) { float a = U::clamp(1 - r.r / 9, 0, 1); ctx.strokeStyle(rgba(176, 92, 16, 0.85f * a)); ctx.lineWidth(3.2); ctx.beginPath(); ctx.arc(sx(r.pos.x), sy(r.pos.y), r.r * K, 0, U::TAU); ctx.stroke(); ctx.strokeStyle(rgba(176, 92, 16, 0.35f * a)); ctx.lineWidth(9); ctx.stroke(); }
    // our torpedoes hang on their wire, we know where they are
    for (auto& f : w().fish) if (f.owner == 0) {
      float x = sx(f.pos.x), y = sy(f.pos.y); V d = heading(f.course); ctx.strokeStyle(rgba(184, 50, 31, 0.5f)); ctx.lineWidth(1); Paper::dashes(ctx, x, y, sx(f.aim.x), sy(f.aim.y), 3, 5);
      ctx.strokeStyle(REDP); ctx.lineWidth(3.4); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.beginPath(); ctx.moveTo(x - d.x * 7, y - d.y * 7); ctx.lineTo(x + d.x * 7, y + d.y * 7); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
      if (f.lock) { ctx.lineWidth(1.6); ctx.beginPath(); ctx.arc(x, y, 13 + 3 * std::sin(real * 14), 0, U::TAU); ctx.stroke(); }
      ctx.font(700, 12, Family::Chart); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(REDP); ctx.fillText(f.band ? T("below", "unter") : T("above", "über"), x + 10, y + 11);
    }
    for (auto& q : w().baits) if (q.owner == 0) { float x = sx(q.pos.x), y = sy(q.pos.y); ctx.strokeStyle(BLUEP); ctx.lineWidth(1.5); for (int i = 0; i < 3; i++) { float r = std::fmod(real * 9 + i * 6, 18.f); ctx.globalAlpha(1 - r / 18); ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.stroke(); } ctx.globalAlpha(1); }
    if (aim) drawAim(ctx);
    ctx.restore();
  }
  void drawGuess(Canvas& ctx, V p, float c, float v, float a) {
    float x = sx(p.x), y = sy(p.y); V d = heading(c); float l = v * 60 * K;
    ctx.strokeStyle(rgba(184, 50, 31, 0.85f * a)); ctx.lineWidth(1.8); ctx.beginPath(); ctx.arc(x, y, 9, 0, U::TAU); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(x + d.x * 9, y + d.y * 9); ctx.lineTo(x + d.x * (9 + l), y + d.y * (9 + l)); float ex = x + d.x * (9 + l), ey = y + d.y * (9 + l); V q = heading(c + 150), r = heading(c - 150); ctx.moveTo(ex + q.x * 8, ey + q.y * 8); ctx.lineTo(ex, ey); ctx.lineTo(ex + r.x * 8, ey + r.y * 8); ctx.stroke();
    const char* n = v < 0.006f ? T("STOPPED", "STEHT") : v < 0.021f ? T("SLOW", "SCHLEICHT") : v < 0.039f ? T("HALF", "HALBE") : T("FULL", "VOLLE");
    ctx.font(700, 13, Family::Chart); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(rgba(140, 34, 20, a)); ctx.fillText(std::string(n) + "  " + deg(c), x + 12, y + (d.y > 0.2f ? -12 : 14));
  }
  void drawAim(Canvas& ctx) {
    float mx = I::mouse.x, my = I::mouse.y; if (!inRect(mx, my, MX, MY, MW * K, MH * K)) return;
    const Boat& b = me(); V p = Paper::sea(mx, my); float r = len(p - b.pos), run = r / FISH_SPEED; bool ok = r < FISH_RUN && w().chart.clear(b.pos, p, 5);
    BLRgba32 col = ok ? rgba(184, 50, 31, 0.95f) : rgba(90, 90, 90, 0.8f);
    ctx.strokeStyle(col); ctx.lineWidth(1.8); Paper::dashes(ctx, sx(b.pos.x), sy(b.pos.y), mx, my, 9, 6);
    ctx.beginPath(); ctx.arc(mx, my, 0.5f * K, 0, U::TAU); ctx.lineWidth(1.2); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(mx - 14, my); ctx.lineTo(mx + 14, my); ctx.moveTo(mx, my - 14); ctx.lineTo(mx, my + 14); ctx.stroke();
    if (guess.on) {                                             // where the guess will be when a torpedo gets there
      V g = guess.at(w().t), at = g; float ru = len(g - b.pos) / FISH_SPEED; for (int i = 0; i < 6; i++) { at = g + heading(guess.course) * (guess.v * ru); ru = len(at - b.pos) / FISH_SPEED; }
      ctx.strokeStyle(rgba(31, 79, 134, 0.95f)); ctx.lineWidth(2.2); ctx.beginPath(); ctx.arc(sx(at.x), sy(at.y), 7, 0, U::TAU); ctx.stroke();
    }
    std::string s = ok ? clockText(run) + "  " + deg(bearing(b.pos, p)) : r >= FISH_RUN ? T("too far", "zu weit") : T("land in between", "Land dazwischen");
    std::string z = aimBand ? T("runs BELOW the layer", "läuft UNTER der Schicht") : T("runs ABOVE the layer", "läuft ÜBER der Schicht");
    ctx.font(700, 15, Family::Sans); float ww = (float)std::max(ctx.measureText(s), ctx.measureText(z)) + 18, lx = mx + 44 + ww > MX + MW * K ? mx - 44 - ww : mx + 44, ly = U::clamp(my - 24, MY + 2, MY + MH * K - 50);
    ctx.beginPath(); ctx.roundRect(lx, ly, ww, 46, 5); ctx.fillStyle(rgba(9, 14, 16, 0.85f)); ctx.fill();
    text(ctx, s, lx + 9, ly + 14, 15, ok ? CREAM : "#ff9a86", Align::Left, 700); text(ctx, z, lx + 9, ly + 33, 14, AMBER, Align::Left, 600);
  }
  void drawInstruments(Canvas& ctx) {
    PROF("instruments");
    const Boat& b = me(); float t = w().t;
    // waterfall
    panel(ctx, PX0, 8, PW, 214, 8);
    label(ctx, T("HYDROPHONE", "HORCHGERÄT"), WX, 24, 14, AMBER);
    label(ctx, deg(beam), WX + WW / 2, 24, 15, CREAM, Align::Center);
    label(ctx, clockText(t), WX + WW, 24, 15, CREAM, Align::Right);
    ctx.c.save(); ctx.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); ctx.c.blit_image(BLRect(WX, WY, WW, WH), fall); ctx.c.restore();
    float x = WX + beam / 360 * WW; ctx.strokeStyle(rgba(240, 230, 200, 0.8f)); ctx.lineWidth(1.2); ctx.beginPath(); ctx.moveTo(x, WY); ctx.lineTo(x, WY + WH); ctx.stroke();
    ctx.fillStyle(CREAM); ctx.beginPath(); ctx.moveTo(x - 5, WY - 6); ctx.lineTo(x + 5, WY - 6); ctx.lineTo(x, WY + 1); ctx.closePath(); ctx.fill();
    x = WX + b.course / 360 * WW; ctx.fillStyle(AMBER); ctx.beginPath(); ctx.moveTo(x - 5, WY + WH + 7); ctx.lineTo(x + 5, WY + WH + 7); ctx.lineTo(x, WY + WH); ctx.closePath(); ctx.fill();
    for (int i = 0; i <= 4; i++) { static const char* N[] = {"N", "E", "S", "W", "N"}; static const char* D[] = {"N", "O", "S", "W", "N"}; label(ctx, T(N[i], D[i]), WX + WW * i / 4.f + (i == 0 ? 4 : i == 4 ? -4 : 0), WY + WH + 14, 12, DIM, Align::Center); }
    region(B_FALL, WX, WY, WW, WH);

    // telegraph
    panel(ctx, PX0, 230, 122, 176, 8);
    label(ctx, T("ENGINE", "MASCHINE"), PX0 + 61, 245, 13, AMBER, Align::Center, 106);
    static const char* GE[] = {"STOP", "SLOW", "HALF", "FULL"}; static const char* GD[] = {"STOPP", "SCHLEICHEN", "HALBE", "VOLLE"};
    for (int g = 3; g >= 0; g--) button(ctx, B_GEAR + g, PX0 + 9, 258 + (3 - g) * 36, 104, 31, T(GE[g], GD[g]), QUIET, true, 15, "", b.gear == g);

    // depth: surface, layer, ground and the boat
    float dx = PX0 + 130, dw = 204, dy = 230, dh = 176, top = dy + 34, bot = dy + dh - 16, sc = (bot - top) / 190;
    panel(ctx, dx, dy, dw, dh, 8);
    label(ctx, T("DEPTH", "TIEFE"), dx + 10, dy + 15, 13, AMBER);
    label(ctx, b.diveT > 0 ? T("CHANGING", "WECHSEL") : b.band ? T("BELOW THE LAYER", "UNTER DER SCHICHT") : T("ABOVE THE LAYER", "ÜBER DER SCHICHT"), dx + dw - 10, dy + 15, 13, CREAM, Align::Right, 132);
    ctx.save(); ctx.clipRect(dx + 8, top, dw - 16, bot - top + 8);
    ctx.fillStyle("#17343c"); ctx.fillRect(dx + 8, top, dw - 16, LAYER * sc); ctx.fillStyle("#0c1d23"); ctx.fillRect(dx + 8, top + LAYER * sc, dw - 16, bot - top);
    float ly = top + LAYER * sc; ctx.strokeStyle(rgba(120, 190, 200, 0.8f)); ctx.lineWidth(1.5); ctx.beginPath(); for (int i = 0; i <= 24; i++) { float xx = dx + 8 + i * (dw - 16) / 24, yy = ly + std::sin(i * 0.9f + t * 0.8f) * 1.6f; if (i) ctx.lineTo(xx, yy); else ctx.moveTo(xx, yy); } ctx.stroke();
    V hd = heading(b.course); ctx.beginPath(); ctx.moveTo(dx + 8, bot + 10); for (int i = 0; i <= 32; i++) { V p = b.pos + hd * ((i - 8) * 0.06f); float d = w().chart.inside(p) ? w().chart.depth(p) : 200; ctx.lineTo(dx + 8 + i * (dw - 16) / 32, top + U::clamp(d, 0, 190) * sc); } ctx.lineTo(dx + dw - 8, bot + 10); ctx.closePath(); ctx.fillStyle("#4a3b24"); ctx.fill();
    float deepY = std::min(ly + 30, top + (w().chart.depth(b.pos) - 9) * sc), q = b.diveT > 0 ? 1 - b.diveT / DIVE : 1; q = q * q * (3 - 2 * q); float a0 = b.wantBand ? ly - 20 : deepY, a1 = b.wantBand ? deepY : ly - 20, yy = U::lerp(a0, a1, q); if (yy > deepY) yy = deepY; yy = std::max(yy, top + 10);
    float xx = dx + 8 + 8.f * (dw - 16) / 32; ctx.fillStyle(CREAM); ctx.beginPath(); ctx.ellipse(xx, yy, 15, 4, 0, 0, U::TAU); ctx.fill(); ctx.fillRect(xx - 2, yy - 8, 6, 5);
    ctx.restore();

    // orders
    float y = 414, bw = 163, bh = 40; bool can = !w().over;
    button(ctx, B_PING, PX0, y, bw, bh, b.pingCool > 0 ? std::string("PING ") + std::to_string((int)std::ceil(b.pingCool)) : "PING", NORMAL, can && b.pingCool <= 0, 18, T("Space", "Leert."));
    button(ctx, B_FISH, PX0 + 171, y, bw, bh, "TORPEDO", NORMAL, can && b.fish > 0, 18, "T", aim);
    button(ctx, B_LAYER, PX0, y + 47, bw, bh, b.wantBand ? T("RISE", "AUFTAUCHEN") : T("DIVE", "ABTAUCHEN"), NORMAL, can, 17, "E");
    button(ctx, B_BAIT, PX0 + 171, y + 47, bw, bh, std::string(T("DECOY", "KÖDER")) + "  " + std::to_string(b.decoys), NORMAL, can && b.decoys > 0, 17, "C");
    button(ctx, B_FAST, PX0, y + 94, bw, bh, T("TIME ×4", "ZEIT ×4"), NORMAL, can, 17, "Tab", fast);
    button(ctx, B_ERASE, PX0 + 171, y + 94, bw, bh, T("ERASE", "RADIEREN"), NORMAL, can, 17, "X");

    // tubes, torpedoes, hull, noise
    panel(ctx, PX0, 560, PW, 152, 8);
    label(ctx, T("TUBES", "ROHRE"), PX0 + 12, 580, 13, AMBER);
    for (int i = 0; i < 2; i++) {
      float tx = PX0 + 92 + i * 88, f = b.tube[i] > 0 ? 1 - b.tube[i] / RELOAD : 1; bool full = b.tube[i] <= 0 && b.fish > i;
      ctx.beginPath(); ctx.roundRect(tx, 571, 80, 18, 9); ctx.fillStyle("#0b1112"); ctx.fill(); ctx.strokeStyle("#465558"); ctx.lineWidth(1.2); ctx.stroke();
      if (b.fish > 0 && f > 0.1f && (full || b.tube[i] > 0)) { ctx.beginPath(); ctx.roundRect(tx + 3, 574, 74 * f, 12, 6); ctx.fillStyle(full ? "#b8321f" : "#6b4a22"); ctx.fill(); }
    }
    label(ctx, "×" + std::to_string(b.fish), PX0 + PW - 12, 580, 16, b.fish > 2 ? CREAM : "#ff8a70", Align::Right);
    label(ctx, T("HULL", "RUMPF"), PX0 + 12, 612, 13, AMBER);
    text(ctx, b.hull >= 2 ? T("sound", "unversehrt") : b.hull == 1 ? T("damaged: louder, slower", "beschädigt: lauter, langsamer") : T("lost", "verloren"), PX0 + 92, 612, 16, b.hull >= 2 ? CREAM : "#ff8a70", Align::Left, 600, 230);
    label(ctx, T("NOISE", "LÄRM"), PX0 + 12, 644, 13, AMBER);
    { float v = w().audible(0), nx = PX0 + 92, nw = 230; char s[64]; std::snprintf(s, sizeof s, english ? "heard at %.1f km" : "hörbar bis %.1f km", v); if (!english) for (char* c = s; *c; c++) if (*c == '.') *c = ',';
      ctx.fillStyle("#0b1112"); ctx.fillRect(nx, 638, nw, 12); ctx.fillStyle(v < 1.6f ? "#5f8f63" : v < 4 ? AMBER : "#d2452c"); ctx.fillRect(nx, 638, nw * U::clamp(v / 9.5f, 0.02f, 1), 12);
      text(ctx, s, nx, 662, 14, DIM); }
    label(ctx, T("ENEMY", "GEGNER"), PX0 + 12, 692, 13, AMBER);
    text(ctx, battle.level == 3 ? T("training target", "Übungsziel") : std::string(captainName(battle.level)) + (w().boat[1].hull == 1 ? T(", damaged", ", beschädigt") : ""), PX0 + 92, 692, 16, CREAM, Align::Left, 600, 230);
  }
  void drawLog(Canvas& ctx) {
    float y = 652;
    size_t n = std::min<size_t>(3, log.size());
    for (size_t i = 0; i < n; i++) {
      const Msg& m = log[log.size() - n + i]; bool lastOne = i + 1 == n; float age = w().t - m.t;
      const char* c = m.kind == 2 ? "#ff8a70" : m.kind == 1 ? AMBER : CREAM;
      ctx.globalAlpha(lastOne || age < 12 ? 1 : 0.5); text(ctx, clockText(m.t), 16, y + i * 23, 15, DIM, Align::Left, 600); text(ctx, m.s, 66, y + i * 23, 17, c, Align::Left, m.kind ? 700 : 500, 846); ctx.globalAlpha(1);
    }
  }
  void draw(Canvas& ctx) override {
    Paper::draw(ctx, w().chart);
    region(B_CHART, MX, MY, MW * K, MH * K, !w().over);
    drawChart(ctx); drawInstruments(ctx); drawLog(ctx);
    if (alarmT > 0 && !w().over) {
      float a = 0.72f + 0.28f * std::sin((float)Main::clock() * 9); ctx.beginPath(); ctx.roundRect(334, 48, 284, 40, 6); ctx.fillStyle(rgba(150, 30, 16, a)); ctx.fill();
      label(ctx, std::string(T("TORPEDO  FROM ", "TORPEDO  AUS ")) + deg(alarmBrg), 476, 69, 20, "#ffe9d8", Align::Center, 268);
    }
    if (battle.level == 3 && !w().over) {
      panel(ctx, 166, 46, 620, 86, 8); label(ctx, std::to_string(std::min(step, 9) + 1) + "/10", 184, 89, 22, AMBER);
      box(ctx, stepText(), 240, 54, 532, 70, 17, CREAM, Align::Left, 600, true);
      if (alarmT > 0) alarmT = 0;
    }
    if (hurt > 0) { ctx.fillStyle(rgba(170, 20, 8, hurt * 0.4f)); ctx.fillRect(0, 0, W, H); }
    if (w().over) {
      float a = U::clamp(endT / 1.2f, 0, 1); ctx.fillStyle(rgba(4, 8, 10, 0.66f * a)); ctx.fillRect(0, 0, W, H);
      ctx.globalAlpha(a);
      label(ctx, w().winner == 0 ? T("ENEMY SUNK", "GEGNER VERSENKT") : w().winner == 1 ? T("WE ARE SUNK", "WIR SIND VERSENKT") : T("NO TORPEDOES LEFT", "KEINE TORPEDOS MEHR"), W / 2, 320, 58, w().winner == 1 ? "#ff7a5c" : AMBER, Align::Center);
      text(ctx, w().winner == 0 ? T("Then it is quiet. Now you may see where he was all the time.", "Dann ist es still. Jetzt darfst du sehen, wo er die ganze Zeit war.") : w().winner == 1 ? T("The other one heard you first. The chart shows how.", "Der andere hat dich zuerst gehört. Die Karte zeigt, wie.") : T("Both boats turn for home.", "Beide Boote drehen ab."), W / 2, 384, 22, CREAM, Align::Center, 500);
      ctx.globalAlpha(1);
    }
    if (pause && !help) {
      ctx.fillStyle(rgba(4, 8, 10, 0.7f)); ctx.fillRect(0, 0, W, H); region(-5, 0, 0, W, H, false);
      panel(ctx, 460, 210, 360, 300, 12); label(ctx, T("PAUSE", "PAUSE"), 640, 252, 34, AMBER, Align::Center);
      button(ctx, B_CONT, 500, 290, 280, 52, T("CONTINUE", "WEITER"), PRIMARY); button(ctx, B_HELP, 500, 354, 280, 52, T("HOW TO PLAY", "ANLEITUNG")); button(ctx, B_MENU, 500, 418, 280, 52, T("GIVE UP", "AUFGEBEN"));
    }
    if (help) { ctx.fillStyle(rgba(4, 8, 10, 0.85f)); ctx.fillRect(0, 0, W, H); region(-5, 0, 0, W, H, false); helpPage(ctx, 90, 30, 1100, 600); button(ctx, B_CLOSE, 540, 648, 200, 50, T("BACK", "ZURÜCK"), PRIMARY); }
  }
};
Room* room = nullptr;
}  // namespace
void pauseGame() { if (Main::state == "room" && room && !room->w().over && !room->pause) { room->pause = true; room->aim = room->drag = false; A::ear.master = 0; } }
bool paused() { return room && (room->pause || room->help); }
void initRoom() {
  registerState("room", room = new Room);
  Test::info = [] { char b[200]; const World& w = battle.w; std::snprintf(b, sizeof b, "t %.0f hull %d/%d fish %d/%d over %d winner %d step %d dist %.1f", w.t, w.boat[0].hull, w.boat[1].hull, w.boat[0].fish, w.boat[1].fish, w.over, w.winner, room->step, len(w.boat[0].pos - w.boat[1].pos)); return std::string(b); };
}
}  // namespace CB
