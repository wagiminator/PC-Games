// KUMITE CROWN (native): screens – title, character select, arcade ladder, VS, fight, continue, ending, options and help
// (counterpart of ui.js). Everything is drawn into the 640 x 360 screen.
#include <SDL3/SDL.h>
#include <algorithm>
#include <map>
#include <memory>
#include "audio.h"
#include "game.h"
#include "states.h"
#include "store.h"

std::map<std::string, std::unique_ptr<State>>& stateMap();

namespace UI { bool autoPlay = false; std::string testCmd; }

namespace KC {
namespace A = Audio;
namespace I = Input;
using Main::setState;

static long long hiscore = 0;
static std::string mode = "arcade";
struct Match { const Def *def1, *def2; std::string pal1, pal2; int stage; std::string mode; bool shadow = false; };
static Match match;

static bool blink(int t, int rate = 30) { return (t / rate) % 2 == 0; }
static void portrait(Canvas& ctx, const std::string& id, const std::string& kind, float x, float y, bool flip, float scale = 1) {
  const Rect& P = Assets::portraits[id][kind];
  ctx.save(); ctx.translate(std::floor(x + 0.5f), std::floor(y + 0.5f)); if (flip) ctx.scale(-1, 1);
  ctx.drawImage(Assets::img("portraits"), P.x, P.y, P.w, P.h, flip ? -P.w * scale : 0, 0, P.w * scale, P.h * scale);
  ctx.restore();
}
static void bust(Canvas& ctx, const std::string& id, float x, float y, float s) {
  const Rect& P = Assets::portraits[id]["bust"];
  int h = std::min(P.h, 96);
  ctx.drawImage(Assets::img("portraits"), P.x, P.y, P.w, h, x, y, s, s * h / 96.f);
}
static void vignette(Canvas& ctx, float a = 0.5f) {
  Grad g = linear(0, 0, 0, H);
  g.stop(0, rgba(0, 0, 0, a * 0.6f)).stop(0.5, BLRgba32(0, 0, 0, 0)).stop(1, rgba(0, 0, 0, a));
  ctx.fillStyle(g); ctx.fillRect(0, 0, W, H);
}
static void menu(Canvas& ctx, const std::vector<std::string>& items, int sel, float x, float y, float gap = 20, float size = 12) {
  for (size_t i = 0; i < items.size(); i++) {
    bool on = (int)i == sel;
    Draw::text(ctx, (on ? "> " : "  ") + items[i], x, y + i * gap, size, on ? "#ffd23f" : "#e8e0f0", Align::Center, true);
  }
}
static int menuNav(float dt, int n, int sel) {
  std::string d = I::menuDir(dt);
  if (d == "up") { A::sfx("cursor", 0.6f); return (sel + n - 1) % n; }
  if (d == "down") { A::sfx("cursor", 0.6f); return (sel + 1) % n; }
  return sel;
}
static int pointerPick(size_t n, float x, float y, float gap, float w = 220) {
  const auto& p = I::pointer;
  if (!p.valid || !(p.clicked || p.moved)) return -1;
  for (size_t i = 0; i < n; i++) if (std::fabs(p.x - x) < w / 2 && p.y >= y + i * gap - 4 && p.y < y + i * gap + gap - 4) return (int)i;
  return -1;
}
static std::string pad2(int n) { return (n < 10 && n >= 0 ? "0" : "") + std::to_string(n); }
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }

/* ---------- arcade ladder ---------- */
struct Rung { const Def* def; std::string pal; int stage; bool shadow; };
static struct {
  const Def* player = nullptr;
  std::vector<Rung> ladder;
  int stage = 0, continues = 0;
  long long score = 0;
  const Rung& current() const { return ladder[stage]; }
} Arcade;
static void arcadeStart(const Def* def) {
  Arcade.player = def;
  std::vector<const Def*> others;
  for (auto& r : ROSTER) if (&r != def) others.push_back(&r);
  for (int i = (int)others.size() - 1; i > 0; i--) { int j = (int)std::floor(U::random() * (i + 1)); std::swap(others[i], others[j]); }
  Arcade.ladder.clear();
  for (auto* d : others) Arcade.ladder.push_back({d, "", d->stage, false});
  Arcade.ladder.push_back({def, "_shadow", def->stage, true});
  Arcade.stage = 0; Arcade.score = 0; Arcade.continues = 0;
  setState("ladder");
}
static void nextMatch() {
  const Rung& o = Arcade.current();
  match = {Arcade.player, o.def, "", !o.pal.empty() ? o.pal : (o.def == Arcade.player ? "_alt" : ""), o.stage, "arcade", o.shadow};
  setState("vs");
}

/* ---------- title ---------- */
static const std::vector<std::string> TITLE_ITEMS = {"ARCADE", "VERSUS", "OPTIONS", "HOW TO PLAY", "QUIT"};
struct Title : State {
  int t = 0, sel = 0;
  bool said = false;
  void enter() override {
    t = 0; A::music("mus_title"); I::arrowsForP1 = true;
    // like the other native builds there is no start picture: straight into the menu, with the announcer
    if (!said) { said = true; Main::later(0.15f, [] { A::voice("ann_title"); }); }
  }
  void update(float dt) override {
    t++;
    sel = menuNav(dt, (int)TITLE_ITEMS.size(), sel);
    int pk = pointerPick(TITLE_ITEMS.size(), W / 2.f, 234, 20);
    if (pk >= 0) sel = pk;
    if (I::confirm() || (pk >= 0 && I::pointer.clicked)) {
      A::sfx("select");
      const std::string& it = TITLE_ITEMS[sel];
      if (it == "ARCADE") { mode = "arcade"; setState("select"); }
      else if (it == "VERSUS") { mode = "versus"; setState("select"); }
      else if (it == "OPTIONS") setState("options");
      else if (it == "HOW TO PLAY") setState("help");
      else Main::quit();
    }
  }
  void draw(Canvas& ctx) override {
    ctx.drawImage(Assets::img("title"), 0, 0);
    vignette(ctx, 0.85f);
    const Img& lg = Assets::img("logo");
    float bob = std::round(std::sin(t / 30.f) * 2);
    ctx.drawImage(lg, std::round(W / 2.f - lg.w / 2), 8 + bob);
    Draw::panel(ctx, W / 2.f - 120, 222, 240, 112, 0.7f);
    menu(ctx, TITLE_ITEMS, sel, W / 2.f, 234, 20, 11);
    Draw::text(ctx, "F FULLSCREEN  M SOUND", 8, H - 18, 10, "#c8bce0", Align::Left, true);
    Draw::text(ctx, "CC-BY-SA 3.0 wagiminator.github.io", W - 8, H - 18, 10, "#e8e0f0", Align::Right, true);
  }
};

/* ---------- character select ---------- */
struct Select : State {
  int t = 0, time = 0, cur[2] = {0, 1}, wait = 0;
  bool done[2] = {false, false}, vs = false;
  void enter() override {
    t = 0; time = 20 * 60;
    vs = mode == "versus";
    I::arrowsForP1 = !vs;
    cur[0] = 0; cur[1] = 1; done[0] = false; done[1] = !vs; wait = 0;
    A::music("mus_title");
    Main::later(0.2f, [] { A::voice("ann_choose"); });
  }
  static float slotX(int i) { return W / 2.f - 124 + (i % 4) * 62; }
  static float slotY(int i) { return 236.f + (i / 4) * 62; }
  void pick(int n) {
    if (done[n]) return;
    done[n] = true;
    A::sfx("select");
    A::voice("ann_" + ROSTER[cur[n]].id);
    if (done[0] && done[1]) wait = 50;
  }
  void go() {
    const Def* p1 = &ROSTER[cur[0]];
    if (vs) {
      const Def* p2 = &ROSTER[cur[1]];
      static const int ST[4] = {1, 2, 3, 4};
      match = {p1, p2, "", p1 == p2 ? "_alt" : "", ST[U::randi(0, 3)], "versus", false};
      setState("vs");
    } else arcadeStart(p1);
  }
  void update(float dt) override {
    t++;
    if (wait) { if (--wait == 0) go(); return; }
    if (--time <= 0) { done[0] = done[1] = true; wait = 40; return; }
    int N = (int)ROSTER.size(), C = 4;
    for (int n = 0; n < (vs ? 2 : 1); n++) {
      if (done[n]) { if (I::cancel(n)) done[n] = false; continue; }
      std::string d = vs ? I::menuDirFor(n, dt) : I::menuDir(dt);
      int c = cur[n] % C, r = cur[n] / C;
      if (d == "left") { cur[n] = r * C + (c + C - 1) % C; A::sfx("cursor", 0.6f); }
      if (d == "right") { cur[n] = r * C + (c + 1) % C; A::sfx("cursor", 0.6f); }
      if (d == "up" || d == "down") { cur[n] = ((r + 1) % ((N + C - 1) / C)) * C + c; cur[n] = std::min(N - 1, cur[n]); A::sfx("cursor", 0.6f); }
      // the mouse for player 1
      const auto& p = I::pointer;
      if (n == 0 && p.valid && (p.clicked || p.moved))
        for (int i = 0; i < N; i++) {
          float x = slotX(i), y = slotY(i);
          if (p.x >= x && p.x < x + 58 && p.y >= y && p.y < y + 58) { cur[0] = i; if (p.clicked) pick(0); }
        }
      if (vs ? I::confirm(n) : I::confirm()) pick(n);
    }
    if (!vs && I::cancel()) setState("title");
    if (vs && I::key("Escape")) setState("title");
  }
  void draw(Canvas& ctx) override {
    Grad bg = linear(0, 0, 0, H);
    bg.stop(0, "#1b0d3a").stop(1, "#5a1420");
    ctx.fillStyle(bg); ctx.fillRect(0, 0, W, H);
    // moving stripes
    ctx.fillStyle(BLRgba32(255, 255, 255, 10));
    for (int i = -2; i < 14; i++) ctx.fillRect(((i * 60 + t) % 760) - 60, 0, 24, H);
    Draw::text(ctx, "CHOOSE YOUR FIGHTER", W / 2.f, 10, 14, "#ffd23f", Align::Center, true);
    // big portraits
    for (int n = 0; n < (vs ? 2 : 1); n++) {
      const Def& d = ROSTER[cur[n]];
      const Rect& P = Assets::portraits[d.id]["body"];
      float sc = 0.84f;
      float x = n == 0 ? 12 : W - 12 - P.w * sc;
      portrait(ctx, d.id, "body", x, 40, n == 1, sc);
      Align al = n == 0 ? Align::Left : Align::Right;
      float tx = n == 0 ? 16 : W - 16;
      Draw::text(ctx, d.name, tx, 300, 14, "#fff", al, true);
      Draw::text(ctx, d.country, tx, 320, 8, "#ffd23f", al, true);
      if (done[n]) Draw::text(ctx, "READY!", tx, 280, 10, "#7fff8a", al, true);
    }
    if (!vs) {
      const Def& d = ROSTER[cur[0]];
      Draw::panel(ctx, 300, 50, 320, 120, 0.7f);
      Draw::text(ctx, d.name, 316, 64, 14, "#ffd23f", Align::Left, true);
      for (size_t i = 0; i < d.bio.size(); i++) Draw::text(ctx, d.bio[i], 316, 90 + i * 14.f, 7, "#e8e0f0", Align::Left);
      Draw::text(ctx, "S1 " + d.s1.name + "   S2 " + d.s2.name, 316, 142, 7, "#7fd8ff", Align::Left);
      Draw::text(ctx, "STAGE: " + STAGES[d.stage].name, 316, 154, 7, "#a898c0", Align::Left);
    }
    // slots
    for (int i = 0; i < (int)ROSTER.size(); i++) {
      float x = slotX(i), y = slotY(i);
      ctx.fillStyle("#120a20"); ctx.fillRect(x - 2, y - 2, 60, 60);
      bust(ctx, ROSTER[i].id, x, y, 56);
      for (int n = 0; n < (vs ? 2 : 1); n++)
        if (cur[n] == i) {
          bool on = (!done[n] && blink(t, 8)) || done[n];
          ctx.strokeStyle(n == 0 ? (on ? "#ff3b3b" : "#a01818") : (on ? "#3b8bff" : "#1840a0"));
          ctx.lineWidth(3); ctx.strokeRect(x - 1 + n * 3, y - 1 + n * 3, 58 - n * 6, 58 - n * 6);
          Draw::text(ctx, n == 0 ? "1P" : "2P", x + (n == 0 ? 2 : 38), y + 46, 8, n == 0 ? "#ff5a5a" : "#5aa0ff", Align::Left, true);
        }
    }
    Draw::text(ctx, pad2((int)std::ceil(time / 60.f)), W / 2.f, 34, 12, "#fff", Align::Center, true);
    if (vs) Draw::text(ctx, "P2: ARROWS + NUMPAD OR 2ND GAMEPAD", W / 2.f, 350, 7, "#a898c0", Align::Center);
  }
};

/* ---------- ladder ---------- */
struct Ladder : State {
  int t = 0;
  void enter() override { t = 0; }
  void update(float) override {
    t++;
    if (t == 30 && Arcade.current().shadow) A::voice("ann_shadow");
    if (t > 150 || (t > 30 && I::confirm())) nextMatch();
  }
  void draw(Canvas& ctx) override {
    ctx.fillStyle("#0e0820"); ctx.fillRect(0, 0, W, H);
    Draw::text(ctx, Arcade.current().shadow ? "FINAL BATTLE" : "STAGE " + std::to_string(Arcade.stage + 1), W / 2.f, 30, 18, "#ffd23f", Align::Center, true);
    int n = (int)Arcade.ladder.size();
    for (int i = 0; i < n; i++) {
      const Rung& L = Arcade.ladder[i];
      const float S = 64, G = 74;
      float x = std::floor(W / 2.f - (n * G) / 2 + i * G + (G - S) / 2 + 0.5f), y = 120;
      ctx.fillStyle(i == Arcade.stage ? "#ffd23f" : "#2a2040"); ctx.fillRect(x - 3, y - 3, S + 6, S + 6);
      if (L.shadow) { ctx.fillStyle("#1a0820"); ctx.fillRect(x, y, S, S); ctx.globalAlpha(0.35f); }
      bust(ctx, L.def->id, x, y, S);
      ctx.globalAlpha(1);
      if (L.shadow) Draw::text(ctx, "?", x + S / 2, y + 20, 22, "#c040ff", Align::Center, true);
      if (i < Arcade.stage) { ctx.fillStyle(BLRgba32(0, 0, 0, 140)); ctx.fillRect(x, y, S, S); Draw::text(ctx, "WIN", x + S / 2, y + 26, 10, "#ff4a3a", Align::Center, true); }
      Draw::text(ctx, L.shadow ? "SHADOW" : L.def->name, x + S / 2, y + S + 10, 6, "#e8e0f0", Align::Center);
    }
    const StageDef& st = STAGES[Arcade.current().stage];
    Draw::text(ctx, st.name + " - " + upper(st.place), W / 2.f, 250, 9, "#a898c0", Align::Center);
    Draw::text(ctx, "SCORE " + U::fmt((double)Arcade.score), W / 2.f, 290, 10, "#fff", Align::Center, true);
  }
};

/* ---------- VS screen ---------- */
struct Versus : State {
  int t = 0;
  void enter() override {
    t = 0; A::musicStop();
    std::string a = match.def1->id, b = match.def2->id;
    Main::later(0.3f, [a] { A::voice("ann_" + a); });
    Main::later(1.3f, [b] { A::voice("ann_" + b); });
  }
  void update(float) override { t++; if (t > 170 || (t > 40 && I::confirm())) setState("fight"); }
  void draw(Canvas& ctx) override {
    const Match& m = match;
    ctx.fillStyle("#08040f"); ctx.fillRect(0, 0, W, H);
    ctx.fillStyle("#5a1010"); ctx.beginPath(); ctx.moveTo(0, 0); ctx.lineTo(360, 0); ctx.lineTo(280, H); ctx.lineTo(0, H); ctx.fill();
    ctx.fillStyle("#10205a"); ctx.beginPath(); ctx.moveTo(360, 0); ctx.lineTo(W, 0); ctx.lineTo(W, H); ctx.lineTo(280, H); ctx.fill();
    float k = std::min(1.f, t / 24.f), e = 1 - std::pow(1 - k, 3.f);
    const Rect& P1 = Assets::portraits[m.def1->id]["body"];
    const Rect& P2 = Assets::portraits[m.def2->id]["body"];
    portrait(ctx, m.def1->id, "body", U::lerp(-P1.w, 30, e), 60, false);
    portrait(ctx, m.def2->id, "body", U::lerp(W, W - 30 - P2.w, e), 60, true);
    if (m.shadow) { ctx.fillStyle(BLRgba32(60, 0, 90, 179)); ctx.fillRect(W - 30 - P2.w, 60, P2.w, P2.h); }
    if (t > 20) {
      float s = std::max(1.f, 3 - (t - 20) / 6.f);
      Draw::text(ctx, "VS", W / 2.f, 140 - 12 * s, std::floor(36 * s + 0.5f), "#ffd23f", Align::Center, true);
    }
    Draw::text(ctx, m.def1->name, 30, 320, 16, "#fff", Align::Left, true);
    Draw::text(ctx, m.shadow ? "SHADOW " + m.def2->name : m.def2->name, W - 30, 320, 16, "#fff", Align::Right, true);
    Draw::text(ctx, STAGES[m.stage].name, W / 2.f, 22, 9, "#a898c0", Align::Center);
  }
};

/* ---------- the fight ---------- */
static void drawMoves(Canvas& ctx, const Def& d, float y) {
  Draw::panel(ctx, 64, y - 10, 512, 210);
  Draw::text(ctx, d.name + " - MOVE LIST", W / 2.f, y + 4, 11, "#ffd23f", Align::Center, true);
  const std::pair<std::string, std::string> rows[] = {
    {d.s1.name, "DOWN, DOWN-FWD, FWD + PUNCH   (or S1)"},
    {d.s2.name, "DOWN, DOWN-FWD, FWD + KICK    (or S2)"},
    {"THROW", "FWD or BACK + HEAVY PUNCH, close"},
    {"SWEEP", "DOWN + HEAVY KICK"},
    {"BLOCK", "hold BACK  (crouch for low attacks)"},
    {"CANCEL", "light attack that hits -> special"},
  };
  for (int i = 0; i < 6; i++) {
    Draw::text(ctx, rows[i].first, 84, y + 32 + i * 22, 9, "#7fd8ff", Align::Left);
    Draw::text(ctx, rows[i].second, 214, y + 33 + i * 22, 8, "#e8e0f0", Align::Left);
  }
  Draw::text(ctx, "PRESS ESC TO RESUME", W / 2.f, y + 176, 8, "#a898c0", Align::Center);
}
struct FightState : State {
  std::unique_ptr<Fight> fight;
  bool menuOn = false, showMoves = false;
  int msel = 0, endT = 0;
  std::optional<FightOpts::Result> result;
  void enter() override {
    const Match& m = match;
    bool vs = m.mode == "versus";
    // keep only the pictures of this fight
    Assets::keepOnly({m.def1->id + m.pal1, m.def2->id + m.pal2, "stage" + std::to_string(m.stage) + "_far", "stage" + std::to_string(m.stage) + "_mid",
                      "stage" + std::to_string(m.stage) + "_floor"});
    auto human = [](int n) {
      return [n](Fighter& me) {
        Ctrl c; c.h = I::players[n].h; c.held = I::players[n].held; c.pressed = I::players[n].pressed;
        if (n == 0 && !UI::testCmd.empty() && me.fight->phase == "fight" && me.canAct()) { c.cmd = UI::testCmd; UI::testCmd.clear(); }
        return c;
      };
    };
    int level = m.shadow ? 3 : (int)U::clamp((float)(Settings.difficulty + (Arcade.stage >= 2 ? 1 : 0) - (Arcade.stage == 0 && Settings.difficulty > 0 ? 1 : 0)), 0, 2);
    FightOpts o;
    o.def1 = m.def1; o.def2 = m.def2; o.pal1 = m.pal1; o.pal2 = m.pal2; o.stage = m.stage; o.mode = m.mode;
    o.ctrl1 = UI::autoPlay ? makeCPU(2) : CtrlFn(human(0));
    o.ctrl2 = vs ? CtrlFn(human(1)) : makeCPU(level);
    o.toWin = Settings.rounds; o.timer = Settings.timer; o.showScore = true;
    o.score[0] = vs ? 0 : Arcade.score; o.score[1] = 0;
    o.onEnd = [this](const FightOpts::Result& r) { onEnd(r); };
    fight.reset();
    fight = std::make_unique<Fight>(o);
    menuOn = false; msel = 0; endT = 0; result.reset();
  }
  void onEnd(const FightOpts::Result& r) {
    result = r; endT = 1;
    if (match.mode == "arcade") {
      Arcade.score = r.score[0];
      if (Arcade.score > hiscore) { hiscore = Arcade.score; Store::set("hiscore", (double)hiscore); }
      A::voice(r.winner == 0 ? "ann_youwin" : "ann_youlose");
    }
  }
  void pause(bool on) { menuOn = on; fight->paused = on; if (on) { msel = 0; showMoves = false; } }
  void update(float dt) override {
    Fight& F = *fight;
    if (endT) {
      endT++;
      F.update();
      if (endT > 140 || (endT > 40 && I::confirm())) {
        if (match.mode == "versus") setState("select");
        else if (result->winner == 0) {
          Arcade.stage++;
          if (Arcade.stage >= (int)Arcade.ladder.size()) setState("ending"); else setState("ladder");
        } else setState("continue");
      }
      return;
    }
    // START (Enter, too) opens the menu; in the menu it confirms like the other buttons, on RESUME it closes it again
    bool startPressed = !menuOn && ((I::players[0].pressed | I::players[1].pressed) & I::START);
    if (I::key("Escape") || I::key("KeyP") || startPressed) { pause(!menuOn); A::sfx("cursor"); return; }
    if (menuOn) {
      static const std::vector<std::string> items = {"RESUME", "MOVE LIST", "QUIT"};
      msel = menuNav(dt, 3, msel);
      int pk = pointerPick(3, W / 2.f, 150, 20);
      if (pk >= 0) msel = pk;
      if (I::confirm() || (pk >= 0 && I::pointer.clicked)) {
        const std::string& it = items[msel];
        if (it == "RESUME") pause(false);
        else if (it == "MOVE LIST") showMoves = !showMoves;
        else { pause(false); A::musicStop(); setState("title"); }
      }
      return;
    }
    F.update();
  }
  void draw(Canvas& ctx) override {
    fight->draw(ctx);
    if (endT > 20 && result) {
      const FightOpts::Result& r = *result;
      std::string s = r.winner < 0 ? "DRAW" : match.mode == "versus" ? std::string(r.winner == 0 ? "1P" : "2P") + " WINS" : r.winner == 0 ? "YOU WIN" : "YOU LOSE";
      Draw::text(ctx, s, W / 2.f, 118, 30, r.winner == 0 || match.mode == "versus" ? "#ffd23f" : "#ff4a3a", Align::Center, true);
      if (r.winner >= 0 && endT > 40) {
        Draw::panel(ctx, W / 2.f - 200, 268, 400, 44, 0.75f);
        Draw::text(ctx, "\"" + fight->f[r.winner]->def->quote + "\"", W / 2.f, 284, 8, "#fff", Align::Center);
      }
    }
    if (menuOn) {
      ctx.fillStyle(BLRgba32(0, 0, 0, 140)); ctx.fillRect(0, 0, W, H);
      if (showMoves) drawMoves(ctx, *match.def1, 70);
      else {
        Draw::panel(ctx, W / 2.f - 100, 126, 200, 86);
        Draw::text(ctx, "PAUSE", W / 2.f, 108, 14, "#ffd23f", Align::Center, true);
        menu(ctx, {"RESUME", "MOVE LIST", "QUIT"}, msel, W / 2.f, 150, 20, 10);
      }
    }
  }
};
static FightState* fightState = nullptr;

/* ---------- continue / game over ---------- */
struct Continue : State {
  int t = 0, n = 9, over = 0;
  void enter() override { t = 0; n = 9; over = 0; A::musicStop(); Main::later(0.3f, [] { A::voice("ann_continue"); }); }
  void update(float) override {
    t++;
    if (n >= 0 && t % 60 == 0) { n--; if (n >= 0) A::sfx("tick"); }
    if (n >= 0 && (I::confirm() || I::pointer.clicked || UI::autoPlay)) {
      Arcade.continues++; Arcade.score = 0; A::sfx("select");
      setState("ladder");
      return;
    }
    if (n < 0) {
      if (!over) { over = t; A::voice("ann_gameover"); }
      if (t - over > 180 || (t - over > 40 && I::confirm())) { over = 0; setState("title"); }
    }
  }
  void draw(Canvas& ctx) override {
    ctx.fillStyle("#08040c"); ctx.fillRect(0, 0, W, H);
    const Def* d = Arcade.player;
    ctx.globalAlpha(0.6f);
    portrait(ctx, d->id, "body", W / 2.f - Assets::portraits[d->id]["body"].w / 2.f, 70, false);
    ctx.globalAlpha(1);
    if (n >= 0) {
      Draw::text(ctx, "CONTINUE?", W / 2.f, 30, 20, "#ffd23f", Align::Center, true);
      Draw::text(ctx, std::to_string(n), W / 2.f, 150, 60, "#ff4a3a", Align::Center, true);
      Draw::text(ctx, "PRESS START", W / 2.f, 330, 10, "#fff", Align::Center, true);
    } else Draw::text(ctx, "GAME OVER", W / 2.f, 150, 30, "#ff4a3a", Align::Center, true);
  }
};

/* ---------- ending ---------- */
static std::vector<std::string> champions() {
  std::vector<std::string> l;
  std::string s = Store::getStr("champions", "");
  size_t a = 0;
  while (a < s.size()) { size_t b = s.find(',', a); if (b == std::string::npos) b = s.size(); if (b > a) l.push_back(s.substr(a, b - a)); a = b + 1; }
  return l;
}
struct Ending : State {
  int t = 0;
  void enter() override {
    t = 0; A::music("mus_title");
    Main::later(0.4f, [] { A::voice("ann_champion"); });
    std::string win = Arcade.player->id + "_win";
    Main::later(3.0f, [win] { A::voice(win, 0); });
    if (Arcade.score > hiscore) { hiscore = Arcade.score; Store::set("hiscore", (double)hiscore); }
    auto c = champions();
    if (std::find(c.begin(), c.end(), Arcade.player->id) == c.end()) {
      c.push_back(Arcade.player->id);
      std::string s;
      for (auto& x : c) s += (s.empty() ? "" : ",") + x;
      Store::set("champions", s);
    }
  }
  void update(float) override { t++; if (t > 120 && I::confirm()) setState("title"); }
  void draw(Canvas& ctx) override {
    ctx.drawImage(Assets::img("title"), 0, 0);
    ctx.fillStyle(BLRgba32(0, 0, 0, 115)); ctx.fillRect(0, 0, W, H);
    const Def& d = *Arcade.player;
    Draw::text(ctx, "CONGRATULATIONS!", W / 2.f, 30, 18, "#ffd23f", Align::Center, true);
    Draw::text(ctx, d.name + " WINS THE KUMITE CROWN", W / 2.f, 70, 11, "#fff", Align::Center, true);
    Draw::panel(ctx, 100, 210, 440, 110, 0.8f);
    Draw::text(ctx, "\"" + d.quote + "\"", W / 2.f, 226, 8, "#fff", Align::Center);
    Draw::text(ctx, "FINAL SCORE  " + U::fmt((double)Arcade.score), W / 2.f, 254, 11, "#ffd23f", Align::Center, true);
    Draw::text(ctx, "CONTINUES USED  " + std::to_string(Arcade.continues), W / 2.f, 276, 8, "#e8e0f0", Align::Center);
    auto c = champions();
    std::string list;
    for (auto& r : ROSTER) list += (list.empty() ? "" : "  ") + (std::find(c.begin(), c.end(), r.id) != c.end() ? r.name : std::string("???"));
    Draw::text(ctx, "CHAMPIONS: " + list, W / 2.f, 298, 7, "#a898c0", Align::Center);
    if (t > 120 && blink(t)) Draw::text(ctx, "PRESS START", W / 2.f, 334, 9, "#fff", Align::Center, true);
  }
};

/* ---------- options ---------- */
struct Options : State {
  int sel = 0;
  void enter() override { sel = 0; }
  std::vector<std::pair<std::string, std::string>> items() {
    static const char* DIFF[3] = {"EASY", "NORMAL", "HARD"};
    auto bars = [](int n) { return n ? std::string(n, '|') : std::string("OFF"); };
    const auto& S = Settings;
    return {{"DIFFICULTY", DIFF[S.difficulty]}, {"ROUNDS TO WIN", std::to_string(S.rounds)}, {"TIMER", S.timer ? "ON" : "OFF"},
            {"MUSIC", bars(S.music)}, {"EFFECTS", bars(S.sfx)}, {"VOICES", bars(S.voice)},
            {"SCREEN SHAKE", S.shake ? "ON" : "OFF"}, {"SCANLINES", S.scanlines ? "ON" : "OFF"}, {"BACK", ""}};
  }
  void change(int i, int d) {
    auto& S = Settings;
    if (i == 0) S.difficulty = (S.difficulty + d + 3) % 3;
    if (i == 1) S.rounds = (int)U::clamp((float)(S.rounds + d), 1, 3);
    if (i == 2) S.timer = !S.timer;
    if (i == 3) S.music = (int)U::clamp((float)(S.music + d), 0, 10);
    if (i == 4) S.sfx = (int)U::clamp((float)(S.sfx + d), 0, 10);
    if (i == 5) S.voice = (int)U::clamp((float)(S.voice + d), 0, 10);
    if (i == 6) S.shake = !S.shake;
    if (i == 7) S.scanlines = !S.scanlines;
    S.save(); A::updateVolumes();
    if (i == 4) A::sfx("hp");
    if (i == 5) A::voice("ann_fight");
  }
  void update(float dt) override {
    auto it = items();
    int n = (int)it.size();
    std::string d = I::menuDir(dt);
    if (d == "up") { sel = (sel + n - 1) % n; A::sfx("cursor", 0.6f); }
    if (d == "down") { sel = (sel + 1) % n; A::sfx("cursor", 0.6f); }
    if (d == "left") change(sel, -1);
    if (d == "right") change(sel, 1);
    const auto& p = I::pointer;
    if (p.valid && (p.clicked || p.moved))
      for (int i = 0; i < n; i++)
        if (p.y >= 70 + i * 26 - 4 && p.y < 70 + i * 26 + 18 && std::fabs(p.x - W / 2.f) < 230) {
          sel = i;
          if (p.clicked) { if (i == n - 1) { setState("title"); return; } change(i, p.x > W / 2.f ? 1 : -1); }
        }
    if (I::confirm()) { if (sel == n - 1) setState("title"); else change(sel, 1); }
    if (I::cancel()) setState("title");
  }
  void draw(Canvas& ctx) override {
    ctx.drawImage(Assets::img("title"), 0, 0);
    ctx.fillStyle(BLRgba32(8, 4, 20, 209)); ctx.fillRect(0, 0, W, H);
    Draw::text(ctx, "OPTIONS", W / 2.f, 24, 16, "#ffd23f", Align::Center, true);
    auto it = items();
    for (int i = 0; i < (int)it.size(); i++) {
      bool on = i == sel;
      Draw::text(ctx, it[i].first, W / 2.f - 200, 70 + i * 26.f, 10, on ? "#ffd23f" : "#e8e0f0", Align::Left, on);
      Draw::text(ctx, it[i].second, W / 2.f + 60, 70 + i * 26.f, 10, on ? "#ffd23f" : "#9fd8ff", Align::Left, on);
    }
    Draw::text(ctx, "LEFT / RIGHT TO CHANGE", W / 2.f, 334, 7, "#a898c0", Align::Center);
  }
};

/* ---------- how to play ---------- */
struct Help : State {
  int page = 0;
  void enter() override { page = 0; }
  int pages() const { return 1 + (int)(ROSTER.size() + 3) / 4; }
  void update(float dt) override {
    std::string d = I::menuDir(dt);
    int P = pages();
    if (d == "left") page = (page + P - 1) % P;
    if (d == "right") page = (page + 1) % P;
    if (I::confirm() || I::pointer.clicked) { if (page < P - 1) page++; else setState("title"); }
    if (I::cancel()) setState("title");
  }
  void draw(Canvas& ctx) override {
    ctx.drawImage(Assets::img("title"), 0, 0);
    ctx.fillStyle(BLRgba32(8, 4, 20, 219)); ctx.fillRect(0, 0, W, H);
    Draw::text(ctx, "HOW TO PLAY  " + std::to_string(page + 1) + "/" + std::to_string(pages()), W / 2.f, 16, 13, "#ffd23f", Align::Center, true);
    if (page == 0) {
      const std::vector<std::vector<std::string>> rows = {
        {"", "PLAYER 1", "PLAYER 2", "GAMEPAD"},
        {"MOVE", "WASD / ARROWS", "ARROWS", "STICK / D-PAD"},
        {"LIGHT PUNCH", "U  (" + I::label('Z') + ")", "NUM 4  (,)", "X"},
        {"HEAVY PUNCH", "I  (" + I::label('X') + ")", "NUM 5  (.)", "Y"},
        {"LIGHT KICK", "J  (" + I::label('C') + ")", "NUM 1  (M)", "A"},
        {"HEAVY KICK", "K  (" + I::label('V') + ")", "NUM 2  (N)", "B"},
        {"SPECIAL 1", "O", "NUM 6  (/)", "LB / LT"},
        {"SPECIAL 2", "L", "NUM 3  (B)", "RB / RT"},
        {"PAUSE", "ESC / ENTER", "", "START"},
      };
      // the pixel font is 1 em wide per character: 13 characters at 10 px fit every column
      const float cols[4] = {24, 156, 306, 440};
      for (size_t i = 0; i < rows.size(); i++) {
        float y = 40 + i * 22.f;
        Draw::text(ctx, rows[i][0], cols[0], y, 10, "#7fd8ff", Align::Left);
        for (int k = 1; k < 4; k++) Draw::text(ctx, rows[i][k], cols[k], y, 10, i ? "#fff" : "#ffd23f", Align::Left);
      }
      const std::pair<std::string, const char*> notes[] = {
        {"HOLD BACK TO BLOCK. CROUCH TO BLOCK LOW ATTACKS,", "#e8e0f0"},
        {"STAND TO BLOCK JUMP ATTACKS.", "#e8e0f0"},
        {std::string("ONE PLAYER: ARROWS AND ") + I::label('Z') + " " + I::label('X') + " " + I::label('C') + " " + I::label('V') + " ALSO WORK.", "#e8e0f0"},
        {"TWO PLAYERS: ONE KEYBOARD OR TWO GAMEPADS.", "#b8acd0"},
        {"F FULLSCREEN   M SOUND", "#b8acd0"},
      };
      for (int i = 0; i < 5; i++) Draw::text(ctx, notes[i].first, W / 2.f, 246 + i * 18.f + (i >= 2 ? 6 : 0), 9, notes[i].second, Align::Center);
    } else {
      for (int i = 0; i < 4; i++) {
        size_t k = (page - 1) * 4 + i;
        if (k >= ROSTER.size()) break;
        const Def& d = ROSTER[k];
        float y = 40 + i * 72.f;
        bust(ctx, d.id, 18, y, 56);
        Draw::text(ctx, d.name + "  (" + d.country + ")", 86, y, 12, "#ffd23f", Align::Left, true);
        Draw::text(ctx, "QCF+P  " + d.s1.name, 86, y + 19, 10, "#fff", Align::Left);
        Draw::text(ctx, "QCF+K  " + d.s2.name, 86, y + 33, 10, "#fff", Align::Left);
        Draw::text(ctx, d.desc, 86, y + 48, 9, "#c8bce0", Align::Left);
      }
      Draw::text(ctx, "QCF = DOWN, DOWN-FORWARD, FORWARD", W / 2.f, 334, 10, "#7fd8ff", Align::Center);
    }
  }
};

/* ---------- test hooks ---------- */
void testArcade(const std::string& id) { arcadeStart(byId(id) ? byId(id) : &ROSTER[0]); }
void testMatch(const std::string& a, const std::string& b, int stage, bool shadow) {
  const Def* p1 = byId(a) ? byId(a) : &ROSTER[0];
  const Def* p2 = byId(b) ? byId(b) : &ROSTER[1];
  Arcade.player = p1;
  Arcade.ladder = {{p2, shadow ? "_shadow" : "", stage, shadow}};
  Arcade.stage = 0;
  match = {p1, p2, "", shadow ? "_shadow" : (p1 == p2 ? "_alt" : ""), stage, "arcade", shadow};
}
Fight* currentFight() { return fightState && fightState->fight ? fightState->fight.get() : nullptr; }
}  // namespace KC

namespace UI {
void init() {
  using namespace KC;
  hiscore = (long long)Store::getNum("hiscore", 0);
  auto& m = stateMap();
  m["title"] = std::make_unique<Title>();
  m["select"] = std::make_unique<Select>();
  m["ladder"] = std::make_unique<Ladder>();
  m["vs"] = std::make_unique<Versus>();
  auto f = std::make_unique<FightState>();
  fightState = f.get();
  m["fight"] = std::move(f);
  m["continue"] = std::make_unique<Continue>();
  m["ending"] = std::make_unique<Ending>();
  m["options"] = std::make_unique<Options>();
  m["help"] = std::make_unique<Help>();
}
bool fightPaused() { return Main::state == "fight" && KC::fightState && KC::fightState->menuOn; }
void pauseFight() {
  using namespace KC;
  if (Main::state == "fight" && fightState && fightState->fight && !fightState->endT && !fightState->menuOn) fightState->pause(true);
}
}  // namespace UI
