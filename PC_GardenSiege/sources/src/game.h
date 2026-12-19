// GARDEN SIEGE (native): the game – plants, zombies, the board, levels, save game, drawing helpers and sprites.
// One header for the modules that port js/draw.js, gfx.js, rig.js, plants.js, zombies.js, levels.js, game.js and ui.js.
#pragma once
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace GS {
using U::H;
using U::W;
using Str = std::string;
using Strs = std::vector<std::string>;

struct Plant;
struct Zombie;
struct Btn;
struct Shot;
using PlantP = std::shared_ptr<Plant>;
using ZombieP = std::shared_ptr<Zombie>;

/* ================= drawing helpers (draw.js) ================= */
// a colour that may be absent (null in the browser version)
struct Col {
  bool on = false;
  BLRgba32 v{0};
  Col() = default;
  Col(std::nullptr_t) {}
  Col(const char* s) : on(s != nullptr), v(s ? css(s) : BLRgba32(0)) {}
  Col(const Str& s) : on(true), v(css(s)) {}
  Col(BLRgba32 c) : on(true), v(c) {}
};
namespace D {
extern const char* OUT;
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke = OUT, float lw = 3);
void ellipse(Canvas& c, float x, float y, float rx, float ry, Col fill, Col stroke = OUT, float lw = 3, float rot = 0);
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke = OUT, float lw = 3);
void poly(Canvas& c, std::initializer_list<float> pts, Col fill, Col stroke = OUT, float lw = 3);
void poly(Canvas& c, const std::vector<float>& pts, Col fill, Col stroke = OUT, float lw = 3);
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col = OUT, float lw = 3);
struct TextOpt { bool outline = true; float lw = 0; const char* oc = "#1d2a10"; Family font = Family::Comic; int weight = 400; Baseline base = Baseline::Middle; };
void text(Canvas& c, const Str& s, float x, float y, float size, Col col = "#fff", Align align = Align::Center, TextOpt opt = {});
TextOpt body(int weight = 900);  // { outline: false, font: D.FONT2, weight }
TextOpt plain();                // { outline: false }
float para(Canvas& c, const Str& s, float x, float y, float w, float size, Col col = "#2a2a1a", float lh = 1.28f);
void button(Canvas& c, const Btn& b, bool hover, Col color = nullptr, bool disabled = false, float size = 0);
void panel(Canvas& c, float x, float y, float w, float h, const char* col = "#f5ead0");
void sun(Canvas& c, float x, float y, float r, float t, bool small = false);
void coin(Canvas& c, float x, float y, const Str& kind, float t);
void shovel(Canvas& c, float x, float y, float s = 1);
void hand(Canvas& c, float x, float y);
// the pointer: as hardware cursor for the mouse (larger than the system's), drawn by the game for keyboard and gamepad
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
void background(Canvas& c, const Str& area, int rows);
void fog(Canvas& c, float t);
void grave(Canvas& c, float x, float y);
void crater(Canvas& c, float x, float y, float a);
void mower(Canvas& c, float x, float y, const Str& kind);
void vase(Canvas& c, float x, float y, const Str& kind);
void brain(Canvas& c, float x, float y);
void packetFrame(Canvas& c, float x, float y, float w, float h, bool enabled);
struct PacketOpt { float w = 0, h = 0; bool enabled = true, selected = false, zombie = false, showCost = true; int cost = -1; float cd = 0; };
void packet(Canvas& c, const Str& id, float x, float y, PacketOpt o = {});
void shadow(Canvas& c, float x, float y, float w = 34, float a = 0.25f);
}  // namespace D

/* ================= sprites (gfx.js, rig.js) ================= */
namespace Gfx {
bool load(const Str& dir);
bool has(const Str& key);
void spr(Canvas& c, const Str& key, const Str& mode = "");
void sprAt(Canvas& c, const Str& key, float x, float y, float s = 1, float rot = 0, const Str& mode = "");
struct Rect { float x, y, w, h; };
Rect rect(const Str& key);
void drawItem(Canvas& c, const Str& kind, float x, float y, float s = 1);
bool shot(Canvas& c, const Shot& b, float t);
bool award(Canvas& c, const Str& kind);
// the zombie skeleton; look: walker (by id), driver, driver2 (catapult), bungee, zed
void zombieBody(Canvas& c, const Zombie& z, const Str& look);
bool fitZombie(Canvas& c, const Str& id, float x, float y, float w, float h, bool anim);
void setDraws();
}  // namespace Gfx

/* ================= plants and zombies ================= */
enum class Layer { Base, Main, Shell, Extra };

struct PlantDef {
  Str id, name, desc, stats, upgradeOf;
  int cost = 0, price = 0, spiky = 0, wide = 0;
  float recharge = 7.5f, hp = 300;
  Layer layer = Layer::Main;
  bool sun = false, instant = false, defensive = false, ground = false, mushroom = false, aquatic = false, waterOnly = false,
       onGrave = false, tall = false, torch = false, umbrella = false, lobber = false, hidden = false;
  std::function<void(Plant&)> init;
  std::function<void(Plant&, float)> update, tick;
  std::function<bool(Plant&, Zombie&)> onBite;
  std::function<void(Canvas&, Plant&)> draw;
  bool hasOffset = false;  // drawOffset: (dx, dy)
};

struct Plant {
  const PlantDef* def = nullptr;
  Str id;
  int row = 0, col = 0;
  float x = 0, y = 0, hp = 0, maxHp = 0, age = 0, t = 0, anim = 0;
  Layer layer = Layer::Main;
  bool asleep = false, dead = false, preview = false, armed = false, ready = false, blown = false, ladder = false,
       shoveled = false, bitten = false, coffee = false, gold = false;
  float rise = 0, glow = 0, burstT = 0, t2 = 0, chew = 0, bite = 0, hide = 0, grow = 0, pt = 0, chewed = 0;
  int burstN = 0, charges = 0, puffs = 0;
  Str state, item;          // squash state, magnet item
  float tx = 0, x0 = 0, dx = 0, dy = 0;
  ZombieP target, grab;
};

struct Armor { Str kind; float hp = 0, max = 0; };
struct ZombieDef {
  Str id, name, desc, tough = "Low";
  float hp = 270, speed = 1, scale = 0;
  bool swim = false, noSwim = false, water = false, vehicle = false, noEat = false, noHypno = false, noDivert = false, boss = false,
       hidden = false, noClimb = false, noArms = false;
  std::optional<Armor> armor, shield;
  std::function<void(Zombie&)> init;
  std::function<bool(Zombie&, float)> update;
  std::function<bool(Zombie&, Plant&)> onPlant;
  std::function<void(Canvas&, Zombie&)> draw;
  std::function<bool(const Zombie&)> targetable;
};

struct Zombie {
  const ZombieDef* def = nullptr;
  Str id;
  int row = 0, wave = -1;
  float x = 0, y = 0, hp = 0, bodyMax = 0, maxHp = 0, mul = 1, speed = 0, dir = -1, age = 0, walk = 0, scale = 1;
  float slowT = 0, freezeT = 0, butterT = 0, eatMul = 1, hitT = 0;
  std::optional<Armor> armor, shield;
  Str state = "walk";
  bool dead = false, gone = false, escaped = false, blown = false, ash = false, mowed = false, hypno = false, hypnoSet = false,
       moving = false, armLost = false, airborne = false, lostWalk = false, headless = false;
  float dying = 0, drowning = 0, rise = 0, airT = 0, airT0 = 0, airFrom = 0, airTo = 0, hop = 0, lift = 0, pause = 0;
  // specials
  bool jumped = false, rage = false, submerged = false, dolphin = false, box = false, flying = false, pick = false, underground = false,
       pogo = false, thrown = false;
  float callT = 1.2f, jackT = 0, fall = 0, emerge = 0, throwing = 0, t = 0, drop = 0, shootT = 1, placing = 0, garlicT = 0, throwT = 0, anim = 0;
  int balls = 0;
  struct Jump { float t, T, x0, x1, h; };
  std::optional<Jump> jump;
  struct Smash { float t = 0; PlantP p; bool done = false; };
  std::optional<Smash> smash;
  struct Divert { int from, to; float t; };
  std::optional<Divert> divert;
  struct Climb { float t, x0, x1; };
  std::optional<Climb> climb;
  Str phase, deliver;
  int col = 0;
  const PlantDef* carry = nullptr;
  std::vector<ZombieP> backups;
  PlantP placeOn, eatPlant;
  ZombieP eatZombie;
};

struct Boss {
  float hp = 0, maxHp = 0, t = 0, st = 3, act = 6, head = 0, x = 1110, hit = 0, deadT = 0, rise = 0, frozen = 0;
  Str state = "intro";
  bool dead = false, done = false;
  struct Foot { int row; float t = 0; bool done = false; };
  struct Rv { int row, col; float t = 0; bool done = false; };
  struct Ball { Str kind; int row; float t = 0, x = 1000; bool rolling = false; };
  std::optional<Foot> foot;
  std::optional<Rv> rv;
  std::optional<Ball> ball;
};

extern std::map<Str, PlantDef> PLANTS;
extern Strs PLANT_ORDER;
extern std::map<Str, ZombieDef> ZOMBIES;
extern Strs ZOMBIE_ORDER;
void initPlants();
void initZombies();
const PlantDef& P(const Str& id);
const ZombieDef& Z(const Str& id);
namespace BossAI {
Boss create(float hp);
void update(Boss& b, float dt);
bool counter(Boss& b, const Str& kind, int row = -1);
void hurt(Boss& b, float dmg);
void draw(Canvas& c, Boss& b);
void drawZed(Canvas& c, float x, float y, float s);
}  // namespace BossAI

/* ================= levels (levels.js) ================= */
struct Geo { float x0, y0, cw, ch, scale, x1; int rows, cols = 9; std::vector<bool> water; bool roof = false; };
const Geo& geoOf(int rows, const Str& area);
struct Area { Str name; int rows; bool night, sky; Str song, mower; bool graves = false, fog = false; };
extern std::map<Str, Area> AREAS;
extern Strs AREA_IDS, AWARDS, UPGRADES;
struct VaseSpec { int c0 = 4, c1 = 8; Strs plants, zombies; int plantVases = 0, zombieVases = 0; };
struct IZSpec { Strs zombies; std::vector<std::pair<Str, float>> plants; int cols = 4; };
struct Spec {
  Str key, mode, area, title, special, award, newZombie, hint;
  int L = -1, rows = 5, waves = 0, startSun = 50, graves = 0, fogCols = 0, prePots = 0, plantCols = 0, sunGoal = 0, rounds = -1, roundWaves = 0;
  float k = 0.5f, firstWave = 18, bossHp = 40000;
  bool sky = false, chooser = false, mowers = true, whack = false, tiny = false, bungeeDrop = false, boss = false, slots = false, raining = false,
       columns = false, invisible = false, fast = false, storm = false, graveGrow = false, laststand = false, noSunPlants = false,
       survival = false, hard = false, endless = false, hasSeeds = false;
  std::vector<int> activeRows;
  Strs seeds, pool, conveyor;
  std::optional<VaseSpec> vase;
  std::optional<IZSpec> izombie;
  bool roundsSet() const { return rounds >= 0 && roundWaves > 0; }
};
struct ListItem { Str id, name, desc, needs; int req = 0; bool endless = false; std::function<Spec()> spec; };
extern std::vector<Spec> ADVENTURE;
extern std::vector<ListItem> MINIGAMES, PUZZLES, SURVIVAL;
extern std::map<Str, int> ZCOST;
struct Wave { Strs list; bool flag, final; };
Wave makeWave(const Spec& spec, int i, int total, int round);
void initLevels();

namespace Save {
extern int adv, coins, slotsN;
extern std::set<Str> owned, mini, puzzle, surv;
extern std::map<Str, int> best;
extern bool unlockAll;
void load();
void save();
void reset();
int progress();
Strs plants();
int slots();
void addCoins(int v);
bool owns(const Str& item);
}  // namespace Save

/* ================= the board (game.js) ================= */
struct Shot {
  Str kind, nut;
  float x = 0, y = 0, vx = 0, vy = 0, dmg = 20, dist = 0, life = 3000, rot = 0;
  int row = 0, startCol = 0, hits = 0, lastDir = 0;
  bool free = false, lob = false, tp = false, hasTy = false, hasToRow = false;
  float ty = 0, x0 = 0, y0 = 0, t = 0, T = 1, tx = 0;
  int toRow = 0;
  ZombieP target;      // homing and lobbed shots
  bool targetBoss = false;
  PlantP plantTarget;  // basketballs
  Plant* torched = nullptr;
  std::set<Zombie*> hitSet;
};
struct Item {
  Str type, kind, id;
  float x = 0, y = 0, vx = 0, vy = 0, gy = 0, t = 0, life = 9, value = 0, cx = 0, cy = 0, bob = 0;
  bool hasVx = false, hasVy = false, fall = false, collect = false, gone = false, collected = false;
};
using ItemP = std::shared_ptr<Item>;
struct Part {
  Str kind, item;
  float x = 0, y = 0, vx = 0, vy = 0, r = 0, life = 1, max = 1, grav = 0, y0 = 0;
  bool hasY0 = false, skin = false;
  BLRgba32 col{0}, rgb{0};
};
struct FloatText { Str s; float x, y; BLRgba32 col; float t = 0; };
struct Banner { Str text; float t = 0; bool big = false, red = false, keep = false; };
struct Tool { Str kind, id; int idx = -1; bool zombie = false; ItemP item; PlantP p; };
struct Cell { PlantP base, main, shell, extra; bool grave = false; float graveRise = 0, crater = 0; struct Vase { Str kind, content, mark; }; std::optional<Vase> vase; };
struct Seed { Str id; bool zombie = false; float cd = 0, max = 1; };
struct Mower { Str state, kind; float x = 0; };
struct Btn {
  float x = 0, y = 0, w = 0, h = 0;
  Str label;
  bool back = false, disabled = false, custom = false, focusable = false;
  Col color;
  float size = 0;
  std::function<void()> act;
  // payload of the custom buttons
  Str id, kind, area;
  int L = -1, idx = -1;
  bool known = false, done = false;
  const ListItem* it = nullptr;
  int shopIdx = -1;
};

namespace G {
extern Spec spec;
extern Str area;
extern const Area* A;
extern bool night, started;
extern const Geo* geo;
extern std::vector<bool> active;
extern std::vector<std::vector<Cell>> cells;
extern std::vector<PlantP> plants;
extern std::vector<ZombieP> zombies;
extern std::vector<Shot> shots;
extern std::vector<ItemP> items;
extern std::vector<Part> parts;
extern std::vector<FloatText> texts;
extern int sun, wave, round, flagsDone, totalWaves, streak;
extern float t, shake, fogClear, intro;
extern std::optional<Boss> boss;
extern std::optional<Banner> banner;
extern Str lost;        // "" while playing, "brains" or a message
extern Str result;      // "" or "won"
extern bool roundBreak;
extern ItemP award;
extern std::optional<Tool> tool;
extern std::vector<Seed> seeds;
extern std::optional<Btn> continueBtn;
extern Btn MENU_BTN;
extern std::vector<std::pair<float, float>> lanterns;  // for the fog
void prepare(const Spec& s);
void begin(const Strs& seedIds);
void areaMusic();
void nextRound(const Strs* seedIds = nullptr);
void update(float dt);
// "consumed" when a right click or back cancelled the tool
bool input(float dt);
void drawBoard(Canvas& c, bool preview = false);
void drawHud(Canvas& c);
void drawPlantIcon(Canvas& c, const Str& id, float x, float y, float s, bool zombie = false);
Plant dummyPlant(const Str& id);
Zombie dummyZombie(const Str& id, float age = 0);
// used by plants, zombies and the boss
float colX(int c);
float rowY(int r);
bool rowOk(int r);
bool isWater(int r);
void sfx(const Str& n);
void say(const Str& t, float gap = 0.7f, bool force = false);
void shoot(const Str& kind, float x, float y, int row, float dir = 1, float life = 3000, std::optional<std::pair<float, float>> v = std::nullopt, ZombieP target = nullptr, bool fromY = false, bool homingBoss = false);
bool anyAhead(int row, float x, float range, const Str& kind);
bool anyBehind(int row, float x);
ZombieP firstInRange(int row, float x0, float x1, const Str& kind);
bool targetable(const Zombie& z, const Str& kind);
void hurt(Zombie& z, float dmg, const Str& kind, float fromX = NAN);
void blast(float x, float y, float rx, float span, float dmg, const Str& kind = "explode");
void boomFx(float x, float y, float size, BLRgba32 rgb, bool big = false);
void floatText(const Str& s, float x, float y, const char* col = "#fff");
void removePlant(Plant& p, bool silent = false);
void removeGrave(int r, int c);
void addSun(float x, float y, int value, bool sky = false, float gy = 0);
void addCoin(float x, float y, const Str& kind);
void addCrater(int r, int c);
void shakeIt(float v);
void flash(BLRgba32 rgb, float a);
void swallow(Zombie& z);
void drown(Zombie& z);
void popVehicle(Zombie& z);
void blowAway();
void freezeAll();
void burnRow(int row);
void fume(int row, float x0, float x1, float dmg);
bool inGloom(const Plant& p, const Zombie& z);
Str magnetPull(Plant& p);
void magnetCoin();
bool summonDancers(Zombie& z);
void jackBoom(Zombie& z);
void throwImp(Zombie& z);
void splitSled(Zombie& z);
bool basketball(Zombie& z);
std::pair<int, int> bungeeTarget(Zombie& z);
ZombieP spawnZombie(const Str& id, int row, float x, int wave = -1, bool rise = false, float airFrom = NAN, float airT = 0);
ZombieP lobTargetZ(int row, float x, bool& boss);
ZombieP anyTarget(bool preferFlying, bool& boss);
bool starSees(const Plant& p);
bool plantAhead(const Zombie& z);
void lob(const Str& kind, const Plant& p, ZombieP z, bool bossTarget);
std::vector<PlantP> plantsInRow(int r);
void crushPlant(Plant& p);
void crushCell(int r, int c);
PlantP topPlant(int r, int c);
bool umbrellaCovers(int r, int c);
void umbrellaBlock(int r, int c);
void setIce(int r, float x);
float iceX(int r);
void dirt(float x, float y, const char* col = nullptr);
void puff(float x, float y, BLRgba32 col, int n = 6);
void part(Part p);
void lose(const Str& why);
void bossDefeated();
}  // namespace G

/* ================= screens (ui.js) ================= */
namespace UI {
void init();
void startSpec(const Spec& spec, const Str& from, const ListItem* item = nullptr);
void pausePlay();
bool paused();  // the pause menu is open (the screen saver may run)
void autoChoose();
}  // namespace UI

}  // namespace GS
