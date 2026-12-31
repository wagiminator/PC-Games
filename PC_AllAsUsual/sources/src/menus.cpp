// ALL AS USUAL: title, help, options and what comes of it
#include <algorithm>
#include <cmath>
#include <ctime>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace AU {
using namespace UI;
int moustaches(const Loot& l) { if (l.caught || !l.count) return 0; return 1 + (l.count == SLOTS) + (l.count == SLOTS && l.cheek >= 75); }
void moustache(Canvas& c, float x, float y, float w, bool on) {     // the mark of a master
  float k = w / 100; c.beginPath(); for (int s : {-1, 1}) { c.moveTo(x, y - 4 * k); c.bezierCurveTo(x + s * 14 * k, y - 20 * k, x + s * 32 * k, y - 10 * k, x + s * 38 * k, y + 2 * k); c.bezierCurveTo(x + s * 44 * k, y + 8 * k, x + s * 52 * k, y - 2 * k, x + s * 46 * k, y - 10 * k); c.bezierCurveTo(x + s * 60 * k, y - 4 * k, x + s * 52 * k, y + 20 * k, x + s * 32 * k, y + 16 * k); c.bezierCurveTo(x + s * 16 * k, y + 13 * k, x + s * 8 * k, y + 14 * k, x, y + 5 * k); c.closePath(); } c.fillStyle(on ? css("#5a3a22") : rgba(43, 29, 26, 0.16f)); c.fill(); if (on) { c.strokeStyle(INK); c.lineWidth(1.6f); c.stroke(); }
}
int today() { if (Test::day) return Test::day; std::time_t n = std::time(nullptr); std::tm* d = std::localtime(&n); return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 20270101; }
bool unlocked(int h) { return h == 0 || Store::getNum("home" + std::to_string(h - 1), 0) > 0; }
std::string twistText() { return job.twist == 0 ? T("Nobody gets tired today: no naps, no tea.", "Heute wird niemand müde: kein Nickerchen, kein Tee.") : job.twist == 1 ? T("Eye test this morning: slightly sharper eyes than usual.", "Heute früh beim Augenarzt: etwas schärfere Augen als sonst.") : job.twist == 2 ? T("Visitors expected: only two and a half minutes.", "Es kommt noch Besuch: nur zweieinhalb Minuten Zeit.") : T("The crate is half empty: six stand-ins are missing.", "Die Kiste ist halb leer: Sechs Ersatzstücke fehlen."); }
void orderOfTheDay(int date) {
  job = Job(); job.daily = true; job.seed = date; uint64_t r = (uint64_t)date; auto next = [&](int n) { r += 0x9E3779B97F4A7C15ull; uint64_t z = r; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return (int)((z ^ (z >> 31)) % (uint64_t)n); }; home = next(HOMES); job.wish[0] = next(SLOTS); do job.wish[1] = next(SLOTS); while (job.wish[1] == job.wish[0]); job.twist = next(4);
  if (job.twist == 0) job.noBreaks = true; if (job.twist == 1) job.sharper = 0.03f; if (job.twist == 2) job.day = 150; if (job.twist == 3) for (int n = 0; n < 6;) { int i = next(2 * SLOTS); if (job.missing >> i & 1 || job.missing >> (i ^ 1) & 1) continue; job.missing |= 1 << i; n++; }   // one of the two always stays
}
namespace {
std::string level(int e) { return e == 0 ? T("Their eyes: very weak", "Ihre Augen: sehr schwach") : e == 1 ? T("Their eyes: weak", "Ihre Augen: schwach") : T("Their eyes: new glasses", "Ihre Augen: neue Brille"); }
int found() { int n = 0; for (int i = 0; i < HOMES * THINGS; i++) n += Store::getNum((isGem(i) ? "got" : "sold") + std::to_string(i), 0) > 0; return n; }
std::string bestKey(int h) { return "best" + std::to_string(h) + "." + std::to_string(ease); }
struct Title : State {
  float t = 0; enum { GO = 1, DAILY, HELP, OPT, QUIT };
  void enter(const Arg&) override { tidy(); A::band(""); A::music("usual_title", 0.75f); focus(GO); std::string now = std::to_string(today()); for (auto& k : Store::keys("day2")) if (k != "day" + now) Store::drop(k); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (c < 0) return; A::sfx("put", 0.7f); if (c == GO) Main::setState("route"); else if (c == DAILY) Main::setState("daily"); else if (c == HELP) Main::setState("help"); else if (c == OPT) Main::setState("options"); else if (c == QUIT) Main::quit(); }
  void draw(Canvas& c) override {
    picture(c, "title"); const char* rows[2] = {T("ALL AS", "ALLES WIE"), T("USUAL", "IMMER")}; int n = 0;
    for (int r = 0; r < 2; r++) { float x = 56; float size = r ? 128 : (english ? 104 : 92); for (const char* p = rows[r]; *p; p++, n++) { std::string l(1, *p); c.font(400, size, Family::Display); float w = (float)c.measureText(l); float sneak = std::fmod(t * 0.7f + 20 - n * 0.35f, 9.f), up = sneak < 0.5f ? 16 * std::sin(sneak / 0.5f * U::PI) : 0; c.save(); c.translate(x + w / 2, 112 + r * 112 - up); c.rotate(0.08f * ((float)U::hash(n, 34) - 0.5f)); for (int i = 0; i < 8; i++) label(c, l, 4.5f * std::cos(i * U::PI / 4), 4.5f * std::sin(i * U::PI / 4) + 2, size, INK, Align::Center); label(c, l, 0, 0, size, r ? "#ef7b63" : "#fff3d2", Align::Center); c.restore(); x += w + 3; } }
    hand(c, T("Nobody will notice a thing.", "Merkt bestimmt keiner."), 62, 300, 33, INK, Align::Left, 500); bool daily = unlocked(1), done = Store::getNum("day" + std::to_string(today()), -1) >= 0;
    button(c, GO, 60, 338, 360, 66, T("IN THROUGH THE WINDOW", "REIN DURCHS FENSTER"), PRIMARY, true, 27); button(c, DAILY, 60, 418, 360, 46, daily ? (done ? T("Order of the day: done", "Auftrag des Tages: erledigt") : T("Order of the day", "Auftrag des Tages")) : T("Order of the day (after the first home)", "Auftrag des Tages (nach dem ersten Haus)"), NORMAL, daily, 21); button(c, HELP, 60, 478, 360, 46, T("How to burgle politely", "Wie man höflich einbricht"), NORMAL, true, 21); button(c, OPT, 60, 538, 174, 44, T("Options", "Optionen"), QUIET, true, 20); button(c, QUIT, 246, 538, 174, 44, T("Quit", "Beenden"), QUIET, true, 20);
    text(c, "CC-BY-SA 3.0   wagiminator.github.io   Version " AU_VERSION, 62, 696, 14, "#f3dcb4", Align::Left, 600);
  }
};
void lock(Canvas& c, float x, float y, float k) { c.strokeStyle("#d8c8a8"); c.lineWidth(7 * k); c.beginPath(); c.arc(x, y - 10 * k, 15 * k, U::PI, U::TAU); c.moveTo(x - 15 * k, y - 10 * k); c.lineTo(x - 15 * k, y + 4 * k); c.moveTo(x + 15 * k, y - 10 * k); c.lineTo(x + 15 * k, y + 4 * k); c.stroke(); c.fillStyle("#e8a33a"); c.beginPath(); c.roundRect(x - 25 * k, y, 50 * k, 38 * k, 6 * k); c.fill(); c.strokeStyle(INK); c.lineWidth(2.5f); c.stroke(); c.fillStyle(INK); c.beginPath(); c.arc(x, y + 15 * k, 5 * k, 0, U::TAU); c.fill(); c.fillRect(x - 2 * k, y + 15 * k, 4 * k, 13 * k); }
// the five addresses
struct Route : State {
  float t = 0; enum { ALBUM = 1, EASE, BACK, CARD = 10 }; static constexpr float CW = 232, CH = 452, X0 = 24, Y0 = 110, GAP = 18;
  void enter(const Arg&) override { tidy(); A::band(""); A::music("usual_title", 0.75f); int last = 0; for (int i = 0; i <= HOMES; i++) if (unlocked(i)) last = i; focus(CARD + (home <= HOMES && unlocked(home) && Store::getNum("home" + std::to_string(home), 0) <= 0 ? home : last)); }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { if (I::hit("back")) { A::sfx("put", 0.7f); Main::setState("title"); return; } int c = clicked(); if (c < 0) return; A::sfx("put", 0.7f); if (c == ALBUM) Main::setState("album"); else if (c == EASE) { ease = (ease + 1) % 3; Store::set("ease", (double)ease); } else if (c == BACK) Main::setState("title"); else if (c >= CARD && c <= CARD + HOMES) { job = Job(); home = c - CARD; Main::setState(home == HOMES ? "den" : "visit"); } }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(40, 20, 24, 0.62f)); c.fillRect(0, 0, W, H); label(c, T("Who is it today?", "Wer ist heute dran?"), 640, 58, 46, "#fff3d2", Align::Center);
    for (int i = 0; i <= HOMES; i++) {
      const Home& h = HOME[i]; bool open = unlocked(i), hot = hovered() == CARD + i; float x = X0 + i * (CW + GAP), y = Y0 - (hot && open ? 6 : 0); region(CARD + i, x, Y0, CW, CH, open); paper(c, x, y, CW, CH, open ? "#fffdf4" : "#cfc2a8", (i % 2 ? 0.008f : -0.008f)); if (hot && open) { c.strokeStyle(ORANGE); c.lineWidth(5); c.beginPath(); c.roundRect(x - 3, y - 3, CW + 6, CH + 6, 6); c.stroke(); }
      // a look through the window: the middle of the room with whoever sits in it
      const float px = x + 12, py = y + 12, pw = CW - 24, ph = 238, k = 0.46f; c.save(); c.clipRect(px, py, pw, ph); if (open) { c.translate(px + pw / 2 - 640 * k, py - 96 * k); c.scale(k, k); c.drawImage(pic(h.room, "card"), 0, 0, W, H); Img& im = pic(std::string(h.who) + "_read", "card"); float K = h.tall / h.px, w = im.w * K, hh = im.h * K; c.drawImage(im, 640 - w / 2, 622 - hh, w, hh); } else { c.fillStyle("#4a3f48"); c.fillRect(px, py, pw, ph); } c.restore(); if (!open) lock(c, px + pw / 2, py + ph / 2 - 10, 1.3f); c.strokeStyle(INK); c.lineWidth(2.5f); c.beginPath(); c.roundRect(px, py, pw, ph, 3); c.stroke();
      if (!open) { box(c, T("Not cased yet", "Noch nicht ausgekundschaftet"), x + 14, y + 262, CW - 28, 60, 23, SOFT, Align::Center, true, Family::Hand); continue; }
      box(c, english ? h.en : h.de, x + 12, y + 256, CW - 24, 58, 24, INK, Align::Center, true, Family::Hand); text(c, english ? h.signEn : h.signDe, x + CW / 2, y + 328, 17, RED, Align::Center, 700, CW - 24);
      double b = Store::getNum(i == HOMES ? "best4" : bestKey(i), -1); int m = i == HOMES ? (b >= 4) + (b >= 6) + (b >= 8) : (int)Store::getNum("stars" + bestKey(i), 0); text(c, b < 0 ? T("new", "neu") : i == HOMES ? U::fmt(b) + T(" of 8 kept", " von 8 behalten") : money((int)b), x + CW / 2, y + 362, 21, "#a8741a", Align::Center, 700, CW - 24); for (int q = 0; q < 3; q++) moustache(c, x + CW / 2 + (q - 1) * 68, y + 410, 58, q < m);
    }
    button(c, ALBUM, 24, 610, 300, 54, T("The fence's catalogue", "Katalog des Hehlers"), NORMAL, true, 23); text(c, std::to_string(found()) + " / " + std::to_string(HOMES * THINGS), 340, 638, 20, "#f3dcb4", Align::Left, 700); button(c, EASE, 470, 610, 340, 54, level(ease), NORMAL, true, 22); button(c, BACK, 1056, 610, 200, 54, T("Back", "Zurück"), QUIET, true, 22);
  }
};
struct Daily : State {
  float t = 0; enum { GO = 1, BACK }; void enter(const Arg&) override { orderOfTheDay(today()); focus(GO); } void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (c == BACK || I::hit("back")) { A::sfx("put", 0.7f); job = Job(); Main::setState("title"); } else if (c == GO) { A::sfx("put", 0.7f); Main::setState("visit"); } }
  void draw(Canvas& c) override {
    const Home& h = HOME[home]; picture(c, h.room); c.fillStyle(rgba(40, 20, 24, 0.55f)); c.fillRect(0, 0, W, H); paper(c, 290, 70, 700, 560, "#fffdf4", -0.006f); label(c, T("Order of the day", "Auftrag des Tages"), 640, 122, 42, INK, Align::Center, 620); int d = today(); char b[24]; if (english) std::snprintf(b, sizeof b, "%d/%d/%d", d % 100, d / 100 % 100, d / 10000); else std::snprintf(b, sizeof b, "%d.%d.%d", d % 100, d / 100 % 100, d / 10000); text(c, b, 640, 162, 20, SOFT, Align::Center, 700);
    Img& im = pic(std::string(h.who) + "_read", "daily"); float k = std::min(210 / im.h, 170 / im.w); c.drawImage(im, 425 - im.w * k / 2, 412 - im.h * k, im.w * k, im.h * k); hand(c, english ? h.en : h.de, 560, 218, 31, INK, Align::Left, 390); box(c, english ? h.ruleEn : h.ruleDe, 560, 236, 392, 46, 20, SOFT, Align::Left, false, Family::Hand); text(c, T("Wanted, pays three times the price:", "Gesucht, bringt den dreifachen Preis:"), 560, 298, 18, INK, Align::Left, 700, 390);
    for (int i = 0; i < 2; i++) { const Thing& th = THING[gem(home, job.wish[i])]; Img& g = pic(th.img, "order"); float q = std::min(84 / g.h, 84 / g.w), x = 605 + i * 190; c.drawImage(g, x - g.w * q / 2, 356 - g.h * q / 2, g.w * q, g.h * q); hand(c, english ? th.en : th.de, x, 416, 21, INK, Align::Center, 182); }
    c.fillStyle("#f6e3b0"); c.beginPath(); c.roundRect(340, 448, 600, 54, 8); c.fill(); box(c, twistText(), 356, 450, 568, 50, 24, INK, Align::Center, true, Family::Hand); double best = Store::getNum("day" + std::to_string(today()), -1); if (best >= 0) text(c, T("Best today: ", "Heute bisher: ") + money((int)best), 640, 528, 20, "#a8741a", Align::Center, 700); button(c, GO, 390, 554, 260, 54, T("I'm in", "Bin dabei"), PRIMARY, true, 25); button(c, BACK, 680, 554, 210, 54, T("Back", "Zurück"), QUIET, true, 22);
  }
};
// what has been stolen, and what has taken its place
struct Album : State {
  float t = 0; int page = 0; enum { BACK = 1, TAB = 10, CELL = 100 };
  void enter(const Arg&) override { page = home < HOMES ? home : 0; focus(TAB + page); } void update(double dt) override { t += (float)dt; }
  void input(double) override { if (I::hit("back")) { A::sfx("put", 0.7f); Main::setState("route"); return; } int c = clicked(); if (c == BACK) { A::sfx("put", 0.7f); Main::setState("route"); } else if (c >= TAB && c < TAB + HOMES) { page = c - TAB; tidy(); A::sfx("page2", 0.7f); } }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(40, 20, 24, 0.62f)); c.fillRect(0, 0, W, H); paper(c, 30, 74, 1220, 566, "#fffdf4"); label(c, T("The fence's catalogue", "Katalog des Hehlers"), 40, 40, 34, "#fff3d2", Align::Left, 440);
    for (int i = 0; i < HOMES; i++) button(c, TAB + i, 500 + i * 190, 16, 180, 46, english ? std::string(HOME[i].en).substr(0, std::string(HOME[i].en).find(',')) : std::string(HOME[i].de).substr(0, std::string(HOME[i].de).find(',')), i == page ? PRIMARY : NORMAL, true, 19); int hot = hovered() - CELL;
    const char* rows[3] = {T("The real one", "Das Original"), T("Looks alike", "Sieht ähnlich aus"), T("Sheer cheek", "Reine Frechheit")}; for (int r = 0; r < 3; r++) { c.save(); c.translate(54, 168 + r * 152); c.rotate(-U::PI / 2); text(c, rows[r], 0, 0, 17, r == 0 ? "#a8741a" : r == 1 ? TEAL : RED, Align::Center, 700, 140); c.restore(); }
    for (int s = 0; s < SLOTS; s++) for (int r = 0; r < 3; r++) { int id = r == 0 ? gem(page, s) : fake(page, s, r - 1); bool have = Store::getNum((r ? "sold" : "got") + std::to_string(id), 0) > 0, lit = hot == s * 3 + r; float x = 82 + s * 144, y = 94 + r * 152; region(CELL + s * 3 + r, x, y, 136, 144); c.fillStyle(lit ? "#fbe3a4" : r == 0 ? "#f7ecca" : "#f1ead8"); c.beginPath(); c.roundRect(x, y, 136, 144, 8); c.fill(); if (lit) { c.strokeStyle(ORANGE); c.lineWidth(3); c.stroke(); } Img& im = have ? pic(THING[id].img, "album") : blurred(id, true); float k = std::min(122 / im.h, 112 / im.w), w = im.w * k, h = im.h * k; if (!have) c.globalAlpha(0.30f); if (have) c.drawImage(im, x + 68 - w / 2, y + 72 - h / 2, w, h); else c.drawImage(im, 0, 0, im.w, im.h, x + 68 - w / 2, y + 72 - h / 2, w, h); c.globalAlpha(1); }
    if (hot >= 0 && hot < 24) { int s = hot / 3, r = hot % 3, id = r == 0 ? gem(page, s) : fake(page, s, r - 1); bool have = Store::getNum((r ? "sold" : "got") + std::to_string(id), 0) > 0; const Thing& th = THING[id]; label(c, have ? (english ? th.en : th.de) : T("not yet", "noch nicht"), 60, 574, 25, INK, Align::Left, 560); if (have) text(c, r == 0 ? T("Worth ", "Wert: ") + money(th.price) : (english ? "“" : "„") + std::string(english ? th.news : th.neues) + (english ? "”" : "“"), 60, 612, 21, r == 0 ? "#a8741a" : SOFT, Align::Left, 600, 1150); else text(c, r == 0 ? T("Steal it to see it here.", "Erst klauen, dann bewundern.") : T("Leave it standing there and get away with it.", "Muss erst unbemerkt an seinem Platz stehen."), 60, 612, 20, SOFT, Align::Left, 600, 1150); }
    button(c, BACK, 540, 656, 200, 48, T("Back", "Zurück"), PRIMARY, true, 22);
  }
};
struct Help : State {
  float t = 0; void enter(const Arg&) override { focus(1); } void update(double dt) override { t += (float)dt; }
  void input(double) override { if (clicked() == 1 || I::hit("back")) { A::sfx("put", 0.7f); Main::setState("title"); } }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(40, 20, 24, 0.55f)); c.fillRect(0, 0, W, H); paper(c, 70, 34, 1140, 652); label(c, T("How to burgle politely", "Wie man höflich einbricht"), 640, 82, 42, INK, Align::Center, 1000);
    const char* what[6] = {T("Swap the treasures for rubbish from the crate and bring them to the window. The more alike things look, the better.", "Tausch die Schätze gegen Gerümpel aus der Kiste und bring sie zum Fenster. Je ähnlicher, desto besser."), T("People only remember what they saw last. So go in small steps: first the walrus, and once everybody is used to it, the child's drawing.", "Jeder erinnert sich nur an das, was er zuletzt gesehen hat. Also in kleinen Schritten: erst das Walross, und wenn das keinem mehr auffällt, das Kinderbild."), T("If somebody looks towards your arm: do not move! A still arm is only a coat hook. The space bar holds it.", "Schaut jemand zu deinem Arm: nicht bewegen! Ein stiller Arm ist nur ein Garderobenhaken. Die Leertaste hält ihn fest."), T("Not too much at once! One new thing goes unnoticed, three on the same side do not. And who checks the left cannot see the right.", "Nicht zu viel auf einmal! Eine neue Sache fällt nicht auf, drei auf derselben Seite schon. Und wer links nachsieht, sieht rechts nichts."), T("Just woken up, people see even less than usual. A good moment for something bold.", "Frisch aufgewacht sieht man noch schlechter als sonst. Ein guter Moment für etwas Dreistes."), T("Everybody sees badly in a way of their own. The little face above your hand tells you whether the swap would be noticed. Shift moves the arm slowly.", "Jeder sieht auf seine eigene Art schlecht. Das kleine Gesicht über deiner Hand verrät, ob der Tausch auffallen würde. Umschalttaste: Arm langsam.")};
    int a[6] = {0, 10, -2, -3, -4, 14};
    for (int i = 0; i < 6; i++) { float x = 104 + (i % 2) * 556, y = 128 + (i / 2) * 156; c.fillStyle("#f3dfae"); c.beginPath(); c.roundRect(x, y, 122, 138, 10); c.fill(); c.strokeStyle(INK); c.lineWidth(2); c.stroke(); auto fit = [&](const char* n, float cx, float cy, float w, float h) { Img& im = pic(n, "help"); float k = std::min(w / im.w, h / im.h); c.drawImage(im, cx - im.w * k / 2, cy - im.h * k / 2, im.w * k, im.h * k); }; float cx = x + 61, cy = y + 69;
      if (i == 0) { fit("clock", cx - 26, cy, 50, 120); fit("clock1", cx + 28, cy, 52, 120); } else if (i == 1) { fit("portrait", cx - 26, cy - 28, 56, 66); fit("portrait1", cx + 24, cy, 56, 66); fit("portrait2", cx - 16, cy + 34, 50, 60); } else if (a[i] == -2) { fit("hand", cx, cy, 108, 90); } else if (a[i] == -3) fit("lady_left", cx, cy, 108, 126); else if (a[i] == -4) fit("lady_nap", cx, cy, 108, 126); else fit("mus_left", cx, cy, 110, 120);
      box(c, what[i], x + 138, y, 392, 138, 22, INK, Align::Left, true, Family::Hand); }
    button(c, 1, 540, 616, 200, 50, T("Back", "Zurück"), PRIMARY, true, 23);
  }
};
struct Options : State {
  float t = 0; void enter(const Arg&) override { focus(1); } void update(double dt) override { t += (float)dt; }
  void input(double) override {
    int c = clicked(); if (c == 1 || I::hit("back")) { A::sfx("put", 0.7f); Main::setState("title"); return; } auto step = [](float v, int d) { return U::clamp(std::round(v * 10 + d) / 10, 0, 1); };
    if (c == 2 || c == 3) A::setMusicVol(step(A::musicVol, c == 2 ? -1 : 1)); if (c == 4 || c == 5) { A::setSfxVol(step(A::sfxVol, c == 4 ? -1 : 1)); A::voice("lady/hm"); } if (c == 6) Main::toggleFullscreen(); if (c == 7) { setEnglish(!english); A::voice("lady/usual"); } if (c == 6) A::sfx("put", 0.7f);
  }
  void draw(Canvas& c) override {
    picture(c, "title"); c.fillStyle(rgba(40, 20, 24, 0.5f)); c.fillRect(0, 0, W, H); paper(c, 340, 130, 600, 440); label(c, T("Options", "Optionen"), 640, 178, 42, INK, Align::Center);
    auto bar = [&](int id, float y, const char* n, float v) { text(c, n, 380, y + 22, 21, INK, Align::Left, 600, 210); button(c, id, 600, y, 44, 42, "–", QUIET, v > 0.01f, 22); button(c, id + 1, 856, y, 44, 42, "+", QUIET, v < 0.99f, 22); for (int i = 0; i < 10; i++) { c.fillStyle(i < std::lround(v * 10) ? css(RED) : rgba(43, 42, 38, 0.18f)); c.fillRect(656 + i * 19.2f, y + 9, 14, 24); } };
    bar(2, 226, T("Music", "Musik"), A::musicVol); bar(4, 290, T("Voice and sounds", "Stimme und Geräusche"), A::sfxVol); text(c, T("Full screen", "Vollbild"), 380, 376, 21); button(c, 6, 600, 354, 300, 42, Main::isFullscreen() ? T("On", "An") : T("Off", "Aus"), QUIET, true, 21); text(c, T("Language", "Sprache"), 380, 440, 21); button(c, 7, 600, 418, 300, 42, english ? "English" : "Deutsch", QUIET, true, 21); button(c, 1, 540, 496, 200, 50, T("Back", "Zurück"), PRIMARY, true, 23);
  }
};
// the police station, or the drive home and the same room twice
struct End : State {
  float t = 0; bool record = false; int before[SLOTS], star = NONE; enum { AGAIN = 1, HOME_, NEXT }; bool page = false;
  void enter(const Arg&) override {
    t = 0; page = !result.caught && !result.count; star = NONE; int most = 0; for (int i = 0; i < SLOTS; i++) { before[i] = gem(home, i); int r = result.there[i]; if (r != NONE && !isGem(r)) { int v = 1 + (r % 2) * 60 + (result.money / 100 + i * 37) % 53; if (v > most) most = v, star = r; } }   // the paper writes about one of the boldest
    A::music("", 0); A::sfx(result.caught ? "j_lost" : "j_won", 1); if (!result.caught) A::sfx("honk", 0.4f); std::string k = job.daily ? "day" + std::to_string(today()) : bestKey(home); double old = Store::getNum(k, -1); record = !result.caught && result.money > std::max(0., old); if (!result.caught && (record || old < 0)) Store::set(k, (double)result.money); if (!job.daily) { int m = moustaches(result); if (m > Store::getNum("stars" + k, 0)) Store::set("stars" + k, (double)m); if (m > 0 && Store::getNum("home" + std::to_string(home), 0) < 1) Store::set("home" + std::to_string(home), 1.0); } focus(result.caught || page ? AGAIN : NEXT);
  }
  void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (I::hit("back")) c = HOME_; if (c < 0) return; A::sfx("put", 0.7f); if (c == NEXT) { page = true; focus(moustaches(result) && !job.daily ? HOME_ : AGAIN); } else if (c == AGAIN) Main::setState("visit"); else if (c == HOME_) Main::setState(job.daily ? "title" : "route"); }
  std::string headline() const { if (star == NONE) return T("“Nothing ever happens here”, say locals", "„Hier passiert ja nie was“, sagen Anwohner"); return english ? THING[star].news : THING[star].neues; }
  void draw(Canvas& c) override {
    const char* away = job.daily ? T("To the title", "Zum Titel") : T("Next address", "Nächste Adresse");
    if (result.caught) { picture(c, "caught"); c.fillStyle(linear(0, 480, 0, 720).stop(0, rgba(30, 14, 16, 0)).stop(1, rgba(30, 14, 16, 0.85f))); c.fillRect(0, 480, W, 240); label(c, T("Caught!", "Erwischt!"), 640, 60, 62, RED, Align::Center); hand(c, home == 0 ? T("But she is quite sure it was the coat stand.", "Dabei ist sie ganz sicher: Es war der Garderobenständer.") : T("Luckily there was a witness. Again she points at the coat stand.", "Zum Glück gibt es eine Zeugin. Sie zeigt wieder auf den Garderobenständer."), 640, 602, 28, "#fbeecb", Align::Center, 1000); button(c, AGAIN, 390, 630, 240, 56, T("Once more", "Noch einmal"), PRIMARY, true, 25); button(c, HOME_, 650, 630, 240, 56, job.daily ? away : T("Other address", "Andere Adresse"), QUIET, true, 22); return; }
    if (!page) { static const char* AWAY[HOMES] = {"away", "away_cap", "away_mus", "away_art"}; picture(c, AWAY[home]); c.fillStyle(linear(0, 520, 0, 720).stop(0, rgba(20, 12, 26, 0)).stop(1, rgba(20, 12, 26, 0.85f))); c.fillRect(0, 520, W, 200); paper(c, 806, 598, 440, 96, PAPER, -0.012f); label(c, T("Got away with it!", "Davongekommen!"), 1026, 633, 38, INK, Align::Center, 410); hand(c, home == 0 ? T("She even waved.", "Sie hat sogar gewinkt.") : home == 1 ? T("The captain waves. So does the parrot.", "Der Kapitän winkt. Der Papagei auch.") : home == 2 ? T("The watchman waves. Such nice movers.", "Der Wächter winkt. Nette Möbelpacker.") : T("The painter waves. With fresh paint.", "Die Malerin winkt. Mit frischer Farbe."), 1026, 670, 25, SOFT, Align::Center, 410); button(c, NEXT, 500, 636, 280, 56, T("Spot the difference", "Finde den Unterschied"), PRIMARY, true, 25); return; }
    picture(c, "title"); c.fillStyle(rgba(40, 20, 24, 0.62f)); c.fillRect(0, 0, W, H); const float k = 0.45f; const Home& at = HOME[home]; for (int s = 0; s < 2; s++) { float x = s ? 660 : 44, y = 62; c.save(); c.translate(x + 288, y + 162); c.rotate(s ? 0.012f : -0.012f); c.translate(-288, -162); c.fillStyle("#fffdf4"); c.fillRect(-12, -12, 600, 390); c.restore(); c.save(); c.translate(x, y); c.clipRect(0, 0, W * k, 630 * k + 40); c.scale(k, k); drawRoom(c, home, s ? result.there : before, nullptr, s ? "after" : "before"); Img& im = pic(std::string(at.who) + "_read", s ? "after" : "before"); float K = at.tall / at.px, w = im.w * K, h = im.h * K; c.drawImage(im, 640 - w / 2, 622 - h, w, h); c.restore(); label(c, s ? T("AFTER", "NACHHER") : T("BEFORE", "VORHER"), x + 288, y + 348, 30, s ? RED : TEAL, Align::Center); }
    paper(c, 44, 466, 1192, 170); int m = moustaches(result); label(c, headline(), 640, 502, 29, INK, Align::Center, 1150); text(c, T("Haul", "Beute"), 90, 556, 20, SOFT, Align::Left, 600, 150); label(c, money(result.money), 90, 592, 34, "#a8741a", Align::Left, 236); text(c, T("Treasures", "Schätze"), 350, 556, 20, SOFT, Align::Left, 600, 140); label(c, std::to_string(result.count) + T(" of 8", " von 8"), 350, 592, 34, INK, Align::Left, 160); text(c, T("Cheek", "Frechheit"), 540, 556, 20, SOFT, Align::Left, 600, 140); label(c, std::to_string(result.cheek) + " %", 540, 592, 34, TEAL, Align::Left, 150); for (int i = 0; i < 3; i++) moustache(c, 790 + i * 128, 584, 104, i < m); if (record) text(c, T("New record", "Neuer Rekord"), 235, 556, 18, RED, Align::Center, 700, 120);
    if (m < 3) hand(c, m < 1 ? T("First moustache: get away with something", "Erster Schnurrbart: mit irgendetwas davonkommen") : m < 2 ? T("Second moustache: take all eight treasures", "Zweiter Schnurrbart: alle acht Schätze") : T("Third moustache: all eight and 75 % cheek", "Dritter Schnurrbart: alle acht und 75 % Frechheit"), 918, 622, 20, SOFT, Align::Center, 560); button(c, AGAIN, 390, 652, 240, 52, T("Once more", "Noch einmal"), m ? QUIET : PRIMARY, true, 24); button(c, HOME_, 650, 652, 240, 52, away, m ? PRIMARY : QUIET, true, 22);
  }
};
// the last picture: he has not noticed a thing
struct Finale : State {
  float t = 0; enum { NEXT = 1, AGAIN }; void enter(const Arg&) override { t = 0; A::music("usual_title", 0.8f); A::sfx("j_won", 0.8f); focus(NEXT); } void update(double dt) override { t += (float)dt; }
  void input(double) override { int c = clicked(); if (c < 0) return; A::sfx("put", 0.7f); if (c == AGAIN) Main::setState("den"); else Main::setState("title"); }
  void draw(Canvas& c) override {
    picture(c, "revenge"); paper(c, 36, 34, 470, 200, "#fffdf4", -0.012f); label(c, T("All as usual!", "Alles wie immer!"), 270, 82, 42, INK, Align::Center, 430); hand(c, T("Finally a quiet evening with the loot.", "Endlich ein ruhiger Abend mit der Beute."), 270, 124, 25, SOFT, Align::Center, 430); int n = result.count; text(c, std::to_string(n) + T(" of 8 are still real, worth ", " von 8 sind noch echt, Wert ") + money(result.money), 270, 160, 20, "#a8741a", Align::Center, 700, 430); for (int i = 0; i < 3; i++) moustache(c, 190 + i * 80, 200, 66, n >= 4 + 2 * i);
    c.fillStyle(linear(0, 560, 0, 720).stop(0, rgba(20, 12, 26, 0)).stop(1, rgba(20, 12, 26, 0.8f))); c.fillRect(0, 560, W, 160); button(c, NEXT, 390, 648, 240, 52, T("Lovely", "Wie schön"), PRIMARY, true, 24); button(c, AGAIN, 650, 648, 240, 52, T("Once more", "Noch einmal"), QUIET, true, 22);
  }
};
}  // namespace
void initMenus() { ease = std::max(0, std::min(2, (int)Store::getNum("ease", 1))); registerState("title", new Title); registerState("options", new Options); registerState("help", new Help); registerState("end", new End); registerState("route", new Route); registerState("daily", new Daily); registerState("album", new Album); registerState("finale", new Finale); }
}  // namespace AU
