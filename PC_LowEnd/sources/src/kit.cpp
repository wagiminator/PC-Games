// LOW END: pieces shared by the games – the result panel, the top bar, the fretboard cursor, pitches from the bass
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "bassin.h"
#include "game.h"
#include "input.h"

namespace I = Input;

namespace LE {
using namespace UI;

void GameState::endWith(int st) {
  done = true; doneStars = st;
  finish(st);
  A::sfx(st >= 2 ? "done" : st == 1 ? "star" : "wrong");
  keyNav(true);
  focus(30);
}
bool GameState::doneInput() {
  if (!done) return false;
  int c = clicked();
  if (c == 30) { A::sfx("ok"); done = false; start(level); }
  else if (c == 31) { A::sfx("back"); done = false; toPicker(); }
  else if (c == 32) { done = false; leave(); }
  return true;
}

std::vector<float> playedPitches() {
  std::vector<float> v;
  BassIn::Note n;
  while (BassIn::pop(n)) v.push_back(n.midi);
  return v;
}

bool NeckPick::pick(const Neck& n, int& ps, int& pf) {
  int ns = n.strings();
  bool moved = false;
  if (I::hit("left")) { f--; moved = true; }
  if (I::hit("right")) { f++; moved = true; }
  if (I::hit("up")) { s++; moved = true; }
  if (I::hit("down")) { s--; moved = true; }
  s = std::clamp(s, 0, ns - 1); f = std::clamp(f, std::max(0, fmin), std::min(n.frets, fmax));
  if (moved) {
    show = true;
    if (I::lastDevice == "mouse") I::lastDevice = "keyboard";
    I::mouse.x = n.fretX(f); I::mouse.y = n.stringY(s);   // a gamepad's A clicks here
    A::sfx("move", 0.35f);
  }
  if (I::mouse.moved && I::lastDevice == "mouse") show = false;
  int hs, hf;
  if (I::mouse.clicked && n.hit(I::mouse.x, I::mouse.y, hs, hf)) {
    if (hf < fmin || hf > fmax) return false;
    s = hs; f = hf; ps = s; pf = f; return true;
  }
  if (I::keyHit({"Space", "Enter", "NumpadEnter"})) { show = true; ps = s; pf = f; return true; }
  return false;
}
void NeckPick::draw(Canvas& ctx, const Neck& n) const {
  if (!show) return;
  float x = n.fretX(f), y = n.stringY(s);
  ctx.strokeStyle("#ffe08a"); ctx.lineWidth(3);
  ctx.beginPath(); ctx.arc(x, y, 19, 0, U::TAU); ctx.stroke();
  ctx.strokeStyle("rgba(255,224,138,0.35)"); ctx.lineWidth(7);
  ctx.beginPath(); ctx.arc(x, y, 24, 0, U::TAU); ctx.stroke();
}

namespace UI {
void topBar(Canvas& ctx, const std::string& head, const std::string& sub, const std::string& r1, const std::string& r2) {
  ctx.fillStyle("rgba(10,8,14,0.8)"); ctx.beginPath(); ctx.roundRect(40, 20, 1200, 104, 16); ctx.fill();
  ctx.font(800, 30, Family::Sans);
  float hw = std::min(600.f, (float)ctx.measureText(head));
  title(ctx, head, 64, 52, fit(ctx, head, 600, 30, 800, "top bar"), "#fff2e6", Align::Left);
  (void)hw;
  plain(ctx, sub, 64, 92, 16, "#ffd8b8", Align::Left, 700, 620);
  plain(ctx, r1, 1216, 52, 20, "#fff2e6", Align::Right, 800, 520);
  plain(ctx, r2, 1216, 90, 15, "#c8c0b8", Align::Right, 700, 520);
}
void resultPanel(Canvas& ctx, const std::string& head, int st, const std::vector<std::string>& lines) {
  clearFrame();
  ctx.fillStyle(rgba(8, 6, 12, 0.6f)); ctx.fillRect(0, 0, W, H);
  panel(ctx, 290, 130, 700, 460, 0.92f);
  title(ctx, head, W / 2, 190, fit(ctx, head, 640, 44, 800, "result title"));
  stars(ctx, W / 2, 250, 22, st);
  float y = 310;
  for (auto& l : lines) { text(ctx, l, W / 2, y, fit(ctx, l, 640, 17, 700, "result line"), "#fff2e6", Align::Center, 700); y += 34; }
  button(ctx, 30, 330, 510, 200, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
  button(ctx, 31, 540, 510, 200, 50, L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
  button(ctx, 32, 750, 510, 200, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
}
}  // namespace UI
}  // namespace LE
