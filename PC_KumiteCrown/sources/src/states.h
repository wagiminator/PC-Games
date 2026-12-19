// KUMITE CROWN (native): screens and the main loop's state machine (counterpart of ui.js and main.js)
#pragma once
#include <functional>
#include <string>
#include "canvas.h"

struct State {
  virtual ~State() = default;
  virtual void enter() {}
  virtual void update(float) {}
  virtual void draw(Canvas&) = 0;
};

namespace Main {
extern std::string state;
void setState(const std::string& name);
State* current();
void toggleFullscreen();
bool isFullscreen();
void quit();
// run fn after the given seconds (the browser version's setTimeout)
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main

namespace UI {
void init();
// pause a running fight (the window lost the focus)
void pauseFight();
bool fightPaused();  // the pause menu of a fight is open (the screen saver may run)
// test runs: the CPU plays player 1 as well
extern bool autoPlay;
// test runs: player 1 does this once as soon as the fight starts (s1, s2, throw, hk ...)
extern std::string testCmd;
}  // namespace UI
