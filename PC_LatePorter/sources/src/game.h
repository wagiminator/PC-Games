// THE LATE PORTER: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"
#include "table.h"

namespace LP {
constexpr float W = 1280, H = 720;
#define LP_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

// walnut, brass, burgundy, the pale blue of the ghosts
#define PAPER "#f1e6ca"
#define INK "#2a211b"
#define SOFT "#75654f"
#define BRASS "#d9b15c"
#define ORANGE "#b8862f"
#define RED "#9c2f35"
#define GHOST "#bfeaf2"
#define NIGHT "#0e2229"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);   // Limelight
void hand(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);    // handwriting
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = INK, Align align = Align::Left, bool middle = false, Family fam = Family::Sans);
void paper(Canvas& ctx, float x, float y, float w, float h, const char* color = PAPER, float tilt = 0);
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
void focus(int id);
void cursor(Canvas& ctx);
void padPointer(float dt);
extern bool padUsed;
}  // namespace UI

/* ---------- view.cpp: pictures and the table ---------- */
void picture(Canvas& ctx, const std::string& name, float x, float y, float w, float h, float alpha = 1);   // data/img, fills the rectangle
constexpr float OX = 390, OY = 10;                            // where the table lies on the screen
void drawRoom(Canvas& ctx, int house);                        // the wall and the table without its moving parts, kept as one picture
void drawBumper(Canvas& ctx, int house, V2 c, float r, float flash);
void drawStage(Canvas& ctx, const Stage& s);
void drawFlipper(Canvas& ctx, const Flipper& f);
void drawGhost(Canvas& ctx, int house, V2 p, V2 v, float t, float alpha = 1);
std::string pic(const char* kind, int a, int b = -1, int c = -1);          // the name of a picture: kind and numbers
void starShape(Canvas& ctx, float x, float y, float r);

/* ---------- the story: houses.cpp ---------- */
typedef const char* Say[2];                                   // [0] English, [1] German
struct Guest { const char* room; Say name, look, shout, why; };
struct House {
  Say name, porter; Guest guests[6];
  int lane[2];                                                // which trace lies in the left and in the right lane (the third one is in the left pocket)
  Say sign[5];                                                // left lane, right lane, left pocket, right pocket, desk
  Say head[3], where[3], clueTitle[3], clue[3][2], trait[3][2], room;   // the traces: as column, place, title, text, in a room; the sentence about a room
  Say title, story, story2, rows[3], line;                    // the beginning of a night
  Say search, toDesk, onlyOne, barTitle, bar, book, saved, fell, who, police, arrested, escaped, rule;
};
extern const House HOUSES[3];
inline const char* tr(const Say& s) { return s[english ? 0 : 1]; }
enum Level { EASY, NORMAL_NIGHT, HARD };
const char* levelName(int l);
struct Choice { int house = 0, level = 1; }; extern Choice choice;   // what is played, remembered
bool confession(int house, int guest);                        // is it in the album?

void initMenus();
void initNight();
void pauseGame();
std::string clockText(float t);
namespace Test { extern int level, seed; extern bool autoplay; extern std::function<std::string()> info; }
}  // namespace LP
