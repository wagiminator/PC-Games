// STARLANE COMMAND (native): the state machine of main.js and the screens (counterpart of SL.States)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

namespace SL { struct MapDef; }
// the argument of setState(name, arg)
struct Arg {
  std::shared_ptr<SL::MapDef> def;               // a new operation to play
  std::shared_ptr<const SL::MapDef> mission;     // the campaign operation (none for a skirmish)
  bool skirmish = false;
  int idx = -1;                                  // briefing: the number of the operation
  std::string back;                              // options and help: where to go back to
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
// performance.now() / 1000
double clock();
// run fn after the given seconds (the browser version's setTimeout)
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main
