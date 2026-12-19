// NEST DUEL: a game – the duel of two storks (or one against the magpie), the quiet nest for one player –
// the pause and the results with the records.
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

namespace ND {
Setup setup;
Result result;
const char* PACE_NAME[3] = {"Calm", "Brisk", "Swift"};
int raceTarget(int pace) { static const int T[3] = {20, 30, 40}; return T[pace < 0 ? 0 : pace > 2 ? 2 : pace]; }
static int startLevel(int pace) { static const int L[3] = {1, 4, 7}; return L[pace < 0 ? 0 : pace > 2 ? 2 : pace]; }

namespace Test {
bool autoplay = false;                 // --auto: the magpie plays for every player
int magpies[2] = {2, 2};               // --magpies A,B: its level (1-3) for each field with --auto
std::function<std::string()> info;     // a line about the game
}

/* ---------- layout ---------- */
static const float CELL = 30, FY = 84;
static const float FX[2] = {250, 730};
static float sideX(int p) { return p ? 1050 : 30; }  // the panel with HOLD and NEXT (200 wide)
static float nestX(int p) { return p ? 1158 : 122; }
static float cellX(int p, int x) { return FX[p] + x * CELL; }
static float cellY(int y) { return FY + (y - (ROWS - VISIBLE)) * CELL; }
static const char* colOf(int p) { return p ? "#ffc690" : "#9ad2ff"; }
static const Rgb PCOL[2] = {Rgb(154, 210, 255), Rgb(255, 198, 144)};

/* ---------- the keys of each player ---------- */
struct Keys { const char *left, *right, *down, *cw, *ccw, *hard, *hold, *hold2, *ccw2, *hard2; };
static const Keys KEYS[2] = {
  {"KeyA", "KeyD", "KeyS", "KeyW", "KeyQ", "Space", "ShiftLeft", "KeyE", "KeyQ", "Space"},
  {"ArrowLeft", "ArrowRight", "ArrowDown", "ArrowUp", "ControlRight", "Enter", "ShiftRight", "Numpad0", "Numpad1", "NumpadEnter"},
};
static void keysInto(Pad& p, const Keys& k) {
  p.left |= I::keys.count(k.left) > 0; p.right |= I::keys.count(k.right) > 0; p.down |= I::keys.count(k.down) > 0;
  p.cw |= I::pressed.count(k.cw) > 0; p.ccw |= I::pressed.count(k.ccw) > 0 || I::pressed.count(k.ccw2) > 0;
  p.hard |= I::pressed.count(k.hard) > 0 || I::pressed.count(k.hard2) > 0;
  p.hold |= I::pressed.count(k.hold) > 0 || I::pressed.count(k.hold2) > 0;
}
static void padInto(Pad& p, const I::PadState& s) {
  // D-pad or stick to move, down to drop faster, up to drop at once; A / Y turn, B turns back, X and the shoulders hold
  p.left |= s.buttons[14] || s.axes[0] < -0.5f;
  p.right |= s.buttons[15] || s.axes[0] > 0.5f;
  p.down |= s.buttons[13] || s.axes[1] > 0.6f;
  p.hard |= s.pressed.count(12) > 0;
  p.cw |= s.pressed.count(0) > 0 || s.pressed.count(3) > 0;
  p.ccw |= s.pressed.count(1) > 0;
  p.hold |= s.pressed.count(2) > 0 || s.pressed.count(4) > 0 || s.pressed.count(5) > 0;
}
static Pad padOf(int p, int humans) {
  Pad pad;
  if (humans < 2) { keysInto(pad, KEYS[0]); keysInto(pad, KEYS[1]); for (auto& s : I::pads) padInto(pad, s); return pad; }
  keysInto(pad, KEYS[p]);
  // two gamepads: one each; a single gamepad belongs to the second player, the first one has the left of the keyboard
  if (I::pads.size() >= 2) padInto(pad, I::pads[p]);
  else if (I::pads.size() == 1 && p == 1) padInto(pad, I::pads[0]);
  return pad;
}

/* ---------- the pause menu ---------- */
struct Pause {
  bool open = false;
  float t = 0, resumeT = 0;
  UI::Menu menu;
  std::function<void()> restart;
  void init(std::function<void()> r) {
    restart = std::move(r);
    menu.items = {{[] { return std::string("GO ON"); }, [this] { close(); }, nullptr, nullptr},
                  {[] { return std::string("START AGAIN"); }, [this] { open = false; A::pauseSong(false); restart(); }, nullptr, nullptr},
                  {[] { return std::string("MAIN MENU"); }, [] { A::stopMusic(); Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 330; menu.w = 400;
  }
  void show() { if (open) return; open = true; t = 0; menu.sel = 0; A::pauseSong(true); Main::setCursor(true); A::sfx("back"); }
  void close() { open = false; resumeT = 1.2f; }
  bool input() {
    bool start = false;
    for (auto& s : I::pads) if (s.pressed.count(9)) start = true;
    if (open) {
      if (t > 0.2f && (I::hit("pause") || start)) { A::sfx("ok"); close(); return true; }
      UI::menuInput(menu);
      return true;
    }
    if (resumeT > 0) return true;
    if (I::hit("pause") || start) { show(); return true; }
    return false;
  }
  bool update(float dt) {
    t += dt;
    if (open) return true;
    if (resumeT > 0) {
      float before = resumeT;
      resumeT -= dt;
      if (std::ceil(before / 0.4f) != std::ceil(resumeT / 0.4f) && resumeT > 0) A::sfx("tick");
      if (resumeT <= 0) { resumeT = 0; A::pauseSong(false); Main::setCursor(false); }
      return true;
    }
    return false;
  }
  void draw(Canvas& ctx) {
    if (open) {
      ctx.fillStyle("rgba(8,12,24,0.6)"); ctx.fillRect(0, 0, W, H);
      UI::panel(ctx, W / 2 - 250, 210, 500, 330, 0.62f);
      UI::title(ctx, "Pause", W / 2, 268, 64);
      UI::menuDraw(ctx, menu, t);
    } else if (resumeT > 0) {
      int n = (int)std::ceil(resumeT / 0.4f);
      float f = std::fmod(resumeT, 0.4f) / 0.4f;
      ctx.save(); ctx.globalAlpha(0.4f + 0.6f * f);
      UI::title(ctx, std::to_string(std::min(3, n)), W / 2, 380, 110 + 30 * f);
      ctx.restore();
    }
  }
};
static Pause* activePause = nullptr;
bool paused() { return activePause && activePause->open && Main::state == "match"; }
void pauseGame() { if (activePause && Main::state == "match") activePause->show(); }

/* ---------- a rain cloud on its way to the other nest ---------- */
struct Cloud { int to = 0, lines = 0; float t = 0, travel = 1.0f, rain = 1.6f; bool started = false; };

/* =====================================================================================================
   the match
   ===================================================================================================== */
struct Match : State {
  Field f[2];
  Bag bag;
  Magpie magpie[2];
  Stork stork[2];
  std::vector<Cloud> clouds;
  int mode = DUEL, humans = 2, pace = 0, goal = KNOCKOUT, rounds = 3, round = 0, wins[2] = {0, 0};
  enum Phase { INTRO, PLAY, ROUNDEND, OVER } phase = INTRO;
  float t = 0, phaseT = 0, roundT = 0, totalT = 0;
  int roundWinner = -1;
  bool tail[2] = {false, false};
  float danger[2] = {0, 0}, shake[2] = {0, 0}, flash[2] = {0, 0};
  std::string banner, bannerSub;
  float bannerT = 9;
  int lastCount = -1;
  Pause pause;
  // what the results screen gets
  long long totalScore[2] = {0, 0};
  int totalLines[2] = {0, 0}, totalSent[2] = {0, 0}, totalPieces[2] = {0, 0}, bestCombo[2] = {0, 0};

  Match() { pause.init([this] { start(); }); }
  bool duel() const { return mode == DUEL; }
  int fields() const { return duel() ? 2 : 1; }
  bool cpu(int p) const { return Test::autoplay || (duel() && humans == 1 && p == 1); }
  std::string nameOf(int p) const { return duel() && humans == 1 && p == 1 ? std::string("The Magpie") : UI::playerName(p); }
  const char* paintingOf() const { return !duel() ? "evening" : round % 3 == 0 ? "morning" : round % 3 == 1 ? "afternoon" : "evening"; }

  void enter(const Arg&) override {
    start();
    Test::info = [this] {
      char b[200];
      std::snprintf(b, sizeof b, "round %d, wins %d:%d, rows %d/%d, score %lld/%lld, height %d/%d, sent %d/%d, level %d, pieces %d/%d", round + 1, wins[0], wins[1], f[0].lines, f[1].lines,
                    f[0].score, f[1].score, f[0].height(), f[1].height(), f[0].sentTotal, f[1].sentTotal, f[0].level, f[0].pieces, f[1].pieces);
      return std::string(b);
    };
  }
  void start() {
    activePause = &pause;
    mode = setup.mode; humans = duel() ? setup.players : 1; pace = setup.pace; goal = setup.goal; rounds = setup.rounds;
    round = 0; wins[0] = wins[1] = 0; totalT = 0;
    for (int p = 0; p < 2; p++) { totalScore[p] = 0; totalLines[p] = totalSent[p] = totalPieces[p] = bestCombo[p] = 0; }
    pause.open = false; pause.resumeT = 0;
    Main::setCursor(false);
    startRound();
  }
  void startRound() {
    bag = Bag();
    bag.seed = (uint32_t)(std::time(nullptr) * 2654435761u) ^ (uint32_t)(U::random() * 1e9);
    for (int p = 0; p < 2; p++) {
      f[p].reset(&bag, startLevel(pace), duel() || setup.speedUp);
      magpie[p] = Magpie();
      magpie[p].level = Test::autoplay ? Test::magpies[p] : pace;
      stork[p].reset();
      stork[p].mirror = p == 1;
      stork[p].x = nestX(p) + (p ? 6 : -6);
      stork[p].y = 586;
      stork[p].h = 170;
      tail[p] = false; danger[p] = shake[p] = flash[p] = 0;
    }
    clouds.clear();
    Gfx::fxClear();
    phase = INTRO; phaseT = 0; roundT = 0; lastCount = -1; roundWinner = -1;
    static const char* SONGS[2] = {"duel1", "duel2"};
    A::playSong(duel() ? SONGS[round % 2] : "solo", 0.6f, true);
    if (duel()) { banner = rounds > 1 ? "Round " + std::to_string(round + 1) : "The duel"; bannerSub = goal == RACE ? "first to weave " + std::to_string(raceTarget(pace)) + " rows" : "the last nest standing wins"; }
    else { banner = "The quiet nest"; bannerSub = setup.speedUp ? "it gets a little faster every ten rows" : "always at the same pace"; }
    bannerT = 0;
  }

  void input(double) override { pause.input(); }

  void react(int p) {
    Field& F = f[p];
    auto& ev = F.ev;
    float pan = duel() ? (p ? 0.5f : -0.5f) : 0;
    if (ev.held) A::sfx("hold", 0.6f, pan);
    if (ev.rotated) A::sfx("turn", 0.5f, pan);
    if (ev.moved) A::sfx("shift", 0.35f, pan);
    if (ev.locked && !ev.cleared) A::sfx(ev.hard ? "drop" : "land", ev.hard ? 0.6f : 0.45f, pan);
    if (ev.hard && ev.hardRows > 0) shake[p] = std::max(shake[p], 0.15f);
    if (ev.cleared) {
      A::sfx("weave" + std::to_string(std::min(4, ev.cleared)), 0.7f, pan);
      // the woven material flies into the nest
      for (int y : ev.rows)
        for (int x = 1; x < COLS; x += 3) {
          int m = F.g[y][x];
          if (m) Gfx::bits(cellX(p, x) + CELL / 2 + (duel() ? 0 : W / 2 - (FX[0] + COLS * CELL / 2)), cellY(y) + CELL / 2, m, 2, duel() ? nestX(p) : 1085, 590);
        }
      flash[p] = 1;
      if (ev.cleared >= 4 || ev.spotless) { stork[p].show("wings", 1.6f); A::sfx("clatter2", 0.7f, pan); }
      else if (ev.cleared >= 2) { stork[p].show("clatter", 1.2f); A::sfx("clatter", 0.6f, pan); }
      else stork[p].show("tuck", 0.8f);
      if (ev.spotless) { A::sfx("spotless", 0.6f); say(p, "A spotless nest!"); }
      else if (ev.cleared == 4) say(p, "Four rows!");
      if (F.combo >= 2) say(p, std::to_string(F.combo + 1) + " in a row");
    }
    if (ev.levelUp) { A::sfx("level", 0.5f, pan); if (!duel()) say(p, "Level " + std::to_string(F.level)); }
    if (ev.mudIn) { A::sfx("splash", 0.7f, pan); stork[p].show("wet", 1.5f); shake[p] = 0.35f; }
  }
  std::string popup[2];
  float popupT[2] = {9, 9};
  void say(int p, const std::string& s) { popup[p] = s; popupT[p] = 0; }

  void sendRain(int from, int n) {
    if (n <= 0 || !duel()) return;
    int to = 1 - from;
    // tailwind: the one who is far behind gets a little less rain
    if (tail[to]) n = std::max(1, n - 1);
    int hole = (int)(U::random() * COLS) % COLS;
    f[to].rain.push_back({n, hole, 1.0f});
    clouds.push_back({to, n, 0, 1.0f, 1.6f, false});
    A::sfx("gust", 0.5f, from ? 0.3f : -0.3f);
    if (n >= 4) Main::later(0.9f, [] { A::sfx("thunder", 0.6f); });
  }

  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt;
    Gfx::fxUpdate(dt);
    for (int p = 0; p < 2; p++) stork[p].update(dt);
    if (pause.update(dt)) return;
    phaseT += dt;
    bannerT += dt;
    for (int p = 0; p < 2; p++) { popupT[p] += dt; shake[p] = std::max(0.f, shake[p] - dt); flash[p] = std::max(0.f, flash[p] - dt * 3); }
    if (phase == INTRO) {
      // 3 2 1 – build!
      int c = (int)std::floor(phaseT - 1.0f);
      if (c >= 0 && c != lastCount && c <= 3) { lastCount = c; A::sfx(c < 3 ? "tick" : "go", 0.7f); }
      if (phaseT >= 4.0f) { phase = PLAY; phaseT = 0; }
      return;
    }
    if (phase == ROUNDEND || phase == OVER) {
      if (phase == ROUNDEND && phaseT >= 4.0f) { round++; startRound(); }
      if (phase == OVER && phaseT >= 4.0f) finish();
      return;
    }
    roundT += dt; totalT += dt;
    // tailwind for the one who is far behind (four rows higher)
    if (duel()) for (int p = 0; p < 2; p++) {
      bool tw = f[p].height() >= f[1 - p].height() + 4;
      if (tw && !tail[p]) say(p, "Tailwind!");
      tail[p] = tw;
      f[p].slow = tw ? 1.4f : 1;
    }
    for (int p = 0; p < fields(); p++) {
      Pad pad = cpu(p) ? magpie[p].think(f[p], dt) : padOf(p, humans);
      int sent = f[p].step(pad, dt);
      react(p);
      sendRain(p, sent);
      danger[p] += ((f[p].height() >= 15 ? 1.f : 0.f) - danger[p]) * std::min(1.f, dt * 4);
    }
    // clouds: across the sky, then rain over the other nest
    for (auto& c : clouds) {
      c.t += dt;
      if (!c.started && c.t >= c.travel) {
        c.started = true;
        Gfx::drops(FX[c.to] + 10, FX[c.to] + COLS * CELL - 10, FY + 10, FY + VISIBLE * CELL, c.rain);
        A::sfx("rain", 0.5f, c.to ? 0.5f : -0.5f);
      }
    }
    clouds.erase(std::remove_if(clouds.begin(), clouds.end(), [](const Cloud& c) { return c.t > c.travel + c.rain + 0.6f; }), clouds.end());
    // the end of a round
    if (duel()) {
      int done = -1;
      if (f[0].dead || f[1].dead) done = f[0].dead && f[1].dead ? (f[0].lines >= f[1].lines ? 0 : 1) : f[0].dead ? 1 : 0;
      if (goal == RACE) for (int p = 0; p < 2; p++) if (f[p].lines >= raceTarget(pace) && done < 0) done = p;
      if (done >= 0) endRound(done);
    } else if (f[0].dead) {
      phase = OVER; phaseT = 0;
      A::stopMusic(2.5f);
      A::sfx("over", 0.6f);
      stork[0].show("wet", 4);
      banner = "The nest is full"; bannerSub = std::to_string(f[0].lines) + " rows woven"; bannerT = 0;
      collect();
    }
  }
  void collect() {
    for (int p = 0; p < 2; p++) {
      totalScore[p] += f[p].score; totalLines[p] += f[p].lines; totalSent[p] += f[p].sentTotal; totalPieces[p] += f[p].pieces;
      bestCombo[p] = std::max(bestCombo[p], f[p].maxCombo + 1);
    }
  }
  void endRound(int winner) {
    roundWinner = winner;
    wins[winner]++;
    collect();
    stork[winner].show("wings", 1.4f);
    Main::later(1.4f, [this, winner] { stork[winner].show("clatter", 2.0f); });
    stork[1 - winner].show("wet", 3.5f);
    A::sfx("win", 0.7f);
    Main::later(0.5f, [] { A::sfx("clatter2", 0.7f); });
    int need = rounds / 2 + 1;
    banner = nameOf(winner) + (goal == RACE && !f[1 - winner].dead && f[winner].lines >= raceTarget(pace) ? " has woven the nest" : " wins the round");
    bannerSub = std::to_string(wins[0]) + " : " + std::to_string(wins[1]);
    bannerT = 0;
    phaseT = 0;
    if (wins[winner] >= need || round + 1 >= rounds) { phase = OVER; A::stopMusic(3.5f); banner = nameOf(winner) + " wins the duel"; }
    else phase = ROUNDEND;
  }
  void finish() {
    Result r;
    r.mode = mode; r.players = humans; r.pace = pace; r.goal = goal; r.rounds = rounds;
    r.wins[0] = wins[0]; r.wins[1] = wins[1];
    r.winner = !duel() ? -1 : wins[0] > wins[1] ? 0 : wins[1] > wins[0] ? 1 : -1;
    for (int p = 0; p < 2; p++) {
      r.score[p] = totalScore[p]; r.lines[p] = totalLines[p]; r.sent[p] = totalSent[p]; r.pieces[p] = totalPieces[p];
      r.level[p] = f[p].level; r.maxCombo[p] = bestCombo[p];
    }
    r.seconds = totalT;
    result = r;
    Main::setState("results");
  }

  /* ---------- drawing ---------- */
  void drawField(Canvas& ctx, int p) {
    Field& F = f[p];
    float sx = shake[p] > 0 ? std::sin(t * 70) * 4 * shake[p] / 0.35f : 0;
    float x0 = FX[p] + sx, y0 = FY, w = COLS * CELL, h = VISIBLE * CELL;
    ctx.save();
    ctx.translate(sx, 0);
    // the basket: dark inside, a woven rim
    ctx.fillStyle(rgba(26, 22, 20, 0.84f)); ctx.beginPath(); ctx.roundRect(x0 - 8, y0 - 8, w + 16, h + 16, 14); ctx.fill();
    ctx.strokeStyle("rgba(150,108,62,0.95)"); ctx.lineWidth(5); ctx.beginPath(); ctx.roundRect(x0 - 8, y0 - 8, w + 16, h + 16, 14); ctx.stroke();
    ctx.strokeStyle("rgba(222,184,120,0.8)"); ctx.lineWidth(1.5f); ctx.lineDash({10, 6});
    ctx.beginPath(); ctx.roundRect(x0 - 8, y0 - 8, w + 16, h + 16, 14); ctx.stroke(); ctx.lineDash({});
    ctx.strokeStyle("rgba(255,255,255,0.05)"); ctx.lineWidth(1);
    for (int x = 1; x < COLS; x++) { ctx.beginPath(); ctx.moveTo(x0 + x * CELL, y0); ctx.lineTo(x0 + x * CELL, y0 + h); ctx.stroke(); }
    // a reddish glow when the nest is nearly full
    if (danger[p] > 0.02f) {
      float a = danger[p] * (0.25f + 0.15f * std::sin(t * 5));
      ctx.fillStyle(linear(0, y0, 0, y0 + 160).stop(0, rgba(230, 70, 60, a)).stop(1, rgba(230, 70, 60, 0)));
      ctx.fillRect(x0, y0, w, 160);
    }
    ctx.restore();
    // the cells
    bool clearing = F.clearT > 0;
    float cf = clearing ? 1 - F.clearT / 0.42f : 0;
    for (int y = ROWS - VISIBLE; y < ROWS; y++) {
      bool row = clearing && std::find(F.clearing.begin(), F.clearing.end(), y) != F.clearing.end();
      for (int x = 0; x < COLS; x++) {
        int m = F.g[y][x];
        if (!m) continue;
        float a = row ? std::max(0.f, 1 - cf * 1.4f) : F.dead ? 0.55f : 1;
        Gfx::tile(ctx, m, cellX(p, x) + sx, cellY(y), CELL, a);
      }
      if (row) {
        ctx.fillStyle(rgba(255, 248, 220, 0.75f * (1 - cf)));
        ctx.fillRect(x0, cellY(y), w, CELL);
      }
    }
    if (F.has && !F.dead) {
      int c[4][2];
      cellsOf(F.cur.kind, F.cur.rot, c);
      // the ghost: where the piece would land
      if (Store::getNum("ghost", 1) > 0) {
        int d = F.dropDistance();
        for (auto& k : c) {
          int gy = F.cur.y + k[1] + d;
          if (gy >= ROWS - VISIBLE) Gfx::tile(ctx, F.cur.kind + 1, cellX(p, F.cur.x + k[0]) + sx, cellY(gy), CELL, 0.22f);
        }
      }
      // lock delay: the piece dims a little while it waits on the ground
      float la = 1 - 0.25f * std::min(1.f, F.lockT / 0.5f);
      for (auto& k : c) {
        int y = F.cur.y + k[1];
        if (y >= ROWS - VISIBLE) Gfx::tile(ctx, F.cur.kind + 1, cellX(p, F.cur.x + k[0]) + sx, cellY(y), CELL, la);
      }
    }
    if (F.dead) {
      ctx.fillStyle("rgba(10,12,20,0.45)"); ctx.fillRect(x0, y0, w, h);
    }
  }
  void mini(Canvas& ctx, int kind, float cx, float cy, float s, float alpha = 1) {
    if (kind < 0) return;
    int c[4][2];
    cellsOf(kind, 0, c);
    float minx = 9, maxx = -9, miny = 9, maxy = -9;
    for (auto& k : c) { minx = std::min(minx, (float)k[0]); maxx = std::max(maxx, (float)k[0]); miny = std::min(miny, (float)k[1]); maxy = std::max(maxy, (float)k[1]); }
    float ox = cx - (maxx - minx + 1) * s / 2 - minx * s, oy = cy - (maxy - miny + 1) * s / 2 - miny * s;
    for (auto& k : c) Gfx::tile(ctx, kind + 1, ox + k[0] * s, oy + k[1] * s, s, alpha);
  }
  void drawSide(Canvas& ctx, int p, float x) {
    Field& F = f[p];
    UI::panel(ctx, x, 84, 200, 316, 0.5f);
    UI::text(ctx, "HOLD", x + 100, 106, 18, "#f4e8d0", Align::Center, 800);
    mini(ctx, F.hold, x + 100, 152, 22, F.holdUsed ? 0.4f : 1);
    ctx.strokeStyle("rgba(255,240,210,0.25)"); ctx.lineWidth(1.5f);
    ctx.beginPath(); ctx.moveTo(x + 20, 196); ctx.lineTo(x + 180, 196); ctx.stroke();
    UI::text(ctx, "NEXT", x + 100, 216, 18, "#f4e8d0", Align::Center, 800);
    if (F.bag) {
      mini(ctx, F.bag->at(F.next), x + 100, 260, 22);
      mini(ctx, F.bag->at(F.next + 1), x + 100, 318, 16, 0.85f);
      mini(ctx, F.bag->at(F.next + 2), x + 100, 366, 16, 0.7f);
    }
  }
  // the chimney, the nest growing with the woven rows, the stork
  void drawNest(Canvas& ctx, int p, float nx) {
    Field& F = f[p];
    float k = 0.41f;
    Gfx::sprite(ctx, "chimney", nx, 742, k, p == 1);
    int target = goal == RACE && duel() ? raceTarget(pace) : 24;
    float prog = std::min(1.f, F.lines / (float)target);
    float ny = 742 - Gfx::sprite("chimney").img.h * k + 40;
    if (prog > 0) {
      float half = std::min(1.f, prog * 2.5f), full = U::clamp((prog - 0.3f) / 0.5f, 0, 1);
      Gfx::sprite(ctx, "nest_half", nx, ny, 0.3f * (0.75f + 0.25f * half), p == 1, std::min(1.f, half * 2) * (1 - full));
      Gfx::sprite(ctx, "nest_full", nx, ny + 6, 0.29f * (0.8f + 0.2f * full + 0.08f * std::max(0.f, prog - 0.8f) * 5), p == 1, full);
    }
    stork[p].x = nx + (p ? 6 : -6);
    stork[p].y = ny - 14 - 18 * std::min(1.f, prog * 1.5f);
    stork[p].draw(ctx);
  }
  void drawCloud(Canvas& ctx, const Cloud& c) {
    float from = FX[1 - c.to] + COLS * CELL / 2, to = FX[c.to] + COLS * CELL / 2;
    float k = std::min(1.f, c.t / c.travel), e = k * k * (3 - 2 * k);
    float x = from + (to - from) * e, y = 74 + std::sin(k * U::PI) * -20;
    float s = 0.8f + 0.12f * std::min(6, c.lines);
    float a = c.t < 0.2f ? c.t / 0.2f : c.t > c.travel + c.rain ? std::max(0.f, 1 - (c.t - c.travel - c.rain) / 0.6f) : 1;
    ctx.save(); ctx.globalAlpha(a); ctx.translate(x, y); ctx.scale(s, s);
    static const float B[6][3] = {{-50, 6, 30}, {-18, -10, 38}, {22, -4, 34}, {52, 8, 26}, {0, 14, 32}, {-34, 16, 24}};
    for (auto& b : B) { ctx.fillStyle(rgba(96, 104, 122, 0.92f)); ctx.beginPath(); ctx.arc(b[0], b[1] + 4, b[2], 0, U::TAU); ctx.fill(); }
    for (auto& b : B) { ctx.fillStyle(rgba(150, 158, 176, 0.95f)); ctx.beginPath(); ctx.arc(b[0] - 2, b[1] - 2, b[2] * 0.9f, 0, U::TAU); ctx.fill(); }
    ctx.restore();
    UI::text(ctx, "+" + std::to_string(c.lines), x, y + 2, 22, "#ffffff", Align::Center, 800);
  }
  void drawCenter(Canvas& ctx) {
    float cx = W / 2;
    if (duel()) {
      UI::text(ctx, rounds > 1 ? "ROUND " + std::to_string(round + 1) : "DUEL", cx, 104, 20, "#fff4dc", Align::Center, 800);
      int need = rounds / 2 + 1;
      for (int p = 0; p < 2; p++)
        for (int i = 0; i < need; i++) {
          float x = cx + (p ? 1 : -1) * (24 + i * 22), y = 136;
          ctx.fillStyle(i < wins[p] ? rgba(PCOL[p].r, PCOL[p].g, PCOL[p].b, 1) : rgba(255, 255, 255, 0.2f));
          ctx.beginPath(); ctx.arc(x, y, 8, 0, U::TAU); ctx.fill();
          ctx.strokeStyle("rgba(20,24,34,0.7)"); ctx.lineWidth(2); ctx.stroke();
        }
      // incoming rain beside each field
      for (int p = 0; p < 2; p++) {
        int n = 0, ready = 0;
        for (auto& r : f[p].rain) { n += r.lines; if (r.t <= 0) ready += r.lines; }
        float bx = p ? FX[1] - 22 : FX[0] + COLS * CELL + 10;
        ctx.fillStyle("rgba(18,20,28,0.5)"); ctx.fillRect(bx, FY, 12, VISIBLE * CELL);
        for (int i = 0; i < std::min(n, VISIBLE); i++) {
          bool rd = i < ready;
          float a = rd ? 0.75f + 0.25f * std::sin(t * 10) : 0.6f;
          ctx.fillStyle(rd ? rgba(120, 160, 230, a) : rgba(170, 180, 200, a));
          ctx.fillRect(bx + 1, FY + VISIBLE * CELL - (i + 1) * CELL + 2, 10, CELL - 4);
        }
      }
      if (goal == RACE) {
        UI::text(ctx, "rows to weave", cx, 200, 16, "#f4e8d0", Align::Center, 700);
        for (int p = 0; p < 2; p++) UI::text(ctx, std::to_string(std::max(0, raceTarget(pace) - f[p].lines)), cx + (p ? 40 : -40), 232, 32, colOf(p), Align::Center, 800);
      }
      UI::text(ctx, PACE_NAME[pace], cx, 690, 18, "#f4e8d0", Align::Center, 700);
    }
  }
  void drawTop(Canvas& ctx, int p) {
    Field& F = f[p];
    UI::text(ctx, nameOf(p), FX[p] - 4, 42, 28, colOf(p), Align::Left, 800);
    if (duel()) UI::text(ctx, U::fmt((double)F.score), FX[p] + COLS * CELL + 4, 42, 26, "#ffffff", Align::Right, 800);
    std::string sub = "level " + std::to_string(F.level) + "  ·  " + std::to_string(F.lines) + (F.lines == 1 ? " row" : " rows");
    UI::text(ctx, sub, FX[p] + COLS * CELL / 2, 704, 18, "#f4e8d0", Align::Center, 700);
    if (tail[p]) UI::text(ctx, "tailwind", FX[p] + COLS * CELL / 2, 66, 16, "#c8f0c0", Align::Center, 800);
    if (popupT[p] < 1.6f) {
      float a = popupT[p] < 0.15f ? popupT[p] / 0.15f : popupT[p] > 1.1f ? (1.6f - popupT[p]) / 0.5f : 1;
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, popup[p], FX[p] + COLS * CELL / 2, 300 - popupT[p] * 20, 38, "#fff8e8");
      ctx.restore();
    }
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, paintingOf(), t);
    if (!duel()) {
      // one player: the field in the middle, hold and next on the left, the stork on the right
      drawSolo(ctx);
    } else {
      for (int p = 0; p < 2; p++) { drawSide(ctx, p, sideX(p)); drawNest(ctx, p, nestX(p)); drawField(ctx, p); drawTop(ctx, p); }
      drawCenter(ctx);
      for (auto& c : clouds) drawCloud(ctx, c);
    }
    Gfx::fxDraw(ctx);
    drawBanner(ctx);
    pause.draw(ctx);
  }
  void drawSolo(Canvas& ctx) {
    // the field of the first player moved to the middle, hold and next on the left, the nest on the right
    drawNest(ctx, 0, 1085);
    ctx.save();
    ctx.translate(W / 2 - (FX[0] + COLS * CELL / 2), 0);
    drawField(ctx, 0);
    drawTop(ctx, 0);
    ctx.restore();
    drawSide(ctx, 0, 250);
    UI::panel(ctx, 960, 110, 250, 220, 0.5f);
    UI::text(ctx, "SCORE", 1085, 140, 18, "#f4e8d0", Align::Center, 800);
    UI::text(ctx, U::fmt((double)f[0].score), 1085, 176, 34, "#ffffff", Align::Center, 800);
    UI::text(ctx, "LEVEL " + std::to_string(f[0].level), 1085, 226, 22, "#ffffff", Align::Center, 800);
    UI::text(ctx, std::to_string(f[0].lines) + (f[0].lines == 1 ? " row woven" : " rows woven"), 1085, 262, 20, "#f4e8d0", Align::Center, 700);
    int m = (int)roundT / 60, s = (int)roundT % 60;
    char b[16]; std::snprintf(b, sizeof b, "%d:%02d", m, s);
    UI::text(ctx, b, 1085, 298, 20, "#f4e8d0", Align::Center, 700);
  }
  void drawBanner(Canvas& ctx) {
    if (phase == INTRO) {
      float a = std::min(1.f, phaseT / 0.4f);
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, banner, W / 2, 300, 70);
      UI::text(ctx, bannerSub, W / 2, 350, 24, "#fff2dc", Align::Center, 800);
      int c = (int)std::floor(phaseT - 1.0f);
      if (c >= 0 && c <= 3) {
        float f2 = phaseT - 1.0f - c;
        ctx.globalAlpha(a * (1 - f2 * 0.6f));
        UI::title(ctx, c < 3 ? std::to_string(3 - c) : "Build!", W / 2, 440, 90 + 20 * (1 - f2));
      }
      ctx.restore();
    } else if (phase == ROUNDEND || phase == OVER) {
      float a = std::min(1.f, phaseT / 0.5f);
      ctx.save(); ctx.globalAlpha(a);
      UI::panel(ctx, W / 2 - 330, 250, 660, 150, 0.6f);
      UI::title(ctx, banner, W / 2, 304, 52);
      UI::text(ctx, bannerSub, W / 2, 360, 26, "#fff2dc", Align::Center, 800);
      ctx.restore();
      if (phase == OVER && phaseT > 3) { ctx.fillStyle(rgba(0, 0, 0, std::min(1.f, phaseT - 3))); ctx.fillRect(0, 0, W, H); }
    }
  }
};

/* =====================================================================================================
   results and records
   ===================================================================================================== */
static std::vector<std::string> lines(const std::string& key) {
  std::vector<std::string> v;
  std::istringstream in(Store::getStr(key, ""));
  std::string l;
  while (std::getline(in, l)) if (!l.empty()) v.push_back(l);
  return v;
}
static std::vector<std::string> fields(const std::string& l) {
  std::vector<std::string> p;
  std::string s;
  std::istringstream in(l);
  while (std::getline(in, s, '|')) p.push_back(s);
  return p;
}
static std::string today() { char d[16] = ""; std::time_t now = std::time(nullptr); std::strftime(d, sizeof d, "%Y-%m-%d", std::localtime(&now)); return d; }
// the quiet nest: "name|score|rows|level|date", the best five
static bool addSolo(const std::string& name, long long score, int rows, int level) {
  auto v = lines("solo");
  struct E { std::string l; long long s; };
  std::vector<E> e;
  for (auto& l : v) { auto f = fields(l); if (f.size() >= 2) e.push_back({l, std::atoll(f[1].c_str())}); }
  bool top = e.empty() || score > e[0].s;
  e.push_back({name + "|" + std::to_string(score) + "|" + std::to_string(rows) + "|" + std::to_string(level) + "|" + today(), score});
  std::stable_sort(e.begin(), e.end(), [](const E& a, const E& b) { return a.s > b.s; });
  std::ostringstream o;
  for (size_t i = 0; i < e.size() && i < 5; i++) o << e[i].l << '\n';
  Store::set("solo", o.str());
  return top && score > 0;
}
// duels won, per pair of names (the magpie counts as a name): "name1|name2|wins1|wins2"
static void addDuel(const std::string& a, const std::string& b, int winner) {
  auto v = lines("duels");
  bool found = false;
  for (auto& l : v) {
    auto f = fields(l);
    if (f.size() < 4) continue;
    if (f[0] == a && f[1] == b) { l = a + "|" + b + "|" + std::to_string(std::atoi(f[2].c_str()) + (winner == 0)) + "|" + std::to_string(std::atoi(f[3].c_str()) + (winner == 1)); found = true; }
    else if (f[0] == b && f[1] == a) { l = b + "|" + a + "|" + std::to_string(std::atoi(f[2].c_str()) + (winner == 1)) + "|" + std::to_string(std::atoi(f[3].c_str()) + (winner == 0)); found = true; }
  }
  if (!found) v.insert(v.begin(), a + "|" + b + "|" + std::to_string(winner == 0) + "|" + std::to_string(winner == 1));
  std::ostringstream o;
  for (size_t i = 0; i < v.size() && i < 8; i++) o << v[i] << '\n';
  Store::set("duels", o.str());
}

struct Results : State {
  float t = 0;
  UI::Menu menu;
  Stork st[2];
  Results() {
    menu.items = {{[] { return std::string("PLAY AGAIN"); }, [] { Main::setState("match"); }, nullptr, nullptr},
                  {[] { return std::string("CHANGE THE GAME"); }, [] { Main::setState("setup"); }, nullptr, nullptr},
                  {[] { return std::string("MAIN MENU"); }, [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 540; menu.w = 400; menu.h = 46; menu.gap = 6;
  }
  void enter(const Arg&) override {
    t = 0; menu.sel = 0;
    Main::setCursor(true);
    const Result& r = result;
    if (r.mode == SOLO) result.newBest = addSolo(UI::playerName(0), r.score[0], r.lines[0], r.level[0]);
    else if (r.winner >= 0) addDuel(UI::playerName(0), r.players == 1 ? "The Magpie" : UI::playerName(1), r.winner);
    A::playSong("title", 2.0f, true);
    for (int p = 0; p < 2; p++) { st[p].reset(); st[p].mirror = p == 1; st[p].x = p ? 1150 : 130; st[p].y = 690; st[p].h = 230; }
    if (r.winner >= 0) { st[r.winner].show("wings", 1.6f); st[1 - r.winner].show("wet", 2.5f); A::sfx("clatter2", 0.6f); }
    else if (r.mode == SOLO) st[0].show("clatter", 1.4f);
  }
  void input(double) override { if (t > 0.6f) UI::menuInput(menu); }
  void update(double dt) override {
    t += (float)dt;
    Gfx::fxUpdate((float)dt);
    for (auto& s : st) s.update((float)dt);
  }
  void row(Canvas& ctx, const std::string& k, const std::string& a, const std::string& b, float y, bool two) {
    if (!two) {
      UI::text(ctx, k, W / 2 - 200, y, 22, "#f4e8d0", Align::Left, 700);
      UI::text(ctx, a, W / 2 + 200, y, 26, "#ffffff", Align::Right, 800);
      return;
    }
    UI::text(ctx, k, W / 2, y, 21, "#f4e8d0", Align::Center, 700);
    UI::text(ctx, a, W / 2 - 150, y, 26, "#ffffff", Align::Right, 800);
    UI::text(ctx, b, W / 2 + 150, y, 26, "#ffffff", Align::Left, 800);
  }
  void draw(Canvas& ctx) override {
    const Result& r = result;
    Gfx::scenery(ctx, r.mode == SOLO ? "evening" : "afternoon", t + 30);
    st[0].draw(ctx);
    if (r.mode == DUEL) st[1].draw(ctx);
    float a = std::min(1.f, t / 0.6f);
    ctx.save(); ctx.globalAlpha(a);
    UI::panel(ctx, W / 2 - 320, 36, 640, 662, 0.6f);
    bool two = r.mode == DUEL;
    if (two) {
      std::string n1 = r.players == 1 ? "The Magpie" : UI::playerName(1);
      std::string head = r.winner < 0 ? "A draw" : (r.winner == 1 ? n1 : UI::playerName(0)) + " wins";
      UI::title(ctx, head, W / 2, 96, 54);
      UI::text(ctx, std::string(PACE_NAME[r.pace]) + " · " + (r.goal == RACE ? "weave " + std::to_string(raceTarget(r.pace)) + " rows" : "knockout") + " · rounds " + std::to_string(r.wins[0]) + " : " + std::to_string(r.wins[1]), W / 2, 142, 21, "#f4e8d0", Align::Center, 700);
      UI::text(ctx, UI::playerName(0), W / 2 - 150, 190, 28, colOf(0), Align::Right, 800);
      UI::text(ctx, n1, W / 2 + 150, 190, 28, colOf(1), Align::Left, 800);
      row(ctx, "points", U::fmt((double)r.score[0]), U::fmt((double)r.score[1]), 240, true);
      row(ctx, "rows woven", std::to_string(r.lines[0]), std::to_string(r.lines[1]), 280, true);
      row(ctx, "rain sent", std::to_string(r.sent[0]), std::to_string(r.sent[1]), 320, true);
      row(ctx, "pieces", std::to_string(r.pieces[0]), std::to_string(r.pieces[1]), 360, true);
      row(ctx, "best in a row", std::to_string(r.maxCombo[0]), std::to_string(r.maxCombo[1]), 400, true);
      // the record of this pair
      std::istringstream in(Store::getStr("duels", ""));
      std::string l;
      while (std::getline(in, l)) {
        auto f = fields(l);
        if (f.size() < 4) continue;
        if ((f[0] == UI::playerName(0) && f[1] == n1) || (f[1] == UI::playerName(0) && f[0] == n1)) {
          UI::text(ctx, "all duels: " + f[0] + " " + f[2] + " : " + f[3] + " " + f[1], W / 2, 470, 22, "#ffe08c", Align::Center, 800);
          break;
        }
      }
    } else {
      UI::title(ctx, "The quiet nest", W / 2, 96, 54);
      UI::text(ctx, std::string(PACE_NAME[r.pace]) + (setup.speedUp ? "" : " · steady pace"), W / 2, 142, 21, "#f4e8d0", Align::Center, 700);
      UI::text(ctx, U::fmt((double)r.score[0]), W / 2, 210, 56, "#ffffff", Align::Center, 800);
      row(ctx, "rows woven", std::to_string(r.lines[0]), "", 290, false);
      row(ctx, "level", std::to_string(r.level[0]), "", 330, false);
      row(ctx, "pieces", std::to_string(r.pieces[0]), "", 370, false);
      int m = (int)r.seconds / 60, s = (int)r.seconds % 60;
      char b[16]; std::snprintf(b, sizeof b, "%d:%02d", m, s);
      row(ctx, "time", b, "", 410, false);
      if (r.newBest) UI::text(ctx, "Your best nest so far!", W / 2, 470, 24, "#ffe08c", Align::Center, 800);
    }
    UI::menuDraw(ctx, menu, t);
    ctx.restore();
  }
};

void initPlay() {
  registerState("match", new Match());
  registerState("results", new Results());
}
}  // namespace ND
