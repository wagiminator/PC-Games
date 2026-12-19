// FEATHER FRENZY (native): the state machine of main.js and the screens (counterpart of XA.States)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

// the argument of setState(name, arg)
struct Arg { int idx = -1, mark = -1, score = 0; std::function<void()> then; };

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
extern bool keepAwake;
extern float scrollSpeed;  // edge scrolling: 0.7 slow, 1 normal, 1.4 fast
void setState(const std::string& name, const Arg& arg = {});
State* current();
State* get(const std::string& name);
void toggleFullscreen();
bool isFullscreen();
void quit();
void setCursor(bool visible);
// performance.now() / 1000
double clock();
// run fn after the given seconds (the browser version's setTimeout)
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main
