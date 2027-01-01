// NOT TIRED: the rooms, two dormice who cannot stop yawning, and all the monster children who are not tired at all
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "input.h"
#include "play.h"
#include "prof.h"
#include "store.h"

namespace I = Input;

namespace GM {
using namespace UI;
Evening eve;
namespace Test { int room = 0; bool autoplay = false, two = false, safe = false, one = false, done = false; int catches = 0; std::function<std::string()> info; }
namespace Sim {
Game g; Hero H2[2]; static Spot was[2]; Spot wasAt(int i) { return was[i]; }

/* ---------- small things that only look nice ---------- */
void part(int look, float x, float y, float vx, float vy, float life, float size) { if (g.parts.size() < 150) g.parts.push_back({x, y, vx, vy, 0, life, size, look}); }
void burst(float x, float y, int n, int look, float v, float size) { for (int i = 0; i < n; i++) { float a = U::rand(U::TAU), s = U::rand(0.4f, 1) * v; part(look, x, y, std::cos(a) * s, std::sin(a) * s - v * 0.3f, U::rand(0.5f, 1.0f), size * U::rand(0.6f, 1.2f)); } }
void say(float x, float y, const std::string& s, const char* col, float size) { if (g.pops.size() > 14) g.pops.erase(g.pops.begin()); g.pops.push_back({U::clamp(x, 110, 1170), std::max(y, 84.f), 0, size, s, col}); }
void points(int by, float x, float y, int n, const char* col) { if (by < 0 || by > 1) by = 0; const int old = eve.score[by]; eve.score[by] += n; say(x, y, U::fmt(n), by ? "#ffc9a0" : col, n >= 1600 ? 36 : n >= 400 ? 30 : 24); if (old / 100000 != eve.score[by] / 100000 && H2[by].st != OUT) { eve.lives[by]++; say(H2[by].x, H2[by].y - 90, T("Extra life!", "Extraleben!"), PINK, 30); A::jingle("j_life", 0.9f); } }
int nearest(float x, float y) { int b = -1; float d = 1e9; for (int q = 0; q < heroes(); q++) if (there(H2[q])) { const float e = U::dist2(H2[q].x, H2[q].y, x, y); if (e < d) { d = e; b = q; } } return b; }

/* ---------- falling asleep ---------- */
bool sleepy(int i, int by, int chain, bool force) {
  Kid& k = g.kids[i]; if (!awake(k) || dozing(k) || k.st == HIDE || k.st == RUSH || k.st == POTTY || (k.kind == DE && !force)) return false;
  if (k.kind == PI && !k.calm && !k.wild && g.potty.x > 0 && !g.bonus) { k.st = RUSH; k.t = 0; k.think = 0; k.by = by; A::voice("pi1"); g.talk = 5; say(k.x, k.y - 90, T("I need to go again!", "Ich muss noch mal!"), YELLOW, 26); A::sfx("whoosh", 0.4f, pan(k.x), 1.4f); return true; }
  if (k.st == CLING && k.hero >= 0) { H2[k.hero].held = std::max(0, H2[k.hero].held - 1); k.x += 26 * -H2[k.hero].face; }
  static const float PITCH[KINDS] = {1.1f, 1.15f, 0.8f, 1.35f, 0.9f, 1.05f, 1.3f, 0.95f, 1.2f, 1.25f}; k.st = YAWN; k.t = 0; k.by = by; k.chain = chain; k.vx = 0; k.hero = -1; k.wild = false; k.air = false; if (k.vy < 0) k.vy = 0; A::sfx(U::random() < 0.5f ? "yawn1" : "yawn2", 0.55f, pan(k.x), PITCH[k.kind] * U::rand(0.96f, 1.04f));
  if (chain) { eve.longest = std::max(eve.longest, chain + 1); say(k.x, k.y - 86, std::string(T("catching! ×", "ansteckend! ×")) + std::to_string(1 << std::min(chain, 6)), CYAN, 24); points(by, k.x, k.y - 112, 50 << std::min(chain, 6), CYAN); } return true;
}
void wakeUp(Kid& k) { const bool walker = dozing(k); k.st = WALK; k.wild = true; k.calm = k.kind == PI || k.calm; k.air = false; k.t = 0; k.vy = -260; k.vx = 0; k.ground = false; k.think = 0; burst(k.x, k.y - 30, 7, 0, 160); A::sfx("wild", 0.7f, pan(k.x), k.kind == TW ? 1.2f : 1); say(k.x, k.y - 90, walker ? T("You woke her!", "Aufgeweckt!") : T("Wide awake!", "Hellwach!"), "#ff9a7a", 24); }
void everybody(float x, float y, int by, float half, float h, bool force) { int n = 0; for (int i = 0; i < (int)g.kids.size(); i++) { Kid& k = g.kids[i]; if (std::fabs(k.x - x) < half && std::fabs(k.y - 30 - y) < h && sleepy(i, by, n, force)) n++; } }
void soothe(float much) { Boss& b = g.boss; if (!b.on || b.st >= B_FLOAT) return; b.tired = std::min(1.f, b.tired + much * (eve.players == 1 ? 1.5f : 1) * (eve.kids ? 1.4f : 1)); b.calm = 4; b.flash = 0.25f; part(1, b.x + U::rand(-50, 50), b.y - 220, U::rand(-20, 20), -50, 1.5f, 30); }

/* ---------- the dormice ---------- */
const char* who(int i) { return i ? "nuck" : "nick"; }
void caught(int i, const char* how) {
  Hero& h = H2[i]; if (h.st != OK && h.st != DIZZY) return; if (h.shield > 0 || h.trap > 0) return;
  if (h.teddy) { h.teddy = false; h.shield = 2.2f; h.vy = -300; A::sfx("boing", 0.9f, pan(h.x)); say(h.x, h.y - 90, T("Teddy helped!", "Teddy hat geholfen!"), "#ffd9a8", 26); burst(h.x, h.y - 30, 9, 3, 170, 11); return; }
  Test::catches++; g.hits++; h.pillows = 0; h.st = CAUGHT; h.t = 0; h.vx = 0; h.charge = 0; h.held = 0; for (auto& k : g.kids) if (k.st == CLING && k.hero == i) { k.st = WALK; k.hero = -1; k.wait = 1.5f; }
  A::sfx("caught", 0.8f, pan(h.x), i ? 1.15f : 1); A::sfx("giggle", 0.55f, pan(h.x), 1.1f); if (how) say(h.x, h.y - 90, how, "#ffb3c8", 26);
}
bool helper(int i) { const Hero& o = H2[1 - i]; return eve.players == 2 && (o.st == OK || o.st == DIZZY || o.st == IN); }
void bump(Hero& h, float vx, float vy, float dizzy) { h.vx = vx; h.vy = vy; h.ground = false; h.dizzy = dizzy; }
void place(int i, bool first) {
  Hero& h = H2[i]; const Hero o = h; h = Hero{}; if (first) { h.teddy = o.teddy; h.milk = std::min(o.milk, 8.f); h.socks = std::min(o.socks, 8.f); h.feather = std::min(o.feather, 8.f); h.pillows = o.pillows; } h.st = IN; const float want = eve.players == 1 ? 200 : i ? 1080 : 200; float best = 1e9; h.y = 690; for (auto& p : g.plats) if (p.kind == FIXED && p.row == 4) { const float n = U::clamp(want, p.x0 + 60, p.x1 - 60), d = std::fabs(n - want); if (d < best) { best = d; h.x = n; } }
  h.face = i ? -1 : 1; h.shield = first ? 1.5f : 3.2f; h.ground = true;
}
void toYawn(int i, bool big) {
  Hero& h = H2[i]; h.cool = big ? 0.55f : 0.40f; h.yawn = big ? 0.6f : 0.36f; const float r = (big ? 46 : 25) + (h.milk > 0 ? 8 : 0); const bool pil = g.bonus == 2 || h.pillows > 0; if (h.pillows > 0) h.pillows--; g.clouds.push_back({h.x + h.face * 30, h.y - 36, (float)h.face * (big ? 400 : 470), r, 0, i, big, false, 0, pil}); g.noise = h.x; if (pil) { A::sfx("whoosh", 0.45f, pan(h.x), i ? 1.5f : 1.3f); return; }
  A::sfx("puff", big ? 0.9f : 0.55f, pan(h.x), (big ? 0.72f : 1) * (i ? 1.15f : 1)); if (big || h.quiet <= 0) { A::sfx(big ? "yawn_long" : U::random() < 0.5f ? "yawn1" : "yawn2", big ? 0.9f : 0.6f, pan(h.x), i ? 1.22f : 1); h.quiet = 2.6f; }
  if (h.held) for (int k = 0; k < (int)g.kids.size(); k++) if (g.kids[k].st == CLING && g.kids[k].hero == i) { sleepy(k, i, 0, true); break; }
  if (g.hint == 1) { g.hint = 2; g.hintT = 0; }
}
void stepHero(int i, float dt) {
  Hero& h = H2[i]; h.t += dt; h.cool -= dt; h.yawn -= dt; h.quiet -= dt; h.shield -= dt; h.milk -= dt; h.socks -= dt; h.dizzy -= dt; h.feather -= dt; h.rise -= dt; carry(h.x, h.y, h.ground);
  if (h.st == OUT) return; if (h.st == IN) { if (h.t > 0.9f || (h.t > 0.35f && (h.l || h.r || h.jNow || h.fNow))) { h.st = OK; h.t = 0; } return; }
  if (h.trap > 0) { h.trap -= dt + (h.jNow || h.fNow ? 0.28f : 0); h.y -= 46 * dt; h.x = U::clamp(h.x + std::sin(g.time * 2) * 20 * dt, 60, 1220); h.ground = false; if (h.trap <= 0 || h.y < 120) { h.trap = 0; h.vy = 0; h.shield = std::max(h.shield, 1.0f); A::sfx("pop", 0.7f, pan(h.x)); burst(h.x, h.y - 30, 9, 4, 170, 7); } return; }
  if (h.st == HUG) { if (h.t > 0.65f) { h.st = OK; h.t = 0; } fall(h, dt); return; }
  if (h.st == CAUGHT) {
    fall(h, dt); if (U::chance(0.03f)) part(1, h.x + 14, h.y - 50, 14, -46, 1.6f, 22);
    if (helper(i)) { Hero& o = H2[1 - i]; if (o.st == OK && std::fabs(o.x - h.x) < 50 && std::fabs(o.y - h.y) < 56) { h.st = HUG; h.t = 0; h.shield = 2; h.face = o.x > h.x ? 1 : -1; o.st = HUG; o.t = 0; o.shield = std::max(o.shield, 1.2f); o.face = -h.face; o.vx = 0; A::sfx("hug", 0.9f, pan(h.x)); burst((h.x + o.x) / 2, h.y - 50, 12, 3, 150, 13); points(1 - i, h.x, h.y - 100, 300, PINK); return; } }
    if (h.t > (helper(i) ? 6.5f : 1.9f)) { if (!Test::safe && !g.bonus) eve.lives[i]--; if (eve.lives[i] > 0) place(i, false); else { h.st = OUT; say(h.x, h.y - 80, T("Fast asleep.", "Tief und fest."), CYAN, 28); bool all = true; for (int q = 0; q < heroes(); q++) all &= H2[q].st == OUT; if (all) { g.ph = LOST; g.t = 0; A::layers(""); A::music(""); A::jingle("j_over", 1); } } }
    return;
  }
  const bool free = h.dizzy <= 0 && g.ph != COME && g.ph != MOVE; const float G = std::sqrt(g.grav), grip = g.soapy && h.ground ? 430.f : h.ground ? 2400.f : 1700.f; const float top = 218 * (h.socks > 0 ? 1.34f : 1) * (h.held ? 0.58f : 1) * (h.charge > 0.25f ? 0.72f : 1), aim = free ? (h.r - h.l) * top : 0;
  if (free && (h.r != h.l)) h.face = h.r ? 1 : -1; h.vx += U::clamp(aim - h.vx, -grip * dt, grip * dt); h.x += (h.vx + g.wind * (h.ground ? 46 : 92)) * dt; if (h.x < 42 || h.x > 1238) { h.x = U::clamp(h.x, 42, 1238); h.vx = 0; }
  h.coyote = h.ground ? 0.10f : h.coyote - dt; h.want = h.jNow && free ? 0.13f : h.want - dt;
  if (h.want > 0 && h.d && h.ground && h.y < 680) { h.dive = 0.16f; h.want = 0; h.ground = false; h.vy = 60; }
  if (h.want > 0 && h.coyote > 0) { if (!springs(h.vy, h.x, h.y, true)) h.vy = (g.grav < 1 ? -672 : -655) * (h.held ? 0.84f : 1); else h.rise = 0.6f; h.ground = false; h.coyote = h.want = 0; A::sfx("jump", 0.45f, pan(h.x), i ? 1.18f : 1); }
  if (!h.j && h.vy < -260 && h.dizzy <= 0 && h.rise <= 0) h.vy += 2600 * dt;
  const float from = h.y, speed = h.vy; const bool was = h.ground; fall(h, dt); if (h.feather > 0 && h.j && h.vy > 90) h.vy = 90; if (h.ground && !was && speed > 200 && springs(h.vy, h.x, h.y, h.j)) { h.ground = false; h.rise = 0.5f; h.coyote = 0; }
  if (eve.players == 2 && h.vy >= 0 && h.dive <= 0) { Hero& o = H2[1 - i]; const float head = o.y - 50; if (o.st != OUT && o.st != IN && std::fabs(o.x - h.x) < 32 && from <= head + 7 && h.y >= head && o.y > h.y + 30) { h.y = head; h.vy = 0; h.ground = true; h.x = U::clamp(h.x + o.vx * dt, 42, 1238); } }   // one stands on the other's head
  if (h.ground && !was && g.ph != COME) A::sfx("land", 0.25f, pan(h.x), i ? 1.2f : 1);
  /* riding on clouds and bubbles */
  if (h.vy > 40 && h.j) for (auto& c : g.clouds) if (c.drift && std::fabs(c.x - h.x) < c.r + 16 && h.y > c.y - c.r - 6 && from <= c.y + 4) { h.vy = -600 * G; c.rides++; c.y += 9; A::sfx("boing", 0.45f, pan(h.x), 1.5f + 0.1f * c.rides); break; }
  /* yawning: at once, and a bigger one for whoever keeps the button held */
  if (free) { if (h.fNow && h.cool <= 0) { toYawn(i, false); h.charge = 0.001f; } else if (h.f && h.charge > 0) { const float c0 = h.charge; h.charge += dt * (h.milk > 0 ? 1.8f : 1); if (c0 < 0.85f && h.charge >= 0.85f) { A::sfx("grow", 0.5f, pan(h.x), 1.4f); burst(h.x + h.face * 20, h.y - 40, 6, 4, 90, 7); } } else if (!h.f) { if (h.charge >= 0.85f) toYawn(i, true); h.charge = 0; } } else h.charge = 0;
}

/* ---------- clouds ---------- */
void stepClouds(float dt) {
  g.lull -= dt;
  for (size_t a = 0; a < g.clouds.size(); a++) for (size_t b = a + 1; b < g.clouds.size(); b++) { Cloud &p = g.clouds[a], &q = g.clouds[b]; if (p.pillow || q.pillow || p.by == q.by || p.t > 1.2f || q.t > 1.2f || p.t < 0 || q.t < 0 || (p.drift && q.drift) || g.lull > 0) continue; if (std::fabs(p.x - q.x) < p.r + q.r && std::fabs(p.y - q.y) < p.r + q.r) { g.giants.push_back({(p.x + q.x) / 2, (p.y + q.y) / 2, 0, p.by, 0}); p.t = q.t = 99; g.lull = 1.6f; A::sfx("giant", 1.1f); g.shake = 0.3f; say((p.x + q.x) / 2, p.y - 70, T("GIANT YAWN!", "RIESENGÄHNER!"), YELLOW, 44); if (g.boss.on && std::fabs(g.boss.y - 110 - p.y) < 190) soothe(0.14f); } }
  for (auto& c : g.clouds) {
    c.t += dt; if (c.drift) { if (c.pillow) { c.y += 90 * dt; if (c.t > 2.7f) burst(c.x, c.y, 4, 5, 60, 9); continue; } c.x += g.wind * 50 * dt; c.y -= 34 * dt; c.x += std::sin(c.t * 2 + c.y * 0.02f) * 14 * dt; if (c.rides >= 3) c.t = 99; continue; }
    if (!c.pillow) c.x += g.wind * 120 * dt; const float reach = (c.big ? 0.80f : 0.50f) * (H2[c.by].milk > 0 ? 1.5f : 1); c.x += c.vx * dt; c.vx *= 1 - dt * (c.big ? 0.9f : 1.5f); if (!c.pillow) c.r += dt * (c.big ? 26 : 22); if (U::chance(0.25f)) part(2, c.x - c.vx * 0.05f, c.y + U::rand(-c.r, c.r) * 0.6f, 0, -12, 0.5f, c.r * 0.5f);
    for (int i = 0; i < (int)g.kids.size() && !c.drift; i++) { Kid& k = g.kids[i]; if (!awake(k) || k.st == HIDE || k.st == RUSH || k.st == POTTY) continue; const float dx = k.x - c.x, dy = k.y - 32 - c.y;
      if (c.pillow) { if (std::fabs(dx) < c.r + 24 && std::fabs(dy) < c.r + 32) { if (k.st == CLING && k.hero >= 0) H2[k.hero].held = std::max(0, H2[k.hero].held - 1); k.hero = -1; if (k.mate >= 0) { g.kids[k.mate].mate = -1; k.mate = -1; } A::sfx("whump", 0.8f, pan(k.x)); g.got[c.by]++; if (!g.bonus) { k.st = BUBBLE; } plop(i, c.by); if (!c.big) { c.drift = true; c.t = 2.4f; } } continue; }
      if (dozing(k)) { if (std::fabs(dx) < c.r + 12 && std::fabs(dy) < c.r + 24) { wakeUp(k); c.drift = true; c.t = 1.4f; } continue; }
      if (k.kind == DE && !k.wild && !c.big) { const bool front = k.face * c.vx < 0; if (front && k.st == WALK && std::fabs(dy) < 54 && std::fabs(dx) < 150 && dx * c.vx > 0 && k.ground) { k.st = EARS; k.t = 0; k.vx = 0; if (g.talk < 2) { A::voice("de2"); g.talk = 7; } } if (std::fabs(dx) < c.r + 20 && std::fabs(dy) < c.r + 28) { if (front) { c.vx = -c.vx * 0.5f; c.drift = true; c.t = 0; A::sfx("boing", 0.45f, pan(c.x), 1.1f); say(k.x, k.y - 84, T("Can’t hear you!", "Ich hör nichts!"), "#ffb088", 24); if (!(g.hint & 64)) { g.hint |= 64; say(k.x, k.y - 120, T("Jump over him!", "Spring über ihn!"), CYAN, 24); } } else { sleepy(i, c.by, 0, true); c.drift = true; c.t = 1.2f; } } continue; }
      if (std::fabs(dx) < c.r + 20 && std::fabs(dy) < c.r + 28 && sleepy(i, c.by, 0, true) && !c.big) { c.drift = true; c.t = 1.4f; } }
    if (g.clock.on && std::fabs(g.clock.x - c.x) < c.r + 30 && std::fabs(g.clock.y - 34 - c.y) < c.r + 34) { if (c.big) { if (g.clock.stun <= 0) { g.clock.stun = 4; A::sfx("yawn2", 0.8f, 0, 0.7f); } } c.drift = true; c.t = 2; }
    Boss& b = g.boss; if (b.on && b.st < B_FLOAT && b.st != B_AWAY && std::fabs(b.x - c.x) < half(b) - 8 + c.r && c.y > b.y - tall(b) && c.y < b.y + 10) { soothe((c.big ? 0.065f : 0.016f) * (b.type == 6 ? 1.6f : b.type == 7 ? 1.6f : 1)); A::sfx("poof", 0.6f, pan(c.x)); burst(c.x, c.y, 5, 2, 70, 20); c.t = 99; }
    for (auto& p : g.shots) if (p.look != NOTE && p.look != HAND && p.look != BEAM && p.look != BRICK) if (U::dist2(p.x, p.y, c.x, c.y) < (c.r + 18) * (c.r + 18)) { p.t = 99; burst(p.x, p.y, 4, 4, 90, 6); }
    if (c.t < 90 && !c.drift && (c.t > reach || c.x < 44 || c.x > 1236)) { c.drift = true; c.t = 0; c.x = U::clamp(c.x, 50, 1230); }
  }
  if (g.bonus == 2 && heroes() == 2) for (auto& c : g.clouds) if (!c.drift) { Hero& o = H2[1 - c.by]; if (there(o) && o.shield <= 0 && std::fabs(o.x - c.x) < c.r + 18 && std::fabs(o.y - 32 - c.y) < c.r + 26) { bump(o, c.vx > 0 ? 220 : -220, -240, 0.45f); o.shield = 1.1f; A::sfx("whump", 0.9f, pan(o.x), 1.1f); A::sfx("giggle", 0.5f, pan(c.x), c.by ? 1.2f : 1); burst(o.x, o.y - 40, 10, 5, 190, 9); c.drift = true; c.t = 2.4f; } }
  g.clouds.erase(std::remove_if(g.clouds.begin(), g.clouds.end(), [](const Cloud& c) { return c.t > 2.8f; }), g.clouds.end());
  for (auto& q : g.giants) { const float a = q.t * 900; q.t += dt; const float b = q.t * 900; for (int i = 0; i < (int)g.kids.size(); i++) { Kid& k = g.kids[i]; const float d = std::fabs(k.x - q.x); if (d >= a - 20 && d < b && std::fabs(k.y - 34 - q.y) < 84 && sleepy(i, q.by, q.n, true)) q.n++; } if (g.clock.on && std::fabs(g.clock.x - q.x) < b && std::fabs(g.clock.y - 34 - q.y) < 100) g.clock.stun = 5; for (int s = -1; s <= 1; s += 2) part(2, q.x + s * b, q.y + U::rand(-40, 40), s * 60, -20, 0.6f, 44); }
  g.giants.erase(std::remove_if(g.giants.begin(), g.giants.end(), [](const Giant& q) { return q.t > 1.5f; }), g.giants.end());
}

/* ---------- things to pick up ---------- */
void take(Item& it, int q) {
  Hero& h = H2[q]; it.t = 99; if (it.what == DREAM) { const bool first = !dreamSeen(it.n); if (!Test::autoplay) dreamFound(it.n); eve.dreams++; if (g.bonus == 1) { g.got[q]++; A::sfx("dream", 0.55f, pan(it.x), 1 + 0.05f * (g.got[q] % 9)); points(q, it.x, it.y - 40, 100); burst(it.x, it.y - 20, 5, 0, 120, 7); return; } A::sfx("dream", 0.7f, pan(it.x), 1 + 0.06f * (eve.dreams % 5)); points(q, it.x, it.y - 40, first ? 1000 : 300); if (first) say(it.x, it.y - 74, std::string(T("New dream: ", "Neuer Traum: ")) + dreamName(it.n), PINK, 26); burst(it.x, it.y - 20, 8, 0, 130, 8); if (g.hint == 4) g.hint = 5; return; }
  if (it.what == LETTER) { eve.letters |= 1 << it.n; A::sfx("letter", 0.8f); points(q, it.x, it.y - 30, 500); if (eve.letters == 31) { eve.letters = 0; for (int p = 0; p < heroes(); p++) if (H2[p].st != OUT) eve.lives[p]++; say(640, 300, T("DREAM! An extra life!", "TRAUM! Ein Extraleben!"), YELLOW, 48); A::jingle("j_life", 1); burst(640, 300, 30, 0, 380, 14); } return; }
  A::sfx("item", 0.8f, pan(it.x)); burst(it.x, it.y - 20, 8, 0, 130, 8); const char* s = "";
  if (it.what == MILK) { h.milk = 22; s = T("Warm milk: bigger yawns!", "Warme Milch: größere Gähner!"); } if (it.what == SOCKS) { h.socks = 22; s = T("Woolly socks: faster!", "Wollsocken: schneller!"); } if (it.what == TEDDY) { h.teddy = true; s = T("Teddy looks after you!", "Teddy passt auf dich auf!"); }
  if (it.what == FEATHER) { h.feather = 22; s = T("Feather: hold jump to glide!", "Feder: Sprung halten und gleiten!"); } if (it.what == LAMP) { g.lamp = 20; s = T("Night light: everybody sleeps soundly!", "Nachtlicht: Alle schlafen tiefer!"); } if (it.what == PILLOW) { h.pillows = 5; s = T("Five pillows! Throw them!", "Fünf Kissen! Wirf sie!"); } if (it.what == BOTTLE) { eve.lives[q]++; s = T("Hot water bottle: an extra life!", "Wärmflasche: ein Extraleben!"); A::jingle("j_life", 0.9f); }
  if (it.what == BOX) { s = T("Music box: everybody yawns!", "Spieluhr: Alle gähnen!"); A::sfx("yawn_long", 1); everybody(640, 360, q, 2000, 2000, true); soothe(0.18f); for (int p = 0; p < heroes(); p++) { H2[p].yawn = 1.1f; } A::duck(0.25f); Main::later(2.2f, [] { A::duck(1); }); }
  say(it.x, it.y - 60, s, WHITE, 25); points(q, it.x, it.y - 30, 200);
}
void stepItems(float dt) {
  for (auto& it : g.items) {
    it.t += dt; if (it.what == LETTER) { it.y += it.vy * dt; it.x += std::sin(it.t * 2.2f) * 30 * dt; if (it.y < 130) it.vy = 0; if (it.t > 13) it.t = 99; }
    else { const float from = it.y; if (!it.ground) { it.vy = it.soft ? 100.f + (it.n % 5) * 14 : std::min(360.f, it.vy + 900 * g.grav * dt); if (it.soft) it.x += std::sin(it.t * 2.4f + it.n) * 40 * dt; if (g.wind != 0) it.x = U::clamp(it.x + g.wind * 70 * dt, 60, 1220); it.y += it.vy * dt; it.x = U::clamp(it.x + it.vx * dt, 60, 1220); if (it.vy > 0 && !it.soft) it.x += U::clamp(steer(it.x, it.y) - it.x, -190 * dt, 190 * dt); if (it.soft) { if (it.y > 684) { it.t = 99; burst(it.x, 670, 5, 2, 50, 20); } } else if (it.vy > 0) if (const Plat* p = under(it.x, from, it.y, 0, true)) { it.y = p->y; if (it.vy > 190) it.vy *= -0.35f; else { it.vy = it.vx = 0; it.ground = true; } } if (it.y > H + 60) { it.y = -20; if (it.soft) it.t = 99; } } if (it.t > (it.soft ? 9 : 15) && it.t < 90 && g.ph == PLAY) it.t = 99; }
    if (it.t < 90 && it.t > 0.25f) for (int q = 0; q < heroes(); q++) { Hero& h = H2[q]; if (there(h) && h.trap <= 0 && std::fabs(h.x - it.x) < 42 && std::fabs(h.y - 30 - (it.what == LETTER ? it.y : it.y - 24)) < 52) { take(it, q); break; } }
  }
  g.items.erase(std::remove_if(g.items.begin(), g.items.end(), [](const Item& i) { return i.t > 90; }), g.items.end());
  if (g.ph != PLAY || g.bonus) return; g.item -= dt; if (g.item < 0) { g.item = U::rand(19, 27); std::vector<const Plat*> firm; for (auto& p : g.plats) if (p.kind == FIXED) firm.push_back(&p); const Plat& p = *firm[(size_t)U::randi(0, (int)firm.size() - 1)]; bool low = false; for (int q = 0; q < heroes(); q++) low |= eve.lives[q] < 3; const bool up = g.level >= 14;
    const float r = U::random(); int w = r < 0.20f ? MILK : r < 0.38f ? SOCKS : r < 0.56f ? TEDDY : r < 0.68f ? FEATHER : r < 0.79f ? LAMP : r < 0.89f ? PILLOW : r < 0.95f ? BOX : BOTTLE; if (!up && (w == FEATHER || w == LAMP || w == PILLOW)) w = U::random() < 0.5f ? MILK : SOCKS; if (w == BOTTLE && !low) w = TEDDY; if (w == BOX && g.gift) w = MILK; if (w == PILLOW && g.boss.on) w = MILK; if (w == BOX) g.gift = true;
    const float x = U::rand(p.x0 + 30, p.x1 - 30); g.items.push_back({w, 0, x, p.y - 60, 0, 0, 0, false, false}); A::sfx("hug", 0.3f, 0, 1.5f); burst(x, p.y - 50, 8, 4, 120, 7); }
}

/* ---------- the alarm clock on two legs ---------- */
void stepClock(float dt) {
  if (g.boss.on || eve.kids || g.bonus) return; if (!g.clock.on) { if (g.left > 0) { g.left -= dt; if (g.left < 10 && !g.warned) { g.warned = true; say(640, 130, T("The candle is burning down!", "Die Kerze brennt herunter!"), "#ffb27a", 32); A::sfx("letter", 0.6f, 0, 0.6f); } return; } g.clock.on = true; g.clock.x = H2[0].x < 640 ? 1180 : 100; g.clock.y = -40; g.clock.ring = 1.4f; A::layers(""); A::music("clock", 0.9f); A::voice("clock"); g.talk = 6; }
  Clock& c = g.clock; c.t += dt; if (c.stun > 0) { c.stun -= dt; if (U::chance(0.04f)) part(1, c.x, c.y - 70, 12, -40, 1.4f, 22); return; } c.ring -= dt; if (c.ring < 0) { c.ring = 8; A::sfx("ring", 0.6f, pan(c.x)); for (auto& k : g.kids) if (k.st == BUBBLE && U::dist2(k.x, k.y, c.x, c.y) < 260 * 260) k.sleep = std::min(k.sleep, 1.2f); }
  int b = -1; float d = 1e9; for (int q = 0; q < heroes(); q++) if (there(H2[q])) { float e = U::dist2(H2[q].x, H2[q].y, c.x, c.y); if (e < d) { d = e; b = q; } } if (b < 0) return; const float v = std::min(165.f, 66 + c.t * 2.2f), dx = H2[b].x - c.x, dy = H2[b].y - c.y, l = std::sqrt(dx * dx + dy * dy) + 1; c.x += dx / l * v * dt; c.y += dy / l * v * dt; if (std::fabs(dx) > 8) c.face = dx > 0 ? 1 : -1; if (d < 46 * 46 && g.ph == PLAY) { const bool had = H2[b].shield > 0; caught(b, had ? nullptr : T("Rise and shine!", "Raus aus den Federn!")); if (!had) c.stun = 2; }
}

/* ---------- a player who is not there: for the tests ---------- */
static float stuck[2] = {0, 0}, spotX[2] = {0, 0}, spotY[2] = {0, 0}, lost[2] = {0, 0};
static void bot(int i, float dt) {
  Hero& h = H2[i]; h.l = h.r = h.d = false; bool j = false, f = false; if (h.st != OK) { h.pj = h.pf = false; h.f = h.fNow = h.j = h.jNow = false; return; } if (h.trap > 0) { h.jNow = std::fmod(g.time, 0.2f) < dt; return; }
  float gx = h.x, gy = h.y, best = 1e9; bool touch = false, hug = false, fire = false; const Kid* aim = nullptr; const Boss& b = g.boss; if (eve.players == 2 && H2[1 - i].st == CAUGHT) { gx = H2[1 - i].x; gy = H2[1 - i].y; hug = true; }
  if (!hug) {
    for (auto& k : g.kids) { float d = std::fabs(k.x - h.x) + std::fabs(k.y - h.y) * 2.2f + (i ? k.x < 640 : k.x > 640) * 120.f; if (k.st == BUBBLE && !(k.kind == TW && k.mate >= 0 && awake(g.kids[k.mate]))) { if (d * 0.7f < best) { best = d * 0.7f; gx = k.x; gy = k.y + 20; touch = true; aim = nullptr; } } else if (awake(k) && !dozing(k) && k.st != RUSH && k.st != POTTY && !(k.st == CRY) && d < best) { best = d; gx = k.x; gy = k.y; touch = k.st == HIDE; aim = &k; } }
    if (g.bonus == 1 || best > 1e8) for (auto& it : g.items) { const float tt = (h.y - 30 - it.y) / 105; if (it.soft && (it.ground ? std::fabs(it.y - h.y) > 10 : tt < 0 || std::fabs(it.x - h.x) / 200 > tt)) continue; float d = it.soft ? 400 * (it.ground ? 0.5f : tt) + 0.2f * std::fabs(it.x - h.x) : std::fabs(it.x - h.x) + std::fabs(it.y - h.y) * 2; if (d < best) { best = d; gx = it.x; gy = it.soft ? h.y : std::min(it.y, 690.f); touch = true; aim = nullptr; } }
    if (b.on && b.st < B_FLOAT && best > 400 && b.st != B_AWAY) { gx = b.x; gy = b.type == 7 ? b.y - 30 : b.y; touch = false; aim = nullptr; if (std::fabs(gx - h.x) < (b.type == 7 ? 190 : 330) && h.y - 36 > b.y - tall(b) && h.y - 36 < b.y + 10) { fire = true; gy = h.y; } } if (b.on && b.st == B_FLOAT && (!aim || std::fabs(aim->x - h.x) > 230 || std::fabs(aim->y - h.y) > 100)) { gx = b.x; gy = std::fabs(b.x - h.x) > 100 ? h.y : b.y - 120; touch = true; aim = nullptr; if (std::fabs(gx - h.x) < 110 && h.ground && U::random() < 0.2f) j = true; } }
  float dx = gx - h.x, dy = gy - h.y; bool away = false; h.feather = 0;
  for (auto& s : g.shots) if ((s.look == HAND || s.look == BEAM) && std::fabs(s.x - h.x) < 80 && s.t < 1.7f) { dx = h.x >= s.x ? 200 : -200; if (h.x > 1150) dx = -200; if (h.x < 120) dx = 200; dy = 0; fire = false; aim = nullptr; touch = true; } else if (s.look == NOTE && h.y > 640 && std::fabs(s.x - h.x) < 110 && (h.x - s.x) * s.vx > 0) j = true;
  if (fire && std::fmod(g.time * 2 + i * 0.4f, 1) < 0.5f) f = true;
  if (!touch && !hug && std::fabs(dy) < 50) { if (std::fabs(dx) < 110) { away = true; if (std::fabs(dx) < 90 && h.ground && U::random() < 0.06f) j = true; } else if (std::fabs(dx) < 250) { h.face = dx > 0 ? 1 : -1; } if (std::fabs(dx) < 260 && std::fmod(g.time * 1.7f + i * 0.5f, 1) < 0.4f) f = true; if (aim && aim->kind == DE) { if (std::fmod(g.time + i * 2, 4) < 2) f = true; } }
  if (aim && aim->kind == DE && !aim->wild && std::fabs(dy) < 130 && std::fabs(dx) < 190) {            // over her, turn round, yawn
    const bool seen = aim->face * (h.x - aim->x) > 0; h.l = dx < 0; h.r = dx > 0; f = false; j = false;
    if (seen) { if (aim->st == WALK && std::fabs(dx) > 120) f = true; if (std::fabs(dx) < 118) j = true; } else if (h.ground && std::fabs(dx) > 48) { h.face = dx > 0 ? 1 : -1; f = h.cool <= 0; if (f) h.l = h.r = false; } else if (h.ground) { std::swap(h.l, h.r); }
    h.jNow = j && !h.pj; h.j = j || h.vy < 0; h.fNow = f && !h.pf; h.f = f; h.pj = j; h.pf = f; return;
  }
  if (aim && aim->st == HIDE && std::fabs(dy) < 6 && std::fabs(dx) < 130) { if (h.ground && std::fabs(dx) > 40 && std::fabs(dx) < 100) j = true; }
  const float reach = g.grav < 1 ? 250.f : 135.f; int dir = away ? (dx > 0 ? -1 : 1) : std::fabs(dx) < 14 ? 0 : dx > 0 ? 1 : -1;
  const Plat* me = on(h.x, h.y); const bool lift = me && me->kind == MOVEY && dy < -40 && !touch; if (lift) { dir = 0; if (me->dy > 0 && me->y > me->by + me->amp * 0.8f && above(h.x, h.y, reach)) j = true; }
  else if (dy < -50 && h.ground) {                                   // the way up: under the next board, on a trampoline, or wherever a board comes by
    if (above(h.x, h.y, reach) || (touch && std::fabs(dx) < 60 && dy > -190)) { j = U::random() < 0.25f; if (b.on && !touch) dir = 0; } else { const Plat* p = nullptr; float d = 1e9; for (auto& q : g.plats) if (q.y < h.y - 30 && q.y > h.y - reach && q.solid) { const float e = std::fabs(U::clamp(h.x, q.x0 + 24, q.x1 - 24) - h.x) + (b.on ? 0 : 0.25f * std::fabs((q.x0 + q.x1) / 2 - gx)); if (e < d) { d = e; p = &q; } } float to = p ? U::clamp(h.x, p->x0 + 24, p->x1 - 24) : h.x; for (auto& t : g.tramps) if (!t.drum && std::fabs(t.y - h.y) < 4 && std::fabs(t.x - h.x) * 0.8f < d) { d = std::fabs(t.x - h.x); to = t.x; if (d < 26) j = true; } if (!p) for (auto& q : g.plats) if (q.kind == MOVEY && q.by - q.amp < h.y - 60) { const float e = std::fabs((q.x0 + q.x1) / 2 - h.x); if (e < d) { d = e; to = (q.x0 + q.x1) / 2; } } if (std::fabs(to - h.x) > 8) dir = to > h.x ? 1 : -1; else if (p) j = U::random() < 0.25f; }
  }
  if (dy > 50 && h.ground && std::fabs(dx) < 90 && !away) { h.d = true; j = U::random() < 0.2f; } if (!h.ground && h.vy < 0) { j = true; if (b.on && dy < -50 && !touch && above(h.x, h.y + 60, 200)) dir = 0; }
  for (auto& k : g.kids) if (dozing(k) && std::fabs(k.y - h.y) < 50 && std::fabs(k.x - h.x) < 96 && (k.x - h.x) * (dir ? dir : k.x - h.x) > 0) { j = true; if (std::fabs(k.x - h.x) < 60 && h.ground) dir = k.x > h.x ? -1 : 1; } for (auto& k : g.kids) if (dozing(k) && std::fabs(k.y - h.y) < 40 && std::fabs(k.x - h.x) < 260 && (k.x - h.x) * h.face > 0) f = false;
  if (dir > 0) h.r = true; if (dir < 0) h.l = true; if (away && f) { h.l = dx < 0; h.r = dx > 0; }
  stuck[i] += dt; if (std::fabs(h.x - spotX[i]) > 150 || std::fabs(h.y - spotY[i]) > 90) { spotX[i] = h.x; spotY[i] = h.y; stuck[i] = 0; } if (stuck[i] > 7) { lost[i] = U::rand(0.7f, 1.6f); stuck[i] = 0; spotY[i] = U::random() < 0.5f ? 1 : -1; } if (lost[i] > 0) { lost[i] -= dt; h.l = spotY[i] > 0; h.r = !h.l; if (U::random() < 0.05f) j = true; }
  h.jNow = j && !h.pj; h.j = j || h.vy < 0; h.fNow = f && !h.pf; h.f = f; h.pj = j; h.pf = f;
}
static bool latchJ[2] = {false, false}, latchF[2] = {false, false};
static void readKeys(bool latchOnly) {                                // two halves of the keyboard and two gamepads; alone, everything is yours
  static const std::initializer_list<const char*> L[2] = {{"KeyA"}, {"ArrowLeft"}}, R[2] = {{"KeyD"}, {"ArrowRight"}}, D[2] = {{"KeyS"}, {"ArrowDown"}}, J[2] = {{"KeyW"}, {"ArrowUp"}}, F[2] = {{"Space", "ShiftLeft"}, {"Enter", "ShiftRight", "NumpadEnter"}};
  for (int i = 0; i < heroes(); i++) {
    Hero& h = H2[i]; bool l = false, r = false, d = false, j = false, f = false;
    for (int s = 0; s < 2; s++) { if (eve.players == 2 && s != i) continue; l |= I::keyHeld(L[s]); r |= I::keyHeld(R[s]); d |= I::keyHeld(D[s]); j |= I::keyHeld(J[s]); f |= I::keyHeld(F[s]); latchJ[i] |= I::keyHit(J[s]); latchF[i] |= I::keyHit(F[s]); }
    for (int p = 0; p < (int)I::pads.size() && p < 2; p++) { if (eve.players == 2 && (I::pads.size() == 1 ? 1 : p) != i) continue; const auto& q = I::pads[p]; l |= q.buttons[14] || q.axes[0] < -0.4f; r |= q.buttons[15] || q.axes[0] > 0.4f; d |= q.buttons[13] || q.axes[1] > 0.6f; j |= q.buttons[0] || q.buttons[3]; f |= q.buttons[1] || q.buttons[2] || q.buttons[5]; latchJ[i] |= q.pressed.count(0) || q.pressed.count(3); latchF[i] |= q.pressed.count(1) || q.pressed.count(2) || q.pressed.count(5); }
    if (latchOnly) continue; h.l = l; h.r = r; h.d = d; h.jNow = latchJ[i] || (j && !h.pj); h.fNow = latchF[i] || (f && !h.pf); h.j = j || latchJ[i]; h.f = f || latchF[i]; h.pj = j; h.pf = f; latchJ[i] = latchF[i] = false;
  }
}

static void setMusic() {
  if (g.ph == LOST) return; int n = std::max(1, (int)g.kids.size()), down = 0; for (auto& k : g.kids) down += k.st == BED || k.st == FALL || k.st == BUBBLE; float f = (float)down / n; if (g.boss.on) f = g.boss.st >= B_FLOAT ? 1 : g.boss.tired * 0.8f; if (g.ph == COME || g.ph == MOVE) f = 0; if (g.bonus) f = g.ph == CLEAR ? 1 : 0; if (g.ph == CLEAR) f = 1;
  auto fade = [&](float a, float b) { return U::clamp(1 - (f - a) / (b - a), 0, 1); }; A::mix(fade(0.62f, 0.95f), fade(0.10f, 0.45f), fade(0.38f, 0.72f), 0.45f + 0.55f * fade(0.7f, 1), U::clamp((f - 0.30f) / 0.5f, 0, 1));
}
static void snores() {                                                // whoever sleeps breathes in on the first beat, and whistles out a note of the chord on the third
  const double b = A::beat(); const int n = (int)std::floor(b), bar = A::bar(); if (n == g.lastBeat || g.clock.on) return; g.lastBeat = n; const int in = n % bar, at = n / bar; int s = 0, tone[3]; if (!A::chord(b + 0.01, tone)) return; auto semi = [](int t) { return t > 6 ? t - 12 : t; };
  for (int i = 0; i < (int)g.kids.size(); i++) { Kid& k = g.kids[i]; if (k.st != BED && k.st != BUBBLE) continue; const int mine = s++; if (mine > 5 || (mine + at) % 2) continue; const float v = (k.st == BED ? 0.20f : 0.30f) / (1 + 0.25f * s); if (in == 0) A::sfx("snore", v, pan(k.x), std::exp2(semi(tone[0]) / 12.f) * (mine % 3 == 1 ? 2 : 1)); if (in == bar / 2 + (bar == 3)) { A::sfx("whistle", v * 0.8f, pan(k.x), std::exp2(semi(tone[mine % 3]) / 12.f) * (mine % 2 ? 1 : 0.5f)); part(1, k.x + 20, k.y - (k.st == BED ? 52 : 30), 12, -38, 1.7f, 22); } }
  if (g.boss.on && g.boss.st >= B_FLOAT) { if (in == 0 && at % 2 == 0) A::sfx("snore", 0.7f, 0, std::exp2(semi(tone[0]) / 12.f) * 0.5f); if (in == 2 && at % 2 == 0) { A::sfx("whistle", 0.4f, 0, std::exp2(semi(tone[2]) / 12.f) * 0.5f); part(1, g.boss.x + 70, g.boss.y - 200, 20, -50, 2.2f, 44); } }
}
static void chatter(float dt) { g.talk -= dt; if (g.talk > 0 || g.ph != PLAY) return; std::vector<int> v; for (int i = 0; i < (int)g.kids.size(); i++) if (g.kids[i].st == WALK) v.push_back(i); if (v.empty()) { g.talk = 2; return; } if (g.bonus) { A::sfx(U::random() < 0.5f ? "giggle" : "laugh", 0.35f); g.talk = U::rand(4, 7); return; } const Kid& k = g.kids[U::pick(v)]; static const char* const L[KINDS][2] = {{"th1", "th2"}, {"sc1", "sc1"}, {"de1", "de2"}, {"tw1", "tw2"}, {"su1", "su2"}, {"pi1", "pi1"}, {"ma1", "ma1"}, {"hi1", "hi1"}, {"sl1", "sl1"}, {"no1", "no2"}}; A::voice(L[k.kind][U::random() < 0.6f ? 0 : 1]); g.talk = k.kind == SL ? U::rand(6, 9) : U::rand(8, 13); }

/* ---------- a room from beginning to end ---------- */
static void tune(bool from) { A::music(""); A::layers(roomMusic(g.level)); if (from) setMusic(); }
static void start(int level, bool slid) {
  const Spot p0{H2[0].x, H2[0].y}, p1{H2[1].x, H2[1].y}; g = Game{}; g.level = level; build(level); for (int i = 0; i < 2; i++) { if (i < heroes() && eve.lives[i] <= 0) { H2[i] = Hero{}; H2[i].st = OUT; H2[i].y = -200; } else if (i < heroes()) place(i, true); latchJ[i] = latchF[i] = false; stuck[i] = lost[i] = 0; } was[0] = p0; was[1] = p1;
  int last = -1; for (int i = 0; i < (int)g.kids.size(); i++) if (g.kids[i].kind == TW) { if (last >= 0) { g.kids[i].mate = last; g.kids[last].mate = i; last = -1; } else last = i; }
  if (g.bonus == 2) { const int kinds = std::min(KINDS, 4 + floorOf(level)); for (int i = 0; i < 6 + 2 * heroes(); i++) { const Plat& p = g.plats[(size_t)i % g.plats.size()]; newKid('T', U::lerp(p.x0 + 40, p.x1 - 40, U::random()), p.y); g.kids.back().kind = i % kinds; g.kids.back().more = 99; } }
  g.total = (int)g.kids.size(); g.left = g.full = g.bonus ? 28 : 64 + 5 * g.total + level * 0.1f; g.boss.face = -1; if (g.boss.type == 7) g.boss.y = 700; g.hint = level == 0 && !Store::getBool("knows", false) ? 1 : 0; g.ph = slid ? MOVE : COME; paint(level);
}
static void finish() {
  g.ph = CLEAR; g.t = 0; g.clock.on = false; A::music(""); if (!g.boss.on) { A::layers(roomMusic(g.level)); setMusic(); } const int got = g.got[0] + g.got[1], pal = heroes();
  const float much = g.bonus == 1 ? 9.f + 4 * pal : 9.f + 5 * pal; if (g.bonus) g.stars = 1 | (got >= much ? 2 : 0) | (got >= much * 1.6f ? 4 : 0); else g.stars = 1 | (g.hits == 0 ? 2 : 0) | ((g.boss.on ? g.time < 100 : g.time < g.full * 0.62f) ? 4 : 0);
  const int bonus = eve.kids || g.boss.on || g.bonus ? 0 : (int)std::max(0.f, g.left) * 20; if (bonus) for (int i = 0; i < heroes(); i++) eve.score[i] += bonus; if (bonus) say(640, 376, std::string(T("Candle left: +", "Kerze übrig: +")) + U::fmt(bonus), "#ffd08a", 28);
  if (!g.boss.on && !g.bonus && g.level % 4 == 0) A::voice("asleep"); else if (g.bonus) { A::sfx("cheer", 0.7f); } Store::setBool("knows", true); if (!Test::autoplay) { earn(g.level, g.stars); reached(std::min(LEVELS - 1, g.level + 1)); }
}
struct Play : State {
  void enter(const Arg&) override { if ((Test::room || Test::autoplay || Test::two) && eve.score[0] + eve.score[1] == 0) newEvening(Test::two ? 2 : 1, Test::room); paused = false; tidy(); start(eve.level, false); tune(true); ahead(roomPic(std::min(LEVELS - 1, eve.level + 1))); if (g.boss.on && g.boss.type == 0) { A::voice("bo_story"); g.talk = 6; } Main::setCursor(false); }
  enum { GO = 1, AGAIN, HOME };
  void input(double) override {
    if (paused) { int c = clicked(); if (c == GO || I::hit("pause")) { paused = false; Main::setCursor(false); A::duck(1); I::pressed.clear(); } else if (c == AGAIN) { paused = false; A::duck(1); start(eve.level, false); tune(false); Main::setCursor(false); } else if (c == HOME) { paused = false; A::duck(1); Main::setState("floors"); } if (c >= 0) A::sfx("button", 0.8f); return; }
    if (I::hit("pause") || (!I::pads.empty() && I::pads[0].pressed.count(9)) || (I::pads.size() > 1 && I::pads[1].pressed.count(9))) { pauseGame(); return; } readKeys(true); if (g.ph == COME && g.t > 0.5f && (I::hit("confirm") || latchF[0] || latchF[1])) g.t = std::max(g.t, come() - 0.1f);
  }
  static float come() { bool fresh = false; for (int k = 0; k < KINDS; k++) fresh |= firstTime(g.level, k); return g.boss.on ? 2.4f : fresh ? 3.4f : 1.9f; }
  void update(double d) override {
    if (paused) return; PROF("update"); const float dt = (float)d; g.t += dt; if (g.ph == MOVE) { for (int i = 0; i < heroes(); i++) H2[i].dive = 0; if (g.t > 1.25f) { g.ph = COME; g.t = 0.4f; } else { setMusic(); return; } }
    g.time += dt; g.shake = std::max(0.f, g.shake - dt); g.hintT += dt; if (Test::autoplay) for (int i = 0; i < heroes(); i++) bot(i, dt); else readKeys(false);
    if (g.ph == COME && g.t > come()) { g.ph = PLAY; g.t = 0; }
    stepGear(dt); for (int i = 0; i < heroes(); i++) stepHero(i, dt); if (g.ph == LOST) { if (g.t > 3.2f) { if (Test::one) { std::printf("LEVEL %d LOST after %.0f s\n", g.level + 1, g.time); Test::done = true; } Main::setState("over"); return; } } for (int i = 0; i < (int)g.kids.size(); i++) stepKid(i, dt); stepClouds(dt); stepItems(dt); if (g.ph == PLAY) { stepClock(dt); } stepBoss(dt); stepShots(dt); chatter(dt); snores(); setMusic();
    for (auto& p : g.pops) p.t += dt; g.pops.erase(std::remove_if(g.pops.begin(), g.pops.end(), [](const Pop& p) { return p.t > 1.7f; }), g.pops.end()); for (auto& p : g.parts) { p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.look == 0 || p.look == 4 || p.look == 3) p.vy += 260 * dt; if (p.look == 6) p.vy += 620 * dt; if (p.look == 5) { p.vx *= 1 - 2.2f * dt; p.vy += (60 - p.vy) * 2.2f * dt; p.x += std::sin(p.t * 5 + p.size) * 30 * dt; } } g.parts.erase(std::remove_if(g.parts.begin(), g.parts.end(), [](const Part& p) { return p.t >= p.life; }), g.parts.end());
    int beds = 0; for (auto& k : g.kids) beds += k.st == BED; const float want = g.ph == CLEAR && !g.bonus ? 0.62f : g.bonus ? 0 : g.boss.on ? 0.25f * g.boss.tired : 0.30f * beds / std::max(1, (int)g.kids.size()); g.dark += U::clamp(want - g.dark, -dt * 0.5f, dt * (g.ph == CLEAR ? 0.4f : 0.22f)); if (g.hint == 3 && beds) { g.hint = 4; g.hintT = 0; }
    if (g.bonus && g.ph == PLAY) { g.left -= dt; g.rain -= dt; if (g.bonus == 1 && g.rain < 0 && g.left > 3) { g.rain = U::rand(0.55f, 0.95f) / (1 + 0.35f * (heroes() - 1)); g.items.push_back({DREAM, anyDream(floorOf(g.level), false), U::rand(90, 1190), 40, 0, 0, 0, false, true}); } if (g.left <= 0) { finish(); for (auto& it : g.items) it.t = std::max(it.t, 8.f); } }
    else if (g.ph == PLAY && beds == (int)g.kids.size() && (!g.boss.on || (g.boss.st == B_GONE && g.boss.t > 1.5f))) finish();
    if (g.ph == CLEAR && g.t > (g.boss.on ? 7.5f : g.bonus ? 4.6f : 3.7f)) leave();
  }
  void leave() {
    A::sfx("lamp", 0.9f); if (Test::autoplay) { std::printf("LEVEL %d done after %.0f s, score %d, lives %d %d, caught %d, stars %d, got %d\n", g.level + 1, g.time, eve.score[0] + eve.score[1], eve.lives[0], eve.lives[1], g.hits, (g.stars & 1) + (g.stars >> 1 & 1) + (g.stars >> 2), g.got[0] + g.got[1]); if (Test::one) { Test::done = true; Main::setState("title"); return; } }
    for (int i = 0; i < heroes(); i++) if (eve.players == 2 && eve.lives[i] <= 0) eve.lives[i] = 1; if (g.level == LEVELS - 1) { Main::setState("end"); return; } const bool up = floorOf(g.level + 1) != floorOf(g.level); eve.level = g.level + 1; eve.through = true; if (up || g.level == 98) { Main::setState("house"); return; } slide(); start(eve.level, true); tune(true); ahead(roomPic(std::min(LEVELS - 1, eve.level + 1))); if (g.boss.on && g.boss.type == 0) { A::voice("bommel"); g.talk = 6; }
  }
  bool layered() const override { return true; }
  uint32_t bands() const override { return paused || g.ph != PLAY ? 0x3FFFF : pop(); }
  uint32_t pop() const { uint32_t b = 0x7; auto add = [&](float y, float h) { for (int i = std::max(0, (int)((y - h) / 40)); i <= std::min(17, (int)((y + h) / 40)); i++) b |= 1u << i; }; for (auto& p : g.pops) add(p.y - p.t * 34, p.size); if (g.hint & 15) add(150, 40); if (touchUI) b |= 0x3C000; return b; }
  void scene(Canvas& c) override { PROF("scene"); drawScene(c); }
  void draw(Canvas& c) override {
    PROF("text"); if (g.ph == MOVE) return; for (auto& p : g.pops) { const float k = U::backOut(U::clamp(p.t / 0.22f, 0, 1)); c.globalAlpha(U::clamp((1.7f - p.t) / 0.4f, 0, 1)); label(c, p.s, p.x, p.y - p.t * 34, p.size * (p.t < 0.22f ? std::max(0.3f, k) : 1), p.color, Align::Center, 1100); c.globalAlpha(1); }
    for (int i = 0; i < heroes(); i++) { const float x = i ? 1252 : 28; const Align a = i ? Align::Right : Align::Left; label(c, U::fmt(eve.score[i]), x, 27, 30, WHITE, a); const int n = std::max(0, eve.lives[i]); for (int k = 0; k < std::min(n, 5); k++) { const float hx = i ? 1240 - k * 29 : 40 + k * 29; heart(c, hx, 57, 10); c.fillStyle(i ? "#ffb05c" : "#7fb2ff"); c.fill(); c.strokeStyle(DARK); c.lineWidth(3); c.stroke(); c.beginPath(); c.arc(hx - 4, 53, 2.2, 0, U::TAU); c.fillStyle(rgba(255, 255, 255, 0.8f)); c.fill(); } if (n > 5) label(c, "+" + std::to_string(n - 5), i ? 1240 - 5 * 29 + 12 : 40 + 5 * 29 - 12, 58, 20, WHITE, a);
      const Hero& h = H2[i]; float bx = i ? 1060 : 220; auto icon = [&](const char* p, float left) { fit(c, p, bx, 32, 34, 36, "h"); if (left > 0) { c.fillStyle(DARK); c.fillRect(bx - 17, 52, 34, 7); c.fillStyle(CYAN); c.fillRect(bx - 15, 54, 30 * U::clamp(left / 22, 0, 1), 3); } bx += i ? -44 : 44; }; if (h.milk > 0) icon("milk", h.milk); if (h.socks > 0) icon("socks", h.socks); if (h.feather > 0) icon("feather", h.feather); if (h.pillows > 0) icon("pillow", h.pillows * 4.4f); if (h.teddy) icon("teddy", 0); }
    const bool big = g.boss.on; if (big) { if (g.boss.st < B_FLOAT) { const std::string n = BOSSNAME[g.boss.type][!english]; std::string s = english ? n + " is getting sleepy" : n + " wird müde"; label(c, s, 640, 22, 24, PINK, Align::Center); c.beginPath(); c.roundRect(440, 40, 400, 20, 10); c.fillStyle(DARK); c.fill(); if (g.boss.tired > 0.01f) { c.beginPath(); c.roundRect(443, 43, std::max(14.f, 394 * g.boss.tired), 14, 7); c.fillStyle(linear(443, 0, 837, 0).stop(0, "#8fb4ff").stop(1, "#d79bff")); c.fill(); } c.beginPath(); c.roundRect(440, 40, 400, 20, 10); c.strokeStyle(WHITE); c.lineWidth(2.5); c.stroke(); } }
    else if (g.bonus) { const char* n = g.bonus == 1 ? "d_moon" : "pillow"; fit(c, n, 576, 32, 42, 40, "h"); label(c, heroes() == 2 ? std::to_string(g.got[0]) + " : " + std::to_string(g.got[1]) : std::to_string(g.got[0]), 660, 31, 36, YELLOW, Align::Center); label(c, std::to_string((int)std::ceil(std::max(0.f, g.left))), 760, 31, 30, g.left < 6 ? "#ff9a6a" : CYAN, Align::Center); }
    else { const char* w = T("DREAM", "TRAUM"); for (int i = 0; i < 5; i++) { const bool have = eve.letters >> i & 1; label(c, std::string(1, w[i]), 556 + i * 42, 27, 34, have ? YELLOW : "#6a5a9a", Align::Center); } label(c, std::to_string(g.level + 1), 492, 29, 24, PINK, Align::Center); if (!eve.kids) { const float u = U::clamp(g.left / g.full, 0, 1), x = 800, h = 8 + 26 * u; c.beginPath(); c.roundRect(x - 8, 52 - h, 16, h, 3); c.fillStyle("#fff1d0"); c.fill(); c.strokeStyle(DARK); c.lineWidth(2.5); c.stroke(); c.beginPath(); c.roundRect(x - 18, 51, 36, 7, 3); c.fillStyle("#e0a640"); c.fill(); c.stroke(); if (u > 0) { const float f = 1 + 0.14f * std::sin(g.time * 17) + 0.1f * std::sin(g.time * 29), y = 52 - h; c.beginPath(); c.moveTo(x, y - 17 * f); c.quadraticCurveTo(x + 9, y - 6, x, y - 1); c.quadraticCurveTo(x - 9, y - 6, x, y - 17 * f); c.fillStyle(u < 0.15f ? "#ff7a3a" : "#ffc84a"); c.fill(); c.lineWidth(2); c.stroke(); } else label(c, "!", x + 26, 36, 26, "#ff9a6a", Align::Center); } }
    if (g.ph == COME) intro(c);
    const int hint = g.hint & 15; if (g.ph == PLAY && hint && hint < 5 && !paused) { const char* s = hint == 1 ? (touchUI ? T("Yawn at them: the button with the cloud", "Gähn sie an: der Knopf mit der Wolke") : I::pads.empty() ? (eve.players == 2 ? T("Yawn at them: Space and Enter", "Gähn sie an: Leertaste und Enter") : T("Yawn at them: Space", "Gähn sie an: Leertaste")) : T("Yawn at them: button X or B", "Gähn sie an: Knopf X oder B")) : hint == 2 ? T("Yawning is catching. Wait for it …", "Gähnen steckt an. Abwarten …") : hint == 3 ? T("Jump against the bubble!", "Spring gegen die Blase!") : T("Catch the dream!", "Fang den Traum!"); label(c, s, 640, 150 + std::sin(g.time * 3) * 3, 30, CYAN, Align::Center, 900); }
    if (g.ph == CLEAR) { const std::string n = BOSSNAME[g.boss.type][!english]; label(c, big ? T("Good night, ", "Gute Nacht, ") + n + "!" : g.bonus ? (heroes() == 2 ? "Nick " + std::to_string(g.got[0]) + "   :   " + std::to_string(g.got[1]) + " Nuck" : std::to_string(g.got[0]) + (g.bonus == 1 ? T(" dreams caught!", " Träume gefangen!") : T(" pillows on target!", " Kissen im Ziel!"))) : T("Shhh … they are all asleep.", "Pssst … jetzt schlafen alle."), 640, 170, big ? 60 : 46, big || g.bonus ? YELLOW : CYAN, Align::Center, 1100);
      for (int s = 0; s < 3; s++) { const float a = g.t - 0.5f - s * 0.35f; if (a < 0) continue; const float k = U::backOut(U::clamp(a / 0.3f, 0, 1)) * (s == 1 ? 84 : 70); fit(c, g.stars >> s & 1 ? "star1" : "star0", 548 + s * 92, 240 + (s == 1 ? -4 : 4), k, k, "S" ); } }
    if (g.ph == LOST) label(c, eve.players == 2 ? T("Now the dormice are asleep …", "Jetzt schlafen die Bilche …") : T("Now the dormouse is asleep …", "Jetzt schläft der Bilch …"), 640, 300, 52, PINK, Align::Center, 1100);
    if (touchUI && !paused && g.ph != CLEAR) touchPad(c);
    if (paused) { c.fillStyle(rgba(14, 6, 44, 0.62f)); c.fillRect(0, 0, W, H); panel(c, 420, 170, 440, 384); label(c, T("SHORT NAP", "NICKERCHEN"), 640, 226, 48, YELLOW, Align::Center, 390); button(c, GO, 470, 280, 340, 64, T("Keep yawning", "Weitergähnen"), PRIMARY, true, 30); button(c, AGAIN, 470, 366, 340, 56, T("This room again", "Dieses Zimmer noch mal"), NORMAL, true, 25); button(c, HOME, 470, 444, 340, 56, T("To the house", "Zum Haus"), QUIET, true, 25); }
  }
  void touchPad(Canvas& c) { const float X[5] = {92, 228, 1052, 1188, 1236}, Y[5] = {628, 628, 640, 560, 96}; for (int i = 0; i < 4; i++) { c.beginPath(); c.arc(X[i], Y[i], 60, 0, U::TAU); c.fillStyle(rgba(20, 10, 60, 0.34f)); c.fill(); c.strokeStyle(rgba(255, 191, 230, 0.55f)); c.lineWidth(3); c.stroke(); if (i == 3) { fit(c, "cloud1", X[i], Y[i], 66, 50, "h"); continue; } c.save(); c.translate(X[i], Y[i]); c.rotate(i == 0 ? U::PI : i == 2 ? -U::PI / 2 : 0); c.beginPath(); c.moveTo(-16, -24); c.lineTo(24, 0); c.lineTo(-16, 24); c.closePath(); c.fillStyle(rgba(255, 250, 242, 0.7f)); c.fill(); c.restore(); } }
  void intro(Canvas& c) {
    std::vector<int> fresh; for (int k = 0; k < KINDS; k++) if (firstTime(g.level, k)) fresh.push_back(k); if (fresh.size() > 2) fresh.resize(2); const float k = U::backOut(U::clamp(g.t / 0.35f, 0, 1)), out = U::clamp((come() - g.t) / 0.25f, 0, 1), h = 176 + 104.f * fresh.size(); c.globalAlpha(out); c.save(); c.translate(640, 320); c.scale(std::max(0.05f, k), std::max(0.05f, k)); panel(c, -330, -h / 2, 660, h); const Level& L = LEVEL[g.level]; const bool big = g.boss.on; float y = -h / 2;
    label(c, big ? BOSSNAME[g.boss.type][!english] : g.bonus ? (english ? L.en : L.de) : roomName(g.level), 0, y + 66, 56, YELLOW, Align::Center, 600); text(c, std::to_string(g.level + 1) + " · " + floorName(floorOf(g.level)), 0, y + 24, 19, CYAN, Align::Center, 600, 560); text(c, g.bonus == 1 ? T("Catch as many as you can!", "Fang so viele, wie du kannst!") : g.bonus == 2 ? T("Throw with the yawn button!", "Wirf mit dem Gähnknopf!") : english ? L.en : L.de, 0, y + 124, 26, PINK, Align::Center, 600, 610);
    for (size_t i = 0; i < fresh.size(); i++) { const float yy = y + 160 + 104.f * i; c.beginPath(); c.roundRect(-306, yy, 612, 96, 16); c.fillStyle(rgba(255, 255, 255, 0.10f)); c.fill(); sprite(c, std::string(KP[fresh[i]]) + (fresh[i] == HI ? "_a" : "_walk1"), -250, yy + 88, 0.36f, 1); box(c, KIDTEXT[fresh[i]][!english], -190, yy + 8, 480, 80, 25, WHITE, Align::Left, true, 700); } c.restore(); c.globalAlpha(1);
  }
};
}  // namespace Sim
void newEvening(int players, int level) { eve = Evening{}; eve.players = players; eve.level = level; eve.kids = Store::getBool("kids", false); for (int& l : eve.lives) l = eve.kids ? 9 : 4; for (auto& h : Sim::H2) h = Sim::Hero{}; }
void pauseGame() { if (Main::state != "play" || paused || Sim::g.ph == Sim::LOST || Sim::g.ph == Sim::MOVE) return; paused = true; focus(1); Main::setCursor(true); A::duck(0.4f); }
void initPlay() { registerState("play", new Sim::Play); Test::info = [] { using namespace Sim; char b[200]; int bed = 0; for (auto& k : g.kids) bed += k.st == BED; std::snprintf(b, sizeof b, "level %d phase %d, %.0f s, %d/%d in bed, score %d %d, lives %d %d, caught %d, boss %.2f st %d", g.level + 1, (int)g.ph, g.time, bed, (int)g.kids.size(), eve.score[0], eve.score[1], eve.lives[0], eve.lives[1], g.hits, g.boss.tired, (int)g.boss.st); std::string o = b; std::snprintf(b, sizeof b, " hero %d at %.0f,%.0f dizzy %.2f trap %.1f boss %.0f,%.0f", (int)H2[0].st, H2[0].x, H2[0].y, H2[0].dizzy, H2[0].trap, g.boss.x, g.boss.y); o += b; for (auto& k : g.kids) if (k.st != BED) { std::snprintf(b, sizeof b, " [%s %d at %.0f,%.0f%s]", KP[k.kind], (int)k.st, k.x, k.y, k.wild ? " wild" : ""); o += b; } return o; }; }
}  // namespace GM
