#include "table.h"
#include <algorithm>
#include <random>
#include "core.h"

static const float G = 620, TOP = 1750;
static V2 mir(V2 p) { return {2 * AXIS - p.x, p.y}; }
static V2 lerp(V2 a, V2 b, float t) { return a + (b - a) * t; }
V2 Flipper::tip() const { return {p.x + side * std::cos(angle) * Table::FLEN, p.y + std::sin(angle) * Table::FLEN}; }

Table::Table(int w) : which(w) {
  auto wall = [&](V2 a, V2 b, Kind k = WALL, int id = 0) { segs.push_back({a, b, k, id}); };
  auto both = [&](V2 a, V2 b, Kind k = WALL, int id = 0) { wall(a, b, k, id); wall(mir(a), mir(b), k, id + 1); };
  auto rail = [&](std::vector<V2> q, float knob = 0) { for (size_t i = 0; i + 1 < q.size(); i++) wall(q[i], q[i + 1]); if (knob > 0) { posts.push_back({q.front(), knob}); posts.push_back({q.back(), knob}); } rails.push_back(q); };
  auto rail2 = [&](std::vector<V2> q, float knob = 0) { rail(q, knob); for (auto& p : q) p = mir(p); rail(q, knob); };
  // a row of doors along a line, with rubber at both ends
  auto row = [&](V2 a, V2 b, float t0, float t1, int first, int step) {
    V2 d = b - a; float l = len(d); V2 n{-d.y / l, d.x / l}; if (n.y < 0) n = n * -1; if (t0 > 0) wall(a, lerp(a, b, t0), RUBBER); if (t1 < 1) wall(lerp(a, b, t1), b, RUBBER);
    for (int k = 0; k < 3; k++) { V2 p = lerp(a, b, t0 + (t1 - t0) * k / 3), q = lerp(a, b, t0 + (t1 - t0) * (k + 1) / 3); wall(p, q, DOOR, first + k * step); doors[first + k * step] = {(p + q) * 0.5f, n}; } };
  auto cup = [&](V2 c, V2 out) { rail({{c.x - 17, c.y + 14}, {c.x - 17, c.y - 10}, {c.x + 17, c.y - 10}, {c.x + 17, c.y + 14}}, 3); holes.push_back({c, out, 11, 1e9f}); };
  auto funnel = [&](V2 c, V2 out) { rail({{c.x - 27, c.y + 18}, {c.x - 17, c.y - 6}, {c.x, c.y - 17}, {c.x + 17, c.y - 6}, {c.x + 27, c.y + 18}}, 3); holes.push_back({c, out, 13, 1e9f}); };   // wider, with a gable
  // the outline: left wall, roof with round corners, the shaft for the start on the right
  wall({6, 700}, {6, 126}); wall({126, 6}, {374, 6}); wall({494, 126}, {494, 700});
  bows.push_back({{126, 126}, 120, U::PI, U::PI * 1.5f}); bows.push_back({{374, 126}, 120, U::PI * 1.5f, U::PI * 2});
  wall({462, 132}, {462, 700}); wall({460, 700}, {460, 132}); posts.push_back({{461, 132}, 2});
  wall({462, 132}, {494, 104}, GATE); wall({462, 664}, {494, 664});
  // slingshots, lanes to the flippers, outer lanes
  V2 s1{74, 460}, s2{74, 522}, s3{132, 555};
  both(s1, s3, SLING); both(s1, s2, RUBBER); both(s2, s3, RUBBER); for (V2 q : {s1, s2, s3}) { posts.push_back({q, 4}); posts.push_back({mir(q), 4}); }
  rail2({{34, 484}, {34, 543}, {153, 601}, {148, 612}}); posts.push_back({{34, 484}, 3}); posts.push_back({mir({34, 484}), 3});   // (the guide ends a little above the flipper, so that the ball rolls over onto it without a notch)
  flip[0] = {{153, 614}, 1, REST}; flip[1] = {mir({153, 614}), -1, REST};
  // the pockets in both side walls, a lip above each
  rail2({{6, 372}, {20, 386}}); rail2({{6, 436}, {20, 448}, {6, 462}});
  holes = {{{20, 418}, {330, -300}, 9, 620}, {mir({20, 418}), {-330, -300}, 9, 620}};
  auto divider = [&](float x) { rail({{x, laneY - 18}, {x, laneY + 18}}, 2.5f); };

  if (which == HOTEL) {
    // both halls: an island on the left and its mirror image on the right, three doors in each slanted front
    const V2 I[] = {{54, 150}, {56, 270}, {74, 298}, {170, 244}, {174, 228}, {168, 218}};
    for (int side = 0; side < 2; side++) {
      std::vector<V2> q; for (V2 p : I) q.push_back(side ? mir(p) : p); blocks.push_back(q);
      for (int i = 0; i < 6; i++) if (i != 2) wall(q[i], q[(i + 1) % 6]); row(q[2], q[3], 0.045f, 0.985f, side ? 5 : 0, side ? -1 : 1);
    }
    lanes = {AXIS - 36, AXIS, AXIS + 36}; for (int i = 0; i < 4; i++) divider(AXIS - 54 + i * 36);
    bumps = {{{170, 160}, 21}, {{296, 160}, 21}, {{233, 218}, 20}};           // bells around the clock
    cup({AXIS, 256}, {70, 260});                                               // the reception, open towards the flippers
  }
  if (which == TRAIN) {
    // the engine in the middle: a wedge with three compartments on each side, the guard sits in its nose
    const V2 E{212, 378}, L{140, 300}, M{140, 284}, P{AXIS, 254}; blocks.push_back({E, L, M, P, mir(M), mir(L), mir(E), {250, 388}, {250, 364}, {216, 364}, {216, 388}});
    wall(L, M); wall(M, P); wall(P, mir(M)); wall(mir(M), mir(L)); row(E, L, 0.04f, 0.98f, 2, -1); row(mir(E), mir(L), 0.04f, 0.98f, 3, 1); posts.push_back({P, 2});
    wall(E, {216, 388}); wall(mir(E), {250, 388}); wall({216, 388}, {216, 364}); wall({216, 364}, {250, 364}); wall({250, 364}, {250, 388}); posts.push_back({{216, 388}, 2}); posts.push_back({{250, 388}, 2}); holes.push_back({{AXIS, 376}, {90, 240}, 11, 1e9f});
    rail2({{54, 160}, {54, 262}, {74, 296}}, 3);
    lanes = {AXIS - 36, AXIS, AXIS + 36}; for (int i = 0; i < 4; i++) divider(AXIS - 54 + i * 36);
    bumps = {{{102, 186}, 21}, {{364, 186}, 21}, {{100, 246}, 11}, {{366, 246}, 11}};           // buffers and two steam valves
  }
  if (which == THEATRE) {
    // the revolving stage: the arch above it covers three of its six doors
    stage = {true, {AXIS, 292}, 62, 0, 0, 0}; stageSeg = segs.size(); for (int i = 0; i < 6; i++) wall({}, {}, DOOR, i); stagePost = posts.size(); for (int i = 0; i < 6; i++) posts.push_back({{}, 3}); placeStage();
    const V2 A{162, 296}, B{162, 258}, C{AXIS, 212}; wall(A, B); wall(B, C); wall(C, mir(B)); wall(mir(B), mir(A)); posts.push_back({A, 3}); posts.push_back({mir(A), 3}); posts.push_back({C, 3}); rails.push_back({A, B, C, mir(B), mir(A)});
    rail2({{54, 160}, {54, 262}, {74, 296}}, 3);
    laneY = 92; lanes = {112, 148, 318, 354}; for (float x : {94.f, 130.f, 166.f, 300.f, 336.f, 372.f}) divider(x);
    bumps = {{{106, 180}, 21}, {{360, 180}, 21}, {{233, 166}, 18}};           // drums
    funnel({353, 316}, {-70, 250}); funnel(mir({353, 316}), {70, 250});       // the stage door and the crank that turns the stage
  }
}
void Table::placeStage() {
  for (int i = 0; i < 6; i++) {
    auto at = [&](int k) { float a = stage.angle + (k - 0.5f) * U::TAU / 6 + U::PI / 2; return stage.c + V2{std::cos(a), std::sin(a)} * stage.r; };
    V2 a = at(i), b = at(i + 1), m = (a + b) * 0.5f, n = m - stage.c; segs[stageSeg + i].a = a; segs[stageSeg + i].b = b; posts[stagePost + i].c = a; doors[i] = {m, n * (1 / len(n))};
  }
}
void Table::turn(int k) { if (stage.on) stage.goal += k * U::TAU / 6; }
void Table::add(V2 p, V2 v) { Ball b; b.p = b.last = p; b.v = v; balls.push_back(b); }
void Table::release(Ball& b, V2 v) { b.held = false; b.hole = -1; b.v = v; b.blind = 0.6f; b.still = 0; }
void Table::nudge(float x, float y) { for (auto& b : balls) if (!b.held && b.p.x < 460) { b.v.x += x; b.v.y += y; } }

static bool within(float a, float a0, float a1) { while (a < a0) a += U::TAU; return a <= a1; }
void Table::collide(Ball& b, int i) {
  // e: how much of the speed comes back; hard hits lose more, as with real rubber; rub: friction, grows with the pressure, so that a ball rolls freely down a slope
  auto bounce = [&](V2 n, float depth, float e, float rub, V2 surface = {}) {
    b.p = b.p + n * depth; V2 r = b.v - surface; float vn = dot(r, n); if (vn >= 0) return 0.f;
    float k = -vn < 45 ? 0 : e * (1 - std::min(0.4f, -vn / 4200)); V2 t = r - n * vn; float tl = len(t), loss = std::min(tl, rub * -vn * (1 + k)); if (tl > 1e-3f) t = t * (1 - loss / tl); b.v = surface + t - n * (vn * k); return -vn; };
  auto say = [&](What w, int id, float p) { events.push_back({w, id, b.p, p, i}); };
  // the revolving stage carries the ball along where it touches it
  auto drag = [&](size_t k, size_t from) { V2 o = b.p - stage.c; return stage.on && k >= from && k < from + 6 && stage.speed != 0 ? V2{-o.y * stage.speed, o.x * stage.speed} : V2{}; };
  for (size_t si = 0; si < segs.size(); si++) {
    auto& s = segs[si];
    if (b.p.x < std::min(s.a.x, s.b.x) - BALL || b.p.x > std::max(s.a.x, s.b.x) + BALL || b.p.y < std::min(s.a.y, s.b.y) - BALL || b.p.y > std::max(s.a.y, s.b.y) + BALL) continue;
    V2 d = s.b - s.a; float t = U::clamp(dot(b.p - s.a, d) / dot(d, d), 0, 1); V2 c = s.a + d * t, o = b.p - c; float l = len(o); if (l >= BALL || l < 1e-4f) continue;
    V2 n = o * (1 / l);
    if (s.kind == GATE) { V2 up{d.y, -d.x}; if (dot(o, up) < 0 || dot(b.v, up) > 0) continue; }
    float e = s.kind == RUBBER || s.kind == SLING ? 0.62f : s.kind == DOOR ? (stage.on ? 0.10f : 0.45f) : 0.42f, hit = bounce(n, BALL - l, e, 0.04f, drag(si, stageSeg));
    if (s.kind == SLING && hit > 70 && t > 0.08f && t < 0.92f) { b.v = b.v + n * 290; say(HIT_SLING, s.id, hit); }
    else if (s.kind == DOOR && hit > 90) say(HIT_DOOR, s.id, hit);
    else if (hit > 110) say(HIT_WALL, 0, hit);
  }
  for (auto& w : bows) {
    V2 o = b.p - w.c; float l = len(o); if (l <= w.r - BALL || l > w.r + 25) continue; if (!within(std::atan2(o.y, o.x), w.a0, w.a1)) continue;
    float hit = bounce(o * (-1 / l), l - (w.r - BALL), 0.3f, 0.01f); if (hit > 160) say(HIT_WALL, 1, hit);
  }
  for (size_t pi = 0; pi < posts.size(); pi++) { auto& q = posts[pi]; V2 o = b.p - q.c; float l = len(o); if (l < q.r + BALL && l > 1e-4f) { float hit = bounce(o * (1 / l), q.r + BALL - l, 0.55f, 0.04f, drag(pi, stagePost)); if (hit > 110) say(HIT_WALL, 0, hit); } }
  for (size_t k = 0; k < bumps.size(); k++) {
    V2 o = b.p - bumps[k].c; float l = len(o); if (l >= bumps[k].r + BALL || l < 1e-4f) continue; V2 n = o * (1 / l);
    bounce(n, bumps[k].r + BALL - l, 0.5f, 0); float vn = dot(b.v, n); if (vn < 400) b.v = b.v + n * (400 - vn); say(HIT_BUMPER, (int)k, 1);
  }
  for (int f = 0; f < 2; f++) {
    Flipper& F = flip[f]; V2 ax = F.tip() - F.p, o = b.p - F.p; float t = U::clamp(dot(o, ax) / dot(ax, ax), 0, 1), r = FR0 + (FR1 - FR0) * t; V2 c = F.p + ax * t, q = b.p - c; float l = len(q);
    if (l >= r + BALL || l < 1e-4f) continue; V2 n = q * (1 / l), at = c + n * r - F.p; float w = F.speed * F.side;   // speed of the surface where it touches the ball
    float hit = bounce(n, r + BALL - l, F.up ? 0.42f : 0.36f, 0.04f, {-at.y * w, at.x * w}); if (hit > 130) say(HIT_FLIPPER, f, hit);
  }
}
void Table::tiny(float h) {
  for (auto& F : flip) {
    float goal = F.up && !dead ? UP : REST, dir = goal < F.angle ? -1.f : 1.f, vmax = dir < 0 ? 25.f : 14.f; if (F.angle == goal) { F.speed = 0; continue; }
    F.speed += dir * (dir < 0 ? 1500 : 700) * h; F.speed = U::clamp(F.speed, -vmax, vmax); F.angle += F.speed * h;
    if ((dir < 0 && F.angle <= goal) || (dir > 0 && F.angle >= goal)) { F.angle = goal; F.speed = 0; }
  }
  if (stage.on && stage.angle != stage.goal) {                  // starts and stops softly
    float left = stage.goal - stage.angle, want = U::clamp(left * 5, -2.2f, 2.2f); stage.speed += U::clamp(want - stage.speed, -9 * h, 9 * h); stage.angle += stage.speed * h;
    if (std::fabs(stage.goal - stage.angle) < 0.004f && std::fabs(stage.speed) < 0.1f) { stage.angle = stage.goal; stage.speed = 0; } placeStage();
  }
  for (size_t i = 0; i < balls.size(); i++) {
    Ball& b = balls[i]; if (b.held) continue; V2 was = b.p;
    b.v.y += G * h; b.v = b.v * (1 - 0.09f * h); float s = len(b.v); if (s > TOP) b.v = b.v * (TOP / s); b.p = b.p + b.v * h; b.blind -= h;
    collide(b, (int)i);
    auto say = [&](What w, int id, float p) { events.push_back({w, id, b.p, p, (int)i}); };
    auto over = [&](float y) { return (was.y - y) * (b.p.y - y) < 0; }; bool up = b.v.y < 0;
    if (b.p.x < 56 && over(256)) { spin = U::clamp(b.v.y / 40, -34, 34); say(SPIN, 0, std::fabs(b.v.y)); }
    if (over(196) && up) { if (b.p.x < 56) say(LEFT_LANE, 0, s); else if (b.p.x > 410 && b.p.x < 460) say(RIGHT_LANE, 0, s); }
    if (over(laneY)) for (size_t k = 0; k < lanes.size(); k++) if (std::fabs(b.p.x - lanes[k]) < 18) say(LANE, (int)k, s);
    if (over(512) && !up) { if (b.p.x < 34) say(OUTLANE, 0, s); else if (b.p.x < 74) say(INLANE, 0, s); else if (b.p.x > 392 && b.p.x < 432) say(INLANE, 1, s); else if (b.p.x > 432 && b.p.x < 460) say(OUTLANE, 1, s); }
    if (b.blind <= 0) for (size_t k = 0; k < holes.size(); k++) if (len(b.p - holes[k].c) < holes[k].r && s < holes[k].vmax) { b.held = true; b.hole = (int)k; b.p = holes[k].c; b.v = {}; say(IN_HOLE, (int)k, s); }
    if (b.p.y > TH + 30) { say(DRAIN, 0, 0); b.held = true; b.p.y = TH + 60; }
  }
  // balls push each other
  for (size_t i = 0; i < balls.size(); i++) for (size_t k = i + 1; k < balls.size(); k++) {
    Ball &a = balls[i], &b = balls[k]; if (a.held || b.held) continue; V2 o = b.p - a.p; float l = len(o); if (l >= 2 * BALL || l < 1e-4f) continue;
    V2 n = o * (1 / l); float d = (2 * BALL - l) / 2, vn = dot(b.v - a.v, n); a.p = a.p - n * d; b.p = b.p + n * d; if (vn < 0) { a.v = a.v + n * (vn * 0.9f); b.v = b.v - n * (vn * 0.9f); }
  }
}
void Table::step(float dt) {
  const int N = 32; for (int i = 0; i < N; i++) tiny(dt / N);
  spinner += spin * dt; spin *= 1 - 1.1f * dt; if (std::fabs(spin) < 0.3f) spin = 0;
  // a ball that lies still somewhere gets a little push
  for (auto& b : balls) {
    if (b.held || b.p.x > 462) { b.still = 0; b.last = b.p; continue; }
    if (len(b.p - b.last) > 6) { b.last = b.p; b.still = 0; } else if ((b.still += dt) > 1.5f && !flip[0].up && !flip[1].up) { b.v = b.v + V2{U::rand(-160, 160), U::rand(-220, -90)}; b.still = 0; }
  }
}
