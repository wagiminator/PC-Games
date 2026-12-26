// KUMITE CROWN (native): keyboard for two players, two gamepads and the mouse (counterpart of the input part of util.js).
// Keys are named like the browser's KeyboardEvent.code, gamepad buttons numbered like the browser's standard mapping
// (0 A, 1 B, 2 X, 3 Y, 4 LB, 5 RB, 6 LT, 7 RT, 8 back, 9 start, 12-15 d-pad).
#pragma once
#include <SDL3/SDL.h>
#include <set>
#include <string>

namespace Input {
// buttons of a player's virtual pad
enum Btn : unsigned { LP = 1, HP = 2, LK = 4, HK = 8, S1 = 16, S2 = 32, START = 64, BACK = 128 };
struct Dirs { bool up = false, down = false, left = false, right = false; };
struct Player {
  Dirs h;
  unsigned held = 0, prevHeld = 0, pressed = 0;
  bool any = false;
  int repDir = -1;
  float repT = 0;
};
struct Pointer { float x = 0, y = 0; bool clicked = false, moved = false, valid = false; };

extern Player players[2];
extern Pointer pointer;
extern bool arrowsForP1;  // in one-player modes the arrow keys also move player 1
extern std::set<std::string> keys, pressedKeys;
extern std::string lastDevice;

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&));
void poll();
void endFrame();
void clearHeld();
bool key(const std::string& code);
// what is printed on the key that a US keyboard has as this letter (Z is Y on a German one); they count by their place
std::string label(char usLetter);
// menus: either player drives them; "up", "down", "left", "right" with key repeat, or empty
std::string menuDir(float dt);
std::string menuDirFor(int n, float dt);
bool confirm(int n = -1);
bool cancel(int n = -1);
}  // namespace Input
