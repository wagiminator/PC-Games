// MOLE MAYHEM (native): keyboard, mouse and gamepad (counterpart of the input part of util.js)
#include "input.h"
#include <cmath>
#include "core.h"
#include <map>

namespace Input {
std::set<std::string> keys, pressed, rep;
std::vector<std::string> typed;
Mouse mouse;
Pad pad;
std::vector<std::string> seq;
std::string lastDevice = "mouse";
static SDL_Gamepad* gp = nullptr;

// util.js: everything works with one pointer – the mouse, or a cursor that the gamepad stick moves
static const std::map<std::string, std::vector<std::string>> KEYS = {
  {"up", {"ArrowUp"}}, {"down", {"ArrowDown"}}, {"left", {"ArrowLeft"}}, {"right", {"ArrowRight"}},
  {"click", {"Enter", "NumpadEnter"}},
  {"back", {"Escape"}},
  {"menu", {"Escape"}},
  {"jump", {"Enter", "NumpadEnter"}},
  {"flip", {"Backspace"}},
  {"fire", {"Space"}},
  {"weapons", {"KeyW", "Tab"}},
  {"zoomIn", {"Equal", "NumpadAdd"}}, {"zoomOut", {"Minus", "NumpadSubtract"}},
};
static const std::map<std::string, std::vector<int>> PAD = {
  {"click", {0}}, {"jump", {0}}, {"back", {1}}, {"flip", {1}}, {"fire", {2}}, {"weapons", {3}}, {"zoomOut", {6}}, {"zoomIn", {7}},
  {"menu", {9}}, {"up", {12}}, {"down", {13}}, {"left", {14}}, {"right", {15}},
};

// SDL scancode -> KeyboardEvent.code
static std::string codeOf(SDL_Scancode sc) {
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
    case SDL_SCANCODE_LSHIFT: return "ShiftLeft";
    case SDL_SCANCODE_RSHIFT: return "ShiftRight";
    case SDL_SCANCODE_LCTRL: return "ControlLeft";
    case SDL_SCANCODE_RCTRL: return "ControlRight";
    case SDL_SCANCODE_F11: return "F11";
    case SDL_SCANCODE_F1: return "F1";
    case SDL_SCANCODE_F2: return "F2";
    case SDL_SCANCODE_F3: return "F3";
    case SDL_SCANCODE_F4: return "F4";
    case SDL_SCANCODE_F5: return "F5";
    case SDL_SCANCODE_F6: return "F6";
    case SDL_SCANCODE_F7: return "F7";
    case SDL_SCANCODE_F8: return "F8";
    case SDL_SCANCODE_EQUALS: return "Equal";
    case SDL_SCANCODE_MINUS: return "Minus";
    case SDL_SCANCODE_LEFTBRACKET: return "BracketLeft";
    case SDL_SCANCODE_RIGHTBRACKET: return "BracketRight";
    case SDL_SCANCODE_KP_PLUS: return "NumpadAdd";
    case SDL_SCANCODE_KP_MINUS: return "NumpadSubtract";
    case SDL_SCANCODE_KP_0: return "Numpad0";
    case SDL_SCANCODE_KP_1: return "Numpad1";
    case SDL_SCANCODE_KP_2: return "Numpad2";
    case SDL_SCANCODE_KP_3: return "Numpad3";
    case SDL_SCANCODE_KP_4: return "Numpad4";
    case SDL_SCANCODE_KP_5: return "Numpad5";
    case SDL_SCANCODE_KP_6: return "Numpad6";
    case SDL_SCANCODE_KP_7: return "Numpad7";
    case SDL_SCANCODE_KP_8: return "Numpad8";
    case SDL_SCANCODE_KP_9: return "Numpad9";
    default: return "";
  }
}
// + and - go by what is printed on the key (they lie elsewhere on German or French keyboards), the rest by its place
static std::string codeOf(const SDL_KeyboardEvent& k) {
  if (k.key == SDLK_PLUS) return "Equal";
  if (k.key == SDLK_MINUS) return "Minus";
  return codeOf(k.scancode);
}

void init() {}

void clearHeld() { keys.clear(); mouse.buttons = 0; mouse.down = false; }

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&)) {
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      std::string c = codeOf(e.key);
      // the Control keys themselves reload; other keys with Control held are left alone
      if (((e.key.mod & SDL_KMOD_CTRL) && c.rfind("Control", 0) != 0) || (e.key.mod & (SDL_KMOD_GUI | SDL_KMOD_ALT))) return;
      if (c.empty()) return;
      rep.insert(c);
      if (!e.key.repeat) { keys.insert(c); pressed.insert(c); }
      if (c.rfind("Arrow", 0) == 0) lastDevice = "keyboard";
      break;
    }
    case SDL_EVENT_KEY_UP: { std::string c = codeOf(e.key); if (!c.empty()) keys.erase(c); break; }
    case SDL_EVENT_TEXT_INPUT: {
      // one entry per character (UTF-8)
      const char* s = e.text.text;
      while (*s) {
        int n = (*s & 0x80) == 0 ? 1 : (*s & 0xE0) == 0xC0 ? 2 : (*s & 0xF0) == 0xE0 ? 3 : 4;
        typed.push_back(std::string(s, n));
        s += n;
      }
      break;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST: clearHeld(); break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: mouse.inside = false; break;
    case SDL_EVENT_MOUSE_MOTION: toLogical(e.motion.x, e.motion.y, mouse.x, mouse.y); mouse.moved = true; mouse.inside = true; lastDevice = "mouse"; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      toLogical(e.button.x, e.button.y, mouse.x, mouse.y);
      mouse.inside = true;
      int b = e.button.button == SDL_BUTTON_LEFT ? 0 : e.button.button == SDL_BUTTON_MIDDLE ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 3;
      mouse.buttons |= 1 << b;
      if (b == 0) { mouse.clicked = true; mouse.down = true; }
      if (b == 2) mouse.rclicked = true;
      if (b == 1) mouse.mclicked = true;
      lastDevice = "mouse";
      break;
    }
    case SDL_EVENT_MOUSE_BUTTON_UP: {
      int b = e.button.button == SDL_BUTTON_LEFT ? 0 : e.button.button == SDL_BUTTON_MIDDLE ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 3;
      mouse.buttons &= ~(1 << b);
      if (b == 0 && mouse.down) { mouse.down = false; mouse.released = true; }
      break;
    }
    case SDL_EVENT_MOUSE_WHEEL: mouse.wheel += e.wheel.y > 0 ? -1 : e.wheel.y < 0 ? 1 : 0; break;
    case SDL_EVENT_GAMEPAD_ADDED: if (!gp) gp = SDL_OpenGamepad(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED:
      if (gp && SDL_GetGamepadID(gp) == e.gdevice.which) { SDL_CloseGamepad(gp); gp = nullptr; }
      break;
    default: break;
  }
}

static void pollPad(float dt);
void poll(float dt) {
  pad.pressed.clear();
  pad.dir.clear();
  if (!gp) {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    if (ids && n > 0) gp = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
  }
  if (!gp) { pad.connected = false; pad.axes[0] = pad.axes[1] = 0; pad.rx = 0; pad.ry = 0; for (bool& b : pad.buttons) b = false; for (float& v : pad.values) v = 0; }
  else pollPad(dt);
  if (hit("click")) { mouse.clicked = true; mouse.released = true; mouse.synthetic = true; }
}
static void pollPad(float dt) {
  pad.connected = true;
  bool b[17] = {};
  // standard mapping as in the browser
  static const SDL_GamepadButton MAP[17] = {
    SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
    SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
    SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_GUIDE};
  for (int i = 0; i < 17; i++) if (MAP[i] != SDL_GAMEPAD_BUTTON_INVALID) b[i] = SDL_GetGamepadButton(gp, MAP[i]);
  // analog triggers count as pressed above half way
  for (int i = 0; i < 17; i++) pad.values[i] = b[i] ? 1.f : 0.f;
  pad.values[6] = U::clamp(SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.f, 0, 1);
  pad.values[7] = U::clamp(SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.f, 0, 1);
  b[6] = pad.values[6] > 0.5f;
  b[7] = pad.values[7] > 0.5f;
  for (int i = 0; i < 17; i++) if (b[i] && !pad.prev[i]) { pad.pressed.insert(i); seq.push_back("p" + std::to_string(i)); }
  for (int i = 0; i < 17; i++) { pad.prev[i] = b[i]; pad.buttons[i] = b[i]; }
  float ax = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, ay = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
  float l = std::hypot(ax, ay);
  if (l < 0.2f) { ax = 0; ay = 0; }
  pad.axes[0] = ax; pad.axes[1] = ay;
  // the right stick looks around
  float rx = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.f;
  pad.rx = std::fabs(rx) > 0.25f ? rx : 0;
  float ry = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.f;
  pad.ry = std::fabs(ry) > 0.25f ? ry : 0;
  // the D-pad moves step by step, with key repeat
  const char* names[4] = {"left", "right", "up", "down"};
  bool dirs[4] = {b[14], b[15], b[12], b[13]};
  for (int d = 0; d < 4; d++) {
    float& s = pad.stick[d];
    if (dirs[d]) {
      if (s < 0) { pad.dir.insert(names[d]); s = 0.35f; }
      else { s -= dt; if (s <= 0) { pad.dir.insert(names[d]); s = 0.12f; } }
    } else s = -1;
  }
  if (!pad.pressed.empty() || l > 0.3f) lastDevice = "pad";
  // the stick moves the cursor freely
  if (l > 0.2f) {
    float sp = 1100 * std::min(1.f, l) * std::min(1.f, l);
    mouse.x = U::clamp(mouse.x + ax * sp * dt, 0, U::W);
    mouse.y = U::clamp(mouse.y + ay * sp * dt, 0, U::H);
    mouse.moved = true;
  }
}

bool held(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (keys.count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end() && pad.connected) for (int i : p->second) if (pad.buttons[i]) return true;
  return false;
}

bool hit(const std::string& a) {
  bool isDir = a == "up" || a == "down" || a == "left" || a == "right";
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if ((isDir ? rep : pressed).count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end()) for (int i : p->second) if (pad.pressed.count(i)) return true;
  if (isDir && pad.dir.count(a)) return true;
  return false;
}

void endFrame() {
  pressed.clear();
  rep.clear();
  typed.clear();
  mouse.clicked = mouse.rclicked = mouse.mclicked = mouse.moved = mouse.released = mouse.synthetic = false;
  mouse.wheel = 0;
  if (seq.size() > 20) seq.erase(seq.begin(), seq.end() - 20);
}
}  // namespace Input
