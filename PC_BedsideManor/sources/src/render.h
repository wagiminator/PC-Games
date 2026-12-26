// BEDSIDE MANOR (native): isometric drawing – floors, cut-away walls, furniture, people and their ailments
// (counterpart of js/render.js).
#pragma once
#include <array>
#include <functional>
#include <string>
#include "canvas.h"
#include "sim.h"
struct SDL_Renderer;
struct SDL_FRect;

namespace BM {
namespace R {
struct Cam { double x = 0, y = 0, z = 1; };
extern Cam cam;
extern bool showFx;

std::array<double, 2> iso(double i, double j);
std::array<double, 2> toScreen(double i, double j);
std::array<double, 2> toTile(double sx, double sy);
void centerOn(double i, double j);
void clampCam();

struct Opt {
  std::function<void(Canvas&)> under, over;
  std::function<bool(const Sim::Obj&)> fade;
  const Sim::Person* sel = nullptr;
};
void draw(Canvas& c, double t, const Opt& opt = {});
void invalidate();
void text(double i, double j, const std::string& s, const std::string& col = "#ffffff");
void clearFx();
Sim::PP pick(double sx, double sy);
int pickMouse(double sx, double sy);   // number of the mouse under the pointer, 0 = none
bool spr(Canvas& c, const std::string& key, double x, double y, double s = 1, bool flip = false, double alpha = 1);
void icon(Canvas& c, const std::string& key, double x, double y, double size);
void objDraw(Canvas& c, const Sim::Obj& o, double t, double z, double alpha = 1, const char* tint = nullptr);
void tileRect(Canvas& c, double i, double j, double w, double h, const std::string& col);
void tileOutline(Canvas& c, double i, double j, double w, double h, const std::string& col, double lw = 2);
// test hook: time of the last floor build in ms
extern double profMs;
// the floor on the graphics card (main.cpp): gpu is set when a hardware renderer is there; gpuDraw draws the grass and
// the floor under the CPU picture, which leaves them out
extern bool gpu;
bool gpuInit(SDL_Renderer* r);
void gpuReset();  // after a reset of the graphics card: make the textures again
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst);
bool gpuActive();
}  // namespace R
}  // namespace BM
