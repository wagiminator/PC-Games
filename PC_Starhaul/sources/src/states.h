// STARHAUL (native): the state machine of main.js and the screens (counterpart of States)
#pragma once
#include <functional>
#include <string>
#include "canvas.h"

struct Arg { std::string back; int tab = -1, mark = -1; bool resume = false; };
struct State {
  virtual ~State() = default;
  virtual void enter(const Arg&) {}
  virtual void input(double, double, double) {}    // dt, width and height of the screen in logical pixels
  virtual void update(double) {}
  virtual void draw(Canvas&, double, double) = 0;
  virtual bool uses3D() { return false; }
};
void registerState(const std::string& name, State* s);

namespace Main {
extern std::string state;
extern int quality;                                  // 0 FAST, 1 NICE, 2 ULTRA
extern bool fps;
void setState(const std::string& name, const Arg& arg = {});
State* get(const std::string& name);
void toggleFullscreen();
bool isFullscreen();
void quit();
void setCursor(bool arrow);                          // an arrow in menus, a cross in flight
void setQuality(int q);
void setFps(bool on);
double scale();                                      // pixels per logical pixel of the menus
double clock();                                      // performance.now() / 1000
void later(double seconds, std::function<void()> fn);
void clearLater();
void dockAt();
void launch();
void endCareer();
}  // namespace Main
