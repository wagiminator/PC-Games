// PEARL PANIC (native): one level (js/game.js) – pearl chains rolling along their tracks, the pufferfish's shots,
// inserting, matching three or more, magnetic chain reactions, power pearls, coins and the clam.
#include <set>
#include "game.h"

namespace PP {
namespace G {
std::unique_ptr<Sim> s;
std::function<void(const Str&, const Ev&)> on;
static void emit(const Str& t, const Ev& d = {}) { if (on) on(t, d); }
static const double SHOT = 1150;  // shot speed
static const double PULL = 520;   // magnetic pull speed
const char* COLORS[6] = {"#ff5a6a", "#ffa63a", "#ffe04a", "#5ad46a", "#4aa8ff", "#b77aff"};
const Strs POWERS = {"slow", "back", "aim", "bomb"};

/* ---------- a track: a curve sampled every 2 px (kept in single precision, as the browser's Float32Array) ---------- */
static Path makeTrack(const Pts& pts) {
  std::vector<double> xs, ys;
  double acc = 0, px = pts[0].first, py = pts[0].second;
  xs.push_back(px); ys.push_back(py);
  for (size_t i = 1; i < pts.size(); i++) {
    double x = pts[i].first, y = pts[i].second;
    double seg = std::hypot(x - px, y - py);
    while (acc + seg >= 2) {
      double t = (2 - acc) / seg;
      px += (x - px) * t; py += (y - py) * t;
      xs.push_back(px); ys.push_back(py);
      seg = std::hypot(x - px, y - py); acc = 0;
    }
    acc += seg; px = x; py = y;
  }
  Path p;
  p.xs.assign(xs.begin(), xs.end());
  p.ys.assign(ys.begin(), ys.end());
  p.len = (double)(xs.size() - 1) * 2;
  return p;
}
Pos pos(const Track& tr, double d) {
  const Path& p = tr.path;
  double f = std::max(0.0, std::min(p.len, d)) / 2;
  int i = std::min((int)p.xs.size() - 2, (int)std::floor(f));
  double t = f - i;
  double x0 = p.xs[i], x1 = p.xs[i + 1], y0 = p.ys[i], y1 = p.ys[i + 1];
  return {x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, std::atan2(y1 - y0, x1 - x0)};
}

// colours still on the board (all colours before the chains arrive)
static std::set<int> present(const Sim& sm) {
  std::set<int> set;
  for (auto& tr : sm.tracks) for (auto& b : tr.balls) set.insert(b.c);
  return set;
}
static int pickColor(const Sim& sm) {
  std::set<int> set = present(sm);
  std::vector<int> list;
  // JavaScript's Set keeps the order of insertion
  if (!set.empty()) {
    for (auto& tr : sm.tracks) for (auto& b : tr.balls) if (std::find(list.begin(), list.end(), b.c) == list.end()) list.push_back(b.c);
  } else for (int i = 0; i < sm.lv->colors; i++) list.push_back(i);
  return list[(size_t)std::floor(U::random() * list.size())];
}
static Ball newBall(Sim& sm, Track& tr) {
  // pearls often come in pairs, but never three of a kind
  int c = (int)std::floor(sm.rng() * sm.lv->colors);
  const Ball* b0 = tr.balls.size() > 0 ? &tr.balls[0] : nullptr;
  const Ball* b1 = tr.balls.size() > 1 ? &tr.balls[1] : nullptr;
  if (b0 && !(b1 && b1->c == b0->c) && sm.rng() < 0.42) c = b0->c;
  if (b0 && b1 && b0->c == c && b1->c == c) c = (c + 1 + (int)std::floor(sm.rng() * (sm.lv->colors - 1))) % sm.lv->colors;
  Ball nb;
  nb.c = c;
  if (sm.rng() < sm.lv->powers && tr.spawned > 8) nb.power = POWERS[(size_t)std::floor(sm.rng() * POWERS.size())];
  return nb;
}

/* ---------- level ---------- */
Sim& start(int idx, std::optional<Keep> keep) {
  const Level& lv = LEVELS[idx];
  auto sm = std::make_unique<Sim>();
  sm->idx = idx; sm->lv = &lv; sm->world = &WORLDS[lv.world];
  sm->score = keep ? keep->score : 0; sm->lives = keep ? keep->lives : 3; sm->deaths = keep ? keep->deaths : 0;
  sm->coinT = U::rand(12, 20);
  sm->shooter.x = lv.sx; sm->shooter.y = lv.sy;
  for (auto& tdef : lv.tracks) {
    Track tr;
    tr.path = makeTrack(tdef.pts());
    tr.quota = tdef.count;
    tr.end = pos(tr, tr.path.len);
    sm->tracks.push_back(std::move(tr));
  }
  sm->rng = U::Rng((uint32_t)(idx * 977 + (keep ? keep->lives * 13 : 0) + 7));
  s = std::move(sm);
  s->shooter.cur = pickColor(*s); s->shooter.next = pickColor(*s);
  return *s;
}

static void updateTrack(Sim& sm, Track& tr, double dt);
static void updateShots(Sim& sm, double dt);
static void updateCoins(Sim& sm, double dt);
static void updateFx(Sim& sm, double dt);
static void startDying(Sim& sm, int tr);
static void dyingStep(Sim& sm, double dt);
double par(const Level& lv) { int n = 0; for (auto& t : lv.tracks) n += t.count; return std::round(30 + n * 0.9); }

/* ---------- the step ---------- */
void update(double dt) {
  Sim& sm = *s;
  sm.t += dt;
  for (auto& x : sm.texts) { x.t += dt; x.y -= 30 * dt; }
  sm.texts.erase(std::remove_if(sm.texts.begin(), sm.texts.end(), [](const Text& x) { return !(x.t < 1.4); }), sm.texts.end());
  updateFx(sm, dt);
  if (sm.over) return;
  if (sm.dying) { dyingStep(sm, dt); return; }
  sm.slowT = std::max(0.0, sm.slowT - dt); sm.backT = std::max(0.0, sm.backT - dt); sm.aimT = std::max(0.0, sm.aimT - dt);
  Shooter& sh = sm.shooter;
  sh.kick = std::max(0.0, sh.kick - dt * 5); sh.cool = std::max(0.0, sh.cool - dt);
  double danger = 0;
  for (size_t k = 0; k < sm.tracks.size(); k++) {
    Track& tr = sm.tracks[k];
    updateTrack(sm, tr, dt);
    if (!tr.balls.empty()) danger = std::max(danger, tr.balls.back().d / tr.path.len);
    if (!sm.dying && !tr.balls.empty() && tr.balls.back().d >= tr.path.len - DIA * 0.3) { startDying(sm, (int)k); return; }
  }
  sm.danger = danger;
  updateShots(sm, dt);
  updateCoins(sm, dt);
  // the shooter only offers colours that are still in play
  auto set = present(sm);
  if (!set.empty()) {
    if (!set.count(sh.cur)) sh.cur = pickColor(sm);
    if (!set.count(sh.next)) sh.next = pickColor(sm);
  }
  // cleared?
  bool all = sm.shots.empty();
  for (auto& tr : sm.tracks) if (!(tr.spawned >= tr.quota && tr.balls.empty())) all = false;
  if (all) {
    int q = 0;
    for (auto& tr : sm.tracks) q += tr.quota;
    double p = par(*sm.lv);
    Over o;
    o.win = true; o.time = sm.t; o.par = p; o.ace = sm.t <= p; o.clearBonus = 1000; o.timeBonus = (int)std::max(0.0, std::round(p - sm.t)) * 50; o.perfect = !sm.deaths; o.q = q;
    o.perfectBonus = o.perfect ? 1000 : 0;
    sm.score += o.clearBonus + o.timeBonus + o.perfectBonus;
    o.stars = 1 + (o.perfect ? 1 : 0) + (o.ace ? 1 : 0);
    sm.over = o;
    Ev e; e.over = &*sm.over;
    emit("clear", e);
  }
}

static std::vector<std::pair<int, int>> segments(const Track& tr) {
  const auto& b = tr.balls;
  std::vector<std::pair<int, int>> segs;
  int start = 0;
  for (int i = 1; i <= (int)b.size(); i++) {
    if (i == (int)b.size() || b[i].d - b[i - 1].d > DIA + 0.5) { segs.push_back({start, i - 1}); start = i; }
  }
  return segs;
}
static bool checkMatch(Sim& sm, Track& tr, int i, bool fromChain);
static void updateTrackTail(Track& tr, double dt);
static void updateTrack(Sim& sm, Track& tr, double dt) {
  auto& b = tr.balls;
  // feed new pearls in at the start of the track
  while (tr.spawned < tr.quota && (b.empty() || b[0].d >= 0)) {
    Ball nb = newBall(sm, tr);
    nb.d = !b.empty() ? std::min(b[0].d - DIA, 0.0) : -DIA * 0.2; nb.vd = nb.d;
    b.insert(b.begin(), nb); tr.spawned++;
  }
  // the rush at the start: pearls stream in fast until a fifth of the track is filled
  if (tr.rush && !b.empty() && b.back().d > tr.path.len * 0.22) tr.rush = 0;
  double v = sm.lv->speed * (1 + sm.idx * 0.004);
  if (tr.rush) v = 420;
  else {
    if (sm.slowT > 0) v *= 0.35;
    // slower near the clam gives a last chance
    double front = !b.empty() ? b.back().d / tr.path.len : 0;
    if (front > 0.85) v *= 0.6;
    if (sm.backT > 0) v = -sm.lv->speed * 2.2;
  }
  auto segs = segments(tr);
  // the rear segment is pushed (or pulled back)
  if (!segs.empty()) {
    auto [a, z] = segs[0];
    double mv = v * dt;
    if (mv < 0) mv = std::max(mv, -b[a].d - DIA * 2);
    for (int i = a; i <= z; i++) b[i].d += mv;
  }
  // magnets: a segment slides back when the colours at both sides of the gap match
  for (size_t k = 1; k < segs.size(); k++) {
    auto [a, z] = segs[k];
    int prev = segs[k - 1].second;
    if (b[prev].c != b[a].c || b[prev].pop || b[a].pop) continue;
    double gap = b[a].d - b[prev].d - DIA;
    double mv = std::min(gap, PULL * dt);
    for (int i = a; i <= z; i++) b[i].d -= mv;
    if (gap - mv <= 0.5) {
      for (int i = a; i <= z; i++) b[i].d -= gap - mv;
      emit("clack");
      checkMatch(sm, tr, a, true);
      updateTrackTail(tr, dt);
      return;
    }
  }
  updateTrackTail(tr, dt);
}
static void updateTrackTail(Track& tr, double dt) {
  auto& b = tr.balls;
  // contact pushes the pearls ahead
  for (size_t i = 1; i < b.size(); i++) if (b[i].d < b[i - 1].d + DIA) b[i].d = b[i - 1].d + DIA;
  for (auto& q : b) {
    double old = q.vd;
    q.vd += (q.d - q.vd) * std::min(1.0, dt * 16);
    q.roll += (q.vd - old) / (DIA / 2);
    if (q.ins > 0) q.ins = std::max(0.0, q.ins - dt * 7);
  }
}

/* ---------- matching ---------- */
static void popFx(Sim& sm, double x, double y, const char* col);
static void power(Sim& sm, const Str& kind, Pos p);
static void addScore(Sim& sm, int pts, double x, double y, const Str& label);
static bool checkMatch(Sim& sm, Track& tr, int i, bool fromChain) {
  auto& b = tr.balls;
  if (i < 0 || i >= (int)b.size()) return false;
  int c = b[i].c;
  int a = i, z = i;
  while (a > 0 && b[a - 1].c == c && b[a].d - b[a - 1].d <= DIA + 0.5) a--;
  while (z < (int)b.size() - 1 && b[z + 1].c == c && b[z + 1].d - b[z].d <= DIA + 0.5) z++;
  int n = z - a + 1;
  if (n < 3) { if (!fromChain) sm.combo = 0; return false; }
  if (fromChain) sm.combo++; else sm.combo = 0;
  std::vector<Ball> removed(b.begin() + a, b.begin() + z + 1);
  b.erase(b.begin() + a, b.begin() + z + 1);
  int pts = n * 10 * (1 + sm.combo) + (sm.combo ? 100 * sm.combo : 0) + std::max(0, n - 3) * 20;
  Pos mid = pos(tr, removed[n / 2].vd);
  for (auto& q : removed) {
    Pos p = pos(tr, q.vd);
    popFx(sm, p.x, p.y, COLORS[q.c]);
    if (!q.power.empty()) power(sm, q.power, p);
  }
  sm.streak++;
  if (sm.streak >= 4 && !fromChain) pts += sm.streak * 20;
  addScore(sm, pts, mid.x, mid.y - 20, sm.combo ? "COMBO ×" + std::to_string(sm.combo + 1) : "");
  Ev e; e.n = n; e.combo = sm.combo;
  emit("pop", e);
  return true;
}
static void addScore(Sim& sm, int pts, double x, double y, const Str& label) {
  int before = sm.score / 10000;
  sm.score += pts;
  sm.texts.push_back({x, y, "+" + std::to_string(pts), 0, "#fff", false});
  if (!label.empty()) sm.texts.push_back({x, y - 26, label, 0, "#ffd65a", true});
  if (sm.score / 10000 > before) { sm.lives++; emit("life"); sm.texts.push_back({640, 300, "Extra life!", 0, "#7dffb0", true}); }
}
static void power(Sim& sm, const Str& kind, Pos p) {
  Ev e; e.kind = kind;
  emit("power", e);
  if (kind == "slow") sm.slowT = 7;
  else if (kind == "back") sm.backT = 2.6;
  else if (kind == "aim") sm.aimT = 12;
  else if (kind == "bomb") {
    // blast nearby pearls on every track
    int n = 0;
    for (auto& tr : sm.tracks) {
      for (int i = (int)tr.balls.size() - 1; i >= 0; i--) {
        Ball q = tr.balls[i];
        Pos qp = pos(tr, q.vd);
        if (std::hypot(qp.x - p.x, qp.y - p.y) < 95) { tr.balls.erase(tr.balls.begin() + i); popFx(sm, qp.x, qp.y, COLORS[q.c]); n++; }
      }
    }
    Fx f; f.k = "ring"; f.x = p.x; f.y = p.y; f.life = 0.6; f.col = "#fff2b0";
    sm.fx.push_back(f);
    if (n) addScore(sm, n * 10, p.x, p.y - 40, "");
  }
}

/* ---------- shooting ---------- */
void aimAt(double x, double y) { Shooter& sh = s->shooter; sh.ang = std::atan2(y - sh.y, x - sh.x); }
void turn(double d) { s->shooter.ang += d; }
void swap() {
  Sim& sm = *s;
  if (sm.over || sm.dying) return;
  std::swap(sm.shooter.cur, sm.shooter.next);
  emit("swap");
}
bool fire() {
  Sim& sm = *s;
  Shooter& sh = sm.shooter;
  if (sm.over || sm.dying || sh.cool > 0) return false;
  double fast = sm.aimT > 0 ? 1.6 : 1;
  sm.shots.push_back({sh.cur, sh.x + std::cos(sh.ang) * 30, sh.y + std::sin(sh.ang) * 30, std::cos(sh.ang) * SHOT * fast, std::sin(sh.ang) * SHOT * fast});
  sh.cur = sh.next; sh.next = pickColor(sm);
  sh.kick = 1; sh.cool = 0.16;
  emit("shoot");
  return true;
}
static void hitChain(Sim& sm, Shot& sh) {
  for (auto& tr : sm.tracks) {
    auto& b = tr.balls;
    for (int i = 0; i < (int)b.size(); i++) {
      if (b[i].vd < 4) continue;
      Pos p = pos(tr, b[i].vd);
      if (std::hypot(p.x - sh.x, p.y - sh.y) > DIA * 0.92) continue;
      // insert ahead of or behind the pearl that was hit
      bool ahead = (sh.x - p.x) * std::cos(p.a) + (sh.y - p.y) * std::sin(p.a) > 0;
      int idx = ahead ? i + 1 : i;
      double d = ahead ? b[i].d + DIA : b[i].d;
      Ball nb; nb.c = sh.c; nb.d = d; nb.vd = d; nb.ins = 1; nb.from = true; nb.fromX = sh.x; nb.fromY = sh.y;
      b.insert(b.begin() + idx, nb);
      for (int j = idx + 1; j < (int)b.size(); j++) { if (b[j].d < b[j - 1].d + DIA) b[j].d = b[j - 1].d + DIA; else break; }
      sh.gone = true;
      emit("insert");
      if (!checkMatch(sm, tr, idx, false)) sm.streak = 0;
      return;
    }
  }
}
static void updateShots(Sim& sm, double dt) {
  for (auto& sh : sm.shots) {
    int steps = (int)std::ceil((std::hypot(sh.vx, sh.vy) * dt) / 6);
    for (int k = 0; k < steps && !sh.gone; k++) {
      sh.x += (sh.vx * dt) / steps; sh.y += (sh.vy * dt) / steps;
      // coins are collected on the way
      for (auto& cn : sm.coins) if (!cn.got && std::hypot(cn.x - sh.x, cn.y - sh.y) < 28) { cn.got = true; addScore(sm, 300, cn.x, cn.y - 20, "Treasure!"); emit("coin"); }
      hitChain(sm, sh);
    }
    if (sh.x < -60 || sh.x > W + 60 || sh.y < -60 || sh.y > H + 60) { sh.gone = true; sm.streak = 0; }
  }
  sm.shots.erase(std::remove_if(sm.shots.begin(), sm.shots.end(), [](const Shot& x) { return x.gone; }), sm.shots.end());
}

/* ---------- coins ---------- */
static void updateCoins(Sim& sm, double dt) {
  sm.coinT -= dt;
  if (sm.coinT <= 0) {
    sm.coinT = U::rand(18, 30);
    for (int k = 0; k < 20; k++) {
      double x = U::rand(120, W - 120), y = U::rand(110, H - 90);
      if (std::hypot(x - sm.shooter.x, y - sm.shooter.y) < 120) continue;
      sm.coins.push_back({x, y});
      break;
    }
  }
  for (auto& c : sm.coins) c.t += dt;
  sm.coins.erase(std::remove_if(sm.coins.begin(), sm.coins.end(), [](const Coin& c) { return c.got || !(c.t < c.life); }), sm.coins.end());
}

/* ---------- the clam swallows the chain ---------- */
static void startDying(Sim& sm, int tr) {
  sm.dying = true; sm.dyingTr = tr; sm.dyingT = 0;
  sm.shots.clear();
  emit("dying");
}
static void dyingStep(Sim& sm, double dt) {
  sm.dyingT += dt;
  bool empty = true;
  for (auto& tr : sm.tracks) {
    for (auto& q : tr.balls) { q.d += 900 * dt; q.vd = q.d; q.roll += (900 * dt) / (DIA / 2); }
    tr.balls.erase(std::remove_if(tr.balls.begin(), tr.balls.end(), [&](const Ball& q) { return !(q.d < tr.path.len); }), tr.balls.end());
    if (!tr.balls.empty()) empty = false;
  }
  if (sm.dyingT > 2.2 || (empty && sm.dyingT > 1)) {
    sm.lives--;
    Over o; o.win = false; o.lifeLost = true; o.out = sm.lives <= 0;
    sm.over = o;
    Ev e; e.over = &*sm.over;
    emit("lost", e);
  }
}

/* ---------- effects ---------- */
static void popFx(Sim& sm, double x, double y, const char* col) {
  for (int i = 0; i < 7; i++) {
    double a = U::rand(U::TAU), v = U::rand(60, 220);
    Fx f; f.k = "bit"; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v; f.vel = true; f.life = U::rand(0.35f, 0.7f); f.col = col; f.r = U::rand(2, 5);
    sm.fx.push_back(f);
  }
  { Fx f; f.k = "ring"; f.x = x; f.y = y; f.life = 0.35; f.col = col; sm.fx.push_back(f); }
  { Fx f; f.k = "bubble"; f.x = x; f.y = y; f.vx = U::rand(-10, 10); f.vy = -60; f.vel = true; f.life = 1.2; f.r = U::rand(3, 6); sm.fx.push_back(f); }
}
static void updateFx(Sim& sm, double dt) {
  for (auto& p : sm.fx) {
    p.t += dt;
    if (p.vel) { p.x += p.vx * dt; p.y += p.vy * dt; if (p.k == "bit") { p.vx *= 0.92; p.vy *= 0.92; } }
  }
  sm.fx.erase(std::remove_if(sm.fx.begin(), sm.fx.end(), [](const Fx& p) { return !(p.t < p.life); }), sm.fx.end());
  if (sm.fx.size() > 400) sm.fx.erase(sm.fx.begin(), sm.fx.end() - 400);
}
// the first pearl along a ray (for the aiming guide)
Ray ray(double x, double y, double ang) {
  Sim& sm = *s;
  double dx = std::cos(ang), dy = std::sin(ang), r = DIA * 0.92;
  double best = INFINITY;
  bool hit = false;
  for (auto& tr : sm.tracks)
    for (auto& q : tr.balls) {
      if (q.vd < 4) continue;
      Pos p = pos(tr, q.vd);
      double px = p.x - x, py = p.y - y, t = px * dx + py * dy;
      if (t < 0) continue;
      double perp = std::fabs(px * dy - py * dx);
      if (perp > r) continue;
      double th = t - std::sqrt(r * r - perp * perp);
      if (th < best) { best = th; hit = true; }
    }
  if (!hit) {
    // to the edge of the screen
    double tx = dx > 0 ? (W - x) / dx : dx < 0 ? -x / dx : INFINITY, ty = dy > 0 ? (H - y) / dy : dy < 0 ? -y / dy : INFINITY;
    best = std::min(tx, ty);
  }
  return {x + dx * best, y + dy * best, best, hit};
}
double progress() {
  int sp = 0, q = 0;
  for (auto& tr : s->tracks) { sp += tr.spawned; q += tr.quota; }
  return (double)sp / q;
}
}  // namespace G
}  // namespace PP
