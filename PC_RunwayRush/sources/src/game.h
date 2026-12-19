// RUNWAY RUSH (native): the game's data and objects, shared by the modules
// (counterpart of js/game.js and js/sprites.js)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace RR {
constexpr float W = 1280, H = 720;
extern const char* OUT;  // outline colour

/* ---------- gfx.cpp: the painted sprites and the airport backgrounds ---------- */
namespace Gfx {
bool load(const std::string& dataDir);
bool hasFrame(const std::string& key);
// the destination rectangle of a frame around its anchor: dx dy dw dh (empty if unknown)
const float* rect(const std::string& key);
// draw a frame of the atlas at its rectangle (in units of the current transform)
void spr(Canvas& c, const std::string& key);
const Img& bg(int i);
}  // namespace Gfx

/* ---------- screens.cpp: helpers and menus shared by all screens ---------- */
namespace UI {
void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center, bool outline = true);
void bodyText(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center);
void panel(Canvas& ctx, float x, float y, float w, float h);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col);
bool inRect(float mx, float my, float x, float y, float w, float h);
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int)> adjust;
  std::function<bool()> hidden;
};
struct Menu { std::vector<Item> items; int sel = 0; float y, w = 460, h = 52, gap = 10, cx = W / 2; };
void menuInput(Menu& m);
void menuDraw(Canvas& ctx, Menu& m, float t);
void finishRun();
bool fromPlay();  // options or help were opened from the pause menu
void init();
}  // namespace UI

/* ---------- game.cpp ---------- */
struct Upgrades { int gate = 0, fuel = 0, repair = 0, taxi = 0, lounge = 0; int& at(const std::string& id); };
struct Run {
  long long score = 0; int tries = 3, day = 0; long long coins = 0; Upgrades up; bool cheated = false, won = false; int served = 0, matches = 0;
  float t = 0; long long dayScore = 0; int dServed = 0, dMatches = 0, dLost = 0, dCombo = 0;
};
extern bool cheat;
extern std::unique_ptr<Run> run;
void initGame();
void newGame();
void back(Canvas& ctx, float t, const std::string& kind);
void logo(Canvas& ctx, float t, float y);
std::string stageLabel();
void onCheat(bool on);
void pausePlay();  // the window lost the focus
bool paused();     // the pause menu, or options or help opened from it (the screen saver may run)
bool playing();    // a day is running and not paused (keep the screen awake)
// the pointer: as hardware cursor for the mouse (larger than the system's), drawn by the game for keyboard and gamepad
namespace Ptr {
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
}  // namespace Ptr
}  // namespace RR
