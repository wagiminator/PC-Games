// SHOULD BE GOING: keyboard, mouse and gamepad.
// Keys are named like the browser's KeyboardEvent.code ("ArrowUp", "KeyW", "Space"), gamepad buttons
// numbered like the browser's standard mapping (0 = A, 1 = B, 2 = X, 3 = Y, ... 8 = Select, 9 = Start, 12-15 = D-pad).
#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <string>
#include <vector>

namespace Input {
struct Mouse { float x = 640, y = 360; int buttons = 0; bool clicked = false, rclicked = false, mclicked = false, moved = false, inside = false; int wheel = 0; };
struct Pad {
  bool connected = false;
  float axes[2] = {0, 0};
  bool buttons[17] = {}, prev[17] = {};
  float values[17] = {};  // analog value of every button (triggers 6 and 7)
  std::set<int> pressed;
  std::set<std::string> dir;
  float stick[4] = {-1, -1, -1, -1};
};
// every connected gamepad on its own (two-player mode), the first two
struct PadState { float axes[2] = {0, 0}; bool buttons[17] = {}, prev[17] = {}; std::set<int> pressed; };
extern std::vector<PadState> pads;
extern std::set<int> fake;   // test mode: buttons held on a gamepad that is not there (20, 21: stick up, down; 99: only there)
extern std::set<std::string> keys, pressed, rep;
extern std::vector<std::string> typed;  // characters typed this frame
extern Mouse mouse;
extern bool touch;       // the pointer is a finger: there is no hovering, and nothing is under it after it has been lifted
extern Pad pad;
extern std::vector<std::string> seq;  // recent gamepad presses ("p12") for button sequences
extern std::string lastDevice;
// seconds on the clock of the event time stamps (SDL_GetTicksNS)
double now();

void init();
// window event; toLogical maps window pixels to logical coordinates
void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&));
void poll(float dt);
bool held(const std::string& action);
bool hit(const std::string& action);
bool keyHeld(std::initializer_list<const char*> codes);
bool keyHit(std::initializer_list<const char*> codes);
void endFrame();
void clearHeld();
void dropPress();        // the finger or button that is down now has done its work: it counts again after the next press
}  // namespace Input
