// KUMITE CROWN (native): input for two players (counterpart of the input part of util.js; no touch screen)
#include "input.h"
#include <cmath>
#include <map>
#include <vector>

namespace Input {
Player players[2];
Pointer pointer;
bool arrowsForP1 = true;
std::set<std::string> keys, pressedKeys;
std::string lastDevice = "keyboard";
static SDL_Gamepad* pads[2] = {nullptr, nullptr};

/* Player 1: WASD + U I J K O L, or the arrow keys when no second keyboard player is set.
   Player 2: arrow keys + Numpad 4 5 1 2 6 3 (or the second gamepad). */
struct KeyMap { std::vector<std::string> up, down, left, right, lp, hp, lk, hk, s1, s2, start; };
static const KeyMap KEYMAP[2] = {
  {{"KeyW"}, {"KeyS"}, {"KeyA"}, {"KeyD"}, {"KeyU"}, {"KeyI"}, {"KeyJ"}, {"KeyK"}, {"KeyO"}, {"KeyL"}, {"Enter", "Space"}},
  {{"ArrowUp"}, {"ArrowDown"}, {"ArrowLeft"}, {"ArrowRight"}, {"Numpad4", "Comma"}, {"Numpad5", "Period"}, {"Numpad1", "KeyM"}, {"Numpad2", "KeyN"},
   {"Numpad6", "Slash"}, {"Numpad3", "KeyB"}, {"NumpadEnter", "Backspace"}},
};

std::string label(char us) {
  SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)(SDL_SCANCODE_A + (us - 'A')), SDL_KMOD_NONE, false);
  return std::string(1, k >= SDLK_A && k <= SDLK_Z ? (char)('A' + (k - SDLK_A)) : us);
}

// SDL scancode -> KeyboardEvent.code
static std::string codeOf(SDL_Scancode sc) {
  if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return std::string("Key") + (char)('A' + (sc - SDL_SCANCODE_A));
  if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return std::string("Digit") + (char)('1' + (sc - SDL_SCANCODE_1));
  if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9) return std::string("Numpad") + (char)('1' + (sc - SDL_SCANCODE_KP_1));
  if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F12) return "F" + std::to_string(1 + (sc - SDL_SCANCODE_F1));
  switch (sc) {
    case SDL_SCANCODE_0: return "Digit0";
    case SDL_SCANCODE_KP_0: return "Numpad0";
    case SDL_SCANCODE_UP: return "ArrowUp";
    case SDL_SCANCODE_DOWN: return "ArrowDown";
    case SDL_SCANCODE_LEFT: return "ArrowLeft";
    case SDL_SCANCODE_RIGHT: return "ArrowRight";
    case SDL_SCANCODE_SPACE: return "Space";
    case SDL_SCANCODE_RETURN: return "Enter";
    case SDL_SCANCODE_KP_ENTER: return "NumpadEnter";
    case SDL_SCANCODE_ESCAPE: return "Escape";
    case SDL_SCANCODE_BACKSPACE: return "Backspace";
    case SDL_SCANCODE_TAB: return "Tab";
    case SDL_SCANCODE_COMMA: return "Comma";
    case SDL_SCANCODE_PERIOD: return "Period";
    case SDL_SCANCODE_SLASH: return "Slash";
    case SDL_SCANCODE_LSHIFT: return "ShiftLeft";
    case SDL_SCANCODE_RSHIFT: return "ShiftRight";
    default: return "";
  }
}

void clearHeld() { keys.clear(); }

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&)) {
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      bool ctrlKey = e.key.scancode == SDL_SCANCODE_LCTRL || e.key.scancode == SDL_SCANCODE_RCTRL;
      if (((e.key.mod & SDL_KMOD_CTRL) && !ctrlKey) || (e.key.mod & (SDL_KMOD_GUI | SDL_KMOD_ALT))) return;
      std::string c = codeOf(e.key.scancode);
      if (c.empty()) return;
      if (!e.key.repeat) { keys.insert(c); pressedKeys.insert(c); }
      lastDevice = "keyboard";
      break;
    }
    case SDL_EVENT_KEY_UP: { std::string c = codeOf(e.key.scancode); if (!c.empty()) keys.erase(c); break; }
    case SDL_EVENT_WINDOW_FOCUS_LOST: clearHeld(); break;
    case SDL_EVENT_MOUSE_MOTION:
      toLogical(e.motion.x, e.motion.y, pointer.x, pointer.y);
      pointer.moved = true; pointer.valid = true;
      break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      toLogical(e.button.x, e.button.y, pointer.x, pointer.y);
      if (e.button.button == SDL_BUTTON_LEFT) pointer.clicked = true;
      pointer.valid = true;
      lastDevice = "mouse";
      break;
    case SDL_EVENT_GAMEPAD_REMOVED:
      for (auto& p : pads) if (p && SDL_GetGamepadID(p) == e.gdevice.which) { SDL_CloseGamepad(p); p = nullptr; }
      break;
    default: break;
  }
}

// the first two gamepads: player 1 takes the first, player 2 the second
static void openPads() {
  int n = 0;
  SDL_JoystickID* ids = SDL_GetGamepads(&n);
  for (int i = 0; ids && i < n; i++) {
    bool used = false;
    for (auto p : pads) if (p && SDL_GetGamepadID(p) == ids[i]) used = true;
    if (used) continue;
    for (auto& p : pads) if (!p) { p = SDL_OpenGamepad(ids[i]); break; }
  }
  SDL_free(ids);
  if (!pads[0] && pads[1]) { pads[0] = pads[1]; pads[1] = nullptr; }
}

static bool hasAny(const std::vector<std::string>& l) { for (auto& k : l) if (keys.count(k)) return true; return false; }

void poll() {
  if (!pads[0] || !pads[1]) openPads();
  for (int n = 0; n < 2; n++) {
    Player& P = players[n];
    P.prevHeld = P.held;
    unsigned held = 0;
    Dirs h;
    const KeyMap& km = KEYMAP[n];
    h.up = hasAny(km.up); h.down = hasAny(km.down); h.left = hasAny(km.left); h.right = hasAny(km.right);
    if (n == 0 && arrowsForP1) {
      const KeyMap& k2 = KEYMAP[1];
      h.up |= hasAny(k2.up); h.down |= hasAny(k2.down); h.left |= hasAny(k2.left); h.right |= hasAny(k2.right);
    }
    if (hasAny(km.lp)) held |= LP;
    if (hasAny(km.hp)) held |= HP;
    if (hasAny(km.lk)) held |= LK;
    if (hasAny(km.hk)) held |= HK;
    if (hasAny(km.s1)) held |= S1;
    if (hasAny(km.s2)) held |= S2;
    if (hasAny(km.start)) held |= START;
    if (n == 0 && arrowsForP1) {
      if (keys.count("Enter") || keys.count("Space")) held |= START;
      // Z X C V on the arrow-key side as an alternative layout
      if (keys.count("KeyZ")) held |= LP;
      if (keys.count("KeyX")) held |= HP;
      if (keys.count("KeyC")) held |= LK;
      if (keys.count("KeyV")) held |= HK;
    }
    if (SDL_Gamepad* gp = pads[n]) {
      bool b[16] = {};
      static const SDL_GamepadButton MAP[16] = {
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
        SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT};
      for (int i = 0; i < 16; i++) if (MAP[i] != SDL_GAMEPAD_BUTTON_INVALID) b[i] = SDL_GetGamepadButton(gp, MAP[i]);
      b[6] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.f > 0.5f;
      b[7] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.f > 0.5f;
      // standard gamepad: X light punch, Y heavy punch, A light kick, B heavy kick, LB/LT special 1, RB/RT special 2
      if (b[2]) held |= LP;
      if (b[3]) held |= HP;
      if (b[0]) held |= LK;
      if (b[1]) held |= HK;
      if (b[4] || b[6]) held |= S1;
      if (b[5] || b[7]) held |= S2;
      if (b[9]) held |= START;
      if (b[8]) held |= BACK;
      float ax = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, ay = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
      if (b[14] || ax < -0.45f) h.left = true;
      if (b[15] || ax > 0.45f) h.right = true;
      if (b[12] || ay < -0.5f) h.up = true;
      if (b[13] || ay > 0.5f) h.down = true;
      bool anyB = false;
      for (bool x : b) anyB |= x;
      if (anyB || std::fabs(ax) > 0.5f || std::fabs(ay) > 0.5f) lastDevice = "pad";
    }
    P.h = h; P.held = held;
    P.pressed = held & ~P.prevHeld;
    P.any = P.pressed != 0;
  }
}

static std::string dirOf(const Dirs& h) { return h.up ? "up" : h.down ? "down" : h.left ? "left" : h.right ? "right" : ""; }
static float repT = 0;
static std::string repDir;
std::string menuDir(float dt) {
  std::string d;
  for (auto& P : players) { d = dirOf(P.h); if (!d.empty()) break; }
  if (d.empty()) { repDir.clear(); return ""; }
  if (d != repDir) { repDir = d; repT = 0.32f; return d; }
  repT -= dt;
  if (repT <= 0) { repT = 0.1f; return d; }
  return "";
}
static std::string pRepDir[2];
static float pRepT[2] = {0, 0};
std::string menuDirFor(int n, float dt) {
  std::string d = dirOf(players[n].h);
  if (d.empty()) { pRepDir[n].clear(); return ""; }
  if (d != pRepDir[n]) { pRepDir[n] = d; pRepT[n] = 0.32f; return d; }
  pRepT[n] -= dt;
  if (pRepT[n] <= 0) { pRepT[n] = 0.12f; return d; }
  return "";
}
bool confirm(int n) {
  for (int i = 0; i < 2; i++) if ((n < 0 || n == i) && (players[i].pressed & (LP | LK | START))) return true;
  return n < 0 && (pressedKeys.count("Enter") || pressedKeys.count("Space"));
}
bool cancel(int n) {
  for (int i = 0; i < 2; i++) if ((n < 0 || n == i) && (players[i].pressed & (HP | HK | BACK))) return true;
  return pressedKeys.count("Escape") || (n < 0 && pressedKeys.count("Backspace"));
}
bool key(const std::string& code) { return pressedKeys.count(code) > 0; }
void endFrame() {
  pressedKeys.clear();
  pointer.clicked = false; pointer.moved = false;
}
}  // namespace Input
