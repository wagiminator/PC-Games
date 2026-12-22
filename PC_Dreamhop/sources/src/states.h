// DREAMHOP (native): the state machine of main.js and the screens of ui.js
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"
#include "rules.h"

// the argument of setState(name, arg)
struct Arg {
  std::string from;                      // options: where to go back to; story: "in" or "end"
  std::function<void()> next;            // story: what comes after it
  std::shared_ptr<DH::Check> at;         // play: the checkpoint to start from
  bool resume = false, fresh = false, attract = false;
  int mark = -1;                         // highscores: the new entry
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
extern double alpha;        // how far the picture lies between the last two steps
extern bool scanlines;
void setState(const std::string& name, const Arg& arg = {});
Screen* get(const std::string& name);
void setCursor(bool visible);
void toggleFullscreen();
bool isFullscreen();
double renderScale();       // pixels per logical pixel
void quit();
double clock();             // seconds since the start
}  // namespace Main

namespace UI {
void init();
void irisUpdate(double dt);
void irisDraw(Canvas& g);
bool paused();              // the game is paused (also with the options open from the pause menu)
void pausePlay();
void secretInput();         // the cheat code
std::string info();         // for test runs
}  // namespace UI
