// TUDO BEM?: Hilde's notebook – the words, practice with a memory for what is still hard, the recipes
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace TB {
using namespace UI;

struct Notebook : State {
  int tab = 0, st = 0, page = 0, ownPage = 0, rec = 0, from = 0; bool ownOpen = false; std::string back; float t = 0;
  struct Part { std::string id, title; };
  std::vector<std::vector<Part>> parts;       // the pages of every station
  std::vector<Vocab::Card> own;
  static constexpr int PER = 16;
  void enter(const Arg& a) override {
    back = a.back.empty() ? "vila" : a.back; from = a.level; tab = a.id == "rezept" ? 1 : a.id == "verben" ? 2 : 0; t = 0;
    parts.clear();   // (the language may have changed)
    for (auto& q : Content::stations) {
      parts.emplace_back();
      for (int i : q.scenes) parts.back().push_back({Content::scenes[i].id, Content::scenes[i].title});
      parts.back().push_back({q.game, q.gameLabel});
    }
    st = back == "title" ? (int)Store::getNum("station", 0) : from;
    ownOpen = a.id == "eigene"; ownPage = 0; rec = st;
    reload();
    while (rec > 0 && !has(rec)) rec--;
    pick(); Verbs::tabEnter();
    A::hush(); A::music("cafe_colonial", 0.5f);
  }
  void reload() { own.clear(); for (auto& w : Vocab::ownWords()) own.push_back(Vocab::cardOf(w)); ownPage = 0; }
  void pick() { page = 0; for (int i = 0; i < (int)parts[st].size(); i++) if (open(i)) page = i; }
  bool open(int p) const { auto& id = parts[st][p].id; return Content::scene(id) ? Progress::hearts(id) > 0 : Progress::starSum(id) > 0; }
  bool has(int r) const { return stationDone(r); }      // the last conversation of a station brings its recipe
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::hush(); A::sfx("back"); Main::setState(back, {"", "", from}); return; }
    if (c == 1 || c == 2 || c == 9) { tab = c == 9 ? 2 : c - 1; if (tab == 2) Verbs::tabEnter(); if (tab == 0) reload(); A::sfx("page"); return; }
    if (c == 3) { A::sfx("ok"); Main::setState(tab == 2 ? "verben" : "ueben", {"", back, from}); return; }
    if (tab == 2) { Verbs::tabInput(c, back, from); return; }
    if (tab == 1) { if (c == 4 || c == 5) { rec = (rec + (c == 4 ? 7 : 1)) % 8; A::sfx("page"); } if (c >= 30 && c < 38) { rec = c - 30; A::sfx("page"); } return; }
    if (c == 4 || c == 5) { st = (st + (c == 4 ? 7 : 1)) % 8; ownOpen = false; pick(); A::sfx("page"); }
    if (c == 6) { ownOpen = true; A::sfx("page"); }
    if (c == 7 || c == 8) { int n = std::max(1, ((int)own.size() + PER - 1) / PER); ownPage = (ownPage + (c == 7 ? n - 1 : 1)) % n; A::sfx("page"); }
    if (c >= 10 && c < 10 + (int)parts[st].size()) { page = c - 10; ownOpen = false; A::sfx("page"); }
    if (c >= 7000) { Verbs::show(c - 7000); tab = 2; A::sfx("page"); return; }
    if (c >= 1000 && c < 1000 + (int)Content::words.size()) A::say("vok", Content::words[c - 1000].pt);
    if (c >= 3000 && c < 3000 + (int)own.size() && A::has("vok", own[c - 3000].audio)) A::say("vok", own[c - 3000].audio);
    if (c >= 5000 && c < 5000 + (int)own.size()) { Vocab::remove(own[c - 5000].pt); own.erase(own.begin() + (c - 5000)); A::sfx("back", 0.6f); if (ownPage * PER >= (int)own.size()) ownPage = std::max(0, ownPage - 1); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "cozinha", 0.4f);
    paper(ctx, 40, 90, 1200, 610, nullptr, 9);
    title(ctx, tr("Hildes Heft", "Hilde’s Notebook"), 100, 46, en() ? 34 : 38, OCHRE, Align::Left);
    button(ctx, 1, 474, 18, 130, 56, tr("WÖRTER", "WORDS"), tab == 0 ? PRIMARY : QUIET, true, 20);
    button(ctx, 9, 612, 18, 130, 56, tr("VERBEN", "VERBS"), tab == 2 ? PRIMARY : QUIET, true, 20);
    button(ctx, 2, 750, 18, 130, 56, tr("REZEPTE", "RECIPES"), tab == 1 ? PRIMARY : QUIET, true, 20);
    if (tab == 2) button(ctx, 3, 900, 18, 340, 56, tr("VERBEN BILDEN", "BUILD VERBS"), NORMAL, true, 20); else {
    auto all = Vocab::cards();
    int ready = 0; for (auto& k : all) ready += Vocab::ready(k);
    button(ctx, 3, 900, 18, 340, 56, ready > 1 ? tr("ÜBEN: ", "PRACTICE: ") + std::to_string(ready) + tr(" Wörter warten", " words waiting") : tr("ÜBEN", "PRACTICE"), NORMAL, all.size() >= 4, 20);
    }
    if (tab == 0) words(ctx); else if (tab == 1) recipe(ctx); else Verbs::tabDraw(ctx);
    backButton(ctx);
    cursor(ctx);
  }
  void entry(Canvas& ctx, const Vocab::Card& w, int i, int id, bool canRemove, int removeId) {
    const float h = 72; float x = 350 + (i / 8) * 442, y = 108 + (i % 8) * h;
    region(id, x, y, 432, h - 6, true);
    if (hovered() == id) shape(ctx, x, y, 432, h - 6, "rgba(226,160,52,0.35)", nullptr, 0);
    std::string vw = w.pt.rfind("eu ", 0) == 0 ? w.pt.substr(3) : w.pt; int verb = vw.find(' ') == std::string::npos ? Verbs::of(vw) : -1;
    speakerIcon(ctx, x + 22, y + 30, 20, A::speaking() && hovered() == id ? RED : SOFT, false);
    plain(ctx, w.pt, x + 44, y + 20, 21, INK, Align::Left, 800, canRemove ? 250 : 300);
    plain(ctx, w.de + (w.hint.empty() ? "" : "  (" + w.hint + ")"), x + 44, y + 46, 16.5f, SOFT, Align::Left, 700, verb >= 0 ? (canRemove ? 250 : 296) : canRemove ? 330 : 380);
    if (verb >= 0) button(ctx, 7000 + verb, x + (canRemove ? 306 : 350), y + 26, 76, 40, tr("FORMEN", "FORMS"), QUIET, true, 14);
    float bx = x + (canRemove ? 318 : 368);
    for (int b = 0; b < 5; b++) { ctx.beginPath(); ctx.arc(bx + b * 13, y + 19, 4.6f, 0, U::TAU); ctx.fillStyle(b < Vocab::box(w) ? LEAF : "rgba(107,85,64,0.25)"); ctx.fill(); }
    if (canRemove) button(ctx, removeId, x + 388, y + 6, 42, 42, "×", QUIET, true, 24);
    ctx.strokeStyle("rgba(34,28,24,0.16)"); ctx.lineWidth(1.5); ctx.beginPath(); ctx.moveTo(x + 6, y + h - 5); ctx.lineTo(x + 426, y + h - 5); ctx.stroke();
  }
  void words(Canvas& ctx) {
    // the station, its pages, and the words of the player
    button(ctx, 4, 60, 108, 46, 52, "<", QUIET, true, 24); button(ctx, 5, 282, 108, 46, 52, ">", QUIET, true, 24);
    plain(ctx, std::to_string(st + 1) + "  " + Content::stations[st].title, 194, 135, 19, RED, Align::Center, 800, 166);
    for (int i = 0; i < (int)parts[st].size(); i++) button(ctx, 10 + i, 60, 172 + i * 62, 268, 54, parts[st][i].title, !ownOpen && page == i ? NORMAL : QUIET, open(i), 18);
    button(ctx, 6, 60, 496, 268, 60, own.empty() ? tr("MEINE WÖRTER", "MY WORDS") : tr("MEINE WÖRTER (", "MY WORDS (") + std::to_string(own.size()) + ")", ownOpen ? PRIMARY : QUIET, true, 19);
    box(ctx, tr("Tippe auf ein Wort, um es zu hören. Die Punkte zeigen, wie sicher es sitzt.", "Tap a word to hear it. The dots show how well you know it."), 64, 566, 260, 120, 18, SOFT, Align::Left, 700);
    if (ownOpen) {
      if (own.empty()) { title(ctx, tr("Meine Wörter", "My Words"), 780, 236, 34, RED); box(ctx, tr("Hier sammelst du, was du dir selbst merken willst. Tippe im Gespräch oder in einem Spiel auf irgendein Wort in einem Satz und dann auf „+ In mein Heft“.\nBeim Üben kommen deine Wörter mit dran.", "Here you collect the words you want to remember. In a conversation or a game, tap any word in a sentence and then “+ To my notebook”.\nYour words will also come up when you practice."), 520, 280, 520, 220, 22, INK, Align::Center, 700); return; }
      int n = ((int)own.size() + PER - 1) / PER, per = n > 1 ? PER - 2 : PER; (void)per;
      for (int i = ownPage * PER; i < std::min((ownPage + 1) * PER, (int)own.size()); i++) entry(ctx, own[i], i - ownPage * PER, 3000 + i, true, 5000 + i);
      if (n > 1) { button(ctx, 7, 60, 628, 60, 50, "<", QUIET, true, 24); button(ctx, 8, 268, 628, 60, 50, ">", QUIET, true, 24); plain(ctx, tr("Seite ", "Page ") + std::to_string(ownPage + 1) + tr(" von ", " of ") + std::to_string(n), 194, 654, 18, INK, Align::Center, 800); }
      return;
    }
    if (!open(page)) { lock(ctx, 780, 330, 80, "#8b7355"); box(ctx, tr("Diese Seite ist noch leer. Sie füllt sich mit dem Gespräch oder dem Spiel, das dazugehört.", "This page is still empty. It fills up with the conversation or the game that belongs to it."), 560, 400, 440, 100, 21, INK, Align::Center, 700); return; }
    int i = 0; for (auto& w : Content::words) if (w.scene == parts[st][page].id && i < PER) entry(ctx, Vocab::cardOf(w), i++, 1000 + w.index, false, 0);
  }
  void recipe(Canvas& ctx) {
    static const char* NTH_DE[8] = {"erste", "zweite", "dritte", "vierte", "fünfte", "sechste", "siebte", "achte"}; static const char* NTH_EN[8] = {"first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth"}; const char** NTH = en() ? NTH_EN : NTH_DE;
    static const char* PIC[8] = {"ware/cuca.png", "sticker/brigadeiro.png", "ware/queijinho.png", "sticker/feijoada.png", "zeug/queijo.png", "zeug/panela.png", "", "sticker/castanha.png"};
    const Recipe& r = Content::recipes[rec];
    // Hilde's sentence: every page has one word on its back
    shape(ctx, 126, 630, 1028, 56, "rgba(226,160,52,0.25)", INK, 2);
    button(ctx, 4, 58, 630, 56, 56, "<", QUIET, true, 26); button(ctx, 5, 1166, 630, 56, 56, ">", QUIET, true, 26);
    float x = 150;
    for (int i = 0; i < 8; i++) {
      bool h = has(i); std::string w = h ? Content::recipes[i].word : "?";
      region(30 + i, x, 632, 124, 52);
      if (i == rec) shape(ctx, x, 636, 120, 44, "rgba(255,255,255,0.55)", nullptr, 0);
      plain(ctx, w, x + 60, 659, h ? 23 : 20, h ? RED : "#8b7355", Align::Center, 800, 116);
      x += 124;
    }
    if (!has(rec)) {
      lock(ctx, W / 2, 270, 80, "#8b7355");
      title(ctx, std::string(tr("Die ", "The ")) + NTH[rec] + tr(" Seite fehlt noch", " page is still missing"), W / 2, 360, 34, RED);
      box(ctx, tr("Sie liegt bei ", "It is with ") + r.from + ", " + Content::stations[rec].title + ".", 390, 400, 500, 70, 22, INK, Align::Center, 700);
      return;
    }
    title(ctx, r.title, 80, 134, 36, RED, Align::Left);
    plain(ctx, r.what + tr(". Von ", ". From ") + r.from + ".", 80, 176, 19, SOFT, Align::Left, 700, 960);
    if (*PIC[rec]) Gfx::picture(ctx, Gfx::image(PIC[rec]), 1140, 168, 170, 140);
    float y = 216, step = std::min(39.f, 400.f / r.parts.size());
    for (auto& p : r.parts) { plain(ctx, p.first, 80, y, 18, TEAL, Align::Left, 800, 236); plain(ctx, p.second, 326, y, 18, INK, Align::Left, 700, 322); y += step; }
    y = 244;
    for (size_t i = 0; i < r.steps.size(); i++) { title(ctx, std::to_string(i + 1), 672, y + 25, 30, RED, Align::Center); box(ctx, r.steps[i], 706, y, 500, 60, 19, INK, Align::Left, 600); y += 68; }
    plain(ctx, tr("„", "“") + r.hilde + tr("“", "”"), 706, y + 18, 20, "#8a5a14", Align::Left, 800, 500);
  }
};

/* ---------- practice ---------- */
struct Practice : State {
  std::string back; int from = 0; std::vector<Vocab::Card> list, choice; int at = 0, right = 0, kind = 0, picked = -1; float t = 0; bool over = false;
  void enter(const Arg& a) override {
    back = a.back; from = a.level; at = right = 0; over = false; t = 0; list.clear();
    A::music("cafe_colonial", 0.4f);
    auto v = Vocab::cards();
    std::shuffle(v.begin(), v.end(), U::rngEngine);
    // first what is due, the shakiest words before the others
    std::stable_sort(v.begin(), v.end(), [&](const Vocab::Card& x, const Vocab::Card& y) { bool dx = Vocab::ready(x), dy = Vocab::ready(y); return dx != dy ? dx : Vocab::box(x) < Vocab::box(y); });
    for (auto& k : v) if ((int)list.size() < 10) list.push_back(k);
    if (list.size() < 4) { home(); return; }
    ask();
  }
  void home() { Main::setState("heft", {"", back, from}); }
  bool rec() const { return A::has("vok", list[at].audio); }
  void say(bool slow = false) { if (rec()) A::say("vok", list[at].audio, slow); }
  void ask() {
    picked = -1; t = 0; kind = U::randi(0, 2); if (kind == 2 && !rec()) kind = 0;
    choice = {list[at]};
    auto v = Vocab::cards();
    std::shuffle(v.begin(), v.end(), U::rngEngine);
    for (auto& k : v) {
      bool same = false; for (auto& q : choice) same |= q.de == k.de || lower(q.pt) == lower(k.pt);
      if (choice.size() < 4 && !same) choice.push_back(k);
    }
    std::shuffle(choice.begin(), choice.end(), U::rngEngine);
    if (kind != 1) say(); else A::hush();
  }
  bool isRight(int i) const { return choice[i].key == list[at].key; }
  void input(double) override {
    int c = clicked();
    if (Test::autoplay && t > 0.5f && !over) { if (picked < 0) { int k = 0; if (at % 3) while (!isRight(k)) k++; pick(k); } else next(); return; }
    if (backPressed(c)) { A::hush(); A::sfx("back"); home(); return; }
    if (over) { if (c == 1) { A::sfx("ok"); enter({"", back, from}); } if (c == 2) { A::sfx("ok"); home(); } return; }
    if (c == 10) say();
    if (c == 11) say(true);
    if (picked < 0 && c >= 20 && c < 20 + (int)choice.size()) pick(c - 20);
    else if (picked >= 0 && c == 1) { A::sfx("ok", 0.5f); next(); }
  }
  void pick(int i) {
    picked = i; t = 0; bool ok = isRight(i); right += ok; Vocab::answered(list[at], ok);
    A::sfx(ok ? "right" : "wrong", 0.55f);
    say();
  }
  void next() { if (++at >= (int)list.size()) { over = true; t = 0; A::hush(); A::sfx("found", 0.7f); } else ask(); }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "cozinha", 0.4f);
    paper(ctx, 190, 84, 900, 600, nullptr, 9);
    if (over) {
      title(ctx, right >= (int)list.size() - 1 ? "Perfeito!" : right * 2 >= (int)list.size() ? "Muito bem!" : "Devagar e sempre!", W / 2, 180, 46, RED);
      plain(ctx, std::to_string(right) + tr(" von ", " of ") + std::to_string(list.size()) + tr(" Wörtern gewusst.", " words known."), W / 2, 250, 25, INK, Align::Center, 800);
      box(ctx, tr("Was sicher sitzt, kommt erst nach Tagen wieder. Was noch wackelt, bald. Zehn Minuten am Tag bringen mehr als zwei Stunden am Sonntag.", "Words you know well only come back after days. Shaky ones come back soon. Ten minutes a day do more than two hours on Sunday."), 290, 300, 700, 130, 22, INK, Align::Center, 600, true);
      Gfx::picture(ctx, Gfx::image(right * 2 >= (int)list.size() ? "fig/dog_jump.png" : "fig/dog_sit.png"), W / 2, 500, 160, 130);
      button(ctx, 2, 340, 586, 280, 66, tr("ZUM HEFT", "TO THE NOTEBOOK"), QUIET, true, 21);
      button(ctx, 1, 660, 586, 280, 66, tr("NOCH EINE RUNDE", "ANOTHER ROUND"), PRIMARY, true, 21);
      cursor(ctx);
      return;
    }
    const Vocab::Card& w = list[at];
    plain(ctx, tr("Wort ", "Word ") + std::to_string(at + 1) + tr(" von ", " of ") + std::to_string(list.size()), W / 2, 116, 18, SOFT, Align::Center, 800);
    bool sol = picked >= 0;
    if (kind == 1) { plain(ctx, tr("Wie sagt man auf Portugiesisch?", "How do you say this in Portuguese?"), W / 2, 152, 21, INK, Align::Center, 700); plain(ctx, w.de, W / 2, 208, 42, TEAL, Align::Center, 800, 820); }
    else {
      plain(ctx, kind == 0 ? tr("Was heißt das?", "What does this mean?") : tr("Was hörst du?", "What do you hear?"), W / 2, 152, 21, INK, Align::Center, 700);
      if (kind == 0 || sol) plain(ctx, w.pt, W / 2, 208, 42, TEAL, Align::Center, 800, 820);
      else for (int i = 0; i < 9; i++) { float a = A::speaking() ? 0.35f + 0.65f * std::fabs(std::sin(Main::clock() * 7 + i * 1.7)) : 0.16f; shape(ctx, W / 2 - 124 + i * 28, 208 - 26 * a, 14, 52 * a, i % 3 == 1 ? OCHRE : i % 3 ? RED : TEAL, INK, 2, 0.8f); }
    }
    if ((kind != 1 || sol) && rec()) { button(ctx, 10, 470, 250, 180, 50, tr("   Noch mal", "   Again"), QUIET, true, 18); speakerIcon(ctx, 498, 276, 22, INK, A::speaking()); button(ctx, 11, 664, 250, 146, 50, tr("Langsam", "Slowly"), QUIET, A::hasSlow("vok", list[at].audio), 18); }
    for (int i = 0; i < (int)choice.size(); i++) {
      const Vocab::Card& q = choice[i];
      float x = 220 + (i % 2) * 426, y = 326 + (i / 2) * 92;
      int st = !sol ? TILE : isRight(i) ? RIGHT : i == picked ? WRONGS : TILE;
      button(ctx, 20 + i, x, y, 414, 78, kind == 1 ? q.pt : q.de, st, !sol, 23);
    }
    if (sol) {
      std::string n = w.pt + " = " + w.de + (w.hint.empty() ? "" : "  (" + w.hint + ")");
      plain(ctx, n, 226, 548, 20, INK, Align::Left, 700, 600);
      button(ctx, 1, 850, 520, 210, 66, tr("WEITER", "NEXT"), PRIMARY, true, 23);
    }
    for (int i = 0; i < (int)list.size(); i++) { ctx.beginPath(); ctx.arc(W / 2 - (list.size() - 1) * 15 + i * 30.f, 648, 9, 0, U::TAU); ctx.fillStyle(i < at ? OCHRE : i == at ? RED : "rgba(107,85,64,0.25)"); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2); ctx.stroke(); }
    backButton(ctx);
    cursor(ctx);
  }
};
void initNotebook() { registerState("heft", new Notebook()); registerState("ueben", new Practice()); }
}  // namespace TB
