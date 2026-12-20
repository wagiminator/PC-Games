// CRANE JOURNEY: the menus – title, setting off, options, how to fly, records and the players' names – and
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

namespace CJ {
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
  std::string info;
  Title() {
    menu.items = {{[this] { return "CONTINUE  ·  " + info; }, [] { if (journey.load(Store::getStr("journey", ""))) { setup.journey = true; Main::setState("play"); } }, nullptr, [] { return !hasJourney(); }},
                  {fixed("SET OFF"), [] { Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("HOW TO FLY"), [] { Main::setState("howto"); }, nullptr, nullptr},
                  {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
                  {fixed("RECORDS"), [] { Main::setState("records"); }, nullptr, nullptr},
                  {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr}};
    menu.y = 330; menu.w = 560; menu.h = 50; menu.gap = 6; menu.cx = 400;
  }
  void enter(const Arg&) override {
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    A::ambience(0, "amb_wind", 0.15f); A::ambience(1, "", 0);
    Main::setCursor(true);
    info.clear();
    Journey j;
    if (j.load(Store::getStr("journey", ""))) info = std::string("on to ") + LEG[j.leg].name + ", " + std::to_string(j.flock + 2) + " cranes";
    // load() above also set the players and the pace of that journey; the setup screen reads them again
    setup.players = (int)Store::getNum("players", 2); setup.pace = (int)Store::getNum("pace", 0);
  }
  void input(double) override { menuInput(menu); }
  void update(double dt) override {
    t += (float)dt; Gfx::fxUpdate((float)dt, 0);
    if (std::fmod(t, 14.f) < (float)dt && t > 2) A::sfx("crane_call" + std::to_string(U::randi(1, 6)), 0.35f, U::rand(0.1f, 0.7f));
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t);
    ctx.fillStyle(linear(0, 0, 860, 0).stop(0, "rgba(24,22,20,0.42)").stop(0.6, "rgba(24,22,20,0.22)").stop(1, "rgba(24,22,20,0)"));
    ctx.fillRect(0, 0, 860, H);
    float a = std::min(1.f, t / 1.0f);
    ctx.save(); ctx.globalAlpha(a);
    title(ctx, "Crane Journey", 400, 128, 104, "#fffaf0");
    text(ctx, "two cranes lead the flock from the Baltic Sea to Spain", 400, 204, 23, "#fff2dc", Align::Center, 800);
    ctx.restore();
    menuDraw(ctx, menu, t);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 14, "#fff4e0", Align::Right, 600);
  }
};

/* ---------- setting off: the journey or one leg, players, pace ---------- */
struct SetupScreen : State {
  float t = 0;
  int row = 0;
  void enter(const Arg&) override {
    t = 0; row = 0; Main::setCursor(true);
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    setup.players = (int)Store::getNum("players", 2); setup.pace = (int)Store::getNum("pace", 0);
  }
  int rows() const { return 6; }
  bool hidden(int r) const { return r == 1 && setup.journey; }
  float rowY(int i) const {
    // hidden rows take no room
    float y = 240;
    for (int k = 0; k < i; k++) if (!hidden(k)) y += k == 3 ? 86 : 62;
    return y;
  }
  void change(int r, int d) {
    if (r == 0) setup.journey = !setup.journey;
    if (r == 1) setup.leg = (setup.leg + d + LEGS) % LEGS;
    if (r == 2) setup.players = setup.players == 1 ? 2 : 1;
    if (r == 3) setup.pace = (setup.pace + d + 3) % 3;
    if (r <= 3) A::sfx("move");
  }
  void go() {
    A::sfx("ok");
    Store::set("players", (double)setup.players); Store::set("pace", (double)setup.pace);
    if (setup.journey) { journey = Journey(); journey.active = true; Store::set("journey", journey.save()); }
    A::stopMusic(0.8f);
    Main::setState("play");
  }
  void move(int d) { do row = (row + d + rows()) % rows(); while (hidden(row)); A::sfx("move", 0.8f); }
  void input(double) override {
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    if (I::hit("up")) move(-1);
    if (I::hit("down")) move(1);
    if (I::hit("left")) change(row, -1);
    if (I::hit("right")) change(row, 1);
    int hi = -1;
    for (int i = 0; i < rows(); i++) if (!hidden(i) && std::fabs(I::mouse.y - rowY(i)) < 28 && std::fabs(I::mouse.x - W / 2) < 360) hi = i;
    if (I::mouse.moved && hi >= 0) row = hi;
    if (I::mouse.clicked && hi >= 0) {
      if (hi == 4) go();
      else if (hi == 5) { A::sfx("back"); Main::setState("title"); }
      else change(hi, I::mouse.x < W / 2 ? -1 : 1);
      return;
    }
    if (I::hit("confirm")) {
      if (row == 4) go();
      else if (row == 5) { A::sfx("back"); Main::setState("title"); }
      else change(row, 1);
    }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t + 40, 0.45f);
    title(ctx, "Set off", W / 2, 86, 64);
    text(ctx, setup.journey ? "Six legs from Rügen to Extremadura; the flock flies on from leg to leg and the journey is saved at every resting place."
                            : "One leg on its own, with a flock of eight.", W / 2, 150, 18, "#f4ead8", Align::Center, 700);
    static const char* PACE_TEXT[3] = {"gentle: slow to tire, nobody turns back", "steady: a bump frightens one crane away", "hardy: more wind turbines, power lines and storms"};
    for (int i = 0; i < rows(); i++) {
      if (hidden(i)) continue;
      float y = rowY(i);
      bool sel = row == i;
      if (sel) { ctx.fillStyle(rgba(255, 214, 150, 0.3f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 360, y - 27, 720, 54, 27); ctx.fill(); }
      const char* col = sel ? "#ffffff" : "#efe6d4";
      std::string s;
      if (i == 0) s = setup.journey ? "THE WHOLE JOURNEY" : "ONE LEG";
      if (i == 1) s = std::string("LEG  ◀  ") + std::to_string(setup.leg + 1) + ". " + LEG[setup.leg].name + "  ▶";
      if (i == 2) s = setup.players == 1 ? "PLAYERS  ◀  1, with a partner crane  ▶" : "PLAYERS  ◀  2, together  ▶";
      if (i == 3) s = std::string("PACE  ◀  ") + PACE_NAME[setup.pace] + "  ▶";
      if (i == 4) s = "TAKE OFF";
      if (i == 5) s = "BACK";
      text(ctx, s, W / 2, y, i == 4 ? 30 : i == 5 ? 22 : 26, col, Align::Center, 800);
    }
    text(ctx, PACE_TEXT[setup.pace], W / 2, rowY(3) + 40, 16, "#e6dccb", Align::Center, 700);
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
      {[] { return "SOUNDS  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::sfx("crane_call1", 0.6f); }, nullptr},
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

/* ---------- how to fly ---------- */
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
    Gfx::scenery(ctx, "title", t + 10, 0.55f);
    if (page == 0) {
      title(ctx, "How cranes travel", W / 2, 60, 56);
      panel(ctx, 70, 104, W - 140, 520, 0.62f);
      float y = 140;
      y = wrap(ctx, "Every autumn the common cranes of northern Europe fly to the south for the winter – many of them from the Baltic coast over France and the Pyrenees to Spain. "
                    "They travel in long lines and V's, and they take turns at the front.", 100, y, W - 200, 28, 19, "#ffffff");
      y += 14;
      const char* rows[5] = {"Leading is hard work: the crane at the front tires, the one right behind it rests in its slipstream (the green arc under each crane shows its strength). When the leader tires, the other flies to the front and the leader falls back.",
                             "Rising warm air – a golden shimmer over the land – lifts you without effort and lets you rest. High up the wind often blows from behind.",
                             "Rain clouds push you down and tire you: fly over them. Pass wind turbines and power lines above or below; a bump costs strength.",
                             "Lonely cranes wait along the way, on the ground or circling in the air. Fly close or call them; calling together, both at once, carries twice as far.",
                             "At the end of each leg the flock lands to rest. On the whole journey it flies on from leg to leg – how many cranes will arrive in Extremadura?"};
      for (int i = 0; i < 5; i++) {
        Gfx::crane(ctx, 130, y + 12, 22, std::fmod(t * 0.9f + i * 0.2f, 1.f), i == 1 ? 1.f : 0.f);
        y = wrap(ctx, rows[i], 190, y + 6, W - 320, 25, 17, "#f0e6d2") + 12;
      }
    } else {
      title(ctx, "Keys", W / 2, 60, 56);
      panel(ctx, 70, 104, 560, 380, 0.62f);
      text(ctx, "Keyboard", 350, 130, 24, "#ffe08c", Align::Center, 800);
      static const char* K[6][3] = {{"", "Crane 1", "Crane 2"}, {"climb / glide down", "W / S", "↑ / ↓"}, {"forward / back", "D / A", "→ / ←"}, {"call", "Space (or E, Q)", "Enter (or Right Ctrl)"}, {"pause", "Esc or P", ""}, {"full screen", "F", ""}};
      for (int i = 0; i < 6; i++) {
        float y = 172 + i * 44.f;
        text(ctx, K[i][0], 96, y, 18, "#f4ead8", Align::Left, 700);
        text(ctx, K[i][1], 410, y, 18, i ? "#ffffff" : "#ffc46b", Align::Center, 800);
        text(ctx, K[i][2], 550, y, 18, i ? "#ffffff" : "#8fd0ff", Align::Center, 800);
      }
      text(ctx, "with one player both sets of keys fly your crane", 350, 456, 15, "#e6dccb", Align::Center, 700);
      panel(ctx, 650, 104, 560, 380, 0.62f);
      text(ctx, "Gamepad", 930, 130, 24, "#ffe08c", Align::Center, 800);
      static const char* P[4][2] = {{"fly", "stick or D-pad"}, {"call", "any of A B X Y, LB, RB"}, {"take off, choose", "A"}, {"pause", "Start"}};
      for (int i = 0; i < 4; i++) {
        float y = 180 + i * 48.f;
        text(ctx, P[i][0], 680, y, 18, "#f4ead8", Align::Left, 700);
        text(ctx, P[i][1], 1180, y, 18, "#ffffff", Align::Right, 800);
      }
      text(ctx, "two gamepads: one each · one gamepad: crane 2", 930, 456, 15, "#e6dccb", Align::Center, 700);
      panel(ctx, 70, 500, W - 140, 120, 0.62f);
      wrap(ctx, "Alone you fly with a partner crane: it takes the lead when you tire, falls back when it tires itself, and joins your calls. "
                "There is no way to fail – tired cranes fly on slowly, and the journey is saved at every resting place.", 100, 530, W - 200, 26, 18, "#ffffff");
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
  static std::vector<std::string> split(const std::string& rec) {
    std::vector<std::string> f; std::string s; std::istringstream ls(rec);
    while (std::getline(ls, s, '|')) f.push_back(s);
    return f;
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "arrival", t, 0.4f);
    title(ctx, "Records", W / 2, 66, 64);
    panel(ctx, 120, 118, W - 240, 150, 0.62f);
    text(ctx, "The biggest flock that arrived in Extremadura", W / 2, 150, 20, "#ffe08c", Align::Center, 800);
    std::string jr = Store::getStr("jrec", "");
    if (jr.empty()) text(ctx, "no journey finished yet", W / 2, 210, 22, "#c9bfae", Align::Center, 700);
    else {
      auto f = split(jr);
      int tm = f.size() > 1 ? std::atoi(f[1].c_str()) : 0;
      text(ctx, f[0] + " cranes", W / 2, 198, 34, "#ffffff", Align::Center, 800);
      std::string sub = (f.size() > 2 ? f[2] : "") + (f.size() > 3 ? "  ·  " + f[3] : "") + "  ·  " + std::to_string(tm / 60) + " min" + (f.size() > 4 ? "  ·  " + f[4] : "");
      text(ctx, sub, W / 2, 238, 17, "#e6dccb", Align::Center, 700);
    }
    panel(ctx, 120, 286, W - 240, 340, 0.62f);
    text(ctx, "Most lonely cranes gathered on one leg", W / 2, 318, 20, "#ffe08c", Align::Center, 800);
    for (int i = 0; i < LEGS; i++) {
      float y = 362 + i * 44.f;
      char key[16]; std::snprintf(key, sizeof key, "leg%d", i);
      std::string rec = Store::getStr(key, "");
      text(ctx, std::to_string(i + 1) + ". " + LEG[i].name, 170, y, 22, "#ffe8b0", Align::Left, 800);
      if (rec.empty()) { text(ctx, "–", W - 170, y, 20, "#c9bfae", Align::Right, 700); continue; }
      auto f = split(rec);
      text(ctx, f[0] + " gathered" + (f.size() > 2 ? "  ·  " + f[2] : "") + (f.size() > 3 ? "  ·  " + f[3] : ""), W - 170, y, 18, "#ffffff", Align::Right, 700);
    }
    text(ctx, "any button: back", W / 2, 668, 16, "#e6dccb", Align::Center, 600);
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
  void update(double dt) override { t += (float)dt; Gfx::fxUpdate((float)dt, 0); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "title", t + 30, 0.45f);
    title(ctx, who ? "The second crane" : "The first crane", W / 2, 80, 60);
    Rgb pc = who ? Rgb(143, 208, 255) : Rgb(255, 196, 107); char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", pc.r, pc.g, pc.b);
    text(ctx, who ? "flies with the arrow keys or a gamepad" : "flies with W A S D", W / 2, 132, 22, col, Align::Center, 800);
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
}  // namespace CJ
