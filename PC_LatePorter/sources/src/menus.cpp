// THE LATE PORTER: title, choice of the house, confessions, how to play, options
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace LP {
using namespace UI;
Choice choice;
const char* levelName(int l) { return l == EASY ? T("EASY", "LEICHT") : l == HARD ? T("HARD", "SCHWER") : T("NORMAL", "NORMAL"); }
bool confession(int h, int g) { return Store::getNum(pic("conf", h, g), 0) > 0; }

namespace {
void frame(Canvas& ctx, float dim = 0) { picture(ctx, "title0", 0, 0, W, H); if (dim > 0) { ctx.fillStyle(rgba(6, 14, 18, dim)); ctx.fillRect(0, 0, W, H); } }
void go(const char* s) { A::sfx("tick", 0.7f); Main::setState(s); }
void starRow(Canvas& ctx, float x, float y, float r, int n) { for (int i = 0; i < 3; i++) { starShape(ctx, x + (i - 1) * r * 2.5f, y, r); if (i < n) { ctx.fillStyle(ORANGE); ctx.fill(); } ctx.strokeStyle(rgba(109, 90, 60, 0.8f)); ctx.lineWidth(1.6); ctx.stroke(); } }
struct Title : State {
  void enter(const Arg&) override { A::music("the_night_porter", 0.6f); focus(1); }
  void input(double) override { static const char* const S[] = {"select", "album", "help", "options"}; int c = clicked(); if (c >= 1 && c <= 4) go(S[c - 1]); else if (c == 5) Main::quit(); }
  void draw(Canvas& ctx) override {
    frame(ctx);
    label(ctx, "THE LATE", 322, 112, 62, BRASS, Align::Center, 480); label(ctx, "PORTER", 322, 186, 92, BRASS, Align::Center, 500);
    hand(ctx, T("Three pinball mysteries, one ghost each", "Drei Flipperkrimis mit je einem Geist"), 322, 250, 27, GHOST, Align::Center, 470);
    const char* B[5] = {T("NEW NIGHT", "NEUE NACHT"), T("CONFESSIONS", "GESTÄNDNISSE"), T("HOW TO PLAY", "SO GEHT ES"), T("OPTIONS", "OPTIONEN"), T("QUIT", "BEENDEN")};
    button(ctx, 1, 182, 292, 280, 58, B[0], PRIMARY, true, 25); for (int i = 1; i < 5; i++) button(ctx, i + 1, 182, 304 + i * 58, 280, 48, B[i], QUIET, true, 20);
    int n = (int)Store::getNum("nights", 0), s = (int)Store::getNum("solved", 0), k = 0; for (int h = 0; h < 3; h++) for (int g = 0; g < 6; g++) k += confession(h, g);
    if (n) text(ctx, std::string(T("Nights ", "Nächte ")) + std::to_string(n) + T("   solved ", "   gelöst ") + std::to_string(s) + T("   confessions ", "   Geständnisse ") + std::to_string(k) + T(" of 18", " von 18"), 322, 601, 17, "#d8c391", Align::Center, 600, 480);
    text(ctx, "CC-BY-SA 3.0   wagiminator.github.io   Version " LP_VERSION, 322, 624, 14, "#8fa3a4", Align::Center, 500);
  }
};
// which house, how difficult
struct Select : State {
  enum { BACK = 1, LEVEL = 2, HOUSE = 10 };
  void enter(const Arg&) override { focus(HOUSE + choice.house); }
  void input(double) override {
    int c = clicked(); if (c == BACK || I::hit("back")) { go("title"); return; }
    if (c >= LEVEL && c < LEVEL + 3) { choice.level = c - LEVEL; Store::set("level", (double)choice.level); A::sfx("tick", 0.7f); }
    if (c >= HOUSE && c < HOUSE + 3) { choice.house = c - HOUSE; Store::set("house", (double)choice.house); A::sfx("page", 0.8f); Main::setState("night"); }
  }
  void draw(Canvas& ctx) override {
    frame(ctx, 0.62f); label(ctx, T("WHERE DOES THE GHOST GO ON DUTY?", "WO TRITT DER GEIST DEN DIENST AN?"), 640, 52, 34, BRASS, Align::Center, 1100);
    for (int h = 0; h < 3; h++) {
      float x = 92 + h * 372, y = 92, w = 352, ht = 424; region(HOUSE + h, x, y, w, ht); bool hov = hovered() == HOUSE + h; paper(ctx, x, y, w, ht, hov ? "#fffaf0" : PAPER, (h - 1) * 0.006f);
      ctx.save(); ctx.clipRect(x + 14, y + 14, w - 28, 268); picture(ctx, pic("table", h), x + 14, y - 40, w - 28, (w - 28) * 704 / 525.f); ctx.restore(); ctx.strokeStyle(hov ? RED : "#6b4a1c"); ctx.lineWidth(hov ? 4 : 2); ctx.strokeRect(x + 14, y + 14, w - 28, 268);
      const House& q = HOUSES[h]; label(ctx, tr(q.name), x + w / 2, y + 308, 27, RED, Align::Center, w - 30); hand(ctx, tr(q.porter), x + w / 2, y + 336, 21, INK, Align::Center, w - 30);
      double b = Store::getNum(pic("best", h, choice.level), 0); starRow(ctx, x + w / 2, y + 368, 12, (int)Store::getNum(pic("stars", h, choice.level), 0)); text(ctx, b > 0 ? T("Best ", "Bestwert ") + U::fmt(b) : T("Not played yet", "Noch nicht gespielt"), x + w / 2, y + 401, 17, SOFT, Align::Center, 600, w - 30);
    }
    for (int l = 0; l < 3; l++) button(ctx, LEVEL + l, 402 + l * 164, 538, 150, 46, levelName(l), choice.level == l ? PRIMARY : QUIET, true, 19);
    const char* D[3] = {T("The clock is slower, mistakes cost half as much.", "Die Uhr geht langsamer, Fehler kosten nur die Hälfte."), T("Three traces, six suspects, six hours.", "Drei Spuren, sechs Verdächtige, sechs Stunden."), T("One of the three traces is planted. A second look tells which. Solved cases count one and a half times.", "Eine der drei Spuren ist gefälscht. Ein zweiter Blick verrät, welche. Gelöste Fälle zählen anderthalbfach.")};
    text(ctx, D[choice.level], 640, 608, 20, "#e9dcbc", Align::Center, 500, 1100); button(ctx, BACK, 540, 640, 200, 48, T("BACK", "ZURÜCK"), NORMAL);
  }
};
// eighteen confessions to collect
struct Album : State {
  enum { BACK = 1, CELL = 10 }; int open = -1;
  void enter(const Arg&) override { open = -1; focus(BACK); }
  void input(double) override {
    int c = clicked(); if (c == BACK || I::hit("back")) { A::voice(""); go("title"); return; }
    if (c >= CELL) { int k = c - CELL; if (confession(k / 6, k % 6)) { open = k; A::sfx("page", 0.7f); A::voice(pic("v", k / 6, k % 6) + "b", 0.25f); } }
  }
  void draw(Canvas& ctx) override {
    frame(ctx, 0.62f); paper(ctx, 90, 22, 1100, 676, PAPER, 0); label(ctx, T("CONFESSIONS", "GESTÄNDNISSE"), 640, 58, 32, INK, Align::Center);
    for (int h = 0; h < 3; h++) {
      float y = 88 + h * 162; label(ctx, tr(HOUSES[h].name), 206, y + 44, 21, RED, Align::Center, 190); int n = 0; for (int g = 0; g < 6; g++) n += confession(h, g); text(ctx, std::to_string(n) + T(" of 6", " von 6"), 206, y + 74, 18, SOFT, Align::Center);
      for (int g = 0; g < 6; g++) {
        float x = 316 + g * 142; bool on = confession(h, g); int id = CELL + h * 6 + g; region(id, x, y, 128, 152, on); bool hov = on && hovered() == id;
        ctx.fillStyle("#2a2220"); ctx.fillRect(x, y, 128, 128); picture(ctx, pic("guest", h, g), x, y, 128, 128, on ? 1 : 0.10f); if (!on) label(ctx, "?", x + 64, y + 64, 44, "#8b7a5c", Align::Center);
        ctx.strokeStyle(open == h * 6 + g ? ORANGE : hov ? RED : "#6b4a1c"); ctx.lineWidth(open == h * 6 + g || hov ? 4 : 1.6); ctx.strokeRect(x, y, 128, 128); hand(ctx, on ? tr(HOUSES[h].guests[g].name) : "...", x + 64, y + 142, 16, on ? INK : SOFT, Align::Center, 136);
      }
    }
    std::string s = open >= 0 ? std::string(english ? "“" : "„") + tr(HOUSES[open / 6].guests[open % 6].why) + (english ? "”" : "“") : T("Click a portrait to hear the confession again. You get one when you haunt the culprit's door three times.", "Klicke ein Porträt an, um das Geständnis noch einmal zu hören. Du bekommst eins, wenn du dreimal an der Tür des Täters spukst.");
    box(ctx, s, 130, 582, 800, 96, open >= 0 ? 28 : 23, open >= 0 ? "#245a78" : SOFT, Align::Left, true, Family::Hand); button(ctx, BACK, 962, 606, 200, 50, T("BACK", "ZURÜCK"), PRIMARY);
  }
};
struct Help : State {
  int page = 0;
  void enter(const Arg&) override { page = 0; focus(2); }
  void input(double) override { int c = clicked(); if (c == 1 || I::hit("back")) go("title"); else if (c == 2) { page = !page; A::sfx("page", 0.7f); } }
  void draw(Canvas& ctx) override {
    frame(ctx, 0.55f); paper(ctx, 150, 34, 980, 652, PAPER, 0);
    auto dot = [&](float y) { ctx.fillStyle(RED); ctx.beginPath(); ctx.arc(200, y, 4, 0, U::TAU); ctx.fill(); };
    if (!page) {
      label(ctx, T("HOW TO PLAY", "SO GEHT ES"), 640, 78, 34, INK, Align::Center); struct R { const char *k, *v; };
      const R rows[] = {{T("Flippers", "Flipper"), T("Left and right arrow, A and D, both Shift or Ctrl keys, or both mouse buttons", "Pfeil links und rechts, A und D, beide Umschalt- oder Strg-Tasten oder beide Maustasten")}, {T("Start", "Abschuss"), T("Hold Space and let go (with the mouse: hold the right button)", "Leertaste halten und loslassen (mit der Maus: rechte Taste halten)")}, {T("Nudge", "Anstoßen"), T("Space or arrow up while the ghost is rolling. Do not overdo it.", "Leertaste oder Pfeil hoch, während der Geist rollt. Nicht übertreiben.")}, {"Gamepad", T("Shoulder buttons, A, stick up", "Schultertasten, A, Stick hoch")}};
      float y = 118; for (auto& r : rows) { text(ctx, r.k, 192, y + 14, 20, RED, Align::Left, 700, 120); box(ctx, r.v, 326, y - 6, 760, 44, 19, INK, Align::Left, true); y += 46; }
      const char* L[] = {T("You are the ghost of a porter. Somebody is to blame for that, and you have until six o'clock to find out who.", "Du bist der Geist eines Portiers. Daran ist jemand schuld, und du hast bis sechs Uhr Zeit, den Täter zu finden."), T("Three places on the table each hide one trace of the culprit. Blinking arrows show where.", "Drei Stellen auf dem Tisch verraten je eine Spur des Täters. Blinkende Pfeile zeigen, wo."), T("Hit a room door twice: the first time you knock, the second time you walk through it and look around.", "Triff eine Zimmertür zweimal: Beim ersten Mal klopfst du, beim zweiten Mal gehst du hindurch und siehst dich um."), T("When only one suspect fits all the traces, name the culprit: at the reception, to the guard or at the stage door.", "Wenn nur noch einer zu allen Spuren passt, nenne den Täter: am Empfang, beim Zugführer oder an der Pforte."), T("Then haunt the culprit's door three times to get the confession.", "Dann spuke dreimal an der Tür des Täters, bis das Geständnis kommt."), T("Light all the lanes under the roof and everything counts double for a while.", "Sind alle Bahnen unter dem Dach erleuchtet, zählt eine Zeit lang alles doppelt."), T("Losing the ball costs ten minutes, naming the wrong suspect a whole hour.", "Eine verlorene Kugel kostet zehn Minuten, ein falscher Verdacht eine ganze Stunde.")};
      y = 310; for (auto* s : L) { dot(y + 12); box(ctx, s, 218, y - 2, 868, 42, 19, INK, Align::Left, false); y += 42; }
    } else {
      label(ctx, T("THREE HOUSES", "DREI HÄUSER"), 640, 78, 34, INK, Align::Center);
      for (int h = 0; h < 3; h++) { float y = 122 + h * 136; picture(ctx, pic("table", h), 186, y, 150, 118); ctx.strokeStyle("#6b4a1c"); ctx.lineWidth(2); ctx.strokeRect(186, y, 150, 118); label(ctx, tr(HOUSES[h].name), 360, y + 16, 23, RED); box(ctx, tr(HOUSES[h].rule), 360, y + 34, 730, 84, 20, INK, Align::Left, false); }
      text(ctx, levelName(HARD), 192, 550, 20, RED, Align::Left, 700, 130); box(ctx, T("One of the three traces is planted: the opposite is true. Visit a place a second time to find out whether its trace is genuine.", "Eine der drei Spuren ist gefälscht: Das Gegenteil stimmt. Besuche eine Stelle ein zweites Mal, dann weißt du, ob ihre Spur echt ist."), 360, 532, 730, 62, 20, INK, Align::Left, false);
    }
    button(ctx, 2, 430, 618, 200, 48, page ? T("RULES", "REGELN") : T("THE HOUSES", "DIE HÄUSER"), NORMAL); button(ctx, 1, 650, 618, 200, 48, T("BACK", "ZURÜCK"), PRIMARY);
  }
};
struct Options : State {
  void input(double) override {
    int c = clicked();
    if (c == 1 || I::hit("back")) { go("title"); return; }
    auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1));
    if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::sfx("bell0", 0.8f); }
    if (c == 8 || c == 9) { A::setVoiceVol(step(A::voiceVol, c == 8 ? -1 : 1)); A::voice("v05a"); }
    if (c == 6) Main::toggleFullscreen();
    if (c == 7) setEnglish(!english);
    if (c == 6 || c == 7) A::sfx("tick", 0.7f);
  }
  void draw(Canvas& ctx) override {
    frame(ctx, 0.55f); paper(ctx, 340, 110, 600, 500, PAPER, 0); label(ctx, T("OPTIONS", "OPTIONEN"), 640, 158, 34, INK, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) {
      text(ctx, n, 380, y + 22, 21, INK, Align::Left, 600, 210); button(ctx, id, 600, y, 44, 42, "–", QUIET, v > 0.01f, 22); button(ctx, id + 1, 856, y, 44, 42, "+", QUIET, v < 0.99f, 22);
      for (int i = 0; i < 10; i++) { ctx.fillStyle(i < std::lround(v * 10) ? css(ORANGE) : rgba(43, 42, 38, 0.18f)); ctx.fillRect(656 + i * 19.2f, y + 9, 14, 24); } };
    bar(2, 202, T("Music", "Musik"), A::musicVol); bar(4, 266, T("Sounds", "Geräusche"), A::sfxVol); bar(8, 330, T("Voices", "Stimmen"), A::voiceVol);
    text(ctx, T("Full screen", "Vollbild"), 380, 416, 21); button(ctx, 6, 600, 394, 300, 42, Main::isFullscreen() ? T("ON", "AN") : T("OFF", "AUS"), QUIET, true, 18);
    text(ctx, T("Language", "Sprache"), 380, 480, 21); button(ctx, 7, 600, 458, 300, 42, english ? "ENGLISH" : "DEUTSCH", QUIET, true, 18);
    button(ctx, 1, 540, 536, 200, 50, T("BACK", "ZURÜCK"), PRIMARY);
  }
};
}  // namespace
void initMenus() { choice = {std::max(0, std::min(2, (int)Store::getNum("house", 0))), std::max(0, std::min(2, (int)Store::getNum("level", 1)))}; registerState("select", new Select); registerState("album", new Album); registerState("title", new Title); registerState("help", new Help); registerState("options", new Options); }
}  // namespace LP
