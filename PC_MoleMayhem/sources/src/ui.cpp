// MOLE MAYHEM (native): screens (js/ui.js) – title, match setup, results, options, help. The native build has no start
// picture and a Quit button in the main menu.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace MM {
namespace I = Input;
using Btns = std::vector<Btn>;
State* makePlay();
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Arg backArg(const Str& b) { Arg a; a.back = b; return a; }
static Btn mk(double x, double y, double w, double h, const Str& label, std::function<void()> act, const char* color = nullptr, double size = 0) {
  Btn b; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.label = label; b.act = std::move(act); b.color = color; b.size = (float)size; return b;
}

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
static void focusFirst(const Btns& btns) {
  if (I::lastDevice == "mouse" || btns.empty()) return;
  const Btn* b = &btns[0];
  for (auto& x : btns) if (!x.disabled) { b = &x; break; }
  I::mouse.x = b->x + b->w / 2; I::mouse.y = b->y + b->h / 2;
}
static void pointer(Canvas& c) { if (I::lastDevice != "mouse") D::hand(c, I::mouse.x, I::mouse.y); }
static Btn backBtn(const Str& to, Arg arg = {}) { Btn b = mk(24, H - 82, 180, 60, "Back", [to, arg] { setState(to, arg); }, C::red); b.back = true; return b; }
static void heading(Canvas& c, const Str& s, double y = 64, double size = 64) { D::text(c, s, W / 2, y, size, C::gold, Align::Center, D::head(12)); }

/* ---------- a computer match behind the menus ---------- */
// The browser runs this match through the same simulation object as the game (G.s): opening the options or the help
// from the pause menu replaces the match being played with a new demo match. Here the demo has a match of its own.
// The browser also moves it in its draw call by 1/60 s; here it moves with the simulation steps.
static struct { std::unique_ptr<G::Sim> s; double t = 0; View::Cam cam{1200, 560, 0.55}; double seed = 31; } demo;
void UI::demoUpdate(double dt) {
  G::Sim* prev = G::s;
  if (!demo.s || (demo.s->over && demo.t > 6) || demo.t > 240) {
    G::Cfg cfg;
    cfg.seed = demo.seed++;
    cfg.theme = T::THEME_IDS[(int)std::fmod(demo.seed, 4)];
    for (int i = 0; i < 4; i++) cfg.teams.push_back({i, D::TEAM_NAME[i], "cpu", "normal"});
    cfg.moles = 3; cfg.hp = 100; cfg.turnTime = 30; cfg.mines = true; cfg.retreat = 3;
    demo.s = G::start(cfg);
    demo.t = 0;
  }
  G::s = demo.s.get();
  demo.t += dt;
  AI::update(dt);
  if (demo.s->charging) G::chargeTick(dt);
  G::update(dt);
  G::Focus f = demo.s->focus.empty() || demo.s->focus.gone() ? G::Focus::of(demo.s->cur) : demo.s->focus;
  if (!f.empty()) {
    double fy = f.fy();
    demo.cam.x += (f.fx() - demo.cam.x) * dt * 1.5;
    demo.cam.y += ((fy ? fy : 500) - 80 - demo.cam.y) * dt * 1.5;
  }
  demo.cam.x = U::clamp((float)demo.cam.x, 1170, 1230);  // keep the whole island in view
  G::s = prev;
}
void UI::backdrop(Canvas& c, double dark) {
  if (!demo.s) demoUpdate(0);
  View::Cam cam{demo.cam.x, U::clamp((float)demo.cam.y, 520, 600), 0.54};
  View::Opt o; o.noLabels = true;
  View::drawWorld(c, *demo.s, cam, o);
  c.fillStyle(rgba(14, 10, 8, (float)dark)); c.fillRect(0, 0, W, H);
}
static void logo(Canvas& c, double y) {
  double t = ::Main::clock();
  c.save(); c.translate(W / 2, y); c.rotate(std::sin(t * 1.2) * 0.02);
  D::text(c, "MOLE", -10, -40, 120, "#ffd13a", Align::Center, D::head(18));
  D::text(c, "MAYHEM", 0, 70, 120, "#e8473a", Align::Center, D::head(18));
  c.restore();
  // a mole peeking out next to the title
  c.save(); c.translate(W / 2 + 230, y - 10); c.scale(3, 3);
  S::MoleOpt mo; mo.t = t; mo.pose = "stand"; mo.team = 1; mo.weapon = "bazooka"; mo.aim = -0.4 + std::sin(t) * 0.1;
  S::mole(c, 0, 0, -1, mo);
  c.restore();
}

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    double x = W / 2 - 170;
    btns = {
      mk(x, 400, 340, 72, "Play", [] { setState("setup"); }, nullptr, 40),
      mk(x, 488, 340, 60, "Options", [] { setState("options", backArg("title")); }, C::blue),
      mk(x, 562, 340, 60, "How to play", [] { setState("help", backArg("title")); }, C::blue),
      mk(x, 636, 340, 60, "Quit", [] { ::Main::quit(); }, C::red),
    };
    focusFirst(btns);
  }
  void input(double) override { UI::runButtons(btns); }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.3);
    logo(c, 180);
    UI::drawButtons(c, btns);
    D::text(c, "F fullscreen · M mute", W - 20, H - 20, 18, C::paper, Align::Right, D::body(4));
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", 20, H - 20, 14, C::paper, Align::Left, D::body(4));
    pointer(c);
  }
};

/* ================= MATCH SETUP ================= */
struct Ctrl { const char* ctrl; const char* level; const char* label; };
static const Ctrl CTRL[5] = {{"human", "", "Human"}, {"cpu", "easy", "CPU easy"}, {"cpu", "normal", "CPU normal"}, {"cpu", "hard", "CPU hard"}, {"off", "", "–"}};
static const char* TEAM_NAMES[4] = {"Red Diggers", "Blue Burrowers", "Green Gophers", "Yellow Tunnelers"};
struct SetupCfg { int slots[4] = {0, 2, 4, 4}; int moles = 4, hp = 100, turnTime = 45, sudden = 12; Str theme = "random"; bool mines = true; };
static SetupCfg loadCfg() {
  SetupCfg o;
  for (int i = 0; i < 4; i++) o.slots[i] = U::clamp((float)Store::getNum("setup.slot" + std::to_string(i), o.slots[i]), 0, 4);
  o.moles = (int)Store::getNum("setup.moles", o.moles);
  o.hp = (int)Store::getNum("setup.hp", o.hp);
  o.turnTime = (int)Store::getNum("setup.turnTime", o.turnTime);
  o.sudden = (int)Store::getNum("setup.sudden", o.sudden);
  o.theme = Store::getStr("setup.theme", o.theme);
  o.mines = Store::getBool("setup.mines", o.mines);
  return o;
}
static void saveCfg(const SetupCfg& o) {
  for (int i = 0; i < 4; i++) Store::set("setup.slot" + std::to_string(i), (double)o.slots[i]);
  Store::set("setup.moles", (double)o.moles); Store::set("setup.hp", (double)o.hp); Store::set("setup.turnTime", (double)o.turnTime);
  Store::set("setup.sudden", (double)o.sudden); Store::set("setup.theme", o.theme); Store::setBool("setup.mines", o.mines);
}
static G::Cfg matchCfgOf(const SetupCfg& o) {
  G::Cfg c;
  for (int i = 0; i < 4; i++) { const Ctrl& k = CTRL[o.slots[i]]; if (Str(k.ctrl) != "off") c.teams.push_back({i, TEAM_NAMES[i], k.ctrl, k.level}); }
  c.seed = (double)(int)(U::random() * 1e9);
  c.theme = o.theme == "random" ? U::pick(T::THEME_IDS) : o.theme;
  c.moles = o.moles; c.hp = o.hp; c.turnTime = o.turnTime; c.mines = o.mines; c.sudden = o.sudden; c.retreat = 4;
  return c;
}
G::Cfg UI::matchCfg() { return matchCfgOf(loadCfg()); }
static Arg cfgArg(const G::Cfg& c) { Arg a; a.cfg = std::make_shared<const G::Cfg>(c); return a; }

struct Setup : State {
  Btns btns;
  SetupCfg o;
  struct Label { Str text; double y; };
  std::vector<Label> labels;
  void enter(const Arg&) override { A::playSong("setup"); o = loadCfg(); build(); focusFirst(btns); }
  void build() {
    Btns B;
    labels.clear();
    auto save = [this] { saveCfg(o); build(); };
    for (int i = 0; i < 4; i++) {
      int k = o.slots[i];
      B.push_back(mk(700, 128 + i * 66, 260, 54, CTRL[k].label, [this, i, save] {
        o.slots[i] = (o.slots[i] + 1) % 5;
        int n = 0;
        for (int x : o.slots) if (x != 4) n++;
        if (n < 2) o.slots[i] = 0;
        save();
      }, k == 4 ? "#6a6560" : D::TEAM[i], 26));
    }
    auto rowI = [&](double y, const Str& label, std::vector<int> vals, int* key, const Str& unit) {
      for (size_t i = 0; i < vals.size(); i++) {
        int v = vals[i];
        Btn b = mk(380 + i * 132, y, 122, 50, std::to_string(v) + unit, [key, v, save] { *key = v; save(); }, *key == v ? C::gold : "#5a6680", 22);
        b.on = *key == v;
        B.push_back(b);
      }
      labels.push_back({label, y});
    };
    rowI(408, "Moles", {2, 3, 4, 5, 6}, &o.moles, "");
    rowI(468, "Health", {50, 100, 150, 200}, &o.hp, "");
    rowI(528, "Turn time", {30, 45, 60, 90}, &o.turnTime, " s");
    {
      const Strs vals = {"random", "meadow", "desert", "arctic", "volcano"};
      for (size_t i = 0; i < vals.size(); i++) {
        Str v = vals[i], lab = v;
        lab[0] = (char)std::toupper(lab[0]);
        Btn b = mk(380 + i * 132, 588, 122, 50, lab, [this, v, save] { o.theme = v; save(); }, o.theme == v ? C::gold : "#5a6680", 22);
        b.on = o.theme == v;
        B.push_back(b);
      }
      labels.push_back({"Island", 588});
    }
    {
      Btn b = mk(1040, 408, 220, 50, o.mines ? "Mines on" : "Mines off", [this, save] { o.mines = !o.mines; save(); }, o.mines ? C::gold : "#5a6680", 22);
      b.on = o.mines;
      B.push_back(b);
    }
    B.push_back(mk(1040, 468, 220, 50, o.sudden ? "Sudden death: " + std::to_string(o.sudden) + " rounds" : "No sudden death",
                   [this, save] { o.sudden = o.sudden == 12 ? 20 : o.sudden == 20 ? 0 : 12; save(); }, o.sudden ? C::gold : "#5a6680", 20));
    B.push_back(mk(W - 300, H - 86, 270, 68, "Fight!", [this] { setState("play", cfgArg(matchCfgOf(o))); }, nullptr, 38));
    B.push_back(backBtn("title"));
    btns = B;
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.62);
    heading(c, "Match setup");
    for (int i = 0; i < 4; i++) {
      int k = o.slots[i];
      double y = 128 + i * 66;
      c.save(); c.translate(330, y + 50); c.scale(1.7, 1.7);
      if (k != 4) { S::MoleOpt mo; mo.t = ::Main::clock() + i; mo.team = i; S::mole(c, 0, 0, 1, mo); }
      c.restore();
      D::text(c, TEAM_NAMES[i], 380, y + 27, 28, k == 4 ? C::faint : D::TEAM[i], Align::Left, D::head(6));
    }
    for (auto& l : labels) D::text(c, l.text, 360, l.y + 26, 26, C::paper, Align::Right, D::head(6));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= RESULTS ================= */
struct Results : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("results");
    btns = {
      mk(W / 2 - 170, 470, 340, 70, "Rematch", [] { setState("play", cfgArg(UI::matchCfg())); }, nullptr, 36),
      mk(W / 2 - 170, 554, 340, 60, "Change setup", [] { setState("setup"); }, C::blue),
      mk(24, H - 82, 180, 60, "Title", [] { setState("title"); }, C::red),
    };
    btns[2].back = true;
    focusFirst(btns);
  }
  void input(double) override { UI::runButtons(btns); }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.55);
    G::Sim& s = *match;
    G::Team* win = s.over ? s.winner : nullptr;
    D::panel(c, W / 2 - 360, 60, 720, 380);
    D::text(c, win ? win->name + " win!" : "Nobody survived!", W / 2, 120, 56, win ? D::TEAM[win->col] : C::paper, Align::Center, D::head(10));
    if (win) {
      std::vector<G::MoleP> alive;
      for (auto& m : win->moles) if (!m->dead) alive.push_back(m);
      for (size_t i = 0; i < alive.size(); i++) {
        const G::Mole& m = *alive[i];
        double x = W / 2 + (i - (alive.size() - 1) / 2.0) * 120;
        c.save(); c.translate(x, 300); c.scale(2.6, 2.6);
        S::MoleOpt mo; mo.t = ::Main::clock() * 2 + i; mo.team = m.col; mo.pose = "air";
        S::mole(c, 0, 0, 1, mo);
        c.restore();
        D::text(c, m.name, x, 330, 20, C::paper, Align::Center, D::body(5));
        D::text(c, std::to_string(std::max(0, m.hp)) + " HP", x, 356, 18, C::gold, Align::Center, D::body(4));
      }
    }
    D::text(c, std::to_string(s.turnN) + " turns", W / 2, 410, 20, C::dim, Align::Center, D::body(4));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= OPTIONS ================= */
struct Options : State {
  Btns btns;
  Str back = "title", drag;
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; build(); focusFirst(btns); }
  void build() {
    btns.clear();
    Btn m = mk(420, 160, 440, 40, "", nullptr); m.custom = true; m.id = "music"; m.focusable = true; btns.push_back(m);
    Btn s = mk(420, 250, 440, 40, "", nullptr); s.custom = true; s.id = "sfx"; s.focusable = true; btns.push_back(s);
    btns.push_back(mk(420, 310, 440, 60, Str("Voices: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }));
    btns.push_back(mk(420, 382, 440, 60, Str("Keep screen awake: ") + (::Main::keepAwake ? "on" : "off"), [this] {
      ::Main::keepAwake = !::Main::keepAwake; Store::setBool("keepAwake", ::Main::keepAwake); build();
    }));
    btns.push_back(mk(420, 454, 440, 60, "Fullscreen", [] { ::Main::toggleFullscreen(); }));
    Btn b = mk(24, H - 82, 180, 60, "Back", [this] { leave(); }, C::red); b.back = true; btns.push_back(b);
  }
  void leave() {
    if (back == "play") { setState("play"); UI::reopenMenu(); }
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
        if (b.id == "music") A::setMusicVol(v); else { A::setSfxVol(v); A::sfx("bounce"); }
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
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6);
    heading(c, "Options");
    for (auto& b : btns) if (b.custom) D::slider(c, b.x, b.y + 10, b.w, b.id == "music" ? A::musicVol : A::sfxVol, b.id == "music" ? "Music" : "Sound effects", inR(I::mouse, b));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= HELP ================= */
struct Page { const char* title; const char* text; Strs icons; };
static const Page PAGES[4] = {
  {"The battle",
   "Two to four teams of moles fight on an island, one turn at a time. In your turn you move one mole and use one weapon – then you have a few seconds to run for "
   "cover.\n\nThe water is deadly, so are long falls into it. Explosions tear the ground apart and throw moles around. The last team with moles left wins.\n\n"
   "Crates drop from the sky: white ones heal, wooden ones hold a weapon.",
   {"bazooka", "grenade", "dynamite"}},
  {"Weapons",
   "Bazooka and grenades fly further the longer you hold fire. The wind (bottom right) pushes rockets and air bombs. Grenades bounce and go off after their fuse – "
   "set it with keys 1 to 5.\n\nShotgun: two shots. Bat: knock someone off a cliff. Mines and barrels explode when hit. Homing missile and air strike need a click "
   "on the target first.",
   {"cluster", "shotgun", "bat"}},
  {"Tools",
   "Drill and blowtorch dig through the ground. Girders build bridges and shields – arrows or wheel turn them. Teleport takes you anywhere. The jetpack flies with "
   "the up arrow.\n\nThe grappling hook: fire it at a ceiling, swing with left and right, climb with up and down, jump to let go. Hook and jetpack do not end your "
   "turn.",
   {"girder", "rope", "teleport"}},
  // the browser version's touch line is left out: the native build has no touch buttons
  {"Controls",
   "Keyboard: arrows walk and aim, Enter jumps, Backspace back-flips, hold Space to fire, W or Tab opens the weapons, 1–5 set the fuse, + and − zoom, Esc pauses.\n"
   "Mouse: right click opens the weapons, click targets, drag the map to look around, wheel zooms.\n"
   "Gamepad: stick or d-pad walk and aim, A jumps, B back-flips, X fires, Y weapons, right stick looks around, LT/RT zoom, Start pauses.",
   {}},
};
struct Help : State {
  Btns btns;
  int page = 0;
  Str back = "title";
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; page = 0; build(); focusFirst(btns); }
  void build() {
    Btn prev = mk(W / 2 - 230, H - 92, 200, 62, "Previous", [this] { page--; build(); }, C::blue);
    prev.disabled = page == 0;
    Btn next = mk(W / 2 + 30, H - 92, 200, 62, page == 3 ? "Done" : "Next", [this] { if (page < 3) { page++; build(); } else leave(); });
    Btn bk = mk(24, H - 92, 180, 62, "Back", [this] { leave(); }, C::red);
    bk.back = true;
    btns = {prev, next, bk};
  }
  void leave() {
    if (back == "play") { setState("play"); UI::reopenMenu(); }
    else setState(back);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6);
    const Page& p = PAGES[page];
    D::PanelOpt po; po.title = Str(p.title) + "  (" + std::to_string(page + 1) + "/4)";
    D::panel(c, 100, 36, 1080, 560, po);
    D::para(c, p.text, 140, 96, 24, p.icons.empty() ? 1000 : 720, C::paper, 1.35);
    for (size_t i = 0; i < p.icons.size(); i++) {
      double y = 170 + i * 130;
      D::rr(c, 920, y - 50, 200, 100, 16, C::panelD, C::ink, 3);
      c.save(); c.translate(1020, y - 8); c.scale(1.4, 1.4); weaponIcon(c, p.icons[i], 0, 0); c.restore();
      D::text(c, SHORT.at(p.icons[i]), 1020, y + 34, 16, C::gold, Align::Center, D::body(4));
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

void UI::init() {
  registerState("title", new Title());
  registerState("setup", new Setup());
  registerState("play", makePlay());
  registerState("results", new Results());
  registerState("options", new Options());
  registerState("help", new Help());
}
}  // namespace MM
