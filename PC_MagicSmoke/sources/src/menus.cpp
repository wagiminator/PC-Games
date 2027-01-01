// MAGIC SMOKE: title and options, the orders
#include <cmath>
#include <ctime>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace MS {
using namespace UI;
//                                                      cols rows holes bad leds diodes hard
const Order ORDERS[5] = {
  {{"Doorbell", "Türklingel"}, "Hilda Klopp", {"It only rings when nobody is at the door.", "Sie klingelt nur, wenn keiner davorsteht."},
   {"It rings again. Sadly it is my sister-in-law.", "Sie klingelt wieder. Leider ist es meine Schwägerin."}, "bell", "bell", 0, {4, 3, 2, 2, 0, 0, 0}},
  {{"Toaster", "Toaster"}, "Bruno Kross", {"It has two settings: cold and fire brigade.", "Er kennt zwei Stufen: kalt und Feuerwehr."},
   {"Golden brown! The fire brigade misses me already.", "Goldbraun! Die Feuerwehr vermisst mich schon."}, "toaster", "toaster", 1, {5, 4, 3, 4, 0, 0, 1}},
  {{"Kitchen radio", "Küchenradio"}, "Ottilie Sand", {"It plays nothing but noise. But it does that very well.", "Es spielt nur noch Rauschen. Das aber sehr gut."},
   {"Music! I almost miss the noise a little.", "Musik! Das Rauschen fehlt mir fast ein bisschen."}, "radio", "radio", 2, {6, 4, 3, 6, 2, 0, 2}},
  {{"Cleaning robot", "Putzroboter"}, "Familie Nowak", {"It has stopped cleaning. It collects socks now.", "Er putzt nicht mehr. Er sammelt jetzt Socken."},
   {"It cleans again. Eleven socks have turned up, no two match.", "Er putzt wieder. Elf Socken sind aufgetaucht, keine zwei passen zusammen."}, "robot", "robot", 3, {6, 5, 4, 8, 2, 2, 2}},
  {{"Synthesizer", "Synthesizer"}, "Gerhard, 71", {"It plays all by itself. Mostly better than I do.", "Er spielt ganz von allein. Meistens besser als ich."},
   {"Now I play again myself. The neighbours want the fault back.", "Jetzt spiele ich wieder selbst. Die Nachbarn wünschen sich den Defekt zurück."}, "synth", "synth", 4, {7, 5, 3, 10, 3, 3, 3}},
};
const Size ODDS[3] = {{5, 4, 3, 4, 1, 1, 1}, {6, 5, 4, 8, 2, 2, 2}, {7, 5, 3, 10, 3, 3, 3}};

Day today() {
  std::time_t now = std::time(nullptr); std::tm t = *std::localtime(&now); Day d; int y = t.tm_year + 1900, m = t.tm_mon + 1;
  int a = y - (m <= 2), era = a / 400, yoe = a - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t.tm_mday - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  d.number = era * 146097 + doe - 719468; d.seed = y * 10000 + m * 100 + t.tm_mday; int w = t.tm_wday; d.size = w == 1 || w == 2 ? 0 : w == 0 || w == 6 ? 2 : 1;
  static const char* WD[2][7] = {{"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"}, {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"}};
  static const char* MO[2][12] = {{"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"}, {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}};
  d.name = english ? std::string(WD[1][w]) + ", " + MO[1][m - 1] + " " + std::to_string(t.tm_mday) : std::string(WD[0][w]) + ", " + std::to_string(t.tm_mday) + ". " + MO[0][m - 1];
  return d;
}

namespace {
struct Title : State {
  float t = 0;
  int open() { int n = 1; while (n < 5 && Store::getNum("stars" + std::to_string(n - 1), 0) > 0) n++; return n; }
  void enter(const Arg&) override { A::music("workshop"); focus(open() - 1 + 1); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int c = clicked(); if (c < 0) return;
    A::sfx("tick", 0.7f);
    if ((c >= 1 && c <= 8) || c == 11) Main::setState("job", {"", "", c == 11 ? 8 : c - 1});
    else if (c == 9) Main::setState("options");
    else if (c == 10) Main::quit();
  }
  void draw(Canvas& ctx) override {
    picture(ctx, "title", 0, 0, W, H);
    // the wisp keeps moving
    for (int i = 0; i < 26; i++) {
      float a = std::fmod(t * 0.085f + i / 26.f, 1.f), x = 912 + std::sin(a * 7 + t * 0.35f + i) * (8 + 46 * a) + 10 * std::sin(t * 0.2f), y = 525 - a * 470, r = 9 + 40 * a, q = std::sin(a * U::PI) * 0.10f;
      ctx.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(200, 225, 255, q)).stop(1, rgba(200, 225, 255, 0))); ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.fill();
    }
    label(ctx, "MAGIC", 56, 74, 84, PAPER); label(ctx, "SMOKE", 56, 150, 84, "#a9cfe6");
    hand(ctx, T("Every device runs on magic smoke. Keep it in.", "Jedes Gerät läuft mit magischem Rauch. Lass ihn drin."), 60, 212, 23, "#cfdedd", Align::Left, 470);
    int n = open();
    for (int i = 0; i < 5; i++) {
      float y = 238 + i * 56; bool on = i < n; region(1 + i, 56, y, 430, 50, on); bool hov = on && hovered() == 1 + i;
      ctx.globalAlpha(on ? 1 : 0.45); paper(ctx, 56, y, 430, 50, hov ? "#fff6dd" : PAPER);
      if (on) picture(ctx, ORDERS[i].pic, 60, y + 4, 56, 42);
      else { ctx.fillStyle("#8f8872"); ctx.fillRect(60, y + 4, 56, 42); label(ctx, "?", 88, y + 26, 26, PAPER, Align::Center); }
      label(ctx, on ? ORDERS[i].device[!english] : "· · ·", 130, y + 17, 20); hand(ctx, on ? ORDERS[i].who : "", 130, y + 37, 17, SOFT);
      int st = (int)Store::getNum("stars" + std::to_string(i), 0);
      if (on) for (int k = 0; k < 3; k++) { starShape(ctx, 398 + k * 31, y + 26, 13); if (k < st) { ctx.fillStyle(ORANGE); ctx.fill(); } else { ctx.strokeStyle(rgba(109, 101, 82, 0.55f)); ctx.lineWidth(1.6); ctx.stroke(); } }
      ctx.globalAlpha(1);
    }
    Day d = today(); int solved = (int)Store::getNum("dayDone", 0), row = solved >= d.number - 1 ? (int)Store::getNum("dayRow", 0) : 0; const char* SZ[2][3] = {{"klein", "mittel", "groß"}, {"small", "medium", "large"}};
    region(11, 56, 522, 430, 42, true); paper(ctx, 56, 522, 430, 42, hovered() == 11 ? "#ffe9b0" : "#f2d978"); label(ctx, T("Board of the day", "Platine des Tages"), 68, 543, 20, INK, Align::Left, 230);
    std::string r = solved == d.number ? clockText((float)Store::getNum("dayTime", 0)) : SZ[english][d.size]; if (row > 1) r += T(" · day ", " · Tag ") + std::to_string(row); text(ctx, r, 474, 543, 18, solved == d.number ? "#3f7a34" : INK, Align::Right, 600, 160);
    text(ctx, T("Odds and ends", "Bastelkiste"), 58, 594, 18, "#cfdedd", Align::Left, 600, 104);
    for (int i = 0; i < 3; i++) { double b = Store::getNum("best" + std::to_string(i), 0); button(ctx, 6 + i, 168 + i * 107, 575, 104, 38, std::string(SZ[english][i]) + (b > 0 ? " " + clockText((float)b) : ""), QUIET, true, b >= 600 ? 14 : b > 0 ? 15 : 16); }
    button(ctx, 9, 56, 626, 210, 44, T("OPTIONS", "OPTIONEN"), NORMAL, true, 19); button(ctx, 10, 276, 626, 210, 44, T("QUIT", "BEENDEN"), NORMAL, true, 19);
    text(ctx, T("An homage to the classic Minesweeper (1990)", "Eine Hommage an den Klassiker Minesweeper (1990)"), 56, 685, 15, "#cfdedd", Align::Left, 600, 430);
    text(ctx, "CC-BY-SA 3.0   wagiminator.github.io   Version " MS_VERSION, 56, 704, 14, "#a4b9b9", Align::Left, 500);
  }
};
struct Options : State {
  void input(double) override {
    int c = clicked();
    if (c == 1 || I::hit("back")) { A::sfx("tick", 0.7f); Main::setState("title"); return; }
    auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1));
    if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::sfx("beep1", 0.9f); }
    if (c == 6) Main::toggleFullscreen();
    if (c == 7) setEnglish(!english);
    if (c == 6 || c == 7) A::sfx("tick", 0.7f);
  }
  void draw(Canvas& ctx) override {
    picture(ctx, "title", 0, 0, W, H); ctx.fillStyle(rgba(8, 24, 30, 0.45f)); ctx.fillRect(0, 0, W, H);
    paper(ctx, 340, 130, 600, 440); label(ctx, T("OPTIONS", "OPTIONEN"), 640, 178, 34, INK, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) {
      text(ctx, n, 380, y + 22, 21, INK, Align::Left, 600, 210); button(ctx, id, 600, y, 44, 42, "–", QUIET, v > 0.01f, 22); button(ctx, id + 1, 856, y, 44, 42, "+", QUIET, v < 0.99f, 22);
      for (int i = 0; i < 10; i++) { ctx.fillStyle(i < std::lround(v * 10) ? css(ORANGE) : rgba(43, 42, 38, 0.18f)); ctx.fillRect(656 + i * 19.2f, y + 9, 14, 24); } };
    bar(2, 226, T("Music", "Musik"), A::musicVol); bar(4, 290, T("Sounds", "Geräusche"), A::sfxVol);
    text(ctx, T("Full screen", "Vollbild"), 380, 376, 21); button(ctx, 6, 600, 354, 300, 42, Main::isFullscreen() ? T("ON", "AN") : T("OFF", "AUS"), QUIET, true, 18);
    text(ctx, T("Language", "Sprache"), 380, 440, 21); button(ctx, 7, 600, 418, 300, 42, english ? "ENGLISH" : "DEUTSCH", QUIET, true, 18);
    button(ctx, 1, 540, 496, 200, 50, T("BACK", "ZURÜCK"), PRIMARY);
  }
};
}  // namespace
void initMenus() { registerState("title", new Title); registerState("options", new Options); }
}  // namespace MS
