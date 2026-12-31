// ALL AS USUAL: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace AU {
constexpr float W = 1280, H = 720;
#define AU_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

#define PAPER "#fbf0d2"
#define INK "#2b1d1a"
#define SOFT "#8a6f5a"
#define ORANGE "#e8a33a"
#define RED "#d65a44"
#define TEAL "#2f7f7c"
#define PLUM "#6e4660"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);   // Luckiest Guy
void hand(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);    // Patrick Hand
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

/* ---------- things.cpp: pictures, the valuables and their stand-ins ---------- */
Img& pic(const std::string& name, const char* use = "");      // data/img/<name>.png or .jpg; use: a copy of its own for every size it is drawn at
void tidy();                                                  // lets go of pictures that have not been shown lately
void picture(Canvas& c, const char* name);                    // the whole screen
enum Kind { WALL, TALL, SMALL };
struct Thing { const char* img; Kind kind; float h; int price; const char *en, *de, *news, *neues; };   // h: how tall in the room; news: what the local paper writes when it stays there
constexpr int HOMES = 4, SLOTS = 8, THINGS = 24, NONE = -1;
extern const Thing THING[HOMES * THINGS];                     // per home: eight valuables in the order of the slots, then two stand-ins for each
inline bool isGem(int id) { return id >= 0 && id % THINGS < SLOTS; }
inline int gem(int home, int slot) { return home * THINGS + slot; }
inline int fake(int home, int slot, int bold) { return home * THINGS + SLOTS + 2 * slot + bold; }   // bold 0: alike, 1: a cheek
inline int slotOf(int id) { int k = id % THINGS; return k < SLOTS ? k : (k - SLOTS) / 2; }
struct Slot { float x, y; Kind kind; const char* line; };     // y: where it stands, or the nail it hangs on; line: the recording with what they say about it
enum Eyes { FORM = 1, COLOUR = 2 };
struct Home {
  const char *who, *room, *tune, *en, *de, *signEn, *signDe, *ruleEn, *ruleDe; int eyes;
  float tall, px, eyeY; struct { float look, nap, scream, chair; } mid;   // size of the seated figure on the screen and in the picture; where the seat is in each pose
  Slot slot[SLOTS];
};
extern const Home HOME[HOMES + 1];                            // the last one is the burglar's own
extern int home;                                              // the one being visited
void drawThing(Canvas& c, int thing, float x, float y, float k = 1, float tilt = 0, const char* use = "");   // x, y as in Slot
float differs(int a, int b, int eyes = 0);                                  // how different two things look, 0 to 1; NONE: an empty place
void darken(Canvas& c, Img& im, float strength, BLRgba32 tint, const std::function<float(float, float)>& light);   // shade over the whole room; light 0 to 1 for a place on the screen
Img& blurred(int id, bool black);                             // as somebody without glasses, or in the dark, sees it
void drawRoom(Canvas& c, int home, const int* there, const float* wobble = nullptr, const char* use = "");   // wall, furniture and what stands on it

/* ---------- the visit ---------- */
extern int ease;                                              // 0 to 2
struct Loot { float allAt = 0; int there[SLOTS], money = 0, count = 0, cheek = 0; bool caught = false; float left = 0; std::string last; };
extern Loot result;
struct Job { bool daily = false, noBreaks = false; int seed = 0, wish[2] = {-1, -1}, missing = 0, twist = 0; float day = 240, sharper = 0; };   // missing: bits of stand-ins that are not in the crate
extern Job job;                                               // the ordinary visit, or the order of the day
int today();
void orderOfTheDay(int date);                                 // the same for everybody on the same day: which home, what is wanted, what is special
std::string twistText();
bool unlocked(int home);                                      // HOMES: the burglar's own place
int moustaches(const Loot& l);                                // 0 to 3
void moustache(Canvas& c, float x, float y, float w, bool on);
void initMenus();
void initVisit();
void initDen();
void pauseDen();
std::string denInfo();
void pauseGame();
std::string money(int n);
namespace Test { void likeness(); extern int level, seed, day; extern bool autoplay; extern std::function<std::string()> info; }
}  // namespace AU
