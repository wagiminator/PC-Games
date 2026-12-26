// STARLANE COMMAND (native): screens (js/ui.js) – title, campaign, briefing, skirmish setup, results, options, help.
// The native build has no start picture and a Quit button in the main menu.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace SL {
namespace I = Input;
using Btns = std::vector<Btn>;
State* makePlay();
bool playPaused();
G::Sim* playSim();
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Btn mk(double x, double y, double w, double h, const Str& label, std::function<void()> act, double size = 0) {
  Btn b; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.label = label; b.act = std::move(act); b.size = (float)size; return b;
}

/* ---------- progress ---------- */
int Prog::unlocked() { return (int)Store::getNum("unlocked", 0); }
void Prog::unlock(int i) { if (i > unlocked()) Store::set("unlocked", (double)std::min((int)MISSIONS.size() - 1, i)); }
double Prog::best(const Str& id) { return Store::getNum("best-" + id, 0); }
bool Prog::setBest(const Str& id, double t) {
  double b = best(id);
  if (!b || t < b) { Store::set("best-" + id, std::floor(t + 0.5)); return true; }
  return false;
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
std::optional<Btn> UI::runButtons(const Btns& btns) {
  navigate(btns);
  auto& m = I::mouse;
  if (!m.clicked) return std::nullopt;
  for (auto& b : btns)
    if (inR(m, b)) {
      if (b.disabled) { A::sfx("deny"); return std::nullopt; }
      if (!b.quiet) A::sfx(b.back ? "menuBack" : "menuOk");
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
// the pointer moved by keyboard or gamepad (the mouse has the same pointer as its hardware cursor)
void UI::pointer(Canvas& c) { if (I::showCursor()) D::pointer(c, I::mouse.x - 2, I::mouse.y - 2); }
static Btn backBtn(const Str& to, Arg arg = {}) { Btn b = mk(30, H - 76, 170, 52, "Back", [to, arg] { setState(to, arg); }); b.back = true; return b; }
static void heading(Canvas& c, const Str& s, double y = 70) {
  D::TextOpt o; o.weight = 700; o.logo = true; o.spacing = 4;
  D::text(c, s, W / 2, y, 40, C::text, Align::Center, o);
}

/* ---------- a live battle between computer commanders behind the menus ---------- */
// The browser version runs this battle through the same simulation object as the game (G.s): opening the options from
// the pause menu replaces the operation being played with the demo battle. Here the demo has a simulation of its own.
// The browser also moves it in its draw call; here it moves with the simulation steps.
static struct { std::unique_ptr<G::Sim> s; double t = 0, seed = 77; } demo;
void UI::demoUpdate(double dt) {
  G::Sim* prev = G::s;
  auto on = G::on;
  G::on = nullptr;
  if (!demo.s || demo.s->over || demo.t > 420) {
    if (prev == demo.s.get()) prev = nullptr;
    SkirmishOpt o; o.players = 4; o.size = "medium"; o.level = "normal"; o.seed = demo.seed++;
    auto def = skirmish(o);
    demo.s = G::start(def);
    for (auto& p : demo.s->players) { p.ai = true; p.level = "normal"; }
    AI::init(*demo.s);
    demo.t = 0;
    // let the opening play out off screen
    for (int i = 0; i < 60 * 20; i++) { AI::update(1.0 / 60); G::update(1.0 / 60); }
  }
  G::s = demo.s.get();
  if (dt) { demo.t += dt; AI::update(dt * 2); G::update(dt * 2); }
  G::s = prev;
  G::on = on;
}
void UI::backdrop(Canvas& c, double dark) {
  if (!demo.s) demoUpdate(0);
  D::background(c, demo.t);
  c.save();
  c.translate(W / 2 - 476 * 1.0, 0);
  View::Opt o; o.time = demo.t; o.labels = false;
  View::drawWorld(c, *demo.s, o);
  c.restore();
  c.fillStyle(rgba(2, 6, 12, (float)dark)); c.fillRect(0, 0, W, H);
}
static void logo(Canvas& c, double y) {
  c.save(); c.translate(W / 2, y);
  D::TextOpt a; a.weight = 900; a.logo = true; a.spacing = 14; a.glow = "#4fd4ff"; a.blur = 26;
  D::text(c, "STARLANE", 0, -30, 92, "#e8f6ff", Align::Center, a);
  D::TextOpt b; b.weight = 700; b.logo = true; b.spacing = 26;
  D::text(c, "COMMAND", 0, 46, 40, D::OWNER[0], Align::Center, b);
  D::line(c, -330, 12, -150, 12, D::rgba(D::OWNER[0], 0.7), 2);
  D::line(c, 150, 12, 330, 12, D::rgba(D::OWNER[0], 0.7), 2);
  c.restore();
}
static Str goalLine(const MapDef& m) {
  const Goal& g = m.goal;
  if (g.type == "ownAll") return "Take every system";
  if (g.type == "collect") return "Deliver " + std::to_string(g.n) + " supply";
  if (g.type == "hold") return "Hold a system for " + std::to_string((int)std::lround(g.time / 60)) + " minutes";
  if (g.type == "raze") return "Raze " + std::to_string(g.sys.size()) + " systems";
  if (g.type == "capture") return "Capture " + std::to_string(g.sys.size()) + " shipyards";
  return "Defeat every enemy";
}
static Arg playArg(std::shared_ptr<MapDef> def, MissionPtr mission, bool sk) { Arg a; a.def = std::move(def); a.mission = std::move(mission); a.skirmish = sk; return a; }

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    double x = W / 2 - 170;
    btns = {
      mk(x, 380, 340, 62, "Campaign", [] { setState("missions"); }, 28),
      mk(x, 454, 340, 54, "Skirmish", [] { setState("skirmish"); }),
      mk(x, 520, 340, 54, "Options", [] { Arg a; a.back = "title"; setState("options", a); }),
      mk(x, 586, 340, 54, "How to play", [] { Arg a; a.back = "title"; setState("help", a); }),
      // native build: a way to leave the program
      mk(x, 652, 340, 46, "Quit", [] { Main::quit(); }),
    };
    btns.back().back = true;
    focusFirst(btns);
  }
  void input(double) override { UI::runButtons(btns); }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.5);
    logo(c, 220);
    UI::drawButtons(c, btns);
    D::text(c, "F fullscreen · M mute", W - 24, H - 22, 16, C::faint, Align::Right);
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", 24, H - 22, 13, C::faint, Align::Left);
    UI::pointer(c);
  }
};

/* ================= CAMPAIGN ================= */
struct Missions : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("menu");
    int un = Prog::unlocked();
    btns.clear();
    for (int i = 0; i < (int)MISSIONS.size(); i++) {
      int col = i % 2, row = i / 2;
      Btn b = mk(150 + col * 500, 130 + row * 118, 480, 104, "", [i] { Arg a; a.idx = i; setState("briefing", a); });
      b.custom = true; b.idx = i; b.disabled = i > un; b.focusable = true;
      btns.push_back(b);
    }
    btns.push_back(backBtn("title"));
    focusFirst(btns);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.7);
    heading(c, "CAMPAIGN");
    for (auto& b : btns) {
      if (!b.custom) continue;
      const MapDef& m = *MISSIONS[b.idx];
      bool hov = inR(I::mouse, b);
      double best = Prog::best(m.id);
      Str col = b.disabled ? C::faint : best ? C::ok : C::accent;
      D::chamfer(c, b.x, b.y, b.w, b.h, 14, hov && !b.disabled ? D::rgba(col, 0.14) : Str("rgba(8,16,28,0.88)"), col, hov ? 2.2 : 1.5);
      char num[16];
      std::snprintf(num, sizeof num, "%02d", b.idx + 1);
      D::TextOpt lg; lg.weight = 700; lg.logo = true;
      D::text(c, num, b.x + 24, b.y + b.h / 2, 40, D::rgba(col, 0.8), Align::Left, lg);
      D::TextOpt w7; w7.weight = 700;
      D::text(c, m.name, b.x + 100, b.y + 36, 28, b.disabled ? C::faint : C::text, Align::Left, w7);
      Str sub = b.disabled ? "Locked" : best ? "Complete · best time " + fmtT(best) : goalLine(m);
      D::text(c, sub, b.x + 100, b.y + 70, 18, b.disabled ? C::faint : best ? C::ok : C::dim);
    }
    UI::drawButtons(c, btns);
    UI::pointer(c);
  }
};

/* ================= BRIEFING ================= */
struct Briefing : State {
  Btns btns;
  int idx = 0;
  MissionPtr m;
  std::shared_ptr<MapDef> def;
  std::unique_ptr<G::Sim> prev;
  void enter(const Arg& arg) override {
    idx = arg.idx;
    m = MISSIONS[idx];
    def = buildMission(*m);
    // a preview needs the map in the simulation
    G::Sim* keep = G::s;
    prev = G::start(def);
    G::s = keep;
    def = buildMission(*m);
    btns = {mk(W - 290, H - 84, 260, 60, "Launch", [this] { setState("play", playArg(def, m, false)); }, 28), backBtn("missions")};
    focusFirst(btns);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("missions"); return; }
    UI::runButtons(btns);
  }
  void draw(Canvas& c) override {
    D::background(c, 0);
    // map preview on the left
    c.save(); c.translate(30, 90); c.scale(0.66, 0.66);
    View::Opt o; o.time = Main::clock(); o.labels = true;
    View::drawWorld(c, *prev, o);
    c.restore();
    D::TextOpt a; a.weight = 700; a.spacing = 3;
    D::text(c, "OPERATION " + std::to_string(idx + 1), 40, 50, 18, C::accent, Align::Left, a);
    Str nm = m->name;
    for (auto& ch : nm) ch = (char)std::toupper((unsigned char)ch);
    D::TextOpt b; b.weight = 700; b.logo = true; b.spacing = 3;
    D::text(c, nm, 40, 82, 34, C::text, Align::Left, b);
    D::PanelOpt po; po.title = "BRIEFING";
    D::panel(c, 690, 40, 560, 560, po);
    double y = D::para(c, m->brief, 712, 90, 20, 520, C::text, 1.35);
    y += 110;
    D::TextOpt t2; t2.weight = 700; t2.spacing = 2;
    D::text(c, "OBJECTIVE", 712, y, 16, C::accent, Align::Left, t2);
    D::TextOpt w7; w7.weight = 700;
    D::text(c, goalLine(*m), 712, y + 28, 22, C::gold, Align::Left, w7);
    if (!m->goal.keep.empty()) D::text(c, "Do not lose " + prev->sys[prev->def->keyIdx.at(m->goal.keep)].name, 712, y + 56, 19, C::warn);
    int foes = (def->players ? def->players : 1) - 1;
    D::text(c, foes ? "Opposition: " + std::to_string(foes) + " command" + (foes > 1 ? "s" : "") : Str("No organised opposition"), 712, y + 84, 18, C::dim);
    UI::drawButtons(c, btns);
    UI::pointer(c);
  }
};

/* ================= SKIRMISH ================= */
struct Skirmish : State {
  Btns btns;
  void enter(const Arg&) override { A::playSong("menu"); build(); focusFirst(btns); }
  void build() {
    static const char* SIZES[3] = {"small", "medium", "large"};
    static const char* LEVELS[3] = {"easy", "normal", "hard"};
    SkirmishOpt& o = lastSkirmish;
    Btns B;
    auto row = [&](double y, int which, std::vector<Str> labels) {
      for (int i = 0; i < 3; i++) {
        bool on = which == 0 ? o.players == i + 2 : which == 1 ? o.size == SIZES[i] : o.level == LEVELS[i];
        Btn b = mk(470 + i * 170, y, 160, 52, labels[i], [this, which, i] {
          A::sfx("tap");
          if (which == 0) lastSkirmish.players = i + 2;
          else if (which == 1) lastSkirmish.size = SIZES[i];
          else lastSkirmish.level = LEVELS[i];
          saveSkirmish(); build();
        });
        b.on = on; b.quiet = true;
        B.push_back(b);
      }
    };
    row(170, 0, {"1 rival", "2 rivals", "3 rivals"});
    row(260, 1, {"Small", "Medium", "Large"});
    row(350, 2, {"Easy", "Normal", "Hard"});
    B.push_back(mk(470, 440, 330, 52, "New map", [this] { lastSkirmish.seed = (double)(int)(U::random() * 1e6); saveSkirmish(); build(); }));
    B.push_back(mk(W - 290, H - 84, 260, 60, "Launch", [] { setState("play", playArg(skirmish(lastSkirmish), nullptr, true)); }, 28));
    B.push_back(backBtn("title"));
    btns = B;
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.75);
    heading(c, "SKIRMISH");
    D::TextOpt w7; w7.weight = 700;
    D::text(c, "Opponents", 440, 196, 24, C::text, Align::Right, w7);
    D::text(c, "Sector size", 440, 286, 24, C::text, Align::Right, w7);
    D::text(c, "Difficulty", 440, 376, 24, C::text, Align::Right, w7);
    char b[32];
    std::snprintf(b, sizeof b, "Map %d", (int)lastSkirmish.seed);
    D::text(c, b, 820, 466, 20, C::dim);
    D::para(c, "Every command starts with a shipyard and a small fleet. The last one standing wins. Hard commanders think faster and run a richer economy.", 300, 540, 20, 680, C::dim);
    UI::drawButtons(c, btns);
    UI::pointer(c);
  }
};

/* ================= RESULTS ================= */
struct Results : State {
  Btns btns;
  bool win = false, record = false, unlocked = false;
  G::Sim* s = nullptr;
  MissionPtr mission;
  bool sk = false;
  void enter(const Arg& arg) override {
    s = playSim();
    win = s->over->win; mission = arg.mission; sk = arg.skirmish; record = false; unlocked = false;
    A::playSong("debrief");
    Btns B;
    if (!sk) {
      int idx = 0;
      for (size_t i = 0; i < MISSIONS.size(); i++) if (MISSIONS[i] == mission) idx = (int)i;
      bool hasNext = idx + 1 < (int)MISSIONS.size();
      if (win) {
        record = Prog::setBest(mission->id, s->t);
        if (hasNext) { int was = Prog::unlocked(); Prog::unlock(idx + 1); unlocked = Prog::unlocked() > was; }
      }
      if (win && hasNext) B.push_back(mk(W / 2 - 170, 520, 340, 60, "Next operation", [idx] { Arg a; a.idx = idx + 1; setState("briefing", a); }, 26));
      MissionPtr m = mission;
      B.push_back(mk(W / 2 - 170, win && hasNext ? 592 : 520, 340, 54, win ? "Play again" : "Try again", [m] { setState("play", playArg(buildMission(*m), m, false)); }));
      Btn cb = mk(30, H - 76, 200, 52, "Campaign", [] { setState("missions"); }); cb.back = true; B.push_back(cb);
    } else {
      B.push_back(mk(W / 2 - 170, 520, 340, 60, "Play again", [] { setState("play", playArg(skirmish(lastSkirmish), nullptr, true)); }, 26));
      B.push_back(mk(W / 2 - 170, 592, 340, 54, "New map", [] { lastSkirmish.seed = (double)(int)(U::random() * 1e6); saveSkirmish(); setState("skirmish"); }));
      Btn tb = mk(30, H - 76, 200, 52, "Title", [] { setState("title"); }); tb.back = true; B.push_back(tb);
    }
    btns = B;
    if (unlocked) Main::later(0.6f, [] { A::sfx("capture"); });
    focusFirst(btns);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState(sk ? "title" : "missions"); return; }
    UI::runButtons(btns);
  }
  void draw(Canvas& c) override {
    D::background(c, 0);
    const G::Stats& st = s->stats;
    D::TextOpt h; h.weight = 700; h.logo = true; h.glow = win ? C::ok : C::warn; h.blur = 16;
    D::text(c, win ? "OPERATION COMPLETE" : "OPERATION FAILED", W / 2, 90, 44, win ? C::ok : C::warn, Align::Center, h);
    D::text(c, s->def->name + " · " + s->over->why, W / 2, 140, 22, C::text, Align::Center);
    D::PanelOpt po; po.title = "AFTER-ACTION REPORT";
    D::panel(c, W / 2 - 320, 180, 640, 300, po);
    auto num = [](double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return Str(b); };
    std::vector<std::pair<Str, Str>> rows = {
      {"Time", fmtT(s->over->t) + (record ? "   new best" : "")},
      {"Ships built", num(st.built)}, {"Ships lost", num(st.lost)}, {"Enemy ships destroyed", num(st.killed)},
      {"Systems captured", num(st.captured)}, {"Systems razed", num(st.razed)}, {"Supply delivered", num(st.delivered)},
    };
    D::TextOpt w7; w7.weight = 700;
    for (size_t i = 0; i < rows.size(); i++) {
      D::text(c, rows[i].first, W / 2 - 290, 238 + i * 34, 21, C::dim);
      D::text(c, rows[i].second, W / 2 + 290, 238 + i * 34, 21, i == 0 && record ? C::gold : C::text, Align::Right, w7);
    }
    if (unlocked) D::text(c, "Next operation unlocked", W / 2, 500, 20, C::gold, Align::Center, w7);
    UI::drawButtons(c, btns);
    UI::pointer(c);
  }
};

/* ================= OPTIONS ================= */
static bool optionsFromPlay = false, helpFromPlay = false;
struct Options : State {
  Btns btns;
  Str back = "title", dragId;
  bool confirm = false;
  void enter(const Arg& arg) override {
    back = arg.back.empty() ? "title" : arg.back;
    optionsFromPlay = back == "play";
    build();
    focusFirst(btns);
  }
  void build() {
    Btn mu = mk(440, 150, 400, 40, "", nullptr); mu.custom = true; mu.id = "music"; mu.focusable = true;
    Btn sx = mk(440, 230, 400, 40, "", nullptr); sx.custom = true; sx.id = "sfx"; sx.focusable = true;
    btns = {
      mu, sx,
      mk(440, 290, 400, 52, Str("Voice announcements: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }),
      mk(440, 354, 400, 52, Str("Keep screen awake: ") + (Main::keepAwake ? "on" : "off"), [this] { Main::keepAwake = !Main::keepAwake; Store::setBool("keepAwake", Main::keepAwake); build(); }),
      mk(440, 418, 400, 52, "Fullscreen", [] { Main::toggleFullscreen(); }),
    };
    Btn rs = mk(440, 482, 400, 52, confirm ? "Really reset the campaign?" : "Reset campaign progress", [this] {
      if (confirm) { Store::set("unlocked", 0.0); for (auto& m : MISSIONS) Store::set("best-" + m->id, 0.0); confirm = false; }
      else confirm = true;
      build();
    });
    rs.color = C::warn;
    btns.push_back(rs);
    Btn bk = mk(30, H - 76, 170, 52, "Back", [this] { leave(); }); bk.back = true;
    btns.push_back(bk);
  }
  void leave() {
    confirm = false;
    optionsFromPlay = false;
    if (back == "play") { setState("play"); } else setState(back);
  }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    auto& m = I::mouse;
    bool onSlider = false;
    for (auto& b : btns) {
      if (!b.custom) continue;
      bool hov = inR(m, b);
      double val = b.id == "music" ? A::musicVol : A::sfxVol;
      auto set = [&](double v) {
        v = U::clamp(std::round(v * 20) / 20, 0, 1);
        if (std::fabs(v - val) < 0.01) return;  // nothing new: neither sound nor saving
        val = v;
        if (b.id == "music") A::setMusicVol((float)v); else { A::setSfxVol((float)v); A::sfx("tap"); }
      };
      if (hov && (I::hit("left") || I::hit("right"))) { set(val + (I::hit("right") ? 0.05 : -0.05)); onSlider = true; }
      if (m.clicked && hov) dragId = b.id;
      if (dragId == b.id && m.down) set((m.x - b.x) / b.w);
    }
    if (!m.down) dragId.clear();
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    // the browser moves the focus twice per key press here (once over the buttons, once over buttons and sliders), so
    // that every other entry is skipped; here it moves once over all of them
    // (not when left or right has just moved a slider)
    if (!onSlider) UI::navigate(btns);
    auto& mm = I::mouse;
    if (mm.clicked) for (auto& b : plain) if (inR(mm, b)) { if (b.disabled) A::sfx("deny"); else { A::sfx(b.back ? "menuBack" : "menuOk"); if (b.act) b.act(); } return; }
  }
  void update(double dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.8);
    heading(c, "OPTIONS");
    for (auto& b : btns) if (b.custom) D::slider(c, b.x, b.y + 10, b.w, b.id == "music" ? A::musicVol : A::sfxVol, b.id == "music" ? "Music" : "Sound effects", inR(I::mouse, b));
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    UI::drawButtons(c, plain);
    UI::pointer(c);
  }
};

/* ================= HELP ================= */
struct Page { const char* title; const char* text; const char* demo; };
static const Page PAGES[] = {
  {"The sector", "Systems are linked by starlanes. Fleets and supply only travel along lanes.\n\nShipyards build ships. Mining colonies send supply to the nearest shipyard you can reach through your own systems. Repair docks mend your ships. Outposts are stepping stones.\n\nEvery system has a garrison – the ring inside its border. It recovers while no enemy is in orbit.", "sys"},
  {"Three kinds of fleets", "Battle fleets (stripe at the tip) destroy other fleets.\n\nSiege fleets (stripe across the middle) break shields and battle stations, and can raze a system for good.\n\nInvasion fleets (stripe at the base) fight the garrison. When it is gone and no defences or enemy ships are left, they land and the system is yours.", "fleet"},
  {"Orders", "Drag from a system with your fleets to any other system – the route is shown before you let go. Or select a system, press Send and pick the target. Right click sends the selection too.\n\nClick a fleet type in the panel to leave it behind. ½ sends half of each fleet.\n\nOrders are final: a fleet only stops where it was sent – or where enemy ships or a station block the lane.", "order"},
  {"Supply and defences", "Your supply sits at the top of the panel. Each shipyard builds the fleet type you choose as long as supply lasts, and adds a little supply on its own.\n\nShields absorb fire and recharge. Battle stations shoot at enemy fleets and stop fleets from passing.\n\nEnemy fleets in a system seize every convoy that passes through it.", "def"},
  // the browser version names touch here; the native build has none, and names the keys it adds
  {"Controls", "Mouse: click to select, drag to send, right click sends the selection.\nKeyboard: Space pause, + and − change speed, S send, H half, Tab next fleet, arrows move between systems and to the panel, Enter selects, Esc menu, F fullscreen, M mute.\nGamepad: stick moves the cursor, A selects, X sends, Y next fleet, LB and RB change speed, LT or RT half, Back pauses, Start opens the menu.", nullptr},
};
static const int NPAGES = 5;
static void drawHelpDemo(Canvas& c, const Str& kind, double x, double y, double t) {
  Str col = D::OWNER[0], red = D::OWNER[1];
  D::TextOpt w7; w7.weight = 700;
  if (kind == "sys") {
    const char* items[4][2] = {{"ind", "Shipyard"}, {"res", "Mining colony"}, {"rep", "Repair dock"}, {"out", "Outpost"}};
    for (int i = 0; i < 4; i++) {
      double yy = y - 150 + i * 90, r = View::RAD.at(items[i][0]);
      D::circle(c, x, yy, r, "rgba(6,14,26,0.95)", col, 3);
      D::sysIcon(c, items[i][0], x, yy, r, col);
      D::arc(c, x, yy, r + 4, -U::PI / 2, -U::PI / 2 + U::TAU * 0.7, D::rgba(col, 0.75), 2);
      D::text(c, items[i][1], x + 50, yy, 22, C::text, Align::Left, w7);
    }
  } else if (kind == "fleet") {
    const char* items[3][2] = {{"B", "Battle"}, {"S", "Siege"}, {"I", "Invasion"}};
    for (int i = 0; i < 3; i++) {
      double yy = y - 110 + i * 100;
      D::FleetOpt fo; fo.lw = 3;
      D::fleet(c, x, yy, 26, -U::PI / 2, items[i][0][0], col, fo);
      D::TextOpt t; t.weight = 700;
      D::text(c, items[i][1], x + 50, yy, 24, C::text, Align::Left, t);
    }
  } else if (kind == "order") {
    double ax = x - 110, ay = y + 60, bx = x + 120, by = y - 80;
    D::line(c, ax, ay, bx, by, C::lane, 2);
    c.save(); c.lineDash({8, 6}); c.lineDashOffset(-t * 30); D::line(c, ax, ay, bx, by, col, 3); c.restore();
    D::circle(c, ax, ay, 22, "rgba(6,14,26,0.95)", col, 3); D::sysIcon(c, "ind", ax, ay, 22, col);
    D::circle(c, bx, by, 15, "rgba(6,14,26,0.95)", C::neutral, 2); D::sysIcon(c, "out", bx, by, 15, "#b8c4d2");
    double k = std::fmod(t * 0.35, 1);
    D::fleet(c, ax + (bx - ax) * k, ay + (by - ay) * k, 10, std::atan2(by - ay, bx - ax), 'I', col);
  } else if (kind == "def") {
    D::circle(c, x, y, 22, "rgba(6,14,26,0.95)", col, 3); D::sysIcon(c, "ind", x, y, 22, col);
    c.save(); c.lineDash({10, 6}); c.lineDashOffset(t * 20); D::circle(c, x, y, 30, nullptr, "rgba(159,232,255,0.8)", 2); c.restore();
    double a = t * 0.9;
    D::circle(c, x + std::cos(a) * 31, y + std::sin(a) * 31, 4.5, "#081322", col, 2);
    D::fleet(c, x + 110, y - 40, 10, U::PI, 'B', red);
    if (std::sin(t * 9) > 0) D::line(c, x + std::cos(a) * 31, y + std::sin(a) * 31, x + 110, y - 40, col, 1.5);
    D::text(c, "Shield", x - 120, y - 60, 20, "#9fe8ff", Align::Left, w7);
    D::text(c, "Station", x - 120, y + 70, 20, col, Align::Left, w7);
  }
}
struct Help : State {
  Btns btns;
  int page = 0;
  Str back = "title";
  double t = 0;
  void enter(const Arg& arg) override { back = arg.back.empty() ? "title" : arg.back; helpFromPlay = back == "play"; page = 0; build(); focusFirst(btns); }
  void build() {
    Btn prev = mk(W / 2 - 230, H - 90, 200, 54, "Previous", [this] { page--; build(); }); prev.disabled = page == 0;
    btns = {prev, mk(W / 2 + 30, H - 90, 200, 54, page == NPAGES - 1 ? "Done" : "Next", [this] { if (page < NPAGES - 1) { page++; build(); } else leave(); })};
    Btn bk = mk(30, H - 90, 170, 54, "Back", [this] { leave(); }); bk.back = true;
    btns.push_back(bk);
  }
  void leave() { helpFromPlay = false; if (back == "play") setState("play"); else setState(back); }
  void input(double) override {
    if (I::hit("back")) { A::sfx("menuBack"); leave(); return; }
    if (I::hit("right") && page < NPAGES - 1 && I::lastDevice == "keyboard") { page++; build(); return; }
    UI::runButtons(btns);
  }
  void update(double dt) override { t += dt; }
  void draw(Canvas& c) override {
    D::background(c, t);
    heading(c, "HOW TO PLAY");
    const Page& p = PAGES[page];
    D::PanelOpt po;
    Str tt = p.title;
    for (auto& ch : tt) ch = (char)std::toupper((unsigned char)ch);
    po.title = std::to_string(page + 1) + " / " + std::to_string(NPAGES) + "   " + tt;
    D::panel(c, 120, 120, 1040, 470, po);
    D::para(c, p.text, 150, 180, 22, p.demo ? 560 : 960, C::text, 1.35);
    if (p.demo) drawHelpDemo(c, p.demo, 900, 360, t);
    UI::drawButtons(c, btns);
    UI::pointer(c);
  }
};

bool UI::paused() {
  if (Main::state == "play") return playPaused();
  if (Main::state == "options") return optionsFromPlay;
  if (Main::state == "help") return helpFromPlay;
  return false;
}

void UI::init() {
  initMissions();
  lastSkirmish.players = (int)U::clamp(Store::getNum("skirmish.players", 2), 2, 4);
  lastSkirmish.size = Store::getStr("skirmish.size", "medium");
  lastSkirmish.level = Store::getStr("skirmish.level", "normal");
  lastSkirmish.seed = Store::getNum("skirmish.seed", 1);
  registerState("title", new Title());
  registerState("missions", new Missions());
  registerState("briefing", new Briefing());
  registerState("skirmish", new Skirmish());
  registerState("results", new Results());
  registerState("options", new Options());
  registerState("help", new Help());
  registerState("play", makePlay());
}
}  // namespace SL
