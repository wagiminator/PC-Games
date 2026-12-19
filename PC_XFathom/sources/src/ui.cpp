// X-FATHOM (native): screens – title, story, options, controls, trading post (shop), satellite bay, play HUD,
// highscores, name entry, game over and victory (ui.js)
#include <SDL3/SDL.h>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <map>
#include <sstream>
#include "audio.h"
#include "input.h"
#include "states.h"
#include "store.h"
#include "world.h"

namespace A = Audio;
namespace I = Input;
using U::TAU;
using U::PI;
static const float W = U::W, H = U::H;
std::map<std::string, std::unique_ptr<State>>& stateMap();

/* ---------- text helpers ---------- */
static const Family BODY = Family::Rajdhani;
static void txtc(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, Align align = Align::Center, int weight = 700, Family fam = Family::Orbitron) {
  ctx.font(weight, size, fam); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void UI::txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight, Family fam) { txtc(ctx, s, x, y, size, css(color), align, weight, fam); }
using UI::txt;
static void glowTxt(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, const char* glow, float blur = 18, Align align = Align::Center) {
  ctx.save(); ctx.shadow(css(glow), blur); txtc(ctx, s, x, y, size, color, align, 900); ctx.restore();
}
static void glowTxt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, const char* glow, float blur = 18, Align align = Align::Center) {
  glowTxt(ctx, s, x, y, size, css(color), glow, blur, align);
}
static void panel(Canvas& ctx, float x, float y, float w, float h, float alpha = 0.72f, BLRgba32 border = css("rgba(120,220,255,0.35)")) {
  ctx.fillStyle(rgba(4, 18, 32, alpha));
  ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
  ctx.strokeStyle(border); ctx.lineWidth(1.5); ctx.stroke();
}
static bool inRect(const I::Mouse& m, float x, float y, float w, float h) { return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
static float wrap(Canvas& ctx, const std::string& s, float x, float y, float w, float lh, float size) {
  ctx.font(600, size, BODY); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle); ctx.fillStyle("rgba(225,240,250,0.92)");
  std::string line, word;
  float yy = y;
  std::istringstream in(s);
  while (std::getline(in, word, ' ')) {
    std::string test = line.empty() ? word : line + " " + word;
    if (ctx.measureText(test) > w && !line.empty()) { ctx.fillText(line, x, yy); line = word; yy += lh; } else line = test;
  }
  if (!line.empty()) ctx.fillText(line, x, yy);
  return yy + lh;
}
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }
static double nowS() { return SDL_GetTicks() / 1000.0; }
static G::Run& r() { return G::run; }

/* ---------- shared animated backdrop ---------- */
struct Backdrop {
  float camX = 0, t = 0;
  bool ready = false;
  Terr terr;
  struct Fish { float x, y, vx; std::string spr; float p; };
  std::vector<Fish> fish;
  void update(float dt) {
    if (!ready) {
      G::Level lv; lv.seed = 77; lv.floor = {650, 70, 420}; lv.hasCeil = false;
      terr = G::makeTerrain(lv, false); ready = true;
    }
    t += dt; camX += 40 * dt;
    if (U::random() < dt * 0.8f) fish.push_back({W + 40, U::rand(120, 520), -U::rand(60, 140), U::pick(std::vector<std::string>{"fish", "fish", "jelly", "squid", "orb"}), U::rand(TAU)});
    for (auto& f : fish) { f.x += f.vx * dt; f.y += std::sin(t * 1.5f + f.p) * 12 * dt; }
    fish.erase(std::remove_if(fish.begin(), fish.end(), [](const Fish& f) { return f.x <= -60; }), fish.end());
    if (U::random() < dt * 3) Fx::bubbles(U::rand(0, W), H + 5, 1, 2);
    Fx::update(dt);
  }
  void draw(Canvas& ctx, const std::string& theme = "coral") {
    if (!ready) update(0);
    const Gfx::Theme& th = Gfx::THEMES[theme];
    Gfx::drawBackground(ctx, th, camX, t);
    for (auto& f : fish) { ctx.globalAlpha(0.55); Gfx::draw(ctx, f.spr, f.x, f.y, f.spr == "squid" ? U::PI : 0, 0.8f); ctx.globalAlpha(1); }
    Gfx::drawTerrain(ctx, th, camX, terr, t);
    Fx::draw(ctx);
    Gfx::drawOverlay(ctx, th);
  }
};
static Backdrop backdrop;

/* ---------- menus ---------- */
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int, bool)> adjust;
};
struct Menu { std::vector<Item> items; int sel = 0; float x, y, w = 420, h = 54, gap = 12; };
static int menuIndexAt(const Menu& m) {
  for (int i = 0; i < (int)m.items.size(); i++) if (inRect(I::mouse, m.x - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) return i;
  return -1;
}
static void menuInput(Menu& m) {
  int n = (int)m.items.size();
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("menuMove"); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("menuMove"); }
  int hi = menuIndexAt(m);
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("menuMove"); }
  Item& it = m.items[m.sel];
  if (it.adjust) { if (I::hit("left")) it.adjust(-1, false); if (I::hit("right")) it.adjust(1, false); if (I::mouse.wheel && hi == m.sel) it.adjust(-I::mouse.wheel, false); }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) { if (it.action) { A::sfx("menuOk"); it.action(); } else if (it.adjust) it.adjust(1, true); }
}
static void menuDraw(Canvas& ctx, Menu& m, float t) {
  for (int i = 0; i < (int)m.items.size(); i++) {
    float y = m.y + i * (m.h + m.gap), x = m.x - m.w / 2;
    bool sel = i == m.sel;
    if (sel) {
      ctx.fillStyle(linear(x, 0, x + m.w, 0).stop(0, "rgba(40,200,255,0)").stop(0.5, rgba(40, 200, 255, 0.35f + 0.1f * std::sin(t * 5))).stop(1, "rgba(40,200,255,0)"));
      ctx.fillRect(x, y, m.w, m.h);
      ctx.strokeStyle("rgba(160,240,255,0.8)"); ctx.lineWidth(1.5);
      ctx.beginPath(); ctx.moveTo(x + 40, y); ctx.lineTo(x + m.w - 40, y); ctx.moveTo(x + 40, y + m.h); ctx.lineTo(x + m.w - 40, y + m.h); ctx.stroke();
    }
    txt(ctx, m.items[i].label(), m.x, y + m.h / 2 + 1, sel ? 26.f : 23.f, sel ? "#ffffff" : "rgba(190,225,240,0.85)");
  }
}
static Item item(std::string label, std::function<void()> action) { Item i; i.label = [label] { return label; }; i.action = std::move(action); return i; }

/* ---------- highscores ---------- */
struct HSE { std::string name; double score; int stage; std::string date; };
namespace HS {
static std::vector<HSE> defaults() {
  std::vector<std::pair<const char*, double>> d = {{"NEPTUN", 60000}, {"MARINA", 50000}, {"KRAKEN", 42000}, {"NAUTILUS", 35000}, {"TRITON", 28000}, {"CORAL", 22000}, {"ORCA", 16000}, {"PEARL", 11000}, {"DELTA", 7000}, {"ABYSS", 4000}};
  std::vector<HSE> l;
  for (int i = 0; i < 10; i++) l.push_back({d[i].first, d[i].second, i < 3 ? 3 : i < 6 ? 2 : 1, ""});
  return l;
}
static std::vector<HSE> list() {
  std::string s = Store::getStr("scores", "");
  std::vector<HSE> l;
  std::istringstream in(s);
  std::string line;
  while (std::getline(in, line)) {
    std::istringstream f(line);
    HSE e; std::string sc, st;
    if (std::getline(f, e.name, '\t') && std::getline(f, sc, '\t') && std::getline(f, st, '\t')) {
      std::getline(f, e.date, '\t');
      try { e.score = std::stod(sc); e.stage = std::stoi(st); l.push_back(e); } catch (...) {}
    }
  }
  return l.empty() ? defaults() : l;
}
static int rank(double score) {
  if (score <= 0) return -1;
  auto l = list();
  int i = 0;
  while (i < (int)l.size() && l[i].score >= score) i++;
  return i < 10 ? i : -1;
}
static int add(const std::string& name, double score, int stage) {
  auto l = list();
  char d[16]; std::time_t tt = std::time(nullptr); std::strftime(d, sizeof d, "%Y-%m-%d", std::localtime(&tt));
  size_t pos = 0;
  while (pos < l.size() && l[pos].score >= score) pos++;
  l.insert(l.begin() + pos, HSE{name, score, stage, d});
  if (l.size() > 10) l.resize(10);
  std::ostringstream o;
  for (auto& x : l) o << x.name << '\t' << (long long)x.score << '\t' << x.stage << '\t' << x.date << '\n';
  Store::set("scores", o.str());
  return pos < 10 ? (int)pos : -1;
}
}  // namespace HS

/* ---------- logo and title picture ---------- */
static void drawLogo(Canvas& ctx, float t, float y) {
  const Img* c = Gfx::get("logo");
  if (!c) return;
  float s = (1 + 0.01f * std::sin(t * 2)) * std::min(1.15f, 760 / c->w);
  float w = c->w * s, h = c->h * s;
  ctx.drawImageShadow(*c, W / 2 - w / 2, y - h / 2, w, h, css("rgba(0,0,0,0.6)"), 24);
  Gfx::draw(ctx, "logo", W / 2, y, 0, s);
  txt(ctx, "B E Y O N D   T H E   A B Y S S", W / 2, y + 96, 20, "rgba(255,200,120,0.95)");
}
// the painted title picture with drifting specks
void UI::titlePic(Canvas& ctx, float t) {
  const Img* bg = Gfx::picture("title");
  if (!bg) { backdrop.draw(ctx); return; }
  float z = 1.04f + 0.02f * std::sin(t * 0.15f);
  ctx.save(); ctx.translate(W / 2, H / 2); ctx.scale(z, z);
  ctx.smoothing(false); ctx.drawImage(*bg, -W / 2 + std::sin(t * 0.2f) * 8, -H / 2, W, H);
  ctx.restore();
  Fx::draw(ctx);
  ctx.drawImage(Gfx::vignette, 0, 0, W, H);
}
using UI::titlePic;

/* ---------- title ---------- */
struct Title : State {
  float t = 0, idle = 0;
  Menu menu;
  Title() {
    menu.items = {
      item("START GAME", [] { G::newRun(); G::run.next = 0; StateArg a; a.next = "shop"; Main::setState("story", a); }),
      item("STORY", [] { StateArg a; a.next = "title"; Main::setState("story", a); }),
      item("HIGHSCORES", [] { Main::setState("highscores"); }),
      item("OPTIONS", [] { StateArg a; a.back = "title"; Main::setState("options", a); }),
      item("CONTROLS", [] { Main::setState("controls"); }),
      item("QUIT", [] { Main::quit(); }),
    };
    menu.x = W / 2; menu.y = 318; menu.w = 420; menu.h = 46; menu.gap = 8;
  }
  void enter(const StateArg&) override { t = 0; idle = 0; A::playSong("title"); Main::setCursor(true); }
  void input(float) override {
    if (!I::pressed.empty() || I::mouse.moved || !I::pad.pressed.empty() || !I::pad.dir.empty()) idle = 0;
    menuInput(menu);
  }
  void update(float dt) override { t += dt; idle += dt; backdrop.update(dt); if (idle > 30) { StateArg a; a.attract = true; Main::setState("highscores", a); } }
  void draw(Canvas& ctx) override {
    titlePic(ctx, t);
    drawLogo(ctx, t, 150);
    ctx.fillStyle("rgba(0,10,24,0.55)"); ctx.beginPath(); ctx.roundRect(W / 2 - 240, menu.y - 16, 480, menu.items.size() * (menu.h + menu.gap) + 22, 14); ctx.fill();
    menuDraw(ctx, menu, t);
    txt(ctx, "An homage to the Amiga classic X-Out (1990). All graphics, music and code are original.", W / 2, H - 30, 17, "rgba(190,220,240,0.75)", Align::Center, 500, BODY);
    txt(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 10, 13, "rgba(170,210,230,0.6)", Align::Right, 500, BODY);
  }
};

/* ---------- story ---------- */
static const std::vector<std::string> STORY = {
  "2149. Far beneath the Pacific, the deep-sea mining colonies have gone silent one after another. Their last signals all carried the same sound: a slow, heavy heartbeat from below.",
  "Millions of years ago, an alien war machine sank into the deepest trench on Earth. Its core \xE2\x80\x93 the OMEGA HEART \xE2\x80\x93 is beating again. Whatever its pulse touches, it rebuilds: crabs, anglers and whole reefs turn into armoured machines, and its fleet is climbing towards the coasts.",
  "You are the last pilot of TIDEWATCH, the deep-sea defence fleet. Your orders from Admiral Vance: dive from the coral shelf to the bottom of the abyss and stop the heart.",
  "Down there you have one friend \xE2\x80\x93 as long as you can pay. Ozzo, a many-eyed trader, runs a hidden trading post between the reefs. He sells ships and weapons to anyone, and right now he would very much like the ocean to stay in business.",
};
// number of characters of a UTF-8 string (the typing counts characters, not bytes)
static size_t ulen(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
static std::string uprefix(const std::string& s, size_t n) {
  size_t i = 0, k = 0;
  while (i < s.size() && k < n) { i++; while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) i++; k++; }
  return s.substr(0, i);
}
struct Story : State {
  float t = 0, full = 0;
  std::string next = "shop";
  void enter(const StateArg& a) override { t = 0; next = a.next.empty() ? "title" : a.next; A::playSong("title"); }
  void input(float) override {
    if (t > 0.4f && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) {
      // the first press shows the whole text, the second goes on
      if (t < full) { t = full; return; }
      A::sfx("menuOk"); Main::setState(next);
    }
  }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    titlePic(ctx, t);
    ctx.fillStyle("rgba(0,8,20,0.74)"); ctx.fillRect(0, 0, W, H);
    glowTxt(ctx, "THE OMEGA HEART", W / 2, 80, 48, "#e8fbff", "rgba(40,200,255,0.85)", 22);
    // the paragraphs appear one after the other, typed
    long chars = (long)std::floor(t * 70);
    float y = 150;
    size_t total = 0;
    for (auto& p : STORY) total += ulen(p);
    full = total / 70.f + 0.2f;
    for (auto& p : STORY) {
      if (chars <= 0) break;
      std::string part = uprefix(p, (size_t)chars);
      chars -= (long)ulen(p);
      y = wrap(ctx, part, W / 2 - 440, y, 880, 32, 24) + 22;
    }
    float a = 0.5f + 0.4f * std::sin(t * 5);
    txtc(ctx, t < full ? "Press fire to show all" : next == "shop" ? "Press fire \xE2\x80\x93 the trading post is open" : "Press fire to return", W / 2, H - 40, 20, rgba(170, 210, 230, a), Align::Center, 600, BODY);
  }
};

/* ---------- options ---------- */
static std::string bars(int n) { std::string s; for (int i = 0; i < 10; i++) s += i < n ? "\xE2\x96\xAE" : "\xE2\x96\xAF"; return s; }
static bool optionsFromPlay = false;
struct Options : State {
  float t = 0;
  std::string back = "title";
  Menu menu;
  Options() {
    Item mu; mu.label = [] { return "MUSIC  " + bars(A::musicLvl); };
    mu.adjust = [](int d, bool wr) { int v = A::musicLvl + d; if (wr && v > 10) v = 0; A::setMusicLvl((int)U::clamp((float)v, 0, 10)); A::sfx("menuMove"); };
    Item so; so.label = [] { return "SOUND  " + bars(A::sfxLvl); };
    so.adjust = [](int d, bool wr) { int v = A::sfxLvl + d; if (wr && v > 10) v = 0; A::setSfxLvl((int)U::clamp((float)v, 0, 10)); A::sfx("gem"); };
    Item vo; vo.label = [] { return std::string("VOICE  ") + (A::voiceOn ? "ON" : "OFF"); };
    vo.adjust = [](int, bool) { A::setVoice(!A::voiceOn); A::sfx("menuMove"); if (A::voiceOn) A::say("Voice on"); };
    Item sc; sc.label = [] { return std::string("SCANLINES  ") + (Main::scanlines ? "ON" : "OFF"); };
    sc.adjust = [](int, bool) { Main::scanlines = !Main::scanlines; Store::setBool("scanlines", Main::scanlines); A::sfx("menuMove"); };
    Item sh; sh.label = [] { return std::string("SCREEN SHAKE  ") + (Main::shakeOn ? "ON" : "OFF"); };
    sh.adjust = [](int, bool) { Main::shakeOn = !Main::shakeOn; Store::setBool("shake", Main::shakeOn); A::sfx("menuMove"); };
    Item fs; fs.label = [] { return std::string("FULLSCREEN  ") + (Main::isFullscreen() ? "ON" : "OFF"); };
    fs.action = [] { Main::toggleFullscreen(); };
    menu.items = {mu, so, vo, sc, sh, fs, item("BACK", [this] { leave(); })};
    menu.x = W / 2; menu.y = 158; menu.w = 560; menu.h = 46; menu.gap = 8;
  }
  void enter(const StateArg& a) override { t = 0; back = a.back.empty() ? "title" : a.back; menu.sel = 0; optionsFromPlay = back == "play"; }
  void leave() { StateArg a; if (back == "play") { a.resume = true; Main::setState("play", a); } else Main::setState(back); }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } menuInput(menu); }
  void update(float dt) override { t += dt; if (back != "play") backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    if (back == "play") { G::draw(ctx); ctx.fillStyle("rgba(0,8,16,0.7)"); ctx.fillRect(0, 0, W, H); }
    else backdrop.draw(ctx);
    glowTxt(ctx, "OPTIONS", W / 2, 110, 54, "#e8fbff", "rgba(40,200,255,0.8)");
    menuDraw(ctx, menu, t);
    txt(ctx, "\xE2\x97\x80 \xE2\x96\xB6 to change \xC2\xB7 F fullscreen \xC2\xB7 M mute", W / 2, H - 30, 20, "rgba(170,210,230,0.7)", Align::Center, 500, BODY);
  }
};

/* ---------- controls ---------- */
struct Controls : State {
  float t = 0;
  void enter(const StateArg&) override { t = 0; }
  void input(float) override { if (I::hit("back") || I::hit("confirm") || I::mouse.clicked) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx);
    glowTxt(ctx, "CONTROLS", W / 2, 90, 54, "#e8fbff", "rgba(40,200,255,0.8)");
    struct Col { const char* head; std::vector<std::pair<const char*, const char*>> rows; };
    std::vector<Col> cols = {
      {"KEYBOARD", {{"Move", "Arrow keys / WASD"}, {"Fire (hold)", "Space / J / Y"}, {"Satellite formation", "X / K / Shift"}, {"Nova bomb", "C / L / B"}, {"Pause", "P / Esc"}, {"Fullscreen", "F"}, {"Mute", "M"}}},
      {"MOUSE", {{"Move", "Ship follows the pointer"}, {"Fire (hold)", "Left button"}, {"Satellite formation", "Right button / wheel"}, {"Nova bomb", "Middle button"}, {"Menus", "Point and click"}}},
      {"GAMEPAD", {{"Move", "Left stick / D-pad"}, {"Fire (hold)", "A / RT"}, {"Satellite formation", "X / Y / LB / RB"}, {"Nova bomb", "B / LT"}, {"Pause", "Start"}}},
    };
    for (int c = 0; c < 3; c++) {
      float x = 70 + c * 390.f;
      panel(ctx, x, 140, 370, 400);
      txt(ctx, cols[c].head, x + 185, 172, 24, "#7fe6ff");
      for (int i = 0; i < (int)cols[c].rows.size(); i++) {
        txt(ctx, cols[c].rows[i].first, x + 22, 214 + i * 46.f, 18, "rgba(170,215,235,0.75)", Align::Left, 600, BODY);
        txt(ctx, cols[c].rows[i].second, x + 22, 236 + i * 46.f, 22, "#ffffff", Align::Left, 700, BODY);
      }
    }
    panel(ctx, 70, 556, W - 140, 76, 0.7f);
    txt(ctx, "Shoot enemies to earn credits and collect the crystals. Spend them in the shipyard between the stages.", W / 2, 580, 21, "rgba(220,240,250,0.95)", Align::Center, 600, BODY);
    txt(ctx, "Every 50,000 points you get an extra ship.", W / 2, 608, 21, "rgba(220,240,250,0.95)", Align::Center, 600, BODY);
    txtc(ctx, "Press any button to return", W / 2, H - 40, 20, rgba(170, 210, 230, 0.5f + 0.3f * std::sin(t * 4)), Align::Center, 600, BODY);
  }
};

/* ---------- highscores ---------- */
struct Highscores : State {
  float t = 0;
  int mark = -1;
  bool attract = false;
  void enter(const StateArg& a) override { t = 0; mark = a.mark; attract = a.attract; if (!attract) A::playSong("title"); Main::setCursor(true); }
  void input(float) override {
    if (t > 0.4f && (I::hit("back") || I::hit("confirm") || I::mouse.clicked || (attract && (!I::pressed.empty() || !I::pad.pressed.empty())))) { A::sfx("menuBack"); Main::setState("title"); }
  }
  void update(float dt) override { t += dt; backdrop.update(dt); if (attract && t > 12) Main::setState("title"); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx);
    glowTxt(ctx, "HIGHSCORES", W / 2, 90, 54, "#e8fbff", "rgba(40,200,255,0.8)");
    panel(ctx, W / 2 - 380, 140, 760, 500);
    auto l = HS::list();
    txt(ctx, "RANK", W / 2 - 330, 170, 16, "#7fe6ff", Align::Left);
    txt(ctx, "NAME", W / 2 - 220, 170, 16, "#7fe6ff", Align::Left);
    txt(ctx, "STAGE", W / 2 + 110, 170, 16, "#7fe6ff");
    txt(ctx, "SCORE", W / 2 + 340, 170, 16, "#7fe6ff", Align::Right);
    for (int i = 0; i < (int)l.size(); i++) {
      float y = 215 + i * 42.f;
      bool hl = i == mark;
      if (hl) { ctx.fillStyle(rgba(40, 200, 255, 0.2f + 0.12f * std::sin(t * 6))); ctx.fillRect(W / 2 - 360, y - 19, 720, 38); }
      const char* col = hl ? "#fff7b0" : i < 3 ? "#ffd27a" : "#e6f6ff";
      txt(ctx, std::to_string(i + 1) + ".", W / 2 - 330, y, 22, col, Align::Left);
      txt(ctx, l[i].name, W / 2 - 220, y, 22, col, Align::Left);
      txt(ctx, l[i].stage > (int)G::LEVELS.size() ? "ALL" : std::to_string(l[i].stage), W / 2 + 110, y, 22, col);
      txt(ctx, U::fmt(l[i].score), W / 2 + 340, y, 22, col, Align::Right);
    }
    txt(ctx, "Scores are saved on this computer.", W / 2, H - 40, 18, "rgba(170,210,230,0.6)", Align::Center, 500, BODY);
  }
};

/* ---------- trading post (shop) ---------- */
struct ShopItem {
  std::string id, name, kind, desc;
  int hull = -1;
  long price = 0;
  std::function<int()> max, cur;
  std::vector<long> prices;
};
static std::vector<ShopItem> SHOP;
static void initShop() {
  for (int i = 0; i < 4; i++) { ShopItem s; s.id = "hull" + std::to_string(i); s.hull = i; s.kind = "hull"; SHOP.push_back(s); }
  auto add = [](std::string id, std::string name, std::string kind, long price, std::string desc) { ShopItem s; s.id = id; s.name = name; s.kind = kind; s.price = price; s.desc = desc; SHOP.push_back(s); return &SHOP.back(); };
  add("pulse", "Pulse Cannon", "weapon", 2000, "Rapid twin-barrel cannon. Reliable all-rounder; more barrels with every power level.");
  add("spread", "Spread Cannon", "weapon", 6000, "Fires a fan of shots that covers a wide area. Great against swarms.");
  add("laser", "Pulse Laser", "weapon", 9000, "Fast beams that pierce through several enemies in a row.");
  add("wave", "Wave Gun", "weapon", 7500, "Big energy orbs travelling on a sine wave. Hits a lot with little aiming.");
  auto p = add("power", "Weapon Power", "level", 0, "Raises the level of your main weapon (max. 4). A lost ship costs one level.");
  p->max = [] { return 4; }; p->cur = [] { return r().power; }; p->prices = {0, 5000, 9000, 15000};
  p = add("pod", "Satellite", "level", 0, "Armoured drone that fires along and blocks enemy shots. Place it freely in the satellite bay. The hull decides how many you can carry.");
  p->max = [] { return G::podMax(); }; p->cur = [] { return std::min(r().pods, G::podMax()); }; p->prices = {5000, 8000, 12000};
  add("homing", "Missiles", "flag", 8000, "Two homing missiles that seek out the nearest enemy, fired automatically.");
  add("torpedo", "Depth Charges", "flag", 6000, "Sinking charges that explode with a large blast radius. Good against ground targets.");
  add("rear", "Rear Gun", "flag", 3000, "Covers your back against enemies attacking from behind.");
  add("side", "Side Guns", "flag", 3500, "Fire straight up and down. Clears the floor and the ceiling.");
  add("shield", "Shield", "flag", 9000, "Deflector shield: absorbs 60 points of damage and recharges when you are not hit for a while.");
  p = add("armor", "Armour", "level", 0, "Hull armour: +25 maximum energy for every level (max. 2).");
  p->max = [] { return 2; }; p->cur = [] { return r().armor; }; p->prices = {4000, 7000};
  p = add("engine", "Turbo", "level", 0, "Turbo engine: more speed for dodging (max. 3).");
  p->max = [] { return 3; }; p->cur = [] { return r().engine; }; p->prices = {3000, 5000, 8000};
  p = add("nova", "Nova Bomb", "count", 2500, "Destroys all shots on screen and damages every enemy. Up to 5.");
  p->max = [] { return 5; }; p->cur = [] { return r().novas; };
  add("repair", "Repair", "repair", 1500, "Restores the energy of your current ship to the maximum.");
  p = add("ship", "Extra Ship", "count", 12000, "One more reserve ship of the current class (max. 9).");
  p->max = [] { return 9; }; p->cur = [] { return r().lives; };
}
static std::string itemName(const ShopItem& it) { return it.kind == "hull" ? G::HULLS[it.hull].name : it.name; }
static std::string itemDesc(const ShopItem& it) {
  if (it.kind != "hull") return it.desc;
  const G::Hull& h = G::HULLS[it.hull];
  return h.desc + "  Energy " + std::to_string((int)h.energy) + " \xC2\xB7 satellites " + std::to_string(h.sats) + " \xC2\xB7 damage " + std::to_string((int)std::lround(h.dmg * 100)) + " %.";
}
struct ItemState { long price; std::string status, note; };
static ItemState itemState(const ShopItem& it) {
  G::Run& run = r();
  ItemState s{it.price, "buy", ""};
  if (it.kind == "hull") {
    s.price = G::HULLS[it.hull].price;
    if (run.hull == it.hull) { s.status = "inuse"; s.price = 0; }
    else if (run.hulls[it.hull]) { s.status = "owned"; s.price = 0; }
  } else if (it.kind == "weapon") {
    if (run.owned[it.id]) { s.status = run.weapon == it.id ? "equipped" : "owned"; s.price = 0; }
  } else if (it.kind == "level") {
    int c = it.cur(), m = it.max();
    if (c >= m) s.status = "max"; else s.price = it.prices[c];
    s.note = std::to_string(c) + "/" + std::to_string(m);
  } else if (it.kind == "flag") {
    if (*run.flag(it.id)) s.status = "installed";
  } else if (it.kind == "count") {
    int c = it.cur();
    if (c >= it.max()) s.status = "max";
    s.note = std::to_string(c);
  } else if (it.kind == "repair") {
    if (run.energy >= G::maxEnergy()) s.status = "full";
  }
  if (G::cheat && s.status == "buy") s.price = 0;
  return s;
}
static const std::vector<std::string> QUIPS = {
  "Satellites go wherever you put them. Try the bay!",
  "The Orca is my pride and joy. Very roomy.",
  "Sea mines? Half price... no, wait. Not for sale.",
  "Lose a ship and you lose a power level. Just saying.",
  "Shields are popular with pilots who like living.",
  "Credits from crystals, credits from wrecks. All good.",
};
// layout: the trader on the left, the goods on the right
static const float GX = 540, GY = 104, CW = 134, CH = 90, GAP = 10;
static const int COLS = 5;
static int NI() { return (int)SHOP.size(); }
static const float DY = GY + 4 * CH + 3 * GAP + 10, BY = DY + 98;
static void drawIcon(Canvas& ctx, const std::string& id, float x, float y) {
  ctx.save();
  if (id.rfind("hull", 0) == 0) {
    const Img* c = Gfx::get(id);
    float s = c ? std::min({1.1f, 116 / c->w, 52 / c->h}) : 1;
    Gfx::draw(ctx, id, x, y, 0, s);
    ctx.restore();
    return;
  }
  if (id == "pulse") { ctx.comp(Comp::Lighter); Gfx::draw(ctx, "b_pulse", x - 6, y - 8, 0, 1.3f); Gfx::draw(ctx, "b_pulse", x + 6, y + 8, 0, 1.3f); }
  else if (id == "spread") { ctx.comp(Comp::Lighter); for (int i = -2; i <= 2; i++) Gfx::draw(ctx, "b_spread", x + std::cos(i * 0.3f) * 22 - 10, y + std::sin(i * 0.3f) * 22, 0, 1.0f); }
  else if (id == "laser") { ctx.comp(Comp::Lighter); ctx.strokeStyle("rgba(90,255,190,0.5)"); ctx.lineWidth(8); ctx.beginPath(); ctx.moveTo(x - 30, y); ctx.lineTo(x + 30, y); ctx.stroke(); ctx.strokeStyle("#e8fff4"); ctx.lineWidth(2.5); ctx.stroke(); }
  else if (id == "wave") { ctx.comp(Comp::Lighter); for (int i = 0; i < 3; i++) Gfx::draw(ctx, "b_wave", x - 20 + i * 20, y + std::sin(i * 1.6f) * 10, 0, 0.8f + i * 0.1f); }
  else if (id == "power") Gfx::draw(ctx, "p_power", x, y, 0, 1.4f);
  else if (id == "pod") { Gfx::draw(ctx, "pod", x - 16, y, 0, 1.1f); Gfx::draw(ctx, "pod2", x + 16, y, 0, 1.1f); }
  else if (id == "homing") { Gfx::draw(ctx, "b_missile", x, y - 9, -0.3f, 1.5f); Gfx::draw(ctx, "b_missile", x, y + 9, 0.3f, 1.5f); }
  else if (id == "torpedo") { Gfx::draw(ctx, "b_depth", x - 10, y - 4, 0, 1.4f); Gfx::draw(ctx, "b_depth", x + 12, y + 6, 0, 1.4f); }
  else if (id == "rear") { ctx.comp(Comp::Lighter); Gfx::draw(ctx, "b_pulse", x, y, PI, 1.4f); }
  else if (id == "side") { ctx.comp(Comp::Lighter); Gfx::draw(ctx, "b_spread", x, y - 14, 0, 1.4f); Gfx::draw(ctx, "b_spread", x, y + 14, 0, 1.4f); }
  else if (id == "shield") { ctx.strokeStyle("rgba(120,220,255,0.9)"); ctx.lineWidth(3); ctx.beginPath(); ctx.ellipse(x, y, 34, 20, 0, 0, TAU); ctx.stroke(); Gfx::draw(ctx, "ship", x, y, 0, 0.5f); }
  else if (id == "armor") {
    ctx.fillStyle("#9aa8b8"); ctx.beginPath(); for (int i = 0; i < 6; i++) ctx.lineTo(x + std::cos(i * TAU / 6) * 20, y + std::sin(i * TAU / 6) * 20); ctx.fill();
    ctx.fillStyle("#3c4858"); ctx.fillRect(x - 9, y - 3, 18, 6); ctx.fillRect(x - 3, y - 9, 6, 18);
  }
  else if (id == "engine") { ctx.comp(Comp::Lighter); ctx.drawImage(Gfx::glow(Rgb(90, 200, 255), true), x - 30, y - 9, 50, 18); Gfx::glowAt(ctx, Rgb(120, 220, 255), x + 16, y, 14, 0.9f, true); }
  else if (id == "nova") Gfx::draw(ctx, "p_nova", x, y, 0, 1.4f);
  else if (id == "repair") Gfx::draw(ctx, "p_energy", x, y, 0, 1.4f);
  else if (id == "ship") { const Img* s = Gfx::get("ship"); Gfx::draw(ctx, "ship", x, y, 0, std::min(0.8f, 100 / (s ? s->w : 100))); }
  ctx.restore();
}
static void speech(Canvas& ctx, const std::string& text, float x, float y, float w, float t) {
  std::string shown = uprefix(text, (size_t)std::min((float)ulen(text), std::floor(t * 45)));
  ctx.font(600, 18, BODY);
  std::vector<std::string> lines;
  std::string line, word;
  std::istringstream in(shown);
  while (std::getline(in, word, ' ')) { std::string test = line.empty() ? word : line + " " + word; if (ctx.measureText(test) > w - 28 && !line.empty()) { lines.push_back(line); line = word; } else line = test; }
  if (!line.empty()) lines.push_back(line);
  float h = 22 + std::max<size_t>(1, lines.size()) * 22.f;
  ctx.fillStyle("rgba(240,246,255,0.95)"); ctx.strokeStyle("#1a1030"); ctx.lineWidth(3);
  ctx.beginPath(); ctx.roundRect(x, y, w, h, 12); ctx.moveTo(x + 40, y + h); ctx.lineTo(x + 18, y + h + 26); ctx.lineTo(x + 70, y + h); ctx.fill(); ctx.stroke();
  ctx.fillStyle("rgba(240,246,255,0.95)"); ctx.fillRect(x + 42, y + h - 4, 26, 6);
  ctx.fillStyle("#24183a"); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Middle);
  for (size_t i = 0; i < lines.size(); i++) ctx.fillText(lines[i], x + 14, y + 22 + i * 22);
}
// where satellite i sits in the current formation (for the previews)
static G::Pt podSpot(int i) {
  G::Run& run = r();
  float s = i == 0 ? -1.f : 1.f;
  bool third = i == 2;
  int n = std::min(run.pods, G::podMax());
  switch (run.formation) {
    case 0: return {third ? G::shipHalf() + 24 : -4, third ? 0 : s * 50};
    case 1: return {G::shipHalf() + 10 + (third ? 30 : 0), third ? 0 : s * 28};
    case 2: { float a = i * TAU / std::max(1, n) - PI / 2; return {std::cos(a) * 60, std::sin(a) * 60}; }
    case 3: return {-(i + 1) * 44.f, 0};
    case 4: return {-G::shipHalf() - 12 - (third ? 30 : 0), third ? 0 : s * 32};
    default: return run.podPos[i];
  }
}
// shared by the shop and the satellite bay: backdrop, the trader's bubble, header and the loadout
static void drawShopFrame(Canvas& ctx, float t, float pop, const std::string& bubble, float bubbleT) {
  G::Run& run = r();
  const Img* bg = Gfx::picture("shop");
  if (bg) { ctx.smoothing(false); ctx.drawImage(*bg, 0, 0, W, H); ctx.smoothing(true); }
  else { backdrop.draw(ctx, "wreck"); ctx.fillStyle("rgba(0,10,20,0.55)"); ctx.fillRect(0, 0, W, H); }
  // the lamp flickers a little
  ctx.comp(Comp::Lighter);
  Gfx::glowAt(ctx, Rgb(255, 220, 150), 208, 96, 120, 0.18f + 0.05f * std::sin(t * 13) * std::sin(t * 3.1f));
  ctx.comp(Comp::SourceOver);
  Fx::draw(ctx);
  const G::Level& L = G::LEVELS[std::min(run.next, (int)G::LEVELS.size() - 1)];
  glowTxt(ctx, "TRADING POST", GX, 58, 34, "#e8fbff", "rgba(40,200,255,0.8)", 14, Align::Left);
  txt(ctx, "NEXT: STAGE " + std::to_string(run.next + 1) + " \xC2\xB7 " + upper(L.name), GX + 2, 88, 15, "#ffd27a", Align::Left);
  txt(ctx, "CREDITS", W - 40, 44, 14, "#7fe6ff", Align::Right);
  txt(ctx, U::fmt((double)run.credits), W - 40, 74, 30, "#fff7b0", Align::Right, 900);
  if (!bubble.empty()) speech(ctx, bubble, 250, 206, 262, bubbleT);
  // loadout on the counter
  panel(ctx, 12, 552, 500, 156, 0.72f);
  const Img* ship = Gfx::get("ship");
  float sw = ship ? ship->w : 100;
  float sx = 112, sy = 600 + std::sin(t * 2) * 3, sc = std::min(1.25f, 150 / sw);
  ctx.comp(Comp::Lighter); ctx.drawImage(Gfx::glow(Rgb(90, 200, 255), true), sx - sw * sc / 2 - 30, sy - 8, 40, 16); ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "ship", sx, sy, 0, sc + pop * 0.2f);
  int np = std::min(run.pods, G::podMax());
  for (int i = 0; i < np; i++) { G::Pt q = podSpot(i); Gfx::draw(ctx, i == 2 ? "pod2" : "pod", sx + q.x * 0.55f, sy + q.y * 0.55f, 0, 0.8f); }
  txt(ctx, upper(G::hull().name), sx, 690, 15, "#ffd27a");
  std::string extras;
  for (auto [k, s] : std::vector<std::pair<const char*, const char*>>{{"homing", "Msl"}, {"torpedo", "Chg"}, {"rear", "Rear"}, {"side", "Side"}, {"shield", "Shld"}})
    if (*run.flag(k)) extras += (extras.empty() ? "" : " ") + std::string(s);
  std::vector<std::pair<std::string, std::string>> rows = {
    {"Weapon", G::WEAPONS.at(run.weapon) + " " + std::to_string(run.power)},
    {"Satellites", std::to_string(np) + "/" + std::to_string(G::podMax()) + " \xC2\xB7 " + G::FORMATIONS[run.formation]},
    {"Extras", extras.empty() ? "none" : extras},
    {"Energy", std::to_string((int)std::lround(run.energy)) + " / " + std::to_string((int)G::maxEnergy())},
    {"Ships \xC2\xB7 Novas", std::to_string(run.lives + 1) + " \xC2\xB7 " + std::to_string(run.novas)},
  };
  for (int i = 0; i < (int)rows.size(); i++) {
    txt(ctx, rows[i].first, 226, 572 + i * 28.f, 16, "rgba(150,210,235,0.85)", Align::Left, 600, BODY);
    txt(ctx, rows[i].second, 500, 572 + i * 28.f, 16, "#ffffff", Align::Right, 700, BODY);
  }
}

struct Shop : State {
  float t = 0, msgT = 0, pop = 0, bubbleT = 0, quipT = 0;
  int sel = 0;
  std::string msg, bubble;
  int BAY() const { return NI(); }
  int LAUNCH() const { return NI() + 1; }
  void say(const std::string& text, const std::string& voice = "") { bubble = text; bubbleT = 0; if (!voice.empty()) A::voice(voice); }
  void enter(const StateArg& a) override {
    t = 0; msg.clear(); pop = 0; quipT = 14;
    A::playSong("shop"); Main::setCursor(true);
    if (a.fromBay) return;
    sel = LAUNCH();
    if (r().next == 0) say("Hehehe... welcome, pilot! Best ships in the whole ocean. What will it be?", "k_welcome");
    else say(U::pick(std::vector<std::string>{"Back alive! Good for business. What do you need?", "Hehe, more credits? Let's spend them!", "You look a bit scratched. Repairs, maybe?"}));
  }
  int cardAt(const I::Mouse& m) const {
    for (int i = 0; i < NI(); i++) { float cx = GX + (i % COLS) * (CW + GAP), cy = GY + (i / COLS) * (CH + GAP); if (inRect(m, cx, cy, CW, CH)) return i; }
    if (inRect(m, GX, BY, 250, 62)) return BAY();
    if (inRect(m, GX + 262, BY, 4 * CW + 4 * GAP + CW - 262, 62)) return LAUNCH();
    return -1;
  }
  void buy(const ShopItem& it) {
    G::Run& run = r();
    ItemState st = itemState(it);
    if (it.kind == "hull" && st.status == "owned") {
      float f = run.energy / G::maxEnergy();
      G::setHull(it.hull); run.energy = std::max(1.f, std::round(f * G::maxEnergy()));
      A::sfx("menuOk"); say("The " + G::HULLS[it.hull].name + ", ready to launch."); return;
    }
    if (it.kind == "weapon" && st.status == "owned") { run.weapon = it.id; A::sfx("menuOk"); return; }
    if (st.status != "buy") { A::sfx("deny"); return; }
    if (run.credits < st.price) { A::sfx("deny"); msg = "Not enough credits"; msgT = 1.5f; say("No credits, no deal!", "k_poor"); return; }
    run.credits -= st.price;
    if (G::cheat) run.cheated = true;
    if (it.kind == "hull") G::setHull(it.hull);
    else if (it.kind == "weapon") { run.owned[it.id] = true; run.weapon = it.id; }
    else if (it.kind == "level") {
      if (it.id == "power") run.power++;
      else if (it.id == "pod") run.pods = std::min(run.pods, G::podMax()) + 1;
      else if (it.id == "armor") { run.armor++; run.energy += 25; }
      else if (it.id == "engine") run.engine++;
    } else if (it.kind == "flag") *run.flag(it.id) = true;
    else if (it.kind == "count") { if (it.id == "nova") run.novas++; else run.lives++; }
    else if (it.kind == "repair") run.energy = G::maxEnergy();
    A::sfx("buy");
    if (it.kind == "hull") say("Ahh, a fine new hull. Treat her well!", "k_hull");
    else if (U::random() < 0.5f) say("Excellent choice!", "k_buy");
    pop = 0.35f;
  }
  void input(float) override {
    int s = sel, rows = (NI() + COLS - 1) / COLS;
    auto nav = [](const char* d) {
      static const std::map<std::string, std::pair<const char*, int>> M = {{"up", {"ArrowUp", 12}}, {"down", {"ArrowDown", 13}}, {"left", {"ArrowLeft", 14}}, {"right", {"ArrowRight", 15}}};
      auto& e = M.at(d);
      return I::rep.count(e.first) || I::pad.dir.count(d) || I::pad.pressed.count(e.second);
    };
    if (s >= NI()) {
      if (I::hit("left") || nav("right")) s = s == BAY() ? LAUNCH() : BAY();
      if (I::hit("up")) s = (rows - 1) * COLS + (s == BAY() ? 0 : 3);
      if (I::hit("down")) s = s == BAY() ? 0 : 3;
    } else {
      if (I::hit("left")) s = s % COLS == 0 ? s + COLS - 1 : s - 1;
      else if (nav("right")) s = s % COLS == COLS - 1 ? s - COLS + 1 : s + 1;
      if (I::hit("up")) s = s < COLS ? (s % COLS < 2 ? BAY() : LAUNCH()) : s - COLS;
      else if (I::hit("down")) s = s + COLS >= NI() ? (s % COLS < 2 ? BAY() : LAUNCH()) : s + COLS;
    }
    int hi = cardAt(I::mouse);
    if (I::mouse.moved && hi >= 0) s = hi;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    if (I::hit("back")) { sel = LAUNCH(); A::sfx("menuMove"); }
    if (I::hit("confirm") || (I::mouse.clicked && hi >= 0 && hi == sel)) {
      if (sel == LAUNCH()) { A::sfx("menuOk"); A::voice("k_bye"); Main::setCursor(false); StateArg a; a.level = r().next; Main::setState("play", a); }
      else if (sel == BAY()) { A::sfx("menuOk"); Main::setState("bay"); }
      else if (sel >= 0 && sel < NI()) buy(SHOP[sel]);
    }
  }
  void update(float dt) override {
    t += dt; msgT -= dt; pop = std::max(0.f, pop - dt); bubbleT += dt;
    quipT -= dt;
    if (quipT <= 0) { quipT = U::rand(14, 22); say(U::pick(QUIPS)); }
    Fx::update(dt);
    if (U::random() < dt * 1.5f) Fx::bubbles(U::rand(70, 190), 300, 1, 2);
  }
  void draw(Canvas& ctx) override {
    drawShopFrame(ctx, t, pop, bubble, bubbleT);
    G::Run& run = r();
    for (int i = 0; i < NI(); i++) {
      const ShopItem& it = SHOP[i];
      float x = GX + (i % COLS) * (CW + GAP), y = GY + (i / COLS) * (CH + GAP);
      bool s = i == sel;
      ItemState st = itemState(it);
      panel(ctx, x, y, CW, CH, s ? 0.88f : 0.62f, s ? rgba(140, 240, 255, 0.7f + 0.3f * std::sin(t * 6)) : it.kind == "hull" ? css("rgba(255,200,120,0.35)") : css("rgba(120,220,255,0.22)"));
      if (s) {
        ctx.beginPath(); ctx.roundRect(x, y, CW, CH, 10);
        ctx.lineWidth(2);
        ctx.strokeShadow("card", css("rgba(60,200,255,0.8)"), 16);
        ctx.strokeStyle("rgba(140,240,255,0.9)"); ctx.stroke();
      }
      drawIcon(ctx, it.id, x + CW / 2, y + 32);
      txt(ctx, itemName(it), x + CW / 2, y + 64, 16, "#ffffff", Align::Center, 700, BODY);
      std::string label;
      const char* col;
      if (st.status == "buy") { label = st.price ? U::fmt((double)st.price) : "FREE"; col = run.credits >= st.price ? "#ffd27a" : "#ff6a6a"; }
      else {
        static const std::map<std::string, std::string> L = {{"equipped", "EQUIPPED"}, {"inuse", "IN USE"}, {"installed", "INSTALLED"}, {"max", "MAX"}, {"full", "FULL"}};
        label = st.status == "owned" ? (it.kind == "hull" ? "OWNED \xC2\xB7 BOARD" : "OWNED \xC2\xB7 EQUIP") : L.at(st.status);
        col = "#7dffa0";
      }
      txt(ctx, label, x + CW / 2, y + 80, 12, col);
      if (!st.note.empty()) txt(ctx, st.note, x + CW - 8, y + 12, 12, "rgba(200,230,245,0.8)", Align::Right);
      if (st.status != "buy" && st.status != "owned") { ctx.fillStyle("rgba(0,0,0,0.2)"); ctx.fillRect(x, y, CW, CH); }
    }
    // description
    const G::Level& L = G::LEVELS[std::min(run.next, (int)G::LEVELS.size() - 1)];
    float dw = COLS * CW + (COLS - 1) * GAP;
    panel(ctx, GX, DY, dw, 86, 0.7f);
    if (sel < NI()) {
      txt(ctx, upper(itemName(SHOP[sel])), GX + 16, DY + 20, 18, "#7fe6ff", Align::Left);
      wrap(ctx, itemDesc(SHOP[sel]), GX + 16, DY + 46, dw - 32, 22, 18);
    } else if (sel == BAY()) {
      txt(ctx, "SATELLITE BAY", GX + 16, DY + 20, 18, "#7fe6ff", Align::Left);
      wrap(ctx, "Place your satellites anywhere around the ship and choose their formation. Satellites behind the ship fire backwards.", GX + 16, DY + 46, dw - 32, 22, 18);
    } else {
      txt(ctx, "READY FOR DEPLOYMENT", GX + 16, DY + 20, 18, "#ffd27a", Align::Left);
      wrap(ctx, "Stage " + std::to_string(run.next + 1) + ": " + L.name + ". Buy equipment with the credits you have earned, then launch.", GX + 16, DY + 46, dw - 32, 22, 18);
    }
    // buttons
    bool bsel = sel == BAY(), lsel = sel == LAUNCH();
    float lx = GX + 262, lw = dw - 262;
    ctx.fillStyle(bsel ? "rgba(60,200,255,0.75)" : "rgba(60,200,255,0.35)"); ctx.beginPath(); ctx.roundRect(GX, BY, 250, 62, 10); ctx.fill();
    if (bsel) { ctx.strokeStyle(rgba(200, 250, 255, 0.6f + 0.4f * std::sin(t * 6))); ctx.lineWidth(2.5); ctx.stroke(); }
    txt(ctx, "SATELLITE BAY", GX + 125, BY + 32, 19, "#04202e", Align::Center, 900);
    ctx.fillStyle(linear(lx, 0, lx + lw, 0).stop(0, lsel ? "rgba(255,140,40,0.9)" : "rgba(255,140,40,0.45)").stop(1, lsel ? "rgba(255,200,80,0.9)" : "rgba(255,200,80,0.4)"));
    ctx.beginPath(); ctx.roundRect(lx, BY, lw, 62, 10); ctx.fill();
    if (lsel) { ctx.strokeStyle(rgba(255, 240, 200, 0.6f + 0.4f * std::sin(t * 6))); ctx.lineWidth(2.5); ctx.stroke(); }
    txt(ctx, "LAUNCH \xE2\x96\xB6", lx + lw / 2, BY + 32, 26, "#1a0a00", Align::Center, 900);
    if (msgT > 0) txt(ctx, msg, GX + dw / 2, BY + 82, 17, "#ff7a7a");
  }
};

/* ---------- satellite bay: place the satellites freely (formation "Custom") ---------- */
static const float BAYCX = GX + 400, BAYCY = GY + 190, BAYS = 1.4f, RANGE = 120;
struct Bay : State {
  float t = 0;
  int sel = 0, drag = -1;
  void enter(const StateArg&) override { t = 0; sel = 0; drag = -1; Main::setCursor(true); }
  int n() const { return std::min(r().pods, G::podMax()); }
  static void clampPod(G::Pt& q) {
    q.x = U::clamp(std::round(q.x), -RANGE, RANGE); q.y = U::clamp(std::round(q.y), -RANGE, RANGE);
    // keep the satellite off the hull
    float hw = G::shipHalf() + 14, hh = 30;
    if (std::fabs(q.x) < hw && std::fabs(q.y) < hh) { if (hw - std::fabs(q.x) < hh - std::fabs(q.y)) q.x = (q.x < 0 ? -1 : 1) * hw; else q.y = (q.y < 0 ? -1 : 1) * hh; }
  }
  // switching to the custom formation starts from where the satellites are now
  void custom() {
    G::Run& run = r();
    if (run.formation == 5) return;
    for (int i = 0; i < 3; i++) { G::Pt q = podSpot(i); run.podPos[i] = q; clampPod(run.podPos[i]); }
    run.formation = 5;
  }
  void input(float dt) override {
    G::Run& run = r();
    int cnt = n();
    const I::Mouse& m = I::mouse;
    if (I::hit("back") || I::pressed.count("Enter") || I::pressed.count("NumpadEnter") || I::pad.pressed.count(9)) {
      A::sfx("menuBack"); StateArg a; a.fromBay = true; Main::setState("shop", a);
      Shop* s = dynamic_cast<Shop*>(Main::current()); if (s) s->sel = s->BAY();
      return;
    }
    if (I::hit("formation")) { run.formation = (run.formation + 1) % (int)G::FORMATIONS.size(); A::sfx("formation"); }
    if (!cnt) return;
    if (m.clicked) {
      for (int i = 0; i < cnt; i++) { G::Pt q = podSpot(i); float px = BAYCX + q.x * BAYS, py = BAYCY + q.y * BAYS; if (U::dist2(m.x, m.y, px, py) < 30 * 30) { drag = i; sel = i; break; } }
      if (drag < 0 && inRect(m, GX + 10, GY + 340, 200, 40)) { run.formation = (run.formation + 1) % (int)G::FORMATIONS.size(); A::sfx("formation"); }
    }
    if (drag >= 0) {
      if (!(m.buttons & 1)) { drag = -1; A::sfx("menuOk"); }
      else { custom(); G::Pt& q = run.podPos[drag]; q.x = (m.x - BAYCX) / BAYS; q.y = (m.y - BAYCY) / BAYS; clampPod(q); }
    }
    // keyboard / pad: fire switches the satellite, the directions move it
    bool next = I::pad.pressed.count(0) > 0;
    for (const char* k : {"Space", "KeyJ", "KeyZ", "KeyY", "Tab"}) if (I::pressed.count(k)) next = true;
    if (next) { sel = (sel + 1) % cnt; A::sfx("menuMove"); }
    float dx = 0, dy = 0;
    if (I::held("left")) dx--;
    if (I::held("right")) dx++;
    if (I::held("up")) dy--;
    if (I::held("down")) dy++;
    dx += I::pad.axes[0]; dy += I::pad.axes[1];
    if (dx != 0 || dy != 0) { custom(); G::Pt& q = run.podPos[sel]; q.x += dx * 160 * dt; q.y += dy * 160 * dt; clampPod(q); }
  }
  void update(float dt) override { t += dt; Fx::update(dt); }
  void draw(Canvas& ctx) override {
    drawShopFrame(ctx, t, 0, "Drag them wherever you like. I won't tell anyone.", 99);
    G::Run& run = r();
    int cnt = n();
    float dw = COLS * CW + (COLS - 1) * GAP;
    panel(ctx, GX, GY, dw, 4 * CH + 3 * GAP, 0.82f);
    txt(ctx, "SATELLITE BAY", GX + 20, GY + 26, 20, "#7fe6ff", Align::Left);
    ctx.strokeStyle("rgba(120,220,255,0.12)"); ctx.lineWidth(1);
    for (float k = -RANGE; k <= RANGE; k += 20) {
      ctx.beginPath(); ctx.moveTo(BAYCX + k * BAYS, BAYCY - RANGE * BAYS); ctx.lineTo(BAYCX + k * BAYS, BAYCY + RANGE * BAYS);
      ctx.moveTo(BAYCX - RANGE * BAYS, BAYCY + k * BAYS); ctx.lineTo(BAYCX + RANGE * BAYS, BAYCY + k * BAYS); ctx.stroke();
    }
    ctx.strokeStyle("rgba(120,220,255,0.35)"); ctx.strokeRect(BAYCX - RANGE * BAYS, BAYCY - RANGE * BAYS, 2 * RANGE * BAYS, 2 * RANGE * BAYS);
    ctx.comp(Comp::Lighter); ctx.drawImage(Gfx::glow(Rgb(90, 200, 255), true), BAYCX - G::shipHalf() * BAYS - 40, BAYCY - 12, 60, 24); ctx.comp(Comp::SourceOver);
    Gfx::draw(ctx, "ship", BAYCX, BAYCY, 0, BAYS);
    for (int i = 0; i < cnt; i++) {
      G::Pt q = podSpot(i);
      float x = BAYCX + q.x * BAYS, y = BAYCY + q.y * BAYS;
      bool back = run.formation == 4 || (run.formation == 5 && q.x < -30);
      if (i == sel) { ctx.strokeStyle(rgba(255, 220, 120, 0.6f + 0.4f * std::sin(t * 8))); ctx.lineWidth(2); ctx.beginPath(); ctx.arc(x, y, 30, 0, TAU); ctx.stroke(); }
      Gfx::draw(ctx, i == 2 ? "pod2" : "pod", x, y, back ? PI : 0, BAYS);
      ctx.comp(Comp::Lighter); Gfx::draw(ctx, "b_pulse", x + (back ? -44 : 44), y, back ? PI : 0, 0.9f); ctx.comp(Comp::SourceOver);
    }
    if (!cnt) txt(ctx, "No satellites yet \xE2\x80\x93 buy one in the shop.", BAYCX, BAYCY + 150, 18, "#ffd27a", Align::Center, 700, BODY);
    txt(ctx, "FORMATION", GX + 20, GY + 340, 14, "#7fe6ff", Align::Left);
    txt(ctx, upper(G::FORMATIONS[run.formation]) + " \xE2\x9F\xB3", GX + 20, GY + 364, 19, "#ffd27a", Align::Left);
    panel(ctx, GX, DY, dw, 86, 0.7f);
    wrap(ctx, "Drag with the mouse \xC2\xB7 Fire/Tab: next one \xC2\xB7 Directions: move \xC2\xB7 X: formation \xC2\xB7 Esc: back", GX + 16, DY + 24, dw - 32, 24, 17);
    wrap(ctx, "In flight, X or the right mouse button cycles the formations, the custom one included.", GX + 16, DY + 58, dw - 32, 24, 17);
  }
};

/* ---------- play ---------- */
static void bar(Canvas& ctx, float x, float y, float w, float h, float f, const char* c1, const char* c2, const char* bg = "rgba(0,0,0,0.5)") {
  ctx.fillStyle(bg); ctx.beginPath(); ctx.roundRect(x, y, w, h, h / 2); ctx.fill();
  if (f > 0) {
    ctx.fillStyle(linear(x, 0, x + w, 0).stop(0, c1).stop(1, c2));
    ctx.beginPath(); ctx.roundRect(x, y, std::max(h, w * U::clamp(f, 0, 1)), h, h / 2); ctx.fill();
  }
  ctx.strokeStyle("rgba(255,255,255,0.25)"); ctx.lineWidth(1); ctx.beginPath(); ctx.roundRect(x, y, w, h, h / 2); ctx.stroke();
}
static void drawHUD(Canvas& ctx) {
  G::Run& run = r();
  G::Player& p = G::player;
  BLRgba32 bd = css("rgba(120,220,255,0.25)");
  panel(ctx, 14, 12, 300, 92, 0.55f, bd);
  txt(ctx, "SCORE", 30, 30, 13, "#7fe6ff", Align::Left);
  txt(ctx, U::fmt(run.score), 30, 55, 26, "#ffffff", Align::Left, 900);
  txt(ctx, "CREDITS " + U::fmt((double)run.credits), 300, 30, 13, "#ffd27a", Align::Right);
  float ef = run.energy / G::maxEnergy();
  bar(ctx, 30, 76, 200, 12, ef, ef > 0.5f ? "#4cff8a" : ef > 0.25f ? "#ffd84a" : "#ff4a4a", ef > 0.5f ? "#b8ffcc" : ef > 0.25f ? "#fff0a0" : "#ff9a9a");
  if (run.shield) bar(ctx, 30, 90, 200, 5, p.shield / 60, "#3ac8ff", "#c0f0ff", "rgba(0,0,0,0.3)");
  for (int i = 0; i < std::min(run.lives, 6); i++) Gfx::draw(ctx, "ship", 250 + (i % 3) * 22.f, 72 + (i / 3) * 14.f, 0, 0.22f);
  if (run.lives > 6) txt(ctx, "+" + std::to_string(run.lives - 6), 305, 92, 12, "#fff", Align::Right);
  // bottom left: weapon
  panel(ctx, 14, H - 60, 420, 46, 0.55f, bd);
  txt(ctx, upper(G::WEAPONS.at(run.weapon)), 30, H - 37, 16, "#ffffff", Align::Left);
  for (int i = 0; i < 4; i++) { ctx.fillStyle(i < run.power ? "#ffb34a" : "rgba(255,255,255,0.15)"); ctx.fillRect(210 + i * 16.f, H - 44, 12, 14); }
  if (run.pods) txt(ctx, "SAT: " + upper(G::FORMATIONS[run.formation]), 290, H - 37, 13, "#7fe6ff", Align::Left);
  for (int i = 0; i < run.novas; i++) Gfx::draw(ctx, "p_nova", 470 + i * 26.f, H - 37, 0, 0.8f);
  // top right: stage progress
  panel(ctx, W - 314, 12, 300, 56, 0.55f, bd);
  txt(ctx, "STAGE " + std::to_string(run.level + 1) + " \xC2\xB7 " + upper(G::L->name), W - 300, 30, 14, "#ffffff", Align::Left);
  bar(ctx, W - 300, 46, 272, 8, G::progress(), "#3ac8ff", "#ffffff");
  // boss bar
  if (G::boss && G::boss->entered) {
    G::Boss& b = *G::boss;
    txt(ctx, b.name, W / 2, 26, 18, "#ff8a6a");
    bar(ctx, W / 2 - 260, 40, 520, 12, b.hp / b.maxHp, "#ff3a3a", "#ffb36a");
    if (b.vulnMul < 1) txt(ctx, "SHIELDED \xE2\x80\x93 DESTROY THE GUARDS", W / 2, 66, 13, "rgba(150,220,255,0.9)");
  }
}
static void drawPhaseOverlay(Canvas& ctx) {
  float t = G::phaseT;
  if (G::phase == G::INTRO) {
    float a = t < 0.5f ? t / 0.5f : t > 2.4f ? std::max(0.f, (3 - t) / 0.6f) : 1;
    ctx.globalAlpha(a);
    glowTxt(ctx, "STAGE " + std::to_string(G::run.level + 1), W / 2, H / 2 - 40, 64, "#ffffff", "rgba(40,200,255,0.9)", 24);
    ctx.globalAlpha(a);
    txt(ctx, upper(G::L->name), W / 2, H / 2 + 20, 28, "#ffd27a");
    if (!G::L->sub.empty()) txt(ctx, G::L->sub, W / 2, H / 2 + 62, 18, "#ff8a7a");
    ctx.globalAlpha(1);
  } else if (G::phase == G::WARNING) {
    float a = 0.5f + 0.5f * std::sin(t * 10);
    ctx.fillStyle(rgba(255, 0, 0, 0.12f * a)); ctx.fillRect(0, 0, W, H);
    ctx.fillStyle(rgba(255, 40, 40, 0.6f * a)); ctx.fillRect(0, H / 2 - 70, W, 4); ctx.fillRect(0, H / 2 + 66, W, 4);
    glowTxt(ctx, "WARNING", W / 2, H / 2 - 18, 72, rgba(255, 120 + (int)(80 * a), (int)(100 * a), 1), "rgba(255,0,0,0.9)", 26);
    txt(ctx, "HUGE ENEMY APPROACHING", W / 2, H / 2 + 38, 22, "#ffd0d0");
  } else if (G::phase == G::CLEAR && t > 2) {
    float a = std::min(1.f, (t - 2) / 0.5f);
    const G::ClearBonus& cb = G::clearBonus;
    ctx.globalAlpha(a);
    panel(ctx, W / 2 - 300, H / 2 - 150, 600, 300, 0.75f);
    glowTxt(ctx, "STAGE CLEAR", W / 2, H / 2 - 100, 48, "#ffffff", "rgba(40,200,255,0.9)", 22);
    ctx.globalAlpha(a);
    std::vector<std::pair<std::string, std::string>> rows = {
      {"Boss bonus", U::fmt(cb.boss)}, {"Enemies destroyed", std::to_string((int)std::lround(cb.ratio * 100)) + " %"},
      {"Hunter bonus", U::fmt(G::run.cheated ? 0 : cb.perfect)}, {"Credits", U::fmt((double)G::run.credits)}};
    for (int i = 0; i < 4; i++) {
      txt(ctx, rows[i].first, W / 2 - 240, H / 2 - 40 + i * 38.f, 22, "rgba(190,225,240,0.9)", Align::Left, 600, BODY);
      txt(ctx, rows[i].second, W / 2 + 240, H / 2 - 40 + i * 38.f, 22, "#fff7b0", Align::Right, 700);
    }
    if (t > 4) txtc(ctx, "Press fire to continue", W / 2, H / 2 + 125, 18, rgba(170, 210, 230, 0.5f + 0.4f * std::sin(t * 5)), Align::Center, 600, BODY);
    ctx.globalAlpha(1);
  }
  if (G::gameOverT > 0) {
    float a = std::min(1.f, (3 - G::gameOverT) / 0.6f);
    ctx.globalAlpha(a);
    glowTxt(ctx, "GAME OVER", W / 2, H / 2, 80, "#ffffff", "rgba(255,60,60,0.9)", 30);
    ctx.globalAlpha(1);
  }
}

struct Play : State {
  bool paused = false, bonusDone = false, done = false;
  float t = 0;
  Menu pauseMenu;
  Play() {
    pauseMenu.items = {
      item("RESUME", [this] { paused = false; }),
      item("OPTIONS", [] { StateArg a; a.back = "play"; Main::setState("options", a); }),
      item("QUIT TO TITLE", [this] { paused = false; Main::setCursor(true); Main::setState("title"); }),
    };
    pauseMenu.x = W / 2; pauseMenu.y = 330;
  }
  void enter(const StateArg& a) override {
    if (a.resume) { paused = true; return; }
    paused = false; t = 0; bonusDone = false; done = false;
    G::startLevel(a.level);
    G::onGameOver = [] { Main::setState("gameover"); };
  }
  void pause() { if (!paused && G::gameOverT <= 0) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); } }
  void finishLevel() {
    if (done) return;
    done = true;
    if (G::run.level >= (int)G::LEVELS.size() - 1) Main::setState("ending");
    else { G::run.next = G::run.level + 1; Main::setState("shop"); }
  }
  void input(float) override {
    if (paused) {
      if (I::hit("pause") || I::hit("back")) { paused = false; return; }
      menuInput(pauseMenu);
      return;
    }
    if (I::hit("pause")) { pause(); return; }
    // cheat mode: G (or Select on a gamepad) skips to the next stage, after the last one to the ending
    if (G::cheat && (I::pressed.count("KeyG") || I::pad.pressed.count(8))) { if (!done) { A::sfx("menuOk"); finishLevel(); } return; }
    if (I::hit("formation") || I::mouse.rclicked || I::mouse.wheel) G::cycleFormation();
    if (I::hit("bomb") || I::mouse.mclicked) G::useNova();
    if (G::phase == G::CLEAR && G::phaseT > 4 && (I::hit("confirm") || I::mouse.clicked)) finishLevel();
  }
  void update(float dt) override {
    Main::setCursor(paused || !G::mouseMode);
    if (paused) return;
    t += dt;
    if (G::phase != G::CLEAR) done = false;
    G::update(dt);
    if (Main::state != "play") return;
    if (G::phase == G::CLEAR) {
      if (!bonusDone && G::phaseT > 2) {
        bonusDone = true;
        float ratio = G::stats.spawned ? (float)G::stats.killed / G::stats.spawned : 0;
        G::clearBonus.ratio = std::min(1.f, ratio);
        G::clearBonus.perfect = ratio >= 0.9f ? 10000 : ratio >= 0.75f ? 5000 : 0;
        if (G::clearBonus.perfect) G::addScore(G::clearBonus.perfect);
      }
      if (G::phaseT > 10) finishLevel();
    } else bonusDone = false;
  }
  void draw(Canvas& ctx) override {
    G::draw(ctx);
    drawHUD(ctx);
    drawPhaseOverlay(ctx);
    if (G::mouseMode && !paused && !G::player.dead) {
      const I::Mouse& m = I::mouse;
      ctx.strokeStyle("rgba(160,240,255,0.7)"); ctx.lineWidth(1.5);
      ctx.beginPath(); ctx.arc(m.x, m.y, 10, 0, TAU); ctx.moveTo(m.x - 16, m.y); ctx.lineTo(m.x - 6, m.y); ctx.moveTo(m.x + 6, m.y); ctx.lineTo(m.x + 16, m.y); ctx.stroke();
    }
    if (paused) {
      ctx.fillStyle("rgba(0,8,16,0.7)"); ctx.fillRect(0, 0, W, H);
      glowTxt(ctx, "PAUSED", W / 2, 240, 64, "#e8fbff", "rgba(40,200,255,0.8)");
      menuDraw(ctx, pauseMenu, t + (float)nowS());
    }
  }
};
void pausePlay() { auto* p = dynamic_cast<Play*>(stateMap()["play"].get()); if (p && Main::state == "play") p->pause(); }
bool playPaused() {
  if (Main::state == "options") return optionsFromPlay;  // options opened from the pause menu
  if (Main::state != "play") return false;
  auto* p = dynamic_cast<Play*>(stateMap()["play"].get()); return p && p->paused;
}

/* ---------- game over, victory, name entry ---------- */
static void afterGame() {
  int rank = G::run.cheated ? -1 : HS::rank(G::run.score);
  Main::setState(rank >= 0 ? "nameentry" : "highscores");
}
struct GameOver : State {
  float t = 0;
  void enter(const StateArg&) override { t = 0; A::jingle("gameover"); A::say("Game over", true); Main::setCursor(true); }
  void input(float) override { if (t > 1.2f && (I::hit("confirm") || I::mouse.clicked || I::hit("back"))) afterGame(); }
  void update(float dt) override { t += dt; G::t += dt; Fx::update(dt); if (t > 7) afterGame(); }
  void draw(Canvas& ctx) override {
    if (!G::L) G::startLevel(0);  // only reachable via --state gameover in test mode
    G::draw(ctx);
    ctx.fillStyle(rgba(0, 6, 12, std::min(0.75f, t * 0.5f))); ctx.fillRect(0, 0, W, H);
    glowTxt(ctx, "GAME OVER", W / 2, H / 2 - 60, 84, "#ffffff", "rgba(255,60,60,0.9)", 30);
    txt(ctx, "FINAL SCORE", W / 2, H / 2 + 30, 18, "#7fe6ff");
    txt(ctx, U::fmt(G::run.score), W / 2, H / 2 + 70, 44, "#fff7b0", Align::Center, 900);
    txt(ctx, "Reached stage " + std::to_string(G::run.level + 1) + ": " + G::L->name, W / 2, H / 2 + 120, 22, "rgba(200,230,245,0.85)", Align::Center, 600, BODY);
  }
};
struct Victory : State {
  float t = 0, tune = 0;
  double bonus = 0;
  void enter(const StateArg&) override {
    t = 0;
    G::Run& run = r();
    run.level = (int)G::LEVELS.size();  // all stages done (shown as "ALL")
    bonus = run.cheated ? 0 : (run.lives + 1) * 10000.0;
    if (bonus > 0) G::addScore(bonus);
    tune = A::jingle("victory");
    if (tune <= 0) tune = 4.5f;
    A::say("Mission accomplished!");
    Main::setCursor(true);
    Fx::clear();
  }
  void input(float) override { if (t > 2.5f && (I::hit("confirm") || I::mouse.clicked)) afterGame(); }
  void update(float dt) override {
    t += dt; backdrop.update(dt);
    // after the victory tune the title music
    if (tune > 0 && t > tune) { tune = 0; A::playSong("title"); }
    if (U::random() < dt * 3) Fx::explode(U::rand(150, W - 150), U::rand(120, H - 260), U::rand(18, 50), Fx::tinted(U::pick(std::vector<Rgb>{Rgb(120, 220, 255), Rgb(255, 140, 255), Rgb(255, 220, 120), Rgb(140, 255, 180)})));
    Fx::shake = 0;
  }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx, "coral");
    glowTxt(ctx, "MISSION COMPLETE", W / 2, 170, 64, "#ffffff", "rgba(40,200,255,0.9)", 28);
    wrap(ctx, "The Omega Heart has stopped beating. Its machines in the deep zone fall silent, and the oceans are safe again \xE2\x80\x93 for now.", W / 2 - 330, 250, 660, 30, 24);
    panel(ctx, W / 2 - 260, 340, 520, 200, 0.7f);
    txt(ctx, "Fleet bonus", W / 2 - 220, 380, 22, "rgba(190,225,240,0.9)", Align::Left, 600, BODY);
    txt(ctx, U::fmt(bonus), W / 2 + 220, 380, 22, "#fff7b0", Align::Right);
    txt(ctx, "FINAL SCORE", W / 2, 440, 18, "#7fe6ff");
    txt(ctx, U::fmt(G::run.score), W / 2, 485, 44, "#fff7b0", Align::Center, 900);
    if (t > 2.5f) txtc(ctx, "Press fire to continue", W / 2, 570, 20, rgba(170, 210, 230, 0.5f + 0.4f * std::sin(t * 5)), Align::Center, 600, BODY);
  }
};
static const std::vector<std::string> KEYS = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
struct NameEntry : State {
  float t = 0;
  std::string name;
  int sel = 0, rnk = 0;
  struct Cell { std::string ch; float x, y, w, h; };
  std::vector<Cell> cells() const {
    std::vector<Cell> out;
    for (int rr = 0; rr < 4; rr++) for (int c = 0; c < 10; c++) out.push_back({std::string(1, KEYS[rr][c]), W / 2 - 330 + c * 66.f, 330 + rr * 62.f, 58, 52});
    out.push_back({"DEL", W / 2 - 330, 330 + 4 * 62, 190, 52});
    out.push_back({"SAVE", W / 2 - 124, 330 + 4 * 62, 250, 52});
    out.push_back({"SKIP", W / 2 + 142, 330 + 4 * 62, 190, 52});
    return out;
  }
  void enter(const StateArg&) override { t = 0; name = Store::getStr("lastName", ""); sel = 0; rnk = HS::rank(G::run.score); A::playSong("title"); Main::setCursor(true); }
  void press(const std::string& ch) {
    if (ch == "DEL") { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    else if (ch == "SAVE") save();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (name.size() < 10) { name += ch; A::sfx("menuMove"); }
  }
  void save() {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(0, 1);
    if (n.empty()) n = "PILOT";
    Store::set("lastName", n);
    int pos = HS::add(n, G::run.score, G::run.level + 1);
    A::sfx("buy");
    StateArg a; a.mark = pos;
    Main::setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      std::string c = upper(ch);
      bool okc = c.size() == 1 && (std::isalnum((unsigned char)c[0]) || c[0] == ' ' || c[0] == '.' || c[0] == '-' || c[0] == '!');
      if (okc && name.size() < 10) { name += c; A::sfx("menuMove"); }
    }
    if (I::pressed.count("Backspace")) { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    auto cs = cells();
    int s = sel;
    auto rowOf = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto colOf = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    auto nav = [](const char* d) {
      static const std::map<std::string, std::pair<const char*, int>> M = {{"up", {"ArrowUp", 12}}, {"down", {"ArrowDown", 13}}, {"left", {"ArrowLeft", 14}}, {"right", {"ArrowRight", 15}}};
      auto& e = M.at(d);
      return I::rep.count(e.first) || I::pad.dir.count(d) || I::pad.pressed.count(e.second);
    };
    if (nav("right")) s = s >= 40 ? 40 + ((s - 40 + 1) % 3) : rowOf(s) * 10 + ((colOf(s) + 1) % 10);
    if (nav("left")) s = s >= 40 ? 40 + ((s - 40 + 2) % 3) : rowOf(s) * 10 + ((colOf(s) + 9) % 10);
    if (nav("down")) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)std::floor(colOf(s) / 3.4f)) : s + 10;
    if (nav("up")) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)std::floor(s / 3.4f)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    const I::Mouse& m = I::mouse;
    int hi = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (inRect(m, cs[i].x, cs[i].y, cs[i].w, cs[i].h)) hi = i;
    if (m.moved && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (m.clicked && hi >= 0)) press(cs[sel].ch);
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx);
    ctx.fillStyle("rgba(0,10,20,0.72)"); ctx.fillRect(0, 0, W, H);
    glowTxt(ctx, "NEW HIGHSCORE", W / 2, 80, 56, "#ffffff", "rgba(255,200,80,0.9)", 26);
    txt(ctx, "Rank " + std::to_string(rnk + 1) + " with " + U::fmt(G::run.score) + " points", W / 2, 140, 26, "#fff7b0", Align::Center, 700, BODY);
    txt(ctx, "Enter your name to join the highscore list \xE2\x80\x93 or skip it.", W / 2, 176, 22, "rgba(200,230,245,0.85)", Align::Center, 600, BODY);
    panel(ctx, W / 2 - 260, 210, 520, 80, 0.75f);
    std::string cur = (int)std::floor(t * 2.5f) % 2 ? "_" : " ";
    txt(ctx, name + (name.size() < 10 ? cur : ""), W / 2, 252, 40, "#ffffff", Align::Center, 900);
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      const Cell& c = cs[i];
      bool s = i == sel;
      ctx.fillStyle(s ? "rgba(60,200,255,0.55)" : c.ch.size() > 1 ? "rgba(255,170,60,0.25)" : "rgba(10,40,60,0.75)");
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 8); ctx.fill();
      ctx.strokeStyle(s ? "#c8f6ff" : "rgba(120,220,255,0.3)"); ctx.lineWidth(s ? 2 : 1); ctx.stroke();
      txt(ctx, c.ch == " " ? "\xE2\x90\xA3" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 1 ? 20.f : 24.f, "#ffffff");
    }
    txt(ctx, "Type with the keyboard \xC2\xB7 Enter saves \xC2\xB7 Esc skips \xC2\xB7 Gamepad: A types, B deletes, Start saves", W / 2, H - 30, 18, "rgba(170,210,230,0.7)", Align::Center, 500, BODY);
  }
};

void UI::init() {
  initShop();
  auto& m = stateMap();
  m["title"] = std::make_unique<Title>();
  m["story"] = std::make_unique<Story>();
  m["options"] = std::make_unique<Options>();
  m["controls"] = std::make_unique<Controls>();
  m["highscores"] = std::make_unique<Highscores>();
  m["shop"] = std::make_unique<Shop>();
  m["bay"] = std::make_unique<Bay>();
  m["play"] = std::make_unique<Play>();
  m["gameover"] = std::make_unique<GameOver>();
  m["victory"] = std::make_unique<Victory>();
  m["nameentry"] = std::make_unique<NameEntry>();
  initEnding();
}
