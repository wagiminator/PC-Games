// CRANE DANCE: the menus – title, choosing a dance, options, how to play, records and the players' names –
// and the drawing helpers all screens use
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace CD {
namespace UI {
/* ---------- drawing helpers ---------- */
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align) {
  ctx.save();
  ctx.font(700, size, Family::Serif); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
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

// two cranes dancing in the meadow of the title, now and then flying birds overhead
struct Meadow {
  Crane c[2];
  float t = 0, next = 2.5f;
  struct Flyer { float x, y, sp, ph, h; bool on = false; } fl[5];  // ph: wing beat 0..1
  float flockT = 8;
  void init(float x0, float x1) {
    for (int i = 0; i < 2; i++) { c[i].reset(); c[i].player = i; c[i].left = i == 1; c[i].x = i ? x1 : x0; c[i].y = 660; c[i].h = 280; }
  }
  void update(float dt, bool flock) {
    t += dt;
    for (auto& x : c) x.update(dt);
    next -= dt;
    if (next <= 0) {
      // a little dance: one crane, then the other answers with the same step
      int m = (int)(U::random() * 4) & 3, who = U::random() < 0.5f ? 0 : 1;
      c[who].dance(m);
      Main::later(0.85f, [this, m, who] { c[1 - who].dance(m); });
      if (m == CALL && U::random() < 0.6f) A::craneCall(0.35f, who ? 0.5f : -0.5f);
      next = U::rand(2.5f, 4.5f);
    }
    if (flock) {
      flockT -= dt;
      if (flockT <= 0) {
        float y = U::rand(90, 200), h = U::rand(36, 52);
        for (int i = 0; i < 5; i++) fl[i] = {-60.f - i * 46, y + std::abs(i - 2) * 22.f + (i > 2 ? 6.f : 0.f), U::rand(52, 58), U::random(), h, true};
        flockT = U::rand(26, 38);
        A::sfx("flock", 0.32f);
      }
      for (auto& f : fl) if (f.on) { f.x += f.sp * dt; f.ph += dt * 1.15f; if (f.x > W + 80) f.on = false; }
    }
  }
  void draw(Canvas& ctx) {
    for (auto& f : fl) if (f.on) Gfx::flyingCrane(ctx, f.x, f.y, f.h, f.ph, false, 0.85f);
    c[1].draw(ctx); c[0].draw(ctx);
  }
};

/* ---------- title (the game starts here) ---------- */
struct Title : State {
  float t = 0;
  Menu menu;
  Meadow meadow;
  Title() {
    menu.items = {{fixed("DANCE TOGETHER"), [] { setup.mode = DUET; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("DANCE-OFF"), [] { setup.mode = DUEL; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("ECHO"), [] { setup.mode = ECHO; Main::setState("setup"); }, nullptr, nullptr},
                  {fixed("HOW TO PLAY"), [] { Main::setState("howto"); }, nullptr, nullptr},
                  {fixed("OPTIONS"), [] { Main::setState("options"); }, nullptr, nullptr},
                  {fixed("RECORDS"), [] { Main::setState("records"); }, nullptr, nullptr},
                  {fixed("QUIT"), [] { Main::quit(); }, nullptr, nullptr}};
    menu.y = 258; menu.w = 400; menu.h = 50; menu.gap = 6;
    meadow.init(250, 1030);
  }
  void enter(const Arg&) override {
    if (A::song() != "title") A::playSong("title", 1.5f, true);
    Main::setCursor(true);
  }
  void input(double) override { menuInput(menu); }
  void update(double dt) override {
    t += (float)dt;
    Gfx::sceneryUpdate(5, (float)dt);
    meadow.update((float)dt, true);
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, 5, t);
    meadow.draw(ctx);
    // a soft shade behind the menu
    ctx.fillStyle(radial(W / 2, 430, 20, W / 2, 430, 330).stop(0, "rgba(14,18,32,0.42)").stop(0.7, "rgba(14,18,32,0.25)").stop(1, "rgba(14,18,32,0)"));
    ctx.save(); ctx.translate(W / 2, 430); ctx.scale(1, 0.62f); ctx.translate(-W / 2, -430); ctx.fillRect(W / 2 - 340, 0, 680, 860); ctx.restore();
    // the name of the game
    float a = std::min(1.f, t / 1.2f);
    ctx.save(); ctx.globalAlpha(a);
    title(ctx, "Crane Dance", W / 2, 128, 110, "#fffaf0");
    text(ctx, "a dance for two", W / 2, 206, 26, "#fff2dc", Align::Center, 700);
    ctx.restore();
    menuDraw(ctx, menu, t);
    text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 14, 14, "#f4ead8", Align::Right, 600);
  }
};

/* ---------- choosing a dance: players, stage, level ---------- */
struct SetupScreen : State {
  float t = 0;
  int row = 0;
  void enter(const Arg&) override {
    t = 0; row = 0;
    if (setup.mode == DUEL) setup.players = 2;
    Main::setCursor(true);
    if (A::song() != "title") A::playSong("title", 1.5f, true);
  }
  int rows() const { return 5; }  // players, stage, level/memory, start, back
  bool rowOn(int r) const { return !(r == 0 && setup.mode == DUEL); }
  void change(int r, int d) {
    if (r == 0) { setup.players = setup.players == 1 ? 2 : 1; A::sfx("move"); }
    if (r == 1) { setup.stage = (setup.stage + d + STAGE_COUNT) % STAGE_COUNT; A::sfx("move"); }
    if (r == 2) {
      if (setup.mode == ECHO) setup.easyEcho = !setup.easyEcho;
      else setup.level = (setup.level + d + 3) % 3;
      A::sfx("move");
    }
  }
  void go() {
    A::sfx("ok");
    A::stopMusic(0.8f);
    Store::set("lastStage", (double)setup.stage);
    Main::setState(setup.mode == ECHO ? "echo" : "dance");
  }
  float rowY(int r) const { static const float Y[5] = {214, 330, 470, 560, 620}; return Y[r]; }
  void input(double) override {
    if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; }
    int n = rows();
    if (I::hit("up")) { do row = (row + n - 1) % n; while (!rowOn(row)); A::sfx("move", 0.8f); }
    if (I::hit("down")) { do row = (row + 1) % n; while (!rowOn(row)); A::sfx("move", 0.8f); }
    if (I::hit("left")) change(row, -1);
    if (I::hit("right")) change(row, 1);
    // mouse: rows, arrows on the stage picture, the buttons
    int hi = -1;
    for (int r = 0; r < n; r++) if (rowOn(r) && I::mouse.y > rowY(r) - 30 && I::mouse.y < rowY(r) + (r == 1 ? 90 : 30) && std::fabs(I::mouse.x - W / 2) < 360) hi = r;
    if (I::mouse.moved && hi >= 0) row = hi;
    if (I::mouse.clicked && hi >= 0) {
      if (hi == 3) go();
      else if (hi == 4) { A::sfx("back"); Main::setState("title"); }
      else change(hi, I::mouse.x < W / 2 - 120 ? -1 : 1);
      return;
    }
    if (I::hit("confirm")) {
      if (row == 3) go();
      else if (row == 4) { A::sfx("back"); Main::setState("title"); }
      else { row = 3; A::sfx("move"); }
    }
  }
  void update(double dt) override { t += (float)dt; Gfx::sceneryUpdate(setup.stage, (float)dt); }
  void choice(Canvas& ctx, int r, const std::string& label, const std::string& value, const std::string& hint) {
    float y = rowY(r);
    bool sel = row == r;
    if (sel) {
      ctx.fillStyle(rgba(255, 236, 200, 0.22f + 0.06f * std::sin(t * 4)));
      ctx.beginPath(); ctx.roundRect(W / 2 - 360, y - 30, 720, 60, 30); ctx.fill();
    }
    text(ctx, label, W / 2 - 330, y, 22, "#f4ead8", Align::Left, 700);
    text(ctx, std::string("◀  ") + value + "  ▶", W / 2 + 70, y, 30, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
    if (!hint.empty()) text(ctx, hint, W / 2 + 70, y + 32, 17, "#e6dccb", Align::Center, 600);
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, setup.stage, t);
    ctx.fillStyle("rgba(10,14,26,0.25)"); ctx.fillRect(0, 0, W, H);
    static const char* MODE[3] = {"Dance together", "Dance-off", "Echo"};
    static const char* WHAT[3] = {"Both cranes dance the same steps. Dance in time together to fill the harmony.",
                                  "Two bars for one crane, then the same two bars for the other. Who dances finer?",
                                  "Repeat all steps of the chain in time and add one. A slip gives the other a feather."};
    title(ctx, MODE[setup.mode], W / 2, 78, 70);
    text(ctx, WHAT[setup.mode], W / 2, 134, 21, "#fff2dc", Align::Center, 700);
    if (rowOn(0)) choice(ctx, 0, "PLAYERS", setup.players == 1 ? "1 player" : "2 players", setup.players == 1 ? "the Old Crane dances with you" : "");
    // the stage: its painting and name
    {
      float y = rowY(1);
      bool sel = row == 1;
      if (sel) { ctx.fillStyle(rgba(255, 236, 200, 0.22f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 360, y - 52, 720, 150, 30); ctx.fill(); }
      text(ctx, "STAGE", W / 2 - 330, y, 22, "#f4ead8", Align::Left, 700);
      title(ctx, std::string(STAGES[setup.stage].name), W / 2 + 70, y - 8, 50);
      text(ctx, std::string("◀  ") + STAGES[setup.stage].place + "  ▶", W / 2 + 70, y + 40, 22, sel ? "#ffffff" : "#efe6d4", Align::Center, 700);
      for (int i = 0; i < STAGE_COUNT; i++) {
        float x = W / 2 + 70 + (i - 2) * 26;
        ctx.fillStyle(i == setup.stage ? "#fff4dc" : "rgba(255,255,255,0.35)");
        ctx.beginPath(); ctx.arc(x, y + 76, i == setup.stage ? 6 : 4, 0, U::TAU); ctx.fill();
      }
    }
    if (setup.mode == ECHO) choice(ctx, 2, "MEMORY", setup.easyEcho ? "With hints" : "From memory", setup.easyEcho ? "the steps of the chain are shown faintly" : "the chain is hidden – remember it");
    else {
      static const char* LH[3] = {"few steps, generous timing", "a step on most beats", "more steps, some between the beats"};
      choice(ctx, 2, "LEVEL", LEVEL_NAME[setup.level], LH[setup.level]);
    }
    for (int r = 3; r < 5; r++) {
      float y = rowY(r);
      bool sel = row == r;
      if (sel) { ctx.fillStyle(rgba(255, 236, 200, 0.3f + 0.08f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 200, y - 26, 400, 52, 26); ctx.fill(); }
      text(ctx, r == 3 ? "START" : "BACK", W / 2, y, r == 3 ? 32 : 24, sel ? "#ffffff" : "#efe6d4", Align::Center, 800);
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
      {[] { return "SOUNDS  ◀ " + pct(A::sfxVol) + " ▶"; }, nullptr, [](int d) { A::setSfxVol(U::clamp(std::round(A::sfxVol * 10 + d) / 10, 0, 1)); A::craneCall(0.8f); }, nullptr},
      {[] { static const char* S[3] = {"slow", "normal", "fast"}; return std::string("STEP SPEED  ◀ ") + S[(int)U::clamp((float)Store::getNum("noteSpeed", 1), 0, 2)] + " ▶"; }, nullptr,
       [](int d) { Store::set("noteSpeed", (double)U::clamp((float)Store::getNum("noteSpeed", 1) + d, 0, 2)); A::sfx("move"); }, nullptr},
      {[] { int v = (int)Store::getNum("timing", 0); return std::string("TIMING  ◀ ") + (v > 0 ? "+" : "") + std::to_string(v) + " ms ▶"; }, nullptr,
       [](int d) { Store::set("timing", (double)U::clamp((float)Store::getNum("timing", 0) + d * 10, -200, 200)); A::sfx("move"); }, nullptr},
      {[] { return "NAMES  " + pairName(); }, [] { Main::setState("names"); }, nullptr, nullptr},
      {[] { int v = (int)Store::getNum("renderScale", 0); return std::string("SHARPNESS  ◀ ") + (v <= 0 ? "auto" : v == 1 ? "720p" : "1440p") + " ▶"; }, nullptr,
       [](int d) { int v = (int)Store::getNum("renderScale", 0); v = (v + d + 3) % 3; Store::set("renderScale", (double)v); A::sfx("move"); }, nullptr},
      {fixed("FULL SCREEN ON / OFF"), [] { Main::toggleFullscreen(); }, nullptr, nullptr},
      {fixed("BACK"), [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 168; menu.w = 620; menu.h = 52; menu.gap = 6;
  }
  void enter(const Arg&) override { t = 0; menu.sel = 0; Main::setCursor(true); }
  void input(double) override { if (I::hit("back")) { A::sfx("back"); Main::setState("title"); return; } menuInput(menu); }
  void update(double dt) override { t += (float)dt; Gfx::sceneryUpdate(5, (float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, 5, t + 20);
    ctx.fillStyle("rgba(10,14,26,0.35)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "Options", W / 2, 92, 72);
    menuDraw(ctx, menu, t);
    text(ctx, "TIMING: if your steps feel late, raise it; if they feel early, lower it.", W / 2, 650, 19, "#f4ead8", Align::Center, 700);
    text(ctx, "Left / right changes a value · Esc goes back", W / 2, 682, 19, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- how to play ---------- */
struct HowTo : State {
  float t = 0;
  Crane demo[4];
  float next = 0;
  void enter(const Arg&) override {
    t = 0; next = 0.4f;
    for (int i = 0; i < 4; i++) { demo[i].reset(); demo[i].player = i % 2; demo[i].x = 220 + i * 280; demo[i].y = 410; demo[i].h = 170; }
    Main::setCursor(true);
  }
  void input(double) override {
    // the gamepad's face buttons dance here, so only Start / Select (or Esc, Enter, a click) leave
    if (t > 0.3f && (I::keyHit({"Escape", "Backspace", "Enter", "NumpadEnter"}) || I::pad.pressed.count(9) || I::pad.pressed.count(8) || I::mouse.clicked)) { A::sfx("back"); Main::setState("title"); }
    // try the steps here
    for (auto& s : I::steps) { demo[s.move].dance(s.move); }
  }
  void update(double dt) override {
    t += (float)dt;
    Gfx::sceneryUpdate(0, (float)dt);
    for (auto& d : demo) d.update((float)dt);
    next -= (float)dt;
    if (next <= 0) { static int k = 0; demo[k % 4].dance(k % 4); k++; next = 1.1f; }
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, 0, t + 10);
    ctx.fillStyle("rgba(10,14,26,0.42)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "How to dance", W / 2, 56, 62);
    static const char* KEYS[4] = {"W  ·  ↑  ·  Y", "S  ·  ↓  ·  A", "A  ·  ←  ·  X", "D  ·  →  ·  B"};
    for (int i = 0; i < 4; i++) {
      float x = 220 + i * 280;
      demo[i].draw(ctx);
      Gfx::stepIcon(ctx, x, 140, 30, i);
      text(ctx, MOVE_NAME[i], x, 190, 26, "#ffffff", Align::Center, 800);
      text(ctx, KEYS[i], x, 444, 20, "#ffe08c", Align::Center, 800);
    }
    panel(ctx, 60, 476, W - 120, 210, 0.6f);
    float y = 506;
    y = wrap(ctx, "Steps glide in from the sides. Dance each step when it reaches the ring in the middle, in time with the music. Player 1 dances with W A S D, player 2 with the arrow keys – or each with a gamepad (D-pad, stick or the four face buttons; a single gamepad belongs to player 2).", 90, y, W - 180, 28, 20, "#ffffff");
    y = wrap(ctx, "Dance together: both dance the same steps, and steps danced together fill the harmony – when it is full, the cranes call in unison. Dance-off: each crane dances two bars, then the other the same two bars. Echo: dance the whole chain from memory, one step per beat, and add a step of your own.", 90, y + 6, W - 180, 28, 20, "#f4ead8");
    text(ctx, "Try the steps now! · Esc or Start: back · in the dance: Esc / P / Start pause · F: full screen · M: sound off", W / 2, 702, 17, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- records ---------- */
struct Records : State {
  float t = 0;
  int stage = 0;
  void enter(const Arg&) override { t = 0; stage = (int)Store::getNum("lastStage", 0); Main::setCursor(true); }
  void input(double) override {
    if (I::hit("left")) { stage = (stage + STAGE_COUNT - 1) % STAGE_COUNT; A::sfx("move"); }
    if (I::hit("right")) { stage = (stage + 1) % STAGE_COUNT; A::sfx("move"); }
    if (I::mouse.clicked && I::mouse.y < 200) { stage = (stage + (I::mouse.x < W / 2 ? STAGE_COUNT - 1 : 1)) % STAGE_COUNT; A::sfx("move"); }
    else if (t > 0.3f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked)) { A::sfx("back"); Main::setState("title"); }
  }
  void update(double dt) override { t += (float)dt; Gfx::sceneryUpdate(stage, (float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, stage, t);
    ctx.fillStyle("rgba(10,14,26,0.38)"); ctx.fillRect(0, 0, W, H);
    title(ctx, "Records", W / 2, 60, 64);
    panel(ctx, 70, 110, W - 140, 590, 0.55f);
    title(ctx, std::string("◀  ") + STAGES[stage].name + "  ▶", W / 2, 154, 42);
    text(ctx, "the best duets", W / 2, 192, 19, "#f4ead8", Align::Center, 700);
    std::istringstream in(Store::getStr("best" + std::to_string(stage + 1), ""));
    std::string l;
    int i = 0;
    while (std::getline(in, l) && i < 5) {
      std::vector<std::string> f; std::string s; std::istringstream ls(l);
      while (std::getline(ls, s, '|')) f.push_back(s);
      if (f.size() < 5) continue;
      float y = 232 + i * 40.f;
      int lv = std::atoi(f[2].c_str()), fe = std::atoi(f[3].c_str());
      text(ctx, std::to_string(i + 1) + ".", 150, y, 24, "#ffe08c", Align::Left, 800);
      text(ctx, f[0], 200, y, 24, "#ffffff", Align::Left, 800);
      text(ctx, LEVEL_NAME[std::max(0, std::min(2, lv))], 760, y, 20, "#f4ead8", Align::Center, 700);
      text(ctx, std::to_string(fe) + (fe == 1 ? " feather" : " feathers"), 900, y, 20, "#f4ead8", Align::Center, 700);
      text(ctx, U::fmt(std::atof(f[1].c_str())), W - 150, y, 26, "#ffffff", Align::Right, 800);
      i++;
    }
    if (i == 0) text(ctx, "No duet danced here yet.", W / 2, 290, 22, "#e6dccb", Align::Center, 700);
    // the dance-offs and the echo
    text(ctx, "dance-offs", W / 2 - 260, 470, 19, "#f4ead8", Align::Center, 700);
    std::istringstream dl(Store::getStr("duels", ""));
    int j = 0;
    while (std::getline(dl, l) && j < 4) {
      std::vector<std::string> f; std::string s; std::istringstream ls(l);
      while (std::getline(ls, s, '|')) f.push_back(s);
      if (f.size() < 4) continue;
      text(ctx, f[0] + "  " + f[2] + " : " + f[3] + "  " + f[1], W / 2 - 260, 508 + j * 34.f, 22, "#ffffff", Align::Center, 800);
      j++;
    }
    if (!j) text(ctx, "none yet", W / 2 - 260, 508, 20, "#e6dccb", Align::Center, 700);
    text(ctx, "longest echo chain", W / 2 + 260, 470, 19, "#f4ead8", Align::Center, 700);
    int eb = (int)Store::getNum("echoBest", 0);
    if (eb) {
      std::string by = Store::getStr("echoBestBy", "");
      by = by.substr(0, by.find('|'));
      text(ctx, std::to_string(eb) + " steps", W / 2 + 260, 512, 34, "#ffffff", Align::Center, 800);
      text(ctx, by, W / 2 + 260, 552, 20, "#f4ead8", Align::Center, 700);
    } else text(ctx, "none yet", W / 2 + 260, 508, 20, "#e6dccb", Align::Center, 700);
    text(ctx, "Left / right: other stage · any button: back", W / 2, 676, 18, "#e6dccb", Align::Center, 600);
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
  void update(double dt) override { t += (float)dt; Gfx::sceneryUpdate(5, (float)dt); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, 5, t + 30);
    ctx.fillStyle("rgba(10,14,26,0.45)"); ctx.fillRect(0, 0, W, H);
    title(ctx, who ? "The second dancer" : "The first dancer", W / 2, 80, 60);
    Rgb pc = PLAYER_COL[who]; char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", pc.r, pc.g, pc.b);
    text(ctx, who ? "dances with the arrow keys" : "dances with W A S D", W / 2, 132, 22, col, Align::Center, 800);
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
}  // namespace CD
