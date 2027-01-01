// NOTHING ON TONIGHT: the state machine
#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include "canvas.h"

// the argument of setState(name, arg)
struct Arg { std::string id, back; int level = 0; };

struct State {
  virtual ~State() = default;
  virtual void enter(const Arg&) {}
  virtual void input(double) {}
  virtual void update(double) {}
  virtual void draw(Canvas&) = 0;
  // a costly scene may be drawn on its own, coarser if the computer is slow; draw() then puts texts and buttons over it,
  // always at the resolution of the screen. bands(): the rows (of 40 logical pixels, bit 0 = top) that draw() may touch
  virtual bool layered() const { return false; }
  virtual void scene(Canvas&) {}
  virtual uint32_t bands() const { return 0x3FFFF; }
};
void registerState(const std::string& name, State* s);

namespace Main {
extern std::string state;
void setState(const std::string& name, const Arg& arg = {});
State* current();
void toggleFullscreen();
bool isFullscreen();
void quit();
void setCursor(bool visible);
double clock();
void later(float seconds, std::function<void()> fn);
void runTimers(float dt);
}  // namespace Main
