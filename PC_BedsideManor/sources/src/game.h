// BEDSIDE MANOR (native): what the modules share (counterpart of the XA namespace of the browser version)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace BM {
constexpr float W = 1280, H = 720;
extern const char* OUT;  // outline colour

/* ---------- gfx.cpp: the painted sprites, the floor textures and the title picture ---------- */
namespace Gfx {
bool load(const std::string& dataDir);
// the destination rectangle of a frame around its ground point: dx dy dw dh (null if unknown)
const float* rect(const std::string& key);
// draw a frame of the atlas at its rectangle (in units of the current transform)
const std::string& tinted(const std::string& key, const std::string& how);  // the same picture in grey, ice blue, rust or stripes
void spr(Canvas& c, const std::string& key);
// draw a frame into the rectangle dx dy dw dh
void drawFrame(Canvas& c, const std::string& key, double dx, double dy, double dw, double dh);
bool hasFrame(const std::string& key);
const BLImage& floorTex(int q);   // corridor, lino, parquet, carpet, bath, grass (256 px each)
const Img& title();               // the painted picture behind the menus
const float* size(const std::string& key);  // its size on the atlas page
const float* nose(const std::string& key);  // where the nose of a patient is: x, y
const float* hips(const std::string& key);  // where the seat of a sitting figure is: x, y
const float* fix(const std::string& spr);   // seat points of a piece of furniture: scale, dx, dy
}  // namespace Gfx

/* ---------- screens.cpp: helpers and menus shared by all screens ---------- */
namespace UI {
void txt(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fff", Align align = Align::Center, bool outline = true);
void txtGrad(Canvas& ctx, const std::string& s, float x, float y, float size, const Grad& g);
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
std::string selCol(float t);
Menu& titleMenu();
}  // namespace UI

/* ---------- game.cpp ---------- */
struct Run { long long score = 0; bool cheated = false; };
extern bool cheat;
extern std::unique_ptr<Run> run;
void initGame();
void back(Canvas& ctx, float t, const std::string& kind);
void logo(Canvas& ctx, float t, float y);
std::string stageLabel();
void onCheat(bool on);
void titleEnter();  // the title screen opens (the game session is over)
void windowClosed();  // the program ends: keep a running game
void pausePlay();   // the window lost the focus
bool paused();      // the pause menu, or options or help opened from it (the screen saver may run)
// the pointer: as hardware cursor for the mouse, larger than the system's
namespace Ptr {
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
}  // namespace Ptr
}  // namespace BM
