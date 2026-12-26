// PEARL PANIC (native): screens (js/ui.js) – title, level map, results, options, help. The native build has no start
// picture and a Quit button in the main menu.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace PP {
namespace I = Input;
using Btns = std::vector<Btn>;
State* makePlay();
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Arg idxArg(int i) { Arg a; a.idx = i; return a; }
static Arg backArg(const Str& b) { Arg a; a.back = b; return a; }
static Btn mk(double x, double y, double w, double h, const Str& label, std::function<void()> act, const char* color = nullptr, double size = 0) {
  Btn b; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.label = label; b.act = std::move(act); b.color = color; b.size = (float)size; return b;
}

/* ---------- progress ---------- */
namespace Prog {
static int unlocked() { return (int)Store::getNum("unlocked", 0); }
static int best(int i) { return (int)Store::getNum("best." + std::to_string(i), 0); }
static int stars(int i) { return (int)Store::getNum("stars." + std::to_string(i), 0); }
static void reset() {
  Store::set("unlocked", 0.0);
  for (size_t i = 0; i < LEVELS.size(); i++) { Store::set("best." + std::to_string(i), 0.0); Store::set("stars." + std::to_string(i), 0.0); }
}
}  // namespace Prog

/* ---------- buttons with mouse, keyboard and gamepad ---------- */
void UI::navigate(const Btns& btns) {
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
std::optional<Btn> UI::runButtons(const Btns& btns, bool nav) {
  if (nav) navigate(btns);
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
void UI::drawButtons(Canvas& c, const Btns& btns) {
  for (auto& b : btns)
    if (!b.custom) { D::BtnOpt o; o.disabled = b.disabled; o.on = b.on; o.color = b.color; o.size = b.size; D::button(c, b, inR(I::mouse, b), o); }
}
static void focus(const Btns& btns, const Btn* b = nullptr) {
  if (I::lastDevice == "mouse" || btns.empty()) return;
  if (!b) { b = &btns[0]; for (auto& x : btns) if (!x.disabled) { b = &x; break; } }
  I::mouse.x = b->x + b->w / 2; I::mouse.y = b->y + b->h / 2;
}
static void pointer(Canvas& c) { if (I::lastDevice != "mouse") D::hand(c, I::mouse.x, I::mouse.y); }
static void heading(Canvas& c, const Str& s, double y = 62, double size = 60) { D::text(c, s, W / 2, y, size, C::gold, Align::Center, D::head(12)); }

/* ---------- a chain of pearls rolling behind the menus ---------- */
// The browser moves it in its draw call by 1/60 s; here it moves with the simulation steps.
static struct { double t = 0; std::vector<std::pair<double, double>> pts; } deco;
static const std::vector<std::pair<double, double>>& decoTrack() {
  if (deco.pts.empty())
    for (double x = -80; x <= W + 80; x += 4) deco.pts.push_back({x, 610 + std::sin(x * 0.008) * 34 + std::sin(x * 0.019) * 12});
  return deco.pts;
}
void UI::decoUpdate(double dt) { deco.t += dt; }
void UI::backdrop(Canvas& c, double dark, int world) {
  double t = deco.t;
  S::world(c, WORLDS[world], t);
  // groove and chain
  const auto& pts = decoTrack();
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_ROUND);
  const std::pair<double, const char*> G[4] = {{54, "#0b2a3a"}, {48, "#a85a3a"}, {40, "#d98a64"}, {32, "#7a3e26"}};
  for (auto& [lw, st] : G) {
    c.beginPath();
    for (size_t i = 0; i < pts.size(); i++) { if (i) c.lineTo(pts[i].first, pts[i].second); else c.moveTo(pts[i].first, pts[i].second); }
    c.lineWidth(lw); c.strokeStyle(st); c.stroke();
  }
  double off = std::fmod(t * 50, 34);
  static const int seq[20] = {0, 0, 1, 1, 1, 2, 3, 3, 4, 2, 2, 5, 0, 1, 1, 3, 4, 4, 5, 5};
  for (int k = -1; k < 44; k++) {
    double xf = -60 + k * 34 + off;
    int i = (int)std::max(0.0, std::min((double)pts.size() - 1, std::round((xf + 80) / 4)));
    long n = (long)std::floor((t * 50) / 34) - k;
    S::pearl(c, pts[i].first, pts[i].second, seq[((n % 20) + 20) % 20], (xf / 17) * 0.5);
  }
  if (dark) { c.fillStyle(rgba(2, 24, 40, (float)dark)); c.fillRect(0, 0, W, H); }
}
static void logo(Canvas& c, double y) {
  double t = deco.t;
  c.save(); c.translate(W / 2, y); c.rotate(std::sin(t * 1.1) * 0.015);
  D::text(c, "PEARL", 0, -50, 128, "#fff6fa", Align::Center, D::head(20));
  D::text(c, "PANIC", 0, 70, 128, "#ffd65a", Align::Center, D::head(20));
  // pearls on the letters
  const double dots[5][3] = {{-210, -100, 0}, {-60, -110, 4}, {140, -104, 2}, {-180, 120, 3}, {190, 124, 5}};
  for (int i = 0; i < 5; i++) { S::PearlOpt po; po.scale = 0.9; S::pearl(c, dots[i][0], dots[i][1] + std::sin(t * 2 + i) * 4, (int)dots[i][2], t + i, po); }
  c.restore();
  // Puff swims beside the title
  S::PufferOpt po; po.t = t; po.cur = (int)std::floor(t / 2) % 6; po.next = ((int)std::floor(t / 2) + 2) % 6;
  S::puffer(c, W / 2 + 320 + std::sin(t * 0.8) * 10, y + 20 + std::sin(t * 1.6) * 8, M_PI + 0.3 + std::sin(t) * 0.1, po);
}

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    double x = W / 2 - 170;
    btns = {
      mk(x, 380, 340, 70, "Play", [] { setState("map"); }, nullptr, 40),
      mk(x, 462, 340, 58, "Options", [] { setState("options", backArg("title")); }, C::blue),
      mk(x, 530, 340, 58, "How to play", [] { setState("help", backArg("title")); }, C::blue),
      mk(x, 598, 340, 58, "Quit", [] { ::Main::quit(); }, C::red),
    };
    focus(btns);
  }
  void input(double) override { UI::runButtons(btns); }
  void update(double dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.15);
    logo(c, 170);
    UI::drawButtons(c, btns);
    D::text(c, "F fullscreen   M mute", W - 20, 24, 18, C::paper, Align::Right, D::body(4));
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", W - 20, H - 20, 14, C::paper, Align::Right, D::body(4));
    pointer(c);
  }
};

/* ================= LEVEL MAP ================= */
static int firstOf(int wi) { for (size_t i = 0; i < LEVELS.size(); i++) if (LEVELS[i].world == wi) return (int)i; return 0; }
struct Map : State {
  Btns btns;
  int sel = 0, unlocked = 0;
  void enter(const Arg& a) override {
    A::playSong("map");
    unlocked = Prog::unlocked();
    sel = a.idx >= 0 ? a.idx : std::min(unlocked, (int)LEVELS.size() - 1);
    Btns B;
    for (int wi = 0; wi < (int)WORLDS.size(); wi++) {
      int f = firstOf(wi);
      for (int i = 0; i < 5; i++) {
        int idx = f + i;
        Btn b = mk(430 + i * 156 - 40, 160 + wi * 118 - 40 + 6, 80, 80, "", [idx] { setState("play", idxArg(idx)); });
        b.custom = true; b.idx = idx; b.disabled = idx > unlocked;
        B.push_back(b);
      }
    }
    Btn bk = mk(24, H - 80, 180, 60, "Back", [] { setState("title"); }, C::red);
    bk.back = true;
    B.push_back(bk);
    btns = B;
    const Btn* fb = nullptr;
    for (auto& b : btns) if (b.idx == sel) fb = &b;
    focus(btns, fb);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    const Btn* hov = nullptr;
    for (auto& b : btns) if (b.custom && inR(I::mouse, b)) { hov = &b; break; }
    int wi = hov ? LEVELS[hov->idx].world : LEVELS[sel].world;
    UI::backdrop(c, 0.5, wi);
    heading(c, "Choose a level", 52, 54);
    double t = deco.t;
    for (int k = 0; k < (int)WORLDS.size(); k++) {
      double y = 160 + k * 118;
      D::rr(c, 50, y - 50, 1180, 106, 22, k == wi ? "rgba(10,70,100,0.85)" : "rgba(6,40,60,0.75)", k == wi ? "#ffe9a8" : "#7ac8e0", 3);
      D::text(c, WORLDS[k].name, 80, y + 4, 34, C::paper, Align::Left, D::head(7));
      int f = firstOf(k), total = 0;
      for (int i = 0; i < 5; i++) total += Prog::stars(f + i);
      D::text(c, "★ " + std::to_string(total) + "/15", 80, y + 38, 20, C::gold, Align::Left, D::head(5));
    }
    for (auto& b : btns) {
      if (!b.custom) continue;
      double x = b.x + 40, y = b.y + 40;
      const Level& lv = LEVELS[b.idx];
      bool locked = b.disabled, on = hov == &b;
      if (locked) {
        D::circle(c, x, y, 30, "#4a6070", "#0b2a3a", 4);
        c.save(); c.translate(x, y + 2);
        D::rr(c, -10, -4, 20, 16, 4, "#9ab0c0", "#0b2a3a", 2.5);
        c.beginPath(); c.arc(0, -5, 7, M_PI, 0); c.lineWidth(4); c.strokeStyle("#9ab0c0"); c.stroke();
        c.restore();
      } else {
        S::PearlOpt po; po.scale = on ? 1.95 + std::sin(t * 6) * 0.05 : 1.75;
        S::pearl(c, x, y - 6, (b.idx * 2 + lv.world) % 6, 0, po);
        D::text(c, std::to_string(b.idx - firstOf(lv.world) + 1), x, y - 2, 30, "#fff", Align::Center, D::head(6));
        int st = Prog::stars(b.idx);
        for (int i = 0; i < 3; i++) D::text(c, "★", x - 22 + i * 22, y + 34, 22, i < st ? Col(C::gold) : Col("rgba(255,255,255,0.25)"), Align::Center, D::head(4));
      }
    }
    // details of the level under the pointer
    int show = hov ? hov->idx : sel;
    const Level& lv = LEVELS[show];
    D::rr(c, 240, H - 84, 990, 64, 18, "rgba(6,40,60,0.85)", "#7ac8e0", 2.5);
    if (show > unlocked) D::text(c, "Clear the level before to unlock this one", 735, H - 52, 26, C::dim, Align::Center, D::head(5));
    else {
      D::text(c, lv.name, 270, H - 52, 30, C::gold, Align::Left, D::head(6));
      int best = Prog::best(show);
      char buf[200];
      std::snprintf(buf, sizeof buf, "%d colours   %sace time %d s   best %s", lv.colors, lv.tracks.size() == 2 ? "two tracks   " : "", (int)G::par(lv), best ? U::fmt(best).c_str() : "–");
      D::text(c, buf, 1205, H - 52, 22, C::paper, Align::Right, D::head(5));
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= RESULTS ================= */
struct Results : State {
  Btns btns;
  double t = 0;
  Arg r;
  void enter(const Arg& a) override {
    r = a; t = 0;
    A::playSong(a.win ? "results" : "map");
    int next = a.idx + 1 < (int)LEVELS.size() ? a.idx + 1 : -1;
    double x = W / 2 - 170;
    int idx = a.idx;
    if (a.win) {
      btns = {
        next >= 0 ? mk(x, 480, 340, 66, "Next level", [next] { setState("play", idxArg(next)); }, nullptr, 34)
                  : mk(x, 480, 340, 66, "All levels done!", [idx] { setState("map", idxArg(idx)); }, nullptr, 28),
        mk(x - 190, 480, 170, 66, "Replay", [idx] { setState("play", idxArg(idx)); }, C::blue),
        mk(x + 360, 480, 170, 66, "Map", [idx, next] { setState("map", idxArg(next >= 0 ? next : idx)); }, C::blue),
      };
    } else {
      btns = {
        mk(x, 470, 340, 66, "Try again", [idx] { setState("play", idxArg(idx)); }, nullptr, 34),
        mk(x, 550, 340, 58, "Map", [idx] { setState("map", idxArg(idx)); }, C::blue),
      };
    }
    focus(btns);
    if (a.win && a.unlocked) ::Main::later(0.9f, [] { A::sfx("life"); });
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("map", idxArg(r.idx)); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { t += dt; UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    const Level& lv = LEVELS[r.idx];
    UI::backdrop(c, 0.55, lv.world);
    D::panel(c, W / 2 - 380, 50, 760, 400);
    if (r.win) {
      const G::Over& o = *r.over;
      D::text(c, o.ace ? "Ace time!" : "Level clear!", W / 2, 106, 56, C::gold, Align::Center, D::head(10));
      D::text(c, lv.name, W / 2, 150, 26, C::paper, Align::Center, D::head(5));
      struct Row { Str l; int v; };
      const Row rows[3] = {{"Clear bonus", o.clearBonus},
                           {"Time " + std::to_string((int)std::round(o.time)) + " s (ace " + std::to_string((int)o.par) + " s)", o.timeBonus},
                           {"No life lost", o.perfectBonus}};
      for (int i = 0; i < 3; i++) {
        if (t < 0.3 + i * 0.25) continue;
        D::text(c, rows[i].l, W / 2 - 300, 200 + i * 40, 26, C::paper, Align::Left, D::head(5));
        D::text(c, rows[i].v ? "+" + U::fmt(rows[i].v) : "–", W / 2 + 300, 200 + i * 40, 26, rows[i].v ? C::gold : C::dim, Align::Right, D::head(5));
      }
      if (t > 1.1) {
        D::line(c, W / 2 - 300, 312, W / 2 + 300, 312, "rgba(255,255,255,0.4)", 2);
        D::text(c, "Score", W / 2 - 300, 340, 32, C::paper, Align::Left, D::head(6));
        D::text(c, U::fmt(r.score), W / 2 + 300, 340, 36, C::gold, Align::Right, D::head(6));
        if (r.newBest) D::text(c, "New best!", W / 2, 340, 26, C::green, Align::Center, D::head(5));
      }
      for (int i = 0; i < 3; i++) {
        double k = U::ease((float)((t - 1.3 - i * 0.25) * 4));
        if (k <= 0) continue;
        bool on = i < o.stars;
        D::text(c, "★", W / 2 + (i - 1) * 70, 404, 30 + 30 * k, on ? Col(C::gold) : Col("rgba(255,255,255,0.25)"), Align::Center, D::head(7));
      }
    } else {
      D::text(c, "Game over", W / 2, 140, 72, C::red, Align::Center, D::head(12));
      D::text(c, "The clam swallowed your pearls once too often.", W / 2, 220, 26, C::paper, Align::Center, D::head(5));
      D::text(c, lv.name, W / 2, 290, 30, C::gold, Align::Center, D::head(6));
      S::PufferOpt po; po.t = t; po.blink = std::sin(t * 3) > 0.9;
      S::puffer(c, W / 2, 380, std::sin(t * 2) * 0.15, po);
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= OPTIONS ================= */
struct Options : State {
  Btns btns;
  Str back = "title", drag;
  bool confirm = false;
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; build(); focus(btns); }
  void build() {
    btns.clear();
    Btn m = mk(420, 160, 440, 40, "", nullptr); m.custom = true; m.id = "music"; m.focusable = true; btns.push_back(m);
    Btn s = mk(420, 250, 440, 40, "", nullptr); s.custom = true; s.id = "sfx"; s.focusable = true; btns.push_back(s);
    btns.push_back(mk(420, 310, 440, 60, Str("Voice: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }));
    btns.push_back(mk(420, 382, 440, 60, Str("Keep screen awake: ") + (::Main::keepAwake ? "on" : "off"), [this] {
      ::Main::keepAwake = !::Main::keepAwake; Store::setBool("keepAwake", ::Main::keepAwake); build();
    }));
    btns.push_back(mk(420, 454, 440, 60, "Fullscreen", [] { ::Main::toggleFullscreen(); }));
    if (back != "play")
      btns.push_back(mk(420, 526, 440, 60, confirm ? "Really reset progress?" : "Reset progress", [this] {
        if (!confirm) { confirm = true; build(); return; }
        Prog::reset(); confirm = false; build();
      }, C::red));
    Btn b = mk(24, H - 82, 180, 60, "Back", [this] { leave(); }, C::red); b.back = true; btns.push_back(b);
  }
  void leave() {
    confirm = false;
    if (back == "play") { setState("play"); UI::pausePlay(); }
    else setState(back);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    auto& m = I::mouse;
    bool onSlider = false;
    for (auto& b : btns) {
      if (!b.custom) continue;
      bool hov = inR(m, b);
      float val = b.id == "music" ? A::musicVol : A::sfxVol;
      auto set = [&](float v) {
        v = U::clamp(std::round(v * 20) / 20, 0, 1);
        if (std::fabs(v - val) < 0.01f) return;  // nothing new: neither sound nor saving
        val = v;
        if (b.id == "music") A::setMusicVol(v); else { A::setSfxVol(v); A::sfx("insert"); }
      };
      if (hov && (I::hit("left") || I::hit("right"))) { set(val + (I::hit("right") ? 0.05f : -0.05f)); onSlider = true; }
      if (m.clicked && hov) drag = b.id;
      if (drag == b.id && m.down) set((m.x - b.x) / b.w);
    }
    if (!m.down) drag.clear();
    // the browser moves the pointer twice per key press here (once among the buttons, once among buttons and sliders),
    // so that it skips every other entry; here it moves once (and not when left or right has just moved a slider)
    if (!onSlider) UI::navigate(btns);
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    UI::runButtons(plain, false);
  }
  void update(double dt) override { UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6);
    heading(c, "Options");
    for (auto& b : btns) if (b.custom) D::slider(c, b.x, b.y + 10, b.w, b.id == "music" ? A::musicVol : A::sfxVol, b.id == "music" ? "Music" : "Sound effects", inR(I::mouse, b));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= HELP ================= */
struct Page { const char* title; const char* text; const char* pic; };
static const Page PAGES[4] = {
  {"The goal",
   "Chains of pearls roll along the grooves towards the giant clam. Puff the pufferfish spits pearls into the chain.\n\nWhen three or more pearls of the same "
   "colour touch, they pop. If the pearls on both sides of the gap have the same colour, the front part rolls back – and if that makes another match, you get a "
   "combo.\n\nThe bar at the top shows how many pearls are still to come. Pop them all before one reaches the clam. Every pearl that slips in costs a life.",
   "chain"},
  {"Power pearls",
   "Some pearls carry a sign. Pop them to use their power:\n\nSlow down: the chains roll slowly for a while.\nReverse: the chains roll back for a moment.\n"
   "Sharp eye: a laser shows where your shot lands, and shots fly faster.\nBlast: pops all pearls close by.\n\nGold coins appear now and then – shoot through "
   "them for extra points. Every 10,000 points give an extra life.",
   "power"},
  {"Stars and bonuses",
   "Each cleared level gives a clear bonus and up to three stars: one for clearing it, one for clearing it without losing a life, and one for beating the ace "
   "time. Faster clears give a bigger time bonus.\n\nShots that pop several groups in a row and long combos score the most. Pearls of colours that are no "
   "longer in play are never offered to you.",
   "stars"},
  // the browser version's touch line is left out: the native build has no touch control
  {"Controls",
   "Mouse: aim with the pointer, left click shoots, right click (or a click on Puff) swaps the two pearls.\nKeyboard: arrow keys turn Puff (hold Shift for "
   "fine aiming), Space shoots, S or Tab swaps, Esc or P pauses.\nGamepad: either stick aims, A or RT shoots, B, X or LT swaps, Start pauses.\n\nF switches "
   "fullscreen, M mutes the sound.",
   nullptr},
};
struct Help : State {
  Btns btns;
  int page = 0;
  double t = 0;
  Str back = "title";
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; page = 0; build(); focus(btns); }
  void build() {
    Btn prev = mk(W / 2 - 230, H - 92, 200, 62, "Previous", [this] { page--; build(); }, C::blue);
    prev.disabled = page == 0;
    Btn next = mk(W / 2 + 30, H - 92, 200, 62, page == 3 ? "Done" : "Next", [this] { if (page < 3) { page++; build(); } else leave(); });
    Btn bk = mk(24, H - 92, 180, 62, "Back", [this] { leave(); }, C::red);
    bk.back = true;
    btns = {prev, next, bk};
  }
  void leave() {
    if (back == "play") { setState("play"); UI::pausePlay(); }
    else setState(back);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { t += dt; UI::decoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6);
    const Page& p = PAGES[page];
    D::PanelOpt po; po.title = Str(p.title) + "  (" + std::to_string(page + 1) + "/4)";
    D::panel(c, 90, 30, 1100, 570, po);
    D::para(c, p.text, 130, 92, 24, p.pic ? 700 : 1020, C::paper, 1.36);
    Str pic = p.pic ? p.pic : "";
    if (pic == "chain") {
      double x0 = 880, y0 = 250;
      const int row[6] = {3, 1, 1, -1, 1, 4};
      for (int i = 0; i < 6; i++) if (row[i] >= 0) S::pearl(c, x0 + i * 36, y0, row[i], 0);
      D::text(c, "▲", x0 + 3 * 36, y0 + 40, 26, C::gold, Align::Center, D::head(5));
      S::PufferOpt pf; pf.t = t; pf.cur = 1; pf.next = 2;
      S::puffer(c, x0 + 3 * 36, y0 + 150, -M_PI / 2, pf);
      S::clam(c, 1080, 470, 0, 0.7 + std::sin(t * 3) * 0.2, t);
    } else if (pic == "power") {
      const char* ks[4] = {"slow", "back", "aim", "bomb"};
      for (int i = 0; i < 4; i++) {
        double y = 150 + i * 92;
        S::PearlOpt po2; po2.power = ks[i]; po2.glow = t; po2.scale = 1.5;
        S::pearl(c, 900, y, i + 1, 0, po2);
        D::text(c, S::POWER_NAME.at(ks[i]), 950, y, 26, C::gold, Align::Left, D::head(5));
      }
      S::coin(c, 900, 520, t, 1); D::text(c, "Treasure", 950, 520, 26, C::gold, Align::Left, D::head(5));
    } else if (pic == "stars") {
      for (int i = 0; i < 3; i++) D::text(c, "★", 900 + i * 90, 260 + std::sin(t * 3 + i) * 6, 80, C::gold, Align::Center, D::head(8));
      D::text(c, "clear   no life lost   ace time", 990, 330, 20, C::paper, Align::Center, D::head(4));
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

void UI::init() {
  registerState("title", new Title());
  registerState("map", new Map());
  registerState("play", makePlay());
  registerState("results", new Results());
  registerState("options", new Options());
  registerState("help", new Help());
}
}  // namespace PP
