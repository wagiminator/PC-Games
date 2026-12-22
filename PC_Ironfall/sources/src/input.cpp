#include "input.h"
#include <cmath>
#include <map>
#include "core.h"

namespace Input {
std::set<std::string> keys, pressed, rep;
std::vector<std::string> typed;
std::deque<int> seq;
Mouse mouse;
Pad pad;
static SDL_Gamepad* gp = nullptr;
static bool lastRepeat = false;

Device lastDevice = Device::keyboard;

static const std::map<std::string, std::vector<std::string>> KEYS = {
    {"up", {"ArrowUp", "KeyW"}}, {"down", {"ArrowDown", "KeyS"}}, {"left", {"ArrowLeft", "KeyA"}}, {"right", {"ArrowRight", "KeyD"}},
    {"jump", {"Space", "KeyK"}}, {"fire", {"KeyJ", "KeyX", "KeyN"}}, {"beam", {"KeyL", "KeyC"}}, {"line", {"KeyI", "KeyV", "KeyB"}},
    {"gyro", {"ShiftLeft", "ShiftRight", "KeyG", "KeyU"}}, {"cycle", {"KeyQ"}}, {"map", {"Tab"}}, {"skip", {"KeyE"}}, {"boss", {"KeyR"}},
    {"confirm", {"Enter", "NumpadEnter", "Space"}}, {"back", {"Escape", "Backspace"}}, {"pause", {"Escape", "KeyP"}},
};
static const std::map<std::string, std::vector<int>> PAD = {
    {"jump", {0}}, {"fire", {2, 7}}, {"beam", {3, 5}}, {"gyro", {1}}, {"line", {4, 6}}, {"map", {8}}, {"cycle", {11}}, {"skip", {10}},
    {"confirm", {0}}, {"back", {1}}, {"pause", {9}}, {"up", {12}}, {"down", {13}}, {"left", {14}}, {"right", {15}},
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
    case SDL_SCANCODE_F11: return "F11";
    default: return "Other";
  }
}

void clearHeld() { keys.clear(); mouse.left = mouse.right = false; }

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&)) {
  Mouse& m = mouse;
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      if (e.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI | SDL_KMOD_ALT)) return;
      std::string c = codeOf(e.key.scancode);
      rep.insert(c);
      lastDevice = Device::keyboard;
      lastRepeat = e.key.repeat;
      if (!e.key.repeat) { keys.insert(c); pressed.insert(c); }
      break;
    }
    case SDL_EVENT_KEY_UP: keys.erase(codeOf(e.key.scancode)); break;
    case SDL_EVENT_TEXT_INPUT: {
      if (lastRepeat || !e.text.text) break;
      // one entry per character
      for (const char* s = e.text.text; *s;) { const char* q = s + 1; while ((*q & 0xC0) == 0x80) q++; typed.push_back(std::string(s, q)); s = q; }
      break;
    }
    case SDL_EVENT_WINDOW_FOCUS_LOST: clearHeld(); break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: m.inside = false; break;
    case SDL_EVENT_MOUSE_MOTION: toLogical(e.motion.x, e.motion.y, m.x, m.y); m.moved = true; m.inside = true; lastDevice = Device::mouse; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
      toLogical(e.button.x, e.button.y, m.x, m.y);
      m.inside = true;
      if (e.button.button == SDL_BUTTON_LEFT) { m.left = true; m.clicked = true; }
      if (e.button.button == SDL_BUTTON_RIGHT) m.right = true;
      if (e.button.button == SDL_BUTTON_MIDDLE) m.mclicked = true;
      lastDevice = Device::mouse;
      break;
    case SDL_EVENT_MOUSE_BUTTON_UP: if (e.button.button == SDL_BUTTON_LEFT) m.left = false; if (e.button.button == SDL_BUTTON_RIGHT) m.right = false; break;
    // up counts negative, as in the browser
    case SDL_EVENT_MOUSE_WHEEL: m.wheel -= e.wheel.y > 0 ? 1 : e.wheel.y < 0 ? -1 : 0; break;
    case SDL_EVENT_GAMEPAD_ADDED: if (!gp) gp = SDL_OpenGamepad(e.gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED:
      if (gp && SDL_GetGamepadID(gp) == e.gdevice.which) { SDL_CloseGamepad(gp); gp = nullptr; }
      break;
    default: break;
  }
}

bool hit(const std::string& a) {
  const bool isDir = a == "up" || a == "down" || a == "left" || a == "right";
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if ((isDir ? rep : pressed).count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end()) for (int i : p->second) if (pad.pressed.count(i)) return true;
  return isDir && pad.dir.count(a);
}
bool held(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (keys.count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end() && pad.connected) for (int i : p->second) if (pad.buttons[i]) return true;
  return (a == "fire" && mouse.left) || (a == "beam" && mouse.right);
}
// presses that no step of the game has seen yet (above 60 Hz not every picture brings a step)
static std::set<std::string> lateK;
static std::set<int> lateP;
static bool lateM = false, lateW = false;
bool stepHit(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (lateK.count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end()) for (int i : p->second) if (lateP.count(i)) return true;
  return (a == "line" && lateM) || (a == "gyro" && lateW);
}
void stepDone() { lateK.clear(); lateP.clear(); lateM = lateW = false; }
bool any() { return !pressed.empty() || !pad.pressed.empty() || mouse.clicked; }

static void readPad(float dt);
void poll(float dt) {
  readPad(dt);
  lateK.insert(pressed.begin(), pressed.end()); lateP.insert(pad.pressed.begin(), pad.pressed.end());
  lateM = lateM || mouse.mclicked; lateW = lateW || mouse.wheel != 0;
}
static void readPad(float dt) {
  pad.pressed.clear();
  pad.dir.clear();
  if (!gp) {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    if (ids && n > 0) gp = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
  }
  if (!gp) { pad.connected = false; pad.axes[0] = pad.axes[1] = pad.raxes[0] = pad.raxes[1] = 0; for (bool& b : pad.buttons) b = false; return; }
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
  for (int i = 0; i < 17; i++) {
    if (b[i] && !pad.prev[i]) { pad.pressed.insert(i); seq.push_back(i); if (seq.size() > 20) seq.pop_front(); }
    pad.prev[i] = pad.buttons[i] = b[i];
  }
  float ax = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, ay = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
  const float l = std::hypot(ax, ay);
  if (l < 0.22f) ax = ay = 0;
  pad.axes[0] = ax; pad.axes[1] = ay;
  float rx = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.f, ry = SDL_GetGamepadAxis(gp, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.f;
  if (std::hypot(rx, ry) < 0.35f) rx = ry = 0;
  pad.raxes[0] = rx; pad.raxes[1] = ry;
  if (!pad.pressed.empty() || l > 0.5f || rx || ry) lastDevice = Device::pad;
  // menu navigation with the stick, repeating like a key
  const char* names[4] = {"left", "right", "up", "down"};
  const bool dirs[4] = {ax < -0.55f, ax > 0.55f, ay < -0.55f, ay > 0.55f};
  for (int d = 0; d < 4; d++) {
    float& s = pad.stick[d];
    if (!dirs[d]) { s = -1; continue; }
    if (s < 0) { pad.dir.insert(names[d]); s = 0.38f; }
    else { s -= dt; if (s <= 0) { pad.dir.insert(names[d]); s = 0.11f; } }
  }
}

void endFrame() {
  pressed.clear(); rep.clear(); typed.clear();
  mouse.clicked = mouse.mclicked = mouse.moved = false; mouse.wheel = 0;
}
}  // namespace Input
