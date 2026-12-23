// STARHAUL (native): pictures of planets - reading WebP files, the painter of clouds and city lights, and the small
// turning planet of the menus (counterpart of planetworker.wjs and the second half of planet.js)
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "canvas.h"
#include "galaxy.h"

namespace SH {
// RGBA with straight alpha, top row first
struct Pic { int w = 0, h = 0; std::vector<uint8_t> px; bool ok() const { return !px.empty(); } };
Pic loadWebp(const std::string& file);
Img toImg(const Pic& p);                                     // for the 2D canvas
// red: clouds, green: city lights; the first row is the south pole
Pic paintAir(uint32_t seed, int w, int h, double clouds, double lights);
void loadPlanetIcons(const std::string& dir);                // the reduced maps, in the background
void dropPlanetIcons();
// false until the reduced maps are there
bool drawPlanet(Canvas& g, double x, double y, double r, const System& s, double t, double scale);
}  // namespace SH
