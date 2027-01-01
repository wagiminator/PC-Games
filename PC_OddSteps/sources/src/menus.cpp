// ODD STEPS: title and options
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace OS {
using namespace UI;
namespace {
// the title picture with a little life in it: rings that run from the walker's feet, never at the same distance, and sand in the wind
void back(Canvas& c, float t, float dim) {
  picture(c, "title"); const float X = 1032, Y = 536; float at = 0; for (int i = 0; at < t; i++) { float age = t - at; at += 0.7f + 2.6f * (float)U::hash(i, 5); if (age > 4) continue; float r = 12 + age * 46, a = 0.5f * (1 - age / 4); c.strokeStyle(rgba(255, 240, 220, a)); c.lineWidth(2.2f); c.save(); c.translate(X, Y); c.rotate(-0.13f); c.beginPath(); c.ellipse(0, 0, r, r * 0.17f, 0, 0, U::TAU); c.stroke(); c.restore(); }
  for (int i = 0; i < 46; i++) { float s = 0.5f + (float)U::hash(i, 11), x = std::fmod((float)U::hash(i, 12) * 1400 - t * 46 * s + 140000, 1400.f) - 60, y = 380 + 320 * (float)U::hash(i, 13) + 9 * std::sin(t * s + i); c.fillStyle(rgba(255, 228, 196, (0.10f + 0.35f * (float)U::hash(i, 14)) * (0.6f + 0.4f * std::sin(t * 2 * s + i)))); c.beginPath(); c.arc(x, y, 0.7f + 1.1f * (float)U::hash(i, 15), 0, U::TAU); c.fill(); }
  if (dim > 0) { c.fillStyle(rgba(14, 6, 20, dim)); c.fillRect(0, 0, W, H); }
}
enum { B_BACK = 1, PLAY = 10 };
std::string setting(bool rings) { return rings ? (sight == 2 ? T("Rings: none, by ear", "Ringe: keine, nach Gehör") : sight == 1 ? T("Rings: only flashing", "Ringe: blitzen nur auf") : T("Rings: always", "Ringe: immer")) : ease == 0 ? T("Difficulty: easy", "Schwierigkeit: leicht") : ease == 1 ? T("Difficulty: normal", "Schwierigkeit: normal") : T("Difficulty: hard", "Schwierigkeit: schwer"); }
int nextStage() { for (int i = 0; i < CROSSINGS; i++) if (!done(i)) return i; return DAILY; }

struct Title : State {
  float t = 0; enum { GO = 1, HELP, OPT, QUIT };
  void enter(const Arg&) override { A::music("listening_sand", 0.55f); focus(GO); }
  void update(double dt) override { t += (float)dt; A::loop("wind", 0.35f); }
  void input(double) override { int c = clicked(); if (c < 0) return; A::sfx("tick", 0.7f); if (c == GO) Main::setState("journey"); else if (c == HELP) Main::setState("help"); else if (c == OPT) Main::setState("options"); else if (c == QUIT) Main::quit(); }
  void draw(Canvas& c) override {
    back(c, t, 0); c.fillStyle(linear(0, 0, 640, 0).stop(0, rgba(10, 8, 28, 0.50f)).stop(0.7, rgba(10, 8, 28, 0.20f)).stop(1, rgba(10, 8, 28, 0))); c.fillRect(0, 0, 640, H);
    // no letter keeps in step
    const char* rows[2] = {"ODD", "STEPS"}; int n = 0; for (int r = 0; r < 2; r++) { float x = 70; for (const char* p = rows[r]; *p; p++, n++) { std::string l(1, *p); c.font(400, 122, Family::Display); float w = (float)c.measureText(l), up = 7 * ((float)U::hash(n, 31) - 0.5f), beat = 2.3f + 3.1f * (float)U::hash(n, 32), q = std::fmod(t + 5 * (float)U::hash(n, 33), beat), hop = q < 0.3f ? 13 * std::sin(q / 0.3f * U::PI) : 0; c.save(); c.translate(x + w / 2, 136 + r * 118 + up - hop); c.rotate(0.07f * ((float)U::hash(n, 34) - 0.5f)); label(c, l, 0, 0, 122, "#fff0d6", Align::Center); c.restore(); x += w + 5; } }
    hand(c, T("Walk as if nobody were walking.", "Geh so, als ginge niemand."), 74, 330, 34, "#ffcf9a", Align::Left, 560);
    int sum = 0; for (int i = 0; i < CROSSINGS; i++) sum += petals(i);
    button(c, GO, 72, 384, 330, 66, done(0) ? T("CONTINUE", "WEITERGEHEN") : T("SET OUT", "LOSGEHEN"), PRIMARY, true, 28); if (sum) { flower(c, 436, 417, 17, true); text(c, std::to_string(sum) + T(" of ", " von ") + std::to_string(3 * CROSSINGS), 464, 418, 20, "#ffe0b8", Align::Left, 600, 160); }
    button(c, HELP, 72, 466, 330, 50, T("How to walk", "Wie man geht"), NORMAL, true, 22); button(c, OPT, 72, 530, 160, 46, T("Options", "Optionen"), QUIET, true, 20); button(c, QUIT, 242, 530, 160, 46, T("Quit", "Beenden"), QUIET, true, 20);
    text(c, "CC-BY-SA 3.0   wagiminator.github.io   Version " OS_VERSION, 74, 690, 14, "#b7a3ae", Align::Left, 500);
  }
};
// the way across the desert: eight crossings, and two that never end
struct Journey : State {
  float t = 0; enum { EAR = 2, EASY = 3 };
  void enter(const Arg&) override { t = 0; A::music("listening_sand", 0.55f); int n = nextStage(); focus(PLAY + (n == DAILY && !opened(DAILY) ? 0 : n)); }
  void update(double dt) override { t += (float)dt; A::loop("wind", 0.35f); }
  void input(double) override {
    if (I::hit("back")) { A::sfx("tick", 0.7f); Main::setState("title"); return; } int c = clicked(); if (c < 0) return; A::sfx("tick", 0.7f);
    if (c >= PLAY) { chosen = c - PLAY; Main::setState("walk"); } else if (c == B_BACK) Main::setState("title"); else if (c == EAR) { sight = (sight + 1) % 3; Store::set("sight", (double)sight); } else if (c == EASY) { ease = (ease + 1) % 3; Store::set("ease", (double)ease); }
  }
  void card(Canvas& c, int i, float x, float y, float w, float h) {
    const Stage& s = stageOf(i); bool on = opened(i), hot = on && hovered() == PLAY + i, next = i == nextStage(); region(PLAY + i, x, y, w, h, on); if (hot) y -= 3;
    c.fillStyle(rgba(0, 0, 0, 0.35f)); c.beginPath(); c.roundRect(x + 2, y + 6, w, h, 10); c.fill(); thumb(c, s.mood, x, y, w, h);
    c.fillStyle(linear(0, y + h * 0.30f, 0, y + h).stop(0, rgba(14, 6, 20, 0)).stop(0.55, rgba(14, 6, 20, 0.62f)).stop(1, rgba(14, 6, 20, 0.86f))); c.fillRect(x, y, w, h); if (!on) { c.fillStyle(rgba(20, 12, 26, 0.66f)); c.fillRect(x, y, w, h); }
    c.strokeStyle(hot ? "#ffd9a0" : next ? ORANGE : "#6a5260"); c.lineWidth(hot || next ? 3 : 1.5f); c.beginPath(); c.roundRect(x, y, w, h, 3); c.stroke();
    if (i < CROSSINGS) { c.fillStyle(rgba(14, 6, 20, 0.55f)); c.beginPath(); c.arc(x + 23, y + 23, 15, 0, U::TAU); c.fill(); text(c, std::to_string(i + 1), x + 23, y + 24, 19, "#ffe0b8", Align::Center, 700); }
    label(c, s.name[!english], x + 14, y + h - 44, 30, on ? "#fff0d6" : "#a08c98", Align::Left, w - 28); double b = best(i); std::string l = !on ? (i == OPEN ? T("after Booming Sand", "nach „Dröhnender Sand“") : i == DAILY ? T("after The Goat", "nach „Die Ziege“") : T("closed", "verschlossen")) : b <= 0 ? (i == DAILY ? T("new today", "heute neu") : "") : i == OPEN ? U::fmt(b) + T(" paces", " Schritte") : (i == 7 ? "" : std::string(T("unpredictable: ", "unberechenbar: "))) + U::fmt(b) + " %"; text(c, l, x + 14, y + h - 17, 16, on ? "#ffdcae" : "#a08c98", Align::Left, 600, w - 28);
    if (on) { c.fillStyle(rgba(14, 6, 20, 0.50f)); c.beginPath(); c.roundRect(x + w - 97, y + 8, 90, 32, 16); c.fill(); } if (on) for (int k = 0; k < 3; k++) flower(c, x + w - 22 - (2 - k) * 28, y + 24, 11.5f, k < petals(i));
  }
  void draw(Canvas& c) override {
    back(c, t, 0.62f); label(c, T("The Journey", "Die Reise"), 48, 50, 48, "#fff0d6"); button(c, EASY, 530, 26, 300, 46, setting(false), QUIET, true, 20); button(c, EAR, 842, 26, 300, 46, setting(true), QUIET, true, 20); button(c, B_BACK, 1154, 26, 82, 46, T("Back", "Zurück"), QUIET, true, 19);
    for (int i = 0; i < CROSSINGS; i++) card(c, i, 44 + (i % 4) * 301, 98 + (i / 4) * 200, 289, 184); card(c, OPEN, 44, 498, 590, 176); card(c, DAILY, 646, 498, 590, 176);
  }
};
// what there is in the desert, with pictures
struct Help : State {
  float t = 0; void enter(const Arg&) override { focus(B_BACK); } void update(double dt) override { t += (float)dt; A::loop("wind", 0.35f); }
  void input(double) override { if (clicked() == B_BACK || I::hit("back")) { A::sfx("tick", 0.7f); Main::setState("title"); } }
  void draw(Canvas& c) override {
    back(c, t, 0.55f); paper(c, 60, 34, 1160, 652); label(c, T("How to walk", "Wie man geht"), 640, 78, 46, INK, Align::Center, 900);
    const char* keys[3][2] = {{T("one step", "ein Schritt"), T("arrow left or right, A, D, space, mouse button, gamepad A", "Pfeil links oder rechts, A, D, Leertaste, Maustaste, Gamepad A")}, {T("thumper", "Klopfer"), T("arrow down, T, middle mouse button, gamepad B", "Pfeil runter, T, mittlere Maustaste, Gamepad B")}, {T("pause", "Pause"), T("Esc, gamepad Start", "Esc, Gamepad Start")}};
    for (int i = 0; i < 3; i++) { text(c, keys[i][0], 292, 122 + i * 26, 19, RED, Align::Right, 700, 190); text(c, keys[i][1], 312, 122 + i * 26, 19, INK, Align::Left, 500, 850); }
    const char* what[8] = {T("Every pause between two steps leaves a red ring. When the wave of your step crosses it, the listener expects you.", "Jede Pause zwischen zwei Schritten hinterlässt einen roten Ring. Läuft die Welle deines Schritts darüber, erwartet dich der Lauscher."),
      T("Rings fade from step to step. Whoever keeps changing always finds a gap. Habits stay in its memory for longer.", "Ringe verblassen mit jedem Schritt. Wer ständig wechselt, findet immer eine Lücke. Gewohnheiten merkt er sich länger."),
      T("Shining sand booms. A step on it is always heard.", "Glänzender Sand dröhnt. Ein Schritt darauf wird immer gehört."),
      T("The thumper draws the listener away for eight paces. Then it is eaten.", "Der Klopfer lockt den Lauscher für acht Schritte fort. Dann ist er gefressen."),
      T("In violet quicksand you sink if you stand for too long.", "Im violetten Treibsand sinkst du ein, wenn du zu lange stehst."),
      T("The goat hops after you, and that leaves rings too. Step before it jumps, and nobody hears it.", "Die Ziege hüpft dir nach, auch das gibt Ringe. Gehst du vor ihrem Sprung, hört sie keiner."),
      T("A gust hides the rings, and it hides your steps.", "Eine Böe verdeckt die Ringe, aber auch deine Schritte."),
      T("Turquoise is your echo: a step at that moment is never heard.", "Türkis ist dein Echo: Ein Schritt in diesem Moment wird nie gehört.")};
    for (int i = 0; i < 8; i++) {
      float x = 84 + (i % 2) * 560, y = 204 + (i / 2) * 101, w = 128, h = 88; int m = i == 6 ? 4 : i == 7 ? 5 : i == 4 ? 2 : i == 5 ? 3 : 1; const Mood& M = MOODS[m]; c.save(); c.clipRect(x, y, w, h); c.fillStyle(linear(0, y, 0, y + h).stop(0, M.sand0).stop(1, M.sand1)); c.fillRect(x, y, w, h); float cx = x + w / 2, cy = y + h * 0.60f, q = std::fmod(t, 2.4f);
      auto ring = [&](float r, BLRgba32 col, float lw) { c.strokeStyle(col); c.lineWidth(lw); c.beginPath(); c.ellipse(cx, cy, r, r * 0.42f, 0, 0, U::TAU); c.stroke(); };
      if (i == 0 || i == 1 || i == 7) { if (i < 2) { ring(36, rgba(206, 50, 44, i ? 0.3f : 0.8f), 7); if (i) ring(50, rgba(206, 50, 44, 0.75f), 6), ring(20, rgba(206, 50, 44, 0.12f), 5); } else ring(38, rgba(120, 250, 235, 0.95f), 4); ring(8 + q * 24, rgba(255, 255, 245, U::clamp((2.4f - q) * 2, 0, 1)), 2.6f); c.fillStyle(M.shade); c.beginPath(); c.arc(cx, cy, 3.5f, 0, U::TAU); c.fill(); }
      if (i == 2) drawDrum(c, m, cx, cy, 0.6f, t, U::clamp(1 - q, 0, 1)); if (i == 3) drawThumper(c, m, cx, y + h - 9, 0.76f, 1 - std::fmod(t * 2, 1.f), t); if (i == 4) drawSink(c, m, cx, cy, 0.6f, t); if (i == 5) drawGoat(c, m, cx, y + h - 10, 0.78f, U::clamp(q * 3.6f, 0, 1), U::clamp((q - 2.0f) * 4, 0, 1), t);
      if (i == 6) { Pose p; p.wind = 1; drawWalker(c, m, cx + 8, y + h + 22, 0.62f, p, t); c.fillStyle(fade(M.sand0, 0.55f)); c.fillRect(x, y, w, h); c.strokeStyle(fade(M.light, 0.6f)); c.lineWidth(2); c.beginPath(); for (int k = 0; k < 9; k++) { float s = 0.7f + (float)U::hash(k, 5), a = std::fmod((float)U::hash(k, 6) * 180 - t * 260 * s + 90000 * 180, 180.f) - 30, b = y + 8 + 74 * (float)U::hash(k, 7); c.moveTo(x + a, b); c.lineTo(x + a + 26, b - 2); } c.stroke(); }
      c.restore(); c.strokeStyle(rgba(42, 26, 36, 0.6f)); c.lineWidth(1.5f); c.strokeRect(x, y, w, h); box(c, what[i], x + w + 14, y, 392, h, 19, INK, Align::Left, true);
    }
    button(c, B_BACK, 540, 618, 200, 50, T("Back", "Zurück"), PRIMARY, true, 23);
  }
};
struct Options : State {
  float t = 0; void enter(const Arg&) override { focus(1); } void update(double dt) override { t += (float)dt; A::loop("wind", 0.35f); }
  void input(double) override {
    int c = clicked(); if (c == 1 || I::hit("back")) { A::sfx("tick", 0.7f); Main::setState("title"); return; }
    auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1)); if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::sfx("boom", 0.8f); }
    if (c == 6) Main::toggleFullscreen(); if (c == 7) setEnglish(!english); if (c == 6 || c == 7) A::sfx("tick", 0.7f);
  }
  void draw(Canvas& c) override {
    back(c, t, 0.5f); paper(c, 340, 130, 600, 440, PAPER, 0); label(c, T("Options", "Optionen"), 640, 178, 44, INK, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) { text(c, n, 380, y + 22, 21, INK, Align::Left, 600, 210); button(c, id, 600, y, 44, 42, "–", QUIET, v > 0.01f, 22); button(c, id + 1, 856, y, 44, 42, "+", QUIET, v < 0.99f, 22); for (int i = 0; i < 10; i++) { c.fillStyle(i < std::lround(v * 10) ? css("#c8742f") : rgba(43, 42, 38, 0.18f)); c.fillRect(656 + i * 19.2f, y + 9, 14, 24); } };
    bar(2, 226, T("Music", "Musik"), A::musicVol); bar(4, 290, T("Sounds", "Geräusche"), A::sfxVol); text(c, T("Full screen", "Vollbild"), 380, 376, 21); button(c, 6, 600, 354, 300, 42, Main::isFullscreen() ? T("On", "An") : T("Off", "Aus"), QUIET, true, 21); text(c, T("Language", "Sprache"), 380, 440, 21); button(c, 7, 600, 418, 300, 42, english ? "English" : "Deutsch", QUIET, true, 21); button(c, 1, 540, 496, 200, 50, T("Back", "Zurück"), PRIMARY, true, 23);
  }
};
}  // namespace
void initMenus() { ease = std::max(0, std::min(2, (int)Store::getNum("ease", 1))); sight = std::max(0, std::min(2, (int)Store::getNum("sight", 0))); registerState("title", new Title); registerState("options", new Options); registerState("journey", new Journey); registerState("help", new Help); }
}  // namespace OS
