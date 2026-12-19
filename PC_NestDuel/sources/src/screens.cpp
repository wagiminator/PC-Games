// NEST DUEL: the menus – title, choosing a game, options, how to play, records and the players' names – and the
// drawing helpers all screens use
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

namespace ND {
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
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(18,22,34,0.72)"); ctx.strokeText(s, x, y);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void panel(Canvas& ctx, float x, float y, float w, float h, float a) {
  ctx.fillStyle(rgba(16, 22, 38, a)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 18); ctx.fill();
  ctx.strokeStyle("rgba(255,244,220,0.45)"); ctx.lineWidth(2); ctx.stroke();
}
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col) {
  ctx.font(700, size, Family::Sans); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(col);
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
void menuDraw(Canvas& ctx, Menu& m, float t) {
  auto items = visible(m);
  for (int i = 0; i < (int)items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    if (sel) {
      float a = 0.78f + 0.12f * std::sin(t * 4);
      ctx.fillStyle(linear(m.cx - m.w / 2, 0, m.cx + m.w / 2, 0).stop(0, rgba(255, 214, 150, 0)).stop(0.18, rgba(255, 214, 150, a * 0.55f)).stop(0.82, rgba(255, 214, 150, a * 0.55f)).stop(1, rgba(255, 214, 150, 0)));
      ctx.beginPath(); ctx.roundRect(m.cx - m.w / 2, y, m.w, m.h, m.h / 2); ctx.fill();
      // two small feathers point at the chosen entry
      ctx.font(800, 28, Family::Sans);
      float tw = ctx.measureText(items[i]->label()) / 2 + 26 + 3 * std::sin(t * 5);
      for (int sd = -1; sd <= 1; sd += 2) {
        ctx.save(); ctx.translate(m.cx + sd * tw, y + m.h / 2); ctx.scale((float)-sd, 1);
        ctx.fillStyle("#fff6e4"); ctx.beginPath(); ctx.moveTo(-12, 0); ctx.lineTo(2, -8); ctx.lineTo(0, 0); ctx.lineTo(2, 8); ctx.closePath(); ctx.fill();
        ctx.restore();
      }
    }
    text(ctx, items[i]->label(), m.cx, y + m.h / 2 + 1, sel ? 28 : 25, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
  }
}
static std::function<std::string()> fixed(const char* s) { return [s] { return std::string(s); }; }

std::string playerName(int p) { return Store::getStr(p ? "name2" : "name1", p ? "Player 2" : "Player 1"); }
std::string pairName() { return playerName(0) + " & " + playerName(1); }


/* ---------- title (the game starts here) ---------- */
struct Title : State {
  float t = 0;
  Menu menu;
  Title() {
    menu.items = {{fixed("DUEL"), [] { setup.mode = DUEL; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("THE QUIET NEST"), [] { setup.mode = SOLO; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("HOW TO PLAY"), [] { Main::setState("howto"); }, nullptr, nullptr},
                  {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
                  {fixed("RECORDS"), [] { Main::setState("records"); }, nullptr, nullptr},
                  {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr}};
    menu.y = 300; menu.w = 400; menu.h = 52; menu.gap = 6;
  }
  void enter(const Arg&) override {
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    Main::setCursor(true);
  }
  void input(double) override { menuInput(menu); }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t);
    ctx.fillStyle(radial(W / 2, 430, 20, W / 2, 430, 330).stop(0, "rgba(20,24,36,0.5)").stop(0.7, "rgba(20,24,36,0.3)").stop(1, "rgba(20,24,36,0)"));
    ctx.save(); ctx.translate(W / 2, 430); ctx.scale(1, 0.62f); ctx.translate(-W / 2, -430); ctx.fillRect(W / 2 - 340, 0, 680, 860); ctx.restore();
    float a = std::min(1.f, t / 1.0f);
    ctx.save(); ctx.globalAlpha(a);
    title(ctx, "Nest Duel", W / 2, 118, 104, "#fffaf0");
    text(ctx, "two storks, two nests, one friendly race", W / 2, 192, 26, "#fff2dc", Align::Center, 800);
    ctx.restore();
    menuDraw(ctx, menu, t);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 14, "#fff4e0", Align::Right, 600);
  }
};

/* ---------- choosing a game ---------- */
struct SetupScreen : State {
  float t = 0;
  int row = 0;
  void enter(const Arg&) override { t = 0; row = 0; Main::setCursor(true); if (A::song() != "title") A::playSong("title", 1.5f, true); }
  // rows: players, pace, goal, rounds (duel) / speeding up (quiet nest), start, back
  std::vector<int> rows() const { return setup.mode == DUEL ? std::vector<int>{0, 1, 2, 3, 5, 6} : std::vector<int>{1, 4, 5, 6}; }
  float rowY(int i) const { return 214 + i * 74.f; }
  void change(int r, int d) {
    if (r == 0) setup.players = setup.players == 1 ? 2 : 1;
    if (r == 1) setup.pace = (setup.pace + d + 3) % 3;
    if (r == 2) setup.goal = 1 - setup.goal;
    if (r == 3) { static const int R[3] = {1, 3, 5}; int i = setup.rounds == 1 ? 0 : setup.rounds == 3 ? 1 : 2; setup.rounds = R[(i + d + 3) % 3]; }
    if (r == 4) setup.speedUp = !setup.speedUp;
    if (r <= 4) A::sfx("move");
  }
  void go() {
    A::sfx("ok");
    Store::set("pace", (double)setup.pace);
    A::stopMusic(0.8f);
    Main::setState("match");
  }
  void input(double) override {
    auto rs = rows();
    int n = (int)rs.size();
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("up")) { row = (row + n - 1) % n; A::sfx("move", 0.8f); }
    if (I::hit("down")) { row = (row + 1) % n; A::sfx("move", 0.8f); }
    if (row >= n) row = 0;
    if (I::hit("left")) change(rs[row], -1);
    if (I::hit("right")) change(rs[row], 1);
    int hi = -1;
    for (int i = 0; i < n; i++) if (std::fabs(I::mouse.y - rowY(i)) < 32 && std::fabs(I::mouse.x - W / 2) < 360) hi = i;
    if (I::mouse.moved && hi >= 0) row = hi;
    if (I::mouse.clicked && hi >= 0) {
      if (rs[hi] == 5) go();
      else if (rs[hi] == 6) { A::sfx("back"); Main::setState("title"); }
      else change(rs[hi], I::mouse.x < W / 2 - 60 ? -1 : 1);
      return;
    }
    if (I::hit("confirm")) {
      if (rs[row] == 5) go();
      else if (rs[row] == 6) { A::sfx("back"); Main::setState("title"); }
      else { row = n - 2; A::sfx("move"); }
    }
  }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, setup.mode == DUEL ? "afternoon" : "evening", t);
    ctx.fillStyle("rgba(10,14,26,0.3)"); ctx.fillRect(0, 0, W, H);
    title(ctx, setup.mode == DUEL ? "The duel" : "The quiet nest", W / 2, 78, 70);
    text(ctx, setup.mode == DUEL ? "Weave full rows into your nest – each two rows send the other stork a rain shower."
                                 : "Weave row after row into your nest, as long as there is room.", W / 2, 134, 21, "#fff2dc", Align::Center, 700);
    auto rs = rows();
    for (int i = 0; i < (int)rs.size(); i++) {
      int r = rs[i];
      float y = rowY(i);
      bool sel = row == i;
      if (r >= 5) {
        if (sel) { ctx.fillStyle(rgba(255, 214, 150, 0.35f + 0.08f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 200, y - 26, 400, 52, 26); ctx.fill(); }
        text(ctx, r == 5 ? "START" : "BACK", W / 2, y, r == 5 ? 32 : 24, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
        continue;
      }
      if (sel) { ctx.fillStyle(rgba(255, 214, 150, 0.25f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 360, y - 30, 720, 60, 30); ctx.fill(); }
      static const char* LABEL[5] = {"PLAYERS", "PACE", "GOAL", "ROUNDS", "SPEEDING UP"};
      std::string v, hint;
      static const char* PH[3] = {"starts slowly – plenty of time to think", "starts at level 4", "starts at level 7"};
      switch (r) {
        case 0: v = setup.players == 1 ? "1 player" : "2 players"; hint = setup.players == 1 ? "against the Magpie" : "on one keyboard or with two gamepads"; break;
        case 1: v = PACE_NAME[setup.pace]; hint = PH[setup.pace]; break;
        case 2: v = setup.goal == KNOCKOUT ? "Last nest standing" : "Weave " + std::to_string(raceTarget(setup.pace)) + " rows"; hint = setup.goal == KNOCKOUT ? "until one nest is full" : "who weaves them first wins the round"; break;
        case 3: v = setup.rounds == 1 ? "1 round" : "best of " + std::to_string(setup.rounds); break;
        case 4: v = setup.speedUp ? "every 10 rows" : "never"; hint = setup.speedUp ? "a little faster with every level" : "always the same pace"; break;
      }
      text(ctx, LABEL[r], W / 2 - 330, y, 22, "#f4ead8", Align::Left, 700);
      text(ctx, std::string("◀  ") + v + "  ▶", W / 2 + 70, y - (hint.empty() ? 0 : 8), 30, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
      if (!hint.empty()) text(ctx, hint, W / 2 + 70, y + 22, 17, "#e6dccb", Align::Center, 600);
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
      {[] { return "SOUNDS  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("clatter", 0.8f); }, nullptr},
      {[] { return std::string("SHADOW OF THE PIECE  ◀ ") + (Store::getNum("ghost", 1) > 0 ? "on" : "off") + " ▶"; }, nullptr,
       [](int) { Store::set("ghost", Store::getNum("ghost", 1) > 0 ? 0.0 : 1.0); A::sfx("move"); }, nullptr},
      {[] { return "NAMES  " + pairName(); }, [] { Main::setState("names"); }, nullptr, nullptr},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string("SHARPNESS  ◀ ") + (v <= 0 ? "auto" : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }, nullptr},
      {fixed("FULL SCREEN ON / OFF"), [] { Main::toggleFullscreen(); }, nullptr, nullptr},
      {fixed("BACK"), [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 190; menu.w = 640; menu.h = 54; menu.gap = 8;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "morning", t + 20);
    ctx.fillStyle("rgba(10,14,26,0.4)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "Options", W / 2, 100, 72);
    menuDraw(ctx, menu, t);
    text(ctx, "Left / right changes a value · Esc goes back", W / 2, 680, 19, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- how to play ---------- */
struct HowTo : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(double) override { if (t > 0.3f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) { A::sfx("back"); Main::setState("title"); } }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "morning", t + 10);
    ctx.fillStyle("rgba(10,14,26,0.45)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "How to build", W / 2, 52, 60);
    // the eight materials
    for (int m = 1; m <= 8; m++) {
      float x = 180 + (m - 1) * 132;
      Gfx::tile(ctx, m, x - 22, 96, 44);
      static const char* NAME[9] = {"", "reed", "moss", "straw", "twigs", "bark", "feathers", "wool", "mud (rain)"};
      text(ctx, NAME[m], x, 156, 17, m == 8 ? "#c8d8ff" : "#f4ead8", Align::Center, 700);
    }
    panel(ctx, 60, 184, 560, 300, 0.6f);
    text(ctx, "Keys", 340, 210, 24, "#ffe08c", Align::Center, 800);
    static const char* ROWS2[7][3] = {{"", "Player 1", "Player 2"}, {"move", "A  D", "← →"}, {"drop faster", "S", "↓"}, {"drop at once", "Space", "Enter"},
                                       {"turn", "W", "↑"}, {"turn back", "Q", "Right Ctrl"}, {"put aside (hold)", "Left Shift, E", "Right Shift, 0"}};
    for (int i = 0; i < 7; i++) {
      float y = 246 + i * 33.f;
      text(ctx, ROWS2[i][0], 90, y, 19, "#f4ead8", Align::Left, 700);
      text(ctx, ROWS2[i][1], 400, y, 19, i ? "#ffffff" : "#9ad2ff", Align::Center, 800);
      text(ctx, ROWS2[i][2], 540, y, 19, i ? "#ffffff" : "#ffc690", Align::Center, 800);
    }
    panel(ctx, 660, 184, 560, 300, 0.6f);
    text(ctx, "Gamepad", 940, 210, 24, "#ffe08c", Align::Center, 800);
    static const char* PADROWS[6][2] = {{"move", "D-pad or stick"}, {"drop faster", "down"}, {"drop at once", "up"}, {"turn", "A or Y"}, {"turn back", "B"}, {"put aside (hold)", "X or a shoulder button"}};
    for (int i = 0; i < 6; i++) {
      float y = 252 + i * 36.f;
      text(ctx, PADROWS[i][0], 690, y, 19, "#f4ead8", Align::Left, 700);
      text(ctx, PADROWS[i][1], 1190, y, 19, "#ffffff", Align::Right, 800);
    }
    text(ctx, "two gamepads: one each · one gamepad: player 2", 940, 466, 16, "#e6dccb", Align::Center, 600);
    panel(ctx, 60, 500, W - 120, 200, 0.6f);
    float y = 530;
    y = wrap(ctx, "Bundles of nest material fall into your basket. Turn and move them so that they fill whole rows: a full row is woven into the nest on your chimney, and the stork is pleased. The shadow shows where a bundle will land; HOLD puts one aside for later.", 90, y, W - 180, 27, 19, "#ffffff");
    y = wrap(ctx, "In the duel, two rows at once send the other stork one row of rain, three rows two, four rows four; more for several rows in a row. Rain on its way can be blown back by weaving rows yourself. When it falls, soggy mud rises from below. Whoever is four rows higher than the other gets a tailwind: the bundles fall slower and less rain comes. The round is lost when the nest overflows – or, in the race, won by the first to weave the rows.", 90, y + 4, W - 180, 27, 19, "#f4ead8");
  }
};

/* ---------- records ---------- */
struct Records : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(double) override { if (t > 0.3f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) { A::sfx("back"); Main::setState("title"); } }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "evening", t);
    ctx.fillStyle("rgba(10,14,26,0.38)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "Records", W / 2, 60, 64);
    panel(ctx, 70, 110, W - 140, 580, 0.58f);
    text(ctx, "the quiet nest", W / 2, 146, 22, "#ffe08c", Align::Center, 800);
    std::istringstream in(Store::getStr("solo", ""));
    std::string l;
    int i = 0;
    while (std::getline(in, l) && i < 5) {
      std::vector<std::string> f; std::string s; std::istringstream ls(l);
      while (std::getline(ls, s, '|')) f.push_back(s);
      if (f.size() < 5) continue;
      float y = 190 + i * 40.f;
      text(ctx, std::to_string(i + 1) + ".", 150, y, 24, "#ffe08c", Align::Left, 800);
      text(ctx, f[0], 200, y, 24, "#ffffff", Align::Left, 800);
      text(ctx, f[2] + " rows · level " + f[3], 760, y, 20, "#f4ead8", Align::Center, 700);
      text(ctx, f[4], 930, y, 18, "#e6dccb", Align::Center, 600);
      text(ctx, U::fmt(std::atof(f[1].c_str())), W - 150, y, 26, "#ffffff", Align::Right, 800);
      i++;
    }
    if (i == 0) text(ctx, "No nest built here yet.", W / 2, 250, 22, "#e6dccb", Align::Center, 700);
    text(ctx, "duels", W / 2, 420, 22, "#ffe08c", Align::Center, 800);
    std::istringstream dl(Store::getStr("duels", ""));
    int j = 0;
    while (std::getline(dl, l) && j < 6) {
      std::vector<std::string> f; std::string s; std::istringstream ls(l);
      while (std::getline(ls, s, '|')) f.push_back(s);
      if (f.size() < 4) continue;
      float x = j % 2 ? W / 2 + 260 : W / 2 - 260, y = 462 + (j / 2) * 40.f;
      text(ctx, f[0] + "  " + f[2] + " : " + f[3] + "  " + f[1], x, y, 22, "#ffffff", Align::Center, 800);
      j++;
    }
    if (!j) text(ctx, "none yet", W / 2, 462, 20, "#e6dccb", Align::Center, 700);
    text(ctx, "any button: back", W / 2, 668, 18, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- the players' names (typed, or picked letter by letter with the gamepad) ---------- */
struct Cell { std::string ch; float x, y, w, h; };
struct Names : State {
  float t = 0;
  int who = 0, sel = 0;
  std::string name;
  bool lower = false;
  static int len(const std::string& s) { int n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
  static void pop(std::string& s) { while (!s.empty()) { unsigned char c = s.back(); s.pop_back(); if ((c & 0xC0) != 0x80) break; } }
  void enter(const Arg&) override { t = 0; who = 0; sel = 0; name = playerName(0); Main::setCursor(true); }
  std::vector<Cell> cells() {
    // letters as UTF-8 characters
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
    else if (len(name) < 12) { name += ch; A::sfx("move"); }
  }
  void save() {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    if (n.empty()) n = who ? "Player 2" : "Player 1";
    Store::set(who ? "name2" : "name1", n);
    A::sfx("ok");
    if (who == 0) { who = 1; name = playerName(1); sel = 0; }
    else Main::setState("options");
  }
  void input(double) override {
    for (auto& ch : I::typed) {
      bool okc = (ch.size() == 1 && (std::isalnum((unsigned char)ch[0]) || std::string(" .-'&").find(ch[0]) != std::string::npos)) || ch == "ä" || ch == "ö" || ch == "ü" || ch == "Ä" || ch == "Ö" || ch == "Ü" || ch == "ß" || ch == "é";
      if (okc && len(name) < 12) { name += ch; A::sfx("move"); }
    }
    if (I::pressed.count("Backspace")) { pop(name); A::sfx("back"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("back"); Main::setState("options"); return; }
    auto cs = cells();
    int n = (int)cs.size();
    // gamepad / arrow navigation over the grid (typing letters with the keyboard already works)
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
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "morning", t + 30);
    ctx.fillStyle("rgba(10,14,26,0.45)"); ctx.fillRect(0, 0, W, H);
    title(ctx, who ? "The second stork" : "The first stork", W / 2, 80, 60);
    Rgb pc = who ? Rgb(255, 198, 144) : Rgb(154, 210, 255); char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", pc.r, pc.g, pc.b);
    text(ctx, who ? "builds on the right, with the arrow keys" : "builds on the left, with W A S D", W / 2, 132, 22, col, Align::Center, 800);
    panel(ctx, W / 2 - 280, 176, 560, 86, 0.6f);
    text(ctx, name + (len(name) < 12 && (int)std::floor(t * 2.5f) % 2 ? "_" : " "), W / 2, 220, 40, "#ffffff", Align::Center, 800);
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      const Cell& c = cs[i];
      bool s = i == sel;
      ctx.fillStyle(s ? "rgba(255,236,200,0.55)" : c.ch.size() > 1 && c.ch != "Ä" && c.ch != "Ö" && c.ch != "Ü" && c.ch != "ä" && c.ch != "ö" && c.ch != "ü" ? "rgba(255,255,255,0.22)" : "rgba(16,22,38,0.55)");
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 12); ctx.fill();
      ctx.strokeStyle(s ? "#ffffff" : "rgba(255,255,255,0.4)"); ctx.lineWidth(2); ctx.stroke();
      text(ctx, c.ch == " " ? "space" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 2 || c.ch == " " ? 20 : 28, "#ffffff", Align::Center, 800);
    }
    text(ctx, "Type with the keyboard · Enter: OK · Gamepad: A types, B deletes, Start: OK", W / 2, 640, 19, "#e6dccb", Align::Center, 600);
  }
};

void init() {
  registerState("title", new Title());
  registerState("setup", new SetupScreen());
  registerState("options", new Options());
  registerState("howto", new HowTo());
  registerState("records", new Records());
  registerState("names", new Names());
}
}  // namespace UI
}  // namespace ND
