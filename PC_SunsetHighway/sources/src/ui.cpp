// SUNSET HIGHWAY (native): screens – title, radio, race HUD, route map, goal scenes, highscores, name entry
// (counterpart of ui.js). The pictures are drawn into the 640 x 360 frame buffer and blown up without smoothing;
// all text is drawn at 1280 x 720 on top, as in the browser.
#include <SDL3/SDL.h>
#include <algorithm>
#include <ctime>
#include <map>
#include <memory>
#include <sstream>
#include "audio.h"
#include "gfx.h"
#include "input.h"
#include "race.h"
#include "states.h"
#include "store.h"

namespace A = Audio;
namespace I = Input;
using Gfx::LH;
using Gfx::LW;
static const float W = U::W, H = U::H, TAU = U::TAU;

std::map<std::string, std::unique_ptr<State>>& stateMap();

namespace {
/* ---------- low resolution frame buffer for the retro look ---------- */
Img buf;
Canvas bg;
Canvas& bgBegin() {
  if (!buf.ok()) { buf.img.create(LW, LH, BL_FORMAT_PRGB32); buf.w = LW; buf.h = LH; }
  bg.begin(buf.img, 1.0);
  return bg;
}
void blit(Canvas& ctx) {
  bg.end();
  ctx.c.save();
  ctx.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
  ctx.c.set_comp_op(BL_COMP_OP_SRC_COPY);
  ctx.c.blit_image(BLRect(0, 0, W, H), buf.img);
  ctx.c.restore();
}

enum Font { FONT, BODY };
void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center, Font font = FONT, bool shadow = true) {
  ctx.font(500, size, font == FONT ? Family::PressStart : Family::Rajdhani);
  ctx.textAlign(align);
  ctx.textBaseline(Baseline::Middle);
  if (shadow) { ctx.fillStyle(BLRgba32(0, 0, 0, 179)); ctx.fillText(s, x + size / 8 + 1, y + size / 8 + 1); }
  ctx.fillStyle(color);
  ctx.fillText(s, x, y);
}
void panel(Canvas& ctx, float x, float y, float w, float h, float alpha = 0.7f) {
  ctx.fillStyle(rgba(20, 8, 40, alpha)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 8); ctx.fill();
  ctx.strokeStyle(BLRgba32(255, 120, 200, 128)); ctx.lineWidth(2); ctx.stroke();
}
bool inRect(const I::Mouse& m, float x, float y, float w, float h) { return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }
bool anyPressed() { return !I::pressed.empty() || I::mouse.clicked || !I::pad.pressed.empty(); }
double nowS() { return SDL_GetTicks() / 1000.0; }

/* ---------- attract backdrop: the title picture, slowly breathing ---------- */
struct Attract {
  float t = 0;
  void draw(Canvas& ctx, float dt, float dark = 0) {
    t += dt;
    Canvas& g = bgBegin();
    if (const Img* pic = Gfx::B("title")) {
      float z = 1.03f + 0.015f * std::sin(t * 0.3f);
      g.save(); g.translate(LW / 2, LH / 2); g.scale(z, z); g.drawImage(*pic, -LW / 2, -LH / 2, LW, LH); g.restore();
    }
    if (dark > 0) { g.fillStyle(rgba(10, 0, 20, dark)); g.fillRect(0, 0, LW, LH); }
    blit(ctx);
  }
} attract;

/* ---------- menus ---------- */
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int, bool)> adjust;
};
struct Menu {
  std::vector<Item> items;
  int sel = 0;
  float x, y, w, h, gap;
};
Item act(const std::string& l, std::function<void()> a) { return {[l] { return l; }, std::move(a), nullptr}; }
int menuIndexAt(const Menu& m) {
  for (int i = 0; i < (int)m.items.size(); i++) if (inRect(I::mouse, m.x - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) return i;
  return -1;
}
void menuInput(Menu& m) {
  int n = (int)m.items.size();
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("menuMove"); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("menuMove"); }
  int hi = menuIndexAt(m);
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("menuMove"); }
  Item& it = m.items[m.sel];
  if (it.adjust) { if (I::hit("left")) it.adjust(-1, false); if (I::hit("right")) it.adjust(1, false); }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) {
    if (it.action) { A::sfx("menuOk"); it.action(); }
    else if (it.adjust) it.adjust(1, true);
  }
}
void menuDraw(Canvas& ctx, const Menu& m, float t) {
  for (int i = 0; i < (int)m.items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    std::string label = m.items[i].label();
    if (sel) { ctx.fillStyle(rgba(255, 60, 160, 0.35f + 0.1f * std::sin(t * 6))); ctx.fillRect(m.x - m.w / 2, y, m.w, m.h); }
    txt(ctx, (sel ? "\u25BA " : "") + label + (sel ? " \u25C4" : ""), m.x, y + m.h / 2 + 2, sel ? 20 : 18, sel ? "#ffffff" : "#ffd0f0");
  }
}

void drawLogo(Canvas& ctx, float t, float y) {
  const Img* L = Gfx::B("logo");
  if (!L) return;
  float w = 700 * (1 + 0.01f * std::sin(t * 2)), h = w * L->h / L->w;
  ctx.save(); ctx.smoothing(false); ctx.drawImage(*L, W / 2 - w / 2, y + 40 - h / 2, w, h); ctx.restore();
}

/* ---------- highscores ---------- */
struct HSE { std::string name; long long score; int stage; std::string date; };
std::vector<HSE> defaultHS() {
  const std::pair<const char*, long long> D[10] = {{"CRUISER", 600000}, {"SUNNY", 520000}, {"TURBO", 450000}, {"CHERRY", 380000}, {"PALMS", 300000},
                                                   {"NEON", 230000}, {"BREEZE", 170000}, {"MIRAGE", 120000}, {"COAST", 80000}, {"ROOKIE", 40000}};
  std::vector<HSE> l;
  for (int i = 0; i < 10; i++) l.push_back({D[i].first, D[i].second, i < 2 ? 5 : i < 5 ? 4 : i < 8 ? 3 : 2, ""});
  return l;
}
// stored as one entry per line: name, score, stage, date separated by tabs
std::vector<HSE> hsList() {
  std::string s = Store::getStr("scores", "");
  std::vector<HSE> l;
  std::istringstream in(s);
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream f(line);
    HSE e; std::string sc, st;
    if (std::getline(f, e.name, '\t') && std::getline(f, sc, '\t') && std::getline(f, st, '\t')) {
      std::getline(f, e.date, '\t');
      e.score = std::atoll(sc.c_str()); e.stage = std::atoi(st.c_str());
      l.push_back(e);
    }
  }
  return l.empty() ? defaultHS() : l;
}
int hsRank(long long score) {
  if (score <= 0) return -1;
  auto l = hsList();
  int i = 0;
  while (i < (int)l.size() && l[i].score >= score) i++;
  return i < 10 ? i : -1;
}
int hsAdd(const std::string& name, long long score, int stage) {
  auto l = hsList();
  char date[16];
  std::time_t now = std::time(nullptr);
  std::strftime(date, sizeof date, "%Y-%m-%d", std::localtime(&now));
  HSE e{name, score, stage, date};
  // as the browser's stable sort: the new entry goes behind equal scores
  int at = 0;
  while (at < (int)l.size() && l[at].score >= score) at++;
  l.insert(l.begin() + at, e);
  if (l.size() > 10) l.resize(10);
  std::string out;
  for (auto& x : l) out += x.name + "\t" + std::to_string(x.score) + "\t" + std::to_string(x.stage) + "\t" + x.date + "\n";
  Store::set("scores", out);
  return at < 10 ? at : -1;
}

/* ---------- title ---------- */
struct Title : State {
  float t = 0, idle = 0;
  Menu menu;
  Title() {
    menu = {{act("START", [] { Main::setState("radio"); }), act("HIGHSCORES", [] { Main::setState("highscores"); }),
             act("OPTIONS", [] { StateArg a; a.back = "title"; Main::setState("options", a); }), act("CONTROLS", [] { Main::setState("controls"); }),
             act("QUIT", [] { Main::quit(); })},
            0, W / 2, 388, 460, 44, 8};
  }
  void enter(const StateArg&) override { t = 0; idle = 0; A::playSong("avenue"); A::engineOn(false); Main::setCursor(true); }
  void input(float) override {
    if (!I::pressed.empty() || I::mouse.moved || !I::pad.pressed.empty() || !I::pad.dir.empty()) idle = 0;
    menuInput(menu);
  }
  void update(float dt) override { t += dt; idle += dt; if (idle > 30) { StateArg a; a.attract = true; Main::setState("highscores", a); } }
  void draw(Canvas& ctx) override {
    attract.draw(ctx, 1.f / 60, 0.15f);
    Grad gr = linear(0, 368, 0, 660);
    gr.stop(0, BLRgba32(20, 0, 30, 0)).stop(0.3, BLRgba32(20, 0, 30, 140)).stop(1, BLRgba32(20, 0, 30, 140));
    ctx.fillStyle(gr); ctx.fillRect(W / 2 - 300, 368, 600, 292);
    drawLogo(ctx, t, 120);
    menuDraw(ctx, menu, t);
    txt(ctx, "An homage to the 1986 arcade classic Out Run. All graphics, music and code are original.", W / 2, H - 30, 18, "#ffd0f0", Align::Center, BODY);
    txt(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 10, 13, "#ffd0f0", Align::Right, BODY);
  }
};

/* ---------- options ---------- */
std::string pct(float v) {
  int n = (int)std::lround(v * 10);
  std::string s;
  for (int i = 0; i < 10; i++) s += i < n ? "\u25A0" : "\u25A1";
  return s;
}
void drawRaceScene(Canvas& ctx);
static bool optionsFromRace = false;
struct Options : State {
  float t = 0;
  std::string back = "title";
  Menu menu;
  Options() {
    auto vol = [](float cur, int d, bool wrap) { float v = std::round((cur + d * 0.1f) * 10) / 10; if (wrap && v > 1.001f) v = 0; return U::clamp(v, 0, 1); };
    menu = {{
      {[] { return "MUSIC " + pct(A::musicVol); }, nullptr, [vol](int d, bool w) { A::setMusicVol(vol(A::musicVol, d, w)); A::sfx("menuMove"); }},
      {[] { return "SOUND " + pct(A::sfxVol); }, nullptr, [vol](int d, bool w) { A::setSfxVol(vol(A::sfxVol, d, w)); A::sfx("beep"); }},
      {[] { return std::string("VOICES ") + (A::voiceOn ? "ON" : "OFF"); }, nullptr, [](int, bool) { A::setVoice(!A::voiceOn); A::sfx("menuMove"); }},
      {[] { return std::string("GEARBOX ") + (Main::autoGear ? "AUTO" : "MANUAL"); }, nullptr,
       [](int, bool) { Main::autoGear = !Main::autoGear; Store::setBool("autoGear", Main::autoGear); A::sfx("shift"); }},
      {[] { return std::string("SCANLINES ") + (Main::scanlines ? "ON" : "OFF"); }, nullptr,
       [](int, bool) { Main::scanlines = !Main::scanlines; Store::setBool("scanlines", Main::scanlines); A::sfx("menuMove"); }},
      act("", [] { Main::toggleFullscreen(); }),
      act("BACK", [this] { leave(); }),
    }, 0, W / 2, 196, 640, 42, 8};
    menu.items[5].label = [] { return std::string("FULLSCREEN ") + (Main::isFullscreen() ? "ON" : "OFF"); };
  }
  void enter(const StateArg& a) override { t = 0; back = a.back.empty() ? "title" : a.back; menu.sel = 0; optionsFromRace = back == "race"; }
  void leave() {
    if (back == "race") { StateArg a; a.resume = true; Main::setState("race", a); }
    else Main::setState(back);
  }
  void input(float) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    menuInput(menu);
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    if (back == "race") { drawRaceScene(ctx); ctx.fillStyle(BLRgba32(20, 0, 30, 191)); ctx.fillRect(0, 0, W, H); }
    else attract.draw(ctx, 1.f / 60, 0.45f);
    txt(ctx, "OPTIONS", W / 2, 140, 36, "#ffe060");
    menuDraw(ctx, menu, t);
    txt(ctx, "\u25C4 \u25BA to change \u00B7 F fullscreen \u00B7 M mute", W / 2, H - 50, 22, "#ffd0f0", Align::Center, BODY);
  }
};

/* ---------- controls ---------- */
struct Controls : State {
  float t = 0;
  void enter(const StateArg&) override { t = 0; }
  void input(float) override { if (I::hit("back") || I::hit("confirm") || I::mouse.clicked) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    attract.draw(ctx, 1.f / 60, 0.45f);
    txt(ctx, "CONTROLS", W / 2, 70, 34, "#ffe060");
    using Rows = std::vector<std::pair<const char*, const char*>>;
    const std::pair<const char*, Rows> cols[3] = {
      {"KEYBOARD", {{"Steer", "\u2190 \u2192 / A D"}, {"Accelerate", "\u2191 / W / Space"}, {"Brake", "\u2193 / S / K"}, {"Gear low/high", "Shift / X / G"},
                    {"Radio", "R"}, {"Pause", "P / Esc"}, {"Fullscreen \u00B7 Mute", "F \u00B7 M"}}},
      {"MOUSE", {{"Steer", "Pointer left / right"}, {"Accelerate", "Left button"}, {"Brake", "Right button"}, {"Gear", "Wheel / middle button"}}},
      {"GAMEPAD", {{"Steer", "Left stick / D-pad"}, {"Accelerate", "A / RT"}, {"Brake", "B / LT"}, {"Gear", "X / Y / LB / RB"}, {"Radio", "Back / Select"}, {"Pause", "Start"}}},
    };
    for (int c = 0; c < 3; c++) {
      float x = 60 + c * 400;
      panel(ctx, x, 120, 380, 380);
      txt(ctx, cols[c].first, x + 190, 150, 16, "#80f0ff");
      for (size_t i = 0; i < cols[c].second.size(); i++) {
        txt(ctx, cols[c].second[i].first, x + 22, 192 + i * 44, 18, "#ffb0e0", Align::Left, BODY, false);
        txt(ctx, cols[c].second[i].second, x + 22, 214 + i * 44, 22, "#ffffff", Align::Left, BODY, false);
      }
    }
    panel(ctx, 60, 520, W - 120, 110);
    txt(ctx, "Reach each checkpoint before the time runs out. At every fork, keep left or right to choose", W / 2, 548, 20, "#ffffff", Align::Center, BODY, false);
    txt(ctx, "the next landscape \u2013 five different goals are waiting. LOW gear pulls hard, HIGH gear is fast.", W / 2, 576, 20, "#ffffff", Align::Center, BODY, false);
    txt(ctx, "Stay on the road: palm trees, rocks and signs are harder than they look.", W / 2, 604, 20, "#ffffff", Align::Center, BODY, false);
    if ((int)std::floor(t * 2) % 2 == 0) txt(ctx, "PRESS ANY BUTTON", W / 2, H - 40, 16, "#ffd0f0");
  }
};

/* ---------- highscores ---------- */
struct Highscores : State {
  float t = 0;
  int mark = -1;
  bool attractMode = false;
  void enter(const StateArg& a) override {
    t = 0; mark = a.mark; attractMode = a.attract;
    if (!attractMode) A::playSong("finale");
    A::engineOn(false); Main::setCursor(true);
  }
  void input(float) override {
    if (t > 0.4f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked || (attractMode && (!I::pressed.empty() || !I::pad.pressed.empty())))) {
      A::sfx("menuBack"); Main::setState("title");
    }
  }
  void update(float dt) override { t += dt; if (attractMode && t > 12) Main::setState("title"); }
  void draw(Canvas& ctx) override {
    attract.draw(ctx, 1.f / 60, 0.45f);
    txt(ctx, "BEST DRIVERS", W / 2, 70, 34, "#ffe060");
    panel(ctx, W / 2 - 400, 110, 800, 540, 0.78f);
    txt(ctx, "RANK", W / 2 - 340, 140, 14, "#80f0ff", Align::Left); txt(ctx, "NAME", W / 2 - 220, 140, 14, "#80f0ff", Align::Left);
    txt(ctx, "STAGE", W / 2 + 110, 140, 14, "#80f0ff"); txt(ctx, "SCORE", W / 2 + 360, 140, 14, "#80f0ff", Align::Right);
    auto l = hsList();
    for (int i = 0; i < (int)l.size(); i++) {
      float y = 186 + i * 45;
      bool hl = i == mark;
      if (hl) { ctx.fillStyle(rgba(255, 60, 160, 0.3f + 0.15f * std::sin(t * 6))); ctx.fillRect(W / 2 - 380, y - 20, 760, 40); }
      const char* col = hl ? "#fff7b0" : i < 3 ? "#ffd27a" : "#ffffff";
      txt(ctx, std::to_string(i + 1) + ".", W / 2 - 340, y, 16, col, Align::Left);
      txt(ctx, l[i].name, W / 2 - 220, y, 16, col, Align::Left);
      txt(ctx, l[i].stage >= 6 ? "GOAL" : std::to_string(l[i].stage), W / 2 + 110, y, 16, col);
      txt(ctx, U::fmt((double)l[i].score), W / 2 + 360, y, 16, col, Align::Right);
    }
    txt(ctx, "Scores are saved on this computer.", W / 2, H - 36, 20, "#ffd0f0", Align::Center, BODY);
  }
};

/* ---------- radio selection (like picking a tape before the drive) ---------- */
std::string fm(int i) { char b[16]; std::snprintf(b, sizeof b, "FM %.1f", 88.5 + i * 7.2); return b; }
struct Radio : State {
  float t = 0, knob = 0;
  int sel = 0;
  void enter(const StateArg&) override { t = 0; sel = (int)U::clamp((float)Store::getNum("station", 0), 0, 2); play(); Main::setCursor(true); }
  void play() { A::playSong(A::STATIONS[sel].first); A::sfx("tune"); Store::set("station", (double)sel); }
  void go() { A::sfx("menuOk"); R::newRace(); Main::setState("race"); }
  void input(float) override {
    int n = (int)A::STATIONS.size();
    if (I::hit("left")) { sel = (sel + n - 1) % n; knob -= 1; play(); }
    if (I::hit("right")) { sel = (sel + 1) % n; knob += 1; play(); }
    for (int i = 0; i < n; i++)
      if (I::mouse.clicked && inRect(I::mouse, 270 + i * 250, 96, 240, 110)) {
        if (sel == i) { go(); return; }
        knob += i - sel; sel = i; play();
        return;
      }
    if (I::hit("confirm") || I::hit("accel")) { go(); return; }
    if (I::hit("back")) Main::setState("title");
  }
  void update(float dt) override { t += dt; }
  // the radio in the dashboard picture: the stations above, the LCD of the radio shows the one that plays
  void draw(Canvas& ctx) override {
    Canvas& g = bgBegin();
    if (const Img* pic = Gfx::B("radio")) g.drawImage(*pic, 0, 0, LW, LH);
    blit(ctx);
    const float X = 548, Y = 540, WL = 328, HL = 52;
    ctx.save(); ctx.clipRect(X, Y, WL, HL);
    ctx.fillStyle(BLRgba32(10, 40, 10, 153)); ctx.fillRect(X, Y, WL, HL);
    txt(ctx, fm(sel), X + 10, Y + 16, 12, "#80ff90", Align::Left, FONT, false);
    txt(ctx, upper(A::STATIONS[sel].second), X + 10, Y + 38, 11, "#c8ffd0", Align::Left, FONT, false);
    for (int b = 0; b < 10; b++) {
      float h = 4 + std::fabs(std::sin(t * 8 + b * 1.3f)) * 30;
      ctx.fillStyle(BLRgba32(96, 255, 128, 217)); ctx.fillRect(X + WL - 118 + b * 11, Y + HL - 6 - h, 8, h);
    }
    ctx.restore();
    // station cards in the sky
    panel(ctx, 250, 40, 780, 190, 0.82f);
    txt(ctx, "SELECT MUSIC", W / 2, 72, 18, "#ffe060");
    for (int i = 0; i < (int)A::STATIONS.size(); i++) {
      float x = 270 + i * 250;
      bool s = i == sel;
      ctx.fillStyle(s ? BLRgba32(30, 90, 40, 242) : BLRgba32(20, 20, 30, 230)); ctx.fillRect(x, 96, 240, 110);
      ctx.strokeStyle(s ? "#60ff80" : "#4a4a5a"); ctx.lineWidth(3); ctx.strokeRect(x, 96, 240, 110);
      txt(ctx, fm(i), x + 120, 128, 14, s ? "#80ff90" : "#7a8a7a", Align::Center, FONT, false);
      txt(ctx, upper(A::STATIONS[i].second), x + 120, 170, 11, s ? "#ffffff" : "#9a9aaa", Align::Center, FONT, false);
    }
    // the tuning knob turns with the choice
    float kx = 704, ky = 648, a = knob * 0.8f + std::sin(t * 2) * 0.05f;
    ctx.strokeStyle("#202028"); ctx.lineWidth(4); ctx.beginPath(); ctx.moveTo(kx, ky);
    ctx.lineTo(kx + std::cos(a - U::PI / 2) * 16, ky + std::sin(a - U::PI / 2) * 16); ctx.stroke();
    txt(ctx, "\u25C4 \u25BA choose \u00B7 Accelerate / Enter / click again to start", W / 2, 260, 20, "#ffffff", Align::Center, BODY);
  }
};

/* ---------- race ---------- */
void drawHUD(Canvas& ctx);
std::pair<float, float> nodeXY(int r, int c, float x0, float y0, float sx, float sy) { return {x0 + r * sx, y0 + (c - r / 2.f) * sy}; }
void nextStation() {
  int n = (int)A::STATIONS.size(), i = ((int)Store::getNum("station", 0) + 1) % n;
  Store::set("station", (double)i);
  A::playSong(A::STATIONS[i].first); A::sfx("tune");
  R::say(U::pick(std::vector<std::string>{"NICE TUNE!", "I LOVE THIS ONE!", "CHANGE IT BACK!"}), 1);
}
struct Race : State {
  bool paused = false, over = false;
  Menu pauseMenu;
  Race() {
    pauseMenu = {{act("RESUME", [this] { paused = false; }), act("NEXT RADIO STATION", [] { nextStation(); }),
                  act("OPTIONS", [] { StateArg a; a.back = "race"; Main::setState("options", a); }),
                  act("QUIT TO TITLE", [this] { paused = false; Main::setState("title"); })},
                 0, W / 2, 290, 560, 44, 10};
  }
  void enter(const StateArg& a) override {
    if (a.resume) { paused = true; return; }
    paused = false; over = false;
    A::engineOn(true);
  }
  void pause() { if (!paused && R::phase == "race") { paused = true; pauseMenu.sel = 0; A::engineSet(0, 0, 0, 0, 0); } }
  void input(float) override {
    if (paused) {
      if (I::hit("pause") || I::hit("back")) { paused = false; return; }
      menuInput(pauseMenu);
      return;
    }
    if (I::hit("pause")) { pause(); return; }
    if (!Main::autoGear && R::phase == "race" && (I::hit("gear") || I::mouse.mclicked || I::mouse.wheel)) { R::gear = 1 - R::gear; A::sfx("shift"); }
    if (I::hit("radio")) nextStation();
  }
  void update(float dt) override {
    Main::setCursor(paused);
    if (paused) return;
    R::update(dt);
    if (!over && R::phase == "timeup" && R::phaseT > 3.2f) { over = true; Main::setState("gameover"); }
    if (!over && R::phase == "goal" && R::phaseT > 3) { over = true; Main::setState("goal"); }
  }
  void draw(Canvas& ctx) override {
    drawRaceScene(ctx);
    if (paused) {
      ctx.fillStyle(BLRgba32(20, 0, 30, 184)); ctx.fillRect(0, 0, W, H);
      txt(ctx, "PAUSE", W / 2, 210, 44, "#ffe060");
      menuDraw(ctx, pauseMenu, (float)nowS());
    }
  }
};
Race* raceState = nullptr;

void drawRaceScene(Canvas& ctx) { R::render(bgBegin()); blit(ctx); drawHUD(ctx); }

void drawMiniMap(Canvas& ctx, float x0, float y0) {
  ctx.save(); ctx.globalAlpha(0.85f);
  ctx.lineWidth(2); ctx.strokeStyle(BLRgba32(255, 255, 255, 77));
  for (int r = 0; r < 4; r++)
    for (int c = 0; c <= r; c++)
      for (int d : {0, 1}) {
        auto [x, y] = nodeXY(r, c, x0, y0 + 30, 34, 16);
        auto [x2, y2] = nodeXY(r + 1, c + d, x0, y0 + 30, 34, 16);
        ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x2, y2); ctx.stroke();
      }
  ctx.strokeStyle("#ffe060"); ctx.lineWidth(3);
  for (int r = 0; r + 1 < (int)R::route.size(); r++) {
    auto [x, y] = nodeXY(r, R::route[r], x0, y0 + 30, 34, 16);
    auto [x2, y2] = nodeXY(r + 1, R::route[r + 1], x0, y0 + 30, 34, 16);
    ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x2, y2); ctx.stroke();
  }
  for (int r = 0; r < 5; r++)
    for (int c = 0; c <= r; c++) {
      auto [x, y] = nodeXY(r, c, x0, y0 + 30, 34, 16);
      bool cur = r == R::row && c == R::col;
      bool onRoute = r < (int)R::route.size() && R::route[r] == c;
      ctx.fillStyle(cur ? ((int)std::floor(R::t * 4) % 2 ? "#ffe060" : "#ff3a8a") : onRoute ? "#ffe060" : "#5a4a7a");
      ctx.beginPath(); ctx.arc(x, y, cur ? 6 : 4, 0, TAU); ctx.fill();
    }
  ctx.restore();
}
void drawBigMap(Canvas& ctx, float x0, float y0) {
  ctx.strokeStyle(BLRgba32(255, 255, 255, 64)); ctx.lineWidth(4);
  for (int r = 0; r < 4; r++)
    for (int c = 0; c <= r; c++)
      for (int d : {0, 1}) {
        auto [x, y] = nodeXY(r, c, x0, y0, 200, 80);
        auto [x2, y2] = nodeXY(r + 1, c + d, x0, y0, 200, 80);
        ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x2, y2); ctx.stroke();
      }
  ctx.strokeStyle("#ffe060"); ctx.lineWidth(6);
  for (int r = 0; r + 1 < (int)R::route.size(); r++) {
    auto [x, y] = nodeXY(r, R::route[r], x0, y0, 200, 80);
    auto [x2, y2] = nodeXY(r + 1, R::route[r + 1], x0, y0, 200, 80);
    ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x2, y2); ctx.stroke();
  }
  for (int r = 0; r < 5; r++)
    for (int c = 0; c <= r; c++) {
      auto [x, y] = nodeXY(r, c, x0, y0, 200, 80);
      bool on = r < (int)R::route.size() && R::route[r] == c;
      ctx.fillStyle(on ? "#ffe060" : "#5a4a7a"); ctx.beginPath(); ctx.arc(x, y, 9, 0, TAU); ctx.fill();
      txt(ctx, R::NODES[r][c].name, x, y + 22, 18, on ? "#ffffff" : "#b8a8d8", Align::Center, BODY, false);
    }
}

void drawHUD(Canvas& ctx) {
  int sp = (int)std::lround((R::speed / R::MAXV) * 290);
  // time
  txt(ctx, "TIME", W / 2, 34, 16, "#ffe060");
  const char* tcol = R::time < 10 && (int)std::floor(R::t * 4) % 2 ? "#ff4a4a" : "#ffffff";
  txt(ctx, std::to_string((int)std::ceil(R::time)), W / 2, 76, 44, tcol);
  // score
  txt(ctx, "SCORE", 40, 34, 14, "#80f0ff", Align::Left);
  txt(ctx, U::fmt(R::score), 40, 62, 22, "#ffffff", Align::Left);
  // stage and route
  txt(ctx, "STAGE", W - 40, 34, 14, "#80f0ff", Align::Right);
  txt(ctx, std::to_string(R::row + 1), W - 40, 62, 22, "#ffffff", Align::Right);
  drawMiniMap(ctx, W - 180, 92);
  // speed
  txt(ctx, std::to_string(sp), W - 140, H - 52, 40, "#ffffff", Align::Right);
  txt(ctx, "km/h", W - 40, H - 46, 16, "#ffe060", Align::Right);
  ctx.fillStyle(R::gear ? "#ff3a8a" : "#3aa0ff"); ctx.beginPath(); ctx.roundRect(W - 300, H - 110, 110, 34, 6); ctx.fill();
  txt(ctx, R::gear ? "HIGH" : "LOW", W - 245, H - 92, 16, "#ffffff");
  // rev bar
  float rev = R::gear ? std::max(0.f, (R::speed / R::MAXV - 0.25f) / 0.75f) : R::speed / R::MAXV / 0.66f;
  for (int i = 0; i < 20; i++) {
    bool on = i / 20.f < rev;
    if (on) ctx.fillStyle(i > 15 ? "#ff3a3a" : i > 10 ? "#ffd040" : "#40ff80"); else ctx.fillStyle(BLRgba32(255, 255, 255, 38));
    ctx.fillRect(W - 300 + i * 13, H - 32, 10, 14);
  }
  // station
  std::string station = "radio off";
  for (auto& s : A::STATIONS) if (s.first == A::songName) station = s.second;
  txt(ctx, "\u266A " + station, 40, H - 30, 20, "#ffd0f0", Align::Left, BODY);
  // messages
  if (R::phase == "countdown") { int n = (int)std::ceil(3 - R::phaseT); txt(ctx, n > 0 ? std::to_string(n) : "GO!", W / 2, H / 2 - 40, 80, n > 0 ? "#ffe060" : "#60ff80"); }
  if (R::phase == "race" && R::phaseT < 1) txt(ctx, "GO!", W / 2, H / 2 - 40, 80, "#60ff80");
  if (R::msg) {
    float s = 1 + std::max(0.f, R::msg->t - 2.6f) * 2;
    txt(ctx, R::msg->text, W / 2, 180, 36 * s, "#ffe060");
    txt(ctx, R::msg->sub, W / 2, 230, 20, "#ffffff");
  }
  if (R::forkAt && !R::locked) {
    const R::Seg& s = R::findSeg(R::pos + 900);
    if (s.index > R::forkAt->start - 120 && s.index < R::forkAt->lock && (int)std::floor(R::t * 3) % 2)
      txt(ctx, "\u25C4 " + upper(R::forkAt->names[0]) + "     " + upper(R::forkAt->names[1]) + " \u25BA", W / 2, 140, 16, "#ffffff");
  }
  if (R::phase == "timeup") txt(ctx, "TIME UP", W / 2, H / 2 - 40, 60, "#ff4a4a");
  if (R::phase == "goal") txt(ctx, "GOAL!", W / 2, H / 2 - 60, 70, "#ffe060");
}

/* ---------- time up ---------- */
void afterGame(int stage) {
  int rank = R::cheated ? -1 : hsRank((long long)std::floor(R::score));
  G::lastStage = stage;
  if (rank >= 0) Main::setState("nameentry"); else Main::setState("highscores");
}
struct GameOver : State {
  float t = 0;
  void enter(const StateArg&) override {
    t = 0; A::engineOn(false); A::jingle("gameover");
    Main::later(0.6f, [] { A::line("gameover"); });
    Main::setCursor(true);
  }
  void input(float) override { if (t > 1.5f && (I::hit("confirm") || I::mouse.clicked || I::hit("back"))) afterGame(R::row + 1); }
  void update(float dt) override { t += dt; if (t > 9) afterGame(R::row + 1); }
  void draw(Canvas& ctx) override {
    R::render(bgBegin()); blit(ctx);
    ctx.fillStyle(rgba(20, 0, 30, std::min(0.8f, t))); ctx.fillRect(0, 0, W, H);
    txt(ctx, "GAME OVER", W / 2, 90, 50, "#ff4a8a");
    txt(ctx, "YOUR ROUTE", W / 2, 150, 16, "#80f0ff");
    drawBigMap(ctx, 240, 380);
    txt(ctx, "SCORE " + U::fmt(R::score), W / 2, H - 60, 24, "#ffe060");
  }
};

/* ---------- goal: five different endings ---------- */
const std::pair<const char*, const char*> ENDINGS[5] = {
  {"CAMPFIRE UNDER THE STARS", "They roast marshmallows in the desert night. One of them catches fire. Of course."},
  {"DANCING ON THE BOULEVARD", "Fireworks over the city \u2013 and a little dance on the bonnet of the car."},
  {"THE COW AND THE MOON", "Out on the farm, a very ambitious cow gives it a try. Nobody believes them later."},
  {"SNOWBALL SHOWDOWN", "At the summit lodge the drive ends in a snowball fight. The driver never had a chance."},
  {"PARADISE, MOSTLY", "They forgot the handbrake. The car is gone, but the sunset is beautiful."},
};
void monoText(Canvas& g, const std::string& s, float x, float y) {
  g.fillStyle("#fff"); g.font(700, 9, Family::Mono); g.textAlign(Align::Left); g.textBaseline(Baseline::Alphabetic); g.fillText(s, x, y);
}
// little cartoon finales, drawn in the low resolution buffer
void scene0(Canvas& g, int k, float t) {
  float cx = LW / 2, cy = LH - 30;
  auto car = [&](float x, float y) { g.save(); g.translate(x - cx, y - cy); R::drawCar(g, cx, cy, 0, 0, false); g.restore(); };
  auto P = [&](float x, float y, int who, const char* pose, float anim) { R::drawPerson(g, x, y, who, pose, anim); };
  if (k == 0) {
    car(160, cy);
    // campfire
    float fx = 400, fy = cy - 20;
    g.fillStyle("#5a3a1a"); g.fillRect(fx - 20, fy, 40, 6);
    const char* fc[3] = {"#ffe060", "#ff9a30", "#ff4a1a"};
    for (int i = 0; i < 6; i++) {
      g.fillStyle(fc[i % 3]);
      float h = 20 + std::sin(t * 12 + i) * 8;
      g.beginPath(); g.moveTo(fx - 14 + i * 5, fy); g.lineTo(fx - 12 + i * 5, fy - h); g.lineTo(fx - 8 + i * 5, fy); g.fill();
    }
    P(fx - 50, fy - 26, 0, "drive", 0); P(fx + 50, fy - 26, 1, "sit", 0);
    // marshmallow sticks, one is burning
    g.strokeStyle("#8a6a3a"); g.lineWidth(2);
    g.beginPath(); g.moveTo(fx - 38, fy - 18); g.lineTo(fx - 6, fy - 30); g.moveTo(fx + 38, fy - 18); g.lineTo(fx + 6, fy - 30); g.stroke();
    g.fillStyle("#fff"); g.fillRect(fx + 2, fy - 34, 6, 5);
    g.fillStyle(std::fmod(t, 2.f) < 1 ? "#ff6a1a" : "#ffe060"); g.fillRect(fx - 10, fy - 36 - std::sin(t * 20) * 2, 7, 7);
    if ((int)std::floor(t) % 4 < 2) monoText(g, "FIRE! FIRE!", fx - 70, fy - 60);
  } else if (k == 1) {
    const char* cols[4] = {"#ff4a8a", "#ffe060", "#40f0ff", "#60ff80"};
    for (int i = 0; i < 4; i++) {
      float ph = std::fmod(t * 0.7f + i * 0.27f, 1.f), x = 120 + i * 130, y = 140 - ph * 80;
      g.fillStyle(cols[i]);
      if (ph > 0.6f) for (int k2 = 0; k2 < 12; k2++) { float a = k2 * TAU / 12, r = (ph - 0.6f) * 120; g.fillRect(x + std::cos(a) * r, y + std::sin(a) * r, 2, 2); }
      else g.fillRect(x, y, 2, 4);
    }
    car(cx, cy);
    float hop = std::fabs(std::sin(t * 6)) * 8;
    P(cx - 24, cy - 92 - hop, 0, "cheer", std::sin(t * 6));
    P(cx + 24, cy - 92 - (8 - hop), 1, "cheer", -std::sin(t * 6));
  } else if (k == 2) {
    float mx = 470, my = 70;
    g.fillStyle("#fff8d0"); g.beginPath(); g.arc(mx, my, 30, 0, TAU); g.fill();
    float ph = std::fmod(t * 0.4f, 1.f), ax = 80 + ph * 520, ay = 200 - std::sin(ph * U::PI) * 190;
    if (const Img* cow = Gfx::B("cow")) { g.save(); g.translate(ax, ay); g.rotate(std::sin(t) * 0.2f); g.drawImage(*cow, -20, -14, 40, 28); g.restore(); }
    monoText(g, "MOOOOO!", ax - 20, ay - 18);
    car(150, cy);
    P(330, cy - 40, 0, "point", 0); P(370, cy - 40, 1, "cheer", 0);
  } else if (k == 3) {
    if (const Img* ch = Gfx::B("chalet")) g.drawImage(*ch, 420, 120, 140, 108);
    car(170, cy);
    float ph = std::fmod(t * 0.8f, 1.f);
    P(330, cy - 40, 0, (int)std::floor(t * 0.8f) % 2 ? "slapped" : "drive", 0);
    P(520, cy - 40, 1, ph < 0.3f ? "point" : "sit", 0);
    if (ph > 0.25f) {
      float x = 510 - (ph - 0.25f) * 240, y = cy - 50 - std::sin((ph - 0.25f) * 4) * 30;
      g.fillStyle("#fff"); g.beginPath(); g.arc(x, y, 5, 0, TAU); g.fill();
    }
    if (ph > 0.9f) { g.fillStyle("#fff"); for (int i = 0; i < 8; i++) g.fillRect(335 + std::cos((float)i) * 14, cy - 56 + std::sin((float)i) * 10, 3, 3); }
  } else {
    g.fillStyle("#3a6ac0"); g.fillRect(0, LH / 2 + 30, LW, 60);
    float ph = std::min(1.f, t * 0.15f);
    g.save(); g.translate(-ph * 220, ph * 50); g.globalAlpha(1 - ph * 0.7f); car(cx + 80, cy - 40); g.restore();
    g.globalAlpha(1);
    // inflatable ring with both of them
    float rx = 260 + std::sin(t) * 10, ry = LH / 2 + 60 + std::sin(t * 2) * 3;
    g.fillStyle("#ff4a8a"); g.beginPath(); g.ellipse(rx, ry, 50, 12, 0, 0, TAU); g.fill();
    g.fillStyle("#3a6ac0"); g.beginPath(); g.ellipse(rx, ry, 30, 6, 0, 0, TAU); g.fill();
    P(rx - 16, ry - 20, 0, "drive", 0); P(rx + 16, ry - 20, 1, "cheer", std::sin(t * 3));
    if ((int)std::floor(t) % 5 > 2) monoText(g, "THE HANDBRAKE!!", rx - 40, ry - 60);
  }
}
void scene(Canvas& g, int k, float t) { R::scene = k; scene0(g, k, t); R::scene = -1; }

struct Goal : State {
  float t = 0;
  long long bonus = 0, counted = 0;
  int col = 0;
  struct Conf { float x, y, vy, vx; const char* col; };
  std::vector<Conf> confetti;
  void enter(const StateArg&) override {
    t = 0; A::engineOn(false); A::jingle("goal");
    Main::later(0.4f, [] { A::line("congrats"); });
    Main::later(2.5f, [] { if (Main::state == "goal") A::playSong("finale"); });
    col = R::col;
    bonus = R::cheated ? 0 : (long long)std::floor(R::time) * 20000 + 100000; counted = 0;
    confetti.clear();
    Main::setCursor(true);
  }
  void input(float) override {
    if (t > 4 && (I::hit("confirm") || I::hit("accel") || I::mouse.clicked)) { R::score += bonus - counted; counted = bonus; afterGame(6); }
  }
  void update(float dt) override {
    t += dt;
    if (t > 2 && counted < bonus) {
      long long step = std::min(bonus - counted, std::max(5000LL, (long long)(bonus * dt)));
      counted += step; R::score += step;
      if (U::random() < 0.5f) A::sfx("tick");
    }
    static const char* C[4] = {"#ff4a8a", "#ffe060", "#40f0ff", "#60ff80"};
    if (U::random() < dt * 30) confetti.push_back({U::rand(0, LW), -5, U::rand(30, 70), U::rand(-20, 20), C[U::randi(0, 3)]});
    for (auto& c : confetti) { c.x += c.vx * dt; c.y += c.vy * dt; }
    confetti.erase(std::remove_if(confetti.begin(), confetti.end(), [](const Conf& c) { return c.y >= LH; }), confetti.end());
  }
  void draw(Canvas& ctx) override {
    const R::Node& n = R::NODES[4][col];
    float hz = LH / 2 + 30;
    Canvas& g = bgBegin();
    Gfx::drawSky(g, n.theme, n.tod, hz, t * 5, t);
    const Gfx::Theme& th = Gfx::THEMES.at(n.theme);
    g.fillStyle(th.ground[0]); g.fillRect(0, hz, LW, LH - hz);
    g.fillStyle(th.road[0]); g.fillRect(0, LH - 70, LW, 50);
    g.fillStyle(th.lane); for (int x = 0; x < LW; x += 60) g.fillRect(x, LH - 47, 30, 3);
    scene(g, col, t);
    if (n.tod) { g.comp(Comp::Multiply); g.fillStyle(n.tod == 2 ? "#6a6ab0" : "#ffd0b0"); g.fillRect(0, 0, LW, LH); g.comp(Comp::SourceOver); }
    for (auto& c : confetti) { g.fillStyle(c.col); g.fillRect(c.x, c.y, 3, 2); }
    blit(ctx);
    txt(ctx, "CONGRATULATIONS!", W / 2, 60, 36, "#ffe060");
    txt(ctx, "GOAL " + std::to_string(col + 1) + " \u00B7 " + upper(n.name), W / 2, 110, 18, "#ffffff");
    panel(ctx, 140, 140, W - 280, 150, 0.75f);
    txt(ctx, ENDINGS[col].first, W / 2, 170, 18, "#80f0ff");
    txt(ctx, ENDINGS[col].second, W / 2, 206, 22, "#ffffff", Align::Center, BODY, false);
    txt(ctx, "TIME BONUS " + U::fmt((double)counted), W / 2, 242, 18, "#ffe060");
    txt(ctx, "SCORE " + U::fmt(R::score), W / 2, 272, 18, "#ffffff");
    if (t > 4 && (int)std::floor(t * 2) % 2) txt(ctx, "PRESS ACCELERATE", W / 2, H - 24, 14, "#ffd0f0");
  }
};

/* ---------- name entry ---------- */
const char* KEYROWS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
// the name as a list of characters (a character may take more than one byte, such as Ä)
size_t cps(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
void popCp(std::string& s) { while (!s.empty()) { unsigned char c = (unsigned char)s.back(); s.pop_back(); if ((c & 0xC0) != 0x80) break; } }
struct NameEntry : State {
  float t = 0;
  std::string name;
  int sel = 0, rank = 0;
  struct Cell { std::string ch; float x, y, w, h; };
  void enter(const StateArg&) override {
    t = 0; name = Store::getStr("lastName", ""); sel = 0; rank = hsRank((long long)std::floor(R::score));
    A::playSong("finale"); Main::setCursor(true);
  }
  std::vector<Cell> cells() {
    std::vector<Cell> out;
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 10; c++) out.push_back({std::string(1, KEYROWS[r][c]), W / 2 - 330 + c * 66, 320.f + r * 62, 58, 52});
    out.push_back({"DEL", W / 2 - 330, 568, 190, 52}); out.push_back({"SAVE", W / 2 - 124, 568, 250, 52}); out.push_back({"SKIP", W / 2 + 142, 568, 190, 52});
    return out;
  }
  void press(const std::string& ch) {
    if (ch == "DEL") { popCp(name); A::sfx("menuBack"); }
    else if (ch == "SAVE") save();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (cps(name) < 10) { name += ch; A::sfx("menuMove"); }
  }
  void save() {
    std::string nm = name;
    while (!nm.empty() && nm.back() == ' ') nm.pop_back();
    while (!nm.empty() && nm.front() == ' ') nm.erase(nm.begin());
    if (nm.empty()) nm = "DRIVER";
    Store::set("lastName", nm);
    int p = hsAdd(nm, (long long)std::floor(R::score), G::lastStage ? G::lastStage : R::row + 1);
    A::sfx("menuOk");
    StateArg a; a.mark = p;
    Main::setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      std::string c = ch;
      if (c == "\xC3\xA4") c = "\xC3\x84"; else if (c == "\xC3\xB6") c = "\xC3\x96"; else if (c == "\xC3\xBC") c = "\xC3\x9C";
      else if (c.size() == 1) c = std::string(1, (char)std::toupper((unsigned char)c[0]));
      bool okc = c == "\xC3\x84" || c == "\xC3\x96" || c == "\xC3\x9C" || (c.size() == 1 && (std::isalnum((unsigned char)c[0]) || std::string(" .-!").find(c[0]) != std::string::npos));
      if (okc && cps(name) < 10) { name += c; A::sfx("menuMove"); }
    }
    if (I::pressed.count("Backspace")) { popCp(name); A::sfx("menuBack"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    auto cs = cells();
    auto nav = [](const char* d, const char* key, int b) { return I::rep.count(key) || I::pad.dir.count(d) || I::pad.pressed.count(b); };
    auto rowOf = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto colOf = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    int s = sel;
    if (nav("right", "ArrowRight", 15)) s = s >= 40 ? 40 + ((s - 40 + 1) % 3) : rowOf(s) * 10 + ((colOf(s) + 1) % 10);
    if (nav("left", "ArrowLeft", 14)) s = s >= 40 ? 40 + ((s - 40 + 2) % 3) : rowOf(s) * 10 + ((colOf(s) + 9) % 10);
    if (nav("down", "ArrowDown", 13)) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)std::floor(colOf(s) / 3.4f)) : s + 10;
    if (nav("up", "ArrowUp", 12)) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)std::floor(s / 3.4f)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    int hi = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (inRect(I::mouse, cs[i].x, cs[i].y, cs[i].w, cs[i].h)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) press(cs[sel].ch);
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(float dt) override { t += dt; }
  void draw(Canvas& ctx) override {
    attract.draw(ctx, 1.f / 60, 0.45f);
    ctx.fillStyle(BLRgba32(20, 0, 30, 184)); ctx.fillRect(0, 0, W, H);
    txt(ctx, "NEW HIGHSCORE", W / 2, 70, 36, "#ffe060");
    txt(ctx, "Rank " + std::to_string(rank + 1) + " with " + U::fmt(std::floor(R::score)) + " points", W / 2, 130, 28, "#ffffff", Align::Center, BODY);
    txt(ctx, "Enter your name to join the list \u2013 or skip it.", W / 2, 166, 24, "#ffd0f0", Align::Center, BODY);
    panel(ctx, W / 2 - 260, 200, 520, 80, 0.85f);
    txt(ctx, name + (cps(name) < 10 && (int)std::floor(t * 2.5f) % 2 ? "_" : " "), W / 2, 242, 30, "#ffffff");
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      const Cell& c = cs[i];
      bool s = i == sel;
      ctx.fillStyle(s ? BLRgba32(255, 60, 160, 191) : c.ch.size() > 1 ? BLRgba32(60, 160, 255, 89) : BLRgba32(40, 20, 60, 217));
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 6); ctx.fill();
      ctx.strokeStyle(s ? css("#ffe0f0") : BLRgba32(255, 120, 200, 89)); ctx.lineWidth(2); ctx.stroke();
      txt(ctx, c.ch == " " ? "\u2423" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 2, c.ch.size() > 1 ? 14 : 18, "#ffffff", Align::Center, FONT, false);
    }
    txt(ctx, "Type with the keyboard \u00B7 Enter saves \u00B7 Esc skips \u00B7 Gamepad: A types, B deletes, Start saves", W / 2, H - 30, 20, "#ffd0f0", Align::Center, BODY);
  }
};
}  // namespace

namespace UI {
void init() {
  auto& m = stateMap();
  m["title"] = std::make_unique<Title>();
  m["options"] = std::make_unique<Options>();
  m["controls"] = std::make_unique<Controls>();
  m["highscores"] = std::make_unique<Highscores>();
  m["radio"] = std::make_unique<Radio>();
  auto race = std::make_unique<Race>();
  raceState = race.get();
  m["race"] = std::move(race);
  m["gameover"] = std::make_unique<GameOver>();
  m["goal"] = std::make_unique<Goal>();
  m["nameentry"] = std::make_unique<NameEntry>();
}
void pauseRace() { if (raceState && Main::state == "race") raceState->pause(); }
bool racePaused() {
  if (Main::state == "options") return optionsFromRace;
  return Main::state == "race" && raceState && raceState->paused;
}
}  // namespace UI
