// MOLE MAYHEM (native): the match screen (js/play.js) – camera, landscape, moles and missiles, HUD, weapon menu,
// and control by keyboard, mouse and gamepad. The browser version's touch buttons are left out.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace MM {
namespace I = Input;
using G::Sim;
static bool inR(const Input::Mouse& m, double x, double y, double w, double h) { return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h; }
// U.clamp of the browser: with a > b it returns a below a and b otherwise
static double clampJS(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
// random numbers for drawing only (flames, sparks, the shaking screen), so that the simulation repeats in test runs
static U::Rng drawRng(12345);
static double drand(double a, double b) { return a + drawRng() * (b - a); }

std::unique_ptr<G::Sim> match;

/* ================= the world ================= */
// the sky picture at the resolution of the frame (k pixels per logical pixel)
static std::map<std::pair<Str, int>, Img> skyCache;
static const Img& sky(const Str& themeId, double k) {
  auto key = std::make_pair(themeId, (int)std::lround(k * 1000));
  auto it = skyCache.find(key);
  if (it != skyCache.end()) return it->second;
  if (skyCache.size() > 8) skyCache.clear();
  const T::Theme& th = T::theme(themeId);
  Img& im = skyCache[key];
  im.img.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
  im.w = W; im.h = H;
  Canvas g;
  g.begin(im.img, k, 0);
  g.fillStyle(linear(0, 0, 0, H).stop(0, th.sky[0]).stop(1, th.sky[1]));
  g.fillRect(0, 0, W, H);
  if (themeId == "volcano") {
    U::Rng r(3);
    for (int i = 0; i < 70; i++) {
      double gg = 120 + r() * 80, a = 0.2 + r() * 0.5;
      g.fillStyle(css("rgba(255," + std::to_string(gg) + ",60," + std::to_string(a) + ")"));
      double x = r() * W, y = r() * H * 0.7;
      g.fillRect(x, y, 2, 2);
    }
  }
  g.end();
  return im;
}
static void backdrop(Canvas& c, Sim& s, const View::Cam& cam) {
  const T::Theme& th = *s.t->theme;
  c.drawImage(sky(s.t->themeId, c.scale()), 0, 0);
  // far ridges and hills with parallax
  struct Ridge { double par, base, amp; const char* col; double sc; };
  const Ridge R[2] = {{0.15, 0.62, 160, th.far, 380}, {0.35, 0.74, 120, th.mid, 210}};
  for (auto& r : R) {
    c.fillStyle(r.col);
    c.beginPath(); c.moveTo(0, H);
    for (double x = 0; x <= W; x += 12) {
      double wx = x / cam.z + cam.x * r.par;
      c.lineTo(x, H * r.base - T::vnoise(wx, 0, r.sc, 4) * r.amp - T::vnoise(wx, 9, r.sc / 4, 5) * r.amp * 0.25 - (cam.y - 500) * r.par * 0.3);
    }
    c.lineTo(W, H); c.closePath(); c.fill();
  }
  // clouds drifting with the wind
  c.fillStyle(s.t->themeId == "volcano" ? "rgba(60,30,30,0.5)" : "rgba(255,255,255,0.7)");
  for (int i = 0; i < 6; i++) {
    double x = std::fmod(std::fmod(i * 410 + s.time * s.wind * 0.4 - cam.x * 0.25, W + 400) + W + 400, W + 400) - 200, y = 60 + (i * 97) % 200;
    for (int k = 0; k < 4; k++) { c.beginPath(); c.arc(x + k * 36, y - (k % 2) * 16, 30, 0, U::TAU); c.fill(); }
  }
}
static void water(Canvas& c, Sim& s, const View::Cam& cam, bool front) {
  const T::Theme& th = *s.t->theme;
  double wy = (s.water - cam.y) * cam.z + H / 2;
  if (wy > H + 20) return;
  c.save();
  c.globalAlpha(front ? 0.62 : 1);
  for (int row = front ? 1 : 0; row < (front ? 3 : 1); row++) {
    double off = row * 14, amp = 5 + row * 1.5;
    c.fillStyle(row % 2 ? th.water[1] : th.water[0]);
    c.beginPath(); c.moveTo(0, H);
    for (double x = 0; x <= W; x += 10) {
      double wx = x / cam.z + cam.x;
      c.lineTo(x, wy + off - 8 + std::sin(wx * 0.03 + s.time * (2 + row) + row) * amp);
    }
    c.lineTo(W, H); c.closePath(); c.fill();
  }
  c.restore();
}

static void drawObj(Canvas& c, Sim& s, const G::Obj& o) {
  double t = s.time;
  const Str& ty = o.type;
  if (ty == "barrel") S::barrel(c, o.x, o.y, o.burn >= 0);
  else if (ty == "mine") S::mine(c, o.x, o.y, t, o.armed, o.fuseT >= 0);
  else if (ty == "crate") S::crate(c, o.x, o.y, o.kind, o.chute, t);
  else if (ty == "rocket" || ty == "missile" || ty == "airbomb") {
    c.save(); c.translate(o.x, o.y); c.rotate(std::atan2(o.vy, o.vx));
    D::rr(c, -9, -3.5, 16, 7, 3, ty == "missile" ? "#5a7aa8" : ty == "airbomb" ? "#3a3a42" : "#5d7a3a", "#1b1410", 1.8);
    c.beginPath(); c.moveTo(7, -3.5); c.lineTo(12, 0); c.lineTo(7, 3.5); c.closePath(); c.fillStyle("#e8473a"); c.fill(); c.stroke();
    if (ty != "airbomb") {
      c.fillStyle(drawRng() < 0.5 ? "#ffd13a" : "#ff7a2a");
      c.beginPath(); c.moveTo(-9, -2.5); c.lineTo(-15 - drawRng() * 6, 0); c.lineTo(-9, 2.5); c.fill();
    }
    c.restore();
  } else if (ty == "grenade" || ty == "cluster" || ty == "frag") {
    D::circle(c, o.x, o.y, ty == "frag" ? 3 : 5, ty == "grenade" ? "#4f6a3a" : "#7a6aa8", "#1b1410", 1.8);
    if (ty != "frag") D::text(c, std::to_string(std::max(1, (int)std::ceil(o.fuseT))), o.x, o.y - 14, 15, "#fff", Align::Center, D::body(4));
  } else if (ty == "dynamite") {
    D::rr(c, o.x - 3, o.y - 13, 6, 13, 2, "#d8352a", "#1b1410", 1.8);
    if (drawRng() < 0.8) {
      double x = o.x + drand(-2, 2), y = o.y - 15 + drand(-2, 1), r = drand(1.5, 3);
      D::circle(c, x, y, r, drawRng() < 0.5 ? "#fff2a0" : "#ffb02a", nullptr);
    }
    D::text(c, std::to_string(std::max(1, (int)std::ceil(o.fuseT))), o.x, o.y - 26, 15, "#fff", Align::Center, D::body(4));
  }
}
static void drawFx(Canvas& c, Sim& s) {
  for (auto& p : s.fx) {
    double k = p.t / p.life;
    if (p.k == "flash") {
      D::circle(c, p.x, p.y, p.r * (0.6 + k * 0.9), rgba(255, (int)std::lround(230 - k * 120), (int)std::lround(150 - k * 150), (float)((1 - k) * 0.9)), nullptr);
      D::circle(c, p.x, p.y, p.r * 0.5 * (1 - k), "rgba(255,255,255,0.9)", nullptr);
    } else if (p.k == "spark") D::circle(c, p.x, p.y, p.r * (1 - k * 0.5), k < 0.4 ? "#fff2a0" : "#ff8a2a", nullptr);
    else if (p.k == "fire") D::circle(c, p.x, p.y, p.r * (1 - k * 0.5), k < 0.5 ? "#ffd13a" : "#e8472a", nullptr);
    else if (p.k == "smoke") D::circle(c, p.x, p.y, p.r, rgba(90, 90, 90, (float)(0.45 * (1 - k))), nullptr);
    else if (p.k == "dirt") { c.fillStyle("#6a4a2a"); c.fillRect(p.x - 1.5, p.y - 1.5, 3, 3); }
    else if (p.k == "tele") D::circle(c, p.x, p.y, 4 + k * 30, nullptr, rgba(140, 220, 255, (float)(1 - k)), 3);
  }
}
void View::drawWorld(Canvas& c, Sim& s, const Cam& cam, const Opt& opt) {
  G::Sim* prev = G::s;
  G::s = &s;
  backdrop(c, s, cam);
  water(c, s, cam, false);
  T::flush(*s.t);
  c.save();
  c.translate(W / 2, H / 2); c.scale(cam.z, cam.z); c.translate(-cam.x, -cam.y);
  c.drawImage(s.t->img, 0, 0);
  for (auto& o : s.objs) drawObj(c, s, *o);
  // rope
  if (s.rope && s.cur && s.cur->st == "rope") {
    D::line(c, s.cur->x, s.cur->y - 14, s.rope->x, s.rope->y, "#1b1410", 3.5);
    D::line(c, s.cur->x, s.cur->y - 14, s.rope->x, s.rope->y, "#d8b070", 1.8);
  }
  for (auto& mp : s.moles) {
    G::Mole& m = *mp;
    if (m.dead) { if (m.st != "drown") S::grave(c, m.x, m.y, m.col); continue; }
    bool cur = mp == s.cur && !s.over;
    Str pose = m.st == "walk" ? "walk" : m.st == "air" || m.st == "jet" ? "air" : m.st == "rope" ? "rope" : "stand";
    bool showWeapon = cur && s.phase == "play" && !s.used && pose == "stand" && !opt.noWeapon;
    S::MoleOpt mo; mo.t = m.t + m.id; mo.pose = pose; mo.team = m.col; mo.weapon = showWeapon ? s.weapon : ""; mo.aim = s.aim; mo.hurt = m.hp < 30; mo.charge = s.power;
    S::mole(c, m.x, m.y, m.dir, mo);
    if (m.st == "jet") {
      D::rr(c, m.x - m.dir * 12 - 4, m.y - 22, 8, 14, 3, "#9aa0aa", "#1b1410", 1.6);
      if (m.jetUp) D::circle(c, m.x - m.dir * 12, m.y - 4 + drawRng() * 4, 4, "#ffb02a", nullptr);
    }
    if (!opt.noLabels && m.st != "drown") {
      D::text(c, m.name, m.x, m.y - 48, 13, D::TEAM[m.col], Align::Center, D::body(3.5));
      D::TextOpt o = D::body(3.5); o.oc = D::TEAM_D[m.col];
      D::text(c, std::to_string(std::max(0, m.shown)), m.x, m.y - 34, 13, "#fff", Align::Center, o);
    }
    if (cur && (s.phase == "start" || s.phase == "play") && m.st != "drown") {
      double b = std::sin(s.time * 6) * 5;
      c.save(); c.translate(m.x, m.y - 64 + b);
      c.beginPath(); c.moveTo(-8, -10); c.lineTo(8, -10); c.lineTo(0, 2); c.closePath(); c.fillStyle(D::TEAM[m.col]); c.fill(); c.lineWidth(2.5); c.strokeStyle("#1b1410"); c.stroke();
      c.restore();
    }
    // aim
    if (showWeapon && G::WEAPONS.at(s.weapon).aim) {
      G::Pt v = G::aimVec();
      D::reticle(c, m.x + v.x * 70, m.y - 12 + v.y * 70, D::TEAM[m.col]);
      if (s.charging) {
        for (int k = 0; k < 14; k++) {
          if (k / 14.0 > s.power) break;
          double d = 18 + k * 4;
          D::circle(c, m.x + v.x * d, m.y - 12 + v.y * d, 2 + k * 0.45, D::hsl(50 - k * 4, 0.95, 0.55), nullptr);
        }
      }
    }
  }
  drawFx(c, s);
  if (opt.extra) opt.extra(c);
  c.restore();
  water(c, s, cam, true);
  // damage numbers
  c.save(); c.translate(W / 2, H / 2); c.scale(cam.z, cam.z); c.translate(-cam.x, -cam.y);
  for (auto& tx : s.texts) {
    c.globalAlpha(U::clamp((float)(2.2 - tx.t), 0, 1));
    D::TextOpt o = D::head(5); o.oc = tx.oc.empty() ? "#1b1410" : tx.oc.c_str();
    D::text(c, tx.text, tx.x, tx.y, 20, tx.col, Align::Center, o);
  }
  c.restore();
  G::s = prev;
}

/* ================= weapon icons and hints ================= */
const std::map<Str, Str> SHORT = {{"bazooka", "BAZOOKA"}, {"homing", "HOMING"}, {"grenade", "GRENADE"}, {"cluster", "CLUSTER"}, {"shotgun", "SHOTGUN"}, {"bat", "BAT"},
  {"dynamite", "DYNAMITE"}, {"mine", "MINE"}, {"airstrike", "AIR STRIKE"}, {"drill", "DRILL"}, {"torch", "TORCH"}, {"girder", "GIRDER"}, {"teleport", "TELEPORT"},
  {"jetpack", "JETPACK"}, {"rope", "ROPE"}, {"skip", "SKIP"}, {"surrender", "GIVE UP"}};
const std::map<Str, Str> HINT = {{"bazooka", "hold fire for power, the wind pushes it"}, {"homing", "click a target, then fire"},
  {"grenade", "bounces, explodes after the fuse (keys 1–5)"}, {"cluster", "bursts into five bomblets"}, {"shotgun", "two shots in one turn"},
  {"bat", "send a mole flying"}, {"dynamite", "drop it and run"}, {"mine", "explodes when someone comes near"}, {"airstrike", "click where the bombs should fall"},
  {"drill", "digs straight down"}, {"torch", "burns a tunnel ahead"}, {"girder", "click to place a beam, arrows or wheel turn it"}, {"teleport", "click where to go"},
  {"jetpack", "up to fly, fire again to stop"}, {"rope", "fire at the ceiling, swing with left and right, up/down for length, jump to let go"},
  {"skip", "end your turn"}, {"surrender", "your team gives up"}};
void weaponIcon(Canvas& c, const Str& k, double x, double y) {
  c.save(); c.translate(x, y);
  if (k == "skip") D::text(c, "»", 0, 2, 40, "#fff", Align::Center, D::head(5));
  else if (k == "surrender") { c.fillStyle("#fff"); c.fillRect(-2, -18, 3, 34); D::rr(c, 1, -18, 20, 14, 2, "#fff", "#1b1410", 2); }
  else if (k == "jetpack") { D::rr(c, -9, -16, 18, 26, 5, "#9aa0aa", "#1b1410", 2.5); D::circle(c, -4, 14, 4, "#ffb02a", nullptr); D::circle(c, 4, 14, 4, "#ffb02a", nullptr); }
  else if (k == "airstrike") {
    c.save(); c.rotate(0.3); D::rr(c, -20, -5, 34, 10, 4, "#7a8aa0", "#1b1410", 2); D::rr(c, -6, -14, 8, 28, 3, "#7a8aa0", "#1b1410", 2); c.restore();
    D::circle(c, 10, 14, 4, "#3a3a42", "#1b1410", 1.5);
  } else if (k == "teleport") { for (int i = 0; i < 3; i++) D::circle(c, 0, 0, 6 + i * 6, nullptr, rgba(140, 220, 255, (float)(1 - i * 0.25)), 3); }
  else if (k == "girder") { c.save(); c.rotate(-0.4); D::rr(c, -24, -5, 48, 10, 2, "#c84a3a", "#1b1410", 2.5); c.restore(); }
  else if (k == "mine") { c.scale(2, 2); S::mine(c, 0, 4, 0, true, false); }
  else { c.scale(1.6, 1.6); c.translate(-8, 0); S::weapon(c, k, 0, 0); }
  c.restore();
}

/* ================= the match state ================= */
struct Play : State {
  View::Cam cam{1200, 500, 0.8};
  bool menu = false, wmenu = false;
  double manual = 0, t = 0, endT = 0, msgT = 0;
  Str msg;
  const char* msgCol = nullptr;
  std::vector<Btn> menuBtns;
  struct Drag { double x, y, cx, cy; bool moved; };
  std::optional<Drag> drag;
  G::Cfg cfg;
  bool frozen = false;  // test runs: a still scene

  Sim& sim() { return *match; }
  bool human() { Sim& s = sim(); return s.teams[s.team]->ctrl == "human" && !s.over; }
  G::Pt toWorld(double x, double y) { return {(x - W / 2) / cam.z + cam.x, (y - H / 2) / cam.z + cam.y}; }

  void enter(const Arg& a) override {
    if (a.cfg) {
      cfg = *a.cfg;
      match = G::start(cfg);
      G::s = match.get();
      match->on = [this](const Str& type, const G::Ev& d) { onEvent(type, d); };
      AI::reset();
      Sim& s = sim();
      cam = {s.cur->x, s.cur->y - 80, 1.1};
      menu = false; wmenu = false; manual = 0; t = 0; endT = 0; msgT = 0;
      A::playSong(s.t->themeId);
      announce();
    }
    G::s = match.get();
  }
  void pause() { if (!menu) { menu = true; wmenu = false; buildMenu(); } }
  void announce() {
    Sim& s = sim();
    G::Team& team = *s.teams[s.team];
    msg = team.name + " · " + s.cur->name; msgCol = D::TEAM[team.col]; msgT = 2.4;
  }
  void flash(const Str& text) { msg = text; msgCol = C::gold; msgT = 2.2; }
  void onEvent(const Str& type, const G::Ev& d) {
    Sim& s = sim();
    A::SayOpt q;
    auto say = [](const Str& text, A::SayOpt o) { A::say(text, o); };
    if (type == "turn") {
      announce(); A::sfx("turn");
      if (s.teams[s.team]->ctrl == "human") say(s.cur->name + ", your turn", q);
      manual = 0; wmenu = false;
    } else if (type == "hurt") {
      if (d.dmg >= 30 && U::random() < 0.5f) { A::SayOpt o; o.gap = 1.5f; o.interrupt = false; o.pitch = 1.6f; say(U::pick(Strs{"Ouch!", "Oof!", "Hey!", "Ow!"}), o); }
    } else if (type == "splash") {
      A::sfx("splash");
      if (d.m) { A::SayOpt o; o.gap = 0.8f; o.pitch = 1.6f; say(U::pick(Strs{"Help!", "Glub!", "Can't swim!"}), o); }
    } else if (type == "drillTick") A::sfx("drill");
    else if (type == "torchTick") A::sfx("torch");
    else if (type == "teleport") {
      A::sfx("teleport");
      for (auto p : {d.from, d.to})
        for (int i = 0; i < 4; i++) { G::Fx f; f.k = "tele"; f.x = p.x; f.y = p.y - 12; f.t = -i * 0.08; f.life = 0.5; s.fx.push_back(f); }
    } else if (type == "airstrike") { A::sfx("whoosh"); say("Air strike!", q); }
    else if (type == "target") A::sfx("menuMove");
    else if (type == "needTarget") { A::sfx("deny"); flash("Click a target first"); }
    else if (type == "sudden") { A::playSong("sudden"); say("Sudden death!", q); flash("Sudden death – the sea is rising!"); }
    else if (type == "surrender") say("We give up!", q);
    else if (type == "over") {
      endT = 0;
      if (d.team) { A::jingle("win"); say(d.team->name + " win!", q); } else A::jingle("fail");
    } else if (type == "launch" || type == "throw" || type == "bounce" || type == "boom" || type == "bigboom" || type == "smallboom" || type == "shot" || type == "whack" ||
               type == "fuse" || type == "jump" || type == "land" || type == "ouch" || type == "die" || type == "crate" || type == "pickup" || type == "heal" ||
               type == "jet" || type == "rope" || type == "girder" || type == "beep" || type == "armed" || type == "hurry" || type == "deny")
      A::sfx(type);
  }

  /* ---------- weapon menu ---------- */
  struct Cell { Str k; double x, y, w, h; };
  std::vector<Cell> weaponGrid() {
    const Strs& list = G::WEAPON_ORDER;
    int cols = 6;
    double bw = 92, bh = 84, x0 = W - cols * (bw + 6) - 24, y0 = 90;
    std::vector<Cell> out;
    for (size_t i = 0; i < list.size(); i++) out.push_back({list[i], x0 + (i % cols) * (bw + 6), y0 + std::floor(i / (double)cols) * (bh + 6), bw, bh});
    return out;
  }
  int cellAt(const std::vector<Cell>& g) { for (size_t i = 0; i < g.size(); i++) if (inR(I::mouse, g[i].x, g[i].y, g[i].w, g[i].h)) return (int)i; return -1; }

  /* ---------- pause menu ---------- */
  void buildMenu() {
    double x = W / 2 - 170;
    auto mk = [](double x, double y, double w, double h, const Str& l, const char* col, std::function<void()> act) { Btn b; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.label = l; b.color = col; b.act = std::move(act); return b; };
    menuBtns = {
      mk(x, 240, 340, 62, "Resume", nullptr, [this] { menu = false; }),
      mk(x, 316, 340, 62, "Options", C::blue, [] { Arg a; a.back = "play"; ::Main::setState("options", a); }),
      mk(x, 392, 340, 62, "How to play", C::blue, [] { Arg a; a.back = "play"; ::Main::setState("help", a); }),
      mk(x, 468, 340, 62, "Quit match", C::red, [this] { menu = false; ::Main::setState("setup"); }),
    };
  }

  /* ---------- input ---------- */
  void input(double dtf) override {
    if (frozen) return;
    double dt = dtf;
    Sim& s = sim();
    G::s = &s;
    auto& m = I::mouse;
    if (menu) {
      if (I::hit("menu") || I::hit("back")) { menu = false; A::sfx("menuBack"); return; }
      UI::runButtons(menuBtns);
      return;
    }
    if (I::hit("menu")) { if (wmenu) wmenu = false; else pause(); return; }
    // zoom
    if (m.wheel && !(human() && s.weapon == "girder")) cam.z = U::clamp((float)(cam.z * (m.wheel < 0 ? 1.1 : 1 / 1.1)), 0.45f, 1.8f);
    if (I::held("zoomIn")) cam.z = U::clamp((float)(cam.z * (1 + dt)), 0.45f, 1.8f);
    if (I::held("zoomOut")) cam.z = U::clamp((float)(cam.z * (1 - dt)), 0.45f, 1.8f);
    if (I::pad.rx || I::pad.ry) { cam.x += I::pad.rx * 600 * dt / cam.z; cam.y += I::pad.ry * 600 * dt / cam.z; manual = 3; }
    if (s.over) { if (endT > 2 && (m.clicked || I::hit("fire") || I::hit("jump"))) ::Main::setState("results"); return; }
    if (!human()) { panDrag(); return; }
    const G::MoleP& cur = s.cur;
    // weapon menu
    if (I::hit("weapons") || m.rclicked) { wmenu = !wmenu; A::sfx(wmenu ? "menuOk" : "menuBack"); }
    if (wmenu) {
      auto grid = weaponGrid();
      if (m.clicked) {
        int hit = cellAt(grid);
        if (hit >= 0) { if (G::setWeapon(grid[hit].k)) { A::sfx("menuOk"); wmenu = false; } else A::sfx("deny"); }
        else wmenu = false;
        m.clicked = false;
      }
      // keyboard and gamepad move through the grid
      const char* names[4] = {"left", "right", "up", "down"};
      const int DIR[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
      for (int d = 0; d < 4; d++) {
        if (!I::hit(names[d])) continue;
        int i = cellAt(grid);
        if (i < 0) i = (int)(std::find(G::WEAPON_ORDER.begin(), G::WEAPON_ORDER.end(), s.weapon) - G::WEAPON_ORDER.begin());
        int ni = std::max(0, std::min((int)grid.size() - 1, i + DIR[d][0] + DIR[d][1] * 6));
        m.x = (float)(grid[ni].x + grid[ni].w / 2); m.y = (float)(grid[ni].y + grid[ni].h / 2);
        A::sfx("menuMove");
      }
      if (I::hit("jump") || I::hit("fire")) {
        int hit = cellAt(grid);
        if (hit >= 0 && G::setWeapon(grid[hit].k)) { A::sfx("menuOk"); wmenu = false; }
      }
      return;
    }
    // movement and aim
    double padX = std::fabs(I::pad.axes[0]) > 0.5 ? (I::pad.axes[0] > 0 ? 1 : -1) : 0, padY = std::fabs(I::pad.axes[1]) > 0.3 ? I::pad.axes[1] : 0;
    int dir = 0;
    if (I::keys.count("ArrowLeft") || I::pad.buttons[14] || padX < 0) dir = -1;
    if (I::keys.count("ArrowRight") || I::pad.buttons[15] || padX > 0) dir = 1;
    double ay = 0;
    if (I::keys.count("ArrowUp") || I::pad.buttons[12]) ay = -1;
    if (I::keys.count("ArrowDown") || I::pad.buttons[13]) ay = 1;
    if (padY) ay = padY;
    if (cur->st == "rope") {
      if (dir) G::walk(dir, dt);
      if (ay) G::ropeLen(ay * 120 * dt);
    } else if (cur->st == "jet") {
      if (ay < 0) G::jetUp();
      if (I::keys.count("ArrowUp")) G::jetUp();
      if (dir) G::walk(dir, dt);
    } else {
      if (dir) G::walk(dir, dt);
      if (ay) {
        if (s.weapon == "girder") s.girderAng = s.girderAng + ay * 1.5 * dt;
        else G::aimBy(ay * 1.3 * dt);
      }
    }
    if (I::pressed.count("Enter") || I::pressed.count("NumpadEnter") || I::pad.pressed.count(0)) G::jump(false);
    if (I::hit("flip")) G::jump(true);
    for (int k = 1; k <= 5; k++) if (I::pressed.count("Digit" + std::to_string(k))) { s.fuse = k; A::sfx("tick"); }
    // fire
    bool fireDown = I::keys.count("Space") || I::pad.buttons[2];
    if (I::pressed.count("Space") || I::pad.pressed.count(2)) { if (s.tool) G::stopTool(); else G::firePress(); }
    if (s.charging) { if (fireDown) G::chargeTick(dt); else G::fireRelease(); }
    // targets with the mouse (or the cursor moved by the stick)
    const G::Weapon& w = G::WEAPONS.at(s.weapon);
    if (w.target && m.clicked && !m.synthetic) {
      G::Pt p = toWorld(m.x, m.y);
      if (!G::setTarget(p.x, p.y)) A::sfx("deny");
      m.clicked = false;
    } else if (w.target && (I::pad.pressed.count(0) || m.synthetic) && I::lastDevice != "mouse") {
      G::Pt p = toWorld(m.x, m.y);
      G::setTarget(p.x, p.y);
    }
    if (s.weapon == "girder" && m.wheel) s.girderAng = s.girderAng + m.wheel * 0.2;
    if (!w.target) panDrag();
  }
  // drag the map to look around
  void panDrag() {
    auto& m = I::mouse;
    if (m.clicked && !m.synthetic && m.y < H - 10) drag = Drag{m.x, m.y, cam.x, cam.y, false};
    if (drag) {
      if (!m.down) { drag.reset(); return; }
      double dx = m.x - drag->x, dy = m.y - drag->y;
      if (std::fabs(dx) + std::fabs(dy) > 6) drag->moved = true;
      if (drag->moved) { cam.x = drag->cx - dx / cam.z; cam.y = drag->cy - dy / cam.z; manual = 3; }
    }
  }

  void update(double dtf) override {
    if (frozen) return;
    double dt = dtf;
    Sim& s = sim();
    G::s = &s;
    t += dt;
    if (menu) return;
    if (msgT > 0) msgT -= dt;
    if (s.over) endT += dt;
    AI::update(dt);
    if (s.charging && !human()) G::chargeTick(dt);
    G::update(dt);
    // camera follows what matters, unless the player looks around
    manual -= dt;
    G::Focus& f0 = s.focus;
    if (!f0.empty() && f0.gone()) f0 = G::Focus();
    if (f0.hasHold()) { f0.hold -= dt; if (f0.hold <= 0) s.focus = G::Focus(); }
    G::Focus f = s.focus;
    if (f.empty() && s.cur) f = G::Focus::of(s.cur);
    if (!f.empty() && manual <= 0) {
      double tx = f.fx(), ty = f.fy() - 60, k = std::min(1.0, dt * 4);
      cam.x += (tx - cam.x) * k; cam.y += (ty - cam.y) * k;
    }
    double vw = W / 2 / cam.z, vh = H / 2 / cam.z;
    cam.x = clampJS(cam.x, vw - 200, s.t->w - vw + 200);
    cam.y = clampJS(cam.y, vh - 300, T::H - vh + 40);
  }

  /* ---------- drawing ---------- */
  void draw(Canvas& c) override {
    Sim& s = sim();
    G::s = &s;
    auto& m = I::mouse;
    double sh = s.shake * 8;
    c.save();
    if (sh) { double dx = drand(-sh, sh), dy = drand(-sh, sh); c.translate(dx, dy); }
    const G::Weapon& w = G::WEAPONS.at(s.weapon);
    View::Opt o;
    o.extra = [&](Canvas& cc) {
      // previews for targeted tools
      if (!human() || wmenu || menu || !G::canFire()) return;
      G::Pt p = toWorld(m.x, m.y);
      if (s.weapon == "girder") {
        double a = s.girderAng, L = 46;
        bool ok = std::hypot(p.x - s.cur->x, p.y - s.cur->y) <= 260;
        cc.save(); cc.globalAlpha(0.6); cc.translate(p.x, p.y); cc.rotate(a);
        D::rr(cc, -L, -4.5, L * 2, 9, 2, ok ? "#c84a3a" : "#777", "#1b1410", 2); cc.restore();
        D::circle(cc, s.cur->x, s.cur->y - 10, 260, nullptr, "rgba(255,255,255,0.25)", 2);
      } else if (w.target) {
        D::reticle(cc, p.x, p.y, s.weapon == "teleport" ? "#8ae0ff" : "#ff6a4a");
        if (s.target) D::reticle(cc, s.target->x, s.target->y, "#ffd13a");
      }
    };
    View::drawWorld(c, s, cam, o);
    c.restore();
    drawHud(c);
    if (wmenu) drawWeapons(c);
    if (menu) {
      c.fillStyle("rgba(10,8,6,0.6)"); c.fillRect(0, 0, W, H);
      D::PanelOpt po; po.title = "Paused";
      D::panel(c, W / 2 - 220, 150, 440, 420, po);
      UI::drawButtons(c, menuBtns);
    }
    if (I::lastDevice != "mouse") D::hand(c, m.x, m.y);
  }
  void drawHud(Canvas& c) {
    Sim& s = sim();
    G::Team& team = *s.teams[s.team];
    // turn clock
    int tt = std::max(0, (int)std::ceil(s.turnT));
    D::circle(c, 56, H - 56, 38, s.phase == "retreat" ? "#c84a3a" : D::TEAM[team.col], "#1b1410", 5);
    D::text(c, s.phase == "settle" || s.phase == "start" ? "…" : std::to_string(tt), 56, H - 52, 34, "#fff", Align::Center, D::head(6));
    // weapon
    int inv = team.inv[s.weapon];
    Str wtxt = G::WEAPONS.at(s.weapon).name + (inv == G::INF ? "" : " ×" + std::to_string(inv));
    if (G::WEAPONS.at(s.weapon).fuse) wtxt += "  · fuse " + std::to_string(s.fuse) + "s";
    if (s.weapon == "shotgun" && s.shotsLeft) wtxt += "  · 1 shot left";
    if (team.ctrl == "human") D::text(c, wtxt, 110, H - 64, 24, C::paper, Align::Left, D::head(6));
    D::text(c, team.ctrl == "human" ? "W / right click: weapons" : team.name + " is thinking…", 110, H - 36, 17, C::dim, Align::Left, D::body(4));
    // wind
    double wx = W - 230, wy = H - 44;
    D::rr(c, wx, wy - 14, 200, 28, 10, "rgba(20,20,30,0.75)", "#1b1410", 3);
    double wl = (s.wind / 100.0) * 94;
    c.fillStyle(s.wind < 0 ? "#7ad0ff" : "#ff9a5a");
    c.fillRect(wx + 100 + std::min(0.0, wl), wy - 8, std::fabs(wl), 16);
    D::line(c, wx + 100, wy - 12, wx + 100, wy + 12, "#fff", 2);
    D::text(c, "WIND", wx + 100, wy - 26, 14, C::paper, Align::Center, D::body(4));
    // team health bars
    double bw = 180;
    double bx = W / 2 - (s.teams.size() * (bw + 12)) / 2;
    for (auto& tm : s.teams) {
      int hp = 0;
      for (auto& q : tm->moles) hp += q->dead ? 0 : std::max(0, q->shown);
      double mx = tm->moles.size() * (s.cfg.hp ? s.cfg.hp : 100);
      D::rr(c, bx, H - 34, bw, 22, 8, "rgba(20,20,30,0.75)", "#1b1410", 3);
      if (hp > 0) D::rr(c, bx + 3, H - 31, std::max(6.0, (bw - 6) * hp / mx), 16, 6, D::TEAM[tm->col], nullptr);
      D::text(c, tm->name, bx + bw / 2, H - 23, 14, "#fff", Align::Center, D::body(4));
      if (tm.get() == &team && !s.over) D::rr(c, bx - 3, H - 37, bw + 6, 28, 10, nullptr, "#fff", 2);
      bx += bw + 12;
    }
    // messages
    if (msgT > 0) {
      c.globalAlpha(U::clamp((float)(msgT * 2), 0, 1));
      D::text(c, msg, W / 2, 56, 34, msgCol ? msgCol : C::gold, Align::Center, D::head(8));
      c.globalAlpha(1);
    }
    if (s.sudden) D::text(c, "SUDDEN DEATH", W / 2, 20, 16, "#ff6a4a", Align::Center, D::body(4));
    if (s.over) {
      double a = std::min(1.0, endT * 1.5);
      c.globalAlpha(a);
      G::Team* win = s.winner;
      D::text(c, win ? win->name + " win!" : "Nobody wins!", W / 2, H / 2 - 30, 72, win ? D::TEAM[win->col] : C::paper, Align::Center, D::head(12));
      if (endT > 2) D::text(c, "Click to continue", W / 2, H / 2 + 40, 26, C::paper, Align::Center, D::body(6));
      c.globalAlpha(1);
    }
  }
  void drawWeapons(Canvas& c) {
    Sim& s = sim();
    G::Team& team = *s.teams[s.team];
    auto grid = weaponGrid();
    double x0 = grid[0].x - 16, y0 = grid[0].y - 56, y1 = grid.back().y;
    D::PanelOpt po; po.title = "Weapons"; po.tsize = 28;
    D::panel(c, x0, y0, 6 * 98 + 26, std::ceil(grid.size() / 6.0) * 90 + 74, po);
    const Cell* hover = nullptr;
    for (auto& b : grid) {
      int n = team.inv[b.k];
      bool dis = !(n > 0), hov = inR(I::mouse, b.x, b.y, b.w, b.h), sel = s.weapon == b.k;
      if (hov) hover = &b;
      D::rr(c, b.x, b.y, b.w, b.h, 12, sel ? "#4a5a80" : hov ? "#3e4c6c" : "#1d2638", sel ? C::gold : "#1b1410", sel ? 4 : 3);
      c.save(); c.globalAlpha(dis ? 0.3 : 1);
      weaponIcon(c, b.k, b.x + b.w / 2, b.y + 38);
      c.restore();
      D::text(c, n == G::INF ? "∞" : std::to_string(n), b.x + b.w - 10, b.y + 14, 15, dis ? C::faint : "#fff", Align::Right, D::body(3));
      D::text(c, SHORT.at(b.k), b.x + b.w / 2, b.y + b.h - 13, 13, dis ? C::faint : C::paper, Align::Center, D::body(3));
    }
    if (hover) D::text(c, G::WEAPONS.at(hover->k).name + " – " + HINT.at(hover->k), x0 + 14, y1 + 112, 17, C::gold, Align::Left, D::body(4));
  }
};

static Play* thePlay = nullptr;
State* makePlay() { return thePlay = new Play(); }
void UI::pausePlay() { if (thePlay && match) thePlay->pause(); }
bool UI::playActive() { return thePlay && ::Main::state == "play" && !thePlay->menu; }
// the pause menu is open, or the options or the help opened from it
bool UI::paused() {
  if (!thePlay) return false;
  if (::Main::state == "play") return thePlay->menu;
  return (::Main::state == "options" || ::Main::state == "help") && thePlay->menu;
}
void UI::reopenMenu() { if (thePlay) thePlay->buildMenu(); }
void Test::freezePlay(double x, double y, double z) { if (!thePlay) return; thePlay->frozen = true; thePlay->cam = {x, y, z}; thePlay->msgT = 0; }
}  // namespace MM
