// MOOR MEADOW: the menus – title, choosing a moor, options, how to play, records and the players' names – and
// the drawing helpers all screens use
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

namespace MM {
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
  ctx.fillStyle(rgba(26, 24, 18, a)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 18); ctx.fill();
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
      // two small leaves point at the chosen entry
      ctx.font(800, 28, Family::Sans);
      float tw = ctx.measureText(items[i]->label()) / 2 + 26 + 3 * std::sin(t * 5);
      for (int sd = -1; sd <= 1; sd += 2) {
        ctx.save(); ctx.translate(m.cx + sd * tw, y + m.h / 2); ctx.scale((float)-sd, 1);
        ctx.fillStyle("#e4f5c8"); ctx.beginPath(); ctx.moveTo(-13, 0); ctx.quadraticCurveTo(-4, -8, 4, 0); ctx.quadraticCurveTo(-4, 8, -13, 0); ctx.closePath(); ctx.fill();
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
  std::string saveInfo;
  Title() {
    menu.items = {{[this] { return "CONTINUE  ·  " + saveInfo; }, [] {
                     if (world.load(Store::getStr("save", ""))) { setup.map = world.map; setup.players = (int)Store::getNum("players", 2); Main::setState("play", Arg{"", -1, true}); } },
                   nullptr, [] { return !hasSave(); }},
                  {fixed("A NEW MOOR"), [] { Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("HOW TO PLAY"), [] { Main::setState("howto"); }, nullptr, nullptr},
                  {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
                  {fixed("RECORDS"), [] { Main::setState("records"); }, nullptr, nullptr},
                  {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr}};
    menu.y = 318; menu.w = 560; menu.h = 50; menu.gap = 6;
  }
  void enter(const Arg&) override {
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    A::ambience(0, "amb_spring", 0.6f); A::ambience(1, "", 0);
    Main::setCursor(true);
    saveInfo.clear();
    if (hasSave()) {
      World w;
      if (w.load(Store::getStr("save", ""))) saveInfo = std::string(MAPDEF[w.map].name) + ", year " + std::to_string(w.year());
    }
  }
  void input(double) override { menuInput(menu); }
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t);
    ctx.fillStyle(radial(W / 2, 440, 20, W / 2, 440, 340).stop(0, "rgba(20,22,16,0.5)").stop(0.7, "rgba(20,22,16,0.3)").stop(1, "rgba(20,22,16,0)"));
    ctx.save(); ctx.translate(W / 2, 440); ctx.scale(1, 0.62f); ctx.translate(-W / 2, -440); ctx.fillRect(W / 2 - 360, 0, 720, 880); ctx.restore();
    float a = std::min(1.f, t / 1.0f);
    ctx.save(); ctx.globalAlpha(a);
    title(ctx, "Moor Meadow", W / 2, 120, 112, "#fffaf0");
    text(ctx, "bring the water home, and the moor comes back to life", W / 2, 200, 24, "#fff2dc", Align::Center, 800);
    ctx.restore();
    menuDraw(ctx, menu, t);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 14, "#fff4e0", Align::Right, 600);
  }
};

/* ---------- choosing a moor ---------- */
struct SetupScreen : State {
  float t = 0;
  int row = 0;
  World preview[MAPS];
  bool made = false;
  void enter(const Arg&) override {
    t = 0; row = 0; Main::setCursor(true);
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    if (!made) { for (int i = 0; i < MAPS; i++) preview[i].generate(i); made = true; }
    setup.players = (int)Store::getNum("players", 2);
  }
  float rowY(int i) const { return i == 0 ? 470 : 470 + i * 58.f; }
  void change(int r, int d) {
    if (r == 0) setup.map = (setup.map + d + MAPS) % MAPS;
    if (r == 1) setup.players = setup.players == 1 ? 2 : 1;
    if (r <= 1) A::sfx("move");
  }
  void go() {
    A::sfx("ok");
    Store::set("players", (double)setup.players);
    A::stopMusic(0.8f);
    Main::setState("play");
  }
  void input(double) override {
    const int n = 4;
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("up")) { row = (row + n - 1) % n; A::sfx("move", 0.8f); }
    if (I::hit("down")) { row = (row + 1) % n; A::sfx("move", 0.8f); }
    if (I::hit("left")) change(row, -1);
    if (I::hit("right")) change(row, 1);
    // the four moors can also be clicked
    for (int i = 0; i < MAPS; i++) {
      float x = 70 + i * 290;
      if (I::mouse.clicked && inRect(I::mouse.x, I::mouse.y, x, 120, 270, 240)) { if (setup.map != i) { setup.map = i; A::sfx("move"); } row = 0; I::mouse.clicked = false; }
    }
    int hi = -1;
    for (int i = 0; i < n; i++) if (std::fabs(I::mouse.y - rowY(i)) < 26 && std::fabs(I::mouse.x - W / 2) < 330) hi = i;
    if (I::mouse.moved && hi >= 0) row = hi;
    if (I::mouse.clicked && hi >= 0) {
      if (hi == 2) go();
      else if (hi == 3) { A::sfx("back"); Main::setState("title"); }
      else change(hi, I::mouse.x < W / 2 ? -1 : 1);
      return;
    }
    if (I::hit("confirm")) {
      if (row == 2 || row == 0) go();
      else if (row == 3) { A::sfx("back"); Main::setState("title"); }
      else change(row, 1);
    }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "drained", t, 0.35f);
    title(ctx, "Choose a moor", W / 2, 66, 60);
    for (int i = 0; i < MAPS; i++) {
      float x = 70 + i * 290, y = 120;
      bool sel = setup.map == i;
      ctx.fillStyle(sel ? rgba(255, 226, 170, 0.3f + 0.06f * std::sin(t * 4)) : rgba(16, 18, 14, 0.55f));
      ctx.beginPath(); ctx.roundRect(x, y, 270, 240, 16); ctx.fill();
      if (sel) { ctx.strokeStyle("#ffe8b8"); ctx.lineWidth(2.5f); ctx.stroke(); }
      Gfx::miniMap(ctx, preview[i], x + 15, y + 52, 8);
      text(ctx, MAPDEF[i].name, x + 135, y + 28, 21, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
      char key[16]; std::snprintf(key, sizeof key, "rec%d", i);
      std::string rec = Store::getStr(key, "");
      std::string line = "not restored yet";
      if (!rec.empty()) { int s = std::atoi(rec.c_str()); line = "restored in " + std::to_string(s / 4) + " y " + std::to_string(s % 4) + " s"; }
      text(ctx, line, x + 135, y + 192 + 22, 15, rec.empty() ? "#c9bfae" : "#c8f0a0", Align::Center, 700);
    }
    const MapDef& md = MAPDEF[setup.map];
    wrap(ctx, md.blurb, W / 2, 388, 900, 24, 18, "#f4ead8", Align::Center);
    std::string goals;
    for (int i = 0; i < 3; i++) goals += (i ? "  ·  " : "Goals: ") + goalText(md.goals[i]);
    text(ctx, goals, W / 2, 430, 16, "#ffe08c", Align::Center, 800);
    for (int i = 0; i < 4; i++) {
      float y = rowY(i);
      bool sel = row == i;
      if (sel) { ctx.fillStyle(rgba(255, 214, 150, 0.3f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 330, y - 25, 660, 50, 25); ctx.fill(); }
      if (i == 0) text(ctx, std::string("MOOR  ◀  ") + md.name + "  ▶", W / 2, y, 26, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
      if (i == 1) text(ctx, setup.players == 1 ? "PLAYERS  ◀  1 ranger  ▶" : "PLAYERS  ◀  2 rangers, together  ▶", W / 2, y, 26, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
      if (i == 2) text(ctx, "START", W / 2, y, 30, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
      if (i == 3) text(ctx, "BACK", W / 2, y, 22, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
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
      {[] { return "SOUNDS  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::ambience(0, "amb_spring", 0.6f); A::sfx("plant", 0.8f); }, nullptr},
      {[] { return "NAMES  " + pairName(); }, [] { Main::setState("names"); }, nullptr, nullptr},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string("SHARPNESS  ◀ ") + (v <= 0 ? "auto" : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }, nullptr},
      {fixed("FULL SCREEN ON / OFF"), [] { Main::toggleFullscreen(); }, nullptr, nullptr},
      {fixed("BACK"), [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 200; menu.w = 640; menu.h = 54; menu.gap = 8;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t + 20, 0.4f);
    title(ctx, "Options", W / 2, 110, 72);
    menuDraw(ctx, menu, t);
    text(ctx, "Left / right changes a value · Esc goes back · M: sound off/on · F: full screen", W / 2, 680, 19, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- how to play ---------- */
struct HowTo : State {
  float t = 0;
  int page = 0;
  void enter(const Arg&) override { t = 0; page = 0; Main::setCursor(true); }
  void input(double) override {
    if (t < 0.3f) return;
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("right") || I::hit("confirm") || I::mouse.clicked) { A::sfx("move"); if (++page > 1) Main::setState("title"); }
    if (I::hit("left") && page > 0) { page--; A::sfx("move"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "drained", t + 10, 0.5f);
    if (page == 0) {
      title(ctx, "How a moor comes back", W / 2, 60, 56);
      panel(ctx, 70, 104, W - 140, 520, 0.6f);
      float y = 140;
      y = wrap(ctx, "A living moor is soaked like a sponge: peat moss grows on top of the dead moss below, a little each year, and keeps the carbon of thousands of years in the wet peat. "
                    "Long ago ditches were dug to drain it. Now the peat lies dry, breathes out CO2 and birches move in.", 100, y, W - 200, 28, 19, "#ffffff");
      y += 10;
      const char* rows[4][2] = {{"dam", "Dam (2 boards): build it across a ditch. The water rises behind it and soaks the peat around. The ground slopes towards the outlet – one dam every few cells holds the water like a staircase."},
                                {"axe", "Cut: fell birches and willows – they drink the moor dry. Every tree gives a board. Birches that stand in water too long die by themselves. Cut a dam to take it down again."},
                                {"up", "Gather moss: where peat moss grows thick, take a basketful (2 pieces). It grows back from its neighbours if the peat stays wet."},
                                {"down", "Plant moss: put it on wet peat. On dry peat it will not last. Moss spreads from moss, so a few cushions in a wet corner make a carpet in time."}};
      for (int i = 0; i < 4; i++) {
        float x = 100;
        if (i == 0) Gfx::sprite(ctx, "dam", x + 26, y + 30, 26);
        else if (i == 1) Gfx::sprite(ctx, "stump", x + 26, y + 30, 30);
        else { Gfx::sprite(ctx, "moss", x + 26, y + 30, 34); text(ctx, i == 2 ? "↑" : "↓", x + 50, y + 2, 22, "#ffe8b0", Align::Center, 800); }
        wrap(ctx, rows[i][1], x + 70, y + 8, W - 300, 25, 17, "#f0e6d2");
        y += 74;
      }
      text(ctx, "Every spring the village brings 3 boards. The bottom bar shows what is under your cursor and what your tool would do there.", W / 2, 596, 16, "#e6dccb", Align::Center, 700);
    } else {
      title(ctx, "Keys and goals", W / 2, 60, 56);
      panel(ctx, 70, 104, 560, 360, 0.6f);
      text(ctx, "Keys", 350, 130, 24, "#ffe08c", Align::Center, 800);
      static const char* K[7][3] = {{"", "Ranger 1", "Ranger 2"}, {"move", "W A S D", "arrows"}, {"work", "Space", "Enter"}, {"next tool", "E", "Right Shift"}, {"previous tool", "Q", "Right Ctrl"},
                                    {"tool 1 – 4", "1 2 3 4", "Numpad 1–4"}, {"mouse", "point, click", "–"}};
      for (int i = 0; i < 7; i++) {
        float y = 168 + i * 38.f;
        text(ctx, K[i][0], 100, y, 19, "#f4ead8", Align::Left, 700);
        text(ctx, K[i][1], 400, y, 19, i ? "#ffffff" : "#ffc46b", Align::Center, 800);
        text(ctx, K[i][2], 550, y, 19, i ? "#ffffff" : "#8fd0ff", Align::Center, 800);
      }
      text(ctx, "Tab: faster (1× 2× 4×) · J: field journal · Esc: pause", 350, 444, 15, "#e6dccb", Align::Center, 700);
      panel(ctx, 650, 104, 560, 360, 0.6f);
      text(ctx, "Gamepad", 930, 130, 24, "#ffe08c", Align::Center, 800);
      static const char* P[6][2] = {{"move", "D-pad or stick"}, {"work", "A"}, {"tools", "LB / RB (or X / B)"}, {"faster", "Y"}, {"field journal", "Select"}, {"pause", "Start"}};
      for (int i = 0; i < 6; i++) {
        float y = 172 + i * 40.f;
        text(ctx, P[i][0], 680, y, 19, "#f4ead8", Align::Left, 700);
        text(ctx, P[i][1], 1180, y, 19, "#ffffff", Align::Right, 800);
      }
      text(ctx, "two gamepads: one each · one gamepad: ranger 2", 930, 444, 15, "#e6dccb", Align::Center, 700);
      panel(ctx, 70, 480, W - 140, 136, 0.6f);
      wrap(ctx, "Each moor has three goals – the bottom bar shows how far you are. Animals come back by themselves when the moor suits them: "
                "frogs, sundew, dragonflies, curlews, a sea of cotton grass, and at last the cranes. The field journal tells what each of them needs. "
                "Nobody hurries you: there is no way to lose, the game saves at every new season.", 100, 512, W - 200, 27, 18, "#ffffff");
    }
    text(ctx, page == 0 ? "1 / 2   ·   → or click: next" : "2 / 2   ·   ← back · → or click: done", W / 2, 690, 16, "#c9bfae", Align::Center, 600);
  }
};

/* ---------- records ---------- */
struct Records : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(double) override { if (t > 0.3f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) { A::sfx("back"); Main::setState("title"); } }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "restored", t, 0.35f);
    title(ctx, "Restored moors", W / 2, 70, 64);
    panel(ctx, 120, 130, W - 240, 460, 0.6f);
    for (int i = 0; i < MAPS; i++) {
      float y = 190 + i * 100.f;
      char key[16]; std::snprintf(key, sizeof key, "rec%d", i);
      std::string rec = Store::getStr(key, "");
      text(ctx, MAPDEF[i].name, 170, y, 28, "#ffe8b0", Align::Left, 800);
      if (rec.empty()) { text(ctx, "not restored yet", W - 170, y, 20, "#c9bfae", Align::Right, 700); continue; }
      std::vector<std::string> f; std::string s; std::istringstream ls(rec);
      while (std::getline(ls, s, '|')) f.push_back(s);
      int se = std::atoi(f[0].c_str());
      char b[80]; std::snprintf(b, sizeof b, "%d %s, %d %s", se / 4, se / 4 == 1 ? "year" : "years", se % 4, se % 4 == 1 ? "season" : "seasons");
      text(ctx, b, W - 170, y, 24, "#ffffff", Align::Right, 800);
      if (f.size() > 1) text(ctx, f[1] + (f.size() > 2 ? "  ·  " + f[2] : ""), 170, y + 32, 17, "#e6dccb", Align::Left, 700);
    }
    text(ctx, "the fastest restoration of each moor   ·   any button: back", W / 2, 640, 18, "#e6dccb", Align::Center, 600);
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
    Gfx::scenery(ctx, "title", t + 30, 0.45f);
    title(ctx, who ? "The second ranger" : "The first ranger", W / 2, 80, 60);
    Rgb pc = who ? Rgb(143, 208, 255) : Rgb(255, 196, 107); char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", pc.r, pc.g, pc.b);
    text(ctx, who ? "works with the arrow keys or a gamepad" : "works with W A S D or the mouse", W / 2, 132, 22, col, Align::Center, 800);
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
}  // namespace MM
