// TUDO BEM?: progress, title, Hilde's letter, the map, the village, the album, the options
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace TB {
using namespace UI;
void pauseGame() { A::hush(); }
namespace Test {
bool autoplay = false;
int level = 0;
std::string scene;
std::function<std::string()> info;
}

namespace Progress {
int hearts(const std::string& s) { return (int)Store::getNum("hearts_" + s, 0); }
void setHearts(const std::string& s, int n) { if (n > hearts(s)) Store::set("hearts_" + s, (double)n); }
static std::string key(const std::string& game, int l) { return "stars_" + game + std::to_string(l); }
int stars(const std::string& game, int l) { return (int)Store::getNum(key(game, l), 0); }
void setStars(const std::string& game, int l, int n) { if (n > stars(game, l)) Store::set(key(game, l), (double)n); }
int starSum(const std::string& game) { int n = 0; for (int l = 0; l < 5; l++) n += stars(game, l); return n; }
bool hasSticker(const std::string& id) { return Store::getBool("st_" + id, false); }
std::vector<std::string>& fresh() { static std::vector<std::string> v; return v; }
bool addSticker(const std::string& id) { if (hasSticker(id)) return false; Store::setBool("st_" + id, true); fresh().push_back(id); return true; }
bool gameOpen(const std::string& game) { for (auto& s : Content::scenes) if (s.unlock == game) return hearts(s.id) > 0; return true; }
bool open(const Scene& s) {
  if (!stationOpen(s.station)) return false;
  for (auto& n : s.needs) if (Content::scene(n) ? hearts(n) == 0 : starSum(n) == 0) return false;
  return true;
}
bool wordOpen(const Word& w) { return Content::scene(w.scene) ? hearts(w.scene) > 0 : starSum(w.scene) > 0; }
}  // namespace Progress

bool stationDone(int st) { return Progress::hearts(Content::scenes[Content::stations[st].scenes.back()].id) > 0; }
bool stationOpen(int st) { return st <= 0 || stationDone(st - 1); }
std::string nextTask(int st, std::string* next) {
  using namespace Progress;
  auto& q = Content::stations[st];
  auto is = [&](const std::string& id) { if (next) *next = id; };
  for (size_t i = 0; i < q.scenes.size(); i++) {
    const Scene& s = Content::scenes[q.scenes[i]];
    if (i + 1 == q.scenes.size()) {   // the games come before the last conversation
      if (!starSum(q.game)) { is(q.game); return q.gameCall; }
      if (st == 0 && !starSum("radio")) { is("radio"); return tr("Probier das alte Radio im Bus aus.", "Try out the old radio in the bus."); }
    }
    if (!hearts(s.id)) { is(s.id); return s.call; }
  }
  is("");
  return st == 7 ? tr("Alle acht Seiten sind zurück. In Vila Bromélia wartet das Fest!", "All eight pages are back. The party is waiting in Vila Bromélia!") : tr("Hier ist alles geschafft. Die nächste Station: ", "Everything is done here. The next stop: ") + Content::stations[st + 1].title + ".";
}
void goHome(const std::string& id) { int st = Content::stationOf(id); if (st <= 0) Main::setState("vila"); else Main::setState("ort", {"", "", st}); }

/* ---------- the title ---------- */
struct Title : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; A::hush(); A::music("estrada_aberta"); Main::setCursor(true); focus(1); }
  void input(double) override {
    int c = clicked();
    if (c < 0) return;
    A::sfx("ok", 0.7f);
    if (c == 1) Main::setState(Store::has("fem") ? "karte" : "brief");
    if (c == 2) Main::setState("heft", {"", "title"});
    if (c == 3) Main::setState("album", {"", "title"});
    if (c == 4) Main::setState("optionen");
    if (c == 5) Main::quit();
    if ((c == 6 && en()) || (c == 7 && !en())) { setEnglish(c == 7); focus(c); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "titel");
    title(ctx, "Tudo bem?", 52, 88, 92, RED, Align::Left);
    plain(ctx, tr("Portugiesisch lernen auf einer Reise durch Brasilien", "Learn Portuguese on a journey through Brazil"), 56, 158, 23, INK, Align::Left, 800);
    float x = 56, y = 204, w = 330, h = 60;
    button(ctx, 1, x, y, w, 70, Store::has("fem") ? tr("WEITERREISEN", "TRAVEL ON") : tr("REISE BEGINNEN", "START THE JOURNEY"), PRIMARY, true, 26);
    button(ctx, 2, x, y + 86, w, h, tr("HILDES HEFT", "HILDE’S NOTEBOOK"), NORMAL, true, 22);
    button(ctx, 3, x, y + 160, w, h, tr("STICKERALBUM", "STICKER ALBUM"), NORMAL, true, 22);
    button(ctx, 4, x, y + 234, 158, h, tr("OPTIONEN", "OPTIONS"), QUIET, true, 19);
    button(ctx, 5, x + 172, y + 234, 158, h, tr("BEENDEN", "QUIT"), QUIET, true, 19);
    button(ctx, 6, x, y + 308, 158, 48, "DEUTSCH", en() ? QUIET : RIGHT, true, 17);
    button(ctx, 7, x + 172, y + 308, 158, 48, "ENGLISH", en() ? RIGHT : QUIET, true, 17);
    ctx.font(700, 15, Family::Sans);
    std::string l = "CC-BY-SA 3.0 wagiminator.github.io";
    float lw = (float)ctx.measureText(l) + 20;
    ctx.fillStyle("rgba(246,226,186,0.85)"); ctx.fillRect(W - lw - 8, H - 32, lw, 25);
    plain(ctx, l, W - 18, H - 19, 15, INK, Align::Right, 700);
    cursor(ctx);
  }
};

/* ---------- Hilde's letter, and how the player says thank you ---------- */
struct Letter : State {
  int page = 0; float t = 0;
  void enter(const Arg&) override { page = 0; t = 0; A::music("cafe_colonial", 0.7f); }
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::sfx("back"); if (page) page--; else Main::setState("title"); return; }
    if (page < 1 && c == 1) { page++; t = 0; A::sfx("page"); return; }
    if (page == 1 && (c == 2 || c == 3)) { setFem(c == 3); A::sfx("ok"); A::say(c == 3 ? "f" : "m", c == 3 ? "Tudo bem, obrigada!" : "Tudo bem, obrigado!"); Main::setState("karte"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "titel", 0.35f);
    paper(ctx, 210, 50, 860, 620, nullptr, 10);
    if (page == 0) {
      title(ctx, tr("Ein Brief aus Brasilien", "A Letter from Brazil"), W / 2, 112, 38, RED);
      box(ctx, tr("Mein liebes Kind,\n"
               "wenn du das liest, bin ich schon weitergereist, und diesmal ohne den Bus. Der gehört jetzt dir. Er steht in Vila Bromélia, ist langsam und hat noch nie jemanden im Stich gelassen.\n"
               "In meinem Rezeptheft fehlen acht Seiten. Ich habe sie an Freunde im ganzen Land verschenkt, damit ich immer einen Grund hatte, sie zu besuchen. Jetzt hast du einen.\n"
               "Die Sprache? Die lernst du unterwegs. Sag freundlich „Oi, tudo bem?“, dann geht jede Tür auf.\n"
               "Deine Tante Hilde",
               "My dear child,\n"
               "when you read this, back home in Germany, I have already moved on, and this time without the bus. It is yours now. It is waiting in Vila Bromélia. It is slow and has never let anyone down.\n"
               "Eight pages are missing from my recipe notebook. I gave them away to friends all over the country, so that I would always have a reason to visit them. Now you have one.\n"
               "The language? You will pick it up along the way. Say a friendly “Oi, tudo bem?” and every door will open.\n"
               "Your Aunt Hilde"), 266, 154, 750, 410, 25.5f, INK, Align::Left, 600);
      Gfx::picture(ctx, Gfx::image("fig/van.png"), 340, 596, 170, 130);
      button(ctx, 1, 790, 578, 230, 64, tr("WEITER", "NEXT"), PRIMARY, true, 24);
    } else {
      title(ctx, tr("Wie bedankst du dich?", "How do you say thank you?"), W / 2, 112, 38, RED);
      box(ctx, tr("Im Portugiesischen sagt ein Mann „obrigado“ und eine Frau „obrigada“. Auch einige andere Wörter richten sich danach, wer spricht. Welche Form soll das Spiel für dich benutzen?", "In Portuguese, a man says “obrigado” and a woman says “obrigada”. A few other words also depend on who is speaking. Which form should the game use for you?"), 270, 160, 740, 130, 23, INK, Align::Center, 600);
      button(ctx, 2, 270, 316, 350, 150, "obrigado", NORMAL, true, 40);
      button(ctx, 3, 660, 316, 350, 150, "obrigada", NORMAL, true, 40);
      plain(ctx, tr("männliche Form", "masculine form"), 445, 494, 21, SOFT, Align::Center, 700);
      plain(ctx, tr("weibliche Form", "feminine form"), 835, 494, 21, SOFT, Align::Center, 700);
      plain(ctx, tr("Du kannst das später in den Optionen ändern.", "You can change this later in the options."), W / 2, 590, 20, SOFT, Align::Center, 700);
    }
    backButton(ctx);
    cursor(ctx);
  }
};

/* ---------- the map ---------- */
struct Stop { const char* name; const char* topic; const char* topicEn; float x, y; const char* nameEn = nullptr; const char* title() const { return nameEn ? tr(name, nameEn) : name; } };
static const Stop STOPS[8] = {{"Santa Catarina", "Begrüßen und vorstellen", "Greetings and introductions", 869, 584}, {"São Paulo", "Zahlen und bestellen", "Numbers and ordering", 911, 529}, {"Minas Gerais", "Essen und Familie", "Food and family", 942, 462}, {"Rio de Janeiro", "Wege und Verabredungen", "Directions and dates", 984, 512},
  {"Pantanal", "Beschreiben, Tiere", "Descriptions, animals", 751, 450}, {"Salvador da Bahia", "Vergangenes erzählen", "Talking about the past", 1037, 357}, {"Pernambuco", "Gefühle und Einladungen", "Feelings and invitations", 1079, 283}, {"Belém und Amazonas", "Pläne und Zukunft", "Plans and the future", 881, 180, "Belém and Amazonas"}};
struct Map : State {
  float t = 0; int sel = 0;
  void enter(const Arg&) override {
    t = 0; sel = (int)Store::getNum("station", 0);
    // a station that has just been finished sends the player on
    if (stationDone(sel) && sel < 7 && !stationDone(sel + 1)) sel++;
    if (!stationOpen(sel)) sel = 0;
    A::hush(); A::music("estrada_aberta", 0.9f); focus(1);
  }
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::sfx("back"); Main::setState("title"); return; }
    if (c >= 10 && c < 18) { sel = c - 10; A::sfx("tap"); }
    if (c == 1 && stationOpen(sel)) { A::sfx("ok"); Store::set("station", (double)sel); if (sel) Main::setState("ort", {"", "", sel}); else Main::setState("vila"); }
    if (c == 2) { A::sfx("ok"); Main::setState("fest"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "karte");
    int far = 0; while (far < 7 && stationOpen(far + 1)) far++;
    // the route: the part that lies behind you is printed red
    for (int pass = 0; pass < 2; pass++) {
      ctx.strokeStyle(pass ? RED : "rgba(34,28,24,0.75)"); ctx.lineWidth(pass ? 4.5 : 3.5); if (!pass) ctx.lineDash({3, 3});
      ctx.beginPath(); for (int i = pass ? 0 : far; i <= (pass ? far : 7); i++) { if (i > (pass ? 0 : far)) ctx.lineTo(STOPS[i].x, STOPS[i].y); else ctx.moveTo(STOPS[i].x, STOPS[i].y); } ctx.stroke(); ctx.lineDash({});
    }
    for (int i = 7; i >= 0; i--) {
      auto& s = STOPS[i]; bool on = sel == i, op = stationOpen(i); float r = on ? 17 : 13;
      region(10 + i, s.x - 27, s.y - 27, 54, 54);
      if (hovered() == 10 + i) r += 2;
      if (i == far && !stationDone(i)) { float k = r + 7 + 3 * std::sin(t * 5); ctx.beginPath(); ctx.arc(s.x, s.y, k, 0, U::TAU); ctx.fillStyle("rgba(226,160,52,0.7)"); ctx.fill(); }
      ctx.beginPath(); ctx.arc(s.x + 2, s.y + 3, r, 0, U::TAU); ctx.fillStyle("rgba(34,24,16,0.6)"); ctx.fill();
      ctx.beginPath(); ctx.arc(s.x, s.y, r, 0, U::TAU); ctx.fillStyle(stationDone(i) ? LEAF : op ? RED : CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(3); ctx.stroke();
      plain(ctx, std::to_string(i + 1), s.x, s.y + 1, r * 1.15f, op ? CREAM : INK, Align::Center, 800);
    }
    float bob = std::fabs(std::sin(t * 3)) * 3;
    int at = stationOpen(sel) ? sel : far;
    Gfx::picture(ctx, Gfx::image("fig/van.png"), STOPS[at].x - 63, STOPS[at].y - 12 - bob, 92, 80);
    // the station
    auto& s = STOPS[sel]; auto& q = Content::stations[sel];
    paper(ctx, 40, 90, 400, 560, nullptr, 9);
    plain(ctx, tr("Station ", "Stop ") + std::to_string(sel + 1) + tr(" von 8", " of 8"), 240, 124, 19, SOFT, Align::Center, 800);
    float z = 34; ctx.font(700, z, Family::Display); while (ctx.measureText(s.title()) > 340) { z -= 1; ctx.font(700, z, Family::Display); }
    title(ctx, s.title(), 240, 166, z, RED);
    plain(ctx, tr(s.topic, s.topicEn), 240, 208, 20, INK, Align::Center, 800, 360);
    if (stationOpen(sel)) {
      float y = 252; int st = 0, all = 0;
      auto starRow = [&](const std::string& label, const std::string& game) { plain(ctx, label, 66, y, 19, INK, Align::Left, 700, 238); plain(ctx, std::to_string(Progress::starSum(game)) + tr(" von 9", " of 9"), 390, y, 19, INK, Align::Right, 800); star(ctx, 408, y - 1, 10, true); y += 36; };
      for (int i : q.scenes) { auto& sc = Content::scenes[i]; plain(ctx, sc.title, 66, y, 19, INK, Align::Left, 700, 238); hearts(ctx, 372, y, 10, Progress::hearts(sc.id)); y += 36; }
      starRow(q.gameLabel, q.game);
      if (sel == 0) starRow("Radio", "radio");
      for (auto& k : Content::stickers) if (k.station == sel) { st += Progress::hasSticker(k.id); all++; }
      plain(ctx, tr("Sticker", "Stickers"), 66, y, 19, INK, Align::Left, 700); plain(ctx, std::to_string(st) + tr(" von ", " of ") + std::to_string(all), 418, y, 19, INK, Align::Right, 800); y += 30;
      if (y < 440) { ctx.strokeStyle("rgba(34,28,24,0.3)"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(66, y); ctx.lineTo(414, y); ctx.stroke(); box(ctx, nextTask(sel), 66, y + 8, 348, 530 - y, 20, TEAL, Align::Center, 800, true); }
      button(ctx, 1, 90, 552, 300, 70, tr("HINFAHREN", "GO THERE"), PRIMARY, true, 25);
    } else {
      lock(ctx, 240, 320, 90, "#8b7355");
      box(ctx, tr("Hierher führt die Reise, sobald du die Rezeptseite aus ", "The journey leads here as soon as you have the recipe page from ") + std::string(STOPS[sel - 1].title()) + tr(" hast. Hildes Bus fährt langsam, aber er kommt immer an.", ". Hilde’s bus is slow, but it always gets there."), 80, 390, 320, 180, 21, INK, Align::Center, 700);
    }
    if (stationDone(7)) button(ctx, 2, 980, 636, 270, 62, tr("DAS FEST", "THE PARTY"), PRIMARY, true, 24);
    backButton(ctx);
    cursor(ctx);
  }
};

/* ---------- a station: the people who live there, their conversations, the games ---------- */
struct Place : State {
  float t = 0; int st = 0; bool village;
  explicit Place(bool v) : village(v) {}
  struct Sign { std::string id; float cx, y; };
  std::vector<Sign> signs;
  void enter(const Arg& a) override {
    t = 0; st = village ? 0 : a.level > 0 ? a.level : Test::level > 0 ? Test::level : std::max(1, (int)Store::getNum("station", 1));
    Store::set("station", (double)st);
    A::hush(); A::music(Content::stations[st].music, 0.9f);
    signs.clear();
    static const float X[3] = {214, 640, 1066};
    auto& q = Content::stations[st];
    auto id = [&](int i) { return Content::scenes[q.scenes[i]].id; };
    if (village) { signs = {{id(0), X[0], 128}, {id(3), X[0], 208}, {id(1), X[1], 128}, {q.game, X[1], 208}, {id(2), X[2], 128}, {"radio", X[2], 208}}; return; }
    int a0 = q.people[0].col, a1 = q.people[1].col, rest = 3 - a0 - a1;
    // the game stands with the one who plays it with you: the second person, except on the telephone and in the kitchen
    int host = q.game == "zahlen" || q.game == "kueche" ? a0 : a1;
    signs = {{id(0), X[a0], 128}, {id(1), X[a1], 128}, {q.game, X[host], 208}, {id(2), X[rest], 128}};
  }
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::sfx("back"); Main::setState("karte"); return; }
    if (c >= 1 && c <= (int)signs.size()) {
      auto& g = signs[c - 1]; const Scene* s = Content::scene(g.id);
      if (s ? Progress::open(*s) : Progress::gameOpen(g.id)) { A::sfx("ok"); if (s) Main::setState("talk", {g.id}); else Main::setState(g.id); } else A::sfx("bump");
    }
    if (c == 17) { A::sfx("page"); Main::setState("heft", {"", Main::state, st}); }
    if (c == 18) { A::sfx("page"); Main::setState("album", {"", Main::state, st}); }
  }
  void update(double dt) override { t += (float)dt; }
  void sign(Canvas& ctx, int id, float cx, float y, const std::string& label, bool open, bool next, int hearts_, int stars_) {
    float w = 268, h = 66, x = cx - w / 2;
    region(id, x, y, w, h, open);
    bool hov = open && hovered() == id, down = open && pressed(id);
    float o = down ? 3 : 0;
    if (next) { float k = 4 + 3 * std::sin(t * 5); shape(ctx, x - k, y - k, w + 2 * k, h + 2 * k, "rgba(226,160,52,0.9)", nullptr, 0); }
    paper(ctx, x + o, y + o, w, h, hov ? "rgba(255,255,255,0.35)" : open ? nullptr : "rgba(120,95,65,0.35)", down ? 0 : 5, 3);
    plain(ctx, label, cx + o, y + 22 + o, 18.5f, open ? INK : "#6f5b45", Align::Center, 800, w - 14);
    if (!open) lock(ctx, cx, y + 47, 24, "#6f5b45");
    else if (hearts_ >= 0) hearts(ctx, cx + o, y + 47 + o, 10, hearts_);
    else if (stars_ >= 0) { plain(ctx, std::to_string(stars_) + tr(" von 9", " of 9"), cx - 6 + o, y + 47 + o, 17, SOFT, Align::Right, 800); star(ctx, cx + 14 + o, y + 46 + o, 10, true); }
  }
  void draw(Canvas& ctx) override {
    using namespace Progress;
    beginFrame();
    auto& q = Content::stations[st];
    Gfx::scenery(ctx, q.bg);
    float b = std::fabs(std::sin(t * 2.1f)) * 2;
    if (village) {
      Gfx::picture(ctx, Gfx::image("fig/van.png"), 1150, 640, 250, 210, 1, 1);
      Gfx::picture(ctx, Gfx::image("fig/lucia_smile.png"), 300, 644 - b, 200, 190, 1, 1);
      Gfx::picture(ctx, Gfx::image("fig/ivo_smile.png"), 640, 644 + b, 190, 180, 1, 1);
      Gfx::picture(ctx, Gfx::image("fig/bia_smile.png"), 985, 640 - b, 170, 170, 1, 1);
      if (hearts("bia")) Gfx::picture(ctx, Gfx::image(std::fmod(t, 9) > 7 ? "fig/dog_bark.png" : "fig/dog_sit.png"), 480, 676, 120, 110, 1, 1);
    } else {
      static const float X[3] = {236, 640, 1044};
      int rest = 3 - q.people[0].col - q.people[1].col;
      Gfx::picture(ctx, Gfx::image("fig/van.png"), X[rest] + (rest == 2 ? 20 : 0), 640, 236, 200, 1, 1);
      Gfx::picture(ctx, Gfx::image(std::fmod(t, 9) > 7 ? "fig/dog_bark.png" : "fig/dog_sit.png"), X[rest] + (rest == 0 ? 170 : -170), 660, 116, 106, 1, 1);
      for (int i = 0; i < 2; i++) Gfx::picture(ctx, Gfx::image("fig/" + q.people[i].id + "_smile.png"), X[q.people[i].col], 644 + (i ? b : -b), 210, 200, 1, 1);
    }
    std::string next, task = nextTask(st, &next);
    for (size_t i = 0; i < signs.size(); i++) {
      auto& g = signs[i]; const Scene* s = Content::scene(g.id);
      std::string label = s ? s->title : g.id == "radio" ? tr("Das Radio im Bus", "The Radio in the Bus") : village ? tr("Hinter der Theke helfen", "Help Behind the Counter") : q.gameLabel;
      sign(ctx, (int)i + 1, g.cx, g.y, label, s ? Progress::open(*s) : gameOpen(g.id), next == g.id, s ? hearts(g.id) : -1, s ? -1 : starSum(g.id));
    }
    std::string name = village ? "Vila Bromélia" : q.title;
    ctx.font(700, 36, Family::Display); float nw = (float)ctx.measureText(name) + 56;
    paper(ctx, W / 2 - nw / 2, 14, nw, 62, nullptr, 5, 3);
    title(ctx, name, W / 2, 45, 36, RED);
    // the next task and the two books
    paper(ctx, 20, 640, 800, 62, "rgba(226,160,52,0.28)", 5, 3);
    plain(ctx, task, 420, 672, 21, INK, Align::Center, 800, 770);
    button(ctx, 17, 840, 640, 200, 62, tr("HILDES HEFT", "HILDE’S NOTEBOOK"), NORMAL, true, 20);
    button(ctx, 18, 1056, 640, 204, 62, tr("STICKERALBUM", "STICKER ALBUM"), NORMAL, true, 20);
    backButton(ctx);
    cursor(ctx);
  }
};

/* ---------- the sticker album ---------- */
struct Album : State {
  std::string back; int sel = -1, page = 0, from = 0; float t = 0;
  static constexpr int PER = 12;
  int pages() const { return ((int)Content::stickers.size() + PER - 1) / PER; }
  void enter(const Arg& a) override {
    back = a.back.empty() ? "vila" : a.back; from = a.level; sel = -1; t = 0;
    auto& all = Content::stickers;
    int first = -1, here = -1;
    for (int i = 0; i < (int)all.size(); i++) if (Progress::hasSticker(all[i].id)) { if (first < 0) first = i; if (here < 0 && all[i].station == from) here = i; }
    sel = here >= 0 ? here : first;
    if (!Progress::fresh().empty()) for (int i = 0; i < (int)all.size(); i++) if (all[i].id == Progress::fresh().back()) sel = i;
    Progress::fresh().clear();
    page = std::max(0, sel) / PER;
  }
  void turn(int d) { page = (page + d + pages()) % pages(); A::sfx("page"); sel = -1; for (int i = page * PER; i < std::min((page + 1) * PER, (int)Content::stickers.size()); i++) if (Progress::hasSticker(Content::stickers[i].id)) { sel = i; break; } }
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::sfx("back"); Main::setState(back, {"", "", from}); return; }
    if (c == 1) turn(-1);
    if (c == 2) turn(1);
    if (c >= 10 && c < 10 + (int)Content::stickers.size()) { if (Progress::hasSticker(Content::stickers[c - 10].id)) { sel = c - 10; A::sfx("page"); } else A::sfx("bump", 0.6f); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "karte", 0.35f);
    paper(ctx, 40, 84, 790, 616, nullptr, 8);
    paper(ctx, 846, 84, 394, 616, nullptr, 8);
    title(ctx, tr("Stickeralbum", "Sticker Album"), 110, 44, 36, OCHRE, Align::Left);
    button(ctx, 1, 470, 16, 60, 52, "<", QUIET, true, 26); button(ctx, 2, 770, 16, 60, 52, ">", QUIET, true, 26);
    plain(ctx, tr("Seite ", "Page ") + std::to_string(page + 1) + tr(" von ", " of ") + std::to_string(pages()), 650, 43, 21, CREAM, Align::Center, 800);
    int n = 0; for (auto& s : Content::stickers) n += Progress::hasSticker(s.id);
    float w = 180, h = 188;
    for (int i = page * PER; i < std::min((page + 1) * PER, (int)Content::stickers.size()); i++) {
      auto& s = Content::stickers[i];
      int k = i - page * PER;
      float x = 60 + (k % 4) * (w + 10), y = 100 + (k / 4) * (h + 8);
      bool have = Progress::hasSticker(s.id);
      region(10 + i, x, y, w, h, true);
      bool hov = hovered() == 10 + i;
      shape(ctx, x, y, w, h, have ? (sel == i ? "rgba(226,160,52,0.55)" : hov ? "rgba(255,255,255,0.7)" : "rgba(255,255,255,0.4)") : "rgba(107,85,64,0.12)", have ? INK : "rgba(107,85,64,0.45)", have ? 2.5f : 1.5f);
      if (have) { Gfx::sticker(ctx, s.id, x + w / 2, y + 78, w - 26, 128); plain(ctx, s.title, x + w / 2, y + h - 22, 17, INK, Align::Center, 800, w - 14); }
      else { plain(ctx, "?", x + w / 2, y + h / 2 - 8, 60, "rgba(107,85,64,0.4)", Align::Center, 800); plain(ctx, Content::stations[s.station].title, x + w / 2, y + h - 22, 15, "rgba(107,85,64,0.75)", Align::Center, 700, w - 14); }
    }
    if (sel >= 0) {
      auto& s = Content::stickers[sel];
      Gfx::sticker(ctx, s.id, 1043, 200, 260, 200);
      plain(ctx, s.title, 1043, 324, 26, RED, Align::Center, 800, 360);
      box(ctx, s.text, 872, 350, 344, 330, 20, INK, Align::Left, 600);
    } else box(ctx, n ? tr("Auf dieser Seite klebt noch nichts. Für jedes Gespräch und jedes Spiel gibt es Sticker.", "There is nothing on this page yet. You get stickers for every conversation and every game.") : tr("Noch ist das Album leer. Für jedes Gespräch und jedes Spiel gibt es Sticker mit einer kleinen Geschichte über Land und Leute.", "The album is still empty. Every conversation and every game brings you stickers with a little story about Brazil and its people."), 880, 250, 326, 300, 22, INK, Align::Center, 700, true);
    plain(ctx, std::to_string(n) + tr(" von ", " of ") + std::to_string(Content::stickers.size()), 1240, 43, 24, CREAM, Align::Right, 800);
    backButton(ctx);
    cursor(ctx);
  }
};

/* ---------- the options ---------- */
struct Options : State {
  std::vector<Setting> items;
  static std::string pct(float v) { return std::to_string((int)std::lround(v * 100)) + " %"; }
  Options() {
    items = {
      {[] { return tr("Stimmen: ", "Voices: ") + pct(A::voiceVol); }, nullptr, [](int d) { A::setVoiceVol(U::clamp(std::round(A::voiceVol * 10 + d) / 10, 0.1f, 1)); A::say(fem() ? "f" : "m", fem() ? "Tudo bem, obrigada!" : "Tudo bem, obrigado!"); }},
      {[] { return tr("Musik: ", "Music: ") + pct(A::musicVol); }, nullptr, [](int d) { A::setMusicVol(U::clamp(std::round(A::musicVol * 10 + d) / 10, 0, 1)); }},
      {[] { return tr("Geräusche: ", "Sounds: ") + pct(A::sfxVol); }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("right"); }},
      {[] { return std::string(tr("Du sagst: ", "You say: ")) + (fem() ? "obrigada" : "obrigado"); }, nullptr, [](int) { setFem(!fem()); A::say(fem() ? "f" : "m", fem() ? "Tudo bem, obrigada!" : "Tudo bem, obrigado!"); }},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string(tr("Schärfe: ", "Sharpness: ")) + (v <= 0 ? tr("automatisch", "automatic") : v == 1 ? "720p" : "1440p"); }, nullptr, [](int d) { int v = (int)Store::getNum("renderScale", 0); Store::set("renderScale", (double)((v + d + 3) % 3)); A::sfx("tap"); }}};
    if (!touchUI) items.push_back({[] { return std::string(tr("Vollbild: ", "Full screen: ")) + (Main::isFullscreen() ? tr("an", "on") : tr("aus", "off")); }, nullptr, [](int) { Main::toggleFullscreen(); }});
  }
  void enter(const Arg&) override { A::hush(); }
  void input(double) override {
    int c = clicked();
    if (backPressed(c)) { A::sfx("back"); Main::setState("title"); return; }
    if (c >= 10 && c < 10 + 2 * (int)items.size()) items[(c - 10) / 2].adjust((c - 10) % 2 ? 1 : -1);
  }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "titel", 0.45f);
    paper(ctx, 270, 96, 740, 560, nullptr, 9);
    title(ctx, tr("Optionen", "Options"), W / 2, 150, 44, RED);
    float y = 204, h = items.size() > 5 ? 66 : 76;
    for (size_t i = 0; i < items.size(); i++, y += h) {
      button(ctx, 10 + (int)i * 2, 310, y, 76, 54, "–", NORMAL, true, 30);
      button(ctx, 11 + (int)i * 2, 894, y, 76, 54, "+", NORMAL, true, 30);
      plain(ctx, items[i].label(), W / 2, y + 28, 25, INK, Align::Center, 800, 470);
    }
    if (!touchUI) plain(ctx, tr("F: Vollbild · M: Ton aus und an · Esc: zurück", "F: full screen · M: sound off and on · Esc: back"), W / 2, 632, 17, SOFT, Align::Center, 700);
    backButton(ctx);
    cursor(ctx);
  }
};

void initMenus() {
  registerState("title", new Title());
  registerState("brief", new Letter());
  registerState("karte", new Map());
  registerState("vila", new Place(true));
  registerState("ort", new Place(false));
  registerState("album", new Album());
  registerState("optionen", new Options());
}
}  // namespace TB
