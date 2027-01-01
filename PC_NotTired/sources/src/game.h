// NOT TIRED: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace GM {
constexpr float W = 1280, H = 720;
#define GM_VERSION "1.0"
extern std::string dataDir;
extern bool touchUI, english, paused;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

#define WHITE "#fffaf2"
#define YELLOW "#ffe45e"
#define CYAN "#8fe9ff"
#define PINK "#ffbfe6"
#define VIOLET "#2a1a63"
#define DARK "#1c1040"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = WHITE, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = WHITE, Align align = Align::Left, float maxW = 0);   // Lilita One with a dark rim
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = WHITE, Align align = Align::Left, bool middle = false, int weight = 600);
void panel(Canvas& ctx, float x, float y, float w, float h);      // dark violet cloth with a pink hem and a seam
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 24);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
void focus(int id);
int focused();
void cursor(Canvas& ctx);
}  // namespace UI

/* ---------- things.cpp: pictures ---------- */
Img& pic(const std::string& name, const char* use = "");      // data/img/<name>.png or .jpg, with ~ at the end mirrored; use: a copy of its own for every size it is drawn at
void tidy();
void ahead(const std::string& name); void forget();           // will be needed soon
void drop(const std::string& name);                           // not needed any more
void trimCopies();                                            // scaled copies nobody has used for a while
extern std::string picAlso;
void picture(Canvas& c, const char* name);                    // the whole screen
void fit(Canvas& c, const char* name, float x, float y, float w, float h, const char* use, float turn = 0, bool stand = false);   // into a box around x, y (stand: y is the floor)

/* ---------- the house: levels.cpp ---------- */
constexpr int LEVELS = 100, FLOORS = 8, DREAMS = 60, KINDS = 10;   // seven floors with fourteen rooms each, two on the roof
struct Level { short art, board; const char *rows, *kids, *gear, *en, *de; };
extern const Level LEVEL[LEVELS];
int floorOf(int level); int numberIn(int level); int levelsOn(int floor);
const char* floorName(int floor); const char* roomName(int level); std::string roomPic(int level); std::string roomMusic(int level);
extern const char* const BOSSNAME[FLOORS][2]; extern const char* const KIDTEXT[KINDS][2];
bool firstTime(int level, int kind);                         // no child of this kind in any room before

/* ---------- one evening ---------- */
struct Evening { int level = 0, players = 1, letters = 0; int score[2] = {0, 0}, lives[2] = {3, 3}, tucked[2] = {0, 0}, longest = 0, dreams = 0, hearts = 0; bool kids = false, through = false; };   // through: has come here from the room before
extern Evening eve;
void newEvening(int players, int level = 0);
/* ---------- what has been reached: menus.cpp ---------- */
int openTo(); void reached(int level);                       // the highest room one may start in
int starsOf(int level); void earn(int level, int mask); int starsOn(int floor); int starsAll();
bool dreamSeen(int i); void dreamFound(int i); int dreamsSeen();
std::string dreamPic(int i); const char* dreamName(int i); int dreamFloor(int i); int anyDream(int floor, bool fresh);
void drawHouse(Canvas& c, int done, float going, float t, int floor = -1);   // the house at night after so many rooms; the lights of the last one are going out (0 to 1); floor: this one glows

void initMenus(); void initPlay();
void pauseGame();
namespace Test { extern int room; extern bool autoplay, two, safe, one, done; extern std::function<std::string()> info; }
}  // namespace GM
