// IRONFALL (native): helpers shared by enemies.cpp and bestiary.cpp
#pragma once
#include "game.h"

namespace IR { namespace Foes {
using Gfx::Op;
using U::clamp;
using U::rand;
using U::sign;
using U::TAU;
struct Pal { uint32_t b, eye; const Tint* tint; };   // debris, light (eye or glow), colour of the world's own breed
const Pal& org();
const Pal& mech();
inline double wi() { return G::lv->stage->diff; }     // how hard the stage is, 0 to 4
inline bool metal() { return G::lv->stage->world == 3 || G::lv->stage->world == 4; }
inline double dx(const Enemy& e) { return G::player.x - e.x; }
inline double dy(const Enemy& e) { return G::player.y - 38 - (e.y - e.h / 2); }
inline double dist(const Enemy& e) { return U::hypot(dx(e), dy(e)); }
inline bool onScreen(const Enemy& e, double m = 0) { return e.x > G::cam.x - m && e.x < G::cam.x + G::vw + m && e.y > G::cam.y - m && e.y - e.h < G::cam.y + G::vh + m; }
inline void facePlayer(Enemy& e) { e.face = dx(e) > 0 ? 1 : -1; }
inline bool sees(const Enemy& e) { return G::sees(e.x, e.y - e.h / 2, G::player.x, G::player.y - 40); }
constexpr double FREE = 1e9;                          // walk: keep the speed it has
MoveRes walk(Enemy& e, double dt, double speed, bool edges = true);
void fly(Enemy& e, double dt);
void put(Canvas& g, const Enemy& e, const std::string& name, double x, double y, const Pal* pal, Op o = Op());
inline int fr(int n, double t) { const double f = std::fmod(t, 1); return (int)std::floor(std::fmod(f + 1, 1) * n); }
inline std::string nm(const char* s, int k) { return std::string(s) + std::to_string(k); }
inline bool even(double v) { return (int)std::floor(v) % 2 == 0; }
void add(const Def& d);
void bestiary();
// what an enemy is made of, in the order of the tables in the browser version
inline void body(Enemy& e, double hp, double w, double h, double r, double score, double dmg) { e.hp = hp; e.w = w; e.h = h; e.r = r; e.score = score; e.dmg = dmg; }
inline void toPlayer(Enemy& e) { e.face = dx(e) > 0 ? 1 : -1; e.onGround = false; }
} }  // namespace IR::Foes
