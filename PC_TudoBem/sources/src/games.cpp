// TUDO BEM?: the seven games of the stations 2 to 8. What they share stands in Game: three levels, rounds, stars, stickers.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"

namespace I = Input;

namespace TB {
using namespace UI;

struct Game : State {
  enum Screen { PICK, PLAY, OVER } screen = PICK;
  std::string id, head, intro, host, praise, advice;
  std::vector<Level> levels;
  std::vector<std::string> gifts[3];                 // stickers for a level, or for a harder one
  int rounds = 8, lv = 0, round = 0, right = 0, stars_ = 0;
  bool solved = false, shown_ = false; int misses = 0;
  float t = 0, shake = 0; std::string note;
  std::vector<std::string> prizes;

  virtual void setup() = 0;                          // name, texts and prizes; again whenever the game is entered, as the language may have changed
  virtual void prepare() {}                          // a new level
  virtual void next() = 0;                           // a new round
  virtual void play(int c) = 0;
  virtual void robot() = 0;
  virtual void step(float) {}
  virtual void table(Canvas& ctx) = 0;
  virtual void backdrop(Canvas& ctx, float dim) = 0;

  void enter(const Arg&) override {
    setup(); screen = PICK; t = 0; note.clear(); A::hush(); Gfx::fxClear();
    A::music(Content::stations[Content::stationOf(id)].music, 0.55f); focus(20);
    if (Test::autoplay) start(U::clamp(Test::level, 0, 2));
  }
  void start(int l) { lv = l; round = right = 0; prizes.clear(); screen = PLAY; A::hush(); prepare(); begin(); }
  void begin() { t = 0; solved = shown_ = false; misses = 0; note.clear(); Lex::close(); next(); }
  void advance() { if (++round < rounds) begin(); else finish(); }
  void good(float x, float y) { solved = true; t = 0; note.clear(); if (!misses) right++; A::sfx("right", 0.6f); Gfx::burst(x, y, Rgb(226, 160, 52), 10, 180); }
  void bad(const std::string& why) { misses++; shake = 0.4f; note = why; A::sfx("wrong", 0.5f); }
  void finish() {
    screen = OVER; t = 0; Lex::close();
    float q = (float)right / rounds;
    stars_ = q >= 0.85f ? 3 : q >= 0.6f ? 2 : 1;
    Progress::setStars(id, lv, stars_);
    for (int i = 0; i <= lv; i++) for (auto& g : gifts[i]) if (Progress::addSticker(g)) prizes.push_back(g);
    A::hush(); A::sfx("found", 0.7f);
  }
  void input(double) override {
    if (Test::autoplay && screen == PLAY) { if (t > 0.5f) robot(); return; }
    int c = clicked();
    if (backPressed(c)) { A::hush(); A::sfx("back"); if (screen == PICK) goHome(id); else enter({}); return; }
    if (screen == PICK) { if (c >= 20 && c < 23) { A::sfx("ok"); start(c - 20); } return; }
    if (screen == OVER) { if (c == 1) { A::sfx("ok"); start(lv + 1); } if (c == 2) { A::sfx("ok"); goHome(id); } if (c == 3) { A::sfx("ok"); start(lv); } return; }
    if (Lex::click(c)) return;
    if (c == 12) { shown_ = true; A::sfx("tap"); return; }
    if (solved && (c == 13 || I::pressed.count("Space"))) { A::sfx("ok", 0.5f); A::hush(); advance(); return; }
    play(c);
  }
  void update(double dt) override { t += (float)dt; shake = std::max(0.f, shake - (float)dt); Gfx::fxUpdate((float)dt); if (screen == PLAY) step((float)dt); }
  float sway() const { return shake > 0 ? std::sin(shake * 60) * 7 * shake : 0; }

  /* ---------- drawing ---------- */
  void figure(Canvas& ctx, float x, float h) {
    float bob = A::speaker() == host ? std::fabs(std::sin(Main::clock() * 9)) * 4 : 0;
    std::string mood = solved ? "laugh" : misses && shake > 0 ? "puzzled" : A::speaker() == host ? "talk" : "smile";
    Gfx::picture(ctx, Gfx::image("fig/" + host + "_" + mood + ".png"), x, 720 + bob, h * 1.2f, h, 1, 1);
  }
  // what the host says: waves until the text may be seen
  void speech(Canvas& ctx, const std::string& pt, const std::string& de, float x = 300, float w = 700) {
    const float y = 76;
    paper(ctx, x, y, w, 150, nullptr, 6);
    if (solved || shown_) {
      Lex::sentence(ctx, pt, x + 20, y + 6, w - 40, 60, 24, Align::Center, true);
      box(ctx, de, x + 14, y + 68, w - 28, 28, 17, SOFT, Align::Center, 700, true);
    } else {
      bool talk = A::speaking();
      for (int i = 0; i < 9; i++) { float a = talk ? 0.35f + 0.65f * std::fabs(std::sin(Main::clock() * 7 + i * 1.7)) : 0.16f; shape(ctx, x + w / 2 - 124 + i * 28, y + 50 - 24 * a, 14, 48 * a, i % 3 == 1 ? OCHRE : i % 3 ? RED : TEAL, INK, 2, 0.8f); }
    }
    button(ctx, 10, x + 20, y + 100, 190, 44, tr("   Noch mal", "   Again"), QUIET, true, 17); speakerIcon(ctx, x + 48, y + 123, 20, INK, A::speaking());
    button(ctx, 11, x + 224, y + 100, 150, 44, tr("Langsam", "Slowly"), QUIET, true, 17);
    button(ctx, 12, x + w - 210, y + 100, 190, 44, tr("Text zeigen", "Show text"), QUIET, !solved && !shown_, 17);
  }
  void remark(Canvas& ctx, float cx, float y, float w = 460) { if (note.empty()) return; paper(ctx, cx - w / 2, y, w, 48, "rgba(226,160,52,0.4)", 5, 3); plain(ctx, note, cx, y + 25, 19, INK, Align::Center, 800, w - 20); }
  void goOn(Canvas& ctx, float x, float y, float w = 200) { if (solved) button(ctx, 13, x, y, w, 68, tr("WEITER", "NEXT"), PRIMARY, true, 24); }
  void draw(Canvas& ctx) override {
    beginFrame();
    backdrop(ctx, screen == PLAY ? 0.12f : 0.35f);
    if (screen == PICK) { drawPick(ctx); return; }
    if (screen == OVER) { drawOver(ctx); return; }
    table(ctx);
    float gap = std::min(30.f, 330.f / rounds);
    for (int i = 0; i < rounds; i++) { float x = 1246 - (rounds - 1 - i) * gap; ctx.beginPath(); ctx.arc(x, 42, gap * 0.37f, 0, U::TAU); ctx.fillStyle(i < round ? OCHRE : i == round ? RED : CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.3); ctx.stroke(); }
    paper(ctx, 92, 16, 178, 50, nullptr, 4, 2.5f);
    plain(ctx, tr("Sofort richtig: ", "Right first time: ") + std::to_string(right), 181, 42, 17, INK, Align::Center, 800, 164);
    backButton(ctx);
    Gfx::fxDraw(ctx);
    Lex::popup(ctx);
    cursor(ctx);
  }
  void drawPick(Canvas& ctx) {
    paper(ctx, 190, 70, 900, 600, nullptr, 9);
    title(ctx, head, W / 2, 126, 42, RED);
    plain(ctx, intro, W / 2, 176, 21, INK, Align::Center, 700, 840);
    for (int i = 0; i < 3 && i < (int)levels.size(); i++) {
      float y = 214 + i * 146;
      button(ctx, 20 + i, 230, y, 820, 128, "", QUIET);
      plain(ctx, levels[i].title, 262, y + 44, 27, INK, Align::Left, 800, 580);
      plain(ctx, levels[i].note, 262, y + 86, 20, SOFT, Align::Left, 700, 580);
      stars(ctx, 938, y + 64, 21, Progress::stars(id, i));
    }
    backButton(ctx);
    cursor(ctx);
  }
  void drawOver(Canvas& ctx) {
    paper(ctx, 240, 80, 800, 580, nullptr, 9);
    title(ctx, stars_ == 3 ? "Excelente!" : stars_ == 2 ? "Muito bem!" : "Continue assim!", W / 2, 142, 46, RED);
    plain(ctx, std::to_string(right) + tr(" von ", " of ") + std::to_string(rounds) + tr(" waren sofort richtig.", " were right the first time."), W / 2, 196, 22, INK, Align::Center, 700);
    stars(ctx, W / 2, 262, 36 * std::min(1.f, t * 3) + 1, stars_);
    if (!prizes.empty()) {
      plain(ctx, tr("Neu in deinem Stickeralbum", "New in your sticker album"), W / 2, 330, 20, SOFT, Align::Center, 800);
      for (size_t i = 0; i < prizes.size(); i++) { float x = W / 2 + (i - (prizes.size() - 1) / 2.f) * 240; Gfx::sticker(ctx, prizes[i], x, 420, 200, 140); if (auto* s = Content::sticker(prizes[i])) plain(ctx, s->title, x, 508, 19, INK, Align::Center, 800, 230); }
    } else box(ctx, stars_ == 3 ? praise : advice, 300, 340, 680, 120, 22, INK, Align::Center, 700, true);
    button(ctx, 2, lv < 2 ? 280 : 410, 560, 220, 66, tr("ZURÜCK", "BACK"), QUIET, true, 21);
    button(ctx, 3, lv < 2 ? 520 : 650, 560, 220, 66, tr("NOCH MAL", "PLAY AGAIN"), lv < 2 ? NORMAL : PRIMARY, true, 21);
    if (lv < 2) button(ctx, 1, 760, 560, 240, 66, tr("NÄCHSTE STUFE", "NEXT LEVEL"), PRIMARY, true, 21);
    Gfx::fxDraw(ctx);
    cursor(ctx);
  }
};
// the entries of a level in a new order
template <class T> static std::vector<int> deck(const std::vector<T>& v, int level) {
  std::vector<int> d; for (int i = 0; i < (int)v.size(); i++) if (v[i].level == level) d.push_back(i);
  std::shuffle(d.begin(), d.end(), U::rngEngine);
  return d;
}

/* ---------- 2 São Paulo: Chico's telephone ---------- */
struct Phone : Game {
  std::vector<std::string> parts; std::string answer, typed, text, last;
  void setup() override {
    id = "zahlen"; head = tr("Chicos Telefon", "Chico’s Telephone"); host = "chico"; intro = tr("Hör zu und tipp ein, was Seu Chico sagt.", "Listen and type in what Seu Chico says.");
    levels = {{tr("Telefonnummern", "Phone Numbers"), tr("Ziffer für Ziffer, und „meia“ ist die Sechs", "Digit by digit, and “meia” is six")}, {tr("Große Zahlen", "Big Numbers"), tr("Hausnummern und Preise bis 999", "House numbers and prices up to 999")}, {tr("Uhrzeiten", "Telling the Time"), tr("Von morgens bis abends: „São sete e meia da noite“", "From morning to evening: “São sete e meia da noite”")}};
    gifts[0] = {"futebol"}; gifts[1] = {"grafite"};
    praise = tr("Seu Chico hat alles richtig notiert. Das gab es seit 1975 nicht mehr.", "Seu Chico has written everything down correctly. That hasn’t happened since 1975."); advice = tr("Sprich die Zahlen laut mit, am besten beim Treppensteigen. Dann sitzen sie bald.", "Say the numbers out loud, ideally while climbing stairs. They will soon stick.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::sceneryPart(ctx, "paulo", 0.2f, 0.62f, 2.1f, dim); }
  void next() override {
    parts.clear(); typed.clear(); text.clear(); answer.clear();
    do { parts.clear(); answer.clear(); make(); } while (answer == last);
    last = answer;
    for (size_t i = 0; i < parts.size(); i++) text += (i ? lv == 0 ? ", " : " " : "") + parts[i];
    if (lv == 2) text += "."; else text[0] = (char)std::toupper((unsigned char)text[0]);
    say(false);
  }
  void make() {
    if (lv == 0) {
      int n = round < 4 ? 4 : 5;
      for (int i = 0; i < n; i++) { int d = U::randi(0, 9); if (i == 0 && d == 0) d = 9; answer += (char)('0' + d); parts.push_back(d == 6 && U::randi(0, 3) ? "meia" : ptNumber(d)); }
    } else if (lv == 1) {
      int n = round < 3 ? U::randi(21, 99) : U::randi(101, 999);
      if (n > 99 && n % 100 > 10 && n % 100 < 20) n += 20;     // (there is no recording for "e doze")
      if (n > 999) n = 987;
      answer = std::to_string(n);
      if (n > 100) { if (n % 100 == 0) parts.push_back(ptNumber(n)); else { std::string w = ptNumber(n); parts.push_back(w.substr(0, w.find(' '))); } }
      int r = n % 100;
      if (n == 100) parts.push_back("cem");
      else if (r) {
        bool pre = n > 100;
        if (r < 20) parts.push_back((pre ? "e " : "") + ptNumber(r));
        else { parts.push_back((pre ? "e " : "") + ptNumber(r / 10 * 10)); if (r % 10) parts.push_back("e " + ptNumber(r % 10)); }
      }
    } else {
      int kind = U::randi(0, 9), h, min = 0;
      static const int M[5] = {0, 30, 15, 10, 20}; static const char* S[5] = {"", "e meia", "e quinze", "e dez", "e vinte"};
      int m = U::randi(0, 4); min = M[m];
      if (kind == 0) { h = 12; parts = {"É meio-dia"}; if (m) parts.push_back(S[m]); }
      else {
        const char* when; int say;
        if (kind < 5) { say = U::randi(5, 11); h = say; when = "da manhã"; } else if (kind < 7) { say = U::randi(1, 6); h = say + 12; when = "da tarde"; } else { say = U::randi(7, 11); h = say + 12; when = "da noite"; }
        std::string n = say == 1 ? "É uma" : say == 2 ? "São duas" : "São " + ptNumber(say);
        if (!m) parts = {n + (say == 1 ? " hora" : " horas"), when}; else parts = {n, S[m], when};
      }
      char b[8]; std::snprintf(b, sizeof b, "%02d%02d", h, min); answer = b;
    }
  }
  void say(bool slow) { A::hush(); for (auto& p : parts) A::sayNext("chico", p, slow); }
  void check() {
    if (typed == answer) { good(610, 330); return; }
    typed.clear(); bad(misses ? tr("Hör noch einmal zu, oder lass dir den Text zeigen.", "Listen again, or let the game show you the text.") : tr("Das war es noch nicht. Noch einmal!", "That wasn’t it yet. Once more!")); say(misses > 1);
  }
  void play(int c) override {
    if (c == 10) say(false);
    if (c == 11) say(true);
    if (solved) return;
    for (auto& k : I::pressed) { if (k.size() == 6 && k.compare(0, 5, "Digit") == 0) c = 100 + (k[5] - '0'); if (k.size() == 7 && k.compare(0, 6, "Numpad") == 0 && std::isdigit((unsigned char)k[6])) c = 100 + (k[6] - '0'); }
    if (I::pressed.count("Backspace") || I::pressed.count("Delete")) c = 110;
    if (c >= 100 && c < 110 && typed.size() < (lv == 1 ? 3 : answer.size())) { typed += (char)('0' + c - 100); A::sfx("tap", 0.6f, 0, 0.8f + (c - 100) * 0.05f); note.clear(); if (lv != 1 && typed.size() == answer.size()) check(); }
    if (c == 110 && !typed.empty()) { typed.pop_back(); A::sfx("drop", 0.5f); }
    if (c == 111 && !typed.empty()) check();
  }
  void robot() override { if (solved) { if (t > 0.9f) advance(); return; } if (round % 4 == 3 && !misses) { typed = "1"; check(); return; } typed = answer; check(); }
  void table(Canvas& ctx) override {
    figure(ctx, 190, 380);
    std::string shownAs = solved ? answer : typed;
    speech(ctx, text, lv == 2 ? answer.substr(0, 2) + ":" + answer.substr(2) + tr(" Uhr", "") : answer);
    // the display
    paper(ctx, 372 + sway(), 252, 400, 130, nullptr, 6);
    shape(ctx, 392 + sway(), 272, 360, 90, "#2c3a34", INK, 3);
    std::string d;
    if (lv == 1) d = shownAs.empty() ? "…" : shownAs;
    else for (size_t i = 0; i < answer.size(); i++) { if (lv == 2 && i == 2) d += " :"; d += (i ? " " : "") + (i < shownAs.size() ? std::string(1, shownAs[i]) : std::string("–")); }
    plain(ctx, d, 572 + sway(), 318, 50, solved ? "#cfe08a" : "#f6e2ba", Align::Center, 800, 340);
    remark(ctx, 572, 404, 400);
    if (solved) paper(ctx, 376, 400, 392, 138, nullptr, 5, 3);
    if (solved) box(ctx, lv == 0 && text.find("eia") != std::string::npos ? tr("„Meia“ kommt von „meia dúzia“, ein halbes Dutzend. So verwechselt am Telefon niemand „seis“ mit „três“.", "“Meia” comes from “meia dúzia”, half a dozen. That way nobody on the phone mixes up “seis” and “três”.") : lv == 2 && answer.substr(2) == "30" ? tr("Achtung: „sete e meia“ heißt halb acht, wörtlich „sieben und eine halbe“.", "“Sete e meia” is half past seven, literally “seven and a half”.") : tr("Tippe oben auf die Wörter, wenn du etwas nachschauen willst.", "Tap the words above if you want to look something up."), 392, 404, 360, 130, 18, INK, Align::Center, 700, true);
    goOn(ctx, 472, 560);
    // the keys
    paper(ctx, 826, 240, 424, 466, nullptr, 7);
    for (int i = 0; i < 12; i++) {
      float x = 846 + (i % 3) * 130, y = 258 + (i / 3) * 110;
      static const int K[12] = {101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 100, 111};
      int k = K[i];
      if (k == 111 && lv != 1) continue;
      button(ctx, k, x, y, 120, 98, k == 110 ? "←" : k == 111 ? "OK" : std::to_string(k - 100), k == 111 ? PRIMARY : k == 110 ? QUIET : TILE, !solved && (k < 110 || !typed.empty()), 38);
    }
  }
};

/* ---------- 3 Minas Gerais: Dona Cida's kitchen ---------- */
struct Kitchen : Game {
  std::vector<int> d; const Task* k = nullptr; int done = 0, wrongAt = -1; float wrongT = 0;
  void setup() override {
    id = "kueche"; head = tr("Dona Cidas Küche", "Dona Cida’s Kitchen"); host = "cida"; intro = tr("Tippe an, was Dona Cida braucht, und zwar in der richtigen Reihenfolge.", "Tap what Dona Cida needs, and do it in the right order.");
    levels = {{tr("Gib mir mal …", "Pass Me the …"), tr("Eine Sache nach der anderen", "One thing at a time")}, {tr("Jetzt wird gekocht", "Now We’re Cooking"), tr("Schneiden, mischen, schmelzen: zwei Sachen auf einmal", "Cut, mix, melt: two things at once")}, {"Primeiro, depois, antes", tr("Zuerst, danach, davor. Und manches gar nicht!", "First, after, before. And some things not at all!")}};
    gifts[0] = {"profeta"}; gifts[1] = {"jabuticaba"};
    praise = tr("Dona Cida gibt dir den Kochlöffel. Das macht sie sonst nie.", "Dona Cida hands you the wooden spoon. She never does that."); advice = tr("Achte auf die kleinen Wörter: primeiro, depois, antes. Sie bestimmen, was zuerst kommt.", "Watch the little words: primeiro, depois, antes. They decide what comes first.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::scenery(ctx, "mineira", dim); }
  void prepare() override { d = deck(Content::tasks, lv + 1); rounds = std::min(8, (int)d.size()); }
  void next() override { k = &Content::tasks[d[round]]; done = 0; wrongAt = -1; A::say(host, k->pt); }
  void touch(int i) {
    if (i == k->want[done]) { done++; A::sfx("drop", 0.7f, 0, 0.9f + done * 0.08f); note.clear(); if (done == (int)k->want.size()) good(640, 330); }
    else { wrongAt = i; wrongT = 0.6f; bool later = std::find(k->want.begin() + done, k->want.end(), i) != k->want.end(); bad(later ? tr("Das kommt auch dran, aber noch nicht jetzt.", "That one’s turn will come, but not yet.") : tr("Das braucht sie gerade nicht.", "She doesn’t need that right now.")); if (misses > 1) shown_ = true; }
  }
  void play(int c) override {
    if (c == 10) A::say(host, k->pt);
    if (c == 11) A::say(host, k->pt, true);
    if (!solved && c >= 100 && c < 112) touch(c - 100);
  }
  void step(float dt) override { wrongT = std::max(0.f, wrongT - dt); }
  void robot() override { if (solved) { if (t > 0.9f) advance(); return; } if (round % 4 == 3 && !misses) { touch((k->want[0] + 5) % 12); return; } touch(k->want[done]); }
  void table(Canvas& ctx) override {
    speech(ctx, k->pt, k->de);
    float bob = A::speaker() == host ? std::fabs(std::sin(Main::clock() * 9)) * 4 : 0;
    ctx.save(); ctx.clipRect(0, 0, W, 446);
    Gfx::picture(ctx, Gfx::image(std::string("fig/cida_") + (solved ? "laugh" : shake > 0 ? "puzzled" : "talk") + ".png"), 160, 448 + bob, 320, 320, 1, 1);
    ctx.restore();
    // the board: what has been handed over
    int n = (int)k->want.size();
    for (int i = 0; i < n; i++) {
      float x = 640 + (i - (n - 1) / 2.f) * 160 + sway(), y = 320;
      shape(ctx, x - 68, y - 66, 136, 132, i < done ? "#fbeccb" : "rgba(246,226,186,0.55)", INK, 2.5f);
      if (i < done) { auto& q = Content::things[k->want[i]]; Gfx::picture(ctx, Gfx::image("zeug/" + q.id + ".png"), x, y - 10, 104, 88); plain(ctx, q.pt, x, y + 50, 16, INK, Align::Center, 800, 126); }
      else plain(ctx, std::to_string(i + 1), x, y, 44, "rgba(107,85,64,0.5)", Align::Center, 800);
    }
    remark(ctx, 640, 392);
    goOn(ctx, 1030, 296);
    for (int i = 0; i < 12; i++) {
      auto& q = Content::things[i];
      const float w = 196, h = 126; float x = 40 + (i % 6) * 202, y = 446 + (i / 6) * 134;
      region(100 + i, x, y, w, h, !solved);
      bool hov = !solved && hovered() == 100 + i, down = !solved && pressed(100 + i), w_ = wrongT > 0 && wrongAt == i;
      float o = down ? 3 : 0;
      if (!down) shape(ctx, x + 4, y + 4, w, h, "rgba(34,24,16,0.5)", nullptr, 0);
      shape(ctx, x + o, y + o, w, h, w_ ? "#dba08e" : hov ? "#fffaf0" : "#f8e6c0", INK, hov ? 3.5f : 2.5f);
      bool label = lv == 0 || solved;
      Gfx::picture(ctx, Gfx::image("zeug/" + q.id + ".png"), x + w / 2 + o, y + (label ? 50 : 62) + o, w - 40, label ? 84 : 106);
      if (label) plain(ctx, q.pt, x + w / 2 + o, y + h - 17 + o, 18, INK, Align::Center, 800, w - 16);
    }
  }
};

/* ---------- 4 Rio: the way to the shop ---------- */
struct Ways : Game {
  static constexpr float MX = 330, MY = 238, MW = 924, MH = 466;
  static float vx(int i) { return MX + 66 + 132 * i; }
  static float hy(int j) { return MY + MH - 116 * (j + 1); }
  struct Pt { float x, y; };
  std::vector<Pt> spots, path; int goal = 0, badSpot = -1; std::vector<std::string> say_; std::string pt, de; float walk = 0; uint32_t town = 7;
  void setup() override {
    id = "wege"; head = tr("Der Weg zum Laden", "The Way to the Shop"); host = "neide"; intro = tr("Du stehst unten in der Mitte und schaust die Straße hinauf. Finde den Laden!", "You are at the bottom in the middle, looking up the street. Find the shop!");
    levels = {{tr("Einmal abbiegen", "One Turn"), tr("Rechts oder links, und in welche Straße?", "Right or left, and into which street?")}, {tr("Zweimal abbiegen", "Two Turns"), tr("Vorsicht: Nach dem Abbiegen drehen sich rechts und links mit", "Careful: once you turn, left and right turn with you")}, {tr("Bis vor die Tür", "Right to the Door"), tr("Zweimal abbiegen, und dann noch die Straßenseite", "Two turns, and then the side of the street as well")}};
    gifts[0] = {"corrente"};
    praise = tr("Dona Neide hat ihren Kleber, und du kennst Santa Teresa besser als Rafa.", "Dona Neide has her glue, and you know Santa Teresa better than Rafa does."); advice = tr("Stell dir vor, du gehst wirklich. Oder steh auf und dreh dich mit!", "Imagine you are really walking. Or get up and turn along!");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::sceneryPart(ctx, "rio", 0.2f, 0.55f, 1.8f, dim); }
  void next() override {
    static const char* N[3] = {"primeira", "segunda", "terceira"}; const char* ND[3] = {tr("erste", "first"), tr("zweite", "second"), tr("dritte", "third")};
    town = (uint32_t)U::randi(1, 99999); badSpot = -1; walk = 0; spots.clear(); say_.clear(); path.clear();
    int a = U::randi(0, 2), dir = U::randi(0, 1) ? 1 : -1;
    path = {{vx(3), MY + MH}, {vx(3), hy(a)}};
    auto side = [](bool r) { return std::string(r ? "à direita" : "à esquerda"); };
    auto sideDe = [](bool r) { return std::string(r ? tr("rechts", "right") : tr("links", "left")); };
    if (lv == 2 && U::randi(0, 2) == 0) { say_.push_back("Segue reto."); de = tr("Geh geradeaus. ", "Go straight ahead. "); } else de.clear();
    say_.push_back("Vira " + side(dir > 0) + " na " + N[a] + " rua.");
    de += tr("Bieg in die ", "Take the ") + std::string(ND[a]) + tr(" Straße ", " street on the ") + sideDe(dir > 0) + tr(" ab. ", ". ");
    if (lv == 0) {
      for (int j = 0; j < 3; j++) for (int s = -1; s <= 1; s += 2) { if (j == a && s == dir) goal = (int)spots.size(); spots.push_back({s > 0 ? MX + MW - 30 : MX + 30, hy(j)}); }
      say_.push_back("Vai até o fim da rua."); de += tr("Geh bis zum Ende der Straße.", "Go to the end of the street.");
      path.push_back({dir > 0 ? MX + MW - 30 : MX + 30, hy(a)});
    } else {
      int n = U::randi(0, 2), col = 3 + dir * (n + 1); bool r = U::randi(0, 1);
      int up = (dir > 0) == r ? 1 : -1;                   // going east, right is down the map; going west it is up
      if (a == 2 && up < 0 && hy(a) - 116 < MY - 20) { r = !r; up = -up; }
      float ty = hy(a) + up * 58;
      say_.push_back("Depois vira " + side(r) + " na " + N[n] + " rua."); de += tr("Bieg dann in die ", "Then take the ") + std::string(ND[n]) + tr(" Straße ", " street on the ") + sideDe(r) + tr(" ab.", ".");
      path.push_back({vx(col), hy(a)}); path.push_back({vx(col), ty});
      bool rs = U::randi(0, 1); float gx = vx(col);
      if (lv == 2) {
        gx += (rs == (up < 0) ? 1 : -1) * 33.f;           // walking up the map, right is right
        say_.push_back(std::string("A loja fica do lado ") + (rs ? "direito." : "esquerdo.")); de += std::string(tr(" Der Laden ist auf der ", " The shop is on the ")) + (rs ? tr("rechten", "right") : tr("linken", "left")) + tr(" Seite.", " side.");
      }
      for (int i = 0; i < 7; i++) if (i != 3) for (int j = 0; j < 4; j++) for (int s = -1; s <= 1; s += 2) {
        if (lv == 1 && s > 0) continue;
        Pt p{vx(i) + (lv == 2 ? s * 33.f : 0), hy(j) + 58};
        if (std::fabs(p.x - gx) < 2 && std::fabs(p.y - ty) < 2) goal = (int)spots.size();
        spots.push_back(p);
      }
    }
    pt.clear(); for (auto& s : say_) pt += (pt.empty() ? "" : " ") + s;
    talk(false);
  }
  void talk(bool slow) { A::hush(); for (auto& s : say_) A::sayNext(host, s, slow); }
  void choose(int i) { if (i == goal) { good(spots[i].x, spots[i].y); walk = 0; } else { badSpot = i; bad(misses ? tr("Lass dir den Text zeigen und geh den Weg mit dem Finger ab.", "Let the game show you the text and trace the way with your finger.") : tr("Dort steht kein Laden. Hör noch einmal zu.", "There is no shop there. Listen again.")); if (misses > 1) shown_ = true; } }
  void play(int c) override { if (c == 10) talk(false); if (c == 11) talk(true); if (!solved && c >= 100 && c < 100 + (int)spots.size()) choose(c - 100); }
  void step(float dt) override { if (solved) walk = std::min(1.f, walk + dt * 0.45f); }
  void robot() override { if (solved) { if (t > 1.2f) advance(); return; } choose(round % 4 == 3 && !misses ? (goal + 1) % (int)spots.size() : goal); }
  Pt along(float k) const {
    float len = 0; for (size_t i = 1; i < path.size(); i++) len += std::fabs(path[i].x - path[i - 1].x) + std::fabs(path[i].y - path[i - 1].y);
    float at = k * len;
    for (size_t i = 1; i < path.size(); i++) { float l = std::fabs(path[i].x - path[i - 1].x) + std::fabs(path[i].y - path[i - 1].y); if (at <= l && l > 0) return {path[i - 1].x + (path[i].x - path[i - 1].x) * at / l, path[i - 1].y + (path[i].y - path[i - 1].y) * at / l}; at -= l; }
    return path.back();
  }
  void table(Canvas& ctx) override {
    figure(ctx, 165, 330);
    speech(ctx, pt, de, 330, 924);
    // the town from above: streets and blocks of houses
    paper(ctx, MX - 8, MY - 6, MW + 16, MH + 10, nullptr, 7);
    ctx.save(); ctx.clipRect(MX, MY, MW, MH);
    ctx.fillStyle("#ecd3a2"); ctx.fillRect(MX, MY, MW, MH);
    float street = lv == 2 ? 104 : 40;
    (void)street;
    U::Rng r(town);
    for (int i = 0; i <= 7; i++) for (int j = 0; j <= 3; j++) {
      const float gap = 17;
      float x0 = i ? vx(i - 1) + gap : MX - 20, x1 = i < 7 ? vx(i) - gap : MX + MW + 20, y1 = j ? hy(j - 1) - gap : MY + MH + 20, y0 = j < 3 ? hy(j) + gap : MY - 20;
      double q = r(); static const char* C[5] = {"#c9704f", "#d99a3f", "#7f9450", "#4c8483", "#d8b27a"};
      const char* c = C[(int)(r() * 5) % 5];
      if (y1 - y0 < 10 || x1 - x0 < 10) continue;
      if (q < 0.14) {   // a small park
        shape(ctx, x0, y0, x1 - x0, y1 - y0, "#9aae62", INK, 2.2f);
        for (int k = 0; k < 4; k++) { float tx = x0 + 18 + (float)r() * (x1 - x0 - 36), ty = y0 + 16 + (float)r() * (y1 - y0 - 32); ctx.beginPath(); ctx.arc(tx, ty, 9, 0, U::TAU); ctx.fillStyle("#5f7430"); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(1.8); ctx.stroke(); }
        continue;
      }
      shape(ctx, x0, y0, x1 - x0, y1 - y0, "#f3dfb4", INK, 2.2f);
      // two or three roofs
      int n = 2; float hh = (y1 - y0 - 10) / n;
      for (int k = 0; k < n; k++) { float ry = y0 + 5 + k * hh, rx = x0 + 5, rw = x1 - x0 - 10; ctx.fillStyle(k ? C[(int)(r() * 5) % 5] : c); ctx.fillRect(rx, ry, rw, hh - 5); ctx.strokeStyle("rgba(34,28,24,0.75)"); ctx.lineWidth(1.6); ctx.strokeRect(rx, ry, rw, hh - 5); ctx.beginPath(); ctx.moveTo(rx, ry + (hh - 5) / 2); ctx.lineTo(rx + rw, ry + (hh - 5) / 2); for (float lx = rx + 8; lx < rx + rw - 3; lx += 9) { ctx.moveTo(lx, ry + 3); ctx.lineTo(lx, ry + hh - 9); } ctx.strokeStyle("rgba(34,28,24,0.28)"); ctx.lineWidth(1.3); ctx.stroke(); }
    }
    ctx.restore();
    if (solved) {   // the way that was meant
      ctx.strokeStyle(RED); ctx.lineWidth(7); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineCap(BL_STROKE_CAP_ROUND); ctx.beginPath(); ctx.moveTo(path[0].x, path[0].y - 8);
      for (float k = 0; k < walk; k += 0.01f) { Pt p = along(k); ctx.lineTo(p.x, p.y); }
      Pt e = along(walk); ctx.lineTo(e.x, e.y); ctx.stroke(); ctx.lineCap(BL_STROKE_CAP_BUTT);
    }
    float R = lv == 2 ? 13 : 16;
    for (int i = 0; i < (int)spots.size(); i++) {
      auto& p = spots[i];
      region(100 + i, p.x - (lv == 2 ? 30 : 34), p.y - 30, lv == 2 ? 60 : 68, 60, !solved);
      bool hov = !solved && hovered() == 100 + i, g = solved && i == goal, b = i == badSpot && !solved;
      ctx.beginPath(); ctx.arc(p.x, p.y, g ? R + 5 : hov ? R + 2 : R, 0, U::TAU); ctx.fillStyle(g ? LEAF : b ? "#8a4a3a" : hov ? OCHRE : CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.8); ctx.stroke();
      if (g) tick(ctx, p.x, p.y, R * 1.3f, CREAM); else if (b) plain(ctx, "×", p.x, p.y, 26, CREAM, Align::Center, 800);
    }
    // you: an arrow that points up the street
    Pt y = solved ? along(walk) : Pt{vx(3), MY + MH - 24};
    if (!solved) {
      ctx.beginPath(); ctx.moveTo(y.x, y.y - 24); ctx.lineTo(y.x + 17, y.y + 6); ctx.lineTo(y.x + 6, y.y + 3); ctx.lineTo(y.x + 6, y.y + 20); ctx.lineTo(y.x - 6, y.y + 20); ctx.lineTo(y.x - 6, y.y + 3); ctx.lineTo(y.x - 17, y.y + 6); ctx.closePath();
      ctx.fillStyle(RED); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.8); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
    } else if (walk < 0.99f) { ctx.beginPath(); ctx.arc(y.x, y.y, 11, 0, U::TAU); ctx.fillStyle(RED); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.8); ctx.stroke(); }
    remark(ctx, 790, 648, 620);
    goOn(ctx, 90, 250);
  }
};

/* ---------- 5 Pantanal: the photo safari ---------- */
struct Safari : Game {
  std::vector<int> d, cards; const Task* k = nullptr; int badCard = -1;
  void setup() override {
    id = "safari"; head = tr("Fotosafari", "Photo Safari"); host = "marina"; intro = tr("Marina beschreibt ein Tier. Welches meint sie? Mach das Foto!", "Marina describes an animal. Which one does she mean? Take the photo!");
    levels = {{tr("Groß, klein, bunt", "Big, Small, Colorful"), tr("Farben, Zähne, Beine und Schnäbel", "Colors, teeth, legs and beaks")}, {tr("Was es frisst und tut", "What It Eats and Does"), tr("Verben aus dem Alltag der Tiere", "Verbs from the animals’ everyday life")}, {tr("Vergleiche", "Comparisons"), tr("Größer als, kleiner als, fast so groß wie", "Bigger than, smaller than, almost as big as")}};
    gifts[0] = {"jacare"}; gifts[1] = {"anta"};
    praise = tr("Marinas Forschung ist gerettet, und alle zwölf Tiere haben gelächelt.", "Marina’s research is saved, and all twelve animals smiled."); advice = tr("Achte auf Wörter wie „comprido“, „bico“ oder „maior do que“. Eins davon verrät das Tier fast immer.", "Watch for words like “comprido”, “bico” or “maior do que”. One of them nearly always gives the animal away.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::sceneryPart(ctx, "pantanal", 0.74f, 0.62f, 1.7f, dim); }
  void prepare() override { d = deck(Content::clues, lv + 1); rounds = std::min(8, (int)d.size()); }
  void next() override {
    k = &Content::clues[d[round]]; badCard = -1;
    cards.clear(); for (int i = 0; i < (int)Content::animals.size(); i++) if (i != k->want[0]) cards.push_back(i);
    std::shuffle(cards.begin(), cards.end(), U::rngEngine); cards.resize(5); cards.push_back(k->want[0]); std::shuffle(cards.begin(), cards.end(), U::rngEngine);
    A::say(host, k->pt);
  }
  void choose(int i) {
    if (cards[i] == k->want[0]) {
      good(480 + (i % 3) * 305, 350 + (i / 3) * 232);
      std::string r = Content::recordingOf(wordsOf(Content::animals[cards[i]].pt).back()); if (A::has("vok", r)) { A::hush(); A::sayNext("vok", r); }
    } else { badCard = i; bad(tr("Nein, das ist ", "No, that is ") + std::string(Content::animals[cards[i]].pt) + ", " + Content::animals[cards[i]].de + "."); if (misses > 1) shown_ = true; }
  }
  void play(int c) override { if (c == 10) A::say(host, k->pt); if (c == 11) A::say(host, k->pt, true); if (!solved && c >= 100 && c < 106) choose(c - 100); }
  void robot() override { if (solved) { if (t > 0.9f) advance(); return; } int g = 0; while (cards[g] != k->want[0]) g++; choose(round % 4 == 3 && !misses ? (g + 1) % 6 : g); }
  void table(Canvas& ctx) override {
    figure(ctx, 165, 350);
    speech(ctx, k->pt, k->de, 330, 924);
    for (int i = 0; i < 6; i++) {
      auto& q = Content::animals[cards[i]];
      const float w = 296, h = 222; float x = 330 + (i % 3) * 314, y = 242 + (i / 3) * 234;
      region(100 + i, x, y, w, h, !solved);
      bool hov = !solved && hovered() == 100 + i, g = solved && cards[i] == k->want[0], b = i == badCard;
      float o = !solved && pressed(100 + i) ? 3 : 0;
      paper(ctx, x + o + (b ? sway() : 0), y + o, w, h, g ? "rgba(109,128,56,0.35)" : b ? "rgba(178,66,40,0.3)" : hov ? "rgba(255,255,255,0.45)" : solved ? "rgba(120,95,65,0.3)" : nullptr, 6 - o, g || hov ? 4 : 3);
      Gfx::picture(ctx, Gfx::image("tier/" + q.id + ".png"), x + w / 2 + o, y + (g || b ? 92 : 110) + o, w - 40, g || b ? 156 : 184, solved && !g ? 0.45f : 1);
      if (g || b) plain(ctx, q.pt + " · " + q.de, x + w / 2 + o, y + h - 24 + o, 19, INK, Align::Center, 800, w - 20);
    }
    remark(ctx, 790, 440, 560);
    goOn(ctx, 90, 250);
  }
};

/* ---------- 6 Salvador: drumming the verbs ---------- */
struct Drums : Game {
  std::vector<std::pair<int, int>> d;             // verb, person
  float x = 0, flash[4] = {}, wait = 0, beat = 0; int hitAt = -1, beats = 0; bool hit = false, late = false;
  void setup() override {
    id = "trommeln"; head = tr("Verben trommeln", "Drumming Verbs"); host = "tonho"; intro = tr("Wer tut es? Schlag die Trommel, die zur Form gehört, bevor die Karte vorbeizieht.", "Who is doing it? Hit the drum that goes with the form before the card has passed.");
    gifts[0] = {"trio"}; gifts[1] = {"males"}; gifts[2] = {"coco"};
    praise = tr("Mestre Tonho nickt. Mehr Lob gibt es in der Roda nicht.", "Mestre Tonho nods. There is no higher praise in the roda."); advice = tr("Hör auf das Ende: -o, -a, -amos, -am. In der Endung steckt die Person.", "Listen to the end: -o, -a, -amos, -am. The ending tells you the person.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::sceneryPart(ctx, "salvador", 0.78f, 0.6f, 1.7f, dim + 0.08f); }
  static std::string who(int p) { static const char* W4[4] = {"eu", "você, ele, ela, a gente", "nós", "vocês, eles, elas"}; return W4[p]; }
  static std::string whoDe(int p) { const char* W4[4] = {tr("ich", "I"), tr("du, er, sie, wir", "you, he, she, we"), tr("wir", "we"), tr("ihr, sie", "you all, they")}; return W4[p]; }
  float time() const { return 6.2f - lv * 0.5f; }  // seconds for the way across the screen
  void prepare() override {
    levels = Content::drumLevels; d.clear();
    for (int v : deck(Content::verbs, lv + 1)) { std::vector<int> p = {0, 1, 2, 3}; std::shuffle(p.begin(), p.end(), U::rngEngine); for (int i = 0; i < 3; i++) d.push_back({v, p[i]}); }
    rounds = (int)d.size(); beat = 0; beats = 0;
  }
  void enter(const Arg& a) override { levels = Content::drumLevels; Game::enter(a); }
  const Verb& verb() const { return Content::verbs[d[round].first]; }
  int person() const { return d[round].second; }
  void next() override { x = 1300; hit = late = false; hitAt = -1; wait = 0; std::string r = Content::recordingOf(verb().form[person()]); say(); }
  void say() { A::hush(); std::string f = verb().form[person()], r = Content::recordingOf(f); if (A::has("vok", r)) A::sayNext("vok", r); }
  void strike(int p) {
    flash[p] = 0.35f; A::sfx("drum" + std::to_string(p), 1.1f);
    if (hit || late) return;
    hit = true; hitAt = p; solved = true; t = 0;
    if (p == person()) { right++; Gfx::burst(x + 120, 310, Rgb(226, 160, 52), 10, 180); wait = 0.75f; } else { shake = 0.4f; A::sfx("wrong", 0.35f); wait = 2.1f; }
  }
  void play(int c) override {
    static const char* K[4][3] = {{"Digit1", "KeyD", "KeyA"}, {"Digit2", "KeyF", "KeyS"}, {"Digit3", "KeyJ", "KeyK"}, {"Digit4", "KeyK", "KeyL"}};
    for (int p = 0; p < 4; p++) if (c == 100 + p || I::pressed.count(K[p][0]) || I::pressed.count(K[p][1])) { strike(p); break; }
  }
  void step(float dt) override {
    for (auto& f : flash) f = std::max(0.f, f - dt);
    beat += dt; if (beat > 0.5f) { beat -= 0.5f; beats++; if (!A::speaking()) A::sfx(beats % 4 == 0 ? "drum0" : beats % 4 == 2 ? "drum1" : "drum3", beats % 2 ? 0.10f : 0.22f); }
    if (Lex::open()) return;
    if (!hit && !late) { x -= dt * 1480 / time(); if (x < -230) { late = true; solved = true; shake = 0.3f; wait = 2.1f; t = 0; A::sfx("wrong", 0.35f); } }
    else { if (hit && hitAt == person()) x -= dt * 200; wait -= dt; if (wait <= 0) advance(); }
  }
  void robot() override { if (!hit && !late && t > 0.7f) strike(round % 6 == 5 ? (person() + 1) % 4 : person()); }
  void table(Canvas& ctx) override {
    auto& v = verb(); int p = person(); bool ok = hit && hitAt == p, sol = hit || late;
    paper(ctx, 330, 80, 620, 104, nullptr, 6);
    title(ctx, v.inf, 640, 116, 40, RED);
    plain(ctx, v.de, 640, 158, 21, INK, Align::Center, 800, 590);
    // the lane
    ctx.fillStyle("rgba(246,226,186,0.35)"); ctx.fillRect(0, 244, W, 128); ctx.strokeStyle(INK); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(0, 244); ctx.lineTo(W, 244); ctx.moveTo(0, 372); ctx.lineTo(W, 372); ctx.stroke();
    float cx = sol && !ok ? 520 + sway() : x;
    if (!(ok && wait < 0.15f)) { paper(ctx, cx, 262, 240, 92, ok ? "rgba(109,128,56,0.5)" : sol ? "rgba(178,66,40,0.35)" : nullptr, 6); plain(ctx, v.form[p], cx + 120, 309, 36, INK, Align::Center, 800, 220); }
    if (sol && !ok) { paper(ctx, 300, 378, 680, 50, "rgba(226,160,52,0.4)", 5, 3); std::string w = who(p); plain(ctx, w.substr(0, w.find(',')) + " " + v.form[p] + "   (" + who(p) + ")", 640, 404, 24, INK, Align::Center, 800, 650); }
    for (int i = 0; i < 4; i++) {
      float dx = 176 + i * 310, dy = 470, w = 252, h = 210, k = flash[i] / 0.35f; bool g = sol && !ok && i == p;
      region(100 + i, dx - w / 2 - 14, dy - 50, w + 28, h + 82, true);
      bool hov = hovered() == 100 + i;
      dy += 8 * k;
      static const char* C[4] = {RED, TEAL, OCHRE, LEAF};
      ctx.beginPath(); ctx.moveTo(dx - w / 2, dy); ctx.lineTo(dx - w / 2 + 16, dy + h); ctx.bezierCurveTo(dx - w / 4, dy + h + 26, dx + w / 4, dy + h + 26, dx + w / 2 - 16, dy + h); ctx.lineTo(dx + w / 2, dy); ctx.closePath();
      ctx.fillStyle(C[i]); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(4.5); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
      ctx.strokeStyle(CREAM); ctx.lineWidth(4); ctx.beginPath(); for (int z = 0; z <= 6; z++) { float zx = dx - w / 2 + 12 + z * (w - 24) / 6, zy = z % 2 ? dy + h - 6 : dy + 40; if (z) ctx.lineTo(zx, zy); else ctx.moveTo(zx, zy); } ctx.stroke();
      ctx.beginPath(); ctx.ellipse(dx, dy, w / 2, 40, 0, 0, U::TAU); ctx.fillStyle(g ? "#cfe08a" : k > 0 ? "#ffffff" : hov ? "#fffaf0" : "#f6e2ba"); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(4.5); ctx.stroke();
      shape(ctx, dx - 112, dy + 66, 224, 84, "#f6e2ba", INK, 3);
      box(ctx, who(i), dx - 104, dy + 68, 208, 56, i % 2 ? 19 : 28, INK, Align::Center, 800, true);
      plain(ctx, whoDe(i), dx, dy + 137, 15, SOFT, Align::Center, 700, 210);
      if (!touchUI) plain(ctx, std::to_string(i + 1), dx, dy + 2, 24, "rgba(34,28,24,0.45)", Align::Center, 800);
    }
    float bob = A::speaking() ? 3 : 0;
    Gfx::picture(ctx, Gfx::image(std::string("fig/tonho_") + (ok ? "laugh" : sol ? "puzzled" : "smile") + ".png"), 1120, 246 + bob, 200, 178, 1, 1);
  }
};

/* ---------- 7 Pernambuco: the missing rhyme ---------- */
struct Rhymes : Game {
  std::vector<int> d; const Verse* v = nullptr; std::vector<std::string> choice; std::vector<bool> tried;
  void setup() override {
    id = "cordel"; head = tr("Der fehlende Reim", "The Missing Rhyme"); host = "severino"; intro = tr("Seu Severino fehlt das letzte Wort. Welches reimt sich und passt?", "Seu Severino is missing the last word. Which one rhymes and fits?");
    gifts[0] = {"boneco"}; gifts[1] = {"sinagoga"};
    praise = tr("Seu Severino schreibt wieder. Das neue Heft ist dir gewidmet.", "Seu Severino is writing again. The new booklet is dedicated to you."); advice = tr("Lies die Zeilen laut. Der Reim steckt am Ende der zweiten und der vierten Zeile.", "Read the lines out loud. The rhyme is at the end of the second and the fourth line.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::scenery(ctx, "oficina", dim); }
  void enter(const Arg& a) override { levels = Content::verseLevels; Game::enter(a); }
  void prepare() override { d = deck(Content::verses, lv + 1); rounds = std::min(6, (int)d.size()); }
  void next() override { v = &Content::verses[d[round]]; choice = {v->right, v->wrong[0], v->wrong[1]}; std::shuffle(choice.begin(), choice.end(), U::rngEngine); tried.assign(3, false); A::hush(); }
  void choose(int i) { if (tried[i]) return; if (choice[i] == v->right) { good(640, 380); A::hush(); A::sayNext(host, v->spoken()); } else { tried[i] = true; auto* g = Content::gloss(choice[i]); bad(tr("„", "“") + choice[i] + tr("“ heißt „", "” means “") + (g ? g->de : "?") + tr("“. Das reimt sich nicht.", "”. That doesn’t rhyme.")); } }
  void play(int c) override { if (solved && c == 10) A::say(host, v->spoken()); if (solved && c == 11) A::say(host, v->spoken(), true); if (!solved && c >= 100 && c < 103) choose(c - 100); }
  void robot() override { if (solved) { if (t > 0.9f) advance(); return; } int g = 0; while (choice[g] != v->right) g++; choose(round % 4 == 3 && !misses ? (g + 1) % 3 : g); }
  void table(Canvas& ctx) override {
    figure(ctx, 180, 400);
    paper(ctx, 340, 80, 780, 330, nullptr, 9, 4);
    for (int i = 0; i < 2; i++) Gfx::sticker(ctx, i ? "folheto" : "mandacaru", i ? 1040 : 1066, i ? 134 : 300, i ? 120 : 110, i ? 70 : 150);
    for (int i = 0; i < 4; i++) {
      float y = 104 + i * 72;
      std::string s = v->lines[i] + (i == 3 ? solved ? " " + v->right + "." : " ______" : "");
      Lex::sentence(ctx, s, 380, y, 600, 50, 31);
    }
    if (!solved) {
      remark(ctx, 730, 424, 700);
      for (int i = 0; i < 3; i++) button(ctx, 100 + i, 340 + i * 266, 490, 250, 84, choice[i], tried[i] ? WRONGS : TILE, !tried[i], 32);
      paper(ctx, 440, 594, 580, 46, nullptr, 4, 2.5f);
      plain(ctx, tr("Tippe auf ein Wort im Vers, wenn du es nicht kennst.", "Tap a word in the verse if you don’t know it."), 730, 618, 20, INK, Align::Center, 800, 560);
    } else {
      paper(ctx, 340, 434, 780, 128, nullptr, 6);
      box(ctx, v->de, 366, 442, 728, 112, 21, INK, Align::Center, 700, true);
      button(ctx, 10, 340, 590, 200, 68, tr("   Noch mal", "   Again"), QUIET, true, 20); speakerIcon(ctx, 372, 625, 24, INK, A::speaking());
      button(ctx, 11, 556, 590, 160, 68, tr("Langsam", "Slowly"), QUIET, true, 20);
      goOn(ctx, 900, 590, 220);
    }
  }
};

/* ---------- 8 Amazonas: Tainá's plan for the week ---------- */
struct Week : Game {
  std::vector<int> d, done; const Plan* p = nullptr; int badDay = -1, badPart = -1;
  void setup() override {
    id = "woche"; head = tr("Der Plan für die Woche", "The Plan for the Week"); host = "taina"; intro = tr("Hör zu, was wann passiert, und tippe das richtige Feld im Kalender an.", "Listen to what happens when, and tap the right box in the calendar.");
    gifts[0] = {"borracha"}; gifts[1] = {"vitoria"};
    praise = tr("Die Woche an Bord ist geplant. Der Fluss hält sich trotzdem nicht daran.", "The week on board is planned. The river will not stick to it anyway."); advice = tr("Segunda, terça, quarta: Die Tage sind einfach nummeriert, und der Sonntag war der erste.", "Segunda, terça, quarta: the days are simply numbered, and Sunday was the first.");
  }
  void backdrop(Canvas& ctx, float dim) override { Gfx::scenery(ctx, "barco", dim); }
  void enter(const Arg& a) override { levels = Content::weekLevels; Game::enter(a); }
  void prepare() override { d = deck(Content::plans, lv + 1); rounds = std::min(8, (int)d.size()); done.clear(); }
  void next() override { p = &Content::plans[d[round]]; badDay = -1; A::say(host, p->pt); }
  void choose(int day, int part) {
    if (day == p->day && (p->part < 0 || part == p->part)) { good(410 + day * 124, 420); done.push_back(d[round]); }
    else { badDay = day; badPart = part; bad(day == p->day ? tr("Der Tag stimmt. Aber wann genau?", "The day is right. But when exactly?") : p->part >= 0 && part == p->part ? tr("Die Tageszeit stimmt. Aber welcher Tag?", "The time of day is right. But which day?") : tr("Dieser Tag ist es nicht.", "It’s not that day.")); if (misses > 1) shown_ = true; }
  }
  void play(int c) override { if (c == 10) A::say(host, p->pt); if (c == 11) A::say(host, p->pt, true); if (!solved && c >= 100 && c < 121) choose((c - 100) / 3, (c - 100) % 3); }
  void robot() override { if (solved) { if (t > 0.9f) advance(); return; } if (round % 4 == 3 && !misses) choose((p->day + 1) % 7, 0); else choose(p->day, std::max(0, p->part)); }
  void table(Canvas& ctx) override {
    speech(ctx, p->pt, p->de, 330, 924);
    figure(ctx, 150, 330);
    static const char* N[7] = {"segunda", "terça", "quarta", "quinta", "sexta", "sábado", "domingo"}; static const char* DD[7] = {"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"}; static const char* DE_[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"}; const char** D = en() ? DE_ : DD; static const char* P[3] = {"de manhã", "à tarde", "à noite"};
    int rows = lv ? 3 : 1; float x0 = lv ? 402 : 330, w = (1254 - x0) / 7, y0 = 316, h = lv ? 112 : 230;
    paper(ctx, 320, 244, 940, (lv ? 336 : 230) + 80, nullptr, 8);
    for (int i = 0; i < 7; i++) {
      float x = x0 + i * w; bool today = lv == 2 && i == 2;
      shape(ctx, x + 2, 252, w - 4, 60, today ? OCHRE : i > 4 ? "#c9704f" : TEAL, INK, 2.5f);
      plain(ctx, N[i], x + w / 2, 273, 20, today ? INK : CREAM, Align::Center, 800, w - 12);
      plain(ctx, today ? tr("Mi, heute", "Wed, today") : D[i], x + w / 2, 298, 14.5f, today ? INK : "#f6e2ba", Align::Center, 700, w - 12);
      for (int r = 0; r < rows; r++) {
        int id_ = 100 + i * 3 + r; float y = y0 + r * h;
        region(id_, x, y, w, h, !solved);
        bool hov = !solved && hovered() == id_, b = badDay == i && (rows == 1 || badPart == r) && !solved;
        shape(ctx, x + 2, y + 2, w - 4, h - 4, b ? "#dba08e" : hov ? "#fffaf0" : r == 2 ? "#dcc7a0" : "#fbeccb", INK, hov ? 3 : 1.8f);
        float yy = y + 8;
        for (int k : done) { auto& q = Content::plans[k]; if (q.day != i || (rows > 1 && std::max(0, q.part) != r)) continue; bool fresh = solved && k == d[round]; shape(ctx, x + 8, yy, w - 16, 44, fresh ? "#cfe08a" : "#f2d08a", INK, 2); box(ctx, q.note, x + 11, yy + 2, w - 22, 40, 16, INK, Align::Center, 800, true); yy += 48; }
      }
    }
    if (lv) for (int r = 0; r < 3; r++) box(ctx, P[r], 326, y0 + r * h, 74, h, 17, INK, Align::Center, 800, true);
    remark(ctx, 790, lv ? 652 : 566, 560);
    goOn(ctx, 90, 250);
  }
};

void initGames() {
  registerState("zahlen", new Phone()); registerState("kueche", new Kitchen()); registerState("wege", new Ways()); registerState("safari", new Safari());
  registerState("trommeln", new Drums()); registerState("cordel", new Rhymes()); registerState("woche", new Week());
}
}  // namespace TB
