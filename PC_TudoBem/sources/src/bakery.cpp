// TUDO BEM?: behind the counter – hear an order, put it on the tray, on the third day also name the sum
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"

namespace I = Input;

namespace TB {
using namespace UI;
static const int ROUNDS = 8;

struct Bakery : State {
  enum Phase { PICK, COME, ORDER, SUM, LEAVE, OVER } ph = PICK;
  int day = 0, round = 0, right = 0, misses = 0; bool summed = false, sumMiss = false;
  float t = 0, shake = 0; int listened = 0; bool shown_ = false;
  std::vector<int> list; std::vector<int> tray;           // number of every ware
  const Order* o = nullptr; const Thanks* last = nullptr;
  std::vector<int> sums; int badSum = -1;
  std::string note; int stars_ = 0; std::vector<std::string> prizes;

  void enter(const Arg&) override { ph = PICK; t = 0; A::hush(); A::music("pao_quentinho", 0.7f); focus(20); if (Test::autoplay) start(std::max(0, std::min(2, Test::level))); }
  void start(int d) {
    day = d; round = 0; right = 0; list.clear(); prizes.clear();
    for (int i = 0; i < (int)Content::orders.size(); i++) if (Content::orders[i].level == day + 1) list.push_back(i);
    std::shuffle(list.begin(), list.end(), U::rngEngine);
    come();
  }
  void come() {
    o = &Content::orders[list[round]]; ph = COME; t = 0; misses = 0; listened = 1; shown_ = false; summed = sumMiss = false; last = nullptr; note.clear(); badSum = -1;
    tray.assign(Content::wares.size(), 0);
    A::hush();
  }
  int total() const { int s = 0; for (auto& w : o->want) s += Content::wares[w.first].price * w.second; return s; }
  bool complete() const { std::vector<int> n(tray.size(), 0); for (auto& w : o->want) n[w.first] += w.second; return n == tray; }
  void reaction(bool good) { for (auto& k : Content::thanks) if (k.who == o->who && k.good == good) { last = &k; A::say(o->who, k.pt); } }
  void serve() {
    if (complete()) {
      A::sfx("right", 0.6f);
      if (day == 2) {
        ph = SUM; t = 0; badSum = -1; sums = {total()};
        static const int D[6] = {-10, 10, 1, -1, 3, 5};
        while (sums.size() < 3) { int s = total() + D[U::randi(0, 5)]; if (s > 1 && std::find(sums.begin(), sums.end(), s) == sums.end()) sums.push_back(s); }
        std::shuffle(sums.begin(), sums.end(), U::rngEngine);
      } else leave();
    } else {
      misses++; shake = 0.4f; A::sfx("wrong", 0.5f); reaction(false); shown_ = misses > 1;
      // what is wrong, without giving the answer away at once
      int more = 0, less = 0; std::vector<int> n(tray.size(), 0); for (auto& w : o->want) n[w.first] += w.second;
      for (size_t i = 0; i < n.size(); i++) { more += std::max(0, tray[i] - n[i]); less += std::max(0, n[i] - tray[i]); }
      note = more && less ? tr("Da liegt etwas Falsches auf dem Tablett.", "There is something wrong on the tray.") : more ? tr("Das ist zu viel.", "That is too much.") : tr("Da fehlt noch etwas.", "Something is still missing.");
    }
  }
  void leave() { ph = LEAVE; t = 0; if (!misses && !sumMiss) right++; reaction(true); Gfx::burst(640, 330, Rgb(226, 160, 52), 10, 180); }
  void over() {
    ph = OVER; t = 0;
    stars_ = right >= ROUNDS - 1 ? 3 : right >= ROUNDS - 3 ? 2 : right >= 2 ? 1 : 0;
    if (!stars_) stars_ = 1;
    Progress::setStars("padaria", day, stars_);
    if (Progress::addSticker("acordeao")) prizes.push_back("acordeao");
    if (day >= 1 && Progress::addSticker("araucaria")) prizes.push_back("araucaria");
    A::sfx("found", 0.7f);
  }
  void input(double) override {
    int c = clicked();
    if (Test::autoplay && t > 0.6f && ph != PICK && ph != OVER) {
      if (ph == ORDER) { for (auto& w : o->want) tray[w.first] = w.second; serve(); } else if (ph == SUM) { A::say(fem() ? "f" : "m", "São " + ptNumber(total()) + " reais."); leave(); } else if (ph == LEAVE && t > 1) { if (++round < ROUNDS) come(); else over(); }
      return;
    }
    if (backPressed(c)) { A::hush(); A::sfx("back"); if (ph == PICK) Main::setState("vila"); else { ph = PICK; t = 0; } return; }
    if (ph == PICK) { if (c >= 20 && c < 23) { A::sfx("ok"); start(c - 20); } return; }
    if (ph == OVER) { if (c == 1) { A::sfx("ok"); if (day < 2 && c == 1) start(day + 1); else start(day); } if (c == 2) { A::sfx("ok"); Main::setState("vila"); } if (c == 3) { A::sfx("ok"); start(day); } return; }
    if (Lex::click(c)) return;
    if (c == 10) { A::say(o->who, g(o->pt)); listened++; }
    if (c == 11) { A::say(o->who, g(o->pt), true); listened++; }
    if (c == 12) { shown_ = true; A::sfx("tap"); }
    if (ph == ORDER) {
      if (c >= 100 && c < 100 + (int)tray.size()) { int i = c - 100, n = 0; for (int k : tray) n += k > 0; if (tray[i] < 9 && (tray[i] || n < 5)) { tray[i]++; A::sfx("drop", 0.6f, 0, 0.95f + tray[i] * 0.05f); note.clear(); } }
      if (c >= 200 && c < 200 + (int)tray.size() && tray[c - 200]) { tray[c - 200]--; A::sfx("tap", 0.5f); note.clear(); }
      if (c == 13 || I::pressed.count("Space")) serve();
    }
    if (ph == SUM && c >= 300 && c < 303 && c - 300 != badSum) {
      if (sums[c - 300] == total()) { A::sfx("right", 0.6f); leave(); A::hush(); A::say(fem() ? "f" : "m", "São " + ptNumber(total()) + " reais."); if (last) A::sayNext(o->who, last->pt); }
      else { badSum = c - 300; sumMiss = true; A::sfx("wrong", 0.5f); shake = 0.4f; }
    }
  }
  void update(double dt) override {
    t += (float)dt; shake = std::max(0.f, shake - (float)dt); Gfx::fxUpdate((float)dt);
    if (ph == COME && t > 0.45f) { ph = ORDER; t = 0; A::say(o->who, g(o->pt)); }
    if (ph == LEAVE && t > 1.2f && !A::speaking() && !Lex::open() && !Test::autoplay) { if (++round < ROUNDS) come(); else over(); }
  }

  void ware(Canvas& ctx, int i, float x, float y, float w, float h) {
    auto& q = Content::wares[i];
    region(100 + i, x, y, w, h, ph == ORDER);
    bool hov = hovered() == 100 + i, down = pressed(100 + i);
    float o_ = down ? 3 : 0;
    if (!down) shape(ctx, x + 4, y + 4, w, h, "rgba(34,24,16,0.55)", nullptr, 0);
    shape(ctx, x + o_, y + o_, w, h, hov ? "#fffaf0" : "#f8e6c0", INK, hov ? 3.5f : 2.5f);
    Gfx::picture(ctx, Gfx::image("ware/" + q.id + ".png"), x + w / 2 + o_, y + 48 + o_, w - 30, 74);
    plain(ctx, q.one, x + w / 2 + o_, y + h - 17 + o_, 16, INK, Align::Center, 800, w - 10);
    if (day == 2) { shape(ctx, x + w - 42 + o_, y + 5 + o_, 38, 24, OCHRE, INK, 1.8f, 0.7f); plain(ctx, std::to_string(q.price), x + w - 23 + o_, y + 18 + o_, 17, INK, Align::Center, 800); }
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "padaria", ph == PICK || ph == OVER ? 0.35f : 0);
    if (ph == PICK) { drawPick(ctx); return; }
    if (ph == OVER) { drawOver(ctx); return; }
    // the customer behind the counter
    float in = ph == COME ? 1 - std::min(1.f, t / 0.45f) : ph == LEAVE && t > 0.9f && !A::speaking() ? std::min(1.f, (t - 0.9f) * 3) : 0;
    float bob = A::speaker() == o->who ? std::fabs(std::sin(Main::clock() * 9)) * 4 : 0;
    ctx.save(); ctx.clipRect(0, 0, W, 566);
    Gfx::picture(ctx, Gfx::image("fig/" + o->who + ".png"), 640 + in * 500, 568 + bob, 330, 330, 1, 1);
    ctx.restore();
    // the wares left and right
    const float w = 128, h = 118;
    for (int i = 0; i < (int)Content::wares.size() && i < 12; i++) {
      int side = i >= 6, k = i % 6;
      ware(ctx, i, side ? 1006 + (k % 2) * (w + 8) : 10 + (k % 2) * (w + 8), 84 + (k / 2) * (h + 10), w, h);
    }
    // what is being said
    const float bx = 296, bw = 688;
    paper(ctx, bx, 76, bw, 150, nullptr, 6);
    const std::string said = last && ph != ORDER ? g(last->pt) : last && A::speaking() && !shown_ ? g(last->pt) : g(o->pt);
    bool open = shown_ || ph == LEAVE || ph == SUM || (last && A::speaking());
    if (open) {
      Lex::sentence(ctx, said, bx + 20, 82, bw - 40, 62, 23, Align::Center, true);
      box(ctx, last && said == g(last->pt) ? g(last->de) : g(o->de), bx + 10, 144, bw - 20, 26, 16, SOFT, Align::Center, 700, true);
    } else {
      bool talk = A::speaker() == o->who;
      for (int i = 0; i < 9; i++) { float a = talk ? 0.35f + 0.65f * std::fabs(std::sin(Main::clock() * 7 + i * 1.7)) : 0.16f; shape(ctx, 640 - 124 + i * 28, 126 - 24 * a, 14, 48 * a, i % 3 == 1 ? OCHRE : i % 3 ? RED : TEAL, INK, 2, 0.8f); }
    }
    button(ctx, 10, bx + 20, 176, 190, 44, tr("   Noch mal", "   Again"), QUIET, ph == ORDER || ph == SUM, 17); speakerIcon(ctx, bx + 48, 199, 20, INK, A::speaker() == o->who);
    button(ctx, 11, bx + 224, 176, 150, 44, tr("Langsam", "Slowly"), QUIET, ph == ORDER || ph == SUM, 17);
    button(ctx, 12, bx + bw - 210, 176, 190, 44, tr("Text zeigen", "Show text"), QUIET, ph == ORDER && !shown_, 17);
    // the tray on the counter
    float sx = shake > 0 ? std::sin(shake * 60) * 7 * shake : 0;
    if (ph == SUM) {
      paper(ctx, 200, 568, 880, 136, nullptr, 6);
      plain(ctx, tr("Rechne zusammen und nenn den Preis:", "Add it up and say the price:"), 640, 594, 20, INK, Align::Center, 800);
      for (int i = 0; i < 3; i++) button(ctx, 300 + i, 220 + i * 284.f, 618, 272, 66, "São " + ptNumber(sums[i]) + " reais.", badSum == i ? WRONGS : TILE, badSum != i, 20);
    } else {
      shape(ctx, 206 + sx, 574, 800, 122, "#7a4a2c", INK, 3.5f); shape(ctx, 220 + sx, 586, 772, 98, "#c98d4e", INK, 2.5f);
      int n = 0; for (int k : tray) n += k > 0;
      if (!n) plain(ctx, tr("Tippe an, was bestellt wurde. Es kommt auf dieses Tablett.", "Tap what was ordered. It goes on this tray."), 606 + sx, 635, 20, "#5a3a22", Align::Center, 800);
      int j = 0;
      for (int i = 0; i < (int)tray.size(); i++) if (tray[i]) {
        float x = 606 + sx + (j++ - (n - 1) / 2.f) * 150;
        region(200 + i, x - 70, 586, 140, 98, ph == ORDER);
        if (hovered() == 200 + i) shape(ctx, x - 70, 588, 140, 94, "rgba(255,255,255,0.3)", nullptr, 0);
        Gfx::picture(ctx, Gfx::image("ware/" + Content::wares[i].id + ".png"), x - 8, 634, 108, 88);
        if (tray[i] > 1) { ctx.beginPath(); ctx.arc(x + 48, 610, 19, 0, U::TAU); ctx.fillStyle(RED); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.stroke(); plain(ctx, std::to_string(tray[i]), x + 48, 611, 22, CREAM, Align::Center, 800); }
      }
      button(ctx, 13, 1030, 588, 230, 82, tr("BITTE SCHÖN!", "HERE YOU ARE!"), PRIMARY, ph == ORDER && n > 0, 24);
      if (!note.empty() && ph == ORDER) { paper(ctx, 400, 512, 480, 46, "rgba(226,160,52,0.4)", 5, 3); plain(ctx, note, 640, 536, 19, INK, Align::Center, 800, 460); }
    }
    // how it is going
    for (int i = 0; i < ROUNDS; i++) { float x = 1246 - (ROUNDS - 1 - i) * 30.f; ctx.beginPath(); ctx.arc(x, 42, 11, 0, U::TAU); ctx.fillStyle(i < round ? OCHRE : i == round ? RED : CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.stroke(); }
    backButton(ctx);
    paper(ctx, 92, 16, 178, 50, nullptr, 4, 2.5f);
    plain(ctx, tr("Sofort richtig: ", "Right first time: ") + std::to_string(right), 181, 42, 17, INK, Align::Center, 800, 164);
    Gfx::fxDraw(ctx);
    Lex::popup(ctx);
    cursor(ctx);
  }
  void drawPick(Canvas& ctx) {
    const char* N[3] = {tr("Der erste Tag", "The First Day"), tr("Wochenende", "Weekend"), tr("Mit Kasse", "At the Register")};
    const char* D[3] = {tr("Eine Sache nach der anderen. Achte auf „um“ und „uma“.", "One thing at a time. Watch out for “um” and “uma”."), tr("Mehrere Sachen und Zahlen bis fünf: dois, duas, três …", "Several things, and numbers up to five: dois, duas, três …"), tr("Lange Bestellungen mit Extrawünschen. Am Ende nennst du den Preis.", "Long orders with special requests. At the end you say the price.")};
    paper(ctx, 190, 70, 900, 600, nullptr, 9);
    title(ctx, tr("Hinter der Theke", "Behind the Counter"), W / 2, 126, 42, RED);
    plain(ctx, tr("Hör zu, was die Leute möchten, und stell es ihnen hin.", "Listen to what people want and put it in front of them."), W / 2, 176, 21, INK, Align::Center, 700, 840);
    for (int i = 0; i < 3; i++) {
      float y = 214 + i * 146;
      button(ctx, 20 + i, 230, y, 820, 128, "", QUIET);
      plain(ctx, N[i], 262, y + 38, 27, INK, Align::Left, 800);
      box(ctx, D[i], 262, y + 58, 560, 58, 19, SOFT, Align::Left, 700);
      stars(ctx, 938, y + 64, 21, Progress::stars("padaria", i));
    }
    backButton(ctx);
    cursor(ctx);
  }
  void drawOver(Canvas& ctx) {
    paper(ctx, 240, 80, 800, 580, nullptr, 9);
    title(ctx, stars_ == 3 ? "Excelente!" : stars_ == 2 ? "Muito bem!" : "Bom trabalho!", W / 2, 142, 46, RED);
    plain(ctx, std::to_string(right) + tr(" von ", " of ") + std::to_string(ROUNDS) + tr(" Bestellungen waren sofort richtig.", " orders were right the first time."), W / 2, 196, 22, INK, Align::Center, 700);
    stars(ctx, W / 2, 262, 36 * std::min(1.f, t * 3) + 1, stars_);
    if (!prizes.empty()) {
      plain(ctx, tr("Neu in deinem Stickeralbum", "New in your sticker album"), W / 2, 330, 20, SOFT, Align::Center, 800);
      for (size_t i = 0; i < prizes.size(); i++) { float x = W / 2 + (i - (prizes.size() - 1) / 2.f) * 240; Gfx::sticker(ctx, prizes[i], x, 420, 200, 140); if (auto* s = Content::sticker(prizes[i])) plain(ctx, s->title, x, 508, 19, INK, Align::Center, 800); }
    } else box(ctx, stars_ == 3 ? tr("Seu Ivo zwirbelt zufrieden seinen Schnurrbart.", "Seu Ivo happily twirls his mustache.") : tr("Für mehr Sterne muss die Bestellung gleich beim ersten Mal stimmen. „Langsam“ hilft und kostet nichts.", "For more stars, you need to get the order right the first time. “Slowly” helps and costs nothing."), 300, 340, 680, 120, 22, INK, Align::Center, 700, true);
    button(ctx, 2, day < 2 ? 280 : 410, 560, 220, 66, tr("INS DORF", "TO THE VILLAGE"), QUIET, true, 21);
    button(ctx, 3, day < 2 ? 520 : 650, 560, 220, 66, tr("NOCH MAL", "PLAY AGAIN"), day < 2 ? NORMAL : PRIMARY, true, 21);
    if (day < 2) button(ctx, 1, 760, 560, 240, 66, tr("NÄCHSTER TAG", "NEXT DAY"), PRIMARY, true, 21);
    Gfx::fxDraw(ctx);
    cursor(ctx);
  }
};
void initBakery() { registerState("padaria", new Bakery()); }
}  // namespace TB
