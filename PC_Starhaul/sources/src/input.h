// STARHAUL (native): keyboard, mouse and gamepad (counterpart of the input part of util.js). Keys are named like the
// browser's KeyboardEvent.code ("ArrowUp", "KeyW"), gamepad buttons are numbered like the browser's standard mapping
// (0 = A, 1 = B, 2 = X, 3 = Y, 4/5 = shoulders, 6/7 = triggers, 8 = Back, 9 = Start, 12-15 = D-pad).
#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <string>
#include <vector>

namespace Input {
struct Mouse {
  double x = 640, y = 360, nx = 0, ny = 0;  // nx, ny: distance from the centre of the screen, 1 = half its height
  int buttons = 0;                          // bit 0 left, 1 middle, 2 right
  bool clicked = false, rclicked = false, mclicked = false, moved = false, inside = false;
  int wheel = 0;
};
struct Pad {
  bool connected = false;
  double axes[4] = {0, 0, 0, 0}, values[17] = {};
  bool buttons[17] = {}, prev[17] = {};
  std::set<int> pressed;
  std::set<std::string> dir;
  double stick[4] = {-1, -1, -1, -1};
};
extern std::set<std::string> keys, pressed, rep;
extern std::vector<std::string> typed;  // characters typed in this frame (UTF-8)
extern Mouse mouse;
extern Pad pad;
extern std::string lastDevice;  // "mouse", "keyboard" or "pad"
extern bool invert;
extern std::vector<int> seq;    // the last gamepad buttons

void event(const SDL_Event& e, void (*toLogical)(float, float, Mouse&));
void poll(double dt);
bool hit(const std::string& action);
bool held(const std::string& action);
inline bool key(const std::string& code) { return pressed.count(code) > 0; }
inline bool padHit(int i) { return pad.pressed.count(i) > 0; }
void endFrame();
void clearHeld();
}  // namespace Input
