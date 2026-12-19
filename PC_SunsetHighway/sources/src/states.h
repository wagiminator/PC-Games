// SUNSET HIGHWAY (native): screens and the main loop's state machine (counterpart of ui.js and main.js)
#pragma once
#include <functional>
#include <string>
#include "canvas.h"

struct StateArg {
  int mark = -1;
  bool resume = false, attract = false;
  std::string back;
};

struct State {
  virtual ~State() = default;
  virtual void enter(const StateArg&) {}
  virtual void input(float) {}
  virtual void update(float) {}
  virtual void draw(Canvas&) = 0;
};

namespace Main {
extern bool scanlines, autoGear;
extern std::string state;
void setState(const std::string& name, const StateArg& arg = {});
State* current();
void toggleFullscreen();
bool isFullscreen();
void setCursor(bool visible);
void quit();
// run fn after the given seconds (the browser version's setTimeout)
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main

namespace UI {
void init();
// pause the race (window lost the focus)
void pauseRace();
bool racePaused();  // the pause menu, or options opened from it (the screen saver may run)
}
