// STARLANE COMMAND (native): keyboard, mouse and gamepad (counterpart of the input part of util.js)
#include "input.h"
#include <cmath>
#include <map>
#include <vector>
#include "core.h"

namespace Input {
std::set<std::string> keys, pressed, rep;
Mouse mouse;
Pad pad;
std::string lastDevice = "mouse";
static SDL_Gamepad* gp = nullptr;

static const std::map<std::string, std::vector<std::string>> KEYS = {
    {"up", {"ArrowUp"}}, {"down", {"ArrowDown"}}, {"left", {"ArrowLeft"}}, {"right", {"ArrowRight"}},
    {"click", {"Enter", "NumpadEnter"}},
    {"back", {"Escape", "Backspace"}},
    {"menu", {"Escape"}},
    {"pause", {"Space", "KeyP"}},
    {"send", {"KeyS"}},
    {"half", {"KeyH"}},
    {"next", {"Tab"}},
    {"faster", {"Equal", "NumpadAdd", "BracketRight", "PageUp"}},
    {"slower", {"Minus", "NumpadSubtract", "BracketLeft", "PageDown"}},
};
// as in the browser version: Start (9) opens the pause menu, Back/Select (8) pauses the time
static const std::map<std::string, std::vector<int>> PAD = {
    {"click", {0}}, {"back", {1}}, {"send", {2}}, {"next", {3}}, {"slower", {4}}, {"faster", {5}}, {"half", {6, 7}}, {"menu", {9}}, {"pause", {8}},
    {"up", {12}}, {"down", {13}}, {"left", {14}}, {"right", {15}},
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
    case SDL_SCANCODE_EQUALS: return "Equal";
    case SDL_SCANCODE_MINUS: return "Minus";
    case SDL_SCANCODE_KP_PLUS: return "NumpadAdd";
    case SDL_SCANCODE_KP_MINUS: return "NumpadSubtract";
    case SDL_SCANCODE_PAGEUP: return "PageUp";
    case SDL_SCANCODE_PAGEDOWN: return "PageDown";
    case SDL_SCANCODE_LEFTBRACKET: return "BracketLeft";
    case SDL_SCANCODE_RIGHTBRACKET: return "BracketRight";
    case SDL_SCANCODE_F11: return "F11";
    default: return "";
  }
}

// Letters, + and - go by what is printed on the key, so that they are right on German or French keyboards too;
// everything else (and letters of other scripts) by the place of the key
static std::string codeOf(const SDL_KeyboardEvent& k) {
  if (k.key >= SDLK_A && k.key <= SDLK_Z) return std::string("Key") + (char)('A' + (k.key - SDLK_A));
  if (k.key == SDLK_PLUS) return "Equal";
  if (k.key == SDLK_MINUS) return "Minus";
  return codeOf(k.scancode);
}

void clearHeld() { keys.clear(); mouse.down = false; mouse.mdown = false; }

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&)) {
  Mouse& m = mouse;
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      if (e.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI | SDL_KMOD_ALT)) return;
      std::string c = codeOf(e.key);
      if (c.empty()) return;
      rep.insert(c);
      if (!e.key.repeat) { keys.insert(c); pressed.insert(c); }
      if (c.rfind("Arrow", 0) == 0) lastDevice = "keyboard";
      break;
    }
    case SDL_EVENT_KEY_UP: { std::string c = codeOf(e.key); if (!c.empty()) keys.erase(c); break; }
    case SDL_EVENT_WINDOW_FOCUS_LOST: clearHeld(); break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: m.inside = false; break;
    case SDL_EVENT_MOUSE_MOTION: {
      float ox = m.x, oy = m.y;
      toLogical(e.motion.x, e.motion.y, m.x, m.y);
      m.moved = true; m.inside = true;
      if (m.down) { m.dragX += m.x - ox; m.dragY += m.y - oy; }
      lastDevice = "mouse";
      break;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: {
      toLogical(e.button.x, e.button.y, m.x, m.y);
      lastDevice = "mouse";
      if (e.button.button == SDL_BUTTON_RIGHT) m.rclicked = true;
      else if (e.button.button == SDL_BUTTON_MIDDLE) m.mdown = true;
      else if (e.button.button == SDL_BUTTON_LEFT) { m.down = true; m.clicked = true; m.downX = m.x; m.downY = m.y; m.dragDist = 0; }
      break;
    }
    case SDL_EVENT_MOUSE_BUTTON_UP: {
      if (e.button.button == SDL_BUTTON_MIDDLE) m.mdown = false;
      if (e.button.button == SDL_BUTTON_LEFT && m.down) { m.down = false; m.released = true; }
      break;
    }
    case SDL_EVENT_MOUSE_WHEEL: m.wheel += e.wheel.y > 0 ? -1 : e.wheel.y < 0 ? 1 : 0; break;
    case SDL_EVENT_GAMEPAD_ADDED: if (!gp) gp = SDL_OpenGamepad(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED:
      if (gp && SDL_GetGamepadID(gp) == e.gdevice.which) { SDL_CloseGamepad(gp); gp = nullptr; }
      break;
    default: break;
  }
}

static bool hitAction(const std::string& a) {
  bool isDir = a == "up" || a == "down" || a == "left" || a == "right";
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if ((isDir ? rep : pressed).count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end()) for (int i : p->second) if (pad.pressed.count(i)) return true;
  if (isDir && pad.dir.count(a)) return true;
  return false;
}
bool hit(const std::string& a) { return hitAction(a); }
bool held(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (keys.count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end() && pad.connected) for (int i : p->second) if (pad.buttons[i]) return true;
  return false;
}
bool showCursor() { return lastDevice != "mouse"; }

void poll(float dt) {
  pad.pressed.clear();
  pad.dir.clear();
  if (!gp) {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    if (ids && n > 0) gp = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
  }
  if (!gp) { pad.connected = false; pad.axes[0] = pad.axes[1] = 0; pad.rx = pad.ry = 0; for (bool& b : pad.buttons) b = false; }
  else {
    pad.connected = true;
    bool b[17] = {};
    static const SDL_GamepadButton MAP[17] = {
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
        SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_GUIDE};
    for (int i = 0; i < 17; i++) if (MAP[i] != SDL_GAMEPAD_BUTTON_INVALID) b[i] = SDL_GetGamepadButton(gp, MAP[i]);
    b[6] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16384;
    b[7] = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16384;
    for (int i = 0; i < 17; i++) if (b[i] && !pad.prev[i]) pad.pressed.insert(i);
    for (int i = 0; i < 17; i++) { pad.prev[i] = b[i]; pad.buttons[i] = b[i]; }
    float ax = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, ay = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
    float l = std::hypot(ax, ay);
    if (l < 0.2f) { ax = 0; ay = 0; }
    pad.axes[0] = ax; pad.axes[1] = ay;
    float rx = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.f, ry = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.f;
    pad.rx = std::fabs(rx) > 0.25f ? rx : 0;
    pad.ry = std::fabs(ry) > 0.25f ? ry : 0;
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
    // the left stick moves the pointer
    if (l > 0.2f) {
      float sp = 1100 * std::min(1.f, l) * std::min(1.f, l);
      mouse.x = (float)U::clamp(mouse.x + ax * sp * dt, 0, U::W);
      mouse.y = (float)U::clamp(mouse.y + ay * sp * dt, 0, U::H);
      mouse.moved = true;
    }
  }
  if (hitAction("click")) { mouse.clicked = true; mouse.released = true; mouse.dragDist = 0; mouse.downX = mouse.x; mouse.downY = mouse.y; }
}

void endFrame() {
  pressed.clear();
  rep.clear();
  Mouse& m = mouse;
  m.clicked = m.rclicked = m.released = m.moved = false;
  m.wheel = 0; m.dragX = 0; m.dragY = 0; m.pinch = 1;
}
}  // namespace Input
