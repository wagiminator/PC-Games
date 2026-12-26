// MOSSLING MARCH (native): the level screen (js/play.js) – scrolling playfield, skill panel, minimap and all input.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace ML {
namespace I = Input;
using View::FH;
using View::SC;
using View::VIEW;
const std::map<Str, Str> SKILL_NAME = {{"climb", "Climber"}, {"float", "Floater"}, {"bomb", "Bomber"}, {"block", "Blocker"}, {"build", "Builder"}, {"bash", "Basher"}, {"mine", "Miner"}, {"dig", "Digger"}};
const std::map<Str, Str> SKILL_LABEL = {{"climb", "CLIMB"}, {"float", "FLOAT"}, {"bomb", "BOMB"}, {"block", "BLOCK"}, {"build", "BUILD"}, {"bash", "BASH"}, {"mine", "MINE"}, {"dig", "DIG"}};
static const std::map<Str, Str> STATE_NAME = {{"walk", "Walker"}, {"fall", "Faller"}, {"float", "Floater"}, {"climb", "Climber"}, {"block", "Blocker"}, {"shrug", "Builder"},
                                             {"build", "Builder"}, {"bash", "Basher"}, {"mine", "Miner"}, {"dig", "Digger"}};
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static bool inR(const Input::Mouse& m, float x, float y, float w, float h) { return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
// randomness in drawing code (bubbles on the lava): a generator of its own, so that drawing does not change the game
static U::Rng drawRng(0x1234567u);
namespace G {
std::shared_ptr<Sim> cur;
}

/* ---------- the world: sky, hills, terrain, hazards, hatch, door, mosslings ---------- */
namespace View {
// the sky of a theme at the resolution of the screen
static std::map<Str, std::unique_ptr<Img>> skyCache;
static double skyK = 1;
static const Img& sky(const Str& themeName, double k) {
  if (k != skyK) { skyCache.clear(); skyK = k; }
  auto it = skyCache.find(themeName);
  if (it != skyCache.end()) return *it->second;
  const T::Theme& th = T::theme(themeName);
  auto im = std::make_unique<Img>();
  im->img.create((int)std::lround(W * k), (int)std::lround(FH * k), BL_FORMAT_PRGB32);
  im->w = W; im->h = FH;
  Canvas g;
  g.begin(im->img, k, 0);
  g.fillStyle(linear(0, 0, 0, FH).stop(0, th.sky[0]).stop(1, th.sky[1]));
  g.fillRect(0, 0, W, FH);
  if (themeName == "caves" || themeName == "forest") {
    // glints in the dark
    U::Rng r(5);
    bool caves = themeName == "caves";
    for (int i = 0; i < (caves ? 90 : 40); i++) {
      float a = r();
      g.fillStyle(caves ? rgba(170, 230, 255, 0.2f + a * 0.5f) : rgba(230, 255, 170, 0.15f + a * 0.3f));
      float x = r() * W, y = r() * FH * 0.8f;
      g.fillRect(x, y, 2, 2);
    }
  } else {
    // soft clouds
    U::Rng r(9);
    for (int i = 0; i < 7; i++) {
      float x = r() * W, y = 40 + r() * 140, s = 30 + r() * 40;
      g.fillStyle(themeName == "frost" ? "rgba(255,255,255,0.7)" : "rgba(255,255,255,0.75)");
      for (int k = 0; k < 4; k++) { g.beginPath(); g.arc(x + k * s * 0.6f, y - (k % 2) * s * 0.3f, s * 0.5f, 0, U::TAU); g.fill(); }
    }
  }
  g.end();
  return *(skyCache[themeName] = std::move(im));
}
static void hills(Canvas& c, const Str& themeName, float cam, float width) {
  const T::Theme& th = T::theme(themeName);
  for (int l = 0; l < 2; l++) {
    float par = l ? 0.5f : 0.25f, base = l ? 400.f : 330.f, amp = l ? 70.f : 100.f;
    c.fillStyle(th.hills[l]);
    c.beginPath(); c.moveTo(0, FH);
    for (float x = 0; x <= width; x += 16) {
      float wx = x + cam * SC * par;
      float y = base - T::vnoise(wx, l * 50.f, 260, 11 + l) * amp - T::vnoise(wx, l * 50.f + 9, 70, 5) * amp * 0.3f;
      c.lineTo(x, y);
    }
    c.lineTo(width, FH); c.closePath(); c.fill();
  }
}
/* ---------- scenery that stands on the ground (only decoration, no collision) ---------- */
static const std::vector<T::Terrain::Decor>& scenery(G::Sim& s) {
  T::Terrain& tt = *s.t;
  if (tt.hasDecor) return tt.decor;
  const Level& lv = *s.lv;
  U::Rng rnd((uint32_t)((lv.seed ? lv.seed : 1) * 31 + 7));
  for (int x = 6; x < tt.w - 6; x += 9 + (int)std::floor(rnd() * 26)) {
    // every ground surface in this column with some free space above it
    if (std::abs(x - lv.xx) < 22 || std::abs(x - lv.ex) < 18) continue;
    int run = 0;
    for (int y = 0; y < tt.h - 2; y++) {
      if (!T::solid(tt, x, y)) { run++; continue; }
      bool ok = run >= 16;
      if (ok) for (auto& h : lv.hazards) if (x >= h.x - 4 && x < h.x + h.w + 4 && y >= h.y - 4) { ok = false; break; }
      run = 0;
      if (ok && rnd() < 0.8f) { float k = rnd(), size = rnd(); tt.decor.push_back({x, y, k, size}); }
    }
  }
  tt.hasDecor = true;
  return tt.decor;
}
// scenery drawn as smooth shapes in cell units (1 cell = 3 pixels)
static void drawProp(Canvas& c, const Str& theme, const T::Terrain::Decor& d, float t) {
  float x = (float)d.x, y = d.y + 0.5f;
  auto blob = [&](float cx, float cy, float rx, float ry, Col col) { c.fillStyle(col.v); c.beginPath(); c.ellipse(x + cx, y + cy, rx, ry, 0, 0, U::TAU); c.fill(); };
  auto poly = [&](std::initializer_list<std::pair<float, float>> pts, const char* col) {
    c.fillStyle(col); c.beginPath();
    int i = 0;
    for (auto& [a, b] : pts) { if (i++) c.lineTo(x + a, y + b); else c.moveTo(x + a, y + b); }
    c.closePath(); c.fill();
  };
  auto stem = [&](float x0, float y0, float x1, float y1, float wd, const char* col) {
    c.strokeStyle(col); c.lineWidth(wd); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(x + x0, y + y0); c.lineTo(x + x1, y + y1); c.stroke();
  };
  if (theme == "meadow") {
    if (d.k < 0.35f) {  // a little tree with a round crown
      float h = 12 + d.size * 8;
      stem(0, 0, 0, -h, 2, "#6a4322");
      blob(0, -h - 1, 7.5f, 6.5f, "#4f9a32"); blob(-2, -h - 3, 5, 4.2f, "#5fb03c"); blob(2.5f, -h - 2.5f, 4, 3.6f, "#7ad04a");
      blob(-3, -h - 4.5f, 1.8f, 1.2f, "rgba(255,255,255,0.25)");
    } else if (d.k < 0.7f) {  // flowers
      static const char* cols[4] = {"#ff7aa0", "#ffd84a", "#ffffff", "#b48aff"};
      for (int i = 0; i < 4; i++) {
        float fx = i * 3 - 4.5f, fh = 3.5f + (i % 2) * 1.2f;
        stem(fx, 0, fx + 0.3f, -fh, 0.6f, "#4a9a2a");
        for (int k = 0; k < 5; k++) { float a = (k / 5.f) * U::TAU + t * 0.4f; blob(fx + 0.3f + std::cos(a) * 0.9f, -fh + std::sin(a) * 0.9f, 0.75f, 0.75f, cols[i]); }
        blob(fx + 0.3f, -fh, 0.55f, 0.55f, "#ffb02a");
      }
    } else {  // a bush with berries
      blob(0, -2.5f, 6.5f, 3.6f, "#4f9a32"); blob(-2.2f, -3.8f, 3.6f, 2.8f, "#6ec04a"); blob(2.4f, -3.4f, 3.2f, 2.5f, "#62b444");
      blob(-2, -3.6f, 0.7f, 0.7f, "#ff5a5a"); blob(2, -2.6f, 0.7f, 0.7f, "#ff5a5a"); blob(0.5f, -4.6f, 0.6f, 0.6f, "#ff5a5a");
    }
  } else if (theme == "forest") {
    if (d.k < 0.4f) {  // a dark pine in three tiers
      float h = 18 + d.size * 10;
      stem(0, 0, 0, -4, 2, "#4a2e16");
      for (int i = 0; i < 3; i++) {
        float yb = -3 - i * (h - 4) / 3.2f, hw = 6.5f - i * 1.6f;
        poly({{-hw, yb}, {0, yb - (h - 4) / 2.2f}, {hw, yb}}, i % 2 ? "#3a7a3a" : "#2c6030");
      }
    } else if (d.k < 0.75f) {  // toadstools
      stem(-2, 0, -2, -4.5f, 1.8f, "#efe4d0");
      c.fillStyle("#d8402a"); c.beginPath(); c.ellipse(x - 2, y - 4.6, 4, 2.6, 0, U::PI, 0); c.closePath(); c.fill();
      blob(-3.3f, -5.6f, 0.6f, 0.5f, "#fff"); blob(-0.9f, -5.9f, 0.5f, 0.45f, "#fff");
      stem(3.5f, 0, 3.5f, -2.8f, 1.2f, "#efe4d0");
      c.fillStyle("#d8402a"); c.beginPath(); c.ellipse(x + 3.5, y - 2.9, 2.4, 1.6, 0, U::PI, 0); c.closePath(); c.fill();
    } else {  // a fern
      c.strokeStyle("#4a9a3a"); c.lineWidth(0.8); c.lineCap(BL_STROKE_CAP_ROUND);
      for (int i = -2; i <= 2; i++) {
        float a = -U::PI / 2 + i * 0.42f, L = 7 + d.size * 3 - std::abs(i);
        c.beginPath(); c.moveTo(x, y);
        c.quadraticCurveTo(x + std::cos(a) * L * 0.5f, y + std::sin(a) * L * 0.7f, x + std::cos(a) * L + i * 1.2f, y + std::sin(a) * L * 0.8f);
        c.stroke();
      }
    }
  } else if (theme == "caves") {
    // glowing crystals
    float glow = 0.6f + 0.4f * std::sin(t * 2 + d.x);
    bool blue = d.k < 0.5f;
    const char* c0 = blue ? "#7fe0ff" : "#d08aff";
    const char* c1 = blue ? "#c8f6ff" : "#f0d4ff";
    blob(0, -4, 8, 6, blue ? rgba(160, 230, 255, 0.18f * glow) : rgba(220, 170, 255, 0.18f * glow));
    int n = 2 + (int)std::floor(d.size * 3);
    for (int i = 0; i < n; i++) {
      float h = 5.f + ((i * 7 + d.x) % 7), x0 = i * 3 - n * 1.5f + 1, lean = (i - (n - 1) / 2.f) * 0.35f;
      poly({{x0 - 1.2f, 0}, {x0 - 1.1f + lean * h * 0.15f, -h * 0.75f}, {x0 + lean * h * 0.2f, -h}, {x0 + 1.1f + lean * h * 0.15f, -h * 0.75f}, {x0 + 1.2f, 0}}, c0);
      poly({{x0, 0}, {x0 + lean * h * 0.2f, -h}, {x0 + 1.1f + lean * h * 0.15f, -h * 0.75f}, {x0 + 1.2f, 0}}, c1);
    }
  } else if (theme == "frost") {
    if (d.k < 0.5f) {  // a snowy pine
      float h = 16 + d.size * 10;
      stem(0, 0, 0, -3, 2, "#5a3a1e");
      for (int i = 0; i < 3; i++) {
        float yb = -2 - i * (h - 3) / 3.2f, hw = 6 - i * 1.5f, top = yb - (h - 3) / 2.2f;
        poly({{-hw, yb}, {0, top}, {hw, yb}}, "#3c6a5a");
        poly({{-hw * 0.45f, top + (yb - top) * 0.55f}, {0, top}, {hw * 0.45f, top + (yb - top) * 0.55f}, {0, top + (yb - top) * 0.4f}}, "#f4faff");
      }
    } else {  // ice spikes
      for (int i = 0; i < 3; i++) {
        float h = 4.f + ((i * 5 + d.x) % 6), x0 = i * 4.f - 4;
        poly({{x0 - 1.4f, 0}, {x0, -h}, {x0 + 1.4f, 0}}, "#cfe8ff");
        poly({{x0, 0}, {x0, -h}, {x0 + 1.4f, 0}}, "#a8d0f0");
      }
    }
  }
}
void drawWorld(Canvas& c, G::Sim& s, float cam, float t, Opt opt) {
  const Level& lv = *s.lv;
  float width = opt.whole ? std::max(W, lv.w * SC) : W;
  c.drawImage(sky(lv.theme, c.scale()), 0, 0, width, FH);
  hills(c, lv.theme, cam, width);
  T::flush(*s.t);
  c.save();
  c.smoothing(true);
  c.scale(SC, SC);
  c.translate(-cam, 0);
  // water and lava with smooth waves (behind the terrain edge)
  for (auto& h : lv.hazards) {
    bool lava = h.kind == "lava";
    auto wave = [&](float x) { return h.y + 1.2f + std::sin(x * 0.45f + t * (lava ? 2.2f : 4)) * 0.9f + std::sin(x * 0.17f - t * 1.3f) * 0.4f; };
    c.fillStyle(linear(0, h.y, 0, h.y + h.h).stop(0, lava ? "#ff7a1e" : "#3f92dc").stop(1, lava ? "#b8300e" : "#1f5a9c"));
    c.beginPath(); c.moveTo(h.x, h.y + h.h + 2);
    for (float x = (float)h.x; x <= h.x + h.w; x += 0.5f) c.lineTo(x, wave(x));
    c.lineTo(h.x + h.w, h.y + h.h + 2); c.closePath(); c.fill();
    c.strokeStyle(lava ? "#ffd06a" : "#a8dcff"); c.lineWidth(0.7); c.beginPath();
    for (float x = (float)h.x; x <= h.x + h.w; x += 0.5f) { if (x == h.x) c.moveTo(x, wave(x)); else c.lineTo(x, wave(x)); }
    c.stroke();
    if (lava && drawRng() < 0.3f) { c.fillStyle("#ffe080"); c.beginPath(); c.arc(h.x + drawRng() * h.w, h.y + 1.2f, 0.6f, 0, U::TAU); c.fill(); }
  }
  for (auto& d : scenery(s)) if (d.x > cam - 20 && d.x < cam + (opt.whole ? lv.w : VIEW) + 20) drawProp(c, lv.theme, d, t);
  c.drawImage(s.t->img, 0, 0, (float)s.t->w, (float)s.t->h);
  S::hatch(c, (float)lv.ex, (float)lv.ey, U::clamp((s.hatch - 4) / 12.f, 0, 1), lv.theme);
  S::door(c, (float)lv.xx, lv.xy + 1.f, t);
  // mosslings
  for (auto& mp : s.ms) {
    const G::Moss& m = *mp;
    if (m.st == "dead" || m.st == "saved") continue;
    auto [p, f] = S::pose(m);
    c.drawImage(S::frame(p, f, m.dir), (float)(m.x - S::AX), (float)(m.y - S::AY), (float)S::SZ, (float)S::SZ);
  }
  // particles
  for (auto& p : s.fx) { c.fillStyle(p.col); c.beginPath(); c.arc(p.x + 0.5f, p.y + 0.5f, 0.65f, 0, U::TAU); c.fill(); }
  c.restore();
  // fuses above the heads
  for (auto& mp : s.ms) {
    const G::Moss& m = *mp;
    if (m.bomb < 0 || G::gone(m.st)) continue;
    int n = (int)std::ceil(m.bomb / 16.0);
    D::text(c, std::to_string(n), (m.x - cam) * SC, (m.y - 17) * SC, 22, n <= 1 ? "#ff6a4a" : C::gold, Align::Center, D::w(700, 5));
  }
}
}  // namespace View

/* ================= the play state ================= */
static void skillIcon(Canvas& c, const Str& k, float x, float y);
struct Play : State {
  int idx = 0;
  Str sel = "dig";
  float cam = 0, nukeArm = 0, acc = 0, t = 0, endT = 0, rateHold = 0;
  bool paused = false, fast = false, menu = false, miniDrag = false;
  G::Moss* hover = nullptr;
  int hoverId = 0;
  std::vector<Btn> btns, menuBtns;
  struct { float x, y, w, h; } mini{};

  void enter(const Arg& arg) override {
    if (arg.idx >= 0) {
      idx = arg.idx;
      const Level& lv = LEVELS[idx];
      G::cur = G::start(lv);
      G::cur->on = [this](const Str& type, G::Moss* m, int n) { onEvent(type, m, n); };
      sel = "dig";
      for (auto& k : G::SKILLS) { auto it = lv.skills.find(k); if (it != lv.skills.end() && it->second) { sel = k; break; } }
      cam = U::clamp(lv.ex - VIEW / 2, 0, std::max(0.f, lv.w - VIEW));
      paused = false; fast = false; menu = false; nukeArm = 0; acc = 0; t = 0; endT = 0; rateHold = 0; hover = nullptr; miniDrag = false;
      A::playSong(lv.theme);
    }
    layout();
  }
  void pause() { if (!menu && !G::cur->over) { menu = true; buildMenu(); A::sfx("tick"); } }
  bool onScreen(const G::Moss* m) const { return m && m->x > cam - 10 && m->x < cam + VIEW + 10; }
  void onEvent(const Str& type, G::Moss* m, int n) {
    if (type == "hatch") { A::sfx("hatch"); A::SayOpt o; o.pitch = 1.4f; o.rate = 1.1f; A::say("Off we go!", o); }
    else if (type == "spawn") A::sfx("pop");
    else if (type == "saved") A::sfx("saved");
    else if (type == "splat") A::sfx("splat");
    else if (type == "drown") A::sfx("drown");
    else if (type == "boom") A::sfx("boom");
    else if (type == "brick") { if (onScreen(m)) A::sfx(n <= 2 && n > 0 ? "lastBrick" : "brick"); }
    else if (type == "clank") { if (onScreen(m)) A::sfx("clank"); }
    else if (type == "float") { if (onScreen(m)) A::sfx("float"); }
    else if (type == "assign") { A::sfx("assign"); if (n) A::sfx("uhoh"); }
    else if (type == "nuke") A::sfx("nuke");
  }

  /* ---------- panel ---------- */
  static constexpr float PY = FH + 40, BW = 66, BH = 104;
  void layout() {
    btns.clear();
    float x = 10;
    auto add = [&](const Str& id, std::function<void()> act, bool hold = false, const Str& skill = "") {
      Btn b; b.id = id; b.x = x; b.y = PY; b.w = BW; b.h = BH; b.hold = hold; b.skill = skill; b.act = std::move(act);
      btns.push_back(b);
    };
    add("rateDown", [this] { rate(-1); }, true); x += BW + 4;
    add("rateUp", [this] { rate(1); }, true); x += BW + 8;
    for (auto& k : G::SKILLS) { add("skill", [this, k] { pick(k); }, false, k); x += BW + 4; }
    x += 4;
    add("pause", [this] { paused = !paused; A::sfx("tick"); }); x += BW + 4;
    add("fast", [this] { fast = !fast; A::sfx("tick"); }); x += BW + 4;
    add("nuke", [this] { nuke(); }); x += BW + 10;
    mini = {x, PY, W - x - 10, BH};
  }
  void rate(int d) { G::Sim& s = *G::cur; int r = s.rate; G::setRate(s, r + d); if (s.rate != r) A::sfx("menuMove"); }
  void pick(const Str& k) { if (sel != k) { sel = k; A::sfx("pick"); } }
  void nuke() {
    if (G::cur->nuke) return;
    if (nukeArm > 0) { G::nuke(*G::cur); nukeArm = 0; A::SayOpt o; o.pitch = 1.5f; A::say("Uh oh", o); }
    else { nukeArm = 1.2f; A::sfx("tick"); }
  }

  /* ---------- pause menu ---------- */
  void buildMenu() {
    float x = W / 2 - 160;
    menuBtns.clear();
    auto mk = [&](float y, const Str& label, std::function<void()> act, const char* color = nullptr, const char* dark = nullptr) {
      Btn b; b.x = x; b.y = y; b.w = 320; b.h = 58; b.label = label; b.act = std::move(act); b.color = color; b.dark = dark; menuBtns.push_back(b);
    };
    mk(230, "Resume", [this] { menu = false; });
    mk(300, "Restart level", [this] { Arg a; a.idx = idx; ::Main::setState("intro", a); });
    mk(370, "Options", [] { Arg a; a.back = "play"; ::Main::setState("options", a); });
    mk(440, "Give up", [this] {
      G::Sim& s = *G::cur;
      s.over = true; s.res = G::Over(); s.res.win = false; s.res.saved = s.saved; s.res.gaveUp = true;
      menu = false;
      Arg a; a.idx = idx; ::Main::setState("results", a);
    }, C::red, "#a83a22");
  }

  /* ---------- input ---------- */
  void input(float dt) override {
    auto& m = I::mouse;
    G::Sim& s = *G::cur;
    if (menu) {
      if (I::hit("menu") || I::hit("back")) { menu = false; A::sfx("menuBack"); return; }
      UI::runButtons(menuBtns);
      return;
    }
    if (s.over) return;
    if (I::hit("menu")) { pause(); return; }
    if (I::hit("pause")) { paused = !paused; A::sfx("tick"); }
    if (I::hit("fast")) { fast = !fast; A::sfx("tick"); }
    if (I::hit("nuke")) nuke();
    for (int i = 0; i < 8; i++)
      if (I::pressed.count("Digit" + std::to_string(i + 1)) || I::pressed.count("F" + std::to_string(i + 1))) pick(G::SKILLS[i]);
    if (I::hit("skillPrev") || I::hit("skillNext")) {
      int i = (int)(std::find(G::SKILLS.begin(), G::SKILLS.end(), sel) - G::SKILLS.begin());
      int d = I::hit("skillNext") ? 1 : -1;
      pick(G::SKILLS[(i + d + 8) % 8]);
    }
    // release rate: held keys and buttons repeat
    int rd = I::held("rateUp") ? 1 : I::held("rateDown") ? -1 : 0;
    if (rd) { rateHold -= dt; if (rateHold <= 0) { rate(rd); rateHold = rateHold < -1 ? 0.04f : 0.09f; } }
    else if (!m.down) rateHold = 0;
    // scrolling: screen edges, keys, the right stick, the d-pad
    float sx = 0;
    if (I::keys.count("ArrowLeft") || I::held("scrollL") || I::pad.buttons[14]) sx -= 1;
    if (I::keys.count("ArrowRight") || I::held("scrollR") || I::pad.buttons[15]) sx += 1;
    if (I::pad.rx) sx += I::pad.rx;
    if (m.inside && m.y < FH && !m.down) { if (m.x < 26) sx -= 1; else if (m.x > W - 26) sx += 1; }
    if (sx) cam = U::clamp(cam + sx * 140 * dt, 0, std::max(0.f, s.lv->w - VIEW));
    // panel
    bool inField = m.y < FH;
    float cx = cam + m.x / SC, cy = m.y / SC;
    hover = inField ? G::pick(s, cx, cy, sel) : nullptr;
    if (m.clicked && !inField) {
      if (inR(m, mini.x, mini.y, mini.w, mini.h)) miniDrag = true;
      else for (auto& b : btns) if (inR(m, b)) { b.act(); if (b.hold) rateHold = 0.35f; break; }
    }
    if (m.down && !inField)
      for (auto& b : btns)
        if (b.hold && inR(m, b)) { rateHold -= dt; if (rateHold <= 0) { b.act(); rateHold = 0.06f; } }
    if (miniDrag) {
      float sc = mini.w / s.lv->w;
      cam = U::clamp((m.x - mini.x) / sc - VIEW / 2, 0, std::max(0.f, s.lv->w - VIEW));
      if (!m.down) miniDrag = false;
    }
    // the play field: a click gives the job
    if (inField && m.clicked) give(hover);
  }
  void give(G::Moss* target) {
    G::Sim& s = *G::cur;
    if (!target) return;
    if (s.skills[sel] <= 0 || !G::assign(s, target, sel)) A::sfx("deny");
  }
  void update(float dt) override {
    t += dt;
    if (nukeArm > 0) nukeArm -= dt;
    G::Sim& s = *G::cur;
    // the mossling under the cursor may have left the level in the meantime
    if (hover) { bool found = false; for (auto& m : s.ms) if (m.get() == hover) found = true; if (!found) hover = nullptr; }
    if (s.over) {
      endT += dt;
      if (endT > 1.4f) { Arg a; a.idx = idx; ::Main::setState("results", a); }
      return;
    }
    if (paused || menu) return;
    acc += dt * (fast ? 3 : 1);
    int n = 0;
    while (acc >= G::TICK && n < 12) { G::update(s); acc -= G::TICK; n++; if (s.over) break; }
    if (hover) { bool found = false; for (auto& m : s.ms) if (m.get() == hover) found = true; if (!found) hover = nullptr; }
    // tick of the fuses
    for (auto& m : s.ms) if (m->bomb >= 0 && m->bomb % 16 == 0 && !G::gone(m->st)) { A::sfx("fuse"); break; }
  }

  /* ---------- drawing ---------- */
  void draw(Canvas& c) override {
    G::Sim& s = *G::cur;
    auto& m = I::mouse;
    c.save(); c.clipRect(0, 0, W, FH);
    View::drawWorld(c, s, cam, t);
    if (hover && !menu) {
      const G::Moss* h = hover;
      bool ok = s.skills[sel] > 0 && G::canAssign(h, sel);
      D::crosshair(c, (h->x - cam) * SC, (h->y - 5) * SC, ok);
    } else if (m.y < FH && !menu) D::crosshair(c, m.x, m.y, false);
    if (paused) D::text(c, "PAUSED", W / 2, 60, 44, C::cream, Align::Center, D::w(700, 8));
    if (t < 4 && !s.lv->tip.empty() && idx < 5) {
      c.globalAlpha(U::clamp(4 - t, 0, 1));
      D::text(c, s.lv->tip, W / 2, FH - 28, 22, C::cream, Align::Center, D::w(600, 6));
      c.globalAlpha(1);
    }
    c.restore();
    drawPanel(c);
    if (menu) {
      c.fillStyle("rgba(20,10,4,0.6)"); c.fillRect(0, 0, W, H);
      D::board(c, W / 2 - 200, 140, 400, 390, "Paused");
      UI::drawButtons(c, menuBtns);
    }
    if (s.over) {
      c.globalAlpha(std::min(1.f, endT * 2));
      D::text(c, s.res.timeUp ? "Time's up!" : s.res.win ? "Well done!" : "Not enough…", W / 2, FH / 2, 64, s.res.win ? C::gold : C::cream, Align::Center, D::w(700, 10));
      c.globalAlpha(1);
    }
    if (I::lastDevice != "mouse" && (m.y >= FH || menu)) D::hand(c, m.x, m.y);
  }
  // The panel is drawn into a picture of its own, and again only when something on it has changed; the minimap on it
  // is drawn every time.
  Img panelPic;
  std::string panelKey;
  void drawPanel(Canvas& c) {
    G::Sim& s = *G::cur;
    auto& m = I::mouse;
    const double k = c.scale();
    std::string key;
    char buf[96];
    auto add = [&](auto... v) { ((key += std::to_string(v), key += '|'), ...); };
    add(k, G::alive(s), s.saved, s.lv->need, s.lv->count, std::max(0, (int)std::ceil(s.time)), (int)fast, (int)paused, (int)(nukeArm > 0), (int)s.nuke, s.minRate, s.rate);
    if (s.nuke) add(t);  // the sparks around the bomb turn
    if (hover) { key += hover->st; add((int)hover->climb, (int)hover->flt); }
    key += "|" + sel;
    for (auto& b : btns) { std::snprintf(buf, sizeof buf, "|%s%s%d%d%.0f,%.0f", b.id.c_str(), b.skill.c_str(), (int)inR(m, b), b.id == "skill" ? s.skills[b.skill] : 0, b.x, b.y); key += buf; }
    if (key != panelKey) {
      panelKey = key;
      int pw = (int)std::lround(W * k), ph = (int)std::lround((H - FH) * k);
      if (panelPic.pw() != pw || panelPic.ph() != ph) panelPic.img.create(pw, ph, BL_FORMAT_PRGB32);
      panelPic.w = W; panelPic.h = H - FH; panelPic.dropScaled();
      Canvas g;
      g.begin(panelPic.img, k, 0);
      g.smoothing(true);
      g.translate(0, -FH);
      paintPanel(g);
      g.end();
    }
    c.drawImage(panelPic, 0, FH, W, H - FH);
    D::line(c, 0, FH + 1, W, FH + 1, C::ink, 4);  // (reaches a little into the world)
    // minimap
    const Level& lv = *s.lv;
    float sc = mini.w / lv.w, mh = T::H * sc, my = mini.y + (mini.h - mh) / 2;
    c.save(); c.smoothing(true);
    T::flush(*s.t);
    c.drawImage(s.t->img, 0, 0, s.t->img.w, s.t->img.h, mini.x, my, mini.w, mh);
    c.restore();
    c.fillStyle("#ffe680");
    for (auto& q : s.ms) if (!G::gone(q->st)) c.fillRect(mini.x + q->x * sc - 1, my + (q->y - 4) * sc - 1, 2, 2);
    c.fillStyle("#7ad04a"); c.fillRect(mini.x + lv.xx * sc - 2, my + (lv.xy - 6) * sc - 2, 5, 5);
    c.strokeStyle("#fff"); c.lineWidth(2);
    c.strokeRect(mini.x + cam * sc, my, VIEW * sc, mh);
  }
  void paintPanel(Canvas& c) {
    G::Sim& s = *G::cur;
    auto& m = I::mouse;
    c.fillStyle(C::woodD); c.fillRect(0, FH, W, H - FH);
    for (float y = FH; y < H; y += 30) { c.fillStyle("rgba(255,220,170,0.05)"); c.fillRect(0, y, W, 12); D::line(c, 0, y, W, y, "rgba(30,15,5,0.4)", 2); }
    // status line
    int al = G::alive(s);
    auto pct = [&](int n) { return n * 100 / s.lv->count; };
    Str label;
    if (hover) { auto it = STATE_NAME.find(hover->st); label = (it == STATE_NAME.end() ? "" : it->second) + (hover->climb ? " · climbs" : "") + (hover->flt ? " · floats" : ""); }
    D::text(c, label, 16, FH + 20, 22, C::gold, Align::Left, D::w(700, 5));
    D::text(c, "Out " + std::to_string(al), 380, FH + 20, 22, C::cream, Align::Left, D::w(700, 5));
    D::text(c, "Home " + std::to_string(pct(s.saved)) + "%", 500, FH + 20, 22, s.saved >= s.lv->need ? C::leafL : C::cream, Align::Left, D::w(700, 5));
    D::text(c, "Need " + std::to_string(pct(s.lv->need)) + "%", 660, FH + 20, 22, C::dim, Align::Left, D::w(700, 5));
    int tl = std::max(0, (int)std::ceil(s.time));
    char buf[32];
    std::snprintf(buf, sizeof buf, "Time %d:%02d", tl / 60, tl % 60);
    D::text(c, buf, 810, FH + 20, 22, tl < 30 ? "#ff8a6a" : C::cream, Align::Left, D::w(700, 5));
    D::text(c, fast ? "»» Fast" : "", 990, FH + 20, 22, C::leafL, Align::Left, D::w(700, 5));
    // buttons
    for (auto& b : btns) {
      bool hov = inR(m, b), on = false, dis = false;
      if (b.id == "skill") { on = sel == b.skill; dis = !(s.skills[b.skill] > 0); }
      if (b.id == "pause") on = paused;
      if (b.id == "fast") on = fast;
      if (b.id == "nuke") on = nukeArm > 0 || s.nuke;
      D::rr(c, b.x, b.y, b.w, b.h, 10, on ? "#b8894e" : hov ? "#8f6338" : C::wood, on ? C::gold : C::ink, on ? 4.f : 3.f);
      float cx = b.x + b.w / 2;
      auto lab = [&](const Str& txt, const char* col = nullptr) { D::text(c, txt, cx, b.y + b.h - 11, 14, col ? col : C::cream, Align::Center, D::w(700, 4)); };
      if (b.id == "skill") {
        int n = s.skills[b.skill];
        D::text(c, n ? std::to_string(n) : "–", cx, b.y + 15, 21, dis ? C::faint : C::cream, Align::Center, D::w(700, 5));
        float a0 = c.globalAlpha();
        c.globalAlpha(dis ? 0.35 : 1);
        skillIcon(c, b.skill, cx, b.y + 76);
        c.globalAlpha(a0);
        lab(SKILL_LABEL.at(b.skill), dis ? C::faint : on ? C::gold : C::cream);
      } else if (b.id == "rateDown" || b.id == "rateUp") {
        bool down = b.id == "rateDown";
        D::text(c, std::to_string(down ? s.minRate : s.rate), cx, b.y + 15, 21, C::cream, Align::Center, D::w(700, 5));
        D::text(c, down ? "−" : "+", cx, b.y + 52, 46, down ? "#ffb4a0" : C::leafL, Align::Center, D::w(700, 6));
        lab(down ? "SLOWER" : "FASTER");
      } else if (b.id == "pause") {
        c.fillStyle(C::cream); c.strokeStyle(C::ink); c.lineWidth(3);
        for (float dx : {-11.f, 4.f}) { c.strokeRect(cx + dx, b.y + 30, 8, 34); c.fillRect(cx + dx, b.y + 30, 8, 34); }
        lab("PAUSE", on ? C::gold : C::cream);
      } else if (b.id == "fast") {
        for (float dx : {-14.f, 2.f}) {
          c.beginPath(); c.moveTo(cx + dx, b.y + 30); c.lineTo(cx + dx + 16, b.y + 47); c.lineTo(cx + dx, b.y + 64); c.closePath();
          c.fillStyle(C::cream); c.fill(); c.lineWidth(3); c.strokeStyle(C::ink); c.stroke();
        }
        lab("FAST", on ? C::gold : C::cream);
      } else if (b.id == "nuke") {
        // a bomb with many sparks
        D::circle(c, cx, b.y + 50, 15, "#2c2c34", C::ink, 3);
        for (int i = 0; i < 8; i++) {
          float a = (i / 8.f) * U::TAU + t * (s.nuke ? 6 : 0);
          D::line(c, cx + std::cos(a) * 19, b.y + 50 + std::sin(a) * 19, cx + std::cos(a) * 25, b.y + 50 + std::sin(a) * 25, "#ffb02a", 3);
        }
        D::text(c, nukeArm > 0 ? "Sure?" : "", cx, b.y + 15, 19, "#ff8a6a", Align::Center, D::w(700, 5));
        lab("BOOM", nukeArm > 0 ? "#ff8a6a" : C::cream);
      }
    }
    // the ground of the minimap
    D::rr(c, mini.x - 4, mini.y - 2, mini.w + 8, mini.h + 4, 8, "#1e1208", C::ink, 3);
  }
};

// a mossling pose with its feet at (x, y), k pixels per cell
static void poseAt(Canvas& c, const Str& name, int f, float x, float y, float k, int dir = 1) {
  const Img& im = S::frame(name, f, dir);
  c.drawImage(im, x - (S::AX + 0.5f) * k, y - (S::AY + 1) * k, S::SZ * k, S::SZ * k);
}
static void arrow(Canvas& c, float x0, float y0, float x1, float y1, const char* col) {
  float a = std::atan2(y1 - y0, x1 - x0);
  c.lineCap(BL_STROKE_CAP_ROUND); c.lineJoin(BL_STROKE_JOIN_ROUND);
  const std::pair<float, const char*> P[2] = {{7.f, C::ink}, {3.5f, col}};
  for (auto& [w, cc] : P) {
    c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1);
    c.moveTo(x1 - std::cos(a - 0.6f) * 7, y1 - std::sin(a - 0.6f) * 7); c.lineTo(x1, y1); c.lineTo(x1 - std::cos(a + 0.6f) * 7, y1 - std::sin(a + 0.6f) * 7);
    c.lineWidth(w); c.strokeStyle(cc); c.stroke();
  }
}
static void dirt(Canvas& c, float x, float y, float w, float h) {
  D::rr(c, x, y, w, h, 3, "#8a5a32", C::ink, 2);
  c.fillStyle("#6fbf45"); c.fillRect(x + 1, y + 1, w - 2, 3);
}
// a clear picture of each job (centre x, feet line y)
static void skillIcon(Canvas& c, const Str& k, float x, float y) {
  c.save();
  c.smoothing(true);
  const float K = 3.1f;
  if (k == "climb") {
    dirt(c, x + 9, y - 44, 14, 46);
    poseAt(c, "climb", 1, x - 3, y - 8, K);
    arrow(c, x - 20, y - 4, x - 20, y - 38, "#ffe680");
  } else if (k == "float") {
    poseAt(c, "float", 0, x, y - 2, K * 0.92f);
  } else if (k == "bomb") {
    D::circle(c, x - 2, y - 14, 15, "#2c2c34", C::ink, 3);
    c.fillStyle("rgba(255,255,255,0.35)"); c.beginPath(); c.arc(x - 8, y - 20, 4, 0, U::TAU); c.fill();
    D::line(c, x + 7, y - 25, x + 13, y - 33, "#c8a070", 3);
    D::circle(c, x + 15, y - 35, 4, "#ffb02a", nullptr);
    D::circle(c, x + 15, y - 35, 2, "#fff2b0", nullptr);
    D::text(c, "5", x - 2, y - 13, 16, "#fff", Align::Center, D::w(700));
  } else if (k == "block") {
    poseAt(c, "block", 0, x, y, K);
  } else if (k == "build") {
    // three steps of bricks with a mossling on top
    for (int i = 0; i < 3; i++) D::rr(c, x - 24 + i * 12, y - 6 - i * 8, 18, 7, 2, "#d8b070", C::ink, 2);
    poseAt(c, "build", 0, x - 2, y - 22, K * 0.8f);
  } else if (k == "bash") {
    dirt(c, x + 10, y - 38, 18, 40);
    poseAt(c, "bash", 1, x - 6, y, K);
    arrow(c, x + 8, y - 16, x + 26, y - 16, "#ffe680");
  } else if (k == "mine") {
    dirt(c, x - 26, y - 6, 52, 10);
    poseAt(c, "mine", 0, x - 8, y - 6, K * 0.85f);
    arrow(c, x + 4, y - 28, x + 22, y - 10, "#ffe680");
  } else if (k == "dig") {
    dirt(c, x - 20, y - 6, 40, 10);
    poseAt(c, "dig", 1, x - 8, y - 6, K * 0.85f);
    arrow(c, x + 16, y - 36, x + 16, y - 10, "#ffe680");
  }
  c.restore();
}

static Play* playState = nullptr;
void UI::pausePlay() { if (playState && ::Main::state == "play") playState->pause(); }
bool UI::paused() {
  if (::Main::state == "play") return playState && (playState->menu || playState->paused);
  return (::Main::state == "options" || ::Main::state == "help") && UI::fromPlay();
}
bool UI::playActive() { return playState && ::Main::state == "play" && !playState->menu && !playState->paused; }
void UI::reopenMenu() { if (playState) { playState->menu = true; playState->buildMenu(); } }
State* makePlay() { playState = new Play(); return playState; }
G::Moss* playHover() { return playState ? playState->hover : nullptr; }
float& playCam() { return playState->cam; }
const Str& playSel() { return playState->sel; }
void playPick(const Str& k) { if (playState) playState->sel = k; }
}  // namespace ML
