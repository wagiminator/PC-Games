// CRANE DANCE: keyboard, mouse and gamepad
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
std::string lastDevice = "keyboard";
std::vector<PadState> pads;
std::vector<Step> steps;
double now() { return SDL_GetTicksNS() / 1e9; }
static std::vector<SDL_Gamepad*> gps;  // open gamepads in the order they were connected; the first is "the" pad
static PadState padSt[2];

static const std::map<std::string, std::vector<std::string>> KEYS = {
  {"up", {"ArrowUp", "KeyW"}}, {"down", {"ArrowDown", "KeyS"}}, {"left", {"ArrowLeft", "KeyA"}}, {"right", {"ArrowRight", "KeyD"}},
  {"confirm", {"Enter", "NumpadEnter", "Space"}},
  {"back", {"Escape", "Backspace"}},
  {"pause", {"Escape", "KeyP"}},
  {"fullscreen", {"KeyF"}},
  {"mute", {"KeyM"}},
};
static const std::map<std::string, std::vector<int>> PAD = {
  {"confirm", {0}}, {"back", {1}}, {"pause", {9}},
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
    case SDL_SCANCODE_LSHIFT: return "ShiftLeft";
    case SDL_SCANCODE_RSHIFT: return "ShiftRight";
    case SDL_SCANCODE_LCTRL: return "ControlLeft";
    case SDL_SCANCODE_F11: return "F11";
    case SDL_SCANCODE_KP_0: return "Numpad0";
    case SDL_SCANCODE_KP_2: return "Numpad2";
    case SDL_SCANCODE_KP_4: return "Numpad4";
    case SDL_SCANCODE_KP_6: return "Numpad6";
    case SDL_SCANCODE_KP_8: return "Numpad8";
    default: return "";
  }
}

void init() {}

void clearHeld() { keys.clear(); mouse.buttons = 0; }

void event(const SDL_Event& e, void (*toLogical)(float, float, float&, float&)) {
  switch (e.type) {
    case SDL_EVENT_KEY_DOWN: {
      if (e.key.mod & (SDL_KMOD_GUI | SDL_KMOD_ALT)) return;
      std::string c = codeOf(e.key.scancode);
      if (c.empty()) return;
      rep.insert(c);
      if (!e.key.repeat) {
        keys.insert(c); pressed.insert(c);
        static const std::map<std::string, std::pair<int, int>> STEP = {
          {"KeyW", {0, 0}}, {"KeyS", {0, 1}}, {"KeyA", {0, 2}}, {"KeyD", {0, 3}},
          {"ArrowUp", {1, 0}}, {"ArrowDown", {1, 1}}, {"ArrowLeft", {1, 2}}, {"ArrowRight", {1, 3}},
          {"KeyI", {1, 0}}, {"KeyK", {1, 1}}, {"KeyJ", {1, 2}}, {"KeyL", {1, 3}},
          {"Numpad8", {1, 0}}, {"Numpad2", {1, 1}}, {"Numpad4", {1, 2}}, {"Numpad6", {1, 3}}};
        auto st = STEP.find(c);
        if (st != STEP.end()) steps.push_back({st->second.first, st->second.second, e.key.timestamp / 1e9});
      }
      lastDevice = "keyboard";
      break;
    }
    case SDL_EVENT_KEY_UP: { std::string c = codeOf(e.key.scancode); if (!c.empty()) keys.erase(c); break; }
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
      if (b == 0) mouse.clicked = true;
      if (b == 2) mouse.rclicked = true;
      if (b == 1) mouse.mclicked = true;
      lastDevice = "mouse";
      break;
    }
    case SDL_EVENT_MOUSE_BUTTON_UP: {
      int b = e.button.button == SDL_BUTTON_LEFT ? 0 : e.button.button == SDL_BUTTON_MIDDLE ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 3;
      mouse.buttons &= ~(1 << b);
      break;
    }
    case SDL_EVENT_MOUSE_WHEEL: mouse.wheel += e.wheel.y > 0 ? -1 : e.wheel.y < 0 ? 1 : 0; break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
      // the face buttons and the D-pad dance: Y / up = leap, A / down = bow, X / left = wings, B / right = call
      int move = -1;
      switch (e.gbutton.button) {
        case SDL_GAMEPAD_BUTTON_NORTH: case SDL_GAMEPAD_BUTTON_DPAD_UP: move = 0; break;
        case SDL_GAMEPAD_BUTTON_SOUTH: case SDL_GAMEPAD_BUTTON_DPAD_DOWN: move = 1; break;
        case SDL_GAMEPAD_BUTTON_WEST: case SDL_GAMEPAD_BUTTON_DPAD_LEFT: move = 2; break;
        case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: move = 3; break;
        default: break;
      }
      for (size_t i = 0; i < gps.size() && i < 2; i++)
        if (move >= 0 && SDL_GetGamepadID(gps[i]) == e.gbutton.which) steps.push_back({2 + (int)i, move, e.gbutton.timestamp / 1e9});
      break;
    }
    case SDL_EVENT_GAMEPAD_ADDED: {
      bool have = false;
      for (auto* g : gps) if (SDL_GetGamepadID(g) == e.gdevice.which) have = true;
      if (!have) if (SDL_Gamepad* g = SDL_OpenGamepad(e.gdevice.which)) gps.push_back(g);
      break;
    }
    case SDL_EVENT_GAMEPAD_REMOVED:
      for (size_t i = 0; i < gps.size(); i++)
        if (SDL_GetGamepadID(gps[i]) == e.gdevice.which) { SDL_CloseGamepad(gps[i]); gps.erase(gps.begin() + i); break; }
      break;
    default: break;
  }
}

// standard mapping as in the browser
static const SDL_GamepadButton MAP[17] = {
  SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
  SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
  SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
  SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_GUIDE};
static void readButtons(SDL_Gamepad* g, bool b[17]) {
  for (int i = 0; i < 17; i++) b[i] = MAP[i] != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(g, MAP[i]);
  b[6] = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.f > 0.5f;
  b[7] = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.f > 0.5f;
}
void poll(float dt) {
  pad.pressed.clear();
  pad.dir.clear();
  if (gps.empty()) {
    int n = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&n);
    for (int i = 0; ids && i < n; i++) if (SDL_Gamepad* g = SDL_OpenGamepad(ids[i])) gps.push_back(g);
    SDL_free(ids);
  }
  // every connected pad on its own (two-player mode)
  pads.clear();
  for (size_t k = 0; k < gps.size() && k < 2; k++) {
    PadState& st = padSt[k];
    bool b[17];
    readButtons(gps[k], b);
    st.pressed.clear();
    for (int i = 0; i < 17; i++) { if (b[i] && !st.prev[i]) st.pressed.insert(i); st.prev[i] = b[i]; st.buttons[i] = b[i]; }
    float x = SDL_GetGamepadAxis(gps[k], SDL_GAMEPAD_AXIS_LEFTX) / 32767.f, y = SDL_GetGamepadAxis(gps[k], SDL_GAMEPAD_AXIS_LEFTY) / 32767.f;
    if (std::hypot(x, y) < 0.22f) { x = 0; y = 0; }
    // a flick of the left stick is a step too
    int dir = std::fabs(x) > 0.7f || std::fabs(y) > 0.7f ? (std::fabs(y) >= std::fabs(x) ? (y < 0 ? 0 : 1) : (x < 0 ? 2 : 3)) : -1;
    if (dir >= 0 && st.flick < 0) steps.push_back({2 + (int)k, dir, now()});
    if (dir >= 0) st.flick = dir; else if (std::hypot(x, y) < 0.35f) st.flick = -1;
    st.axes[0] = x; st.axes[1] = y;
    pads.push_back(st);
  }
  SDL_Gamepad* gp = gps.empty() ? nullptr : gps[0];
  if (!gp) { pad.connected = false; pad.axes[0] = pad.axes[1] = 0; for (bool& b : pad.buttons) b = false; for (float& v : pad.values) v = 0; return; }
  pad.connected = true;
  bool b[17] = {};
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
  if (l < 0.22f) { ax = 0; ay = 0; }
  pad.axes[0] = ax; pad.axes[1] = ay;
  // menu navigation with the stick, with key-repeat behaviour
  const char* names[4] = {"left", "right", "up", "down"};
  bool dirs[4] = {ax < -0.55f, ax > 0.55f, ay < -0.55f, ay > 0.55f};
  for (int d = 0; d < 4; d++) {
    float& s = pad.stick[d];
    if (dirs[d]) {
      if (s < 0) { pad.dir.insert(names[d]); s = 0.38f; }
      else { s -= dt; if (s <= 0) { pad.dir.insert(names[d]); s = 0.11f; } }
    } else s = -1;
  }
  if (!pad.pressed.empty() || l > 0.5f) lastDevice = "pad";
}

bool held(const std::string& a) {
  auto k = KEYS.find(a);
  if (k != KEYS.end()) for (auto& c : k->second) if (keys.count(c)) return true;
  auto p = PAD.find(a);
  if (p != PAD.end() && pad.connected) for (int i : p->second) if (pad.buttons[i]) return true;
  if (a == "fire" && (mouse.buttons & 1)) return true;
  return false;
}

bool keyHeld(std::initializer_list<const char*> codes) { for (const char* k : codes) if (keys.count(k)) return true; return false; }
bool keyHit(std::initializer_list<const char*> codes) { for (const char* k : codes) if (pressed.count(k)) return true; return false; }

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
  steps.clear();
  mouse.clicked = mouse.rclicked = mouse.mclicked = mouse.moved = false;
  mouse.wheel = 0;
  if (seq.size() > 20) seq.erase(seq.begin(), seq.end() - 20);
}
}  // namespace Input
