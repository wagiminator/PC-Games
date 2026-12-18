// PRIMORDIA 2 (native): screens and the main loop's state machine (counterpart of ui.js and main.js)
#pragma once
#include <functional>
#include <string>
#include "canvas.h"

struct StateArg {
  int level = 0, half = 0;
  bool resume = false, attract = false;
  int mark = -1;
  std::string back;
  std::function<void()> next;
};

struct State {
  virtual ~State() = default;
  virtual void enter(const StateArg&) {}
  virtual void input(float) {}
  virtual void update(float) {}
  virtual void draw(Canvas&) = 0;
};

namespace Main {
extern bool shakeOn, scanlines;
extern std::string state;
void setState(const std::string& name, const StateArg& arg = {});
State* current();
void toggleFullscreen();
bool isFullscreen();
void setCursor(bool visible);
void quit();
}  // namespace Main

namespace UI {
void init();
}
