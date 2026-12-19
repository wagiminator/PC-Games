// MOOR MEADOW: the data and objects shared by the modules
#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace MM {
constexpr float W = 1280, H = 720;
extern std::string dataDir;

/* ---------- the moor: 30 x 15 cells of 40 logical pixels ---------- */
constexpr int GW = 30, GH = 15;
constexpr float CELL = 40, MX = 40, MY = 62;  // top left corner of the map on the screen
constexpr float SEASON = 50;                  // game seconds per season (at normal speed)
constexpr float YEAR = SEASON * 4;

enum Veg : uint8_t { NONE = 0, HEATHER, BIRCH, WILLOW, SNAG, SEDGE, COTTON, MOSS, REED, VEG_N };
extern const char* VEG_NAME[VEG_N];
enum Season { SPRING = 0, SUMMER, AUTUMN, WINTER };
extern const char* SEASON_NAME[4];

struct Cell {
  float z = 0;                         // height of the peat surface (m)
  bool ditch = false, dam = false, outlet = false;
  float d = 0;                         // water standing on the ground or in the ditch (m)
  float m = 0.5f, ms = 0.5f;           // wetness of the peat 0..1 (1 = water table at the surface), smoothed
  uint8_t veg = NONE;
  float age = 1;                       // growth 0..1 (size of the plants)
  float stress = 0;                    // birches and willows standing in water
  float stump = 0;                     // seconds a cut stump stays visible
  float cool = 0;                      // moss picked here: grows back first
  uint32_t var = 0;                    // fixed random number for the look
  float bottom() const { return ditch ? (dam ? z + 0.12f : z - 0.7f) : z; }
  float table() const { return z - (1 - m) * 0.8f; }
  bool peat() const { return !ditch; }
};

enum Species { FROG = 0, SUNDEW, DRAGONFLY, CURLEW, COTTONSEA, CRANES, SPECIES_N };
extern const char* SPECIES_NAME[SPECIES_N];
extern const char* SPECIES_HINT[SPECIES_N];
enum GoalKind { G_WET = 0, G_MOSS, G_BIRCH, G_COTTON, G_SINK, G_SPECIES };
struct Goal { int kind = G_WET; float target = 0; };
struct MapDef {
  const char* name;
  const char* blurb;
  uint32_t seed;
  int shape;      // 0 little fen, 1 birch hollow, 2 old peat cut, 3 crane fen
  int wood, moss;
  bool sluice;    // the main ditch leaves the map through an old sluice that can be closed
  Goal goals[3];
};
constexpr int MAPS = 4;
extern const MapDef MAPDEF[MAPS];
std::string goalText(const Goal& g);
std::string goalShort(const Goal& g);  // for the bottom bar

// tools of the players
enum Tool { T_DAM = 0, T_CUT, T_GATHER, T_PLANT, TOOLS };
extern const char* TOOL_NAME[TOOLS];
constexpr int DAM_WOOD = 2, SLUICE_WOOD = 4, SPRING_WOOD = 3, MOSS_MAX = 12;

struct World {
  Cell c[GH][GW];
  int map = 0;
  float time = 0;                      // game seconds since the start (year 1, spring)
  int wood = 0, moss = 0;
  bool sluiceClosed = false;
  int ox = 0, oy = 0;                  // the outlet
  // weather: 0 clear, 1 clouds, 2 rain, 3 heavy rain
  int weather = 0;
  float weatherT = 10, rain = 0, rainWanted = 0, cloud = 0;
  uint32_t rng = 1;
  // figures
  int peatCells = 1;
  float wet = 0, mossPct = 0, birchPct = 0, cottonPct = 0, waterCells = 0, reedCells = 0, shallow = 0;
  float co2Rate = 0;                   // tonnes CO2 a year at the moment: + breathed out, - taken in
  float co2Year = 0, co2Last = 0;      // this year so far, the whole last year
  bool lastYearDone = false;
  bool goalDone[3] = {false, false, false};
  float goalTime[3] = {0, 0, 0};
  bool species[SPECIES_N] = {};
  float speciesTime[SPECIES_N] = {};
  float speciesHold[SPECIES_N] = {};
  bool finished = false;
  float finishTime = 0;
  int dams = 0, cut = 0, planted = 0, gathered = 0;
  // the look: cells whose picture must be drawn again
  std::vector<int> dirty;
  uint32_t look[GH][GW] = {};
  // what happened (for sounds and messages)
  struct Note { int kind; int x, y; int arg; };  // kinds below
  std::vector<Note> notes;
  float tickAcc = 0, vegAcc = 0;

  void generate(int mapIndex);
  void update(float dt);               // game seconds
  int season() const { return (int)(std::fmod(time, YEAR) / SEASON); }
  int year() const { return (int)(time / YEAR) + 1; }
  float seasonT() const { return std::fmod(time, SEASON) / SEASON; }
  bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < GW && y < GH; }
  float progress(const Goal& g) const;  // 0..1
  bool goalMet(const Goal& g) const { return progress(g) >= 1; }
  // tools: returns an empty string when done, else why not
  std::string act(int tool, int x, int y);
  std::string why(int tool, int x, int y) const;  // what the tool would do here ("" if nothing)
  std::string describe(int x, int y) const;
  std::string save() const;
  bool load(const std::string& s);
  void markAll();
  // the computer ranger of the test mode
  bool autoAct(int& tool, int& x, int& y);

 private:
  void tick(float dt);
  void growth(float dt);
  void measure(float dt);
  void weatherStep(float dt);
  float rnd();
  void touch(int x, int y);
  uint32_t lookOf(int x, int y) const;
};
enum NoteKind { N_SEASON = 0, N_WOOD, N_GOAL, N_SPECIES, N_FINISHED, N_RAIN, N_RAIN_END, N_BIRCH_DIES };
extern World world;

/* ---------- gfx.cpp ---------- */
namespace Gfx {
void init(const std::string& dataDir);
const Img& painting(const std::string& name);
void scenery(Canvas& ctx, const std::string& name, float t, float dim = 0);
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a);
struct Sprite { Img img; float ax = 0, ay = 0; };
const Sprite& sprite(const std::string& name);
// x, y: anchor (feet); h: height in logical pixels; tint: multiply colour; rot: turn around the anchor
void sprite(Canvas& ctx, const std::string& name, float x, float y, float h, bool mirror = false, float alpha = 1);
void spriteRot(Canvas& ctx, const std::string& name, float x, float y, float h, float rot, float alpha = 1);
// effects
void burst(float x, float y, Rgb c, int n, float speed = 120);
void flecks(float x, float y, Rgb c, int n);  // wood chips, moss crumbs
void floatText(float x, float y, const std::string& s, Rgb c);
void fxUpdate(float dt);
void fxDraw(Canvas& ctx);
void fxClear();
// the moor itself: ground, water and plants, prepared at the resolution of the screen
void terrainDraw(Canvas& ctx, const World& w, float t);
void terrainReset();
void terrainUpdate(const World& w);   // draws changed cells (within a time budget)
// the little map pictures of the setup screen
void miniMap(Canvas& ctx, const World& w, float x, float y, float cell);
}  // namespace Gfx

/* ---------- the choices for the next game ---------- */
struct Setup { int map = 0, players = 2; bool resume = false; };
extern Setup setup;

/* ---------- screens.cpp ---------- */
namespace UI {
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#fffaf0", Align align = Align::Center);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color = "#ffffff", Align align = Align::Center, int weight = 700);
void panel(Canvas& ctx, float x, float y, float w, float h, float a = 0.55f);
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align = Align::Left);
bool inRect(float mx, float my, float x, float y, float w, float h);
struct Item {
  std::function<std::string()> label;
  std::function<void()> action;
  std::function<void(int)> adjust;
  std::function<bool()> hidden;
};
struct Menu { std::vector<Item> items; int sel = 0; float y = 300, w = 440, h = 54, gap = 10, cx = W / 2; };
void menuInput(Menu& m);
void menuDraw(Canvas& ctx, Menu& m, float t);
std::string playerName(int p);
std::string pairName();
void init();
}  // namespace UI

/* ---------- play.cpp ---------- */
void initPlay();
bool paused();
void pauseGame();
void autosave();
bool hasSave();
}  // namespace MM
