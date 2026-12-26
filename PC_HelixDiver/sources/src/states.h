// HELIX DIVER (native): screens and the main loop's state machine (counterpart of ui.js and main.js)
#pragma once
#include <string>
#include "canvas.h"

struct StateArg {
  int level = 0, mark = -1;
  bool resume = false, attract = false, fromBay = false;
  std::string next, back;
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
extern double drawTime;  // seconds since the picture before, for what is made while drawing
void setState(const std::string& name, const StateArg& arg = {});
State* current();
void toggleFullscreen();
bool isFullscreen();
void setCursor(bool visible);
void quit();
}  // namespace Main

namespace UI {
void init();
void initEnding();
// shared with the ending
void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center, int weight = 700, Family fam = Family::Orbitron);
void titlePic(Canvas& ctx, float t);
}
