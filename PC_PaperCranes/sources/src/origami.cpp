// PAPER CRANES: fold a crane together. The traditional crane, step by step, on the folding engine: triangle, triangle,
// squash into the square base, kite folds, petal fold, the same on the back, thin legs, neck and tail, head, wings.
// Every step has one or two handles: a corner (or a point) that is pulled to its place. Steps that fold both sides at once
// belong to both players (left: player 1, right: player 2); in the others one folds and the other holds the paper.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;
using namespace Fold;

namespace PC {
/* ---------- the geometry of the crane base ---------- */
static const double SQ2 = std::sqrt(2.0);
static const double HD = SQ2 / 2;                   // half diagonal of the sheet (side 1)
static const double A = SQ2 / 4;                    // half diagonal of the square base (side 0.5)
static const double CY = A * (1 - SQ2);             // the horizontal crease of the petal fold
static const V2 TOPB{0, -A}, LB{-A, 0}, RB{A, 0}, BOT{0, A}, C0{0, CY};
static const V2 PL{-(2 - SQ2) * A, CY}, PR{(2 - SQ2) * A, CY};
static const V2 TIP{0, 2 * CY - A};                 // the tip of the petal
static const double NARROW = std::tan(11.25 * U::PI / 180) * (A - CY);
static const V2 XL{-NARROW, CY}, XR{NARROW, CY};
static const double PY = -0.10;                     // where neck and tail turn up
static const double LEG = 2.25;                     // how far they turn (radians)
static const double HEAD = 1.62;                    // how far the head bends down
static const double WING = 0.09;                    // the wings spread apart
enum Grp { G_ALL = 0, G_FRONT = 1, G_BACK = 2, G_LEGF = 3, G_LEGB = 4, G_NECK = 5, G_TAIL = 6, G_HEAD = 7 };
static uint32_t bit(int g) { return 1u << g; }

enum OpKind { FLAP, SQUASH, ROT, TURN };
struct Op {
  int kind = FLAP;
  Line line; int sign = 1; uint32_t groups = ~0u; int moved = -1;   // FLAP
  std::vector<Line> region; V2 pivot; double ang = 0; int newGroup = -1; bool bottom = false;  // ROT
  V2 h0, h1;            // the handle: where it starts and where it goes
  int owner = 0;        // the player whose handle it is (together)
  V2 hold;              // where the other player holds the paper (one-handle steps, together)
  float u = 0;          // progress 0..1
  bool grabbed = false, done = false, snapping = false;
  int grabber = -1;
  int quality = 0;
  V2 handleNow() const {
    if (kind == ROT) { Aff r = rotate(pivot, ang * u); return r(h0); }
    return lerp(h0, h1, u);
  }
};
struct Step { std::vector<Op> ops; const char* text; };

// the square base: four faces, each one eighth-triangle of the sheet put where it lies (pattern stays right)
static Sheet squareBase() {
  Sheet s;
  struct F { V2 o[3]; V2 c[3]; int g; int z; };
  F fs[4] = {
    {{{0, 0}, {0, 0.5}, {-0.5, 0.5}}, {TOPB, LB, BOT}, G_BACK, 0},
    {{{0, 0}, {0, -0.5}, {-0.5, -0.5}}, {TOPB, RB, BOT}, G_BACK, 1},
    {{{0, 0}, {-0.5, 0}, {-0.5, 0.5}}, {TOPB, LB, BOT}, G_FRONT, 2},
    {{{0, 0}, {0.5, 0}, {0.5, 0.5}}, {TOPB, RB, BOT}, G_FRONT, 3},
  };
  for (auto& f : fs) {
    Facet x;
    x.cur = {f.c[0], f.c[1], f.c[2]};
    x.map = affineOf(f.o, f.c);
    x.group = f.g; x.z = f.z;
    s.f.push_back(x);
  }
  return s;
}
// the same faces where they start the squash: the small triangle (right angle at the middle of the sheet)
static Sheet squashAt(double u) {
  Sheet s = squareBase();
  V2 Am{0, 0}, Bm{-HD, 0}, Cm{0, HD}, Mm{-HD / 2, HD / 2};
  // each face starts on the half of the small triangle with the same turn (so the pattern side stays up)
  V2 from[4][3] = {{Am, Mm, Bm}, {Am, Mm, Cm}, {Am, Mm, Cm}, {Am, Mm, Bm}};
  static const V2 O[4][3] = {{{0, 0}, {0, 0.5}, {-0.5, 0.5}}, {{0, 0}, {0, -0.5}, {-0.5, -0.5}}, {{0, 0}, {-0.5, 0}, {-0.5, 0.5}}, {{0, 0}, {0.5, 0}, {0.5, 0.5}}};
  double e = u * u * (3 - 2 * u);
  for (int i = 0; i < 4; i++) {
    V2 c[3];
    for (int k = 0; k < 3; k++) c[k] = lerp(from[i][k], s.f[i].cur[k], e);
    s.f[i].cur = {c[0], c[1], c[2]};
    s.f[i].map = affineOf(O[i], c);
  }
  return s;
}

static Op flap(V2 a, V2 b, V2 handle, uint32_t groups, int moved, int owner) {
  Op o; o.kind = FLAP; o.line = Line::through(a, b); o.sign = o.line.side(handle) > 0 ? 1 : -1; o.groups = groups; o.moved = moved;
  o.h0 = handle; o.h1 = reflect(a, b)(handle); o.owner = owner;
  // the other player holds the paper a little on the other side of the crease
  V2 f = o.line.foot(handle), n{-o.line.d.y, o.line.d.x};
  o.hold = f + n * (-0.17 * o.sign);
  return o;
}
static Op rot(std::vector<Line> region, uint32_t groups, V2 pivot, double ang, V2 handle, int newGroup, bool bottom, int owner) {
  Op o; o.kind = ROT; o.region = region; o.groups = groups; o.pivot = pivot; o.ang = ang; o.newGroup = newGroup; o.bottom = bottom;
  o.h0 = handle; o.h1 = rotate(pivot, ang)(handle); o.owner = owner; o.hold = {0, CY + 0.05};
  return o;
}
// a line with the given side positive at point q
static Line sideLine(V2 a, V2 b, V2 q) { Line l = Line::through(a, b); if (l.side(q) < 0) l = Line::through(b, a); return l; }

static std::vector<Step> craneSteps() {
  std::vector<Step> st;
  // 1: the top corner down to the bottom corner; 2: the right corner over to the left
  st.push_back({{flap({-1, 0}, {1, 0}, {0, -HD}, ~0u, -1, 0)}, "Fold the sheet in half: pull the top corner down onto the bottom corner."});
  st.push_back({{flap({0, -1}, {0, 1}, {HD, 0}, ~0u, -1, 1)}, "Fold it in half once more: the right corner over onto the left corner."});
  { Op o; o.kind = SQUASH; o.h0 = {-HD / 2, HD / 2}; o.h1 = RB; o.owner = 0; o.hold = {-0.25, 0.1};
    st.push_back({{o}, "Open the pocket and squash it flat: pull the edge over to the right – a square."}); }
  // kite folds on the front, the petal fold
  st.push_back({{flap(BOT, PL, LB, bit(G_FRONT), G_LEGF, 0), flap(BOT, PR, RB, bit(G_FRONT), G_LEGF, 1)},
                "Fold the lower edges of the top layer to the middle line – one side each."});
  st.push_back({{flap({-1, CY}, {1, CY}, BOT, bit(G_FRONT), G_FRONT, 1)}, "Lift the bottom corner of the top layer high up: the sides fold in (a petal fold)."});
  { Op o; o.kind = TURN; st.push_back({{o}, "Turn the paper over."}); }
  st.push_back({{flap(BOT, PL, LB, bit(G_BACK), G_LEGB, 0), flap(BOT, PR, RB, bit(G_BACK), G_LEGB, 1)}, "The same on this side: the lower edges to the middle line."});
  st.push_back({{flap({-1, CY}, {1, CY}, BOT, bit(G_BACK), G_BACK, 0)}, "And lift the bottom corner up once more – the bird base."});
  // thin legs, front and back
  st.push_back({{flap(BOT, XL, PL, bit(G_LEGB), G_LEGB, 0), flap(BOT, XR, PR, bit(G_LEGB), G_LEGB, 1)}, "Make the legs thin: fold their outer edges to the middle line."});
  { Op o; o.kind = TURN; st.push_back({{o}, "Turn the paper over."}); }
  st.push_back({{flap(BOT, XL, PL, bit(G_LEGF), G_LEGF, 0), flap(BOT, XR, PR, bit(G_LEGF), G_LEGF, 1)}, "The same on this side: thin legs."});
  // neck and tail turn up between the wings
  {
    uint32_t legs = bit(G_LEGF) | bit(G_LEGB);
    V2 pv{0, PY};
    Line below = sideLine({-1, PY}, {1, PY}, {0, 1});
    Line left = sideLine({0, -1}, {0, 1}, {-1, 0}), right = sideLine({0, -1}, {0, 1}, {1, 0});
    st.push_back({{rot({below, left}, legs, pv, LEG, {-0.035, A - 0.06}, G_TAIL, true, 0), rot({below, right}, legs, pv, -LEG, {0.035, A - 0.06}, G_NECK, true, 1)},
                  "Fold the legs up between the wings: one becomes the tail, the other the neck."});
    // the head: the end of the neck bends down
    double L = A - PY;
    V2 d{std::cos(U::PI / 2 - LEG), std::sin(U::PI / 2 - LEG)};
    V2 hs = pv + d * (L * 0.78);
    V2 n{-d.y, d.x};
    Line beyond = sideLine(hs - n, hs + n, hs + d);
    st.push_back({{rot({beyond}, bit(G_NECK), hs, HEAD, pv + d * (L * 0.97), G_HEAD, false, 1)}, "Bend the tip of the neck down: the head."});
  }
  st.push_back({{rot({}, bit(G_FRONT), C0, -WING, TIP, -1, false, 0), rot({}, bit(G_BACK), C0, WING, TIP, -1, false, 1)}, "Spread the wings apart – the crane is ready to fly."});
  return st;
}

/* ---------- one folding table: a sheet and its steps ---------- */
struct Table {
  Sheet sheet;
  std::vector<Step> steps;
  int step = 0;
  float cx = W / 2, cy = 372, unit = 370;
  float fx[2] = {W / 2 - 200, W / 2 + 200}, fy[2] = {600, 600};
  bool hold[2] = {false, false};
  float turnT = 0;           // the automatic turn over
  float time = 0;
  int qsum = 0, qn = 0;
  bool finished = false; float finT = 0;
  float slipT = 0;
  void reset() {
    sheet = Sheet::square();
    // the sheet lies as a diamond, the plain back up (the first fold brings the pattern out)
    Aff r = rotate({0, 0}, U::PI / 4).then(reflect({0, 0}, {0, 1}));
    for (auto& f : sheet.f) { for (auto& p : f.cur) p = r(p); f.map = f.map.then(r); }
    steps = craneSteps(); step = 0; turnT = 0; time = 0; qsum = qn = 0; finished = false; finT = 0; slipT = 0;
  }
  Step& cur() { return steps[std::min(step, (int)steps.size() - 1)]; }
  V2 toSheet(float x, float y) const { return {(x - cx) / unit, (y - cy) / unit}; }
  float sx(V2 p) const { return cx + (float)p.x * unit; }
  float sy(V2 p) const { return cy + (float)p.y * unit; }
  // apply a finished op to the sheet
  void commit(const Op& o) {
    if (o.kind == FLAP) sheet.fold(o.line, o.sign, o.groups, 0.05f, o.moved);
    else if (o.kind == SQUASH) sheet = squareBase();
    else if (o.kind == TURN) sheet.turnOver(0);
    else if (o.kind == ROT) sheet.turnPart(o.region, o.groups, o.pivot, o.ang, o.newGroup, o.bottom);
  }
  bool stepDone() const { for (auto& o : steps[step].ops) if (!o.done) return false; return true; }
  void nextStep() {
    for (auto& o : steps[step].ops) commit(o);
    step++;
    if (step >= (int)steps.size()) { finished = true; finT = 0; step = (int)steps.size() - 1; }
    else A::sfx("step", 0.5f);
  }
  // the sheet as it is shown now: ops in progress drawn moving
  void draw(Canvas& ctx, int paper, float t, bool guides) {
    if (finished) return;
    Step& s = steps[step];
    // from the square base on, the flaps are two layers of paper with the pattern outside
    Gfx::twoSided(step >= 2);
    Sheet d = sheet;
    // ops not done yet move a part; tag those parts with groups 20+
    std::vector<int> tag;
    for (size_t i = 0; i < s.ops.size(); i++) {
      const Op& o = s.ops[i];
      if (o.kind == FLAP) d.fold(o.line, o.sign, o.groups, 0.05f, 20 + (int)i);
      else if (o.kind == ROT) d.turnPart(o.region, o.groups, o.pivot, 0, 20 + (int)i, o.bottom);
    }
    if (s.ops[0].kind == SQUASH) { d = squashAt(s.ops[0].u); Gfx::sheet(ctx, d, paper, cx, cy, unit); }
    else if (s.ops[0].kind == TURN) {
      float u = s.ops[0].u;
      Sheet e = sheet;
      if (u >= 0.5f) e.turnOver(0);
      double k = std::fabs(1 - 2 * u);
      Aff sq; sq.a = std::max(0.02, k);
      for (auto& f : e.f) { for (auto& p : f.cur) p = sq(p); f.map = f.map.then(sq); }
      Gfx::sheet(ctx, e, paper, cx, cy, unit);
    } else {
      // shadow and the parts that stay
      Sheet stay;
      for (auto& f : d.f) if (f.group < 20) stay.f.push_back(f);
      // the moving parts, transformed
      std::vector<Facet> mv[2];
      for (size_t i = 0; i < s.ops.size() && i < 2; i++) {
        const Op& o = s.ops[i];
        Aff T;
        if (o.kind == FLAP) {
          double sg = 1 - 2 * (o.u * o.u * (3 - 2 * o.u) * 0 + o.u);
          double nx = -o.line.d.y, ny = o.line.d.x, kk = -sg;
          T.a = 1 + (kk - 1) * nx * nx; T.b = (kk - 1) * nx * ny; T.c = T.b; T.d = 1 + (kk - 1) * ny * ny;
          V2 q = T(o.line.p); T.e = o.line.p.x - q.x; T.f = o.line.p.y - q.y;
        } else T = rotate(o.pivot, o.ang * o.u);
        for (auto& f : d.f)
          if (f.group == 20 + (int)i) {
            Facet g = f;
            for (auto& p : g.cur) p = T(p);
            g.map = g.map.then(T);
            if (o.kind == FLAP) g.shade = (float)(0.1 * std::sin(U::PI * o.u));
            mv[i].push_back(g);
          }
        if (o.kind == FLAP && o.u < 0.5f) std::reverse(mv[i].begin(), mv[i].end());
      }
      // turned parts that go between the layers are drawn first (behind)
      bool behind = s.ops[0].kind == ROT && s.ops[0].bottom;
      Sheet all = stay;
      if (behind) {
        Sheet back; for (int i = 0; i < 2; i++) for (auto& g : mv[i]) back.f.push_back(g);
        Gfx::sheet(ctx, back, paper, cx, cy, unit);
        Gfx::sheet(ctx, stay, paper, cx, cy, unit);
      } else {
        Sheet sh = stay; for (int i = 0; i < 2; i++) for (auto& g : mv[i]) sh.f.push_back(g);
        // the shadow of everything, then the facets in order
        Gfx::sheet(ctx, sh, paper, cx, cy, unit, 1, true);
      }
    }
    Gfx::twoSided(false);
    if (!guides) return;
    // guides: the crease, an arrow from the handle to its place, the place, the hold mark
    for (auto& o : s.ops) {
      if (o.done || o.kind == TURN) continue;
      float a = 0.7f + 0.3f * std::sin(t * 5);
      if (o.kind == FLAP) {
        // the crease over the sheet
        double tmin = 1e9, tmax = -1e9;
        for (auto& f : sheet.f) { if (!((o.groups >> f.group) & 1)) continue; for (auto& p : f.cur) { double q = dot(p - o.line.p, o.line.d); if (std::fabs(o.line.side(p)) < 0.6) { tmin = std::min(tmin, q); tmax = std::max(tmax, q); } } }
        if (tmax > tmin) {
          V2 p0 = o.line.p + o.line.d * (tmin - 0.03), p1 = o.line.p + o.line.d * (tmax + 0.03);
          ctx.lineDash({9, 7});
          ctx.strokeStyle(rgba(40, 28, 18, 0.55f)); ctx.lineWidth(4);
          ctx.beginPath(); ctx.moveTo(sx(p0), sy(p0)); ctx.lineTo(sx(p1), sy(p1)); ctx.stroke();
          ctx.strokeStyle(rgba(255, 255, 255, 0.85f)); ctx.lineWidth(2); ctx.stroke();
          ctx.lineDash({});
        }
      }
      if (!o.grabbed && o.u < 0.02f) {
        // the way of the handle
        Rgb c = UI::playerColour(o.owner);
        ctx.strokeStyle(rgba(c.r, c.g, c.b, 0.55f)); ctx.lineWidth(3); ctx.lineDash({4, 8}); ctx.lineCap(BL_STROKE_CAP_ROUND);
        ctx.beginPath();
        for (int k = 0; k <= 16; k++) {
          Op q = o; q.u = k / 16.f;
          V2 p = q.handleNow();
          if (q.kind == FLAP || q.kind == SQUASH) { V2 n{-(o.h1 - o.h0).y, (o.h1 - o.h0).x}; p = p + n * (0.12 * std::sin(U::PI * k / 16.0)); }
          if (!k) ctx.moveTo(sx(p), sy(p)); else ctx.lineTo(sx(p), sy(p));
        }
        ctx.stroke(); ctx.lineDash({});
      }
      // the place
      Rgb c = UI::playerColour(o.owner);
      ctx.strokeStyle(rgba(c.r, c.g, c.b, a)); ctx.lineWidth(3);
      ctx.beginPath(); ctx.arc(sx(o.h1), sy(o.h1), 9, 0, U::TAU); ctx.stroke();
      ctx.fillStyle(rgba(255, 255, 255, 0.9f)); ctx.beginPath(); ctx.arc(sx(o.h1), sy(o.h1), 2.5, 0, U::TAU); ctx.fill();
      // the handle
      V2 h = o.handleNow();
      ctx.save(); ctx.comp(Comp::Lighter);
      Gfx::glow(ctx, sx(h), sy(h), o.grabbed ? 26 : 22 + 4 * std::sin(t * 6), c, o.grabbed ? 0.5f : 0.4f);
      ctx.restore();
    }
  }
};

// the finished crane with its wings beating (phase 0..1)
static Sheet flapping(const Sheet& m, float phase) {
  Sheet s = m;
  double a = 0.38 * std::sin(phase * U::TAU);
  s.turnPart({}, bit(G_FRONT), C0, -a, -1, false);
  s.turnPart({}, bit(G_BACK), C0, a, -1, false);
  return s;
}
static void drawModel(Canvas& ctx, const Sheet& m, int paper, float x, float y, float unit, float phase, float alpha = 1) {
  Gfx::twoSided(true);
  // the middle of the model (between wing tips and body) at x, y
  Gfx::sheet(ctx, flapping(m, phase), paper, x, y + 0.12f * unit, unit, alpha, true);
  Gfx::twoSided(false);
}

/* ---------- the folding ---------- */
struct Folding : State {
  float t = 0;
  Table tb[2];
  int players = 2;
  bool versus = false;
  enum { INTRO, FOLD, DONE } mode = INTRO;
  float mt = 0;
  int doneSel = 0, winner = -1, gained = 0;
  int stars[2] = {0, 0};
  UI::Pause pause;
  float msgT = 0; std::string msg;
  float holdHintT = 0;
  void enter(const Arg&) override {
    players = setup.players; versus = players == 2 && setup.versus;
    t = 0; mt = 0; mode = INTRO; doneSel = 0; winner = -1; gained = 0;
    for (auto& x : tb) x.reset();
    if (versus) {
      tb[0].cx = 330; tb[1].cx = 950; tb[0].cy = tb[1].cy = 390; tb[0].unit = tb[1].unit = 268;
      tb[0].fx[0] = 330; tb[0].fy[0] = 620; tb[1].fx[0] = 950; tb[1].fy[0] = 620;
    } else { tb[0].cx = W / 2; tb[0].cy = 380; tb[0].unit = 372; }
    pause = UI::Pause(); pause.game = FOLD;
    inGame = true; pausedFlag = false;
    Main::setCursor(false);
    A::playSong("fold", 1.0f, true);
    Gfx::fxClear();
    msg.clear(); msgT = 0;
    Test::info = [this] { char s[96]; std::snprintf(s, sizeof s, "step %d/%d, %.0f s", tb[0].step + 1, (int)tb[0].steps.size(), tb[0].time); return std::string(s); };
  }
  void say(const std::string& s, float d = 2.2f) { msg = s; msgT = d; }
  void input(double) override {
    if (mode == DONE) { doneInput(); return; }
    if (pausedFlag) {
      int r = pause.input();
      if (r == 1) pausedFlag = false;
      if (r == 3) { pausedFlag = false; inGame = false; A::stopMusic(0.6f); Main::setState("title"); }
      return;
    }
    if (mode == INTRO) {
      if (mt > 0.6f && (anyGo() || Test::autoplay)) { mode = FOLD; mt = 0; A::sfx("rustle", 0.7f); }
      if (I::hit("back")) { inGame = false; A::sfx("back"); Main::setState("title"); }
      return;
    }
    if (anyStart()) { pausedFlag = true; pause.sel = 0; pause.help = false; A::sfx("back"); }
  }
  // which table and which fingers belong to player p
  Table& tableOf(int p) { return tb[versus ? p : 0]; }
  int fingerOf(int p) const { return versus ? 0 : p; }
  void moveFinger(Table& x, int f, const Ctrl& c, float dt) {
    if (c.mouse && I::mouse.moved) { x.fx[f] = c.mx; x.fy[f] = c.my; }
    x.fx[f] += c.ax * 400 * dt; x.fy[f] += c.ay * 400 * dt;
    float r = x.unit * 0.95f;
    x.fx[f] = U::clamp(x.fx[f], std::max(16.f, x.cx - r), std::min(W - 16, x.cx + r));
    x.fy[f] = U::clamp(x.fy[f], std::max(16.f, x.cy - r), std::min(H - 16, x.cy + r * 0.92f));
  }
  // may player p use this op? (together: only the owner; alone or fold-off: all)
  bool mayUse(const Op& o, int p) const { return players == 1 || versus || o.owner == p; }
  bool needsHold(const Step& s, const Op& o) const { return players == 2 && !versus && s.ops.size() == 1 && o.kind != TURN; }
  void handleTable(Table& x, int p, const Ctrl& c, float dt) {
    int f = fingerOf(p);
    Step& s = x.steps[x.step];
    moveFinger(x, f, c, dt);
    V2 fp = x.toSheet(x.fx[f], x.fy[f]);
    // holding the paper (together, the player whose turn it is not)
    x.hold[p] = false;
    for (auto& o : s.ops) {
      if (!needsHold(s, o) || o.owner == p || o.done) continue;
      if (c.act && len(fp - o.hold) < 0.1) x.hold[p] = true;
    }
    // grab
    if (c.actHit) {
      Op* best = nullptr; double bd = 0.085;
      for (auto& o : s.ops) {
        if (o.done || o.grabbed || o.kind == TURN || !mayUse(o, p)) continue;
        double d = len(fp - o.handleNow());
        if (d < bd) { bd = d; best = &o; }
      }
      if (best) { best->grabbed = true; best->grabber = p; A::sfx("grab", 0.6f); }
    }
    for (auto& o : s.ops) {
      if (!o.grabbed || o.grabber != p) continue;
      // follow the fingertip
      float u;
      if (o.kind == ROT) {
        double a0 = std::atan2(o.h0.y - o.pivot.y, o.h0.x - o.pivot.x), a1 = std::atan2(fp.y - o.pivot.y, fp.x - o.pivot.x);
        double da = std::atan2(std::sin(a1 - a0), std::cos(a1 - a0));
        // turns of more than half a circle: keep counting the way the handle went
        double prev = o.ang * o.u;
        while (da - prev > U::PI) da -= U::TAU;
        while (da - prev < -U::PI) da += U::TAU;
        u = (float)U::clamp((float)(da / o.ang), 0, 1);
      } else {
        V2 w = o.h1 - o.h0;
        u = (float)U::clamp((float)(dot(fp - o.h0, w) / dot(w, w)), 0, 1);
      }
      // together: without someone holding the paper it slips
      bool held = !needsHold(s, o);
      for (int q = 0; q < 2; q++) if (q != p && x.hold[q]) held = true;
      if (!held && u > 0.35f) { u = 0.35f; if (holdHintT <= 0) { say(UI::playerName(1 - p) + ", hold the paper!"); A::sfx("slip", 0.5f); holdHintT = 2.5f; } }
      o.u = u;
      if (!c.act) {
        // let go: in place or back
        o.grabbed = false;
        double err = len(fp - o.h1) * x.unit;
        if (o.u >= 0.84f && err < 46) {
          o.snapping = true;
          o.quality = err < 10 ? 3 : err < 22 ? 2 : 1;
          x.qsum += o.quality; x.qn++;
          A::sfx("crease", 0.7f);
          float px = x.sx(o.h1), py = x.sy(o.h1);
          Gfx::floatText(px, py - 30, o.quality == 3 ? "neat!" : o.quality == 2 ? "good" : "a little off", o.quality == 3 ? Rgb(255, 230, 140) : Rgb(240, 236, 226), 20);
          if (o.quality == 3) Gfx::burst(px, py, Rgb(255, 220, 150), 10, 90);
        } else { o.u = 0; A::sfx("slip", 0.45f); }
      }
    }
  }
  void autoTable(Table& x, float dt) {
    // test mode: the handles move to their places by themselves
    Step& s = x.steps[x.step];
    for (auto& o : s.ops) if (!o.done && !o.snapping && o.kind != TURN) { o.u = std::min(1.f, o.u + dt * 1.6f); if (o.u >= 1) { o.snapping = true; o.quality = 3; x.qsum += 3; x.qn++; A::sfx("crease", 0.6f); } }
  }
  void updateTable(Table& x, float dt) {
    if (x.finished) { x.finT += dt; return; }
    x.time += dt;
    Step& s = x.steps[x.step];
    for (auto& o : s.ops) {
      if (o.kind == TURN && !o.done) { o.u = std::min(1.f, o.u + dt / 0.9f); if (o.u >= 1) o.done = true; if (o.u < dt) A::sfx("rustle", 0.6f); }
      if (o.snapping) { o.u = std::min(1.f, o.u + dt * 3); if (o.u >= 1) { o.snapping = false; o.done = true; } }
    }
    if (x.stepDone()) {
      x.nextStep();
      if (x.finished) {
        A::sfx("crane", 0.8f);
        Gfx::petals(x.cx, x.cy - 40, PAPER[setup.paper].a, 30);
      }
    }
  }
  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt; mt += dt;
    if (msgT > 0) msgT -= dt;
    if (holdHintT > 0) holdHintT -= dt;
    Gfx::fxUpdate(dt, 0);
    if (pausedFlag || mode != FOLD) { if (mode == DONE) for (auto& x : tb) if (x.finished) x.finT += dt; return; }
    for (int p = 0; p < players; p++) {
      Table& x = tableOf(p);
      if (x.finished) continue;
      if (Test::autoplay) continue;
      handleTable(x, p, readCtrl(p, players), dt);
    }
    if (Test::autoplay) for (int i = 0; i < (versus ? 2 : 1); i++) autoTable(tb[i], dt * (i ? 0.8f : 1.f));
    for (int i = 0; i < (versus ? 2 : 1); i++) updateTable(tb[i], dt);
    // finished?
    if (versus) {
      for (int i = 0; i < 2; i++) if (tb[i].finished && winner < 0) { winner = i; say(UI::playerName(i) + "'s crane is done first!", 3); }
      if (tb[0].finished && tb[1].finished && tb[0].finT > 2.5f && tb[1].finT > 0.5f) finish();
      // the second has 40 seconds more to finish
      if (winner >= 0 && tb[winner].finT > 40) finish();
    } else if (tb[0].finished && tb[0].finT > 2.8f) finish();
  }
  int starsOf(const Table& x) const { if (!x.qn) return 1; float a = x.qsum / (float)x.qn; return a >= 2.6f ? 3 : a >= 1.8f ? 2 : 1; }
  void finish() {
    if (mode == DONE) return;
    mode = DONE; mt = 0; doneSel = 0;
    gained = 0;
    for (int i = 0; i < (versus ? 2 : 1); i++) {
      stars[i] = starsOf(tb[i]);
      if (tb[i].finished) { gained++; if (stars[i] == 3) Store::set("threeStars", Store::getNum("threeStars", 0) + 1); }
    }
    Store::set("folded", Store::getNum("folded", 0) + gained);
    if (!versus) {
      const char* key = players == 1 ? "foldBest1" : "foldBest2";
      double b = Store::getNum(key, 0);
      if (b <= 0 || tb[0].time < b) Store::set(key, (double)tb[0].time);
    }
    A::sfx("solved", 0.6f);
  }
  void doneInput() {
    if (mt < 2.0f) return;
    int c = UI::choice(doneSel, 2, W / 2 - 330, 604, 320, 56, 20, true);
    if (Test::autoplay && mt > 5) c = 1;
    if (c < 0) return;
    inGame = false;
    if (c == 0) reward(gained, "fold");
    else { A::stopMusic(0.8f); reward(gained, "title"); }
  }
  void drawFingers(Canvas& ctx, Table& x, int tableIndex) {
    for (int p = 0; p < players; p++) {
      if (versus && p != tableIndex) continue;
      int f = fingerOf(p);
      bool pressed = false;
      for (auto& o : x.steps[x.step].ops) if (o.grabbed && o.grabber == p) pressed = true;
      if (x.hold[p]) pressed = true;
      UI::finger(ctx, x.fx[f], x.fy[f], p, pressed);
    }
    // the hold mark (together)
    Step& s = x.steps[x.step];
    for (auto& o : s.ops) {
      if (!needsHold(s, o) || o.done) continue;
      int q = 1 - o.owner;
      Rgb c = UI::playerColour(q);
      float px = x.sx(o.hold), py = x.sy(o.hold);
      bool held = x.hold[q];
      ctx.strokeStyle(rgba(c.r, c.g, c.b, held ? 0.95f : 0.55f + 0.35f * std::sin(t * 6)));
      ctx.lineWidth(3); ctx.lineDash({5, 5});
      ctx.beginPath(); ctx.arc(px, py, 22, 0, U::TAU); ctx.stroke(); ctx.lineDash({});
      if (!held) UI::text(ctx, "hold", px, py + 36, 15, Gfx::hex(c).c_str(), Align::Center, 800);
    }
  }
  void drawTable(Canvas& ctx, Table& x, int i, int paper) {
    if (!x.finished) {
      x.draw(ctx, paper, t, mode == FOLD);
      if (mode == FOLD) drawFingers(ctx, x, i);
    } else {
      // the finished crane beats its wings and flies up and away
      float k = U::clamp((x.finT - 0.6f) / 2.0f, 0, 1), e = k * k;
      float px = x.cx + e * 300 * (versus ? (i ? 0.4f : -0.4f) : 1), py = x.cy - e * 460;
      float ph = x.finT < 0.6f ? 0 : (x.finT - 0.6f) * 1.6f;
      drawModel(ctx, x.sheet, paper, px, py, x.unit * (1 - e * 0.55f), ph, 1 - U::clamp((k - 0.8f) / 0.2f, 0, 1));
    }
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "table", t, 0.0f, false);
    if (versus) {
      for (int i = 0; i < 2; i++) drawTable(ctx, tb[i], i, i ? setup.paper2 : setup.paper);
      ctx.strokeStyle("rgba(90,60,30,0.25)"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(W / 2, 90); ctx.lineTo(W / 2, 640); ctx.stroke();
    } else drawTable(ctx, tb[0], 0, setup.paper);
    Gfx::fxDraw(ctx);
    // step text and progress
    if (mode == FOLD || mode == INTRO) {
      for (int i = 0; i < (versus ? 2 : 1); i++) {
        Table& x = tb[i];
        float cx = versus ? x.cx : W / 2;
        int n = (int)x.steps.size();
        // little dots for the steps
        for (int k = 0; k < n; k++) {
          float dx = cx + (k - (n - 1) / 2.f) * 16;
          ctx.fillStyle(k < x.step || x.finished ? "rgba(220,90,80,0.95)" : k == x.step ? "rgba(255,255,255,0.95)" : "rgba(80,60,40,0.35)");
          ctx.beginPath(); ctx.arc(dx, 30, k == x.step ? 5.5 : 4, 0, U::TAU); ctx.fill();
        }
        char tm[32]; std::snprintf(tm, sizeof tm, "%d:%02d", (int)x.time / 60, (int)x.time % 60);
        UI::text(ctx, tm, versus ? cx : W - 60, versus ? 56 : 30, 18, "#fff8ea", Align::Center, 800);
        if (versus) UI::text(ctx, UI::playerName(i), cx, 80, 20, Gfx::hex(UI::playerColour(i)).c_str(), Align::Center, 800);
        if (!x.finished) {
          float w = versus ? 600 : 980;
          UI::panel(ctx, cx - w / 2, 650, w, 58, 0.55f);
          UI::wrap(ctx, x.steps[x.step].text, cx, versus ? 668 : 679, w - 30, 22, versus ? 15 : 19, "#ffffff", Align::Center);
        }
      }
    }
    if (mode == INTRO) {
      UI::panel(ctx, W / 2 - 360, 250, 720, 180, 0.72f);
      UI::title(ctx, versus ? "Fold-off" : players == 2 ? "Fold a crane together" : "Fold a crane", W / 2, 296, 44);
      UI::wrap(ctx, versus ? "Each folds a crane of their own. Pull the glowing corners to the dots – the faster crane wins, the neater one is admired."
                           : players == 2 ? "Pull the glowing corners to the dots: orange is player 1, blue player 2. Whoever is not folding holds the paper on the dashed circle."
                                          : "Pull the glowing corner to the dot: fingertip on it, hold the button, move, let go on the dot.",
               W / 2, 346, 660, 25, 18, "#f4ead8", Align::Center);
      if (mt > 0.6f) UI::text(ctx, "press a button to begin", W / 2, 408, 17, "#ffe0a8", Align::Center, 800);
    }
    if (msgT > 0 && !msg.empty()) UI::text(ctx, msg, W / 2, 120, 24, "#ffffff", Align::Center, 800);
    if (mode == DONE) drawDone(ctx);
    if (pausedFlag) pause.draw(ctx, t, "FOLD ON");
  }
  void drawDone(Canvas& ctx) {
    float a = std::min(1.f, mt / 0.8f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle(rgba(18, 14, 10, 0.45f)); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 440, 130, 880, 550, 0.72f);
    auto tm = [](float s) { char b[32]; std::snprintf(b, sizeof b, "%d:%02d", (int)s / 60, (int)s % 60); return std::string(b); };
    if (versus) {
      UI::title(ctx, winner >= 0 ? UI::playerName(winner) + " folded faster!" : "Time is up", W / 2, 186, 50);
      for (int i = 0; i < 2; i++) {
        float x = W / 2 + (i ? 200 : -200);
        if (tb[i].finished) drawModel(ctx, tb[i].sheet, i ? setup.paper2 : setup.paper, x, 330, 150, t * 0.5f + i * 0.4f);
        UI::text(ctx, UI::playerName(i), x, 430, 22, Gfx::hex(UI::playerColour(i)).c_str(), Align::Center, 800);
        UI::text(ctx, tb[i].finished ? tm(tb[i].time) : "not finished", x, 466, 20, "#ffffff", Align::Center, 800);
        if (tb[i].finished) for (int k = 0; k < 3; k++) UI::text(ctx, "★", x + (k - 1) * 30, 504, 26, k < stars[i] ? "#ffd86b" : "rgba(255,255,255,0.25)", Align::Center, 800);
      }
      if (tb[0].finished && tb[1].finished && stars[0] != stars[1]) UI::text(ctx, "the neater crane: " + UI::playerName(stars[1] > stars[0] ? 1 : 0), W / 2, 548, 18, "#ffe0a8", Align::Center, 800);
    } else {
      UI::title(ctx, "A paper crane!", W / 2, 186, 58);
      drawModel(ctx, tb[0].sheet, setup.paper, W / 2, 336, 220, t * 0.45f);
      UI::text(ctx, "folded in " + tm(tb[0].time), W / 2, 456, 24, "#ffffff", Align::Center, 800);
      for (int k = 0; k < 3; k++) UI::text(ctx, "★", W / 2 + (k - 1) * 36, 500, 32, k < stars[0] ? "#ffd86b" : "rgba(255,255,255,0.25)", Align::Center, 800);
      static const char* NEAT[4] = {"", "a little crooked – it flies all the same", "neatly folded", "folded with great care"};
      UI::text(ctx, NEAT[stars[0]], W / 2, 540, 18, "#ffe0a8", Align::Center, 800);
    }
    UI::text(ctx, "+" + std::to_string(gained) + (gained == 1 ? " crane" : " cranes") + " for the string  ·  " + std::to_string(Senbazuru::onString() + gained) + " of 1000", W / 2, 578, 19, "#f4ead8", Align::Center, 700);
    ctx.restore();
    if (mt > 2.0f) UI::choiceDraw(ctx, doneSel, {"FOLD ANOTHER", "MAIN MENU"}, W / 2 - 330, 604, 320, 56, 20, mt, true);
  }
};

void initFolding() { registerState("fold", new Folding()); }
}  // namespace PC
