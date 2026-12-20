// PAPER CRANES: the thousand cranes, the players' controls and what the games share
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace PC {
Setup setup;
bool pausedFlag = false, inGame = false;
bool paused() { return pausedFlag; }
void pauseGame() { if (inGame && !pausedFlag) pausedFlag = true; }
namespace Test {
bool autoplay = false;
double skip = 0;
std::function<std::string()> info;
}

/* ---------- the thousand cranes ---------- */
namespace Senbazuru {
int count() { return std::max(0, (int)Store::getNum("cranes", 0)); }
int garlands() { return count() / 1000; }
int onString() { return count() % 1000; }
int unlocked() { return std::min(PAPERS, 2 + count() / 100); }
int patternOf(int i) {
  // crane i of the current garland; its paper was one of those unlocked when it was added
  int g = garlands() * 1000 + i;
  int n = std::min(PAPERS, 2 + g / 100);
  return (int)(U::hash(g, 31) * n) % n;
}
bool add(int n) {
  int before = count(), after = before + std::max(0, n);
  Store::set("cranes", (double)after);
  bool done = after / 1000 > before / 1000;
  if (done) Store::setBool("wishDue", true);
  return done;
}
std::string wish() { return Store::getStr("wish", ""); }
}  // namespace Senbazuru

void reward(int cranes, const std::string& next) {
  if (cranes > 0) Senbazuru::add(cranes);
  if (Store::getBool("wishDue", false)) { Arg a; a.back = next; Main::setState("wish", a); }
  else Main::setState(next);
}

/* ---------- controls ---------- */
static int padOf(int p, int players) {
  int n = (int)I::pads.size();
  if (players == 1) return p == 0 && n > 0 ? 0 : -1;
  if (n >= 2) return p;
  if (n == 1) return p == 1 ? 0 : -1;
  return -1;
}
Ctrl readCtrl(int p, int players) {
  Ctrl o;
  auto key = [](const char* k) { return I::keys.count(k) > 0; };
  auto press = [](const char* k) { return I::pressed.count(k) > 0; };
  bool kb1 = p == 0 || players == 1, kb2 = p == 1 || players == 1;
  if (kb1) {
    if (key("KeyW")) o.ay = -1;
    if (key("KeyS")) o.ay = 1;
    if (key("KeyA")) o.ax = -1;
    if (key("KeyD")) o.ax = 1;
    o.act |= key("Space"); o.actHit |= press("Space");
    o.alt |= key("KeyE"); o.altHit |= press("KeyE");
    o.undoHit |= press("KeyQ");
    o.hintHit |= press("KeyH");
  }
  if (kb2) {
    if (key("ArrowUp")) o.ay = -1;
    if (key("ArrowDown")) o.ay = 1;
    if (key("ArrowLeft")) o.ax = -1;
    if (key("ArrowRight")) o.ax = 1;
    o.act |= key("Enter") || key("NumpadEnter") || key("Numpad0"); o.actHit |= press("Enter") || press("NumpadEnter") || press("Numpad0");
    o.alt |= key("ShiftRight") || key("ControlRight"); o.altHit |= press("ShiftRight") || press("ControlRight");
    o.undoHit |= press("Backspace");
    if (players == 1) o.hintHit |= press("KeyH");
  }
  int pi = padOf(p, players);
  if (pi >= 0 && pi < (int)I::pads.size()) {
    const auto& pd = I::pads[pi];
    if (std::fabs(pd.axes[1]) > 0.2f) o.ay = pd.axes[1];
    if (std::fabs(pd.axes[0]) > 0.2f) o.ax = pd.axes[0];
    if (pd.buttons[12]) o.ay = -1;
    if (pd.buttons[13]) o.ay = 1;
    if (pd.buttons[14]) o.ax = -1;
    if (pd.buttons[15]) o.ax = 1;
    o.act |= pd.buttons[0]; o.actHit |= pd.pressed.count(0) > 0;
    o.alt |= pd.buttons[1]; o.altHit |= pd.pressed.count(1) > 0;
    o.undoHit |= pd.pressed.count(2) > 0;
    o.hintHit |= pd.pressed.count(3) > 0;
  }
  if (p == 0 && I::lastDevice == "mouse" && I::mouse.inside) {
    o.mouse = true; o.mx = I::mouse.x; o.my = I::mouse.y;
    o.act |= (I::mouse.buttons & 1) != 0; o.actHit |= I::mouse.clicked;
    o.alt |= (I::mouse.buttons & 4) != 0; o.altHit |= I::mouse.rclicked || I::mouse.wheel != 0;
    o.undoHit |= I::mouse.mclicked;
  }
  return o;
}
bool anyStart() {
  if (I::pressed.count("Escape") || I::pressed.count("KeyP")) return true;
  for (auto& pd : I::pads) if (pd.pressed.count(9)) return true;
  return false;
}
bool anyGo() {
  if (I::hit("confirm")) return true;
  for (auto& pd : I::pads) if (pd.pressed.count(0)) return true;
  return I::mouse.clicked;
}
}  // namespace PC
