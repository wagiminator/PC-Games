#include "input.h"
#include <cmath>
#include <map>
#include "core.h"

namespace Input {
std::set<std::string> keys, pressed, rep;
std::vector<std::string> typed;
Mouse mouse;
Pad pad;
std::string lastDevice = "keyboard";
bool invert = false;
std::vector<int> seq;
static SDL_Gamepad* gp = nullptr;
static bool repeating = false;  // a key that is held down types its letter only once

static const std::map<std::string, std::vector<std::string>> KEYS = {
    {"up", {"ArrowUp", "KeyW"}}, {"down", {"ArrowDown", "KeyS"}}, {"left", {"ArrowLeft", "KeyA"}}, {"right", {"ArrowRight", "KeyD"}},
    {"confirm", {"Enter", "NumpadEnter", "Space"}}, {"back", {"Escape", "Backspace"}},
    // flight
    {"pitchUp", {"ArrowDown", "KeyS"}}, {"pitchDown", {"ArrowUp", "KeyW"}}, {"rollL", {"ArrowLeft", "KeyA"}}, {"rollR", {"ArrowRight", "KeyD"}},
    {"yawL", {"KeyQ"}}, {"yawR", {"KeyE"}}, {"faster", {"ShiftLeft", "ShiftRight"}}, {"slower", {"KeyX"}}, {"fire", {"Space"}},
};
static const std::map<std::string, int> PAD = {{"confirm", 0}, {"back", 1}, {"up", 12}, {"down", 13}, {"left", 14}, {"right", 15}};

// SDL scancode -> KeyboardEvent.code
static std::string codeOf(const SDL_KeyboardEvent& k) {
  SDL_Scancode sc = k.scancode;
  // Z and Y follow the label of the key: on a German keyboard they are swapped
  if (sc == SDL_SCANCODE_Y || sc == SDL_SCANCODE_Z) {
    SDL_Keycode label = SDL_GetKeyFromScancode(sc, SDL_KMOD_NONE, false);
    if (label == SDLK_Z) return "KeyZ";
    if (label == SDLK_Y) return "KeyY";
  }
  if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z) return std::string("Key") + (char)('A' + (sc - SDL_SCANCODE_A));
  if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_9) return std::string("Digit") + (char)('1' + (sc - SDL_SCANCODE_1));
  switch (sc) {
    case SDL_SCANCODE_0: return "Digit0";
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
    case SDL_SCANCODE_EQUALS: return "Equal";
    case SDL_SCANCODE_MINUS: return "Minus";
    case SDL_SCANCODE_KP_PLUS: return "NumpadAdd";
    case SDL_SCANCODE_KP_MINUS: return "NumpadSubtract";
    case SDL_SCANCODE_PAGEUP: return "PageUp";
    case SDL_SCANCODE_PAGEDOWN: return "PageDown";
    case SDL_SCANCODE_DELETE: return "Delete";
    case SDL_SCANCODE_END: return "End";
    case SDL_SCANCODE_LSHIFT: return "ShiftLeft";
    case SDL_SCANCODE_RSHIFT: return "ShiftRight";
    case SDL_SCANCODE_F11: return "F11";
    default: return "Other";
  }
}

void clearHeld() { keys.clear(); mouse.buttons = 0; }

void event(const SDL_Event& e, void (*toLogical)(float, float, Mouse&)) {
  Mouse& m = mouse;
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      if (e.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI | SDL_KMOD_ALT)) return;
      std::string c = codeOf(e.key);
      rep.insert(c); repeating = e.key.repeat;
      if (!e.key.repeat) { keys.insert(c); pressed.insert(c); }
      lastDevice = "keyboard";
      break;
    }
    case SDL_EVENT_KEY_UP: keys.erase(codeOf(e.key)); break;
    case SDL_EVENT_TEXT_INPUT: if (!repeating) typed.push_back(e.text.text); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: clearHeld(); break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: m.inside = false; break;
    case SDL_EVENT_MOUSE_MOTION: toLogical(e.motion.x, e.motion.y, m); m.moved = true; m.inside = true; lastDevice = "mouse"; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      toLogical(e.button.x, e.button.y, m);
      m.inside = true; lastDevice = "mouse";
      if (e.button.button == SDL_BUTTON_LEFT) { m.clicked = true; m.buttons |= 1; }
      else if (e.button.button == SDL_BUTTON_MIDDLE) { m.mclicked = true; m.buttons |= 2; }
      else if (e.button.button == SDL_BUTTON_RIGHT) { m.rclicked = true; m.buttons |= 4; }
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP: m.buttons &= ~(e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_MIDDLE ? 2 : e.button.button == SDL_BUTTON_RIGHT ? 4 : 0); break;
    case SDL_EVENT_MOUSE_WHEEL: m.wheel += e.wheel.y > 0 ? -1 : e.wheel.y < 0 ? 1 : 0; break;
    case SDL_EVENT_GAMEPAD_ADDED: if (!gp) gp = SDL_OpenGamepad(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: if (gp && SDL_GetGamepadID(gp) == e.gdevice.which) { SDL_CloseGamepad(gp); gp = nullptr; } break;
    default: break;
  }
}

bool held(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (keys.count(c)) return true;
  auto p = PAD.find(a);
  return p != PAD.end() && pad.connected && pad.buttons[p->second];
}
bool hit(const std::string& a) {
  bool isDir = a == "up" || a == "down" || a == "left" || a == "right";
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if ((isDir ? rep : pressed).count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end() && pad.pressed.count(p->second)) return true;
  return isDir && pad.dir.count(a);
}

void poll(double dt) {
  pad.pressed.clear();
  pad.dir.clear();
  if (!gp) {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    if (ids && n > 0) gp = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
  }
  if (!gp) { if (pad.connected) pad = Pad(); return; }
  pad.connected = true;
  static const SDL_GamepadButton MAP[17] = {
      SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
      SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
      SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
      SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_GUIDE};
  for (int i = 0; i < 17; i++) pad.values[i] = MAP[i] != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(gp, MAP[i]) ? 1 : 0;
  pad.values[6] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0;
  pad.values[7] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0;
  for (int i = 0; i < 17; i++) {
    bool b = pad.values[i] > 0.5;
    if (b && !pad.prev[i]) { pad.pressed.insert(i); seq.push_back(i); }
    pad.prev[i] = pad.buttons[i] = b;
  }
  static const SDL_GamepadAxis AX[4] = {SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY};
  for (int i = 0; i < 4; i++) { double v = std::max(-1.0, SDL_GetGamepadAxis(gp, AX[i]) / 32767.0); pad.axes[i] = std::fabs(v) < 0.15 ? 0 : (v - (v < 0 ? -0.15 : 0.15)) / 0.85; }
  double ax = pad.axes[0], ay = pad.axes[1];
  const char* names[4] = {"left", "right", "up", "down"};
  bool dirs[4] = {ax < -0.55, ax > 0.55, ay < -0.55, ay > 0.55};
  for (int d = 0; d < 4; d++) {
    double& s = pad.stick[d];
    if (dirs[d]) {
      if (s < 0) { pad.dir.insert(names[d]); s = 0.38; }
      else { s -= dt; if (s <= 0) { pad.dir.insert(names[d]); s = 0.11; } }
    } else s = -1;
  }
  if (!pad.pressed.empty() || std::fabs(ax) > 0.4 || std::fabs(ay) > 0.4 || std::fabs(pad.axes[2]) > 0.4) lastDevice = "pad";
}

void endFrame() {
  pressed.clear(); rep.clear(); typed.clear();
  Mouse& m = mouse;
  m.clicked = m.rclicked = m.mclicked = m.moved = false;
  m.wheel = 0;
  if (seq.size() > 20) seq.erase(seq.begin(), seq.end() - 20);
}
}  // namespace Input
