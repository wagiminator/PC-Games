// SHOULD BE GOING: what stands and walks on the floor; play.cpp and draw.cpp share it
#pragma once
#include <string>
#include <vector>
#include "game.h"

namespace WG {
namespace Sim {
constexpr int ROWS = 5, COLS = 9;
constexpr float X0 = 262, Y0 = 178, CW = 96, CH = 106, GATE = 1206;
inline float cellX(int c) { return X0 + (c + 0.5f) * CW; }
inline float rowY(float r) { return Y0 + (r + 1) * CH - 13; }       // where the feet are
struct Pot { int what = -1; float hp = 0, full = 1, t = 0, cd = 0, act = 9, dazed = 0, shake = 0; int id = 0; };   // act: seconds since it last did something
enum GS { WALK = 0, TALK, CHAT, SHOW, SINGS, JUMP, TRICK, FLY, FETCH, GO, THINK, TOSEAT, SEATED, GONE };
enum Harm { SIGHT = 0, YAWN, NOISE, WET, WIND, ANY };                // what gets at a guest: some feel only a part of it
struct Guest {
  int kind = 0, id = 0; GS st = WALK; int row = 0; float y = 0, x = GATE + 20, hp = 1, full = 1, t = 0, dist = 0;
  float slow = 0, wet = 0, boost = 0, push = 0, hit = 9, chatCd = 0, showCd = 2, singCd = 5, yawn = 9, say = 0; int seat = -1, byes = 0, seed = 0, mate = -1; bool back = false, split = false; std::vector<int> met;   // split: the couple has parted, Theo is awake, the armour is off, Mia has jumped, Waltraut has called
  bool small = false; int loot = -1, trick = 0, lines = 0; float here = 0, fx = 0, fy = 0, tx = 0, ty = 0; bool led = false;   // small: one of Pepe's brothers; loot: what the dog carries; lines: how many Waltraut has said; led: walks behind Gisela
};
struct Shot { float x; int row; float y0, t; };
struct Rocket { float x0, y0, x1, y1, t, life; int row; };
constexpr int CAKE = 75;   // nerves in the piece of cake Waltraut leaves behind
struct Cup { float x, y, ty, t; bool fly; float fx, fy, ft; int n; };
struct Jacket { float x; int row; float t; int kind; float full; };
struct Gift { int c, r; float t; bool open; float ot; };
struct Door { int c, r, mate; };
struct Boat { float x, y, t; };
struct Say { int id; float x, y, t, life; std::string s; };            // a speech bubble; id: the guest it belongs to
struct Pop { float x, y, t, size; std::string s; const char* color; };
struct Part { float x, y, vx, vy, t, life, size; int look; };         // 0 star, 1 Z, 2 puff, 3 note, 4 drop, 5 crumb, 6 streak of wind, 7 wrong note, 8 steam, 9 to 12 sparks in four colours, 13 dust that is sucked in
struct Ring { float x, y, t, r; int look; };                         // 0 yawn, 1 cuckoo, 2 rooster
enum Phase { NEWS = 0, CHOOSE, PLAY, WON, LOST, RESULT };
struct Game {
  int level = 0, world = 0; bool endless = false, twist = false; Phase ph = NEWS; float t = 0, time = 0; int news = 0; std::vector<int> cards;          // cards: what is introduced (0 and up things, 100 and up guests, 200 the twist)
  Pot pot[ROWS][COLS]; std::vector<Guest> guests; std::vector<Shot> shots; std::vector<Rocket> rockets; std::vector<Cup> cups; std::vector<Jacket> jackets; std::vector<Gift> gifts; std::vector<Door> doors; std::vector<Boat> boats; std::vector<Say> says; std::vector<Pop> pops; std::vector<Part> parts; std::vector<Ring> rings;
  float nerves = 100, shown = 100, sky = 6, wait = 0, chat = 4, shake = 0, wave = 9, poor = 9; float cool[ITEMS] = {}; std::string text; size_t script = 0; int rush = 0, total = 0, left = 0, seats = 0, nextId = 1, stars = 0, lastRow = -1, lastRow2 = -1, conga = -1; bool owned[ITEMS] = {};
  std::vector<int> deck; int pick = -1, cx = 0, cy = 2; bool cursor = false; int hx = -1, hy = -1;       // deck: the cards at the top; pick: the chosen card; cx, cy: cell of keyboard and pad; hx, hy: cell under the mouse
  bool taxi = false, cabOn = false; float cab = 0; int cabRow = 0, cabGot = 0, hint = 0; float hintT = 0;
  float next = 20, still = 0, hush = 0, count = -1, bang = 0, doorT = 0, pace = 1, paceT = 0; int sent = 0, waves = 0, best = 0; bool record = false; std::vector<int> order;   // next: until the twist comes again; still: the hourglass; hush: no music, nobody moves; count: the countdown runs; bang: fireworks; pace: how fast time goes for the guests; order: what was put out, the last one at the end
};
extern Game g;
inline float pan(float x) { return U::clamp((x - 640) / 800, -0.8f, 0.8f); }
inline bool useful(const Guest& q) { return q.st < GO; }                // still wants to stay
inline bool there(const Guest& q) { return q.st < JUMP || q.st == FETCH; }   // can be reached: not in the air and not vanished
inline bool boss(const Guest& q) { return GUEST[q.kind].byes > 0 && !q.small; }
inline bool feels(const Guest& q, int h) { return there(q) && !(q.kind == THEO && !q.split && (h == SIGHT || h == YAWN)) && !(q.kind == LADY && (h == SIGHT || h == WET || h == WIND)); }
inline bool frozen() { return g.still > 0 || g.hush > 0 || g.bang > 0; }
inline bool rowOpen(int r) { return r >= 0 && r < ROWS && (LEVEL[g.level].rows >> r & 1); }
inline bool doorsOpen() { return std::fmod(g.doorT, 18.f) > 9; }
int remaining(); float gone();
int cellAt(float x, float y, int& c, int& r);
int giftAt(int c, int r); int doorAt(int c, int r);
bool canPlace(int what, int c, int r);
/* draw.cpp */
void drawGarden(Canvas& c); void drawHud(Canvas& c); void drawTalk(Canvas& c); uint32_t talkBands();
enum { CARD = 10, PAUSE = 30, CHOICE = 40 };
}  // namespace Sim
}  // namespace WG
