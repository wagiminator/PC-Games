// COLD BEARING: the sea, the two boats and everything that makes a sound. Knows nothing about pictures or loudspeakers.
// Lengths are kilometres, times seconds, bearings degrees (0 = north, 90 = east), depths metres.
#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <vector>
#include "core.h"

namespace Sea {
constexpr float MW = 12, MH = 8;              // the chart
constexpr float SOUND = 1.5f;                 // km/s, as in the real sea
constexpr float LAYER = 60;                   // depth of the layer
constexpr float PING_SAME = 7, PING_CROSS = 3;   // how far an echo can still be heard
constexpr float PING_COOL = 12, RELOAD = 18, DIVE = 8, FISH_SPEED = 0.13f, FISH_RUN = 7;
constexpr int BINS = 180;

struct V { float x = 0, y = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y}; }
inline V operator*(V a, float k) { return {a.x * k, a.y * k}; }
inline float len(V a) { return std::hypot(a.x, a.y); }
inline float norm(float d) { d = std::fmod(d, 360.f); return d < 0 ? d + 360 : d; }
inline float turn(float from, float to) { float d = norm(to - from); return d > 180 ? d - 360 : d; }   // -180..180
inline float bearing(V from, V to) { V d = to - from; return norm(std::atan2(d.x, -d.y) * 180 / U::PI); }
inline V heading(float deg) { float a = deg * U::PI / 180; return {std::sin(a), -std::cos(a)}; }

enum Band { ABOVE = 0, BELOW = 1 };
enum Gear { STOP = 0, SLOW, HALF, FULL };
extern const float SPEED[4];                  // km/s
float gearNoise(int gear, int band);

/* ---------- the chart ---------- */
struct Chart {
  static constexpr int GX = 240, GY = 160;    // 50 m
  static constexpr int PX = 48, PY = 32;      // 250 m, for finding a way
  std::vector<float> d;                       // depth, <= 0 is land
  std::vector<uint8_t> open_;
  uint32_t seed = 1;
  std::vector<V> wrecks;
  void make(uint32_t seed, int islands = 4);
  float depth(V p) const;
  bool inside(V p, float m = 0) const { return p.x >= m && p.y >= m && p.x <= MW - m && p.y <= MH - m; }
  bool deep(V p) const { return depth(p) > LAYER + 4; }
  bool clear(V a, V b, float need = 6) const;      // nothing shallower between two points
  bool free(V p) const;                            // room for a boat
  std::vector<V> way(V a, V b) const;              // around the land; empty if there is none
};

enum Kind { SCREW = 0, DECOY, FISH, MERCHANT, WHALE };

struct Mark { float t; V p; int band; };
struct Boat {
  V pos; float course = 0, want = 0, speed = 0;
  int gear = SLOW, band = ABOVE, wantBand = ABOVE; float diveT = 0;
  std::vector<V> route;
  int hull = 2, fish = 8, decoys = 2; float tube[2] = {0, 0}, pingCool = 0, safe = 0;
  float noise = 0;
  std::vector<Mark> track;
  bool ready() const { return fish > 0 && (tube[0] <= 0 || tube[1] <= 0); }
  int loaded() const { return std::min(fish, (int)(tube[0] <= 0) + (int)(tube[1] <= 0)); }
  float topSpeed(int g) const { return SPEED[g] * (hull < 2 ? 0.8f : 1); }
};
struct Fish { int id, owner; V pos; float course; int band; float run = 0; bool lock = false; V aim; float aimRun; bool dead = false; float t = 0; };
struct Bait { int id, owner; V pos; float course; int band; float life = 75; };
struct Ship { bool on = false; V pos; float course = 0; std::vector<V> route; float speed = 0.035f; };
struct Cow { V pos; float course = 0; int band = BELOW; float song = 0, next = 20; };   // a whale
struct Ring { int id, owner; V pos; float r = 0; int band; float max; uint32_t seen = 0; };

// what a boat hears at the moment, measured four times a second
struct Heard { int id, kind; float brg, snr, trueBrg; bool own; };

enum What { PINGED, ECHO, LAUNCH, BOOM, HIT, SUNK, LOADED, GROUND, SHOAL, DIVED, PING_OUT, FISH_LOCK, FISH_OUT, BAIT_OUT, EDGE, FIRED, ECHO_END };
struct Ev { int what; V pos; float brg = 0, val = 0; int id = 0, band = 0; };
struct Note { float t; int side; int what; V pos; V to; };   // for the evaluation after the battle

struct Trace { int id, kind, owner; std::vector<Mark> m; };   // everything else that was under way, for the evaluation

struct World {
  Chart chart;
  Boat boat[2];
  std::vector<Fish> fish;
  std::vector<Bait> baits;
  std::vector<Ring> rings;
  Ship ship; Cow cow;
  float t = 0, shipT = 45;
  int nextId = 100;
  bool over = false; int winner = -1; float overT = 0;
  bool traffic = true;
  std::vector<Heard> heard[2];
  float spectrum[2][BINS] = {};
  std::deque<Ev> events[2];
  std::vector<Note> notes;
  std::vector<Trace> traces;
  std::mt19937 rng{1};

  void begin(uint32_t seed, int islands = 4);
  void step(float dt);
  // orders
  bool ping(int side);
  bool fire(int side, V at, int band);
  bool bait(int side);
  void dive(int side, int band);
  void goTo(int side, V p);
  void steer(int side, float course);
  // physics of sound
  float level(V src, int srcBand, float noise, V at, int band) const;
  float floorOf(int side) const;
  float audible(int side) const;              // how far a slow boat in the same water would hear this one

 private:
  struct Later { float t; int side; Ev ev; };
  std::vector<Later> later;
  float hearT = 0, trackT = 0;
  float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
  float gauss(float s) { return std::normal_distribution<float>(0, s)(rng); }
  void tell(int side, Ev e) { events[side].push_back(e); }
  void moveBoat(int side, float dt);
  void moveFish(float dt);
  void moveRings(float dt);
  void listen(int side);
  void boom(V p, int victim, int band);
  void trace(int id, int kind, int owner, V p, int band);
};

/* ---------- a captain who knows only what his boat hears ---------- */
struct Skill { float gear2 = 0.3f, pingUrge = 0.3f, attack = 0.5f, aimError = 0.1f, layer = 0.5f, react = 1.5f, seeThrough = 0.3f, pause = 0.3f; int salvo = 1; float cool = 28; float cunning = 0; float odds = 0, patience = 60; };   // odds: how sure he wants to be before he fires; 0 = goes by feeling
struct Captain {
  int side; Skill k;
  struct P { V p; float c, v, w; int band; };
  std::vector<P> ps;
  V mean; float spread = 9, meanC = 0, meanV = 0; float below = 0.5f;
  Captain(int side, const Skill& s, uint32_t seed);
  void begin(const World& w);
  void think(World& w, float dt);
 private:
  std::mt19937 rng;
  float t = 0, tick = 0, goalT = 0, fireT = 25, evadeT = 0, lastInfo = 0, pingT = 40, stopT = 0, moveFor = 30, noInfoT = 0, bandT = 30, swing = 1, echoAt = -1, alarmT = -1, alarmBrg = 0;
  bool baited = false, quiet = false;
  struct Ear { int id; float s0 = 0, t0 = 0, r = 99; int band = -1; bool judged = false; };   // a torpedo he listens to
  std::vector<Ear> ears; float dodgeT = -9;
  std::vector<V> echoes, known;
  struct Track { int id; float t; bool fake, decided; };
  std::vector<Track> tracks;
  float rnd(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
  float gauss(float s) { return std::normal_distribution<float>(0, s)(rng); }
  void predict(const World& w, float dt);
  void weigh(const World& w);
  void resample(const World& w);
  void stats();
  void goal(World& w);
  float chance(const World& w, V at, int band, std::vector<char>* covered) const;
  bool shoot(World& w);
  bool dodge(World& w);
};
extern const Skill CAPTAINS[3];
}  // namespace Sea
