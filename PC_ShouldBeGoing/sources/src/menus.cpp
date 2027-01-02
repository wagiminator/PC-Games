// SHOULD BE GOING: title, how to play, options, the stages of the evening, and the morning after
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace WG {
using namespace UI;
namespace {
void theme() { A::layers(""); A::music("going_title", 0.9f); }
void dim(Canvas& c, float a) { c.fillStyle(rgba(16, 12, 30, a)); c.fillRect(0, 0, W, H); }
struct Title : State {
  float t = 0; enum { GO = 1, HELP, OPT, QUIT }; void enter(const Arg&) override { tidy(); theme(); focus(GO); Main::setCursor(true); t = 0; } void update(double dt) override { t += (float)dt; A::loop("crickets", 0.16f); A::loop("crowd", 0.06f); }
  void input(double) override { const int k = clicked(); if (k < 0) return; A::sfx("button", 0.8f); if (k == GO) Main::setState(Store::getBool("helped", false) ? "evening" : "help", {"", "go", 0}); else if (k == HELP) Main::setState("help", {"", "title", 0}); else if (k == OPT) Main::setState("options"); else if (k == QUIT) Main::quit(); }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(linear(0, 0, 560, 0).stop(0, rgba(14, 14, 40, 0.5f)).stop(1, rgba(14, 14, 40, 0))); c.fillRect(0, 0, 560, H); c.save(); c.translate(252, 150); c.rotate(-0.035f + 0.005f * std::sin(t * 1.4f));
    if (english) { label(c, "WELL, WE", 0, -92, 66, CYAN, Align::Center); label(c, "SHOULD BE", 0, -22, 80, YELLOW, Align::Center); label(c, "GOING …", 0, 62, 96, YELLOW, Align::Center); } else { label(c, "SO, WIR", 0, -92, 70, CYAN, Align::Center); label(c, "MÜSSEN", 0, -18, 88, YELLOW, Align::Center); label(c, "DANN MAL …", -4, 62, 74, YELLOW, Align::Center); } c.restore();
    button(c, GO, 40, 300, 300, 66, T("Join the party", "Auf die Party"), PRIMARY, true, 32); button(c, HELP, 40, 384, 300, 54, T("How to play", "So geht’s"), NORMAL, true, 26); button(c, OPT, 40, 454, 300, 54, T("Options", "Optionen"), QUIET, true, 25); button(c, QUIT, 40, 524, 300, 54, T("Go home", "Nach Hause gehen"), QUIET, true, 25);
    text(c, T("An homage to the classic Plants vs. Zombies (2009)", "Eine Hommage an den Klassiker Plants vs. Zombies (2009)"), 30, 676, 16, PINK, Align::Left, 600, 480); text(c, "CC-BY-SA 3.0   wagiminator.github.io   Version " WG_VERSION, 30, 700, 14, "#d8d2c4", Align::Left, 600);
  }
};
struct Help : State {
  float t = 0; std::string back; void enter(const Arg& a) override { t = 0; back = a.back; focus(1); Main::setCursor(true); Store::setBool("helped", true); } void update(double dt) override { t += (float)dt; }
  void input(double) override { const int k = clicked(); if (I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } if (k == 1) { A::sfx("button", 0.8f); Main::setState(back == "go" ? "evening" : "title"); } }
  void draw(Canvas& c) override {
    picture(c, "title"); dim(c, 0.62f); label(c, T("HOW TO PLAY", "SO GEHT’S"), 640, 44, 48, YELLOW, Align::Center);
    const char* E[6] = {"It is late, and nobody is leaving. Guests stroll across the floor towards the best seats.", "Put household remedies in their way. They make the guests tired until they go home by themselves.", "The price is paid in nerves. Coffee pots pour new cups, and some fall from the sky.", "Two guests who meet get talking and are wide awake again. Keep them apart!", "Somebody forgot a jacket? Touch it quickly, or its owner comes back.", "When three are sitting down, the party goes on until breakfast."};
    const char* D[6] = {"Es ist spät, und keiner geht. Die Gäste schlendern gemütlich auf die besten Plätze zu.", "Stell ihnen Hausmittel in den Weg. Die machen müde, bis die Gäste von selbst nach Hause gehen.", "Bezahlt wird mit Nerven. Kaffeekannen schenken neue Tassen ein, manche fallen auch vom Himmel.", "Treffen sich zwei Gäste, quatschen sie sich wieder munter. Halte sie auseinander!", "Jacke vergessen? Schnell berühren, sonst kommt ihr Besitzer zurück.", "Sitzen erst mal drei, geht die Party bis zum Frühstück weiter."};
    static const char* const P[6] = {"ka_1", "slide_a", "cup", "ge_talk", "jacket", "he_sit"}; for (int i = 0; i < 6; i++) { const float x = 40 + (i % 3) * 407, y = 80 + (i / 3) * 190; panel(c, x, y, 386, 176); fit(c, P[i], x + 72, y + 90 + std::sin(t * 2 + i) * 3, 106, 132, "h"); box(c, english ? E[i] : D[i], x + 134, y + 16, 234, 146, 19, WHITE, Align::Left, true); }
    panel(c, 40, 466, 1200, 168); const char* H1[6] = {"", T("Choose", "Wählen"), T("Square", "Feld"), T("Put down", "Hinstellen"), T("Clear away", "Wegräumen"), "Taxi"}; const char* R[3][6] = {{T("Mouse", "Maus"), T("Click a card", "Karte anklicken"), T("Point, or drag it", "Zeigen oder ziehen"), T("Click", "Klicken"), T("Card with cross", "Karte mit Kreuz"), T("Card, then lane", "Karte, dann Reihe")}, {T("Keys", "Tasten"), "1 – 8", T("Arrows, WASD", "Pfeile, WASD"), T("Enter, Space", "Enter, Leertaste"), "X", T("T, then Enter", "T, dann Enter")}, {"Gamepad", "LB  RB", T("Stick", "Stick"), "A", "X", T("Y, then A", "Y, dann A")}};
    static const float CX[6] = {76, 206, 416, 606, 806, 1006}; for (int k = 0; k < 6; k++) { text(c, H1[k], CX[k], 494, 20, CYAN, Align::Left, 700, 180); for (int r = 0; r < 3; r++) text(c, R[r][k], CX[k], 526 + r * 30, 20, k ? WHITE : PINK, Align::Left, 700, 184); } text(c, T("Esc or P: pause      F: full screen      M: quiet", "Esc oder P: Pause      F: Vollbild      M: Ton aus"), 640, 614, 17, PINK, Align::Center, 600, 1000);
    button(c, 1, 490, 648, 300, 54, back == "go" ? T("Off we go", "Los geht’s") : T("Back", "Zurück"), PRIMARY, true, 28);
  }
};
struct Options : State {
  float t = 0; void enter(const Arg&) override { focus(1); Main::setCursor(true); } void update(double dt) override { t += (float)dt; }
  void input(double) override {
    const int k = clicked(); if (k == 1 || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (k == 2 || k == 3) A::setMusicVol(step(A::musicVol, k == 2 ? -1 : 1)); if (k == 4 || k == 5) { A::setSfxVol(step(A::sfxVol, k == 4 ? -1 : 1)); A::sfx("recorder1", 0.6f); } if (k == 6) { Main::toggleFullscreen(); A::sfx("button", 0.8f); } if (k == 7) { setEnglish(!english); A::voice("ka1"); }
  }
  void draw(Canvas& c) override {
    picture(c, "title"); dim(c, 0.5f); panel(c, 290, 90, 700, 520); label(c, T("OPTIONS", "OPTIONEN"), 640, 148, 52, YELLOW, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) { text(c, n, 340, y + 24, 25, WHITE, Align::Left, 600, 264); button(c, id, 620, y, 50, 46, "–", QUIET, v > 0.01f, 28); button(c, id + 1, 890, y, 50, 46, "+", QUIET, v < 0.99f, 28); for (int i = 0; i < 10; i++) { c.beginPath(); c.roundRect(688 + i * 18.8f, y + 10, 13, 26, 4); c.fillStyle(i < std::lround(v * 10) ? css(YELLOW) : rgba(255, 255, 255, 0.16f)); c.fill(); } };
    bar(2, 212, T("Music", "Musik"), A::musicVol); bar(4, 282, T("Voices and sounds", "Stimmen, Geräusche"), A::sfxVol); text(c, T("Full screen", "Vollbild"), 340, 376, 25); button(c, 6, 620, 352, 320, 48, Main::isFullscreen() ? T("On", "An") : T("Off", "Aus"), NORMAL, true, 25); text(c, T("Language", "Sprache"), 340, 446, 25); button(c, 7, 620, 422, 320, 48, english ? "English" : "Deutsch", NORMAL, true, 25); button(c, 1, 500, 522, 280, 54, T("Back", "Zurück"), PRIMARY, true, 27);
  }
};
/* the evenings of one party; the six parties stand in a row above them */
struct Evening : State {
  float t = 0; static int world; enum { BACK = 1, STAGE = 10, PARTY = 60 };
  static bool partyOpen(int w) { return isOpen(firstOf(w)); }
  void enter(const Arg& a) override { t = 0; tidy(); theme(); Main::setCursor(true); A::loop("crowd", 0); world = a.id == "world" ? a.level : LEVEL[std::min(openTo(), LEVELS - 1)].world; int f = STAGE + firstOf(world); for (int i = firstOf(world); i <= lastOf(world); i++) if (isOpen(i)) f = STAGE + i; focus(f); } void update(double dt) override { t += (float)dt; }
  void input(double) override {
    if (I::pad.pressed.count(4) || I::pad.pressed.count(5) || I::pressed.count("PageUp") || I::pressed.count("PageDown")) { const int d = I::pad.pressed.count(5) || I::pressed.count("PageDown") ? 1 : -1; const int w = U::clamp(world + d, 0, WORLDS - 1); if (w != world && partyOpen(w)) { world = w; A::sfx("page", 0.7f); focus(STAGE + firstOf(w)); } return; }
    const int k = clicked(); if (k == BACK || I::hit("back")) { A::sfx("button", 0.8f); Main::setState("title"); return; } if (k >= PARTY) { world = k - PARTY; A::sfx("page", 0.7f); focus(k); } else if (k >= STAGE) { A::sfx("page", 0.8f); Main::setState("play", {"", "", k - STAGE}); } }
  void draw(Canvas& c) override {
    const WorldDef& w = WORLD[world]; picture(c, w.pic); dim(c, 0.5f); const int on = I::lastDevice == "mouse" ? hovered() : focused();
    for (int i = 0; i < WORLDS; i++) { const bool open = partyOpen(i), hot = open && on == PARTY + i; const float x = 46 + i * 199, y = 20 - (hot ? 3 : 0); region(PARTY + i, x, 20, 190, 110, open); c.save(); c.clipRect(x, y, 190, 110); const Img& im = pic(WORLD[i].pic, "t"); c.drawImage(im, x, y, 196, 110); c.fillStyle(open ? rgba(14, 10, 30, i == world ? 0.05f : 0.34f) : rgba(14, 10, 30, 0.78f)); c.fillRect(x, y, 190, 110); c.restore(); if (open) { fit(c, (std::string(WORLD[i].face) + "_talk").c_str(), x + 152, y + 106, 76, 88, "t", 0, true); int s = 0; for (int l = firstOf(i); l <= lastOf(i); l++) s += starsOf(l); fit(c, "lantern", x + 20, y + 24, 22, 30, "t"); label(c, std::to_string(s), x + 36, y + 26, 22, YELLOW); } else label(c, "?", x + 95, y + 58, 60, "#b9ab94", Align::Center); c.beginPath(); c.roundRect(x, y, 190, 110, 14); c.strokeStyle(i == world ? YELLOW : hot ? WHITE : "#6a5a6a"); c.lineWidth(i == world ? 5 : 3); c.stroke(); }
    label(c, english ? w.en : w.de, 640, 172, 46, YELLOW, Align::Center, 1100); const int a = firstOf(world), b = lastOf(world), n = b - a + 2, col = 4;
    for (int i = 0; i < n; i++) {
      const bool end = i == n - 1; const int l = end ? LEVELS + world : a + i; const int row = i / col, in = std::min(col, n - row * col); const float x = 640 - in * 151 + (i % col) * 302 + 6, y0 = 212 + row * 212; const bool open = isOpen(l), hot = open && on == STAGE + l; const float y = y0 - (hot ? 4 : 0); region(STAGE + l, x, y0, 290, 198, open); paper(c, x, y, 290, 198, 18);
      std::string face = end ? std::string("lantern") : std::string(w.face) + "_talk"; if (!end) for (const char* s = LEVEL[l].news; *s; s++) if (*s != '!') { const int k = (int)std::string(LETTERS).find(*s); face = std::string(GUEST[k].pic) + "_talk"; if (l != b) break; }
      if (!end && LEVEL[l].news[0] == '!') { static const char* const P[] = {"cup", "chair", "gift_a", "rocket", "door_b", "hour_b"}; face = P[world]; } if (!end && !LEVEL[l].news[0]) face = std::string(GUEST[(int)std::string(LETTERS).find(WORLD[world].pool[3])].pic) + "_talk"; if (face == "sb_talk" && end == false) face = "sb_talk";
      label(c, end ? T("Open End", "Open End") : clockText(LEVEL[l].from), x + 20, y + 32, end ? 32 : 34, open ? YELLOW : "#b9ab94", Align::Left, 190);
      if (open) { if (end) { box(c, T("How many can you send home before three of them are sitting?", "Wie viele schickst du heim, bevor drei sitzen?"), x + 20, y + 56, 250, 84, 20, "#4a2c34", Align::Left, true, 700); label(c, std::string(T("Best: ", "Bestwert: ")) + std::to_string(bestOf(world)), x + 20, y + 168, 26, CYAN, Align::Left, 250); }
        else { fit(c, face.c_str(), x + 222, y + 190 + (hot ? std::sin(t * 5) * 2 : 0), 124, 150, "e", 0, true); for (int s = 0; s < 3; s++) { fit(c, "lantern", x + 36 + s * 38, y + 80, 30, 42, "e"); if (s >= starsOf(l)) { c.beginPath(); c.arc(x + 36 + s * 38, y + 81, 17, 0, U::TAU); c.fillStyle(rgba(120, 100, 84, 0.78f)); c.fill(); } } box(c, english ? LEVEL[l].en : LEVEL[l].de, x + 20, y + 110, 150, 80, 20, "#4a2c34", Align::Left, true, 700); } }
      else { label(c, "?", x + 222, y + 110, 92, "#b9ab94", Align::Center); box(c, end ? T("When the last guest has gone", "Wenn der letzte Gast gegangen ist") : T("Not that late yet", "So spät ist es noch nicht"), x + 20, y + 92, 150, 90, 20, "#9a8a78", Align::Left, true, 700); } }
    button(c, BACK, 500, 652, 280, 50, T("Back", "Zurück"), QUIET, true, 25);
  }
};
int Evening::world = 0;
/* after the last guest of a party: quiet; after the last party: the two who leave together */
struct End : State {
  float t = 0; int world = 0; void enter(const Arg& a) override { t = 0; world = a.level; tidy(); focus(1); Main::setCursor(true); A::layers(""); A::music("going_title", 0.7f); } void update(double dt) override { const float a = t; t += (float)dt; if (world < WORLDS - 1 && a < 9 && t >= 9) A::voice("he1"); if (world == WORLDS - 1 && a < 8.5f && t >= 8.5f) A::voice("wa_bye"); A::loop("crickets", world == 0 && t < 9 ? 0.1f : 0); }
  void input(double) override { if (t > 1 && (clicked() == 1 || I::hit("back"))) { A::sfx("button", 0.8f); if (world < WORLDS - 1) Main::setState("evening", {"world", "", world + 1}); else Main::setState("title"); } }
  void draw(Canvas& c) override {
    const bool last = world == WORLDS - 1; picture(c, last ? "bye" : "end"); const float x = last ? 760 : 400; auto fade = [&](float a) { c.globalAlpha(U::clamp((t - a) * 1.5f, 0, 1)); };
    static const char* const E[] = {"Half past five. Quiet.", "All eighty candles are out.", "Silent night, at last.", "A new year, and nobody in it.", "Even the Count has gone to bed.", ""}; static const char* const D[] = {"Halb sechs. Ruhe.", "Alle achtzig Kerzen sind aus.", "Stille Nacht. Endlich.", "Ein neues Jahr, und keiner da.", "Sogar der Graf liegt im Bett.", ""};
    if (last) { fade(0.5f); label(c, T("She took him home.", "Sie hat ihn mitgenommen."), x, 62, 54, YELLOW, Align::Center, 980); fade(3.0f); label(c, T("He will stay for soup. Now it is her turn.", "Er bleibt noch auf eine Suppe. Jetzt ist sie dran."), x, 118, 30, WHITE, Align::Center, 980); fade(8.5f); if (t > 8.5f) { paper(c, 640, 158, 486, 48, 20); text(c, T("See you tomorrow, my dears! Two hours early.", "Dann bis morgen, ihr Lieben! Zwei Stunden früher."), 883, 183, 19, "#3a2430", Align::Center, 700, 462); } fade(5.5f); label(c, T("The End", "Ende"), 1160, 674, 44, YELLOW, Align::Center, 200); }
    else { fade(0.5f); label(c, english ? E[world] : D[world], x, 76, 54, YELLOW, Align::Center, 740); fade(3.5f); label(c, T("They have really all gone home.", "Sie sind wirklich alle nach Hause gegangen."), x, 136, 32, WHITE, Align::Center, 740); fade(9.0f); if (t > 9) { paper(c, 984, 300, 286, 48, 20); text(c, T("Oh, what I was going to say …", "Ach, was ich noch sagen wollte …"), 1127, 325, 17, "#3a2430", Align::Center, 700, 268); } fade(5.5f); if (t > 5.5f) label(c, std::string(T("Next invitation: ", "Nächste Einladung: ")) + (english ? WORLD[world + 1].en : WORLD[world + 1].de), 400, 668, 26, WHITE, Align::Left, 840); }
    c.globalAlpha(1); if (t > 2) button(c, 1, 40, 640, 300, 54, last ? T("To the title", "Zum Titel") : T("Who is next?", "Wer kommt jetzt?"), PRIMARY, true, 26);
  }
};
}  // namespace
void initMenus() { registerState("title", new Title); registerState("help", new Help); registerState("options", new Options); registerState("evening", new Evening); registerState("end", new End); }
}  // namespace WG
