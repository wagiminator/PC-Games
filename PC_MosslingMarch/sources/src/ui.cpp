// MOSSLING MARCH (native): screens (js/ui.js) – title, level choice, level intro, results, options, help. The native
// build has no start picture and a Quit button in the main menu.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace ML {
namespace I = Input;
using Btns = std::vector<Btn>;
State* makePlay();
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static void setState(const Str& name, const Arg& a = {}) { ::Main::setState(name, a); }
static Arg idxArg(int i) { Arg a; a.idx = i; return a; }
static Arg ratingArg(int r) { Arg a; a.rating = r; return a; }
static Arg backArg(const Str& b) { Arg a; a.back = b; return a; }
static Btn mk(float x, float y, float w, float h, const Str& label, std::function<void()> act, const char* color = nullptr, const char* dark = nullptr, float size = 0) {
  Btn b; b.x = x; b.y = y; b.w = w; b.h = h; b.label = label; b.act = std::move(act); b.color = color; b.dark = dark; b.size = size; return b;
}
struct Rating { const char* name; const char* theme; };
static const Rating RATINGS[4] = {{"Sprout", "meadow"}, {"Sapling", "forest"}, {"Timber", "caves"}, {"Ancient", "frost"}};
static const int PER = 5;

/* ---------- progress ---------- */
namespace Prog {
static int unlocked() { return (int)Store::getNum("unlocked", 0); }
static void unlock(int i) { if (i > unlocked()) Store::set("unlocked", (double)std::min((int)LEVELS.size() - 1, i)); }
static int best(int i) { return (int)Store::getNum("best-" + std::to_string(i), -1); }
static bool setBest(int i, int pct) { if (pct > best(i)) { Store::set("best-" + std::to_string(i), (double)pct); return true; } return false; }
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
std::optional<Btn> UI::runButtons(const Btns& btns) {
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
void UI::drawButtons(Canvas& c, const Btns& btns) {
  for (auto& b : btns)
    if (!b.custom) { D::BtnOpt o; o.disabled = b.disabled; o.on = b.on; o.color = b.color; o.dark = b.dark; o.size = b.size; D::button(c, b, inR(I::mouse, b), o); }
}
static void focusFirst(const Btns& btns) {
  if (I::lastDevice == "mouse" || btns.empty()) return;
  const Btn* b = &btns[0];
  for (auto& x : btns) if (!x.disabled) { b = &x; break; }
  I::mouse.x = b->x + b->w / 2; I::mouse.y = b->y + b->h / 2;
}
static void pointer(Canvas& c) { if (I::lastDevice != "mouse") D::hand(c, I::mouse.x, I::mouse.y); }
static Btn backBtn(const Str& to, Arg arg = {}) { Btn b = mk(24, H - 80, 170, 58, "Back", [to, arg] { setState(to, arg); }, "#c0703a", "#8a4a22"); b.back = true; return b; }
static void heading(Canvas& c, const Str& s, float y = 64, float size = 52) { D::text(c, s, W / 2, y, size, C::cream, Align::Center, D::w(700, 10)); }

/* ---------- a meadow with wandering mosslings behind the menus ---------- */
// The browser runs this demo through the same simulation object as the game (G.s); here it has one of its own, so
// that opening the options from the pause menu cannot replace the level being played with the demo.
static Level demoLevel() {
  Level L;
  L.name = "demo"; L.theme = "meadow"; L.w = 440; L.count = 40; L.need = 0; L.rate = 70; L.time = 9999; L.seed = 5;
  L.ex = 60; L.ey = 60; L.xx = -100; L.xy = 0;
  auto op = [](const char* k, std::vector<float> a) { T::Op o; o.k = k; o.a = std::move(a); return o; };
  L.ops = {op("hill", {0, 439, 150, 6, 0}), op("ell", {330, 152, 40, 22}), op("rect", {0, 40, 6, 140}), op("rect", {434, 40, 6, 140})};
  return L;
}
static Level DEMO;
static struct { std::shared_ptr<G::Sim> s; float t = 0, acc = 0; } demo;
// The browser moves the demo in its draw call by 1/60 s; here it moves with the simulation steps.
void UI::demoUpdate(float dt) {
  if (!demo.s || demo.t > 70) {
    if (DEMO.ops.empty()) DEMO = demoLevel();
    demo.s = G::start(DEMO);
    demo.t = 0;
    for (auto& k : G::SKILLS) demo.s->skills[k] = 99;
  }
  demo.t += dt; demo.acc += dt;
  static const Strs JOBS = {"build", "build", "bash", "dig", "mine", "climb", "float"};
  while (demo.acc >= G::TICK) {
    demo.acc -= G::TICK;
    G::update(*demo.s);
    // now and then a mossling picks up a job
    if (U::random() < 0.012f) {
      std::vector<G::Moss*> walkers;
      for (auto& m : demo.s->ms) if (m->st == "walk") walkers.push_back(m.get());
      if (!walkers.empty()) { G::Moss* m = U::pick(walkers); G::assign(*demo.s, m, U::pick(JOBS)); }
    }
  }
}
void UI::backdrop(Canvas& c, float dark) {
  if (!demo.s) demoUpdate(0);
  c.save(); c.scale(1, H / 540.0);
  View::drawWorld(c, *demo.s, 0, demo.t);
  c.restore();
  c.fillStyle(rgba(30, 16, 6, dark)); c.fillRect(0, 0, W, H);
}
static void logo(Canvas& c, float y) {
  float t = (float)::Main::clock();
  const char* word = "MOSSLING";
  float x = W / 2 - 300;
  for (int i = 0; i < 8; i++) {
    float yy = y + std::sin(t * 3 + i * 0.6f) * 6;
    D::text(c, Str(1, word[i]), x + i * 75, yy, 104, i % 2 ? "#ffb24a" : "#ff9a3a", Align::Center, D::w(700, 16, "#3a2210"));
  }
  D::text(c, "MARCH", W / 2, y + 92, 72, C::leafL, Align::Center, D::w(700, 14, "#2a4a14"));
}

/* ================= TITLE ================= */
struct Title : State {
  Btns btns;
  void enter(const Arg&) override {
    A::playSong("title");
    float x = W / 2 - 170;
    btns.clear();
    btns.push_back(mk(x, 360, 340, 70, "Play", [] { setState("levels", ratingArg(Prog::unlocked() / PER)); }, nullptr, nullptr, 36));
    btns.push_back(mk(x, 444, 340, 60, "Options", [] { setState("options", backArg("title")); }));
    btns.push_back(mk(x, 518, 340, 60, "How to play", [] { setState("help", backArg("title")); }, "#c0703a", "#8a4a22"));
    // the native version has a Quit button
    btns.push_back(mk(x, 592, 340, 60, "Quit", [] { ::Main::quit(); }, "#8a8070", "#6a6050"));
    focusFirst(btns);
  }
  void input(float) override { UI::runButtons(btns); }
  void update(float dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.2f);
    logo(c, 150);
    UI::drawButtons(c, btns);
    D::text(c, "F fullscreen · M mute", W - 20, H - 20, 18, C::cream, Align::Right, D::w(600, 4));
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", 20, H - 20, 14, C::cream, Align::Left, D::w(600, 4));
    pointer(c);
  }
};

/* ================= LEVEL CHOICE ================= */
struct Levels : State {
  Btns btns;
  int rating = 0;
  void enter(const Arg& a) override {
    A::playSong("select");
    rating = std::max(0, std::min(3, a.rating >= 0 ? a.rating : rating));
    build();
    Btns lv;
    for (auto& b : btns) if (b.lvl >= 0) lv.push_back(b);
    focusFirst(lv);
  }
  void build() {
    int un = Prog::unlocked();
    btns.clear();
    for (int i = 0; i < 4; i++) { Btn b = mk(160.f + i * 245, 120, 225, 56, RATINGS[i].name, [this, i] { rating = i; build(); }); b.on = i == rating; btns.push_back(b); }
    for (int k = 0; k < PER; k++) {
      int idx = rating * PER + k;
      if (idx >= (int)LEVELS.size()) break;
      Btn b = mk(200, 200.f + k * 84, 880, 72, "", [idx] { setState("intro", idxArg(idx)); });
      b.custom = true; b.lvl = idx; b.disabled = idx > un; b.focusable = true;
      btns.push_back(b);
    }
    btns.push_back(backBtn("title"));
  }
  void input(float) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("title"); return; }
    UI::runButtons(btns);
  }
  void update(float dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.55f);
    heading(c, "Choose a level");
    for (auto& b : btns) {
      if (!b.custom) continue;
      const Level& lv = LEVELS[b.lvl];
      bool hov = inR(I::mouse, b);
      int best = Prog::best(b.lvl);
      D::rr(c, b.x, b.y, b.w, b.h, 14, b.disabled ? "rgba(60,40,24,0.85)" : hov ? "#9a6a3e" : C::wood, hov && !b.disabled ? C::gold : C::ink, 3);
      D::text(c, std::to_string(b.lvl + 1), b.x + 44, b.y + b.h / 2, 34, b.disabled ? C::faint : C::gold, Align::Center, D::w(700, 6));
      D::text(c, b.disabled ? "Locked" : lv.name, b.x + 90, b.y + b.h / 2, 30, b.disabled ? C::faint : C::cream, Align::Left, D::w(700, 6));
      if (!b.disabled) {
        int pct = (int)std::lround(lv.need * 100.0 / lv.count);
        Str s = best >= 0 ? "best " + std::to_string(best) + "% · need " + std::to_string(pct) + "%" : "need " + std::to_string(pct) + "%";
        D::text(c, s, b.x + b.w - 24, b.y + b.h / 2, 22, best >= pct ? C::leafL : C::dim, Align::Right, D::w(600, 5));
      }
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= LEVEL INTRO ================= */
struct Intro : State {
  Btns btns;
  int idx = 0;
  std::shared_ptr<G::Sim> prev;
  void enter(const Arg& a) override {
    idx = a.idx;
    prev = G::start(LEVELS[idx]);
    A::playSong("select");
    btns.clear();
    btns.push_back(mk(W - 300, H - 86, 270, 66, "Let's go", [this] { setState("play", idxArg(idx)); }, nullptr, nullptr, 32));
    btns.push_back(backBtn("levels", ratingArg(idx / PER)));
    focusFirst(btns);
  }
  void input(float) override {
    if (I::hit("back")) { A::sfx("menuBack"); setState("levels", ratingArg(idx / PER)); return; }
    if (I::hit("pause")) { setState("play", idxArg(idx)); return; }
    UI::runButtons(btns);
  }
  void draw(Canvas& c) override {
    const Level& lv = LEVELS[idx];
    c.fillStyle("#2a180a"); c.fillRect(0, 0, W, H);
    // the whole level as a picture
    float sc = std::min(1180.f / lv.w, 2.f);
    float pw = lv.w * sc, ph = T::H * sc, px = (W - pw) / 2;
    c.save(); c.clipRect(px, 24, pw, ph);
    c.translate(px, 24); c.scale(sc / 3, sc / 3);
    View::Opt o; o.whole = true;
    View::drawWorld(c, *prev, 0, (float)::Main::clock(), o);
    c.restore();
    D::rr(c, px - 3, 21, pw + 6, ph + 6, 6, nullptr, C::ink, 4);
    float y0 = 24 + ph + 30;
    D::text(c, "Level " + std::to_string(idx + 1) + " · " + RATINGS[idx / PER].name, W / 2, y0, 24, C::dim, Align::Center, D::w(600, 5));
    D::text(c, lv.name, W / 2, y0 + 44, 50, C::cream, Align::Center, D::w(700, 9));
    int pct = (int)std::lround(lv.need * 100.0 / lv.count);
    char buf[160];
    std::snprintf(buf, sizeof buf, "%d mosslings · bring home %d%% · release rate %d · time %d:%02d", lv.count, pct, lv.rate, lv.time / 60, lv.time % 60);
    D::text(c, buf, W / 2, y0 + 96, 26, C::cream, Align::Center, D::w(600, 5));
    // skills on offer
    Strs list;
    for (auto& k : G::SKILLS) { auto it = lv.skills.find(k); if (it != lv.skills.end() && it->second) list.push_back(k); }
    float x = W / 2 - list.size() * 120 / 2.f + 60;
    for (auto& k : list) { D::text(c, SKILL_NAME.at(k) + " " + std::to_string(lv.skills.at(k)), x, y0 + 140, 22, C::gold, Align::Center, D::w(700, 5)); x += 120; }
    if (!lv.tip.empty() && idx < 10) D::text(c, lv.tip, W / 2, y0 + 180, 20, C::dim, Align::Center, D::w(500, 4));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= RESULTS ================= */
struct Results : State {
  Btns btns;
  int idx = 0, pct = 0, needPct = 0;
  bool win = false, record = false, unlockedNew = false, gaveUp = false;
  Str levelName;
  void enter(const Arg& a) override {
    G::Sim& s = *G::cur;
    const Level& lv = *s.lv;
    idx = a.idx; levelName = lv.name; gaveUp = s.res.gaveUp;
    pct = s.saved * 100 / lv.count; needPct = (int)std::lround(lv.need * 100.0 / lv.count);
    win = s.saved >= lv.need && !gaveUp;
    record = Prog::setBest(idx, pct);
    unlockedNew = false;
    A::SayOpt o;
    if (win) {
      int was = Prog::unlocked();
      Prog::unlock(idx + 1);
      unlockedNew = Prog::unlocked() > was;
      A::jingle("win");
      o.pitch = 1.3f; A::say(pct == 100 ? "Everyone made it!" : "Well done!", o);
    } else { A::jingle("fail"); o.pitch = 1.2f; A::say("Let's try that again", o); }
    ::Main::later(2.6f, [] { if (::Main::state == "results") A::playSong("results"); });
    bool last = idx + 1 >= (int)LEVELS.size();
    btns.clear();
    int i = idx;
    if (win && !last) btns.push_back(mk(W / 2 - 170, 450, 340, 66, "Next level", [i] { setState("intro", idxArg(i + 1)); }, nullptr, nullptr, 32));
    btns.push_back(mk(W / 2 - 170, win && !last ? 530.f : 450.f, 340, 60, "Try again", [i] { setState("intro", idxArg(i)); }, win ? "#c0703a" : C::leaf, win ? "#8a4a22" : C::leafD));
    btns.push_back(backBtn("levels", ratingArg(idx / PER)));
    focusFirst(btns);
  }
  void input(float) override { UI::runButtons(btns); }
  void update(float dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.5f);
    D::board(c, W / 2 - 330, 70, 660, 350);
    D::text(c, win ? (pct == 100 ? "Everyone made it!" : "Well done!") : gaveUp ? "You gave up" : "Not quite…", W / 2, 120, 46, win ? C::gold : C::cream, Align::Center, D::w(700, 9));
    D::text(c, levelName, W / 2, 172, 26, C::dim, Align::Center, D::w(600, 5));
    D::text(c, "You brought home " + std::to_string(pct) + "%", W / 2, 238, 34, C::cream, Align::Center, D::w(700, 7));
    D::text(c, "You needed " + std::to_string(needPct) + "%", W / 2, 284, 28, C::dim, Align::Center, D::w(600, 6));
    if (record && pct > 0) D::text(c, "New best for this level", W / 2, 336, 24, C::leafL, Align::Center, D::w(700, 5));
    if (unlockedNew) D::text(c, "Next level unlocked", W / 2, 376, 24, C::gold, Align::Center, D::w(700, 5));
    if (win && idx + 1 >= (int)LEVELS.size()) D::text(c, "You have finished every level!", W / 2, 376, 26, C::gold, Align::Center, D::w(700, 5));
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

/* ================= OPTIONS ================= */
static bool optionsFromPlay = false, helpFromPlay = false;
bool UI::fromPlay() { return (::Main::state == "options" && optionsFromPlay) || (::Main::state == "help" && helpFromPlay); }
struct Options : State {
  Btns btns;
  Str back = "title", drag;
  bool confirm = false;
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; optionsFromPlay = back == "play"; build(); focusFirst(btns); }
  void build() {
    btns.clear();
    Btn m = mk(420, 160, 440, 40, "", nullptr); m.custom = true; m.id = "music"; m.focusable = true; btns.push_back(m);
    Btn s = mk(420, 250, 440, 40, "", nullptr); s.custom = true; s.id = "sfx"; s.focusable = true; btns.push_back(s);
    btns.push_back(mk(420, 310, 440, 58, Str("Voices: ") + (A::voiceOn ? "on" : "off"), [this] { A::setVoice(!A::voiceOn); build(); }));
    btns.push_back(mk(420, 380, 440, 58, Str("Keep screen awake: ") + (::Main::keepAwake ? "on" : "off"), [this] {
      ::Main::keepAwake = !::Main::keepAwake; Store::setBool("keepAwake", ::Main::keepAwake); build();
    }));
    btns.push_back(mk(420, 450, 440, 58, "Fullscreen", [] { ::Main::toggleFullscreen(); }));
    btns.push_back(mk(420, 520, 440, 58, confirm ? "Really reset progress?" : "Reset progress", [this] {
      if (confirm) { Store::set("unlocked", 0.0); for (size_t i = 0; i < LEVELS.size(); i++) Store::set("best-" + std::to_string(i), -1.0); confirm = false; }
      else confirm = true;
      build();
    }, C::red, "#a83a22"));
    Btn b = mk(24, H - 80, 170, 58, "Back", [this] { leave(); }, "#c0703a", "#8a4a22"); b.back = true; btns.push_back(b);
  }
  void leave() {
    confirm = false;
    if (back == "play") { setState("play"); UI::reopenMenu(); }
    else setState(back);
  }
  void input(float) override {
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
        if (b.id == "music") A::setMusicVol(v); else { A::setSfxVol(v); A::sfx("pop"); }
      };
      if (hov && (I::hit("left") || I::hit("right"))) { set(val + (I::hit("right") ? 0.05f : -0.05f)); onSlider = true; }
      if (m.clicked && hov) drag = b.id;
      if (drag == b.id && m.down) set((m.x - b.x) / b.w);
    }
    if (!m.down) drag.clear();
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    UI::runButtons(plain);
    if (::Main::state == "options" && !onSlider) navigate(btns);  // (not when left or right has just moved a slider)
  }
  void update(float dt) override { UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6f);
    heading(c, "Options");
    for (auto& b : btns) if (b.custom) D::slider(c, b.x, b.y + 10, b.w, b.id == "music" ? A::musicVol : A::sfxVol, b.id == "music" ? "Music" : "Sound effects", inR(I::mouse, b));
    Btns plain;
    for (auto& b : btns) if (!b.custom) plain.push_back(b);
    UI::drawButtons(c, plain);
    pointer(c);
  }
};

/* ================= HELP ================= */
struct Page { const char* title; const char* text; std::vector<std::pair<const char*, int>> poses; };
static const Page PAGES[4] = {
  {"Bring them home",
   "Mosslings drop out of the hollow log and walk straight on – over cliffs, into water, into trouble. They turn around at walls.\n\nGive them jobs so that "
   "enough of them reach the round door. Each level tells you how many you need and which jobs you have.\n\nA fall from great height is fatal, unless the "
   "mossling is a floater.",
   {{"walk", 0}, {"fall", 0}, {"exit", 1}}},
  {"Jobs for life",
   "Climber – scales any wall it walks into.\nFloater – opens a leaf and glides down safely.\nBomber – counts down from five and blasts a hole.\nBlocker – "
   "stands still and turns everyone else around.\n\nClimber and floater stay with a mossling for good, and a mossling can be both.",
   {{"climb", 1}, {"float", 0}, {"block", 0}}},
  {"Jobs with tools",
   "Builder – lays a bridge of twelve bricks, rising like a stairway.\nBasher – tunnels straight ahead.\nMiner – digs diagonally down.\nDigger – digs "
   "straight down.\n\nNobody gets through steel. Stone with arrows only gives way in the direction of the arrows.",
   {{"build", 0}, {"bash", 1}, {"mine", 1}, {"dig", 1}}},
  {"Controls",
   "Pick a job at the bottom (or keys 1–8, Q and E), then click a mossling.\nThe release rate buttons send them out faster. Pause with Space, fast forward "
   "with X. The bomb button blows up everyone – click it twice.\nScroll with the screen edges, A and D, the arrow keys or the map.\nGamepad: stick moves the "
   "cursor, A gives the job, LB/RB change it, LT/RT the rate, X fast, Y pause, D-pad or right stick scroll.",
   {}},
};
struct Help : State {
  Btns btns;
  int page = 0;
  float t = 0;
  Str back = "title";
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; helpFromPlay = back == "play"; page = 0; build(); focusFirst(btns); }
  void build() {
    btns.clear();
    Btn p = mk(W / 2 - 230, H - 92, 200, 60, "Previous", [this] { page--; build(); }); p.disabled = page == 0; btns.push_back(p);
    btns.push_back(mk(W / 2 + 30, H - 92, 200, 60, page == 3 ? "Done" : "Next", [this] { if (page < 3) { page++; build(); } else leave(); }));
    Btn b = mk(24, H - 92, 170, 60, "Back", [this] { leave(); }, "#c0703a", "#8a4a22"); b.back = true; btns.push_back(b);
  }
  void leave() { if (back == "play") { setState("play"); UI::reopenMenu(); } else setState(back); }
  void input(float) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } UI::runButtons(btns); }
  void update(float dt) override { t += dt; UI::demoUpdate(dt); }
  void draw(Canvas& c) override {
    UI::backdrop(c, 0.6f);
    const Page& p = PAGES[page];
    D::board(c, 110, 40, 1060, 560, Str(p.title) + "  (" + std::to_string(page + 1) + "/4)");
    D::para(c, p.text, 150, 100, 25, p.poses.empty() ? 980 : 660, C::cream, 1.35f, 600);
    if (!p.poses.empty()) {
      c.save(); c.smoothing(true);
      for (size_t i = 0; i < p.poses.size(); i++) {
        const Img& im = S::frame(p.poses[i].first, p.poses[i].second + (int)std::floor(t * 4), 1);
        float sz = 6, y = 190.f + i * 110;
        c.drawImage(im, 980 - (S::AX + 0.5f) * sz, y - (S::AY + 1) * sz, S::SZ * sz, S::SZ * sz);
      }
      c.restore();
    }
    UI::drawButtons(c, btns);
    pointer(c);
  }
};

void UI::init() {
  registerState("title", new Title());
  registerState("levels", new Levels());
  registerState("intro", new Intro());
  registerState("play", makePlay());
  registerState("results", new Results());
  registerState("options", new Options());
  registerState("help", new Help());
}
}  // namespace ML
