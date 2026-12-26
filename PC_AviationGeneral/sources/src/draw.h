// AVIATION GENERAL (native): drawing (counterpart of js/draw.js) – the map (the photo of the battle, its hex grid and
// names), units on their party plates with photo sprites and turning rotors, markers and effects, and the widgets.
#pragma once
#include <SDL3/SDL.h>
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "rules.h"

namespace AG {
namespace D {
constexpr double R = 40;  // hex radius in world units
namespace C {
constexpr const char* text = "#e8edf2";
constexpr const char* dim = "#9aa7b4";
constexpr const char* faint = "#5d6a77";
constexpr const char* panel = "rgba(20,26,32,0.94)";
constexpr const char* edge = "#3e4c5a";
constexpr const char* accent = "#ffd36a";
constexpr const char* ok = "#9fe08a";
constexpr const char* warn = "#ff6a5a";
constexpr const char* btn = "#2a3542";
constexpr const char* btnHi = "#3b4a5c";
}  // namespace C
BLRgba32 rgba(const std::string& hex, double a);
const std::string& side(const std::string& s);
// strength shown on the counter: a hit still being animated shows the value before it
extern double clock;
int shownStr(Unit& u);

/* geometry */
double cx(int i);
double cy(int i);
double worldW();
double worldH();
void hexPath(Canvas& c, double x, double y, double r);
int pick(double wx, double wy);

/* text and widgets */
void text(Canvas& c, const std::string& s, double x, double y, double size, const std::string& col = C::text, Align align = Align::Left, int weight = 600, Family f = Family::Body);
std::vector<std::string> wrap(Canvas& c, const std::string& s, double size, double w, int weight = 600);
double para(Canvas& c, const std::string& s, double x, double y, double size, double w, const std::string& col = C::text, double lh = 1.3);
struct Button {
  std::string label; double x = 0, y = 0, w = 0, h = 0, size = 17; bool disabled = false; std::string col; std::function<void()> on;
  bool active = false; std::string army; int k = -1; bool area = false;
};
void button(Canvas& c, const Button& b, bool hover);

/* pictures */
bool load(const std::string& dataDir);
const Img* sprite(const std::string& tid);
const Img* dbPicture(const std::string& id);  // the larger pictures of the helicopters for the database
const Img& title();

/* the map, rendered once per battle */
void renderMap();
bool mapReady();
const Img& mapSmall();  // a smaller copy for the briefing
// the CPU draws the map (test mode, no graphics card): visible world rectangle, px = screen pixels per world unit
void drawMap(Canvas& c, double x0, double y0, double x1, double y1, double px);
// the graphics card draws the map under the CPU picture: gpu is set when a hardware renderer is there
extern bool gpu;
bool gpuInit(SDL_Renderer* r);
void gpuReset();  // after a reset of the graphics card: make the textures again
void gpuRequest(double mx, double my, double mw, double mh, double camx, double camy, double z);
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst);
bool gpuActive();
void gpuTestMode();
void gpuSkip();

/* markers over the map */
void blown(Canvas& c, int i);
void bridge(Canvas& c, int i, const std::string& kind);
void mine(Canvas& c, int i, const Mine& m, bool own);
void objective(Canvas& c, int i, const Hex& h);

/* units */
struct UnitOpt { bool plates = true, own = false, dim = false; double time = 0; };
void rotors(Canvas& c, const std::vector<Rotor>& list, double sc, double t, bool still, double seed);
void unit(Canvas& c, Unit& u, double x, double y, double s, const UnitOpt& o);

/* effects */
struct Fx { int from = -1, to = -1; bool fromAir = false, toAir = false; std::string kind; double dur = 0, t0 = 0; };
struct Boom { int i = -1; bool air = false; double size = 1, t0 = 0; };
void fx(Canvas& c, const Fx& f, double now);
void boom(Canvas& c, const Boom& b, double now);
}  // namespace D
}  // namespace AG
