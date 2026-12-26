// IRONFALL (native): screens - title, options, controls, play HUD, map and overlays, ending, highscores, name entry (ui.js)
#include <SDL3/SDL.h>
#include <ctime>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;
using namespace IR;
using G::run;
static constexpr double W = U::W, H = U::H;
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }
static bool blink(double v) { return (long)std::floor(v) % 2 != 0; }
static std::string upper(std::string s) { for (char& c : s) c = (char)std::toupper((unsigned char)c); return s; }
static std::string pad(const std::string& s, size_t n, char c = ' ') { return s.size() >= n ? s : std::string(n - s.size(), c) + s; }

/* ---------- drawing helpers ---------- */
// the font has 8 x 8 pixels per letter: size 16 gives letters made of the same pixels as the graphics
static void place(Canvas& g, const std::string& s, double& x, double& y, double size, Align al) {
  g.font(400, size); g.textAlign(Align::Left); g.textBaseline(Baseline::Alphabetic);
  const double w = al == Align::Left ? 0 : g.measureText(s);
  x = U::round(al == Align::Center ? x - w / 2 : al == Align::Right ? x - w : x); y = U::round(y + size / 2);
}
static void txt(Canvas& g, const std::string& s, double x, double y, double size, uint32_t color = 0xffffff, Align al = Align::Center) {
  if (s.empty()) return;
  place(g, s, x, y, size, al);
  const double d = std::max(2.0, size / 8);
  g.fillStyle(rgba(0, 0, 0, 0.85f)); g.fillText(s, x + d, y + d);
  g.fillStyle(col(color)); g.fillText(s, x, y);
}
// headline in chrome: sky above, sunset below
static void big(Canvas& g, const std::string& s, double cx, double cy, double size, bool hot = false) {
  if (s.empty()) return;
  Grad gr = linear(0, cy - size / 2, 0, cy + size / 2);
  if (hot) gr.stop(0, col(0xfff0c0)).stop(0.44, col(0xffb040)).stop(0.5, col(0xe04010)).stop(0.56, col(0xe04010)).stop(1, col(0x801008));
  else gr.stop(0, col(0xffffff)).stop(0.44, col(0x8ac8ff)).stop(0.5, col(0x2a4a9a)).stop(0.56, col(0xe06018)).stop(1, col(0xffb050));
  const double d = size / 8;
  static const int O[9][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {1, 1}, {-1, -1}, {1, -1}, {-1, 1}, {2, 2}};
  g.fillStyle(col(0x05060c));
  for (auto& o : O) { double x = cx + o[0] * d, y = cy + o[1] * d; place(g, s, x, y, size, Align::Center); g.fillText(s, x, y); }
  double x = cx, y = cy; place(g, s, x, y, size, Align::Center); g.fillStyle(gr); g.fillText(s, x, y);
}
static void panel(Canvas& g, double x, double y, double w, double h, double alpha = 0.8) {
  g.fillStyle(rgba(8, 10, 20, (float)alpha)); g.fillRect(x, y, w, h);
  g.fillStyle(col(0x5a6a88)); g.fillRect(x, y, w, 2); g.fillRect(x, y, 2, h);
  g.fillStyle(col(0x20283a)); g.fillRect(x, y + h - 2, w, 2); g.fillRect(x + w - 2, y, 2, h);
}
static void icon(Canvas& g, const std::string& name, double x, double y, double px = 2) {
  const As::Sprite* f = As::find(name);
  if (!f) return;
  g.smoothing(false);
  g.c.blit_image(BLRect(U::round(x - f->w * px / 2), U::round(y - f->h * px / 2), f->w * px, f->h * px), As::page(f->page).img, BLRectI(f->x, f->y, f->w, f->h));
}
static bool inRect(double x, double y, double w, double h) { const auto& m = I::mouse; return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
static void wrap(Canvas& g, const std::string& s, double x, double y, double w, double lh, double size) {
  const size_t n = (size_t)(w / size);
  std::string line;
  size_t p = 0;
  while (p <= s.size()) {
    size_t q = s.find(' ', p);
    if (q == std::string::npos) q = s.size();
    const std::string word = s.substr(p, q - p), t = line.empty() ? word : line + " " + word;
    if (t.size() > n && !line.empty()) { txt(g, line, x, y, size, 0xe8ecf6, Align::Left); line = word; y += lh; } else line = t;
    p = q + 1;
  }
  txt(g, line, x, y, size, 0xe8ecf6, Align::Left);
}
static void dim(Canvas& g, double a = 0.55) { if (a <= 0) return; g.fillStyle(rgba(4, 5, 12, (float)a)); g.fillRect(0, 0, W, H); }
// full-screen picture (640 x 360 pixels)
static void art(Canvas& g, const char* name, double dark = 0) {
  if (const Img* im = As::img(name)) Back::image(g, *im, 0, 0, W, H); else Back::rect(g, col(0x0a0812), 0, 0, W, H);
  if (dark) dim(g, dark);
}
static void logo(Canvas& g, double y, double t) {
  const Img* im = As::img("logo");
  if (!im || !im->ok()) { big(g, "IRONFALL", 330, y + 90, 64); return; }
  const double x = 26;
  g.smoothing(false);
  const BLRect to(x, y, im->w * 2, im->h * 2);
  g.c.blit_image(to, im->img);
  // light sweep, cut out by the letters
  const double sx = std::fmod(t * 0.32, 2.2) * im->w * 1.3 - 40;
  if (sx < im->w + 40) {
    BLImage s((int)im->w, (int)im->h, BL_FORMAT_PRGB32);
    BLContext c(s);
    c.clear_all();
    for (int yy = 0; yy < (int)im->h; yy += 2) c.fill_rect(BLRect(U::round(sx - yy * 0.5), yy, 14, 2), rgba(255, 255, 255, 0.75f));
    c.set_comp_op(BL_COMP_OP_DST_IN); c.blit_image(BLPointI(0, 0), im->img); c.end();
    g.c.blit_image(to, s);
  }
}
// embers rising over the title picture (one step at a time: they do not depend on the speed of the screen)
struct Ember { double x, y, vx, vy, p, t, l; };
static std::vector<Ember> embers;
static void stepEmbers(double dt) {
  if (embers.size() < 46 && U::random() < 0.4) { Ember e; e.x = U::rand(480.0, W); e.y = H + 6; e.vx = U::rand(-60.0, 10.0); e.vy = -U::rand(50.0, 150.0); e.p = U::rand(U::TAU); e.t = 0; e.l = U::rand(2.0, 5.0); embers.push_back(e); }
  for (auto& e : embers) { e.t += dt; e.x += (e.vx + std::sin(e.t * 3 + e.p) * 30) * dt; e.y += e.vy * dt; }
  embers.erase(std::remove_if(embers.begin(), embers.end(), [](const Ember& e) { return e.t > e.l; }), embers.end());
}
static void drawEmbers(Canvas& g) {
  for (auto& e : embers) { g.fillStyle(col(e.t < e.l * 0.3 ? 0xfff0a0 : e.t < e.l * 0.7 ? 0xff9a30 : 0xc03010)); const double s = e.p > 4 ? 4 : 2; g.fillRect(U::round(e.x / 2) * 2, U::round(e.y / 2) * 2, s, s); }
}

/* ---------- generic menu ---------- */
struct MenuItem { std::function<std::string()> label; std::function<void()> action; std::function<void(int, bool)> adjust; };
static MenuItem item(const std::string& s, std::function<void()> f) { return {[s] { return s; }, std::move(f), nullptr}; }
struct Menu {
  std::vector<MenuItem> items;
  int sel = 0;
  double x = 0, y = 0, w = 420, h = 54, gap = 12;
  int at() const { for (size_t i = 0; i < items.size(); i++) if (inRect(x - w / 2, y + i * (h + gap), w, h)) return (int)i; return -1; }
  void input() {
    const int n = (int)items.size();
    if (I::hit("up")) { sel = (sel + n - 1) % n; A::sfx("menuMove"); }
    if (I::hit("down")) { sel = (sel + 1) % n; A::sfx("menuMove"); }
    const int hi = at();
    if (I::mouse.moved && hi >= 0 && hi != sel) { sel = hi; A::sfx("menuMove"); }
    const MenuItem it = items[(size_t)sel];
    if (it.adjust) {
      if (I::hit("left")) it.adjust(-1, false);
      if (I::hit("right")) it.adjust(1, false);
      if (I::mouse.wheel && hi == sel) it.adjust(-I::mouse.wheel, false);
    }
    if (I::hit("confirm") || I::hit("fire") || (I::mouse.clicked && hi == sel && hi >= 0)) { if (it.action) { A::sfx("menuOk"); it.action(); } else if (it.adjust) it.adjust(1, true); }
  }
  void draw(Canvas& g, double t) const {
    for (size_t i = 0; i < items.size(); i++) {
      const double Y = y + i * (h + gap), X = x - w / 2; const bool on = (int)i == sel;
      if (on) { g.fillStyle(blink(t * 5) ? rgba(224, 96, 24, 0.75f) : rgba(190, 70, 16, 0.75f)); g.fillRect(X, Y, w, h); g.fillStyle(col(0xffd890)); g.fillRect(X, Y, w, 2); g.fillStyle(col(0x6a2008)); g.fillRect(X, Y + h - 2, w, 2); }
      txt(g, items[i].label(), x, Y + h / 2 + 1, 24, on ? 0xffffff : 0xc8d0e0);
    }
  }
};

/* ---------- highscores ---------- */
struct Score { std::string name; double score; int stage; std::string date; };
namespace HS {
static std::vector<Score> list() {
  std::vector<Score> l;
  const std::string s = Store::getStr("scores", "");
  for (size_t p = 0; p < s.size();) {  // one line per entry: name, score, stage and date with tabs between them
    size_t q = s.find('\n', p); if (q == std::string::npos) q = s.size();
    const std::string line = s.substr(p, q - p); p = q + 1;
    const size_t a = line.find('\t'), b = line.find('\t', a + 1), c = line.find('\t', b + 1);
    if (a == std::string::npos || b == std::string::npos || c == std::string::npos) continue;
    l.push_back({line.substr(0, a), std::atof(line.c_str() + a + 1), std::atoi(line.c_str() + b + 1), line.substr(c + 1)});
  }
  if (!l.empty()) return l;
  static const std::pair<const char*, int> D[10] = {{"IRONMAN", 250000}, {"STEEL", 200000}, {"BLASTER", 160000}, {"GYRO", 120000}, {"LASER", 90000}, {"REBOUND", 70000}, {"DIAMOND", 50000}, {"SPREAD", 30000}, {"ROOKIE", 15000}, {"CADET", 5000}};
  for (int i = 0; i < 10; i++) l.push_back({D[i].first, (double)D[i].second, std::max(1, 10 - i), ""});
  return l;
}
static int rank(double score) { if (score <= 0) return -1; const auto l = list(); size_t i = 0; while (i < l.size() && l[i].score >= score) i++; return i < 10 ? (int)i : -1; }
static int add(const std::string& name, double score, int stage) {
  auto l = list();
  size_t i = 0; while (i < l.size() && l[i].score >= score) i++;
  char date[16] = ""; const std::time_t now = std::time(nullptr); if (const std::tm* tm = std::localtime(&now)) std::strftime(date, sizeof date, "%Y-%m-%d", tm);
  l.insert(l.begin() + (long)i, {name, score, stage, date});
  if (l.size() > 10) l.resize(10);
  std::string s;
  for (auto& e : l) s += e.name + "\t" + std::to_string((long long)e.score) + "\t" + std::to_string(e.stage) + "\t" + e.date + "\n";
  Store::set("scores", s);
  return i < 10 ? (int)i : -1;
}
}  // namespace HS

static void play(int stage) { Arg a; a.stage = stage; Main::setState("play", a); }

/* ---------- title ---------- */
struct Title : Screen {
  double t = 0, idle = 0;
  int from = 0;
  Menu menu;
  void enter(const Arg&) override {
    t = idle = 0; A::playSong("title"); Main::setCursor(true); Fx::clear();
    const int last = std::min(G::reached(), (int)STAGES.size() - 1);
    from = last;
    menu = Menu();
    auto& it = menu.items;
    it.push_back(item("START GAME", [] { G::newRun(0); play(0); }));
    if (last > 0) it.push_back({[this] { return "STAGE < " + std::to_string(from + 1) + " >"; }, [this] { G::newRun(from); play(from); }, [this, last](int d, bool) { from = (from + d + last + 1) % (last + 1); A::sfx("menuMove"); }});
    it.push_back(item("HIGHSCORES", [] { Main::setState("highscores"); }));
    it.push_back(item("OPTIONS", [] { Arg a; a.back = "title"; Main::setState("options", a); }));
    it.push_back(item("CONTROLS", [] { Main::setState("controls"); }));
    it.push_back(item("QUIT", [] { Main::quit(); }));
    menu.x = 210; menu.y = H - 34 - it.size() * 38.0; menu.w = 340; menu.h = 34; menu.gap = 4;
  }
  void input(double) override { if (!I::pressed.empty() || I::mouse.moved || !I::pad.pressed.empty() || !I::pad.dir.empty()) idle = 0; menu.input(); }
  void update(double dt) override { t += dt; idle += dt; stepEmbers(dt); if (idle > 40) { Arg a; a.attract = true; Main::setState("highscores", a); } }
  void draw(Canvas& g) override {
    const Menu& m = menu;
    art(g, "title"); logo(g, 14, t); drawEmbers(g);
    panel(g, m.x - m.w / 2 - 14, m.y - 12, m.w + 28, m.items.size() * 38 + 20, 0.72);
    m.draw(g, t);
    if (m.items[(size_t)m.sel].adjust) { panel(g, m.x - m.w / 2 - 14, m.y - 46, m.w + 28, 32, 0.8); txt(g, upper(STAGES[(size_t)from].name), m.x, m.y - 29, 16, 0xffd890); }
    txt(g, "A TRIBUTE TO TURRICAN", W - 16, H - 40, 12, 0xffd8a0, Align::Right);
    txt(g, "CC-BY-SA 3.0 WAGIMINATOR.GITHUB.IO", W - 16, H - 18, 12, 0xd0d4e0, Align::Right);
  }
};

/* ---------- options ---------- */
struct Options : Screen {
  double t = 0;
  std::string back = "title";
  Menu menu;
  Options() {
    auto lvl = [](int v) { return std::string((size_t)v, '=') + std::string((size_t)(10 - v), '-'); };
    auto step = [](int v, int d, bool w) { v += d; return w && v > 10 ? 0 : std::min(10, std::max(0, v)); };
    auto on = [](bool v) { return std::string(v ? "ON" : "OFF"); };
    menu.items = {
      {[lvl] { return "MUSIC  " + lvl(A::musicLvl); }, nullptr, [step](int d, bool w) { A::setMusicLvl(step(A::musicLvl, d, w)); A::sfx("menuMove"); }},
      {[lvl] { return "SOUND  " + lvl(A::sfxLvl); }, nullptr, [step](int d, bool w) { A::setSfxLvl(step(A::sfxLvl, d, w)); A::sfx("spread"); }},
      {[on] { return "VOICE  " + on(A::voiceOn); }, nullptr, [](int, bool) { A::setVoice(!A::voiceOn); A::sfx("menuMove"); if (A::voiceOn) A::say("v_voice", 700, true); }},
      {[on] { return "SCANLINES  " + on(Main::scanlines); }, nullptr, [](int, bool) { Main::scanlines = !Main::scanlines; Store::setBool("scanlines", Main::scanlines); A::sfx("menuMove"); }},
      {[on] { return "SCREEN SHAKE  " + on(Main::shakeOn); }, nullptr, [](int, bool) { Main::shakeOn = !Main::shakeOn; Store::setBool("shake", Main::shakeOn); A::sfx("menuMove"); }},
      {[on] { return "FULLSCREEN  " + on(Main::isFullscreen()); }, [] { Main::toggleFullscreen(); }, nullptr},
      item("BACK", [this] { leave(); }),
    };
    menu.x = W / 2; menu.y = 222; menu.w = 640; menu.h = 44; menu.gap = 8;
  }
  void enter(const Arg& a) override { t = 0; back = a.back.empty() ? "title" : a.back; menu.sel = 0; Main::setCursor(true); }
  void leave() { Arg a; a.resume = back == "play"; Main::setState(back, a); }
  void input(double) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } menu.input(); }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    if (back == "play") { G::draw(g); dim(g, 0.74); } else art(g, "title", 0.76);
    big(g, "OPTIONS", W / 2, 110, 48);
    menu.draw(g, t);
    txt(g, "UP/DOWN SELECT   LEFT/RIGHT CHANGE   ESC BACK", W / 2, H - 40, 16, 0xa0a8b8);
  }
};

/* ---------- controls ---------- */
struct Controls : Screen {
  double t = 0;
  void enter(const Arg&) override { t = 0; }
  void input(double) override { if (t > 0.2 && (I::hit("back") || I::hit("confirm") || I::hit("fire") || I::mouse.clicked)) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    static const char* ROWS[12][4] = {{"ACTION", "KEYBOARD", "MOUSE", "GAMEPAD"}, {"RUN, AIM, CROUCH", "ARROWS OR WASD", "MOVE: AIM", "STICK, D-PAD"}, {"JUMP", "SPACE, K", "", "A"}, {"FIRE", "J, X", "LEFT", "X, RT"}, {"LIGHTNING BEAM", "L, C (HOLD)", "RIGHT", "Y, RB"},
      {"POWER LINE", "I, V", "MIDDLE", "LB, LT"}, {"GYROSCOPE", "SHIFT, G", "WHEEL", "B"}, {"DROP DOWN", "DOWN + JUMP", "", "DOWN + A"}, {"LOOK UP / DOWN", "HOLD UP / DOWN", "", "HOLD"}, {"DIVING BOOST", "SPACE, K", "", "A"}, {"MAP", "TAB", "", "BACK"}, {"PAUSE", "ESC, P", "", "START"}};
    static const int X[4] = {80, 400, 720, 930};
    art(g, "title", 0.8); big(g, "CONTROLS", W / 2, 60, 40);
    panel(g, 60, 108, W - 120, 366);
    for (int i = 0; i < 12; i++) for (int k = 0; k < 4; k++) txt(g, ROWS[i][k], X[k], 130 + i * 29.5, 16, i == 0 ? 0xffb050 : k == 0 ? 0xffffff : 0xa8dcff, Align::Left);
    static const char* L[5] = {"RED SWITCHES OPEN GATES. SHOOT THEM. THE MAP SHOWS WHERE THEY ARE.", "DIAMOND BLOCKS, CRACKED ROCK AND SOME EMPTY PLACES HIDE BONUS ITEMS.", "THE GYROSCOPE IS INVINCIBLE, FITS THROUGH LOW TUNNELS AND DROPS MINES.", "THE BEAM TURNS WITH UP AND DOWN AND REACHES AROUND THE CORNER.", "FULLSCREEN: F OR F11   SOUND ON/OFF: M"};
    for (int i = 0; i < 5; i++) txt(g, L[i], W / 2, 506 + i * 28, 14, 0xd8dce8);
    if (!blink(t * 2)) txt(g, "PRESS FIRE TO RETURN", W / 2, H - 38, 16, 0xffd890);
  }
};

/* ---------- highscore list ---------- */
struct Highscores : Screen {
  double t = 0;
  int mark = -1;
  bool attract = false;
  std::vector<Score> l;
  void enter(const Arg& a) override { t = 0; mark = a.mark; attract = a.attract; l = HS::list(); A::playSong("title"); Main::setCursor(true); }
  void input(double) override { if (t > 0.3 && (I::hit("back") || I::hit("confirm") || I::hit("fire") || I::mouse.clicked || (attract && (!I::pressed.empty() || !I::pad.pressed.empty())))) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(double dt) override { t += dt; if (attract && t > 14) Main::setState("title"); }
  void draw(Canvas& g) override {
    art(g, "title", 0.78); big(g, "HIGHSCORES", W / 2, 84, 48);
    panel(g, W / 2 - 440, 140, 880, 480);
    txt(g, "RANK", W / 2 - 420, 168, 16, 0xffb050, Align::Left); txt(g, "NAME", W / 2 - 300, 168, 16, 0xffb050, Align::Left); txt(g, "STAGE", W / 2 + 120, 168, 16, 0xffb050, Align::Left); txt(g, "SCORE", W / 2 + 420, 168, 16, 0xffb050, Align::Right);
    for (int i = 0; i < (int)std::min<size_t>(10, l.size()); i++) {
      const Score& e = l[(size_t)i];
      const double y = 210 + i * 40, x = std::max(0.0, (0.25 + i * 0.05 - t) * 900); const uint32_t c = i == mark ? (blink(t * 6) ? 0xffffff : 0xffd040) : i < 3 ? 0xfff0b0 : 0xc8d0e0;
      txt(g, pad(std::to_string(i + 1), 2), W / 2 - 420 + x, y, 24, c, Align::Left); txt(g, e.name, W / 2 - 300 + x, y, 24, c, Align::Left);
      txt(g, e.stage > (int)STAGES.size() ? "ALL" : std::to_string(e.stage), W / 2 + 130 + x, y, 24, c, Align::Left); txt(g, U::fmt(e.score), W / 2 + 420 + x, y, 24, c, Align::Right);
    }
    txt(g, "SCORES ARE SAVED ON THIS COMPUTER", W / 2, H - 44, 16, 0xa0a8b8);
  }
};

/* ---------- map: what has been seen so far; the goal is always marked ---------- */
struct MapView { Img im; int s = 4; };
static MapView map;
static void mapImage() {
  const Level& lv = *G::lv;
  const int s = map.s = std::max(2, (int)std::floor(std::min((W - 120) / lv.w, (H - 170) / lv.h))), mw = (lv.w + 3) / 4;
  static const uint32_t WC[6] = {0xa8683c, 0x7a5ad0, 0x6a9a3a, 0x98a0ac, 0x4a80d0, 0x40a0b0}, WD[6] = {0x4a2a1c, 0x33265e, 0x2c401c, 0x3e444c, 0x1e3560, 0x184858};
  const uint32_t wc = WC[lv.stage->world], wd = WD[lv.stage->world];
  BLImage im(lv.w * s, lv.h * s, BL_FORMAT_PRGB32);
  BLContext c(im);
  c.clear_all();
  for (int y = 0; y < lv.h; y++) for (int x = 0; x < lv.w; x++) {
    if (!lv.seen[(size_t)(y >> 2) * mw + (x >> 2)]) continue;
    const int id = lv.tiles[(size_t)y * lv.w + x];
    auto open = [&](int a, int b) { return a >= 0 && b >= 0 && a < lv.w && b < lv.h && !P::solid(lv.tiles[(size_t)b * lv.w + a]); };
    uint32_t k = 0x0e1220;
    if (id == TL::GATE) k = 0xff5030; else if (id == TL::PRIZE) k = 0xffd040; else if (id == TL::CRACK) k = 0xc8a878;
    else if (P::solid(id)) k = open(x - 1, y) || open(x + 1, y) || open(x, y - 1) || open(x, y + 1) ? wc : wd;
    else if (P::oneway(id)) k = 0xd8d8c0; else if (id == TL::LIQ || id == TL::LIQTOP) k = 0xd04a20; else if (id == TL::SPIKE) k = 0xe0e0f0;
    c.fill_rect(BLRectI(x * s, y * s, s, s), col(k));
  }
  c.end();
  map.im = Img(); map.im.img = im; map.im.w = (float)im.width(); map.im.h = (float)im.height(); map.im.pix = true;
}
static void drawMap(Canvas& g) {
  const Level& lv = *G::lv;
  if (!map.im.ok()) mapImage();
  const double s = map.s, k = s / T, ox = U::round((W - lv.w * s) / 2), oy = U::round(84 + (H - 154 - lv.h * s) / 2); const bool on = blink(Main::clock() * 4);
  dim(g, 0.78); big(g, upper(lv.stage->name), W / 2, 44, 32);
  panel(g, ox - 8, oy - 8, lv.w * s + 16, lv.h * s + 16, 0.9);
  g.smoothing(false); g.c.blit_image(BLRect(ox, oy, map.im.w, map.im.h), map.im.img);
  auto seen = [&](double x, double y) { const int i = (int)std::floor(y / T / 4) * ((lv.w + 3) / 4) + (int)std::floor(x / T / 4); return i >= 0 && i < (int)lv.seen.size() && lv.seen[(size_t)i]; };
  auto dot = [&](double x, double y, double r, uint32_t c) { const double X = U::round(ox + x * k), Y = U::round(oy + y * k); g.fillStyle(col(0)); g.fillRect(X - r - 2, Y - r - 2, r * 2 + 4, r * 2 + 4); g.fillStyle(col(c)); g.fillRect(X - r, Y - r, r * 2, r * 2); };
  for (auto& m : G::movers) if (seen(m.x + 60, m.yy)) { g.fillStyle(col(0xffc060)); g.fillRect(ox + m.x * k, oy + m.yy * k, m.w * k, std::max(2.0, s / 2)); }
  for (auto& c : G::checkpoints) if (seen(c.x, c.y - 20)) dot(c.x, c.y - 40, 3, c.on ? 0x50ff80 : 0xa06020);
  for (auto& w : lv.switches) if (!w.on) dot(w.x, w.y, 4, on ? 0xff3020 : 0xffb0a0);
  dot(lv.goal.x, lv.goal.y - 50, 5, on ? 0x60f0ff : 0xffffff);
  dot(G::player.x, G::player.y - 35, 5, on ? 0xffffff : 0xff9020);
  const std::pair<uint32_t, const char*> L[5] = {{0xff9020, "YOU"}, {0x60f0ff, lv.hasExit ? "EXIT" : "BOSS"}, {0x50ff80, "CHECKPOINT"}, {0xff3020, "SWITCH"}, {0xffc060, "LIFT"}};
  for (int i = 0; i < 5; i++) { const double x = 150 + i * 220; g.fillStyle(col(L[i].first)); g.fillRect(x, H - 34, 12, 12); txt(g, L[i].second, x + 22, H - 27, 16, 0xd0d8e8, Align::Left); }
}

/* ---------- head-up display ---------- */
static uint32_t weaponColor(const std::string& w) { return w == "spread" ? 0xff7a50 : w == "laser" ? 0x50c8ff : w == "bounce" ? 0x60ff70 : w == "flame" ? 0xffb840 : 0xd880ff; }
static void segs(Canvas& g, double x, double y, int n, double f, double w, double h, uint32_t c, uint32_t dark = 0x1a1e2c) {
  for (int i = 0; i < n; i++) { const bool on = i < std::ceil(f * n - 0.001); g.fillStyle(col(on ? c : dark)); g.fillRect(x + i * (w + 2), y, w, h); if (on) { g.fillStyle(rgba(255, 255, 255, 0.45f)); g.fillRect(x + i * (w + 2), y, w, 2); } }
}
static void drawHUD(Canvas& g) {
  const Player& p = G::player; const double f = run.energy / G::MAX_E, t = G::t;
  panel(g, 12, 10, 330, 74, 0.62);
  txt(g, pad(U::fmt(run.score), 9), 170, 30, 16); txt(g, "1UP", 26, 30, 16, 0xffb050, Align::Left);
  icon(g, "it_health", 40, 60, 1); segs(g, 60, 52, 20, f, 8, 16, f > 0.5 ? 0x40e070 : f > 0.25 ? 0xffc830 : blink(t * 6) ? 0xff3020 : 0xff8060);
  icon(g, "it_life", 284, 60, 1); txt(g, "x" + std::to_string(run.lives), 300, 61, 16, 0xffffff, Align::Left);
  const int tm = (int)std::max(0.0, std::ceil(G::time)); const bool low = tm < 30 && blink(t * 4);
  panel(g, W / 2 - 62, 10, 124, 46, 0.62); txt(g, "TIME", W / 2, 22, 8, 0xffb050); txt(g, pad(std::to_string(tm), 3, '0'), W / 2, 41, 24, low ? 0xff4030 : 0xffffff);
  panel(g, W - 322, 10, 310, 46, 0.62);
  icon(g, "it_diamond", W - 296, 33, 1.5); txt(g, pad(std::to_string(run.diamonds % 100), 2, '0'), W - 276, 34, 16, 0xa0f4ff, Align::Left);
  icon(g, "it_line", W - 204, 33, 1); txt(g, "x" + std::to_string(run.lines), W - 182, 34, 16, 0xffffff, Align::Left);
  icon(g, "it_gyro", W - 104, 33, 1); txt(g, "x" + std::to_string(run.gyros), W - 82, 34, 16, 0xffffff, Align::Left);
  panel(g, 12, H - 58, 330, 46, 0.62);
  icon(g, "it_w_" + run.weapon, 38, H - 35, 1.25); txt(g, upper(G::weaponName(run.weapon)), 64, H - 34, 16, weaponColor(run.weapon), Align::Left); segs(g, 256, H - 44, 4, run.power / 4.0, 16, 18, 0xffb040);
  if (p.gyro > 0) { txt(g, "GYRO", 360, H - 26, 16, 0xc0e0ff, Align::Left); segs(g, 432, H - 34, 16, p.gyro / 8, 6, 14, 0x90d0ff); }
  if (p.shield > 0) { txt(g, "SHIELD", 360, H - 50, 16, 0xa0b8ff, Align::Left); segs(g, 464, H - 58, 14, p.shield / 12, 6, 14, 0x80a0ff); }
  if (G::lv->jet && !G::hasArena) segs(g, W - 322, 64, 31, G::progress(), 8, 6, 0xff9a30);
  else if (!G::hasArena) txt(g, std::string(I::lastDevice == I::Device::pad ? "BACK" : "TAB") + ": MAP", W - 16, H - 22, 8, 0xa8b0c0, Align::Right);
  if (Boss* b = G::boss.get(); b && b->entered && !b->dead) {
    txt(g, b->name, W / 2, 76, 16, 0xff9070); panel(g, W / 2 - 253, 90, 506, 20, 0.7); segs(g, W / 2 - 249, 94, 50, b->hp / b->maxHp, 8, 12, 0xff4028, 0x2a1014);
    txt(g, b->vulnText(), W / 2, 124, 8, 0xa0e8ff);
  }
  if (G::cheat && !G::bot) { g.fillStyle(col(0xffd040)); g.fillRect(W - 8, H - 8, 6, 6); }
}

static void drawPhaseOverlay(Canvas& g) {
  const double t = G::phaseT;
  if (!G::msg.s.empty() && G::phase != "clear") txt(g, G::msg.s, W / 2, 160, 24, blink(G::msg.t * 6) ? 0xffffff : 0x80ff90);
  if (G::phase == "intro" || (G::phase == "play" && G::t < 3.6)) {
    const double tt = G::t, a = tt > 3 ? std::max(0.0, (3.6 - tt) / 0.6) : 1, x = (std::max(0.0, 0.35 - tt) / 0.35) * W; const Stage& st = *G::lv->stage;
    g.save(); g.globalAlpha(a); g.fillStyle(rgba(4, 5, 14, 0.72f)); g.fillRect(0, H / 2 - 128, W, 166); g.fillStyle(col(0xff9a30)); g.fillRect(0, H / 2 - 128, W, 2); g.fillRect(0, H / 2 + 36, W, 2);
    txt(g, "STAGE " + std::to_string(run.stage + 1), W / 2 - x, H / 2 - 100, 24, 0xffb050);
    big(g, upper(st.name), W / 2 + x, H / 2 - 50, 56);
    std::string sub = upper(st.sub); for (size_t q; (q = sub.find("\xE2\x80\x93")) != std::string::npos;) sub.replace(q, 3, "-");
    txt(g, sub, W / 2, H / 2 + 10, 16, 0xe0e6f4);
    g.restore();
  } else if (G::phase == "warning") {
    g.fillStyle(blink(t * 5) ? rgba(255, 0, 0, 0.14f) : rgba(0, 0, 0, 0.1f)); g.fillRect(0, 0, W, H);
    g.fillStyle(rgba(20, 0, 0, 0.75f)); g.fillRect(0, H / 2 - 74, W, 144);
    for (double y : {H / 2 - 74, H / 2 + 58}) for (double x = -40; x < W + 40; x += 40) { const double q = x + std::fmod(t * 60, 40); g.fillStyle(col(0xffc020)); g.fillRect(q, y, 20, 12); g.fillStyle(col(0x181008)); g.fillRect(q + 20, y, 20, 12); }
    big(g, "WARNING", W / 2, H / 2 - 20, 64, true);
    if (G::boss) txt(g, G::boss->name + " APPROACHING", W / 2, H / 2 + 36, 16, 0xffd0c0);
  } else if (G::phase == "clear" && t > 1.4) {
    const auto& cb = G::clearBonus; const double x = (std::max(0.0, 1.7 - t) / 0.3) * W;
    g.save(); g.translate(x, 0);
    panel(g, W / 2 - 320, H / 2 - 160, 640, 320, 0.88);
    big(g, "STAGE CLEAR", W / 2, H / 2 - 104, 48);
    const std::pair<const char*, std::string> rows[4] = {{"TIME BONUS", U::fmt(run.cheated ? 0 : cb.time)}, {"BOSS BONUS", U::fmt(run.cheated ? 0 : cb.boss)}, {"ENEMIES DESTROYED", std::to_string((int)U::round(cb.ratio * 100)) + "%"}, {"DIAMONDS", U::fmt(run.diamonds)}};
    for (int i = 0; i < 4; i++) if (t >= 1.9 + i * 0.25) { txt(g, rows[i].first, W / 2 - 280, H / 2 - 36 + i * 38, 16, 0xc0c8d8, Align::Left); txt(g, rows[i].second, W / 2 + 280, H / 2 - 36 + i * 38, 16, 0xfff0a0, Align::Right); }
    if (t > 3 && blink(t * 2)) txt(g, "PRESS FIRE", W / 2, H / 2 + 132, 16, 0xffb050);
    g.restore();
  }
  if (G::gameOverT > 0) big(g, "GAME OVER", W / 2, H / 2, 72, true);
  else if (G::player.dead > 0 && run.lives >= 0 && G::player.dead < 1.8) txt(g, "LIVES LEFT " + std::to_string(run.lives), W / 2, H / 2, 24);
}

/* ---------- play ---------- */
struct Play : Screen {
  bool pausedOn = false, done = false;
  double t = 0;
  Menu menu;
  Play() {
    menu.items = {item("RESUME", [this] { pausedOn = false; }), item("OPTIONS", [] { Arg a; a.back = "play"; Main::setState("options", a); }), item("QUIT TO TITLE", [this] { pausedOn = false; Main::setCursor(true); Main::setState("title"); })};
    menu.x = W / 2; menu.y = 330; menu.w = 460;
  }
  void enter(const Arg& a) override {
    if (a.resume) { pausedOn = true; return; }
    pausedOn = done = false; t = 0;
    G::gameOverT = 0;
    G::startStage(a.stage);
    G::onGameOver = [] { Main::setState("gameover"); };
  }
  void pause() { if (!pausedOn && !(G::gameOverT > 0)) { pausedOn = true; menu.sel = 0; A::sfx("menuBack"); } }
  void input(double) override {
    if (pausedOn) { if (I::hit("pause") || I::hit("back")) { pausedOn = false; A::sfx("menuOk"); return; } menu.input(); return; }
    if (I::hit("map") || (G::showMap && (I::hit("pause") || I::hit("back")))) { G::showMap = !G::showMap; if (G::showMap) mapImage(); A::sfx("menuMove"); return; }
    if (I::hit("pause")) { pause(); return; }
    if (G::cheat && I::hit("boss") && !(G::gameOverT > 0)) { A::sfx(G::toBoss() ? "portal" : "deny"); return; }
    if (G::cheat && I::hit("skip") && !(G::gameOverT > 0)) { A::sfx("portal"); finishStage(); return; }
    if (G::phase == "clear" && G::phaseT > 3 && (I::hit("confirm") || I::hit("fire") || I::hit("jump") || I::mouse.clicked)) finishStage();
  }
  void finishStage() {
    if (done) return;
    done = true;
    if (run.stage >= (int)STAGES.size() - 1) Main::setState("victory"); else play(run.stage + 1);
  }
  void update(double dt) override {
    Main::setCursor(pausedOn);
    if (pausedOn) return;
    t += dt;
    if (G::showMap) return;  // the game waits while the map is open
    G::update(dt);
    if (Main::state != "play") return;
    G::drawnStep();
    if (G::phase == "clear" && G::phaseT > 10) finishStage();
  }
  void draw(Canvas& g) override {
    G::draw(g);
    drawHUD(g);
    drawPhaseOverlay(g);
    if (G::showMap && !pausedOn) drawMap(g);
    if (G::mouseMode && !pausedOn && !G::showMap && G::player.dead <= 0) {
      const double x = U::round(I::mouse.x), y = U::round(I::mouse.y);
      for (int o : {2, 0}) { g.fillStyle(col(o ? 0x000000 : 0xffe080)); g.fillRect(x - 16 + o, y - 1 + o, 10, 2); g.fillRect(x + 6 + o, y - 1 + o, 10, 2); g.fillRect(x - 1 + o, y - 16 + o, 2, 10); g.fillRect(x - 1 + o, y + 6 + o, 2, 10); }
    }
    if (pausedOn) { dim(g, 0.7); big(g, "PAUSED", W / 2, 240, 56); menu.draw(g, Main::clock()); }
  }
};
static Play* playState = nullptr;

/* ---------- game over ---------- */
static void afterGame() { Main::setState(!run.cheated && HS::rank(run.score) >= 0 ? "nameentry" : "highscores"); }
struct GameOver : Screen {
  double t = 0;
  void enter(const Arg&) override { t = 0; A::jingle("j_gameover"); Main::setCursor(true); }
  void input(double) override { if (t > 1.2 && (I::hit("confirm") || I::mouse.clicked || I::hit("back") || I::hit("fire"))) afterGame(); }
  void update(double dt) override { t += dt; G::t += dt; Fx::update(dt); if (t > 9) afterGame(); }
  void draw(Canvas& g) override {
    G::draw(g); dim(g, std::min(0.78, t * 0.5));
    big(g, "GAME OVER", W / 2, H / 2 - 80, 80, true);
    txt(g, "FINAL SCORE", W / 2, H / 2 + 16, 16, 0xffb050); txt(g, U::fmt(run.score), W / 2, H / 2 + 60, 40, 0xfff0a0);
    txt(g, "STAGE " + std::to_string(run.stage + 1) + ": " + upper(G::lv->stage->name), W / 2, H / 2 + 116, 16, 0xd0d8e8);
    txt(g, "CONTINUE ANY TIME FROM THE TITLE MENU", W / 2, H / 2 + 150, 16, 0xa0a8b8);
  }
};

/* ---------- ending: two pictures, then the result ---------- */
static const struct { const char* img; double dur; const char* text; } END[2] = {
  {"end1", 11, "The Overmind falls silent. One after the other the lights of the machine world go out, and chains of fire run through its iron shell. The suit has just enough power left to reach the moon."},
  {"end2", 12, "Weeks later the first rain falls on the freed planet. Where the foundries stood, rivers find their way back. Somebody takes a rest on the skull of the last machine - and keeps the gun within reach."},
};
struct Victory : Screen {
  double t = 0, bonus = 0;
  int page = 0;
  void enter(const Arg&) override {
    t = 0; page = 0;
    run.stage = (int)STAGES.size();  // all stages done (shown as "ALL")
    bonus = run.cheated ? 0 : (run.lives + 1) * 25000.0;
    if (bonus) G::addScore(bonus);
    Main::setCursor(true); Fx::clear(); Fx::shake = 0; Fx::flash = 0;
    A::playSong("ending"); A::say("v_mission", 700, true);
  }
  void next() { if (page < 2) { page++; t = 0; } else afterGame(); }
  void input(double) override { if (t > 1.2 && (I::hit("confirm") || I::mouse.clicked || I::hit("fire"))) next(); }
  void update(double dt) override {
    t += dt;
    if (page < 2 && t > END[page].dur + 6) next();
    if (page == 0 && U::random() < dt * 2.5) A::sfx(U::random() < 0.3 ? "boomBig" : "boom");
  }
  void draw(Canvas& g) override {
    if (page < 2) {
      const auto& e = END[page]; art(g, e.img);
      if (page == 0) for (int i = 0, k = (int)std::floor(t * 9) % 15; i < 4; i++) { const int q = (k + i * 4) % 15, h = (int)std::floor((t * 9 + i * 4) / 15) * 7 + i * 13; icon(g, "boom" + std::to_string(q), 200 + (h * 53) % 420, 130 + (h * 37) % 380, 3); }
      g.fillStyle(rgba(4, 5, 14, 0.72f)); g.fillRect(0, H - 172, W, 172); g.fillStyle(col(0xff9a30)); g.fillRect(0, H - 172, W, 2);
      wrap(g, std::string(e.text).substr(0, (size_t)std::floor(t * 34)), 80, H - 138, W - 160, 32, 16);
      if (t < 0.8) dim(g, 1 - t / 0.8);
      return;
    }
    art(g, "end2", 0.55); big(g, "MISSION COMPLETE", W / 2, 150, 64);
    panel(g, W / 2 - 320, 260, 640, 220, 0.85);
    txt(g, "LIVES BONUS", W / 2 - 280, 304, 16, 0xc0c8d8, Align::Left); txt(g, U::fmt(bonus), W / 2 + 280, 304, 16, 0xfff0a0, Align::Right);
    txt(g, "FINAL SCORE", W / 2, 366, 16, 0xffb050); txt(g, U::fmt(run.score), W / 2, 420, 48, 0xfff0a0);
    if (t > 1.2 && blink(t * 2)) txt(g, "PRESS FIRE", W / 2, 560, 16);
  }
};

/* ---------- name entry (optional) ---------- */
struct NameEntry : Screen {
  double t = 0;
  std::vector<std::string> name;  // one entry per letter
  int sel = 0, rank = 0;
  struct Cell { std::string ch; double x, y, w, h; };
  std::vector<Cell> cells;
  NameEntry() {
    static const char* KEYS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) cells.push_back({std::string(1, KEYS[r][c]), W / 2 - 330 + c * 66, 330.0 + r * 62, 58, 52});
    const double y = 330 + 4 * 62;
    cells.push_back({"DEL", W / 2 - 330, y, 190, 52}); cells.push_back({"SAVE", W / 2 - 124, y, 250, 52}); cells.push_back({"SKIP", W / 2 + 142, y, 190, 52});
  }
  static std::vector<std::string> letters(const std::string& s) { std::vector<std::string> o; for (size_t i = 0; i < s.size();) { size_t n = 1; while (i + n < s.size() && (s[i + n] & 0xC0) == 0x80) n++; o.push_back(s.substr(i, n)); i += n; } return o; }
  std::string text() const { std::string s; for (auto& c : name) s += c; return s; }
  void enter(const Arg&) override { t = 0; name = letters(Store::getStr("lastName", "")); sel = 0; rank = HS::rank(run.score); A::playSong("title"); Main::setCursor(true); }
  void press(const std::string& ch) {
    if (ch == "DEL") { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    else if (ch == "SAVE") save();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (name.size() < 10) { name.push_back(ch); A::sfx("menuMove"); }
  }
  void save() {
    std::string n = text();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    while (!n.empty() && n.back() == ' ') n.pop_back();
    if (n.empty()) n = "PLAYER";
    Store::set("lastName", n);
    Arg a; a.mark = HS::add(n, run.score, run.stage + 1);
    A::sfx("extra");
    Main::setState("highscores", a);
  }
  void input(double) override {
    for (std::string c : I::typed) {
      if (c.size() == 1) c[0] = (char)std::toupper((unsigned char)c[0]);
      else if (c == "ä") c = "Ä"; else if (c == "ö") c = "Ö"; else if (c == "ü") c = "Ü";
      const bool good = c == "Ä" || c == "Ö" || c == "Ü" || (c.size() == 1 && (std::isalnum((unsigned char)c[0]) || std::string(" .-!").find(c[0]) != std::string::npos));
      if (good && name.size() < 10) { name.push_back(c); A::sfx("menuMove"); }
    }
    if (I::pressed.count("Backspace")) { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    // navigation with gamepad (and arrow keys)
    int s = sel;
    auto row = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto co = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    auto nav = [](const char* key, const char* dir, int b) { return I::rep.count(key) || I::pad.dir.count(dir) || I::pad.pressed.count(b); };
    if (nav("ArrowRight", "right", 15)) s = s >= 40 ? 40 + ((s - 40 + 1) % 3) : row(s) * 10 + ((co(s) + 1) % 10);
    if (nav("ArrowLeft", "left", 14)) s = s >= 40 ? 40 + ((s - 40 + 2) % 3) : row(s) * 10 + ((co(s) + 9) % 10);
    if (nav("ArrowDown", "down", 13)) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)std::floor(co(s) / 3.4)) : s + 10;
    if (nav("ArrowUp", "up", 12)) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)std::floor(s / 3.4)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    int hi = -1;
    for (size_t i = 0; i < cells.size(); i++) if (inRect(cells[i].x, cells[i].y, cells[i].w, cells[i].h)) hi = (int)i;
    if ((I::mouse.moved || I::mouse.clicked) && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) { press(cells[(size_t)sel].ch); if (Main::state != "nameentry") return; }
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    art(g, "title", 0.78);
    big(g, "NEW HIGHSCORE", W / 2, 78, 40);
    txt(g, "RANK " + std::to_string(rank + 1) + " WITH " + U::fmt(run.score) + " POINTS", W / 2, 136, 16, 0xfff7b0);
    txt(g, "ENTER YOUR NAME OR SKIP IT", W / 2, 172, 16, 0xc0c8d8);
    panel(g, W / 2 - 260, 210, 520, 80);
    std::string s = text(); size_t n = name.size();
    if (n < 10) { s += blink(t * 2.5) ? "_" : " "; n++; }
    txt(g, s + std::string(10 - n, ' '), W / 2, 252, 32);
    for (size_t i = 0; i < cells.size(); i++) {
      const Cell& c = cells[i]; const bool on = (int)i == sel, word = c.ch.size() > 1;
      g.fillStyle(col(on ? 0xc85a18 : word ? 0x4a2a14 : 0x14161f)); g.fillRect(c.x, c.y, c.w, c.h);
      g.fillStyle(col(on ? 0xffd8a0 : 0x4a5468)); g.fillRect(c.x, c.y, c.w, 2); g.fillRect(c.x, c.y, 2, c.h);
      txt(g, c.ch == " " ? "_" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, word ? 16 : 24);
    }
    txt(g, "KEYBOARD: TYPE, ENTER SAVES, ESC SKIPS   PAD: A TYPES, B DELETES, START SAVES", W / 2, H - 26, 12, 0xa0a8b8);
  }
};

/* ---------- interface to main.cpp ---------- */
void UI::init() {
  registerState("title", new Title); registerState("options", new Options); registerState("controls", new Controls); registerState("highscores", new Highscores);
  registerState("play", playState = new Play); registerState("gameover", new GameOver); registerState("victory", new Victory); registerState("nameentry", new NameEntry);
}
bool UI::paused() { return playState && playState->pausedOn && (Main::state == "play" || Main::state == "options"); }
void UI::pausePlay() { if (playState && Main::state == "play") playState->pause(); }
void UI::secretInput() {
  static std::string typed;
  auto toggle = [] { G::cheat = !G::cheat; if (G::cheat) run.cheated = true; A::sfx(G::cheat ? "secret" : "secretOff"); };
  if (Main::state == "nameentry") { typed.clear(); return; }
  static const char CODE[] = {83, 84, 69, 69, 76, 83, 75, 73, 78, 0};
  for (auto& c : I::typed) if (c.size() == 1) typed += (char)std::toupper((unsigned char)c[0]);
  if (typed.size() > 12) typed.erase(0, typed.size() - 12);
  if (typed.size() >= 9 && typed.compare(typed.size() - 9, 9, CODE) == 0) { typed.clear(); toggle(); }
  static const int SEQ[10] = {12, 12, 13, 13, 14, 15, 14, 15, 1, 0};
  if (I::seq.size() >= 10 && std::equal(I::seq.end() - 10, I::seq.end(), SEQ)) { I::seq.clear(); toggle(); }
}
std::string UI::info() {
  if (!G::lv) return "";
  char b[256];
  std::snprintf(b, sizeof b, "stage %d %s, player %.1f,%.1f, energy %.0f, lives %d, score %.0f, %d enemies%s", run.stage + 1, G::phase.s, G::player.x, G::player.y, run.energy, run.lives, run.score, (int)G::enemies.size(), G::boss ? (", boss " + std::to_string((int)G::boss->hp)).c_str() : "");
  return b;
}
