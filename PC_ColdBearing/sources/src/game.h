// COLD BEARING: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "sim.h"
#include "states.h"

namespace CB {
constexpr float W = 1280, H = 720;
extern std::string dataDir;
extern bool touchUI;
#define CB_VERSION "1.0.0"

// language: both texts stand side by side in the code
extern bool english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }

// colours: a control room at night, a paper chart under a lamp
#define STEEL "#12191b"
#define AMBER "#f2a93b"
#define CREAM "#e9ddbd"
#define DIM "#8f9a92"
#define INK "#1d2a30"
#define REDP "#b8321f"
#define BLUEP "#1f4f86"

/* ---------- ui.cpp ---------- */
namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = CREAM, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = CREAM, Align align = Align::Left, float maxW = 0);   // Oswald
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = CREAM, Align align = Align::Left, int weight = 500, bool middle = false);
void panel(Canvas& ctx, float x, float y, float w, float h, float r = 8);
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET, KEY, ALERT };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20, const std::string& hint = "", bool lit = false);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
void focus(int id);
void cursor(Canvas& ctx);
void padPointer(float dt);
extern bool padUsed;
}  // namespace UI

/* ---------- paper.cpp: the chart as a picture ---------- */
namespace Paper {
constexpr float MX = 44, MY = 38, K = 72;              // left, top, pixels per kilometre
inline float sx(float x) { return MX + x * K; }
inline float sy(float y) { return MY + y * K; }
inline Sea::V sea(float x, float y) { return {(x - MX) / K, (y - MY) / K}; }
void draw(Canvas& ctx, const Sea::Chart& c);           // the whole desk with the chart, kept as one picture
void boat(Canvas& ctx, Sea::V p, float course, const char* col, float size = 1, bool below = false);
void dashes(Canvas& ctx, float x0, float y0, float x1, float y1, float on, float off);
void dashCircle(Canvas& ctx, float x, float y, float r, float on, float off);
void track(Canvas& ctx, const std::vector<Sea::Mark>& t, float until, BLRgba32 col, float width);
}

/* ---------- room.cpp, debrief.cpp, menus.cpp ---------- */
struct Battle { Sea::World w; int level = 0; bool running = false; uint32_t seed = 1; };
extern Battle battle;
const char* captainName(int i);
void initMenus();
void initRoom();
void initDebrief();
void pauseGame();
bool paused();
void helpPage(Canvas& ctx, float x, float y, float w, float h);
void seaPicture(Canvas& ctx, float t);                 // the background of the menus
std::string clockText(float t);
std::string deg(float d);

namespace Test { extern int level, seed; extern bool autoplay; extern std::function<std::string()> info; }
}  // namespace CB
