// MAGIC SMOKE: what the screens share
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "board.h"
#include "canvas.h"
#include "core.h"
#include "states.h"

namespace MS {
constexpr float W = 1280, H = 720;
#define MS_VERSION "1.0.0"
extern std::string dataDir;
extern bool touchUI, english;
void initLanguage();
void setEnglish(bool on);
inline const char* T(const char* en, const char* de) { return english ? en : de; }   // both texts stand side by side in the code

// a workbench at night: petrol, paper, brass, solder-mask colours
#define PAPER "#f3e7c9"
#define INK "#2b2a26"
#define SOFT "#6d6552"
#define ORANGE "#e2872b"
#define RED "#c4392a"
#define NIGHT "#0f2b33"

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, int weight = 600, float maxW = 0);
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = INK, Align align = Align::Left, float maxW = 0);   // Righteous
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

/* ---------- view.cpp: pictures, the board, smoke ---------- */
void picture(Canvas& ctx, const std::string& name, float x, float y, float w, float h, float alpha = 1);   // data/img, fills the rectangle
struct View {
  const Board* b = nullptr; int colour = 0; std::string title;
  void place(const Board& board, int colour, const std::string& title);
  void draw(Canvas& ctx);                                    // the bench with the board, kept as one picture
  float x(int i) const, y(int i) const; float r() const { return rad; }
  void trace(Canvas& ctx, int a, int c) const;               // adds the way of a trace to the path
  int at(float mx, float my) const;                          // the part under the pointer
  uint32_t version = 0; float rad = 30, px = 120, py = 120, bx = 0, by = 0, bw = 0, bh = 0;
};
void starShape(Canvas& ctx, float x, float y, float r);

void initMenus();
void initJob();
void pauseGame();
struct Order { const char *device[2], *who, *quote[2], *thanks[2], *pic, *sound; int colour; Size size; };
extern const Order ORDERS[5];
extern const Size ODDS[3];
// the board of the day: the same for everybody, small at the start of the week, large at the weekend
struct Day { int number = 0, seed = 0, size = 0; std::string name; };   // number: days since 1970, to count days in a row
Day today();
std::string clockText(float t);
namespace Test { extern int level, seed; extern bool autoplay; extern std::function<std::string()> info; }
}  // namespace MS
