// MOOR MEADOW: playing – the two rangers and their tools, the bars at the top and bottom, the animals that come
// back, weather and seasons, the pause with the field journal, and the end when the moor is alive again.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace MM {
Setup setup;
namespace Test {
bool autoplay = false;
std::function<std::string()> info;
}

static const Rgb PCOL[2] = {Rgb(255, 196, 107), Rgb(143, 208, 255)};
static const char* PHEX[2] = {"#ffc46b", "#8fd0ff"};
static std::string hex(Rgb c) { char b[16]; std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b); return b; }

static bool pausedFlag = false;
bool paused() { return pausedFlag; }
static bool playing = false;
void pauseGame() { if (playing && !pausedFlag) pausedFlag = true; }
bool hasSave() { return Store::has("save") && !Store::getStr("save", "").empty(); }
void autosave() { Store::set("save", world.save()); }

/* ---------- a ranger: the cursor of one player ---------- */
struct Ranger {
  int x = 5, y = 7, tool = T_DAM;
  float sx = 5, sy = 7;            // smooth position (cells)
  float work = -1;                 // seconds of work left, -1 = idle
  int wTool = 0, wx = 0, wy = 0;
  float rep = 0; int repDir = -1;  // key repeat
  float deny = 0;                  // red flash after a "no"
  std::string note; float noteT = 0;
  float autoT = 1;
};

/* ---------- the animals ---------- */
struct Critter {
  int kind = FROG;
  float x = 0, y = 0, x0 = 0, y0 = 0, tx = 0, ty = 0;
  float t = 0, wait = 0, hop = -1, heading = 0, speed = 0, h = 14;
  bool mirror = false, leaving = false, flying = false;
  float alpha = 0;
  int pose = 0;
};

struct Toast { std::string text, sub; float t = 0; Rgb col; };

struct Play : State {
  enum Mode { INTRO, RUN, OVER };
  int mode = INTRO;
  float t = 0, introT = 0;
  int speed = 1;
  Ranger r[2];
  int players = 2;
  std::vector<Critter> critters;
  std::vector<Toast> toasts;
  int pauseSel = 0;
  bool journal = false;
  float overT = 0, frogT = 3, craneCallT = 8, flyOverT = -1;
  std::string songWanted;
  struct Fluff { float x, y, vx, vy, ph; };
  std::vector<Fluff> fluff;
  struct Drop { float x, y, v, len; };
  std::vector<Drop> drops;
  float thunderT = 0;

  void enter(const Arg& a) override {
    playing = true; pausedFlag = false; journal = false;
    players = setup.players;
    if (!a.resume) { world.generate(setup.map); mode = INTRO; introT = 0; }
    else { mode = RUN; world.markAll(); }
    Gfx::terrainReset();
    Gfx::fxClear();
    critters.clear(); toasts.clear(); fluff.clear(); drops.clear();
    t = 0; speed = 1; overT = 0; flyOverT = -1;
    for (int p = 0; p < 2; p++) {
      r[p] = Ranger();
      r[p].x = world.ox + (world.ox < GW / 2 ? 3 : -3) + (p ? 0 : 0);
      r[p].y = std::clamp(world.oy + (p ? 2 : -2), 0, GH - 1);
      r[p].x = std::clamp(r[p].x, 0, GW - 1);
      r[p].sx = (float)r[p].x; r[p].sy = (float)r[p].y;
    }
    if (players == 1) r[0].y = world.oy;
    songWanted.clear();
    music();
    Main::setCursor(true);
    if (a.resume) toast("Welcome back", std::string(MAPDEF[world.map].name) + " · year " + std::to_string(world.year()) + ", " + SEASON_NAME[world.season()], Rgb(255, 244, 220));
  }

  /* ---------- music and nature sounds ---------- */
  void music() {
    static const char* SONG[4] = {"spring", "summer", "autumn", "winter"};
    std::string want = mode == OVER ? "finale" : SONG[world.season()];
    if (want != songWanted) { songWanted = want; A::playSong(want, 2.5f, want != "finale"); }
    int s = world.season();
    static const char* AMB[4] = {"amb_spring", "amb_summer", "amb_winter", "amb_winter"};
    static const float AV[4] = {0.9f, 0.9f, 0.45f, 0.8f};
    A::ambience(0, pausedFlag ? "" : AMB[s], AV[s] * (1 - 0.6f * U::clamp(world.rain / 0.009f, 0, 1)));
    float rv = U::clamp(world.rain / 0.007f, 0, 1.2f);
    A::ambience(1, pausedFlag || rv < 0.02f ? "" : "amb_rain", rv);
  }

  void toast(const std::string& s, const std::string& sub, Rgb c) {
    toasts.push_back({s, sub, 0, c});
    if (toasts.size() > 3) toasts.erase(toasts.begin());
  }

  /* ---------- input ---------- */
  // which gamepad drives which ranger: two pads one each; one pad the second ranger (with two players) or the only one
  int padOf(int p) const {
    int n = (int)I::pads.size();
    if (players == 1) return p == 0 && n > 0 ? 0 : -1;
    if (n >= 2) return p;
    if (n == 1) return p == 1 ? 0 : -1;
    return -1;
  }
  void moveRanger(Ranger& g, int dx, int dy) {
    int nx = std::clamp(g.x + dx, 0, GW - 1), ny = std::clamp(g.y + dy, 0, GH - 1);
    if (nx != g.x || ny != g.y) { g.x = nx; g.y = ny; }
  }
  void selectTool(int p, int tl) {
    tl = (tl + TOOLS) % TOOLS;
    if (r[p].tool != tl) { r[p].tool = tl; A::sfx("tool", 0.7f); }
  }
  void startWork(int p) {
    Ranger& g = r[p];
    if (g.work >= 0) return;
    std::string w = world.why(g.tool, g.x, g.y);
    if (w.empty() || w[0] == '-') {
      A::sfx("deny", 0.8f);
      g.deny = 0.5f; g.note = w.size() > 1 ? w.substr(1) : ""; g.noteT = 2.5f;
      return;
    }
    g.work = 0.45f; g.wTool = g.tool; g.wx = g.x; g.wy = g.y;
  }
  void finishWork(int p) {
    Ranger& g = r[p];
    g.work = -1;
    int tl = g.wTool, x = g.wx, y = g.wy;
    const Cell before = world.c[y][x];
    int wood0 = world.wood, moss0 = world.moss;
    std::string res = world.act(tl, x, y);
    float cx = MX + (x + 0.5f) * CELL, cy = MY + (y + 0.5f) * CELL;
    float pan = (cx - W / 2) / (W / 2) * 0.6f;
    if (!res.empty()) { A::sfx("deny", 0.8f); g.deny = 0.5f; g.note = res; g.noteT = 2.5f; return; }
    switch (tl) {
      case T_DAM: A::sfx("dam", 1, pan); Gfx::flecks(cx, cy, Rgb(120, 84, 50), 10); Gfx::burst(cx, cy, Rgb(170, 200, 220), 6, 60); break;
      case T_CUT:
        if (before.dam) { A::sfx("dam", 0.7f, pan, 0.85f); Gfx::flecks(cx, cy, Rgb(120, 84, 50), 8); }
        else { A::sfx("chop", 1, pan); Gfx::flecks(cx, cy - 10, Rgb(236, 226, 200), 8); Gfx::flecks(cx, cy - 20, Rgb(120, 150, 70), 8); }
        break;
      case T_GATHER: A::sfx("gather", 1, pan); Gfx::flecks(cx, cy, Rgb(140, 170, 60), 12); break;
      default: A::sfx("plant", 1, pan); Gfx::flecks(cx, cy, Rgb(150, 180, 70), 10); break;
    }
    int dw = world.wood - wood0, dm = world.moss - moss0;
    if (dw) Gfx::floatText(cx, cy - 18, (dw > 0 ? "+" : "") + std::to_string(dw) + (std::abs(dw) == 1 ? " board" : " boards"), dw > 0 ? Rgb(255, 226, 160) : Rgb(230, 210, 190));
    if (dm > 0) Gfx::floatText(cx, cy - 18, "+" + std::to_string(dm) + " moss", Rgb(200, 236, 140));
    if (tl == T_PLANT && world.c[y][x].ms < 0.6f) { g.note = "too dry here – the moss may not last"; g.noteT = 3; }
  }

  void playerInput(int p, float dt) {
    Ranger& g = r[p];
    bool kb1 = p == 0, kb2 = p == 1 || (players == 1);
    // keyboard: player 1 W A S D, player 2 the arrows (with one player both work)
    int dx = 0, dy = 0;
    bool act = false, next = false, prev = false;
    int direct = -1;
    bool hitDir = false;
    auto key = [](const char* k) { return I::keys.count(k) > 0; };
    auto press = [](const char* k) { return I::pressed.count(k) > 0; };
    if (kb1) {
      if (key("KeyA")) dx = -1;
      if (key("KeyD")) dx = 1;
      if (key("KeyW")) dy = -1;
      if (key("KeyS")) dy = 1;
      hitDir |= press("KeyA") || press("KeyD") || press("KeyW") || press("KeyS");
      act |= press("Space"); next |= press("KeyE"); prev |= press("KeyQ");
      for (int i = 0; i < 4; i++) if (press(("Digit" + std::to_string(i + 1)).c_str())) direct = i;
    }
    if (kb2) {
      if (key("ArrowLeft")) dx = -1;
      if (key("ArrowRight")) dx = 1;
      if (key("ArrowUp")) dy = -1;
      if (key("ArrowDown")) dy = 1;
      hitDir |= press("ArrowLeft") || press("ArrowRight") || press("ArrowUp") || press("ArrowDown");
      act |= press("Enter") || press("NumpadEnter"); next |= press("ShiftRight"); prev |= press("ControlRight");
      static const char* NP[4] = {"Numpad1", "Numpad2", "Numpad3", "Numpad4"};
      if (players == 2) for (int i = 0; i < 4; i++) if (press(NP[i])) direct = i;
    }
    int pi = padOf(p);
    if (pi >= 0 && pi < (int)I::pads.size()) {
      const auto& pd = I::pads[pi];
      auto pb = [&](int b) { return pd.pressed.count(b) > 0; };
      if (pd.buttons[14] || pd.axes[0] < -0.5f) dx = -1;
      if (pd.buttons[15] || pd.axes[0] > 0.5f) dx = 1;
      if (pd.buttons[12] || pd.axes[1] < -0.5f) dy = -1;
      if (pd.buttons[13] || pd.axes[1] > 0.5f) dy = 1;
      hitDir |= pb(12) || pb(13) || pb(14) || pb(15);
      act |= pb(0); next |= pb(5) || pb(1); prev |= pb(4) || pb(2);
      if (pb(3)) cycleSpeed();
    }
    // the mouse is the first ranger's
    if (p == 0 && I::mouse.inside) {
      int mx = (int)std::floor((I::mouse.x - MX) / CELL), my = (int)std::floor((I::mouse.y - MY) / CELL);
      bool onMap = mx >= 0 && my >= 0 && mx < GW && my < GH;
      if (onMap && I::mouse.moved && g.work < 0) { g.x = mx; g.y = my; }
      if (onMap && I::mouse.clicked) { if (g.work < 0) { g.x = mx; g.y = my; } act = true; }
      if (I::mouse.rclicked) next = true;
      if (I::mouse.wheel) { if (I::mouse.wheel > 0) prev = true; else next = true; }
    }
    if (next) selectTool(p, g.tool + 1);
    if (prev) selectTool(p, g.tool - 1);
    if (direct >= 0) selectTool(p, direct);
    if (g.work < 0) {
      int dir = dx || dy ? (dx + 1) * 3 + (dy + 1) : -1;
      if (dir < 0) { g.repDir = -1; }
      else if (hitDir || dir != g.repDir) { moveRanger(g, dx, dy); g.repDir = dir; g.rep = 0.26f; }
      else { g.rep -= dt; if (g.rep <= 0) { moveRanger(g, dx, dy); g.rep = 0.075f; } }
      if (act) startWork(p);
    }
  }
  void cycleSpeed() { speed = speed == 1 ? 2 : speed == 2 ? 4 : 1; A::sfx("tool", 0.8f, 0, speed == 1 ? 0.9f : speed == 2 ? 1.1f : 1.3f); }

  void input(double dtd) override {
    float dt = (float)dtd;
    if (mode == INTRO) {
      if (introT > 0.6f && (I::hit("confirm") || I::mouse.clicked || (!I::pads.empty() && I::pads[0].pressed.count(0)) || (I::pads.size() > 1 && I::pads[1].pressed.count(0)))) {
        mode = RUN; A::sfx("go"); I::mouse.clicked = false;
      }
      if (I::hit("back")) {
        A::sfx("back");
        if (world.time > 0) mode = RUN;
        else { playing = false; A::ambience(0, "", 0); A::ambience(1, "", 0); Main::setState("title"); }
      }
      return;
    }
    if (mode == OVER) return;
    bool startBtn = false;
    for (auto& pd : I::pads) if (pd.pressed.count(9)) startBtn = true;
    if (pausedFlag) { pauseInput(startBtn); return; }
    if (I::pressed.count("Escape") || I::pressed.count("KeyP") || startBtn) { pausedFlag = true; pauseSel = 0; journal = false; A::sfx("back"); music(); return; }
    bool journalBtn = I::pressed.count("KeyJ") > 0;
    for (auto& pd : I::pads) if (pd.pressed.count(8)) journalBtn = true;
    if (journalBtn) { pausedFlag = true; journal = true; A::sfx("ok"); music(); return; }
    if (I::pressed.count("Tab")) cycleSpeed();
    // clicks on the bars: tools and speed
    if (I::mouse.clicked) {
      for (int p = 0; p < players; p++)
        for (int k = 0; k < TOOLS; k++) {
          float x, y; toolPos(p, k, x, y);
          if (UI::inRect(I::mouse.x, I::mouse.y, x, y, 46, 46)) { selectTool(p, k); I::mouse.clicked = false; }
        }
      if (UI::inRect(I::mouse.x, I::mouse.y, 466, 8, 86, 40)) { cycleSpeed(); I::mouse.clicked = false; }
    }
    for (int p = 0; p < players; p++) playerInput(p, dt);
  }

  /* ---------- pause and journal ---------- */
  void pauseInput(bool startBtn) {
    if (journal) {
      bool any = I::hit("back") || I::hit("confirm") || I::mouse.clicked || I::pressed.count("KeyJ") || startBtn;
      for (auto& pd : I::pads) if (pd.pressed.count(8) || pd.pressed.count(1)) any = true;
      if (any) { journal = false; A::sfx("back"); if (pauseSel != 1) { pausedFlag = false; music(); } }
      return;
    }
    const int n = 4;
    if (I::hit("up")) { pauseSel = (pauseSel + n - 1) % n; A::sfx("move", 0.8f); }
    if (I::hit("down")) { pauseSel = (pauseSel + 1) % n; A::sfx("move", 0.8f); }
    int hi = -1;
    for (int i = 0; i < n; i++) if (UI::inRect(I::mouse.x, I::mouse.y, W / 2 - 200, 300 + i * 62.f - 26, 400, 52)) hi = i;
    if (I::mouse.moved && hi >= 0) pauseSel = hi;
    bool ok = I::hit("confirm") || (I::mouse.clicked && hi >= 0);
    if (I::pressed.count("Escape") || I::pressed.count("KeyP") || startBtn) { pausedFlag = false; A::sfx("ok"); music(); return; }
    if (!ok) return;
    A::sfx("ok");
    switch (pauseSel) {
      case 0: pausedFlag = false; music(); break;
      case 1: journal = true; break;
      case 2: journal = false; pausedFlag = false; mode = INTRO; introT = 0.6f; break;
      default: autosave(); playing = false; pausedFlag = false; A::ambience(0, "", 0); A::ambience(1, "", 0); Main::setState("title"); break;
    }
  }

  /* ---------- the game running ---------- */
  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt;
    if (mode == INTRO) { introT += dt; Gfx::fxUpdate(dt); return; }
    if (pausedFlag) return;
    float gdt = dt * speed;
    if (mode == RUN) world.update(gdt);
    for (int p = 0; p < players; p++) {
      Ranger& g = r[p];
      float k = std::min(1.f, dt * 16);
      g.sx += (g.x - g.sx) * k; g.sy += (g.y - g.sy) * k;
      if (g.work >= 0) { g.work -= dt; if (g.work < 0) finishWork(p); }
      g.deny = std::max(0.f, g.deny - dt);
      g.noteT = std::max(0.f, g.noteT - dt);
      if (Test::autoplay && mode == RUN && g.work < 0) {
        g.autoT -= gdt;
        if (g.autoT <= 0) {
          g.autoT = 2.2f + p * 0.7f;
          int tl, x, y;
          if (world.autoAct(tl, x, y)) { g.tool = tl; g.x = x; g.y = y; startWork(p); }
        }
      }
    }
    notes();
    critterUpdate(dt, gdt);
    weatherFx(dt);
    for (auto& ts : toasts) ts.t += dt;
    toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [](const Toast& x) { return x.t > 4.5f; }), toasts.end());
    Gfx::fxUpdate(dt);
    music();
    if (mode == OVER) {
      overT += dt;
      if (overT > 9) { recordFinish(); Main::setState("results"); }
    }
  }

  void notes() {
    for (auto& n : world.notes) {
      switch (n.kind) {
        case N_SEASON:
          A::sfx("season", 0.6f);
          toast(SEASON_NAME[n.arg], n.arg == SPRING ? "Year " + std::to_string(world.year()) : std::string(), Rgb(255, 244, 220));
          autosave();
          break;
        case N_WOOD: A::sfx("wood", 0.8f); toast("The village brings " + std::to_string(n.arg) + " boards", "for new dams", Rgb(255, 226, 160)); break;
        case N_GOAL: A::sfx("goal"); toast("Goal reached", goalText(MAPDEF[world.map].goals[n.arg]), Rgb(200, 240, 150)); break;
        case N_SPECIES: {
          A::sfx("species");
          static const char* SAY[SPECIES_N] = {"Moor frogs have come back!", "Sundew grows in the moss!", "Dragonflies hunt over the pools!", "Curlews call over the moor!", "The cotton grass is in bloom!", "A pair of cranes has come to nest!"};
          toast(SAY[n.arg], "written into the field journal (J)", Rgb(255, 236, 170));
          if (n.arg == FROG) A::sfx("frog", 0.7f);
          if (n.arg == CRANES) A::sfx("crane_duet", 0.9f);
          break;
        }
        case N_FINISHED:
          mode = OVER; overT = 0; A::sfx("finish"); flyOverT = 0;
          toast("The moor is alive again", "", Rgb(255, 240, 200));
          for (int i = 0; i < 2; i++) spawnFlyOver(i);
          A::sfx("crane_duet", 1);
          break;
        case N_RAIN: if (n.arg == 3) thunderT = 2 + U::rand(3); break;
        case N_BIRCH_DIES: break;
      }
    }
    world.notes.clear();
  }

  void recordFinish() {
    // records: the fastest restoration of each moor
    char key[16]; std::snprintf(key, sizeof key, "rec%d", world.map);
    int seasons = (int)std::lround(world.finishTime / SEASON);
    std::string old = Store::getStr(key, "");
    int oldS = old.empty() ? 1 << 30 : std::atoi(old.c_str());
    time_t now = std::time(nullptr);
    char date[16]; std::strftime(date, sizeof date, "%d.%m.%Y", std::localtime(&now));
    if (seasons < oldS) Store::set(key, std::to_string(seasons) + "|" + (players == 2 ? UI::pairName() : UI::playerName(0)) + "|" + date);
    autosave();
  }

  /* ---------- the animals ---------- */
  bool cellOk(int kind, int x, int y) const {
    if (!world.inside(x, y)) return false;
    const Cell& k = world.c[y][x];
    switch (kind) {
      case FROG: return !k.ditch && k.d > 0.03f && k.d < 0.4f;
      case CURLEW: return !k.ditch && k.d < 0.06f && k.ms > 0.7f && (k.veg == NONE || k.veg == SEDGE || k.veg == COTTON || k.veg == MOSS);
      case DRAGONFLY: return k.d > 0.12f;
      case CRANES: return !k.ditch && (k.veg == REED || (k.d > 0.05f && k.d < 0.4f));
    }
    return false;
  }
  bool findCell(int kind, int& x, int& y, int nearX = -1, int nearY = -1, int radius = 99) const {
    for (int tries = 0; tries < 80; tries++) {
      int cx = nearX < 0 ? U::randi(0, GW - 1) : nearX + U::randi(-radius, radius);
      int cy = nearY < 0 ? U::randi(0, GH - 1) : nearY + U::randi(-radius, radius);
      if (cellOk(kind, cx, cy)) { x = cx; y = cy; return true; }
    }
    return false;
  }
  static float px(int x) { return MX + (x + 0.5f) * CELL; }
  static float py(int y) { return MY + (y + 0.5f) * CELL; }
  void spawnFlyOver(int i) {
    Critter c; c.kind = CRANES; c.flying = true; c.leaving = true; c.pose = 9;
    c.x = -80 - i * 70; c.y = 200 + i * 40; c.tx = W + 200; c.ty = 120 + i * 30; c.speed = 150; c.h = 46; c.alpha = 1; c.t = i * 0.3f;
    critters.push_back(c);
  }
  void critterUpdate(float dt, float gdt) {
    int s = world.season();
    int want[SPECIES_N] = {};
    if (world.species[FROG] && (s == SPRING || s == SUMMER)) want[FROG] = std::min(7, (int)world.shallow / 5 + 1);
    if (world.species[DRAGONFLY] && s == SUMMER) want[DRAGONFLY] = std::min(5, (int)world.waterCells / 6 + 1);
    if (world.species[CURLEW] && (s == SPRING || s == SUMMER)) want[CURLEW] = 2;
    if (world.species[CRANES] && s != WINTER) want[CRANES] = 2;
    int have[SPECIES_N] = {};
    for (auto& c : critters) if (!c.leaving) have[c.kind]++;
    for (int k : {FROG, DRAGONFLY, CURLEW, CRANES}) {
      // send away what is too many
      for (auto& c : critters) if (have[k] > want[k] && c.kind == k && !c.leaving) { c.leaving = true; have[k]--; if (k == CRANES) { c.flying = true; c.tx = c.x < W / 2 ? -160 : W + 160; c.ty = U::rand(80, 300); c.speed = 120; } }
      for (int i = have[k]; i < want[k]; i++) {
        Critter c; c.kind = k;
        int x, y;
        if (k == CRANES) {
          // they fly in from the edge to the reeds by the water
          int nx = -1, ny = -1;
          for (auto& o : critters) if (o.kind == CRANES && !o.leaving) { nx = (int)((o.tx - MX) / CELL); ny = (int)((o.ty - MY) / CELL); }
          if (!findCell(CRANES, x, y, nx, ny, nx < 0 ? 99 : 2)) break;
          c.tx = px(x) + U::rand(-8, 8); c.ty = py(y) + 8;
          bool left = U::random() < 0.5f;
          c.x = left ? -120 : W + 120; c.y = U::rand(80, 260); c.flying = true; c.speed = 130; c.h = 44;
          if (have[k] == 0 && i == 0) A::sfx("crane_call" + std::to_string(U::randi(1, 4)), 0.7f);
        } else {
          if (!findCell(k, x, y)) break;
          c.x = c.tx = px(x) + U::rand(-12, 12); c.y = c.ty = py(y) + U::rand(-8, 10);
          c.h = k == FROG ? 15 : k == CURLEW ? 30 : 22;
          c.wait = U::rand(1, 5);
          if (k == DRAGONFLY) { c.heading = U::rand(U::TAU); c.speed = 60; }
        }
        c.mirror = U::random() < 0.5f;
        critters.push_back(c);
      }
    }
    for (auto& c : critters) {
      c.t += dt;
      c.alpha = c.leaving && !c.flying ? std::max(0.f, c.alpha - dt) : std::min(1.f, c.alpha + dt * 1.5f);
      switch (c.kind) {
        case FROG:
          if (c.hop >= 0) {
            c.hop += dt / 0.45f;
            float e = std::min(1.f, c.hop);
            c.x = U::lerp(c.x0, c.tx, e); c.y = U::lerp(c.y0, c.ty, e) - std::sin(e * U::PI) * 14;
            if (c.hop >= 1) { c.hop = -1; c.y = c.ty; if (U::random() < 0.4f) A::sfx("splash", 0.25f, (c.x - W / 2) / W); }
          } else if ((c.wait -= gdt) <= 0) {
            int x, y;
            if (findCell(FROG, x, y, (int)((c.x - MX) / CELL), (int)((c.y - MY) / CELL), 2)) {
              c.x0 = c.x; c.y0 = c.y; c.tx = px(x) + U::rand(-12, 12); c.ty = py(y) + U::rand(-8, 10); c.hop = 0; c.mirror = c.tx > c.x;
            }
            c.wait = U::rand(3, 9);
          }
          break;
        case CURLEW: {
          float dx = c.tx - c.x, dy = c.ty - c.y, d = std::hypot(dx, dy);
          if (d > 1) { float v = std::min(d, 18 * gdt); c.x += dx / d * v; c.y += dy / d * v; c.mirror = dx > 0; c.pose = (int)(c.t * 4) % 2; }
          else if ((c.wait -= gdt) <= 0) {
            int x, y;
            if (findCell(CURLEW, x, y, (int)((c.x - MX) / CELL), (int)((c.y - MY) / CELL), 3)) { c.tx = px(x) + U::rand(-10, 10); c.ty = py(y) + U::rand(-6, 10); }
            c.wait = U::rand(2, 6);
          }
          break;
        }
        case DRAGONFLY: {
          // darting: fly straight, hover, turn
          if ((c.wait -= dt) <= 0) {
            int x, y;
            if (findCell(DRAGONFLY, x, y, (int)((c.x - MX) / CELL), (int)((c.y - MY) / CELL), 4)) { c.tx = px(x) + U::rand(-15, 15); c.ty = py(y) + U::rand(-15, 15); }
            c.wait = U::rand(0.8f, 2.5f);
          }
          float dx = c.tx - c.x, dy = c.ty - c.y, d = std::hypot(dx, dy);
          if (d > 2) {
            float want2 = std::atan2(dy, dx);
            c.heading += U::angDiff(want2, c.heading) * std::min(1.f, dt * 8);
            float v = std::min(d * 3, 160.f);
            c.x += std::cos(c.heading) * v * dt; c.y += std::sin(c.heading) * v * dt;
          }
          break;
        }
        case CRANES: {
          if (c.flying) {
            float dx = c.tx - c.x, dy = c.ty - c.y, d = std::hypot(dx, dy);
            c.mirror = dx < 0;
            float v = c.speed * (c.leaving ? 1 : U::clamp(d / 160, 0.35f, 1)) * dt;
            if (d > v + 1) { c.x += dx / d * v; c.y += dy / d * v; }
            else if (!c.leaving) { c.x = c.tx; c.y = c.ty; c.flying = false; c.wait = U::rand(4, 10); c.pose = 0; }
            else c.alpha = 0;
          } else if ((c.wait -= dt) <= 0) {
            static const int POSES[5] = {0, 1, 0, 2, 3};
            c.pose = POSES[U::randi(0, 4)];
            c.wait = c.pose == 2 ? 2.2f : U::rand(4, 10);
            if (c.pose == 2 && (craneCallT -= 1) < 0) { craneCallT = 3; A::sfx("crane_call" + std::to_string(U::randi(1, 4)), 0.45f, (c.x - W / 2) / W * 0.6f); }
          }
          break;
        }
      }
    }
    critters.erase(std::remove_if(critters.begin(), critters.end(), [](const Critter& c) {
      return c.leaving && ((c.flying && (c.x < -200 || c.x > W + 220 || c.alpha <= 0)) || (!c.flying && c.alpha <= 0)); }), critters.end());
    // now and then a frog calls
    if (want[FROG] && (frogT -= dt) <= 0) { frogT = U::rand(5, 14); A::sfx("frog", 0.35f, U::rand(-0.6f, 0.6f), U::rand(0.92f, 1.08f)); }
  }
  void critterDraw(Canvas& ctx, bool flyingPass) {
    std::vector<const Critter*> list;
    for (auto& c : critters) if ((c.kind == DRAGONFLY || (c.kind == CRANES && c.flying)) == flyingPass) list.push_back(&c);
    std::sort(list.begin(), list.end(), [](const Critter* a, const Critter* b) { return a->y < b->y; });
    for (const Critter* cp : list) {
      const Critter& c = *cp;
      switch (c.kind) {
        case FROG: Gfx::sprite(ctx, "frog", c.x, c.y, c.h, c.mirror, c.alpha); break;
        case CURLEW: Gfx::sprite(ctx, "curlew", c.x, c.y + (c.pose ? 0.6f : 0), c.h, c.mirror, c.alpha); break;
        case DRAGONFLY: {
          ctx.save();
          ctx.fillStyle(rgba(0, 0, 0, 0.12f * c.alpha)); ctx.beginPath(); ctx.ellipse(c.x + 10, c.y + 22, 8, 3, 0, 0, U::TAU); ctx.fill();
          ctx.restore();
          Gfx::spriteRot(ctx, "dragonfly", c.x, c.y, c.h, c.heading + U::PI / 2, c.alpha);
          break;
        }
        case CRANES: {
          if (c.flying) {
            // a slow wing beat: two frames, crossed over
            float w = std::fmod(c.t * 0.9f, 1.f), f = U::clamp((w - 0.5f) / 0.16f * 0.5f + 0.5f, 0, 1);
            f = f * f * (3 - 2 * f);
            float sh = std::sin(c.t * U::TAU * 0.9f) * 3;
            ctx.save(); ctx.fillStyle(rgba(0, 0, 0, 0.1f)); ctx.beginPath(); ctx.ellipse(c.x, c.y + 70, 24, 6, 0, 0, U::TAU); ctx.fill(); ctx.restore();
            Gfx::sprite(ctx, "cranefly1", c.x, c.y + sh, c.h * 0.9f, c.mirror, c.alpha * std::min(1.f, (1 - f) * 2));
            Gfx::sprite(ctx, "cranefly2", c.x, c.y + sh, c.h * 0.75f, c.mirror, c.alpha * std::min(1.f, f * 2));
          } else {
            static const char* P[4] = {"crane", "crane2", "cranecall", "cranebow"};
            Gfx::sprite(ctx, P[c.pose], c.x, c.y, c.h, c.mirror, c.alpha);
          }
          break;
        }
      }
    }
  }

  /* ---------- weather ---------- */
  void weatherFx(float dt) {
    bool snow = world.season() == WINTER;
    int want = (int)(U::clamp(world.rain / 0.009f, 0, 1) * (snow ? 160 : 260));
    while ((int)drops.size() < want) drops.push_back({U::rand(MX, MX + GW * CELL + 60), U::rand(MY - 40, MY + GH * CELL), snow ? U::rand(30, 60) : U::rand(520, 700), U::rand(10, 18)});
    if ((int)drops.size() > want) drops.resize(std::max(0, (int)drops.size() - 3));
    for (auto& d : drops) {
      d.y += d.v * dt; d.x -= (snow ? 12 + 10 * std::sin(d.y * 0.05f) : 50) * dt;
      if (d.y > MY + GH * CELL) { d.y = MY - 20; d.x = U::rand(MX, MX + GW * CELL + 60); }
    }
    if (thunderT > 0 && (thunderT -= dt) <= 0) A::sfx("thunder", 0.6f);
    // the white fluff of the cotton grass in early summer
    bool fl = world.species[COTTONSEA] && world.season() == SUMMER && world.seasonT() < 0.6f;
    if (fl && fluff.size() < 40 && U::chance(0.25f)) fluff.push_back({U::rand(MX, MX + GW * CELL), U::rand(MY, MY + GH * CELL), U::rand(10, 25), U::rand(-6, 4), U::rand(U::TAU)});
    for (auto& f : fluff) { f.ph += dt; f.x += (f.vx + 8 * std::sin(f.ph)) * dt; f.y += (f.vy + 5 * std::cos(f.ph * 1.3f)) * dt; }
    fluff.erase(std::remove_if(fluff.begin(), fluff.end(), [&](const Fluff& f) { return f.x > MX + GW * CELL || f.ph > 12 || (!fl && U::random() < 0.02f); }), fluff.end());
  }

  /* ---------- drawing ---------- */
  void toolPos(int p, int k, float& x, float& y) const {
    x = p == 0 ? 14 + k * 50.f : W - 14 - 46 - (TOOLS - 1 - k) * 50.f;
    y = 5;
  }
  void toolIcon(Canvas& ctx, int k, float x, float y, float s, float alpha = 1) {
    float cx = x + s / 2, cy = y + s / 2;
    switch (k) {
      case T_DAM: Gfx::sprite(ctx, "dam", cx, cy + s * 0.22f, s * 0.42f, false, alpha); break;
      case T_CUT: {
        ctx.save(); ctx.globalAlpha(alpha); ctx.translate(cx, cy); ctx.rotate(-0.6f); ctx.scale(s / 46, s / 46);
        ctx.fillStyle("#8a5a32"); ctx.beginPath(); ctx.roundRect(-2.5f, -16, 5, 34, 2); ctx.fill();
        ctx.fillStyle("#cfd6dc"); ctx.beginPath(); ctx.moveTo(-2, -15); ctx.lineTo(12, -18); ctx.quadraticCurveTo(16, -10, 12, -2); ctx.lineTo(-2, -6); ctx.closePath(); ctx.fill();
        ctx.strokeStyle("rgba(40,40,40,0.6)"); ctx.lineWidth(1.2f); ctx.stroke();
        ctx.restore();
        break;
      }
      default: {
        Gfx::sprite(ctx, "moss", cx, cy + s * 0.26f, s * 0.46f, false, alpha);
        ctx.save(); ctx.globalAlpha(alpha);
        bool up = k == T_GATHER;
        ctx.translate(cx + s * 0.28f, cy - s * 0.18f);
        ctx.fillStyle(up ? "#fff1c4" : "#d8ffb0"); ctx.strokeStyle("rgba(30,30,20,0.8)"); ctx.lineWidth(1.5f);
        ctx.beginPath();
        float d = up ? -1.f : 1.f;
        ctx.moveTo(-3, -4 * d); ctx.lineTo(3, -4 * d); ctx.lineTo(3, 2 * d); ctx.lineTo(7, 2 * d); ctx.lineTo(0, 9 * d); ctx.lineTo(-7, 2 * d); ctx.lineTo(-3, 2 * d); ctx.closePath();
        ctx.fill(); ctx.stroke();
        ctx.restore();
      }
    }
  }
  void topBar(Canvas& ctx) {
    ctx.fillStyle(linear(0, 0, 0, 56).stop(0, "rgba(34,30,22,0.96)").stop(1, "rgba(22,20,16,0.96)"));
    ctx.fillRect(0, 0, W, 56);
    ctx.fillStyle("rgba(255,236,200,0.18)"); ctx.fillRect(0, 55, W, 1);
    for (int p = 0; p < players; p++)
      for (int k = 0; k < TOOLS; k++) {
        float x, y; toolPos(p, k, x, y);
        bool sel = r[p].tool == k;
        ctx.fillStyle(sel ? rgba(PCOL[p].r, PCOL[p].g, PCOL[p].b, 0.28f) : rgba(255, 255, 255, 0.06f));
        ctx.beginPath(); ctx.roundRect(x, y, 46, 46, 10); ctx.fill();
        if (sel) { ctx.strokeStyle(PHEX[p]); ctx.lineWidth(2.5f); ctx.stroke(); }
        toolIcon(ctx, k, x, y, 46, sel ? 1 : 0.6f);
        char key[8];
        std::snprintf(key, sizeof key, "%d", k + 1);
        ctx.font(800, 11, Family::Sans); ctx.textAlign(Align::Left); ctx.textBaseline(Baseline::Top);
        ctx.fillStyle(sel ? "#ffffff" : "rgba(255,255,255,0.5)"); ctx.fillText(key, x + 4, y + 3);
      }
    float x0 = players == 2 ? 228 : 228;
    // year and season with a little dial
    int s = world.season();
    static const char* SC[4] = {"#9fd27a", "#f2cf5b", "#e08a3c", "#b8d4ec"};
    float cx = x0 + 22, cy = 28;
    ctx.strokeStyle("rgba(255,255,255,0.15)"); ctx.lineWidth(5); ctx.beginPath(); ctx.arc(cx, cy, 15, 0, U::TAU); ctx.stroke();
    ctx.strokeStyle(SC[s]); ctx.beginPath(); ctx.arc(cx, cy, 15, -U::PI / 2, -U::PI / 2 + U::TAU * world.seasonT()); ctx.stroke();
    UI::text(ctx, std::to_string(world.year()), cx, cy + 1, 15, "#ffffff", Align::Center, 800);
    UI::text(ctx, SEASON_NAME[s], x0 + 46, 20, 19, SC[s], Align::Left, 800);
    UI::text(ctx, "year " + std::to_string(world.year()), x0 + 46, 40, 14, "#d8cfbe", Align::Left, 700);
    // speed
    ctx.fillStyle(speed > 1 ? "rgba(255,226,160,0.22)" : "rgba(255,255,255,0.07)"); ctx.beginPath(); ctx.roundRect(466, 8, 86, 40, 10); ctx.fill();
    UI::text(ctx, speed == 1 ? "▶ 1×" : speed == 2 ? "▶▶ 2×" : "▶▶▶ 4×", 509, 29, 17, speed > 1 ? "#ffe2a0" : "#e8e0d0", Align::Center, 800);
    // boards and moss
    Gfx::sprite(ctx, "dam", 588, 40, 16);
    UI::text(ctx, std::to_string(world.wood), 612, 28, 22, "#ffe2a0", Align::Left, 800);
    Gfx::sprite(ctx, "moss", 668, 42, 22);
    UI::text(ctx, std::to_string(world.moss) + "/" + std::to_string(MOSS_MAX), 684, 28, 22, "#d8f5a8", Align::Left, 800);
    // carbon dioxide
    float co = world.co2Rate;
    char b[64];
    std::snprintf(b, sizeof b, "%s %d t", co >= 0 ? "↑" : "↓", (int)std::lround(std::fabs(co)));
    UI::text(ctx, "CO2 a year", 760, 18, 13, "#d8cfbe", Align::Left, 700);
    UI::text(ctx, b, 760, 38, 19, co >= 0 ? "#ffb08a" : "#a8f0a0", Align::Left, 800);
    UI::text(ctx, co >= 0 ? "released" : "stored", 838, 38, 13, co >= 0 ? "#ffb08a" : "#a8f0a0", Align::Left, 700);
    // the field journal: who has come back
    static const char* ICON[SPECIES_N] = {"frog", "sundew", "dragonfly", "curlew", "cotton", "crane"};
    float jx = players == 2 ? 900 : 930;
    for (int i = 0; i < SPECIES_N; i++) {
      float x = jx + i * 34 + 14, y = 28;
      bool on = world.species[i];
      ctx.fillStyle(on ? "rgba(255,236,180,0.22)" : "rgba(255,255,255,0.05)"); ctx.beginPath(); ctx.arc(x, y, 15, 0, U::TAU); ctx.fill();
      if (on) { ctx.strokeStyle("rgba(255,236,180,0.7)"); ctx.lineWidth(1.5f); ctx.stroke(); }
      float h = i == CRANES ? 28 : i == CURLEW ? 24 : i == DRAGONFLY ? 20 : 20;
      if (i == DRAGONFLY) Gfx::spriteRot(ctx, ICON[i], x, y, h, 0.5f, on ? 1 : 0.3f);
      else Gfx::sprite(ctx, ICON[i], x, y + h * 0.45f, h, false, on ? 1 : 0.3f);
    }
  }
  void bottomBar(Canvas& ctx) {
    float y0 = MY + GH * CELL + 4;
    ctx.fillStyle(linear(0, y0, 0, H).stop(0, "rgba(34,30,22,0.96)").stop(1, "rgba(22,20,16,0.96)"));
    ctx.fillRect(0, y0, W, H - y0);
    ctx.fillStyle("rgba(255,236,200,0.18)"); ctx.fillRect(0, y0, W, 1);
    float cy = (y0 + H) / 2;
    // the goals of this moor
    const MapDef& md = MAPDEF[world.map];
    for (int i = 0; i < 3; i++) {
      float x = 382 + i * 174, w = 166;
      float pr = world.goalDone[i] ? 1 : world.progress(md.goals[i]);
      ctx.fillStyle("rgba(255,255,255,0.06)"); ctx.beginPath(); ctx.roundRect(x, y0 + 7, w, H - y0 - 14, 9); ctx.fill();
      ctx.fillStyle(world.goalDone[i] ? "rgba(150,220,110,0.5)" : "rgba(255,214,140,0.35)");
      ctx.beginPath(); ctx.roundRect(x, y0 + 7, std::max(10.f, w * pr), H - y0 - 14, 9); ctx.fill();
      std::string gt = goalShort(md.goals[i]);
      ctx.save(); ctx.clipRect(x + 4, y0, w - 8, H - y0);
      UI::text(ctx, (world.goalDone[i] ? "✓ " : "") + gt, x + w / 2, cy, 14, world.goalDone[i] ? "#e8ffd8" : "#fff4e0", Align::Center, 800);
      ctx.restore();
    }
    for (int p = 0; p < players; p++) {
      const Ranger& g = r[p];
      float x = p == 0 ? 16 : W - 16;
      Align al = p == 0 ? Align::Left : Align::Right;
      std::string where = world.describe(g.x, g.y);
      std::string what = g.noteT > 0 ? g.note : world.why(g.tool, g.x, g.y);
      bool no = g.noteT > 0 ? g.deny > 0 : (!what.empty() && what[0] == '-');
      if (!what.empty() && what[0] == '-') what = what.substr(1);
      UI::text(ctx, where, x, cy - 10, 14, PHEX[p], al, 800);
      UI::text(ctx, what, x, cy + 10, 14, no ? "#c9bfae" : "#ffffff", al, 700);
    }
  }
  void cursor(Canvas& ctx, int p) {
    const Ranger& g = r[p];
    float x = MX + g.sx * CELL, y = MY + g.sy * CELL;
    if (players == 2 && r[0].x == r[1].x && r[0].y == r[1].y) { x += p ? 3 : -3; y += p ? 3 : -3; }
    Rgb c = g.deny > 0 ? Rgb(255, 120, 100) : PCOL[p];
    float pulse = 0.75f + 0.25f * std::sin(t * 5 + p * 2);
    ctx.save();
    ctx.lineJoin(BL_STROKE_JOIN_ROUND);
    ctx.strokeStyle(rgba(0, 0, 0, 0.45f)); ctx.lineWidth(5); ctx.beginPath(); ctx.roundRect(x + 1, y + 1, CELL - 2, CELL - 2, 8); ctx.stroke();
    ctx.strokeStyle(rgba(c.r, c.g, c.b, pulse)); ctx.lineWidth(2.5f); ctx.beginPath(); ctx.roundRect(x + 1, y + 1, CELL - 2, CELL - 2, 8); ctx.stroke();
    // the tool, small, at the corner
    float ix = p == 0 ? x - 16 : x + CELL - 14, iy = y - 16;
    ctx.fillStyle(rgba(20, 18, 14, 0.75f)); ctx.beginPath(); ctx.arc(ix + 15, iy + 15, 13, 0, U::TAU); ctx.fill();
    ctx.strokeStyle(rgba(c.r, c.g, c.b, 0.9f)); ctx.lineWidth(1.5f); ctx.stroke();
    toolIcon(ctx, g.work >= 0 ? g.wTool : g.tool, ix + 2, iy + 2, 26);
    if (g.work >= 0) {
      float k = 1 - g.work / 0.45f;
      ctx.strokeStyle(rgba(255, 255, 255, 0.95f)); ctx.lineWidth(3.5f); ctx.lineCap(BL_STROKE_CAP_ROUND);
      ctx.beginPath(); ctx.arc(x + CELL / 2, y + CELL / 2, CELL * 0.32f, -U::PI / 2, -U::PI / 2 + U::TAU * k); ctx.stroke();
    }
    ctx.restore();
  }
  void weatherDraw(Canvas& ctx) {
    float mw = GW * CELL, mh = GH * CELL;
    ctx.save();
    ctx.clipRect(MX, MY, mw, mh);
    // cloud shadows drifting over the moor
    float cl = world.cloud;
    if (cl > 0.05f) {
      for (int i = 0; i < 4; i++) {
        float x = MX + std::fmod(world.time * 6 + i * 420, mw + 600) - 300, y = MY + 80 + std::fmod(i * 173.f, mh - 100);
        ctx.fillStyle(radial(x, y, 0, x, y, 300).stop(0, rgba(20, 30, 40, 0.16f * cl)).stop(1, rgba(20, 30, 40, 0)));
        ctx.fillRect(x - 300, y - 300, 600, 600);
      }
    }
    if (world.rain > 0.0005f) { ctx.fillStyle(rgba(30, 40, 56, U::clamp(world.rain / 0.009f, 0, 1) * 0.18f)); ctx.fillRect(MX, MY, mw, mh); }
    bool snow = world.season() == WINTER;
    if (snow) {
      ctx.fillStyle("rgba(255,255,255,0.85)");
      for (auto& d : drops) { ctx.beginPath(); ctx.arc(d.x, d.y, 1.8f, 0, U::TAU); ctx.fill(); }
    } else if (!drops.empty()) {
      ctx.strokeStyle("rgba(210,225,240,0.45)"); ctx.lineWidth(1.3f);
      ctx.beginPath();
      for (auto& d : drops) { ctx.moveTo(d.x, d.y); ctx.lineTo(d.x + d.len * 0.08f, d.y - d.len); }
      ctx.stroke();
    }
    for (auto& f : fluff) { float a = std::min(1.f, f.ph) * std::min(1.f, (12 - f.ph) / 2); ctx.fillStyle(rgba(255, 255, 255, 0.8f * a)); ctx.beginPath(); ctx.arc(f.x, f.y, 2.2f, 0, U::TAU); ctx.fill(); }
    ctx.restore();
  }
  void toastsDraw(Canvas& ctx) {
    float y = MY + 40;
    for (auto& ts : toasts) {
      float a = std::min({1.f, ts.t / 0.3f, (4.5f - ts.t) / 0.8f});
      if (a <= 0) continue;
      ctx.save(); ctx.globalAlpha(a);
      ctx.font(700, 34, Family::Display);
      float w = std::max((float)ctx.measureText(ts.text) + 60, 300.f);
      if (!ts.sub.empty()) { ctx.font(700, 16, Family::Sans); w = std::max(w, (float)ctx.measureText(ts.sub) + 60); }
      float h = ts.sub.empty() ? 50 : 72;
      ctx.fillStyle(rgba(22, 20, 16, 0.72f)); ctx.beginPath(); ctx.roundRect(W / 2 - w / 2, y, w, h, 16); ctx.fill();
      ctx.strokeStyle(rgba(ts.col.r, ts.col.g, ts.col.b, 0.5f)); ctx.lineWidth(1.5f); ctx.stroke();
      UI::title(ctx, ts.text, W / 2, y + 26, 32, hex(ts.col).c_str());
      if (!ts.sub.empty()) UI::text(ctx, ts.sub, W / 2, y + 55, 16, "#eadfca", Align::Center, 700);
      ctx.restore();
      y += h + 8;
    }
  }
  void introDraw(Canvas& ctx) {
    float a = std::min(1.f, introT / 0.4f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle("rgba(12,14,12,0.55)"); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 430, 100, 860, 520, 0.82f);
    const MapDef& md = MAPDEF[world.map];
    UI::title(ctx, md.name, W / 2, 152, 54, "#fff6e4");
    UI::wrap(ctx, md.blurb, W / 2, 206, 760, 26, 19, "#f0e6d2", Align::Center);
    UI::text(ctx, "Goals", W / 2, 262, 20, "#ffe08c", Align::Center, 800);
    for (int i = 0; i < 3; i++) UI::text(ctx, "·  " + goalText(md.goals[i]), W / 2 - 260, 296 + i * 30.f, 20, "#ffffff", Align::Left, 800);
    UI::text(ctx, "How", W / 2, 400, 20, "#ffe08c", Align::Center, 800);
    UI::wrap(ctx, "Ditches drain the peat. Build dams across them to hold the water back – one every few cells, the land rises. "
                  "Fell birches that drink the moor dry; their wood makes dams. Gather peat moss where it grows thick and plant it where the peat is wet.",
             W / 2, 432, 760, 25, 17, "#f0e6d2", Align::Center);
    std::string keys = players == 2 ? "Player 1: W A S D, Space, Q E (or the mouse)   ·   Player 2: arrows, Enter, Right Shift / Ctrl" : "W A S D or arrows, Space to work, Q E for the tools – or the mouse";
    UI::text(ctx, keys, W / 2, 540, 15, "#d8cfbe", Align::Center, 700);
    float pa = 0.6f + 0.4f * std::sin(t * 3);
    ctx.globalAlpha(a * pa);
    UI::text(ctx, "Space, Enter, A or a click: start", W / 2, 584, 20, "#ffffff", Align::Center, 800);
    ctx.restore();
  }
  void pauseDraw(Canvas& ctx) {
    ctx.fillStyle("rgba(10,12,10,0.6)"); ctx.fillRect(0, 0, W, H);
    if (journal) { journalDraw(ctx); return; }
    UI::title(ctx, "Pause", W / 2, 200, 64);
    static const char* ITEMS[4] = {"GO ON", "FIELD JOURNAL", "THE GOALS AGAIN", "SAVE AND LEAVE"};
    for (int i = 0; i < 4; i++) {
      float y = 300 + i * 62.f;
      if (i == pauseSel) { ctx.fillStyle(rgba(255, 214, 150, 0.32f + 0.08f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 200, y - 26, 400, 52, 26); ctx.fill(); }
      UI::text(ctx, ITEMS[i], W / 2, y, i == pauseSel ? 28 : 25, i == pauseSel ? "#ffffff" : "#efe6d4", Align::Center, 800);
    }
    UI::text(ctx, "Esc, P or Start: go on   ·   the game is saved at every new season", W / 2, 600, 17, "#d8cfbe", Align::Center, 600);
  }
  void journalDraw(Canvas& ctx) {
    UI::panel(ctx, 90, 60, W - 180, 600, 0.85f);
    UI::title(ctx, "Field journal", W / 2, 104, 48, "#fff6e4");
    UI::text(ctx, MAPDEF[world.map].name, W / 2, 142, 18, "#e6dccb", Align::Center, 700);
    static const char* ICON[SPECIES_N] = {"frog", "sundew", "dragonfly", "curlew", "cotton", "crane"};
    for (int i = 0; i < SPECIES_N; i++) {
      float x = 150 + (i % 2) * 520, y = 196 + (i / 2) * 120.f;
      bool on = world.species[i];
      ctx.fillStyle(on ? "rgba(255,236,180,0.16)" : "rgba(255,255,255,0.05)"); ctx.beginPath(); ctx.arc(x + 40, y + 34, 42, 0, U::TAU); ctx.fill();
      float h = i == CRANES ? 74 : i == CURLEW ? 62 : i == COTTONSEA ? 56 : 44;
      if (i == DRAGONFLY) Gfx::spriteRot(ctx, ICON[i], x + 40, y + 34, 56, 0.4f, on ? 1 : 0.2f);
      else Gfx::sprite(ctx, ICON[i], x + 40, y + 34 + h * 0.45f, h, false, on ? 1 : 0.2f);
      UI::text(ctx, SPECIES_NAME[i], x + 100, y + 12, 24, on ? "#ffe8b0" : "#a89e8e", Align::Left, 800);
      std::string sub;
      if (on) {
        float tt = world.speciesTime[i];
        sub = std::string("came back in year ") + std::to_string((int)(tt / YEAR) + 1) + ", " + SEASON_NAME[(int)(std::fmod(tt, YEAR) / SEASON)];
      }
      if (!sub.empty()) UI::text(ctx, sub, x + 100, y + 40, 16, "#ffffff", Align::Left, 700);
      UI::wrap(ctx, SPECIES_HINT[i], x + 100, y + (sub.empty() ? 42 : 64), 400, 20, 14, on ? "#d8cfbe" : "#bdb3a2");
    }
    char b[160];
    std::snprintf(b, sizeof b, "wet: %d %%   ·   peat moss: %d %%   ·   birches: %d %%   ·   cotton grass: %d %%   ·   dams: %d",
                  (int)std::lround(world.wet * 100), (int)std::lround(world.mossPct * 100), (int)std::lround(world.birchPct * 100), (int)std::lround(world.cottonPct * 100), world.dams);
    UI::text(ctx, b, W / 2, 586, 17, "#f0e6d2", Align::Center, 700);
    UI::text(ctx, "any button: back", W / 2, 626, 16, "#c9bfae", Align::Center, 600);
  }

  void draw(Canvas& ctx) override {
    PROF("draw");
    Gfx::scenery(ctx, "drained", t * 0.3f, 0.55f);
    // the map in its frame
    float mw = GW * CELL, mh = GH * CELL;
    ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(MX - 6, MY - 2, mw + 12, mh + 10, 8); ctx.fill();
    Gfx::terrainDraw(ctx, world, t);
    ctx.save(); ctx.clipRect(MX, MY, mw, mh);
    critterDraw(ctx, false);
    ctx.restore();
    weatherDraw(ctx);
    critterDraw(ctx, true);
    if (mode != OVER || overT < 1.5f) for (int p = players - 1; p >= 0; p--) cursor(ctx, p);
    Gfx::fxDraw(ctx);
    topBar(ctx);
    bottomBar(ctx);
    toastsDraw(ctx);
    if (mode == INTRO) introDraw(ctx);
    if (pausedFlag) pauseDraw(ctx);
    if (mode == OVER && overT > 6) { ctx.fillStyle(rgba(255, 246, 228, U::clamp((overT - 6) / 3, 0, 1))); ctx.fillRect(0, 0, W, H); }
  }
};

/* ---------- the end: the moor is alive again ---------- */
struct Results : State {
  float t = 0;
  int sel = 0;
  void enter(const Arg&) override { t = 0; sel = 0; Main::setCursor(true); A::ambience(0, "amb_summer", 0.5f); A::ambience(1, "", 0); }
  void input(double) override {
    if (t < 1) return;
    if (I::hit("left") || I::hit("right") || I::hit("up") || I::hit("down")) { sel = 1 - sel; A::sfx("move", 0.8f); }
    int hi = -1;
    for (int i = 0; i < 2; i++) if (UI::inRect(I::mouse.x, I::mouse.y, W / 2 - 330 + i * 340, 606, 320, 56)) hi = i;
    if (I::mouse.moved && hi >= 0) sel = hi;
    if (I::hit("confirm") || (I::mouse.clicked && hi >= 0)) {
      A::sfx("ok");
      A::ambience(0, "", 0);
      if (sel == 0) Main::setState("play", Arg{"", -1, true});
      else { autosave(); Main::setState("title"); }
    }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "restored", t);
    ctx.fillStyle(linear(0, 0, 0, H).stop(0, "rgba(20,16,10,0.15)").stop(0.5, "rgba(20,16,10,0.35)").stop(1, "rgba(20,16,10,0.6)"));
    ctx.fillRect(0, 0, W, H);
    float a = U::clamp(t / 1.5f, 0, 1);
    ctx.save(); ctx.globalAlpha(a);
    UI::title(ctx, "The moor is alive again", W / 2, 96, 72, "#fff8ec");
    int seasons = (int)std::lround(world.finishTime / SEASON);
    char b[200];
    std::snprintf(b, sizeof b, "%s restored %s in %d %s and %d %s", setup.players == 2 ? UI::pairName().c_str() : UI::playerName(0).c_str(), MAPDEF[world.map].name,
                  seasons / 4, seasons / 4 == 1 ? "year" : "years", seasons % 4, seasons % 4 == 1 ? "season" : "seasons");
    UI::text(ctx, b, W / 2, 162, 24, "#fff2dc", Align::Center, 800);
    UI::panel(ctx, W / 2 - 400, 200, 800, 290, 0.6f);
    std::vector<std::pair<std::string, std::string>> rows = {
      {"dams built", std::to_string(world.dams)}, {"trees cleared", std::to_string(world.cut)}, {"moss planted", std::to_string(world.planted)},
      {"wet moor", std::to_string((int)std::lround(world.wet * 100)) + " %"}, {"peat moss", std::to_string((int)std::lround(world.mossPct * 100)) + " %"},
      {"CO2 a year now", (world.co2Rate >= 0 ? std::to_string((int)std::lround(world.co2Rate)) + " t released" : std::to_string((int)std::lround(-world.co2Rate)) + " t stored")}};
    for (size_t i = 0; i < rows.size(); i++) {
      float y = 240 + i * 36.f;
      UI::text(ctx, rows[i].first, W / 2 - 360, y, 20, "#f0e6d2", Align::Left, 700);
      UI::text(ctx, rows[i].second, W / 2 - 40, y, 22, "#ffffff", Align::Right, 800);
    }
    UI::text(ctx, "came back", W / 2 + 190, 240, 20, "#ffe08c", Align::Center, 800);
    int k = 0;
    for (int i = 0; i < SPECIES_N; i++) if (world.species[i]) { UI::text(ctx, SPECIES_NAME[i], W / 2 + 190, 276 + k * 32.f, 20, "#ffffff", Align::Center, 800); k++; }
    if (!k) UI::text(ctx, "–", W / 2 + 190, 276, 20, "#ffffff", Align::Center, 800);
    static const char* B[2] = {"KEEP TENDING", "MAIN MENU"};
    for (int i = 0; i < 2; i++) {
      float x = W / 2 - 330 + i * 340;
      ctx.fillStyle(sel == i ? rgba(255, 214, 150, 0.4f + 0.08f * std::sin(t * 4)) : rgba(20, 18, 14, 0.5f)); ctx.beginPath(); ctx.roundRect(x, 606, 320, 56, 28); ctx.fill();
      UI::text(ctx, B[i], x + 160, 634, sel == i ? 26 : 24, "#ffffff", Align::Center, 800);
    }
    ctx.restore();
  }
};

static Play* thePlay = nullptr;
void initPlay() {
  thePlay = new Play();
  registerState("play", thePlay);
  registerState("results", new Results());
  Test::info = [] {
    char b[200];
    std::snprintf(b, sizeof b, "year %d %s, wet %.0f%%, moss %.0f%%, birch %.0f%%, CO2 %.0f, wood %d, goals %d%d%d", world.year(), SEASON_NAME[world.season()], world.wet * 100, world.mossPct * 100,
                  world.birchPct * 100, world.co2Rate, world.wood, world.goalDone[0], world.goalDone[1], world.goalDone[2]);
    return std::string(b);
  };
}
}  // namespace MM
