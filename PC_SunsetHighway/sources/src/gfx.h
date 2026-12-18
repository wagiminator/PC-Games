// SUNSET HIGHWAY (native): sprites, landscapes and sky (counterpart of gfx.js and assets.js).
// The race is drawn into a 640 x 360 picture, as in the original, and blown up without smoothing.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "canvas.h"

namespace Gfx {
constexpr int LW = 640, LH = 360;

struct Glow { float gx, gy; Rgb col; float a; };
// a roadside sprite: its width in world units, lights at night, animation
struct SprDef { float ww = 1000; std::vector<Glow> glow; std::string anim; bool car = false; };
struct Spr {
  std::string key;
  const Img* img = nullptr;
  SprDef def;
  bool hidden = false;          // only there for the collisions (the posts beside a gate)
  const Img* frames[3] = {};    // cars: straight, a little and more of the left flank
  bool flipOk = true;           // scenery that may be mirrored
};

struct Theme {
  std::string key;
  BLRgba32 sky[2], ground[2], rumble[2], road[2], lane;
  const char* skyHex[2];
  std::string far, near;
  std::vector<std::pair<std::string, float>> sprites;
  std::string critter;
  float clouds = 0;
  bool stars = false, ash = false;
};

extern std::map<std::string, Theme> THEMES;
extern std::map<std::string, Img> bmp;   // every bitmap by name (sprites, people, title, radio, logo)
extern std::map<std::string, Spr> spr;   // the sprites the race places
const Img* B(const std::string& k);       // bitmap or nullptr
Spr* S(const std::string& k);             // sprite or nullptr
extern int deck[3];                       // first row of the car body in each player car frame

bool init(const std::string& dataDir);
// glow picture for a colour (radial gradient, 32 x 32)
const Img& tint(Rgb col);
// a fork sign with the names of the two next stages
Spr* forkSign(const std::string& key, const std::string& a, const std::string& b);
// a colour between two hex colours
BLRgba32 mix(const char* a, const char* b, float t);
// sky and panoramas; tod: 0 day, 1 sunset, 2 night
void drawSky(Canvas& g, const std::string& key, int tod, float horizon, float skyX, float t, float alpha = 1);
}  // namespace Gfx
