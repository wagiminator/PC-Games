// NOT TIRED: the children, ten kinds of them
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "play.h"

namespace GM {
namespace Sim {
const char* const KP[KINDS] = {"th", "sc", "de", "tw", "su", "pi", "ma", "hi", "sl", "no"};
static int inRow[2] = {0, 0}; static float rowAt[2] = {-9, -9};
void newKid(char c, float x, float y) { Kid k; static const char* const C = "TSDWHPMVNG"; for (int i = 0; i < KINDS; i++) if (C[i] == c) k.kind = i; k.tx = x; k.ty = y; k.x = x; k.y = -60; k.face = x < 640 ? 1 : -1; k.glass = (int)g.kids.size(); k.more = k.kind == SU ? U::rand(1, 2) : U::rand(3, 6); g.kids.push_back(k); }

static void dropLetter(float x, float y) { std::vector<int> miss; for (int i = 0; i < 5; i++) { bool have = eve.letters >> i & 1; for (auto& it : g.items) if (it.what == LETTER && it.n == i) have = true; if (!have) miss.push_back(i); } if (!miss.empty()) g.items.push_back({LETTER, U::pick(miss), x, y, 0, -46, 0, false, false}); }
void plop(int i, int by) {
  Kid& k = g.kids[i]; if (k.st != BUBBLE && !g.bonus) return; if (g.time - rowAt[by] > 0.8f || g.time < rowAt[by]) inRow[by] = 0; const int n = inRow[by]++; rowAt[by] = g.time; eve.tucked[by]++;
  A::sfx("plop", 1, pan(k.x), 1 + 0.1f * std::min(n, 8)); burst(k.x, k.y, 12, g.bonus ? 5 : 4, 210, 8); points(by, k.x, k.y - 50, std::min(6400, 200 << std::min(n, 5)));
  if (!g.bonus) { if (n == 1) dropLetter(k.x, k.y - 20); int d = anyDream(floorOf(g.level), U::random() < 0.75f); for (auto& it : g.items) if (it.what == DREAM && it.n == d) d = anyDream(floorOf(g.level), false); g.items.push_back({DREAM, d, k.x, k.y - 10, (k.x < 640 ? 1 : -1) * U::rand(20, 70), -330, 0, false, false}); k.y += 26; }
  k.st = FALL; k.t = 0; k.vy = -170; k.vx = 0; k.ground = false; k.dive = 0; if (g.bonus) return;
  for (int j = 0; j < (int)g.kids.size(); j++) { Kid& o = g.kids[j]; if (j != i && o.st == BUBBLE && o.pop < 0 && o.t > 0.5f && U::dist2(o.x, o.y, k.x, k.y - 26) < 104 * 104 && !(o.kind == TW && o.mate >= 0 && awake(g.kids[o.mate]))) { o.pop = 0.11f; o.by = by; } }
}
static float notice(const Kid& k) { return eve.kids ? 2.6f : k.wild ? 1.1f : 1.9f; }
static void catching(const Kid& k, int self) { for (int i = 0; i < (int)g.kids.size(); i++) if (i != self && awake(g.kids[i]) && U::dist2(k.x, k.y, g.kids[i].x, g.kids[i].y) < 150 * 150) sleepy(i, k.by, k.chain + 1); }
/* over the boards towards a place: along the board, up a storey now and then, down through the board; whoever does not know where to go strolls */
static void walk(Kid& k, float gx, float gy, bool go, float speed, bool keen, float dt) {
  fall(k, dt); k.think -= dt; if (g.wind != 0 && !k.ground) k.x += g.wind * 60 * dt; if (!k.ground) { k.x += k.vx * dt; return; } k.hop = false; if (springs(k.vy, k.x, k.y, false)) { k.ground = false; k.x += k.vx * dt; return; }
  if (k.think <= 0) {
    k.think = keen ? U::rand(0.10f, 0.25f) : U::rand(0.25f, 0.6f); const float dy = gy - k.y, up = keen ? 0.8f : 0.55f, down = keen ? 0.5f : 0.16f; if (go && std::fabs(dy) < 50 && std::fabs(gx - k.x) > 24) k.face = gx > k.x ? 1 : -1; else if (go && std::fabs(dy) >= 50 && U::random() < 0.10f) k.face = -k.face;
    if (go && dy < -50 && above(k.x, k.y, 135) && U::random() < up) { k.vy = -630 * std::sqrt(g.grav); k.vx = 0; k.hop = true; k.ground = false; } else if (go && dy > 50 && k.y < 680 && U::random() < down) { k.dive = 0.2f; k.vy = 40; k.ground = false; } else if (!go && U::random() < 0.05f) k.face = -k.face;
  }
  if (!k.ground) return; k.vx = k.face * speed; const Plat* p = on(k.x, k.y); const float nx = k.x + k.vx * dt;
  if (p && (nx < p->x0 - 6 || nx > p->x1 + 6) && nx > 46 && nx < 1234) { if (go && gy > k.y + 50) {} else if (U::random() < 0.45f) { k.vy = -430 * std::sqrt(g.grav); k.vx = k.face * std::max(speed, 130.f); k.hop = true; } else { k.face = -k.face; k.vx = -k.vx; } } k.x += k.vx * dt;
}
static void edge(Kid& k) { if (k.x < 46 || k.x > 1234) { k.x = U::clamp(k.x, 46, 1234); k.face = k.x < 640 ? 1 : -1; k.vx = k.face * std::fabs(k.vx); } }
static const Spot* pot(float x, float y, float reach, const Spot* but = nullptr) { const Spot* b = nullptr; float d = reach; for (auto& p : g.pots) if (&p != but && std::fabs(p.y - y) < 8 && std::fabs(p.x - x) < d) { d = std::fabs(p.x - x); b = &p; } return b; }

void stepKid(int i, float dt) {
  Kid& k = g.kids[i]; k.t += dt; k.wait -= dt; k.full -= dt; const float pace = (eve.kids ? 0.8f : 1) * (1 + 0.0022f * g.level); if (awake(k) && k.st != CLING) { carry(k.x, k.y, k.ground); k.x = U::clamp(k.x, 46, 1234); }
  switch (k.st) {
    case ARRIVE: { const float u = U::clamp(k.t / 1.7f, 0, 1), e = 1 - (1 - u) * (1 - u) * (1 - u); k.x = k.tx + std::sin(k.t * 3 + i) * 30 * (1 - e); k.y = U::lerp(-80 - 24.f * (i % 9), k.ty, e); if (u >= 1 && g.ph == PLAY) { k.st = WALK; k.t = 0; } break; }
    case CLING: { Hero& h = H2[k.hero]; k.x = h.x - h.face * 20; k.y = h.y - 8; k.face = h.face; k.ground = h.ground; break; }
    case EARS: fall(k, dt); if (k.t > 1.3f) { k.st = WALK; k.t = 0; k.behind = 0; } break;   // time enough to jump over her
    case DRINK: fall(k, dt); if (k.t > 0.9f) { k.st = WALK; k.t = 0; k.full = 3.2f; k.glass = (k.glass + 1) % std::max(1, (int)g.glasses.size()); } break;
    /* she draws a deep breath, and then no small yawn gets through, and whoever sleeps near by is woken */
    case CRY: fall(k, dt); if (k.t - dt < 0.8f && k.t >= 0.8f) { A::voice("ma2"); g.talk = 6; } if (k.t > 0.8f) { if (U::chance(0.5f)) for (int s = -1; s <= 1; s += 2) part(6, k.x + s * 20, k.y - 54, s * U::rand(40, 120), -150, 0.9f, 7); for (auto& c : g.clouds) if (!c.big && !c.drift && U::dist2(c.x, c.y, k.x, k.y - 36) < 125 * 125) { c.vx = (c.x > k.x ? 1 : -1) * 180.f; c.drift = true; c.t = 0.6f; A::sfx("boing", 0.3f, pan(c.x), 1.3f); } } if (k.t > 3.1f) { k.st = WALK; k.t = 0; k.more = U::rand(4.5f, 7); } break;
    case RUSH: {
      if (std::fabs(k.x - g.potty.x) < 16 && std::fabs(k.y - g.potty.y) < 5 && k.ground) { bool busy = false; for (auto& o : g.kids) busy |= o.st == POTTY; if (!busy) { k.st = POTTY; k.t = 0; k.vx = 0; k.x = g.potty.x; break; } }
      walk(k, g.potty.x, g.potty.y, true, 235, true, dt); edge(k); if (k.t > 9) { k.st = WALK; k.t = 0; k.calm = true; say(k.x, k.y - 90, T("False alarm.", "Falscher Alarm."), PINK, 24); } break; }
    case POTTY: fall(k, dt); if (k.t - dt < 0.7f && k.t >= 0.7f) { A::voice("pi2"); g.talk = 4; } if (k.t > 1.9f) { k.st = WALK; k.t = 0; k.calm = true; A::sfx("flush", 0.5f, pan(k.x)); say(k.x, k.y - 90, T("Ready for bed!", "Jetzt kann’s ins Bett gehen!"), PINK, 24); } break;
    case HIDE: {
      fall(k, dt); bool found = k.t > U::lerp(3.2f, 4.6f, (i % 3) / 2.f); for (int q = 0; q < heroes(); q++) if (there(H2[q]) && std::fabs(H2[q].x - k.x) < 44 && H2[q].y < k.y - 34 && H2[q].y > k.y - 92 && H2[q].vy > 0) { H2[q].vy = -430; k.st = REST; k.t = 0; k.more = U::rand(6, 8); A::sfx("pop", 0.7f, pan(k.x)); A::voice("hi2"); g.talk = 4; say(k.x, k.y - 104, T("Found you!", "Gefunden!"), YELLOW, 28); points(q, k.x, k.y - 130, 300); return; }
      if (found) { const Spot& o = g.pots[(size_t)U::randi(0, (int)g.pots.size() - 1)]; bool used = false; for (auto& z : g.kids) used |= &z != &k && z.st == HIDE && std::fabs(z.x - o.x) < 5; if (!used) { burst(k.x, k.y - 40, 6, 4, 120, 6); k.x = o.x; k.y = o.y; } k.st = REST; k.t = 0; k.more = U::rand(5, 8); A::sfx("pop", 0.6f, pan(k.x), 1.1f); burst(k.x, k.y - 50, 8, 4, 150, 7); if (g.talk < 3) { A::voice("hi2"); g.talk = 6; } } break; }
    case REST: fall(k, dt); if (k.t > (k.kind == SU ? 2.4f : 1.3f)) { k.st = WALK; k.t = 0; } break;            // the hero out of breath, the mushroom in a pot laughing
    case YAWN: fall(k, dt); if (k.t - dt < 0.40f && k.t >= 0.40f) { catching(k, i); if (g.boss.on && std::fabs(g.boss.x - k.x) < 260 && std::fabs(g.boss.y - k.y) < 260) { soothe(0.10f); say(g.boss.x, g.boss.y - tall(g.boss) - 25, T("catching!", "ansteckend!"), CYAN, 30); } } if (k.t > 0.95f) { k.st = BUBBLE; k.t = 0; k.r = 8; k.y -= 30; k.pop = -1; k.sleep = eve.kids ? 18 : 9.5f; k.vy = 0; k.bob = U::rand(6); A::sfx("grow", 0.45f, pan(k.x), U::rand(0.9f, 1.15f)); if (g.hint == 2) { g.hint = 3; g.hintT = 0; } } break;
    case BUBBLE: {
      k.r = std::min(44.f, k.r + 60 * dt); const float up = 118 + (i % 3) * 16.f; k.vy += (U::clamp((up - k.y) * 1.2f, -62, 40) - k.vy) * dt * 2; if (k.r < 30) k.vy = -14; k.y += k.vy * dt; const float mid = 640 + (i % 4 - 1.5f) * 110; k.vx += (U::clamp((mid - k.x) * 0.4f, -34, 34) * (k.y < 190 ? 1 : 0.15f) + g.wind * 60 - k.vx) * dt * 1.5f; k.x = U::clamp(k.x + k.vx * dt, 70, 1210);
      for (auto& o : g.kids) if (&o != &k && o.st == BUBBLE) { float dx = k.x - o.x, dy = k.y - o.y, d = std::sqrt(dx * dx + dy * dy) + 0.01f, w = k.r + o.r - 6; if (d < w) { k.vx += dx / d * 120 * dt; k.vy += dy / d * 60 * dt; } }
      float drain = g.lamp > 0 ? 0 : 1; for (auto& o : g.kids) { if (o.st == CRY && o.t > 0.8f && U::dist2(o.x, o.y, k.x, k.y) < 300 * 300) drain += 1.6f; if (o.kind == NO && o.st == WALK && (k.x - o.x) * o.face > 0 && std::fabs(k.x - o.x) < 300 && std::fabs(k.y - o.y + 30) < 30 + std::fabs(k.x - o.x) * 0.34f) drain += 1.6f; }
      const bool alone = k.kind == TW && k.mate >= 0 && awake(g.kids[k.mate]); k.sleep -= dt * drain; if (alone && k.sleep > 3.4f) k.sleep = 3.4f; if (k.kind == TW && k.mate >= 0 && !alone && k.sleep < 3.4f && g.kids[k.mate].st == YAWN) k.sleep = 9;
      if (k.pop >= 0) { k.pop -= dt; if (k.pop < 0) plop(i, k.by); } else if (k.sleep <= 0) wakeUp(k); break; }
    case FALL: k.x += U::clamp(steer(k.x, k.y) - k.x, -190 * dt, 190 * dt); fall(k, dt, 300, true); if (k.ground) { k.st = BED; k.t = 0; A::sfx("bed", 0.8f, pan(k.x), U::rand(0.92f, 1.08f)); for (int q = 0; q < 8; q++) part(2, k.x + U::rand(-34, 34), k.y - 4, U::rand(-50, 50), U::rand(-30, 0), 0.6f, 13); for (int pass = 0; pass < 6; pass++) for (auto& o : g.kids) if (&o != &k && o.st == BED && std::fabs(o.y - k.y) < 5 && std::fabs(o.x - k.x) < 62) { const Plat* p = on(k.x, k.y); float nx = o.x + (k.x >= o.x ? 64 : -64); if (p && nx > p->x0 + 30 && nx < p->x1 - 30) k.x = nx; else if (p) { nx = o.x + (k.x >= o.x ? -64 : 64); if (nx > p->x0 + 30 && nx < p->x1 - 30) k.x = nx; } } } break;
    case BED: break;
    case WALK: {
      const int q = nearest(k.x, k.y); float gx = k.x + k.face * 200, gy = k.y, speed = 92; bool go = false; k.more -= dt; auto after = [&](float v) { if (q >= 0 && k.wait <= 0) { gx = H2[q].x; gy = H2[q].y; go = true; } speed = v; }; const bool now = std::sin(g.time * 0.5f + i * 2.1f) > -0.25f;
      if (g.bonus) { speed = 120; gx = 640 + 520 * std::sin(g.time * 0.35f + i * 1.7f); gy = 210 + 120 * ((i + (int)(g.time / 5)) % 5); go = true; }
      else if (k.wild) { after(k.kind == SC || k.kind == MA ? 150.f : 172.f); k.air = false; }
      else switch (k.kind) {
        case TH: if (g.glasses.empty()) { if (now) after(104); break; } { auto& w = g.glasses[(size_t)k.glass % g.glasses.size()]; gx = w.x; gy = w.y; go = true; speed = k.full > 0 ? 165.f : 104.f; if (std::fabs(gx - k.x) < 16 && std::fabs(gy - k.y) < 6 && k.ground) { k.st = DRINK; k.t = 0; k.vx = 0; A::sfx("gulp", 0.5f, pan(k.x), 1.3f); return; } } break;
        case SC: after(84); break; case DE: if (now) after(98); speed = 98; break; case TW: if (now) after(124); speed = 124; break; case PI: if (now) after(96); speed = 96; break;
        case MA: after(74); if (k.more <= 0 && k.ground) { k.st = CRY; k.t = 0; k.vx = 0; A::sfx("sigh", 0.4f, pan(k.x), 1.4f); return; } break;
        case HI: { if (now) after(108); speed = 108; const Spot* p = k.more <= 0 && k.ground ? pot(k.x, k.y, 400) : nullptr; if (k.more <= 0 && !p && !g.pots.empty()) { const Spot& o = g.pots[(size_t)i % g.pots.size()]; gx = o.x; gy = o.y; go = true; } if (p) { gx = p->x; gy = p->y; go = true; speed = 150; if (std::fabs(p->x - k.x) < 12) { bool used = false; for (auto& z : g.kids) used |= z.st == HIDE && std::fabs(z.x - p->x) < 5; if (used) k.more = 3; else { k.st = HIDE; k.t = 0; k.x = p->x; k.vx = 0; A::sfx("pop", 0.5f, pan(k.x), 0.8f); if (g.talk < 2) { A::voice("hi1"); g.talk = 7; } return; } } } break; }
        /* she walks straight on over every edge, turns round at the wall, and lies down when she comes to an empty bed; who bumps into her wakes her */
        case SL: {
          fall(k, dt); if (k.ground) { k.vx = k.face * 66.f; k.x += k.vx * dt; } else k.x += k.vx * 0.5f * dt; edge(k); for (size_t b = 0; b < g.beds.size(); b++) if (std::fabs(g.beds[b].x - k.x) < 8 && std::fabs(g.beds[b].y - k.y) < 4) { k.st = BED; k.t = 0; k.x = g.beds[b].x; g.beds.erase(g.beds.begin() + (long)b); A::sfx("bed", 0.9f, pan(k.x)); A::sfx("dream", 0.6f, pan(k.x)); say(k.x, k.y - 90, T("All by herself!", "Ganz von allein!"), CYAN, 28); for (int h = 0; h < heroes(); h++) points(h, k.x + h * 60, k.y - 120, 1000); return; }
          if (g.ph == PLAY) for (int h = 0; h < heroes(); h++) if (there(H2[h]) && std::fabs(H2[h].x - k.x) < 30 && std::fabs(H2[h].y - k.y) < 46) { wakeUp(k); k.wait = 1; break; } return; }
        /* her torch lights the way: whom it meets she runs after, otherwise she looks where the last noise came from */
        case NO: { const bool seen = q >= 0 && (H2[q].x - k.x) * k.face > 0 && std::fabs(H2[q].x - k.x) < 300 && std::fabs(H2[q].y - k.y) < 60; if (seen) { after(142); if (k.behind <= 0) { A::sfx("squeak", 0.4f, pan(k.x), 1.3f); say(k.x, k.y - 90, "!", YELLOW, 34); } k.behind = 1.5f; } else { k.behind -= dt; speed = 62; if (now) { gx = g.noise; gy = q >= 0 ? H2[q].y : k.y; go = true; } } break; }
        case SU: {
          if (k.air) { if (k.more <= 0) { k.air = false; k.calm = true; k.vy = 60; break; } const float ty = q >= 0 ? U::clamp(H2[q].y - 20, 150, 640) : 360.f; k.vx += (k.face * 165.f * pace + g.wind * 60 - k.vx) * dt * 3; k.vy += (U::clamp((ty - k.y) * 0.8f, -80, 80) + std::sin(g.time * 3 + i) * 60 - k.vy) * dt * 2.5f; k.x += k.vx * dt; k.y = U::clamp(k.y + k.vy * dt, 130, 684); k.ground = false; edge(k); if (g.ph != PLAY) return; break; }
          if (k.ground && k.calm) { k.calm = false; k.st = REST; k.t = 0; k.vx = 0; return; } if (k.ground && k.more <= 0) { k.air = true; k.more = U::rand(5, 7.5f); k.vy = -260; k.ground = false; A::sfx("whoosh", 0.4f, pan(k.x), 1.3f); if (g.talk < 3) { A::voice(U::random() < 0.5f ? "su1" : "su2"); g.talk = 7; } } speed = 60; break; }
        default: break; }
      speed *= pace; if (k.kind == SU && k.air) break;
      /* whoever gets behind the defiant one has a moment before she notices: she stops, wonders where everybody is, and only then turns round */
      if (k.kind == DE && !g.bonus) { bool lost = false; if (q >= 0 && std::fabs(H2[q].y - k.y) < 130 && std::fabs(H2[q].x - k.x) < 330 && (H2[q].x - k.x) * k.face < 0) { k.behind += dt; lost = k.behind < notice(k); if (!lost) { k.behind = 0; k.face = -k.face; k.think = 0.5f; } } else if (k.ground) k.behind = 0; if (lost) { fall(k, dt); if (!k.ground) k.x += k.vx * dt; else k.vx = 0; edge(k); break; } }
      walk(k, gx, gy, go, speed, false, dt); edge(k); break; }
  }
  if (g.bonus && k.st == BED && k.t > 2.2f && g.ph == PLAY) { const int kind = k.kind; burst(k.x, k.y - 30, 6, 1, 60, 16); k = Kid{}; k.kind = kind; k.tx = U::rand(100, 1180); const Plat& p = g.plats[(size_t)U::randi(0, (int)g.plats.size() - 1)]; k.tx = U::rand(p.x0 + 30, p.x1 - 30); k.ty = p.y; k.x = k.tx; k.y = -60; k.face = U::random() < 0.5f ? 1 : -1; k.more = 99; return; }
  if (g.bonus || g.ph != PLAY) return;
  if (awake(k) && k.st != CLING && k.st != HIDE && k.st != RUSH && k.st != POTTY && !dozing(k)) for (int q = 0; q < heroes(); q++) { Hero& h = H2[q]; if (!there(h) || h.trap > 0) continue; if (std::fabs(h.x - k.x) > 40 || std::fabs(h.y - k.y) > 46) continue;
    if (k.kind == SC && !k.wild) { if (h.held < 3 && k.wait <= 0) { k.st = CLING; k.hero = q; k.t = 0; h.held++; A::voice("sc2"); g.talk = 6; } } else if (k.st == REST && k.kind == SU) continue; else if (h.shield <= 0 && !(k.kind == DE && !k.wild && (k.behind > 0 || k.st == EARS) && (h.x - k.x) * k.face < 0)) { caught(q, k.wild ? nullptr : T("Play with me!", "Spiel mit mir!")); k.vy = -300; k.ground = false; k.wait = 1.2f; } }
  if (k.st == BUBBLE && k.t > 0.45f) for (int q = 0; q < heroes(); q++) { Hero& h = H2[q]; if (!there(h) || h.trap > 0) continue; const float dx = h.x - k.x, dy = h.y - 30 - k.y; if (dx * dx + dy * dy > (k.r + 24) * (k.r + 24)) continue;
    const bool lone = k.kind == TW && k.mate >= 0 && awake(g.kids[k.mate]); if ((h.j && h.vy > 30 && h.y < k.y + 4) || lone) { if (h.vy > 0) h.vy = (lone && !h.j ? -260.f : -610.f) * std::sqrt(g.grav); k.vy += 70; k.vx += dx > 0 ? -60 : 60; if (lone && k.wait <= 0) say(k.x, k.y - 60, T("Not without her twin!", "Nicht ohne ihren Zwilling!"), "#d8ff8a", 22); k.wait = 1; A::sfx("boing", 0.5f, pan(k.x), 1.3f); } else plop(i, q); break; }
}
}  // namespace Sim
}  // namespace GM
