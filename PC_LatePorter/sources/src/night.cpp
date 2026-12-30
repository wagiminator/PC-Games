// THE LATE PORTER: one night – the ghost rolls, the notebook fills, six o'clock comes
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace LP {
using namespace UI;
namespace Test { int level = 0, seed = 0; bool autoplay = false; std::function<std::string()> info; }
std::string nightText(float m) { char s[16]; std::snprintf(s, sizeof s, "%d:%02d", (int)m / 60 ? (int)m / 60 : 12, (int)m % 60); if (!english && m < 60) std::snprintf(s, sizeof s, "0:%02d", (int)m); return s; }

namespace {
enum Phase { SLIP, PLAY, NAMING, RESULT };
enum Id { B_START = 1, B_NOT, B_AGAIN, B_MENU, B_CONT, B_GUEST = 10 };
const float DAWN = 360;
struct Rules { float pace, save, fall, wrong, station; }; const Rules RULES[3] = {{0.72f, 14, 5, 30, 5}, {0.95f, 9, 10, 60, 10}, {0.95f, 9, 10, 60, 10}};   // minutes per second, seconds of protection, what mistakes cost in minutes
const float STATION[4] = {75, 150, 225, 300}, PACKING = 24; const char* const STOP[4] = {"Nebelfurt", "Mohnstein", "Krähwinkel", "Sternau"};
const char* const MUSIC[3] = {"the_night_porter", "night_express", "the_last_curtain"};
struct Stay { float t = 0; V2 at, out; int door = -1; };       // a ball that is inside a room or a pocket
struct Spark { float x, y, vx, vy, t, life; bool ghost; };
struct Float { std::string s; float x, y, t = 0; };
struct Card { std::string pic, title, text, quote; float t = 99; };

struct Night : State {
  Table tb; Phase ph = SLIP; float t = 0, phT = 0, clock = 0; bool pause = false;
  int hs = 0, lv = 1; const House* H1 = &HOUSES[0]; Rules R = RULES[1];
  bool trait[6][3] = {}; int killer = 0; bool clue[3] = {}, seen[6] = {}, out[6] = {}; int knocks[6] = {}; float doorT[6] = {}, bellT[4] = {}, slingT[2] = {}, holeT[4] = {};
  bool shown[3] = {}, checked[3] = {}; int lie = -1; float clueAt[3] = {};                                     // hard: one trace is planted, a second look tells which
  bool gone[6] = {}; int stop = 0, pack = -1, killStop = 0;                                                    // the train: who packs, who has got off
  int packed = 0; float dark = 0, turnT = 0; int act = 0;                                                                      // the theatre
  std::vector<Stay> stay; std::vector<Spark> sparks; std::vector<Float> floats; std::vector<std::vector<V2>> trails; Card card;
  double score = 0; float charge = -1, save = 0, shake = 0, tilt = 0, dead = 0, twice = 0, barT = 0, autoT[2] = {}, autoH[2] = {}, extra = 0; bool lanes[4] = {}, saved = false, haunting = false, confessed = false, named = false, last = false, record = false, wasPlaying = false; int haunts = 0, bells = 0, hour = 0, falls = 0;
  bool pressL = false, pressR = false, holdL = false, holdR = false, plunge = false;

  /* ---------- the case ---------- */
  void fresh() {
    U::Rng r(Test::seed ? (uint32_t)Test::seed * 7919u : (uint32_t)U::randi(1, 2000000000)); for (int i = 0; i < 9; i++) r();
    int all[8] = {0, 1, 2, 3, 4, 5, 6, 7}; for (int i = 7; i > 0; i--) std::swap(all[i], all[(int)(r() * (i + 1))]);
    for (int g = 0; g < 6; g++) for (int k = 0; k < 3; k++) trait[g][k] = all[g] >> k & 1; killer = (int)(r() * 6); lie = (int)(r() * 3); if (lv != HARD) lie = -1; killStop = 1 + (int)(r() * 3);
    for (int k = 0; k < 3; k++) { clue[k] = false; checked[k] = lv != HARD; shown[k] = trait[killer][k] != (k == lie); clueAt[k] = 0; } for (int k = 0; k < 4; k++) { lanes[k] = false; bellT[k] = holeT[k] = 0; } for (int g = 0; g < 6; g++) { seen[g] = out[g] = gone[g] = false; knocks[g] = 0; doorT[g] = 0; }
    tb = Table(hs); stay.clear(); trails.clear(); sparks.clear(); floats.clear(); addBall(); clock = 0; score = 0; charge = -1; save = shake = tilt = dead = twice = barT = extra = dark = turnT = 0; stop = act = packed = 0; pack = -1; haunting = confessed = named = last = record = saved = false; haunts = bells = hour = falls = 0; card = {};
  }
  void addBall() { tb.add(Table::start()); stay.push_back({}); trails.push_back({}); }
  bool fits(int g) const { if (out[g]) return false; if (!seen[g]) return true; for (int k = 0; k < 3; k++) if (clue[k] && trait[g][k] != shown[k]) return false; return true; }
  int candidates() const { int n = 0; for (int g = 0; g < 6; g++) n += fits(g); return n; }
  bool ready() const { return !named && candidates() == 1; }
  std::string about(int g) const {
    std::string q = tr(H1->room); for (int k = 0; k < 3; k++) { size_t i = q.find("{" + std::to_string(k) + "}"); if (i != std::string::npos) q.replace(i, 3, tr(H1->trait[k][trait[g][k]])); }
    return std::string(tr(H1->guests[g].look)) + " " + q;
  }
  std::string quoted(const char* q) const { return std::string(english ? "“" : "„") + q + (english ? "”" : "“"); }
  void show(const std::string& pic, const std::string& title, const std::string& text, const std::string& quote = "") { card = {pic, title, text, quote, 0}; }
  void points(double n, V2 at, bool big = false) { if (twice > 0 || dark > 0) n *= 2; score += n; if (big) floats.push_back({"+" + U::fmt(n), at.x, at.y}); }
  void burst(V2 p, int n, bool ghost) { for (int i = 0; i < n && sparks.size() < 160; i++) { float a = U::rand(0, U::TAU), v = ghost ? U::rand(10, 60) : U::rand(40, 170); sparks.push_back({p.x, p.y, std::cos(a) * v, std::sin(a) * v, 0, U::rand(0.3f, ghost ? 1.3f : 0.7f), ghost}); } }
  void find(int k, V2 at) {
    if (clue[k]) {                                                                   // the second look
      if (checked[k] || t - clueAt[k] < 4 || named) return;
      checked[k] = true; points(5000, at, true); burst(at, 24, true); bool fake = k == lie; int open = -1, n = 0; for (int i = 0; i < 3; i++) if (!checked[i]) { open = i; n++; }
      if (fake) { shown[k] = trait[killer][k]; for (bool& c : checked) c = true; } else if (n == 1) { checked[open] = true; shown[open] = trait[killer][open]; }
      A::sfx(fake ? "wrong" : "clue", 0.8f);
      show(pic("clue", hs, k, shown[k]), fake ? T("A planted trace!", "Eine falsche Spur!") : T("This trace is genuine", "Diese Spur ist echt"), fake ? T("Somebody has put this here on purpose. So it was exactly the other way round! The other two traces are genuine.", "Das hat jemand mit Absicht hingelegt. Es war also genau andersherum! Die beiden anderen Spuren sind echt.") : n == 1 ? T("And so was the other one. Then the third trace must be the planted one, and it was the other way round.", "Die andere war es auch. Dann ist die dritte Spur die falsche, und es war genau andersherum.") : T("I have looked at it from all sides, even from the inside. Nobody has tampered with it.", "Ich habe sie von allen Seiten angesehen, sogar von innen. Daran hat niemand gedreht."));
      tell(); return;
    }
    clue[k] = true; clueAt[k] = t; A::sfx("clue", 0.9f); points(5000, at, true); burst(at, 24, true);
    show(pic("clue", hs, k, shown[k]), tr(H1->clueTitle[k]), tr(H1->clue[k][shown[k]])); tell();
  }
  void tell() { if (ready() && !Test::autoplay) floats.push_back({tr(H1->toDesk), AXIS, 330}); }
  void visit(int g, const char* from = "") { seen[g] = true; const Guest& q = H1->guests[g]; bool in = !gone[g]; show(pic("guest", hs, g), std::string(q.room) + "  " + tr(q.name), from + (in ? about(g) : std::string(T("Gone, but the things are still here. ", "Fort, aber die Sachen sind noch da. ")) + about(g)), in ? quoted(tr(q.shout)) : ""); if (in) A::voice(pic("v", hs, g) + "a", 0.7f); tell(); }

  void enter(const Arg& a) override { t = 0; pause = false; hs = choice.house; lv = choice.level; H1 = &HOUSES[hs]; R = RULES[lv]; fresh(); begin(); if (a.level == 1) for (int i = 0; i < 6; i++) { seen[i] = true; clue[i % 3] = checked[i % 3] = true; shown[i % 3] = trait[killer][i % 3]; }   // --level 1: everything found, for tests
  }
  void begin() { ph = SLIP; phT = 0; A::music(MUSIC[hs], 0.40f); A::voice("v" + std::to_string(hs) + "p", 1.0f); I::clearHeld(); focus(B_START); }
  void leave() { A::voice(""); Main::setCursor(true); Main::setState("title"); }

  /* ---------- naming the culprit ---------- */
  void openNaming(bool lastCall) { ph = NAMING; phT = 0; last = lastCall; tb.flip[0].up = tb.flip[1].up = false; I::clearHeld(); A::sfx("desk", 0.9f); focus(B_GUEST); }
  void accuse(int g) {
    if (g == killer) {
      named = true; A::sfx("clue", 1); points(20000, {AXIS, 300}, true); pack = -1;
      if (last || gone[g]) { finish(); return; }
      ph = PLAY; phT = 0; haunting = true; haunts = 0; extra = 1.2f; dark = 0; turnT = 0; clock = std::min(clock, DAWN - 60); A::music("the_haunting", 0.46f); show(pic("guest", hs, g), tr(H1->guests[g].name), T("It fits! But nobody believes a ghost. Haunt the door of this room three times until there is a confession. A second ghost helps you.", "Es passt! Aber einem Geist glaubt niemand. Spuke dreimal an dieser Tür, bis das Geständnis kommt. Ein zweiter Geist hilft dir.")); return;
    }
    out[g] = true; A::sfx("wrong", 0.9f);
    if (last) { finish(); return; }
    ph = PLAY; phT = 0; clock += R.wrong; show(pic("guest", hs, g), tr(H1->guests[g].name), lv == EASY ? T("Wrong! There is an alibi, and half an hour of apologies.", "Falsch! Es gibt ein Alibi, und die Entschuldigung dauert eine halbe Stunde.") : lv == HARD ? T("Wrong! There is an alibi, and an hour of apologies. One of the traces must be planted!", "Falsch! Es gibt ein Alibi, und die Entschuldigung dauert eine Stunde. Eine der Spuren muss falsch sein!") : T("Wrong! There is an alibi, and an hour of apologies.", "Falsch! Es gibt ein Alibi, und die Entschuldigung dauert eine Stunde."));
  }
  int stars() const { return confessed ? 3 : named ? 2 : 0; }
  void finish() {
    ph = RESULT; phT = 0; haunting = false; tb.flip[0].up = tb.flip[1].up = false; Main::setCursor(true); I::clearHeld(); focus(B_AGAIN);
    if (confessed) score += 50000 + std::floor(DAWN - std::min(DAWN, clock)) * 200;
    if (named && lv == HARD) score = std::floor(score * 1.5);
    Store::set("nights", Store::getNum("nights", 0) + 1); if (named) Store::set("solved", Store::getNum("solved", 0) + 1); if (confessed) Store::set(pic("conf", hs, killer), 1.0);
    std::string b = pic("best", hs, lv), st = pic("stars", hs, lv); record = score > Store::getNum(b, 0); if (record) Store::set(b, score); if (stars() > Store::getNum(st, 0)) Store::set(st, (double)stars());
    A::sfx(named ? "rooster" : "wrong", 0.9f); if (confessed) { A::sfx("win", 0.9f); A::voice(pic("v", hs, killer) + "b", 2.2f); } A::music("the_night_porter", 0.45f);
  }

  /* ---------- what the table reports ---------- */
  void handle(const Event& e) {
    float pan = (e.at.x - AXIS) / 420;
    switch (e.what) {
      case HIT_BUMPER: { bellT[e.id] = 1; A::sfx((hs == TRAIN ? "buffer" : hs == THEATRE ? "drum" : "bell") + std::to_string(std::min(e.id, 2)), 0.6f, pan, e.id == 3 ? 1.12f : 1); points(100, e.at); burst(e.at, 4, false); break; }
      case HIT_SLING: slingT[e.id] = 1; A::sfx("sling", 0.6f, pan); points(20, e.at); break;
      case HIT_WALL: A::sfx("wall", U::clamp(e.power / 1400, 0.05f, 0.5f), pan, U::rand(0.9f, 1.15f)); break;
      case HIT_FLIPPER: A::sfx("wall", U::clamp(e.power / 1600, 0.05f, 0.4f), pan, 0.8f); break;
      case SPIN: A::sfx("spinner", 0.45f, pan); points(50 * std::floor(1 + e.power / 150), e.at); break;
      case LEFT_LANE: case RIGHT_LANE: { int side = e.what == RIGHT_LANE; static const char* S[3][2] = {{"stairs", "lift"}, {"dishes", "wind"}, {"applause", "ropes"}}; A::sfx(S[hs][side], 0.6f, pan); points(1000, e.at, true); find(H1->lane[side], e.at); if (hs == THEATRE) turn(); break; }
      case LANE: {
        if (!lanes[e.id]) { lanes[e.id] = true; A::sfx("lane", 0.6f, pan, 1 + 0.12f * e.id); } points(250, e.at);
        bool all = true; for (size_t i = 0; i < tb.lanes.size(); i++) all &= lanes[i]; if (all) { for (bool& l : lanes) l = false; twice = 20; A::sfx("clue", 0.7f, 0, 1.2f); floats.push_back({T("Witching hour: double points!", "Geisterstunde: doppelte Punkte!"), AXIS, 120}); }
        break;
      }
      case INLANE: A::sfx("lane", 0.35f, pan, 0.8f); points(100, e.at); break;
      case OUTLANE: A::sfx("outlane", 0.6f, pan); break;
      case HIT_DOOR: door(e.id, e); break;
      case IN_HOLE: pocket(e); break;
      case DRAIN: fall(e.ball); break;
    }
  }
  void hold(int i, float sec, V2 at, V2 v, int dr = -1) { Ball& b = tb.balls[i]; b.held = true; b.v = {}; stay[i] = {sec, at, v, dr}; }
  void door(int g, const Event& e) {
    if (tb.balls[e.ball].held) return;
    if (doorT[g] > 0.75f) return;                                                    // the same knock
    doorT[g] = 1; float pan = (e.at.x - AXIS) / 420;
    if (pack == g) { pack = -1; A::sfx("unpack", 0.9f, pan); points(5000, e.at, true); floats.push_back({T("Stays on board!", "Bleibt an Bord!"), AXIS, 330}); show(pic("guest", hs, g), tr(H1->guests[g].name), T("A cold hand on the suitcase, and everything is back in the net again. Nobody gets off here.", "Eine kalte Hand auf dem Koffer, und schon liegt alles wieder im Netz. Hier steigt niemand aus.")); return; }
    if (haunting) {
      if (g != killer) { A::sfx("knock", 0.6f, pan); points(500, e.at); return; }
      haunts++; A::sfx("boo", 0.9f, pan); shake = 0.35f; burst(e.at, 34, true); points(10000, e.at, true); if (hs == THEATRE) { turn(); tb.turn(); } if (haunts == 1) A::voice(pic("v", hs, g) + "a", 0.9f);
      if (haunts >= 3) { confessed = true; clock = std::min(clock, DAWN - 1); finish(); return; }
      show(pic("guest", hs, g), tr(H1->guests[g].name), haunts == 1 ? T("The door flies open. The lamp flickers. A very small voice: is anybody there?", "Die Tür fliegt auf. Die Lampe flackert. Eine sehr kleine Stimme: Ist da jemand?") : T("The bed is walking through the room by itself. Once more, and there will be a confession!", "Das Bett läuft allein durchs Zimmer. Noch einmal, dann kommt das Geständnis!")); return;
    }
    if (seen[g]) { A::sfx("knock", 0.6f, pan); points(500, e.at); return; }
    if (++knocks[g] < 2) { A::sfx("knock", 0.9f, pan); points(500, e.at, true); return; }
    A::sfx("door", 0.9f, pan); points(2500, e.at, true); burst(e.at, 20, true); visit(g); hold(e.ball, 5.5f, e.at, {}, g);
  }
  void pocket(const Event& e) {
    V2 v = tb.holes[e.id].out; v = v * U::rand(0.94f, 1.06f); holeT[e.id] = 1; float sec = 0.7f, pan = (e.at.x - AXIS) / 420; points(500, e.at);
    if (e.id == CELLAR) { A::sfx(hs == HOTEL ? "cellar" : hs == TRAIN ? "unpack" : "trapdoor", 0.7f, pan); int k = 3 - H1->lane[0] - H1->lane[1]; bool had = clue[k] && checked[k]; find(k, e.at); if (!had) sec = 3.2f; }
    else if (e.id == BAR) { A::sfx(hs == TRAIN ? "brake" : "bar", 0.7f, pan); if (barT <= 0) { barT = 60; clock = std::max(0.f, clock - 10); sec = 1.4f; floats.push_back({T("10 minutes back", "10 Minuten zurück"), 380, 390}); show("", tr(H1->barTitle), tr(H1->bar)); } }
    else if (e.id == CRANK) { A::sfx("crank", 0.8f, pan); turn(); }
    else { if (hs != THEATRE) v.x = U::rand(0, 1) < 0.5f ? -v.x : v.x; bells++; A::sfx("desk", 0.8f);
      if (ready()) { hold(e.ball, 0.8f, e.at, v); openNaming(false); return; }
      std::vector<int> un; for (int g = 0; g < 6; g++) if (!seen[g] && !out[g]) un.push_back(g);
      if (!haunting && !un.empty() && bells % 2 == 0) { visit(U::pick(un), tr(H1->book)); sec = 5.5f; } }
    hold(e.ball, sec, e.at, v);
  }
  void fall(int i) {
    tb.balls[i].p.y = 9999; int left = 0; for (auto& b : tb.balls) left += b.p.y < 2000; if (left) return;
    tb.balls.clear(); stay.clear(); trails.clear(); addBall(); dead = 0; tilt = 0; tb.dead = false;
    if (save > 0 && !saved) { saved = true; A::sfx("save", 0.8f); floats.push_back({T("The carpet catches you", "Der Teppich fängt dich auf"), AXIS, 470}); return; }
    falls++; clock += R.fall; saved = false; A::sfx("fall", 0.8f); floats.push_back({std::string(tr(H1->fell)) + ": " + std::to_string((int)R.fall) + T(" minutes", " Minuten"), AXIS, 470});
  }
  void turn() { if (!tb.stage.on) return; tb.turn(); turnT = 0; A::sfx("stage", 0.6f); }

  /* ---------- what only this house has ---------- */
  void special(float dt) {
    if (hs == TRAIN && !named && stop < 4) {
      if (pack < 0 && clock >= STATION[stop] - PACKING && clock < STATION[stop] - 4 && packed < stop + 1) {
        packed = stop + 1; std::vector<int> c; for (int g = 0; g < 6; g++) if (!gone[g] && !out[g] && g != killer) c.push_back(g); pack = stop == killStop && !gone[killer] ? killer : c.empty() ? -1 : U::pick(c);
        if (pack >= 0) { A::sfx("whistle", 0.7f); show(pic("guest", hs, pack), T("Somebody is packing!", "Da packt jemand!"), std::string(tr(H1->guests[pack].name)) + T(" wants to get off in ", " will aussteigen in ") + STOP[stop] + T(". Hit the blinking door before the train stops!", ". Triff die blinkende Tür, bevor der Zug hält!")); }
      }
      if (clock >= STATION[stop]) {
        A::sfx("station", 0.7f); floats.push_back({STOP[stop], AXIS, 200});
        if (pack >= 0) { gone[pack] = true; clock += R.station; show(pic("guest", hs, pack), T("Got off", "Ausgestiegen"), std::string(tr(H1->guests[pack].name)) + T(" has got off in ", " ist ausgestiegen in ") + STOP[stop] + T(". Unloading the luggage took ", ". Das Ausladen der Koffer dauerte ") + std::to_string((int)R.station) + T(" minutes. The compartment stays open.", " Minuten. Das Abteil bleibt offen.")); pack = -1; }
        stop++;
      }
    }
    if (hs == THEATRE) {
      bool inside = false; for (size_t i = 0; i < tb.balls.size(); i++) inside |= tb.balls[i].held && stay[i].door >= 0;
      turnT += dt; float every = !haunting ? 22 : tb.doors[killer].n.y > 0.3f ? 11 : 5; if (turnT > every && !inside) turn();
      if (dark > 0) { dark -= dt; if (dark <= 0) { dark = 0; A::sfx("lights", 0.7f); } }
      if (act < 2 && clock >= 120 * (act + 1)) { act++; if (!named) { dark = 16; A::sfx("lights", 0.9f, 0, 0.7f); floats.push_back({act == 1 ? T("Lights out! Double points", "Licht aus! Doppelte Punkte") : T("Last interval! Double points", "Letzte Pause! Doppelte Punkte"), AXIS, 420}); } }
    }
  }

  /* ---------- keys ---------- */
  void input(double) override {
    if (pause) { int c = clicked(); if (c == B_CONT || I::hit("back")) { pause = false; I::clearHeld(); } else if (c == B_MENU) { A::sfx("tick", 0.7f); leave(); } return; }
    if (ph == PLAY) {
      Main::setCursor(false);
      if (I::hit("back")) { pause = true; Main::setCursor(true); tb.flip[0].up = tb.flip[1].up = false; focus(B_CONT); return; }
      auto pad = [](std::initializer_list<int> q) { for (auto& p : I::pads) for (int b : q) if (p.buttons[b]) return true; return false; };
      auto key = [](std::initializer_list<const char*> q) { return I::keyHeld(q); };
      bool l = key({"ArrowLeft", "KeyA", "ShiftLeft", "ControlLeft"}) || (I::mouse.buttons & 1 && !padUsed) || pad({4, 6, 14}), r = key({"ArrowRight", "KeyD", "ShiftRight", "ControlRight"}) || (I::mouse.buttons & 4 && !padUsed) || pad({5, 7, 15});
      pressL |= l && !holdL; pressR |= r && !holdR; holdL = l; holdR = r;
      bool wait = false; for (auto& b : tb.balls) wait |= tb.waiting(b);
      plunge = wait && (key({"Space", "ArrowDown", "Enter", "KeyS"}) || I::mouse.buttons & 4 || pad({0, 13}));
      if (!wait && charge < 0) { bool stick = false; for (auto& p : I::pads) stick |= p.axes[1] < -0.7f; static bool was = false; if (I::keyHit({"Space", "ArrowUp", "KeyW"}) || I::mouse.mclicked || I::pad.pressed.count(0) || (stick && !was)) nudge(); was = stick; }
      return;
    }
    Main::setCursor(true); int c = clicked();
    if (ph == SLIP) { if (I::hit("back")) c = B_MENU; if (c == B_START) { A::sfx("page", 0.8f); ph = PLAY; phT = 0; I::clearHeld(); holdL = holdR = true; } else if (c == B_MENU) leave(); }
    else if (ph == NAMING && phT > 0.3f) { if (c == B_NOT && !last) { ph = PLAY; I::clearHeld(); } else if (c >= B_GUEST && c < B_GUEST + 6) accuse(c - B_GUEST); }
    else if (ph == RESULT && phT > 1) { if (c == B_AGAIN) { A::sfx("page", 0.8f); fresh(); begin(); } else if (c == B_MENU || I::hit("back")) leave(); }
  }
  void nudge() {
    if (dead > 0) return; shake = 0.25f; tilt += 1; A::sfx("nudge", 0.7f); tb.nudge(holdL && !holdR ? 70 : holdR && !holdL ? -70 : U::rand(-60, 60), -75);
    if (tilt > 3.2f) { dead = 1; tb.dead = true; A::sfx("wrong", 0.8f); floats.push_back({T("Tilt! Quiet out there!", "Tilt! Ruhe da draußen!"), AXIS, 420}); }
  }

  /* ---------- the night goes by ---------- */
  void update(double ddt) override {
    float dt = (float)ddt; t += dt; if (pause) return; phT += dt; card.t += dt;
    for (auto* a : {bellT, holeT}) for (int i = 0; i < 4; i++) a[i] = std::max(0.f, a[i] - dt * 4); for (float& s : slingT) s = std::max(0.f, s - dt * 6); for (float& d : doorT) d = std::max(0.f, d - dt * 1.6f);
    shake = std::max(0.f, shake - dt); for (auto& f : floats) f.t += dt; floats.erase(std::remove_if(floats.begin(), floats.end(), [](const Float& f) { return f.t > 1.9f; }), floats.end());
    for (auto& s : sparks) { s.t += dt; s.x += s.vx * dt; s.y += s.vy * dt; s.vx *= 1 - 2 * dt; s.vy += (s.ghost ? -30 : 260) * dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.t > s.life; }), sparks.end());
    if (Test::autoplay) robot(dt);
    if (ph != PLAY) return;
    bool rolling = false;
    for (size_t i = 0; i < tb.balls.size(); i++) { Ball& b = tb.balls[i]; if (b.p.y > 2000) continue; if (b.held) { Stay& s = stay[i]; if ((pressL || pressR) && s.t < 4.6f) s.t = std::min(s.t, 0.05f); if ((s.t -= dt) <= 0) { if (s.door >= 0) { A::sfx("door", 0.4f, 0, 1.3f); const Door& d = tb.doors[s.door]; if (tb.stage.on && d.n.y < 0.3f) { s.t = 0.2f; if (tb.stage.speed == 0) turn(); continue; } b.p = d.m + d.n * (BALL + 1); s.out = (d.n + V2{U::rand(-0.25f, 0.25f), 0}) * 230; turnT = std::max(turnT, 18.f); } tb.release(b, s.out); } } else if (!tb.waiting(b)) rolling = true; }
    if (dead <= 0) { if (pressL) A::sfx("flip", 0.5f, -0.4f); if (pressR) A::sfx("flip", 0.5f, 0.4f, 1.04f); } pressL = pressR = false; tb.flip[0].up = holdL; tb.flip[1].up = holdR;
    if (plunge) charge = std::min(1.f, std::max(0.f, charge) + dt * 0.9f);
    else if (charge >= 0) { for (auto& b : tb.balls) if (tb.waiting(b)) { b.v.y = -(880 + 400 * charge) * U::rand(0.99f, 1.01f); save = R.save; A::sfx("launch", 0.5f + 0.4f * charge); } charge = -1; }
    if (haunting && extra > 0 && (extra -= dt) <= 0) { addBall(); tb.balls.back().v.y = -1130; save = R.save + 3; saved = false; A::sfx("launch", 0.8f); }
    if (rolling) { clock += dt * R.pace; special(dt); save -= dt; tilt = std::max(0.f, tilt - dt * 0.45f); twice = std::max(0.f, twice - dt); barT -= dt; }
    tb.events.clear(); tb.step(dt); std::vector<Event> ev = tb.events; for (auto& e : ev) { if (ph != PLAY) break; if (e.ball < (int)tb.balls.size()) handle(e); }
    for (size_t i = 0; i < trails.size() && i < tb.balls.size(); i++) { auto& q = trails[i]; if (tb.balls[i].held) { if (!q.empty()) q.erase(q.begin()); } else { q.push_back(tb.balls[i].p); if (q.size() > 22) q.erase(q.begin()); } }
    if (ph != PLAY) return;
    int h = (int)clock / 60; if (h > hour && h < 6) { hour = h; A::sfx("chime", 0.7f); char s[64]; std::snprintf(s, sizeof s, T("It strikes %d", "Es schlägt %d"), h); floats.push_back({s, AXIS, 200}); }
    if (clock >= DAWN) { clock = DAWN; if (named) finish(); else openNaming(true); }
  }
  // plays by itself for the tests: hits what comes near a flipper, names whoever fits
  void robot(float dt) {
    if (ph == SLIP) { ph = PLAY; return; }
    if (ph == NAMING && phT > 0.6f) { for (int g = 0; g < 6; g++) if (fits(g)) { accuse(g); return; } accuse(0); return; }
    if (ph != PLAY) return;
    holdL = holdR = false; bool wait = false; for (auto& b : tb.balls) wait |= tb.waiting(b); plunge = wait && charge < 0.75f;
    for (int f = 0; f < 2; f++) { bool near = false; for (auto& b : tb.balls) { if (b.held) continue; V2 o = b.p - tb.flip[f].p; float al = o.x * tb.flip[f].side; near |= al > 14 && al < 74 && o.y > -34 + al * 0.4f && o.y < 40 && b.v.y > -60; }
      if (autoH[f] > 0) autoH[f] -= dt; else if (near) { if (autoT[f] <= 0) autoT[f] = U::rand(0.01f, 0.07f); if ((autoT[f] -= dt) <= 0) autoH[f] = 0.16f; } else autoT[f] = 0;
      (f ? holdR : holdL) = autoH[f] > 0; }
  }

  /* ---------- pictures ---------- */
  void icon(Canvas& ctx, int k, bool v, float x, float y, float s) {
    if (hs == HOTEL && k == 1) { ctx.fillStyle("#fbf5e4"); ctx.beginPath(); ctx.roundRect(x, y, s, s, 3); ctx.fill(); label(ctx, v ? T("R", "R") : "L", x + s / 2, y + s / 2 + 1, s * 0.72f, v ? "#245a78" : RED, Align::Center); }
    else { picture(ctx, pic("clue", hs, k, v), x, y, s, s); if (hs == HOTEL && k == 2 && !v) { ctx.fillStyle(rgba(150, 92, 30, 0.34f)); ctx.fillRect(x, y, s, s); } }   // mud, to be seen at a glance
    ctx.strokeStyle(rgba(60, 40, 20, 0.45f)); ctx.lineWidth(1); ctx.strokeRect(x, y, s, s);
  }
  void gap(Canvas& ctx, float x, float y, float s) { ctx.strokeStyle(rgba(60, 40, 20, 0.25f)); ctx.lineWidth(1); ctx.strokeRect(x, y, s, s); hand(ctx, "?", x + s / 2, y + s / 2, s * 0.6f, "#b5a68a", Align::Center); }
  void notebook(Canvas& ctx) {
    paper(ctx, 18, 18, 344, 684, PAPER, -0.004f); label(ctx, T("Notebook", "Notizbuch"), 38, 46, 25, INK);
    const float X[3] = {212, 260, 308}, S = 40;
    for (int k = 0; k < 3; k++) hand(ctx, tr(H1->head[k]), X[k] + S / 2, 76, 17, SOFT, Align::Center, 47);
    ctx.fillStyle(rgba(156, 47, 53, 0.12f)); ctx.fillRect(28, 88, 326, 54); label(ctx, T("Culprit", "Täter"), 40, 115, 23, RED);
    for (int k = 0; k < 3; k++) if (clue[k]) { icon(ctx, k, shown[k], X[k], 95, S); if (lv == HARD) { ctx.fillStyle(checked[k] ? "#3a6b3a" : RED); ctx.beginPath(); ctx.arc(X[k] + S - 2, 97, 9, 0, U::TAU); ctx.fill(); if (checked[k]) { ctx.strokeStyle("#fff"); ctx.lineWidth(2.4); ctx.beginPath(); ctx.moveTo(X[k] + S - 6, 97); ctx.lineTo(X[k] + S - 3, 100.5); ctx.lineTo(X[k] + S + 2.5f, 93.5); ctx.stroke(); } else text(ctx, "?", X[k] + S - 2, 98, 14, "#fff", Align::Center, 700); } } else { gap(ctx, X[k], 95, S); hand(ctx, tr(H1->where[k]), X[k] + S / 2, 129, 12.5f, RED, Align::Center, S); }
    for (int g = 0; g < 6; g++) {
      float y = 154 + g * 77; if (haunting && g == killer) { ctx.fillStyle(rgba(217, 177, 92, 0.35f + 0.2f * std::sin(t * 6))); ctx.fillRect(28, y - 5, 326, 74); }
      bool blink = pack == g; if (blink) { ctx.fillStyle(rgba(217, 177, 92, 0.3f + 0.25f * std::sin(t * 9))); ctx.fillRect(28, y - 5, 326, 74); } picture(ctx, pic("guest", hs, g), 38, y, 62, 62, seen[g] ? 1 : 0.32f); ctx.strokeStyle(rgba(60, 40, 20, 0.6f)); ctx.lineWidth(1.4); ctx.strokeRect(38, y, 62, 62);
      label(ctx, H1->guests[g].room, 110, y + 13, 19, SOFT); hand(ctx, tr(H1->guests[g].name), 110, y + 37, 16.5f, INK, Align::Left, 100); const char* note = blink ? T("is packing!", "packt!") : gone[g] ? T("got off", "ausgestiegen") : !seen[g] && knocks[g] ? T("knocked", "geklopft") : ""; if (*note) hand(ctx, note, 110, y + 57, 15, RED, Align::Left, 100);
      for (int k = 0; k < 3; k++) if (seen[g]) icon(ctx, k, trait[g][k], X[k], y + 11, S); else gap(ctx, X[k], y + 11, S);
      if (out[g]) { ctx.strokeStyle(rgba(156, 47, 53, 0.85f)); ctx.lineWidth(3.5); ctx.beginPath(); ctx.moveTo(36, y + 48); ctx.lineTo(350, y + 14); ctx.stroke(); }
      ctx.strokeStyle(rgba(60, 40, 20, 0.18f)); ctx.lineWidth(1); ctx.beginPath(); ctx.moveTo(34, y + 69); ctx.lineTo(350, y + 69); ctx.stroke();
    }
    std::string s = named ? T("Haunt the culprit's door!", "Spuke an der Tür des Täters!") : candidates() == 0 ? T("Nobody fits! One trace must be planted. Look at them again!", "Keiner passt! Eine Spur muss falsch sein. Sieh sie dir noch einmal an!") : ready() ? (lv == HARD && !(checked[0] && checked[1] && checked[2]) ? T("Only one fits. But one trace is planted: look again?", "Nur einer passt. Aber eine Spur ist falsch: noch mal nachsehen?") : tr(H1->onlyOne)) : clue[0] && clue[1] && clue[2] ? T("The traces are complete. Whose room is missing?", "Die Spuren sind komplett. Wessen Zimmer fehlt noch?") : tr(H1->search);
    box(ctx, s, 38, 624, 306, 66, 22, RED, Align::Left, true, Family::Hand);
  }
  void sidebar(Canvas& ctx) {
    float x = 916, w = 348; ctx.fillStyle(rgba(14, 8, 5, 0.72f)); ctx.beginPath(); ctx.roundRect(x, 18, w, 150, 8); ctx.fill(); ctx.strokeStyle("#a57c38"); ctx.lineWidth(1.6); ctx.stroke();
    bool late = clock > 300; label(ctx, nightText(clock) + T(" a.m.", " Uhr"), x + w / 2, 58, 42, late && std::fmod(t, 1) < 0.5f ? "#ff9a7a" : BRASS, Align::Center); int left = (int)std::ceil(DAWN - clock); char s[80]; std::snprintf(s, sizeof s, T("%d h %02d min until dawn", "noch %d Std. %02d Min. bis zum Morgen"), left / 60, left % 60); text(ctx, s, x + w / 2, 92, 17, "#cdb98e", Align::Center, 500, w - 30);
    label(ctx, U::fmt(score), x + w / 2, 134, 32, GHOST, Align::Center, w - 30); if (twice > 0 || dark > 0) text(ctx, "×2", x + w - 22, 134, 22, "#ffcf6e", Align::Right, 700);
    // what has just happened
    float y = 184, h = 372; paper(ctx, x, y, w, h, PAPER, 0.004f); bool now = card.t < 90 && !card.title.empty();
    if (now) { float ph2 = card.quote.empty() ? 184 : 140, a = U::clamp(card.t * 4, 0, 1); ctx.globalAlpha(a); if (!card.pic.empty()) { picture(ctx, card.pic, x + w / 2 - ph2 / 2, y + 16, ph2, ph2); ctx.strokeStyle(rgba(60, 40, 20, 0.6f)); ctx.lineWidth(1.5); ctx.strokeRect(x + w / 2 - ph2 / 2, y + 16, ph2, ph2); }
      float ty = card.pic.empty() ? y + 90 : y + ph2 + 38; label(ctx, card.title, x + w / 2, ty, 21, RED, Align::Center, w - 36); if (!card.quote.empty()) { box(ctx, card.quote, x + 20, ty + 14, w - 40, 54, 21, "#245a78", Align::Center, true, Family::Hand); ty += 54; } box(ctx, card.text, x + 20, ty + 16, w - 40, y + h - ty - 26, 20, INK, Align::Center, false, Family::Hand); ctx.globalAlpha(1); }
    else { label(ctx, T("At your service", "Zu Diensten"), x + w / 2, y + 40, 24, RED, Align::Center); box(ctx, quoted(tr(H1->line)) + T(" Well then: as long as the clock has not struck six, I am still on duty.", " Nun gut: Solange es nicht sechs geschlagen hat, bin ich im Dienst."), x + 26, y + 66, w - 52, 160, 22, INK, Align::Center, false, Family::Hand); box(ctx, T("Hold Space and let go to start.", "Leertaste halten und loslassen zum Start."), x + 26, y + 250, w - 52, 90, 24, SOFT, Align::Center, true, Family::Hand); }
    // keys
    ctx.fillStyle(rgba(14, 8, 5, 0.72f)); ctx.beginPath(); ctx.roundRect(x, 574, w, 128, 8); ctx.fill(); ctx.strokeStyle("#a57c38"); ctx.lineWidth(1.6); ctx.stroke();
    const char* K[4][2] = {{T("← →", "← →"), T("flippers", "Flipper")}, {T("Space", "Leertaste"), T("start, nudge", "Abschuss, Anstoßen")}, {T("← or →", "← oder →"), T("leave a room sooner", "Zimmer früher verlassen")}, {"Esc", T("pause", "Pause")}};
    for (int i = 0; i < 4; i++) { text(ctx, K[i][0], x + 20, 594 + i * 29, 17, BRASS, Align::Left, 700, 100); text(ctx, K[i][1], x + 128, 594 + i * 29, 17, "#d9cba8", Align::Left, 500, 206); }
  }
  void lamp(Canvas& ctx, float x, float y, float a, bool on, float r = 7) {   // an arrow in the floor, pointing along a
    float g = on ? 0.55f + 0.45f * std::sin(t * 6) : 0; ctx.save(); ctx.translate(x, y); ctx.rotate(a); if (on) { ctx.fillStyle(radial(0, 0, 0, 0, 0, r * 2.6f).stop(0, rgba(255, 200, 90, 0.5f * g)).stop(1, rgba(255, 200, 90, 0))); ctx.beginPath(); ctx.arc(0, 0, r * 2.6f, 0, U::TAU); ctx.fill(); }
    ctx.beginPath(); ctx.moveTo(r, 0); ctx.lineTo(-r * 0.7f, -r * 0.8f); ctx.lineTo(-r * 0.7f, r * 0.8f); ctx.closePath(); ctx.fillStyle(on ? rgba(255, 205, 100, 0.35f + 0.65f * g) : rgba(90, 80, 60, 0.35f)); ctx.fill(); ctx.strokeStyle(rgba(20, 10, 5, 0.6f)); ctx.lineWidth(1); ctx.stroke(); ctx.restore();
  }
  void drawTable(Canvas& ctx) {
    ctx.save(); float s = shake; ctx.translate(OX + std::sin(t * 80) * s * 10, OY + std::cos(t * 63) * s * 7);
    // the clock in the picture shows the time
    { static const float CK[3][4] = {{162, 14, 21, 3.6f}, {190, 32, 46, 5}, {79, 24, 36, 4.4f}}; const float* q = CK[hs]; V2 c{AXIS, q[0]}; float h = clock / 720 * U::TAU, m = std::fmod(clock, 60.f) / 60 * U::TAU, g = q[2] * 2.2f; ctx.fillStyle(radial(c.x, c.y, 0, c.x, c.y, g).stop(0, rgba(255, 215, 130, 0.42f)).stop(1, rgba(255, 215, 130, 0))); ctx.beginPath(); ctx.arc(c.x, c.y, g, 0, U::TAU); ctx.fill(); ctx.lineCap(BL_STROKE_CAP_ROUND);
      for (int k = 0; k < 2; k++) { ctx.strokeStyle(k ? css("#fff0c2") : rgba(20, 10, 5, 0.6f)); float w = k ? 0 : 2.4f; ctx.lineWidth(q[3] + w); ctx.beginPath(); ctx.moveTo(c.x, c.y); ctx.lineTo(c.x + std::sin(h) * q[1], c.y - std::cos(h) * q[1]); ctx.stroke(); ctx.lineWidth(q[3] * 0.6f + w); ctx.beginPath(); ctx.moveTo(c.x, c.y); ctx.lineTo(c.x + std::sin(m) * q[2], c.y - std::cos(m) * q[2]); ctx.stroke(); } ctx.lineCap(BL_STROKE_CAP_BUTT); }
    // lanes under the roof
    for (size_t k = 0; k < tb.lanes.size(); k++) { float x = tb.lanes[k], y = tb.laneY; bool on = lanes[k] || twice > 0; if (on) { ctx.fillStyle(radial(x, y, 0, x, y, 20).stop(0, rgba(170, 236, 250, 0.6f)).stop(1, rgba(170, 236, 250, 0))); ctx.beginPath(); ctx.arc(x, y, 20, 0, U::TAU); ctx.fill(); } ctx.fillStyle(on ? css("#dff8fc") : rgba(150, 175, 180, 0.4f)); ctx.beginPath(); ctx.arc(x, y, 6, 0, U::TAU); ctx.fill(); }
    // arrows show where something is still to be found
    auto open = [&](int k) { return !named && !(clue[k] && checked[k]); }; int l0 = H1->lane[0], l1 = H1->lane[1]; V2 dk = tb.holes[DESK].c;
    float ly = hs == THEATRE ? 340 : 352; lamp(ctx, 30, ly, -U::PI / 2, open(l0)); lamp(ctx, 436, ly, -U::PI / 2, open(l1)); lamp(ctx, 44, 436, U::PI, open(3 - l0 - l1)); lamp(ctx, 422, 436, 0, barT <= 0); lamp(ctx, dk.x, dk.y + (hs == HOTEL ? 56 : 50), -U::PI / 2, ready(), 9);
    drawStage(ctx, tb.stage);
    // the revolving door in the stair lane
    { float w = 21 * std::cos(tb.spinner); ctx.strokeStyle(rgba(0, 0, 0, 0.4f)); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(9, 259); ctx.lineTo(53, 259); ctx.stroke(); ctx.fillStyle(rgba(220, 180, 95, 0.85f)); ctx.fillRect(31 - 21, 256 - std::fabs(w) * 0.35f, 42, std::fabs(w) * 0.7f + 2); ctx.strokeStyle("#5b3d18"); ctx.lineWidth(1); ctx.strokeRect(31 - 21, 256 - std::fabs(w) * 0.35f, 42, std::fabs(w) * 0.7f + 2); }
    for (int g = 0; g < 6; g++) drawDoor(ctx, g);
    for (size_t k = 0; k < tb.bumps.size(); k++) drawBumper(ctx, hs, tb.bumps[k].c, tb.bumps[k].r, bellT[k]);
    for (int k = 0; k < (int)tb.holes.size(); k++) if (holeT[k] > 0 || (k == 2 && ready())) { V2 h = tb.holes[k].c; float a = std::max(holeT[k], ready() && k == 2 ? 0.5f + 0.4f * std::sin(t * 6) : 0.f); ctx.fillStyle(radial(h.x, h.y, 2, h.x, h.y, 26).stop(0, rgba(170, 236, 250, 0.7f * a)).stop(1, rgba(170, 236, 250, 0))); ctx.beginPath(); ctx.arc(h.x, h.y, 26, 0, U::TAU); ctx.fill(); }
    for (int k = 0; k < 2; k++) if (slingT[k] > 0) { auto X = [&](float x) { return k ? 2 * AXIS - x : x; }; ctx.strokeStyle(rgba(255, 240, 200, slingT[k])); ctx.lineWidth(5); ctx.beginPath(); ctx.moveTo(X(76), 462); ctx.quadraticCurveTo(X(115), 500, X(133), 553); ctx.stroke(); }
    // the start: a spring in the shaft
    { float c = std::max(0.f, charge), y = 664 + c * 24; ctx.strokeStyle("#cfa552"); ctx.lineWidth(2.4); ctx.beginPath(); for (int i = 0; i <= 8; i++) { float yy = y + (706 - y) * i / 8, xx = i % 2 ? 488.f : 468.f; if (i) ctx.lineTo(xx, yy); else ctx.moveTo(xx, yy); } ctx.stroke(); ctx.fillStyle("#8c2429"); ctx.beginPath(); ctx.roundRect(465, y - 4, 28, 7, 2); ctx.fill();
      if (charge >= 0) { ctx.fillStyle(rgba(0, 0, 0, 0.5f)); ctx.fillRect(474, 480, 8, 130); ctx.fillStyle(c > 0.92f ? css("#ff8a5c") : css(BRASS)); ctx.fillRect(474, 610 - 130 * c, 8, 130 * c); } }
    // the lights are out: only the ghost shines
    if (dark > 0) { float a = std::min(1.f, std::min(dark, 16 - dark) * 1.6f); V2 p{AXIS, 560}; for (auto& b : tb.balls) if (b.p.y < 720) p = b.p; ctx.fillStyle(radial(p.x, p.y, 30, p.x, p.y, 170).stop(0, rgba(5, 3, 12, 0)).stop(1, rgba(5, 3, 12, 0.93f * a))); ctx.fillRect(4, 4, 492, 706); }
    drawFlipper(ctx, tb.flip[0]); drawFlipper(ctx, tb.flip[1]);
    for (size_t i = 0; i < tb.balls.size(); i++) {
      auto& q = trails[i]; for (size_t k = 0; k < q.size(); k++) { float a = (float)(k + 1) / q.size(), r = BALL * (0.35f + 0.75f * a); ctx.fillStyle(rgba(160, 230, 246, 0.20f * a)); ctx.beginPath(); ctx.arc(q[k].x, q[k].y, r, 0, U::TAU); ctx.fill(); }
      const Ball& b = tb.balls[i]; if (b.p.y > 720 || (b.held && stay[i].door >= 0)) continue; V2 p = b.p; if (b.held) p.y += std::sin(t * 5) * 1.5f; if (charge > 0 && tb.waiting(b)) p.y += charge * 24; drawGhost(ctx, hs, p, b.v, t + i);
    }
    for (auto& s2 : sparks) { float a = 1 - s2.t / s2.life; if (s2.ghost) { float r = 4 + 9 * (1 - a); ctx.fillStyle(rgba(180, 238, 250, 0.28f * a)); ctx.beginPath(); ctx.arc(s2.x, s2.y, r, 0, U::TAU); ctx.fill(); } else { ctx.fillStyle(rgba(255, 215, 130, a)); ctx.fillRect(s2.x - 1.3f, s2.y - 1.3f, 2.6f, 2.6f); } }
    for (auto& f : floats) { float a = std::min(1.f, (1.9f - f.t) * 2), y = f.y - 34 * f.t; ctx.globalAlpha(a); ctx.font(700, f.s[0] == '+' ? 17 : 21, Family::Sans); float w = (float)ctx.measureText(f.s) / 2 + 8, x = U::clamp(f.x, 8 + w, 492 - w); if (f.s[0] != '+') { ctx.fillStyle(rgba(14, 8, 5, 0.8f)); ctx.beginPath(); ctx.roundRect(x - w, y - 15, w * 2, 30, 6); ctx.fill(); } text(ctx, f.s, x, y, f.s[0] == '+' ? 17 : 21, f.s[0] == '+' ? "#ffe3a0" : GHOST, Align::Center, 700); ctx.globalAlpha(1); }
    if (dead > 0) { ctx.fillStyle(rgba(60, 10, 10, 0.28f)); ctx.fillRect(6, 6, 488, 704); }
    ctx.restore();
  }
  void drawDoor(Canvas& ctx, int g) {
    V2 p = tb.doors[g].m, n = tb.doors[g].n; float a = std::atan2(n.y, n.x) - U::PI / 2; bool goal = haunting && g == killer, guest = seen[g], packs = pack == g; float hit = doorT[g], glow = goal || packs ? 0.6f + 0.4f * std::sin(t * 9) : guest ? 0.55f : knocks[g] ? 0.85f : 0;
    ctx.save(); ctx.translate(p.x, p.y); ctx.rotate(a); float w = hs == THEATRE ? 36 : 28, h = 25;
    // the door itself lies in the slanted front, its light falls onto the floor
    if (glow > 0) { const float *c, Y[3] = {255, 205, 110}, R[3] = {255, 90, 70}; c = goal ? R : Y; ctx.fillStyle(linear(0, 0, 0, 34).stop(0, rgba(c[0], c[1], c[2], 0.42f * glow)).stop(1, rgba(c[0], c[1], c[2], 0))); ctx.beginPath(); ctx.moveTo(-w / 2, 3); ctx.lineTo(w / 2, 3); ctx.lineTo(w / 2 + 9, 34); ctx.lineTo(-w / 2 - 9, 34); ctx.closePath(); ctx.fill(); }
    ctx.fillStyle("#1a0a0c"); ctx.fillRect(-w / 2 - 1.5f, -h - 1.5f, w + 3, h + 3);
    ctx.restore();
    // the picture stands upright in its frame
    if (guest || goal) { V2 q = p - n * 13; float z = 24; picture(ctx, pic("guest", hs, g), q.x - z / 2, q.y - z / 2, z, z); ctx.strokeStyle(goal ? "#ff7a5c" : BRASS); ctx.lineWidth(1.6); ctx.strokeRect(q.x - z / 2, q.y - z / 2, z, z); if (out[g]) { ctx.strokeStyle("#d2433f"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(q.x - 11, q.y - 11); ctx.lineTo(q.x + 11, q.y + 11); ctx.stroke(); } }
    ctx.save(); ctx.translate(p.x, p.y); ctx.rotate(a);
    if (!guest && !goal && !(packs && std::fmod(t, 0.5f) < 0.25f)) { ctx.fillStyle(linear(-w / 2, 0, w / 2, 0).stop(0, "#8a5a2c").stop(1, "#6a4020")); float open = knocks[g] ? 0.62f : 1; if (knocks[g]) { ctx.save(); ctx.fillStyle("#ffd98a"); ctx.fillRect(-w / 2, -h, w, h); ctx.restore(); ctx.fillStyle(linear(-w / 2, 0, w / 2, 0).stop(0, "#8a5a2c").stop(1, "#5a3418")); } ctx.fillRect(-w / 2, -h, w * open, h); }
    ctx.strokeStyle(hit > 0 || packs ? "#fff2c8" : goal ? "#ff7a5c" : "#e3c078"); ctx.lineWidth(3 + 3 * hit); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.beginPath(); ctx.moveTo(-w / 2, 0); ctx.lineTo(w / 2, 0); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
    ctx.restore();
    if (!guest && !goal) { V2 q = p - n * 13; text(ctx, H1->guests[g].room, q.x, q.y, 13, knocks[g] ? "#4a2208" : "#f5dfa8", Align::Center, 700); }
  }
  void shade(Canvas& ctx, float a) { ctx.fillStyle(rgba(6, 12, 16, 0.66f * a)); ctx.fillRect(0, 0, W, H); region(-3, 0, 0, W, H, false); }
  void draw(Canvas& ctx) override {
    if (ph == RESULT) { drawResult(ctx); return; }
    drawRoom(ctx, hs); drawTable(ctx); notebook(ctx); sidebar(ctx);
    if (pause) { shade(ctx, 1); paper(ctx, 440, 230, 400, 250); label(ctx, T("THE CLOCK STANDS STILL", "DIE UHR STEHT STILL"), 640, 280, 27, INK, Align::Center, 370); button(ctx, B_CONT, 490, 322, 300, 52, T("CONTINUE", "WEITER"), PRIMARY, true, 21); button(ctx, B_MENU, 490, 392, 300, 52, T("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 21); return; }
    if (ph == SLIP) {
      shade(ctx, U::clamp(phT * 3, 0, 1)); paper(ctx, 330, 96, 620, 528, PAPER, -0.004f); label(ctx, tr(H1->title), 640, 146, 36, RED, Align::Center, 560);
      box(ctx, tr(H1->story), 372, 180, 536, 158, 24, INK, Align::Left, false, Family::Hand); box(ctx, tr(H1->story2), 372, 344, 536, 82, 24, INK, Align::Left, false, Family::Hand);
      for (int i = 0; i < 3; i++) { ctx.fillStyle(RED); ctx.beginPath(); ctx.arc(380, 444 + i * 30, 4, 0, U::TAU); ctx.fill(); text(ctx, tr(H1->rows[i]), 396, 445 + i * 30, 19, INK, Align::Left, 600, 512); }
      button(ctx, B_START, 500, 546, 280, 60, T("ON DUTY", "DIENST ANTRETEN"), PRIMARY, true, 23);
    }
    if (ph == NAMING) {
      shade(ctx, U::clamp(phT * 4, 0, 1)); paper(ctx, 372, 40, 830, 640, PAPER, 0); label(ctx, last ? T("SIX O'CLOCK! WHO WAS IT?", "SECHS UHR! WER WAR ES?") : tr(H1->who), 787, 80, 32, RED, Align::Center, 780);
      for (int g = 0; g < 6; g++) { float x = 396 + (g % 3) * 264, y = 112 + (g / 3) * 252; bool on = !out[g]; region(B_GUEST + g, x, y, 254, 240, on); bool hov = on && hovered() == B_GUEST + g; ctx.fillStyle(hov ? "#fffaf0" : "#e6d8b6"); ctx.beginPath(); ctx.roundRect(x, y, 254, 240, 5); ctx.fill(); ctx.strokeStyle(hov ? css(RED) : rgba(60, 40, 20, 0.4f)); ctx.lineWidth(hov ? 3 : 1.4); ctx.stroke();
        picture(ctx, pic("guest", hs, g), x + 52, y + 10, 150, 150, on ? 1 : 0.3f); label(ctx, tr(H1->guests[g].name), x + 127, y + 176, 18, INK, Align::Center, 240); for (int k = 0; k < 3; k++) if (seen[g]) icon(ctx, k, trait[g][k], x + 61 + k * 46, y + 192, 40); else gap(ctx, x + 61 + k * 46, y + 192, 40); }
      if (!last) button(ctx, B_NOT, 662, 624, 250, 44, T("NOT YET", "NOCH NICHT"), QUIET, true, 19); else hand(ctx, tr(H1->police), 787, 646, 24, INK, Align::Center, 780);
      notebook(ctx);
    }
  }
  void drawResult(Canvas& ctx) {
    picture(ctx, pic(named ? "dawn" : "title", hs), 0, 0, W, H); if (!named) { ctx.fillStyle(rgba(6, 12, 16, 0.5f)); ctx.fillRect(0, 0, W, H); }
    float a = U::clamp(phT * 1.5f - 0.4f, 0, 1), x = named && hs == TRAIN ? 706 : 60; ctx.globalAlpha(a); paper(ctx, x, 60, 560, 600, PAPER, -0.004f); const Guest& g = H1->guests[killer];
    label(ctx, confessed ? T("A CONFESSION!", "GESTÄNDNIS!") : named ? T("ARRESTED", "VERHAFTET") : T("GOT AWAY", "ENTKOMMEN"), x + 280, 108, 40, named ? "#3a6b3a" : RED, Align::Center, 520);
    picture(ctx, pic("guest", hs, killer), x + 34, 150, 200, 200); ctx.strokeStyle(rgba(60, 40, 20, 0.6f)); ctx.lineWidth(2); ctx.strokeRect(x + 34, 150, 200, 200); label(ctx, tr(g.name), x + 254, 170, 25, INK, Align::Left, 280);
    std::string s = confessed ? quoted(tr(g.why)) : named && gone[killer] ? T("Got off too early! A telegram was faster, and the police was waiting at the station. But nobody was there to confess to me.", "Zu früh ausgestiegen! Ein Telegramm war schneller, und die Polizei wartete am Bahnhof. Aber gestehen konnte mir so niemand.") : named ? tr(H1->arrested) : tr(H1->escaped);
    box(ctx, s, x + 254, 192, 280, 160, 24, INK, Align::Left, false, Family::Hand);
    int st = stars(); for (int i = 0; i < 3; i++) { float k = U::backOut(U::clamp(phT * 2 - 1.2f - i * 0.5f, 0, 1)); starShape(ctx, x + 208 + i * 72, 396, 27); ctx.strokeStyle(rgba(109, 90, 60, 0.6f)); ctx.lineWidth(2); ctx.stroke(); if (i < st && k > 0) { starShape(ctx, x + 208 + i * 72, 396, 27 * k); ctx.fillStyle(ORANGE); ctx.fill(); } }
    auto row = [&](float y, const std::string& l, const std::string& r) { text(ctx, l, x + 40, y, 19, INK, Align::Left, 500, 330); text(ctx, r, x + 520, y, 19, INK, Align::Right, 700); };
    row(448, T("Time", "Uhrzeit"), nightText(clock) + T(" a.m.", " Uhr")); row(476, hs == TRAIN ? T("Compartments visited", "Abteile besucht") : T("Rooms visited", "Zimmer besucht"), std::to_string(std::count(seen, seen + 6, true)) + T(" of 6", " von 6")); row(504, tr(H1->fell), std::to_string(falls) + "×"); row(536, record ? T("Score, a new record!", "Punkte, ein neuer Bestwert!") : T("Score", "Punkte"), ""); label(ctx, U::fmt(score), x + 520, 536, 26, RED, Align::Right);
    button(ctx, B_AGAIN, x + 34, 578, 240, 58, T("NEXT NIGHT", "NÄCHSTE NACHT"), PRIMARY, true, 21); button(ctx, B_MENU, x + 288, 578, 240, 58, T("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 21); ctx.globalAlpha(1);
  }
};
Night* night = nullptr;
}  // namespace
void pauseGame() { if (night && Main::state == "night" && night->ph == PLAY && !night->pause && !Test::autoplay) { night->pause = true; Main::setCursor(true); focus(B_CONT); } }
void initNight() {
  registerState("night", night = new Night);
  Test::info = [] { char s[200]; auto& n = *night; std::snprintf(s, sizeof s, "phase %d time %s clues %d rooms %d named %d confessed %d falls %d score %.0f real %.0f s", n.ph, nightText(n.clock).c_str(), n.clue[0] + n.clue[1] + n.clue[2], (int)std::count(n.seen, n.seen + 6, true), n.named, n.confessed, n.falls, n.score, n.t - n.phT * (n.ph == RESULT)); return std::string(s); };
}
}  // namespace LP
