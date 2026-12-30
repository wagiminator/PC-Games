// THE LATE PORTER: the tables – walls, flippers, balls. Knows nothing about pictures or the story.
#pragma once
#include <cmath>
#include <vector>

struct V2 { float x = 0, y = 0; };
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
inline V2 operator*(V2 a, float k) { return {a.x * k, a.y * k}; }
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float len(V2 a) { return std::sqrt(dot(a, a)); }

constexpr float TW = 500, TH = 700, AXIS = 233, BALL = 9;       // size of a table, its middle (the shaft on the right is extra), radius of the ball
enum { HOTEL, TRAIN, THEATRE };

enum Kind { WALL, RUBBER, SLING, DOOR, GATE };
struct Seg { V2 a, b; Kind kind = WALL; int id = 0; };          // GATE: lets through what comes from its right side (seen from a to b)
struct Bow { V2 c; float r, a0, a1; };                          // a wall that is hollow towards the ball, angles in radians
struct Bump { V2 c; float r; };
struct Post { V2 c; float r; };
struct Hole { V2 c; V2 out; float r, vmax; };                   // catches balls that are not too fast; out: the speed they leave with
struct Flipper { V2 p; float side, angle = 0, speed = 0; bool up = false; V2 tip() const; };
struct Door { V2 m, n; };                                       // its middle and the direction into the table
struct Stage { bool on = false; V2 c; float r = 0, angle = 0, speed = 0, goal = 0; };   // the revolving stage: six doors around a hexagon

enum What { HIT_BUMPER, HIT_SLING, HIT_DOOR, HIT_WALL, HIT_FLIPPER, IN_HOLE, LEFT_LANE, RIGHT_LANE, SPIN, LANE, INLANE, OUTLANE, DRAIN };
struct Event { What what; int id; V2 at; float power; int ball; };
enum { CELLAR, BAR, DESK, CRANK };                              // the holes: left pocket, right pocket, the desk where the culprit is named, the crank of the stage

struct Ball { V2 p, v; bool held = false; int hole = -1; float blind = 0, still = 0; V2 last; };   // blind: holes do not catch it

struct Table {
  int which = 0;
  std::vector<Seg> segs; std::vector<Bow> bows; std::vector<Bump> bumps; std::vector<Post> posts; std::vector<Hole> holes;
  std::vector<std::vector<V2>> rails, blocks;                   // for the painter: open rails and closed blocks
  std::vector<float> lanes; float laneY = 66;                   // roll-over lanes: their middles
  Door doors[6]; Stage stage;
  Flipper flip[2]; std::vector<Ball> balls; std::vector<Event> events;
  float spinner = 0, spin = 0;                                  // the turnstile in the left lane: angle and speed
  bool dead = false;                                            // flippers without power
  explicit Table(int which = 0);
  void step(float dt);                                          // 1/60 s in many small steps
  void add(V2 p, V2 v = {});
  void release(Ball& b, V2 v);
  void nudge(float x, float y);
  void turn(int sixths = 1);                                    // the stage
  static constexpr float FLEN = 67, FR0 = 10.5f, FR1 = 6.5f, REST = 0.59f, UP = -0.50f;
  static V2 start() { return {479, 652}; }
  bool waiting(const Ball& b) const { return b.p.x > 463 && b.p.y > 560 && len(b.v) < 40; }
 private:
  size_t stageSeg = 0, stagePost = 0;
  void placeStage();
  void tiny(float h);
  void collide(Ball& b, int i);
};
