// NOT TIRED: what moves about in a room; play.cpp, kids.cpp, gear.cpp, bosses.cpp, draw.cpp and levels.cpp share it
#pragma once
#include <string>
#include <vector>
#include "game.h"

namespace GM {
namespace Sim {
struct Spot { float x, y; };
enum PK { FIXED = 0, BEAT, CRUMBLE, MOVEX, MOVEY, WAGON, SOAP };
struct Plat { float x0 = 0, x1 = 0, y = 0; int kind = FIXED, row = 0, phase = 0; float bx = 0, by = 0, amp = 0, per = 5, dx = 0, dy = 0, t = 0; bool solid = true; };
struct Tramp { float x, y, t; bool drum; };
struct Train { int row = -1; float x = -400, y = 0, wait = 4; int dir = 1; bool on = false; };
enum Kind { TH = 0, SC, DE, TW, SU, PI, MA, HI, SL, NO }; extern const char* const KP[KINDS];
enum KS { ARRIVE = 0, WALK, EARS, DRINK, CLING, CRY, RUSH, POTTY, HIDE, REST, YAWN, BUBBLE, FALL, BED };
struct Kid {
  int kind = TH; KS st = ARRIVE; float x = 0, y = 0, vx = 0, vy = 0, t = 0, wait = 0, full = 0, think = 0, behind = 0, dive = 0, r = 0, pop = -1, sleep = 9, bob = 0, tx = 0, ty = 0, more = 0;   // more: until the next cry, hiding place, landing
  int face = 1, hero = -1, mate = -1, chain = 0, glass = 0, by = 0; bool ground = false, wild = false, hop = false, calm = false, air = false;   // calm: has been to the potty; air: flies
};
enum HS { IN = 0, OK, DIZZY, CAUGHT, HUG, OUT };
struct Hero {
  HS st = IN; float x = 0, y = 0, vx = 0, vy = 0, t = 0, cool = 0, yawn = 0, charge = 0, shield = 0, milk = 0, socks = 0, feather = 0, coyote = 0, want = 0, dive = 0, quiet = 0, dizzy = 0, trap = 0, rise = 0; int face = 1, held = 0, pillows = 0;
  bool ground = false, teddy = false, l = false, r = false, d = false, j = false, jNow = false, f = false, fNow = false, pj = false, pf = false;
};
struct Cloud { float x, y, vx, r, t; int by; bool big, drift; int rides; bool pillow; };
struct Giant { float x, y, t; int by, n; };
enum What { DREAM = 0, MILK, SOCKS, TEDDY, BOX, FEATHER, LAMP, PILLOW, BOTTLE, LETTER };
struct Item { int what, n; float x, y, vx, vy, t; bool ground, soft; };
struct Pop { float x, y, t, size; std::string s; const char* color; };
struct Part { float x, y, vx, vy, t, life, size; int look; };   // 0 star, 1 Z, 2 wisp, 3 heart, 4 crumb of light, 5 feather, 6 drop, 7 streak of wind
struct Clock { bool on = false; float x = 0, y = 0, t = 0, ring = 0, stun = 0; int face = 1; };
enum BS { B_STAND = 0, B_CROUCH, B_JUMP, B_DASH, B_LAND, B_SHOUT, B_YAWN, B_AWAY, B_FLOAT, B_GONE };
struct Boss { bool on = false; int type = 0; BS st = B_STAND; float x = 640, y = 690, vx = 0, vy = 0, t = 0, tired = 0, calm = 0, next = 2.2f, flash = 0, ty = 690; int face = -1, bumps = 0, said = 0, dashes = 0; };
enum Thing { PAGE = 0, BRICK, FOAM, NOTE, POLLEN, STAR, HAND, SPARK, BEAM };
struct Shot { int look; float x, y, vx, vy, t; int n; };
enum Phase { COME = 0, PLAY, CLEAR, LOST, MOVE };
struct Game {
  int level = 0; Phase ph = COME; float t = 0, time = 0, left = 70, full = 70, item = 14, talk = 3, dark = 0, shake = 0, lull = 0, beat = 0; std::vector<Plat> plats; std::vector<Kid> kids; std::vector<Cloud> clouds; std::vector<Giant> giants; std::vector<Item> items; std::vector<Pop> pops; std::vector<Part> parts; std::vector<Shot> shots;
  std::vector<Tramp> tramps; std::vector<Spot> pots, beds, lanterns, glasses; Spot potty{-1000, 0}; Train train; float grav = 1, wind = 0, windT = 0, foamT = 1, lamp = 0, noise = 640; int blow = 0; bool soapy = false, foam = false, night = false;
  Clock clock; Boss boss; int total = 0, lastBeat = -1, lastBar = -1, hint = 0, bonus = 0, got[2] = {0, 0}, hits = 0, stars = 0; float hintT = 0, rain = 0; bool warned = false, gift = false;
};
extern Game g; extern Hero H2[2];
inline int heroes() { return eve.players; }
inline float pan(float x) { return U::clamp((x - 640) / 800, -0.8f, 0.8f); }
inline bool awake(const Kid& k) { return k.st >= WALK && k.st <= REST; }
inline bool dozing(const Kid& k) { return k.kind == SL && !k.wild && k.st == WALK; }   // the sleepwalker
inline bool there(const Hero& h) { return h.st == OK || h.st == DIZZY; }
inline float half(const Boss& b) { return b.type == 6 ? 40.f : 92.f; }
inline float tall(const Boss& b) { return b.type == 6 ? 110.f : 235.f; }
/* play.cpp */
void part(int look, float x, float y, float vx, float vy, float life, float size);
void burst(float x, float y, int n, int look, float v, float size = 9);
void say(float x, float y, const std::string& s, const char* col = WHITE, float size = 24);
void points(int by, float x, float y, int n, const char* col = YELLOW);
bool sleepy(int i, int by, int chain, bool force = false); void wakeUp(Kid& k); void soothe(float much); void caught(int i, const char* how = nullptr); void bump(Hero& h, float vx, float vy, float dizzy); void everybody(float x, float y, int by, float half, float h, bool force);
int nearest(float x, float y);
/* gear.cpp */
const Plat* under(float x, float from, float to, float half = 12, bool firm = false); const Plat* above(float x, float y, float reach); const Plat* on(float x, float y); float steer(float x, float y); void stepGear(float dt); void carry(float& x, float& y, bool ground); bool springs(float& vy, float x, float y, bool high);
template <class B> void fall(B& b, float dt, float top = 420, bool firm = false) {   // gravity, boards from above only, and whoever falls out below comes in again at the top
  const float from = b.y; b.vy = std::min(top, b.vy + 1500 * g.grav * dt); b.y += b.vy * dt; b.ground = false;
  if (b.vy >= 0 && b.dive <= 0) if (const Plat* p = under(b.x, from, b.y, 12, firm)) { b.y = p->y; b.vy = 0; b.ground = true; }
  b.dive = std::max(0.f, b.dive - dt); if (b.y > H + 70) { b.y = -10; b.vy = 120; }
}
/* kids.cpp */
void newKid(char c, float x, float y); void stepKid(int i, float dt); void plop(int i, int by);
/* bosses.cpp */
void stepBoss(float dt); void stepShots(float dt); const char* bossPic(int type, int pose);
/* levels.cpp */
void build(int level);
/* draw.cpp */
void sprite(Canvas& c, const std::string& n, float x, float y, float k, int face, float rot = 0, float sx = 1, float sy = 1); void star(Canvas& c, float x, float y, float r, float a); void heart(Canvas& c, float x, float y, float r); void bubble(Canvas& c, float x, float y, float r, float warn, int tint);
void paint(int level); void slide(); Spot wasAt(int i); void drawScene(Canvas& c);
}  // namespace Sim
}  // namespace GM
