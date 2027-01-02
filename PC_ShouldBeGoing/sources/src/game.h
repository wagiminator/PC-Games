// SHOULD BE GOING: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace WG {
constexpr float W = 1280, H = 720;
#define WG_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english, paused;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

#define WHITE "#fffaf0"
#define YELLOW "#ffdc6b"
#define CYAN "#a9e6d4"
#define PINK "#ffcf9a"
#define DARK "#23141f"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = WHITE, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = WHITE, Align align = Align::Left, float maxW = 0);   // Lilita One with a dark rim
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = WHITE, Align align = Align::Left, bool middle = false, int weight = 600);
void panel(Canvas& ctx, float x, float y, float w, float h);      // dark green cloth with a golden hem
void paper(Canvas& ctx, float x, float y, float w, float h, float r = 14);   // an invitation card
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 24);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
int over();                                                       // the field under the pointer, also during play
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

/* ---------- the parties: levels.cpp ---------- */
constexpr int WORLDS = 6, LEVELS = 31, STAGES = LEVELS + WORLDS, ITEMS = 13, DECK = 8, KINDS = 22;      // the last stages are the open ends, one for each party
enum Thing { COFFEE = 0, SLIDES, TABLE, BLOWER, OPA, CLOCK, WATER, KID, VAC, PACK, FIRE, COCK, HOUR, TAXI, CLEAR };
enum Kind { KALLE = 0, GERDA, JUERGEN, FINN, COUPLE, KURT, HERBERT, WALTRAUT, MANFREDO, MIA, PEPE, BIRGIT, THEO, SANTA, GISELA, OLDYEAR, KNIGHT, LADY, COUNT, DOG, FERRY, DEATH, BERND };
struct Level { int world, from, to; unsigned char rows; bool twist; int nerves; const char *en, *de, *guests, *items, *news, *music; };   // from, to: minutes of the day, -1: nobody knows; rows: bits; twist: what is special about the party; guests: the evening as a line; items: which are new; news: which guests are new, ! the twist
extern const Level LEVEL[STAGES];
struct WorldDef { const char* pic; float floor; float seat[3][2]; const char *en, *de, *twistEn, *twistDe, *textEn, *textDe, *face, *pool, *music; };
extern const WorldDef WORLD[WORLDS];
struct ThingDef { const char* pic; int cost; float cool, hp; const char *en, *de, *enText, *deText; };
extern const ThingDef THING[ITEMS + 2];
struct GuestDef { const char* pic; float hp, speed, k; int byes; float head; const char *en, *de, *enText, *deText; };
extern const GuestDef GUEST[KINDS + 1];
extern const char* const LETTERS;
int firstOf(int world); int lastOf(int world); int bestOf(int world);
int openTo(); bool isOpen(int level); void reached(int level); int starsOf(int level); void earn(int level, int stars);
std::string clockText(int minutes);
void initMenus(); void initPlay();
void pauseGame();
namespace Test { extern int room; extern bool autoplay, two, safe, one, done; extern std::function<std::string()> info; }
}  // namespace WG
