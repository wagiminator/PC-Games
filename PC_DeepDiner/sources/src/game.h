// DEEP DINER (native): the game's data and objects, shared by the modules
// (counterpart of js/game.js, js/gfx.js and js/sprites.js)
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace DD {
constexpr float W = 1280, H = 720, SURFACE = 70, FLOOR = 650;
extern const char* OUT;  // outline colour

struct World { const char* name; const char* sub; const char* top; const char* mid; const char* bot; const char* sand; const char* sandS; const char* ray; const char* fog; const char* song; };
extern const World WORLDS[5];

struct Species {
  std::string key;  // sprite name
  int c = 0; float r = 0, sp = 0;
  float tall = 1, lng = 0;  // sp.tall, sp.long (0: not set)
  bool teeth = false, spiky = false, lure = false, puffer = false, bonus = false, frog = false;
  int pts = 0; float grow = 0;
};
extern std::map<std::string, Species> SPECIES;
extern Species PLAYER_SP, FROG_SP;

struct Fish {
  std::string kind;
  const Species* sp = nullptr;
  float x = 0, y = 0, r = 0, face = 1, speed = 0, vx = 0, vy = 0, ph = 0, mouth = 0, tilt = 0;
  bool blink = false; float blinkT = 3, t = 0, puffed = 0, wagSpeed = 8, lookX = 0, lookY = 0, chomp = 0;
  bool dead = false, angry = false, smile = false, player = false, crown = false;
};
using FishP = std::shared_ptr<Fish>;

/* ---------- gfx.cpp: the painted sprites ---------- */
namespace Gfx {
bool load(const std::string& dataDir);
bool hasFrame(const std::string& key);
// draw a frame of the atlas at its rectangle (in units of the current transform)
void spr(Canvas& c, const std::string& key);
void fish(Canvas& c, const Fish& f, float t, const char* glow);
void jelly(Canvas& c, float x, float y, float r, float ph, float t);
void mine(Canvas& c, float x, float y, float r, float ph, float t);
void oyster(Canvas& c, float x, float y, float open, bool pearl, float t);
void floor(Canvas& c, int wi);
void frog(Canvas& c, float x, float y, float r, float face, float rot, bool sitting, float ft, const std::string& pose, const char* glow);
void backdrop(Canvas& g, int wi);  // the wreck or the icebergs, baked into the background
void releaseBackdrops();           // after baking
void kelp(Canvas& c, float x, float y, float h, float t, int i, int wi);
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
struct Run { long long score = 0; int lives = 3, level = 0, eaten = 0, frenzies = 0, levelEaten = 0, levelFrenzy = 0, levelPearls = 0; bool cheated = false, won = false; long long nextLife = 25000; float time = 0; };
extern bool cheat;
extern std::unique_ptr<Run> run;
void initGame();
void newGame();
void drawScene(Canvas& ctx, int wi, float t, bool menu);
void back(Canvas& ctx, float t, const std::string& kind);
void logo(Canvas& ctx, float t, float y);
void drawFish(Canvas& ctx, const Fish& f, float t, const char* glow = nullptr);
std::string stageLabel();
void onCheat(bool on);
bool paused();  // the pause menu, or options or help opened from it (the screen saver may run)
void pausePlay();  // the window lost the focus
}  // namespace DD
