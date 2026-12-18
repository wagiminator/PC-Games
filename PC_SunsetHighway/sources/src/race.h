// SUNSET HIGHWAY (native): pseudo-3D road, route with forks, traffic, driving physics and the animated convertible
// (counterpart of race.js)
#pragma once
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "gfx.h"

namespace R {
constexpr float SEG = 200, RW = 1400, CAMH = 1000;
constexpr int RUMBLE = 3, DRAW = 220;
extern const float DEPTH, PZ, MAXV, SPRK, CARW;

struct Node { std::string name, theme; int tod; };
extern const std::vector<std::vector<Node>> NODES;

struct Pt { float wy = 0, wz = 0, camz = 0, scale = 0, sx = 0, sy = 0, sw = 0; };
struct SprI { Gfx::Spr* s; float offset, t; bool nocol = false, flip = false; };
struct Car { Gfx::Spr* s; float x, z, zEnd, speed, w; bool passed = false; };
struct Seg {
  int index = 0;
  float curve = 0;
  const Node* node = nullptr;
  const Gfx::Theme* theme = nullptr;
  int color = 0;
  Pt p1, p2;
  std::vector<SprI> sprites;
  std::vector<Car*> cars;
  float fork = 0, merge = 0;
  int side = 0;
  float clip = 0;
};
struct Part { int k; float x, y, vx, vy, life, g = 0; BLRgba32 col{}; };  // k: 0 dust, 1 smoke, 2 spark, 3 confetti
struct Critter { int k; float x, y, vx, t, z; };                         // k: 0 gull, 1 tumbleweed
struct Bubble { std::string text; int who; float t; };
struct Msg { std::string text, sub; float t; };
struct ForkAt { int start, lock, end, row, col; std::string names[2]; };
struct Checkpoint { int seg, row; bool done; };

extern std::deque<Seg> segs;
extern std::vector<std::unique_ptr<Car>> cars;
extern std::vector<Part> parts;
extern std::vector<Critter> critters;
extern std::vector<Checkpoint> checkpoints;
extern std::optional<Bubble> bubble;
extern std::optional<Msg> msg;
extern std::optional<ForkAt> forkAt;
extern float speed, x, pos, time, score, steer, accel, brake, phaseT, skyX, t, crash, crashT, bump, slap, whee, themeMix;
extern int gear, row, col, side, goalSeg, scene;
extern bool locked, cheated, crashSoft;
extern std::string phase;  // countdown, race, timeup, goal
extern std::vector<int> route;
extern const Node* curNode;
extern const Node* prevNode;

void newRace();
void update(float dt);
void render(Canvas& g);
void say(const std::string& text, int who = 1, float dur = 1.6f, bool quiet = false);
Seg& findSeg(float z);
// the convertible and its two passengers (also used by the ending scenes)
struct CarFrame { float deck, w, top, S; };
std::optional<CarFrame> drawCar(Canvas& g, float cx, float cy, float steer, float slope, bool spin, bool flipped = false);
void drawPerson(Canvas& g, float x, float y, int who, const std::string& pose, float anim, bool inCar = false);
}  // namespace R

namespace G {
extern bool cheat, mouseMode;
extern int lastStage;
struct Drive { float accel, brake, steer; };
extern std::function<Drive()> autopilot;  // test drives
}  // namespace G
namespace R {
G::Drive autoDrive(const std::string& choices);
}
