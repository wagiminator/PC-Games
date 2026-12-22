// DREAMHOP (native): screens - loading, title, story, world map, play with HUD and pause, results, ending, highscores,
// name entry (counterpart of ui.js)
#include <algorithm>
#include <cstring>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

using namespace DH;
using namespace DH::Gfx;
using U::clamp;
using U::TAU;
namespace I = Input;
static constexpr double W = U::W, H = U::H;
static const int N = 15;

static void go(const std::string& s, const Arg& a = {}) { Main::setState(s, a); }
static void big(Canvas& g, const std::string& s, double x, double y, double size, const char* col = "#ffffff", Align al = Align::Center, double a = 1) { Gfx::text(g, s, x, y, size, col, al, a); }
static void txt(Canvas& g, const std::string& s, double x, double y, double size, const char* col = "#ffffff", Align al = Align::Center, bool shadow = true) {
  g.font(600, size, Family::Body); g.textAlign(al); g.textBaseline(Baseline::Middle);
  if (shadow) { g.lineJoin(BL_STROKE_JOIN_ROUND); g.strokeStyle("rgba(50,16,80,0.85)"); g.lineWidth(std::max(3.0, size * 0.17)); g.strokeText(s, x, y); }
  g.fillStyle(col); g.fillText(s, x, y);
}
static void panel(Canvas& g, double x, double y, double w, double h, double a = 0.82) {
  g.fillStyle(rgba(46, 20, 92, (float)a)); g.beginPath(); g.roundRect(x, y, w, h, 26); g.fill(); g.strokeStyle("#ffcdf0"); g.lineWidth(4); g.stroke();
  g.save(); g.lineDash({12, 9}); g.lineCap(BL_STROKE_CAP_BUTT); g.strokeStyle("rgba(255,205,240,0.45)"); g.lineWidth(2.5); g.beginPath(); g.roundRect(x + 9, y + 9, w - 18, h - 18, 19); g.stroke(); g.restore();
}
// a text over several lines, of which only the first n characters are shown
static void wrap(Canvas& g, const std::string& s, double x, double y, double w, double lh, double size, const char* col, int n = 1 << 30) {
  g.font(600, size, Family::Body);
  std::string line;
  double yy = y;
  size_t p = 0;
  auto put = [&] { if (n > 0) txt(g, line.substr(0, (size_t)std::max(0, n)), x, yy, size, col); };
  while (p <= s.size()) {
    size_t q = s.find(' ', p);
    if (q == std::string::npos) q = s.size();
    std::string word = s.substr(p, q - p), tt = line.empty() ? word : line + " " + word;
    p = q + 1;
    if (!line.empty() && g.measureText(tt) > w) { put(); n -= (int)line.size() + 1; line = word; yy += lh; } else line = tt;
  }
  put();
}
static bool inRect(double x, double y, double w, double h) { return I::mouse.x >= x && I::mouse.x <= x + w && I::mouse.y >= y && I::mouse.y <= y + h; }
static void dim(Canvas& g, double a) { g.fillStyle(rgba(28, 8, 56, (float)a)); g.fillRect(0, 0, W, H); }
static bool picture(Canvas& g, const std::string& n, double z = 1, double ox = 0, double oy = 0, double alpha = 1) {
  const Img* im = As::img(n);
  if (!im) { g.fillStyle("#2a1450"); g.fillRect(0, 0, W, H); return false; }
  Back::image(g, *im, (W - W * z) / 2 + ox, (H - H * z) / 2 + oy, W * z, H * z, alpha);
  return true;
}
static bool click() { return I::hit("confirm") || I::hit("jump") || I::mouse.clicked; }

/* ---------- transition: an iris that closes and opens ---------- */
static struct Iris { double t = 1; int dir = 1; double x = W / 2, y = H / 2; std::function<void()> cb; } iris;
static void change(const std::string& state, const Arg& arg = {}, double x = W / 2, double y = H / 2) { if (iris.cb) return; iris.dir = -1; iris.x = x; iris.y = y; iris.cb = [state, arg] { go(state, arg); }; }
void UI::irisUpdate(double dt) {
  iris.t = clamp(iris.t + iris.dir * dt * 2.6, 0, 1);
  if (iris.t <= 0 && iris.cb) { auto f = std::move(iris.cb); iris.cb = nullptr; f(); iris.dir = 1; iris.x = W / 2; iris.y = H / 2; }
}
void UI::irisDraw(Canvas& g) {
  if (iris.t >= 1) return;
  const double r = std::pow(iris.t, 1.4) * 800;
  g.fillStyle("#1c0838"); g.beginPath(); g.rect(-60, -60, W + 120, H + 120);
  if (r > 1) { for (int i = 0; i <= 40; i++) { const double a = -(i / 40.0) * TAU, q = r * (1 + 0.07 * std::cos(a * 5 + iris.t * 4)), x = iris.x + std::cos(a) * q, y = iris.y + std::sin(a) * q; if (i) g.lineTo(x, y); else g.moveTo(x, y); } g.closePath(); }
  g.fillEvenOdd();
}

/* ---------- menus ---------- */
struct Item { std::function<std::string()> label; std::function<void()> action; std::function<void(int, bool)> adjust; std::function<bool()> when; };
static Item item(const std::string& l, std::function<void()> act, std::function<bool()> when = nullptr) { return {[l] { return l; }, act, nullptr, when}; }
struct Menu {
  std::vector<Item> items;
  double x, y, w = 420, h = 58, gap = 10;
  int sel = 0;
  std::vector<Item*> shown() { std::vector<Item*> v; for (auto& i : items) if (!i.when || i.when()) v.push_back(&i); return v; }
  void input() {
    auto L = shown();
    const int n = (int)L.size();
    sel = std::min(sel, n - 1);
    if (I::hit("up")) { sel = (sel + n - 1) % n; A::sfx("move"); }
    if (I::hit("down")) { sel = (sel + 1) % n; A::sfx("move"); }
    int hi = -1;
    for (int i = 0; i < n && hi < 0; i++) if (inRect(x - w / 2, y + i * (h + gap), w, h)) hi = i;
    if (I::mouse.moved && hi >= 0 && hi != sel) { sel = hi; A::sfx("move"); }
    Item it = *L[sel];
    if (it.adjust) { if (I::hit("left")) it.adjust(-1, false); if (I::hit("right")) it.adjust(1, false); }
    if (I::hit("confirm") || (I::mouse.clicked && hi == sel && hi >= 0)) { if (it.action) { A::sfx("ok"); it.action(); } else if (it.adjust) it.adjust(1, true); }
  }
  void draw(Canvas& g, double t) {
    static const int STAR = As::find("q_star");
    auto L = shown();
    for (int i = 0; i < (int)L.size(); i++) {
      const bool on = i == sel;
      const double s = on ? 1.05 + 0.02 * std::sin(t * 6) : 1, yy0 = y + i * (h + gap), ww = w * s, hh = h * s, xx = x - ww / 2, yy = yy0 - (hh - h) / 2;
      g.fillStyle(linear(0, yy, 0, yy + hh).stop(0, on ? "#ff9ad8" : "rgba(130,90,220,0.88)").stop(1, on ? "#f0489c" : "rgba(76,40,160,0.88)"));
      g.strokeStyle(on ? "#ffffff" : "#d8b8ff"); g.lineWidth(on ? 5 : 3); g.beginPath(); g.roundRect(xx, yy, ww, hh, hh / 2.2); g.fill(); g.stroke();
      big(g, L[i]->label(), x, yy0 + h / 2 + 1, on ? 31 : 27, on ? "#fff8c8" : "#ffffff");
      if (on) { spr(g, STAR, xx + 2, yy0 + h / 2, Op().S(0.95).R(std::sin(t * 4) * 0.3)); spr(g, STAR, xx + ww - 2, yy0 + h / 2, Op().S(0.95).R(-std::sin(t * 4) * 0.3)); }
    }
  }
};

/* ---------- highscores and progress ---------- */
struct Score { std::string name; double score; std::string stage; };
static std::vector<Score> scores() {
  std::vector<Score> v;
  std::string s = Store::getStr("scores2", "");
  size_t p = 0;
  while (p < s.size()) {
    size_t e = s.find('\n', p);
    if (e == std::string::npos) e = s.size();
    std::string l = s.substr(p, e - p);
    p = e + 1;
    size_t a = l.find('|'), b = a == std::string::npos ? a : l.find('|', a + 1);
    if (b == std::string::npos) continue;
    v.push_back({l.substr(0, a), std::atof(l.substr(a + 1, b - a - 1).c_str()), l.substr(b + 1)});
  }
  if (v.empty()) v = {{"SNOOZY", 400000, "5-3"}, {"PILLOW", 320000, "5-3"}, {"DOZE", 250000, "5-1"}, {"NAPPER", 190000, "4-2"}, {"DREAMY", 140000, "3-3"}, {"YAWN", 100000, "3-1"}, {"SLUMBER", 70000, "2-3"}, {"SNORE", 45000, "2-1"}, {"SIESTA", 25000, "1-3"}, {"NIGHTY", 10000, "1-2"}};
  return v;
}
static int rankOf(double score) { if (score <= 0) return -1; auto l = scores(); size_t i = 0; while (i < l.size() && l[i].score >= score) i++; return i < 10 ? (int)i : -1; }
static int addScore(const std::string& name, double score, const std::string& stage) {
  auto l = scores();
  size_t i = 0;
  while (i < l.size() && l[i].score >= score) i++;
  l.insert(l.begin() + (long)i, {name, score, stage});
  if (l.size() > 10) l.resize(10);
  std::string o;
  for (auto& e : l) o += e.name + "|" + std::to_string((long long)e.score) + "|" + e.stage + "\n";
  Store::set("scores2", o);
  return i < 10 ? (int)i : -1;
}
static std::string label(int n) { return std::to_string(n / 3 + 1) + "-" + std::to_string(n % 3 + 1); }
static int reached() { return (int)clamp(Store::getNum("reached", 0), 0, N - 1); }
// the cape and the wand are kept with the progress, so that CONTINUE does not take them away (cheated runs keep nothing)
static int gear() { return (int)clamp(Store::getNum("power", 0), 0, 2); }
static void keepGear() { if (!G::run.cheated && G::run.power != gear()) Store::set("power", G::run.power); }
static void reach(int n) { if (!G::run.cheated && n > reached()) Store::set("reached", std::min(n, N - 1)); }
static std::vector<int> stars() { std::vector<int> v; std::string s = Store::getStr("stars", "") + ","; size_t p = 0, q; while ((q = s.find(',', p)) != std::string::npos && v.size() < (size_t)N) { v.push_back(std::atoi(s.substr(p, q - p).c_str()) & 7); p = q + 1; } v.resize(N, 0); return v; }
static int starsOf(int n) { return stars()[n]; }
static int bits(int m) { return (m & 1) + ((m >> 1) & 1) + ((m >> 2) & 1); }
static void keepStars(int n, int m) { auto v = stars(); v[n] |= m; std::string s; for (int i = 0; i < N; i++) s += (i ? "," : "") + std::to_string(v[i]); Store::set("stars", s); }
static int allStars() { int s = 0; for (int m : stars()) s += bits(m); return s; }

/* ---------- loading and title ---------- */
static void floaters(Canvas& g, double t) { for (int i = 0; i < 26; i++) { const double x = std::fmod(U::hash(i, 2) * W + t * (12 + 20 * U::hash(i, 5)), W + 60) - 30, y = U::hash(i, 3) * H + std::sin(t + i) * 18; glow(g, x, y, 9 + 8 * std::sin(t * 2 + i * 1.7), 0xfff0aa, 0.6); } }
static void logo(Canvas& g, double x, double y, double w, double t) {
  const Img* im = As::img("logo");
  if (!im) return;
  const double h = (w * im->h) / im->w, b = std::sin(t * 2) * 0.012;
  g.save(); g.translate(x, y + std::sin(t * 1.6) * 6); g.rotate(std::sin(t * 1.1) * 0.012); g.scale(1 + b, 1 - b); glow(g, 0, 0, w * 0.52, 0xffbef0, 0.35); g.drawImage(*im, -w / 2, -h / 2, w, h); g.restore();
}
static void titleBack(Canvas& g, double t) { picture(g, "title", 1.035, std::sin(t * 0.25) * 16, std::cos(t * 0.31) * 9); floaters(g, t); }
static void warm(int group) { As::group(group); }

struct Boot : Screen {
  double t = 0;
  void enter(const Arg&) override { t = 0; As::load("title"); As::load("logo"); As::group(0); A::playSong("title"); }
  // like the other native builds: no picture to click away, straight into the main menu
  void update(double dt) override { t += dt; if (As::has("title") && As::has("logo") && As::has("atlas0") && As::has("atlas1")) go("title"); }
  void draw(Canvas& g) override { if (As::img("title")) titleBack(g, t); else { g.fillStyle("#2a1450"); g.fillRect(0, 0, W, H); } big(g, "FLUFFING UP THE PILLOWS...", W / 2, H - 116, 30, "#ffffff"); }
};
struct Title : Screen {
  double t = 0, idle = 0;
  Menu menu;
  Title() {
    menu.x = W - 262; menu.y = 318; menu.w = 380; menu.h = 52; menu.gap = 9;
    menu.items = {
      item("CONTINUE", [] { G::newGame(reached()); G::run.power = gear(); change("map"); }, [] { return reached() > 0; }),
      item("NEW DREAM", [] { G::newGame(0); Arg a; a.from = "in"; a.next = [] { change("map"); }; change("story", a); }),
      item("HIGHSCORES", [] { go("highscores"); }), item("OPTIONS", [] { Arg a; a.from = "title"; go("options", a); }), item("CONTROLS", [] { go("controls"); }), item("QUIT", [] { Main::quit(); }),
    };
  }
  void enter(const Arg&) override { t = idle = 0; menu.sel = 0; A::setDuck(false); A::ambient(nullptr, 0); A::playSong("title"); Main::setCursor(true); for (const char* n : {"map", "st1", "st2", "st3", "st4"}) As::load(n); warm(1); }
  void input(double) override { if (!I::pressed.empty() || I::mouse.moved || !I::pad.pressed.empty() || !I::pad.dir.empty()) idle = 0; menu.input(); }
  void update(double dt) override { t += dt; idle += dt; if (idle > 32) { Arg a; a.attract = true; go("highscores", a); } }
  void draw(Canvas& g) override { titleBack(g, t); logo(g, W / 2, 158, 620, t); menu.draw(g, t); txt(g, "An homage to the great jump-and-runs of the 8- and 16-bit years", 20, H - 44, 17, "#ffffff", Align::Left); txt(g, "CC BY-SA 3.0 wagiminator.github.io", 20, H - 20, 14, "#ffe8fa", Align::Left); }
};

/* ---------- options and controls ---------- */
static std::string pct(double v) { const int n = (int)std::lround(v * 10); std::string s; for (int i = 0; i < 10; i++) s += i < n ? "●" : "○"; return s; }
static double turn(double v, int d, bool wrapped) { v = std::round((v + d * 0.1) * 10) / 10; if (wrapped && v > 1) v = 0; return clamp(v, 0, 1); }
struct Options : Screen {
  double t = 0;
  std::string from = "title";
  Menu menu;
  Options() {
    menu.x = W / 2; menu.y = 210; menu.w = 640; menu.h = 64; menu.gap = 14;
    menu.items = {
      {[] { return "MUSIC  " + pct(A::musicVol); }, nullptr, [](int d, bool w) { A::setMusicVol(turn(A::musicVol, d, w)); A::sfx("move"); }, nullptr},
      {[] { return "SOUND  " + pct(A::sfxVol); }, nullptr, [](int d, bool w) { A::setSfxVol(turn(A::sfxVol, d, w)); A::sfx("gem"); }, nullptr},
      {[] { return std::string("SCANLINES  ") + (Main::scanlines ? "ON" : "OFF"); }, nullptr, [](int, bool) { Main::scanlines = !Main::scanlines; Store::setBool("scanlines", Main::scanlines); A::sfx("ok"); }, nullptr},
      {[] { return std::string("FULLSCREEN  ") + (Main::isFullscreen() ? "ON" : "OFF"); }, nullptr, [](int, bool) { Main::toggleFullscreen(); A::sfx("ok"); }, nullptr},
      item("BACK", [this] { leave(); }),
    };
  }
  void enter(const Arg& a) override { t = 0; from = a.from.empty() ? "title" : a.from; menu.sel = 0; Main::setCursor(true); }
  void leave() { Arg a; a.resume = from == "play"; go(from, a); }
  void input(double) override { if (I::hit("back") || (from == "play" && I::hit("pause"))) { A::sfx("back"); leave(); return; } menu.input(); }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    if (from == "play") { G::render(g, G::al); dim(g, 0.62); } else { titleBack(g, t); dim(g, 0.45); }
    big(g, "OPTIONS", W / 2, 116, 66, "#fff06a"); menu.draw(g, t); txt(g, "◄ ► to change · F fullscreen · M mute", W / 2, H - 46, 22);
  }
};
struct Controls : Screen {
  double t = 0;
  void enter(const Arg&) override { t = 0; }
  void input(double) override { if (I::hit("back") || click()) { A::sfx("back"); go("title"); } }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    titleBack(g, t); dim(g, 0.5); big(g, "CONTROLS", W / 2, 50, 50, "#fff06a");
    struct Col { const char* h; std::vector<std::pair<const char*, const char*>> rows; };
    static const std::vector<Col> cols = {
      {"KEYBOARD", {{"Walk / swim / climb", "Arrow keys / WASD"}, {"Jump (hold = higher)", "Space / ↑ / W / Y"}, {"Pillow bomb (in the air)", "↓ / S"}, {"Shoot stars", "X / K / C / Shift"}, {"Burrow · door", "↓ · ↑"}, {"Pause · fullscreen · mute", "P / Esc · F · M"}}},
      {"GAMEPAD", {{"Walk / swim / climb", "Stick / D-pad"}, {"Jump (hold = higher)", "A / Y"}, {"Pillow bomb (in the air)", "down"}, {"Shoot stars", "B / X / RB / RT"}, {"Burrow · door", "down · up"}, {"Pause", "START"}}},
      {"MOUSE", {{"Walk", "point left or right of Lulu"}, {"Jump (hold = higher)", "left button"}, {"Shoot stars", "right button"}, {"Swim / fly", "follows the pointer"}}}};
    for (int c = 0; c < 3; c++) {
      const double x = 30 + c * 410;
      panel(g, x, 88, 400, 384); big(g, cols[c].h, x + 200, 124, 27, "#9af0ff");
      for (int i = 0; i < (int)cols[c].rows.size(); i++) { txt(g, cols[c].rows[i].first, x + 26, 164 + i * 51, 17, "#ffc8ee", Align::Left, false); txt(g, cols[c].rows[i].second, x + 26, 186 + i * 51, 20, "#ffffff", Align::Left, false); }
    }
    panel(g, 30, 486, 1220, 184);
    struct Tip { const char* n; const char* s; double dy, k; };
    static const Tip T0[6] = {{"b_gem", "Bump blocks from below.", 0, 0.62}, {"gem0", "100 gems = extra life.", 0, 0.85}, {"star0", "Three sleeping stars hide in every level.", 0, 0.7}, {"i_cape", "Blanket cape: glide with JUMP, break bricks.", 0, 0.85}, {"i_wand", "Star wand: shoot bouncing stars.", 0, 0.85}, {"check1", "Pillows are checkpoints and heal a heart.", 22, 0.46}};
    for (int i = 0; i < 6; i++) { const double x = 74 + (i % 2) * 600, y = 526 + (i / 2) * 50; spr(g, T0[i].n, x + 10, y + T0[i].dy, Op().S(T0[i].k)); txt(g, T0[i].s, x + 48, y, 20, "#ffffff", Align::Left, false); }
    if ((int)std::floor(t * 2) % 2 == 0) txt(g, "PRESS ANY BUTTON", W / 2, H - 24, 20, "#fff6b0");
  }
};

/* ---------- story pictures with a story teller ---------- */
struct Page { const char* pic; const char* voice; const char* text; };
static const std::map<std::string, std::vector<Page>> STORY = {
  {"in", {{"st1", "in1", "Lulu was just falling asleep, when suddenly..."}, {"st2", "in2", "...a grumpy Nightmare climbed through her window and stole the morning clock!"}, {"st3", "in3", "It broke into five golden pieces, scattered over the land of dreams. And without the clock, morning will never come."}, {"st4", "in4", "\"Not in MY dream!\" said Lulu. And off she hopped."}}},
  {"end", {{"en1", "en1", "When the storm was over, there was only a tiny little cloud. It could never fall asleep, because it was afraid of the dark."}, {"en2", "en2", "So Lulu gave it the best thing against bad dreams: a hug."}, {"en3", "en3", "The clock was whole again, the sun came up, and everybody danced."}, {"en4", "en4", "Good morning, Lulu! And psst... don't wake the little cloud."}}},
};
// Every picture moves on its own clock and goes on moving while the next one is faded in; the next one only comes when the story teller has finished.
static const double FADE = 1.2;
static double soft(double k) { return k * k * (3 - 2 * k); }
struct Story : Screen {
  double t = 0, quiet = 0, oldT = 0;
  int i = 0, oldI = -1;
  bool late = false, said = false, want = false;
  Arg o;
  const std::vector<Page>& L() const { return STORY.at(o.from); }
  void enter(const Arg& a) override {
    o = a; i = 0; t = quiet = 0; said = want = false; oldI = -1;
    for (auto& p : L()) As::load(p.pic);
    late = !As::img(L()[0].pic); A::playSong(o.from == "in" ? "story" : "ending"); A::setDuck(true); Main::setCursor(true);
  }
  void leave() { if (iris.cb) return; A::hush(); A::setDuck(false); if (o.next) o.next(); }
  void next() {
    if (iris.cb) return;
    if (i >= (int)L().size() - 1) { leave(); return; }
    if (!As::has(L()[i + 1].pic)) return;  // still loading: the present picture stays
    A::hush(); oldI = i; oldT = t; i++; t = 0; quiet = 0; said = false; late = false;
  }
  void input(double) override { if (I::hit("back") || I::hit("pause")) { leave(); return; } if (t > 0.25 && click() && !want) { A::sfx("ok"); want = true; } }  // waits for the end of the fade
  void update(double dt) override {
    const Page& p = L()[i];
    if (!As::has(p.pic)) return;
    t += dt;
    if (oldI >= 0) { oldT += dt; if (t >= FADE) oldI = -1; }
    const std::string v = p.voice;
    if (!said && t > (i ? 0.8 : 0.6)) { said = true; A::speak("v_" + v); if (v == "in2") A::sfx("mare", 0.6); if (v == "en1") A::sfx("sob", 0.5); if (v == "en3") A::sfx("cheer", 0.7); if (v == "en4") A::sfx("ring", 0.35); }
    if (want && t >= FADE) { want = false; next(); return; }
    if (said && !A::speaking()) quiet += dt;
    if (quiet > 1.3 && t > (A::muted || !A::ready() || !A::sfxVol ? std::strlen(p.text) * 0.075 + 2.6 : 5)) next();
  }
  static void still(Canvas& g, const char* n, int i, double t, double a) { picture(g, n, 1.03 + t * 0.007, (i % 2 ? 1 : -1) * t * 2, 0, a); }
  void draw(Canvas& g) override {
    const auto& L0 = L();
    const double k = soft(clamp(t / FADE, 0, 1));
    if (oldI >= 0) still(g, L0[oldI].pic, oldI, oldT, 1);
    still(g, L0[i].pic, i, t, oldI >= 0 ? k : 1);
    if (late && k < 1) { g.globalAlpha(1 - k); g.fillStyle("#2a1450"); g.fillRect(0, 0, W, H); g.globalAlpha(1); }
    floaters(g, Main::clock());
    g.fillStyle(linear(0, H - 230, 0, H).stop(0, "rgba(28,8,56,0)").stop(0.5, "rgba(28,8,56,0.72)").stop(1, "rgba(28,8,56,0.92)")); g.fillRect(0, H - 230, W, 230);
    if (oldI >= 0) { g.globalAlpha(clamp(1 - t / 0.45, 0, 1)); wrap(g, L0[oldI].text, W / 2, H - 108, 1050, 40, 31, "#fff8e0"); g.globalAlpha(1); }
    const int n = (int)std::floor(std::max(0.0, t - (i ? 0.7 : 0.5)) * 34);
    if (n > 0) wrap(g, L0[i].text, W / 2, H - 108, 1050, 40, 31, "#fff8e0", n);
    txt(g, "JUMP: next · ESC: skip", W - 20, H - 18, 15, "#ffd0f0", Align::Right);
    for (int q = 0; q < (int)L0.size(); q++) spr(g, "q_star", W / 2 - 60 + q * 40, H - 24, Op().S(q == i ? 0.42 + 0.28 * k : q == oldI ? 0.7 - 0.28 * k : 0.42).A(q < i ? 1 : q == i ? 0.4 + 0.6 * k : 0.4));
  }
};

/* ---------- the world map: a patchwork quilt ---------- */
using Pt = std::pair<double, double>;
static const Pt NODE[N] = {{130, 490}, {185, 580}, {330, 578}, {450, 607}, {655, 576}, {762, 540}, {900, 490}, {1036, 447}, {890, 425}, {760, 368}, {597, 310}, {728, 224}, {850, 195}, {946, 222}, {1040, 180}};
static const std::map<int, std::vector<Pt>> WAY = {{0, {{165, 530}}}, {2, {{400, 585}}}, {3, {{520, 630}, {600, 615}}}, {5, {{800, 502}}}, {6, {{1010, 494}, {1052, 472}}}, {7, {{975, 442}}}, {8, {{850, 398}, {820, 368}}}, {9, {{690, 368}, {640, 332}}}, {10, {{660, 262}}}, {11, {{790, 202}}}};
static std::vector<Pt> wayOf(int n) { auto it = WAY.find(n); return it == WAY.end() ? std::vector<Pt>() : it->second; }
struct MapS : Screen {
  double t = 0, x = 0, y = 0, f = 1;
  int sel = 0;
  bool fresh = false;
  std::vector<Pt> path;
  void enter(const Arg& o) override {
    t = 0; fresh = o.fresh; sel = (int)clamp(G::run.level, 0, std::max(reached(), G::run.level));
    const Pt q = NODE[fresh && sel > 0 ? sel - 1 : sel];
    x = q.first; y = q.second; path.clear();
    if (fresh && sel > 0) { path = wayOf(sel - 1); path.push_back(NODE[sel]); }
    A::setDuck(false); A::playSong("story"); A::ambient(nullptr, 0); Main::setCursor(true); As::load("map"); G::need(sel);
  }
  int max() const { return std::max({reached(), G::run.level, G::cheat ? N - 1 : 0}); }
  void move(int d) {
    const int n = sel + d;
    if (n < 0 || n > max() || !path.empty()) { A::sfx("bump", 0.5); return; }
    std::vector<Pt> w = wayOf(d > 0 ? sel : n);
    if (d < 0) std::reverse(w.begin(), w.end());
    sel = n; path = w; path.push_back(NODE[n]); A::sfx("move"); G::need(sel);
  }
  void play() { if (iris.cb || !path.empty()) return; G::run.level = sel; A::sfx("ok"); A::stopMusic(0.5); change("card", {}, NODE[sel].first, NODE[sel].second - 30); }
  void input(double) override {
    if (I::hit("back")) { A::sfx("back"); change("title"); return; }
    if (I::hit("right") || I::hit("up")) move(1); else if (I::hit("left") || I::hit("down")) move(-1);
    if (I::mouse.clicked) {
      int b = -1;
      for (int i = 0; i < N; i++) if (U::hypot(I::mouse.x - NODE[i].first, I::mouse.y - NODE[i].second) < 34 && i <= max()) b = i;
      if (b >= 0 && b == sel) play(); else if (b >= 0) { sel = b; path = {NODE[b]}; A::sfx("move"); G::need(sel); }
    }
    if (I::hit("confirm")) play();
  }
  void update(double dt) override {
    t += dt;
    if (path.empty() || (fresh && t <= 0.9)) return;
    const Pt q = path[0];
    const double d = U::hypot(q.first - x, q.second - y), v = 330 * dt;
    f = q.first < x ? -1 : 1;
    if (d <= v) { x = q.first; y = q.second; path.erase(path.begin()); if (path.empty()) A::sfx("check", 0.5); } else { x += ((q.first - x) / d) * v; y += ((q.second - y) / d) * v; }
  }
  void draw(Canvas& g) override {
    picture(g, "map");
    const double t1 = t + 1;
    const int m = max(), re = reached();
    const auto st = stars();
    static const int STAR = As::find("q_star"), S0 = As::find("star0");
    g.fillStyle("rgba(28,8,56,0.12)"); g.fillRect(0, 0, W, H); floaters(g, t1);
    for (int i = 0; i < N; i++) {
      const auto [qx, qy] = NODE[i];
      const bool on = i <= m, done = i < re || st[i] > 0, boss = i % 3 == 2;
      const double r = (boss ? 25 : 20) + (i == sel ? 2 + std::sin(t1 * 5) * 2 : 0);
      if (i == sel) glow(g, qx, qy, 76, 0xfff096, 0.8);
      g.fillStyle("#3a1450"); g.beginPath(); g.ellipse(qx, qy + 4, r + 4, r * 0.8 + 4, 0, 0, TAU); g.fill(); g.fillStyle(!on ? "#7a7090" : done ? "#ffd84a" : "#ff6ab0"); g.beginPath(); g.ellipse(qx, qy, r, r * 0.8, 0, 0, TAU); g.fill();
      g.fillStyle("rgba(255,255,255,0.45)"); g.beginPath(); g.ellipse(qx - r * 0.2, qy - r * 0.35, r * 0.5, r * 0.2, -0.2, 0, TAU); g.fill();
      if (boss) big(g, "!", qx, qy, 26, "#ffffff");
      if (on) for (int k = 0; k < 3; k++) spr(g, STAR, qx - 16 + k * 16, qy + r * 0.8 + 12, Op().S(0.4).A((st[i] >> k) & 1 ? 1 : 0.28));
    }
    spr(g, path.empty() ? fr("l_idle", t1, 10) : fr("l_run", t1, 16), x, y + 4, Op().S(0.78).X(f));
    const LevelDef& d = Levels::defs()[sel];
    std::string wn = Levels::WORLDS[d.world];
    for (char& c : wn) c = (char)std::toupper((unsigned char)c);
    panel(g, 24, 22, 560, 118, 0.88); big(g, "WORLD " + label(sel), 48, 56, 32, "#fff06a", Align::Left); txt(g, wn, 236, 58, 18, "#9af0ff", Align::Left); big(g, d.name, 48, 100, 33, "#ffffff", Align::Left);
    for (int k = 0; k < 3; k++) spr(g, S0, 462 + k * 42, 57, Op().S(0.62).A((st[sel] >> k) & 1 ? 1 : 0.22));
    panel(g, W - 316, H - 82, 292, 60, 0.88); spr(g, S0, W - 280, H - 52, Op().S(0.68)); big(g, std::to_string(allStars()) + " / " + std::to_string(N * 3), W - 250, H - 51, 30, "#fff06a", Align::Left); spr(g, "i_heart", W - 82, H - 52, Op().S(0.62)); big(g, "×" + std::to_string(G::run.lives), W - 42, H - 51, 26, "#ffffff");
    txt(g, "◄ ► choose · JUMP play · ESC title", 30, H - 22, 18, "#ffffff", Align::Left);
  }
};

/* ---------- level card ---------- */
struct Card : Screen {
  double t = 0;
  bool ok = false, tidied = false;
  Arg o;
  void enter(const Arg& a) override {
    t = 0; o = a; ok = tidied = false;
    const int n = G::run.level;
    if (n == N - 1) for (auto& p : STORY.at("end")) As::load(p.pic);
    G::need(n); A::prepare(Levels::defs()[n].music); for (auto& s : G::songs(n)) A::prepare(s);
    Main::setCursor(false);
  }
  void start() { if (!iris.cb) change("play", o); }
  void input(double) override { if (ok && t > 0.7 && click()) start(); }
  void update(double dt) override {
    t += dt;
    const int n = G::run.level;
    if (!ok && G::have(n)) {
      if (!tidied) { tidied = true; G::tidy(n); G::prepareScene(n); }
      bool music = A::prepared(Levels::defs()[n].music);
      for (auto& s : G::songs(n)) music = music && A::prepared(s);
      ok = G::sceneReady(n) && (music || t > 5);
    }
    if (ok && t > 2.4) start();
  }
  void draw(Canvas& g) override {
    const int n = G::run.level;
    const LevelDef& d = Levels::defs()[n];
    const double k = 1 - std::pow(1 - clamp(t * 2.2, 0, 1), 3);
    if (const Img* im = As::img("sky" + std::to_string(d.sky))) { const double h = d.tower ? (W * im->h) / im->w : H, w = d.tower ? W : (h * im->w) / im->h; Back::image(g, *im, d.tower ? 0 : -(w - W) * (0.3 + t * 0.02), d.tower ? -(h - H) * 0.8 : 0, w, h); }
    else { g.fillStyle("#2a1450"); g.fillRect(0, 0, W, H); }
    dim(g, 0.38); floaters(g, t);
    big(g, "WORLD " + label(n), W / 2 + (1 - k) * -700, 190, 44, "#9af0ff"); big(g, d.name, W / 2 + (1 - k) * 900, 268, 76, "#fff06a");
    g.globalAlpha(clamp(t * 2 - 1, 0, 1)); txt(g, d.sub, W / 2, 344, 30); g.globalAlpha(1);
    spr(g, fr("l_run", t, 16), W / 2 - 70, 560, Op().S(1.5)); big(g, "× " + std::to_string(G::run.lives), W / 2 + 70, 510, 48, "#ffffff", Align::Left);
    if (!ok) txt(g, "dreaming up...", W / 2, H - 40, 20, "#ffd0f0");
  }
};

/* ---------- play ---------- */
static std::string pad0(double v, int n) { std::string s = std::to_string((long long)v); while ((int)s.size() < n) s = "0" + s; return s; }
struct Play : Screen {
  bool pausedOn = false, done = false, counting = false;
  double t = 0, ct = 0, cntT = 0;
  Menu menu;
  Play() {
    menu.x = W / 2; menu.y = 270; menu.w = 460; menu.h = 62; menu.gap = 14;
    menu.items = {
      item("RESUME", [this] { pausedOn = false; A::setDuck(false); }), item("OPTIONS", [] { Arg a; a.from = "play"; go("options", a); }),
      item("WORLD MAP", [this] { leave("map"); }), item("QUIT TO TITLE", [this] { leave("title"); }),
    };
  }
  void leave(const std::string& to) { pausedOn = false; done = true; A::setDuck(false); A::stopMusic(); change(to); }
  void enter(const Arg& o) override {
    if (o.resume) { pausedOn = true; return; }
    pausedOn = done = counting = false; t = ct = 0; G::start(G::run.level, o.at.get()); Main::setCursor(false);
  }
  void pause() { if (!pausedOn && C::s && !C::s->p.dead && !C::s->clear && !iris.cb) { pausedOn = true; menu.sel = 0; G::clearHits(); A::sfx("back"); A::setDuck(true); A::ambient(nullptr, 0); } }
  void skip() { if (done || iris.cb) return; done = true; G::run.cheated = true; A::stopMusic(); forward(); }
  void forward() {
    const int n = G::run.level;
    Arg a;
    if (n >= N - 1) { a.from = "end"; a.next = [] { change("ending"); }; change("story", a); return; }
    reach(n + 1); G::run.level = n + 1; a.fresh = true; change("map", a);
  }
  void input(double) override {
    if (pausedOn) { if (I::hit("pause") || I::hit("back")) { pausedOn = false; A::setDuck(false); A::sfx("ok"); return; } menu.input(); return; }
    if (I::hit("pause")) { pause(); return; }
    if (G::cheat && I::pressed.count("KeyQ")) { skip(); return; }
    G::input();
  }
  void update(double dt) override {
    Main::setCursor(pausedOn || G::mouseMode);
    if (pausedOn) return;
    t += dt;
    G::update(dt);
    if (!G::bot) G::clearHits();
    DH::State& s = *C::s;
    if (s.p.dead > 2.1 && !done) {
      done = true;
      Run& r = G::run;
      r.lives--; r.power = 0; r.hearts = 3;
      if (r.lives > 0) { Arg a; if (s.check) a.at = std::make_shared<Check>(*s.check); change("play", a); } else change("gameover");
    }
    if (s.clear && s.phaseT > 1.6) {
      if (!counting) { counting = true; cntT = 0; s.time = std::floor(s.time); }
      cntT += dt;
      if (cntT > 0.6 && s.time > 0) { const double d = std::min(s.time, dt * 130); s.time -= d; C::score(jsRound(d * 50)); if (std::floor(cntT * 18) != std::floor((cntT - dt) * 18)) A::sfx("tick"); }
      if (s.time <= 0) { ct += dt; if (ct > 1.5 && !done) { done = true; if (!G::run.cheated) keepStars(G::run.level, s.got); if (bits(s.got) == 3) C::score(10000); G::run.hearts = 3; forward(); } }
    }
    keepGear();
  }
  void hud(Canvas& g, DH::State& s) {
    const Run& r = G::run;
    static const int HEART = As::find("i_heart"), S0 = As::find("star0"), ID = As::find("l_idle0");
    for (int i = 0; i < 3; i++) { const bool on = i < r.hearts; const double b = on && r.hearts == 1 ? 1 + 0.12 * std::sin(t * 9) : 1; spr(g, HEART, 38 + i * 46, 36, Op().S(0.8 * b).A(on ? 1 : 0.25)); }
    spr(g, ID, 40, 118, Op().S(0.42)); big(g, "×" + std::to_string(r.lives), 66, 98, 26, "#ffffff", Align::Left); if (r.power > 0) spr(g, r.power > 1 ? "i_wand" : "i_cape", 142, 96, Op().S(0.72));
    spr(g, fr("gem", t, 10), 212, 37); big(g, "×" + pad0(r.gems, 2), 236, 38, 30, "#ffffff", Align::Left); for (int i = 0; i < 3; i++) spr(g, S0, 338 + i * 40, 36, Op().S(0.55).A((s.got >> i) & 1 ? 1 : 0.25));
    big(g, pad0(r.score, 7), W - 24, 36, 34, "#ffffff", Align::Right); big(g, std::to_string((int)std::ceil(s.time)), W - 24, 78, 26, s.time < 30 && (int)std::floor(t * 4) % 2 ? "#ff6a6a" : "#fff06a", Align::Right); txt(g, "TIME", W - 84, 78, 16, "#ffd0f0", Align::Right);
    if (G::cheat) txt(g, "DAYDREAM · Q skips the level", W / 2, H - 14, 15, "#fff6b0");
    double y = 92;
    struct Bar { const char* n; double v, m; };
    for (Bar b : {Bar{"i_clock", s.freeze, 8}, Bar{"i_bubble", s.shield, 10}, Bar{"lamp1", s.light < 1000 && G::lv->def.dark ? s.light : 0, 9}}) if (b.v > 0) { spr(g, b.n, W / 2 - 90, b.n[0] == 'l' ? y + 22 : y, Op().S(0.55)); g.fillStyle("rgba(46,20,92,0.8)"); g.beginPath(); g.roundRect(W / 2 - 62, y - 9, 170, 18, 9); g.fill(); g.fillStyle("#8ae8ff"); g.beginPath(); g.roundRect(W / 2 - 59, y - 6, std::max(12.0, 164 * clamp(b.v / b.m, 0, 1)), 12, 6); g.fill(); y += 40; }
    if (BossS* b = s.boss.get()) if (!b->dead && b->st != "in" && !b->sad) {
      const double w = 460;
      big(g, Boss::DEF[b->n].name, W / 2, 32, 27, "#ffd0f0"); g.fillStyle("rgba(46,20,92,0.9)"); g.strokeStyle("#ffcdf0"); g.lineWidth(3); g.beginPath(); g.roundRect(W / 2 - w / 2, 50, w, 22, 11); g.fill(); g.stroke();
      g.fillStyle(linear(0, 50, 0, 72).stop(0, "#ff9ac8").stop(1, "#e8306a")); g.beginPath(); g.roundRect(W / 2 - w / 2 + 4, 54, std::max(14.0, (w - 8) * clamp(b->hp / b->max, 0, 1)), 14, 7); g.fill();
    }
    if (!s.tip.empty() && s.t - s.tipT < 0.4) { g.font(600, 24, Family::Body); const double w = std::min(1100.0, g.measureText(s.tip) + 70); panel(g, W / 2 - w / 2, H - 116, w, 66, 0.86); txt(g, s.tip, W / 2, H - 82, 24, "#ffffff", Align::Center, false); }
  }
  void draw(Canvas& g) override {
    if (!pausedOn) G::al = Main::alpha;
    G::render(g, G::al);
    DH::State& s = *C::s;
    hud(g, s);
    if (t < 2.4 && !pausedOn) big(g, G::lv->def.name, W / 2, 190, 52, "#fff06a", Align::Center, clamp(std::min(t * 3, (2.4 - t) * 2), 0, 1));
    if (s.clear && s.phaseT > 1.2) {
      const double k = clamp((s.phaseT - 1.2) * 3, 0, 1), y = -340 + 450 * (1 - std::pow(1 - k, 3));
      panel(g, W / 2 - 300, y, 600, 300, 0.9); big(g, s.boss ? "SWEET DREAMS!" : "SLEEP TIGHT!", W / 2, y + 52, 50, "#fff06a");
      for (int i = 0; i < 3; i++) { const bool on = (s.got >> i) & 1; spr(g, on ? fr("star", s.t + i, 10) : As::find("star0"), W / 2 - 100 + i * 100, y + 134, Op().S(on ? 1.25 + 0.08 * std::sin(s.t * 5 + i) : 1.1).A(on ? 1 : 0.2)); }
      txt(g, "TIME BONUS", W / 2 - 200, y + 212, 24, "#9af0ff", Align::Left); big(g, U::fmt(std::floor(s.time) * 50), W / 2 + 200, y + 212, 30, "#ffffff", Align::Right); txt(g, "SCORE", W / 2 - 200, y + 254, 24, "#9af0ff", Align::Left); big(g, U::fmt(G::run.score), W / 2 + 200, y + 254, 32, "#fff06a", Align::Right);
    }
    if (pausedOn) { dim(g, 0.55); big(g, "PAUSED", W / 2, 190, 76, "#fff06a"); menu.draw(g, Main::clock()); }
  }
};
static Play* playState = nullptr;

/* ---------- game over, ending ---------- */
static void afterGame() { change(!G::run.cheated && rankOf(G::run.score) >= 0 ? "nameentry" : "highscores"); }
struct GameOver : Screen {
  double t = 0;
  void enter(const Arg&) override { t = 0; As::load("over"); A::stopMusic(); A::sfx("yawn"); A::playSong("story"); A::ambient(nullptr, 0); Main::setCursor(true); }
  void input(double) override { if (t > 1.4 && (click() || I::hit("back"))) afterGame(); }
  void update(double dt) override { t += dt; if (t > 12) afterGame(); }
  void draw(Canvas& g) override {
    picture(g, "over", 1.02 + t * 0.004); g.fillStyle(linear(0, 0, 0, 260).stop(0, "rgba(28,8,56,0.85)").stop(1, "rgba(28,8,56,0)")); g.fillRect(0, 0, W, 260);
    big(g, "GAME OVER", W / 2, 84, 84, "#ff7ac0"); txt(g, "Lulu fell out of bed. You can CONTINUE on the title screen.", W / 2, 160, 28); big(g, "SCORE " + U::fmt(G::run.score), W / 2, H - 50, 40, "#fff06a");
  }
};
struct Actor { const char* n; const char* name; double s; };
static const std::vector<Actor> CAST = {{"l_cheer", "LULU", 1.5}, {"bertha", "BIG BERTHA", 0.42}, {"bug", "LADY GRIM", 1.5}, {"bee", "CAPTAIN BUZZ", 1.4}, {"bToad", "GRUMPY TOADSTOOL", 0.62}, {"bat", "FLAPSTER", 1.3}, {"miner", "DIGBY", 1.3}, {"jellyf", "MADAME BLUB", 1.3}, {"bMole", "MOLE KING ROCKBERT", 0.62}, {"gummy", "GUMBERT", 1.4}, {"muffin", "MUFFIN MISCHIEF", 1.3}, {"bBlob", "BUBBLEGUM BLOB", 0.7}, {"gob", "THE BIG GOBSTOPPER", 0.4}, {"soldier", "SERGEANT CORK", 1.2}, {"ball", "BOUNCY BO", 1.5}, {"bJack", "JOLLY JACK", 0.66}, {"ghost", "LEFT SOCK", 1.4}, {"clocky", "TICKY TOCKY", 1.4}, {"cloudlet", "THE LITTLE NIGHTMARE", 1.1}};
struct Ending : Screen {
  double t = 0;
  int cued = -1;
  // the pages of the actor on the stage and of the next two are kept, the others go
  void cue(int k) {
    if (k == cued) return;
    cued = k;
    std::set<std::string> keep;
    for (int i = std::max(0, k); i < k + 3 && i < (int)CAST.size(); i++) for (int j = 0, id; (id = As::find(std::string(CAST[i].n) + std::to_string(j))) >= 0; j++) keep.insert("atlas" + std::to_string(As::sprite(id).page));
    for (auto& n : keep) As::load(n);
    As::keep(keep);
  }
  void enter(const Arg&) override { t = 0; cued = -1; G::run.score += G::run.cheated ? 0 : G::run.lives * 5000; As::load("en3"); A::playSong("ending"); Main::setCursor(true); cue(0); }
  void input(double) override { if (t > 2 && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) afterGame(); }
  void update(double dt) override { t += dt; cue((int)std::floor((t - 1) / 2.6)); if (t > CAST.size() * 2.6 + 16) afterGame(); }
  void draw(Canvas& g) override {
    picture(g, "en3", 1.05, std::sin(t * 0.2) * 14, 0); dim(g, 0.5); floaters(g, t);
    if (t < 1) return;
    const int k = (int)std::floor((t - 1) / 2.6);
    const double f = std::fmod((t - 1) / 2.6, 1);
    if (k < (int)CAST.size()) {
      const Actor& a = CAST[k];
      const std::string n = a.n;
      const double x = W / 2 + (f < 0.16 ? std::pow(1 - f / 0.16, 2) * 800 : f > 0.86 ? -std::pow((f - 0.86) / 0.14, 2) * 900 : 0);
      double w, h;
      Gfx::size(As::find(n + "0"), w, h);
      big(g, "STARRING", W / 2, 96, 34, "#9af0ff");
      g.fillStyle("rgba(20,0,40,0.3)"); g.beginPath(); g.ellipse(x, 500, w * a.s * 0.42, 16, 0, 0, TAU); g.fill();
      const bool fly = n == "bee" || n == "bat" || n == "jellyf" || n == "ghost" || n == "cloudlet" || n == "gob";
      spr(g, fr(n, t, 12), x, fly ? 380 + std::sin(t * 3) * 14 : 500, Op().S(a.s * 1.25)); big(g, a.name, x, 580, 54, "#fff06a");
    } else {
      const int q = allStars();
      big(g, "THE END", W / 2, 210, 110, "#fff06a"); txt(g, "Thank you for dreaming along!", W / 2, 320, 36); spr(g, fr("star", t, 10), W / 2 - 80, 410, Op().S(1.1)); big(g, std::to_string(q) + " / " + std::to_string(N * 3), W / 2 - 34, 412, 44, "#ffffff", Align::Left);
      if (q >= N * 3) txt(g, "You have woken every star. You are the queen of dreams!", W / 2, 470, 28, "#ffd0f0");
      big(g, "SCORE " + U::fmt(G::run.score), W / 2, 560, 48, "#ffffff");
    }
  }
};

/* ---------- highscores and name entry ---------- */
struct Highscores : Screen {
  double t = 0;
  int mark = -1;
  bool attract = false;
  void enter(const Arg& o) override { t = 0; mark = o.mark; attract = o.attract; if (!attract) A::playSong("title"); Main::setCursor(true); }
  void input(double) override { if (t > 0.4 && (I::hit("back") || click() || (attract && I::any()))) { A::sfx("back"); go("title"); } }
  void update(double dt) override { t += dt; if (attract && t > 12) go("title"); }
  void draw(Canvas& g) override {
    titleBack(g, t); dim(g, 0.42); big(g, "SWEETEST DREAMERS", W / 2, 58, 56, "#fff06a"); panel(g, W / 2 - 410, 104, 820, 552, 0.86);
    txt(g, "RANK", W / 2 - 350, 138, 19, "#9af0ff", Align::Left, false); txt(g, "NAME", W / 2 - 230, 138, 19, "#9af0ff", Align::Left, false); txt(g, "WORLD", W / 2 + 120, 138, 19, "#9af0ff", Align::Center, false); txt(g, "SCORE", W / 2 + 360, 138, 19, "#9af0ff", Align::Right, false);
    auto l = scores();
    for (int i = 0; i < (int)l.size(); i++) {
      const double y = 182 + i * 46;
      if (i == mark) { g.fillStyle(rgba(255, 120, 200, (float)(0.45 + 0.2 * std::sin(t * 6)))); g.beginPath(); g.roundRect(W / 2 - 380, y - 21, 760, 42, 16); g.fill(); }
      const char* c = i < 3 ? "#fff06a" : "#ffffff";
      big(g, std::to_string(i + 1) + ".", W / 2 - 350, y, 27, c, Align::Left); big(g, l[i].name, W / 2 - 230, y, 27, c, Align::Left); big(g, l[i].stage, W / 2 + 120, y, 25, c); big(g, U::fmt(l[i].score), W / 2 + 360, y, 27, c, Align::Right);
    }
    txt(g, "Scores are saved on this computer.", W / 2, H - 28, 20);
  }
};
struct NameEntry : Screen {
  double t = 0;
  std::string name;
  int sel = 0, rank = 0;
  struct Cell { std::string ch; double x, y, w, h; };
  std::vector<Cell> cells;
  NameEntry() {
    static const char* KEYS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) cells.push_back({std::string(1, KEYS[r][c]), W / 2 - 330 + c * 66, 316.0 + r * 62, 58, 54});
    cells.push_back({"DEL", W / 2 - 330, 566, 190, 54}); cells.push_back({"SAVE", W / 2 - 124, 566, 250, 54}); cells.push_back({"SKIP", W / 2 + 142, 566, 190, 54});
  }
  static int len(const std::string& s) { int n = 0; for (char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
  void enter(const Arg&) override { t = 0; name = Store::getStr("lastName", ""); sel = 0; rank = rankOf(G::run.score); A::playSong("title"); Main::setCursor(true); }
  void del() { while (!name.empty() && (name.back() & 0xC0) == 0x80) name.pop_back(); if (!name.empty()) name.pop_back(); A::sfx("back"); }
  void press(const std::string& ch) { if (ch == "DEL") del(); else if (ch == "SAVE") save(); else if (ch == "SKIP") { A::sfx("back"); go("highscores"); } else if (len(name) < 10) { name += ch; A::sfx("move"); } }
  void save() {
    std::string n = name;
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    while (!n.empty() && n.back() == ' ') n.pop_back();
    if (n.empty()) n = "DREAMER";
    Store::set("lastName", n);
    Arg a; a.mark = addScore(n, G::run.score, label(G::run.level)); A::sfx("ok"); go("highscores", a);
  }
  void input(double) override {
    if (t < 0.4) return;
    for (std::string c : I::typed) {
      if (c.size() == 1) c[0] = (char)std::toupper((unsigned char)c[0]); else if (c == "ä") c = "Ä"; else if (c == "ö") c = "Ö"; else if (c == "ü") c = "Ü";
      const bool good = c.size() == 1 ? std::isalnum((unsigned char)c[0]) || std::strchr(" .-!", c[0]) : c == "Ä" || c == "Ö" || c == "Ü";
      if (good && len(name) < 10) { name += c; A::sfx("move"); }
    }
    if (I::rep.count("Backspace")) del();
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    if (I::pressed.count("Escape")) { A::sfx("back"); go("highscores"); return; }
    auto nav = [](const char* key, const char* d, int b) { return I::rep.count(key) || I::pad.dir.count(d) || I::pad.pressed.count(b); };
    auto ro = [](int i) { return i >= 40 ? 4 : i / 10; };
    auto co = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    int s = sel;
    if (nav("ArrowRight", "right", 15)) s = s >= 40 ? 40 + (s - 39) % 3 : ro(s) * 10 + (co(s) + 1) % 10;
    if (nav("ArrowLeft", "left", 14)) s = s >= 40 ? 40 + (s - 38) % 3 : ro(s) * 10 + (co(s) + 9) % 10;
    if (nav("ArrowDown", "down", 13)) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)(co(s) / 3.4)) : s + 10;
    if (nav("ArrowUp", "up", 12)) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)(s / 3.4)) : s - 10;
    if (s != sel) { sel = s; A::sfx("move"); }
    int hi = -1;
    for (int i = 0; i < (int)cells.size(); i++) if (inRect(cells[i].x, cells[i].y, cells[i].w, cells[i].h)) hi = i;
    if ((I::mouse.moved || I::mouse.clicked) && hi >= 0) sel = hi;
    if (I::pad.pressed.count(0) || (I::mouse.clicked && hi >= 0)) { press(cells[sel].ch); return; }
    if (I::pad.pressed.count(1)) press("DEL");
    if (I::pad.pressed.count(9)) save();
  }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g) override {
    titleBack(g, t); dim(g, 0.6); big(g, "NEW HIGHSCORE", W / 2, 66, 62, "#fff06a"); txt(g, "Rank " + std::to_string(rank + 1) + " with " + U::fmt(G::run.score) + " points", W / 2, 128, 28); txt(g, "Enter your name to join the list - or skip it.", W / 2, 164, 22, "#ffd0f0");
    panel(g, W / 2 - 260, 196, 520, 86, 0.9); big(g, name + (len(name) < 10 && (int)std::floor(t * 2.5) % 2 ? "_" : " "), W / 2, 240, 44, "#ffffff");
    for (int i = 0; i < (int)cells.size(); i++) { auto& c = cells[i]; const bool s = i == sel; g.fillStyle(s ? "#f0489c" : c.ch.size() > 1 ? "rgba(80,150,255,0.6)" : "rgba(86,46,170,0.9)"); g.strokeStyle(s ? "#ffffff" : "rgba(216,184,255,0.6)"); g.lineWidth(3); g.beginPath(); g.roundRect(c.x, c.y, c.w, c.h, 14); g.fill(); g.stroke(); big(g, c.ch == " " ? "␣" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 1 ? 24 : 28, "#ffffff"); }
    txt(g, "Type with the keyboard · Enter saves · Esc skips · Gamepad: A types, B deletes, START saves", W / 2, H - 40, 19, "#ffd0f0");
  }
};

/* ---------- secret ---------- */
static void toggleSecret() { G::cheat = C::cheat = !G::cheat; if (G::cheat) G::run.cheated = true; A::sfx(G::cheat ? "star" : "dark"); }
void UI::secretInput() {
  static std::string typed;
  if (Main::state == "nameentry") { typed.clear(); return; }
  static const std::string CODE = "DAYDREAM";
  for (auto& c : I::typed) if (c.size() == 1) typed += (char)std::toupper((unsigned char)c[0]);
  if (typed.size() > 12) typed.erase(0, typed.size() - 12);
  if (typed.size() >= CODE.size() && typed.compare(typed.size() - CODE.size(), CODE.size(), CODE) == 0) { typed.clear(); toggleSecret(); }
  static const int SEQ[10] = {12, 12, 13, 13, 14, 15, 14, 15, 1, 0};
  if (I::seq.size() >= 10 && std::equal(SEQ, SEQ + 10, I::seq.end() - 10)) { I::seq.clear(); toggleSecret(); }
}
bool UI::paused() { return playState && playState->pausedOn && (Main::state == "play" || Main::state == "options"); }
void UI::pausePlay() { if (Main::state == "play") playState->pause(); }
std::string UI::info() {
  if (!C::s) return "";
  auto& s = *C::s;
  char b[200];
  std::snprintf(b, sizeof b, "level %s t %.1f x %.0f y %.0f score %.0f gems %d power %d lives %d %s%s ents %d parts %d", label(G::run.level).c_str(), s.t, s.p.x, s.p.y, G::run.score, G::run.gems, G::run.power, G::run.lives, s.clear ? "clear " : "", s.boss ? s.boss->st.c_str() : "", (int)s.ents.size(), (int)parts.size());
  return b;
}
void UI::init() {
  registerState("boot", new Boot); registerState("title", new Title); registerState("options", new Options); registerState("controls", new Controls); registerState("story", new Story); registerState("map", new MapS);
  registerState("card", new Card); registerState("play", playState = new Play); registerState("gameover", new GameOver); registerState("ending", new Ending); registerState("highscores", new Highscores); registerState("nameentry", new NameEntry);
}
