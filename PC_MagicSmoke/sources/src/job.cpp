// MAGIC SMOKE: one order – read the slip, measure, tape, switch on
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace MS {
using namespace UI;
namespace Test { int level = 0, seed = 0; bool autoplay = false; std::function<std::string()> info; }

namespace {
enum Id { B_BOARD = 1, B_HINT, B_NEW, B_MENU, B_START, B_NEXT, B_CONT, B_YES };
enum Phase { SLIP, PLAY, POWER, RESULT, FAILED };
struct Puff { float x, y, vx, vy, r, t, life; int side; };
struct Tip { std::string s; std::vector<int> from, to; float t = 0; };

struct Job : State {
  Board b; View v; int level = 0; Phase ph = SLIP; float t = 0, clock = 0, phT = 0; bool pause = false, zone = false;
  std::vector<Puff> puffs; std::vector<float> pop; std::vector<float> wave; int burnt = 0, hints = 0, hover = -1; float shake = 0, probeT = 9; int probe = -1; float autoT = 0;
  Tip tip; bool taped = false, chorded = false, measured = false; int stars = 0;
  Day day; bool record = false; double before = 0;
  bool odds() const { return level >= 5; }
  bool daily() const { return level == 8; }
  int size() const { return daily() ? day.size : level - 5; }
  float total() const { return clock + burnt * 30 + hints * 15; }      // smoke and hints cost time
  // the clock of the day runs on when the board is started again
  void keepDay() { if (daily() && (ph == PLAY || ph == FAILED) && Store::getNum("dayDone", 0) != day.number) { Store::set("dayUsed", (double)total()); Store::set("dayUsedOn", (double)day.number); } }
  void score() {
    record = false; before = 0; double now = std::max(1.f, std::floor(total()));
    if (!odds()) { std::string k = "stars" + std::to_string(level); Store::set(k, std::max(Store::getNum(k, 0), (double)stars)); return; }
    if (daily()) {
      double last = Store::getNum("dayDone", 0); if (last == day.number) { before = Store::getNum("dayTime", 0); return; }
      Store::set("dayRow", last == day.number - 1 ? Store::getNum("dayRow", 0) + 1 : 1); Store::set("dayDone", (double)day.number); Store::set("dayTime", now); record = true; return;
    }
    std::string k = "best" + std::to_string(size()); before = Store::getNum(k, 0); if (before <= 0 || now < before) { Store::set(k, now); record = true; }
  }
  const Order* order() const { return odds() ? nullptr : &ORDERS[level]; }

  void fresh() {
    if (daily()) day = today();
    uint32_t seed = daily() ? (uint32_t)day.seed : Test::seed ? (uint32_t)Test::seed : (uint32_t)U::randi(1, 2000000);
    b.make(seed, odds() ? ODDS[size()] : ORDERS[level].size);
    v.place(b, odds() ? (int)(seed % 5) : ORDERS[level].colour, daily() ? day.name : odds() ? std::string(T("ODDS AND ENDS", "BASTELKISTE")) : std::string(ORDERS[level].device[!english]) + "  REV " + (char)('A' + seed % 6));
    pop.assign(b.parts.size(), 9); wave.assign(b.parts.size(), -1); puffs.clear(); burnt = hints = 0; clock = 0; hover = probe = -1; probeT = 9; tip = {}; taped = chorded = measured = false; stars = 0; phT = 0; record = false;
    if (daily() && Store::getNum("dayDone", 0) != day.number && Store::getNum("dayUsedOn", 0) == day.number) clock = (float)Store::getNum("dayUsed", 0);
  }
  void enter(const Arg& a) override { level = std::max(0, std::min(8, a.level)); t = 0; pause = false; fresh(); ph = odds() ? PLAY : SLIP; A::music("workshop"); I::clearHeld(); focus(B_START); }
  void smoke(float x, float y, int n, float big = 1) { for (int i = 0; i < n; i++) puffs.push_back({x, y, U::rand(-4, 4), -165 * big, U::rand(5, 7.5f) * big, -(i / 2) * 0.04f - U::rand(0, 0.02f), U::rand(2.8f, 3.6f), i % 2 ? -1 : 1}); }

  /* ---------- the work ---------- */
  void measure(int i) {
    Part& p = b.parts[i];
    if (p.state == UNKNOWN && p.mark) { A::sfx("deny", 0.5f); setTip(T("There is tape on it. Take it off first (right click).", "Da klebt Band drauf. Zieh es erst ab (Rechtsklick).")); return; }
    if (p.state == BURNT) return;
    if (p.state == MEASURED) { chord(i); return; }
    measured = true; tip = {}; probe = i; probeT = 0;
    std::vector<int> opened;
    if (!b.measure(i, &opened)) { burn(i); return; }
    float x = v.x(i), y = v.y(i);
    for (int k : opened) pop[k] = -std::hypot(v.x(k) - x, v.y(k) - y) / 900 - 0.08f;
    int n = b.neighbours(i); A::sfx(b.parts[i].kind == LED ? (n ? "led_bad" : "led_ok") : "beep" + std::to_string(std::min(n, 4)), 0.7f);
    if (opened.size() > 2) A::sfx("open", 0.45f);
    check();
  }
  void burn(int i) {
    burnt++; shake = 0.5f; smoke(v.x(i), v.y(i), 170); A::sfx("burn", 1); pop[i] = 0;
    if (burnt >= 3) { ph = FAILED; phT = 0; keepDay(); for (size_t k = 0; k < b.parts.size(); k++) if (b.parts[k].bad) smoke(v.x((int)k), v.y((int)k), 90); A::sfx("fail", 0.9f); return; }
    setTip(burnt == 1 ? T("There goes the smoke. That part was faulty. Two more spare parts.", "Da geht er hin, der Rauch. Das Teil war defekt. Noch zwei Ersatzteile.") : T("One spare part left. The next smoke is the last one.", "Noch ein Ersatzteil. Der nächste Rauch ist der letzte."));
    check();
  }
  void tape(int i) {
    Part& p = b.parts[i]; if (p.state != UNKNOWN) return;
    p.mark = !p.mark; taped |= p.mark; pop[i] = 0; tip = {}; A::sfx(p.mark ? "tape" : "untape", 0.7f);
  }
  // a number with enough tape around it: the rest is measured at once
  void chord(int i) {
    if (b.parts[i].kind == LED) return;
    int have = 0; std::vector<int> open; for (int k : b.seen(i)) { if (b.parts[k].state == BURNT || b.parts[k].mark) have++; else if (b.parts[k].state == UNKNOWN) open.push_back(k); }
    if (open.empty()) return;
    if (have != b.neighbours(i)) { A::sfx("deny", 0.4f); return; }
    chorded = true; for (int k : open) if (b.parts[k].state == UNKNOWN && ph == PLAY) measure(k);
  }
  void check() { if (ph == PLAY && b.done()) { ph = POWER; phT = 0; tip = {}; stars = 3 - burnt; powerOn(); } }
  void powerOn() {
    // the current runs from the first part through all traces
    std::vector<int> q{0}; std::fill(wave.begin(), wave.end(), -1.f); wave[0] = 0; for (size_t k = 0; k < q.size(); k++) for (int n : b.parts[q[k]].links) if (wave[n] < 0) { wave[n] = wave[q[k]] + 0.16f; q.push_back(n); }
    A::sfx("solder", 0.8f);
  }
  void setTip(const std::string& s) { tip = {}; tip.s = s; }
  void hint() {
    hints++; tip = {}; A::sfx("page", 0.7f);
    for (size_t i = 0; i < b.parts.size(); i++) if (b.parts[i].mark && !b.parts[i].bad) { tip.s = std::string(T("Have another look at ", "Schau noch einmal nach ")) + b.name((int)i) + T(": the tape does not belong there.", ": Da gehört kein Band hin."); tip.to = {(int)i}; return; }
    Step s = b.think(); auto names = [&](const std::vector<int>& q) { std::string o; for (size_t i = 0; i < q.size() && i < 4; i++) o += (i ? (i + 1 == q.size() ? T(" and ", " und ") : ", ") : "") + b.name(q[i]); if (q.size() > 4) o += " …"; return o; };
    tip.from = s.from; tip.to = s.safe; tip.to.insert(tip.to.end(), s.bad.begin(), s.bad.end());
    bool good = !s.safe.empty(); const std::vector<int>& w = good ? s.safe : s.bad; bool one = w.size() == 1;
    std::string end = names(w) + (good ? (one ? T(" is fine.", " ist heil.") : T(" are fine.", " sind heil.")) : (one ? T(" is faulty.", " ist defekt.") : T(" are faulty.", " sind defekt.")));
    if (s.level == 1 && s.from.empty()) tip.s = T("All faults have been found. The rest is fine.", "Alle Defekte sind gefunden. Der Rest ist heil.");
    else if (s.level == 1) tip.s = std::string(T("Look at ", "Sieh dir ")) + b.name(s.from[0]) + T(": ", " an: ") + end;
    else if (s.level == 2) tip.s = std::string(T("Compare ", "Vergleiche ")) + b.name(s.from[0]) + T(" with ", " mit ") + b.name(s.from[1]) + ": " + end;
    else if (s.level == 3) tip.s = std::string(T("Only all readings together tell, and the number of faults: ", "Das verraten nur alle Messungen zusammen und die Zahl der Defekte: ")) + end;
  }
  std::string note() const {
    if (!tip.s.empty()) return tip.s;
    if (level == 0) {
      if (!measured) return T("The first parts have been measured. A number tells how many of the directly connected parts are faulty. Point at a part to see its traces.", "Die ersten Teile sind schon gemessen. Die Zahl sagt, wie viele der direkt verbundenen Teile defekt sind. Zeig auf ein Teil, um seine Leitungen zu sehen.");
      if (!taped) return T("Left click measures. If you measure a faulty part, its smoke escapes. Right click puts red tape on a part that must be faulty.", "Linksklick misst. Triffst du ein defektes Teil, entweicht sein Rauch. Rechtsklick klebt rotes Band auf ein Teil, das defekt sein muss.");
      return T("The order is done when every good part has been measured. You never have to guess.", "Fertig ist der Auftrag, wenn alle heilen Teile gemessen sind. Raten musst du nie.");
    }
    if (level == 1 && !chorded) return T("Quicker: click on a number that has enough tape around it, and the rest is measured at once.", "Schneller geht es so: Klick auf eine Zahl, an der genug Band klebt. Der Rest wird auf einmal gemessen.");
    if (level == 2) return T("New: LEDs. They cannot count. Green: nothing faulty next to it. Red: at least one part is.", "Neu: Leuchtdioden. Sie können nicht zählen. Grün: daneben ist alles heil. Rot: mindestens ein Teil ist defekt.");
    if (level == 3) return T("New: diodes. They look in one direction only: their number counts just the part the arrow points at.", "Neu: Dioden. Sie schauen nur in eine Richtung: Ihre Zahl gilt nur für das Teil, auf das der Pfeil zeigt.");
    if (hover >= 0 && b.parts[hover].kind == LED) return T("An LED cannot count. Green: nothing faulty next to it. Red: at least one part is.", "Eine Leuchtdiode kann nicht zählen. Grün: daneben ist alles heil. Rot: mindestens ein Teil ist defekt.");
    if (hover >= 0 && b.parts[hover].kind == DIODE) return T("A diode looks in one direction only: its number counts just the part the arrow points at.", "Eine Diode schaut nur in eine Richtung: Ihre Zahl gilt nur für das Teil, auf das der Pfeil zeigt.");
    if (level == 7 || daily() || level == 6 || level == 5) return T("A number counts the faulty parts at the other ends of its traces. Left click measures, right click tapes, H gives a hint.", "Eine Zahl zählt die defekten Teile am anderen Ende ihrer Leitungen. Linksklick misst, Rechtsklick klebt Band, H gibt einen Tipp.");
    return T("Left click measures, right click tapes. The number of faults on the slip often helps at the end.", "Linksklick misst, Rechtsklick klebt Band. Am Ende hilft oft die Zahl der Defekte auf dem Zettel.");
  }

  int step(int i, int dx, int dy) const {
    float best = 1e9f; int bi = i;
    for (int k = 0; k < (int)b.parts.size(); k++) { float ox = v.x(k) - v.x(i), oy = v.y(k) - v.y(i), along = ox * dx + oy * dy, across = std::fabs(ox * dy + oy * dx); if (along > 20 && along + across * 2.2f < best) { best = along + across * 2.2f; bi = k; } }
    return bi;
  }
  void input(double) override {
    if (pause) { int c = clicked(); if (c == B_CONT || I::hit("back")) pause = false; else if (c == B_YES) { keepDay(); A::sfx("tick", 0.7f); Main::setState("title"); } return; }
    if (ph == POWER) { if (phT > 1 && (I::mouse.clicked || I::hit("confirm"))) phT = std::max(phT, 4.f); return; }
    if (ph == PLAY) {
      int c = clicked(false);
      if (I::hit("back") && !I::mouse.rclicked) { pause = true; keepDay(); return; }
      int dx = I::hit("right") - I::hit("left"), dy = I::hit("down") - I::hit("up");
      if (dx || dy) { I::lastDevice = "keyboard"; hover = hover < 0 ? 0 : step(hover, dx, dy); }
      bool keys = I::lastDevice == "keyboard"; if (!keys) hover = v.at(I::mouse.x, I::mouse.y);
      if (keys && hover >= 0) { if (I::hit("confirm")) { measure(hover); return; } if (I::keyHit({"KeyX", "KeyM"})) { tape(hover); return; } }
      if (c == B_BOARD && hover >= 0) measure(hover);
      if (I::mouse.rclicked && hover >= 0) tape(hover);
      if (c == B_HINT || I::keyHit({"KeyH"}) || I::pad.pressed.count(3)) hint();
      if (c == B_NEW || I::keyHit({"KeyN"})) { keepDay(); A::sfx("page", 0.7f); fresh(); }
      if (c == B_MENU) { keepDay(); A::sfx("tick", 0.7f); Main::setState("title"); }
      return;
    }
    int c = clicked(); if (I::hit("back")) c = B_MENU;
    if (ph == FAILED && phT < 1.5f) return;
    if (c == B_START) { A::sfx("page", 0.8f); ph = PLAY; phT = 0; }
    else if (c == B_NEW && daily() && ph == RESULT) { A::sfx("page", 0.8f); Main::setState("job", {"", "", 5 + day.size}); }
    else if (c == B_NEW) { A::sfx("page", 0.8f); fresh(); ph = PLAY; }
    else if (c == B_NEXT) { A::sfx("tick", 0.7f); if (level < 4) Main::setState("job", {"", "", level + 1}); else Main::setState("title"); }
    else if (c == B_MENU) { A::sfx("tick", 0.7f); Main::setState("title"); }
  }
  void update(double ddt) override {
    float dt = (float)ddt; t += dt; if (pause) return;
    phT += dt; probeT += dt; tip.t += dt; shake = std::max(0.f, shake - dt); if (ph == PLAY) clock += dt;
    for (auto& p : pop) p += dt;
    for (auto& p : puffs) { p.t += dt; if (p.t < 0) continue; float k = std::min(1.f, p.t * 0.7f); p.x += (p.vx + (p.side * std::sin(t * 1.4f - p.t * 4.2f) * 92 + std::sin(t * 0.9f + p.t * 1.7f) * 34) * k) * dt; p.y += p.vy * dt; p.vy *= 1 - 0.38f * dt; p.r += (4 + 6 * p.t) * dt; }
    puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& p) { return p.t > p.life; }), puffs.end());
    if (ph == PLAY) for (size_t i = 0; i < b.parts.size(); i++) if (b.parts[i].state == BURNT && pop[i] < 6 && U::rand() < dt * 9) smoke(v.x((int)i), v.y((int)i), 1, 0.6f);
    if (ph == POWER) {
      if (phT >= 1.3f && phT - dt < 1.3f) A::sfx("power", 0.8f);
      if (phT >= 3.2f && phT - dt < 3.2f && order()) A::sfx(std::string("d_") + order()->sound, 0.9f);
      if (phT > 4.2f) { ph = RESULT; phT = 0; focus(odds() ? B_NEW : B_NEXT); score(); }
    }
    if (Test::autoplay && ph == SLIP) ph = PLAY;
    if (Test::autoplay && ph == PLAY && (autoT -= dt) <= 0) { autoT = 0.5f; Step s = b.think(); for (int i : s.bad) if (!b.parts[i].mark) { tape(i); return; } if (!s.safe.empty()) measure(s.safe[0]); }
  }

  /* ---------- pictures ---------- */
  void sticker(Canvas& ctx, int i) {
    float q = pop[i]; if (q < 0) return; float k = q < 0.22f ? U::backOut(q / 0.22f) : 1, x = v.x(i), y = v.y(i), r = v.r(); const Part& p = b.parts[i]; int n = b.neighbours(i);
    if (ph == RESULT || (ph == POWER && phT - 1.3f > wave[i] && wave[i] >= 0)) n = 0;   // repaired: everything around is fine now
    if (p.kind == LED) {
      const float *c; static const float G[3] = {90, 230, 90}, R[3] = {255, 70, 48}; c = n ? R : G; float a = std::min(1.f, q * 5) * (0.88f + 0.12f * std::sin(t * 3 + i));
      ctx.fillStyle(radial(x, y, 0, x, y, r * 1.9f).stop(0, rgba(c[0], c[1], c[2], 0.65f * a)).stop(1, rgba(c[0], c[1], c[2], 0))); ctx.beginPath(); ctx.arc(x, y, r * 1.9f, 0, U::TAU); ctx.fill();
      ctx.fillStyle(radial(x - r * 0.15f, y - r * 0.18f, 0, x, y, r * 0.6f).stop(0, rgba(255, 255, 235, a)).stop(0.5, rgba(c[0], c[1], c[2], a)).stop(1, rgba(c[0] * 0.7f, c[1] * 0.7f, c[2] * 0.7f, a))); ctx.beginPath(); ctx.arc(x, y, r * 0.6f, 0, U::TAU); ctx.fill(); return;
    }
    int have = 0; for (int s : b.seen(i)) have += b.parts[s].state == BURNT || b.parts[s].mark; bool open = false; for (int s : b.seen(i)) open |= b.parts[s].state == UNKNOWN && !b.parts[s].mark;
    static const char* COL[] = {"#5a8f4e", "#1f63a8", "#2e8544", "#d06a14", "#b52a22", "#7a2f96", "#1c1c1c"};
    ctx.save(); ctx.translate(x, y); ctx.scale(k, k); float w = n ? r * 0.60f : r * 0.42f;
    ctx.globalAlpha(!open && n ? 0.80 : 1);
    ctx.fillStyle(rgba(0, 0, 0, 0.35f)); ctx.beginPath(); ctx.arc(1.5f, 2.5f, w, 0, U::TAU); ctx.fill();
    ctx.fillStyle(n ? "#fbf6e6" : "#dcebcf"); ctx.beginPath(); ctx.arc(0, 0, w, 0, U::TAU); ctx.fill();
    if (n && have > n) { ctx.strokeStyle(RED); ctx.lineWidth(3); ctx.stroke(); }
    if (n) label(ctx, std::to_string(n), 0, r * 0.03f, r * 0.94f, COL[std::min(n, 6)], Align::Center);
    else { ctx.strokeStyle(COL[0]); ctx.lineWidth(r * 0.12f); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.beginPath(); ctx.moveTo(-w * 0.45f, 0); ctx.lineTo(-w * 0.1f, w * 0.36f); ctx.lineTo(w * 0.48f, -w * 0.36f); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT); }
    ctx.restore(); ctx.globalAlpha(1);
  }
  void drawTape(Canvas& ctx, int i, bool fixed) {
    float x = v.x(i), y = v.y(i), r = v.r(), k = pop[i] < 0.16f && pop[i] >= 0 ? U::backOut(pop[i] / 0.16f) : 1; ctx.save(); ctx.translate(x, y); ctx.scale(k, k);
    if (fixed) { ctx.fillStyle("#dcebcf"); ctx.beginPath(); ctx.arc(0, 0, r * 0.52f, 0, U::TAU); ctx.fill(); label(ctx, T("NEW", "NEU"), 0, 1, r * 0.40f, "#3f7a34", Align::Center); ctx.restore(); return; }
    for (int s = -1; s <= 1; s += 2) { ctx.save(); ctx.rotate(s * U::PI / 4 + 0.05f * ((i * 7) % 5 - 2)); ctx.fillStyle(rgba(0, 0, 0, 0.28f)); ctx.fillRect(-r * 0.98f + 1.5f, -r * 0.19f + 2.5f, r * 1.96f, r * 0.38f); ctx.fillStyle(s < 0 ? "#b92f22" : "#d23c2c"); ctx.fillRect(-r * 0.98f, -r * 0.19f, r * 1.96f, r * 0.38f); ctx.fillStyle(rgba(255, 255, 255, 0.15f)); ctx.fillRect(-r * 0.98f, -r * 0.15f, r * 1.96f, r * 0.08f); ctx.restore(); }
    ctx.restore();
  }
  void drawBoard(Canvas& ctx) {
    region(B_BOARD, v.bx, v.by, v.bw, v.bh, ph == PLAY && !pause);
    if (shake > 0) { ctx.save(); ctx.translate(std::sin(t * 71) * shake * 9, std::cos(t * 57) * shake * 6); }
    // the traces of the part under the pointer, and of a hint
    auto lit = [&](int i, BLRgba32 c, float w) { ctx.beginPath(); for (int k : b.seen(i)) v.trace(ctx, i, k); ctx.strokeStyle(c); ctx.lineWidth(w); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT); };
    auto ring = [&](int i, BLRgba32 c, float w, float q = 1.12f) { ctx.beginPath(); ctx.arc(v.x(i), v.y(i), v.r() * q, 0, U::TAU); ctx.strokeStyle(c); ctx.lineWidth(w); ctx.stroke(); };
    bool act = ph == PLAY && !pause && hover >= 0;
    float hp = 0.65f + 0.35f * std::sin(tip.t * 5);
    for (int i : tip.from) lit(i, rgba(120, 214, 255, 0.55f * hp), 6);
    if (act) { lit(hover, rgba(255, 226, 120, 0.35f), 13); lit(hover, rgba(255, 234, 150, 0.95f), 5); for (int k : b.seen(hover)) ring(k, rgba(255, 226, 120, 0.9f), 2.5f, 1.22f); ring(hover, rgba(255, 250, 225, 1), 3, 1.22f); }
    if (ph == POWER || ph == RESULT) {                         // the current
      float q = ph == RESULT ? 99 : phT - 1.3f; for (size_t i = 0; i < b.parts.size(); i++) for (int k : b.parts[i].links) if (k > (int)i) { float d = q - std::max(wave[i], wave[k]); if (d < 0) continue; float a = d < 0.3f ? 1 : 0.55f + 0.2f * std::sin(t * 4 - (wave[i] + wave[k]) * 7); ctx.beginPath(); v.trace(ctx, (int)i, k); ctx.strokeStyle(rgba(255, 208, 92, a * 0.30f)); ctx.lineWidth(13); ctx.stroke(); ctx.strokeStyle(rgba(255, 238, 170, a)); ctx.lineWidth(4); ctx.stroke(); }
    }
    for (size_t i = 0; i < b.parts.size(); i++) {
      const Part& p = b.parts[i]; float x = v.x((int)i), y = v.y((int)i), r = v.r(); bool show = ph == FAILED && p.bad && p.state != BURNT;
      if (p.state == MEASURED) sticker(ctx, (int)i);
      if ((ph == POWER || ph == RESULT) && p.bad) { float q = phT; if (ph == RESULT || q > 0.15f + 0.09f * (i % 12)) { drawTape(ctx, (int)i, true); if (p.kind == LED) continue; } else if (p.mark) drawTape(ctx, (int)i, false); continue; }
      if (p.state == BURNT || show) {
        ctx.fillStyle(radial(x, y, 0, x, y, r * 1.5f).stop(0, rgba(10, 8, 6, 0.80f)).stop(0.5, rgba(18, 13, 9, 0.66f)).stop(1, rgba(20, 15, 10, 0))); ctx.beginPath(); ctx.arc(x, y, r * 1.5f, 0, U::TAU); ctx.fill();
        ctx.beginPath(); ctx.moveTo(x - r * 0.30f, y - r * 0.52f); ctx.lineTo(x + r * 0.06f, y - r * 0.16f); ctx.lineTo(x - r * 0.14f, y + r * 0.10f); ctx.lineTo(x + r * 0.26f, y + r * 0.54f); ctx.strokeStyle(rgba(0, 0, 0, 0.9f)); ctx.lineWidth(r * 0.13f); ctx.stroke();
        float g = std::max(0.f, 1 - pop[i] / 6); if (p.state == BURNT && g > 0) { ctx.strokeStyle(rgba(255, 140, 40, g)); ctx.lineWidth(r * 0.06f); ctx.stroke(); }
        if (p.state == BURNT && g > 0) { ctx.fillStyle(radial(x, y, 0, x, y, r * 0.6f).stop(0, rgba(255, 150, 40, g)).stop(1, rgba(200, 40, 0, 0))); ctx.beginPath(); ctx.arc(x, y, r * 0.6f, 0, U::TAU); ctx.fill(); }
      } else if (p.mark) drawTape(ctx, (int)i, false);
    }
    for (int i : tip.from) ring(i, rgba(120, 214, 255, hp), 3.5f, 1.25f);
    for (int i : tip.to) ring(i, rgba(255, 170, 60, hp), 4, 1.3f);
    if (probeT < 0.45f && probe >= 0) {                        // the two tips of the meter
      float q = probeT < 0.12f ? 1 - probeT / 0.12f : probeT > 0.3f ? (probeT - 0.3f) / 0.15f : 0, x = v.x(probe), y = v.y(probe); ctx.globalAlpha(1 - q);
      for (int s = 0; s < 2; s++) { float dx = s ? 0.55f : 0.30f, dy = -0.8f, px = x + (s ? 12 : -10) + dx * q * 40, py = y + dy * q * 40; ctx.strokeStyle("#d8dcdc"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px + dx * 26, py + dy * 26); ctx.stroke(); ctx.strokeStyle(s ? "#c03024" : "#26282a"); ctx.lineWidth(9); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.beginPath(); ctx.moveTo(px + dx * 26, py + dy * 26); ctx.lineTo(px + dx * 110, py + dy * 110); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT); }
      ctx.globalAlpha(1);
    }
    if (shake > 0) ctx.restore();
    for (auto& p : puffs) if (p.t > 0) { float q = 1 - p.t / p.life, a = std::min(1.f, p.t * 6) * q * std::sqrt(q) * 0.55f; ctx.fillStyle(radial(p.x, p.y, 0, p.x, p.y, p.r).stop(0, rgba(214, 228, 240, a)).stop(0.6, rgba(180, 200, 220, a * 0.55f)).stop(1, rgba(170, 195, 220, 0))); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); }
  }
  void drawSlip(Canvas& ctx) {
    const Order* o = order(); float y = 30; paper(ctx, 16, 16, 300, o ? 446 : 408, PAPER, -0.008f);
    if (o) { picture(ctx, o->pic, 28, y, 276, 182); y += 182; label(ctx, o->device[!english], 32, y + 24, 25, INK, Align::Left, 268); hand(ctx, o->who, 32, y + 50, 21, SOFT, Align::Left, 268); box(ctx, std::string(english ? "“" : "„") + o->quote[!english] + (english ? "”" : "“"), 32, y + 66, 268, 66, 20, INK, Align::Left, false, Family::Hand); y += 142; }
    else if (daily()) { label(ctx, T("Board of the day", "Platine des Tages"), 32, y + 24, 25, INK, Align::Left, 268); hand(ctx, day.name, 32, y + 50, 21, SOFT, Align::Left, 268); box(ctx, T("Today everybody has the same board on the bench. The clock counts until it is solved.", "Heute liegt bei allen dieselbe Platine auf der Werkbank. Die Uhr zählt, bis sie gelöst ist."), 32, y + 68, 268, 100, 20, INK, Align::Left, false, Family::Hand); y += 180; }
    else { label(ctx, T("Odds and ends", "Bastelkiste"), 32, y + 24, 25, INK, Align::Left, 268); box(ctx, T("No name, no device, no idea what it once was. But it should work again.", "Kein Name, kein Gerät, keine Ahnung, was das mal war. Aber es soll wieder gehen."), 32, y + 50, 268, 110, 21, SOFT, Align::Left, false, Family::Hand); y += 180; }
    ctx.strokeStyle(rgba(43, 42, 38, 0.35f)); ctx.lineWidth(1.2); ctx.beginPath(); ctx.moveTo(32, y); ctx.lineTo(300, y); ctx.stroke();
    text(ctx, T("Faulty parts", "Defekte Teile"), 32, y + 24, 20, INK, Align::Left, 600, 170); label(ctx, std::to_string(b.total), 300, y + 24, 26, RED, Align::Right);
    text(ctx, T("found or taped", "gefunden oder beklebt"), 32, y + 50, 18, SOFT, Align::Left, 500, 200); label(ctx, std::to_string(b.known()), 300, y + 50, 21, b.known() > b.total ? RED : SOFT, Align::Right);
    text(ctx, T("Spare parts", "Ersatzteile"), 32, y + 80, 20, INK, Align::Left, 600, 150);
    for (int i = 0; i < 3; i++) { float x = 198 + i * 37; bool have = i < 3 - burnt; ctx.beginPath(); ctx.roundRect(x, y + 70, 28, 20, 4); ctx.fillStyle(have ? css("#2f3338") : rgba(43, 42, 38, 0.13f)); ctx.fill(); if (have) { ctx.strokeStyle("#8d9698"); ctx.lineWidth(2); ctx.beginPath(); for (int k = 0; k < 3; k++) { ctx.moveTo(x + 6 + k * 8, y + 70); ctx.lineTo(x + 6 + k * 8, y + 66); ctx.moveTo(x + 6 + k * 8, y + 90); ctx.lineTo(x + 6 + k * 8, y + 94); } ctx.stroke(); } else { ctx.strokeStyle(RED); ctx.lineWidth(2.5); ctx.beginPath(); ctx.moveTo(x + 3, y + 69); ctx.lineTo(x + 25, y + 91); ctx.moveTo(x + 25, y + 69); ctx.lineTo(x + 3, y + 91); ctx.stroke(); } }
    if (odds()) {
      text(ctx, T("Time", "Zeit"), 32, y + 118, 20, INK, Align::Left, 600, 150); label(ctx, clockText(total()), 300, y + 118, 23, INK, Align::Right);
      double best = daily() ? (Store::getNum("dayDone", 0) == day.number ? Store::getNum("dayTime", 0) : 0) : Store::getNum("best" + std::to_string(size()), 0);
      text(ctx, daily() ? T("your time today", "deine Zeit heute") : T("best time", "Bestzeit"), 32, y + 144, 18, SOFT, Align::Left, 500, 170); label(ctx, best > 0 ? clockText((float)best) : "–", 300, y + 144, 19, SOFT, Align::Right);
      text(ctx, T("smoke +0:30, hint +0:15", "Rauch +0:30, Tipp +0:15"), 32, y + 170, 16, SOFT, Align::Left, 500, 268);
    }
  }
  static std::string price(int whole, int cents) { char s[32]; std::snprintf(s, sizeof s, T("€ %d.%02d", "%d,%02d €"), whole, cents); return s; }
  void drawStars(Canvas& ctx, float x, float y, float r) { for (int i = 0; i < 3; i++) { float q = U::clamp(phT * 2.5f - i * 0.8f, 0, 1), k = U::backOut(q); starShape(ctx, x + (i - 1) * r * 2.4f, y, r); ctx.strokeStyle(rgba(109, 101, 82, 0.6f)); ctx.lineWidth(2); ctx.stroke(); if (i < stars && q > 0) { starShape(ctx, x + (i - 1) * r * 2.4f, y, r * k); ctx.fillStyle(ORANGE); ctx.fill(); } } }
  void draw(Canvas& ctx) override {
    v.draw(ctx); drawBoard(ctx); drawSlip(ctx);
    if (ph == PLAY || ph == POWER) {
      paper(ctx, 338, 14, 600, 56, tip.from.empty() && tip.to.empty() ? "#f2d978" : "#bfe3ef", 0.002f);
      box(ctx, ph == POWER ? (phT < 1.3f ? T("New parts in ...", "Neue Teile rein ...") : T("... and power on!", "... und Strom drauf!")) : note(), 350, 17, 576, 50, 19, INK, Align::Left, true, Family::Hand);
      bool on = ph == PLAY && !pause; button(ctx, B_HINT, 952, 18, 100, 44, T("HINT", "TIPP"), QUIET, on, 18); button(ctx, B_NEW, 1058, 18, 100, 44, daily() ? T("AGAIN", "VON VORN") : T("NEW", "NEU"), QUIET, on, daily() ? 16 : 18); button(ctx, B_MENU, 1164, 18, 100, 44, T("MENU", "MENÜ"), QUIET, on, 18);
    }
    if (ph == SLIP || ph == RESULT || ph == FAILED || pause) { float a = pause ? 1 : ph == FAILED ? U::clamp(phT - 1.2f, 0, 1) : U::clamp(phT * 3, 0, 1); if (a <= 0) return; ctx.fillStyle(rgba(6, 20, 25, 0.62f * a)); ctx.fillRect(0, 0, W, H); region(-3, 0, 0, W, H, false); ctx.globalAlpha(a); }
    if (pause) {
      paper(ctx, 440, 230, 400, 250); label(ctx, T("COFFEE BREAK", "KAFFEEPAUSE"), 640, 280, 32, INK, Align::Center, 360); button(ctx, B_CONT, 490, 322, 300, 52, T("BACK TO WORK", "WEITER"), PRIMARY, true, 21); button(ctx, B_YES, 490, 392, 300, 52, T("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 21);
    } else if (ph == SLIP) {
      const Order& o = *order(); paper(ctx, 330, 110, 620, 480, PAPER, -0.006f); label(ctx, std::string(T("ORDER No. ", "AUFTRAG Nr. ")) + std::to_string(level + 1), 366, 150, 20, SOFT);
      picture(ctx, o.pic, 366, 176, 262, 196); label(ctx, o.device[!english], 654, 200, 32, INK, Align::Left, 270); hand(ctx, o.who, 654, 236, 24, SOFT, Align::Left, 270); box(ctx, std::string(english ? "“" : "„") + o.quote[!english] + (english ? "”" : "“"), 654, 262, 264, 112, 25, INK, Align::Left, false, Family::Hand);
      char s[160]; std::snprintf(s, sizeof s, T("%d of %d parts on this board are faulty. Find them without letting their smoke out.", "%d von %d Teilen auf dieser Platine sind defekt. Finde sie, ohne ihren Rauch herauszulassen."), b.total, (int)b.parts.size()); box(ctx, s, 366, 396, 548, 64, 22, INK, Align::Left, true);
      button(ctx, B_START, 500, 484, 280, 62, T("TO THE BENCH", "AN DIE WERKBANK"), PRIMARY, true, 23);
    } else if (ph == RESULT) {
      paper(ctx, 330, 74, 620, 572, PAPER, 0.004f); label(ctx, T("REPAIRED", "REPARIERT"), 640, 118, 40, "#3f7a34", Align::Center);
      if (order()) { picture(ctx, order()->pic, 366, 156, 220, 165); hand(ctx, order()->who, 608, 172, 23, SOFT, Align::Left, 310); box(ctx, std::string(english ? "“" : "„") + order()->thanks[!english] + (english ? "”" : "“"), 608, 192, 312, 128, 25, INK, Align::Left, false, Family::Hand); }
      else box(ctx, T("It hums, it blinks, it is warm. Nobody knows what it does, but it does it very well.", "Es brummt, es blinkt, es ist warm. Keiner weiß, was es tut, aber es tut es sehr gut."), 400, 150, 480, 96, 25, INK, Align::Center, true, Family::Hand);
      if (odds()) {
        std::string s = record ? (daily() ? std::string(T("today's board solved", "Platine des Tages gelöst")) : std::string(T("new best time!", "neue Bestzeit!"))) : daily() ? T("counted today: ", "gewertet heute: ") + clockText((float)before) : T("best time: ", "Bestzeit: ") + clockText((float)before);
        int row = (int)Store::getNum("dayRow", 0); if (daily() && record && row > 1) s += T(", day ", ", Tag ") + std::to_string(row) + T(" in a row", " in Folge");
        label(ctx, clockText(total()), 640, 272, 38, INK, Align::Center); text(ctx, s, 640, 306, 19, record ? "#3f7a34" : SOFT, Align::Center, 600, 520);
      }
      drawStars(ctx, 640, 362, 24);
      float y = 408; auto row = [&](const std::string& n, const std::string& p) { text(ctx, n, 382, y, 19, INK, Align::Left, 500, 400); text(ctx, p, 898, y, 19, INK, Align::Right, 600); y += 27; };
      row(std::string(T("Working time ", "Arbeitszeit ")) + clockText(clock), price(12 + (int)clock / 20, 0));
      row(std::string(T("New parts ×", "Neue Teile ×")) + std::to_string(b.total), price(b.total, 50));
      row(burnt ? std::string(T("Smoke, refilled ×", "Rauch, nachgefüllt ×")) + std::to_string(burnt) : T("Smoke, original and complete", "Rauch, original und vollständig"), burnt ? price(burnt * 7, 20) : std::string(T("free", "gratis")));
      row(hints ? std::string(T("Looked it up in the manual ×", "Im Handbuch nachgesehen ×")) + std::to_string(hints) : T("Everything out of my own head", "Alles aus dem Kopf gewusst"), hints ? T("not mentioned", "verschwiegen") : T("priceless", "unbezahlbar"));
      bool more = level < 4; button(ctx, B_NEXT, 366, 548, 268, 60, odds() || !more ? T("MAIN MENU", "HAUPTMENÜ") : T("NEXT ORDER", "NÄCHSTER AUFTRAG"), odds() ? NORMAL : PRIMARY, true, 21); button(ctx, B_NEW, 648, 548, 268, 60, daily() ? T("ODDS AND ENDS", "BASTELKISTE") : T("NEW BOARD", "NEUE PLATINE"), odds() ? PRIMARY : NORMAL, true, 21);
    } else if (ph == FAILED) {
      paper(ctx, 380, 190, 520, 340); label(ctx, T("THE SMOKE IS OUT", "DER RAUCH IST RAUS"), 640, 240, 36, RED, Align::Center, 470);
      if (daily()) box(ctx, T("Luckily somebody kept the smoke in a jar. It can be filled in again, but the clock keeps running.", "Zum Glück hat jemand den Rauch im Marmeladenglas aufgefangen. Er lässt sich wieder einfüllen, aber die Uhr läuft weiter."), 420, 274, 440, 130, 23, INK, Align::Center, true, Family::Hand);
      else box(ctx, T("Without magic smoke nothing works. Science cannot explain it, but everybody has seen it. There is another board in the drawer.", "Ohne magischen Rauch geht nichts. Die Wissenschaft kann es nicht erklären, aber jeder hat es schon gesehen. In der Schublade liegt noch eine Platine."), 420, 274, 440, 130, 23, INK, Align::Center, true, Family::Hand);
      button(ctx, B_NEW, 410, 432, 224, 58, daily() ? T("TRY AGAIN", "NOCH EINMAL") : T("NEW BOARD", "NEUE PLATINE"), PRIMARY, true, 21); button(ctx, B_MENU, 648, 432, 224, 58, T("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 21);
    }
    ctx.globalAlpha(1);
  }
};
Job* job = nullptr;
}  // namespace
void pauseGame() {}
void initJob() {
  registerState("job", job = new Job);
  Test::info = [] { char s[120]; int m = 0; for (auto& p : job->b.parts) m += p.state == MEASURED; std::snprintf(s, sizeof s, "phase %d parts %d measured %d faults %d known %d burnt %d hints %d", job->ph, (int)job->b.parts.size(), m, job->b.total, job->b.known(), job->burnt, job->hints); return std::string(s); };
}
}  // namespace MS
