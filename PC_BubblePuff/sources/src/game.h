// BUBBLE PUFF (native): the game's data and objects, shared by the modules
// (counterpart of js/game.js, js/gfx.js, js/levels.js and js/sprites.js)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace BP {
constexpr float W = 1280, H = 720;
extern const char* OUT;  // outline colour

/* ---------- gfx.cpp: the painted sprites and the rounds ---------- */
enum class Tint { None, Angry, Gold, P2, Bright };
namespace Gfx {
bool load(const std::string& dataDir);
bool hasFrame(const std::string& key);
// the destination rectangle of a frame around its origin: dx dy dw dh (null if unknown)
const float* rect(const std::string& key);
// draw a frame of the atlas at its rectangle (in units of the current transform), optionally tinted
bool spr(Canvas& c, const std::string& key, Tint tint = Tint::None);
// the 16 rounds: 21 rows of the left half (16 columns) each
const std::vector<std::vector<std::string>>& maps();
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
long long bestScore();  // the top of the highscore list
void init();
}  // namespace UI

/* ---------- game.cpp ---------- */
struct Pow { bool pink = false, blue = false, shoe = false; };
struct PlayerStat { int lives = 3; std::shared_ptr<Pow> pow = std::make_shared<Pow>(); bool out = false; };
struct Run { long long score = 0; int round = 0; bool cheated = false; std::vector<int> extend; bool won = false; long long nextLife = 50000; int players = 1; std::vector<PlayerStat> pl; };
extern bool cheat;
extern std::unique_ptr<Run> run;
void initGame();
void newGame(int players);
void back(Canvas& ctx, float t, const std::string& kind);
void logo(Canvas& ctx, float t, float y);
std::string stageLabel();
void onCheat(bool on);
void pausePlay();  // the window lost the focus
bool paused();     // the pause menu, or options or help opened from it (the screen saver may run)
bool playing();    // a round is running and not paused (keep the screen awake)
}  // namespace BP
