// PAPER CRANES: folding puzzles. The goal is the top view of a sheet folded a few times along the lines of a quarter
// grid; the players fold their own sheet until it looks the same. Alone, taking turns on one sheet, or as a race.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "paths.h"
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;
using namespace Fold;

namespace PC {
/* ---------- the puzzles ---------- */
struct PuzzleDef { int par = 0; std::vector<Move> sol; Sheet goal; TopView view; };
static std::vector<PuzzleDef> puzzles;
static const char* GROUP[4] = {"Plum", "Bamboo", "Pine", "Crane"};
static void loadPuzzles() {
  puzzles.clear();
  std::ifstream f(osPath(dataDir + "/puzzles.txt"));
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::istringstream in(line);
    PuzzleDef p;
    in >> p.par;
    std::string m;
    while (in >> m) { Move mv; if (std::sscanf(m.c_str(), "%d,%d,%d", &mv.orient, &mv.k, &mv.sign) == 3) p.sol.push_back(mv); }
    p.goal = Sheet::square();
    for (auto& mv : p.sol) p.goal.fold(gridLine(mv.orient, mv.k), mv.sign);
    p.view = topView(p.goal);
    puzzles.push_back(p);
  }
}
static int best(int i) { return (int)Store::getNum("pz" + std::to_string(i), 0); }  // 0 open, 1 solved, 2 at par

// draws a sheet centred in a box (the shape's own middle in the middle of the box)
static void sheetInBox(Canvas& ctx, const Sheet& s, int paper, float cx, float cy, float unit, float alpha = 1) {
  V2 lo, hi;
  s.bounds(lo, hi);
  float ox = cx - (float)(lo.x + hi.x) / 2 * unit, oy = cy - (float)(lo.y + hi.y) / 2 * unit;
  Gfx::sheet(ctx, s, paper, ox, oy, unit, alpha, true);
}

/* ---------- choosing a puzzle ---------- */
struct PuzzleList : State {
  float t = 0;
  int sel = 0;
  void enter(const Arg&) override {
    t = 0; Main::setCursor(true);
    if (puzzles.empty()) loadPuzzles();
    sel = std::min((int)puzzles.size() - 1, std::max(0, setup.puzzle));
    if (A::song() != "puzzle") A::playSong("puzzle", 1.2f, true);
  }
  void tileRect(int i, float& x, float& y) const { x = 196 + (i % 12) * 84.f; y = 168 + (i / 12) * 112.f; }
  void input(double) override {
    if (I::hit("back")) { A::sfx("back"); Main::setState("setup"); return; }
    int n = (int)puzzles.size();
    if (!n) return;
    int s = sel;
    if (I::hit("left")) s = (s + n - 1) % n;
    if (I::hit("right")) s = (s + 1) % n;
    if (I::hit("up")) s = (s - 12 + n) % n;
    if (I::hit("down")) s = (s + 12) % n;
    int hi = -1;
    for (int i = 0; i < n; i++) { float x, y; tileRect(i, x, y); if (UI::inRect(I::mouse.x, I::mouse.y, x, y, 76, 76)) hi = i; }
    if (I::mouse.moved && hi >= 0) s = hi;
    if (s != sel) { sel = s; A::sfx("move", 0.7f); }
    if (I::hit("confirm") || (I::mouse.clicked && hi >= 0)) { A::sfx("ok"); setup.puzzle = sel; Main::setState("puzzle"); }
  }
  void update(double dt) override { t += (float)dt; }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "tatami", t, 0.45f);
    UI::title(ctx, "Choose a puzzle", W / 2, 70, 58);
    static const char* MODE[3] = {"alone", "taking turns", "race"};
    UI::text(ctx, std::string(MODE[setup.players == 1 ? 0 : setup.versus ? 2 : 1]) + "  ·  the number is the par: the fewest folds that solve it", W / 2, 124, 18, "#f0e6d4", Align::Center, 700);
    for (int g = 0; g < 4; g++) {
      float y = 168 + g * 112.f + 38;
      UI::text(ctx, GROUP[g], 176, y - 8, 24, "#ffe0a8", Align::Right, 800);
      UI::text(ctx, std::to_string(g + 2) + " folds", 176, y + 18, 15, "#e0d4c0", Align::Right, 700);
    }
    for (int i = 0; i < (int)puzzles.size(); i++) {
      float x, y; tileRect(i, x, y);
      bool s = i == sel;
      int b = best(i);
      ctx.fillStyle(s ? rgba(255, 236, 200, 0.5f) : b ? rgba(40, 32, 22, 0.6f) : rgba(40, 32, 22, 0.42f));
      ctx.beginPath(); ctx.roundRect(x, y, 76, 76, 10); ctx.fill();
      ctx.strokeStyle(s ? "#ffffff" : b == 2 ? "rgba(255,214,120,0.9)" : "rgba(255,255,255,0.3)"); ctx.lineWidth(s ? 3 : 2); ctx.stroke();
      sheetInBox(ctx, puzzles[i].goal, setup.paper, x + 38, y + 38, 58);
      UI::text(ctx, std::to_string(i + 1), x + 9, y + 12, 13, "#ffffff", Align::Left, 800);
      if (b) {
        for (int k = 0; k < (b == 2 ? 3 : 1); k++) Gfx::paperCrane(ctx, x + 60 - k * 12, y + 64, 14, 1, 0.1f);
      }
    }
    if (!puzzles.empty()) {
      int g = sel / 12;
      UI::text(ctx, std::string(GROUP[std::min(3, g)]) + " " + std::to_string(sel % 12 + 1) + "  ·  par " + std::to_string(puzzles[sel].par) +
                        (best(sel) == 2 ? "  ·  solved at par" : best(sel) ? "  ·  solved" : ""), W / 2, 642, 22, "#ffffff", Align::Center, 800);
    }
    UI::text(ctx, "arrows or mouse: choose · Enter or click: fold · Esc: back", W / 2, 684, 16, "#e6dccb", Align::Center, 600);
  }
};

/* ---------- one board: a sheet, a fingertip, the history ---------- */
struct Board {
  Sheet sheet;
  std::vector<Sheet> history;
  int folds = 0;
  float cx = 620, cy = 380, unit = 300;   // the middle of the board on the screen
  double vx = 0, vy = 0;                  // the point of the sheet shown there (follows the folded shape)
  float ox() const { return cx - (float)vx * unit; }
  float oy() const { return cy - (float)vy * unit; }
  float fx = 620, fy = 380;               // fingertip
  int orient = 0;
  bool hover = false; Line line; int sign = 1; int k = 0;
  // the fold being animated
  bool anim = false; float at = 0; Sheet before, after; Line aline; int movedFrom = 0;
  bool solved = false; float solvedT = 0;
  int hintMove = -1; float hintT = 0; bool hintUndo = false;
  V2 toSheet(float x, float y) const { return {(x - ox()) / unit, (y - oy()) / unit}; }
  void reset() { vx = vy = 0; sheet = Sheet::square(); history.clear(); folds = 0; anim = false; solved = false; hintMove = -1; hintT = 0; }
  void pick() {
    V2 q = toSheet(fx, fy);
    double v = orient == 0 ? q.x : orient == 1 ? q.y : orient == 2 ? q.x + q.y : q.x - q.y;
    k = (int)std::lround(v * 4);
    line = gridLine(orient, k);
    hover = sheet.crosses(line);
    sign = line.side(q) >= 0 ? 1 : -1;
  }
  bool fold() {
    if (anim || solved || !hover) return false;
    Sheet s = sheet;
    if (!s.fold(line, sign)) return false;
    before = sheet; after = s; aline = line; movedFrom = before.topZ();
    history.push_back(sheet);
    sheet = s; folds++;
    anim = true; at = 0; hintMove = -1;
    A::sfx("fold", 0.8f, 0, U::rand(0.92f, 1.08f));
    return true;
  }
  bool undo() {
    if (anim || solved || history.empty()) return false;
    sheet = history.back(); history.pop_back(); folds--;
    A::sfx("unfold", 0.7f);
    hintMove = -1;
    return true;
  }
  void update(float dt) {
    if (anim) { at += dt / 0.42f; if (at >= 1) { anim = false; A::sfx("crease", 0.6f); } }
    if (hintT > 0) hintT -= dt;
    if (solved) solvedT += dt;
    if (!anim && !solved) pick();
    // the view follows the middle of the folded shape
    V2 lo, hi; sheet.bounds(lo, hi);
    double tx = (lo.x + hi.x) / 2, ty = (lo.y + hi.y) / 2, k = std::min(1.f, dt * 2.5f);
    double ovx = vx, ovy = vy;
    vx += (tx - vx) * k; vy += (ty - vy) * k;
    // the fingertip moves with the paper
    fx -= (float)(vx - ovx) * unit; fy -= (float)(vy - ovy) * unit;
  }
  void draw(Canvas& ctx, int paper, float t, int player, bool active, bool showFinger) {
    // the quarter grid around the sheet, faint
    V2 lo, hi;
    sheet.bounds(lo, hi);
    ctx.fillStyle(rgba(255, 248, 230, 0.22f));
    for (int gy = -10; gy <= 10; gy++)
      for (int gx = -10; gx <= 10; gx++) {
        float x = ox() + gx * unit / 4, y = oy() + gy * unit / 4;
        if (std::fabs(x - cx) > unit * 0.9f || std::fabs(y - cy) > unit * 0.75f) continue;
        ctx.beginPath(); ctx.arc(x, y, 1.6, 0, U::TAU); ctx.fill();
      }
    if (anim) drawAnim(ctx, paper);
    else Gfx::sheet(ctx, sheet, paper, ox(), oy(), unit);
    if (solved) {
      float a = std::max(0.f, 1 - solvedT / 1.2f);
      ctx.save(); ctx.comp(Comp::Lighter);
      Gfx::glow(ctx, ox() + (float)(lo.x + hi.x) / 2 * unit, oy() + (float)(lo.y + hi.y) / 2 * unit, unit * 0.9f, Rgb(255, 220, 150), 0.5f * a);
      ctx.restore();
    }
    // the hint
    if (hintT > 0 && !anim && !solved) {
      float a = std::min(1.f, hintT);
      if (hintUndo) UI::text(ctx, "take the last fold back (Q / X)", cx, cy - unit * 0.72f, 20, "#ffe08c", Align::Center, 800);
      else if (hintMove >= 0) drawLine(ctx, gridLine(puzzles[setup.puzzle].sol[hintMove].orient, puzzles[setup.puzzle].sol[hintMove].k), puzzles[setup.puzzle].sol[hintMove].sign, rgba(255, 214, 90, a), true);
    }
    // the chosen crease
    if (!anim && !solved && hover && active && showFinger) drawLine(ctx, line, sign, rgba(255, 255, 255, 0.9f), false);
    if (showFinger) {
      UI::finger(ctx, fx, fy, player, false, active ? 1.f : 0.35f);
      // the direction of the crease, next to the fingertip
      ctx.save(); ctx.translate(fx + 22, fy - 22);
      ctx.strokeStyle(rgba(40, 28, 18, 0.8f)); ctx.lineWidth(5); ctx.lineCap(BL_STROKE_CAP_ROUND);
      float ang = orient == 0 ? U::PI / 2 : orient == 1 ? 0 : orient == 2 ? -U::PI / 4 : U::PI / 4;
      float dx = std::cos(ang) * 9, dy = std::sin(ang) * 9;
      ctx.beginPath(); ctx.moveTo(-dx, -dy); ctx.lineTo(dx, dy); ctx.stroke();
      Rgb c = UI::playerColour(player);
      ctx.strokeStyle(rgba(c.r, c.g, c.b, active ? 1.f : 0.4f)); ctx.lineWidth(2.5); ctx.stroke();
      ctx.restore();
    }
  }
  // a crease across the sheet, dashed, with an arrow from the folding part over the line
  void drawLine(Canvas& ctx, const Line& l, int sg, BLRgba32 c, bool thick) {
    // the part of the line over the sheet
    double tmin = 1e9, tmax = -1e9;
    for (auto& f : sheet.f)
      for (auto& p : f.cur) {
        double s = dot(p - l.p, l.d);
        tmin = std::min(tmin, s); tmax = std::max(tmax, s);
      }
    if (tmax < tmin) return;
    tmin -= 0.06; tmax += 0.06;
    V2 a = l.p + l.d * tmin, b = l.p + l.d * tmax;
    // shade the part that will fold
    ctx.save();
    for (auto& f : sheet.f) {
      auto part = clip(f.cur, l, sg);
      if (part.size() < 3) continue;
      ctx.beginPath();
      for (size_t i = 0; i < part.size(); i++) { float x = ox() + (float)part[i].x * unit, y = oy() + (float)part[i].y * unit; if (!i) ctx.moveTo(x, y); else ctx.lineTo(x, y); }
      ctx.closePath();
      ctx.fillStyle(rgba(255, 236, 170, thick ? 0.16f : 0.2f)); ctx.fill();
    }
    ctx.lineDash({10, 8});
    ctx.strokeStyle(rgba(30, 20, 12, 0.6f)); ctx.lineWidth(thick ? 6 : 4.5);
    ctx.beginPath(); ctx.moveTo(ox() + a.x * unit, oy() + a.y * unit); ctx.lineTo(ox() + b.x * unit, oy() + b.y * unit); ctx.stroke();
    ctx.strokeStyle(c); ctx.lineWidth(thick ? 3.5 : 2.5); ctx.stroke();
    ctx.lineDash({});
    // arrow: from the folding side across the line
    V2 m = lerp(a, b, 0.5), nrm{-l.d.y, l.d.x};  // side() > 0 is along -nrm? side = cross(d, q-p): q = p + nrm gives cross(d, nrm) = d.x*nrm.y - d.y*nrm.x = d.x^2 + d.y^2 > 0
    V2 from = m + nrm * (0.16 * sg), to = m - nrm * (0.16 * sg);
    float x0 = ox() + (float)from.x * unit, y0 = oy() + (float)from.y * unit, x1 = ox() + (float)to.x * unit, y1 = oy() + (float)to.y * unit;
    float mx = (x0 + x1) / 2 + (float)l.d.x * 26, my = (y0 + y1) / 2 + (float)l.d.y * 26;
    ctx.strokeStyle(rgba(30, 20, 12, 0.6f)); ctx.lineWidth(6); ctx.lineCap(BL_STROKE_CAP_ROUND);
    ctx.beginPath(); ctx.moveTo(x0, y0); ctx.quadraticCurveTo(mx, my, x1, y1); ctx.stroke();
    ctx.strokeStyle(c); ctx.lineWidth(3); ctx.stroke();
    float ang = std::atan2(y1 - my, x1 - mx);
    ctx.fillStyle(c); ctx.beginPath();
    ctx.moveTo(x1 + std::cos(ang) * 9, y1 + std::sin(ang) * 9);
    ctx.lineTo(x1 + std::cos(ang + 2.4) * 10, y1 + std::sin(ang + 2.4) * 10);
    ctx.lineTo(x1 + std::cos(ang - 2.4) * 10, y1 + std::sin(ang - 2.4) * 10);
    ctx.closePath(); ctx.fill();
    ctx.restore();
  }
  void drawAnim(Canvas& ctx, int paper) {
    float u = at * at * (3 - 2 * at);
    double s = 1 - 2 * u;  // 1: the flap where it was, -1: folded over
    // what stays: everything of `after` up to the old top layer; what lifts off: everything above it
    Sheet stay;
    std::vector<const Facet*> moved;
    for (auto& f : after.f) { if (f.z > movedFrom) moved.push_back(&f); else stay.f.push_back(f); }
    Gfx::sheet(ctx, stay, paper, ox(), oy(), unit, 1, true);
    ctx.save();
    // squash perpendicular to the crease by -s: T(q) = foot + (q - foot) * (-s)
    const Line& l = aline;
    Aff T;
    {
      // n = (-d.y, d.x); T = I + (k - 1) n n^T, about the line through l.p
      double nx = -l.d.y, ny = l.d.x, kk = -s;
      T.a = 1 + (kk - 1) * nx * nx; T.b = (kk - 1) * nx * ny; T.c = (kk - 1) * nx * ny; T.d = 1 + (kk - 1) * ny * ny;
      V2 q = T(l.p); T.e = l.p.x - q.x; T.f = l.p.y - q.y;
    }
    std::vector<const Facet*> order = moved;
    if (s > 0) std::reverse(order.begin(), order.end());
    // a soft shadow under the flap
    for (auto* f : order) {
      Facet g = *f;
      for (auto& p : g.cur) p = T(p);
      g.map = g.map.then(T);
      g.shade = (float)(0.12 * (1 - std::fabs(s)));
      Gfx::facet(ctx, g, paper, ox(), oy(), unit);
    }
    ctx.restore();
  }
};

/* ---------- the puzzle ---------- */
struct PuzzlePlay : State {
  float t = 0;
  Board b[2];
  int players = 1, turn = 0;
  bool race = false;
  enum { PLAY, DONE } mode = PLAY;
  float mt = 0;
  int winner = -1, doneSel = 0, gained = 0;
  bool firstTime = false;
  UI::Pause pause;
  float msgT = 0; std::string msg;
  void enter(const Arg&) override {
    if (puzzles.empty()) loadPuzzles();
    setup.puzzle = std::min((int)puzzles.size() - 1, std::max(0, setup.puzzle));
    players = setup.players; race = players == 2 && setup.versus; turn = 0;
    t = 0; mt = 0; mode = PLAY; winner = -1; doneSel = 0; gained = 0;
    for (auto& x : b) x.reset();
    if (race) {
      b[0].cx = 330; b[0].cy = 404; b[0].unit = 220;
      b[1].cx = 950; b[1].cy = 404; b[1].unit = 220;
    } else { b[0].cx = 640; b[0].cy = 356; b[0].unit = 290; }
    for (auto& x : b) { x.fx = x.cx + x.unit * 0.25f; x.fy = x.cy + x.unit * 0.1f; x.vx = x.vy = 0; }
    pause = UI::Pause(); pause.game = PUZZLE;
    inGame = true; pausedFlag = false;
    Main::setCursor(false);
    if (A::song() != "puzzle") A::playSong("puzzle", 1.2f, true);
    Gfx::fxClear();
    msg.clear(); msgT = 0;
    Test::info = [this] { char s[96]; std::snprintf(s, sizeof s, "puzzle %d, folds %d/%d, solved %d", setup.puzzle + 1, b[0].folds, b[1].folds, (int)b[0].solved); return std::string(s); };
  }
  void say(const std::string& s) { msg = s; msgT = 2.2f; }
  const PuzzleDef& P() const { return puzzles[setup.puzzle]; }
  int boardOf(int p) const { return race ? p : 0; }
  void input(double) override {
    if (mode == DONE) { doneInput(); return; }
    if (pausedFlag) {
      int r = pause.input();
      if (r == 1) pausedFlag = false;
      if (r == 3) { pausedFlag = false; inGame = false; Main::setState("puzzles"); }
      return;
    }
    if (anyStart()) { pausedFlag = true; pause.sel = 0; pause.help = false; A::sfx("back"); return; }
  }
  void moveFinger(Board& x, const Ctrl& c, float dt) {
    if (c.mouse && I::mouse.moved) { x.fx = c.mx; x.fy = c.my; }
    x.fx += c.ax * 430 * dt; x.fy += c.ay * 430 * dt;
    float r = x.unit * 1.45f;
    x.fx = U::clamp(x.fx, std::max(20.f, x.cx - r), std::min(W - 20, x.cx + r));
    x.fy = U::clamp(x.fy, std::max(20.f, x.cy - r), std::min(H - 20, x.cy + r));
  }
  void hint(Board& x) {
    // where on the way of the stored solution is the sheet? (the top view after each first part of it)
    const PuzzleDef& p = P();
    TopView now = topView(x.sheet);
    Sheet s = Sheet::square();
    for (int m = 0; m <= (int)p.sol.size(); m++) {
      if (m > 0) s.fold(gridLine(p.sol[m - 1].orient, p.sol[m - 1].k), p.sol[m - 1].sign);
      if (topView(s).diff(now) == 0 && m < (int)p.sol.size()) { x.hintMove = m; x.hintUndo = false; x.hintT = 3.5f; A::sfx("chime", 0.5f); return; }
    }
    x.hintUndo = x.folds > 0; x.hintMove = -1; x.hintT = 3; A::sfx("chime", 0.5f);
  }
  void autoMove(Board& x) {
    // test mode: follow the stored solution
    if (x.anim || x.solved) return;
    const PuzzleDef& p = P();
    if (x.folds >= (int)p.sol.size()) return;
    const Move& m = p.sol[x.folds];
    x.orient = m.orient;
    Line l = gridLine(m.orient, m.k);
    V2 nrm{-l.d.y, l.d.x};
    // put the fingertip just beside the middle of the crease on the folding side
    double tmin = 1e9, tmax = -1e9;
    for (auto& f : x.sheet.f) for (auto& q : f.cur) { double s = dot(q - l.p, l.d); tmin = std::min(tmin, s); tmax = std::max(tmax, s); }
    V2 at = l.p + l.d * ((tmin + tmax) / 2) + nrm * (0.06 * m.sign);
    float tx = x.ox() + (float)at.x * x.unit, ty = x.oy() + (float)at.y * x.unit;
    x.fx += (tx - x.fx) * 0.25f; x.fy += (ty - x.fy) * 0.25f;
    if (std::hypot(tx - x.fx, ty - x.fy) < 2) { x.pick(); x.fold(); }
  }
  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt; mt += dt;
    if (msgT > 0) msgT -= dt;
    Gfx::fxUpdate(dt, 0);
    if (pausedFlag) return;
    for (int i = 0; i < (race ? 2 : 1); i++) b[i].update(dt);
    if (mode != PLAY) return;
    for (int p = 0; p < players; p++) {
      Board& x = b[boardOf(p)];
      if (!race && players == 2 && p != turn) continue;
      if (Test::autoplay) { autoMove(x); continue; }
      Ctrl c = readCtrl(p, players);
      moveFinger(x, c, dt);
      if (c.altHit) { x.orient = (x.orient + 1) % 4; A::sfx("tick", 0.6f); }
      if (c.actHit) {
        if (x.fold()) { if (!race && players == 2) turn = 1 - turn; }
        else if (!x.anim) A::sfx("bump", 0.4f);
      }
      if (c.undoHit) { if (x.undo() && !race && players == 2) turn = 1 - turn; }
      if (c.hintHit) hint(x);
    }
    if (!race && players == 2) {
      // the one whose turn it is takes over the fingertip where the other left it
    }
    // solved?
    for (int i = 0; i < (race ? 2 : 1); i++) {
      Board& x = b[i];
      if (x.solved || x.anim) continue;
      if (topView(x.sheet).diff(P().view) <= 2) {
        x.solved = true; x.solvedT = 0;
        A::sfx("solved", 0.9f);
        V2 lo, hi; x.sheet.bounds(lo, hi);
        Gfx::burst(x.ox() + (float)(lo.x + hi.x) / 2 * x.unit, x.oy() + (float)(lo.y + hi.y) / 2 * x.unit, Rgb(255, 214, 140), 40, 220);
        if (winner < 0) { winner = i; finish(); }
      }
    }
  }
  void finish() {
    mode = DONE; mt = 0; doneSel = 0;
    int folds = b[winner].folds;
    bool atPar = folds <= P().par;
    int was = best(setup.puzzle);
    firstTime = was == 0;
    if (race) {
      gained = 3;  // 2 for the winner's crane, 1 for the other's
      Store::set("raceWins" + std::to_string(winner), Store::getNum("raceWins" + std::to_string(winner), 0) + 1);
    } else gained = firstTime ? (atPar ? 3 : 1) : (atPar && was < 2 ? 2 : 1);
    int nb = std::max(was, atPar ? 2 : 1);
    Store::set("pz" + std::to_string(setup.puzzle), (double)nb);
    Store::set("earned", Store::getNum("earned", 0) + gained);
    A::sfx("chime", 0.7f);
  }
  void doneInput() {
    if (mt < 1.4f) return;
    int c = UI::choice(doneSel, 3, W / 2 - 420, 612, 270, 54, 15, true);
    if (Test::autoplay && mt > 4) c = 2;
    if (c < 0) return;
    inGame = false;
    if (c == 0) { setup.puzzle = (setup.puzzle + 1) % (int)puzzles.size(); reward(gained, "puzzle"); }
    else if (c == 1) reward(gained, "puzzles");
    else reward(gained, "title");
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "tatami", t, 0.08f);
    const PuzzleDef& p = P();
    int paper = setup.paper;
    // the goal
    float gx = race ? W / 2 : 1062, gy = race ? 116 : 250, gs = race ? 80 : 170;
    UI::panel(ctx, gx - (race ? 100 : 150), gy - (race ? 92 : 170), race ? 200 : 300, race ? 190 : 400, 0.55f);
    UI::text(ctx, std::string(GROUP[std::min(3, setup.puzzle / 12)]) + " " + std::to_string(setup.puzzle % 12 + 1), gx, gy - (race ? 74 : 146), race ? 18 : 24, "#ffe0a8", Align::Center, 800);
    sheetInBox(ctx, p.goal, paper, gx, gy + (race ? 4 : -10), gs);
    UI::text(ctx, "par " + std::to_string(p.par), gx, gy + (race ? 78 : 120), race ? 17 : 22, "#ffffff", Align::Center, 800);
    if (!race) {
      UI::text(ctx, "folds  " + std::to_string(b[0].folds), gx, gy + 160, 26, b[0].folds > p.par ? "#ffb4a0" : "#ffffff", Align::Center, 800);
      if (players == 2) {
        std::string who = UI::playerName(turn) + " folds";
        UI::text(ctx, who, gx, gy + 196, 18, Gfx::hex(UI::playerColour(turn)).c_str(), Align::Center, 800);
      }
      UI::text(ctx, "E: turn the crease · Q: back · H: hint", 140 + 20, 690, 15, "#f0e6d4", Align::Left, 700);
    } else {
      for (int i = 0; i < 2; i++) {
        UI::text(ctx, UI::playerName(i) + "  ·  " + std::to_string(b[i].folds) + (b[i].folds == 1 ? " fold" : " folds"), b[i].cx, 112, 22, Gfx::hex(UI::playerColour(i)).c_str(), Align::Center, 800);
      }
    }
    for (int i = 0; i < (race ? 2 : 1); i++) {
      int player = race ? i : (players == 2 ? turn : 0);
      b[i].draw(ctx, paper, t, player, true, mode == PLAY);
    }
    Gfx::fxDraw(ctx);
    if (msgT > 0 && !msg.empty()) UI::text(ctx, msg, W / 2, 660, 22, "#ffffff", Align::Center, 800);
    if (mode == DONE) drawDone(ctx);
    if (pausedFlag) pause.draw(ctx, t, "FOLD ON");
  }
  void drawDone(Canvas& ctx) {
    float a = std::min(1.f, mt / 0.8f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle(rgba(18, 14, 10, 0.5f)); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 440, 150, 880, 530, 0.7f);
    const PuzzleDef& p = P();
    int folds = b[winner].folds;
    if (race) UI::title(ctx, UI::playerName(winner) + " was first!", W / 2, 206, 54);
    else UI::title(ctx, folds <= p.par ? "Solved at par!" : "Solved!", W / 2, 206, 58);
    UI::text(ctx, std::to_string(folds) + (folds == 1 ? " fold" : " folds") + "  ·  par " + std::to_string(p.par), W / 2, 266, 24, "#ffffff", Align::Center, 800);
    // the cranes that go onto the string fly up
    for (int i = 0; i < gained; i++) {
      float k = U::clamp((mt - 0.5f - i * 0.25f) / 1.2f, 0, 1);
      float x = W / 2 + (i - (gained - 1) / 2.f) * 110, y = 420 - k * 40;
      Gfx::paperCrane(ctx, x, y, 90, i == 0 ? setup.paper : (setup.paper + i * 3) % Senbazuru::unlocked(), t * 0.9f + i * 0.3f, 1, 0, k);
    }
    UI::text(ctx, "+" + std::to_string(gained) + (gained == 1 ? " crane" : " cranes") + " for the string", W / 2, 500, 24, "#ffe08c", Align::Center, 800);
    if (!race && !firstTime) UI::text(ctx, "solved before – a crane for practising", W / 2, 536, 16, "#e6dccb", Align::Center, 700);
    ctx.restore();
    if (mt > 1.4f) UI::choiceDraw(ctx, doneSel, {"NEXT PUZZLE", "PUZZLE LIST", "MAIN MENU"}, W / 2 - 420, 612, 270, 54, 15, mt, true);
  }
};

void initPuzzles() {
  registerState("puzzles", new PuzzleList());
  registerState("puzzle", new PuzzlePlay());
}
}  // namespace PC
