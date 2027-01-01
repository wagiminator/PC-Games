// ODD STEPS: a crossing – steps, rings, the listener
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace OS {
using namespace UI;
namespace Test { int level = 0, seed = 0, day = 0; bool autoplay = false; std::function<std::string()> info; }

namespace {
enum Phase { INTRO, GO, TAKEN, DRY, SAFE, RIDE, RESULT };
enum Id { B_GO = 1, B_AGAIN, B_NEXT, B_MENU, B_CONT };
const float REACH = 2.4f, RING = 142, RING0 = 34, SQUASH = 0.36f;   // how long the wave of a step runs, pixels per second
const float LIMIT = 0.20f, SPARE = 0.25f, RIDE_T = 11;        // what the second and the third petal ask for; how long the ride lasts
const float ECHO[3] = {0.17f, 0.14f, 0.11f}, BEAT[3] = {0.25f, 0.19f, 0.14f};   // how exactly the echo and the tune have to be met (easy, normal, hard)
// the tune of the last crossing: four gaits, and a note for every step
struct Verse { std::vector<float> p; int hits; const char* name[2]; };
const Verse VERSES[4] = {{{0.62f}, 8, {"evenly", "gleichmäßig"}}, {{0.38f, 0.76f}, 8, {"limping", "hinkend"}}, {{0.78f, 0.39f, 0.39f}, 9, {"in three-four time", "im Dreivierteltakt"}}, {{0.60f, 0.60f, 0.30f, 0.30f, 0.60f}, 10, {"and now properly", "und jetzt richtig"}}};
const int NOTES = 35, TUNE[NOTES] = {0, 1, 4, 5, 7, 5, 4, 1, 0, 7, 5, 8, 7, 5, 4, 5, 7, 8, 10, 12, 10, 8, 7, 5, 4, 12, 10, 12, 13, 12, 10, 8, 7, 4, 0};
struct Float { std::string s; const char* color; float x, y, t = 0; };
struct Puff { float x, y, vx, vy, t, life, r; };
struct Mark { float pause, heard; bool drum; };

struct Walk : State {
  const Stage* S = nullptr; int st = 0; Phase ph = INTRO; float t = 0, phT = 0; bool pause = false, safe = false;
  Listener L; Ear ear; int k = 0, foot = 0, thumpers = 0, rocks = 0, thumpK = 0, flowers = 0;
  float cam = 0, since = 0, stride = 1, danger = 0, shownDanger = 0, water = 0, full = 30, shake = 0, thumpT = -1, thumpAt = 0, thumpBeat = 0, wormX = -240, wormY = GROUND + 40, drumHit = 0, autoAt = -1; bool record = false, warned = false;
  float goatAt = 0, goatHop = 1, goatPace = -1.9f; bool goatDone = true;          // the goat: when it follows, its jump, where it stands
  float gust = 0, gustT = 0; bool gustOn = false;                               // the storm
  std::map<int, float> echoes; bool echoed = false;                             // after which pace an echo comes back, and when
  int verse = 0, hits = 0, all = 0, misses = 0, beat = 0; float rideV = 0;      // the call
  std::set<int> drums, sinks; std::vector<Float> floats; std::vector<Puff> puffs; std::vector<Mark> marks;
  U::Rng r{1};

  void enter(const Arg&) override { st = chosen; S = &stageOf(st); safe = false; fresh(); A::music(S->music, S->level); I::clearHeld(); }
  void fresh() {
    r = U::Rng(st == DAILY ? (uint32_t)today() * 7919u : Test::seed ? (uint32_t)Test::seed * 7919u : (uint32_t)U::randi(1, 2000000000)); for (int i = 0; i < 9; i++) r();
    const Ease& z = EASE[ease]; L = {}; L.memory = S->memory + z.memory; L.width = S->width * z.width; L.habit = z.habit; ear.gain = S->gain * z.gain; ear.calm = z.calm; water = full = S->water * z.water;
    ph = INTRO; phT = t = 0; k = foot = rocks = thumpK = flowers = 0; thumpers = S->thumpers; cam = since = danger = shownDanger = shake = drumHit = 0; stride = 1; thumpT = autoAt = -1; wormX = -240; wormY = GROUND + 40; pause = record = warned = false;
    goatAt = 0; goatHop = 1; goatPace = -1.9f; goatDone = true; gust = 0; gustT = 3; gustOn = echoed = false; verse = hits = all = misses = beat = 0; rideV = 0; floats.clear(); puffs.clear(); marks.clear();
    drums.clear(); for (int i = 7; i < 700; i++) if (r() < S->drum / 2.2f && !rockAt(i) && !rockAt(i + 1) && !rockAt(i + 2)) { drums.insert(i); drums.insert(i + 1); if (r() < 0.4) drums.insert(i + 2); i += 5; }
    while (!drums.empty() && *drums.rbegin() > S->paces - 3) drums.erase(*drums.rbegin());
    sinks.clear(); for (int i = 9; i < 700; i++) if (r() < S->sink / 2.5f) { bool ok = true; for (int j = i - 2; j < i + 5; j++) ok &= !drums.count(j) && !rockAt(j); if (!ok || i > S->paces - 5) continue; int n = 2 + (int)(r() * 2); for (int j = 0; j < n; j++) sinks.insert(i + j); i += n + 3; }
    echoes.clear(); if (S->echo) { float was = 0.8f; for (int i = 4; i < S->paces - 1;) { int n = 4 + (int)(r() * 3); for (int j = i; j < i + n && j < S->paces - 1; j++) { float e; do e = std::exp(U::lerp(std::log(0.44f), std::log(1.35f), (float)r())); while (std::fabs(std::log(e / was)) < 0.24f); echoes[j] = was = e; } i += n + 3 + (int)(r() * 4); } }
    focus(B_GO);
  }
  bool endless() const { return S->paces > 5000; }
  bool rockAt(int i) const { return endless() ? i > 0 && i % 24 == 0 : !S->call && i == S->paces; }
  float mean() const { if (marks.empty()) return 0; float s = 0; for (auto& m : marks) s += m.heard; return s / marks.size(); }
  float favourite() const { float best = 0, at = 0; for (auto& m : marks) { float n = 0; for (auto& q : marks) if (std::fabs(std::log(q.pause / m.pause)) < 0.12f) n++; if (n > best) { best = n; at = m.pause; } } return at; }
  void say(const std::string& s, const char* color, float x = STAND + 30, float y = FEET - 178) { floats.clear(); floats.push_back({s, color, x, y}); }
  void dust(float x, float y, int n, float v) { for (int i = 0; i < n && puffs.size() < 260; i++) { float a = U::rand(-U::PI, 0); puffs.push_back({x + U::rand(-9, 9), y, std::cos(a) * v * U::rand(0.3f, 1), std::sin(a) * v * U::rand(0.2f, 0.9f), 0, U::rand(0.4f, 1.0f), U::rand(2, 6)}); } }

  /* ---------- the goat follows after a while of its own. When he steps before that, both land at once, and nobody hears it ---------- */
  void hop(bool alone) {
    goatDone = true; goatHop = 0; A::sfx("hoof", alone ? 0.5f : 0.3f, -0.35f, U::rand(0.92f, 1.1f)); if (!alone) return; if (thumpT < 0 && ph == GO && !S->call) L.hoof(since); if (U::rand(1) < 0.09f) A::sfx("bleat", 0.3f, -0.3f, U::rand(0.95f, 1.08f));
  }
  /* ---------- the last crossing: every pause has to be the next one of the tune ---------- */
  void sing(float p) {
    const Verse& v = VERSES[verse]; float want = v.p[beat], off = std::fabs(std::log(p / want)) / BEAT[ease]; bool again = p > want * 2.2f; marks.push_back({p, again ? 0 : U::clamp(off * 0.4f, 0, 1), false}); if (again) { beat = 0; return; }   // after a rest the verse begins anew, that costs nothing but water
    if (off < 1) {
      A::sfx("oud", 0.8f, 0, std::pow(2.f, TUNE[all % NOTES] / 12.f)); all++; hits++; beat = (beat + 1) % (int)v.p.size(); say(off < 0.45f ? T("exactly!", "genau!") : T("yes!", "ja!"), "#ffe39a"); dust(STAND + 16, FEET, 8, 90); if (hits >= v.hits) { hits = beat = 0; if (++verse < 4) A::sfx("win", 0.4f); }
    } else { misses++; beat = 0; if (hits > 0) hits--, all--; say(p < want ? T("too early", "zu früh") : T("too late", "zu spät"), "#ff9a78"); A::sfx("heard", 0.4f, 0, 0.8f); }
  }
  /* ---------- one step ---------- */
  void step() {
    bool first = k == 0; float p = since; if (S->goat) { if (!goatDone) hop(false); goatDone = false; goatAt = std::exp(U::lerp(std::log(0.30f), std::log(1.25f), (float)r())); }
    auto echo = echoes.find(k); bool gone = !first && thumpT < 0 && echo != echoes.end() && std::fabs(std::log(p / echo->second)) < ECHO[ease]; float f = first || gone || S->call ? 0 : L.expects(p) * (1 - 0.62f * gust);
    warned = echoed = false; if (!first && !S->call) { if (!gone) L.hear(p); marks.push_back({p, thumpT >= 0 ? 0 : f, false}); }
    k++; foot = 1 - foot; stride = 0; since = 0; bool drum = drums.count(k) > 0, quiet = thumpT >= 0, rock = rockAt(k);
    A::sfx(rock ? "rockstep" : "step" + std::to_string(U::randi(0, 3)), 0.6f, -0.05f + 0.1f * foot, U::rand(0.93f, 1.08f)); dust(STAND + 16, FEET, 7, 50);
    if (S->call) { if (!first) sing(p); if (verse >= 4) { floats.clear(); ph = RIDE; phT = 0; A::music("the_ride", 0.75f); A::sfx("roar", 0.7f, 0, 1.3f); shake = 1; } return; }
    if (drum) { A::sfx("boom", 0.85f, 0, U::rand(0.95f, 1.05f)); drumHit = 1; shake = std::max(shake, 0.25f); dust(STAND + 10, FEET, 14, 110); if (!marks.empty()) marks.back().drum = true; }
    if (gone) { danger = std::max(0.f, danger - 0.09f); say(T("swallowed by the echo", "vom Echo verschluckt"), "#9ff5ea"); A::sfx("echo", 0.9f, 0.4f, 1.35f); }
    else if (!first && !quiet) {
      danger = std::max(0.f, danger + ear.step(f, drum && gust < 0.5f, p < 0.28f));
      if (f > 0.55f) { say(T("expected!", "erwartet!"), "#ff6a48"); A::sfx("heard", 0.9f); shake = std::max(shake, 0.3f); } else if (drum) say(T("it booms", "es dröhnt"), "#ffcf7a"); else if (p < 0.28f) say(T("too hasty", "zu hastig"), "#ffcf7a"); else if (f > 0.27f) { say(T("heard", "gehört"), "#ffcf7a"); A::sfx("heard", 0.35f, 0, 1.3f); } else if (f < Ear::QUIET && L.x.size() > 3) say(T("nothing", "nichts gehört"), "#cfe8e4");
    }
    if (quiet && p < 0.28f) danger = std::min(1.f, danger + 0.06f);
    if (quiet && ++thumpK >= 8) thumpT = std::max(thumpT, 4.2f);
    if (danger >= 1) { taken(); return; }
    if (rock) {
      if (!endless()) { floats.clear(); ph = SAFE; phT = 0; A::sfx("win", 0.8f); return; }
      rocks++; danger = std::max(0.f, danger - 0.35f); water = std::min(full, water + 18 * EASE[ease].water); if (rocks % 2 == 0) L.memory = std::min(9 + EASE[ease].memory, L.memory + 1); L.width = std::min(0.13f, L.width + 0.003f); ear.gain = std::min(0.36f * EASE[ease].gain, ear.gain + 0.012f); if (rocks % 3 == 0) thumpers++; A::sfx("drink", 0.8f); say(T("Water!", "Wasser!"), "#cfe8e4", STAND + 40, FEET - 200);
    }
  }
  void thump() {
    if (thumpers <= 0 || thumpT >= 0 || k == 0 || S->call) return; thumpers--; thumpT = 0; thumpK = 0; thumpAt = cam; thumpBeat = 0; A::sfx("plant", 0.8f); say(T("Walk! It hears only the thumper.", "Lauf! Er hört nur den Klopfer."), "#cfe8e4");
  }
  void taken() { floats.clear(); ph = TAKEN; phT = 0; A::sfx("roar", 1); A::music("", 0); shake = 1; }
  void finish() {
    ph = RESULT; phT = 0; I::clearHeld(); bool won = endless() || safe; float score = endless() ? (float)k : S->call ? std::max(1.f, 100.f - 4 * misses) : std::max(1.f, std::round((1 - mean()) * 100));
    flowers = endless() ? (k >= 24) + (k >= 72) + (k >= 144) : !safe ? 0 : S->call ? 1 + (misses <= 6) + (misses <= 2) : 1 + (mean() <= LIMIT) + (water >= full * SPARE); record = won && keep(st, score, flowers, safe); focus(safe && st < CROSSINGS - 1 ? B_NEXT : B_AGAIN);
  }

  /* ---------- keys ---------- */
  void input(double) override {
    if (pause) { int c = clicked(); if (c == B_CONT || I::hit("back") || I::hit("pause")) { pause = false; I::clearHeld(); } else if (c == B_MENU) leave(); return; }
    if (ph == INTRO) { int c = clicked(); if (I::hit("back")) leave(); else if (c == B_GO && phT > 0.2f) { ph = GO; phT = 0; A::sfx("tick", 0.7f); } return; }
    if (ph == GO) {
      if (I::keyHit({"Escape", "Backspace"}) || I::hit("pause")) { pause = true; focus(B_CONT); return; }   // (button B of the gamepad is the thumper here)
      if (I::keyHit({"KeyT", "ArrowDown", "KeyS"}) || I::mouse.mclicked || I::pad.pressed.count(1) || I::pad.pressed.count(2)) thump();
      if (phT > 0.25f && (k == 0 || since > 0.16f) && !Test::autoplay && (I::keyHit({"ArrowLeft", "ArrowRight", "KeyA", "KeyD", "Space"}) || I::mouse.clicked || I::mouse.rclicked || I::pad.pressed.count(0) || I::pad.pressed.count(4) || I::pad.pressed.count(5))) step();
      return;
    }
    if (ph == RIDE) { if (phT > 2.5f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) { safe = true; finish(); } return; }
    if (ph == RESULT && phT > 0.6f) { int c = clicked(); if (c == B_AGAIN) { A::sfx("tick", 0.7f); safe = false; fresh(); ph = GO; A::music(S->music, S->level); } else if (c == B_NEXT) { chosen = st + 1; A::sfx("tick", 0.7f); enter({}); } else if (c == B_MENU || I::hit("back")) leave(); }
  }
  void leave() { A::sfx("tick", 0.7f); Main::setState("journey"); }

  void update(double ddt) override {
    float dt = (float)ddt; if (pause) return; t += dt; phT += dt; A::loop("wind", ph == RESULT ? 0.25f : 0.5f + 1.3f * gust); A::loop("rumble", ph == GO && !S->call ? std::pow(shownDanger, 1.4f) * 0.9f : ph == TAKEN && phT < 1.6f ? 1.f : ph == RIDE ? 0.4f : 0.f);
    stride = std::min(1.f, stride + dt / 0.24f); goatHop = std::min(1.f, goatHop + dt / 0.26f); if (ph != RIDE) cam = k == 0 ? 0 : k - 1 + stride * stride * (3 - 2 * stride); { float to = goatDone ? k - 1.9f : k - 2.9f; if (k == 0) to = -1.9f; goatPace = goatHop < 1 ? U::lerp(to - 1, to, goatHop) : to; }
    shake = std::max(0.f, shake - dt * 1.3f); drumHit = std::max(0.f, drumHit - dt * 1.8f); float want = S->call ? 0.25f + 0.65f * all / NOTES : danger; shownDanger += (want - shownDanger) * std::min(1.f, dt * 3);
    for (auto& f : floats) f.t += dt; floats.erase(std::remove_if(floats.begin(), floats.end(), [](const Float& f) { return f.t > 1.3f; }), floats.end());
    for (auto& p : puffs) { p.t += dt; p.x += (p.vx - 160 * gust) * dt; p.y += p.vy * dt; p.vy += 130 * dt; p.vx *= 1 - 2 * dt; } puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& p) { return p.t > p.life; }), puffs.end());
    // the listener comes nearer from behind, or goes for the thumper
    float s = shownDanger, gx = U::lerp(-230, STAND - 135, std::pow(s, 0.8f)) + 14 * std::sin(t * 0.9f), gy = U::lerp(GROUND + 40, FEET - 18, s) + 6 * std::sin(t * 1.3f); if (S->goat) gx -= 70 * s; if (thumpT >= 0) { gx = STAND + (thumpAt - cam) * PACE - 30; gy = FEET - 26; } wormX += (gx - wormX) * std::min(1.f, dt * 1.6f); wormY += (gy - wormY) * std::min(1.f, dt * 1.6f);
    if (ph == TAKEN) { gust = std::max(0.f, gust - dt); if (phT > 0.25f && phT < 1.2f) dust(STAND + U::rand(-120, 120), FEET + 6, 3, 260); if (phT > 1.24f && phT - dt <= 1.24f) A::sfx("snap", 1); if (phT > 1.9f && phT - dt <= 1.9f && S->goat) A::sfx("bleat", 0.6f, -0.3f); if (phT > 3.0f) finish(); return; }
    if (ph == SAFE) { gust = std::max(0.f, gust - dt); if (S->goat && !goatDone && phT > 0.3f) hop(true); if (phT > 1.6f) { safe = true; finish(); } return; }
    if (ph == DRY) { if (phT > 2.4f) finish(); return; }
    if (ph == RIDE) { rideV += (U::clamp((phT - 1.6f) * 2.6f, 0, 9.5f) - rideV) * std::min(1.f, dt * 2); cam += rideV * dt; if (rideV > 1) dust(STAND + U::rand(-190, 330), FEET + 26, 2, 120 + 14 * rideV); if (phT > 1.0f && phT - dt <= 1.0f) A::sfx("bleat", 0.5f, -0.3f); if (phT > RIDE_T) { safe = true; finish(); } return; }
    if (ph != GO) return;
    if (S->storm) { if ((gustT -= dt) <= 0) { gustOn = !gustOn; gustT = gustOn ? U::lerp(2.4f, 3.6f, (float)r()) : U::lerp(3.2f, 5.4f, (float)r()); if (gustOn) A::sfx("gust", 0.8f); } gust = U::clamp(gust + (gustOn ? dt : -dt) * 2.2f, 0, 1); }
    if (thumpT >= 0) { danger = std::max(0.f, danger - dt * 0.07f); if ((thumpBeat -= dt) <= 0 && thumpT < 4.2f) { thumpBeat = 0.5f; A::sfx("thump", 0.7f, U::clamp((thumpAt - cam) * 0.08f, -0.8f, 0)); } if ((thumpT += dt) > 5) { thumpT = -1; A::sfx("snap", 0.5f, -0.5f, 0.8f); shake = 0.4f; say(T("It has eaten the thumper.", "Er hat den Klopfer gefressen."), "#ffcf7a"); } }
    if (k == 0) { if (Test::autoplay) step(); return; }
    float before = since; since += dt; water -= dt; if (S->goat && !goatDone && since >= goatAt) hop(true);
    if (sinks.count(k) && since > 0.85f) { danger = std::min(1.f, danger + dt * 0.55f); if (!warned) { warned = true; say(T("You are sinking!", "Du sinkst ein!"), "#ff6a48"); A::sfx("sink", 0.9f); } if (danger >= 1) { taken(); return; } }
    if (S->call) { float w = VERSES[verse].p[beat]; if (before < w && since >= w) A::sfx("hum", 0.8f, 0, 1.5f); }   // the creature hums along
    // the sand hums when the wave passes a moment at which a step is expected, and the walls answer
    else if (since < REACH && thumpT < 0) { float a = L.expects(before - dt), b = L.expects(before), c = L.expects(since); if (b > 0.35f && b >= a && b > c && before > 0.2f) A::sfx("hum", U::clamp(b * 1.1f, 0.2f, 1) * (1 - 0.6f * gust), 0, 0.8f + 0.5f * b); }
    if (thumpT < 0 && !echoed) { auto e = echoes.find(k); if (e != echoes.end() && since >= e->second) { echoed = true; A::sfx("echo", 0.55f, k % 2 ? 0.7f : -0.7f, U::rand(0.95f, 1.05f)); } }
    if (water <= 0) { water = 0; ph = DRY; phT = 0; A::sfx("dry", 0.9f); return; }
    if (Test::autoplay) robot();
  }
  void robot() {                                              // for the tests: --level 1 walks evenly, 0 looks for the gaps, 2 meets them more exactly
    if (Test::level == 1) { if (since >= 0.6f) step(); return; }
    if (danger > 0.6f && thumpers > 0) thump(); float err = Test::level == 2 ? 0.035f : 0.06f, slip = (float)(U::rand(-1, 1) + U::rand(-1, 1)) * err;
    if (autoAt < 0 && S->call) autoAt = VERSES[verse].p[beat] * (1 + slip);
    if (autoAt < 0) { auto e = echoes.find(k); float best = 9; bool si = sinks.count(k) > 0; for (float q = 0.32f; q < (si ? 0.85f : 2.f); q += 0.02f) { float c = (thumpT < 0 ? L.expects(q) * 1.2f * (1 - 0.62f * gust) : 0) + q * 0.22f; if (c < best) { best = c; autoAt = q; } } if (e != echoes.end() && thumpT < 0 && (!si || e->second < 0.8f)) autoAt = e->second; autoAt = std::max(0.25f, autoAt + slip); }
    if (since >= autoAt) { autoAt = -1; step(); }
  }

  /* ---------- pictures ---------- */
  float climb() const { float q = U::clamp((phT - 0.25f) / 0.55f, 0, 1); return 146 * U::backOut(q) + 34 * std::sin(q * U::PI); }   // with one jump onto the rock
  void ring(Canvas& c, float q, BLRgba32 col, float w) { float rr = RING0 + q * RING; c.strokeStyle(col); c.lineWidth(w); c.beginPath(); c.ellipse(STAND + 6, FEET + 2, rr, rr * SQUASH, 0, 0, U::TAU); c.stroke(); }
  void rings(Canvas& c) {
    if (ph != GO || k == 0 || thumpT >= 0) return; const Mood& m = MOODS[S->mood]; float all1 = (sight == 1 ? U::clamp(1 - (since - 0.42f) * 6, 0, 1) : 1) * (1 - 0.94f * gust), end = U::clamp((REACH - since) * 2, 0, 1); BLRgba32 w = css(m.light);
    if (S->call) {                                            // the next pauses of the tune in gold
      const Verse& v = VERSES[verse]; float q = v.p[beat], hot = U::clamp(1 - std::fabs(since - q) * 9, 0, 1), a = since < q ? 1 : U::clamp(1 - (since - q) * 3, 0, 1); if (sight < 2) { ring(c, q, rgba(255, 214, 110, 0.30f * a * all1), 26); ring(c, q, rgba(255, 226, 140, (0.75f + 0.25f * hot) * a * all1), 4 + 3 * hot); }
    } else if (sight < 2 && !L.x.empty()) {
      const float D = 0.04f; for (float q = 0.16f; q < REACH; q += D) { float f = L.expects(q); if (f < Ear::QUIET) continue; float past = q < since ? U::clamp(1 - (since - q) * 5, 0, 1) : 1; if (past <= 0) continue; ring(c, q, rgba(214, (int)(92 - 60 * f), 44, U::clamp(0.16f + (f - Ear::QUIET) * 1.1f, 0, 0.86f) * past * all1 * U::clamp((REACH - q) * 3, 0, 1)), D * RING * (0.55f + 0.45f * SQUASH) + 0.7f); }
    }
    auto e = echoes.find(k); if (e != echoes.end() && sight < 2) { float q = e->second, a = (since < q ? 1 : U::clamp(1 - (since - q) * 4, 0, 1)) * (1 - 0.94f * gust), hot = U::clamp(1 - std::fabs(since - q) * 9, 0, 1); ring(c, q, rgba(90, 235, 220, 0.28f * a), 20); ring(c, q, rgba(150, 255, 240, 0.9f * a), 3.5f + 3 * hot); }
    if (since < REACH) { float f = S->call ? 0 : L.expects(since) * (1 - 0.62f * gust); ring(c, since, rgba(w.r(), w.g(), w.b(), 0.25f * end), 12); ring(c, since, f > Ear::QUIET && sight == 0 && gust < 0.5f ? rgba(255, 150, 90, end) : rgba(255, 255, 245, end), 3.4f); }
  }
  void hud(Canvas& c) {
    // the crossing
    float x0 = 330, x1 = 950, y = 38; int from = endless() ? k / 24 * 24 : 0, to = endless() ? from + 24 : S->paces; float q = S->call ? all / (float)NOTES : U::clamp((cam - from) / (to - from), 0, 1), px = U::lerp(x0, x1, q); auto X = [&](int d) { return U::lerp(x0, x1, (float)(d - from) / (to - from)); };
    c.fillStyle(rgba(18, 10, 24, 0.55f)); c.beginPath(); c.roundRect(292, 14, 760, 50, 25); c.fill(); c.strokeStyle(rgba(255, 235, 205, 0.45f)); c.lineWidth(3); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(x0, y); c.lineTo(x1, y); c.stroke();
    c.strokeStyle("#6fe0d2"); c.lineWidth(7); c.lineCap(BL_STROKE_CAP_BUTT); c.beginPath(); for (auto& e : echoes) if (e.first < to) { c.moveTo(X(e.first), y); c.lineTo(X(e.first + 1), y); } c.stroke(); c.lineCap(BL_STROKE_CAP_ROUND);
    c.strokeStyle(ORANGE); c.lineWidth(5); c.beginPath(); c.moveTo(x0, y); c.lineTo(px, y); c.stroke();
    for (int d : drums) if (d > from && d < to) { c.fillStyle("#ffe9b8"); c.fillRect(X(d) - 4, y - 5, 7, 10); }
    for (int d : sinks) if (d > from && d < to) { c.fillStyle("#5a3a78"); c.beginPath(); c.arc(X(d), y, 5, 0, U::TAU); c.fill(); c.strokeStyle("#e6c8ff"); c.lineWidth(1.4f); c.stroke(); }
    if (S->call) { int n = 0; for (auto& v : VERSES) { n += v.hits; c.fillStyle(n <= all ? ORANGE : "#e8c79c"); c.beginPath(); c.arc(U::lerp(x0, x1, n / (float)NOTES), y, 7, 0, U::TAU); c.fill(); } } else for (float rx : {x0, x1}) { c.fillStyle("#e8c79c"); c.beginPath(); c.moveTo(rx - 15, y + 10); c.lineTo(rx - 9, y - 8); c.lineTo(rx, y - 14); c.lineTo(rx + 9, y - 5); c.lineTo(rx + 15, y + 10); c.closePath(); c.fill(); }
    c.fillStyle("#fff8e8"); c.beginPath(); c.arc(px, y, 8, 0, U::TAU); c.fill(); text(c, endless() ? U::fmt(k) : std::to_string(S->call ? NOTES - all : to - k), 984, y + 1, 26, "#fff3dc", Align::Left, 700);
    // water
    c.fillStyle(rgba(18, 10, 24, 0.55f)); c.beginPath(); c.roundRect(22, 14, 236, 50, 25); c.fill(); float w = U::clamp(water / full, 0, 1); bool low = w < 0.22f; c.fillStyle(low && std::fmod(t, 0.7f) < 0.35f ? "#ff7a58" : "#8fd6e0"); c.beginPath(); c.moveTo(50, 22); c.bezierCurveTo(58, 34, 63, 39, 63, 45); c.arc(50, 45, 13, 0, U::PI); c.bezierCurveTo(37, 39, 42, 34, 50, 22); c.closePath(); c.fill(); c.fillStyle(rgba(255, 255, 255, 0.18f)); c.beginPath(); c.roundRect(78, 32, 160, 13, 6); c.fill(); if (w > 0.02f) { c.fillStyle(low ? "#ff7a58" : "#8fd6e0"); c.beginPath(); c.roundRect(78, 32, 160 * w, 13, std::min(6.f, 80 * w)); c.fill(); }
    if (S->thumpers || thumpers) { c.fillStyle(rgba(18, 10, 24, 0.55f)); c.beginPath(); c.roundRect(1106, 14, 152, 50, 25); c.fill(); c.globalAlpha(thumpers ? 1 : 0.35f); drawThumper(c, 3, 1138, 59, 0.43f, 0.25f, 0); c.globalAlpha(1); text(c, "×" + std::to_string(thumpers), 1162, 40, 22, "#fff3dc", Align::Left, 700); text(c, T("Down", "Runter"), 1194, 40, 15, "#cdb7a8", Align::Left, 600, 56); }
    // the verse as dots: their distance is the pause
    if (S->call && verse < 4) {
      const Verse& v = VERSES[verse]; float sum = 0; for (float p : v.p) sum += p; const float P = 118; float wd = sum * P, x = W / 2 - wd / 2; c.fillStyle(rgba(18, 10, 24, 0.55f)); c.beginPath(); c.roundRect(W / 2 - 230, 76, 460, 68, 22); c.fill(); text(c, v.name[!english], W / 2, 95, 19, "#ffe0b8", Align::Center, 600, 420);
      c.strokeStyle(rgba(255, 226, 140, 0.5f)); c.lineWidth(3); c.beginPath(); c.moveTo(x, 122); c.lineTo(x + wd, 122); c.stroke(); float a = x; for (int i = 0; i <= (int)v.p.size(); i++) { bool on = i <= beat, next = i == beat + 1; c.fillStyle(on ? "#ffd66e" : next ? "#fff8e8" : "#8a7466"); c.beginPath(); c.arc(a, 122, next ? 8.5f : 6.5f, 0, U::TAU); c.fill(); if (i < (int)v.p.size()) a += v.p[i] * P; }
      float run = 0; for (int i = 0; i < beat; i++) run += v.p[i]; float at = x + std::min(run + std::min(since, v.p[beat] * 1.15f), sum) * P; if (k > 0) { c.strokeStyle("#fff8e8"); c.lineWidth(2); c.beginPath(); c.moveTo(at, 109); c.lineTo(at, 135); c.stroke(); }
    }
  }
  void hint(Canvas& c) {
    std::string s; if (ph != GO) return;
    if (st == 0) { if (k < 2) s = T("Left or right arrow: one step.", "Pfeil links oder rechts: ein Schritt."); else if (k < 9 && sight) s = sight == 1 ? T("The red rings are the moments at which the listener expects your next step. They only flash up, so remember the gaps.", "Die roten Ringe sind die Augenblicke, in denen der Lauscher deinen nächsten Schritt erwartet. Sie blitzen nur auf, merk dir die Lücken.") : T("When the sand hums, the listener expects your next step. Go while it is silent.", "Summt der Sand, erwartet der Lauscher deinen nächsten Schritt. Geh, solange er still ist."); else if (k < 9) s = T("The red rings are the moments at which the listener expects your next step. Go while the wave is white.", "Die roten Ringe sind die Augenblicke, in denen der Lauscher deinen nächsten Schritt erwartet. Geh, solange die Welle weiß ist."); else if (k < 18) s = T("Every pause leaves a ring, and it fades from step to step. So keep changing: short, long, in between. It also notices habits.", "Jede Pause hinterlässt einen Ring, der mit jedem Schritt blasser wird. Wechsle also ab: kurz, lang, dazwischen. Gewohnheiten merkt er sich auch."); else if (k < 24) s = T("Do not wait for too long either. The water is running out.", "Trödle aber nicht. Das Wasser geht zur Neige."); }
    else if (st == 1 && k < 9) s = T("On the shining plates every step is loud. The thumper lures the listener away for eight paces: arrow down.", "Auf den glänzenden Platten ist jeder Schritt laut. Der Klopfer lockt den Lauscher für acht Schritte fort: Pfeil runter.");
    else if (st == 2 && k < 9) s = T("The goat hops after you, and its hooves leave a ring too. If you step before it jumps, you land together, and nobody hears it.", "Die Ziege hüpft dir nach, und auch ihre Hufe hinterlassen einen Ring. Gehst du, bevor sie springt, landet ihr zugleich, und keiner hört sie.");
    else if (st == 3 && k < 8) s = T("In the violet quicksand you sink as soon as you stand still. And do not dance.", "Im violetten Treibsand sinkst du ein, sobald du stehen bleibst. Und nicht tanzen.");
    else if (st == 4 && k < 9) s = T("During a gust the rings are gone, but you can hardly be heard. Remember the gaps, and walk boldly.", "In der Böe sind die Ringe weg, aber man hört dich kaum. Merk dir die Lücken, und geh beherzt.");
    else if (st == 5 && k < 11) s = T("The turquoise ring is your echo. Step at that very moment, and nobody hears you, whatever the red rings say.", "Der türkise Ring ist dein Echo. Tritt genau in diesem Moment, dann hört dich keiner, egal was die roten Ringe sagen.");
    else if (st == 7 && k < 12) s = sight == 2 ? T("Now it is the other way round: step when it hums.", "Jetzt ist es umgekehrt: Geh, wenn er summt.") : T("Now it is the other way round: step when the wave meets the golden ring.", "Jetzt ist es umgekehrt: Geh, wenn die Welle den goldenen Ring trifft.");
    if (s.empty()) return; c.fillStyle(rgba(18, 10, 24, 0.62f)); c.beginPath(); c.roundRect(250, 648, 780, 58, 14); c.fill(); box(c, s, 268, 650, 744, 54, 21, "#fff0d8", Align::Center, true, Family::Sans);
  }
  void rider(Canvas& c, int m) {                               // the end: it carries both of them away
    float up = U::clamp((phT - 0.5f) / 1.0f, 0, 1), z = 1.75f, wd = 450 * z, h1 = wd * 0.321f, x = STAND + 0.31f * wd - 26, y = FEET + 62, jump = U::clamp((phT - 1.0f) / 0.6f, 0, 1), e = jump * jump * (3 - 2 * jump); up = up * up * (3 - 2 * up);
    auto seat = [&](float u, float v) { return y - 0.80f * h1 + v * h1 + h1 * 0.075f * std::sin(t * 4.4f - u * 9) + (1 - up) * h1 * 0.62f; };
    drawMound(c, m, x, y, z, up, t); float gy = U::lerp(FEET - 14, seat(0.27f, 0.415f), e) - 70 * std::sin(jump * U::PI), gx = U::lerp(STAND + (goatPace - (k - 1)) * PACE, x - wd * 0.53f, e), wy = U::lerp(FEET, seat(0.49f, 0.215f), e) - 90 * std::sin(jump * U::PI);
    drawGoat(c, m, gx, gy, 0.82f, jump, 0, t, false); Pose p; p.foot = foot; p.shadow = false; p.wind = 0.12f * rideV; drawWalker(c, m, STAND, wy + 4, 0.94f, p, t);
  }
  bool layered() const override { return ph != RESULT; }
  uint32_t bands() const override {                            // what draw() may touch
    if (ph == INTRO || pause) return 0x3FFFF; uint32_t b = 0x3; if (S->call) b |= 0xC; if (ph == GO) b |= 0x30000;
    for (auto& f : floats) { int y0 = (int)((f.y - 30 * f.t - 18) / 40), y1 = (int)((f.y - 30 * f.t + 18) / 40); for (int i = std::max(0, y0); i <= std::min(17, y1); i++) b |= 1u << i; }
    return b;
  }
  void scene(Canvas& c) override {
    int m = S->mood; float sh = shake * 7; c.save(); c.translate(std::sin(t * 61) * sh, std::cos(t * 53) * sh * 0.7f); drawDesert(c, m, cam, t, gust);
    auto X = [&](float pace, float y = FEET) { return STAND + (pace - cam) * PACE * rowScale(y); };
    if (S->echo) for (auto e = echoes.begin(); e != echoes.end(); ++e) if (!echoes.count(e->first - 1) && std::fabs(e->first + 3 - cam) < 40) { drawRock(c, m, X(e->first + 1.5f, 486), 486, 0.52f, e->first); drawRock(c, m, X(e->first + 5.5f, 474), 474, 0.40f, e->first + 1); }   // the walls that answer
    auto mound = [&] { if ((ph == GO || ph == SAFE || ph == DRY) && (shownDanger > 0.03f || thumpT >= 0)) { float s = thumpT >= 0 ? 0.62f : shownDanger; drawMound(c, m, wormX + 60, wormY, U::lerp(0.45f, 1.12f, s), U::clamp((s - 0.28f) / 0.34f, 0, 1), t); } }; bool far = wormY < FEET - 34; if (far) mound();   // behind the rocks or in front of them
    if (cam < 20) drawRock(c, m, X(-3.6f, FEET - 30), FEET - 26, 0.96f, 3);
    for (int i = std::max(1, k - 12); i < k + 30; i++) if (rockAt(i)) drawRock(c, m, X(i + 3.9f, FEET - 30), FEET - 26, 1.1f, i / 24);
    for (int d : drums) if (std::fabs(d - cam) < 16) drawDrum(c, m, X(d), FEET + 3, 0.62f, t, d == k ? drumHit : 0);
    for (int d : sinks) if (std::fabs(d - cam) < 16) drawSink(c, m, X(d), FEET + 4, 0.66f, t);
    if (!far) mound();
    rings(c);
    if (thumpT >= 0) drawThumper(c, m, X(thumpAt), FEET - 4, 0.94f, U::clamp(thumpBeat * 2, 0, 1), t);
    for (int i = std::max(1, k - 9); i <= k && ph != RIDE; i++) { if (rockAt(i)) continue; c.fillStyle(rgba(40, 14, 24, 0.20f)); c.beginPath(); c.ellipse(X(i - 0.5f) + 4, FEET + (i % 2 ? 4 : -1), 9, 2.8f, 0, 0, U::TAU); c.fill(); }   // footprints
    if (ph == RIDE) rider(c, m); else {
      if (S->goat) drawGoat(c, m, X(goatPace, FEET - 14), FEET - 14, 0.92f, goatHop, goatDone || ph != GO ? 0 : U::clamp((since - goatAt + 0.22f) / 0.16f, 0, 1), t);
      if (ph == TAKEN) {
        float q = phT, rise = q < 0.25f ? 0 : q < 1.15f ? U::clamp((q - 0.25f) / 0.75f, 0, 1) : 1 - U::clamp((q - 1.65f) / 1.0f, 0, 1), bite = U::clamp((q - 1.0f) / 0.36f, 0, 1); rise = rise * rise * (3 - 2 * rise); Pose p; p.phase = std::fmod(t * 5, 1.f); p.foot = (int)(t * 5) % 2; p.fear = 1; p.shadow = q < 0.25f;
        auto him = [&](float throat) { c.save(); c.translate(STAND, std::min((float)FEET, FEET + 24 + throat + (bite < 0.12f ? U::lerp(92, 48, bite / 0.12f) : 48 + 115 * (bite - 0.12f)))); c.rotate(q > 0.4f ? 0.13f * std::sin(t * 17) : 0); drawWalker(c, m, 0, 0, 0.92f, p, t); c.restore(); };   // carried up in the funnel, still walking
        if (q > 0.25f) drawListener(c, m, STAND, FEET + 24, 0.95f, rise, bite, t, bite < 0.75f ? std::function<void(float)>(him) : std::function<void(float)>()); else him(999);
      } else { Pose p; p.phase = stride; p.foot = foot; p.fear = S->call ? 0 : shownDanger * 0.9f; p.wind = gust; p.sink = ph == DRY ? U::clamp(phT / 2, 0, 0.45f) : ph == GO && sinks.count(k) ? U::clamp((since - 0.5f) * 0.35f, 0, 0.5f) : 0; if (ph == SAFE && phT > 0.25f) p.shadow = false; drawWalker(c, m, STAND + (ph == SAFE ? 26 * U::clamp((phT - 0.25f) * 2, 0, 1) : 0), FEET - (ph == SAFE ? climb() : 0), 1, p, t); }
    }
    BLRgba32 dc = mix(MOODS[m].sand0, MOODS[m].light, 0.45f); for (auto& p : puffs) { c.fillStyle(rgba(dc.r(), dc.g(), dc.b(), 0.5f * (1 - p.t / p.life))); c.beginPath(); c.arc(p.x, p.y, p.r * (1 + p.t), 0, U::TAU); c.fill(); }
    drawNear(c, m, cam); drawGust(c, m, gust, t); c.restore();
    if (shownDanger > 0.5f && ph == GO && !S->call) { float a = (shownDanger - 0.5f) * 0.9f * (0.7f + 0.3f * std::sin(t * 7)); c.fillStyle(radial(W / 2, H / 2, 330, W / 2, H / 2, 780).stop(0, rgba(120, 10, 10, 0)).stop(1, rgba(120, 10, 10, a))); c.fillRect(0, 0, W, H); }
    if (ph == TAKEN && phT > 2.2f) { c.fillStyle(rgba(10, 4, 14, U::clamp((phT - 2.2f) / 0.8f, 0, 0.6f))); c.fillRect(0, 0, W, H); }
    if (ph == RIDE && phT > RIDE_T - 1) { c.fillStyle(rgba(255, 236, 200, U::clamp(phT - RIDE_T + 1, 0, 1))); c.fillRect(0, 0, W, H); }
    if (ph == INTRO && !S->call) { static const char* const early[5] = {"l_open", "l_open_f", "l_half", "l_half_f", "l_shut"}; int i = (int)(phT * 20); if (i < 5) sprite(early[i], m, (int)std::lround(452 * 0.95f * c.scale())); }   // ready before it is needed, one picture at a time
  }
  void draw(Canvas& c) override {                              // texts and buttons, over the scene
    if (ph == RESULT) { result(c); return; }
    for (auto& f : floats) { float a = std::min(1.f, (1.3f - f.t) * 2.5f); c.globalAlpha(a); c.font(700, 22, Family::Sans); float w = (float)c.measureText(f.s); c.fillStyle(rgba(18, 10, 24, 0.55f)); c.beginPath(); c.roundRect(f.x - w / 2 - 11, f.y - 30 * f.t - 16, w + 22, 32, 10); c.fill(); text(c, f.s, f.x, f.y - 30 * f.t, 22, f.color, Align::Center, 700); c.globalAlpha(1); }
    if (ph == GO || ph == SAFE || ph == DRY) { hud(c); hint(c); }
    if (ph == INTRO) { c.fillStyle(rgba(14, 6, 20, 0.45f)); c.fillRect(0, 0, W, H); label(c, S->name[!english], W / 2, 210, 74, "#fff0d6", Align::Center, 1100); box(c, S->text[!english], 290, 262, 700, 116, 32, "#ffe0b8", Align::Center, true, Family::Hand); if (sight) text(c, sight == 1 ? T("The rings only flash up. Remember where they were.", "Die Ringe blitzen nur kurz auf. Merk dir, wo sie waren.") : T("By ear: there are no rings, the sand only hums.", "Nach Gehör: Es gibt keine Ringe, der Sand summt nur."), W / 2, 402, 21, "#ffcf7a", Align::Center, 600, 1000); button(c, B_GO, 520, 632, 240, 60, T("SET OUT", "LOSGEHEN"), PRIMARY, true, 26); }
    if (pause) { c.fillStyle(rgba(14, 6, 20, 0.6f)); c.fillRect(0, 0, W, H); region(-3, 0, 0, W, H, false); label(c, T("The sand is still", "Der Sand ist still"), W / 2, 240, 58, "#fff0d6", Align::Center); button(c, B_CONT, 500, 320, 280, 58, T("CONTINUE", "WEITER"), PRIMARY, true, 24); button(c, B_MENU, 500, 392, 280, 54, T("GIVE UP", "AUFGEBEN"), QUIET, true, 22); }
  }
  void result(Canvas& c) {
    float a = U::clamp(phT * 2, 0, 1); bool last = S->call && safe; picture(c, last ? "end3" : safe ? "end1" : water <= 0 ? "end2" : "end0"); c.fillStyle(last ? rgba(255, 236, 200, 1 - U::clamp(phT, 0, 1)) : rgba(10, 4, 14, 0.6f * (1 - U::clamp(phT * 1.6f, 0, 1)))); c.fillRect(0, 0, W, H); if (last) a = U::clamp((phT - 1.5f) * 1.2f, 0, 1); c.globalAlpha(a);
    const float X0 = 692, PW = 566, CX = X0 + PW / 2; paper(c, X0, 48, PW, 624); char b[200]; auto comma = [&](std::string s) { if (!english) for (size_t i = 1; i < s.size(); i++) if (s[i] == '.' && std::isdigit((unsigned char)s[i - 1])) s[i] = ','; return s; };
    label(c, last ? T("It carries you", "Er trägt dich") : safe ? T("Across", "Drüben") : water <= 0 ? T("Thirsty", "Verdurstet") : T("Swallowed", "Verschluckt"), CX, 100, 56, safe ? "#3d6b5c" : RED, Align::Center, PW - 50);
    float e = mean(); int pct = (int)std::lround(e * 100); const char* who = last ? T("It was never hungry. It just wanted to hear the rest.", "Er war nie hungrig. Er wollte nur den Rest hören.") : !safe && water <= 0 ? T("Nobody heard you. Not even a waiter.", "Keiner hat dich gehört. Auch kein Kellner.") : flowers == 3 ? T("You walk as well as the desert mouse itself.", "Du gehst so gut wie die Wüstenmaus persönlich.") : e < 0.13f ? T("The desert takes you for the wind.", "Die Wüste hält dich für den Wind.") : e < 0.19f ? T("You walk like a nomad.", "Du gehst wie ein Nomade.") : e < 0.27f ? T("You walk like a guest with good manners.", "Du gehst wie ein Gast mit guten Manieren.") : e < 0.40f ? T("You walk like somebody who hums while walking.", "Du gehst wie jemand, der dabei summt.") : T("You walk like a clock.", "Du gehst wie ein Uhrwerk."); hand(c, who, CX, 148, 27, INK, Align::Center, PW - 50);
    // three petals and what they are for
    std::string want[3]; if (endless()) want[0] = T("24 paces", "24 Schritte"), want[1] = T("72 paces", "72 Schritte"), want[2] = T("144 paces", "144 Schritte"); else if (S->call) want[0] = T("called", "gerufen"), want[1] = T("6 mistakes at most", "höchstens 6 Fehler"), want[2] = T("2 mistakes at most", "höchstens 2 Fehler"); else want[0] = T("across", "angekommen"), want[1] = T("expected 20 % at most", "höchstens 20 % erwartet"), want[2] = T("a quarter of the water left", "ein Viertel Wasser übrig");
    bool got[3]; if (endless()) got[0] = k >= 24, got[1] = k >= 72, got[2] = k >= 144; else if (S->call) got[0] = safe, got[1] = safe && misses <= 6, got[2] = safe && misses <= 2; else got[0] = safe, got[1] = safe && e <= LIMIT, got[2] = safe && water >= full * SPARE;
    for (int i = 0; i < 3; i++) { float x = CX + (i - 1) * 180, pop = got[i] ? U::clamp((phT - (last ? 1.6f : 0.4f) - i * 0.25f) * 4, 0, 1) : 1; flower(c, x, 196, 22 * (got[i] ? U::backOut(pop) : 1), got[i]); text(c, want[i], x, 234, 15, got[i] ? INK : SOFT, Align::Center, 600, 172); }
    // every pause as a bar, red where it was expected
    float x0 = X0 + 34, w = PW - 68, y1 = 402, hh = 142; c.strokeStyle(rgba(42, 26, 36, 0.35f)); c.lineWidth(1.5f); c.beginPath(); c.moveTo(x0, y1); c.lineTo(x0 + w, y1); c.stroke(); int n = (int)marks.size(), from = std::max(0, n - 72), m = std::max(12, n - from); float bw = w / m;
    for (int i = from; i < n; i++) { float h = U::clamp(marks[i].pause / 1.9f, 0.03f, 1) * hh * U::clamp(phT * 3 - (i - from) * 0.03f, 0, 1), f = U::clamp(marks[i].heard * 1.5f, 0, 1); c.fillStyle(rgba((int)U::lerp(92, 200, f), (int)U::lerp(140, 58, f), (int)U::lerp(136, 38, f), 1)); c.fillRect(x0 + (i - from) * bw + bw * 0.14f, y1 - h, std::max(1.5f, bw * 0.72f), h); }
    text(c, S->call ? T("your pauses, red where you lost the beat", "deine Pausen, rot, wo du aus dem Takt kamst") : T("your pauses, red where the listener expected you", "deine Pausen, rot, wo der Lauscher dich erwartet hat"), CX, y1 + 18, 16, SOFT, Align::Center, 600, w);
    std::snprintf(b, sizeof b, T("%d paces, favourite pause %.2f s", "%d Schritte, Lieblingspause %.2f s"), k, favourite()); text(c, comma(b), CX, 456, 21, INK, Align::Center, 600, PW - 50);
    if (S->call) std::snprintf(b, sizeof b, !misses ? T("Not a single mistake", "Kein einziger Fehler") : misses == 1 ? T("One mistake", "Ein Fehler") : T("%d mistakes", "%d Fehler"), misses); else std::snprintf(b, sizeof b, T("It saw through you by %d percent", "Er hat dich zu %d Prozent durchschaut"), pct); label(c, b, CX, 500, 32, RED, Align::Center, PW - 44);
    if (record) text(c, endless() ? T("Your longest way so far", "Dein bisher längster Weg") : S->call ? T("Your best call so far", "Dein bisher bester Ruf") : T("Your most unpredictable crossing so far", "Deine bisher unberechenbarste Querung"), CX, 540, 18, "#3d6b5c", Align::Center, 700, PW - 50); else if (safe && st == 1 && phT > 0.5f) text(c, T("The open desert lies before you now.", "Die offene Wüste steht dir jetzt offen."), CX, 540, 18, "#3d6b5c", Align::Center, 700, PW - 50);
    bool next = safe && st < CROSSINGS - 1; button(c, B_AGAIN, next ? X0 + 20 : X0 + 42, 578, next ? 168 : 232, 56, T("AGAIN", "NOCH EINMAL"), next ? NORMAL : PRIMARY, true, next ? 19 : 23); if (next) button(c, B_NEXT, X0 + 199, 578, 168, 56, T("ONWARDS", "WEITER"), PRIMARY, true, 20); button(c, B_MENU, next ? X0 + 378 : X0 + 292, 578, next ? 168 : 232, 56, T("JOURNEY", "ZUR REISE"), NORMAL, true, next ? 20 : 23); c.globalAlpha(1);
  }
};
Walk* walk = nullptr;
}  // namespace
void pauseGame() { if (walk && Main::state == "walk" && walk->ph == GO && !walk->pause && !Test::autoplay) { walk->pause = true; focus(B_CONT); } }
void initWalk() {
  registerState("walk", walk = new Walk);
  Test::info = [] { char s[220]; auto& w = *walk; std::snprintf(s, sizeof s, "phase %d paces %d safe %d danger %.2f water %.2f expected %.2f misses %d petals %d real %.0f s", w.ph, w.k, w.safe, w.danger, w.water / w.full, w.mean(), w.misses, w.flowers, w.t); return std::string(s); };
}
}  // namespace OS
