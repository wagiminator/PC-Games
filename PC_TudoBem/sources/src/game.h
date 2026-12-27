// TUDO BEM?: what the screens share – pictures, paper and buttons in the look of a woodcut, progress
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "content.h"
#include "core.h"
#include "states.h"

namespace TB {
constexpr float W = 1280, H = 720;
extern std::string dataDir;
extern bool touchUI;     // fingers instead of a mouse: always on under Android, --touch turns it on elsewhere

// the inks
#define INK "#221c18"
#define CREAM "#f6e2ba"
#define RED "#b24228"
#define TEAL "#1f6466"
#define OCHRE "#e2a034"
#define LEAF "#6d8038"
#define SOFT "#6b5540"

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& image(const std::string& path);                     // data/img/<path>
void scenery(Canvas& ctx, const std::string& name, float dim = 0);      // the whole screen
void sceneryPart(Canvas& ctx, const std::string& name, float cx, float cy, float zoom, float dim = 0);   // cx, cy: the middle, 0..1
// fitted into a box, at whole device pixels; anchor: 0 middle, 1 standing on the lower edge
void picture(Canvas& ctx, const Img& im, float cx, float cy, float maxW, float maxH, float alpha = 1, int anchor = 0);
void burst(float x, float y, Rgb c, int n, float speed = 120);
void floatText(float x, float y, const std::string& s, Rgb c, float size = 20);
void fxUpdate(float dt);
void fxDraw(Canvas& ctx);
void fxClear();
void sticker(Canvas& ctx, const std::string& id, float cx, float cy, float maxW, float maxH);
void thrift();                // forgets pictures when a lot of memory is in use; between two screens only
}  // namespace Gfx

/* ---------- ui.cpp ---------- */
namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
// text
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = RED, Align align = Align::Center, const char* shade = INK);
void plain(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 700, float maxW = 0);
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight, const char* what);
// a paragraph that has to stay inside a box: gets smaller if it must (test runs report that); returns the lower edge of the text
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color = INK, Align align = Align::Left, int weight = 600, bool middle = false, bool draw = true);
// paper with rough edges and a printed shadow
void paper(Canvas& ctx, float x, float y, float w, float h, const char* tint = nullptr, float shadow = 6, float line = 3);
void shape(Canvas& ctx, float x, float y, float w, float h, const char* fill, const char* stroke = INK, float line = 3, float amp = 1.3f);
void heart(Canvas& ctx, float x, float y, float r, bool filled);
void hearts(Canvas& ctx, float cx, float y, float r, int n, int of = 3);
void star(Canvas& ctx, float x, float y, float r, bool filled);
void stars(Canvas& ctx, float cx, float y, float r, int n, int of = 3);
void speakerIcon(Canvas& ctx, float x, float y, float s, const char* col, bool on);
void lock(Canvas& ctx, float x, float y, float s, const char* col);
void tick(Canvas& ctx, float x, float y, float s, const char* col);
// buttons: drawn and registered during draw, answered during the next input (finger, mouse, keyboard focus, gamepad)
void beginFrame();
void clearFrame();
enum Style { NORMAL = 0, PRIMARY, QUIET, TILE, RIGHT, WRONGS, DARK };
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style = NORMAL, bool enabled = true, float size = 20);
void region(int id, float x, float y, float w, float h, bool enabled = true);
int clicked();
int hovered();
bool pressed(int id);
bool backPressed(int c);          // Esc, B, the back gesture or the round button at the top left
void backButton(Canvas& ctx);
void focus(int id);
void cursor(Canvas& ctx);
void padPointer(float dt);
struct Setting { std::function<std::string()> label; std::function<void()> action; std::function<void(int)> adjust; };
constexpr int BACK_ID = 9100;
void init();
}  // namespace UI

/* ---------- vocab.cpp: sentences in which every word can be tapped ---------- */
namespace Lex {
void begin();                 // called by UI::beginFrame
// draws the sentence word by word, smaller if it must fit; returns the lower edge
float sentence(Canvas& ctx, const std::string& s, float x, float y, float w, float maxH, float size, Align align = Align::Left, bool middle = false);
bool click(int c);            // true if the click belonged to a word or to the little window
void popup(Canvas& ctx);      // the little window with the meaning: draw it last
void close();
bool open();
}
namespace Vocab {
struct Card { std::string key, pt, de, hint, audio; bool own = false; int index = -1; };
bool own(const std::string& w);
bool canAdd(const std::string& w);       // not for names
bool inBook(const std::string& w);
void add(const std::string& w);
void remove(const std::string& w);
std::vector<std::string> ownWords();
int box(const Card& c);
bool ready(const Card& c);
void answered(const Card& c, bool right);
Card cardOf(const Word& w);
Card cardOf(const std::string& own);
std::vector<Card> cards();               // everything that can be practised
}

/* ---------- verbs.cpp: the tables of the verbs and the exercise "verben" ---------- */
namespace Verbs {
int of(const std::string& word);          // the table for a word ("falei" -> falar), -1 if it is no verb
void show(int table);                     // opens the page of the notebook at a verb
void tabEnter();
bool tabInput(int c, const std::string& back, int from);   // the third part of the notebook; true if it was for it
void tabDraw(Canvas& ctx);
}
/* ---------- progress ---------- */
namespace Progress {
int hearts(const std::string& scene);          // 0 not done, 1..3
void setHearts(const std::string& scene, int n);
int stars(const std::string& game, int level);
void setStars(const std::string& game, int level, int n);
int starSum(const std::string& game);
bool hasSticker(const std::string& id);
bool addSticker(const std::string& id);        // true if it is new
bool open(const Scene& s);
bool gameOpen(const std::string& game);        // "padaria", "radio": unlocked by a conversation
bool wordOpen(const Word& w);
std::vector<std::string>& fresh();             // new stickers that have not been shown yet
}
// what the next task of a station is, in one sentence; next: its scene or game, "" when everything is done
std::string nextTask(int station, std::string* next = nullptr);
bool stationOpen(int station);
bool stationDone(int station);
// back to the place where a conversation or a game belongs
void goHome(const std::string& sceneOrGame);

void initMenus();
void initTalk();
void initBakery();
void initRadio();
void initNotebook();
void initVerbs();
void initGames();
void initFinale();
void pauseGame();

namespace Test {
extern bool autoplay;
extern int level;
extern std::string scene;
extern std::function<std::string()> info;
}
}  // namespace TB
