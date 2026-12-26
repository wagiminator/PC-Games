// DINO HAVEN (native): isometric drawing – textured ground, water, fences, buildings, dinosaurs and guests
// (counterpart of js/render.js).
#pragma once
#include <array>
#include <functional>
#include <optional>
#include <string>
#include "canvas.h"
#include "sim.h"
struct SDL_Renderer;
struct SDL_FRect;

namespace DH {
namespace R {
struct Cam { double x = 0, y = 0, z = 1; };
extern Cam cam;
extern double flash;
extern int viewMode;
extern int hitK;
extern double gateOff[2];  // the road in the gate picture is not exactly in the middle of its plate

std::array<double, 2> iso(double i, double j);
std::array<double, 2> toScreen(double i, double j);
std::array<double, 2> toTile(double sx, double sy);
void centerOn(double i, double j);
void clampCam();

struct Ghost { double d; std::function<void(Canvas&)> draw; };
struct Opt {
  std::function<void(Canvas&, double)> under;
  std::optional<Ghost> ghost;
  const void* sel = nullptr;               // the selected dinosaur or guest
  const Sim::Building* selB = nullptr;
  int view = 0;
};
void draw(Canvas& c, double t, const Opt& opt = {});
void weather(Canvas& c, double t);
// floating text: col is a colour with the letter A where the alpha goes ("rgba(255,255,255,A)")
void text(double i, double j, const std::string& s, const std::string& col = "rgba(255,255,255,A)", double h = 0);
void puff(double i, double j);
void clearFx();
struct Pick { Sim::DP dino; Sim::GP guest; };
Pick pick(double sx, double sy);
bool spr(Canvas& c, const std::string& key, double x, double y, double s = 1, bool flip = false, double alpha = 1, double rot = 0);
void icon(Canvas& c, const std::string& key, double x, double y, double size);
void shadow(Canvas& c, double x, double y, double rx, double ry, double rot);
void tileDiamond(Canvas& c, double i, double j, double n = 1, double m = 1);
std::string dinoKey(const Sim::Dino& d);
// test hooks: time of the last ground build in ms and whether it was a full one
extern double profMs;
extern bool profFull;
extern bool fineAll;  // draw all pieces of the ground close up at once (test mode), not a few per frame
void rebuildGround();
// the background on the graphics card (main.cpp): gpu is set when a hardware renderer is there; gpuDraw draws what
// the last draw() left out, under the CPU picture
extern bool gpu;
bool gpuInit(SDL_Renderer* r);
void gpuReset();  // after a reset of the graphics card: make the textures again
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst);
bool gpuActive();
}  // namespace R
}  // namespace DH
