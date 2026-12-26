// FEATHER FRENZY (native): the screens – title, level choice, round, pause, results, high scores, name entry, options
// and help (js/ui.js). The native build has no start picture and a Quit button in the main menu.
#include <ctime>
#include <optional>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace FF {
namespace I = Input;
using Btns = std::vector<Btn>;
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Btn mk(float x, float y, float w, float h, const Str& label, std::function<void()> act = nullptr, const char* color = nullptr, float size = 0) {
  Btn b; b.x = x; b.y = y; b.w = w; b.h = h; b.label = label; b.act = std::move(act); b.color = color; b.size = size; return b;
}

/* ---------- progress and high scores (one table per hunting ground) ---------- */
namespace HS {
struct Entry { Str name; int score; Str date; };
static std::vector<Entry> list(const Str& id) {
  std::vector<Entry> l;
  std::istringstream in(Store::getStr("hs-" + id, ""));
  Str line;
  while (std::getline(in, line)) {
    size_t a = line.find('|'), b = line.find('|', a + 1);
    if (b == Str::npos) continue;
    l.push_back({line.substr(0, a), std::atoi(line.c_str() + a + 1), line.substr(b + 1)});
  }
  return l;
}
static void store(const Str& id, const std::vector<Entry>& l) {
  Str s;
  for (auto& e : l) s += e.name + "|" + std::to_string(e.score) + "|" + e.date + "\n";
  Store::set("hs-" + id, s);
}
static int rank(const Str& id, int v) {
  if (v <= 0) return -1;
  auto l = list(id);
  for (size_t k = 0; k < l.size(); k++) if (v > l[k].score) return (int)k;
  return l.size() < 10 ? (int)l.size() : -1;
}
static int add(const Str& id, const Str& name, int score) {
  auto l = list(id);
  char date[16];
  time_t now = time(nullptr);
  std::strftime(date, sizeof date, "%Y-%m-%d", std::localtime(&now));
  // the new entry goes behind entries with the same score (a stable sort of the list with it appended)
  size_t pos = l.size();
  for (size_t k = 0; k < l.size(); k++) if (score > l[k].score) { pos = k; break; }
  l.insert(l.begin() + pos, {name, score, date});
  if (l.size() > 10) l.resize(10);
  store(id, l);
  return pos < 10 ? (int)pos : -1;
}
}  // namespace HS
namespace Prog {
static int unlocked() { return (int)Store::getNum("unlocked", 0); }
static void unlock(int i) { if (i > unlocked()) Store::set("unlocked", (double)std::min((int)LEVELS.size() - 1, i)); }
static int best(const Str& id) { auto l = HS::list(id); return l.empty() ? (int)Store::getNum("best-" + id, 0) : l[0].score; }
static void setBest(const Str& id, int v) { if (v > Store::getNum("best-" + id, 0)) Store::set("best-" + id, (double)v); }
}  // namespace Prog

/* ---------- buttons with mouse, keyboard and gamepad ---------- */
static void navigate(const Btns& btns) {
  auto& m = I::mouse;
  std::vector<const Btn*> act;
  for (auto& b : btns) if (!b.disabled || b.focusable) act.push_back(&b);
  if (act.empty()) return;
  const char* names[4] = {"up", "down", "left", "right"};
  const float DIR[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
  for (int d = 0; d < 4; d++) {
    if (!I::hit(names[d])) continue;
    float dx = DIR[d][0], dy = DIR[d][1];
    const Btn* cur = nullptr;
    for (auto* b : act) if (inR(m, *b)) { cur = b; break; }
    if (!cur) { const Btn* b = act[0]; m.x = b->x + b->w / 2; m.y = b->y + b->h / 2; A::sfx("menuMove"); return; }
    float cx = cur->x + cur->w / 2, cy = cur->y + cur->h / 2;
    const Btn* best = nullptr;
    float bs = INFINITY;
    for (auto* b : act) {
      if (b == cur) continue;
      float bx = b->x + b->w / 2, by = b->y + b->h / 2;
      float along = (bx - cx) * dx + (by - cy) * dy;
      if (along <= 4) continue;
      float s = along + (std::fabs((bx - cx) * dy) + std::fabs((by - cy) * dx)) * 2.2f;
      if (s < bs) { bs = s; best = b; }
    }
    if (best) { m.x = best->x + best->w / 2; m.y = best->y + best->h / 2; A::sfx("menuMove"); }
  }
}
// returns a copy of the button that was clicked (the action may rebuild the list)
static std::optional<Btn> runButtons(const Btns& btns) {
  navigate(btns);
  auto& m = I::mouse;
  if (!m.clicked) return std::nullopt;
  for (auto& b : btns)
    if (inR(m, b)) {
      if (b.disabled) { A::sfx("deny"); return std::nullopt; }
      A::sfx(b.back ? "menuBack" : "menuOk");
      Btn copy = b;
      if (copy.act) copy.act();
      return copy;
    }
  return std::nullopt;
}
static void drawButtons(Canvas& c, const Btns& btns) {
  for (auto& b : btns) if (!b.custom) D::button(c, b, inR(I::mouse, b), b.color, b.disabled, b.size);
}
static void focusFirst(const Btns& btns) {
  if (I::lastDevice == "mouse" || btns.empty()) return;
  const Btn* b = &btns[0];
  for (auto& x : btns) if (!x.disabled) { b = &x; break; }
  I::mouse.x = b->x + b->w / 2; I::mouse.y = b->y + b->h / 2;
}
static void pointer(Canvas& c) { if (I::lastDevice != "mouse") D::hand(c, I::mouse.x, I::mouse.y); }
static Btn backBtn(const Str& to) { Btn b = mk(20, H - 74, 170, 56, "Back", [to] { setState(to); }, "#7b2b25"); b.back = true; return b; }
static void title(Canvas& c, const Str& s, float y, float size = 60) { D::text(c, s, W / 2, y, size, "#fff6dc", Align::Center, D::outlined(size * 0.18f)); }

/* ---------- the moor as a living backdrop for the menus ---------- */
struct DecoBird { int l; float x, y, dir, v, t; };
static struct { float t = 0; std::vector<DecoBird> birds; } deco;
// static props (windmill, scarecrow, covers …) of a level drawn at a camera position
static void drawProps(Canvas& c, const Level& lv, int l, float cam, float t) {
  for (auto& p : lv.props) {
    if (p.layer != l || p.kind == PK::Critter) continue;
    c.save(); c.translate(-cam * PAR[l], 0);
    if (p.ps) { c.translate(p.x, p.y); c.scale(p.ps, p.ps); c.translate(-p.x, -p.y); }
    Prop q = p;
    q.ang = t * 0.6f;
    if (p.kind == PK::Peek) drawCover(c, q);
    else if (p.kind == PK::Bonus) drawBonus(c, q, t);
    else drawFlush(c, q, t);
    c.restore();
  }
}
// The browser moves the backdrop in its draw call by 1/60 s; here it moves with the simulation steps, so that it keeps
// its speed on screens faster than 60 Hz.
void UI::decoUpdate(float dt) {
  deco.t += dt;
  if (deco.birds.size() < 6 && drawRng() < dt * 0.8f) {
    int l = std::min(2, (int)(drawRng() * 3));
    float dir = drawRng() < 0.5f ? -1.f : 1.f;
    static const float V[3] = {50, 90, 140};
    deco.birds.push_back({l, dir > 0 ? -80.f : W + 80, drand(90, 360), dir, V[l] * drand(0.9f, 1.2f), drand(0, 9)});
  }
  for (auto& b : deco.birds) { b.x += b.dir * b.v * dt; b.t += dt; }
  deco.birds.erase(std::remove_if(deco.birds.begin(), deco.birds.end(), [](const DecoBird& b) { return b.x <= -150 || b.x >= W + 150; }), deco.birds.end());
}
static void backdrop(Canvas& c, float dark = 0.3f) {
  const Level& lv = LEVELS[0];
  const G::Pics& pics = G::layers(0, c.scale());
  float cam = RANGE / 2 + std::sin(deco.t * 0.05f) * 900;
  lv.sky(c, deco.t, cam);
  for (int l = 0; l < 3; l++) {
    G::drawLayer(c, pics, l, std::round(cam * PAR[l]));
    drawProps(c, lv, l, cam, deco.t);
    for (auto& b : deco.birds) {
      if (b.l != l) continue;
      c.save(); c.translate(b.x, b.y + std::sin(b.t * 1.5f) * 12); c.scale(SCALE[l] * b.dir, SCALE[l]); S::grouse(c, {b.t, "fly", "brown"}); c.restore();
    }
  }
  c.fillStyle(rgba(20, 14, 6, dark)); c.fillRect(0, 0, W, H);
}
static void logo(Canvas& c, float y, float s = 1) {
  c.save(); c.translate(W / 2, y); c.scale(s, s); c.rotate(std::sin(deco.t * 1.1f) * 0.015f);
  D::text(c, "FEATHER FRENZY", 0, 0, 104, "#ffcf4a", Align::Center, D::outlined(20, "#4a1e10"));
  c.restore();
}

static int current = 0;
using UI::startLevel;

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    float x = W / 2 - 170;
    btns.clear();
    btns.push_back(mk(x, 300, 340, 72, "Play", [] { setState("levels"); }, nullptr, 36));
    btns.push_back(mk(x, 386, 340, 60, "High scores", [] { Arg a; a.idx = Prog::unlocked(); setState("highscores", a); }));
    btns.push_back(mk(x, 458, 340, 60, "Options", [] { setState("options"); }));
    btns.push_back(mk(x, 530, 340, 60, "How to play", [] { setState("help"); }, "#7b2b25"));
    // the native version has a Quit button
    btns.push_back(mk(x, 602, 340, 60, "Quit", [] { ::Main::quit(); }, "#5a4a3a"));
    focusFirst(btns);
  }
  void input(float) override { runButtons(btns); }
  void update(float dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.25f);
    logo(c, 150);
    D::text(c, "Eight hunting grounds · 90 seconds each · 8 shells per load", W / 2, 230, 24, "#fff6dc");
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", W / 2, H - 16, 14, "#fff6dc");
    drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= LEVEL CHOICE ================= */
static std::vector<std::unique_ptr<Img>> thumbs;
static double thumbK = 1;
static const Img& thumb(int i, double k) {
  if (k != thumbK) { thumbs.clear(); thumbK = k; }
  if (thumbs.size() < LEVELS.size()) thumbs.resize(LEVELS.size());
  if (thumbs[i]) return *thumbs[i];
  const Level& lv = LEVELS[i];
  BLImage big;
  big.create((int)W, (int)H, BL_FORMAT_PRGB32);
  {
    Canvas c;
    c.begin(big, 1.0, 0);
    float cam = RANGE * 0.45f;
    lv.sky(c, 0, cam);
    const G::Pics& pics = G::layers(i);
    for (int l = 0; l < 3; l++) { G::drawLayer(c, pics, l, std::round(cam * PAR[l])); drawProps(c, lv, l, cam, 0); }
    if (lv.night) { c.fillStyle("rgba(4,6,20,0.25)"); c.fillRect(0, 0, W, H); }
    c.end();
  }
  G::dropLayers(-1);
  auto t = std::make_unique<Img>();
  t->img.create((int)std::lround(320 * k), (int)std::lround(180 * k), BL_FORMAT_PRGB32);
  t->w = 320; t->h = 180;
  {
    Canvas c;
    c.begin(t->img, k, 0);
    Img b; b.img = big; b.w = W; b.h = H;
    c.drawImage(b, 0, 0, 320, 180);
    c.end();
  }
  thumbs[i] = std::move(t);
  return *thumbs[i];
}
struct Levels : State {
  Btns btns;
  float t = 0;
  void enter(const Arg&) override {
    A::playSong("select");
    int un = Prog::unlocked();
    btns.clear();
    for (int i = 0; i < (int)LEVELS.size(); i++) {
      Btn b = mk(70.f + (i % 4) * 290, 120.f + (i / 4) * 262, 270, 232, "", [i] { startLevel(i); });
      b.i = i; b.custom = true; b.disabled = i > un;
      btns.push_back(b);
    }
    btns.push_back(backBtn("title"));
    const Btn& cur = btns[std::min(un, (int)LEVELS.size() - 1)];
    if (I::lastDevice != "mouse") { I::mouse.x = cur.x + cur.w / 2; I::mouse.y = cur.y + cur.h / 2; }
    t = 0;
  }
  void input(float) override {
    runButtons(btns);
    if (::Main::state == "levels" && I::hit("back")) { A::sfx("menuBack"); setState("title"); }
  }
  void update(float dt) override { t += dt; UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.6f);
    title(c, "Choose your hunting ground", 64, 48);
    for (auto& b : btns) {
      if (!b.custom) continue;
      const Level& lv = LEVELS[b.i];
      bool hov = inR(I::mouse, b) && !b.disabled;
      c.save();
      if (hov) { c.translate(b.x + b.w / 2, b.y + b.h / 2); c.scale(1.04, 1.04); c.translate(-(b.x + b.w / 2), -(b.y + b.h / 2)); }
      D::rr(c, b.x + 4, b.y + 6, b.w, b.h, 14, "rgba(0,0,0,0.35)", nullptr, 0);
      D::rr(c, b.x, b.y, b.w, b.h, 14, "#f6ecd2", D::OUT, 3);
      c.save(); c.clipRect(b.x + 10, b.y + 10, b.w - 20, 140);
      c.drawImage(thumb(b.i, c.scale()), b.x + 10, b.y + 10, b.w - 20, 140);
      if (b.disabled) { c.fillStyle("rgba(20,14,6,0.65)"); c.fillRect(b.x + 10, b.y + 10, b.w - 20, 140); }
      c.restore();
      D::rr(c, b.x + 10, b.y + 10, b.w - 20, 140, 6, nullptr, D::OUT, 2);
      D::text(c, std::to_string(b.i + 1) + ". " + lv.name, b.x + b.w / 2, b.y + 172, 22, "#4a1e10", Align::Center, D::plain());
      if (b.disabled) {
        const Level& prev = LEVELS[b.i - 1];
        D::text(c, "Locked", b.x + b.w / 2, b.y + 80, 30, "#fff6dc");
        D::text(c, "Score " + std::to_string(prev.target) + " in " + prev.name, b.x + b.w / 2, b.y + 204, 15, "#6a4a2a", Align::Center, D::body(800));
      } else {
        int best = Prog::best(lv.id);
        Str s = "Best " + U::fmt(best) + (b.i < (int)LEVELS.size() - 1 ? " · Goal " + std::to_string(lv.target) : "");
        D::text(c, s, b.x + b.w / 2, b.y + 204, 17, best >= lv.target ? "#2a7a1a" : "#6a4a2a", Align::Center, D::body(900));
      }
      c.restore();
    }
    for (auto& b : btns) if (b.custom && inR(I::mouse, b) && !b.disabled) { D::text(c, LEVELS[b.i].sub, W / 2, H - 46, 24, "#ffe24a"); break; }
    drawButtons(c, btns);
    pointer(c);
  }
};
void UI::startLevel(int i) { current = i; G::start(i); setState("play"); }

/* ================= THE ROUND ================= */
struct Play : State {
  bool paused = false;
  Btns pauseBtns;
  void enter(const Arg&) override {
    paused = false;
    if (I::lastDevice != "mouse") { I::mouse.x = W / 2; I::mouse.y = H / 2; }
  }
  void pause() {
    if (paused || G::over) return;
    paused = true;
    A::sfx("menuBack");
    float x = W / 2 - 170;
    pauseBtns.clear();
    pauseBtns.push_back(mk(x, 250, 340, 62, "Resume", [this] { paused = false; }));
    pauseBtns.push_back(mk(x, 324, 340, 62, "Restart", [] { startLevel(current); }));
    pauseBtns.push_back(mk(x, 398, 340, 62, Str("Music: ") + (A::musicVol > 0 ? "on" : "off"), [this] {
      A::setMusicVol(A::musicVol > 0 ? 0 : 0.7f);
      pauseBtns[2].label = Str("Music: ") + (A::musicVol > 0 ? "on" : "off");
    }, "#2f5a6a"));
    pauseBtns.push_back(mk(x, 472, 340, 62, "Quit to levels", [] { setState("levels"); }, "#7b2b25"));
    focusFirst(pauseBtns);
  }
  void input(float dt) override {
    bool toggle = I::pressed.count("Escape") || I::pressed.count("KeyP") || I::pad.pressed.count(9);
    if (paused) {
      runButtons(pauseBtns);
      if (::Main::state == "play" && toggle) paused = false;
      return;
    }
    if (toggle) { pause(); return; }
    G::input(dt);
  }
  void update(float dt) override {
    if (paused) return;
    G::update(dt);
    if (G::done) setState("results");
  }
  void draw(Canvas& c) override {
    c.save();
    if (G::shake > 0.3f) c.translate(drand(-G::shake, G::shake), drand(-G::shake, G::shake));
    G::drawWorld(c);
    c.restore();
    if (!paused) G::drawHud(c);
    else {
      c.fillStyle("rgba(0,0,0,0.5)"); c.fillRect(0, 0, W, H);
      D::panel(c, W / 2 - 220, 150, 440, 420);
      D::text(c, "Paused", W / 2, 205, 44, "#4a1e10", Align::Center, D::plain());
      drawButtons(c, pauseBtns);
      pointer(c);
    }
  }
};
static Play* playState = nullptr;
void UI::pausePlay() { if (playState && ::Main::state == "play") playState->pause(); }
bool UI::paused() { return ::Main::state == "play" && playState && playState->paused; }

/* ================= RESULTS ================= */
struct Results : State {
  Btns btns;
  float t = 0;
  int score = 0, acc = 0, prevBest = 0, rank = -1;
  bool record = false, qualified = false, newLevel = false;
  void enter(const Arg&) override {
    const Level& lv = LEVELS[current];
    t = 0;
    score = (int)G::score_;
    acc = G::shots ? (int)std::lround((float)G::hits / G::shots * 100) : 0;
    prevBest = Prog::best(lv.id);
    record = score > prevBest && score > 0;
    Prog::setBest(lv.id, score);
    qualified = score >= lv.target;
    newLevel = qualified && current + 1 < (int)LEVELS.size() && Prog::unlocked() < current + 1;
    if (qualified) Prog::unlock(current + 1);
    rank = HS::rank(lv.id, score);
    A::playSong("results");
    A::SayOpt o; o.force = true;
    if (newLevel) { A::jingle("unlock"); A::say("New hunting ground unlocked!", o); }
    else if (record) { A::jingle("record"); A::say("New record!", o); }
    int nx = current + 1;
    btns.clear();
    btns.push_back(mk(W / 2 - 470, 600, 300, 64, "Hunt again", [this] { leave([] { startLevel(current); }); }));
    Btn n = mk(W / 2 - 150, 600, 300, 64, "Next level", [this, nx] { leave([nx] { startLevel(nx); }); });
    n.disabled = !(nx < (int)LEVELS.size() && nx <= Prog::unlocked());
    btns.push_back(n);
    btns.push_back(mk(W / 2 + 170, 600, 300, 64, "Levels", [this] { leave([] { setState("levels"); }); }, "#7b2b25"));
    focusFirst(btns);
  }
  void leave(std::function<void()> then) {
    if (rank >= 0) { Arg a; a.idx = current; a.score = score; a.then = then; setState("nameentry", a); return; }
    then();
  }
  void input(float) override { if (t > 0.8f) runButtons(btns); }
  void update(float dt) override { t += dt; G::t += dt; }
  void draw(Canvas& c) override {
    G::drawWorld(c);
    c.fillStyle(rgba(20, 14, 6, std::min(0.6f, t))); c.fillRect(0, 0, W, H);
    const Level& lv = LEVELS[current];
    const Stats& st = G::stats;
    D::panel(c, 250, 50, 780, 520);
    D::text(c, lv.name, W / 2, 104, 40, "#4a1e10", Align::Center, D::plain());
    float k = std::min(1.f, t / 1.2f);
    D::text(c, U::fmt(std::round(score * k)), W / 2, 176, 76, "#c8302a", Align::Center, D::plain());
    D::text(c, "points", W / 2, 222, 22, "#6a4a2a", Align::Center, D::body(800));
    std::pair<Str, Str> rows[9] = {
      {"Far grouse (25)", std::to_string(st.far)}, {"Middle grouse (10)", std::to_string(st.mid)}, {"Near grouse (5)", std::to_string(st.near_)},
      {"Peeking grouse (25)", std::to_string(st.peek)}, {"Specials", std::to_string(st.special)}, {"Bonus targets", std::to_string(st.bonus)},
      {"Animals hit (−25)", std::to_string(st.penalty)}, {"Shots / hits", std::to_string(G::shots) + " / " + std::to_string(G::hits)}, {"Accuracy", std::to_string(acc) + " %"}};
    for (int i = 0; i < 9; i++) {
      float x = i < 5 ? 300.f : 680.f, y = 268.f + (i % 5) * 36;
      D::text(c, rows[i].first, x, y, 20, "#4a2a10", Align::Left, D::body(800));
      D::text(c, rows[i].second, x + 300, y, 22, "#4a2a10", Align::Right, D::plain());
    }
    Str msg;
    const char* col = "#2a7a1a";
    if (newLevel) msg = "Goal reached! " + LEVELS[current + 1].name + " is open.";
    else if (qualified) msg = current + 1 < (int)LEVELS.size() ? "Goal of " + std::to_string(lv.target) + " reached." : "You mastered every hunting ground!";
    else { msg = std::to_string(lv.target - score) + " points short of the goal (" + std::to_string(lv.target) + ")."; col = "#a8302a"; }
    if (current == (int)LEVELS.size() - 1 && !qualified) { msg = "The last hunting ground: go for the high score!"; col = "#4a2a10"; }
    D::text(c, msg, W / 2, 470, 26, col, Align::Center, D::plain());
    if (record) D::text(c, "New personal best!", W / 2, 515, 30, "#c8302a", Align::Center, D::plain());
    else D::text(c, "Best: " + U::fmt(std::max(prevBest, score)), W / 2, 515, 24, "#6a4a2a", Align::Center, D::plain());
    if (t > 0.8f) drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= HIGH SCORES ================= */
struct Highscores : State {
  Btns btns;
  int idx = 0, mark = -1;
  std::function<void()> then;
  void enter(const Arg& a) override {
    if (a.idx >= 0) idx = std::max(0, std::min((int)LEVELS.size() - 1, a.idx));
    mark = a.mark;
    then = a.then;
    int n = (int)LEVELS.size();
    btns.clear();
    btns.push_back(mk(230, 96, 70, 56, "◀", [this, n] { idx = (idx + n - 1) % n; mark = -1; }));
    btns.push_back(mk(W - 300, 96, 70, 56, "▶", [this, n] { idx = (idx + 1) % n; mark = -1; }));
    if (then) btns.push_back(mk(W - 300, H - 74, 280, 56, "Continue", [this] { auto f = then; f(); }));
    else btns.push_back(backBtn("title"));
    focusFirst(btns);
  }
  void input(float) override {
    runButtons(btns);
    if (::Main::state != "highscores") return;
    if (I::hit("back")) { A::sfx("menuBack"); if (then) { auto f = then; f(); } else setState("title"); return; }
    if (I::hit("scrollL")) btns[0].act();
    if (I::hit("scrollR")) btns[1].act();
  }
  void update(float dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.6f);
    title(c, "High scores", 56, 50);
    D::text(c, std::to_string(idx + 1) + ". " + LEVELS[idx].name, W / 2, 124, 34, "#ffe24a");
    D::panel(c, W / 2 - 330, 170, 660, 470);
    auto l = HS::list(LEVELS[idx].id);
    if (l.empty()) D::text(c, "No entries yet", W / 2, 400, 30, "#8a7a5a", Align::Center, D::plain());
    for (size_t i = 0; i < l.size(); i++) {
      float y = 210.f + i * 42;
      const char* col = (int)i == mark ? "#c8302a" : "#4a2a10";
      D::text(c, std::to_string(i + 1) + ".", W / 2 - 280, y, 26, col, Align::Left, D::plain());
      D::text(c, l[i].name, W / 2 - 220, y, 26, col, Align::Left, D::plain());
      D::text(c, l[i].date, W / 2 + 120, y, 18, "#8a7a5a", Align::Right, D::body(800));
      D::text(c, U::fmt(l[i].score), W / 2 + 280, y, 26, col, Align::Right, D::plain());
    }
    drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= NAME ENTRY ================= */
static const char* KEYS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789 .-!"};
// the length of a name in characters (it may hold Ä, Ö and Ü)
static size_t chars(const Str& s) { size_t n = 0; for (unsigned char ch : s) if ((ch & 0xC0) != 0x80) n++; return n; }
static void popChar(Str& s) { while (!s.empty()) { unsigned char ch = (unsigned char)s.back(); s.pop_back(); if ((ch & 0xC0) != 0x80) break; } }
struct NameEntry : State {
  Btns btns;
  Str name;
  Arg arg;
  void enter(const Arg& a) override {
    arg = a;
    name = Store::getStr("lastName", "");
    btns.clear();
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 10; c++) {
        char ch = KEYS[r][c];
        btns.push_back(mk(W / 2 - 330 + c * 66, 300.f + r * 62, 58, 52, ch == ' ' ? "␣" : Str(1, ch), [this, ch] { if (chars(name) < 12) name += ch; }, nullptr, 24));
      }
    btns.push_back(mk(W / 2 - 330, 300 + 4 * 62, 190, 52, "Delete", [this] { popChar(name); }, "#7b2b25", 22));
    btns.push_back(mk(W / 2 - 124, 300 + 4 * 62, 250, 52, "Save", [this] { save(); }, nullptr, 24));
    btns.push_back(mk(W / 2 + 142, 300 + 4 * 62, 190, 52, "Skip", [this] { auto f = arg.then; f(); }, "#7b2b25", 22));
    focusFirst(btns);
  }
  void save() {
    Str n = name;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(0, 1);
    if (n.empty()) n = "HUNTER";
    Store::set("lastName", n);
    int pos = HS::add(LEVELS[arg.idx].id, n, arg.score);
    Arg a; a.idx = arg.idx; a.mark = pos; a.then = arg.then;
    setState("highscores", a);
  }
  void input(float) override {
    for (auto& ch : I::typed) {
      Str u = ch;
      if (u.size() == 1) u[0] = (char)std::toupper((unsigned char)u[0]);
      else if (u == "ä") u = "Ä"; else if (u == "ö") u = "Ö"; else if (u == "ü") u = "Ü";
      bool ok = u.size() == 1 ? ((u[0] >= 'A' && u[0] <= 'Z') || (u[0] >= '0' && u[0] <= '9') || u[0] == ' ' || u[0] == '.' || u[0] == '-' || u[0] == '!') : (u == "Ä" || u == "Ö" || u == "Ü");
      if (ok && chars(name) < 12) name += u;
    }
    if (I::pressed.count("Backspace")) popChar(name);
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) { save(); return; }
    navigate(btns);
    if (I::mouse.clicked && !I::pressed.count("Space"))
      for (auto& b : btns) if (inR(I::mouse, b)) { A::sfx("menuMove"); auto act = b.act; act(); break; }
  }
  void update(float dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.65f);
    title(c, "Top 10!", 80, 56);
    D::text(c, U::fmt(arg.score) + " points in " + LEVELS[arg.idx].name, W / 2, 150, 30, "#ffe24a");
    D::rr(c, W / 2 - 250, 200, 500, 70, 14, "#fffbe8", D::OUT, 3);
    D::text(c, name + (std::sin(::Main::clock() * 5) > 0 ? "_" : ""), W / 2, 236, 40, "#4a2a10", Align::Center, D::plain());
    drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= OPTIONS ================= */
struct Options : State {
  Btns btns;
  bool confirm = false;
  Str pct[2];
  void enter(const Arg&) override { confirm = false; build(); focusFirst(btns); }
  void build() {
    float x = W / 2 - 300, w = 600, h = 56;
    auto pc = [](float v) { return std::to_string((int)std::lround(v * 100)) + " %"; };
    auto speedName = [] { float s = ::Main::scrollSpeed; return std::fabs(s - 0.7f) < 0.01f ? "slow" : std::fabs(s - 1.4f) < 0.01f ? "fast" : "normal"; };
    btns.clear();
    btns.push_back(mk(x, 130, 120, h, "−", [this] { A::setMusicVol(U::clamp(A::musicVol - 0.1f, 0, 1)); build(); }));
    btns.push_back(mk(x + w - 120, 130, 120, h, "+", [this] { A::setMusicVol(U::clamp(A::musicVol + 0.1f, 0, 1)); build(); }));
    btns.push_back(mk(x, 200, 120, h, "−", [this] { A::setSfxVol(U::clamp(A::sfxVol - 0.1f, 0, 1)); build(); A::sfx("shot"); }));
    btns.push_back(mk(x + w - 120, 200, 120, h, "+", [this] { A::setSfxVol(U::clamp(A::sfxVol + 0.1f, 0, 1)); build(); A::sfx("shot"); }));
    btns.push_back(mk(x, 270, w, h, Str("Voice: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }));
    btns.push_back(mk(x, 340, w, h, Str("Edge scrolling: ") + speedName(), [this] {
      float& s = ::Main::scrollSpeed;
      s = std::fabs(s - 1) < 0.01f ? 1.4f : std::fabs(s - 1.4f) < 0.01f ? 0.7f : 1;
      Store::set("scrollSpeed", (double)s);
      build();
    }));
    btns.push_back(mk(x, 410, w, h, Str("Keep the screen awake: ") + (::Main::keepAwake ? "on" : "off"), [this] {
      ::Main::keepAwake = !::Main::keepAwake; Store::setBool("keepAwake", ::Main::keepAwake); build();
    }, nullptr, 24));
    btns.push_back(mk(x, 480, w, h, "Fullscreen (F)", [] { ::Main::toggleFullscreen(); }));
    btns.push_back(mk(x, 550, w, h, confirm ? "Really delete scores and progress?" : "Reset scores and progress", [this] {
      if (confirm) {
        for (auto& lv : LEVELS) { Store::set("hs-" + lv.id, Str()); Store::set("best-" + lv.id, 0.0); }
        Store::set("unlocked", 0.0);
        confirm = false;
      } else confirm = true;
      build();
    }, "#7b2b25", 22));
    btns.push_back(backBtn("title"));
    pct[0] = pc(A::musicVol); pct[1] = pc(A::sfxVol);
  }
  void input(float) override {
    runButtons(btns);
    if (::Main::state == "options" && I::hit("back")) { A::sfx("menuBack"); setState("title"); }
  }
  void update(float dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.65f);
    title(c, "Options", 70, 56);
    drawButtons(c, btns);
    D::text(c, "Music " + pct[0], W / 2, 158, 26, "#fff6dc");
    D::text(c, "Effects " + pct[1], W / 2, 228, 26, "#fff6dc");
    pointer(c);
  }
};

/* ================= HELP ================= */
struct Help : State {
  Btns btns;
  void enter(const Arg&) override { btns = {backBtn("title")}; focusFirst(btns); }
  void input(float) override {
    runButtons(btns);
    if (::Main::state == "help" && I::hit("back")) { A::sfx("menuBack"); setState("title"); }
  }
  void update(float dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    backdrop(c, 0.7f);
    title(c, "How to play", 56, 50);
    D::panel(c, 50, 92, 580, 540);
    D::panel(c, 650, 92, 580, 540);
    D::text(c, "The hunt", 340, 134, 28, "#4a1e10", Align::Center, D::plain());
    D::para(c, "You have 90 seconds per hunting ground. Shoot the grouse that fly across the panorama: the farther away, the more points (25, 10 or 5). "
               "Grouse that peek out of hiding places are worth 25, and you will find plenty of bonus targets – windmills, scarecrows, bells, a plane with a "
               "banner, a balloon, golden grouse and more.\n\nYour gun holds 8 shells. Reload in time! Move the crosshair to the left or right edge to look "
               "around. Leave the other animals alone: every one you hit costs 25 points.\n\nReach the goal score to open the next hunting ground.",
            80, 166, 520, 18, "#3a2410", 1.32f);
    D::text(c, "Controls", 940, 134, 28, "#4a1e10", Align::Center, D::plain());
    D::para(c, "Mouse: aim and click to shoot, right click to reload. Move to the screen edge to scroll.\n\n"
               "Keyboard: arrow keys aim, Space or Enter shoots, R or Shift reloads, A/D or Q/E scroll, P or Esc pauses, M mutes, F toggles fullscreen.\n\n"
               "Gamepad: left stick aims, A or RT shoots, B, X or LT reloads, right stick or LB/RB scroll, Start pauses.",
            680, 166, 520, 18, "#3a2410", 1.32f);
    drawButtons(c, btns);
    pointer(c);
  }
};

void UI::init() {
  registerState("title", new Title());
  registerState("levels", new Levels());
  playState = new Play();
  registerState("play", playState);
  registerState("results", new Results());
  registerState("highscores", new Highscores());
  registerState("nameentry", new NameEntry());
  registerState("options", new Options());
  registerState("help", new Help());
}
}  // namespace FF
