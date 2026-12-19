// STARLANE COMMAND (native): keyboard, mouse and gamepad (counterpart of the input part of util.js).
// Everything works with one pointer: the mouse, or a cursor that the gamepad stick moves. Keys are named like the
// browser's KeyboardEvent.code ("ArrowUp", "KeyW"), gamepad buttons numbered like the browser's standard mapping
// (0 = A, 1 = B, 2 = X, 3 = Y, 4/5 = shoulders, 8 = Select/Back, 9 = Start, 12-15 = D-pad).
#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <string>

namespace Input {
struct Mouse {
  float x = 640, y = 360;
  bool down = false, clicked = false, rclicked = false, released = false, moved = false, inside = true, mdown = false;
  int wheel = 0;
  float dragX = 0, dragY = 0, dragDist = 0, downX = 0, downY = 0, pinch = 1;
};
struct Pad {
  bool connected = false;
  float axes[2] = {0, 0}, rx = 0, ry = 0;
  bool buttons[17] = {}, prev[17] = {};
  std::set<int> pressed;
  std::set<std::string> dir;
  float stick[4] = {-1, -1, -1, -1};
};
extern std::set<std::string> keys, pressed, rep;
extern Mouse mouse;
extern Pad pad;
extern std::string lastDevice;  // "mouse", "keyboard" or "pad"

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&));
void poll(float dt);
bool hit(const std::string& action);
bool held(const std::string& action);
bool showCursor();  // the pointer is moved by the keyboard or the gamepad: the game draws it itself
void endFrame();
void clearHeld();
}  // namespace Input
