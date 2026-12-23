// STARHAUL (native): what the main loop and the test mode need from the screens
#pragma once
#include <string>
#include "flight.h"
#include "world.h"

namespace UI {
extern SH::World world;
extern SH::Flight* flight;
void init(const std::string& dataDir);
void shutdown();
bool flying();          // in flight and not paused
bool still();           // the 3D view does not move (pause, options, controls)
void pauseFlight();     // the window has lost the focus
bool typing();          // letters belong to a name or to the star map
bool preview(double* rect, std::string& ship, double& angle);  // the window onto the ship in the shipyard, logical pixels
// test runs
void openPause(); void openMap(); void shipyardRow(int i);
}  // namespace UI
