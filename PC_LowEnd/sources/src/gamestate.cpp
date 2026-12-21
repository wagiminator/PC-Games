// LOW END: the frame shared by the seven games – level picker, pause, music, effects
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace LE {
using namespace UI;

GameState::GameState(int g, int n) : game(g), levels(n) {}

void GameState::enter(const Arg& a) {
  gig = a.back == "gig" ? a.mark : -1;
  Band::stop(0.05f); Band::faults = Band::Faults(); Band::setPaused(false); BassIn::clearNotes();
  inGame = true; pausedFlag = false; pause = {}; pause.helpPage = [this](Canvas& c) { howtoPage(c, game); };
  Main::setCursor(true);
  Gfx::fxClear(); keyNav(true); done = false;
  if (gameSong(game)[0] == 0) A::stopMusic(0.8f);
  else if (A::song() != gameSong(game)) A::playSong(gameSong(game), 1.2f, true);
  Test::info = [this] { return info(); };
  t = 0;
  if (gig >= 0) { level = 0; picking = false; start(0); }
  else if (Test::level >= 0) { level = std::min(Test::level, levels - 1); picking = false; start(level); }
  else { picking = true; focus(8000 + std::max(0, level)); }
}

void GameState::toPicker() { leaving(); Band::stop(0.1f); Band::faults = Band::Faults(); picking = true; done = false; keyNav(true); Gfx::fxClear(); focus(8000 + std::max(0, level)); }
void GameState::leave() { leaving(); keyNav(true); Band::stop(0.1f); Band::faults = Band::Faults(); Band::setPaused(false); inGame = false; pausedFlag = false; Test::info = nullptr; A::sfx("back"); Main::setState(gig >= 0 ? "gigs" : "title"); }
void GameState::finish(int st) { bestStars(game, level, st); }

void GameState::input(double dt) {
  if (pausedFlag) {
    int r = pause.input();
    if (picking) { if (!pause.help) pausedFlag = false; return; }   // the help page opened from the picker
    if (r == 1) { pausedFlag = false; Band::setPaused(false); A::pauseSong(false); }
    if (r == 3) leave();
    return;
  }
  bool startKey = I::pressed.count("KeyP") || I::pad.pressed.count(9);
  bool esc = I::pressed.count("Escape") || I::pad.pressed.count(1);
  if (picking) {
    int c = clicked();
    if (esc || c == 8100) { leave(); return; }
    if (c == 8101) { pausedFlag = true; pause.help = true; A::sfx("page"); return; }
    if (c >= 8000 && c < 8000 + levels) { A::sfx("ok"); level = c - 8000; picking = false; t = 0; Gfx::fxClear(); start(level); }
    return;
  }
  if (esc && onBack()) return;
  if (esc || startKey) { keyNav(true); pausedFlag = true; Band::setPaused(true); A::pauseSong(true); pause.sel = 0; A::sfx("tap"); focus(9001); return; }
  play(dt);
}

void GameState::update(double dt) {
  if (pausedFlag) return;
  t += (float)dt;
  Gfx::fxUpdate((float)dt);
  if (!picking) tick(dt);
}

void GameState::draw(Canvas& ctx) {
  beginFrame();
  scene(ctx);
  Gfx::fxDraw(ctx);
  if (picking && !pausedFlag) {
    clearFrame();
    ctx.fillStyle(rgba(8, 10, 14, 0.55f)); ctx.fillRect(0, 0, W, H);
    int cols = levels <= 3 ? levels : levels == 4 ? 2 : 3;
    int rows = (levels + cols - 1) / cols;
    float bw = 330, bh = 92, gx = 16, gy = 14;
    float pw = cols * bw + (cols - 1) * gx + 80, ph = rows * bh + (rows - 1) * gy + 210;
    float px = W / 2 - pw / 2, py = H / 2 - ph / 2;
    panel(ctx, px, py, pw, ph, 0.9f);
    title(ctx, gameName(game), W / 2, py + 50, 44);
    for (int i = 0; i < levels; i++) {
      float x = px + 40 + (i % cols) * (bw + gx), y = py + 96 + (i / cols) * (bh + gy);
      region(8000 + i, x, y, bw, bh);
      bool hov = hovered() == 8000 + i;
      ctx.fillStyle(hov ? rgba(52, 66, 84, 0.95f) : rgba(30, 38, 50, 0.9f)); ctx.beginPath(); ctx.roundRect(x, y, bw, bh, 12); ctx.fill();
      ctx.strokeStyle(hov ? "rgba(255,200,130,0.95)" : "rgba(230,236,245,0.3)"); ctx.lineWidth(hov ? 2.5 : 1.2); ctx.stroke();
      plain(ctx, levelName(i), x + 16, y + 26, 19, "#fff6e6", Align::Left, 800, bw - 32);
      std::string note = levelNote(i);
      if (!note.empty()) plain(ctx, note, x + 16, y + 52, 14, "#bcc6d2", Align::Left, 700, bw - 32);
      stars(ctx, x + bw - 52, y + bh - 20, 9, LE::stars(game, i));
    }
    float by = py + ph - 74;
    button(ctx, 8101, W / 2 - 250, by, 240, 48, L("HOW TO PLAY", "SO GEHT'S"), NORMAL, true, 19);
    button(ctx, 8100, W / 2 + 10, by, 240, 48, L("BACK", "ZURÜCK"), QUIET, true, 19);
  }
  if (pausedFlag) { clearFrame(); pause.draw(ctx, t); }
  cursor(ctx);
}

/* ---------- small shared drawings ---------- */
namespace UI {
void star(Canvas& ctx, float x, float y, float r, bool filled) {
  ctx.beginPath();
  for (int k = 0; k < 10; k++) {
    float a = -1.5708f + k * 0.6283f, rr = k % 2 ? r * 0.45f : r;
    float px = x + std::cos(a) * rr, py = y + std::sin(a) * rr;
    if (k == 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
  }
  ctx.closePath();
  if (filled) { ctx.fillStyle("#ffd36b"); ctx.fill(); }
  else { ctx.fillStyle("rgba(255,255,255,0.08)"); ctx.fill(); ctx.strokeStyle("rgba(255,224,160,0.55)"); ctx.lineWidth(1.2); ctx.stroke(); }
}
void stars(Canvas& ctx, float cx, float y, float r, int n, int of) {
  float gap = r * 2.5f;
  for (int i = 0; i < of; i++) star(ctx, cx + (i - (of - 1) / 2.f) * gap, y, r, i < n);
}
}  // namespace UI
}  // namespace LE
