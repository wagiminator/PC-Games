// STARHAUL (native): screens - title, new career, docked station menus (market, outfitting, shipyard, star map, system
// data, commander), flight with pause and map, game over, highscores, name entry, options and controls
// (counterpart of ui.js)
#include "ui.h"
#include <cstring>
#include <map>
#include "audio.h"
#include "hud.h"
#include "input.h"
#include "planet.h"
#include "states.h"
#include "store.h"

namespace UI { SH::World world; SH::Flight* flight = nullptr; }
namespace SH {
namespace I = Input;
using Fn = std::function<void()>;
static const Family LG = Family::Logo;
static const Align AL = Align::Left, AC = Align::Center, AR = Align::Right;
// is the pointer in this rectangle? Not while keyboard or gamepad are used: a mouse left lying somewhere would mark a second entry
static bool inRect(double x, double y, double w, double h) { return I::lastDevice == "mouse" && I::mouse.inside && I::mouse.x >= x && I::mouse.x <= x + w && I::mouse.y >= y && I::mouse.y <= y + h; }
static int shipTech(const std::string& id) { static const std::map<std::string, int> T = {{"wren", 1}, {"kestrel", 3}, {"mule", 4}, {"falcon", 7}, {"atlas", 8}, {"vanguard", 10}, {"seraph", 12}}; auto i = T.find(id); return i == T.end() ? 99 : i->second; }
static std::string num(double v) { char s[32]; std::snprintf(s, sizeof s, "%g", v); return s; }
static std::string upper(std::string s) { for (char& c : s) c = (char)std::toupper((unsigned char)c); return s; }
static bool blinkOn(double t, double f) { return (long long)std::floor(t * f) % 2 != 0; }

static void panel(Canvas& g, double x, double y, double w, double h, double a = 0.82) {
  g.fillStyle(rgbaS(6, 14, 30, a)); g.fillRect(x, y, w, h);
  g.strokeStyle("rgba(90,216,255,0.55)"); g.lineWidth(1.5); g.strokeRect(x + 0.5, y + 0.5, w - 1, h - 1);
  g.fillStyle("rgba(90,216,255,0.8)"); g.fillRect(x, y, 18, 3); g.fillRect(x + w - 18, y + h - 3, 18, 3);
}
// the name stays where it is, only the cursor beside it blinks
static void nameField(Canvas& g, const std::string& name, double x, double y, double size, bool cursor) {
  text(g, name, x, y, size, "#ffffff", AC, LG, 700);
  if (cursor) { double w = g.measureText(name); text(g, "_", x + w / 2 + 2, y, size, "#ffffff", AL, LG, 700); }
}
static double wrap(Canvas& g, const std::string& s, double x, double y, double maxW, double lh, double size, const char* col) {
  g.font(500, size); g.textAlign(AL); g.textBaseline(Baseline::Middle); g.fillStyle(col);
  std::string ln;
  size_t p = 0;
  while (p <= s.size()) {
    size_t q = s.find(' ', p);
    if (q == std::string::npos) q = s.size();
    std::string w = s.substr(p, q - p), t = ln.empty() ? w : ln + " " + w;
    if (g.measureText(t) > maxW && !ln.empty()) { g.fillText(ln, x, y); ln = w; y += lh; } else ln = t;
    p = q + 1;
  }
  if (!ln.empty()) g.fillText(ln, x, y);
  return y + lh;
}
static void logo(Canvas& g, double W, double y) {
  g.save();
  g.font(900, 92, LG); g.textAlign(AC); g.textBaseline(Baseline::Middle);
  g.lineJoin(BL_STROKE_JOIN_ROUND); g.strokeStyle("#3aa0ff");
  const double L[3][2] = {{26, 0.08}, {14, 0.14}, {6, 0.25}};
  for (auto& l : L) { g.globalAlpha(l[1]); g.lineWidth(l[0]); g.strokeText("STARHAUL", W / 2, y); }
  g.globalAlpha(1);
  Grad gr = linear(0, y - 46, 0, y + 46); gr.stop(0, "#ffffff").stop(0.55, "#9ad8ff").stop(0.56, "#3a8aff").stop(1, "#1a3aa0");
  g.fillStyle(gr); g.fillText("STARHAUL", W / 2, y);
  g.restore();
  glowText(g, "TRADE · FIGHT · BECOME A LEGEND", W / 2, y + 66, 18, "#9ad8ff");
}

/* ---------- menus ---------- */
struct Item { std::function<std::string()> label; Fn action; std::function<void(int)> adjust; std::function<bool()> hidden; };
struct Menu { std::vector<Item> items; double y, w = 440, h = 44, gap = 8, fx = 0.5; int sel = 0; };
static Item act(const std::string& l, Fn f, std::function<bool()> hidden = nullptr) { return {[l] { return l; }, std::move(f), nullptr, std::move(hidden)}; }
// the settings, in the options screen and in the pause menu
static void addOptions(std::vector<Item>& v) {
  auto set = [&](std::function<std::string()> l, std::function<void(int)> f) { v.push_back({std::move(l), nullptr, std::move(f), nullptr}); };
  set([] { return "MUSIC  ◂ " + std::to_string((int)std::lround(A::musicVol * 10)) + " ▸"; }, [](int d) { A::setMusicVol(U::clamp(std::lround(A::musicVol * 10 + d) / 10.0, 0, 1)); A::sfx("menuMove"); });
  set([] { return "SOUND  ◂ " + std::to_string((int)std::lround(A::sfxVol * 10)) + " ▸"; }, [](int d) { A::setSfxVol(U::clamp(std::lround(A::sfxVol * 10 + d) / 10.0, 0, 1)); A::sfx("pulse"); });
  set([] { return std::string("INVERT PITCH  ◂ ") + (I::invert ? "ON" : "OFF") + " ▸"; }, [](int) { I::invert = !I::invert; Store::setBool("invert", I::invert); A::sfx("menuMove"); });
  set([] { const char* N[3] = {"FAST", "NICE", "ULTRA"}; return std::string("GRAPHICS  ◂ ") + N[Main::quality] + " ▸"; }, [](int d) { Main::setQuality((Main::quality + d + 3) % 3); A::sfx("menuMove"); });
  set([] { return std::string("FPS DISPLAY  ◂ ") + (Main::fps ? "ON" : "OFF") + " ▸"; }, [](int) { Main::setFps(!Main::fps); A::sfx("menuMove"); });
  v.push_back(act("TOGGLE FULLSCREEN", [] { Main::toggleFullscreen(); }));
}
static std::vector<const Item*> shown(const Menu& m) { std::vector<const Item*> v; for (auto& i : m.items) if (!i.hidden || !i.hidden()) v.push_back(&i); return v; }
static void menuInput(Menu& m, double W) {
  auto items = shown(m);
  int n = (int)items.size();
  if (m.sel >= n) m.sel = 0;
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("menuMove"); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("menuMove"); }
  int hi = -1; double cx = W * m.fx;
  for (int i = 0; i < n; i++) if (inRect(cx - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) hi = i;
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("menuMove"); }
  const Item it = *items[m.sel];
  if (it.adjust) { if (I::hit("left")) it.adjust(-1); if (I::hit("right")) it.adjust(1); }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) { if (it.action) { A::sfx("menuOk"); it.action(); } else if (it.adjust) it.adjust(1); }
}
static void menuDraw(Canvas& g, const Menu& m, double W, double t) {
  auto items = shown(m);
  double cx = W * m.fx;
  for (int i = 0; i < (int)items.size(); i++) {
    double y = m.y + i * (m.h + m.gap); bool sel = i == m.sel;
    g.fillStyle(sel ? rgbaS(58, 160, 255, 0.35 + 0.1 * std::sin(t * 5)) : std::string("rgba(6,14,30,0.55)"));
    g.fillRect(cx - m.w / 2, y, m.w, m.h);
    g.strokeStyle(sel ? "#9ad8ff" : "rgba(90,216,255,0.25)"); g.lineWidth(1.5); g.strokeRect(cx - m.w / 2 + 0.5, y + 0.5, m.w - 1, m.h - 1);
    text(g, items[i]->label(), cx, y + m.h / 2 + 1, sel ? 19 : 17, sel ? "#ffffff" : "#bfe6ff", AC, LG, 700);
  }
}

/* ---------- backdrops ---------- */
// the painted title picture fills the screen; the ship sits on its right half, logo and menu on the calm left side
static Img art;
static void titleArt(Canvas& g, double W, double H, double dim = 0) {
  g.fillStyle("#02040a"); g.fillRect(0, 0, W, H);
  if (art.ok()) { double k = std::max(W / art.w, H / art.h), w = art.w * k, h = art.h * k; g.drawImage(art, W - w, (H - h) / 2, w, h); }
  if (dim > 0) { g.fillStyle(rgbaS(2, 4, 10, dim)); g.fillRect(0, 0, W, H); }
}
static void orbitStation(double t) {
  const double dist = 3800;
  World& w = UI::world;
  if (!w.S.ready) return;
  Vec3 st = w.S.station.pos, ax = w.S.stationAxis, side = ax.cross(Vec3(0, 1, 0)).normalized(), up = side.cross(ax).normalized();
  double a = t * 0.05;
  w.cam.onPlayer = false;
  w.cam.pos = st.addScaled(ax, dist * 0.8).addScaled(side, std::cos(a) * dist * 0.7).addScaled(up, std::sin(a) * dist * 0.35 + dist * 0.15);
  w.cam.q = Quat::lookAt(w.cam.pos, st.addScaled(ax, -800), Vec3(0, 1, 0));
}
static void planetIcon(Canvas& g, double x, double y, double r, const System& s, double t) { drawPlanet(g, x, y, r, s, t, Main::scale()); }

/* ---------- Title ---------- */
struct Title : State {
  double t = 0; Menu menu;
  Title() {
    menu.y = 300; menu.w = 380; menu.fx = 0.24;
    menu.items = {act("CONTINUE CAREER", [] { if (load("career")) Main::dockAt(); }, [] { return !hasSave("career"); }), act("NEW CAREER", [] { Main::setState("newcareer"); }),
                  act("LOAD BACKUP SAVE", [] { if (load("backup")) { save("career"); Main::dockAt(); } }, [] { return !hasSave("backup"); }),
                  act("CONTROLS", [] { Arg a; a.back = "title"; Main::setState("controls", a); }), act("OPTIONS", [] { Arg a; a.back = "title"; Main::setState("options", a); }),
                  act("HIGHSCORES", [] { Main::setState("highscores"); }), act("QUIT", [] { Main::quit(); })};
  }
  void enter(const Arg&) override {
    t = 0; A::playSong("title"); Main::setCursor(true);
    Flight& F = *UI::flight;
    F.mode = "title"; F.clearEnts(); UI::world.setTunnel(0, 0); A::setEngine(-1); G::autopilot = false;
    UI::world.sysVisible = UI::world.skyVisible = true;
  }
  void input(double, double W, double) override { menuInput(menu, W); }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g, double W, double H) override {
    titleArt(g, W, H);
    g.save(); g.translate(-W * 0.26, 0); logo(g, W, 150); g.restore();
    menuDraw(g, menu, W, t);
    text(g, "Arrows / W S + Enter · mouse · gamepad", 24, H - 24, 15, "rgba(190,230,255,0.7)");
    text(g, "CC-BY-SA 3.0 wagiminator.github.io", W / 2, H - 24, 13, "rgba(190,230,255,0.55)", AC);
    text(g, "An homage to the 8-bit classic Elite (1984)", W - 24, H - 24, 15, "rgba(190,230,255,0.7)", AR);
    if (G::cheat) { g.fillStyle("#ffd040"); g.beginPath(); g.arc(W - 12, 12, 4, 0, U::TAU); g.fill(); }
  }
};

/* ---------- New career: commander name ---------- */
static bool nameChar(const std::string& s, const char* more) { return s.size() == 1 && (std::isalnum((unsigned char)s[0]) || (s[0] && std::strchr(more, s[0]))); }
static std::string trim(const std::string& s) { size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' '); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
struct NewCareer : State {
  double t = 0; std::string name;
  void enter(const Arg&) override { t = 0; name = Store::getStr("lastName", "JAMESON"); }
  void input(double, double, double) override {
    for (auto& s : I::typed) if (nameChar(s, " .-'") && name.size() < 14) { name += (char)std::toupper((unsigned char)s[0]); A::sfx("menuMove"); }
    if (I::rep.count("Backspace") && !name.empty()) { name.pop_back(); A::sfx("menuBack"); }
    if (I::key("Escape") || I::padHit(1)) { Main::setState("title"); return; }
    if (I::key("Enter") || I::key("NumpadEnter") || I::padHit(0) || I::padHit(9) || I::mouse.clicked) {
      std::string n = trim(name); if (n.empty()) n = "JAMESON";
      Store::set("lastName", n);
      G::cmdr = newCommander(n); G::hasCmdr = true; if (G::cheat) G::cmdr.cheated = true;
      save("career"); A::sfx("menuOk"); Main::dockAt();
    }
  }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g, double W, double H) override {
    titleArt(g, W, H, 0.55);
    glowText(g, "NEW CAREER", W / 2, 150, 40, "#9ad8ff");
    wrap(g, "You start with a used Kestrel Mk II, a pulse laser, three missiles, a full tank – and 100 credits. Buy low, sell high, hunt pirates, avoid the police, and make a name for yourself among the stars.", W / 2 - 330, 220, 660, 28, 20, "#d8eeff");
    text(g, "Commander name:", W / 2, 360, 20, CY, AC, LG, 700);
    panel(g, W / 2 - 240, 385, 480, 64);
    nameField(g, name, W / 2, 418, 32, blinkOn(t, 2.5));
    text(g, "Type a name · Enter / click / A starts · Esc goes back", W / 2, 490, 17, "#7aa8c8", AC);
    text(g, "Starting a new career replaces the current autosave (your backup save stays).", W / 2, 520, 15, "#7aa8c8", AC);
  }
};

/* ---------- Star map (shared by the station and the flight overlay) ---------- */
struct StarMap {
  double cx = 512, cy = 256, zoom = 1, top = 90, searchT = 0, zT = 0;
  const System* hover = nullptr; std::string search;
  struct Rect { double x, y, w, h; };
  void reset() { const System& s = sys(); cx = s.x; cy = s.y; int tg = G::cmdr.target; hover = tg >= 0 ? &galaxy(G::cmdr.gi)[tg] : &s; if (hover != &s) { cx = hover->x; cy = hover->y; } search.clear(); searchT = zT = 0; }
  Rect rect(double W, double H, double tp) const { return {30, tp, std::min(W - 420, 1100.0), H - tp - 40}; }
  void toScreen(const Rect& R, double x, double y, double& ox, double& oy) const {
    double sc = (R.w / CHART_W) * zoom, mx = zoom == 1 ? CHART_W / 2 : cx, my = zoom == 1 ? CHART_H / 2 : cy;
    ox = R.x + R.w / 2 + (x - mx) * sc; oy = R.y + R.h / 2 + (y - my) * sc * (zoom == 1 ? R.h / R.w * (CHART_W / CHART_H) : 1);
  }
  void input(double dt, double W, double H) {
    Rect R = rect(W, H, top); auto& list = galaxy(G::cmdr.gi);
    double mx = 0, my = 0;
    // letters search for a system, so only the arrows and the gamepad move the cursor
    if (I::keys.count("ArrowLeft") || (I::pad.connected && I::pad.buttons[14])) mx -= 1;
    if (I::keys.count("ArrowRight") || (I::pad.connected && I::pad.buttons[15])) mx += 1;
    if (I::keys.count("ArrowUp") || (I::pad.connected && I::pad.buttons[12])) my -= 1;
    if (I::keys.count("ArrowDown") || (I::pad.connected && I::pad.buttons[13])) my += 1;
    if (I::pad.connected) { mx += I::pad.axes[0]; my += I::pad.axes[1]; }
    double sp = (zoom == 1 ? 300 : 90) * dt;
    if (mx != 0 || my != 0) { cx = U::clamp(cx + mx * sp, 0, CHART_W); cy = U::clamp(cy + my * sp, 0, CHART_H); pickNear(list, cx, cy); }
    bool zoomKey = I::key("KeyZ") && search.empty();
    if (I::mouse.wheel || zoomKey || I::padHit(3)) { zoom = zoom == 1 ? 4 : 1; if (hover) { cx = hover->x; cy = hover->y; } A::sfx("menuMove"); }
    if (inRect(R.x, R.y, R.w, R.h) && (I::mouse.moved || I::mouse.clicked)) {
      const System* best = nullptr; double bd = 30;
      for (auto& s : list) { double x, y; toScreen(R, s.x, s.y, x, y); double d = U::hypot(x - I::mouse.x, y - I::mouse.y); if (d < bd) { bd = d; best = &s; } }
      if (best) hover = best;
      if (I::mouse.clicked && best) select(*best);
    }
    // type a name to find a system
    // Z zooms; only when another letter follows at once it was the beginning of a name
    zT = zoomKey ? 0.7 : zT - dt;
    for (auto& ch : I::typed) {
      if (ch.size() != 1 || !std::isalpha((unsigned char)ch[0]) || (zoomKey && std::tolower((unsigned char)ch[0]) == 'z')) continue;
      if (search.empty() && zT > 0) { search = "z"; zoom = zoom == 1 ? 4 : 1; }
      search += (char)std::tolower((unsigned char)ch[0]); searchT = 1.5; zT = 0;
    }
    if (searchT > 0) {
      searchT -= dt;
      for (auto& s : list) { std::string n = s.name; for (char& c : n) c = (char)std::tolower((unsigned char)c); if (n.compare(0, search.size(), search) == 0) { hover = &s; cx = s.x; cy = s.y; break; } }
      if (searchT <= 0) search.clear();
    }
    if ((I::key("Enter") || I::key("Space") || I::padHit(0)) && hover) select(*hover);
  }
  void pickNear(const std::vector<System>& list, double x, double y) { double bd = 1e9; for (auto& s : list) { double d = U::hypot(s.x - x, s.y - y); if (d < bd) { bd = d; hover = &s; } } }
  void select(const System& s) {
    Commander& c = G::cmdr;
    if (s.i == c.si) { c.target = -1; A::sfx("menuBack"); return; }
    c.target = s.i; A::sfx("lock");
    double d = dist(sys(), s); bool in = d <= std::min(c.fuel, fuelMax());
    msg(in ? "Destination: " + s.name + " (" + fix1(d) + " ly)" : s.name + " is out of range (" + fix1(d) + " ly)", d <= c.fuel ? "#60ff90" : "#ff9040", 2.5);
  }
  void draw(Canvas& g, double W, double H, double t, double tp) {
    top = tp;  // the mouse has to hit what is drawn
    const Rect R = rect(W, H, tp); Commander& c = G::cmdr; auto& list = galaxy(c.gi); const System& cur = sys();
    auto line = [&](double a, double b, double d, double e) { g.beginPath(); g.moveTo(a, b); g.lineTo(d, e); g.stroke(); };
    panel(g, R.x, R.y, R.w, R.h, 0.88);
    g.save(); g.clipRect(R.x, R.y, R.w, R.h);
    double a, b;
    g.strokeStyle("rgba(90,216,255,0.07)"); g.lineWidth(1);
    for (double x = 0; x <= CHART_W; x += 64) { toScreen(R, x, 0, a, b); line(a, R.y, a, R.y + R.h); }
    for (double y = 0; y <= CHART_H; y += 64) { toScreen(R, 0, y, a, b); line(R.x, b, R.x + R.w, b); }
    // fuel range
    double ux, uy, r2, r3; toScreen(R, cur.x, cur.y, ux, uy); toScreen(R, cur.x + c.fuel * LY, cur.y, r2, b); toScreen(R, cur.x + fuelMax() * LY, cur.y, r3, b);
    g.strokeStyle("rgba(255,210,80,0.25)"); g.lineDash({4, 6}); g.beginPath(); g.arc(ux, uy, r3 - ux, 0, U::TAU); g.stroke(); g.lineDash({});
    g.fillStyle("rgba(90,255,150,0.06)"); g.strokeStyle("rgba(90,255,150,0.5)"); g.beginPath(); g.arc(ux, uy, r2 - ux, 0, U::TAU); g.fill(); g.stroke();
    if (c.target >= 0) { toScreen(R, list[c.target].x, list[c.target].y, a, b); g.strokeStyle("rgba(255,210,80,0.8)"); g.lineWidth(2); line(ux, uy, a, b); }
    bool big = zoom > 1;
    static std::vector<BLRgba32> econ;
    if (econ.empty()) for (int e = 0; e < 8; e++) {  // hsl(90 + e * 4, 70%, 55%) and hsl(20 + e * 8, 90%, 58%)
      double h = e >= 4 ? 90 + e * 4 : 20 + e * 8, s = e >= 4 ? 0.7 : 0.9, l = e >= 4 ? 0.55 : 0.58, k = s * std::min(l, 1 - l);
      auto f = [&](double n) { double q = std::fmod(n + h / 30, 12); return (int)std::lround(255 * (l - k * std::max(-1.0, std::min({q - 3, 9 - q, 1.0})))); };
      econ.push_back(BLRgba32(f(0), f(8), f(4)));
    }
    for (auto& s : list) {
      double x, y; toScreen(R, s.x, s.y, x, y);
      if (x < R.x - 10 || x > R.x + R.w + 10 || y < R.y - 10 || y > R.y + R.h + 10) continue;
      double r = (big ? 4 : 1.6) + s.tech * (big ? 0.35 : 0.12);
      g.fillStyle(econ[s.econ]); g.beginPath(); g.arc(x, y, r, 0, U::TAU); g.fill();
      if (big || &s == hover || s.i == c.target) text(g, s.name, x + r + 4, y, big ? 14 : 12, s.i == c.target ? "#ffd040" : "rgba(220,240,255,0.85)");
      if (s.i == c.target) { g.strokeStyle("#ffd040"); g.lineWidth(2); g.beginPath(); g.arc(x, y, r + 6, 0, U::TAU); g.stroke(); }
    }
    // current system and cursor
    g.strokeStyle("#ffffff"); g.lineWidth(2); line(ux - 14, uy, ux + 14, uy); line(ux, uy - 14, ux, uy + 14);
    if (hover) { toScreen(R, hover->x, hover->y, a, b); g.strokeStyle(rgbaS(90, 216, 255, 0.6 + 0.4 * std::sin(t * 6))); g.lineWidth(2); g.strokeRect(a - 10, b - 10, 20, 20); }
    g.restore();
    text(g, upper(GALAXY_NAMES[c.gi]) + " · GALAXY " + std::to_string(c.gi + 1) + (big ? " · LOCAL CHART" : ""), R.x + 12, R.y + 16, 14, CY, AL, LG, 700);
    if (!search.empty()) text(g, "Search: " + search, R.x + R.w - 12, R.y + 16, 15, "#ffd040", AR);
    // info panel
    double ix = R.x + R.w + 16, iw = W - ix - 30;
    panel(g, ix, R.y, iw, R.h, 0.88);
    const System& s = hover ? *hover : cur;
    double y = R.y + 30, d = dist(cur, s);
    text(g, upper(s.name), ix + 16, y, 24, "#ffffff", AL, LG, 700); y += 30;
    bool here = &s == &cur;
    text(g, here ? "Your current location" : fix1(d) + " light years " + (d <= c.fuel ? "· in range" : d <= fuelMax() ? "· needs more fuel" : "· out of range"), ix + 16, y, 16, here || d <= c.fuel ? "#60ff90" : "#ff9040"); y += 30;
    const std::pair<const char*, std::string> K[6] = {{"Economy", ECONOMY[s.econ]}, {"Government", GOV[s.gov]}, {"Tech level", std::to_string(s.tech)}, {"Population", fix1(s.pop) + " billion"}, {"Inhabitants", s.species}, {"World", s.ptype + ", " + s.star->cls + "-class star"}};
    for (auto& [k, v] : K) { text(g, k, ix + 16, y, 15, "#7aa8c8"); text(g, v, ix + iw - 16, y, 15, "#ffffff", AR); y += 22; }
    y += 8;
    wrap(g, s.desc, ix + 16, y, iw - 32, 21, 15, "#bfe6ff");
    planetIcon(g, ix + iw / 2, R.y + R.h - 80, 52, s, t);
    text(g, "Move: arrows / stick / mouse · Select: Enter / click · Zoom: Z / wheel · Type a name to search", R.x, R.y + R.h + 22, 15, "#7aa8c8");
  }
};
static StarMap map_;

/* ---------- Docked ---------- */
static const char* const TABS[7] = {"LAUNCH", "MARKET", "OUTFITTING", "SHIPYARD", "STAR MAP", "SYSTEM", "COMMANDER"};
struct Docked : State {
  double t = 0; int tab = 1, row = 0;
  std::map<std::string, int> laserSel;
  struct { bool on = false; std::string text; Fn yes; } confirm;
  double pr[4] = {}; std::string prShip; bool prOn = false;
  bool uses3D() override { return true; }
  void enter(const Arg& a) override { t = 0; row = 0; confirm.on = false; prOn = false; if (a.tab >= 0) tab = a.tab; A::playSong("docked"); UI::flight->mode = "docked"; Main::setCursor(true); map_.reset(); }
  void ask(const std::string& s, Fn yes) { confirm.on = true; confirm.text = s; confirm.yes = std::move(yes); }
  void input(double dt, double W, double H) override {
    if (confirm.on) {
      int box = I::mouse.clicked && inRect(W / 2 - 330, H / 2 - 80, 660, 160) ? (I::mouse.x < W / 2 ? 1 : -1) : 0;  // left half yes, right half no
      if (box > 0 || I::hit("confirm") || I::key("KeyY") || I::padHit(0)) { Fn f = std::move(confirm.yes); confirm.on = false; f(); }
      else if (box < 0 || I::hit("back") || I::key("KeyN") || I::padHit(1)) confirm.on = false;
      return;
    }
    int prev = tab; bool letters = tab != 4;  // on the star map, letters search for systems
    if ((letters && I::key("KeyQ")) || I::key("PageUp") || I::padHit(4)) tab = (tab + 6) % 7;
    if ((letters && I::key("KeyE")) || I::key("PageDown") || I::key("Tab") || I::padHit(5)) tab = (tab + 1) % 7;
    if (tab != 4) for (int i = 0; i < 7; i++) if (I::key("Digit" + std::to_string(i + 1))) { tab = i; break; }
    double tw = std::min(W - 60, 1220.0) / 7, tx0 = (W - tw * 7) / 2;
    if (I::mouse.clicked) for (int i = 0; i < 7; i++) if (inRect(tx0 + i * tw, 20, tw - 6, 40)) tab = i;
    if (prev != tab) { row = 0; A::sfx("menuMove"); if (tab == 4) map_.reset(); return; }
    if (I::key("Escape") && tab != 0) { tab = 0; A::sfx("menuBack"); return; }
    if (tab == 0) {
      if (I::hit("confirm") || I::padHit(0) || (I::mouse.clicked && inRect(W / 2 - 160, 300, 320, 70))) { Main::launch(); return; }
      if (I::key("Escape") || I::padHit(1)) ask("Quit to the title screen? Your career was saved when you docked.", [] { Main::setState("title"); });
    }
    else if (tab == 1) marketInput(W); else if (tab == 2) outfitInput(W); else if (tab == 3) shipyardInput(W);
    else if (tab == 4) map_.input(dt, W, H); else if (tab == 6) cmdrInput(W, H);
  }
  void rows(int n, double W, double y0, double rh) {
    if (I::hit("up")) { row = (row + n - 1) % n; A::sfx("menuMove"); }
    if (I::hit("down")) { row = (row + 1) % n; A::sfx("menuMove"); }
    for (int i = 0; i < n; i++) if (inRect(40, y0 + i * rh, W - 80, rh) && I::mouse.moved && row != i) row = i;
  }
  void marketInput(double W) {
    const double y0 = 130, rh = 28, bx = W / 2 + 330; const int n = (int)GOODS.size();
    rows(n, W, y0, rh);
    int many = I::held("faster") ? 10 : 1, b = 0, s = 0;
    if (I::hit("right") || I::key("NumpadAdd") || I::key("Equal")) b = many;
    if (I::hit("left") || I::key("NumpadSubtract") || I::key("Minus")) s = many;
    if (I::padHit(0)) b = 1;
    if (I::padHit(2)) s = 1;
    if (I::mouse.clicked) for (int i = 0; i < n; i++) {
      double y = y0 + i * rh;
      if (inRect(bx, y + 2, 34, rh - 4)) { row = i; s = 1; }
      if (inRect(bx + 40, y + 2, 34, rh - 4)) { row = i; b = 1; }
      if (inRect(bx + 80, y + 2, 50, rh - 4)) { row = i; b = 99; }
      if (inRect(bx + 136, y + 2, 50, rh - 4)) { row = i; s = 999; }
    }
    if (I::key("KeyA") && I::held("faster")) s = 999;
    if (b) { int k = buy(row, b); A::sfx(k ? "buy" : "deny"); if (!k) msg(cargoFree() <= 0 ? "Cargo hold full" : !canPay(G::market[row].price) ? "Not enough credits" : "Sold out", "#ff9040", 1.5); }
    if (s) { int k = sell(row, s); A::sfx(k ? "sell" : "deny"); }
  }
  struct Offer { Equip e; std::string name, status, pick; double price = 0; bool ok = false, owned = false; };
  static std::vector<const Laser*> laserTypes() { std::vector<const Laser*> v; for (auto& l : LASERS) if (l.tech <= sys().tech) v.push_back(&l); return v; }
  std::vector<Offer> outfitList() {
    const System& s = sys(); Commander& c = G::cmdr; std::vector<Offer> out;
    for (auto& e : EQUIP) {
      Offer o; o.e = e; o.name = e.name; o.price = e.price; o.ok = s.tech >= e.tech;
      if (e.id == "fuel") { o.price = std::max(0.0, (fuelMax() - c.fuel) * 2); o.owned = c.fuel >= fuelMax() - 0.01; o.status = fix1(c.fuel) + " / " + num(fuelMax()) + " ly"; }
      else if (e.id == "missile") { o.owned = c.missiles >= shipDef().missiles; o.status = std::to_string(c.missiles) + " / " + std::to_string(shipDef().missiles); }
      else if (!e.laser.empty()) {
        auto types = laserTypes(); const std::string& cur = e.laser == "front" ? c.laserF : c.laserR;
        int sel = -1;
        if (laserSel.count(e.laser)) sel = laserSel[e.laser]; else for (size_t i = 0; i < types.size(); i++) if (types[i]->id == cur) sel = (int)i;
        if (sel < 0) sel = 0;
        laserSel[e.laser] = sel % std::max(1, (int)types.size());
        const Laser* p = types.empty() ? nullptr : types[laserSel[e.laser]];
        o.pick = p ? p->id : ""; o.price = p ? p->price : 0; o.owned = p && cur == p->id; o.status = cur.empty() ? "none" : laser(cur).name;
        o.name = e.name + ": ◂ " + (p ? p->name : "-") + " ▸";
      } else { bool* on = c.equip.slot(e.id); o.owned = on && *on; o.status = o.owned ? "fitted" : ""; }
      out.push_back(o);
    }
    return out;
  }
  void outfitInput(double W) {
    auto list = outfitList(); const double y0 = 130, rh = 36;
    rows((int)list.size(), W, y0, rh);
    std::string L = list[row].e.laser;
    if (!L.empty()) {
      int n = std::max(1, (int)laserTypes().size());
      if (I::hit("left")) { laserSel[L] = (laserSel[L] + n - 1) % n; A::sfx("menuMove"); }
      if (I::hit("right")) { laserSel[L] = (laserSel[L] + 1) % n; A::sfx("menuMove"); }
    }
    if (I::hit("confirm") || I::padHit(0) || (I::mouse.clicked && inRect(40, y0 + row * rh, W - 80, rh))) buyEquip(outfitList()[row]);
  }
  void buyEquip(const Offer& o) {
    Commander& c = G::cmdr;
    if (!o.ok) { msg("Needs tech level " + std::to_string(o.e.tech), "#ff9040", 2); A::sfx("deny"); return; }
    if (o.owned) { msg("Already fitted", "#9ad8ff", 1.5); A::sfx("deny"); return; }
    if (o.e.id == "fuel") {
      double need = fuelMax() - c.fuel, afford = G::cheat ? need : std::min(need, c.credits / 2);
      if (afford <= 0.05) { A::sfx("deny"); msg("Not enough credits", "#ff9040"); return; }
      pay(afford * 2); c.fuel = std::min(fuelMax(), c.fuel + afford); A::sfx("buy"); return;
    }
    if (!canPay(o.price)) { msg("Not enough credits", "#ff9040", 1.5); A::sfx("deny"); return; }
    pay(o.price);
    if (o.e.id == "missile") c.missiles++;
    else if (!o.e.laser.empty()) { std::string& old = o.e.laser == "front" ? c.laserF : c.laserR; if (!old.empty()) earn(std::floor(laser(old).price * 0.5 + 0.5)); old = o.pick; }
    else if (bool* on = c.equip.slot(o.e.id)) *on = true;
    A::sfx("buy"); msg((o.e.laser.empty() ? o.name : laser(o.pick).name) + " fitted", "#60ff90", 2);
  }
  static std::vector<std::string> shipList() { std::vector<std::string> v; for (auto& id : PLAYER_SHIPS) if (shipTech(id) <= sys().tech + 2) v.push_back(id); return v; }
  void shipyardInput(double W) {
    auto list = shipList(); const double y0 = 130, rh = 52;
    if (list.empty()) return;
    rows((int)list.size(), W, y0, rh);
    if (!(I::hit("confirm") || I::padHit(0) || (I::mouse.clicked && inRect(40, y0 + row * rh, 520, rh)))) return;
    Commander& c = G::cmdr; const std::string id = list[row]; const ShipDef& d = ship(id);
    if (id == c.ship) { msg("That is your current ship", "#9ad8ff"); A::sfx("deny"); return; }
    if (shipTech(id) > sys().tech) { msg("Needs tech level " + std::to_string(shipTech(id)), "#ff9040"); A::sfx("deny"); return; }
    double cost = std::max(0.0, d.price - shipValue());
    if (!canPay(cost)) { msg("Not enough credits", "#ff9040"); A::sfx("deny"); return; }
    if (cargoUsed() > (int)std::floor(d.cargo * (c.equip.bay ? 1.5 : 1) + 0.5)) { msg("Sell some cargo first – it would not fit", "#ff9040"); A::sfx("deny"); return; }
    ask("Buy the " + d.name + " for " + U::fmt(cost) + " Cr (after trade-in)?", [id, cost] {
      Commander& k = G::cmdr; const ShipDef& s = ship(id);
      pay(cost); k.ship = id; k.missiles = std::min(k.missiles, s.missiles); k.fuel = std::min(k.fuel, s.fuel);
      A::sfx("sell"); msg("Welcome aboard your new " + s.name + "!", "#60ff90", 3); save("career");
    });
  }
  void backup() { save("backup"); msg("Backup saved", "#60ff90"); A::sfx("menuOk"); }
  void retire() { ask("Retire and end this career? Your score goes to the highscore list.", [] { Main::endCareer(); }); }
  void cmdrInput(double W, double H) {
    if (I::key("KeyS") || I::padHit(2) || (I::mouse.clicked && inRect(W - 330, H - 150, 280, 44))) backup();
    if (I::key("KeyR") || I::padHit(3) || (I::mouse.clicked && inRect(W - 330, H - 96, 280, 44))) retire();
  }
  void update(double dt) override { t += dt; orbitStation(t + 20); }

  void draw(Canvas& g, double W, double H) override {
    Commander& c = G::cmdr; const System& s = sys();
    prOn = false;
    g.fillStyle("rgba(2,6,14,0.35)"); g.fillRect(0, 0, W, H);
    double tw = std::min(W - 60, 1220.0) / 7, tx0 = (W - tw * 7) / 2;
    g.lineWidth(1);
    for (int i = 0; i < 7; i++) {
      double x = tx0 + i * tw; bool sel = i == tab;
      g.fillStyle(sel ? "rgba(58,160,255,0.5)" : "rgba(6,14,30,0.75)"); g.fillRect(x, 20, tw - 6, 40);
      g.strokeStyle(sel ? "#9ad8ff" : "rgba(90,216,255,0.3)"); g.strokeRect(x + 0.5, 20.5, tw - 7, 39);
      text(g, TABS[i], x + (tw - 6) / 2, 41, 14, sel ? "#ffffff" : "#9ac8e8", AC, LG, 700);
    }
    text(g, upper(s.name) + " STATION", 30, 82, 16, "#ffffff", AL, LG, 700);
    text(g, cr(c.credits) + " Cr · Cargo " + std::to_string(cargoUsed()) + "/" + std::to_string(cargoCap()) + " t · Fuel " + fix1(c.fuel) + " ly", W - 30, 82, 17, "#ffd060", AR, LG, 700);
    switch (tab) {
      case 0: drawLaunch(g, W, H); break;
      case 1: drawMarket(g, W, H); break;
      case 2: drawOutfit(g, W, H); break;
      case 3: drawShipyard(g, W, H); break;
      case 4: map_.draw(g, W, H, t, 100); break;
      case 5: drawSystem(g, W, H); break;
      default: drawCmdr(g, W, H);
    }
    if (tab != 4) text(g, "Q / E, Tab, 1–7, LB / RB or click: switch page", 30, H - 18, 14, "#7aa8c8");
    drawMessages(g, W, H);
    if (confirm.on) {
      g.fillStyle("rgba(0,0,0,0.6)"); g.fillRect(0, 0, W, H);
      panel(g, W / 2 - 330, H / 2 - 80, 660, 160, 0.95);
      wrap(g, confirm.text, W / 2 - 300, H / 2 - 40, 600, 26, 20, "#ffffff");
      text(g, "Y / Enter / A = yes      N / Esc / B = no", W / 2, H / 2 + 50, 17, "#ffd060", AC, LG, 700);
    }
  }
  void drawLaunch(Canvas& g, double W, double H) {
    const System& s = sys(); Commander& c = G::cmdr;
    panel(g, W / 2 - 360, 130, 720, 400, 0.75);
    glowText(g, "Docked at " + s.name, W / 2, 180, 34, "#9ad8ff");
    text(g, GOV[s.gov] + " · " + ECONOMY[s.econ] + " · Tech " + std::to_string(s.tech), W / 2, 225, 18, "#d8eeff", AC);
    g.fillStyle(rgbaS(58, 160, 255, 0.45 + 0.15 * std::sin(t * 4))); g.fillRect(W / 2 - 160, 300, 320, 70);
    g.strokeStyle("#9ad8ff"); g.lineWidth(2); g.strokeRect(W / 2 - 160, 300, 320, 70);
    text(g, "LAUNCH", W / 2, 336, 30, "#ffffff", AC, LG, 900);
    text(g, "Enter / click / A", W / 2, 392, 15, "#7aa8c8", AC);
    const System* tg = c.target >= 0 ? &galaxy(c.gi)[c.target] : nullptr;
    text(g, tg ? "Destination: " + tg->name + " (" + fix1(dist(s, *tg)) + " ly)" : "No hyperspace destination selected – see STAR MAP", W / 2, 450, 18, tg ? "#ffd060" : "#7aa8c8", AC);
    if (illegalCargo() > 0) text(g, "Warning: you carry illegal goods. Customs will notice when you launch.", W / 2, 480, 16, "#ff9040", AC);
    if (c.legal > 0) text(g, "Legal status: " + legalName(c.legal), W / 2, 506, 16, c.legal >= 50 ? "#ff4040" : "#ff9040", AC);
    text(g, "Esc: quit to title", W / 2, H - 50, 14, "#7aa8c8", AC);
  }
  void drawMarket(Canvas& g, double W, double H) {
    const double y0 = 130, rh = 28, bx = W / 2 + 330; Commander& c = G::cmdr;
    panel(g, 30, 100, W - 60, H - 150);
    const struct { double x; const char* n; Align a; } cols[6] = {{60, "GOOD", AL}, {W / 2 - 160, "UNIT", AC}, {W / 2 - 60, "PRICE", AR}, {W / 2 + 60, "FOR SALE", AR}, {W / 2 + 180, "IN HOLD", AR}, {W / 2 + 290, "PAID", AR}};
    for (auto& k : cols) text(g, k.n, k.x, 116, 13, "#7aa8c8", k.a, LG, 700);
    for (int i = 0; i < (int)GOODS.size(); i++) {
      const Good& gd = GOODS[i]; const MarketItem& m = G::market[i];
      double y = y0 + i * rh, have = c.cargo.get(gd.id), my = y + rh / 2; bool sel = i == row;
      if (sel) { g.fillStyle("rgba(58,160,255,0.28)"); g.fillRect(40, y, W - 80, rh - 2); }
      text(g, gd.name + (gd.legal ? " *" : ""), 60, my, 17, gd.legal ? "#ff9a7a" : "#ffffff");
      text(g, gd.unit, W / 2 - 160, my, 16, "#9ac8e8", AC);
      text(g, cr(m.price), W / 2 - 60, my, 17, "#ffd060", AR);
      text(g, m.qty ? std::to_string(m.qty) : "-", W / 2 + 60, my, 17, "#ffffff", AR);
      if (have) text(g, num(have), W / 2 + 180, my, 17, "#60ff90", AR);
      double paid = c.cost.get(gd.id);
      if (have && paid) text(g, cr(paid), W / 2 + 290, my, 15, m.price - paid > 0 ? "#60ff90" : "#ff8a7a", AR);
      if (sel || inRect(40, y, W - 80, rh)) {
        const struct { double k; const char* l; double w; } B[4] = {{0, "−", 34}, {40, "+", 34}, {80, "MAX", 50}, {136, "ALL", 50}};
        for (auto& b : B) {
          g.fillStyle("rgba(90,216,255,0.2)"); g.fillRect(bx + b.k, y + 2, b.w, rh - 4); g.strokeStyle("rgba(90,216,255,0.6)"); g.strokeRect(bx + b.k + 0.5, y + 2.5, b.w - 1, rh - 5);
          text(g, b.l, bx + b.k + b.w / 2, my, 14, "#ffffff", AC, LG, 700);
        }
      }
    }
    text(g, "→ / + buy · ← / − sell · hold Shift for 10 · Shift+A sells all · click the buttons · * = illegal", W / 2, H - 64, 15, "#7aa8c8", AC);
  }
  void drawOutfit(Canvas& g, double W, double H) {
    auto list = outfitList(); const double y0 = 130, rh = 36;
    panel(g, 30, 100, W - 60, H - 150);
    for (int i = 0; i < (int)list.size(); i++) {
      auto& o = list[i]; double y = y0 + i * rh;
      if (i == row) { g.fillStyle("rgba(58,160,255,0.28)"); g.fillRect(40, y, W - 80, rh - 2); }
      text(g, o.name, 60, y + rh / 2 - 6, 18, !o.ok ? "rgba(255,255,255,0.3)" : o.owned ? "#60ff90" : "#ffffff");
      text(g, o.e.desc, 60, y + rh / 2 + 10, 13, "#7aa8c8");
      text(g, o.ok ? U::fmt(o.price) + " Cr" : "tech " + std::to_string(o.e.tech) + " needed", W - 260, y + rh / 2, 17, o.ok ? "#ffd060" : "#ff8a7a", AR);
      text(g, o.status, W - 70, y + rh / 2, 15, "#60ff90", AR);
    }
    text(g, "Enter / click / A buys · ← → picks the laser type · replaced lasers are sold back at half price", W / 2, H - 64, 15, "#7aa8c8", AC);
  }
  void drawShipyard(Canvas& g, double W, double H) {
    auto list = shipList(); const double y0 = 130, rh = 52; Commander& c = G::cmdr;
    panel(g, 30, 100, 560, H - 150);
    for (int i = 0; i < (int)list.size(); i++) {
      const std::string& id = list[i]; const ShipDef& d = ship(id); double y = y0 + i * rh; bool avail = shipTech(id) <= sys().tech;
      if (i == row) { g.fillStyle("rgba(58,160,255,0.28)"); g.fillRect(40, y, 540, rh - 4); }
      text(g, d.name + (id == c.ship ? "  (yours)" : ""), 60, y + 16, 19, id == c.ship ? "#60ff90" : avail ? "#ffffff" : "rgba(255,255,255,0.35)");
      text(g, avail ? U::fmt(std::max(0.0, d.price - shipValue())) + " Cr after trade-in" : "tech " + std::to_string(shipTech(id)) + " needed", 60, y + 36, 14, avail ? "#ffd060" : "#ff8a7a");
    }
    text(g, "Trade-in value of your " + shipDef().name + ": " + U::fmt(shipValue()) + " Cr", 60, H - 70, 15, "#7aa8c8");
    if (list.empty()) return;
    // stats and 3D preview
    const std::string& id = list[std::min(row, (int)list.size() - 1)]; const ShipDef& d = ship(id);
    panel(g, 610, 100, W - 640, H - 150);
    text(g, upper(d.name), 630, 130, 22, "#ffffff", AL, LG, 700);
    const struct { const char* k; std::string v; double f; } S[7] = {{"Cargo", num(d.cargo) + " t", d.cargo / 140.0}, {"Speed", num(d.speed) + " m/s", d.speed / 450}, {"Agility", fix1(d.roll), d.roll / 3.4}, {"Shields", num(d.shields), d.shields / 220},
                                                                    {"Energy", num(d.energy), d.energy / 270}, {"Missiles", num(d.missiles), d.missiles / 6.0}, {"Hyperdrive", num(d.fuel) + " ly", d.fuel / 10}};
    for (int i = 0; i < 7; i++) {
      double y = H - 330 + i * 30;
      text(g, S[i].k, 630, y, 16, "#7aa8c8"); text(g, S[i].v, 820, y, 16, "#ffffff", AR);
      g.fillStyle("rgba(90,216,255,0.15)"); g.fillRect(840, y - 5, W - 900, 10); g.fillStyle("#5ad8ff"); g.fillRect(840, y - 5, (W - 900) * std::min(1.0, S[i].f), 10);
    }
    text(g, "Enter / click / A buys · cargo, equipment and lasers move over", 630, H - 70, 14, "#7aa8c8");
    pr[0] = 612; pr[1] = 150; pr[2] = W - 644; pr[3] = H - 510; prShip = id; prOn = true;
    g.c.clear_rect(BLRect(pr[0], pr[1], pr[2], pr[3]));  // a window onto the 3D view of the ship
  }
  void drawSystem(Canvas& g, double W, double H) {
    const System& s = sys();
    panel(g, 30, 100, W - 60, H - 150);
    text(g, upper(s.name), 60, 140, 34, "#ffffff", AL, LG, 900);
    text(g, GALAXY_NAMES[s.gi] + " · Galaxy " + std::to_string(s.gi + 1), 60, 178, 16, "#7aa8c8");
    double y = 220;
    std::string world = s.ptype; world[0] = (char)std::toupper((unsigned char)world[0]);
    if (s.rings && s.ptype != "terran") world += ", ringed";
    if (s.moons) world += ", " + std::to_string(s.moons) + " moon" + (s.moons > 1 ? "s" : "");
    const std::pair<const char*, std::string> K[8] = {{"Economy", ECONOMY[s.econ]}, {"Government", GOV[s.gov]}, {"Tech level", std::to_string(s.tech)}, {"Population", fix1(s.pop) + " billion " + s.species}, {"Gross productivity", U::fmt(s.prod) + " MCr"},
                                                     {"Average radius", U::fmt(s.radius) + " km"}, {"World type", world}, {"Star", s.star->cls + "-class"}};
    for (auto& [k, v] : K) { text(g, k, 60, y, 17, "#7aa8c8"); text(g, v, 300, y, 17, "#ffffff"); y += 30; }
    wrap(g, s.desc, 60, y + 20, std::min(700.0, W - 520), 26, 19, "#d8eeff");
    planetIcon(g, W - 260, 330, 130, s, t);
    const char* danger[8] = {"very dangerous", "dangerous", "risky", "moderate", "safe", "safe", "very safe", "very safe"};
    text(g, std::string("Pirate activity: ") + danger[s.gov], W - 260, 500, 17, s.gov <= 2 ? "#ff8a7a" : "#60ff90", AC);
  }
  void drawCmdr(Canvas& g, double W, double H) {
    Commander& c = G::cmdr;
    panel(g, 30, 100, W - 60, H - 150);
    text(g, "COMMANDER " + c.name, 60, 140, 28, "#ffffff", AL, LG, 900);
    double y = 190; int mins = (int)std::floor(c.time / 60);
    const struct { const char* k; std::string v; const char* col; } K[9] = {{"Rating", rankOf(c.killPts), "#ffffff"}, {"Legal status", legalName(c.legal), c.legal >= 50 ? "#ff4040" : c.legal > 0 ? "#ff9040" : "#60ff90"}, {"Credits", cr(c.credits) + " Cr", "#ffffff"},
      {"Score", U::fmt(c.score), "#ffffff"}, {"Ship", shipDef().name, "#ffffff"}, {"Kills", std::to_string(c.kills), "#ffffff"}, {"Systems visited", std::to_string(c.visited.size()), "#ffffff"}, {"Trading profit", cr(c.profit) + " Cr", "#ffffff"}, {"Flight time", std::to_string(mins / 60) + " h " + std::to_string(mins % 60) + " min", "#ffffff"}};
    for (auto& k : K) { text(g, k.k, 60, y, 17, "#7aa8c8"); text(g, k.v, 290, y, 17, k.col); y += 28; }
    text(g, "EQUIPMENT", W / 2, 190, 15, "#7aa8c8", AL, LG, 700);
    std::vector<std::string> eq;
    if (!c.laserF.empty()) eq.push_back("Front: " + laser(c.laserF).name);
    if (!c.laserR.empty()) eq.push_back("Rear: " + laser(c.laserR).name);
    eq.push_back(std::to_string(c.missiles) + " missile" + (c.missiles == 1 ? "" : "s"));
    for (auto& e : EQUIP) if (bool* on = c.equip.slot(e.id)) if (*on) eq.push_back(e.name);
    for (size_t i = 0; i < eq.size(); i++) text(g, eq[i], W / 2, 218 + i * 24.0, 16, "#ffffff");
    text(g, "CARGO", W / 2 + 280, 190, 15, "#7aa8c8", AL, LG, 700);
    if (c.cargo.v.empty()) text(g, "empty", W / 2 + 280, 218, 16, "rgba(255,255,255,0.5)");
    int i = 0;
    for (auto& [id, q] : c.cargo.v) { const Good& gd = good(id); text(g, num(q) + " " + gd.unit + " " + gd.name, W / 2 + 280, 218 + i++ * 24, 16, gd.legal ? "#ff9a7a" : "#ffffff"); }
    const std::pair<const char*, double> B[2] = {{"SAVE BACKUP (S)", H - 150}, {"RETIRE (R)", H - 96}};
    g.lineWidth(1);
    for (auto& [l, yy] : B) {
      g.fillStyle(inRect(W - 330, yy, 280, 44) ? "rgba(58,160,255,0.5)" : "rgba(58,160,255,0.22)"); g.fillRect(W - 330, yy, 280, 44);
      g.strokeStyle("#9ad8ff"); g.strokeRect(W - 330 + 0.5, yy + 0.5, 279, 43);
      text(g, l, W - 190, yy + 22, 16, "#ffffff", AC, LG, 700);
    }
    text(g, "Your career is saved automatically every time you dock.", 60, H - 70, 15, "#7aa8c8");
  }
};

/* ---------- Flight ---------- */
struct FlightState : State {
  double t = 0; bool paused = false, map = false; Menu menu;
  FlightState() {
    menu.y = 190; menu.w = 520; menu.h = 40; menu.gap = 7;
    menu.items.push_back(act("RESUME", [this] { paused = false; Main::setCursor(false); }));
    addOptions(menu.items);
    menu.items.push_back({[] { return std::string("MUTE ALL SOUND  ◂ ") + (A::muted ? "ON" : "OFF") + " ▸"; }, nullptr, [](int) { A::toggleMute(); A::sfx("menuMove"); }, nullptr});
    menu.items.push_back(act("CONTROLS", [] { Arg a; a.back = "flight"; Main::setState("controls", a); }));
    menu.items.push_back(act("QUIT TO TITLE (unsaved progress is lost)", [this] { paused = false; Main::setState("title"); }));
  }
  bool uses3D() override { return true; }
  void enter(const Arg& a) override { if (a.resume) { paused = true; return; } t = 0; paused = map = false; Main::setCursor(false); }
  void pause() { if (!paused && UI::flight->mode == "fly" && !UI::flight->dead()) { paused = true; menu.sel = 0; Main::setCursor(true); A::setEngine(-1); } }
  void input(double dt, double W, double H) override {
    if (paused) { if ((I::key("Escape") || I::key("KeyP") || I::padHit(9)) && t > 0.1) { paused = false; Main::setCursor(false); return; } menuInput(menu, W); return; }
    if (I::key("Tab") || I::padHit(8)) { map = !map; if (map) map_.reset(); A::sfx("menuMove"); Main::setCursor(map); }
    if (map) { map_.input(dt, W, H); if (I::key("Escape") || I::padHit(1)) { map = false; Main::setCursor(false); } return; }
    if (I::key("Escape") || I::key("KeyP") || I::padHit(9)) pause();
  }
  void update(double dt) override {
    if (paused) return;
    t += dt; G::cmdr.time += dt;
    Flight& F = *UI::flight;
    if (map) {
      // keep flying straight while the map is open
      auto keys = I::keys, pr = I::pressed; auto pad = I::pad; auto mouse = I::mouse; auto ld = I::lastDevice;
      I::keys.clear(); I::pressed.clear(); I::pad = I::Pad(); I::lastDevice = "keyboard"; I::mouse.buttons = 0; I::mouse.clicked = I::mouse.rclicked = I::mouse.mclicked = false; I::mouse.wheel = 0;
      F.update(dt);
      I::keys = keys; I::pressed = pr; I::pad = pad; I::mouse = mouse; I::lastDevice = ld;
    } else F.update(dt);
    F.bombFlash = std::max(0.0, F.bombFlash - dt);
    updateMessages(dt);
  }
  void draw(Canvas& g, double W, double H) override {
    drawHUD(g, W, H, *UI::flight, t);
    if (map) { g.fillStyle("rgba(2,6,14,0.6)"); g.fillRect(0, 0, W, H); map_.draw(g, W, H, t, 70); glowText(g, "STAR MAP · Tab closes · then press H to jump", W / 2, 36, 18, "#9ad8ff"); }
    if (paused) { g.fillStyle("rgba(2,6,14,0.7)"); g.fillRect(0, 0, W, H); glowText(g, "PAUSED", W / 2, 120, 50, "#9ad8ff"); menuDraw(g, menu, W, Main::clock()); }
  }
};

/* ---------- Game over ---------- */
struct GameOver : State {
  double t = 0; Menu menu;
  GameOver() { menu.y = 470; menu.w = 460; menu.items = {act("RELOAD LAST DOCKING SAVE", [] { if (load("career")) Main::dockAt(); }, [] { return !hasSave("career"); }), act("END CAREER (HIGHSCORE)", [] { Main::endCareer(); })}; }
  bool uses3D() override { return true; }
  void enter(const Arg&) override { t = 0; Main::setCursor(true); A::playSong("gameover"); }
  void input(double, double W, double) override { if (t > 1) menuInput(menu, W); }
  void update(double dt) override { t += dt; auto& c = UI::world.cam; if (!c.onPlayer) c.q = c.q.rotatedY(dt * 0.02); }
  void draw(Canvas& g, double W, double H) override {
    g.fillStyle("rgba(10,0,0,0.5)"); g.fillRect(0, 0, W, H);
    glowText(g, "GAME OVER", W / 2, 170, 64, "#ff5050");
    Commander& c = G::cmdr;
    text(g, "Commander " + c.name + " · " + rankOf(c.killPts) + " · Score " + U::fmt(c.score), W / 2, 250, 20, "#ffffff", AC);
    text(g, std::to_string(c.kills) + " kills · " + std::to_string(c.visited.size()) + " systems visited · " + cr(c.credits) + " Cr", W / 2, 285, 18, "#d8eeff", AC);
    text(g, "Reloading continues from the last time you docked (with the score you had then).", W / 2, 420, 16, "#7aa8c8", AC);
    if (t > 1) menuDraw(g, menu, W, t);
  }
};

/* ---------- Highscores ---------- */
struct Highscores : State {
  double t = 0; int mark = -1;
  void enter(const Arg& a) override { t = 0; mark = a.mark; A::playSong("title"); Main::setCursor(true); }
  void input(double, double, double) override { if (t > 0.4 && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) { A::sfx("menuBack"); Main::setState("title"); } }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g, double W, double H) override {
    titleArt(g, W, H, 0.6);
    glowText(g, "HALL OF LEGENDS", W / 2, 80, 44, "#9ad8ff");
    panel(g, W / 2 - 420, 130, 840, 500);
    text(g, "RANK", W / 2 - 360, 160, 14, "#7aa8c8", AC, LG, 700); text(g, "COMMANDER", W / 2 - 300, 160, 14, "#7aa8c8", AL, LG, 700); text(g, "RATING", W / 2 + 90, 160, 14, "#7aa8c8", AC, LG, 700); text(g, "SCORE", W / 2 + 380, 160, 14, "#7aa8c8", AR, LG, 700);
    auto l = HS::list();
    for (int i = 0; i < (int)l.size(); i++) {
      double y = 200 + i * 42; const char* col = i == mark && !blinkOn(t, 4) ? "#ffd040" : i == 0 ? "#9ad8ff" : "#ffffff";
      text(g, std::to_string(i + 1) + ".", W / 2 - 360, y, 20, col, AC, LG, 700);
      text(g, l[i].name, W / 2 - 300, y, 22, col, AL, LG, 700);
      text(g, l[i].rank, W / 2 + 90, y, 17, col, AC);
      text(g, U::fmt(l[i].score), W / 2 + 380, y, 22, col, AR, LG, 700);
    }
    text(g, "Press any button", W / 2, H - 40, 16, "#7aa8c8", AC);
  }
};

/* ---------- Name entry for the highscore ---------- */
struct NameEntry : State {
  double t = 0; std::string name; int sel = 0, rank = 0;
  struct Cell { std::string ch; double x, y, w, h; };
  static std::vector<Cell> cells(double W) {
    static const char* const KEYS[4] = {"ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123", "456789.-! "};
    std::vector<Cell> v;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) v.push_back({std::string(1, KEYS[r][c]), W / 2 - 330 + c * 66, 320.0 + r * 62, 58, 52});
    v.push_back({"DEL", W / 2 - 330, 568, 190, 52}); v.push_back({"SAVE", W / 2 - 124, 568, 250, 52}); v.push_back({"SKIP", W / 2 + 142, 568, 190, 52});
    return v;
  }
  void enter(const Arg&) override { t = 0; name = G::cmdr.name.substr(0, 12); sel = 0; rank = HS::rank(G::cmdr.score); Main::setCursor(true); }
  void press(const std::string& ch) {
    if (ch == "DEL") { if (!name.empty()) name.pop_back(); A::sfx("menuBack"); }
    else if (ch == "SAVE") store();
    else if (ch == "SKIP") { A::sfx("menuBack"); Main::setState("highscores"); }
    else if (name.size() < 12) { name += ch; A::sfx("menuMove"); }
  }
  void store() {
    std::string n = trim(name); if (n.empty()) n = G::cmdr.name;
    Arg a; a.mark = HS::add({n, rankOf(G::cmdr.killPts), G::cmdr.score});
    A::sfx("menuOk"); Main::setState("highscores", a);
  }
  void input(double, double W, double) override {
    for (auto& s : I::typed) if (nameChar(s, " .-!") && name.size() < 12) { name += (char)std::toupper((unsigned char)s[0]); A::sfx("menuMove"); }
    if (I::rep.count("Backspace") && !name.empty()) { name.pop_back(); A::sfx("menuBack"); }
    if (I::key("Enter") || I::key("NumpadEnter")) { store(); return; }
    if (I::key("Escape")) { A::sfx("menuBack"); Main::setState("highscores"); return; }
    auto c = cells(W);
    auto nav = [](const char* arrow, const char* d, int pad) { return I::rep.count(arrow) || I::pad.dir.count(d) || I::padHit(pad); };
    auto row = [](int i) { return i >= 40 ? 4 : i / 10; }; auto col = [](int i) { return i >= 40 ? i - 40 : i % 10; };
    int s = sel;
    if (nav("ArrowRight", "right", 15)) s = s >= 40 ? 40 + (s - 40 + 1) % 3 : row(s) * 10 + (col(s) + 1) % 10;
    if (nav("ArrowLeft", "left", 14)) s = s >= 40 ? 40 + (s - 40 + 2) % 3 : row(s) * 10 + (col(s) + 9) % 10;
    if (nav("ArrowDown", "down", 13)) s = s >= 40 ? std::min(9, (s - 40) * 4) : s >= 30 ? 40 + std::min(2, (int)(col(s) / 3.4)) : s + 10;
    if (nav("ArrowUp", "up", 12)) s = s >= 40 ? 30 + (s - 40) * 4 : s < 10 ? 40 + std::min(2, (int)(s / 3.4)) : s - 10;
    if (s != sel) { sel = s; A::sfx("menuMove"); }
    int hi = -1;
    for (int i = 0; i < (int)c.size(); i++) if (inRect(c[i].x, c[i].y, c[i].w, c[i].h)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::padHit(0) || (I::mouse.clicked && hi >= 0)) { press(c[I::mouse.clicked && hi >= 0 ? hi : sel].ch); return; }
    if (I::padHit(1)) press("DEL");
    if (I::padHit(9)) store();
  }
  void update(double dt) override { t += dt; }
  void draw(Canvas& g, double W, double H) override {
    titleArt(g, W, H, 0.75);
    glowText(g, "NEW HIGHSCORE", W / 2, 80, 44, "#ffd040");
    text(g, "Rank " + std::to_string(rank + 1) + " with " + U::fmt(G::cmdr.score) + " points", W / 2, 135, 22, "#ffffff", AC);
    text(g, "Enter your name for the Hall of Legends – or skip it.", W / 2, 168, 18, "#9ac8e8", AC);
    panel(g, W / 2 - 260, 200, 520, 80);
    nameField(g, name, W / 2, 242, 36, name.size() < 12 && blinkOn(t, 2.5));
    auto cs = cells(W);
    for (int i = 0; i < (int)cs.size(); i++) {
      auto& c = cs[i]; bool on = i == sel;
      g.fillStyle(on ? "rgba(58,160,255,0.7)" : c.ch.size() > 1 ? "rgba(58,160,255,0.3)" : "rgba(6,14,30,0.85)"); g.fillRect(c.x, c.y, c.w, c.h);
      g.strokeStyle(on ? "#ffffff" : "rgba(90,216,255,0.4)"); g.strokeRect(c.x + 0.5, c.y + 0.5, c.w - 1, c.h - 1);
      text(g, c.ch == " " ? "␣" : c.ch, c.x + c.w / 2, c.y + c.h / 2 + 1, c.ch.size() > 1 ? 16 : 22, "#ffffff", AC, LG, 700);
    }
    text(g, "Type with the keyboard · Enter saves · Esc skips · Gamepad: A types, B deletes, Start saves", W / 2, H - 30, 16, "#7aa8c8", AC);
  }
};

/* ---------- Options and controls ---------- */
struct Back : State {  // screens that lead back to the title or to the paused flight
  double t = 0; std::string back = "title";
  bool uses3D() override { return back == "flight"; }
  void enter(const Arg& a) override { t = 0; back = a.back.empty() ? "title" : a.back; }
  void update(double dt) override { t += dt; }
  void leave() { Arg a; a.resume = back == "flight"; Main::setState(back, a); }
  void ground(Canvas& g, double W, double H, double dim) { if (back == "flight") { g.fillStyle(rgbaS(2, 4, 10, dim)); g.fillRect(0, 0, W, H); } else titleArt(g, W, H, dim); }
};
struct Options : Back {
  Menu menu;
  Options() { menu.y = 200; addOptions(menu.items); menu.items.push_back(act("BACK", [this] { leave(); })); }
  void enter(const Arg& a) override { Back::enter(a); menu.sel = 0; }
  void input(double, double W, double) override { if (I::hit("back")) { A::sfx("menuBack"); leave(); return; } menuInput(menu, W); }
  void draw(Canvas& g, double W, double H) override {
    ground(g, W, H, 0.65);
    glowText(g, "OPTIONS", W / 2, 120, 44, "#9ad8ff");
    menuDraw(g, menu, W, t);
    text(g, "Left / right changes a value · Esc goes back", W / 2, H - 40, 16, "#7aa8c8", AC);
  }
};
struct Controls : Back {
  void input(double, double, double) override { if (t > 0.2 && (I::hit("back") || I::hit("confirm") || I::mouse.clicked || I::padHit(0))) { A::sfx("menuBack"); leave(); } }
  void draw(Canvas& g, double W, double H) override {
    ground(g, W, H, 0.82);
    glowText(g, "CONTROLS", W / 2, 50, 36, "#9ad8ff");
    using R = std::vector<std::pair<const char*, const char*>>;
    static const std::pair<const char*, R> C[3] = {
      {"KEYBOARD", {{"W / ↑, S / ↓", "dive / climb"}, {"A / ←, D / →", "roll"}, {"Q / E", "yaw"}, {"Shift / X", "faster / slower"}, {"Space", "fire laser"}, {"T / M", "target lock / missile"}, {"Z", "E.C.M."}, {"J", "jump drive (in system)"}, {"Tab", "star map"}, {"H / G", "hyperspace / galactic jump"}, {"L", "docking computer"}, {"B", "energy bomb"}, {"Delete", "escape pod"}, {"1–4, 5 / C", "views, chase camera"}, {"Esc / P", "pause"}, {"F / N", "fullscreen / mute"}, {"V", "frame rate display"}}},
      {"MOUSE", {{"cursor offset", "steers (pitch, roll, yaw)"}, {"left button", "fire laser"}, {"right button", "lock + fire missile"}, {"middle button", "cycle targets"}, {"wheel", "throttle"}, {"", ""}, {"IN MENUS", ""}, {"click", "select, buy, sell"}, {"wheel", "zoom the star map"}}},
      {"GAMEPAD", {{"left stick", "pitch and roll"}, {"right stick", "yaw"}, {"RT / LT", "faster / slower"}, {"A", "fire laser"}, {"B / X", "missile / target"}, {"Y", "jump drive"}, {"LB", "E.C.M."}, {"RB", "chase camera"}, {"D-pad ↑", "hyperspace"}, {"D-pad ↓", "docking computer"}, {"D-pad ←", "energy bomb"}, {"D-pad →", "rear view"}, {"Back", "star map"}, {"Start", "pause"}}}};
    double cw = std::min(420.0, (W - 80) / 3), x0 = (W - cw * 3) / 2;
    for (int k = 0; k < 3; k++) {
      double x = x0 + k * cw;
      panel(g, x + 8, 85, cw - 16, H - 175);
      text(g, C[k].first, x + 24, 108, 15, CY, AL, LG, 700);
      for (size_t i = 0; i < C[k].second.size(); i++) { auto& [a, b] = C[k].second[i]; text(g, a, x + 24, 140 + i * 27.0, 16, "#ffd060"); text(g, b, x + cw - 26, 140 + i * 27.0, 16, "#ffffff", AR); }
    }
    wrap(g, "Docking by hand: fly to the station, line up with the glowing slot on the hub, roll with the station's spin and fly in slowly. Or buy a docking computer. Hyperspace: open the star map (Tab), pick a system in range, close the map and press H. Fly away from the station before using the jump drive (J).", 40, H - 72, W - 80, 22, 16, "#bfe6ff");
  }
};
static FlightState* flightState; static Docked* docked;
}  // namespace SH

namespace UI {
using namespace SH;
void init(const std::string& data) {
  flight = new Flight(world);
  Input::invert = Store::getBool("invert", false);
  loadPlanetIcons(data + "/world");
  art = toImg(loadWebp(data + "/img/title.webp"));
  registerState("title", new Title); registerState("newcareer", new NewCareer); registerState("docked", docked = new Docked); registerState("flight", flightState = new FlightState);
  registerState("gameover", new GameOver); registerState("highscores", new Highscores); registerState("nameentry", new NameEntry); registerState("options", new Options); registerState("controls", new Controls);
}
void shutdown() { dropPlanetIcons(); delete flight; flight = nullptr; art = Img(); }
bool flying() { return Main::state == "flight" && !flightState->paused; }
bool still() { return (Main::state == "flight" && flightState->paused) || ((Main::state == "options" || Main::state == "controls") && Main::get(Main::state)->uses3D()); }
void pauseFlight() { if (Main::state == "flight") flightState->pause(); }
bool typing() {
  const std::string& s = Main::state;
  return s == "nameentry" || s == "newcareer" || (s == "docked" && (docked->confirm.on || docked->tab == 4)) || (s == "flight" && flightState->map);
}
bool preview(double* r, std::string& ship, double& angle) {
  if (Main::state != "docked" || !docked->prOn) return false;
  for (int i = 0; i < 4; i++) r[i] = docked->pr[i];
  ship = docked->prShip; angle = docked->t * 0.6;
  return true;
}
void openPause() { flightState->pause(); }
void openMap() { flightState->map = true; map_.reset(); }
void shipyardRow(int i) { docked->row = i; }
}  // namespace UI
