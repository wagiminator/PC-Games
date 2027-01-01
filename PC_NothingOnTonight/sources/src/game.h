// NOTHING ON TONIGHT: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace NT {
constexpr float W = 1280, H = 720;
#define NT_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

#define PAPER "#f3ead6"
#define INK "#201a24"
#define SOFT "#6d6470"
#define AMBER "#ffb62e"
#define RED "#d8382c"
#define SCREEN "#8dff9a"
#define NIGHT "#2b3350"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);   // Bungee
void hand(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);    // VT323, what a television set writes on its screen
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = INK, Align align = Align::Left, bool middle = false, Family fam = Family::Sans);
void outlined(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, float maxW = 0, Family fam = Family::Sans);
void paper(Canvas& ctx, float x, float y, float w, float h, const char* color = PAPER, float tilt = 0);
void beginFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked(bool arrows = true);
int hovered();
int over();                                                   // the field under the pointer, also while a button is held
void focus(int id);
void cursor(Canvas& ctx);
void padPointer(float dt);
extern bool padUsed;
}  // namespace UI

/* ---------- things.cpp: pictures ---------- */
Img& pic(const std::string& name, const char* use = "");      // data/img/<name>.png or .jpg, with ~ at the end mirrored; use: a copy of its own for every size it is drawn at
void tidy();
void ahead(const std::string& name); void forget();                          // will be needed soon
void trimCopies();                                            // scaled copies nobody has used for a while
extern std::string picAlso;                                   // added to "use" while a small picture of another programme is drawn
void picture(Canvas& c, const char* name);                    // the whole screen
void fit(Canvas& c, const char* name, float x, float y, float w, float h, const char* use, float turn = 0, bool stand = false);   // into a box around x, y (stand: y is the floor)
int alphaAt(const Img& im, float x, float y);                 // 0 to 255, x and y in pixels of the picture
void noise(Canvas& c, float much);                            // snow on the screen, 0 to 1
void grey(Canvas& c, float flicker);                          // an old silent film
void tracking(Canvas& c, double t);                           // a video tape running backwards
enum Style { OIL = 0, POP, DOTS, SKETCH, TILES, NEON, FLIP, STYLES };
void paint(Canvas& c, int style, float t);                    // the whole picture in the manner of another painter

/* ---------- the evening ---------- */
struct Crack { float x, y; int look; float age; };
extern std::vector<Crack> cracks;                             // in the glass of the television set; they stay until the set is switched off
extern std::vector<int> carry;                                // pianos that were shot out of the first programme: kind of each
struct Luggage { int grannies = 0, deaths = 0, statues = 0, cows = 0, hens = 0; std::vector<int> goods; };   // who else came along from one programme into the next
extern Luggage luggage;
enum Channel { STEPPE = 0, WEATHER, OPERA, SHOP, ART, MOON, TRAIN, FINALE, CHANNELS };
extern const char* const STATE[CHANNELS]; extern const char* const WALL[CHANNELS];   // the wide picture behind it
extern const int SECRETS[CHANNELS];                           // how many surprises there are to be found
int found(int ch);
struct Programme { const char *time, *en, *de, *subEn, *subDe, *osdEn, *osdDe; int number; };
extern const Programme GUIDE[CHANNELS];
extern bool evening;                                          // one programme after the other, or a single one
struct Rating { double viewers = 0; int shots = 0, hits = 0; std::vector<float> curve; std::vector<std::string> notes; };
extern Rating rating[CHANNELS];
extern int channel;                                           // the programme that is on, or was
void switchOn(int ch, bool whole);
int onTonight();                                              // the programme the evening has got to, 0: it has not begun
void evenOn(int ch);
void drawCracks(Canvas& c); void crack(float x, float y);
std::string viewers(double points);                           // 1,275,000

struct Splat { float x, y; int type; float age, size; };     // on the glass: 0 egg, 1 tomato, 2 soup
extern std::vector<Splat> splats; void splat(float x, float y, int type);

void initMenus(); void initShows();
void pauseGame();
namespace Test { extern int level, seed, power, carry; extern float from; extern bool autoplay; extern double sizes[3], frames; extern float most; extern std::function<std::string()> info; }
}  // namespace NT
