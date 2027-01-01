// NOT TIRED: the big ones. All of them hop, all of them get tired of yawns, and all of them end in a bubble that has to be pushed five times; what they do in between is their own.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "play.h"

namespace GM {
namespace Sim {
enum Pose { STAND = 0, JUMP, LAND, SHOUT, TIRED, YAWNS, FLOATS, ABED, DASHES };
const char* bossPic(int type, int pose) {
  static const char* const P[8][9] = {{"bo_stand", "bo_jump", "bo_land", "bo_shout", "bo_tired", "bo_yawn", "bo_float", "bo_bed", "bo_jump"}, {"wu_stand", "wu_jump", "wu_land", "wu_shout", "wu_tired", "wu_yawn", "wu_float", "wu_bed", "wu_jump"}, {"bl_stand", "bl_jump", "bl_land", "bl_shout", "bl_tired", "bl_yawn", "bl_float", "bl_bed", "bl_slide"},
    {"tr_stand", "tr_jump", "tr_land", "tr_shout", "tr_tired", "tr_yawn", "tr_float", "tr_bed", "tr_jump"}, {"wz_stand", "wz_jump", "wz_land", "wz_shout", "wz_tired", "wz_yawn", "wz_yawn", "wz_bed", "wz_jump"}, {"sc2_stand", "sc2_jump", "sc2_land", "sc2_shout", "sc2_tired", "sc2_yawn", "sc2_float", "sc2_bed", "sc2_jump"},
    {"pu_stand", "pu_shout", "pu_land", "pu_scare", "pu_laugh", "pu_yawn", "pu_float", "pu_bed", "pu_land"}, {"so_stand", "so_jump", "so_land", "so_shout", "so_tired", "so_yawn", "so_float", "so_bed", "so_jump"}}; return P[type][pose];
}
static const char* const LINE[8] = {"bo_story", "wu1", "bl1", "tr1", "wz1", "sc1b", "pu1", "so1"};
static void shoot(int look, float x, float y, float vx, float vy, int n = 0) { if (g.shots.size() < 40) g.shots.push_back({look, x, y, vx, vy, 0, n}); }
static void attack(Boss& b, int q) {                           // what comes out when the big one opens the mouth
  const int n = b.tired > 0.6f ? 3 : 4; const float soft = eve.kids ? 0.7f : 1; const Hero& h = H2[std::max(0, q)];
  switch (b.type) {
    case 0: for (int i = 0; i < n; i++) shoot(PAGE, b.x + b.face * 60, b.y - 190, b.face * (130.f + i * 105) * soft, -330.f - 40 * (i % 2)); A::sfx("page", 1, pan(b.x)); break;
    case 1: for (int i = 0; i < n; i++) shoot(BRICK, b.x + b.face * 70, b.y - 190, b.face * (150.f + i * 110) * soft, -420.f - 60 * (i % 2), i); A::sfx("whoosh", 0.9f, pan(b.x), 0.8f); break;
    case 2: for (int i = 0; i < n - 1; i++) shoot(FOAM, b.x + b.face * 90, b.y - 170 - i * 22.f, b.face * (170.f + i * 70) * soft, -60.f - i * 40); A::sfx("grow", 0.9f, pan(b.x), 1.2f); break;
    case 3: A::sfx("trumpet", 0.9f, pan(b.x)); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < n - 1; i++) shoot(NOTE, b.x + s * 100, 690, s * 300.f * soft, 0, i); break;
    case 4: A::voice("wz2"); g.talk = 7; for (int i = 0; i < n + 2; i++) shoot(POLLEN, b.x + b.face * 80, b.y - 170, b.face * (160.f + i * 95) * soft, U::rand(-170, 60)); for (int i = 0; i < heroes(); i++) if (there(H2[i]) && (H2[i].x - b.x) * b.face > 0) H2[i].vx += b.face * 420.f; break;
    case 5: A::sfx("star", 0.8f, pan(b.x), 1.2f); for (int i = 0; i < n + 2; i++) { const float a = -U::PI * (0.14f + 0.72f * (i + 0.5f) / (n + 2)); shoot(STAR, b.x, b.y - 180, std::cos(a) * 250 * soft, std::sin(a) * 300); } break;
    case 6: A::sfx("shadow", 1); shoot(HAND, U::clamp(h.x, 70, 1210), 0, 0, 0); if (b.tired > 0.3f) shoot(HAND, U::clamp(h.x + (h.x < 640 ? 260 : -260), 70, 1210), 0, 0, -0.45f); break;
    default: A::sfx("ray", 0.8f, pan(b.x)); for (int i = 0; i < 8; i++) { const float a = (i + U::rand(0, 0.5f)) * U::TAU / 8; shoot(SPARK, b.x, b.y - 120, std::cos(a) * 185 * soft, std::sin(a) * 185 * soft); } break;
  }
}
void stepBoss(float dt) {
  Boss& b = g.boss; if (!b.on) return; b.t += dt; b.flash -= dt; b.calm -= dt; const bool sun = b.type == 7, dot = b.type == 6; if (g.ph != PLAY && b.st != B_GONE) { if (sun && g.ph == COME) b.y = 430 + 260 * std::max(0.f, 1 - g.t / 1.6f); return; } if (b.st == B_GONE) { if (b.y < 690) b.y = std::min(690.f, b.y + 420 * dt); return; }
  const float pace = (b.tired > 0.66f ? 0.72f : b.tired > 0.33f ? 0.86f : 1) * (eve.kids ? 0.75f : 1), G = g.grav; const int q = nearest(b.x, b.y); auto go = [&](BS s) { b.st = s; b.t = 0; };
  if (b.st < B_FLOAT) { if (b.calm <= 0) b.tired = std::max(0.f, b.tired - dt * (sun ? 0.004f : 0.010f));
    if (b.tired >= 1 && (b.st == B_STAND || b.st == B_YAWN || b.st == B_SHOUT || b.st == B_LAND)) { go(B_FLOAT); b.vx = b.vy = 0; g.shots.clear(); for (auto& k : g.kids) if (k.st == CLING) { H2[k.hero].held = 0; k.st = WALK; k.hero = -1; k.wait = 6; } A::sfx("yawn_long", 1.2f, 0, dot ? 1.3f : 0.55f); say(640, 220, heroes() > 1 ? T("Push the bubble, all together!", "Schubst die Blase, alle zusammen!") : T("Push the bubble!", "Schubs die Blase!"), YELLOW, 38); } }
  switch (b.st) {
    case B_STAND: {
      if (q >= 0) b.face = H2[q].x > b.x ? 1 : -1;
      if (sun) { b.x += (640 + 400 * std::sin(g.time * 0.42f) - b.x) * dt * 1.5f; b.y += (430 + 60 * std::sin(g.time * 0.9f) - b.y) * dt * 2; }
      if (dot && q >= 0) { const float d = b.x - H2[q].x; if (std::fabs(d) < 330 && std::fabs(H2[q].y - b.y) < 90) { const float s = d > 0 ? 1.f : -1.f; b.face = (int)s; b.x += s * 120 * pace * dt; const Plat* p = on(b.x, b.y); if (!p) { b.x -= s * 130 * pace * dt; } b.x = U::clamp(b.x, 60, 1220); } }
      if (b.t > b.next / pace && q >= 0) { const float r = U::random(); if (b.tired > 0.4f && r < 0.22f) { go(B_YAWN); A::sfx("yawn_long", 1, pan(b.x), dot ? 1.2f : 0.6f); } else if (r < 0.58f) { go(B_SHOUT); if (b.said++ % 2 == 0 && b.type != 4) { A::voice(b.type == 0 && b.said % 4 == 3 ? "bo_then" : LINE[b.type]); g.talk = 5; } } else if (dot) go(B_AWAY); else { go(B_CROUCH); b.dashes = (b.type == 1 || b.type == 2) && U::random() < 0.55f; } } break; }
    case B_CROUCH: if (b.t > 0.55f / pace) {
        if (sun) { const int n = b.tired > 0.5f ? 2 : 1; for (int i = 0; i < n; i++) shoot(BEAM, q >= 0 ? U::clamp(H2[q].x + i * (H2[q].x < 640 ? 240 : -240), 60, 1220) : 640, 0, 0, 0); go(B_LAND); break; }
        if (b.dashes) { go(B_DASH); b.ty = b.type == 1 && q >= 0 ? U::clamp(H2[q].y + 60, 330, 690) : 690; b.vx = b.face * 540 * pace; if (b.type == 2) A::sfx("splash", 0.9f, pan(b.x)); else A::sfx("whoosh", 1, pan(b.x), 0.7f); break; }
        go(B_JUMP); b.vy = -860 * std::sqrt(G); b.vx = q >= 0 ? U::clamp((H2[q].x - b.x) / (1.25f / std::sqrt(G)), -360, 360) : 0; A::sfx("boing", 1, pan(b.x), 0.6f); } break;
    case B_DASH: b.y += U::clamp(b.ty - b.y, -900 * dt, 900 * dt); b.x += b.vx * dt; if (b.type == 2 && U::chance(0.5f)) part(6, b.x - b.face * 80, 680, -b.face * 120, -120, 0.7f, 7); else if (U::chance(0.4f)) part(2, b.x - b.face * 80, b.y - 90, -b.vx * 0.3f, 0, 0.5f, 24);
      if (b.x < 130 || b.x > 1150) { b.x = U::clamp(b.x, 130, 1150); if (b.type == 2 && b.dashes++ < 2) { b.vx = -b.vx; b.face = -b.face; A::sfx("boing", 0.7f, pan(b.x), 0.8f); } else { g.shake = 0.3f; A::sfx("thud", 0.9f, pan(b.x)); b.vx = -b.face * 60; b.vy = -120; go(B_JUMP); } } break;
    case B_JUMP: b.vy += 1400 * G * dt; b.y += b.vy * dt; b.x = U::clamp(b.x + b.vx * dt, 130, 1150); if (b.y >= 690 && b.vy > 0) { b.y = 690; go(B_LAND); g.shake = 0.5f; A::sfx("stomp", 1.1f, pan(b.x)); if (b.type == 2) A::sfx("splash", 0.7f, pan(b.x)); for (int i = 0; i < 14; i++) part(b.type == 2 ? 6 : 2, b.x + U::rand(-110, 110), 684, U::rand(-180, 180), U::rand(-160, 0), 0.8f, b.type == 2 ? 8 : 26); for (int i = 0; i < heroes(); i++) if (H2[i].ground && H2[i].y > 680 && H2[i].st == OK && std::fabs(H2[i].x - b.x) < 420) { H2[i].vy = -330; H2[i].ground = false; H2[i].dizzy = 0.3f; }
        if (b.type == 3) for (int s = -1; s <= 1; s += 2) shoot(NOTE, b.x + s * 90, 690, s * 250.f, 0, U::randi(0, 2));
        int n = 0; for (auto& k : g.kids) n += awake(k) || k.st == ARRIVE || k.st == YAWN || k.st == BUBBLE; static const char* const MORE = "TSHPMVNG"; if (n < 2 + (eve.players == 2) && g.kids.size() < 14) { const char c = b.tired < 0.35f || U::random() < 0.5f ? 'T' : b.type == 0 || b.type == 5 ? 'S' : MORE[b.type + 1]; newKid(c, b.x < 640 ? U::rand(860, 1180) : U::rand(100, 420), 690); g.kids.back().t = 0.3f; g.total++; } } break;
    case B_LAND: if (b.t > (sun ? 1.6f : 0.5f)) { go(B_STAND); b.next = U::rand(1.0f, 1.9f); } break;
    case B_SHOUT: if (b.t - dt < 0.45f && b.t >= 0.45f) attack(b, q); if (b.t > (dot ? 1.9f : 1.5f)) { go(B_STAND); b.next = U::rand(1.1f, 1.8f); } break;
    case B_YAWN: if (b.t > 2.0f) { go(B_STAND); b.next = 1.2f; } b.calm = std::max(b.calm, 0.5f); break;
    case B_AWAY: if (b.t - dt < 0.02f) A::sfx("switch", 0.8f, pan(b.x)); if (b.t - dt < 0.55f && b.t >= 0.55f) { std::vector<const Plat*> f; for (auto& p : g.plats) if (p.kind == FIXED && (q < 0 || std::fabs(p.y - H2[q].y) > 60 || p.x1 - p.x0 > 600)) f.push_back(&p); if (!f.empty()) { const Plat& p = *f[(size_t)U::randi(0, (int)f.size() - 1)]; for (int n = 0; n < 12; n++) { b.x = U::rand(p.x0 + 50, p.x1 - 50); if (q < 0 || std::fabs(b.x - H2[q].x) > 260) break; } b.y = p.y; }
        int n = 0; for (auto& k : g.kids) n += awake(k) || k.st == ARRIVE || k.st == YAWN || k.st == BUBBLE; if (n < 2 + (eve.players == 2) && g.kids.size() < 14 && U::random() < 0.6f) { newKid(U::random() < 0.5f ? 'T' : 'G', b.x < 640 ? U::rand(860, 1180) : U::rand(100, 420), 690); g.kids.back().t = 0.3f; g.total++; } } if (b.t > 1.1f) { A::sfx("switch", 0.7f, pan(b.x), 1.2f); go(B_STAND); b.next = U::rand(1.2f, 2.2f); } break;
    case B_FLOAT: {
      b.y += (600 - b.bumps * (dot ? 14 : 28) + std::sin(b.t * 1.6f) * 10 - b.y) * dt * 1.6f; b.x += (640 - b.x) * dt * 0.5f; const float R = dot ? 120 : 176; for (int i = 0; i < heroes(); i++) { Hero& h = H2[i]; if (h.st != OK || b.t < 1.2f || h.dizzy > 0) continue; const float dx = h.x - b.x, dy = h.y - 30 - (b.y - 120); if (dx * dx + dy * dy < R * R) { h.dizzy = 0.32f; h.vx = dx > 0 ? 330 : -330; h.vy = -260; h.charge = 0; b.bumps++; g.shake = 0.2f; A::sfx("boing", 1, pan(h.x), 0.7f + 0.12f * b.bumps); points(i, h.x, h.y - 90, 500); burst(h.x, h.y - 40, 8, 4, 190, 9);
          if (b.bumps >= 5) { A::sfx("plop", 1.6f, 0, 0.5f); A::sfx("cheer", 0.7f); burst(b.x, b.y - 120, 46, 4, 520, 13); burst(b.x, b.y - 120, 24, 0, 420, 15); go(B_GONE); b.vy = 0; points(i, b.x, b.y - 160, 10000); for (int d = 0; d < 8; d++) { const int n = anyDream(floorOf(g.level), d < 3); g.items.push_back({DREAM, n, U::clamp(b.x + U::rand(-60, 60), 80, 1200), b.y - 140, U::rand(-380, 380), U::rand(-620, -300), 0, false, false}); } for (auto& k : g.kids) { if (awake(k) || k.st == ARRIVE || k.st == YAWN) { if (k.st == CLING && k.hero >= 0) H2[k.hero].held = 0; k.hero = -1; k.st = BUBBLE; k.t = 1; k.r = 30; k.sleep = 99; k.y -= 30; } if (k.st == BUBBLE) { k.pop = U::rand(0.3f, 1.3f); k.by = i; k.mate = -1; } } A::voice(b.type == 7 ? "so2" : "bo_night"); g.talk = 9; break; } } } break; }
    default: break;
  }
  if (b.st < B_FLOAT && b.st != B_AWAY) for (int i = 0; i < heroes(); i++) { Hero& h = H2[i]; if (!there(h) || h.shield > 0 || h.dizzy > 0 || h.trap > 0) continue; const float ym = sun ? 40 : 0; if (std::fabs(h.x - b.x) < half(b) && h.y > b.y - tall(b) * 0.85f + ym && h.y - 60 < b.y - ym) { if (b.st == B_DASH || (b.st == B_JUMP && b.vy > 0 && h.y > b.y)) caught(i, T("Oops, squashed!", "Hoppla, plattgekuschelt!")); else { bump(h, h.x > b.x ? 470 : -470, -340, 0.5f); h.shield = 0.9f; A::sfx("boing", 0.9f, pan(h.x), 0.9f); } } }
}
void stepShots(float dt) {
  for (auto& p : g.shots) {
    p.t += dt; float reach = 30, tallness = 40; const char* how = nullptr; bool hurts = true;
    switch (p.look) {
      case PAGE: p.vy += 520 * dt; p.vx *= 1 - 0.3f * dt; p.x += (p.vx + std::sin(p.t * 5) * 50) * dt; p.y += std::min(p.vy, 150.f) * dt; if (p.y > 684) p.t = 99; how = T("... and then ... zzz", "... und dann ... zzz"); break;
      case BRICK: p.vy += 900 * dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.y > 676 && p.vy > 0) { if (p.n >= 10) p.t = 99; else { p.n += 10; p.vy *= -0.45f; p.y = 676; A::sfx("step", 0.8f, pan(p.x), 1.4f); } } how = T("Ouch, a brick!", "Autsch, ein Baustein!"); break;
      case FOAM: { const int q = nearest(p.x, p.y); if (q >= 0) { p.vx += U::clamp(H2[q].x - p.x, -60, 60) * dt * 1.2f; p.vy += U::clamp(H2[q].y - 34 - p.y, -60, 60) * dt * 1.4f; } p.vx *= 1 - 0.7f * dt; p.vy *= 1 - 0.7f * dt; p.x += p.vx * dt; p.y = std::min(650.f, p.y + p.vy * dt); reach = 44; tallness = 50; hurts = false; if (p.t > 7) { p.t = 99; A::sfx("pop", 0.3f, pan(p.x)); } break; }
      case NOTE: p.x += p.vx * dt; if (p.x < 30 || p.x > 1250) p.t = 99; reach = 24; tallness = 30; how = T("Out of tune!", "Schief getroffen!"); break;
      case POLLEN: p.vx *= 1 - 0.9f * dt; p.vy += (46 - p.vy) * dt * 1.5f; p.x += (p.vx + std::sin(p.t * 2 + p.x * 0.01f) * 30) * dt; p.y += p.vy * dt; if (p.y > 680) p.t = 99; hurts = false; break;
      case STAR: p.vy += 190 * dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.y > 690) p.t = 99; reach = 26; how = T("Starstruck!", "Sterne gesehen!"); break;
      case HAND: { if (p.vy < 0) { p.vy += dt; p.t = 0; continue; } if (p.t < 1.0f) continue; const float a = p.y; p.y = std::min(690.f, p.y + 1150 * dt); if (a < 690 && p.y >= 690) { g.shake = 0.35f; A::sfx("stomp", 0.9f, pan(p.x), 1.2f); } if (p.y >= 690 && p.t > 2.0f) p.t = 99; if (a >= 690) continue; reach = 54; tallness = 90; how = T("It was only a shadow ... zzz", "War nur ein Schatten ... zzz"); break; }
      case SPARK: p.x += p.vx * dt; p.y += p.vy * dt; if (p.x < 20 || p.x > 1260 || p.y < 60 || p.y > 700) p.t = 99; reach = 26; tallness = 32; how = T("Sunburn!", "Sonnenbrand!"); break;
      case BEAM: if (p.t - dt < 1.1f && p.t >= 1.1f) A::sfx("ray", 0.9f, pan(p.x), 0.8f); if (p.t > 1.75f) p.t = 99; else if (p.t >= 1.1f) for (int i = 0; i < heroes(); i++) if (there(H2[i]) && H2[i].shield <= 0 && std::fabs(H2[i].x - p.x) < 36 && !above(H2[i].x, H2[i].y, 700)) caught(i, T("Good morning!", "Guten Morgen!")); continue;
    }
    if (p.t < 90) for (int i = 0; i < heroes(); i++) { Hero& h = H2[i]; if (!there(h) || h.shield > 0 || h.trap > 0 || std::fabs(h.x - p.x) >= reach || std::fabs(h.y - 32 - (p.look == NOTE ? p.y - 22 : p.y)) >= tallness) continue;
      if (hurts) caught(i, how); else if (p.look == FOAM) { h.trap = 2.4f; h.charge = 0; A::sfx("grow", 0.8f, pan(h.x), 1.3f); say(h.x, h.y - 90, T("Blubb!", "Blubb!"), CYAN, 28); } else { bump(h, h.vx, -200, 0.9f); h.charge = 0; h.shield = 1.2f; A::sfx("squeak", 0.8f, pan(h.x), 0.8f); say(h.x, h.y - 90, T("Achoo!", "Hatschi!"), YELLOW, 30); } p.t = 99; break; }
  }
  g.shots.erase(std::remove_if(g.shots.begin(), g.shots.end(), [](const Shot& p) { return p.t > 90; }), g.shots.end());
}
}  // namespace Sim
}  // namespace GM
