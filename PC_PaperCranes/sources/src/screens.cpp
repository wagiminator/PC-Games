// PAPER CRANES: the menus – title with the garlands, choosing a game, options, how to play, records, names and the
// wish – and the drawing helpers all screens use
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace PC {
namespace UI {
/* ---------- drawing helpers ---------- */
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align) {
  ctx.save();
  ctx.font(700, size, Family::Display); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.shadow(BLRgba32(0, 0, 0, 170), size * 0.18f);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
  ctx.restore();
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight) {
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(26,20,16,0.72)"); ctx.strokeText(s, x, y);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void panel(Canvas& ctx, float x, float y, float w, float h, float a) {
  ctx.fillStyle(rgba(30, 24, 18, a)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 18); ctx.fill();
  ctx.strokeStyle("rgba(255,244,220,0.45)"); ctx.lineWidth(2); ctx.stroke();
}
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align) {
  ctx.font(700, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(col);
  std::string line, w;
  float yy = y;
  std::istringstream in(s);
  while (in >> w) {
    std::string t = line.empty() ? w : line + " " + w;
    if (ctx.measureText(t) > maxW && !line.empty()) { ctx.fillText(line, x, yy); line = w; yy += lh; }
    else line = t;
  }
  if (!line.empty()) ctx.fillText(line, x, yy);
  return yy + lh;
}
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }
Rgb playerColour(int p) { return p ? Rgb(126, 196, 255) : Rgb(255, 178, 96); }
void finger(Canvas& ctx, float x, float y, int p, bool pressed, float alpha) {
  // a fingertip: a soft ring in the player's colour with a dot, smaller when pressing
  Rgb c = playerColour(p);
  float r = pressed ? 11 : 15;
  ctx.save();
  ctx.globalAlpha(ctx.globalAlpha() * alpha);
  ctx.fillStyle(rgba(c.r, c.g, c.b, pressed ? 0.45f : 0.22f)); ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.fill();
  ctx.strokeStyle(rgba(40, 28, 18, 0.7f)); ctx.lineWidth(4.5); ctx.stroke();
  ctx.strokeStyle(rgba(c.r, c.g, c.b, 1)); ctx.lineWidth(2.5); ctx.stroke();
  ctx.fillStyle(rgba(255, 255, 255, 0.95f)); ctx.beginPath(); ctx.arc(x, y, 3, 0, U::TAU); ctx.fill();
  ctx.restore();
}

/* ---------- menus ---------- */
static std::vector<Item*> visible(Menu& m) {
  std::vector<Item*> v;
  for (auto& it : m.items) if (!it.hidden || !it.hidden()) v.push_back(&it);
  return v;
}
void menuInput(Menu& m) {
  auto items = visible(m);
  int n = (int)items.size();
  if (!n) return;
  if (m.sel >= n) m.sel = 0;
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("move", 0.8f); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("move", 0.8f); }
  int hi = -1;
  for (int i = 0; i < n; i++) if (inRect(I::mouse.x, I::mouse.y, m.cx - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) hi = i;
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("move", 0.8f); }
  Item& it = *items[m.sel];
  if (it.adjust) {
    if (I::hit("left")) it.adjust(-1);
    if (I::hit("right")) it.adjust(1);
    if (I::mouse.wheel && hi == m.sel) it.adjust(I::mouse.wheel > 0 ? -1 : 1);
  }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) {
    if (it.action) { A::sfx("ok", 0.8f); it.action(); }
    else if (it.adjust) it.adjust(1);
  }
}
static void selBar(Canvas& ctx, float cx, float y, float w, float h, float t, const std::string& label, float size) {
  float a = 0.78f + 0.12f * std::sin(t * 4);
  ctx.fillStyle(linear(cx - w / 2, 0, cx + w / 2, 0).stop(0, rgba(255, 220, 170, 0)).stop(0.18, rgba(255, 220, 170, a * 0.5f)).stop(0.82, rgba(255, 220, 170, a * 0.5f)).stop(1, rgba(255, 220, 170, 0)));
  ctx.beginPath(); ctx.roundRect(cx - w / 2, y, w, h, h / 2); ctx.fill();
  // two small paper cranes point at the chosen entry
  ctx.font(800, size, Family::Sans);
  float tw = ctx.measureText(label) / 2 + 40 + 3 * std::sin(t * 5);
  Gfx::paperCrane(ctx, cx - tw, y + h / 2 + 6, 46, 1, 0.12f + 0.04f * std::sin(t * 3), 1);
  Gfx::paperCrane(ctx, cx + tw, y + h / 2 + 6, 46, 0, 0.12f + 0.04f * std::sin(t * 3 + 1), -1);
}
void menuDraw(Canvas& ctx, Menu& m, float t) {
  auto items = visible(m);
  for (int i = 0; i < (int)items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    std::string l = items[i]->label();
    if (sel) selBar(ctx, m.cx, y, m.w, m.h, t, l, 28);
    text(ctx, l, m.cx, y + m.h / 2 + 1, sel ? 28 : 25, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
  }
}
int choice(int& sel, int n, float x, float y, float w, float h, float gap, bool horizontal) {
  bool prev = horizontal ? I::hit("left") : I::hit("up"), next = horizontal ? I::hit("right") : I::hit("down");
  if (prev) { sel = (sel + n - 1) % n; A::sfx("move", 0.8f); }
  if (next) { sel = (sel + 1) % n; A::sfx("move", 0.8f); }
  int hi = -1;
  for (int i = 0; i < n; i++) {
    float bx = horizontal ? x + i * (w + gap) : x, by = horizontal ? y : y + i * (h + gap);
    if (inRect(I::mouse.x, I::mouse.y, bx, by, w, h)) hi = i;
  }
  if (I::mouse.moved && hi >= 0 && hi != sel) { sel = hi; A::sfx("move", 0.8f); }
  if (anyGo() && (!I::mouse.clicked || hi >= 0)) { A::sfx("ok"); return sel; }
  return -1;
}
void choiceDraw(Canvas& ctx, int sel, const std::vector<std::string>& items, float x, float y, float w, float h, float gap, float t, bool horizontal) {
  for (int i = 0; i < (int)items.size(); i++) {
    float bx = horizontal ? x + i * (w + gap) : x, by = horizontal ? y : y + i * (h + gap);
    if (i == sel) { ctx.fillStyle(rgba(255, 220, 170, 0.32f + 0.08f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(bx, by, w, h, h / 2); ctx.fill(); }
    text(ctx, items[i], bx + w / 2, by + h / 2 + 1, i == sel ? 26 : 23, i == sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
  }
}
static std::function<std::string()> fixed(const char* s) { return [s] { return std::string(s); }; }

std::string playerName(int p) { return Store::getStr(p ? "name2" : "name1", p ? "Player 2" : "Player 1"); }
std::string pairName() { return playerName(0) + " & " + playerName(1); }

/* ---------- the pause of all games ---------- */
int Pause::input() {
  bool start = anyStart();
  if (help) { if (anyGo() || start || I::hit("back")) { help = false; A::sfx("back"); } return 0; }
  if (start) { A::sfx("ok"); return 1; }
  int c = choice(sel, 3, W / 2 - 220, 300 - 26, 440, 52, 10);
  if (c == 0) return 1;
  if (c == 1) { help = true; return 0; }
  if (c == 2) return 3;
  return 0;
}
void Pause::draw(Canvas& ctx, float t, const char* goOn, const char* note) {
  ctx.fillStyle(rgba(14, 12, 10, 0.62f)); ctx.fillRect(0, 0, W, H);
  if (help) { howtoPage(ctx, game, t); text(ctx, "any button: back", W / 2, 690, 16, "#c9bfae", Align::Center, 600); return; }
  title(ctx, "Pause", W / 2, 190, 64);
  choiceDraw(ctx, sel, {goOn, "HOW TO PLAY", "MAIN MENU"}, W / 2 - 220, 300 - 26, 440, 52, 10, t);
  if (note && *note) text(ctx, note, W / 2, 520, 16, "#d8cfbe", Align::Center, 600);
}

/* ---------- title (the game starts here) ---------- */
static int setupGame = FOLD;
struct Title : State {
  float t = 0;
  Menu menu;
  Title() {
    menu.items = {{fixed("FOLD A CRANE"), [] { setupGame = FOLD; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("CRANES ON THE WIND"), [] { setupGame = WIND; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("FOLDING PUZZLES"), [] { setupGame = PUZZLE; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("HOW TO PLAY"), [] { Main::setState("howto"); }, nullptr, nullptr},
                  {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
                  {fixed("RECORDS"), [] { Main::setState("records"); }, nullptr, nullptr},
                  {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr}};
    menu.y = 262; menu.w = 520; menu.h = 46; menu.gap = 6; menu.cx = W / 2;
  }
  void enter(const Arg&) override {
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    A::ambience(0, "", 0); A::ambience(1, "", 0);
    Main::setCursor(true);
    inGame = false; pausedFlag = false;
  }
  void input(double) override { menuInput(menu); }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt, 0); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t, 0, false);
    // the garlands hang in front of the paper doors, left and right
    int on = Senbazuru::onString();
    Gfx::garland(ctx, t, 56, 352, 20, 0, on);
    Gfx::garland(ctx, t, 928, 1224, 20, 500, on);
    ctx.fillStyle(linear(0, 0, W, 0).stop(0.22, "rgba(24,18,14,0)").stop(0.36, "rgba(24,18,14,0.42)").stop(0.64, "rgba(24,18,14,0.42)").stop(0.78, "rgba(24,18,14,0)"));
    ctx.fillRect(0, 0, W, H);
    float a = std::min(1.f, t / 1.0f);
    ctx.save(); ctx.globalAlpha(a);
    title(ctx, "Paper Cranes", W / 2, 112, 96, "#fffaf0");
    std::string sub = std::to_string(on) + " of 1000 cranes on the string";
    if (Senbazuru::garlands() > 0) sub += "  ·  " + std::to_string(Senbazuru::garlands()) + (Senbazuru::garlands() == 1 ? " garland" : " garlands") + " finished";
    text(ctx, sub, W / 2, 186, 21, "#fff2dc", Align::Center, 800);
    // a thin bar: how far the garland is
    float bw = 360, bx = W / 2 - bw / 2, by = 212;
    ctx.fillStyle("rgba(255,244,220,0.25)"); ctx.beginPath(); ctx.roundRect(bx, by, bw, 7, 3.5); ctx.fill();
    ctx.fillStyle("rgba(240,120,110,0.95)"); ctx.beginPath(); ctx.roundRect(bx, by, std::max(7.f, bw * on / 1000.f), 7, 3.5); ctx.fill();
    ctx.restore();
    menuDraw(ctx, menu, t);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 14, "#fff4e0", Align::Right, 600);
  }
};

/* ---------- choosing players, paper and season before a game ---------- */
static const char* SEASON[4] = {"Spring", "Summer Evening", "Autumn Wind", "Winter"};
static const char* SEASON_TEXT[4] = {"a mild breeze over the cherry valley; warm air rises over the meadows",
                                     "lanterns float on the river and their warm air lifts the cranes; now and then a gust from the hills",
                                     "a strong, changing wind from the gorge; the maple branches catch cranes",
                                     "snow settles on the cranes and makes them heavy – blow it off; warm air rises from the chimneys"};
struct SetupScreen : State {
  float t = 0;
  int row = 0;
  void enter(const Arg&) override {
    t = 0; row = 0; Main::setCursor(true);
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    const char* g = setupGame == FOLD ? "fold" : setupGame == WIND ? "wind" : "puzzle";
    setup.players = (int)Store::getNum(std::string(g) + "Players", 2);
    setup.versus = Store::getBool(std::string(g) + "Versus", false);
    if (setup.players == 1) setup.versus = false;
    setup.paper = std::min((int)Store::getNum("paper", 0), Senbazuru::unlocked() - 1);
    setup.paper2 = std::min((int)Store::getNum("paper2", 1), Senbazuru::unlocked() - 1);
    setup.season = (int)Store::getNum("season", 0);
  }
  // rows: 0 players, 1 paper (fold, puzzle) / season (wind), 2 second paper (fold-off), 3 start, 4 back
  bool hidden(int r) const { return r == 2 && !(setupGame == FOLD && setup.versus); }
  float rowY(int i) const {
    float y = 260;
    for (int k = 0; k < i; k++) if (!hidden(k)) y += k == 1 && setupGame == WIND ? 92 : 70;
    return y;
  }
  void paperStep(int& p, int d) {
    int n = Senbazuru::unlocked();
    p = (p + d + n) % n;
  }
  void change(int r, int d) {
    if (r == 0) {
      int s = setup.players == 1 ? 0 : setup.versus ? 2 : 1;
      s = (s + d + 3) % 3;
      setup.players = s == 0 ? 1 : 2; setup.versus = s == 2;
    }
    if (r == 1) { if (setupGame == WIND) setup.season = (setup.season + d + 4) % 4; else paperStep(setup.paper, d); }
    if (r == 2) paperStep(setup.paper2, d);
    if (r <= 2) A::sfx("move");
  }
  void go() {
    A::sfx("ok");
    const char* g = setupGame == FOLD ? "fold" : setupGame == WIND ? "wind" : "puzzle";
    Store::set(std::string(g) + "Players", (double)setup.players); Store::setBool(std::string(g) + "Versus", setup.versus);
    Store::set("paper", (double)setup.paper); Store::set("paper2", (double)setup.paper2); Store::set("season", (double)setup.season);
    if (setupGame == PUZZLE) { Main::setState("puzzles"); return; }
    A::stopMusic(0.8f);
    Main::setState(setupGame == FOLD ? "fold" : "wind");
  }
  void move(int d) { do row = (row + d + 5) % 5; while (hidden(row)); A::sfx("move", 0.8f); }
  void input(double) override {
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("up")) move(-1);
    if (I::hit("down")) move(1);
    if (I::hit("left")) change(row, -1);
    if (I::hit("right")) change(row, 1);
    int hi = -1;
    for (int i = 0; i < 5; i++) if (!hidden(i) && std::fabs(I::mouse.y - rowY(i)) < 30 && std::fabs(I::mouse.x - W / 2) < 380) hi = i;
    if (I::mouse.moved && hi >= 0) row = hi;
    if (I::mouse.clicked && hi >= 0) {
      if (hi == 3) go();
      else if (hi == 4) { A::sfx("back"); Main::setState("title"); }
      else change(hi, I::mouse.x < W / 2 ? -1 : 1);
      return;
    }
    if (I::hit("confirm")) {
      if (row == 3) go();
      else if (row == 4) { A::sfx("back"); Main::setState("title"); }
      else change(row, 1);
    }
  }
  void update(double dt) override { t += (float)dt; }
  void paperSwatch(Canvas& ctx, int paper, float x, float y, float s) {
    Fold::Sheet sh = Fold::Sheet::square();
    // a sheet with one corner folded over, so both sides show
    sh.fold(Fold::Line::through({0.5, 0.1}, {0.1, 0.5}), -1);
    ctx.save(); ctx.translate(x, y); ctx.rotate(-0.12);
    Gfx::sheet(ctx, sh, paper, 0, 0, s);
    ctx.restore();
  }
  void draw(Canvas& ctx) override {
    static const char* NAME[3] = {"Fold a Crane", "Cranes on the Wind", "Folding Puzzles"};
    static const char* BG[3] = {"table", "spring", "tatami"};
    static const char* SB[4] = {"spring", "summer", "autumn", "winter"};
    Gfx::scenery(ctx, setupGame == WIND ? SB[setup.season] : BG[setupGame], t, 0.42f);
    title(ctx, NAME[setupGame], W / 2, 80, 64);
    static const char* ABOUT[3] = {"Fold a paper crane step by step – together, one hand each, or as a race. Every crane goes onto the string.",
                                   "Paper cranes ride the wind across the valley; blow them home to the shrine on the hill.",
                                   "Fold the square sheet so that it matches the shape – in as few folds as you can."};
    wrap(ctx, ABOUT[setupGame], W / 2, 142, 900, 26, 19, "#f4ead8", Align::Center);
    static const char* PL[3][3] = {{"1 player", "2 players, together", "2 players, fold-off"},
                                   {"1 player", "2 players, together", "2 players, against each other"},
                                   {"1 player", "2 players, taking turns", "2 players, race"}};
    int ps = setup.players == 1 ? 0 : setup.versus ? 2 : 1;
    for (int i = 0; i < 5; i++) {
      if (hidden(i)) continue;
      float y = rowY(i);
      bool sel = row == i;
      if (sel) { ctx.fillStyle(rgba(255, 220, 170, 0.3f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 380, y - 28, 760, 56, 28); ctx.fill(); }
      const char* col = sel ? "#ffffff" : "#efe6d4";
      std::string s;
      if (i == 0) s = std::string("◀  ") + PL[setupGame][ps] + "  ▶";
      if (i == 1) s = setupGame == WIND ? std::string("SEASON  ◀  ") + SEASON[setup.season] + "  ▶" : std::string(setupGame == FOLD && setup.versus ? "PAPER 1  ◀  " : "PAPER  ◀  ") + PAPER[setup.paper].name + "  ▶";
      if (i == 2) s = std::string("PAPER 2  ◀  ") + PAPER[setup.paper2].name + "  ▶";
      if (i == 3) s = setupGame == PUZZLE ? "CHOOSE A PUZZLE" : "BEGIN";
      if (i == 4) s = "BACK";
      text(ctx, s, W / 2, y, i == 3 ? 30 : i == 4 ? 22 : 26, col, Align::Center, 800);
      if (i == 1 && setupGame == WIND) text(ctx, SEASON_TEXT[setup.season], W / 2, y + 38, 16, "#e6dccb", Align::Center, 700);
    }
    if (setupGame != WIND) {
      paperSwatch(ctx, setup.paper, 1080, rowY(1), 120);
      if (!hidden(2)) paperSwatch(ctx, setup.paper2, 1080, rowY(2) + 60, 100);
      int next = std::min(10, Senbazuru::unlocked() + 1);
      if (Senbazuru::unlocked() < PAPERS) text(ctx, "a new paper every 100 cranes – the next at " + std::to_string((next - 2) * 100), W / 2, 660, 16, "#e6dccb", Align::Center, 700);
    }
  }
};

/* ---------- options ---------- */
struct Options : State {
  float t = 0;
  Menu menu;
  static std::string pct(float v) { return std::to_string((int)std::lround(v * 100)) + " %"; }
  Options() {
    menu.items = {
      {[] { return "MUSIC  ◀ " + pct(A::musicVol) + " ▶"; }, nullptr, [](int d) { A::setMusicVol(U::clamp(std::round(A::musicVol * 10 + d) / 10, 0, 1)); A::sfx("move"); }, nullptr},
      {[] { return "SOUNDS  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("rustle", 0.8f); }, nullptr},
      {[] { return "NAMES  " + pairName(); }, [] { Main::setState("names"); }, nullptr, nullptr},
      {[] { std::string w = Senbazuru::wish(); return w.empty() ? std::string("OUR WISH  (not written yet)") : "OUR WISH  " + w; }, [] { Arg a; a.mark = 1; Main::setState("names", a); }, nullptr, nullptr},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string("SHARPNESS  ◀ ") + (v <= 0 ? "auto" : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }, nullptr},
      {fixed("FULL SCREEN ON / OFF"), [] { Main::toggleFullscreen(); }, nullptr, nullptr},
      {fixed("BACK"), [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 186; menu.w = 760; menu.h = 52; menu.gap = 8;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t + 20, 0.5f, false);
    title(ctx, "Options", W / 2, 100, 72);
    menuDraw(ctx, menu, t);
    text(ctx, "Left / right changes a value · Esc goes back · M: sound off/on · F: full screen", W / 2, 680, 19, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- how to play ---------- */
void howtoPage(Canvas& ctx, int game, float t) {
  panel(ctx, 70, 96, W - 140, 556, 0.66f);
  float y = 136;
  auto para = [&](const char* s) { y = wrap(ctx, s, 104, y, W - 208, 26, 18, "#f6eee0") + 10; };
  auto head = [&](const char* s) { text(ctx, s, W / 2, y + 4, 24, "#ffd88c", Align::Center, 800); y += 40; };
  if (game < 0) {
    title(ctx, "A thousand cranes", W / 2, 54, 52);
    para("In Japan they say that whoever folds a thousand paper cranes may make a wish. Every crane you fold, every crane you carry home on the wind and every puzzle you solve goes onto the string – forty strings of twenty-five, the garlands in the room of the main menu. When the thousandth crane is on the string, your wish comes true (write it under OPTIONS). Every hundred cranes bring a new paper.");
    head("Controls");
    para("Player 1: W A S D moves the fingertip, Space folds, blows or chooses, E is the second button, Q takes back. The mouse works for player 1 too: left button, right button or wheel.");
    para("Player 2: the arrow keys, Enter, Right Shift and Backspace. Gamepads: stick or D-pad, A, B, X (take back) and Y (a hint). Two gamepads: one each; one gamepad: player 2.");
    para("Esc, P or Start pauses. F: full screen · M: sound off and on.");
  } else if (game == FOLD) {
    title(ctx, "Fold a Crane", W / 2, 54, 52);
    para("The sheet lies on the table. A dashed line shows the next crease, an arrow where the corner has to go. Move your fingertip onto the glowing corner, hold the button and pull it to the dot; let go when it lies right on the dot. The closer you place it, the neater the crane.");
    para("Together: steps that fold both sides at once belong to both of you – player 1 the left, player 2 the right. For the other steps one of you folds while the other holds the paper: put your fingertip on the circle and keep the button pressed, or the paper slips.");
    para("Fold-off: each of you folds a crane of your own; the faster crane wins, the neater one earns a bonus. Alone you fold both sides yourself and nobody needs to hold the paper.");
    para("A finished crane flies onto the string. Stars show how neatly it was folded.");
  } else if (game == WIND) {
    title(ctx, "Cranes on the Wind", W / 2, 54, 52);
    para("Paper cranes set off from the left and ride the breeze across the valley. Bring as many as you can to the shrine on the hill on the right: once they reach the red gate they are home.");
    para("Hold the first button to blow: the air pushes everything away from your fingertip – put it under a crane to lift it, behind it to push it on. Blowing takes breath (the ring around the fingertip); it comes back while you rest. The second button draws the air in gently, to catch a crane or slow it down.");
    para("Cranes that land on the ground can be blown up again; those in the river float away. Warm air (a golden shimmer) lifts them, rain and gusts press them down. Together you count all cranes; against each other only the cranes in your own colour.");
  } else {
    title(ctx, "Folding Puzzles", W / 2, 54, 52);
    para("The small picture shows the goal: the outline of the folded sheet and which side of the paper shows where (the patterned front or the plain back). Fold the sheet until it looks the same – position on the mat does not matter.");
    para("Your fingertip chooses the crease: the line nearest to it, in the direction shown in the corner (| — / \\). The second button turns the direction. The part of the sheet on the fingertip's side folds over when you press the first button. Q (X on the gamepad) takes a fold back, H (Y) shows a hint.");
    para("Every puzzle can be solved in the number of folds shown (par). Solved: one crane, at par three. Taking turns: you fold one after the other on the same sheet. Race: each on a sheet of your own – the first to match wins the round.");
  }
}
struct HowTo : State {
  float t = 0;
  int page = 0;
  void enter(const Arg&) override { t = 0; page = 0; Main::setCursor(true); }
  void input(double) override {
    if (t < 0.3f) return;
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("right") || I::hit("confirm") || I::mouse.clicked) { A::sfx("move"); if (++page > 3) Main::setState("title"); }
    if (I::hit("left") && page > 0) { page--; A::sfx("move"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, page == 0 ? "title" : page == 1 ? "table" : page == 2 ? "spring" : "tatami", t + 10, 0.5f, page == 0 ? false : true);
    howtoPage(ctx, page - 1, t);
    text(ctx, std::to_string(page + 1) + " / 4   ·   ← back · → or click: " + (page < 3 ? "next" : "done"), W / 2, 690, 16, "#c9bfae", Align::Center, 600);
  }
};

/* ---------- records ---------- */
struct Records : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(double) override { if (t > 0.3f && (I::hit("back") || anyGo())) { A::sfx("back"); Main::setState("title"); } }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "wish", t, 0.5f);
    title(ctx, "Records", W / 2, 60, 62);
    panel(ctx, 120, 106, W - 240, 92, 0.62f);
    int n = Senbazuru::count();
    text(ctx, std::to_string(n) + (n == 1 ? " crane" : " cranes") + " so far" + (Senbazuru::garlands() ? "  ·  " + std::to_string(Senbazuru::garlands()) + " garlands of a thousand" : ""), W / 2, 136, 26, "#ffffff", Align::Center, 800);
    text(ctx, std::to_string((int)Store::getNum("folded", 0)) + " folded by hand  ·  " + std::to_string((int)Store::getNum("carried", 0)) + " carried home  ·  " + std::to_string((int)Store::getNum("earned", 0)) + " from puzzles", W / 2, 172, 18, "#e6dccb", Align::Center, 700);
    // folding
    panel(ctx, 120, 214, 500, 200, 0.62f);
    text(ctx, "Fold a Crane", 370, 244, 22, "#ffd88c", Align::Center, 800);
    double best = Store::getNum("foldBest1", 0), best2 = Store::getNum("foldBest2", 0);
    auto tm = [](double s) { char b[32]; std::snprintf(b, sizeof b, "%d:%02d", (int)s / 60, (int)s % 60); return std::string(b); };
    text(ctx, "fastest crane alone", 150, 290, 18, "#f4ead8", Align::Left, 700); text(ctx, best > 0 ? tm(best) : "–", 590, 290, 20, "#ffffff", Align::Right, 800);
    text(ctx, "fastest crane together", 150, 330, 18, "#f4ead8", Align::Left, 700); text(ctx, best2 > 0 ? tm(best2) : "–", 590, 330, 20, "#ffffff", Align::Right, 800);
    text(ctx, "cranes with three stars", 150, 370, 18, "#f4ead8", Align::Left, 700); text(ctx, std::to_string((int)Store::getNum("threeStars", 0)), 590, 370, 20, "#ffffff", Align::Right, 800);
    // puzzles
    panel(ctx, 660, 214, 500, 200, 0.62f);
    text(ctx, "Folding Puzzles", 910, 244, 22, "#ffd88c", Align::Center, 800);
    int solved = 0, par = 0;
    for (int i = 0; i < 48; i++) { int b = (int)Store::getNum("pz" + std::to_string(i), 0); if (b > 0) solved++; if (b == 2) par++; }
    text(ctx, "solved", 690, 290, 18, "#f4ead8", Align::Left, 700); text(ctx, std::to_string(solved) + " of 48", 1130, 290, 20, "#ffffff", Align::Right, 800);
    text(ctx, "solved at par", 690, 330, 18, "#f4ead8", Align::Left, 700); text(ctx, std::to_string(par) + " of 48", 1130, 330, 20, "#ffffff", Align::Right, 800);
    text(ctx, "races won  " + playerName(0) + " : " + playerName(1), 690, 370, 18, "#f4ead8", Align::Left, 700);
    text(ctx, std::to_string((int)Store::getNum("raceWins0", 0)) + " : " + std::to_string((int)Store::getNum("raceWins1", 0)), 1130, 370, 20, "#ffffff", Align::Right, 800);
    // wind
    panel(ctx, 120, 430, W - 240, 220, 0.62f);
    text(ctx, "Cranes on the Wind – most cranes brought home", W / 2, 460, 22, "#ffd88c", Align::Center, 800);
    for (int s = 0; s < 4; s++) {
      float y = 506 + s * 36.f;
      text(ctx, SEASON[s], 160, y, 19, "#ffe8b0", Align::Left, 800);
      int a = (int)Store::getNum("wind" + std::to_string(s) + "a", 0), b = (int)Store::getNum("wind" + std::to_string(s) + "b", 0);
      text(ctx, "alone " + std::to_string(a) + "   ·   together " + std::to_string(b), W - 160, y, 18, "#ffffff", Align::Right, 700);
    }
    text(ctx, "any button: back", W / 2, 684, 16, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- the players' names and the wish (typed, or picked letter by letter with the gamepad) ---------- */
struct Cell { std::string ch; float x, y, w, h; };
struct Names : State {
  float t = 0;
  int who = 0, sel = 0, maxLen = 12;
  bool wishMode = false;
  std::string name;
  bool lower = false;
  static int len(const std::string& s) { int n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
  static void pop(std::string& s) { while (!s.empty()) { unsigned char c = s.back(); s.pop_back(); if ((c & 0xC0) != 0x80) break; } }
  void enter(const Arg& a) override {
    t = 0; who = 0; sel = 0; Main::setCursor(true);
    wishMode = a.mark == 1;
    maxLen = wishMode ? 34 : 12;
    name = wishMode ? Senbazuru::wish() : playerName(0);
    lower = wishMode;
  }
  std::vector<Cell> cells() {
    static const std::vector<std::string> ROWS[3] = {
      {"A", "B", "C", "D", "E", "F", "G", "H", "I", "J"}, {"K", "L", "M", "N", "O", "P", "Q", "R", "S", "T"}, {"U", "V", "W", "X", "Y", "Z", "Ä", "Ö", "Ü", "-"}};
    std::vector<Cell> out;
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 10; c++) {
        std::string ch = ROWS[r][c];
        if (lower && ch != "-") { if (ch == "Ä") ch = "ä"; else if (ch == "Ö") ch = "ö"; else if (ch == "Ü") ch = "ü"; else ch[0] = (char)std::tolower((unsigned char)ch[0]); }
        out.push_back({ch, W / 2 - 330 + c * 66, 300 + r * 62.f, 58, 52});
      }
    out.push_back({"aA", W / 2 - 330, 490, 124, 52}); out.push_back({" ", W / 2 - 198, 490, 124, 52}); out.push_back({"DEL", W / 2 - 66, 490, 124, 52});
    out.push_back({"OK", W / 2 + 66, 490, 264, 52});
    return out;
  }
  void press(const std::string& ch) {
    if (ch == "DEL") { pop(name); A::sfx("back"); }
    else if (ch == "OK") save();
    else if (ch == "aA") { lower = !lower; A::sfx("move"); }
    else if (len(name) < maxLen) { name += ch; A::sfx("move"); }
  }
  void save() {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    A::sfx("ok");
    if (wishMode) { Store::set("wish", n); Main::setState("options"); return; }
    if (n.empty()) n = who ? "Player 2" : "Player 1";
    Store::set(who ? "name2" : "name1", n);
    if (who == 0) { who = 1; name = playerName(1); sel = 0; }
    else Main::setState("options");
  }
  void input(double) override {
    for (auto& ch : I::typed) {
      bool okc = (ch.size() == 1 && (std::isalnum((unsigned char)ch[0]) || std::string(" .,!?-'&").find(ch[0]) != std::string::npos)) || ch == "ä" || ch == "ö" || ch == "ü" || ch == "Ä" || ch == "Ö" || ch == "Ü" || ch == "ß" || ch == "é";
      if (okc && len(name) < maxLen) { name += ch; A::sfx("move"); }
    }
    if (I::pressed.count("Backspace")) { pop(name); A::sfx("back"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("back"); Main::setState("options"); return; }
    auto cs = cells();
    int n = (int)cs.size();
    static const int PADDIR[4] = {12, 13, 14, 15};
    auto nav = [&](const char* d, int k) { return I::pad.dir.count(d) || I::pad.pressed.count(PADDIR[k]) || I::rep.count(std::string("Arrow") + (k == 0 ? "Up" : k == 1 ? "Down" : k == 2 ? "Left" : "Right")); };
    int s = sel;
    int r = s < 30 ? s / 10 : 3, c = s < 30 ? s % 10 : s - 30;
    if (nav("right", 3)) { if (r < 3) c = (c + 1) % 10; else c = (c + 1) % 4; }
    if (nav("left", 2)) { if (r < 3) c = (c + 9) % 10; else c = (c + 3) % 4; }
    if (nav("down", 1)) { if (r < 2) r++; else if (r == 2) { r = 3; c = std::min(3, c / 2); } else { r = 0; c = std::min(9, c * 2); } }
    if (nav("up", 0)) { if (r == 0) { r = 3; c = std::min(3, c / 2); } else if (r == 3) { r = 2; c = std::min(9, c * 2); } else r--; }
    s = r < 3 ? r * 10 + c : 30 + c;
    if (s != sel) { sel = s; A::sfx("move", 0.7f); }
    int hi = -1;
    for (int i = 0; i < n; i++) if (inRect(I::mouse.x, I::mouse.y, cs[i].x, cs[i].y, cs[i].w, cs[i].h)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) press(cs[sel].ch);
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, wishMode ? "wish" : "title", t + 30, 0.5f, wishMode);
    if (wishMode) {
      title(ctx, "Our wish", W / 2, 80, 60);
      text(ctx, "it comes true with the thousandth crane", W / 2, 132, 22, "#ffe0b0", Align::Center, 800);
    } else {
      title(ctx, who ? "The second player" : "The first player", W / 2, 80, 60);
      std::string c = Gfx::hex(playerColour(who));
      text(ctx, who ? "the arrow keys or a gamepad" : "W A S D and the mouse", W / 2, 132, 22, c.c_str(), Align::Center, 800);
    }
    float pw = wishMode ? 1000 : 560;
    panel(ctx, W / 2 - pw / 2, 176, pw, 86, 0.6f);
    text(ctx, name + (len(name) < maxLen && (int)std::floor(t * 2.5f) % 2 ? "_" : " "), W / 2, 220, wishMode ? 30 : 40, "#ffffff", Align::Center, 800);
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      const Cell& c = cs[i];
      bool s = i == sel;
      bool word = c.ch == "aA" || c.ch == "DEL" || c.ch == "OK" || c.ch == " ";
      ctx.fillStyle(s ? "rgba(255,236,200,0.55)" : word ? "rgba(255,255,255,0.22)" : "rgba(30,22,16,0.55)");
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 12); ctx.fill();
      ctx.strokeStyle(s ? "#ffffff" : "rgba(255,255,255,0.4)"); ctx.lineWidth(2); ctx.stroke();
      text(ctx, c.ch == " " ? "space" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 2 || c.ch == " " ? 20 : 28, "#ffffff", Align::Center, 800);
    }
    text(ctx, "Type with the keyboard · Enter: OK · Gamepad: A types, B deletes, Start: OK", W / 2, 640, 19, "#e6dccb", Align::Center, 600);
  }
};

void openSetup(int g) { setupGame = g; Main::setState("setup"); }
void init() {
  registerState("title", new Title());
  registerState("setup", new SetupScreen());
  registerState("options", new Options());
  registerState("howto", new HowTo());
  registerState("records", new Records());
  registerState("names", new Names());
}
}  // namespace UI
}  // namespace PC
