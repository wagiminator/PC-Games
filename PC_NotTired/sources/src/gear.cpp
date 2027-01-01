// NOT TIRED: where one can stand, and what the rooms have to offer: boards that travel, break or keep time, trampolines, drums, the train, soap bubbles, the wind
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "play.h"

namespace GM {
namespace Sim {
const Plat* under(float x, float from, float to, float half, bool firm) { const Plat* b = nullptr; for (auto& p : g.plats) if (p.solid && (!firm || p.kind == FIXED) && x > p.x0 - half && x < p.x1 + half && from <= p.y + 0.5f && to >= p.y && (!b || p.y < b->y)) b = &p; return b; }
const Plat* above(float x, float y, float reach) { for (auto& p : g.plats) if (p.solid && x > p.x0 + 6 && x < p.x1 - 6 && p.y < y - 30 && p.y > y - reach) return &p; return nullptr; }
const Plat* on(float x, float y) { for (auto& p : g.plats) if (p.solid && std::fabs(p.y - y) < 2 && x > p.x0 - 12 && x < p.x1 + 12) return &p; return nullptr; }
/* beds and dreams do not fall through a hole in the floor: they are pulled over to the nearest firm board below them */
float steer(float x, float y) { float best = 1e9, to = x; for (auto& p : g.plats) { if (p.y < y || p.kind != FIXED) continue; const float n = U::clamp(x, p.x0 + 34, p.x1 - 34), d = std::fabs(n - x); if (d < best) { best = d; to = n; } } return to; }
void carry(float& x, float& y, bool ground) { if (!ground) return; for (auto& p : g.plats) if ((p.dx != 0 || p.dy != 0) && p.solid && std::fabs(y - (p.y - p.dy)) < 3 && x > p.x0 - p.dx - 12 && x < p.x1 - p.dx + 12) { x = U::clamp(x + p.dx, 42, 1238); y = p.y; return; } }
/* a trampoline under the feet, or the kettledrum when it is struck */
bool springs(float& vy, float x, float y, bool high) { for (auto& t : g.tramps) if (!t.drum && std::fabs(t.x - x) < 44 && std::fabs(t.y - y) < 3) { t.t = 0; vy = (high ? -965.f : -760.f) * std::sqrt(g.grav); A::sfx("tramp", 0.55f, pan(x), high ? 1.1f : 0.95f); return true; } return false; }

static void toss(float& vy, bool& ground, float v) { vy = v * std::sqrt(g.grav); ground = false; }
static void stepTrain(float dt) {
  Train& t = g.train; if (t.row < 0) return; Plat* w = nullptr; for (auto& p : g.plats) if (p.kind == WAGON) w = &p; if (!w) { Plat p; p.kind = WAGON; p.solid = false; p.y = t.y - 44; p.row = t.row; g.plats.push_back(p); w = &g.plats.back(); }
  w->dx = 0; if (!t.on) { const float a = t.wait; t.wait -= dt; if (a > 1.1f && t.wait <= 1.1f) A::sfx("toot", 0.8f, t.dir > 0 ? -0.8f : 0.8f); if (t.wait > 0) return; t.on = true; t.x = t.dir > 0 ? -70.f : 1350.f; w->solid = true; }
  const float d = t.dir * 185 * dt; t.x += d; w->x0 = t.dir > 0 ? t.x - 186 : t.x + 38; w->x1 = w->x0 + 148; w->dx = d; w->dy = 0; if (std::fmod(g.time, 0.5f) < dt) A::sfx("chug", 0.5f, pan(t.x), 1);
  for (int i = 0; i < heroes(); i++) { Hero& h = H2[i]; if (there(h) && h.ground && std::fabs(h.y - t.y) < 4 && std::fabs(h.x - t.x) < 52 && h.dizzy <= 0) { bump(h, t.dir * 260.f, -520, 0.45f); A::sfx("boing", 0.8f, pan(h.x), 1.1f); } }
  for (auto& k : g.kids) if (awake(k) && k.st != CLING && k.ground && std::fabs(k.y - t.y) < 4 && std::fabs(k.x - t.x) < 48) { toss(k.vy, k.ground, -560); k.vx = t.dir * 120.f; A::sfx("boing", 0.4f, pan(k.x), 1.4f); }
  if (t.x < -260 || t.x > 1540) { t.on = false; t.wait = U::rand(5, 7.5f); t.dir = -t.dir; w->solid = false; w->dx = 0; }
}
void stepGear(float dt) {
  /* the music keeps time for the boards and the drums; while the alarm clock rings, they go on by themselves */
  const double b = A::beat(); if (g.clock.on || b <= 0) g.beat += dt * 2.3f; else g.beat = (float)b; const int bar = std::max(2, A::bar()), now = (int)std::floor(g.beat / bar); const bool strike = now != g.lastBar; g.lastBar = now;
  for (auto& p : g.plats) {
    if (p.kind == MOVEX) { const float x = p.bx + p.amp * std::sin(g.time * U::TAU / p.per + p.phase), w = p.x1 - p.x0; p.dx = x - p.x0; p.x0 = x; p.x1 = x + w; }
    else if (p.kind == MOVEY) { const float y = p.by + p.amp * std::sin(g.time * U::TAU / p.per + p.phase); p.dy = y - p.y; p.y = y; }
    else if (p.kind == BEAT) { const float u = g.beat / bar / 2; const bool s = ((int)std::floor(u) & 1) == p.phase || g.ph != PLAY; if (s != p.solid && g.ph == PLAY) { if (s) A::sfx("letter", 0.14f, 0, p.phase ? 0.75f : 0.6f); p.t = 0; } p.solid = s; p.t += dt; }
    else if (p.kind == CRUMBLE) {
      if (p.t < 0) { p.t = std::min(0.f, p.t + dt); if (p.t == 0) { p.solid = true; A::sfx("item", 0.15f, pan((p.x0 + p.x1) / 2), 0.7f); } }
      else { bool load = false; for (int i = 0; i < heroes(); i++) load |= there(H2[i]) && H2[i].ground && std::fabs(H2[i].y - p.y) < 2 && H2[i].x > p.x0 - 12 && H2[i].x < p.x1 + 12; if (load) { if (p.t == 0) A::sfx("step", 0.9f, 0, 0.7f); p.t += dt; } else p.t = std::max(0.f, p.t - dt * 0.5f);
        if (p.t > 1.0f) { p.solid = false; p.t = -3.4f; A::sfx("crack", 0.8f, pan((p.x0 + p.x1) / 2)); for (float x = p.x0 + 20; x < p.x1; x += 44) part(2, x, p.y + 6, U::rand(-30, 30), 40, 0.7f, 18); } } }
    else if (p.kind == SOAP) { p.dy = (p.t > 0.001f ? -38.f : -64.f) * dt; p.dx = (g.wind * 46 + std::sin(g.time * 1.4f + p.phase) * 16) * dt; p.y += p.dy; p.x0 += p.dx; p.x1 += p.dx; for (int i = 0; i < heroes(); i++) if (there(H2[i]) && H2[i].ground && std::fabs(H2[i].y - p.y) < 4 && H2[i].x > p.x0 - 12 && H2[i].x < p.x1 + 12) p.t += dt; }
  }
  if (g.foam) { for (auto& p : g.plats) if (p.kind == SOAP && (p.y < 176 || p.t > 4.5f || p.x0 < 20 || p.x1 > 1260)) { p.solid = false; A::sfx("pop", 0.35f, pan(p.x0), 1.2f); burst((p.x0 + p.x1) / 2, p.y + 34, 8, 4, 130, 6); } g.plats.erase(std::remove_if(g.plats.begin(), g.plats.end(), [](const Plat& p) { return p.kind == SOAP && !p.solid; }), g.plats.end());
    int n = 0; for (auto& p : g.plats) n += p.kind == SOAP; g.foamT -= dt; if (g.foamT < 0 && n < 5) { g.foamT = U::rand(1.5f, 2.4f); Plat p; p.kind = SOAP; p.x0 = U::rand(110, 1090); p.x1 = p.x0 + 72; p.y = 712; p.phase = U::randi(0, 6); g.plats.push_back(p); } }
  for (auto& t : g.tramps) { t.t += dt; if (t.drum && strike && g.ph == PLAY) { t.t = 0; A::sfx("drum", 0.32f, pan(t.x), 0.9f); for (int i = 0; i < heroes(); i++) { Hero& h = H2[i]; if (there(h) && h.ground && std::fabs(h.x - t.x) < 46 && std::fabs(h.y - t.y) < 3) { toss(h.vy, h.ground, -950); h.coyote = 0; h.rise = 0.5f; } } for (auto& k : g.kids) if (awake(k) && k.ground && std::fabs(k.x - t.x) < 42 && std::fabs(k.y - t.y) < 3) toss(k.vy, k.ground, -720); } }
  stepTrain(dt);
  if (g.blow) { g.windT -= dt; const float to = g.blow == 2 ? (g.windT > 4.2f ? 1.f : g.windT > 3 ? 0.f : g.windT > 1.2f ? -1.f : 0.f) : g.windT > 2.2f ? (float)g.blow : 0.f; if (g.windT < 0) g.windT = g.blow == 2 ? 7.4f : 7; if (std::fabs(to) > 0.5f && std::fabs(g.wind) < 0.05f) A::sfx("gust", 0.5f, -to * 0.6f, 0.8f); g.wind += U::clamp(to - g.wind, -dt * 1.6f, dt * 1.6f); if (std::fabs(g.wind) > 0.4f && U::chance(0.35f)) part(7, g.wind > 0 ? U::rand(-60, 700) : U::rand(580, 1340), U::rand(110, 670), g.wind * U::rand(560, 800), 0, 0.9f, U::rand(36, 90)); }
  g.lamp = std::max(0.f, g.lamp - dt);
}
}  // namespace Sim
}  // namespace GM
