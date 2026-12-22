// IRONFALL (native): keyboard, mouse and gamepad (counterpart of the input part of util.js). Keys are named like the
// browser's KeyboardEvent.code ("ArrowUp", "KeyW"), gamepad buttons numbered like the browser's standard mapping
// (0 = A, 1 = B, 2 = X, 3 = Y, 4-7 = shoulders and triggers, 9 = Start, 12-15 = D-pad).
#pragma once
#include <SDL3/SDL.h>
#include <deque>
#include <set>
#include <string>
#include <vector>

namespace Input {
enum class Device { keyboard, mouse, pad };
struct Mouse { float x = 640, y = 360; bool left = false, right = false, clicked = false, mclicked = false, moved = false, inside = false; int wheel = 0; };
struct Pad {
  bool connected = false;
  float axes[2] = {0, 0}, raxes[2] = {0, 0};
  bool buttons[17] = {}, prev[17] = {};
  std::set<int> pressed;
  std::set<std::string> dir;
  float stick[4] = {-1, -1, -1, -1};
};
extern std::set<std::string> keys, pressed, rep;  // held, just pressed, just pressed or repeating
extern std::vector<std::string> typed;            // characters typed in this frame (UTF-8)
extern std::deque<int> seq;                       // the last buttons of the gamepad
extern Mouse mouse;
extern Pad pad;
extern Device lastDevice;

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&));
void poll(float dt);
bool hit(const std::string& action);
bool held(const std::string& action);
bool stepHit(const std::string& action);  // for the rules: a press waits here until one step of the game has seen it
void stepDone();
bool any();  // any key, button or click
void endFrame();
void clearHeld();
}  // namespace Input
