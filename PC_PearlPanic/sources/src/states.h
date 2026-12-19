// PEARL PANIC (native): the state machine of main.js and the screens (counterpart of XA.States)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

namespace PP { namespace G { struct Over; } }
// the argument of setState(name, arg): the level, where to go back to, the result of a level
struct Arg {
  int idx = -1;
  std::string back;
  bool win = false, newBest = false, unlocked = false;
  int score = 0;
  std::shared_ptr<const PP::G::Over> over;
};

struct State {
  virtual ~State() = default;
  virtual void enter(const Arg&) {}
  virtual void input(double) {}
  virtual void update(double) {}
  virtual void draw(Canvas&) = 0;
};
void registerState(const std::string& name, State* s);

namespace Main {
extern std::string state;
extern bool keepAwake;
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
