// TUDO BEM?: a conversation – listen, build sentences from word tiles, choose between ways to say it
#include <algorithm>
#include <cmath>
#include <map>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace TB {
using namespace UI;

struct Tile { std::string text, key; bool used = false; float x = 0, y = 0, w = 0; };

struct Talk : State {
  const Scene* sc = nullptr;
  int at = 0;
  enum Stage { ASK, DONE, END } stage = ASK;
  float t = 0, shake = 0;
  // what the other one said last
  std::string pt, de, mood = "smile"; bool hidden = false, fast = false;
  bool showDe = true;
  // the task
  std::vector<Tile> tiles; std::vector<int> chosen; int good = -1;       // good: so many tiles at the beginning are right
  std::vector<int> order; std::vector<bool> tried;
  int wrongs = 0, gained = 0, sum = 0, most = 0;
  std::string feedback; float feedbackT = 0;
  Answer said; std::string saidPt;
  std::vector<std::string> prizes; int hearts = 0; bool better = false;

  const Item& item() const { return sc->items[at]; }
  std::string me() const { return fem() ? "f" : "m"; }

  void enter(const Arg& a) override {
    sc = Content::scene(a.id.empty() ? Test::scene : a.id);
    if (!sc) sc = &Content::scenes[0];
    pt.clear(); de.clear(); mood = "smile"; hidden = false; sum = most = 0; prizes.clear();
    showDe = Store::getBool("showDe", true);
    Gfx::fxClear();
    A::music(sc->bg == "cozinha" ? "cafe_colonial" : sc->bg == "padaria" ? "pao_quentinho" : Content::stations[sc->station].music, 0.45f);
    begin(std::max(0, std::min((int)sc->items.size() - 1, a.level)));
  }
  int tasks() const { int n = 0; for (auto& i : sc->items) n += i.kind == Item::BUILD || i.kind == Item::CHOOSE || (i.kind == Item::HEAR && !i.ask.empty()); return n; }

  void begin(int i) {
    at = i; stage = ASK; t = 0; wrongs = gained = 0; feedback.clear(); chosen.clear(); tiles.clear(); good = -1; Lex::close(); tried.clear(); order.clear();
    if (at >= (int)sc->items.size()) { finish(); return; }
    const Item& it = item();
    fast = it.kind == Item::MUMBLE;
    switch (it.kind) {
      case Item::SAY: case Item::HEAR: case Item::MUMBLE:
        pt = g(it.pt); de = g(it.de); mood = it.mood; hidden = it.kind != Item::SAY;
        A::say(sc->who, pt);
        for (int k = 0; k < (int)it.options.size(); k++) order.push_back(k);
        break;
      case Item::BUILD: makeTiles(it); break;
      case Item::CHOOSE: for (int k = 0; k < (int)it.ok.size(); k++) order.push_back(k); break;
      default: A::hush(); break;
    }
    std::shuffle(order.begin(), order.end(), U::rngEngine);
    tried.assign(order.size(), false);
    if (it.kind == Item::BUILD || it.kind == Item::CHOOSE || (it.kind == Item::HEAR && !it.ask.empty())) most += 3;
  }

  /* ---------- the tiles ---------- */
  static std::vector<std::string> keysOf(const std::string& sentence) { std::vector<std::string> v; for (auto& w : wordsOf(g(sentence))) v.push_back(lower(bare(w))); return v; }
  void makeTiles(const Item& it) {
    std::map<std::string, int> need; std::vector<std::pair<std::string, std::string>> all;   // key, text in the order of appearance
    for (auto& a : it.ok) {
      std::map<std::string, int> n;
      for (auto& w : wordsOf(g(a.pt))) {
        std::string b = bare(w), k = lower(b);
        if (++n[k] > need[k]) { need[k] = n[k]; all.push_back({k, Content::properName(b) ? shown(b) : shown(k)}); }
      }
    }
    for (auto& w : wordsOf(g([&] { std::string s; for (auto& e : it.extra) s += e + " "; return s; }()))) all.push_back({lower(w), Content::properName(w) ? shown(w) : shown(lower(w))});
    std::shuffle(all.begin(), all.end(), U::rngEngine);
    for (auto& p : all) { Tile tl; tl.key = p.first; tl.text = p.second; tiles.push_back(tl); }
  }
  std::vector<std::string> now() const { std::vector<std::string> v; for (int i : chosen) v.push_back(tiles[i].key); return v; }
  // the solution that agrees longest with what is laid out
  const Answer* nearest(int& prefix) const {
    auto n = now(); const Answer* best = nullptr; prefix = -1;
    for (auto& a : item().ok) {
      auto k = keysOf(a.pt); int p = 0;
      while (p < (int)n.size() && p < (int)k.size() && n[p] == k[p]) p++;
      if (p > prefix || (p == prefix && best && a.pts > best->pts)) { prefix = p; best = &a; }
    }
    return best;
  }
  void toggle(int i) {
    good = -1;
    auto f = std::find(chosen.begin(), chosen.end(), i);
    if (f != chosen.end()) { chosen.erase(f); tiles[i].used = false; A::sfx("drop", 0.5f); }
    else { chosen.push_back(i); tiles[i].used = true; A::sfx("tap", 0.6f, 0, 0.9f + 0.04f * chosen.size()); }
  }
  void hint() {
    int p; const Answer* a = nearest(p);
    if (!a) return;
    while ((int)chosen.size() > p) { tiles[chosen.back()].used = false; chosen.pop_back(); }
    auto k = keysOf(a->pt);
    if (p < (int)k.size()) for (int i = 0; i < (int)tiles.size(); i++) if (!tiles[i].used && tiles[i].key == k[p]) { chosen.push_back(i); tiles[i].used = true; break; }
    good = (int)chosen.size(); wrongs++;
    feedback = good == (int)k.size() ? tr("Jetzt ist der Satz fertig.", "Now the sentence is complete.") : tr("So geht es weiter.", "This is how it goes on."); feedbackT = 0;
    A::sfx("page", 0.6f);
  }
  void check() {
    auto n = now();
    if (n.empty()) return;
    for (auto& a : item().ok) if (keysOf(a.pt) == n) { answer(a, std::max(1, a.pts - wrongs)); return; }
    int p; nearest(p);
    good = p; wrongs++; shake = 0.4f; feedbackT = 0; mood = "puzzled";
    A::sfx("wrong", 0.5f);
    for (auto& w : item().wrong) if (std::find(n.begin(), n.end(), lower(g(w.first))) != n.end()) { feedback = g(w.second); return; }
    for (auto& a : item().ok) { auto k = keysOf(a.pt), m = n; std::sort(k.begin(), k.end()); std::sort(m.begin(), m.end()); if (k == m) { feedback = tr("Alle Wörter stimmen. Nur die Reihenfolge passt noch nicht.", "All the words are right. Only the order isn’t yet."); return; } }
    feedback = p == (int)n.size() ? tr("Das fängt gut an. Da fehlt noch etwas.", "A good start. Something is still missing.") : p > 0 ? tr("Der Anfang stimmt. Schau dir den Rest noch einmal an.", "The beginning is right. Take another look at the rest.") : tr("Das passt noch nicht. Womit könnte der Satz anfangen?", "That’s not it yet. How could the sentence begin?");
  }
  void answer(const Answer& a, int pts) {
    said = a; saidPt = shown(g(a.pt)); gained = pts; sum += pts; stage = DONE; t = 0; feedback.clear();
    if (!a.mood.empty()) mood = a.mood;
    A::sfx(pts >= 2 ? "right" : "ok", 0.45f);
    A::say(me(), saidPt);
    if (a.reply) { pt = g(a.rpt); de = g(a.rde); hidden = false; fast = false; A::sayNext(sc->who, pt); }
    if (pts >= 3) for (int i = 0; i < 3; i++) Gfx::burst(1140 + U::rand(-40, 40), 520, i == 1 ? Rgb(226, 160, 52) : Rgb(178, 66, 40), 6, 160);
  }
  void understood() {
    gained = std::max(1, 3 - wrongs); sum += gained; stage = DONE; t = 0; hidden = false; feedback.clear();
    A::sfx("right", 0.45f);
  }

  void finish() {
    stage = END; t = 0;
    float q = most ? (float)sum / most : 1;
    hearts = q >= 0.86f ? 3 : q >= 0.62f ? 2 : 1;
    better = hearts > Progress::hearts(sc->id);
    Progress::setHearts(sc->id, hearts);
    for (auto& s : sc->stickers) if (Progress::addSticker(s)) prizes.push_back(s);
    A::hush(); A::sfx("found", 0.7f);
    A::music("estrada_aberta", 0.8f);
    for (int i = 0; i < 4; i++) Gfx::burst(U::rand(420, 860), 200, i & 1 ? Rgb(226, 160, 52) : Rgb(31, 100, 102), 8, 220);
  }
  void go() { A::sfx("ok", 0.5f); begin(at + 1); }

  /* ---------- input ---------- */
  void input(double) override {
    if (Test::autoplay && t > 0.25f) { robot(); return; }
    int c = clicked();
    if (backPressed(c)) { A::hush(); A::sfx("back"); goHome(sc->id); return; }
    if (stage == END) { if (c == 10) { A::sfx("ok"); if (sc->recipe.empty()) goHome(sc->id); else Main::setState("heft", {"rezept", sc->finale ? "fest" : "karte", sc->station}); } return; }
    if (Lex::click(c)) return;
    if (c == 1) { A::say(sc->who, pt); return; }
    if (c == 2) { A::say(sc->who, pt, true); return; }
    if (c == 3) { showDe = !showDe; Store::setBool("showDe", showDe); A::sfx("tap"); return; }
    if (c == 4) { A::say(me(), saidPt); return; }
    if (c == 5) { A::say(me(), saidPt, true); return; }
    const Item& it = item();
    bool task = it.kind == Item::BUILD || it.kind == Item::CHOOSE || (it.kind == Item::HEAR && !it.ask.empty());
    if (stage == DONE || !task) { if (c == 10) go(); return; }
    if (it.kind == Item::BUILD) {
      if (c >= 100 && c < 100 + (int)tiles.size()) {
        toggle(c - 100);
        // with the keyboard the frame stays with the words that are left
        if (I::lastDevice == "keyboard" && tiles[c - 100].used) for (int k = 1; k <= (int)tiles.size(); k++) { int n = (c - 100 + k) % (int)tiles.size(); if (!tiles[n].used) { focus(100 + n); break; } }
      }
      if (c == 11 || I::pressed.count("Space")) check();
      if (c == 12) hint();
      if (I::pressed.count("Delete") && !chosen.empty()) toggle(chosen.back());
    } else if (c >= 200 && c < 200 + (int)order.size() && !tried[c - 200]) {
      int k = order[c - 200];
      if (it.kind == Item::CHOOSE) { answer(it.ok[k], it.ok[k].pts); return; }
      if (k == 0) understood();
      else { tried[c - 200] = true; wrongs++; shake = 0.4f; A::sfx("wrong", 0.5f); feedback = tr("Hör noch einmal genau hin.", "Listen closely once more."); feedbackT = 0; A::say(sc->who, pt, wrongs > 1); }
    }
  }
  // test runs play the whole conversation; Test::level picks which of the answers is given
  void robot() {
    const Item& it = item();
    if (stage == END) return;
    if (stage == DONE) { if (t > 0.5f) go(); return; }
    if (it.kind == Item::BUILD) {
      const Answer& a = it.ok[std::max(0, Test::level) % it.ok.size()];
      for (auto& k : keysOf(a.pt)) for (int i = 0; i < (int)tiles.size(); i++) if (!tiles[i].used && tiles[i].key == k) { toggle(i); break; }
      if (keysOf(a.pt) != now()) std::fprintf(stderr, "ROBOT cannot build: %s\n", a.pt.c_str());
      check();
    } else if (it.kind == Item::CHOOSE) answer(it.ok[std::max(0, Test::level) % it.ok.size()], it.ok[std::max(0, Test::level) % it.ok.size()].pts);
    else if (it.kind == Item::HEAR && !it.ask.empty()) understood();
    else if (t > 0.5f) go();
  }
  void update(double dt) override { t += (float)dt; feedbackT += (float)dt; shake = std::max(0.f, shake - (float)dt); Gfx::fxUpdate((float)dt); }

  /* ---------- drawing ---------- */
  void bubble(Canvas& ctx) {
    if (pt.empty()) return;
    const float x = 470, y = 84, w = 780, h = 214;
    // the tail points at the one who speaks
    ctx.fillStyle(CREAM); ctx.strokeStyle(INK); ctx.lineWidth(3); ctx.lineJoin(BL_STROKE_JOIN_ROUND);
    paper(ctx, x, y, w, h);
    ctx.beginPath(); ctx.moveTo(x + 2, y + 62); ctx.lineTo(x - 34, y + 98); ctx.lineTo(x + 2, y + 104); ctx.fillStyle("#f6dcae"); ctx.fill();
    ctx.beginPath(); ctx.moveTo(x, y + 62); ctx.lineTo(x - 34, y + 98); ctx.lineTo(x, y + 104); ctx.stroke();
    bool talking = A::speaker() == sc->who;
    if (hidden) {
      float cx = x + w / 2, cy = y + 66;
      for (int i = 0; i < 9; i++) { float a = talking ? 0.35f + 0.65f * std::fabs(std::sin(Main::clock() * 7 + i * 1.7)) : 0.16f; shape(ctx, cx - 124 + i * 28, cy - 30 * a, 14, 60 * a, i % 3 == 1 ? OCHRE : i % 3 ? RED : TEAL, INK, 2, 0.8f); }
      plain(ctx, fast ? tr("Das ging viel zu schnell …", "That was much too fast …") : tr("Hör gut zu. Den Text siehst du danach.", "Listen closely. You will see the text afterwards."), cx, y + 122, 20, SOFT, Align::Center, 700);
    } else {
      float yy = Lex::sentence(ctx, pt, x + 26, y + 16, w - 52, showDe ? 86 : 124, 32);
      if (showDe) box(ctx, de, x + 26, yy + 2, w - 52, y + 146 - yy, 20, SOFT, Align::Left, 700);
    }
    float by = y + h - 60;
    button(ctx, 1, x + 22, by, 172, 48, tr("    Noch mal", "    Again"), QUIET, true, 18); speakerIcon(ctx, x + 50, by + 25, 24, INK, talking);
    button(ctx, 2, x + 206, by, 150, 48, tr("Langsam", "Slowly"), QUIET, true, 18);
    button(ctx, 3, x + w - 194, by, 172, 48, showDe ? tr("Deutsch weg", "Hide English") : tr("Auf Deutsch", "In English"), QUIET, !hidden, 18);
  }
  void drawTiles(Canvas& ctx) {
    const float x0 = 44, x1 = 1022, th = 52, gap = 9;
    // laid out
    float sx = shake > 0 ? std::sin(shake * 60) * 6 * shake : 0;
    ctx.fillStyle("rgba(107,85,64,0.14)"); ctx.fillRect(x0 - 8, 503, x1 - x0 + 16, 64);
    ctx.strokeStyle("rgba(34,28,24,0.55)"); ctx.lineWidth(2.5); ctx.beginPath(); ctx.moveTo(x0 - 4, 566); ctx.lineTo(x1 + 4, 566); ctx.stroke();
    float size = 23;
    auto width = [&](const Tile& tl, float s) { ctx.font(800, s, Family::Sans); return std::max(50.f, (float)ctx.measureText(tl.text) + 30 * s / 23); };
    float need = 0; for (int i : chosen) need += width(tiles[i], size) + gap;
    float k = need > x1 - x0 ? (x1 - x0) / need : 1;
    float x = x0;
    for (int n = 0; n < (int)chosen.size(); n++) {
      Tile& tl = tiles[chosen[n]];
      float ww = width(tl, size) * k;
      button(ctx, 100 + chosen[n], x + sx, 508, ww, th, tl.text, good >= 0 && n < good ? RIGHT : TILE, true, size * k);
      x += ww + gap * k;
    }
    if (chosen.empty()) plain(ctx, tr("Tippe die Wörter in der richtigen Reihenfolge an.", "Tap the words in the right order."), x0 + 6, 535, 19, "#8b7355", Align::Left, 700);
    // the pool: every tile keeps its place
    std::vector<std::vector<int>> rows(1); std::vector<float> rw(1, 0.f);
    for (int i = 0; i < (int)tiles.size(); i++) {
      float ww = width(tiles[i], size); tiles[i].w = ww;
      if (rw.back() + ww > x1 - x0 && !rows.back().empty()) { rows.emplace_back(); rw.push_back(0); }
      rows.back().push_back(i); rw.back() += ww + gap;
    }
    float y = rows.size() == 1 ? 605 : 578;
    for (size_t r = 0; r < rows.size(); r++, y += th + 8) {
      float xx = x0;
      for (int i : rows[r]) {
        if (tiles[i].used) shape(ctx, xx, y, tiles[i].w, th, "rgba(107,85,64,0.13)", "rgba(107,85,64,0.4)", 1.5f);
        else button(ctx, 100 + i, xx, y, tiles[i].w, th, tiles[i].text, TILE, true, size);
        xx += tiles[i].w + gap;
      }
    }
    button(ctx, 12, 1048, 507, 194, 54, tr("TIPP", "HINT"), QUIET, true, 20);
    button(ctx, 11, 1048, 616, 194, 72, tr("SAGEN", "SAY IT"), PRIMARY, !chosen.empty(), 26);
  }
  void next(Canvas& ctx, const char* label = tr("WEITER", "NEXT")) { button(ctx, 10, 1048, 616, 194, 72, label, PRIMARY, true, 25); }
  void card(Canvas& ctx, const std::string& head, const std::string& body, const char* band) {
    ctx.fillStyle("rgba(34,24,16,0.5)"); ctx.fillRect(0, 0, W, H);
    float w = 780, inner = w - 100, bottom = box(ctx, body, 0, 0, inner, 400, 24, INK, Align::Left, 600, false, false);
    float h = bottom + 210, x = W / 2 - w / 2, y = H / 2 - h / 2;
    paper(ctx, x, y, w, h, nullptr, 9);
    shape(ctx, x + 50, y - 22, w - 100, 62, band, INK, 3);
    ctx.font(700, 28, Family::Display); float s = 28; while (ctx.measureText(head) > w - 130 && s > 14) { s -= 1; ctx.font(700, s, Family::Display); }
    title(ctx, head, W / 2, y + 10, s, CREAM, Align::Center, nullptr);
    box(ctx, body, x + 50, y + 66, inner, 400, 24);
    button(ctx, 10, W / 2 - 110, y + h - 92, 220, 64, tr("WEITER", "NEXT"), PRIMARY, true, 24);
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::sceneryPart(ctx, sc->bg, sc->vx, sc->vy, sc->zoom);
    if (sc->evening) { ctx.fillStyle("rgba(70,24,60,0.34)"); ctx.fillRect(0, 0, W, 470); }
    if (stage == END) { drawEnd(ctx); return; }
    const Item& it = item();
    if (it.kind != Item::INTRO) {
      if (sc->id == "bia") Gfx::picture(ctx, Gfx::image(mood == "laugh" ? "fig/dog_jump.png" : mood == "puzzled" ? "fig/dog_listen.png" : "fig/dog_sit.png"), 408, 458, 130, 170, 1, 1);
      float bob = A::speaker() == sc->who ? std::fabs(std::sin(Main::clock() * 9)) * 4 : 0;
      Gfx::picture(ctx, Gfx::image("fig/" + sc->who + "_" + mood + ".png"), 222, 462 + bob, 400, 392, 1, 1);
      bubble(ctx);
    }
    // the panel below
    if (it.kind == Item::INTRO) card(ctx, sc->title, g(it.de), TEAL);
    else if (it.kind == Item::TIP) card(ctx, g(it.pt), g(it.de), LEAF);
    else {
      paper(ctx, 20, 452, 1240, 252, nullptr, 0, 3.5f);
      if (stage == DONE) {
        if (it.kind == Item::HEAR) {
          tick(ctx, 66, 496, 30, LEAF);
          plain(ctx, tr("Richtig verstanden!", "You got it!"), 96, 497, 25, INK, Align::Left, 800);
          box(ctx, g(it.options[0]) + ".", 48, 526, 960, 60, 21, SOFT, Align::Left, 700);
          plain(ctx, tr("Tippe oben auf ein Wort: Du siehst seine Bedeutung und kannst es in dein Heft aufnehmen.", "Tap a word above to see its meaning and add it to your notebook."), 48, 660, 18, "#8b7355", Align::Left, 700, 960);
        } else {
          button(ctx, 4, 44, 472, 60, 52, "", QUIET); speakerIcon(ctx, 74, 498, 26, INK, A::speaker() == me());
          button(ctx, 5, 114, 472, 116, 52, tr("Langsam", "Slowly"), QUIET, true, 17);
          Lex::sentence(ctx, saidPt, 248, 470, 770, 40, 28);
          plain(ctx, g(said.de), 248, 520, 19, SOFT, Align::Left, 700, 770);
          ctx.strokeStyle("rgba(34,28,24,0.3)"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(48, 546); ctx.lineTo(1016, 546); ctx.stroke();
          box(ctx, g(said.note), 48, 556, 964, 136, 21, INK, Align::Left, 600, true);
        }
        hearts_(ctx);
        next(ctx);
      } else if (it.kind == Item::BUILD) {
        plain(ctx, g(it.de), 44, 480, 22, INK, Align::Left, 800, 1190);
        drawTiles(ctx);
      } else if (!order.empty()) {
        plain(ctx, g(it.kind == Item::HEAR ? it.ask : it.de), 44, 480, 22, INK, Align::Left, 800, 1190);
        for (int k = 0; k < (int)order.size(); k++) {
          bool off = tried[k];
          std::string s = it.kind == Item::HEAR ? g(it.options[order[k]]) : g(it.ok[order[k]].pt);
          button(ctx, 200 + k, 44, 503 + k * 65.f, 1192, 56, s, off ? WRONGS : it.kind == Item::HEAR ? QUIET : TILE, !off, 23);
        }
      } else {
        plain(ctx, tr("Tippe auf ein Wort: Du siehst seine Bedeutung und kannst es in dein Heft aufnehmen.", "Tap a word to see its meaning and add it to your notebook."), 48, 652, 20, "#8b7355", Align::Left, 700, 960);
        plain(ctx, name() + (it.kind == Item::MUMBLE ? tr(" redet und redet …", " talks and talks …") : tr(" spricht mit dir.", " is talking to you.")), 48, 500, 24, INK, Align::Left, 800, 960);
        next(ctx);
      }
      if (!feedback.empty()) {
        float a = std::min(1.f, feedbackT * 6), y = 386 + (1 - a) * 20;
        paper(ctx, 470, y, 780, 58, "rgba(226,160,52,0.4)", 5, 3);
        box(ctx, feedback, 490, y + 4, 740, 50, 19, INK, Align::Center, 800, true);
      }
    }
    // progress
    if (it.kind != Item::INTRO && it.kind != Item::TIP) {
      float w = 300, x = W - w - 30, q = (float)at / sc->items.size();
      shape(ctx, x, 34, w, 20, "#ecd3a2", INK, 2.5f); if (q > 0.02f) shape(ctx, x + 3, 37, (w - 6) * q, 14, OCHRE, nullptr, 0, 0.6f);
      heart(ctx, x + w * q, 44, 13, true);
    }
    backButton(ctx);
    Gfx::fxDraw(ctx);
    Lex::popup(ctx);
    cursor(ctx);
  }
  std::string name() const { return Content::nameOf(sc->who); }
  void hearts_(Canvas& ctx) { float k = std::min(1.f, t * 4); UI::hearts(ctx, 1145, 520, 21 * k + 1, gained); plain(ctx, gained >= 3 ? "Muita simpatia!" : gained == 2 ? tr("Sympathisch!", "Charming!") : tr("Geschafft!", "You did it!"), 1145, 572, 18, SOFT, Align::Center, 800, 196); }
  void drawEnd(Canvas& ctx) {
    ctx.fillStyle("rgba(34,24,16,0.5)"); ctx.fillRect(0, 0, W, H);
    float w = 860, h = 560, x = W / 2 - w / 2, y = 84;
    paper(ctx, x, y, w, h, nullptr, 9);
    title(ctx, hearts == 3 ? "Que simpatia!" : hearts == 2 ? "Muito bem!" : "Legal!", W / 2, y + 62, 50, RED, Align::Center);
    plain(ctx, hearts == 3 ? tr("Wie sympathisch! Du hast fast alles richtig gut gesagt.", "How charming! You said almost everything really well.") : hearts == 2 ? tr("Sehr gut! Beim nächsten Mal holst du auch das dritte Herz.", "Very good! Next time you will get the third heart too.") : tr("Schön! Sprich ruhig noch einmal mit ", "Nice! Feel free to have another chat with ") + name() + ".", W / 2, y + 112, 21, INK, Align::Center, 700, w - 80);
    UI::hearts(ctx, W / 2, y + 168, 30 * std::min(1.f, t * 3) + 1, hearts);
    int words = 0; for (auto& q : Content::words) words += q.scene == sc->id;
    float cy = y + 230;
    if (!prizes.empty()) {
      plain(ctx, prizes.size() > 1 ? tr("Neue Sticker für dein Album", "New stickers for your album") : tr("Ein neuer Sticker für dein Album", "A new sticker for your album"), W / 2, cy, 20, SOFT, Align::Center, 800);
      for (size_t i = 0; i < prizes.size(); i++) {
        float px = W / 2 + (i - (prizes.size() - 1) / 2.f) * 250;
        Gfx::sticker(ctx, prizes[i], px, cy + 82, 200, 116);
        const Sticker* s = Content::sticker(prizes[i]);
        if (s) plain(ctx, s->title, px, cy + 154, 18, INK, Align::Center, 800, 240);
      }
    }
    else Gfx::picture(ctx, Gfx::image(hearts == 3 ? "fig/dog_jump.png" : "fig/dog_sit.png"), W / 2, cy + 84, 210, 170);
    std::string more = std::to_string(words) + tr(" neue Wörter stehen in Hildes Heft.", " new words are in Hilde’s notebook.");
    if (sc->unlock == "padaria") more += tr(" Und du darfst jetzt in der Bäckerei helfen!", " And now you can help out in the bakery!");
    else if (sc->unlock == "radio") more += tr(" Und im Bus wartet Hildes altes Radio!", " And Hilde’s old radio is waiting in the bus!");
    else if (!sc->unlock.empty()) more += tr(" Und es wartet etwas Neues auf dich: „", " And something new is waiting for you: “") + Content::stations[sc->station].gameLabel + tr("“.", "”.");
    if (!sc->recipe.empty()) {
      static const char* NTH_DE[8] = {"erste", "zweite", "dritte", "vierte", "fünfte", "sechste", "siebte", "achte"}; static const char* NTH_EN[8] = {"first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth"}; const char** NTH = en() ? NTH_EN : NTH_DE;
      more = std::string(tr("Hildes ", "Hilde’s ")) + NTH[sc->station] + tr(" Rezeptseite ist zurück! ", " recipe page is back! ");
      more += sc->finale ? tr("Damit ist das Heft wieder vollständig.", "The notebook is complete again.") : tr("Die nächste Station auf der Karte ist jetzt offen: ", "The next stop on the map is now open: ") + Content::stations[sc->station + 1].title + ".";
    }
    box(ctx, more, x + 50, y + 404, w - 100, 56, 20, INK, Align::Center, 700, true);
    button(ctx, 10, W / 2 - 150, y + h - 88, 300, 66, sc->recipe.empty() ? tr("WEITER", "NEXT") : tr("ZUM REZEPT", "TO THE RECIPE"), PRIMARY, true, 23);
    Gfx::fxDraw(ctx);
    cursor(ctx);
  }
};

void initTalk() { registerState("talk", new Talk()); }
}  // namespace TB
