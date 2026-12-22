// IRONFALL (native): the look of the six worlds (themes.js)
#pragma once
#include <vector>
#include "canvas.h"
#include "phys.h"

namespace IR {
struct Liquid { uint32_t rgb, a, b, c; };
struct ThemeDef { uint32_t rock, edge, lit, top[4]; const char* kind; Liquid liquid; const char* amb; BLRgba32 fog; };
struct Mote { double x, y, t, life, s, vx, vy, ph; };
namespace Theme {
extern const ThemeDef THEMES[6];
void dirty(int x, int y);              // a tile has changed
void reset();                          // another map: forget the painted pieces
void ambient(std::vector<Mote>& list, const Level& lv, double camX, double camY, double vw, double vh, double dt);
inline int fieldOn(const Field& f, double t) { const double p = std::fmod(t + f.phase, 2.5); return p > 1.25 ? 2 : p > 0.75 ? 1 : 0; }
void drawBackground(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh);
void drawFalls(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t);
void drawCurrents(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t);
void drawTiles(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh);
void drawAmbient(Canvas& g, const std::vector<Mote>& list, const Level& lv);
void drawFans(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t);
void drawLive(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t, bool front, const Player& p);
void drawFields(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t);
void drawWater(Canvas& g, double t);
}
}  // namespace IR
