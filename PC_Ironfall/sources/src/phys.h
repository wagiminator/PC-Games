// IRONFALL (native): tile rules, body physics and player movement (phys.js), the stages and their maps (levels.js, maps.js).
// Nothing in here draws or plays sounds.
#pragma once
#include <array>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "core.h"

namespace IR {
constexpr double T = 40;  // tile size
namespace TL { enum : uint8_t { EMPTY, ROCK, METAL, PLAT, SPIKE, LIQTOP, LIQ, CRACK, PRIZE, USED, HIDDEN, CRUMBLE, GATE, CONVL, CONVR, FAKE }; }
namespace K {
constexpr double SWIM_W = 30, SWIM_H = 58, RUN = 300, ACC = 2600, AIR_ACC = 1900, GRAV = 2300, JUMP_V = 930, MAX_FALL = 1150, PW = 28, PH = 70, PH_CROUCH = 44,
                 GYRO_W = 28, GYRO_H = 34, GYRO_SPEED = 430, GYRO_JUMP = 790, CONV = 120, FAN_V = 430;
}

struct World { const char* key; const char* name; const char* music; std::vector<const char*> air; };
struct Stage { int world, far; const char* name; const char* sub; const char* boss; const char* music; double diff; const char* voice; };
extern const std::vector<Stage> STAGES;
extern const World WORLDS[6];

struct Mover { bool ax = true; double x0 = 0, x1 = 0, y0 = 0, y1 = 0, w = 0, speed = 0, t = 0, x = 0, yy = 0, dx = 0, dy = 0; };
struct SpawnDef { std::string type; double x, y; };
struct ItemDef { std::string type; double x, y; };
struct Prize { std::string item = "diamonds"; double hp = 3; };
struct Crusher { double x, top, floor, w, phase; };
struct Area { double x0, y0, x1, y1; double vx = 0, vy = 0; };      // fans and currents
struct Field { double x, y0, y1, phase; };
struct Switch { int id; double x, y; bool on; };
struct Deco { int k; double x, y; };
struct Fall { double x, y, h, w; };
struct Pt { double x = 0, y = 0; };
struct ArenaDef { double x0 = 0, x1 = 0, floor = 0; std::string boss; };

struct Level {
  int index = 0, w = 0, h = 0, theme = 0;
  const Stage* stage = nullptr;
  bool roof = false, jet = false, swim = false, hasExit = false, hasArena = false;
  std::vector<uint8_t> tiles, back;
  Pt start, exit, goal;
  ArenaDef arena;
  std::vector<SpawnDef> spawns;
  std::vector<ItemDef> items;
  std::unordered_map<int, Prize> prizes;
  std::unordered_map<int, double> blockHp;
  std::vector<Pt> checkpoints;
  std::vector<Mover> movers;
  std::vector<Crusher> crushers;
  std::vector<Area> fans, currents;
  std::vector<Field> fields;
  std::vector<Switch> switches;
  std::unordered_map<int, std::vector<std::array<int, 4>>> gates;
  std::vector<Deco> deco;
  std::vector<Fall> falls;
  double time = 0;
  std::vector<uint8_t> seen;
  std::vector<float> depth;
};
namespace Levels {
bool load(const std::string& file);              // reads maps.txt
std::shared_ptr<Level> build(int index);
void setTile(Level& lv, int x, int y, uint8_t id);
}

struct Body { double x = 0, y = 0, w = 0, h = 0, vx = 0, vy = 0, dropT = 0; Mover* mover = nullptr; };
struct Arena { double x0 = 0, x1 = 0, floor = 0; bool locked = false; std::string boss; };
struct MoveRes { double wall = 0; bool ground = false, ceil = false; };
struct Player {
  double x = 0, y = 0, vx = 0, vy = 0;
  bool onGround = false;
  double coyote = 0, jumpBuf = 0, dropT = 0;
  bool crouch = false;
  Mover* mover = nullptr;
  bool fan = false;
  double face = 1, aim = 0, fireCd = 0, muzzle = 0, runPh = 0, inv = 2.2, dead = 0;
  double gyro = 0, roll = 0, mineCd = 0, shield = 0, hurtT = 0, liquidT = 0, look = 0, lookT = 0, dash = 0;
  uint32_t muzzleRGB = 0xffdc8c;
  struct Beam { bool on = false, cast = false; double a = 0, t = 0, tick = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0, L = 0, seed = 0; } beam;
};
namespace P {
inline bool solid(int id) { return id == TL::ROCK || id == TL::METAL || id == TL::CRACK || id == TL::PRIZE || id == TL::USED || id == TL::GATE || id == TL::CONVL || id == TL::CONVR; }
inline bool oneway(int id) { return id == TL::PLAT || id == TL::CRUMBLE; }
int tile(const Level& lv, int tx, int ty);
bool boxSolid(const Level& lv, double x0, double y0, double x1, double y1, int* tx = nullptr, int* ty = nullptr);
struct Opt { const Arena* arena = nullptr; std::vector<Mover>* movers = nullptr; bool oneway = true; };
MoveRes moveBody(const Level& lv, Body& b, double dt, const Opt& o = {});
const Area* fanAt(const Level& lv, double x, double y);
struct Want { bool left = false, right = false, down = false, jump = false, jumpHit = false, lock = false; };
struct Step { bool jumped = false, dropped = false, ground = false, ceil = false; double landV = 0, wall = 0; };
Step stepPlayer(const Level& lv, Player& p, const Want& it, double dt, bool ball, const Arena* arena, std::vector<Mover>* movers, bool noJump);
void stepMover(Mover& m, double dt);
bool touch(const Level& lv, double x0, double y0, double x1, double y1, int id, int id2);
}
}  // namespace IR
