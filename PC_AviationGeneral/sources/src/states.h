// AVIATION GENERAL (native): the state machine of main.js and the screens (counterpart of MG.States)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

namespace AG { struct Scenario; }
// the argument of setState(name, arg)
struct Arg {
  const AG::Scenario* scen = nullptr;
  std::string load;  // a saved battle to continue
  bool keep = false, ready = false;
  std::string back, army, nat;
};

struct State {
  virtual ~State() = default;
  virtual void enter(const Arg&) {}
  virtual void input(float) {}
  virtual void update(float) {}
  virtual void draw(Canvas&) = 0;
  virtual bool viewMoved() { return false; }  // moved between two steps: worth a picture of its own on fast screens
  virtual bool paused() const { return false; }  // the pause menu is open (the screen saver may run)
};
void registerState(const std::string& name, State* s);

namespace Main {
extern std::string state;
void setState(const std::string& name, const Arg& arg = {});
State* current();
void toggleFullscreen();
bool isFullscreen();
void quit();
double clock();
}  // namespace Main
