#include <SDL3/SDL.h>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <set>
#include <sstream>
#include "audio.h"
#include "input.h"
#include "states.h"
#include "store.h"
#include "world.h"
#include "prof.h"

namespace A = Audio;
namespace I = Input;
using U::TAU;
using U::PI;
static const float W = U::W, H = U::H, PX = G::PX;

/* ---------- text helpers ---------- */
static void txt(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, Align align = Align::Center, int weight = 700, Family fam = Family::Orbitron) {
  ctx.font(weight, size, fam); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
static void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center, int weight = 700, Family fam = Family::Orbitron) {
  txt(ctx, s, x, y, size, css(color), align, weight, fam);
}
static const Family BODY = Family::Rajdhani;
static void glowTxt(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, const char* glow, float blur = 18, Align align = Align::Center) {
  ctx.save(); ctx.shadow(css(glow), blur); txt(ctx, s, x, y, size, color, align, 900); ctx.restore();
}
static void glowTxt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, const char* glow, float blur = 18, Align align = Align::Center) {
  glowTxt(ctx, s, x, y, size, css(color), glow, blur, align);
}
static void panel(Canvas& ctx, float x, float y, float w, float h, float alpha = 0.72f, BLRgba32 border = css("rgba(255,190,110,0.35)")) {
  ctx.fillStyle(rgba(18, 10, 6, alpha));
  ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
  ctx.strokeStyle(border); ctx.lineWidth(1.5); ctx.stroke();
}
static bool inRect(const I::Mouse& m, float x, float y, float w, float h) { return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
static float wrap(Canvas& ctx, const std::string& s, float x, float y, float w, float lh, float size, BLRgba32 color = css("rgba(240,230,215,0.95)"), Align align = Align::Left) {
  ctx.font(600, size, BODY); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color);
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
static double nowS() { return SDL_GetTicks() / 1000.0; }
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }

/* ---------- animated backdrop ---------- */
struct Backdrop {
  float dist = 0, t = 0;
  bool hasWalls = false;
  Walls walls;
  struct Ship { float x, y, vy; std::string spr; float a; };
  std::vector<Ship> ships;
  void update(float dt) {
    if (!hasWalls) { walls = makeWalls(77, {30, 120, 500}); hasWalls = true; }
    t += dt; dist += 60 * dt;
    if (U::random() < dt * 0.9f) ships.push_back({U::rand(140, W - 140), -40, U::rand(50, 110), U::pick(std::vector<std::string>{"tribug", "ammo", "jelly", "fly", "spore"}), U::rand(-0.3f, 0.3f)});
    for (auto& s : ships) s.y += s.vy * dt;
    ships.erase(std::remove_if(ships.begin(), ships.end(), [](const Ship& s) { return s.y >= H + 60; }), ships.end());
    Fx::update(dt);
  }
  void draw(Canvas& ctx, const char* theme = nullptr, float dark = 0.55f) {
    if (!hasWalls) update(0);
    auto pic = Gfx::bg.find("title");
    if (pic != Gfx::bg.end() && !theme) {
      // title picture, slowly drifting
      float z = 1.04f + 0.02f * std::sin(t * 0.11f);
      ctx.save(); ctx.translate(W / 2 + std::sin(t * 0.17f) * 10, H / 2); ctx.scale(z, z);
      ctx.drawImage(pic->second, -W / 2, -H / 2, W, H);
      ctx.restore();
      Fx::draw(ctx);
      ctx.fillStyle(rgba(0, 0, 0, dark)); ctx.fillRect(0, 0, W, H);
      return;
    }
    std::string th = theme ? theme : "ocean";
    if (!Gfx::tiles.count(th)) th = "ocean";
    float k = W / G::PW;
    ctx.save();
    ctx.scale(k, k);
    ctx.translate(0, -(k * H - H) / 2 / k);
    Gfx::drawBackground(ctx, th, dist, t);
    Gfx::drawWalls(ctx, th, dist, walls, t);
    ctx.restore();
    for (auto& s : ships) { ctx.globalAlpha(0.5); Gfx::draw(ctx, s.spr, s.x, s.y, s.a, 0.9f); ctx.globalAlpha(1); }
    Fx::draw(ctx);
    ctx.fillStyle("rgba(0,0,0,0.25)"); ctx.fillRect(0, 0, W, H);
  }
};
static Backdrop backdrop;

/* ---------- menus ---------- */
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int, bool)> adjust;
};
struct Menu { std::vector<Item> items; int sel = 0; float x, y, w = 420, h = 50, gap = 10; };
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
      ctx.fillStyle(linear(x, 0, x + m.w, 0).stop(0, "rgba(255,150,40,0)").stop(0.5, rgba(255, 150, 40, 0.38f + 0.1f * std::sin(t * 5))).stop(1, "rgba(255,150,40,0)"));
      ctx.fillRect(x, y, m.w, m.h);
      ctx.strokeStyle("rgba(255,220,160,0.85)"); ctx.lineWidth(1.5);
      ctx.beginPath(); ctx.moveTo(x + 40, y); ctx.lineTo(x + m.w - 40, y); ctx.moveTo(x + 40, y + m.h); ctx.lineTo(x + m.w - 40, y + m.h); ctx.stroke();
    }
    txt(ctx, m.items[i].label(), m.x, y + m.h / 2 + 1, sel ? 25.f : 22.f, sel ? "#ffffff" : "rgba(240,220,195,0.85)");
  }
}
static Item item(std::string label, std::function<void()> action) { Item i; i.label = [label] { return label; }; i.action = std::move(action); return i; }

/* ---------- highscores ---------- */
struct HSE { std::string name; double score; int stage; std::string date; };
namespace HS {
static std::vector<HSE> defaults() {
  std::vector<std::pair<const char*, double>> d = {{"TRILOBYTE", 150000}, {"AMBER", 120000}, {"RAPTOR", 95000}, {"NAUTILUS", 75000}, {"FERN", 55000}, {"MAMMOTH", 40000}, {"SPORE", 28000}, {"SILT", 18000}, {"FOSSIL", 10000}, {"CELL", 5000}};
  std::vector<HSE> l;
  for (int i = 0; i < 10; i++) l.push_back({d[i].first, d[i].second, i < 2 ? 4 : i < 5 ? 3 : i < 8 ? 2 : 1, ""});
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
  HSE e{name, score, stage, d};
  // new entries go after older ones with the same score, as with a stable sort
  size_t pos = 0;
  while (pos < l.size() && l[pos].score >= score) pos++;
  l.insert(l.begin() + pos, e);
  if (l.size() > 10) l.resize(10);
  std::ostringstream o;
  for (auto& x : l) o << x.name << '\t' << (long long)x.score << '\t' << x.stage << '\t' << x.date << '\n';
  Store::set("scores", o.str());
  return pos < 10 ? (int)pos : -1;
}
}  // namespace HS

/* ---------- logo ---------- */
static void drawLogo(Canvas& ctx, float t, float y, float size = 118) {
  const Img* L = Gfx::get("logo");
  if (!L) return;
  float k = size / 118 * (1 + 0.012f * std::sin(t * 2));
  ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(90, 150, 255), W / 2, y, 330 * k, 0.16f + 0.05f * std::sin(t * 2)); ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "logo", W / 2, y, 0, k);
  // a glint running over the chrome
  float gx = std::fmod(t * 260, W + 600) - 300;
  ctx.save(); ctx.comp(Comp::Lighter);
  Gfx::glowAt(ctx, Rgb(255, 255, 255), gx, y - L->h * k * 0.2f, 26, 0.6f * 0.5f, true);
  ctx.restore();
  txt(ctx, "T H E   S E C O N D   E V O L U T I O N", W / 2, y + L->h / 2 * k + 26, 22, "rgba(140,230,255,0.95)");
}

/* ---------- boot ---------- */
struct Boot : State {
  float t = 0;
  void enter(const StateArg&) override { t = 0; }
  void input(float) override { if (t > 0.2f && (!I::pressed.empty() || I::mouse.clicked || !I::pad.pressed.empty())) Main::setState("title"); }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx, nullptr, 0.25f);
    drawLogo(ctx, t, H / 2 - 70);
    txt(ctx, "PRESS ANY KEY OR CLICK", W / 2, H / 2 + 110, 24, rgba(255, 240, 220, 0.55f + 0.45f * std::sin(t * 4)));
    txt(ctx, "Keyboard · Mouse · Gamepad", W / 2, H / 2 + 150, 20, "rgba(240,220,190,0.75)", Align::Center, 500, BODY);
  }
};

/* ---------- title ---------- */
struct Title : State {
  float t = 0, idle = 0;
  Menu menu;
  Title() {
    menu.items = {
      item("START GAME", [] { G::newRun(); StateArg a; a.next = [] { StateArg p; p.level = 0; p.half = 0; Main::setState("play", p); }; Main::setState("story", a); }),
      item("STORY", [] { Main::setState("story"); }),
      item("HIGHSCORES", [] { Main::setState("highscores"); }),
      item("OPTIONS", [] { StateArg a; a.back = "title"; Main::setState("options", a); }),
      item("CONTROLS", [] { Main::setState("controls"); }),
      item("QUIT", [] { Main::quit(); }),
    };
    menu.x = W / 2; menu.y = 336; menu.h = 48; menu.gap = 8;
  }
  void enter(const StateArg&) override { t = 0; idle = 0; A::playSong("title"); Main::setCursor(true); }
  void input(float) override {
    if (!I::pressed.empty() || I::mouse.moved || !I::pad.pressed.empty() || !I::pad.dir.empty()) idle = 0;
    menuInput(menu);
  }
  void update(float dt) override { t += dt; idle += dt; backdrop.update(dt); if (idle > 30) { StateArg a; a.attract = true; Main::setState("highscores", a); } }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx, nullptr, 0.3f);
    ctx.fillStyle(radial(W / 2, 430, 40, W / 2, 430, 330).stop(0, "rgba(0,0,0,0.55)").stop(1, "rgba(0,0,0,0)")); ctx.fillRect(0, 230, W, 420);
    drawLogo(ctx, t, 150);
    menuDraw(ctx, menu, t);
    txt(ctx, "An homage to the Amiga classic Xenon 2 (1989). All graphics, music and code are original.", W / 2, H - 30, 17, "rgba(240,220,190,0.6)", Align::Center, 500, BODY);
    txt(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 14, H - 10, 13, "rgba(240,220,190,0.6)", Align::Right, 500, BODY);
  }
};

/* ---------- story ---------- */
static const std::vector<std::string> STORY = {
  "Long before the first fish crawled onto land, a seed fell to Earth from the stars. The ASTRAL SEED was beaten once: its time rifts were closed, its beasts destroyed. But a seed only has to survive.",
  "Now it has woken again, stronger than before. It tears new rifts into time and sends its spawn into every age \xE2\x80\x93 the first ocean, the fossil seas, the spore jungles, the ice, the fire and the machines \xE2\x80\x93 to bend evolution towards a world that belongs to it alone.",
  "You fly the last time fighter of the Chronos Institute. Professor Hal Voss sends you through the rifts, age by age, all the way to the Seed itself.",
  "In every age the same strange trader is waiting for you: Krix, trader of all ages. Nobody knows how he gets there. He takes credits \xE2\x80\x93 and he never misses a sale.",
};
// number of characters (code points) of a UTF-8 string, and its first n characters
static size_t ulen(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
static std::string uprefix(const std::string& s, size_t n) {
  size_t i = 0, k = 0;
  while (i < s.size() && k < n) { i++; while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) i++; k++; }
  return s.substr(0, i);
}
struct Story : State {
  float t = 0, full = 9;
  std::function<void()> next;
  void enter(const StateArg& a) override { t = 0; next = a.next; A::playSong("title"); }
  void input(float) override {
    if (t > 0.4f && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) {
      // the first press shows the whole text, the second goes on
      if (t < full) { t = full; return; }
      A::sfx("menuOk");
      if (next) { auto n = next; n(); } else Main::setState("title");
    }
  }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx, nullptr, 0.74f);
    glowTxt(ctx, "THE ASTRAL SEED", W / 2, 80, 48, "#fff6e8", "rgba(255,130,30,0.85)", 22);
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
    txt(ctx, t < full ? "Press fire to show all" : next ? "Press fire \xE2\x80\x93 into the first rift" : "Press fire to return", W / 2, H - 40, 20, rgba(240, 220, 190, a), Align::Center, 600, BODY);
  }
};

/* ---------- options ---------- */
static std::string bars(int n) { std::string s; for (int i = 0; i < 10; i++) s += i < n ? "\xE2\x96\xAE" : "\xE2\x96\xAF"; return s; }
struct Play;
static Play* playState = nullptr;
static void drawPlayWorld(Canvas& ctx);
static bool optionsFromPlay = false;
struct Options : State {
  float t = 0;
  std::string back = "title";
  Menu menu;
  Options() {
    Item m; m.label = [] { return "MUSIC  " + bars(A::musicLvl); };
    m.adjust = [](int d, bool wrap) { int v = A::musicLvl + d; if (wrap && v > 10) v = 0; A::setMusicLvl((int)U::clamp((float)v, 0, 10)); A::sfx("menuMove"); };
    Item s; s.label = [] { return "SOUND  " + bars(A::sfxLvl); };
    s.adjust = [](int d, bool wrap) { int v = A::sfxLvl + d; if (wrap && v > 10) v = 0; A::setSfxLvl((int)U::clamp((float)v, 0, 10)); A::sfx("credit"); };
    Item v; v.label = [] { return std::string("VOICE  ") + (A::voiceOn ? "ON" : "OFF"); };
    v.adjust = [](int, bool) { A::setVoice(!A::voiceOn); A::sfx("menuMove"); if (A::voiceOn) A::say("Voice on"); };
    Item sh; sh.label = [] { return std::string("SCREEN SHAKE  ") + (Main::shakeOn ? "ON" : "OFF"); };
    sh.adjust = [](int, bool) { Main::shakeOn = !Main::shakeOn; Store::setBool("shake", Main::shakeOn); A::sfx("menuMove"); };
    Item sc; sc.label = [] { return std::string("SCANLINES  ") + (Main::scanlines ? "ON" : "OFF"); };
    sc.adjust = [](int, bool) { Main::scanlines = !Main::scanlines; Store::setBool("scanlines", Main::scanlines); A::sfx("menuMove"); };
    Item fs; fs.label = [] { return std::string("FULLSCREEN  ") + (Main::isFullscreen() ? "ON" : "OFF"); };
    fs.action = [] { Main::toggleFullscreen(); };
    menu.items = {m, s, v, sh, sc, fs, item("BACK", [this] { leave(); })};
    menu.x = W / 2; menu.y = 210; menu.w = 560; menu.h = 46; menu.gap = 8;
  }
  void enter(const StateArg& a) override { t = 0; back = a.back.empty() ? "title" : a.back; menu.sel = 0; optionsFromPlay = back == "play"; }
  void leave() { if (back == "play") { StateArg a; a.resume = true; Main::setState("play", a); } else Main::setState(back); }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } menuInput(menu); }
  void update(float dt) override { t += dt; if (back != "play") backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    if (back == "play") { drawPlayWorld(ctx); ctx.fillStyle("rgba(10,4,0,0.72)"); ctx.fillRect(0, 0, W, H); } else backdrop.draw(ctx);
    glowTxt(ctx, "OPTIONS", W / 2, 124, 54, "#fff6e8", "rgba(255,130,30,0.8)");
    menuDraw(ctx, menu, t);
    txt(ctx, "\xE2\x97\x80 \xE2\x96\xB6 to change \xC2\xB7 F fullscreen \xC2\xB7 M mute", W / 2, H - 50, 20, "rgba(240,220,190,0.7)", Align::Center, 500, BODY);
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
    glowTxt(ctx, "CONTROLS", W / 2, 80, 52, "#fff6e8", "rgba(255,130,30,0.8)");
    using Rows = std::vector<std::pair<std::string, std::string>>;
    std::vector<std::pair<std::string, Rows>> cols = {
      {"KEYBOARD", {{"Move", "Arrow keys / WASD"}, {"Fire (hold)", "Space / J / Y"}, {"Smart bomb", "C / L / B / X"}, {"Pause", "P / Esc"}, {"Fullscreen", "F"}, {"Mute", "M"}}},
      {"MOUSE", {{"Move", "Ship follows the pointer"}, {"Fire (hold)", "Left button"}, {"Smart bomb", "Right button"}, {"Menus", "Point and click"}}},
      {"GAMEPAD", {{"Move", "Left stick / D-pad"}, {"Fire (hold)", "A / RT"}, {"Smart bomb", "B / X / LT"}, {"Pause", "Start"}}},
    };
    for (size_t c = 0; c < cols.size(); c++) {
      float x = 70 + c * 390.f;
      panel(ctx, x, 130, 370, 330);
      txt(ctx, cols[c].first, x + 185, 162, 24, "#ffc060");
      for (size_t i = 0; i < cols[c].second.size(); i++) {
        txt(ctx, cols[c].second[i].first, x + 22, 204 + i * 44.f, 18, "rgba(240,215,180,0.75)", Align::Left, 600, BODY);
        txt(ctx, cols[c].second[i].second, x + 22, 226 + i * 44.f, 22, "#ffffff", Align::Left, 700, BODY);
      }
    }
    panel(ctx, 70, 478, W - 140, 150, 0.72f);
    const char* lines[] = {
      "Fly through eight ages of evolution. Every stage has a trading post in the middle and at the end.",
      "Collect the golden credits and buy add-ons: side and rear shots, cannons, lasers, missiles, electro balls,",
      "drones, mines, zappers and more \xE2\x80\x93 they all fire at the same time. Losing a ship costs one add-on.",
      "Capsules: P power \xC2\xB7 W random weapon \xC2\xB7 S speed \xC2\xB7 H health \xC2\xB7 B bomb \xC2\xB7 O overdrive (all weapons at full power).",
    };
    for (int i = 0; i < 4; i++) txt(ctx, lines[i], W / 2, 506 + i * 30.f, 20, "rgba(245,235,220,0.95)", Align::Center, 600, BODY);
    txt(ctx, "Press any button to return", W / 2, H - 40, 20, rgba(240, 220, 190, 0.5f + 0.3f * std::sin(t * 4)), Align::Center, 600, BODY);
  }
};

/* ---------- highscore screen ---------- */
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
    glowTxt(ctx, "HIGHSCORES", W / 2, 80, 52, "#fff6e8", "rgba(255,130,30,0.8)");
    panel(ctx, W / 2 - 380, 130, 760, 510, 0.78f);
    txt(ctx, "RANK", W / 2 - 330, 160, 16, "#ffc060", Align::Left);
    txt(ctx, "NAME", W / 2 - 220, 160, 16, "#ffc060", Align::Left);
    txt(ctx, "STAGE", W / 2 + 110, 160, 16, "#ffc060");
    txt(ctx, "SCORE", W / 2 + 340, 160, 16, "#ffc060", Align::Right);
    auto l = HS::list();
    for (size_t i = 0; i < l.size(); i++) {
      float y = 206 + i * 42.f;
      bool hl = (int)i == mark;
      if (hl) { ctx.fillStyle(rgba(255, 150, 40, 0.22f + 0.12f * std::sin(t * 6))); ctx.fillRect(W / 2 - 360, y - 19, 720, 38); }
      const char* col = hl ? "#fff7b0" : i < 3 ? "#ffd27a" : "#f6ece0";
      txt(ctx, std::to_string(i + 1) + ".", W / 2 - 330, y, 22, col, Align::Left);
      txt(ctx, l[i].name, W / 2 - 220, y, 22, col, Align::Left);
      txt(ctx, l[i].stage > 8 ? "ALL" : std::to_string(l[i].stage), W / 2 + 110, y, 22, col);
      txt(ctx, U::fmt(l[i].score), W / 2 + 340, y, 22, col, Align::Right);
    }
    txt(ctx, "Scores are saved on this computer.", W / 2, H - 40, 18, "rgba(240,220,190,0.6)", Align::Center, 500, BODY);
  }
};

/* ---------- trading post ---------- */
struct ShopItem { std::string id, name, kind; std::vector<int> prices; int price = 0; std::string desc; };
static const std::vector<ShopItem> SHOP = {
  {"main", "Power Up", "", {0, 3000, 6000, 10000, 15000}, 0, "More barrels for the main blaster (5 levels)."},
  {"side", "Side Shot", "", {4000, 7000}, 0, "Fires to the left and right; level 2 adds diagonal shots."},
  {"rear", "Rear Shot", "", {3000, 5000}, 0, "Protects your tail; level 2 fires a spread to the rear."},
  {"cannon", "Cannon", "", {6000, 9000, 13000}, 0, "Slow heavy plasma shells that punch through several enemies."},
  {"laser", "Laser", "", {7000, 11000, 16000}, 0, "Fast piercing beams from the wing tips; up to three emitters."},
  {"homing", "Homing Missiles", "", {8000, 12000, 16000}, 0, "Missiles that seek the nearest enemy. Two more with each level."},
  {"electro", "Electro Balls", "", {6000, 10000}, 0, "Energy balls orbit your ship, burn enemies and block shots."},
  {"drone", "Drones", "", {7000, 11000}, 0, "Little escorts that follow your path and fire along."},
  {"mines", "Mines", "", {4000, 7000}, 0, "Drops proximity mines behind you. Great against pursuers."},
  {"zapper", "Zapper", "", {9000, 14000}, 0, "Lightning that hits the nearest enemy; level 2 jumps to more."},
  {"rapid", "Rapid Fire", "", {5000, 9000}, 0, "All guns fire 15 % faster per level."},
  {"speed", "Speed Up", "", {2000, 3500, 5000}, 0, "A faster ship. Three levels."},
  {"armor", "Armour", "", {5000, 8000}, 0, "+30 maximum energy per level."},
  {"health", "Health", "health", {}, 2000, "Repairs your ship completely."},
  {"bomb", "Smart Bomb", "bomb", {}, 3000, "Clears all enemy shots and damages everything on screen (max. 5)."},
  {"over", "Overdrive", "over", {}, 12000, "All weapons at full power for the first 20 seconds of the next stage."},
  {"life", "Extra Life", "life", {}, 15000, "One more ship (max. 9)."},
};
struct ItemState { std::string status = "buy", note; int price = 0, sell = 0; };
static ItemState itemState(const ShopItem& it) {
  G::Run& run = G::run;
  ItemState s;
  if (it.kind.empty()) {
    int c = run.w[it.id], max = G::WMAX[it.id];
    s.note = std::to_string(c) + "/" + std::to_string(max);
    if (c >= max) s.status = "max"; else s.price = it.prices[c];
    int min = it.id == "main" ? 1 : 0;
    if (c > min) s.sell = it.prices[c - 1] / 2;
  } else {
    s.price = it.price;
    if (it.kind == "health" && run.energy >= G::maxEnergy()) s.status = "full";
    if (it.kind == "bomb") { s.note = std::to_string(run.bombs); if (run.bombs >= 5) s.status = "max"; }
    if (it.kind == "over" && run.overPending) s.status = "ready";
    if (it.kind == "life") { s.note = std::to_string(run.lives); if (run.lives >= 9) s.status = "max"; }
  }
  if (G::cheat) { s.price = 0; s.sell = 0; }
  return s;
}
static void drawIcon(Canvas& ctx, const std::string& id, float x, float y, float t) {
  // bitmap icons for the hardware that is mounted on the ship
  static const std::map<std::string, std::vector<std::pair<const char*, float>>> BI = {
    {"side", {{"addSide", -14}, {"addSide", 14}}}, {"rear", {{"addRear", 0}}}, {"cannon", {{"addCannon", 0}}}, {"laser", {{"addLaser", -12}, {"addLaser", 12}}}, {"homing", {{"addRack", 0}}}};
  auto bi = BI.find(id);
  if (bi != BI.end() && Gfx::has("addCannon")) { for (auto& [k, dx] : bi->second) Gfx::draw(ctx, k, x + dx, y, 0, 1.5f); return; }
  if (id == "armor" && Gfx::has("hatchL")) { Gfx::draw(ctx, "hatchL", x - 8, y, 0, 0.62f); Gfx::draw(ctx, "hatchR", x + 8, y, 0, 0.62f); return; }
  ctx.save();
  auto glow = [&](Rgb rgb, float xx, float yy, float rr) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, rgb, xx, yy, rr, 0.9f, true); ctx.comp(Comp::SourceOver); };
  if (id == "main") Gfx::draw(ctx, "p_power", x, y, 0, 1.4f);
  else if (id == "electro") { glow(Rgb(120, 200, 255), x - 14, y, 14); glow(Rgb(120, 200, 255), x + 14, y, 14); }
  else if (id == "drone") { Gfx::draw(ctx, "drone", x - 14, y, 0, 1); Gfx::draw(ctx, "drone", x + 14, y, 0, 1); }
  else if (id == "mines") Gfx::draw(ctx, "mine", x, y, t, 1.5f);
  else if (id == "zapper") {
    ctx.strokeStyle("rgba(180,220,255,0.95)"); ctx.lineWidth(2.5); ctx.beginPath(); ctx.moveTo(x - 24, y - 12);
    for (int k = 1; k < 6; k++) ctx.lineTo(x - 24 + k * 9, y - 12 + (k % 2 ? 14 : 0) + k * 2);
    ctx.stroke(); glow(Rgb(150, 200, 255), x + 22, y + 8, 12);
  } else if (id == "rapid") { ctx.comp(Comp::Lighter); for (int i = 0; i < 3; i++) Gfx::draw(ctx, "b_shot", x - 12 + i * 12, y, 0, 1); }
  else if (id == "speed") Gfx::draw(ctx, "p_speed", x, y, 0, 1.4f);
  else if (id == "health") Gfx::draw(ctx, "p_health", x, y, 0, 1.4f);
  else if (id == "bomb") Gfx::draw(ctx, "p_bomb", x, y, 0, 1.4f);
  else if (id == "over") Gfx::draw(ctx, "p_over", x, y, 0, 1.4f);
  else if (id == "life") Gfx::draw(ctx, "ship", x, y, 0, 0.5f);
  ctx.restore();
}
static const float GX = 30, GY = 96, CW = 154, CH = 106, GAP = 10;
static const int COLS = 5;
static std::array<float, 4> cellRect(int i) {
  if (i == 18) return {GX + 3 * (CW + GAP), GY + 3 * (CH + GAP), 2 * CW + GAP, CH};
  return {GX + (i % COLS) * (CW + GAP), GY + (i / COLS) * (CH + GAP), CW, CH};
}
struct Shop : State {
  float t = 0, pop = 0, talk = 0, greetT = -1;
  int sel = 18;
  bool sellMode = false;
  std::string line, greet;
  void say(const std::string& s) { line = s; talk = 1.6f; if (!A::trader(s)) A::sfx("merchant"); }
  void enter(const StateArg&) override {
    t = 0; sel = 18; pop = 0; sellMode = false;
    const G::Next& n = G::run.next;
    line = n.half == 1 ? "Halfway there, pilot! Krix has new stock." : n.level == 0 ? "Welcome, pilot! Krix has the finest hardware of all ages." : "You survived the beast! Krix is impressed. Shopping?";
    talk = 2;
    A::playSong("shop"); Main::setCursor(true);
    greet = line; greetT = 0.7f;
  }
  void buy(const ShopItem& it) {
    G::Run& run = G::run;
    ItemState st = itemState(it);
    if (sellMode) {
      if (!it.kind.empty() || (!st.sell && !G::cheat) || (it.id == "main" ? run.w["main"] <= 1 : run.w[it.id] <= 0)) { A::sfx("deny"); say("Krix only buys back hardware, pilot."); return; }
      run.w[it.id]--; run.credits += st.sell;
      if (it.id == "armor") run.energy = std::min(run.energy, G::maxEnergy());
      A::sfx("sell"); say(U::pick(std::vector<std::string>{"Half price, as always. Krix must eat too.", "Sold! Krix will polish it for the next pilot.", "A fine piece. Krix pays fair. Mostly."}));
      return;
    }
    if (st.status != "buy") { A::sfx("deny"); say(st.status == "max" ? "Ha! That is the best there is, pilot." : "You already have that."); return; }
    if (run.credits < st.price) { A::sfx("deny"); say(U::pick(std::vector<std::string>{"Not enough credits. Krix does not do loans.", "Come back with more gold, pilot."})); return; }
    run.credits -= st.price;
    if (G::cheat) run.cheated = true;
    if (it.kind.empty()) { run.w[it.id]++; if (it.id == "armor") run.energy += 30; }
    else if (it.kind == "health") run.energy = G::maxEnergy();
    else if (it.kind == "bomb") run.bombs++;
    else if (it.kind == "over") run.overPending = true;
    else if (it.kind == "life") run.lives++;
    A::sfx("buy"); say(U::pick(std::vector<std::string>{"Excellent choice!", "It suits your ship, pilot.", "Pleasure doing business.", "Bolted on and ready to fire!"}));
    pop = 0.35f;
  }
  int cellAt(const I::Mouse& m) { for (int i = 0; i < 19; i++) { auto r = cellRect(i); if (inRect(m, r[0], r[1], r[2], r[3])) return i; } return -1; }
  void input(float) override {
    int s = sel;
    auto row = [](int i) { return i >= 18 ? 3 : i / COLS; };
    auto col = [](int i) { return i >= 18 ? 3 : i % COLS; };
    auto idx = [](int r, int c) { if (r == 3 && c >= 3) return 18; return r * COLS + c; };
    if (I::hit("left")) s = idx(row(s), (col(s) + 4) % 5);
    if (I::hit("right")) s = s == 18 ? 15 : idx(row(s), (col(s) + 1) % 5);
    if (I::hit("up")) s = idx((row(s) + 3) % 4, col(s));
    if (I::hit("down")) s = idx((row(s) + 1) % 4, col(s));
    int hi = cellAt(I::mouse);
    if (I::mouse.moved && hi >= 0) s = hi;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    if (I::hit("back")) { sel = 18; A::sfx("menuMove"); }
    if (I::hit("bomb") || I::mouse.rclicked) { sellMode = !sellMode; A::sfx("menuMove"); }
    if (I::hit("confirm") || (I::mouse.clicked && hi >= 0 && hi == sel)) {
      if (sel == 18) { A::sfx("menuOk"); say("Good hunting, pilot!"); StateArg a; a.level = G::run.next.level; a.half = G::run.next.half; Main::setState("play", a); }
      else if (sel == 17) { sellMode = !sellMode; A::sfx("menuOk"); say(sellMode ? "Selling? Krix pays half the price." : "Back to buying. Wise."); }
      else buy(SHOP[sel]);
    }
  }
  void update(float dt) override {
    t += dt; pop = std::max(0.f, pop - dt); talk = std::max(0.f, talk - dt); backdrop.update(dt);
    if (greetT > 0) { greetT -= dt; if (greetT <= 0 && line == greet) A::trader(greet); }
  }
  void draw(Canvas& ctx) override {
    auto sp = Gfx::bg.find("shop");
    const Img* shopPic = sp != Gfx::bg.end() ? &sp->second : nullptr;
    if (shopPic) { ctx.drawImage(*shopPic, 0, 0, W, H); ctx.fillStyle("rgba(6,2,0,0.62)"); ctx.fillRect(0, 0, W, H); }
    else { backdrop.draw(ctx, "fossil"); ctx.fillStyle("rgba(10,4,0,0.6)"); ctx.fillRect(0, 0, W, H); }
    G::Run& run = G::run;
    const G::Next& n = run.next;
    const G::Level& L = G::LEVELS[n.level];
    glowTxt(ctx, "TRADING POST", GX, 44, 36, "#fff6e8", "rgba(255,130,30,0.8)", 16, Align::Left);
    txt(ctx, "NEXT: STAGE " + std::to_string(n.level + 1) + (n.half ? "B" : "A") + " \xC2\xB7 " + upper(L.name), GX + 345, 46, 18, "#8ae8ff", Align::Left);
    for (int i = 0; i < (int)SHOP.size(); i++) {
      const ShopItem& it = SHOP[i];
      auto r = cellRect(i);
      float x = r[0], y = r[1], w = r[2], h = r[3];
      bool isSel = i == sel;
      ItemState st = itemState(it);
      panel(ctx, x, y, w, h, isSel ? 0.92f : 0.72f, isSel ? rgba(255, 210, 140, 0.7f + 0.3f * std::sin(t * 6)) : css("rgba(255,190,110,0.22)"));
      if (isSel) {
        // glow around the selected cell (shadowBlur 16 in the browser): a few soft strokes
        ctx.save();
        for (int k = 3; k >= 1; k--) { ctx.strokeStyle(rgba(255, 150, 40, 0.12f)); ctx.lineWidth(2 + k * 5); ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.stroke(); }
        ctx.strokeStyle("rgba(255,220,160,0.9)"); ctx.lineWidth(2); ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.stroke();
        ctx.restore();
      }
      drawIcon(ctx, it.id, x + w / 2, y + 34, t);
      txt(ctx, it.name, x + w / 2, y + 68, 18, "#ffffff", Align::Center, 700, BODY);
      std::string label; const char* col;
      if (sellMode) {
        if (st.sell || (G::cheat && it.kind.empty() && run.w[it.id] > (it.id == "main" ? 1 : 0))) { label = "SELL +" + U::fmt(st.sell); col = "#8ae8ff"; }
        else { label = "\xE2\x80\x93"; col = "rgba(255,255,255,0.4)"; }
      } else if (st.status == "buy") { label = U::fmt(st.price); col = run.credits >= st.price ? "#ffd27a" : "#ff6a6a"; }
      else { label = st.status == "max" ? "MAX" : st.status == "full" ? "FULL" : "READY"; col = "#7dffa0"; }
      txt(ctx, label, x + w / 2, y + 90, 15, col);
      if (!st.note.empty()) txt(ctx, st.note, x + w - 9, y + 13, 12, "rgba(240,220,195,0.8)", Align::Right);
    }
    // sell toggle
    {
      auto r = cellRect(17);
      float x = r[0], y = r[1], w = r[2], h = r[3];
      ctx.fillStyle(sellMode ? "rgba(40,140,200,0.75)" : "rgba(40,90,120,0.45)");
      ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
      if (sel == 17) { ctx.strokeStyle("rgba(200,240,255,0.95)"); ctx.lineWidth(2.5); ctx.stroke(); }
      txt(ctx, sellMode ? "BUY MODE" : "SELL MODE", x + w / 2, y + h / 2 - 8, 17, "#ffffff", Align::Center, 900);
      txt(ctx, sellMode ? "back to buying" : "half price back", x + w / 2, y + h / 2 + 16, 14, "rgba(220,240,255,0.85)", Align::Center, 600, BODY);
    }
    // launch
    {
      auto r = cellRect(18);
      float x = r[0], y = r[1], w = r[2], h = r[3];
      bool s = sel == 18;
      ctx.fillStyle(linear(x, 0, x + w, 0).stop(0, s ? "rgba(255,130,30,0.9)" : "rgba(255,130,30,0.5)").stop(1, s ? "rgba(255,210,80,0.9)" : "rgba(255,210,80,0.45)"));
      ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
      if (s) { ctx.strokeStyle(rgba(255, 245, 210, 0.6f + 0.4f * std::sin(t * 6))); ctx.lineWidth(2.5); ctx.stroke(); }
      txt(ctx, "LAUNCH \xE2\x96\xB2", x + w / 2, y + h / 2, 28, "#1a0a00", Align::Center, 900);
    }
    // right panel: merchant, ship, description
    float px = 850, pw = W - px - 24;
    panel(ctx, px, 20, pw, 680, 0.8f);
    txt(ctx, "CREDITS", px + pw - 20, 46, 14, "#ffc060", Align::Right);
    txt(ctx, U::fmt(run.credits), px + pw - 20, 74, 30, "#fff7b0", Align::Right, 900);
    if (shopPic) {
      // Krix in his bazaar, cut from the shop picture; he bobs while he talks
      float qx = px + 16, qy = 96, qw = pw - 32, qh = 196, bob = talk > 0 ? std::fabs(std::sin(t * 14)) * 3 : 0;
      // drawn into a small picture whose corners are cut round (the browser clips to a rounded rectangle)
      static Img q;
      double k = ctx.scale();  // at the resolution of the screen
      if (!q.ok() || q.pw() != (int)std::lround(qw * k)) { q.w = qw; q.h = qh; q.img.create((int)std::lround(qw * k), (int)std::lround(qh * k), BL_FORMAT_PRGB32); q.dropScaled(); }
      {
        Canvas qc;
        qc.begin(q.img, k);
        qc.c.clear_all();
        float sw = 480 * 0.5f, sh = sw * (qh / qw);
        qc.drawImage(*shopPic, 400, 150 - bob * 0.5f, sw, sh, 0, 0, qw, qh);
        qc.fillStyle(linear(0, qh - 74, 0, qh).stop(0, "rgba(10,4,0,0)").stop(0.35, "rgba(10,4,0,0.82)").stop(1, "rgba(10,4,0,0.92)"));
        qc.fillRect(0, qh - 74, qw, 74);
        qc.beginPath(); qc.rect(-1, -1, qw + 2, qh + 2); qc.roundRect(0, 0, qw, qh, 10);
        qc.c.set_fill_rule(BL_FILL_RULE_EVEN_ODD);
        qc.c.set_comp_op(BL_COMP_OP_CLEAR);
        qc.fill();
        qc.end();
      }
      ctx.drawImage(q, qx, qy, qw, qh);
      ctx.strokeStyle("rgba(255,190,110,0.45)"); ctx.lineWidth(1.5); ctx.beginPath(); ctx.roundRect(qx, qy, qw, qh, 10); ctx.stroke();
      wrap(ctx, line, qx + 14, qy + qh - 50, qw - 28, 21, 17, css("#fff4e0"));
      txt(ctx, "KRIX \xC2\xB7 TRADER OF ALL AGES", px + 22, 80, 12, "rgba(255,200,140,0.75)", Align::Left);
    }
    // ship preview
    float sx = px + pw / 2, sy = 350 + std::sin(t * 2) * 4;
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 160, 60), sx, sy, 110, 0.18f); ctx.comp(Comp::SourceOver);
    ctx.save(); ctx.translate(sx, sy); ctx.scale(1.5f + pop * 0.3f, 1.5f + pop * 0.3f);
    G::drawShip(ctx, 0, 0, run.w, 0, 1, false);
    ctx.restore();
    // owned weapons
    std::string owned;
    for (auto& k : G::WKEYS) if (k != "main" && run.w[k] > 0) owned += (owned.empty() ? "" : " \xC2\xB7 ") + G::WNAME[k] + " " + std::to_string(run.w[k]);
    txt(ctx, "Blaster " + std::to_string(run.w["main"]) + "/5 \xC2\xB7 Energy " + std::to_string((int)std::round(run.energy)) + "/" + std::to_string((int)G::maxEnergy()) +
             " \xC2\xB7 Lives " + std::to_string(run.lives + 1) + " \xC2\xB7 Bombs " + std::to_string(run.bombs), sx, 428, 16, "#f6ece0", Align::Center, 600, BODY);
    wrap(ctx, owned.empty() ? "No add-ons yet." : owned, sx, 456, pw - 40, 22, 16, css("rgba(140,230,255,0.9)"), Align::Center);
    ctx.strokeStyle("rgba(255,190,110,0.25)"); ctx.lineWidth(1); ctx.beginPath(); ctx.moveTo(px + 20, 510); ctx.lineTo(px + pw - 20, 510); ctx.stroke();
    if (sel < 17) {
      txt(ctx, upper(SHOP[sel].name), px + 22, 540, 20, "#ffc060", Align::Left);
      wrap(ctx, SHOP[sel].desc, px + 22, 574, pw - 44, 24, 19);
    } else if (sel == 17) {
      txt(ctx, sellMode ? "BUY MODE" : "SELL MODE", px + 22, 540, 20, "#8ae8ff", Align::Left);
      wrap(ctx, "Toggle between buying and selling. Krix pays back half of what the last level of an add-on cost.", px + 22, 574, pw - 44, 24, 19);
    } else {
      txt(ctx, "READY FOR LAUNCH", px + 22, 540, 20, "#ffc060", Align::Left);
      wrap(ctx, "Stage " + std::to_string(n.level + 1) + (n.half ? "B" : "A") + ": " + L.name + ".", px + 22, 574, pw - 44, 24, 19);
    }
    txt(ctx, "Fire / Enter / Click: buy \xC2\xB7 Bomb key / right click: sell mode", px + pw / 2, 676, 14, "rgba(240,220,190,0.65)", Align::Center, 600, BODY);
  }
};

/* ---------- HUD ---------- */
static void bar(Canvas& ctx, float x, float y, float w, float h, float f, const char* c1, const char* c2) {
  ctx.fillStyle("rgba(0,0,0,0.5)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, h / 2); ctx.fill();
  if (f > 0) { ctx.fillStyle(linear(x, 0, x + w, 0).stop(0, c1).stop(1, c2)); ctx.beginPath(); ctx.roundRect(x, y, std::max(h, w * U::clamp(f, 0, 1)), h, h / 2); ctx.fill(); }
  ctx.strokeStyle("rgba(255,255,255,0.25)"); ctx.lineWidth(1); ctx.beginPath(); ctx.roundRect(x, y, w, h, h / 2); ctx.stroke();
}
static void screenGlass(Canvas& ctx, float x, float y, float w, float h) {
  ctx.fillStyle(linear(0, y, 0, y + h).stop(0, "rgba(120,200,255,0.10)").stop(0.18, "rgba(120,200,255,0.02)").stop(1, "rgba(255,150,60,0.05)"));
  ctx.beginPath(); ctx.roundRect(x + 2, y + 2, w - 4, h - 4, 8); ctx.fill();
}
static void label(Canvas& ctx, const std::string& s, float x, float y, Align a = Align::Left) { txt(ctx, s, x, y, 11, "rgba(255,176,96,0.9)", a, 700); }
static void readout(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, const char* glow, Align a = Align::Left) {
  ctx.save(); ctx.shadow(css(glow), 10); txt(ctx, s, x, y, size, color, a, 900); ctx.restore();
}
static void drawSidePanels(Canvas& ctx) {
  PROF("panels");
  G::Run& run = G::run;
  auto& PL = Gfx::PANEL_L;
  auto& PR = Gfx::PANEL_R;
  float rx0 = PX + G::PW;
  // the panel pictures with their glass screens and the logo do not change: composed once
  // (at the resolution of the screen)
  static Img panelImg[2];
  static double panelK = 0;
  if (!panelImg[0].ok() || panelK != ctx.scale()) {
    panelK = ctx.scale();
    for (int side = 0; side < 2; side++) {
      Img& P = panelImg[side];
      P.w = PX; P.h = H;
      P.img.create((int)std::lround(PX * panelK), (int)std::lround(H * panelK), BL_FORMAT_PRGB32);
      P.dropScaled();
      Canvas pc;
      pc.begin(P.img, panelK);
      pc.c.clear_all();
      auto pic = Gfx::bg.find(side ? "panelR" : "panelL");
      if (pic != Gfx::bg.end()) pc.drawImage(pic->second, 0, 0, PX, H);
      if (side == 0) {
        if (const Img* lg = Gfx::get("logo")) Gfx::draw(pc, "logo", PL[0][0] + PL[0][2] / 2, PL[0][1] / 2 + 12, 0, (PL[0][2] + 10) / lg->w);
        for (auto& s : PL) screenGlass(pc, s[0], s[1], s[2], s[3]);
      } else for (auto& s : PR) screenGlass(pc, s[0], s[1], s[2], s[3]);
      pc.end();
    }
  }
  ctx.drawImage(panelImg[0], 0, 0, PX, H);
  ctx.drawImage(panelImg[1], rx0, 0, PX, H);
  // score and high score
  float x = PL[0][0], y = PL[0][1], w = PL[0][2], h = PL[0][3];
  label(ctx, "SCORE", x + 12, y + 15); label(ctx, "HI " + U::fmt(std::max(run.score, HS::list()[0].score)), x + w - 12, y + 15, Align::Right);
  readout(ctx, U::fmt(run.score), x + w - 12, y + h - 24, 26, "#f4fbff", "rgba(120,200,255,0.9)", Align::Right);
  // credits
  x = PL[1][0]; y = PL[1][1]; w = PL[1][2]; h = PL[1][3];
  label(ctx, "CREDITS", x + 12, y + 15);
  Gfx::draw(ctx, "coin", x + 24, y + h - 24, 0, 0.9f);
  readout(ctx, U::fmt(run.credits), x + w - 12, y + h - 24, 22, "#fff0a0", "rgba(255,200,60,0.9)", Align::Right);
  // energy
  x = PL[2][0]; y = PL[2][1]; w = PL[2][2]; h = PL[2][3];
  float ef = run.energy / G::maxEnergy();
  label(ctx, "ENERGY", x + 12, y + 15); label(ctx, std::to_string((int)std::round(run.energy)), x + w - 12, y + 15, Align::Right);
  bar(ctx, x + 12, y + h - 32, w - 24, 14, ef, ef > 0.5f ? "#4cff8a" : ef > 0.25f ? "#ffd84a" : "#ff4a4a", ef > 0.5f ? "#b8ffcc" : ef > 0.25f ? "#fff0a0" : "#ff9a9a");
  // lives
  x = PL[3][0]; y = PL[3][1]; w = PL[3][2]; h = PL[3][3];
  label(ctx, "LIVES", x + 12, y + 15);
  int nl = std::min(run.lives, 8);
  float spc = std::min(30.f, (w - 30) / std::max(1, nl - 1));
  for (int i = 0; i < nl; i++) Gfx::draw(ctx, "ship", x + 24 + i * spc, y + h - 24, 0, 0.36f);
  if (run.lives > 8) label(ctx, "+" + std::to_string(run.lives - 8), x + w - 12, y + 15, Align::Right);
  // bombs and overdrive
  x = PL[4][0]; y = PL[4][1]; w = PL[4][2]; h = PL[4][3];
  label(ctx, "BOMBS", x + 12, y + 15);
  for (int i = 0; i < run.bombs; i++) Gfx::draw(ctx, "p_bomb", x + 32 + i * 32, y + h - 26, 0, 0.75f);
  if (G::over > 0) {
    ctx.save(); ctx.shadow(css("rgba(255,200,40,0.9)"), 10); txt(ctx, "OVERDRIVE", x + w - 12, y + 15, 11, "#fff6a0", Align::Right, 900); ctx.restore();
    bar(ctx, x + 12, y + h - 8, w - 24, 4, G::over / 20, "#ffd040", "#fff6c0");
  }
  // stage, age and progress one below the other
  x = PR[0][0] + rx0; y = PR[0][1]; w = PR[0][2]; h = PR[0][3];
  readout(ctx, "STAGE " + std::to_string(run.level + 1) + (run.half ? "B" : "A"), x + 12, y + 17, 17, "#ffffff", "rgba(255,150,60,0.8)");
  label(ctx, upper(G::L->name), x + 12, y + 38);
  bar(ctx, x + 12, y + h - 18, w - 24, 7, G::progress(), "#3ac8ff", "#ffffff");
  // weapons
  x = PR[1][0] + rx0; y = PR[1][1]; w = PR[1][2]; h = PR[1][3];
  label(ctx, "WEAPONS", x + 12, y + 16);
  float row = std::min(34.f, (h - 34) / G::WKEYS.size());
  for (size_t i = 0; i < G::WKEYS.size(); i++) {
    const std::string& k = G::WKEYS[i];
    float yy = y + 34 + row * (i + 0.5f);
    int lvl = G::lv(k), max = G::WMAX[k];
    txt(ctx, G::WNAME[k], x + 12, yy, 15, lvl > 0 ? "#e8f6ff" : "rgba(200,230,255,0.22)", Align::Left, 700, BODY);
    for (int j = 0; j < max; j++) {
      ctx.fillStyle(j < lvl ? (G::over > 0 && k != "speed" && k != "armor" ? "#ffe060" : "#ff9a3a") : "rgba(255,255,255,0.08)");
      ctx.fillRect(x + w - 10 - (max - j) * 11, yy - 5, 8, 10);
    }
  }
}

static void drawOverlay(Canvas& ctx) {
  const float PWc = G::PW, PHc = G::PH, t = G::phaseT;
  std::string st = std::to_string(G::run.level + 1) + (G::run.half ? "B" : "A");
  if (G::boss && G::boss->entered) {
    G::Boss& b = *G::boss;
    txt(ctx, b.name, PWc / 2, 18, 16, "#ff9a6a");
    bar(ctx, 60, 30, PWc - 120, 10, b.hp / b.maxHp, "#ff3a3a", "#ffb36a");
    if (b.vulnMul < 1) txt(ctx, "SHIELDED \xE2\x80\x93 DESTROY ITS GUARDS", PWc / 2, 54, 12, "rgba(180,230,255,0.9)");
  }
  if (G::phase == G::Phase::Intro) {
    float a = t < 0.5f ? t / 0.5f : t > 2.4f ? std::max(0.f, (3 - t) / 0.6f) : 1;
    ctx.globalAlpha(a);
    glowTxt(ctx, "STAGE " + st, PWc / 2, PHc / 2 - 40, 58, "#ffffff", "rgba(255,130,30,0.9)", 24);
    txt(ctx, upper(G::L->name), PWc / 2, PHc / 2 + 16, 26, "#8ae8ff");
    if (!G::L->sub.empty()) txt(ctx, G::L->sub, PWc / 2, PHc / 2 + 84, 16, "#ff9a7a");
    if (G::over > 0) txt(ctx, "OVERDRIVE ACTIVE", PWc / 2, PHc / 2 + 56, 18, "#fff6a0");
    ctx.globalAlpha(1);
  } else if (G::phase == G::Phase::Warning) {
    float a = 0.5f + 0.5f * std::sin(t * 10);
    ctx.fillStyle(rgba(255, 0, 0, 0.12f * a)); ctx.fillRect(0, 0, PWc, PHc);
    glowTxt(ctx, "WARNING", PWc / 2, PHc / 2 - 16, 66, rgba(255, 120 + (int)(80 * a), (int)(100 * a), 1), "rgba(255,0,0,0.9)", 26);
    txt(ctx, "ANCIENT LIFEFORM APPROACHING", PWc / 2, PHc / 2 + 36, 18, "#ffd0d0");
  } else if (G::phase == G::Phase::SectionClear && t > 1) {
    ctx.globalAlpha(std::min(1.f, t - 1));
    glowTxt(ctx, "HALFWAY", PWc / 2, PHc / 2 - 30, 56, "#ffffff", "rgba(255,130,30,0.9)", 22);
    txt(ctx, "Krix's trading post ahead", PWc / 2, PHc / 2 + 20, 20, "#8ae8ff", Align::Center, 600, BODY);
    ctx.globalAlpha(1);
  } else if (G::phase == G::Phase::Clear && t > 2) {
    float a = std::min(1.f, (t - 2) / 0.5f);
    const G::ClearBonus& cb = G::clearBonus;
    ctx.globalAlpha(a);
    panel(ctx, PWc / 2 - 290, PHc / 2 - 150, 580, 300, 0.8f);
    glowTxt(ctx, "STAGE CLEAR", PWc / 2, PHc / 2 - 100, 44, "#ffffff", "rgba(255,130,30,0.9)", 22);
    std::vector<std::pair<std::string, std::string>> rows = {
      {"Boss bonus", U::fmt(cb.boss)}, {"Enemies destroyed", std::to_string((int)std::round(cb.ratio * 100)) + " %"},
      {"Hunter bonus", U::fmt(G::run.cheated ? 0 : cb.perfect)}, {"Credits", U::fmt(G::run.credits)}};
    for (size_t i = 0; i < rows.size(); i++) {
      txt(ctx, rows[i].first, PWc / 2 - 240, PHc / 2 - 40 + i * 38.f, 22, "rgba(240,220,195,0.9)", Align::Left, 600, BODY);
      txt(ctx, rows[i].second, PWc / 2 + 240, PHc / 2 - 40 + i * 38.f, 22, "#fff7b0", Align::Right);
    }
    if (t > 4) txt(ctx, "Press fire to continue", PWc / 2, PHc / 2 + 125, 18, rgba(240, 220, 190, 0.5f + 0.4f * std::sin(t * 5)), Align::Center, 600, BODY);
    ctx.globalAlpha(1);
  }
  if (G::gameOverT > 0) { ctx.globalAlpha(std::min(1.f, (3 - G::gameOverT) / 0.6f)); glowTxt(ctx, "GAME OVER", PWc / 2, PHc / 2, 72, "#ffffff", "rgba(255,60,60,0.9)", 30); ctx.globalAlpha(1); }
}

/* ---------- play ---------- */
struct Play : State {
  bool paused = false, done = false, bonusDone = false;
  float t = 0;
  Menu pauseMenu;
  Play() {
    pauseMenu.items = {
      item("RESUME", [this] { paused = false; }),
      item("OPTIONS", [] { StateArg a; a.back = "play"; Main::setState("options", a); }),
      item("QUIT TO TITLE", [this] { paused = false; Main::setState("title"); }),
    };
    pauseMenu.x = W / 2; pauseMenu.y = 320;
  }
  void enter(const StateArg& o) override {
    if (o.resume) { paused = true; return; }
    paused = false; t = 0; done = false; bonusDone = false;
    G::startSection(o.level, o.half);
    G::onGameOver = [] { Main::setState("gameover"); };
  }
  void pause() { if (!paused && G::gameOverT <= 0) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); } }
  void input(float) override {
    if (paused) { if (I::hit("pause") || I::hit("back")) { paused = false; return; } menuInput(pauseMenu); return; }
    if (I::hit("pause")) { pause(); return; }
    // cheat mode: G (or Select on a gamepad) skips to the next stage, after the last one to the ending
    if (G::cheat && (I::pressed.count("KeyG") || I::pad.pressed.count(8))) { skip(); return; }
    if (I::hit("bomb") || I::hit("formation") || I::mouse.rclicked) G::useBomb();
    if ((G::phase == G::Phase::Clear && G::phaseT > 4) || (G::phase == G::Phase::SectionClear && G::phaseT > 3))
      if (I::hit("confirm") || I::mouse.clicked) finish();
  }
  void skip() {
    if (done) return;
    done = true; A::sfx("menuOk");
    if (G::run.level >= (int)G::LEVELS.size() - 1) { Main::setState("ending"); return; }
    G::run.next = {G::run.level + 1, 0};
    Main::setState("shop");
  }
  void finish() {
    if (done) return;
    done = true;
    if (G::phase == G::Phase::SectionClear) G::run.next = {G::run.level, 1};
    else if (G::run.level >= (int)G::LEVELS.size() - 1) { Main::setState("ending"); return; }
    else G::run.next = {G::run.level + 1, 0};
    Main::setState("shop");
  }
  void update(float dt) override {
    Main::setCursor(paused || !G::mouseMode);
    if (paused) return;
    t += dt;
    G::update(dt);
    if (G::phase == G::Phase::Clear) {
      if (!bonusDone && G::phaseT > 2) {
        bonusDone = true;
        float ratio = std::min(1.f, G::stats.spawned ? (float)G::stats.killed / G::stats.spawned : 0.f);
        G::clearBonus.ratio = ratio;
        G::clearBonus.perfect = ratio >= 0.9f ? 15000 : ratio >= 0.75f ? 7500 : 0;
        if (G::clearBonus.perfect) G::addScore(G::clearBonus.perfect);
      }
      if (G::phaseT > 10) finish();
    }
    if (G::phase == G::Phase::SectionClear && G::phaseT > 6) finish();
  }
  void drawWorld(Canvas& ctx) {
    ctx.save(); ctx.translate(PX, 0);
    ctx.clipRect(0, 0, G::PW, G::PH);
    G::draw(ctx);
    drawOverlay(ctx);
    if (G::mouseMode && !paused && !G::player.dead) {
      float mx = I::mouse.x - PX, my = I::mouse.y;
      ctx.strokeStyle("rgba(255,220,160,0.7)"); ctx.lineWidth(1.5);
      ctx.beginPath(); ctx.arc(mx, my, 10, 0, TAU); ctx.moveTo(mx - 16, my); ctx.lineTo(mx - 6, my); ctx.moveTo(mx + 6, my); ctx.lineTo(mx + 16, my); ctx.stroke();
    }
    ctx.restore();
    drawSidePanels(ctx);
  }
  void draw(Canvas& ctx) override {
    drawWorld(ctx);
    if (paused) {
      ctx.fillStyle("rgba(10,4,0,0.72)"); ctx.fillRect(0, 0, W, H);
      glowTxt(ctx, "PAUSED", W / 2, 230, 64, "#fff6e8", "rgba(255,130,30,0.8)");
      menuDraw(ctx, pauseMenu, (float)nowS());
    }
  }
};
static void drawPlayWorld(Canvas& ctx) { if (playState) playState->drawWorld(ctx); }

/* ---------- game over / victory ---------- */
static void afterGame() {
  int r = G::run.cheated ? -1 : HS::rank(G::run.score);
  if (r >= 0) Main::setState("nameentry"); else Main::setState("highscores");
}
struct GameOver : State {
  float t = 0;
  void enter(const StateArg&) override { t = 0; A::jingle("gameover"); Main::setCursor(true); }
  void input(float) override { if (t > 1.2f && (I::hit("confirm") || I::mouse.clicked || I::hit("back"))) afterGame(); }
  void update(float dt) override { t += dt; G::t += dt; Fx::update(dt); if (t > 7) afterGame(); }
  void draw(Canvas& ctx) override {
    drawPlayWorld(ctx);
    ctx.fillStyle(rgba(10, 4, 0, std::min(0.78f, t * 0.5f))); ctx.fillRect(0, 0, W, H);
    glowTxt(ctx, "GAME OVER", W / 2, H / 2 - 60, 84, "#ffffff", "rgba(255,60,60,0.9)", 30);
    txt(ctx, "FINAL SCORE", W / 2, H / 2 + 30, 18, "#ffc060");
    txt(ctx, U::fmt(G::run.score), W / 2, H / 2 + 70, 44, "#fff7b0", Align::Center, 900);
    txt(ctx, "Reached stage " + std::to_string(G::run.level + 1) + ": " + G::L->name, W / 2, H / 2 + 120, 22, "rgba(240,225,205,0.85)", Align::Center, 600, BODY);
  }
};

struct Victory : State {
  float t = 0, songT = 0;
  double bonus = 0;
  void enter(const StateArg&) override {
    t = 0;
    G::run.level = 8;  // all stages done (shown as "ALL")
    bonus = G::run.cheated ? 0 : (G::run.lives + 1) * 15000.0;
    if (bonus) G::addScore(bonus);
    A::jingle("victory");
    songT = 4.5f;
    Main::setCursor(true); Fx::clear();
  }
  void input(float) override { if (t > 2.5f && (I::hit("confirm") || I::mouse.clicked)) afterGame(); }
  void update(float dt) override {
    t += dt; backdrop.update(dt);
    if (songT > 0) { songT -= dt; if (songT <= 0) A::playSong("title"); }
    if (U::random() < dt * 3) Fx::explode(U::rand(150, W - 150), U::rand(100, H - 260), U::rand(18, 50), {true, U::pick(std::vector<Rgb>{Rgb(255, 200, 90), Rgb(120, 220, 255), Rgb(255, 120, 200), Rgb(160, 255, 140)})});
  }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx, "star");
    glowTxt(ctx, "TIMELINE RESTORED", W / 2, 160, 60, "#ffffff", "rgba(255,130,30,0.9)", 28);
    wrap(ctx, "The Astral Seed is destroyed and the last time rift collapses. Evolution may take its course again \xE2\x80\x93 all the way to the stars.", W / 2, 236, 640, 30, 24, css("rgba(245,235,220,0.95)"), Align::Center);
    panel(ctx, W / 2 - 260, 320, 520, 200, 0.78f);
    txt(ctx, "Fleet bonus", W / 2 - 220, 360, 22, "rgba(240,220,195,0.9)", Align::Left, 600, BODY);
    txt(ctx, U::fmt(bonus), W / 2 + 220, 360, 22, "#fff7b0", Align::Right);
    txt(ctx, "FINAL SCORE", W / 2, 420, 18, "#ffc060");
    txt(ctx, U::fmt(G::run.score), W / 2, 465, 44, "#fff7b0", Align::Center, 900);
    if (t > 2.5f) txt(ctx, "Press fire to continue", W / 2, 570, 20, rgba(240, 220, 190, 0.5f + 0.4f * std::sin(t * 5)), Align::Center, 600, BODY);
  }
};

/* ---------- ending: the Astral Seed bursts, the race home through every age, the Chronos Institute,
   Krix counts his gold, life takes its own course again, and the credits roll with every boss ---------- */
static std::vector<std::string> splitLines(Canvas& ctx, const std::string& s, float w) {
  std::vector<std::string> out;
  std::string line, word;
  std::istringstream in(s);
  while (std::getline(in, word, ' ')) {
    std::string t = line.empty() ? word : line + " " + word;
    if (ctx.measureText(t) > w && !line.empty()) { out.push_back(line); line = word; } else line = t;
  }
  if (!line.empty()) out.push_back(line);
  return out;
}
// a caption at the foot of the picture, typed out
static void caption(Canvas& ctx, const std::string& s, float t, float y = H - 112) {
  ctx.font(600, 26, BODY); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  long left = (long)std::floor(t * 55);
  auto ls = splitLines(ctx, s, 960);
  for (size_t i = 0; i < ls.size(); i++) {
    if (left <= 0) break;
    std::string part = uprefix(ls[i], (size_t)left);
    left -= (long)ulen(ls[i]) + 1;
    ctx.fillStyle("rgba(0,0,0,0.7)"); ctx.fillText(part, W / 2 + 2, y + i * 34 + 2);
    ctx.fillStyle("#fff6ea"); ctx.fillText(part, W / 2, y + i * 34);
  }
}
// a still picture with a slow drift and zoom
static void still(Canvas& ctx, const std::string& key, float t, float dur, float panX = 30, float zoom = 0.06f) {
  auto it = Gfx::bg.find(key);
  if (it == Gfx::bg.end()) { ctx.fillStyle("#000"); ctx.fillRect(0, 0, W, H); return; }
  float u = std::min(1.f, t / dur), z = 1.04f + zoom * u;
  ctx.save(); ctx.translate(W / 2 - panX / 2 + panX * u, H / 2); ctx.scale(z, z);
  ctx.drawImage(it->second, -W / 2, -H / 2, W, H);
  ctx.restore();
}
static void cinemaBars(Canvas& ctx) { ctx.fillStyle("#000"); ctx.fillRect(0, 0, W, 46); ctx.fillRect(0, H - 46, W, 46); }

// the race home through the closing rift: down through every age, drawn with the game's own layers
static const char* ROUTE[] = {"star", "machine", "ember", "ice", "core", "spore", "fossil", "ocean"};
static const float FLIGHT = 11;
struct Flight { float dist = 0; bool hasWalls = false; Walls walls; };
static Flight flight;
static void drawFlight(Canvas& ctx, float t, float dt) {
  if (!flight.hasWalls) { flight.walls = makeWalls(41, {40, 110, 480}); flight.hasWalls = true; }
  flight.dist += 1300 * dt;
  float seg = FLIGHT / 8;
  int i = std::min(7, (int)std::floor(t / seg));
  float u = (t - i * seg) / seg;
  float k = W / G::PW;
  ctx.save(); ctx.scale(k, k); ctx.translate(0, -(k * H - H) / 2 / k);
  Gfx::drawBackground(ctx, ROUTE[i], flight.dist, t);
  Gfx::drawWalls(ctx, ROUTE[i], flight.dist, flight.walls, t);
  ctx.restore();
  // streaks of light rushing past
  ctx.comp(Comp::Lighter);
  ctx.fillStyle("rgba(255,230,190,0.13)");
  for (int n = 0; n < 30; n++) {
    float x = (float)((n * 137) % (int)(W - 200) + 100), y = std::fmod(t * 2100 + n * 211, H + 300) - 200;
    ctx.fillRect(x, y, 2, 180);
  }
  float sx = W / 2 + std::sin(t * 1.3f) * 90, sy = H * 0.56f + std::sin(t * 2.1f) * 40;
  Gfx::glowAt(ctx, Rgb(255, 170, 80), sx, sy + 50, 46, 0.7f);
  ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "ship", sx, sy, std::cos(t * 1.3f) * 0.12f, 1.6f);
  // a flash of light between two ages
  float edge = std::min(u, 1 - u) * seg;
  if (edge < 0.22f && t > 0.3f && t < FLIGHT - 0.3f) { ctx.fillStyle(rgba(255, 240, 220, (0.22f - edge) / 0.22f * 0.55f)); ctx.fillRect(0, 0, W, H); }
  // the rift closing
  int left = std::max(0, (int)std::round(100 * (1 - std::min(1.f, t / (FLIGHT - 0.6f)))));
  ctx.font(900, 30); ctx.textAlign(Align::Right); ctx.textBaseline(Baseline::Top);
  ctx.fillStyle((int)std::floor(t * 3) % 2 ? "#ffe0b0" : "#ff8a40");
  ctx.fillText("RIFT OPEN  " + std::to_string(left) + " %", W - 40, 60);
}

// the credits: the ship, the people, and every boss
struct Credit { const char* kind; const char* a; const char* b; const char* c; };
static const std::vector<Credit> CREDITS = {
  {"logo", "", "", ""}, {"sub", "T H E   S E C O N D   E V O L U T I O N", "", ""}, {"gap", "", "", ""},
  {"head", "STARRING", "", ""},
  {"ship", "ship", "The time fighter", "last of its kind"},
  {"line", "Krix", "trader of all ages", ""}, {"line", "Professor Hal Voss", "Chronos Institute", ""}, {"gap", "", "", ""},
  {"head", "AND THROUGH THE AGES", "", ""},
  {"boss", "bossAmmonex", "Ammonex", "primeval ocean"}, {"boss", "bossOssarius", "Ossarius", "fossil depths"}, {"boss", "bossVenom", "Venombloom", "spore jungle"},
  {"boss", "bossOvermind", "The Overmind", "bio core"}, {"boss", "bossMammoth", "Mammothrax", "ice age"}, {"boss", "bossDrake", "Pyrodrake", "ember age"},
  {"boss", "bossColossus", "The Iron Colossus", "machine age"}, {"boss", "bossAstral", "The Astral Seed", "star seed"}, {"gap", "", "", ""},
  {"head", "PRIMORDIA 2", "", ""}, {"line", "An homage to Xenon 2 Megablast (1989)", "", ""}, {"line", "wagiminator.github.io", "CC-BY-SA 3.0", ""}, {"gap", "", "", ""}, {"gap", "", "", ""},
  {"big", "THANK YOU FOR PLAYING", "", ""}, {"gap", "", "", ""}, {"gap", "", "", ""}, {"end", "THE END", "", ""},
};
static float rowH(const std::string& k) {
  static const std::map<std::string, float> R = {{"logo", 150}, {"sub", 60}, {"gap", 60}, {"head", 70}, {"line", 64}, {"ship", 76}, {"boss", 110}, {"big", 80}, {"end", 0}};
  return R.at(k);
}
static void creditPic(Canvas& ctx, const std::string& key, float x, float y, float maxW, float maxH) {
  const Img* im = Gfx::get(key);
  if (im) Gfx::draw(ctx, key, x, y, 0, std::min({maxH / im->h, maxW / im->w, 1.4f}));
}
static bool drawCredits(Canvas& ctx, float t) {
  auto bgp = Gfx::bg.find("title");
  if (bgp != Gfx::bg.end()) ctx.drawImage(bgp->second, 0, 0, W, H);
  ctx.fillStyle("rgba(10,4,0,0.8)"); ctx.fillRect(0, 0, W, H);
  float len = 0;
  for (auto& c : CREDITS) len += rowH(c.kind);
  float stopAt = len - H / 2 + 20, scroll = std::min(t * 62, stopAt);
  float y = H + 40 - scroll;
  for (auto& c : CREDITS) {
    std::string k = c.kind;
    if (y > -160 && y < H + 160) {
      if (k == "logo") { if (const Img* lg = Gfx::get("logo")) Gfx::draw(ctx, "logo", W / 2, y + 60, 0, std::min(0.9f, 640 / lg->w)); }
      else if (k == "sub") txt(ctx, c.a, W / 2, y, 20, "rgba(140,230,255,0.95)");
      else if (k == "head") txt(ctx, c.a, W / 2, y, 26, "#ffc060", Align::Center, 900);
      else if (k == "line") { txt(ctx, c.a, W / 2, y - 10, 28, "#ffffff", Align::Center, 700, BODY); txt(ctx, c.b, W / 2, y + 16, 19, "rgba(240,220,195,0.85)", Align::Center, 600, BODY); }
      else if (k == "ship" || k == "boss") {
        bool ship = k == "ship";
        creditPic(ctx, c.a, W / 2 - 150, y, ship ? 110.f : 160.f, ship ? 70.f : 96.f);
        txt(ctx, c.b, W / 2 - 50, y - 10, 28, "#ffffff", Align::Left, 700, BODY);
        txt(ctx, c.c, W / 2 - 50, y + 16, 19, ship ? "rgba(240,220,195,0.85)" : "rgba(255,200,160,0.85)", Align::Left, 600, BODY);
      } else if (k == "big") txt(ctx, c.a, W / 2, y, 40, "#ffffff", Align::Center, 900);
      else if (k == "end") glowTxt(ctx, c.a, W / 2, y, 64, "#ffffff", "rgba(255,130,30,0.9)", 30);
    }
    y += rowH(k);
  }
  return scroll >= stopAt;
}

struct SceneLine { float at; const char* key; const char* text; };
struct Scene { const char* key; bool flight, credits; float dur, pan; const char* text; std::vector<SceneLine> lines; };
static const std::vector<Scene> SCENES = {
  {"end1", false, false, 10, 30, "The Astral Seed bursts in a storm of light. In every age at once, the time rifts begin to close.", {}},
  {"", true, false, FLIGHT, 30, "The last rift is collapsing behind the ship. Through all the ages at once \xE2\x80\x93 home, to the present.", {}},
  {"end2", false, false, 15, -30, nullptr,
   {{1.0f, "e_voss1", "Professor Voss: \"Timeline check complete. Everything is where it belongs... even the dinosaurs.\""},
    {8.2f, "e_voss2", "Professor Voss: \"Welcome home, pilot. You have been gone for four billion years \xE2\x80\x93 and twelve minutes.\""}}},
  {"end3", false, false, 12, 30, nullptr, {{1.0f, "e_krix", "Krix: \"Hehehe! The finest pilot of all ages. Krix will remember you... and your credits!\""}}},
  {"end4", false, false, 12, 30, "Life takes its own course again: from the first cells to the giants of the ice, from the first fire to the first machines \xE2\x80\x93 and one day, all the way to the stars.", {}},
  {"", false, true, 999, 30, nullptr, {}},
};
struct Ending : State {
  float t = 0, dt = 0, doneT = 0;
  size_t i = 0;
  bool done = false;
  std::set<std::string> said;
  void enter(const StateArg&) override {
    i = 0; flight.dist = 0; done = false;
    A::playSong("ending"); Main::setCursor(false); Fx::clear();
    // the flight passes all eight ages: keep their layers loaded for the ending
    Gfx::keepTiles(8);
    for (const char* r : ROUTE) Gfx::tileSet(r);
    start();
  }
  void start() { t = 0; said.clear(); }
  void leave() { Gfx::keepTiles(2); Main::setState("victory"); }
  void next() { if (i >= SCENES.size() - 1) { leave(); return; } i++; start(); }
  void input(float) override {
    if (t > 0.8f && (I::hit("confirm") || I::mouse.clicked)) {
      if (SCENES[i].credits && !done) { t = 9999; return; }
      next();
    }
  }
  void update(float d) override {
    t += d; dt = d;
    const Scene& s = SCENES[i];
    for (auto& l : s.lines) if (t >= l.at && !said.count(l.key)) { said.insert(l.key); A::voice(l.key); }
    if (!s.credits && t > s.dur) next();
    else if (s.credits && done && t > doneT + 6) leave();
  }
  void draw(Canvas& ctx) override {
    const Scene& s = SCENES[i];
    if (s.flight) drawFlight(ctx, t, dt);
    else if (s.credits) { bool end = drawCredits(ctx, std::min(t, 1e4f)); if (end && !done) { done = true; doneT = t; } }
    else still(ctx, s.key, t, s.dur, s.pan);
    if (!s.credits) {
      // a dark band behind the captions, so that they stay readable on bright pictures
      if (s.text || !s.lines.empty()) {
        ctx.fillStyle(linear(0, H - 190, 0, H - 46).stop(0, "rgba(0,0,0,0)").stop(0.45, "rgba(0,0,0,0.5)").stop(1, "rgba(0,0,0,0.7)"));
        ctx.fillRect(0, H - 190, W, 144);
      }
      cinemaBars(ctx);
      if (s.text) caption(ctx, s.text, t - 0.6f);
      // the latest line that has been spoken stays as a subtitle
      const SceneLine* cur = nullptr;
      for (auto& l : s.lines) if (t >= l.at) cur = &l;
      if (cur) caption(ctx, cur->text, t - cur->at);
    }
    // fade in and out of every scene
    float a = std::max({0.f, 1 - t / 0.8f, s.credits ? 0.f : (t - (s.dur - 0.8f)) / 0.8f});
    if (a > 0) { ctx.fillStyle(rgba(0, 0, 0, std::min(1.f, a))); ctx.fillRect(0, 0, W, H); }
    if (t > 1.5f && (int)std::floor(t * 2) % 2 && !s.credits) txt(ctx, "Fire to skip", W - 30, H - 22, 16, "rgba(220,230,240,0.5)", Align::Right, 600, BODY);
  }
};

/* ---------- name entry ---------- */
static const char* KEYROWS[] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
struct Cell { std::string ch; float x, y, w, h; };
struct NameEntry : State {
  float t = 0;
  std::string name;
  int sel = 0, rnk = 0;
  void enter(const StateArg&) override { t = 0; name = Store::getStr("lastName", ""); sel = 0; rnk = HS::rank(G::run.score); A::playSong("title"); Main::setCursor(true); }
  std::vector<Cell> cells() {
    std::vector<Cell> out;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) out.push_back({std::string(1, KEYROWS[r][c]), W / 2 - 330 + c * 66, 330.f + r * 62, 58, 52});
    out.push_back({"DEL", W / 2 - 330, 578, 190, 52});
    out.push_back({"SAVE", W / 2 - 124, 578, 250, 52});
    out.push_back({"SKIP", W / 2 + 142, 578, 190, 52});
    return out;
  }
  void press(const std::string& ch) {
    if (ch == "DEL") { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    else if (ch == "SAVE") save();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (name.size() < 10) { name += ch; A::sfx("menuMove"); }
  }
  void save() {
    std::string n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    if (n.empty()) n = "PILOT";
    Store::set("lastName", n);
    int pos = HS::add(n, G::run.score, G::run.level + 1);
    A::sfx("buy");
    StateArg a; a.mark = pos;
    Main::setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      if (ch.size() != 1) continue;
      char c = (char)std::toupper((unsigned char)ch[0]);
      if (((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '-' || c == '!') && name.size() < 10) { name += c; A::sfx("menuMove"); }
    }
    if (I::pressed.count("Backspace")) { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    auto cs = cells();
    static const std::map<std::string, std::pair<const char*, int>> NAV = {{"up", {"ArrowUp", 12}}, {"down", {"ArrowDown", 13}}, {"left", {"ArrowLeft", 14}}, {"right", {"ArrowRight", 15}}};
    auto nav = [](const char* d) { auto& n = NAV.at(d); return I::rep.count(n.first) || I::pad.dir.count(d) || I::pad.pressed.count(n.second); };
    auto rowOf = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto colOf = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    int s = sel;
    if (nav("right")) s = s >= 40 ? 40 + ((s - 40 + 1) % 3) : rowOf(s) * 10 + ((colOf(s) + 1) % 10);
    if (nav("left")) s = s >= 40 ? 40 + ((s - 40 + 2) % 3) : rowOf(s) * 10 + ((colOf(s) + 9) % 10);
    if (nav("down")) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)std::floor(colOf(s) / 3.4f)) : s + 10;
    if (nav("up")) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)std::floor(s / 3.4f)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    int hi = -1;
    for (int i = 0; i < (int)cs.size(); i++) if (inRect(I::mouse, cs[i].x, cs[i].y, cs[i].w, cs[i].h)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) press(cs[sel].ch);
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(float dt) override { t += dt; backdrop.update(dt); }
  void draw(Canvas& ctx) override {
    backdrop.draw(ctx);
    ctx.fillStyle("rgba(10,4,0,0.72)"); ctx.fillRect(0, 0, W, H);
    glowTxt(ctx, "NEW HIGHSCORE", W / 2, 80, 56, "#ffffff", "rgba(255,180,60,0.9)", 26);
    txt(ctx, "Rank " + std::to_string(rnk + 1) + " with " + U::fmt(G::run.score) + " points", W / 2, 140, 26, "#fff7b0", Align::Center, 700, BODY);
    txt(ctx, "Enter your name to join the highscore list \xE2\x80\x93 or skip it.", W / 2, 176, 22, "rgba(240,225,205,0.85)", Align::Center, 600, BODY);
    panel(ctx, W / 2 - 260, 210, 520, 80, 0.78f);
    std::string cur = (int)std::floor(t * 2.5f) % 2 ? "_" : " ";
    txt(ctx, name + (name.size() < 10 ? cur : ""), W / 2, 252, 40, "#ffffff", Align::Center, 900);
    auto cs = cells();
    for (int i = 0; i < (int)cs.size(); i++) {
      bool s = i == sel;
      const Cell& c = cs[i];
      ctx.fillStyle(s ? "rgba(255,150,40,0.6)" : c.ch.size() > 1 ? "rgba(60,160,220,0.3)" : "rgba(40,24,12,0.8)");
      ctx.beginPath(); ctx.roundRect(c.x, c.y, c.w, c.h, 8); ctx.fill();
      ctx.strokeStyle(s ? "#ffe8c0" : "rgba(255,190,110,0.3)"); ctx.lineWidth(s ? 2 : 1); ctx.stroke();
      txt(ctx, c.ch == " " ? "\xE2\x90\xA3" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 1 ? 20.f : 24.f, "#ffffff");
    }
    txt(ctx, "Type with the keyboard \xC2\xB7 Enter saves \xC2\xB7 Esc skips \xC2\xB7 Gamepad: A types, B deletes, Start saves", W / 2, H - 30, 18, "rgba(240,220,190,0.7)", Align::Center, 500, BODY);
  }
};

/* ---------- registry ---------- */
std::map<std::string, std::unique_ptr<State>>& stateMap();
void UI::init() {
  auto& m = stateMap();
  m["boot"] = std::make_unique<Boot>();
  m["title"] = std::make_unique<Title>();
  m["story"] = std::make_unique<Story>();
  m["options"] = std::make_unique<Options>();
  m["controls"] = std::make_unique<Controls>();
  m["highscores"] = std::make_unique<Highscores>();
  m["shop"] = std::make_unique<Shop>();
  auto p = std::make_unique<Play>();
  playState = p.get();
  m["play"] = std::move(p);
  m["gameover"] = std::make_unique<GameOver>();
  m["victory"] = std::make_unique<Victory>();
  m["ending"] = std::make_unique<Ending>();
  m["nameentry"] = std::make_unique<NameEntry>();
}

// for the main loop: pause when the window loses focus
void pausePlay() { if (playState && Main::state == "play") playState->pause(); }
bool playPaused() {
  if (Main::state == "play") return playState && playState->paused;
  return Main::state == "options" && optionsFromPlay;  // options opened from the pause menu
}
