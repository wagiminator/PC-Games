// CRANE DANCE: dancing – DUET (together), DUEL (against each other, in turns of two bars), ECHO (the memory duel)
// and the results.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <ctime>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace CD {
Setup setup;
Result result;
float noteLead() { static const float L[3] = {2.6f, 2.0f, 1.55f}; return L[(int)U::clamp((float)Store::getNum("noteSpeed", 1), 0, 2)]; }
double timingOffset() { return Store::getNum("timing", 0) / 1000.0; }

namespace Test {
std::function<void()> pilot;            // the autopilot of the current dance screen (--auto)
std::function<std::string()> info;      // a line about the state of the dance
float sloppy = 0;                       // chance of a wrong or missed step
}
static Crane cranes[2];
static void placeCranes() {
  for (int i = 0; i < 2; i++) {
    Crane& c = cranes[i];
    c.reset();
    c.player = i;
    c.left = i == 1;
    c.x = i ? 850 : 430;
    c.y = 646;
    c.h = 300;
  }
}
static const float TRACK_Y = 212, RING[2] = {566, 714}, RING_R = 36, NOTE_R = 30, TRACK_LEN = 560;

// which player a dance step belongs to (dev: 0 WASD, 1 arrows, 2/3 gamepads)
static int playerOf(int dev, int players) {
  if (players < 2) return 0;
  if (dev <= 1) return dev;
  int pads = (int)I::pads.size();
  if (pads == 1) return 1;  // a single gamepad belongs to the second player, the first one has W A S D
  return dev - 2;
}
// the song time when the step was pressed
static double stepTime(const I::Step& s) { return A::songTime() - std::max(0.0, I::now() - s.t) - timingOffset(); }

// the sound of a step
static void stepSound(int move, int player, float vol = 1) {
  float pan = player ? 0.45f : -0.45f;
  switch (move) {
    case LEAP: A::sfx("flap", 0.55f * vol, pan); break;
    case WINGS: A::sfx("flap1", 0.6f * vol, pan); break;
    case BOW: A::sfx("rustle", 0.7f * vol, pan); break;
    default: A::craneCall(0.85f * vol, pan, player ? 0.94f : 1.0f); break;
  }
}

/* ---------- the pause menu (shared by both dance screens) ---------- */
struct Pause {
  bool open = false;
  float t = 0, resumeT = 0;  // resumeT > 0: counting in after the pause
  UI::Menu menu;
  std::function<void()> restart;
  void init(std::function<void()> r) {
    restart = std::move(r);
    menu.items = {{[] { return std::string("RESUME"); }, [this] { close(); }, nullptr, nullptr},
                  {[] { return std::string("START AGAIN"); }, [this] { open = false; A::pauseSong(false); restart(); }, nullptr, nullptr},
                  {[] { return std::string("MAIN MENU"); }, [] { A::stopMusic(); Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 330; menu.w = 400;
  }
  void show() { if (open) return; open = true; t = 0; menu.sel = 0; A::pauseSong(true); Main::setCursor(true); A::sfx("back"); }
  void close() { open = false; resumeT = 1.6f; }
  // true while the game must not run
  bool input() {
    if (open) {
      if (t > 0.2f && (I::hit("pause") || I::pad.pressed.count(1))) { A::sfx("ok"); close(); return true; }
      UI::menuInput(menu);
      return true;
    }
    if (resumeT > 0) return true;
    if (I::hit("pause")) { show(); return true; }
    return false;
  }
  bool update(float dt) {
    t += dt;
    if (open) return true;
    if (resumeT > 0) {
      float before = resumeT;
      resumeT -= dt;
      if (std::ceil(before / 0.5f) != std::ceil(resumeT / 0.5f) && resumeT > 0) A::sfx("tick");
      if (resumeT <= 0) { resumeT = 0; A::pauseSong(false); Main::setCursor(false); }
      return true;
    }
    return false;
  }
  void draw(Canvas& ctx) {
    if (open) {
      ctx.fillStyle("rgba(8,12,24,0.55)"); ctx.fillRect(0, 0, W, H);
      UI::panel(ctx, W / 2 - 250, 210, 500, 330, 0.6f);
      UI::title(ctx, "Pause", W / 2, 268, 64);
      UI::menuDraw(ctx, menu, t);
    } else if (resumeT > 0) {
      int n = (int)std::ceil(resumeT / 0.5f);
      float f = std::fmod(resumeT, 0.5f) / 0.5f;
      ctx.save(); ctx.globalAlpha(0.4f + 0.6f * f);
      UI::title(ctx, std::to_string(std::min(3, n)), W / 2, 380, 110 + 30 * f);
      ctx.restore();
    }
  }
};
static Pause* activePause = nullptr;
bool paused() { return activePause && activePause->open && (Main::state == "dance" || Main::state == "echo"); }
void pauseGame() { if (activePause && (Main::state == "dance" || Main::state == "echo")) activePause->show(); }

// a word over the ring: PERFECT, GOOD, MISS
struct Popup { std::string text, sub; Rgb c; float t = 9; };

/* =====================================================================================================
   DUET and DUEL: steps fly in from the sides to the two rings in the middle
   ===================================================================================================== */
struct Dance : State {
  std::vector<Note> notes;
  double songT = 0, endT = 0;
  float t = 0, outro = 0, introT = 0;
  int players = 2, mode = DUET, level = 0, stage = 0;
  long long score[2] = {0, 0};
  int streak[2] = {0, 0}, best[2] = {0, 0}, perfect[2] = {0, 0}, good[2] = {0, 0}, miss[2] = {0, 0}, total[2] = {0, 0};
  float harmony = 0, harmonyShow = 0;
  int unisons = 0;
  float unisonT = 9;
  Popup pop[2];
  float ringPulse[2] = {0, 0};
  bool cpu = false;
  size_t cpuNext = 0;
  double cpuOff = 0;
  int lastBeat = -1, lastTurn = -1;
  bool bowed = false, ended = false;
  Pause pause;

  Dance() { pause.init([this] { start(); }); }
  double winPerfect() const { return level == GENTLE ? 0.085 : 0.07; }
  double winGood() const { return level == GENTLE ? 0.19 : level == GRACEFUL ? 0.15 : 0.13; }

  size_t pilotNext = 0;
  void enter(const Arg&) override {
    start();
    Test::pilot = [this] {
      // dance every note at its time (both players), sometimes wrong when --sloppy is given
      while (pilotNext < notes.size() && notes[pilotNext].t <= A::songTime()) {
        Note& n = notes[pilotNext++];
        for (int p = 0; p < 2; p++) {
          if (!(n.who & (1 << p)) || (cpu && p == 1)) continue;
          if (U::random() < Test::sloppy) { if (U::random() < 0.5f) continue; I::steps.push_back({p, (n.move + 1) % 4, I::now()}); }
          else I::steps.push_back({p, n.move, I::now()});
        }
      }
    };
    Test::info = [this] {
      char b[160];
      std::snprintf(b, sizeof b, "song %.1f s, notes %d, score %lld/%lld, perfect %d/%d, miss %d/%d, harmony %.0f, unisons %d", songT, (int)notes.size(), score[0], score[1], perfect[0], perfect[1], miss[0], miss[1], harmony, unisons);
      return std::string(b);
    };
  }
  void start() {
    activePause = &pause;
    pilotNext = 0;
    stage = setup.stage; level = setup.level; mode = setup.mode; players = mode == DUEL ? 2 : setup.players;
    cpu = mode == DUET && players == 1;
    notes = makeChart(stage, level, mode);
    endT = notes.empty() ? 30 : notes.back().t + 2.6;
    for (int p = 0; p < 2; p++) {
      score[p] = 0; streak[p] = best[p] = perfect[p] = good[p] = miss[p] = total[p] = 0; pop[p] = Popup();
      for (auto& n : notes) if (n.who & (1 << p)) total[p]++;
    }
    harmony = harmonyShow = 0; unisons = 0; unisonT = 9;
    t = 0; outro = 0; introT = 0; cpuNext = 0; lastBeat = -1; lastTurn = -1; bowed = false; ended = false;
    pause.open = false; pause.resumeT = 0;
    placeCranes();
    Gfx::fxClear();
    A::ambience("", 0);
    A::playSong(STAGES[stage].song, 0.05f);
    Main::setCursor(false);
  }
  void judge(int p, Note& n, double off, int move) {
    double a = std::fabs(off);
    int r = move != n.move ? 3 : a <= winPerfect() ? 1 : 2;
    n.res[p] = r;
    n.off[p] = off;
    Crane& c = cranes[p];
    Rgb col = MOVE_COL[n.move];
    if (r == 3) {
      // a wrong step: the crane does what was pressed, and it counts as a miss
      c.dance(move);
      stepSound(move, p, 0.7f);
      A::sfx("miss", 0.8f, p ? 0.4f : -0.4f);
      miss[p]++; streak[p] = 0;
      pop[p] = {"OOPS", MOVE_NAME[n.move], Rgb(240, 200, 200), 0};
      return;
    }
    c.dance(move);
    stepSound(move, p);
    streak[p]++;
    best[p] = std::max(best[p], streak[p]);
    if (r == 1) {
      perfect[p]++;
      score[p] += 100 + std::min(streak[p], 30) * 2;
      A::sfx("perfect" + std::to_string(std::min(5, (move + streak[p] / 8) % 6)), 0.5f, p ? 0.5f : -0.5f);
      Gfx::burst(RING[p], TRACK_Y, col, 14, 190);
      pop[p] = {"PERFECT", "", Rgb(255, 244, 200), 0};
    } else {
      good[p]++;
      score[p] += 50 + std::min(streak[p], 30);
      A::sfx("good", 0.5f, p ? 0.5f : -0.5f);
      Gfx::burst(RING[p], TRACK_Y, col, 6, 120);
      pop[p] = {"GOOD", off < 0 ? "early" : "late", Rgb(220, 236, 255), 0};
    }
    ringPulse[p] = 1;
  }
  void missed(int p, Note& n) {
    n.res[p] = 3;
    miss[p]++; streak[p] = 0;
    cranes[p].stumble();
    A::sfx("miss", 0.6f, p ? 0.4f : -0.4f);
    pop[p] = {"MISS", "", Rgb(200, 205, 220), 0};
  }
  // both players have danced a note: the harmony meter of the duet
  void together(Note& n) {
    if (mode != DUET) return;
    int a = n.res[0], b = n.res[1];
    float d = a == 1 && b == 1 ? 6 : a <= 2 && b <= 2 ? 4 : a <= 2 || b <= 2 ? 1 : -4;
    harmony = U::clamp(harmony + d, 0, 100);
    if (a == 1 && b == 1) Gfx::hearts(W / 2, TRACK_Y + 10, 1);
    if (harmony >= 100) {
      harmony = 0;
      unisons++;
      unisonT = 0;
      score[0] += 250; score[1] += 250;
      A::sfx("duet", 0.95f);
      A::sfx("harmony", 0.55f);
      Main::later(0.35f, [] { cranes[0].dance(CALL); cranes[1].dance(CALL); });
      Gfx::hearts(W / 2, 470, 10);
      Gfx::feathers(W / 2, 420, 8);
    }
  }
  void input(double) override {
    if (pause.input()) return;
    if (ended) return;
    for (auto& s : I::steps) {
      int p = playerOf(s.dev, players);
      if (cpu && p == 1) continue;
      double ht = stepTime(s);
      // the nearest open note of this player
      Note* best = nullptr;
      double bd = 1e9;
      for (auto& n : notes) {
        if (!(n.who & (1 << p)) || n.res[p]) continue;
        double d = ht - n.t;
        if (d < -winGood()) break;
        if (std::fabs(d) <= winGood() && std::fabs(d) < std::fabs(bd)) { best = &n; bd = d; }
      }
      if (best) {
        judge(p, *best, bd, s.move);
        if (best->who == 3 && best->res[0] && best->res[1]) together(*best);
      } else {
        // a free step between the notes: the crane dances, nothing is counted
        cranes[p].dance(s.move);
        stepSound(s.move, p, 0.7f);
      }
    }
  }
  void update(double dt) override {
    t += (float)dt;
    Gfx::sceneryUpdate(stage, (float)dt);
    if (pause.update((float)dt)) return;
    songT = A::songTime();
    for (auto& c : cranes) c.update((float)dt);
    Gfx::fxUpdate((float)dt);
    for (auto& p : pop) p.t += (float)dt;
    for (auto& r : ringPulse) r = std::max(0.f, r - (float)dt * 3);
    unisonT += (float)dt;
    harmonyShow += (harmony - harmonyShow) * std::min(1.f, (float)dt * 6);
    // the cranes bow to each other before the dance
    if (!bowed && songT > 0.9) { bowed = true; cranes[0].dance(BOW); cranes[1].dance(BOW); }
    // beat pulse of the rings
    const Beats& B = beatsOf(STAGES[stage].song);
    while (lastBeat + 1 < (int)B.b.size() && B.b[lastBeat + 1].t <= songT) lastBeat++;
    // the computer's crane in a one-player duet
    if (cpu) {
      while (cpuNext < notes.size() && notes[cpuNext].t + cpuOff <= songT) {
        Note& n = notes[cpuNext];
        double off = cpuOff;
        int move = n.move;
        if (U::random() < 0.03f) move = (move + 1) % 4;
        judge(1, n, off, move);
        if (n.res[0]) together(n);
        cpuNext++;
        cpuOff = U::rand(-0.03f, 0.03f);
      }
    }
    // notes that went past
    for (auto& n : notes) {
      if (n.t > songT) break;
      for (int p = 0; p < 2; p++)
        if ((n.who & (1 << p)) && !n.res[p] && songT - n.t > winGood()) {
          missed(p, n);
          if (n.who == 3 && n.res[0] && n.res[1]) together(n);
        }
    }
    // the dance-off: a soft chime when the other crane's turn comes
    if (mode == DUEL) {
      int tn = duelTurn();
      if (tn >= 0 && tn != lastTurn) { if (lastTurn >= 0) A::sfx("turn", 0.35f, tn ? 0.5f : -0.5f); lastTurn = tn; }
    }
    // the end: a last bow, then the results
    if (!ended && songT > endT) {
      ended = true;
      outro = 0;
      cranes[0].dance(CALL); cranes[1].dance(CALL);
      A::sfx("unison", 0.8f);
      A::stopMusic(3.5f);
    }
    if (ended) {
      outro += (float)dt;
      if (outro > 3.2f) finish();
    }
  }
  int duelTurn() const {
    if (mode != DUEL) return -1;
    for (auto& n : notes) if (n.t > songT - 0.3) return n.who == 1 ? 0 : 1;
    return -1;
  }
  void finish() {
    Result r;
    r.mode = mode; r.stage = stage; r.level = level; r.players = players;
    for (int p = 0; p < 2; p++) {
      r.perfect[p] = perfect[p]; r.good[p] = good[p]; r.miss[p] = miss[p]; r.notes[p] = total[p]; r.score[p] = score[p];
    }
    r.total = score[0] + score[1];
    r.unisons = unisons;
    r.bestStreak = std::max(best[0], best[1]);
    if (mode == DUET) {
      int n = 0; double acc = 0;
      for (int p = 0; p < players + (cpu ? 0 : 0); p++) { n += total[p]; acc += perfect[p] + 0.5 * good[p]; }
      double a = n ? acc / n : 0;
      r.feathers = a >= 0.93 ? 3 : a >= 0.8 ? 2 : a >= 0.6 ? 1 : 0;
      if (cpu) r.total = score[0] * 2;  // the computer's points do not count; the pair score is twice the player's
    } else {
      r.winner = score[0] > score[1] ? 0 : score[1] > score[0] ? 1 : -1;
    }
    result = r;
    Main::setState("results");
  }

  /* ---------- drawing ---------- */
  void drawTrack(Canvas& ctx, int p, float dim) {
    float rx = RING[p], dir = p ? 1.f : -1.f;
    ctx.save();
    ctx.globalAlpha(dim);
    // the ribbon from the edge of the screen to the ring
    float x0 = rx + dir * (TRACK_LEN + 40);
    Rgb pc = PLAYER_COL[p];
    ctx.fillStyle(linear(x0, 0, rx, 0).stop(0, rgba(18, 24, 40, 0)).stop(0.35, rgba(18, 24, 40, 0.26f)).stop(1, rgba(18, 24, 40, 0.34f)));
    ctx.beginPath(); ctx.roundRect(std::min(x0, rx), TRACK_Y - 34, std::fabs(rx - x0), 68, 34); ctx.fill();
    ctx.strokeStyle(linear(x0, 0, rx, 0).stop(0, rgba(255, 255, 255, 0)).stop(0.5, rgba(255, 255, 255, 0.35f)).stop(1, rgba(pc.r, pc.g, pc.b, 0.8f)));
    ctx.lineWidth(2);
    ctx.beginPath(); ctx.moveTo(x0, TRACK_Y - 34); ctx.lineTo(rx, TRACK_Y - 34); ctx.moveTo(x0, TRACK_Y + 34); ctx.lineTo(rx, TRACK_Y + 34); ctx.stroke();
    // beat lines moving in with the music
    const Beats& B = beatsOf(STAGES[stage].song);
    double lead = noteLead();
    for (int i = std::max(0, lastBeat - 1); i < (int)B.b.size() && i < lastBeat + 12; i++) {
      double dt = B.b[i].t - songT;
      if (dt < 0 || dt > lead) continue;
      float x = rx + dir * (float)(dt / lead) * TRACK_LEN;
      float a = 0.22f * (1 - (float)(dt / lead));
      ctx.strokeStyle(rgba(255, 255, 255, a * 1.6f)); ctx.lineWidth(2);
      ctx.beginPath(); ctx.moveTo(x, TRACK_Y - 22); ctx.lineTo(x, TRACK_Y + 22); ctx.stroke();
    }
    // the ring, pulsing with the beat
    float bp = 0;
    if (lastBeat >= 0) bp = std::max(0.f, 1 - (float)(songT - B.b[lastBeat].t) * 5);
    float rr = RING_R + 3 * bp + 4 * ringPulse[p];
    Gfx::glow(ctx, rx, TRACK_Y, rr * 1.9f, pc, 0.25f + 0.3f * ringPulse[p]);
    ctx.strokeStyle(rgba(255, 255, 255, 0.85f)); ctx.lineWidth(4);
    ctx.beginPath(); ctx.arc(rx, TRACK_Y, rr, 0, U::TAU); ctx.stroke();
    ctx.strokeStyle(rgba(pc.r, pc.g, pc.b, 0.9f)); ctx.lineWidth(2);
    ctx.beginPath(); ctx.arc(rx, TRACK_Y, rr - 5, 0, U::TAU); ctx.stroke();
    ctx.restore();
  }
  void drawNotes(Canvas& ctx, int p, float dim) {
    double lead = noteLead();
    float dir = p ? 1.f : -1.f;
    for (auto& n : notes) {
      if (!(n.who & (1 << p))) continue;
      double dt = n.t - songT;
      if (dt > lead + 0.25) break;
      if (n.res[p] == 1 || n.res[p] == 2) continue;  // danced: gone in a burst of sparkles
      float x = RING[p] + dir * (float)(dt / lead) * TRACK_LEN;
      float a = dim;
      if (dt > lead) a *= 1 - (float)((dt - lead) / 0.25);
      if (n.res[p] == 3) { a *= std::max(0.f, 1 - (float)(-dt - winGood()) * 4); if (a <= 0) continue; }
      Gfx::stepIcon(ctx, x, TRACK_Y, NOTE_R, n.move, a, n.res[p] == 3);
    }
  }
  void drawPopup(Canvas& ctx, int p) {
    const Popup& q = pop[p];
    if (q.t > 0.8f) return;
    float a = q.t < 0.6f ? 1 : 1 - (q.t - 0.6f) / 0.2f;
    float y = TRACK_Y - 64 - q.t * 14;
    char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", q.c.r, q.c.g, q.c.b);
    ctx.save(); ctx.globalAlpha(a);
    UI::text(ctx, q.text, RING[p], y, 26 + (q.t < 0.1f ? (0.1f - q.t) * 60 : 0), col, Align::Center, 800);
    if (!q.sub.empty()) UI::text(ctx, q.sub, RING[p], y + 24, 17, "#e8ecf4", Align::Center, 700);
    ctx.restore();
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, stage, t);
    // whose turn in the duel
    int turn = duelTurn();
    for (int p = 1; p >= 0; p--) cranes[p].draw(ctx);
    // the stage name at the start
    if (t < 4.5f) {
      float a = t < 0.6f ? t / 0.6f : t > 3.6f ? (4.5f - t) / 0.9f : 1;
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, STAGES[stage].name, W / 2, 330, 76);
      UI::text(ctx, std::string(LEVEL_NAME[level]) + " · " + (mode == DUEL ? "Dance-off" : players == 1 ? "Duet with the Old Crane" : "Duet"), W / 2, 386, 24, "#f4ead8", Align::Center, 700);
      ctx.restore();
    }
    for (int p = 0; p < 2; p++) {
      float dim = mode == DUEL && turn >= 0 && turn != p ? 0.38f : cpu && p == 1 ? 0.6f : 1;
      drawTrack(ctx, p, dim);
      drawNotes(ctx, p, dim);
    }
    Gfx::fxDraw(ctx);
    for (int p = 0; p < 2; p++) drawPopup(ctx, p);
    drawHud(ctx, turn);
    // a unison: both cranes call together
    if (unisonT < 2.2f) {
      float a = unisonT < 0.3f ? unisonT / 0.3f : unisonT > 1.6f ? (2.2f - unisonT) / 0.6f : 1;
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, "Unison!", W / 2, 300, 64, "#ffe4ec");
      ctx.restore();
    }
    if (ended) {
      float a = std::min(1.f, outro / 1.2f);
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, mode == DUEL ? "The dance-off is over" : "Beautifully danced", W / 2, 330, 64);
      ctx.restore();
      if (outro > 2.2f) { ctx.fillStyle(rgba(0, 0, 0, std::min(1.f, (outro - 2.2f)))); ctx.fillRect(0, 0, W, H); }
    }
    pause.draw(ctx);
  }
  void drawHud(Canvas& ctx, int turn) {
    // the players' names and points in the corners
    for (int p = 0; p < 2; p++) {
      float x = p ? W - 30 : 30;
      Align al = p ? Align::Right : Align::Left;
      std::string name = cpu && p == 1 ? "Old Crane" : UI::playerName(p);
      Rgb c = PLAYER_COL[p];
      char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", c.r, c.g, c.b);
      UI::text(ctx, name, x, 40, 28, col, al, 800);
      if (mode == DUEL) UI::text(ctx, U::fmt((double)score[p]), x, 76, 30, "#ffffff", al, 800);
      if (streak[p] >= 4) UI::text(ctx, std::to_string(streak[p]) + " in a row", x, mode == DUEL ? 106 : 74, 20, "#f4ead8", al, 700);
      if (mode == DUEL && turn == p) {
        float a = 0.6f + 0.4f * std::sin(t * 6);
        ctx.save(); ctx.globalAlpha(a);
        UI::text(ctx, "your turn", x, 134, 20, col, al, 800);
        ctx.restore();
      }
    }
    if (mode == DUET) {
      // the pair's points and the harmony meter
      UI::text(ctx, U::fmt((double)(cpu ? score[0] * 2 : score[0] + score[1])), W / 2, 42, 36, "#ffffff", Align::Center, 800);
      float bw = 300, bx = W / 2 - bw / 2, by = 74;
      ctx.fillStyle("rgba(20,24,40,0.45)"); ctx.beginPath(); ctx.roundRect(bx, by, bw, 16, 8); ctx.fill();
      float f = harmonyShow / 100;
      if (f > 0.01f) {
        ctx.fillStyle(linear(bx, 0, bx + bw, 0).stop(0, "#ffb3c6").stop(1, "#ffe08a"));
        ctx.beginPath(); ctx.roundRect(bx, by, bw * f, 16, 8); ctx.fill();
      }
      ctx.strokeStyle("rgba(255,255,255,0.7)"); ctx.lineWidth(2); ctx.beginPath(); ctx.roundRect(bx, by, bw, 16, 8); ctx.stroke();
      // a heart at the start of the meter
      ctx.save(); ctx.translate(bx - 18, by + 8);
      ctx.fillStyle("#ff9fb8"); ctx.strokeStyle("rgba(18,22,34,0.7)"); ctx.lineWidth(2);
      ctx.beginPath(); ctx.moveTo(0, 8); ctx.bezierCurveTo(-13, -1, -7, -12, 0, -4); ctx.bezierCurveTo(7, -12, 13, -1, 0, 8); ctx.stroke(); ctx.fill();
      ctx.restore();
    } else {
      UI::text(ctx, "Dance-off", W / 2, 42, 30, "#fff8e8", Align::Center, 800);
    }
    // song progress
    float prog = (float)U::clamp((float)(songT / std::max(1.0, endT)), 0, 1);
    ctx.fillStyle("rgba(255,255,255,0.18)"); ctx.fillRect(W / 2 - 200, H - 14, 400, 4);
    ctx.fillStyle("rgba(255,255,255,0.75)"); ctx.fillRect(W / 2 - 200, H - 14, 400 * prog, 4);
  }
};

/* =====================================================================================================
   ECHO: one crane dances the steps so far and adds one; the other repeats them all and adds one more.
   A wrong or late step gives the other crane a feather; three feathers win.
   ===================================================================================================== */
struct Echo : State {
  static constexpr int WIN = 3;
  struct BeatT { double t; int loop; };
  std::vector<BeatT> bt;
  int stage = 0, players = 2;
  bool cpu = false, easy = false;
  float t = 0;
  double songT = 0;
  int turn = 0, points[2] = {0, 0}, longest = 0;
  std::vector<int> seq, danced;
  enum Phase { COUNT, DANCE, AFTER, OVER } phase = COUNT;
  int k0 = 0, stepIdx = 0, countFrom = 0;
  float msgT = 9, overT = 0;
  std::string msg, msgSub;
  int failWho = -1;
  std::vector<std::pair<double, int>> cpuPlan;  // the computer's presses: song time, step
  Pause pause;
  int lastTick = -1;

  Echo() { pause.init([this] { start(); }); }
  void enter(const Arg&) override {
    start();
    Test::pilot = [this] {
      // the players repeat the chain on the beat; with --sloppy now and then a wrong step
      if (phase != DANCE || (cpu && turn == 1)) return;
      int k = k0 + stepIdx;
      if (A::songTime() >= bt[k].t && stepIdx <= (int)seq.size() && (int)danced.size() == stepIdx) {
        int m = stepIdx < (int)seq.size() ? seq[stepIdx] : (int)(U::random() * 4) & 3;
        if (U::random() < Test::sloppy) m = (m + 1) % 4;
        I::steps.push_back({turn, m, I::now()});
      }
    };
    Test::info = [this] {
      char b[160];
      std::snprintf(b, sizeof b, "song %.1f s, turn %d, chain %d, points %d:%d, longest %d, phase %d", songT, turn, (int)seq.size(), points[0], points[1], longest, (int)phase);
      return std::string(b);
    };
  }
  void start() {
    activePause = &pause;
    stage = setup.stage; players = setup.players; cpu = players == 1; easy = setup.easyEcho;
    const Beats& B = beatsOf(STAGES[stage].song);
    bt.clear();
    // the song repeats; beats too close to the joint are left out, and a turn never spans it
    for (int loop = 0; loop < 40; loop++)
      for (auto& b : B.b) if (b.t > 0.4 && b.t < B.length - 3) bt.push_back({loop * B.length + b.t, loop});
    t = 0; songT = 0; turn = 0; points[0] = points[1] = 0; longest = 0;
    seq.clear(); danced.clear();
    phase = COUNT; msgT = 9; overT = 0; failWho = -1; lastTick = -1;
    pause.open = false; pause.resumeT = 0;
    placeCranes();
    Gfx::fxClear();
    A::ambience("", 0);
    A::playSong(STAGES[stage].song, 0.05f, true);
    Main::setCursor(false);
    int k = 0;
    while (k < (int)bt.size() && bt[k].t < 2.0) k++;
    beginTurn(k);
  }
  double win(int k) const {
    double per = k + 1 < (int)bt.size() ? bt[k + 1].t - bt[k].t : 0.75;
    return std::min(0.22, per * 0.42);
  }
  // a turn: three beats to get ready, then one step per beat
  void beginTurn(int from) {
    int need = (int)seq.size() + 1;
    int k = from;
    // the whole turn must fit in one pass of the song
    while (k + 3 + need < (int)bt.size() && bt[k].loop != bt[k + 3 + need].loop) k++;
    if (k > from) while (k < (int)bt.size() && bt[k].loop == bt[k - 1].loop) k++;
    countFrom = k;
    k0 = k + 3;
    stepIdx = 0;
    danced.clear();
    phase = COUNT;
    cpuPlan.clear();
    if (cpu && turn == 1) {
      // the Old Crane: sure for short chains, a little forgetful for long ones
      for (int j = 0; j < need; j++) {
        int m = j < (int)seq.size() ? seq[j] : (int)(U::random() * 4) & 3;
        float err = j < (int)seq.size() ? 0.015f + 0.03f * std::max(0, (int)seq.size() - 4) : 0;
        if (U::random() < err) m = (m + 1 + (int)(U::random() * 3)) % 4;
        cpuPlan.push_back({bt[k0 + j].t + U::rand(-0.04f, 0.04f), m});
      }
    }
  }
  void say(const std::string& a, const std::string& b) { msg = a; msgSub = b; msgT = 0; }
  void fail(const char* why) {
    int other = 1 - turn;
    points[other]++;
    failWho = turn;
    cranes[turn].stumble();
    A::sfx("oops", 0.8f);
    say(std::string(why), (cpu && other == 1 ? std::string("Old Crane") : UI::playerName(other)) + " gets a feather");
    Gfx::feathers(cranes[other].x, cranes[other].y - 200, 5);
    if (points[other] >= WIN) { phase = OVER; overT = 0; cranes[other].dance(CALL); A::sfx("unison", 0.9f); A::sfx("star", 0.6f); return; }
    seq.clear();
    phase = AFTER;
    // the one who failed starts the next chain, after a short breath
    int k = k0 + stepIdx + 2;
    turn = failWho;
    beginTurn(k);
  }
  void success() {
    seq = danced;
    longest = std::max(longest, (int)seq.size());
    A::sfx("turn", 0.6f);
    Gfx::burst(cranes[turn].headX(), cranes[turn].headY(), PLAYER_COL[turn], 16, 170);
    say("Well danced!", std::to_string(seq.size()) + " steps – now " + (cpu && turn == 0 ? std::string("the Old Crane") : UI::playerName(1 - turn)));
    int k = k0 + (int)danced.size() + 1;
    turn = 1 - turn;
    beginTurn(k);
  }
  void press(int p, int move, double ht) {
    if (phase == OVER) return;
    if (p != turn || phase != DANCE) {
      // the waiting crane may dance along, it does not count
      cranes[p].dance(move);
      stepSound(move, p, 0.6f);
      return;
    }
    int k = k0 + stepIdx;
    if (ht < bt[k].t - win(k)) {
      // too early for the next beat: just a step in between, not counted
      cranes[p].dance(move);
      stepSound(move, p, 0.6f);
      return;
    }
    cranes[p].dance(move);
    stepSound(move, p);
    if (stepIdx < (int)seq.size() && seq[stepIdx] != move) { danced.push_back(move); fail("Wrong step!"); return; }
    danced.push_back(move);
    A::sfx("perfect" + std::to_string(std::min(5, stepIdx % 6)), 0.4f, p ? 0.5f : -0.5f);
    Gfx::burst(slotX(stepIdx), slotY(stepIdx), MOVE_COL[move], 8, 120);
    stepIdx++;
    if (stepIdx == (int)seq.size() + 1) success();
  }
  void input(double) override {
    if (pause.input()) return;
    for (auto& s : I::steps) {
      int p = playerOf(s.dev, players);
      if (cpu && p == 1) continue;
      press(p, s.move, stepTime(s));
    }
  }
  void update(double dt) override {
    t += (float)dt;
    Gfx::sceneryUpdate(stage, (float)dt);
    if (pause.update((float)dt)) return;
    songT = A::songTime();
    for (auto& c : cranes) c.update((float)dt);
    Gfx::fxUpdate((float)dt);
    msgT += (float)dt;
    if (phase == OVER) {
      overT += (float)dt;
      if (overT > 1.0f && overT - (float)dt <= 1.0f) A::stopMusic(3);
      if (overT > 4.0f) finish();
      return;
    }
    // count-in ticks
    for (int i = 0; i < 3; i++) {
      int k = countFrom + i;
      if (k > lastTick && songT >= bt[k].t) { lastTick = k; A::sfx(i == 2 ? "tock" : "tick", 0.55f); }
    }
    if (phase == COUNT && songT >= bt[k0].t - win(k0)) phase = DANCE;
    if (phase == DANCE) {
      if (cpu && turn == 1)
        while (!cpuPlan.empty() && cpuPlan.front().first <= songT && phase == DANCE) {
          int m = cpuPlan.front().second;
          cpuPlan.erase(cpuPlan.begin());
          press(1, m, songT);
        }
      if (phase == DANCE) {
        int k = k0 + stepIdx;
        if (songT > bt[k].t + win(k)) fail("Too late!");
      }
    }
  }
  void finish() {
    Result r;
    r.mode = ECHO; r.stage = stage; r.players = players;
    r.echoPoints[0] = points[0]; r.echoPoints[1] = points[1];
    r.echoChain = longest;
    r.winner = points[0] > points[1] ? 0 : 1;
    result = r;
    Main::setState("results");
  }
  float slotX(int j) const {
    int need = std::max((int)seq.size() + 1, (int)danced.size());
    int perRow = std::min(need, 12);
    int col = j % 12;
    return W / 2 + (col - (perRow - 1) / 2.f) * 62;
  }
  float slotY(int j) const { return 206 + (j / 12) * 66; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, stage, t);
    for (int p = 1; p >= 0; p--) cranes[p].draw(ctx);
    // the points: feathers under the names
    for (int p = 0; p < 2; p++) {
      float x = p ? W - 30 : 30;
      Align al = p ? Align::Right : Align::Left;
      std::string name = cpu && p == 1 ? "Old Crane" : UI::playerName(p);
      Rgb c = PLAYER_COL[p];
      char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", c.r, c.g, c.b);
      UI::text(ctx, name, x, 40, 28, col, al, 800);
      for (int i = 0; i < WIN; i++) {
        float fx = p ? x - 18 - i * 34 : x + 18 + i * 34;
        drawFeather(ctx, fx, 84, i < points[p]);
      }
      if (phase != OVER && turn == p) {
        float a = 0.6f + 0.4f * std::sin(t * 6);
        ctx.save(); ctx.globalAlpha(a);
        UI::text(ctx, "dancing", x, 126, 20, col, al, 800);
        ctx.restore();
      }
    }
    UI::text(ctx, "Echo", W / 2, 42, 30, "#fff8e8", Align::Center, 800);
    UI::text(ctx, "longest chain " + std::to_string(longest), W / 2, 74, 18, "#f4ead8", Align::Center, 700);
    if (phase != OVER) {
      // the slots of this turn: the chain so far (from memory), and one new step
      int need = (int)seq.size() + 1;
      for (int j = 0; j < need; j++) {
        float x = slotX(j), y = slotY(j);
        int k = k0 + j;
        float close = (float)std::max(0.0, 1 - std::fabs(songT - bt[k].t) * 4);
        bool cur = phase == DANCE && j == stepIdx;
        if (j < (int)danced.size()) Gfx::stepIcon(ctx, x, y, 24, danced[j], 1);
        else if (easy && j < (int)seq.size()) Gfx::stepIcon(ctx, x, y, 24, seq[j], 0.45f, true);
        else {
          bool isNew = j == (int)seq.size();
          ctx.fillStyle(isNew ? "rgba(255,224,140,0.22)" : "rgba(20,24,40,0.35)");
          ctx.beginPath(); ctx.arc(x, y, 24, 0, U::TAU); ctx.fill();
          ctx.strokeStyle(isNew ? "rgba(255,224,140,0.9)" : "rgba(255,255,255,0.7)"); ctx.lineWidth(2.5f);
          ctx.stroke();
          UI::text(ctx, isNew ? "+" : std::to_string(j + 1), x, y + 1, isNew ? 28 : 20, isNew ? "#ffe08c" : "#ffffff", Align::Center, 800);
        }
        if (cur || close > 0.01f) {
          Rgb pc = PLAYER_COL[turn];
          ctx.strokeStyle(rgba(pc.r, pc.g, pc.b, cur ? 0.5f + 0.5f * close : close * 0.5f)); ctx.lineWidth(4);
          ctx.beginPath(); ctx.arc(x, y, 30 + 4 * close, 0, U::TAU); ctx.stroke();
        }
      }
      // ready – 3 2 1
      if (phase == COUNT) {
        for (int i = 0; i < 3; i++) {
          int k = countFrom + i;
          double d = songT - bt[k].t;
          if (d >= 0 && d < 0.6) {
            float a = 1 - (float)d / 0.6f;
            ctx.save(); ctx.globalAlpha(a);
            UI::title(ctx, std::to_string(3 - i), cranes[turn].x, 330, 70 + 30 * a);
            ctx.restore();
          }
        }
        std::string who = cpu && turn == 1 ? "The Old Crane" : UI::playerName(turn);
        std::string what = seq.empty() ? "begins with one step" : "repeats " + std::to_string(seq.size()) + (seq.size() == 1 ? " step" : " steps") + " and adds one";
        UI::text(ctx, who + " " + what, W / 2, 140, 24, "#ffffff", Align::Center, 800);
      }
    }
    Gfx::fxDraw(ctx);
    if (msgT < 2.2f && phase != OVER) {
      float a = msgT < 0.2f ? msgT / 0.2f : msgT > 1.6f ? (2.2f - msgT) / 0.6f : 1;
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, msg, W / 2, 360, 56);
      UI::text(ctx, msgSub, W / 2, 404, 24, "#f4ead8", Align::Center, 800);
      ctx.restore();
    }
    if (phase == OVER) {
      int w = points[0] >= WIN ? 0 : 1;
      float a = std::min(1.f, overT / 0.8f);
      ctx.save(); ctx.globalAlpha(a);
      UI::title(ctx, (cpu && w == 1 ? std::string("The Old Crane") : UI::playerName(w)) + " wins the echo", W / 2, 330, 60);
      ctx.restore();
      if (overT > 3) { ctx.fillStyle(rgba(0, 0, 0, std::min(1.f, overT - 3))); ctx.fillRect(0, 0, W, H); }
    }
    pause.draw(ctx);
  }
  static void drawFeather(Canvas& ctx, float x, float y, bool on) {
    ctx.save(); ctx.translate(x, y); ctx.rotate(-0.5f);
    ctx.fillStyle(on ? "rgba(255,246,226,0.98)" : "rgba(255,255,255,0.18)");
    ctx.beginPath(); ctx.ellipse(0, 0, 15, 5.5f, 0, 0, U::TAU); ctx.fill();
    ctx.strokeStyle(on ? "rgba(120,110,100,0.9)" : "rgba(255,255,255,0.45)"); ctx.lineWidth(1.5f);
    ctx.stroke();
    ctx.beginPath(); ctx.moveTo(-19, 0); ctx.lineTo(14, 0); ctx.stroke();
    ctx.restore();
  }
};

/* =====================================================================================================
   results, with the records: best pair score per stage, the duel record, the longest echo chain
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
// best pair scores of a stage: "pair|score|level|feathers|date", the best five
static bool addBest(int stage, const std::string& pair, long long score, int level, int feathers) {
  std::string key = "best" + std::to_string(stage + 1);
  auto v = lines(key);
  struct E { std::string l; long long s; };
  std::vector<E> e;
  for (auto& l : v) { auto f = fields(l); if (f.size() >= 2) e.push_back({l, std::atoll(f[1].c_str())}); }
  bool top = e.empty() || score > e[0].s;
  e.push_back({pair + "|" + std::to_string(score) + "|" + std::to_string(level) + "|" + std::to_string(feathers) + "|" + today(), score});
  std::stable_sort(e.begin(), e.end(), [](const E& a, const E& b) { return a.s > b.s; });
  std::ostringstream o;
  for (size_t i = 0; i < e.size() && i < 5; i++) o << e[i].l << '\n';
  Store::set(key, o.str());
  return top;
}
static void addDuel(int winner) {
  // "name1|name2|wins1|wins2" per pair of names
  std::string a = UI::playerName(0), b = UI::playerName(1);
  auto v = lines("duels");
  bool found = false;
  for (auto& l : v) {
    auto f = fields(l);
    if (f.size() < 4) continue;
    if (f[0] == a && f[1] == b) { int w0 = std::atoi(f[2].c_str()) + (winner == 0), w1 = std::atoi(f[3].c_str()) + (winner == 1); l = a + "|" + b + "|" + std::to_string(w0) + "|" + std::to_string(w1); found = true; }
    else if (f[0] == b && f[1] == a) { int w0 = std::atoi(f[2].c_str()) + (winner == 1), w1 = std::atoi(f[3].c_str()) + (winner == 0); l = b + "|" + a + "|" + std::to_string(w0) + "|" + std::to_string(w1); found = true; }
  }
  if (!found) v.insert(v.begin(), a + "|" + b + "|" + std::to_string(winner == 0) + "|" + std::to_string(winner == 1));
  std::ostringstream o;
  for (size_t i = 0; i < v.size() && i < 8; i++) o << v[i] << '\n';
  Store::set("duels", o.str());
}
static bool addEcho(int chain) {
  int best = (int)Store::getNum("echoBest", 0);
  if (chain > best) { Store::set("echoBest", (double)chain); Store::set("echoBestBy", UI::pairName() + "|" + today()); return true; }
  return false;
}

struct Results : State {
  float t = 0;
  UI::Menu menu;
  bool cpu = false;
  Results() {
    menu.items = {{[] { return std::string("DANCE AGAIN"); }, [] { Main::setState(setup.mode == ECHO ? "echo" : "dance"); }, nullptr, nullptr},
                  {[] { return std::string("ANOTHER STAGE"); }, [] { Main::setState("setup"); }, nullptr, nullptr},
                  {[] { return std::string("MAIN MENU"); }, [] { Main::setState("title"); }, nullptr, nullptr}};
    menu.y = 552; menu.w = 380; menu.h = 44; menu.gap = 4;
  }
  void enter(const Arg&) override {
    t = 0; menu.sel = 0;
    Main::setCursor(true);
    cpu = result.players == 1;
    if (result.mode == DUET && !cpu) result.newBest = addBest(result.stage, UI::pairName(), result.total, result.level, result.feathers);
    else if (result.mode == DUET) result.newBest = addBest(result.stage, UI::playerName(0) + " & Old Crane", result.total, result.level, result.feathers);
    else if (result.mode == DUEL) addDuel(result.winner);
    else result.newBest = addEcho(result.echoChain);
    A::playSong("title", 2.0f, true);
    A::sfx("harmony", 0.5f);
    placeCranes();
    cranes[0].x = 170; cranes[1].x = 1110;
    if (result.mode == DUET) { cranes[0].dance(BOW); cranes[1].dance(BOW); }
    else if (result.winner >= 0) cranes[result.winner].dance(CALL);
    for (int i = 0; i < result.feathers; i++) Main::later(0.7f + i * 0.45f, [] { A::sfx("star", 0.55f); });
  }
  void input(double) override { if (t > 0.6f) UI::menuInput(menu); }
  void update(double dt) override {
    t += (float)dt;
    Gfx::sceneryUpdate(result.stage, (float)dt);
    for (auto& c : cranes) c.update((float)dt);
    Gfx::fxUpdate((float)dt);
  }
  void row(Canvas& ctx, const std::string& k, const std::string& v0, const std::string& v1, float y, bool two) {
    UI::text(ctx, k, W / 2, y, 22, "#f4ead8", Align::Center, 700);
    UI::text(ctx, v0, W / 2 - 170, y, 26, "#ffffff", Align::Right, 800);
    if (two) UI::text(ctx, v1, W / 2 + 170, y, 26, "#ffffff", Align::Left, 800);
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, result.stage, t + 40);
    for (int p = 1; p >= 0; p--) cranes[p].draw(ctx, 0.9f);
    float a = std::min(1.f, t / 0.6f);
    ctx.save(); ctx.globalAlpha(a);
    UI::panel(ctx, W / 2 - 330, 36, 660, 662, 0.58f);
    const Result& r = result;
    std::string head = r.mode == DUET ? "Your duet" : r.mode == DUEL ? "The dance-off" : "The echo";
    UI::title(ctx, head, W / 2, 92, 58);
    UI::text(ctx, std::string(STAGES[r.stage].name) + (r.mode == ECHO ? "" : std::string(" · ") + LEVEL_NAME[r.level]), W / 2, 136, 22, "#f4ead8", Align::Center, 700);
    // the names over the two columns
    bool two = r.mode != DUET || r.players == 2 || cpu;
    std::string n1 = cpu ? "Old Crane" : UI::playerName(1);
    auto nameAt = [&](int p, float x, Align al) {
      Rgb c = PLAYER_COL[p]; char col[32]; std::snprintf(col, sizeof col, "#%02x%02x%02x", c.r, c.g, c.b);
      UI::text(ctx, p == 1 ? n1 : UI::playerName(0), x, 184, 28, col, al, 800);
    };
    if (r.mode != ECHO) {
      nameAt(0, W / 2 - 170, Align::Right);
      if (two) nameAt(1, W / 2 + 170, Align::Left);
      row(ctx, "perfect", std::to_string(r.perfect[0]), std::to_string(r.perfect[1]), 232, two);
      row(ctx, "good", std::to_string(r.good[0]), std::to_string(r.good[1]), 270, two);
      row(ctx, "missed", std::to_string(r.miss[0]), std::to_string(r.miss[1]), 308, two);
      auto pct = [&](int p) { int n = r.notes[p]; return n ? std::to_string((int)std::lround(100.0 * (r.perfect[p] + 0.5 * r.good[p]) / n)) + " %" : std::string("-"); };
      row(ctx, "accuracy", pct(0), pct(1), 346, two);
      if (r.mode == DUET) {
        UI::text(ctx, "together", W / 2, 396, 22, "#f4ead8", Align::Center, 700);
        UI::text(ctx, U::fmt((double)r.total), W / 2, 434, 48, "#ffffff", Align::Center, 800);
        // feathers 0-3
        for (int i = 0; i < 3; i++) {
          float on = i < r.feathers ? U::clamp((t - 0.7f - i * 0.45f) * 4, 0, 1) : 0;
          ctx.save(); ctx.translate(W / 2 + (i - 1) * 60, 484); ctx.rotate(-0.5f);
          float s = 1 + 0.4f * on * std::max(0.f, 1 - (t - 0.7f - i * 0.45f) * 2);
          ctx.scale(s, s);
          ctx.fillStyle(on > 0 ? rgba(255, 244, 220, on) : rgba(255, 255, 255, 0.16f));
          ctx.beginPath(); ctx.ellipse(0, 0, 24, 8, 0, 0, U::TAU); ctx.fill();
          ctx.strokeStyle(on > 0 ? "rgba(130,110,90,0.9)" : "rgba(255,255,255,0.4)"); ctx.lineWidth(2);
          ctx.stroke(); ctx.beginPath(); ctx.moveTo(-30, 0); ctx.lineTo(22, 0); ctx.stroke();
          ctx.restore();
        }
        std::string note = r.newBest ? "A new best for this stage!" : r.unisons ? std::to_string(r.unisons) + (r.unisons == 1 ? " unison call" : " unison calls") : "";
        if (!note.empty()) UI::text(ctx, note, W / 2, 522, 20, "#ffe08c", Align::Center, 800);
      } else {
        row(ctx, "points", U::fmt((double)r.score[0]), U::fmt((double)r.score[1]), 396, true);
        std::string w = r.winner < 0 ? "A draw – dance it again!" : UI::playerName(r.winner) + " wins the dance-off";
        UI::title(ctx, w, W / 2, 470, 44, "#ffe4ec");
      }
    } else {
      nameAt(0, W / 2 - 170, Align::Right);
      nameAt(1, W / 2 + 170, Align::Left);
      row(ctx, "feathers", std::to_string(r.echoPoints[0]), std::to_string(r.echoPoints[1]), 240, true);
      UI::text(ctx, "longest chain", W / 2, 300, 22, "#f4ead8", Align::Center, 700);
      UI::text(ctx, std::to_string(r.echoChain) + " steps", W / 2, 340, 44, "#ffffff", Align::Center, 800);
      std::string w = (cpu && r.winner == 1 ? std::string("The Old Crane") : UI::playerName(r.winner)) + " wins";
      UI::title(ctx, w, W / 2, 420, 48, "#ffe4ec");
      if (r.newBest) UI::text(ctx, "The longest chain ever danced here!", W / 2, 474, 20, "#ffe08c", Align::Center, 800);
    }
    UI::menuDraw(ctx, menu, t);
    ctx.restore();
  }
};

void initPlay() {
  registerState("dance", new Dance());
  registerState("echo", new Echo());
  registerState("results", new Results());
}
}  // namespace CD
