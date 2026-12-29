// COLD BEARING: the captain of the other boat. He gets the same reports as the player – bearings, echoes, noises – and keeps a
// cloud of guesses where his enemy could be. He never looks at the real position.
#include <algorithm>
#include "sim.h"

namespace Sea {
//                         loud  ping  shoot aim   layer react see   pause salvo cool cunning odds patience
const Skill CAPTAINS[3] = {{0.75f, 0.60f, 0.70f, 0.32f, 0.15f, 4.5f, 0.05f, 0.05f, 1, 40, 0},
                           {0.30f, 0.35f, 0.60f, 0.24f, 0.45f, 3.0f, 0.40f, 0.25f, 1, 26, 0.7f, 0.40f, 58},
                           {0.15f, 0.22f, 1.05f, 0.06f, 0.50f, 0.8f, 0.85f, 0.15f, 2, 12, 1, 0.36f, 45}};
static const int N = 420;

Captain::Captain(int s, const Skill& sk, uint32_t seed) : side(s), k(sk), rng(seed) {}
void Captain::begin(const World& w) {
  ps.clear();
  while ((int)ps.size() < N) {                                     // the enemy comes from the other side of the chart
    P q; q.p = {side ? rnd(0.9f, 3.6f) : rnd(MW - 3.6f, MW - 0.9f), rnd(0.6f, MH - 0.6f)};
    if (!w.chart.free(q.p)) continue;
    q.c = rnd(0, 360); q.v = SPEED[SLOW]; q.w = 1; q.band = rnd(0, 1) < 0.35f && w.chart.deep(q.p) ? BELOW : ABOVE;
    ps.push_back(q);
  }
  stats();
  goalT = rnd(3, 8); fireT = 20; pingT = k.odds > 0 ? k.patience * rnd(1, 1.5f) : rnd(35, 80) * (1.4f - k.pingUrge);
}
void Captain::predict(const World& w, float dt) {
  for (auto& q : ps) {
    if (rnd(0, 1) < dt * 0.05f) { q.c = rnd(0, 360); float r = rnd(0, 1); q.v = r < 0.15f ? 0 : r < 0.75f ? SPEED[SLOW] : r < 0.93f ? SPEED[HALF] : SPEED[FULL]; }
    if (rnd(0, 1) < dt * 0.012f) q.band = 1 - q.band;
    V n = q.p + heading(q.c) * (q.v * dt);
    if (w.chart.free(n)) q.p = n; else q.c = rnd(0, 360);
    if (q.band == BELOW && !w.chart.deep(q.p)) q.band = ABOVE;
  }
}
void Captain::weigh(const World& w) {
  const Boat& me = w.boat[side];
  float fl = w.floorOf(side);
  bool any = false;
  for (auto& h : w.heard[side]) {
    if (h.own || h.kind == MERCHANT || h.kind == WHALE || h.kind == FISH || h.snr < 1) continue;
    Track* tr = nullptr; for (auto& q : tracks) if (q.id == h.id) tr = &q;
    if (!tr) { tracks.push_back({h.id, 0, false, false}); tr = &tracks.back(); }
    tr->t += 0.5f;
    if (tr->t > 7 && !tr->decided) { tr->decided = true; tr->fake = h.kind == DECOY && rnd(0, 1) < k.seeThrough; }
    if (tr->fake) continue;
    any = true;
    float sd = 1.6f + 3.f / h.snr;
    for (auto& q : ps) {
      float d = turn(h.brg, bearing(me.pos, q.p)) / sd;
      float s = w.level(q.p, q.band, gearNoise(q.v < 0.005f ? STOP : q.v < 0.016f ? SLOW : q.v < 0.03f ? HALF : FULL, q.band), me.pos, me.band) / fl;
      float l = std::log(std::max(0.02f, s) / h.snr) / 0.9f;
      q.w *= (std::exp(-0.5f * d * d) + 0.004f) * (std::exp(-0.5f * l * l) + 0.05f);
    }
  }
  if (any) { lastInfo = t; return; }
  for (auto& q : ps) {                                             // silence is information, too
    float s = w.level(q.p, q.band, gearNoise(q.v < 0.005f ? STOP : q.v < 0.016f ? SLOW : q.v < 0.03f ? HALF : FULL, q.band), me.pos, me.band) / fl;
    if (s > 1.6f) q.w *= 0.72f;
  }
}
void Captain::resample(const World& w) {
  float sum = 0, sq = 0; for (auto& q : ps) sum += q.w;
  if (sum < 1e-12f) { std::vector<P> old = ps; begin(w); for (size_t i = 0; i < ps.size() / 2; i++) { ps[i] = old[i]; ps[i].w = 1; } return; }
  for (auto& q : ps) { q.w /= sum; sq += q.w * q.w; }
  if (1 / sq > N * 0.5f) return;
  std::vector<P> n; n.reserve(N);
  float step = 1.f / N, u = rnd(0, step), c = ps[0].w; size_t i = 0;
  for (int j = 0; j < N; j++) {
    while (u > c && i + 1 < ps.size()) c += ps[++i].w;
    P q = ps[i]; q.w = step; u += step;
    V p{q.p.x + gauss(0.05f), q.p.y + gauss(0.05f)}; if (w.chart.free(p)) q.p = p;
    q.c = norm(q.c + gauss(10));
    n.push_back(q);
  }
  for (int j = 0; j < N / 30; j++) {                               // a few doubts remain
    P& q = n[(size_t)rnd(0, N - 1)]; V p{rnd(0.4f, MW - 0.4f), rnd(0.4f, MH - 0.4f)};
    if (w.chart.free(p)) { q.p = p; q.v = SPEED[SLOW]; }
  }
  ps = n;
}
void Captain::stats() {
  float s = 0, b = 0; V m;
  for (auto& q : ps) { s += q.w; m = m + q.p * q.w; }
  if (s <= 0) return;
  m = m * (1 / s);
  // the thick part of the cloud counts, not the stragglers
  for (int it = 0; it < 3; it++) { float s2 = 0; V m2; for (auto& q : ps) { float d = len(q.p - m) / 1.1f, ww = q.w * std::exp(-0.5f * d * d); s2 += ww; m2 = m2 + q.p * ww; } if (s2 > 1e-9f) m = m2 * (1 / s2); }
  float in = 0, var = 0; V vel;
  for (auto& q : ps) { float d = len(q.p - m); var += q.w * std::min(d * d, 9.f); if (d < 1) { in += q.w; vel = vel + heading(q.c) * (q.v * q.w); b += q.band == BELOW ? q.w : 0; } }
  mean = m; spread = std::sqrt(var / s);
  if (in > 0) { vel = vel * (1 / in); below = b / in; }
  meanV = len(vel); meanC = norm(std::atan2(vel.x, -vel.y) * 180 / U::PI);
}
void Captain::goal(World& w) {
  Boat& me = w.boat[side];
  for (int tries = 0; tries < 40; tries++) {
    V g;
    if (spread < 2.2f) {                                           // cross his bearing at a distance: two lines make a fix
      float d = U::clamp(len(mean - me.pos), 2.2f - 0.7f * k.cunning, 3.8f - 1.2f * k.cunning), a = bearing(mean, me.pos) + swing * rnd(25, 60);
      g = mean + heading(a) * d;
    } else if (k.odds > 0) {                                        // go where the guesses are thick, and quickly at first
      float bestN = -1; for (int i = 0; i < 12; i++) { const P& q = ps[(size_t)rnd(0, (float)ps.size() - 0.01f)]; float n = 0; for (auto& o : ps) if (len(o.p - q.p) < 1.6f) n += o.w; if (n > bestN) { bestN = n; g = q.p; } }
      float dist = len(g - me.pos); g = me.pos + (g - me.pos) * std::max(0.25f, (dist - 2.2f) / std::max(0.1f, dist)); g = {g.x + gauss(0.4f), g.y + gauss(0.4f)};
    } else { const P& q = ps[(size_t)rnd(0, (float)ps.size() - 1)]; g = me.pos + (q.p - me.pos) * rnd(0.3f, 0.7f); g = {g.x + gauss(0.8f), g.y + gauss(0.8f)}; }
    if (!w.chart.free(g)) { swing = -swing; continue; }
    w.goTo(side, g);
    if (!me.route.empty()) break;
  }
  if (rnd(0, 1) < 0.35f) swing = -swing;
  me.gear = rnd(0, 1) < k.gear2 || (k.odds > 0 && t < 70 && spread > 1.2f) ? HALF : SLOW;
  goalT = rnd(28, 55);
}
// how many of his guesses would a torpedo to this place find? Each guess sails on until the torpedo gets there
float Captain::chance(const World& w, V at, int band, std::vector<char>* covered) const {
  const Boat& me = w.boat[side]; float run = len(at - me.pos) / FISH_SPEED, dir = bearing(me.pos, at), sum = 0, hit = 0;
  for (size_t i = 0; i < ps.size(); i++) {
    const P& q = ps[i]; sum += q.w;
    if (covered && (*covered)[i]) continue;
    if (q.band != band) continue;
    V p = q.p + heading(q.c) * (q.v * std::min(run, 45.f)), d = p - me.pos; float rel = turn(dir, bearing(me.pos, p)) * U::PI / 180, r = len(d);
    float reach = q.v < 0.005f ? 0.34f : q.v < 0.02f ? 0.45f : 0.6f;          // a loud boat is found from farther away
    if (std::fabs(rel) < 1 && std::fabs(std::sin(rel)) * r < reach && r > 0.45f && r < FISH_RUN - 0.5f) hit += q.w;
  }
  return sum > 0 ? hit / sum : 0;
}
bool Captain::shoot(World& w) {
  Boat& me = w.boat[side];
  std::vector<char> covered(ps.size(), 0);
  float want = k.odds * (me.fish <= 2 ? 1.25f : 1); int fired = 0;
  for (int n = 0; n < k.salvo && me.ready(); n++) {
    float best = 0; V bat; int bb = 0;
    for (int i = 0; i < 26; i++) {
      const P& q = ps[(size_t)rnd(0, (float)ps.size() - 0.01f)]; if (n && covered[&q - &ps[0]]) continue;
      float run = len(q.p - me.pos) / FISH_SPEED; V at = q.p + heading(q.c) * (q.v * std::min(run, 45.f));
      if (len(at - me.pos) > 5.6f || !w.chart.inside(at) || !w.chart.clear(me.pos, at, 6)) continue;
      float c = chance(w, at, q.band, n ? &covered : nullptr);
      if (c > best) { best = c; bat = at; bb = q.band; }
    }
    if (best < (n ? want * 0.55f : want)) break;
    float e = k.aimError * std::sqrt(len(bat - me.pos)); V at{bat.x + gauss(e), bat.y + gauss(e)};
    for (size_t i = 0; i < ps.size(); i++) {                       // the second one goes where the first will not look
      const P& q = ps[i]; float run = len(bat - me.pos) / FISH_SPEED; V p = q.p + heading(q.c) * (q.v * std::min(run, 45.f));
      float rel = turn(bearing(me.pos, bat), bearing(me.pos, p)) * U::PI / 180; if (q.band == bb && std::fabs(std::sin(rel)) * len(p - me.pos) < 0.45f) covered[i] = 1;
    }
    if (!w.fire(side, at, bb)) break;
    fired++;
  }
  return fired > 0;
}
// He listens how fast a torpedo gets louder. That tells how far away it is, and how loud it is at that distance tells
// on which side of the layer it runs. Only then he changes depth – late, so that it cannot be corrected.
bool Captain::dodge(World& w) {
  Boat& me = w.boat[side]; bool danger = false;
  for (auto& h : w.heard[side]) {
    if (h.kind != FISH || h.own) continue;
    Ear* e = nullptr; for (auto& q : ears) if (q.id == h.id) e = &q;
    if (!e) { ears.push_back({h.id}); e = &ears.back(); e->judged = rnd(0, 1) > k.cunning; }
    float s = h.snr * w.floorOf(side);
    if (e->s0 <= 0 || t - e->t0 > 6) { e->s0 = s; e->t0 = t; continue; }
    if (t - e->t0 < 2) continue;
    float g = std::log(s / e->s0) / (t - e->t0); e->s0 = s; e->t0 = t;
    if (g < 0.02f) { e->r = 99; continue; }
    e->r = 2 * FISH_SPEED / g; e->band = s * e->r * e->r > 1.1f ? me.band : 1 - me.band;
    if (e->r < 1.5f && e->band == me.band) danger = true;
    if (e->r < 1.5f && e->band != me.band && me.diveT > 0 && me.wantBand != me.band) w.dive(side, me.band);   // the other side is the safe one: stay
    if (danger && !e->judged && t - dodgeT > 7 && me.diveT <= 0 && (me.wantBand == BELOW || w.chart.deep(me.pos))) { w.dive(side, 1 - me.wantBand); dodgeT = t; return true; }
  }
  return danger;
}
void Captain::think(World& w, float dt) {
  Boat& me = w.boat[side];
  if (me.hull <= 0 || w.over) { w.events[side].clear(); return; }
  t += dt;
  while (!w.events[side].empty()) {
    Ev e = w.events[side].front(); w.events[side].pop_front();
    if (e.what == PINGED) {
      float sd = std::max(0.15f, e.val * 0.12f);
      for (auto& q : ps) { float d = turn(e.brg, bearing(me.pos, q.p)) / 1.8f, r = (len(q.p - me.pos) - e.val) / sd; q.w *= std::exp(-0.5f * (d * d + r * r)) + 1e-4f; }
      resample(w); stats(); lastInfo = t; goalT = std::min(goalT, k.react); fireT = std::min(fireT, 4 - 3.5f * k.cunning);
    } else if (e.what == ECHO) echoes.push_back(e.pos);
    else if (e.what == ECHO_END) {
      std::vector<V> fresh;
      for (auto& p : echoes) { bool old = false; for (auto& q : known) old |= len(q - p) < 0.3f; if (!old) fresh.push_back(p); }
      std::vector<std::pair<V, float>> maybe;                        // how much he believes in each echo
      if (k.odds > 0) for (auto& p : echoes) {
        float b = 1;
        for (auto& q : known) if (len(q - p) < 0.3f) b = 0.5f;       // was there before: a wreck – or somebody who lies still
        if (k.cunning >= 1) for (auto& q : w.chart.wrecks) if (len(q - p) < 0.35f) b = 0;   // the old fox has the wrecks on his chart
        for (auto& h : w.heard[side]) if ((h.kind == MERCHANT || h.kind == WHALE) && std::fabs(turn(h.brg, bearing(me.pos, p))) < 5) b *= 0.15f;
        if (b > 0) maybe.push_back({p, b});
      } else for (auto& p : fresh) maybe.push_back({p, 1.f});
      if (k.odds > 0) {                                              // guesses move to where the echoes are, otherwise a wrong idea never dies
        float sum = 0; for (auto& p : maybe) sum += p.second;
        if (sum > 0) for (auto& q : ps) if (rnd(0, 1) < 0.35f) {
          float x = rnd(0, sum); size_t i = 0; while (i + 1 < maybe.size() && x > maybe[i].second) x -= maybe[i++].second;
          V p{maybe[i].first.x + gauss(0.12f), maybe[i].first.y + gauss(0.12f)}; if (!w.chart.free(p)) continue;
          q.p = p; q.w = 1.f / N; q.c = rnd(0, 360); float z = rnd(0, 1); q.v = z < 0.3f ? 0 : z < 0.85f ? SPEED[SLOW] : SPEED[HALF];
          float dist = len(p - e.pos); q.band = dist > PING_CROSS ? me.band : rnd(0, 1) < 0.75f ? me.band : 1 - me.band; if (q.band == BELOW && !w.chart.deep(p)) q.band = ABOVE;
        }
      }
      for (auto& q : ps) {
        float s = 0; for (auto& mb : maybe) { V p = mb.first; float d = len(q.p - p) / 0.22f; s += mb.second * std::exp(-0.5f * d * d); }
        bool seen = len(q.p - e.pos) < (q.band == me.band ? PING_SAME : PING_CROSS) * 0.95f && w.chart.clear(q.p, e.pos, 5);
        q.w *= s + (seen ? 0.02f : 0.3f);
      }
      known.insert(known.end(), echoes.begin(), echoes.end());
      if (known.size() > 14) known.erase(known.begin(), known.end() - 14);
      if (!maybe.empty()) lastInfo = t;
      echoes.clear(); resample(w); stats(); echoAt = t; fireT = std::min(fireT, 1.f);
    } else if (e.what == LAUNCH) { alarmT = t + k.react; alarmBrg = e.brg; baited = false;
      for (auto& q : ps) { float d = turn(e.brg, bearing(me.pos, q.p)) / 5; q.w *= std::exp(-0.5f * d * d) + 0.01f; } resample(w); stats(); lastInfo = t;
    } else if (e.what == HIT && e.val == 0) { for (auto& q : ps) { float d = len(q.p - e.pos) / 0.25f; q.w *= std::exp(-0.5f * d * d) + 1e-4f; } resample(w); stats(); lastInfo = t; fireT = std::min(fireT, 5.f); }
    else if (e.what == GROUND || e.what == EDGE) goalT = 0;
  }
  if ((tick -= dt) > 0) return;
  tick += 0.5f; const float d = 0.5f;
  predict(w, d); weigh(w); resample(w); stats();
  goalT -= d; fireT -= d; pingT -= d; bandT -= d; evadeT -= d; stopT -= d; moveFor -= d;

  // a torpedo in the water?
  float loud = 0, tb = 0;
  for (auto& h : w.heard[side]) if (h.kind == FISH && !h.own && h.snr > loud) { loud = h.snr; tb = h.brg; }
  if (loud > 6) { if (alarmT < 0) alarmT = t + k.react; alarmBrg = tb; }
  if (alarmT >= 0 && t >= alarmT) {
    if (evadeT <= 0) {
      evadeT = 22; float a = norm(alarmBrg + 100), b = norm(alarmBrg - 100);
      auto room = [&](float c) { float r = 0; while (r < 2.5f && w.chart.free(me.pos + heading(c) * r)) r += 0.1f; return r; };
      float ra = room(a) - std::fabs(turn(me.course, a)) / 90, rb = room(b) - std::fabs(turn(me.course, b)) / 90;
      V g = me.pos + heading(ra > rb ? a : b) * std::max(0.4f, std::min(2.2f, room(ra > rb ? a : b) - 0.2f));
      if (w.chart.free(g)) w.goTo(side, g);
      // a cunning captain first slips away quietly and runs only when the torpedo is really close; and he knows that
      // one he hears that loud is on his own side of the layer
      bool sly = rnd(0, 1) < k.cunning; me.gear = sly && loud < 14 ? SLOW : FULL; goalT = 22; quiet = me.gear != FULL;
      if (k.odds <= 0 && (sly ? me.wantBand == me.band : rnd(0, 1) < k.layer)) if (me.wantBand == BELOW || w.chart.deep(me.pos)) w.dive(side, 1 - me.wantBand);
    }
    if (quiet && loud > 14) { quiet = false; me.gear = FULL; if (k.odds <= 0 && me.diveT <= 0 && loud > 25 && (me.wantBand == BELOW || w.chart.deep(me.pos))) w.dive(side, 1 - me.wantBand); }
    if (!baited && loud > 40 && me.decoys > 0 && rnd(0, 1) < 0.35f + k.layer * 0.5f + k.cunning * 0.3f) { baited = true; w.bait(side); }
    if (loud < 1.5f && evadeT < 8) { alarmT = -1; evadeT = 0; goalT = 0; me.gear = SLOW; }
  }
  if (k.odds > 0) dodge(w);
  bool evading = evadeT > 0;

  if (!evading) {
    if (goalT <= 0 || (me.route.empty() && stopT <= 0)) goal(w);
    // stop and listen
    if (stopT <= 0 && moveFor <= 0 && rnd(0, 1) < k.pause * 0.2f) { me.gear = STOP; stopT = rnd(8, 16); moveFor = stopT + rnd(25, 45); }
    else if (stopT <= 0 && me.gear == STOP && !me.route.empty()) me.gear = SLOW;
    if (k.odds > 0 && bandT <= 0 && spread > 1 && me.diveT <= 0) {    // listen and ping on the side where he is more likely
      float b = 0, all = 0; for (auto& q : ps) { all += q.w; if (q.band == BELOW) b += q.w; }
      int want = b > 0.5f * all ? BELOW : ABOVE; if (want != me.wantBand && (want == ABOVE || w.chart.deep(me.pos))) w.dive(side, want); bandT = rnd(20, 35);
    }
    if (bandT <= 0) { bandT = rnd(35, 80); if (rnd(0, 1) < k.layer) { if (me.wantBand == BELOW || w.chart.deep(me.pos)) w.dive(side, 1 - me.wantBand); } }
  }
  float r = len(mean - me.pos);
  if (k.odds > 0) {
    if (fireT <= 0 && me.ready() && spread < 3) { if (shoot(w)) { fireT = k.cool * rnd(0.8f, 1.3f); if (!evading) { goalT = 0; me.gear = HALF; } swing = -swing; } else fireT = 1; }
  } else if (fireT <= 0 && me.ready() && spread < k.attack * (0.7f + (0.12f - 0.15f * k.cunning) * r) && r < 5.6f - k.cunning && r > 0.5f) {
    int band = below > 0.5f ? BELOW : ABOVE;
    float run = r / FISH_SPEED; V at = mean + heading(meanC) * (meanV * run);
    for (int i = 0; i < 2; i++) { run = len(at - me.pos) / FISH_SPEED; at = mean + heading(meanC) * (meanV * std::min(run, 40.f)); }
    float e = k.aimError * std::sqrt(r);
    at = {at.x + gauss(e), at.y + gauss(e)};
    if (w.chart.clear(me.pos, at, 6)) {
      w.fire(side, at, band);
      if (k.salvo > 1 && me.loaded() > 0 && me.fish > 2 && rnd(0, 1) < 0.5f) { V dir = heading(bearing(me.pos, at) + 90) * (0.35f * (rnd(0, 1) < 0.5f ? 1 : -1)); w.fire(side, at + dir, rnd(0, 1) < 0.3f ? 1 - band : band); }
      fireT = k.cool * rnd(0.8f, 1.3f); goalT = 0; me.gear = HALF; swing = -swing;
    } else fireT = 6;
  }
  if (k.odds > 0) {
    // he pings only when he can use the answer at once: tubes loaded, and most of his guesses within reach
    if (pingT <= 0 && !evading && me.pingCool <= 0 && me.loaded() >= std::min(k.salvo, me.fish) && fireT < 8) {
      float in = 0, all = 0; for (auto& q : ps) { all += q.w; if (len(q.p - me.pos) < (q.band == me.band ? PING_SAME - 1 : PING_CROSS)) in += q.w; }
      if (in > 0.32f * all) { w.ping(side); pingT = k.patience * rnd(0.8f, 1.3f); goalT = std::min(goalT, 12.f); } else pingT = 4;
    }
  } else if (pingT <= 0 && !evading && me.pingCool <= 0) {
    bool useful = me.ready() && fireT < 6 && spread > k.attack * 0.8f;
    bool bored = t - lastInfo > 45 + 60 * (1 - k.pingUrge);
    if ((useful && spread < 2.4f && rnd(0, 1) < k.pingUrge * 0.25f) || (bored && rnd(0, 1) < 0.1f + k.pingUrge * 0.2f)) { w.ping(side); pingT = rnd(30, 60) * (1.5f - k.pingUrge); goalT = std::min(goalT, 11.f); }
  }
}
}  // namespace Sea
