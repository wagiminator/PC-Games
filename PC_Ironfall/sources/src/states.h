// IRONFALL (native): the state machine of main.js and the screens of ui.js
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

// the argument of setState(name, arg)
struct Arg {
  int stage = 0;                         // play: the stage to start
  bool resume = false;                   // play: back from the options into the pause
  bool attract = false;                  // highscores: shown by itself
  int mark = -1;                         // highscores: the new entry
  std::string back;                      // options: where to go back to
};

struct Screen {
  virtual ~Screen() = default;
  virtual void enter(const Arg&) {}
  virtual void input(double) {}
  virtual void update(double) {}
  virtual void draw(Canvas&) = 0;
};
void registerState(const std::string& name, Screen* s);

namespace Main {
extern std::string state;
extern bool scanlines, shakeOn;
void setState(const std::string& name, const Arg& arg = {});
void setCursor(bool visible);
void toggleFullscreen();
bool isFullscreen();
void quit();
double clock();             // seconds since the start
}  // namespace Main

namespace UI {
void init();
bool paused();              // the game is paused (also with the options open from the pause menu)
void pausePlay();
void secretInput();         // the cheat code
std::string info();         // for test runs
}  // namespace UI
