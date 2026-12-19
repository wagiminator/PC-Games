// ALIEN ARMADA (native): the game's data and objects, shared by the modules (counterpart of js/game.js)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace AA {
constexpr float W = 1280, H = 720;

/* ---------- screens.cpp: helpers and menus shared by all screens (the look of XA.Theme in game.js) ---------- */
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
long long bestScore();  // the top of the highscore list
void init();
}  // namespace UI

/* ---------- game.cpp ---------- */
struct Run { long long score = 0; int lives = 3, world = 0, wave = 0; bool cheated = false, won = false; long long nextLife = 20000; int kills = 0; };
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
}  // namespace AA
