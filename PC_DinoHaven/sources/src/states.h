// DINO HAVEN (native): the state machine of main.js and the screens (counterpart of XA.States)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

// the argument of setState(name, arg)
// resume: back to the running park, into its pause menu or (run) straight on; species: the page of the almanac
struct Arg { std::string back; int mark = -1; bool resume = false, run = false; std::string species; };

struct State {
  virtual ~State() = default;
  virtual void enter(const Arg&) {}
  virtual void input(float) {}
  virtual void update(float) {}
  virtual void draw(Canvas&) = 0;
};
void registerState(const std::string& name, State* s);

namespace Main {
extern std::string state;
extern float shake;
void setState(const std::string& name, const Arg& arg = {});
State* current();
State* get(const std::string& name);
void toggleFullscreen();
bool isFullscreen();
void quit();
void setCursor(bool visible);
void applyCursor();  // once per frame: the system pointer shows when the state wants it and the mouse was used last
// performance.now() / 1000
double clock();
extern double drawTime;  // seconds of game time since the picture before, for what moves while it is drawn
// run fn after the given seconds (the browser version's setTimeout)
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main
