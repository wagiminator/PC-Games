// TUDO BEM?: the old radio in the van – words that sound alike
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"

namespace I = Input;

namespace TB {
using namespace UI;
static const int TURNS = 10;

struct Radio : State {
  enum Phase { PICK, HEARING, SOLVED, OVER } ph = PICK;
  int lv = 0, turn = 0, right = 0; float t = 0, needle = 0.3f, aim = 0.3f, shake = 0;
  std::vector<int> deck; const Pair* p = nullptr; int which = 0, picked = -1; bool swapSides = false; std::string voice;
  int stars_ = 0; std::vector<std::string> prizes;
  void enter(const Arg&) override { ph = PICK; t = 0; A::hush(); A::music("estrada_aberta", 0.5f); focus(20); if (Test::autoplay) start(std::max(0, std::min(2, Test::level))); }
  void start(int l) {
    lv = l; turn = right = 0; prizes.clear(); deck.clear();
    std::vector<int> mine; for (int i = 0; i < (int)Content::pairs.size(); i++) if (Content::pairs[i].level == lv + 1) mine.push_back(i);
    while ((int)deck.size() < TURNS && !mine.empty()) { std::shuffle(mine.begin(), mine.end(), U::rngEngine); if (!deck.empty() && deck.back() == mine[0]) std::swap(mine[0], mine.back()); for (int i : mine) deck.push_back(i); }
    A::music("", 0);
    next();
  }
  void next() {
    if (turn >= TURNS) { over(); return; }
    p = &Content::pairs[deck[turn]]; which = U::randi(0, 1); swapSides = U::randi(0, 1); picked = -1; voice = U::randi(0, 1) && A::has("wort_ivo", p->a) && A::has("wort_ivo", p->b) ? "ivo" : "lucia";
    ph = HEARING; t = 0; aim = U::rand(0.08f, 0.92f); A::hush(); A::sfx("slide", 0.35f);
    Main::later(0.55f, [this] { if (ph == HEARING && t < 0.8f) play(false); });
  }
  const std::string& word(int k) const { return k ? p->b : p->a; }
  void play(bool slow) { A::say("wort_" + voice, word(which), slow); }
  void over() {
    ph = OVER; t = 0; stars_ = right >= 9 ? 3 : right >= 7 ? 2 : 1;
    Progress::setStars("radio", lv, stars_);
    if (Progress::addSticker("gralha")) prizes.push_back("gralha");
    if (lv >= 1 && Progress::addSticker("livro")) prizes.push_back("livro");
    A::sfx("found", 0.7f); A::music("estrada_aberta", 0.6f);
  }
  void choose(int k) {
    picked = k; ph = SOLVED; t = 0; A::hush();
    if (k == which) { right++; A::sfx("right", 0.6f); Gfx::burst(k == (int)swapSides ? 350 : 930, 200, Rgb(226, 160, 52), 10, 180); }
    else { A::sfx("wrong", 0.5f); shake = 0.4f; }
    A::sayNext("wort_" + voice, word(which));
  }
  void input(double) override {
    int c = clicked();
    if (Test::autoplay && ph != PICK && ph != OVER && t > 0.9f) { if (ph == HEARING) choose(turn % 4 == 3 ? 1 - which : which); else if (t > 1.2f) { turn++; next(); } return; }
    if (backPressed(c)) { A::hush(); A::sfx("back"); if (ph == PICK) Main::setState("vila"); else enter({}); return; }
    if (ph == PICK) { if (c >= 20 && c < 23) { A::sfx("ok"); start(c - 20); } return; }
    if (ph == OVER) { if (c == 1) { A::sfx("ok"); start(lv + 1); } if (c == 2) { A::sfx("ok"); Main::setState("vila"); } if (c == 3) { A::sfx("ok"); start(lv); } return; }
    if (ph == HEARING) { if (c == 10) play(false); if (c == 11) play(true); if (c == 30 || c == 31) choose(c - 30); }
    else if (ph == SOLVED) { if (c == 30 || c == 31) A::say("wort_" + voice, word(c - 30)); if (c == 12) { turn++; A::sfx("ok", 0.5f); next(); } }
  }
  void update(double dt) override { t += (float)dt; shake = std::max(0.f, shake - (float)dt); needle += (aim - needle) * std::min(1.f, (float)dt * 5); Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    beginFrame();
    Gfx::scenery(ctx, "radio", ph == PICK || ph == OVER ? 0.35f : 0);
    if (ph == PICK) { drawPick(ctx); return; }
    if (ph == OVER) { drawOver(ctx); return; }
    // the dial: stations, the needle, and the waves while somebody speaks
    const float dx = 532, dy = 456, dw = 290, dh = 56;
    bool talk = A::speaking();
    ctx.strokeStyle("rgba(34,28,24,0.6)"); ctx.lineWidth(2); ctx.beginPath();
    for (int i = 0; i <= 28; i++) { float x = dx + 8 + i * (dw - 16) / 28.f; ctx.moveTo(x, dy + dh - 6); ctx.lineTo(x, dy + dh - (i % 7 ? 14 : 24)); }
    ctx.stroke();
    static const char* ST[4] = {"Rio", "Bahia", "Belém", "Sul"};
    for (int i = 0; i < 4; i++) plain(ctx, ST[i], dx + 44 + i * 68.f, dy + 14, 14, SOFT, Align::Center, 800);
    float nx = dx + 8 + needle * (dw - 16) + (talk ? std::sin(Main::clock() * 40) * 1.2f : 0);
    ctx.fillStyle(RED); ctx.fillRect(nx - 2.5f, dy + 2, 5, dh - 4);
    if (talk) for (int i = 0; i < 3; i++) { float r = 40 + i * 34 + std::fmod((float)Main::clock() * 60, 34.f); ctx.strokeStyle(rgba(178, 66, 40, 1 - r / 150)); ctx.lineWidth(5); ctx.beginPath(); ctx.arc(677, 545, r, -U::PI * 0.82, -U::PI * 0.18); ctx.stroke(); }
    // two cards on the windscreen
    float sx = shake > 0 ? std::sin(shake * 60) * 7 * shake : 0;
    paper(ctx, 330, 14, 620, 52, nullptr, 5, 2.8f);
    plain(ctx, ph == HEARING ? tr("Welches Wort hast du gehört?", "Which word did you hear?") : picked == which ? tr("Richtig gehört!", "You heard right!") : tr("Es war das andere Wort.", "It was the other word."), W / 2, 41, 23, ph == SOLVED && picked == which ? LEAF : ph == SOLVED ? RED : INK, Align::Center, 800);
    for (int side = 0; side < 2; side++) {
      int k = side ^ (int)swapSides; float x = side ? 660 : 140, y = 92, w = 480, h = 196;
      region(30 + k, x, y, w, h, true);
      bool hov = hovered() == 30 + k, sol = ph == SOLVED;
      float o = pressed(30 + k) ? 3 : 0;
      const char* tint = sol && k == which ? "rgba(109,128,56,0.45)" : sol && k == picked ? "rgba(178,66,40,0.35)" : hov ? "rgba(255,255,255,0.4)" : nullptr;
      paper(ctx, x + o + (sol && k == picked ? sx : 0), y + o, w, h, tint, 7 - o, 3.5f);
      const std::string &wd = word(k), &de = k ? p->bDe : p->aDe;
      title(ctx, wd, x + w / 2 + o, y + 72 + o, 58, sol && k == which ? "#4f6026" : TEAL, Align::Center, nullptr);
      plain(ctx, de, x + w / 2 + o, y + 134 + o, 23, INK, Align::Center, 700, w - 40);
      if (sol) speakerIcon(ctx, x + w - 36, y + 34, 26, SOFT, false);
    }
    if (ph == HEARING) {
      button(ctx, 10, 440, 308, 230, 66, tr("   Noch mal", "   Again"), NORMAL, true, 22); speakerIcon(ctx, 474, 342, 26, CREAM, talk);
      button(ctx, 11, 686, 308, 180, 66, tr("Langsam", "Slowly"), QUIET, true, 22);
    } else {
      paper(ctx, 140, 306, 800, 92, nullptr, 6, 3);
      box(ctx, p->note, 162, 312, 756, 80, 21, INK, Align::Left, 700, true);
      button(ctx, 12, 960, 316, 180, 72, tr("WEITER", "NEXT"), PRIMARY, true, 24);
    }
    Gfx::picture(ctx, Gfx::image(ph == SOLVED && picked == which ? "fig/dog_jump.png" : "fig/dog_listen.png"), 1130, 716, 230, 250, 1, 1);
    for (int i = 0; i < TURNS; i++) { float x = 1246 - (TURNS - 1 - i) * 27.f; ctx.beginPath(); ctx.arc(x, 42, 10, 0, U::TAU); ctx.fillStyle(i < turn ? OCHRE : i == turn ? RED : CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.3); ctx.stroke(); }
    backButton(ctx);
    paper(ctx, 92, 16, 150, 50, nullptr, 4, 2.5f);
    plain(ctx, tr("Richtig: ", "Correct: ") + std::to_string(right), 167, 42, 18, INK, Align::Center, 800);
    Gfx::fxDraw(ctx);
    cursor(ctx);
  }
  void drawPick(Canvas& ctx) {
    paper(ctx, 190, 70, 900, 600, nullptr, 9);
    title(ctx, tr("Das Radio im Bus", "The Radio in the Bus"), W / 2, 126, 42, RED);
    plain(ctx, tr("Hildes Radio knistert, aber wer gut hinhört, versteht jedes Wort.", "Hilde’s radio crackles, but if you listen closely, you will catch every word."), W / 2, 176, 21, INK, Align::Center, 700, 840);
    for (int i = 0; i < 3 && i < (int)Content::earLevels.size(); i++) {
      float y = 214 + i * 146;
      button(ctx, 20 + i, 230, y, 820, 128, "", QUIET);
      plain(ctx, Content::earLevels[i].title, 262, y + 44, 27, INK, Align::Left, 800, 580);
      plain(ctx, Content::earLevels[i].note, 262, y + 86, 20, SOFT, Align::Left, 700, 580);
      stars(ctx, 938, y + 64, 21, Progress::stars("radio", i));
    }
    backButton(ctx);
    cursor(ctx);
  }
  void drawOver(Canvas& ctx) {
    paper(ctx, 240, 80, 800, 580, nullptr, 9);
    title(ctx, stars_ == 3 ? "Que ouvido!" : stars_ == 2 ? "Muito bem!" : "Continue assim!", W / 2, 142, 46, RED);
    plain(ctx, std::string(stars_ == 3 ? tr("Was für ein Gehör! ", "What an ear! ") : "") + std::to_string(right) + tr(" von ", " of ") + std::to_string(TURNS) + tr(" Wörtern erkannt.", " words recognized."), W / 2, 196, 22, INK, Align::Center, 700);
    stars(ctx, W / 2, 262, 36 * std::min(1.f, t * 3) + 1, stars_);
    if (!prizes.empty()) {
      plain(ctx, tr("Neu in deinem Stickeralbum", "New in your sticker album"), W / 2, 330, 20, SOFT, Align::Center, 800);
      for (size_t i = 0; i < prizes.size(); i++) { float x = W / 2 + (i - (prizes.size() - 1) / 2.f) * 240; Gfx::sticker(ctx, prizes[i], x, 420, 200, 140); if (auto* s = Content::sticker(prizes[i])) plain(ctx, s->title, x, 508, 19, INK, Align::Center, 800); }
    } else box(ctx, stars_ == 3 ? tr("Farofa wedelt anerkennend.", "Farofa wags his tail approvingly.") : tr("Sprich die beiden Wörter laut nach. Wer den Unterschied im Mund spürt, hört ihn auch.", "Repeat both words out loud. If you can feel the difference in your mouth, you can hear it too."), 300, 340, 680, 120, 22, INK, Align::Center, 700, true);
    button(ctx, 2, lv < 2 ? 280 : 410, 560, 220, 66, tr("INS DORF", "TO THE VILLAGE"), QUIET, true, 21);
    button(ctx, 3, lv < 2 ? 520 : 650, 560, 220, 66, tr("NOCH MAL", "PLAY AGAIN"), lv < 2 ? NORMAL : PRIMARY, true, 21);
    if (lv < 2) button(ctx, 1, 760, 560, 240, 66, tr("NÄCHSTE STUFE", "NEXT LEVEL"), PRIMARY, true, 21);
    Gfx::fxDraw(ctx);
    cursor(ctx);
  }
};
void initRadio() { registerState("radio", new Radio()); }
}  // namespace TB
