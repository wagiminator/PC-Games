// ODD STEPS: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "listener.h"
#include "states.h"

namespace OS {
constexpr float W = 1280, H = 720;
#define OS_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

#define PAPER "#f3e2c4"
#define INK "#2a1a24"
#define SOFT "#8a6f6a"
#define ORANGE "#ffb45c"
#define RED "#b8452f"
#define NIGHT "#120c1e"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);   // Italiana
void hand(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);    // Cormorant
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = INK, Align align = Align::Left, bool middle = false, Family fam = Family::Sans);
void paper(Canvas& ctx, float x, float y, float w, float h, const char* color = PAPER, float tilt = 0);
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
void focus(int id);
void flower(Canvas& ctx, float x, float y, float r, bool open);   // a petal head as a mark: earned or not
void cursor(Canvas& ctx);
void padPointer(float dt);
extern bool padUsed;
}  // namespace UI

/* ---------- desert.cpp: everything that is painted ---------- */
struct Mood { const char *sky2, *far0, *far1, *mid0, *mid1, *dark, *sand0, *sand1, *light, *shade; float sunX; };   // the colours of a desert, sky2: its horizon
extern const Mood MOODS[8];
inline BLRgba32 fade(const char* c, float a) { BLRgba32 q = css(c); return BLRgba32(q.r(), q.g(), q.b(), (uint32_t)std::lround(U::clamp(a, 0, 1) * 255)); }
inline BLRgba32 mix(const char* a, const char* b, float k) { BLRgba32 p = css(a), q = css(b); auto m = [&](int x, int y) { return (uint32_t)std::lround(x + (y - x) * k); }; return BLRgba32(m(p.r(), q.r()), m(p.g(), q.g()), m(p.b(), q.b()), 255); }
constexpr float GROUND = 432, FEET = 588, PACE = 62, STAND = 480;   // the horizon of the sand, the row where the walker goes, pixels per pace, where he stands
float rowScale(float y);                                      // how large things are in this row, 1 = at the walker's feet
void drawDesert(Canvas& ctx, int mood, float cam, float t, float gust = 0);   // cam: paces
void drawGust(Canvas& ctx, int mood, float g, float t);
void drawNear(Canvas& ctx, int mood, float cam);
void picture(Canvas& ctx, const char* name);                 // data/img, the whole screen
void thumb(Canvas& ctx, int mood, float x, float y, float w, float h);   // a small view of a desert
void drawDrum(Canvas& ctx, int mood, float x, float y, float size, float t, float hit);
void drawSink(Canvas& ctx, int mood, float x, float y, float size, float t);
void drawThumper(Canvas& ctx, int mood, float x, float y, float size, float beat, float t);

/* ---------- figures.cpp: the painted figures ---------- */
constexpr float FOOT = 31;                                    // a foot stands half a pace in front of him or behind him
struct Pose { float phase = 1; int foot = 0; float fear = 0, sink = 0, wind = 0; bool shadow = true; };
BLImage sprite(const std::string& name, int mood, int w, float shade = 1, float tint = 0.6f);
void drawWalker(Canvas& ctx, int mood, float x, float y, float size, const Pose& pose, float t);
void drawGoat(Canvas& ctx, int mood, float x, float y, float size, float hop, float crouch, float t, bool shadow = true);
void drawMound(Canvas& ctx, int mood, float x, float y, float size, float show, float t);
void drawListener(Canvas& ctx, int mood, float x, float y, float size, float rise, float bite, float t, const std::function<void(float throat)>& inside = {});
void drawRock(Canvas& ctx, int mood, float x, float y, float size, int seed);

/* ---------- the crossings ---------- */
struct Stage { const char *name[2], *text[2]; int paces, memory; float width, gain, water, drum, sink; int thumpers, mood; const char* music; float level; bool goat = false, storm = false, echo = false, call = false; };
constexpr int CROSSINGS = 8, OPEN = 8, DAILY = 9, STAGES_N = 10;   // eight of the journey, the open desert, the desert of the day
const Stage& stageOf(int i);
extern int chosen, sight, ease;                                // sight: rings always, only flashing, none; ease: 0 easy to 2 hard
bool opened(int stage);
bool done(int stage);
bool keep(int stage, double value, int petals, bool across);   // stores a result, true: better than ever
double best(int stage);                                        // at this difficulty and with these rings
int petals(int stage);                                         // 0 to 3, the best so far
int today();                                                   // the number of the day

void initMenus();
void initWalk();
void pauseGame();
std::string clockText(float t);
namespace Test { extern int level, seed, day; extern bool autoplay; extern std::function<std::string()> info; }
}  // namespace OS
