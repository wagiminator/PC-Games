// PEARL PANIC (native): the level screen (js/play.js) – drawing the chains, aiming and shooting, HUD, pause menu.
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace PP {
namespace I = Input;
static bool inR(const Input::Mouse& m, const Btn& b) { return m.x >= b.x && m.x <= b.x + b.w && m.y >= b.y && m.y <= b.y + b.h; }
static Btn PAUSE() { Btn b; b.x = W - 64; b.y = 10; b.w = 52; b.h = 46; return b; }
static const double TURN = 2.6;  // keyboard turning speed (rad/s)
static U::Rng drawRng(777);

struct Play : State {
  bool menu = false;
  double t = 0, endT = 0, introT = 0, blinkT = 2, ouch = 0;
  bool dangerOn = false;
  int idx = 0;
  std::vector<Btn> menuBtns;
  bool frozen = false;  // test runs: a still scene

  void enter(const Arg& a) override {
    if (a.idx >= 0) { idx = a.idx; begin(std::nullopt); }
    menu = false;
  }
  void begin(std::optional<G::Keep> keep) {
    G::on = [this](const Str& t, const G::Ev& d) { event(t, d); };
    G::Sim& s = G::start(idx, keep);
    S::resetTracks();
    t = 0; endT = 0; introT = 3; blinkT = 2; dangerOn = false; ouch = 0;
    A::playSong(s.world->song);
    A::say(s.lv->name);
    auto& m = I::mouse;
    if (I::lastDevice != "mouse") { m.x = (float)s.shooter.x; m.y = (float)(s.shooter.y - 200); }
    G::aimAt(m.x, m.y);
    if (std::hypot(m.x - s.shooter.x, m.y - s.shooter.y) < 30) s.shooter.ang = -M_PI / 2;
  }
  void pause() { if (!menu && G::s && !G::s->over) { menu = true; buildMenu(); } }

  void event(const Str& t, const G::Ev& d) {
    if (t == "pop") {
      A::sfx("pop", d.combo);
      if (d.combo) {
        A::sfx("combo", d.combo);
        if (d.combo >= 2) { A::SayOpt o; o.gap = 0.9f; A::say(d.combo >= 4 ? "Incredible!" : d.combo >= 3 ? "Fantastic!" : "Combo!", o); }
      } else if (d.n >= 5) { A::SayOpt o; o.gap = 1.5f; A::say("Great!", o); }
    } else if (t == "power") { A::sfx(d.kind); A::say(S::POWER_NAME.at(d.kind)); }
    else if (t == "life") { A::sfx("life"); A::say("Extra life!"); }
    else if (t == "dying") { A::stopMusic(); A::sfx("slurp"); }
    else if (t == "lost") A::sfx("lose");
    else if (t == "clear") { A::jingle("win"); A::say(d.over && d.over->ace ? "Ace time!" : "Level clear!"); }
    else if (t == "shoot" || t == "swap" || t == "insert" || t == "clack" || t == "coin") A::sfx(t);
  }

  /* ---------- pause menu ---------- */
  void buildMenu() {
    double x = W / 2 - 170;
    auto mk = [](double x, double y, double w, double h, const Str& l, const char* col, std::function<void()> act) { Btn b; b.x = (float)x; b.y = (float)y; b.w = (float)w; b.h = (float)h; b.label = l; b.color = col; b.act = std::move(act); return b; };
    menuBtns = {
      mk(x, 230, 340, 62, "Resume", nullptr, [this] { menu = false; }),
      mk(x, 306, 340, 58, "Restart level", C::blue, [this] { menu = false; begin(std::nullopt); }),
      mk(x, 376, 340, 58, "Options", C::blue, [] { Arg a; a.back = "play"; ::Main::setState("options", a); }),
      mk(x, 446, 340, 58, "How to play", C::blue, [] { Arg a; a.back = "play"; ::Main::setState("help", a); }),
      mk(x, 530, 340, 58, "Quit to map", C::red, [this] { menu = false; G::on = nullptr; Arg a; a.idx = idx; ::Main::setState("map", a); }),
    };
    menuBtns[4].back = true;
    if (I::lastDevice != "mouse") { const Btn& b = menuBtns[0]; I::mouse.x = b.x + b.w / 2; I::mouse.y = b.y + b.h / 2; }
  }

  /* ---------- controls ---------- */
  void input(double dt) override {
    if (frozen) return;
    G::Sim& s = *G::s;
    auto& m = I::mouse;
    auto& pad = I::pad;
    if (menu) {
      if (I::hit("menu") || (I::hit("back") && !m.synthetic)) { menu = false; A::sfx("menuBack"); return; }
      UI::runButtons(menuBtns);
      return;
    }
    if (I::hit("menu") || (m.clicked && inR(m, PAUSE()))) { m.clicked = false; A::sfx("menuOk"); pause(); return; }
    if (s.over || s.dying) return;
    G::Shooter& sh = s.shooter;
    // aiming: the pointer, the arrow keys, or a stick
    if (m.moved && I::lastDevice == "mouse") G::aimAt(m.x, m.y);
    int turn = 0;
    if (I::keys.count("ArrowLeft") || I::keys.count("ArrowUp") || pad.buttons[14]) turn -= 1;
    if (I::keys.count("ArrowRight") || I::keys.count("ArrowDown") || pad.buttons[15]) turn += 1;
    if (turn) { G::turn(turn * TURN * dt * (I::keys.count("ShiftLeft") ? 0.35 : 1)); syncCursor(); }
    double ax0 = 0, ax1 = 0;
    if (pad.connected) {
      if (std::fabs(pad.rx) + std::fabs(pad.ry) > 0.5) { ax0 = pad.rx; ax1 = pad.ry; } else { ax0 = pad.axes[0]; ax1 = pad.axes[1]; }
    }
    if (std::hypot(ax0, ax1) > 0.5) { sh.ang = std::atan2(ax1, ax0); syncCursor(); }
    // fire and swap
    bool tapPuffer = m.clicked && !m.synthetic && std::hypot(m.x - sh.x, m.y - sh.y) < 56;
    if (I::hit("swap") || m.rclicked || tapPuffer) { G::swap(); m.clicked = false; }
    if (I::hit("fire") || (m.clicked && !m.synthetic)) {
      if (m.clicked && !m.synthetic) G::aimAt(m.x, m.y);
      G::fire();
    }
  }
  // the gamepad and the keys move an aiming cursor along the aim
  void syncCursor() {
    const G::Shooter& sh = G::s->shooter;
    I::mouse.x = (float)(sh.x + std::cos(sh.ang) * 160); I::mouse.y = (float)(sh.y + std::sin(sh.ang) * 160);
  }

  void update(double dt) override {
    if (menu || frozen) return;
    G::Sim& s = *G::s;
    t += dt;
    introT = std::max(0.0, introT - dt);
    blinkT -= dt; if (blinkT < -0.12) blinkT = U::rand(2, 5);
    // the gamepad's left stick moves the cursor; the puffer follows it
    if (I::lastDevice == "pad" && std::hypot(I::pad.axes[0], I::pad.axes[1]) > 0.2 && !(std::fabs(I::pad.rx) + std::fabs(I::pad.ry) > 0.5)) {
      if (std::hypot(I::mouse.x - s.shooter.x, I::mouse.y - s.shooter.y) > 20) G::aimAt(I::mouse.x, I::mouse.y);
    }
    G::update(dt);
    if (!G::s) return;
    // danger: heartbeat and the fast song
    if (!s.over && !s.dying) {
      if (s.danger > 0.8) { A::sfx("danger"); if (!dangerOn) { dangerOn = true; A::playSong("danger"); } }
      else if (dangerOn && s.danger < 0.7) { dangerOn = false; A::playSong(s.world->song); }
    }
    if (s.over) {
      endT += dt;
      if (s.over->win && endT > 2.6) finish();
      else if (!s.over->win && endT > 1.8) {
        if (s.over->out) finish();
        else { G::Keep k; k.score = 0; k.lives = s.lives; k.deaths = s.deaths + 1; begin(k); ouch = 2; }
      }
    }
  }
  void finish() {
    G::Sim& s = *G::s;
    const G::Over& o = *s.over;
    G::on = nullptr;
    bool newBest = false, unlocked = false;
    if (o.win) {
      Str bk = "best." + std::to_string(s.idx), sk = "stars." + std::to_string(s.idx);
      if (!Store::has(bk) || s.score > Store::getNum(bk, 0)) { Store::set(bk, (double)s.score); newBest = true; }
      Store::set(sk, (double)std::max((int)Store::getNum(sk, 0), o.stars));
      int un = (int)Store::getNum("unlocked", 0);
      if (s.idx + 1 > un && s.idx + 1 < (int)LEVELS.size()) { Store::set("unlocked", (double)(s.idx + 1)); unlocked = true; }
    }
    Arg a; a.idx = s.idx; a.win = o.win; a.score = s.score; a.over = std::make_shared<G::Over>(o); a.newBest = newBest; a.unlocked = unlocked;
    ::Main::setState("results", a);
  }

  /* ---------- drawing ---------- */
  void drawChains(Canvas& c, G::Sim& s) {
    for (auto& tr : s.tracks)
      for (auto& q : tr.balls) {
        if (q.vd < -18) continue;
        G::Pos p = G::pos(tr, q.vd);
        double x = p.x, y = p.y;
        if (q.ins > 0 && q.from) { double k = U::ease((float)q.ins); x += (q.fromX - x) * k; y += (q.fromY - y) * k; }
        // pearls rise out of the spout
        double sc = q.vd < 18 ? std::max(0.2, std::min(1.0, (q.vd + 18) / 36)) : 1;
        S::PearlOpt po; po.power = q.power; po.glow = !q.power.empty() ? s.t : 0; po.scale = sc;
        S::pearl(c, x, y, q.c, q.roll * 0.5, po);
      }
  }
  void drawClams(Canvas& c, G::Sim& s) {
    for (auto& tr : s.tracks) {
      const G::Pos& p = tr.end;
      double front = !tr.balls.empty() ? tr.balls.back().d / tr.path.len : 0;
      double open = s.dying ? 1 : std::max(0.0, std::min(1.0, (front - 0.55) / 0.4)) * (0.85 + std::sin(s.t * 8) * 0.15 * (front > 0.8 ? 1 : 0));
      S::clam(c, p.x, p.y, p.a, open, s.t);
    }
  }
  void drawAim(Canvas& c, G::Sim& s) {
    const G::Shooter& sh = s.shooter;
    if (s.over || s.dying) return;
    double mx = sh.x + std::cos(sh.ang) * 48, my = sh.y + std::sin(sh.ang) * 48;
    G::Ray r = G::ray(mx, my, sh.ang);
    if (s.aimT > 0) {
      // a laser in the colour of the pearl
      c.save();
      c.globalAlpha(0.5 + 0.2 * std::sin(s.t * 20));
      D::line(c, mx, my, r.x, r.y, G::COLORS[sh.cur], 8);
      D::line(c, mx, my, r.x, r.y, "#fff", 2.5);
      c.restore();
      D::circle(c, r.x, r.y, 9, "#fff", G::COLORS[sh.cur], 4);
    } else {
      // a short dotted guide
      double len = std::min(r.d, 170.0);
      c.fillStyle("rgba(255,255,255,0.6)");
      for (double d = 14; d < len; d += 16) {
        double k = 1 - d / 190;
        c.globalAlpha(k);
        c.beginPath(); c.arc(mx + std::cos(sh.ang) * d, my + std::sin(sh.ang) * d, 3, 0, U::TAU); c.fill();
      }
      c.globalAlpha(1);
    }
  }
  void drawShots(Canvas& c, G::Sim& s) {
    for (auto& sh : s.shots) {
      // a little trail of bubbles
      for (int k = 1; k <= 3; k++) D::circle(c, sh.x - sh.vx * 0.012 * k, sh.y - sh.vy * 0.012 * k, 6 - k * 1.4, "rgba(255,255,255,0.35)", nullptr);
      S::pearl(c, sh.x, sh.y, sh.c, 0);
    }
  }
  void drawFx(Canvas& c, G::Sim& s) {
    for (auto& p : s.fx) {
      double k = p.t / p.life;
      if (p.k == "bit") D::circle(c, p.x, p.y, p.r * (1 - k * 0.6), p.col, nullptr);
      else if (p.k == "ring") {
        bool big = p.col == "#fff2b0";
        c.globalAlpha(1 - k); D::circle(c, p.x, p.y, 10 + k * (big ? 110 : 30), nullptr, p.col, big ? 8 : 4); c.globalAlpha(1);
      } else if (p.k == "bubble") { c.globalAlpha(1 - k); D::circle(c, p.x, p.y, p.r, nullptr, "rgba(255,255,255,0.8)", 1.5); c.globalAlpha(1); }
    }
    for (auto& x : s.texts) {
      c.globalAlpha(U::clamp((float)(1.4 - x.t), 0, 1));
      D::text(c, x.text, x.x, x.y, x.big ? 34 : 26, x.col, Align::Center, D::head(6));
      c.globalAlpha(1);
    }
  }
  static void lifeIcon(Canvas& c, double x, double y) {
    c.save(); c.translate(x, y); c.scale(0.3, 0.3);
    S::puffer(c, 0, 0, 0);
    c.restore();
  }
  void hud(Canvas& c, G::Sim& s) {
    // score and level
    D::rr(c, 14, 10, 300, 48, 16, "rgba(5,40,60,0.7)", "#bff0ff", 2.5);
    D::text(c, U::fmt(s.score), 34, 36, 32, C::gold, Align::Left, D::head(6));
    const Level& lv = *s.lv;
    int wi = lv.world, first = 0;
    while (LEVELS[first].world != wi) first++;
    int li = s.idx - first;
    D::rr(c, W / 2 - 190, 10, 380, 48, 16, "rgba(5,40,60,0.7)", "#bff0ff", 2.5);
    // progress: how many pearls are still to come
    double pr = G::progress();
    D::rr(c, W / 2 - 170, 40, 340, 10, 5, "rgba(0,0,0,0.4)", nullptr);
    D::rr(c, W / 2 - 170, 40, std::max(10.0, 340 * pr), 10, 5, pr >= 1 ? C::green : C::gold, nullptr);
    D::text(c, std::to_string(wi + 1) + "-" + std::to_string(li + 1) + "  " + lv.name, W / 2, 25, 22, C::paper, Align::Center, D::head(5));
    // lives
    D::rr(c, W - 244, 10, 168, 48, 16, "rgba(5,40,60,0.7)", "#bff0ff", 2.5);
    int n = std::min(s.lives, 5);
    for (int i = 0; i < n; i++) lifeIcon(c, W - 220 + i * 30, 34);
    if (s.lives > 5) D::text(c, "×" + std::to_string(s.lives), W - 90, 34, 22, C::paper, Align::Right, D::head(5));
    // pause button
    Btn pb = PAUSE();
    D::BtnOpt bo; bo.color = C::blue;
    D::button(c, pb, inR(I::mouse, pb), bo);
    c.fillStyle("#fff"); c.fillRect(pb.x + 17, pb.y + 13, 6, 20); c.fillRect(pb.x + 29, pb.y + 13, 6, 20);
    // power timers
    double px = 30;
    struct PT { const char* k; double t, max; };
    const PT pts[3] = {{"slow", s.slowT, 7}, {"back", s.backT, 2.6}, {"aim", s.aimT, 12}};
    for (auto& p : pts) {
      if (p.t <= 0) continue;
      D::circle(c, px, H - 34, 22, "rgba(5,40,60,0.75)", "#bff0ff", 2.5);
      c.beginPath(); c.moveTo(px, H - 34); c.arc(px, H - 34, 19, -M_PI / 2, -M_PI / 2 + U::TAU * (p.t / p.max)); c.closePath(); c.fillStyle("rgba(255,214,90,0.5)"); c.fill();
      S::powerIcon(c, p.k, px, H - 34, 1.1);
      px += 54;
    }
    // combo
    if (s.combo > 0 && !s.over) D::text(c, "Combo ×" + std::to_string(s.combo + 1), W - 24, H - 30, 28, C::gold, Align::Right, D::head(6));
  }
  void draw(Canvas& c) override {
    G::Sim& s = *G::s;
    S::world(c, *s.world, t);
    if (s.danger > 0.8 && !s.over) { c.fillStyle(rgba(255, 40, 40, (float)(0.08 + 0.06 * std::sin(t * 8)))); c.fillRect(0, 0, W, H); }
    S::tracks(c, s);
    drawClams(c, s);
    for (auto& cn : s.coins) S::coin(c, cn.x, cn.y, cn.t, std::max(0.0, std::min(1.0, cn.life - cn.t)));
    drawChains(c, s);
    drawAim(c, s);
    drawShots(c, s);
    const G::Shooter& sh = s.shooter;
    S::PufferOpt po; po.t = t; po.kick = sh.kick; po.cur = s.over || s.dying ? -1 : sh.cur; po.next = s.over || s.dying ? -1 : sh.next; po.blink = blinkT < 0;
    S::puffer(c, sh.x, sh.y, sh.ang, po);
    drawFx(c, s);
    hud(c, s);
    // banners
    if (introT > 0) {
      double a = std::max(0.0, std::min(1.0, introT)), k = U::ease((float)std::min(1.0, (3 - introT) * 3));
      c.globalAlpha(a);
      D::text(c, WORLDS[s.lv->world].name, W / 2, 300 - (1 - k) * 40, 30, C::paper, Align::Center, D::head(6));
      D::text(c, s.lv->name, W / 2, 352, 64, C::gold, Align::Center, D::head(10));
      if (ouch > 0) D::text(c, std::to_string(s.lives) + (s.lives == 1 ? " life" : " lives") + " left", W / 2, 410, 28, C::red, Align::Center, D::head(6));
      c.globalAlpha(1);
    }
    if (s.over && s.over->win) {
      double k = U::ease((float)(endT * 2));
      D::text(c, s.over->ace ? "Ace time!" : "Level clear!", W / 2, 330, 40 + k * 40, C::gold, Align::Center, D::head(12));
    } else if (s.dying || (s.over && !s.over->win)) {
      D::text(c, s.over && s.over->out ? "Out of lives!" : "Swallowed!", W / 2, 340, 72, C::red, Align::Center, D::head(12));
    }
    if (menu) {
      c.fillStyle("rgba(2,20,34,0.6)"); c.fillRect(0, 0, W, H);
      D::PanelOpt pa; pa.title = "Paused";
      D::panel(c, W / 2 - 220, 140, 440, 480, pa);
      UI::drawButtons(c, menuBtns);
    }
    if (I::lastDevice != "mouse" && menu) D::hand(c, I::mouse.x, I::mouse.y);
    else if (!menu && I::lastDevice != "mouse") D::reticle(c, I::mouse.x, I::mouse.y);
    else if (!menu && I::lastDevice == "mouse") D::reticle(c, I::mouse.x, I::mouse.y, G::COLORS[sh.cur]);
  }
};

static Play* thePlay = nullptr;
State* makePlay() { return thePlay = new Play(); }
void UI::pausePlay() { if (thePlay && G::s) thePlay->pause(); }
bool UI::paused() {
  if (!thePlay) return false;
  if (::Main::state == "play") return thePlay->menu;
  return (::Main::state == "options" || ::Main::state == "help") && thePlay->menu;
}
// in a level (without its pause menu) the game draws its own aiming cursor instead of the mouse pointer
bool UI::cursorHidden() { return thePlay && ::Main::state == "play" && !thePlay->menu; }
void freezePlay() { if (thePlay) { thePlay->frozen = true; thePlay->introT = 0; thePlay->blinkT = 1; } }
}  // namespace PP
