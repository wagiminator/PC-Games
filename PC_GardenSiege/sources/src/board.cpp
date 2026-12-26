// GARDEN SIEGE (native): the board – plants, zombies, shots, sun and coins, waves, special modes, play input and
// drawing (js/game.js).
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace GS {
namespace I = Input;
namespace G {
/* ---------- state ---------- */
Spec spec;
Str area;
const Area* A = nullptr;
bool night = false, started = false;
const Geo* geo = nullptr;
std::vector<bool> active;
std::vector<std::vector<Cell>> cells;
std::vector<PlantP> plants;
std::vector<ZombieP> zombies;
std::vector<Shot> shots;
std::vector<ItemP> items;
std::vector<Part> parts;
std::vector<FloatText> texts;
int sun = 50, wave = 0, round = 0, flagsDone = 0, totalWaves = 0, streak = 0;
float t = 0, shake = 0, fogClear = 0, intro = 0;
std::optional<Boss> boss;
std::optional<Banner> banner;
Str lost, result;
bool roundBreak = false;
ItemP award;
std::optional<Tool> tool;
std::vector<Seed> seeds;
std::optional<Btn> continueBtn;
std::vector<std::pair<float, float>> lanterns;
static float skyT = 5, waveT = 18, sinceWave = 0, waveHp0 = 1, flashA = 0, storm = 0, stormT = 3, coinShow = 0, hintT = 0, rainT = -1, malletT = 0, malletX = 0, malletY = 0;
static bool hugeShown = false;
static std::vector<int> lastRows;
static std::optional<std::pair<float, float>> lastKill;
static int coinsGot = 0;
static BLRgba32 flashRGB(255, 255, 255);
static std::vector<float> ice, iceT;
static std::vector<Mower> mowers;
struct Preview { Str id; float x, y, age; };
static std::vector<Preview> preview;
struct BeltItem { Str id; float x; };
struct Belt { std::vector<BeltItem> items; float t = 1; Strs list; };
static std::optional<Belt> belt;
struct Slot { Str reels[3] = {"pea", "sunbloom", "nut"}; float spin = 0, cool = 0; };
static std::optional<Slot> slot;
static std::vector<bool> brains;
struct Kc { int r, c, b; };
static Kc kc{2, 2, 0};

/* ---------- layout of the top bar ---------- */
struct Bank { float x = 8, y = 6, px = 100, pw = 62, ph = 86, gap = 4; };
static const Bank BANK;
Btn MENU_BTN = [] { Btn b; b.x = 1150; b.y = 8; b.w = 120; b.h = 44; b.label = "Menu"; return b; }();
static Gfx::Rect packetRect(int i) { return {BANK.px + i * (BANK.pw + BANK.gap), BANK.y + 4, BANK.pw, BANK.ph}; }
static const std::map<Str, int> IZ_COST = {{"walker", 50}, {"cone", 75}, {"pole", 75}, {"bucket", 125}, {"football", 175}, {"miner", 125}, {"ladder", 150}, {"giant", 300},
                                           {"pogo", 200}, {"dancer", 350}, {"balloon", 150}, {"imp", 50}, {"door", 100}, {"jack", 100}};
static int izCost(const Str& id) { auto it = IZ_COST.find(id); return it == IZ_COST.end() ? 0 : it->second; }
static bool inR(float x, float y, const Gfx::Rect& r) { return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }
static bool inB(float x, float y, const Btn& r) { return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }

void sfx(const Str& n) { A::sfx(n); }
void say(const Str& t, float gap, bool force) { A::SayOpt o; o.gap = gap; o.force = force; A::say(t, o); }

static void setupVases();
static void setupIZombie();
static void addGrave(int c0, int c1, int* outR = nullptr, int* outC = nullptr);
PlantP addPlant(const Str& id, int r, int c, bool silent = false);

/* ================= setup ================= */
void prepare(const Spec& s) {
  spec = s;
  area = s.area;
  A = &AREAS.at(s.area);
  night = A->night;
  geo = &geoOf(s.rows ? s.rows : A->rows, s.area);
  int rows = geo->rows;
  active.clear();
  for (int r = 0; r < rows; r++) active.push_back(s.activeRows.empty() || U::has(s.activeRows, r));
  cells.assign(rows, std::vector<Cell>(9));
  plants.clear(); zombies.clear(); shots.clear(); items.clear(); parts.clear(); texts.clear();
  sun = s.startSun;
  t = 0; skyT = 5;
  tool.reset(); kc = {rows / 2, 2, 0};
  ice.assign(rows, INFINITY); iceT.assign(rows, 0);
  fogClear = 0;
  boss.reset(); belt.reset(); result.clear(); lost.clear(); banner.reset();
  wave = 0; round = 0; flagsDone = 0; waveT = s.firstWave; hugeShown = false; sinceWave = 0; waveHp0 = 1; lastRows.clear();
  totalWaves = s.roundsSet() ? s.roundWaves : s.waves;
  roundBreak = false; lastKill.reset(); award.reset(); coinsGot = 0; coinShow = 0;
  shake = 0; flashA = 0; flashRGB = BLRgba32(255, 255, 255); storm = 0; stormT = 3;
  mowers.clear();
  for (int r = 0; r < rows; r++) {
    Str kind = geo->water[r] ? "pool" : A->mower;
    bool has = s.mowers && active[r];
    if (kind == "pool" && !Save::owns("poolCleaner")) has = false;
    if (kind == "roof" && !Save::owns("roofCleaner")) has = false;
    mowers.push_back({has ? "ready" : "none", kind, geo->x0 - 60});
  }
  for (int i = 0; i < s.graves; i++) addGrave(4, 8);
  if (s.prePots) for (int r = 0; r < rows; r++) for (int c = 0; c < s.prePots; c++) if (active[r]) addPlant("pot", r, c, true);
  if (s.vase) setupVases();
  if (s.izombie) setupIZombie();
  preview.clear();
  if (!s.izombie && !s.vase && !s.pool.empty()) {
    for (int i = 0; i < 9; i++) preview.push_back({s.pool[i % s.pool.size()], U::rand(1190, 1260), U::rand(200, 690), U::rand(9)});
    std::sort(preview.begin(), preview.end(), [](const Preview& a, const Preview& b) { return a.y < b.y; });
  }
  seeds.clear();
  started = false;
  slot.reset(); streak = 0; rainT = 3; malletT = 0; intro = 0; continueBtn.reset();
  if (!s.izombie) brains.clear();
}

void begin(const Strs& seedIds) {
  seeds.clear();
  for (auto& id : seedIds) {
    const PlantDef& d = P(id);
    float cd = d.recharge >= 50 ? 35 : d.recharge >= 30 ? 20 : 0;
    seeds.push_back({id, false, cd, cd > 0 ? cd : d.recharge});
  }
  if (spec.izombie) { seeds.clear(); for (auto& id : spec.izombie->zombies) seeds.push_back({id, true, 0, 1}); }
  if (!spec.conveyor.empty()) { belt = Belt(); belt->list = spec.conveyor; }
  if (spec.slots) slot = Slot();
  if (spec.boss) boss = BossAI::create(spec.bossHp);
  started = true;
  hintT = spec.hint.empty() ? 0 : 24;
  intro = 2.4f;
  banner = Banner{"Ready…"};
  A::SayOpt o; o.rate = 1.1f;
  A::say("Ready. Set. Plant!", o);
  if (spec.boss) A::playSong("boss");
  else if (spec.mode == "mini" && !spec.survival) A::playSong("minigame");
  else areaMusic();
}
// the area's own song first, then the other songs of the same time of day
void areaMusic() {
  Str own = A->song;
  Strs group = A->night ? Strs{"night", "fog"} : Strs{"day", "pool", "roof"};
  Strs l = {own};
  for (auto& n : group) if (n != own) l.push_back(n);
  A::playList(l, true);
}
void nextRound(const Strs* seedIds) {
  if (seedIds) {
    std::vector<Seed> ns;
    for (auto& id : *seedIds) {
      auto it = std::find_if(seeds.begin(), seeds.end(), [&](const Seed& s) { return s.id == id; });
      ns.push_back(it != seeds.end() ? *it : Seed{id, false, 0, P(id).recharge});
    }
    seeds = ns;
  }
  round++; wave = 0; waveT = 12; hugeShown = false; roundBreak = false;
  banner = Banner{spec.endless ? "Flag " + std::to_string(flagsDone + 1) : "Round " + std::to_string(round + 1)};
}

/* ================= geometry ================= */
float colX(int c) { return geo->x0 + c * geo->cw + geo->cw / 2; }
float rowY(int r) { return geo->y0 + (r + 1) * geo->ch - 16 * geo->scale; }
bool rowOk(int r) { return r >= 0 && r < geo->rows && active[r]; }
bool isWater(int r) { return r >= 0 && r < (int)geo->water.size() && geo->water[r]; }
static bool cellAt(float x, float y, int& r, int& c) {
  c = (int)std::floor((x - geo->x0) / geo->cw); r = (int)std::floor((y - geo->y0) / geo->ch);
  return !(c < 0 || c > 8 || r < 0 || r >= geo->rows);
}
static int rowOfY(float y) { return (int)U::clamp(std::floor((y - geo->y0 - 1) / geo->ch), 0, (float)(geo->rows - 1)); }
static PlantP sharedOf(Plant& p) { for (auto& q : plants) if (q.get() == &p) return q; return nullptr; }
static ZombieP sharedOf(Zombie& z) { for (auto& q : zombies) if (q.get() == &z) return q; return nullptr; }

/* ================= plants ================= */
static bool iceAt(int r, int c) { return ice[r] < colX(c) + 40; }
bool canPlace(const Str& id, int r, int c) {
  auto it = PLANTS.find(id);
  if (it == PLANTS.end() || !rowOk(r) || c < 0 || c > 8) return false;
  const PlantDef& d = it->second;
  Cell& cell = cells[r][c];
  if (spec.plantCols && c >= spec.plantCols) return false;
  if (spec.izombie) return false;
  if (cell.vase) return false;
  if (iceAt(r, c) || cell.crater > 0) return false;
  if (d.onGrave) return cell.grave && !cell.main;
  if (cell.grave) return false;
  bool water = isWater(r), roof = geo->roof;
  if (id == "coffee") return cell.main && cell.main->def->mushroom && cell.main->asleep && !cell.extra;
  if (!d.upgradeOf.empty()) {
    if (d.wide) {
      if (c > 7) return false;
      PlantP a = cell.main, b = cells[r][c + 1].main;
      return a && b && a->def->id == "corn" && b->def->id == "corn" && a != b;
    }
    if (id == "cattail") return cell.base && cell.base->def->id == "lily" && !cell.main;
    return cell.main && cell.main->def->id == d.upgradeOf;
  }
  if (d.layer == Layer::Base) {
    if (cell.base || cell.main) return false;
    if (id == "lily") return water;
    return !water;
  }
  if (d.layer == Layer::Shell) {
    if (cell.shell) return false;
    if ((water || roof) && !cell.base) return false;
    if (cell.main && cell.main->def->wide) return false;
    return true;
  }
  if (cell.main) return false;
  if (d.waterOnly) return water && !cell.base;
  if (water) return cell.base && !d.ground;
  if (roof) return cell.base && !d.ground;
  return true;
}
PlantP addPlant(const Str& id, int r, int c, bool silent) {
  const PlantDef& d = P(id);
  Cell& cell = cells[r][c];
  auto p = std::make_shared<Plant>();
  p->def = &d; p->id = id; p->row = r; p->col = c; p->x = colX(c); p->y = rowY(r); p->hp = p->maxHp = d.hp; p->layer = d.layer;
  p->asleep = d.mushroom && !night;
  if (!d.upgradeOf.empty()) {
    if (d.wide) { if (cell.main) removePlant(*cell.main, true); if (cells[r][c + 1].main) removePlant(*cells[r][c + 1].main, true); p->x = colX(c); }
    else if (id != "cattail" && cell.main) removePlant(*cell.main, true);
  }
  if (d.init) d.init(*p);
  if (p->layer == Layer::Base) cell.base = p;
  else if (p->layer == Layer::Shell) cell.shell = p;
  else if (p->layer == Layer::Extra) cell.extra = p;
  else { cell.main = p; if (d.wide) cells[r][c + 1].main = p; }
  plants.push_back(p);
  if (!silent) {
    sfx(isWater(r) ? "splash" : "plant");
    dirt(p->x, p->y, isWater(r) ? "#9ad8ff" : nullptr);
  }
  return p;
}
static void izPlantLost(Plant& p);
void removePlant(Plant& p, bool silent) {
  if (p.dead) return;
  p.dead = true;
  Cell& cell = cells[p.row][p.col];
  for (PlantP* k : {&cell.base, &cell.main, &cell.shell, &cell.extra}) if (k->get() == &p) k->reset();
  if (p.def->wide && cells[p.row][p.col + 1].main.get() == &p) cells[p.row][p.col + 1].main.reset();
  // a plant on a pot or lily keeps the base; removing the base drops what is on it
  if (p.layer == Layer::Base) {
    if (cell.main) removePlant(*cell.main, true);
    if (cell.shell) removePlant(*cell.shell, true);
    if (cell.extra) removePlant(*cell.extra, true);
  }
  if (p.layer == Layer::Main && cell.extra) removePlant(*cell.extra, true);
  if (spec.izombie && !silent && !p.shoveled) izPlantLost(p);
}
PlantP topPlant(int r, int c) {
  if (r < 0 || r >= (int)cells.size() || c < 0 || c > 8) return nullptr;
  Cell& cell = cells[r][c];
  return cell.shell ? cell.shell : cell.main ? cell.main : cell.base;
}
// the plant a zombie bites in this cell (spikes cannot be eaten)
static PlantP biteTarget(int r, int c) {
  Cell& cell = cells[r][c];
  if (cell.shell) return cell.shell;
  if (cell.main && !cell.main->def->spiky) return cell.main;
  if (cell.main && cell.main->def->spiky) return nullptr;
  return cell.base;
}
std::vector<PlantP> plantsInRow(int r) { std::vector<PlantP> o; for (auto& p : plants) if (!p->dead && p->row == r) o.push_back(p); return o; }
void crushPlant(Plant& p) { if (!p.dead) { removePlant(p); sfx("squash"); puff(p.x, p.y - 20, css("#7a5a3a"), 8); } }
void crushCell(int r, int c) {
  if (r < 0 || r >= (int)cells.size() || c < 0 || c > 8) return;
  Cell& cell = cells[r][c];
  for (PlantP* k : {&cell.extra, &cell.shell, &cell.main, &cell.base}) if (*k) { PlantP p = *k; crushPlant(*p); }
}
void addCrater(int r, int c) { cells[r][c].crater = 180; }
static void addGrave(int c0, int c1, int* outR, int* outC) {
  for (int k = 0; k < 40; k++) {
    int r = U::randi(0, geo->rows - 1), c = U::randi(c0, c1);
    if (!rowOk(r) || isWater(r)) continue;
    Cell& cell = cells[r][c];
    if (cell.grave || cell.main || cell.base || cell.vase) continue;
    cell.grave = true; cell.graveRise = 1;
    if (outR) { *outR = r; *outC = c; }
    return;
  }
  if (outR) *outR = -1;
}
void removeGrave(int r, int c) { cells[r][c].grave = false; puff(colX(c), rowY(r) - 30, css("#8b8f99"), 10); }
void setIce(int r, float x) { if (x < ice[r]) ice[r] = std::max(geo->x0 - 50, x); iceT[r] = 30; }
float iceX(int r) { return ice[r]; }
bool umbrellaCovers(int r, int c) {
  for (auto& p : plants) if (!p->dead && p->def->umbrella && !p->asleep && std::abs(p->row - r) <= 1 && std::abs(p->col - c) <= 1) return true;
  return false;
}
void umbrellaBlock(int r, int c) {
  for (auto& p : plants) if (!p->dead && p->def->umbrella && std::abs(p->row - r) <= 1 && std::abs(p->col - c) <= 1) { p->anim = 0.5f; break; }
}

/* ================= zombies ================= */
ZombieP spawnZombie(const Str& id, int row, float x, int wv, bool rise, float airFrom, float airT) {
  auto it = ZOMBIES.find(id);
  if (it == ZOMBIES.end()) return nullptr;
  const ZombieDef& d = it->second;
  float mul = (spec.fast ? 2 : 1) * (spec.hard ? 1.1f : 1);
  auto z = std::make_shared<Zombie>();
  z->def = &d; z->id = id; z->row = row; z->x = x; z->y = rowY(row); z->hp = z->bodyMax = d.hp;
  if (d.armor) z->armor = d.armor;
  if (d.shield) z->shield = d.shield;
  z->mul = mul; z->speed = d.speed * U::rand(0.88f, 1.12f) * mul; z->walk = U::rand(6);
  z->wave = wv; z->scale = (d.scale > 0 ? d.scale : 1) * (spec.tiny ? 0.55f : 1) * geo->scale;
  z->maxHp = z->hp + (z->armor ? z->armor->hp : 0) + (z->shield ? z->shield->hp : 0);
  if (d.init) d.init(*z);
  if (rise) z->rise = 1.2f;
  if (!std::isnan(airFrom)) { z->airT = airT; z->airT0 = airT; z->airFrom = airFrom; z->airTo = x; z->airborne = true; z->x = airFrom; }
  zombies.push_back(z);
  return z;
}
bool targetable(const Zombie& z, const Str& kind) {
  if (z.dead || z.escaped || z.drowning > 0 || z.blown) return false;
  if (z.def->targetable && !z.def->targetable(z)) return false;
  if (z.underground || z.emerge > 0 || z.rise > 0.6f) return false;
  if (z.submerged) return kind == "kelp";
  if (z.flying) return kind == "spike" || kind == "homing" || kind == "explode" || kind == "blow";
  if (z.airborne) return kind == "explode";
  if (kind == "kelp") return isWater(z.row);
  return true;
}
static const float ON_SCREEN = 1230;
static bool hostile(const Zombie& z) { return !z.hypno && !z.dead && !z.escaped; }
static bool bossActive() { return boss && !boss->dead && boss->state != "intro"; }
bool anyAhead(int row, float x, float range, const Str& kind) {
  for (auto& z : zombies) if (z->row == row && hostile(*z) && z->x >= x - 20 && z->x <= x + range && z->x < ON_SCREEN && targetable(*z, kind)) return true;
  if (bossActive() && x + range >= 1000) return true;
  return false;
}
bool anyBehind(int row, float x) {
  for (auto& z : zombies) if (z->row == row && hostile(*z) && z->x < x - 10 && z->x > 0 && targetable(*z, "straight")) return true;
  return false;
}
ZombieP firstInRange(int row, float x0, float x1, const Str& kind) {
  ZombieP best;
  for (auto& z : zombies) if (z->row == row && hostile(*z) && z->x >= x0 && z->x <= x1 && targetable(*z, kind)) if (!best || z->x < best->x) best = z;
  return best;
}
ZombieP lobTargetZ(int row, float x, bool& bossT) {
  ZombieP best;
  bossT = false;
  for (auto& z : zombies) if (z->row == row && hostile(*z) && z->x > x - 10 && z->x < ON_SCREEN && targetable(*z, "lob")) if (!best || z->x < best->x) best = z;
  if (!best && bossActive()) bossT = true;
  return best;
}
ZombieP anyTarget(bool preferFlying, bool& bossT) {
  ZombieP best, fly;
  bossT = false;
  for (auto& z : zombies) {
    if (!hostile(*z) || z->x > ON_SCREEN) continue;
    if (z->flying && targetable(*z, "homing")) { if (!fly || z->x < fly->x) fly = z; }
    else if (targetable(*z, "homing") && (!best || z->x < best->x)) best = z;
  }
  if (preferFlying && fly) return fly;
  if (best || fly) return best ? best : fly;
  if (bossActive()) bossT = true;
  return nullptr;
}
bool starSees(const Plant& p) {
  float cw = geo->cw, ch = geo->ch;
  for (auto& z : zombies) {
    if (!hostile(*z) || z->x > ON_SCREEN || !targetable(*z, "straight")) continue;
    float dx = (z->x - p.x) / cw;
    int dr = z->row - p.row;
    if (dr == 0 && dx < 0) return true;
    if (std::fabs(dx) < 0.6f) return true;
    if (dx > 0 && std::fabs(std::abs(dr) * ch / cw * 1.73f - dx) < 0.8f) return true;
  }
  return bossActive();
}
bool plantAhead(const Zombie& z) {
  for (auto& p : plants) if (!p->dead && p->row == z.row && p->x < z.x && p->x > geo->x0 - 20 && !p->def->spiky) return true;
  return false;
}

// damage
static bool isMetal(const Str& k) { return k == "bucket" || k == "helmet" || k == "door" || k == "ladder" || k == "minerhat"; }
static void loseShield(Zombie& z) {
  Str k = z.shield->kind;
  z.shield.reset();
  Part p; p.x = z.x - 30; p.y = z.y - 70; p.vx = -60; p.vy = -120; p.kind = "item"; p.item = k; p.life = 1.2f;
  part(p);
}
static void loseArmor(Zombie& z) {
  Str k = z.armor->kind;
  z.armor.reset();
  if (k == "sled") return;
  Str item = k == "helmet" ? "helmet" : k == "bucket" ? "bucket" : "";
  if (!item.empty()) { Part p; p.x = z.x; p.y = z.y - 140; p.vx = 60; p.vy = -160; p.kind = "item"; p.item = item; p.life = 1.2f; part(p); }
  else if (k == "cone") { Part p; p.x = z.x; p.y = z.y - 140; p.vx = 60; p.vy = -160; p.kind = "cone"; p.life = 1.2f; part(p); }
  else if (k == "paper") puff(z.x - 30, z.y - 80, css("#f0ece0"), 10);
  else if (k == "nut") puff(z.x, z.y - 120, css("#c8913f"), 10);
}
static void killZombie(Zombie& z, const Str& kind);
void hurt(Zombie& z, float dmg, const Str& kind, float fromX) {
  if (z.dead) return;
  if (z.def->boss) return;
  z.hitT = 0.1f;
  if (z.flying && (kind == "spike" || kind == "homing" || kind == "blow")) {
    if (z.armor) { z.armor.reset(); sfx("pop"); puff(z.x + 10, z.y - 210, css("#e83040"), 8); }
    return;
  }
  float d = dmg;
  bool full = kind == "explode" || kind == "squash" || kind == "eat" || kind == "spike" || kind == "roll";
  if (z.shield && (full || kind == "fume" || (kind == "straight" && (std::isnan(fromX) || fromX < z.x)))) {
    z.shield->hp -= d;
    if (kind == "straight") { if (z.shield->hp <= 0) loseShield(z); sfx("metal"); return; }
    if (z.shield->hp <= 0) { float over = -z.shield->hp; loseShield(z); d = full ? over : d; } else if (full) return;
  }
  if (z.armor && z.armor->kind != "balloon") {
    z.armor->hp -= d;
    sfx(isMetal(z.armor->kind) ? "metal" : z.armor->kind == "cone" ? "cone" : "splat");
    if (z.armor->hp <= 0) { d = -z.armor->hp; loseArmor(z); } else return;
  } else if (kind != "eat") sfx("splat");
  z.hp -= d;
  if (!z.armLost && z.hp < z.bodyMax * 0.5f && !z.def->vehicle && !z.def->noArms) {
    z.armLost = true;
    Part p; p.x = z.x - 30; p.y = z.y - 80; p.vx = -40; p.vy = -150; p.kind = "arm"; p.life = 1.2f; part(p);
  }
  if (z.hp <= 0) killZombie(z, kind);
}
static void killZombie(Zombie& z, const Str& kind) {
  if (z.dead) return;
  z.dead = true;
  z.dying = 1.2f;
  z.ash = kind == "explode" || kind == "burn";
  if (z.ash) puff(z.x, z.y - 60, css("#222"), 14);
  else if (!z.def->vehicle) { Part p; p.x = z.x - 4; p.y = z.y - 114; p.vx = U::rand(-40, 40); p.vy = -120; p.kind = "head"; p.life = 1.4f; p.skin = z.hypno; part(p); }
  if (z.def->vehicle) { boomFx(z.x, z.y - 40, 0.8f, BLRgba32(120, 120, 120)); z.dying = 0.5f; }
  lastKill = std::make_pair(z.x, z.y);
  if (spec.whack && U::chance(0.3f)) addSun(z.x, z.y - 60, 25);
  if (z.id == "yeti") { addCoin(z.x, z.y - 40, "diamond"); addCoin(z.x + 20, z.y - 50, "diamond"); }
  else if (!spec.izombie) {
    float r = U::random();
    if (r < 0.004f) addCoin(z.x, z.y - 40, "diamond");
    else if (r < 0.025f) addCoin(z.x, z.y - 40, "gold");
    else if (r < 0.085f) addCoin(z.x, z.y - 40, "silver");
  }
}
void swallow(Zombie& z) { z.dead = true; z.gone = true; lastKill = std::make_pair(z.x, z.y); }
void drown(Zombie& z) { z.drowning = 1.0f; z.dead = true; z.dying = 1.0f; lastKill = std::make_pair(z.x, z.y); }
void popVehicle(Zombie& z) { sfx("pop"); killZombie(z, "pop"); }
void blowAway() {
  sfx("wind");
  for (auto& z : zombies) if (z->flying && !z->dead && !z->hypno) { z->blown = true; z->dead = true; z->dying = 1.2f; lastKill = std::make_pair(z->x, z->y); }
  if (spec.fogCols) fogClear = 30;
  for (int i = 0; i < 30; i++) { Part p; p.x = U::rand(260, 1100); p.y = U::rand(150, 700); p.vx = U::rand(600, 900); p.kind = "wind"; p.life = 0.8f; part(p); }
}
void freezeAll() {
  sfx("freeze");
  flash(BLRgba32(190, 230, 255), 0.7f);
  for (size_t i = 0; i < zombies.size(); i++) { Zombie& z = *zombies[i]; if (!z.dead && !z.hypno && !z.submerged) { z.freezeT = U::rand(4, 6); z.slowT = 20; hurt(z, 20, "explode"); } }
  if (boss) { if (!BossAI::counter(*boss, "freeze")) boss->frozen = 4; }
}
void burnRow(int row) {
  sfx("fire");
  shakeIt(5);
  for (float x = geo->x0 - 20; x < W; x += 40) { Part p; p.x = x + U::rand(-10, 10); p.y = rowY(row) - 10; p.vy = -U::rand(60, 160); p.kind = "fire"; p.life = U::rand(0.6f, 1.1f); p.r = U::rand(16, 30); part(p); }
  for (size_t i = 0; i < zombies.size(); i++) { Zombie& z = *zombies[i]; if (z.row == row && !z.dead && !z.hypno && targetable(z, "explode")) { z.slowT = 0; z.freezeT = 0; hurt(z, 1800, "burn"); } }
  ice[row] = INFINITY;
  if (boss) { if (!BossAI::counter(*boss, "burn", row)) BossAI::hurt(*boss, 1800); }
}
void blast(float x, float y, float rx, float span, float dmg, const Str& kind) {
  int r0 = rowOfY(y), dr = (int)std::floor(span);
  for (size_t i = 0; i < zombies.size(); i++) {
    Zombie& z = *zombies[i];
    if (z.dead || z.hypno || std::abs(z.row - r0) > dr || std::fabs(z.x - x) > rx) continue;
    if (!targetable(z, "explode") && !(z.def->id == "bungee" && z.phase == "grab")) continue;
    hurt(z, dmg, kind);
  }
  if (boss && x + rx >= 1000 && kind != "squash") BossAI::hurt(*boss, dmg);
  if (kind == "explode") sfx("boom");
}
void fume(int row, float x0, float x1, float dmg) {
  for (size_t i = 0; i < zombies.size(); i++) { Zombie& z = *zombies[i]; if (z.row == row && !z.hypno && z.x >= x0 - 20 && z.x <= x1 && targetable(z, "fume")) hurt(z, dmg, "fume"); }
  if (boss && x1 >= 1000) BossAI::hurt(*boss, dmg);
}
bool inGloom(const Plant& p, const Zombie& z) { return hostile(z) && std::abs(z.row - p.row) <= 1 && std::fabs(z.x - p.x) <= 160 && targetable(z, "fume"); }
Str magnetPull(Plant& p) {
  float cw = geo->cw;
  ZombieP best;
  float bd = 99;
  for (auto& z : zombies) {
    if (!hostile(*z) || z->x > ON_SCREEN) continue;
    float dist = std::hypot((z->x - p.x) / cw, (float)(z->row - p.row));
    if (dist > 2.6f || dist >= bd) continue;
    if ((z->armor && isMetal(z->armor->kind)) || (z->shield && isMetal(z->shield->kind)) || z->pogo || z->box || z->pick) { best = z; bd = dist; }
  }
  if (best) {
    Zombie& z = *best;
    if (z.armor && isMetal(z.armor->kind)) { Str k = z.armor->kind; z.armor.reset(); return k == "minerhat" ? "helmet" : k; }
    if (z.shield && isMetal(z.shield->kind)) { Str k = z.shield->kind; z.shield.reset(); z.speed = std::min(z.speed, Z(z.id).speed * z.mul); return k; }
    if (z.pogo) { z.pogo = false; z.hop = 0; return "pogo"; }
    if (z.box) { z.box = false; return "jack"; }
    if (z.pick) { z.pick = false; return "pick"; }
  }
  // ladders on plants
  for (auto& q : plants) if (!q->dead && q->ladder && std::hypot((q->x - p.x) / cw, (float)(q->row - p.row)) <= 2.6f) { q->ladder = false; return "ladder"; }
  return "";
}
static void collectItem(Item& it);
void magnetCoin() {
  for (auto& it : items) if (it->type == "coin" && !it->collect) { collectItem(*it); return; }
}
bool summonDancers(Zombie& z) {
  std::vector<ZombieP> keep;
  for (auto& b : z.backups) if (!b->dead) keep.push_back(b);
  z.backups = keep;
  std::pair<int, float> spots[4] = {{z.row - 1, z.x}, {z.row + 1, z.x}, {z.row, z.x - 100}, {z.row, z.x + 100}};
  bool any = false;
  for (auto& [r, x] : spots) {
    if (!rowOk(r) || isWater(r)) continue;
    bool taken = false;
    for (auto& b : z.backups) if (b->row == r && std::fabs(b->x - x) < 60) taken = true;
    if (taken) continue;
    ZombieP b = spawnZombie("backup", r, x, z.wave, true);
    if (z.hypno) { b->hypno = true; b->hypnoSet = true; b->dir = 1; }
    z.backups.push_back(b); any = true;
    puff(x, rowY(r), css("#6a4a2a"), 8);
  }
  return any;
}
void jackBoom(Zombie& z) {
  int c0 = (int)std::floor((z.x - geo->x0) / geo->cw);
  for (int r = z.row - 1; r <= z.row + 1; r++) for (int c = c0 - 1; c <= c0 + 1; c++) if (rowOk(r) && c >= 0 && c <= 8) crushCell(r, c);
  boomFx(z.x, z.y - 40, 1.4f, BLRgba32(255, 120, 40));
  sfx("boom"); shakeIt(10);
  z.dead = true; z.gone = true;
}
void throwImp(Zombie& z) {
  z.thrown = true;
  float tx = std::max(geo->x0 + 60, std::min(z.x - 300, geo->x0 + geo->cw * U::rand(0.8f, 3)));
  ZombieP imp = spawnZombie("imp", z.row, tx, z.wave, false, z.x, 1);
  if (z.hypno) { imp->hypno = true; imp->hypnoSet = true; imp->dir = 1; }
  sfx("lob");
}
void splitSled(Zombie& z) {
  z.dead = true; z.gone = true;
  for (int i = 0; i < 4; i++) spawnZombie("sledder", z.row, z.x - 36 + i * 26, z.wave);
  puff(z.x, z.y - 10, css("#ddd"), 10);
}
bool basketball(Zombie& z) {
  PlantP target;
  for (auto& p : plants) if (!p->dead && p->row == z.row && p->x < z.x && (!target || p->x < target->x) && p->layer != Layer::Extra) target = p;
  if (!target) return false;
  PlantP top = topPlant(target->row, target->col);
  if (top) target = top;
  if (umbrellaCovers(target->row, target->col)) { umbrellaBlock(target->row, target->col); sfx("bonk"); return true; }
  Shot b;
  b.kind = "ball"; b.lob = true; b.x0 = b.x = z.x - 60; b.y0 = b.y = z.y - 90; b.T = 1.2f; b.plantTarget = target; b.tp = true; b.dmg = 75;
  shots.push_back(b);
  return true;
}
std::pair<int, int> bungeeTarget(Zombie& z) {
  if (!z.deliver.empty()) {
    for (int k = 0; k < 30; k++) { int r = U::randi(0, geo->rows - 1), c = U::randi(3, 7); if (rowOk(r) && !isWater(r)) return {r, c}; }
    int first = 0;
    for (int r = 0; r < geo->rows; r++) if (active[r]) { first = r; break; }
    return {first, 5};
  }
  std::vector<PlantP> ps;
  for (auto& p : plants) if (!p->dead && p->layer != Layer::Extra) ps.push_back(p);
  if (!ps.empty()) { auto& p = U::pick(ps); return {p->row, p->col}; }
  for (int k = 0; k < 30; k++) { int r = U::randi(0, geo->rows - 1); if (rowOk(r)) return {r, U::randi(0, 8)}; }
  return {0, 4};
}

/* ================= shots ================= */
static float dmgOf(const Str& k) { return k == "fire" ? 40.f : 20.f; }
void shoot(const Str& kind, float x, float y, int row, float dir, float life, std::optional<std::pair<float, float>> v, ZombieP target, bool fromY, bool homingBoss) {
  Shot b;
  b.kind = kind; b.x = x; b.y = y; b.row = row;
  b.vx = v ? v->first : 330 * dir; b.vy = v ? v->second : 0;
  b.dmg = dmgOf(kind); b.life = life; b.target = target; b.targetBoss = homingBoss;
  b.startCol = (int)std::floor((x - geo->x0) / geo->cw);
  if (fromY) { b.hasTy = true; b.ty = rowY(row) - 56 * geo->scale; }
  if (kind == "star") b.free = true;
  if (kind == "homing") { b.free = true; b.vx = 0; b.vy = -380; }
  shots.push_back(b);
  if (kind == "snow") sfx("snow"); else if (kind != "zpea") sfx("shoot");
}
void lob(const Str& kind, const Plant& p, ZombieP z, bool bossTarget) {
  static const std::map<Str, float> LOB_DMG = {{"cabbage", 40}, {"kernel", 20}, {"butter", 40}, {"melon", 80}, {"wmelon", 80}};
  Shot b;
  b.kind = kind; b.lob = true;
  b.x0 = b.x = p.x - 24 * geo->scale; b.y0 = b.y = p.y - 70 * geo->scale;
  float zx = z ? z->x : 1060;
  b.T = 0.55f + std::fabs(zx - b.x0) / 900;
  b.target = z; b.targetBoss = bossTarget; b.row = p.row;
  auto it = LOB_DMG.find(kind);
  b.dmg = it == LOB_DMG.end() ? 40 : it->second;
  b.tx = zx; b.ty = bossTarget ? 300 : z->y - 60 * geo->scale;
  shots.push_back(b);
}
static void splat(const Shot& b) {
  static const std::map<Str, const char*> COL = {{"cabbage", "#8fd85a"}, {"kernel", "#ffe680"}, {"butter", "#ffe680"}, {"melon", "#4fae38"}, {"wmelon", "#9ad8ff"}};
  auto it = COL.find(b.kind);
  puff(b.x, b.y, css(it == COL.end() ? "#fff" : it->second), b.kind == "melon" || b.kind == "wmelon" ? 10 : 5);
}
static bool updateLob(Shot& b, float dt) {
  b.t += dt;
  float k = std::min(1.f, b.t / b.T);
  if (b.kind == "ball") { if (b.plantTarget && !b.plantTarget->dead) { b.tx = b.plantTarget->x; b.ty = b.plantTarget->y - 30; } }
  else if (b.target && !b.target->dead) { b.tx = b.target->x; b.ty = b.target->y - 50 * b.target->scale; }
  b.x = U::lerp(b.x0, b.tx, k);
  b.y = U::lerp(b.y0, b.ty, k) - std::sin(k * U::PI) * (b.kind == "cob" ? 600 : 160);
  if (k < 1) return true;
  // impact
  if (b.kind == "ball") {
    PlantP z = b.plantTarget;
    if (z && !z->dead) { z->hp -= b.dmg; sfx("bonk"); if (z->hp <= 0) removePlant(*z); }
    return false;
  }
  if (b.targetBoss && !b.target) { if (boss) BossAI::hurt(*boss, b.dmg); splat(b); return false; }
  ZombieP hitZ;
  if (b.target && !b.target->dead && targetable(*b.target, "lob") && std::fabs(b.target->x - b.x) < 70) hitZ = b.target;
  else hitZ = firstInRange(b.row, b.x - 50, b.x + 50, "lob");
  if (hitZ) {
    hurt(*hitZ, b.dmg, "lob");
    if (b.kind == "butter" && !hitZ->dead && !hitZ->def->vehicle) hitZ->butterT = 4;
    if (b.kind == "wmelon" && !hitZ->dead) hitZ->slowT = 10;
    if (b.kind == "melon" || b.kind == "wmelon") {
      for (size_t i = 0; i < zombies.size(); i++) {
        Zombie& o = *zombies[i];
        if (&o != hitZ.get() && hostile(o) && std::abs(o.row - hitZ->row) <= 1 && std::fabs(o.x - hitZ->x) < 110 && targetable(o, "lob")) { hurt(o, 26, "lob"); if (b.kind == "wmelon") o.slowT = 10; }
      }
    }
  }
  splat(b);
  return false;
}
static void fireCob(Plant& p, float x, float y) {
  p.ready = false; p.t = 35;
  sfx("cannon");
  Shot b; b.kind = "cob"; b.x = p.x + 40; b.y = p.y - 60; b.tx = x; b.ty = y;
  shots.push_back(b);
}
static bool updateCob(Shot& b, float dt) {
  b.t += dt;
  if (b.t < 0.8f) { b.y -= 900 * dt; return true; }
  if (b.t < 1.6f) { b.x = b.tx; b.y = U::lerp(-60, b.ty - 40, (b.t - 0.8f) / 0.8f); return true; }
  blast(b.tx, b.ty, 150, 1, 1800);
  boomFx(b.tx, b.ty - 40, 1.3f, BLRgba32(255, 200, 60));
  shakeIt(10);
  return false;
}
// bowling nuts
static bool updateRoll(Shot& b, float dt) {
  b.x += 230 * dt;
  b.rot += dt * 7;
  if (b.hasToRow) {
    float ty = rowY(b.toRow);
    b.y += U::clamp(ty - b.y, -1, 1) == 0 ? 0 : (ty > b.y ? 1 : -1) * 230 * dt;
    if (std::fabs(ty - b.y) < 6) { b.y = ty; b.row = b.toRow; b.hasToRow = false; }
    if (b.y < rowY(0) - 1 || b.y > rowY(geo->rows - 1) + 1) b.y = U::clamp(b.y, rowY(0), rowY(geo->rows - 1));
  }
  int r = b.hasToRow ? rowOfY(b.y + 20) : b.row;
  for (size_t i = 0; i < zombies.size(); i++) {
    ZombieP zp = zombies[i];
    Zombie& z = *zp;
    if (z.row != r || !hostile(z) || !targetable(z, "ground") || std::fabs(z.x - b.x) > (b.nut == "gnut" ? 60 : 38)) continue;
    if (b.hitSet.count(&z)) continue;
    if (b.nut == "bnut") { blast(b.x, rowY(r), 150, 1, 1800); boomFx(b.x, rowY(r) - 30, 1.1f, BLRgba32(255, 90, 40)); return false; }
    if (b.nut == "gnut") { b.hitSet.insert(&z); hurt(z, 1800, "roll"); sfx("bowl"); continue; }
    hurt(z, 460, "roll");
    sfx("bowl");
    b.hits++;
    if (b.hits >= 2) { floatText(std::to_string(b.hits) + " COMBO", b.x, b.y - 80, "#ffe070"); addCoin(b.x, b.y - 60, b.hits >= 4 ? "gold" : "silver"); }
    // bounce into a neighbouring lane
    std::vector<int> rows;
    for (int q : {r - 1, r + 1}) if (rowOk(q)) rows.push_back(q);
    if (rows.size() == 2) b.toRow = b.lastDir ? (b.lastDir > 0 ? r + 1 : r - 1) : U::pick(rows);
    else if (rows.size() == 1) b.toRow = rows[0];
    else b.toRow = r;
    b.hasToRow = true;
    b.lastDir = b.toRow - r;
    if (rows.size() == 1) b.lastDir = rows[0] - r;
    b.row = r;
    b.hitSet = {&z};
    break;
  }
  return b.x < W + 60;
}
static bool updateShot(Shot& b, float dt) {
  if (b.lob) return updateLob(b, dt);
  if (b.kind == "roll") return updateRoll(b, dt);
  if (b.kind == "cob") return updateCob(b, dt);
  if (b.free) {
    if (b.kind == "homing") {
      bool bossT = b.targetBoss && !b.target;
      if ((!b.target && !bossT) || (b.target && b.target->dead) || (bossT && (!boss || boss->dead))) { b.target = anyTarget(true, bossT); b.targetBoss = bossT; }
      if (b.target || bossT) {
        float tx, ty;
        if (bossT) { tx = 1060; ty = 400; }
        else { Zombie& z = *b.target; tx = z.x; ty = z.y - 60 * z.scale - z.lift - (z.flying ? 150 * z.scale : 0); }
        float a = std::atan2(ty - b.y, tx - b.x), cur = std::atan2(b.vy, b.vx);
        float da = a - cur;
        while (da > U::PI) da -= U::TAU;
        while (da < -U::PI) da += U::TAU;
        float na = cur + U::clamp(da, -6 * dt, 6 * dt);
        b.vx = std::cos(na) * 400; b.vy = std::sin(na) * 400;
        if (std::hypot(tx - b.x, ty - b.y) < 30) {
          if (bossT) BossAI::hurt(*boss, b.dmg); else hurt(*b.target, b.dmg, "homing");
          return false;
        }
      }
    }
    b.x += b.vx * dt; b.y += b.vy * dt; b.dist += 400 * dt;
    if (b.kind == "star") {
      for (size_t i = 0; i < zombies.size(); i++) {
        Zombie& z = *zombies[i];
        if (!hostile(z) || !targetable(z, "straight")) continue;
        if (std::fabs(z.x - b.x) < 26 && std::fabs(z.y - 60 * z.scale - b.y) < 55 * z.scale) { hurt(z, b.dmg, "straight", b.x - b.vx); return false; }
      }
      if (boss && !boss->dead && b.x > 1010) { BossAI::hurt(*boss, b.dmg); return false; }
    }
    return b.x > -40 && b.x < W + 40 && b.y > -40 && b.y < H + 40 && b.dist < 2500;
  }
  // straight shots, bound to a row
  b.x += b.vx * dt; b.dist += std::fabs(b.vx) * dt;
  if (b.hasTy) b.y += (b.ty - b.y) * std::min(1.f, dt * 7);
  if (b.kind == "zpea") {
    for (auto& p : plants) {
      if (p->dead || p->row != b.row || p->def->spiky || std::fabs(p->x - b.x) > 30) continue;
      PlantP t = topPlant(p->row, p->col);
      if (!t) t = p;
      t->hp -= b.dmg; sfx("splat");
      if (t->hp <= 0) removePlant(*t);
      return false;
    }
    return b.x > -20;
  }
  if (b.dist > b.life) return false;
  if ((b.kind == "pea" || b.kind == "snow") && b.vx > 0) {
    for (auto& p : plants)
      if (!p->dead && p->def->torch && p->row == b.row && std::fabs(p->x - b.x) < 16 && b.torched != p.get()) {
        b.torched = p.get();
        if (b.kind == "snow") b.kind = "pea"; else { b.kind = "fire"; b.dmg = 40; }
      }
  }
  if (geo->roof && b.vx > 0 && b.startCol <= 3 && b.x > geo->x0 + 5 * geo->cw) { puff(b.x, b.y, css("#a8583a"), 4); return false; }
  Str kind = b.kind == "needle" ? "spike" : "straight";
  ZombieP hit;
  for (auto& z : zombies) {
    if (z->row != b.row || !hostile(*z) || !targetable(*z, kind)) continue;
    float dz = z->x - b.x;
    if ((b.vx > 0 && dz > -20 && dz < 18) || (b.vx < 0 && dz < 20 && dz > -18)) { if (!hit || (b.vx > 0 ? z->x < hit->x : z->x > hit->x)) hit = z; }
  }
  if (hit) {
    hurt(*hit, b.dmg, kind == "spike" && hit->flying ? "spike" : "straight", b.x - b.vx * 0.05f);
    if (b.kind == "snow" && !hit->dead) hit->slowT = 10;
    Part p; p.x = b.x; p.y = b.y; p.kind = "burst";
    if (b.kind == "fire") {
      hit->slowT = 0;
      for (size_t i = 0; i < zombies.size(); i++) { Zombie& z = *zombies[i]; if (&z != hit.get() && z.row == b.row && hostile(z) && std::fabs(z.x - hit->x) < 70 && targetable(z, "straight")) hurt(z, 13, "lob"); }
      p.col = css("#ff9a1a"); p.life = 0.3f;
    } else { p.col = css(b.kind == "snow" ? "#bfefff" : b.kind == "needle" ? "#e8f0c0" : b.kind == "spore" ? "#d8a0ff" : "#9fe060"); p.life = 0.25f; }
    part(p);
    return false;
  }
  if (boss && !boss->dead && b.vx > 0 && b.x > 1010) { BossAI::hurt(*boss, b.dmg); return false; }
  return b.x < W + 30 && b.x > -30;
}

/* ================= sun, coins, packets ================= */
void addSun(float x, float y, int value, bool sky, float gy) {
  auto it = std::make_shared<Item>();
  it->type = "sun"; it->x = x; it->y = y; it->value = (float)value; it->life = 9;
  if (sky) { it->hasVy = true; it->vy = 60; it->gy = gy; }
  else { it->hasVx = it->hasVy = true; it->vx = U::rand(-40, 40); it->vy = -160; it->gy = y + U::rand(30, 60); }
  items.push_back(it);
  if (::Main::autoCollect) ::Main::later(0.7f, [it] { collectItem(*it); });
}
void addCoin(float x, float y, const Str& kind) {
  auto it = std::make_shared<Item>();
  it->type = "coin"; it->kind = kind; it->x = x; it->y = y; it->hasVx = it->hasVy = true; it->vx = U::rand(-60, 60); it->vy = -220;
  it->gy = std::min(H - 20, y + U::rand(40, 80)); it->life = 12; it->value = kind == "diamond" ? 1000.f : kind == "gold" ? 50.f : 10.f;
  items.push_back(it);
  if (::Main::autoCollect) ::Main::later(0.9f, [it] { collectItem(*it); });
}
static void addPacketItem(const Str& id, float x, float y, bool fall = false, float gy = NAN, float life = 14) {
  auto it = std::make_shared<Item>();
  it->type = "packet"; it->id = id; it->x = x; it->y = y; it->hasVx = true; it->vx = 0; it->hasVy = true; it->vy = fall ? 70.f : -120.f;
  it->gy = std::isnan(gy) ? y + 20 : gy; it->life = life; it->fall = fall;
  items.push_back(it);
}
static void collectItem(Item& it) {
  if (it.collect || it.gone) return;
  it.collect = true; it.t = 0; it.cx = it.x; it.cy = it.y;
  if (it.type == "sun") sfx("sun");
  else if (it.type == "coin") sfx(it.kind == "diamond" ? "diamond" : "coin");
}
void dropAward(float x, float y);
static bool updateItem(Item& it, float dt) {
  it.t += dt;
  if (it.collect) {
    float tx = it.type == "sun" ? 48 : 70, ty = it.type == "sun" ? 36 : H - 30;
    float k = std::min(1.f, it.t / 0.5f);
    it.x = U::lerp(it.cx, tx, U::ease(k)); it.y = U::lerp(it.cy, ty, U::ease(k));
    if (k >= 1) {
      if (it.type == "sun") { sun = std::min(9990, sun + (int)it.value); if (spec.slots && sun >= spec.sunGoal) dropAward(W / 2, H / 2); }
      else { Save::addCoins((int)it.value); Save::save(); coinsGot += (int)it.value; coinShow = 4; }
      return false;
    }
    return true;
  }
  if (it.type == "award") { it.bob = std::sin(it.t * 3) * 6; return true; }
  if (it.hasVy && it.y < it.gy) {
    if (it.type == "sun" && !it.hasVx) it.y = std::min(it.gy, it.y + it.vy * dt);
    else { it.vy += 500 * dt; it.x += it.vx * dt; it.y = std::min(it.gy, it.y + it.vy * dt); if (it.fall) it.vy = 70; }
  } else {
    it.life -= dt;
    if (it.life <= 0) return false;
  }
  return true;
}
void dropAward(float x, float y) {
  if (award) return;
  award = std::make_shared<Item>();
  award->type = "award"; award->kind = spec.award.empty() ? "money" : spec.award;
  award->x = U::clamp(x, 300, 1100); award->y = U::clamp(y - 40, 200, 600); award->life = 9999;
  items.push_back(award);
}
static void collectAward() {
  if (!result.empty()) return;
  result = "won";
  sfx("award");
  A::jingle("clear");
}
void bossDefeated() { dropAward(900, 400); }

/* ================= effects ================= */
void part(Part p) { p.max = p.life; parts.push_back(p); }
void puff(float x, float y, BLRgba32 col, int n) {
  for (int i = 0; i < n; i++) { Part p; p.x = x; p.y = y; p.vx = U::rand(-90, 90); p.vy = U::rand(-140, 20); p.r = U::rand(4, 9); p.col = col; p.kind = "dot"; p.life = U::rand(0.3f, 0.7f); p.grav = 300; part(p); }
}
void dirt(float x, float y, const char* col) { puff(x, y - 4, css(col ? col : "#7a5230"), 5); }
void boomFx(float x, float y, float size, BLRgba32 rgb, bool big) {
  { Part p; p.x = x; p.y = y; p.kind = "ring"; p.r = 30 * size; p.rgb = rgb; p.life = 0.5f; part(p); }
  for (int i = 0; i < 18 * size; i++) { Part p; p.x = x; p.y = y; p.vx = U::rand(-300, 300) * size; p.vy = U::rand(-300, 200) * size; p.r = U::rand(8, 22) * size; p.col = rgb; p.kind = "dot"; p.life = U::rand(0.3f, 0.8f); p.grav = 100; part(p); }
  if (big) { Part p; p.x = x; p.y = y - 40; p.kind = "cloud"; p.r = 120; p.life = 1.6f; part(p); }
  shakeIt(6 * size);
}
void floatText(const Str& s, float x, float y, const char* col) { texts.push_back({s, x, y, css(col)}); }
void shakeIt(float v) { shake = std::max(shake, v); }
void flash(BLRgba32 rgb, float a) { flashRGB = rgb; flashA = a; }

/* ================= special modes ================= */
static void setupVases() {
  const VaseSpec& v = *spec.vase;
  std::vector<std::pair<int, int>> cs;
  for (int r = 0; r < geo->rows; r++) for (int c = v.c0; c <= v.c1; c++) cs.push_back({r, c});
  U::shuffle(cs);
  int n = std::min((int)cs.size(), v.plantVases + v.zombieVases);
  for (int i = 0; i < n; i++) {
    auto [r, c] = cs[i];
    bool plant = i < v.plantVases;
    Str content = plant ? U::pick(v.plants) : U::pick(v.zombies);
    Str mark = plant ? (U::chance(0.35f) ? "plant" : "plain") : U::chance(0.25f) ? "zombie" : "plain";
    cells[r][c].vase = Cell::Vase{plant ? "plant" : "zombie", content, mark};
  }
}
static void breakVase(int r, int c) {
  Cell& cell = cells[r][c];
  if (!cell.vase) return;
  Cell::Vase v = *cell.vase;
  cell.vase.reset();
  sfx("vase");
  puff(colX(c), rowY(r) - 40, css(v.mark == "plant" ? "#7fc7ff" : v.mark == "zombie" ? "#9a8fa8" : "#d9a464"), 12);
  if (v.kind == "plant") addPacketItem(v.content, colX(c), rowY(r) - 40, false, NAN, 9999);
  else {
    Str id = v.content;
    if (isWater(r) && !Z(id).water && !Z(id).swim) id = "floatie";
    if (!isWater(r) && Z(id).water) id = "walker";
    ZombieP z = spawnZombie(id, r, colX(c), 0);
    z->pause = 0.6f;
  }
}
static void setupIZombie() {
  const IZSpec& iz = *spec.izombie;
  for (int r = 0; r < geo->rows; r++)
    for (int c = 0; c < iz.cols; c++) {
      float sum = 0;
      for (auto& [id, w] : iz.plants) sum += w;
      float x = U::random() * sum;
      Str id = iz.plants[0].first;
      for (auto& [pid, w] : iz.plants) { x -= w; if (x <= 0) { id = pid; break; } }
      PlantP p = addPlant(id, r, c, true);
      if (p->def->id == "mine") { p->armed = true; p->t = 0; }
    }
  brains.assign(geo->rows, true);
}
static void izPlantLost(Plant& p) {
  if (p.def->sun) { addSun(p.x, p.y - 40, 25); addSun(p.x + 10, p.y - 50, 25); }
}
static const Strs SLOT_SYMBOLS = {"pea", "sunbloom", "nut", "cherry", "frost", "snap", "sun", "diamond"};
static Gfx::Rect slotRect{540, 104, 200, 34};
static void spinSlot() {
  Slot& s = *slot;
  if (s.spin > 0 || s.cool > 0) return;
  if (sun < 25) { sfx("deny"); return; }
  sun -= 25;
  s.spin = 1.6f;
  sfx("tick");
}
static void slotResult() {
  Slot& s = *slot;
  Str r[3] = {U::pick(SLOT_SYMBOLS), U::pick(SLOT_SYMBOLS), U::pick(SLOT_SYMBOLS)};
  if (U::random() < 0.35f) r[1] = r[0];
  for (int i = 0; i < 3; i++) s.reels[i] = r[i];
  std::map<Str, int> counts;
  for (auto& x : r) counts[x]++;
  // in the order the symbols first appear, as the browser's object keys
  Strs order;
  for (auto& x : r) if (!U::has(order, x)) order.push_back(x);
  for (auto& k : order) {
    int n = counts[k];
    if (n < 2) continue;
    if (k == "sun") { for (int i = 0; i < (n == 3 ? 8 : 2); i++) addSun(U::rand(500, 780), 140, 25); }
    else if (k == "diamond") addCoin(640, 150, n == 3 ? "diamond" : "gold");
    else for (int i = 0; i < (n == 3 ? 3 : 1); i++) addPacketItem(k, U::rand(450, 830), 170, false, NAN, 20);
    sfx("award");
  }
  s.cool = 0.4f;
}

/* ================= waves ================= */
static float waveHp() {
  float s = 0;
  for (auto& z : zombies) if (z->wave == wave - 1 && !z->dead) s += z->hp + (z->armor ? z->armor->hp : 0) + (z->shield ? z->shield->hp : 0);
  return s;
}
static int spawnRow(const Str& id) {
  const ZombieDef& d = Z(id);
  std::vector<int> rows;
  for (int r = 0; r < geo->rows; r++) {
    if (!rowOk(r)) continue;
    bool w = isWater(r);
    if (d.water && !w) continue;
    if (w && !d.water && !d.swim && id != "balloon") continue;
    if (id == "bobsled" && ice[r] == INFINITY) continue;
    rows.push_back(r);
  }
  if (rows.empty()) return -1;
  // avoid sending everything into the same lane
  int best = rows[0];
  float bw = -1;
  for (int r : rows) { float w = U::random() / (1 + std::count(lastRows.begin(), lastRows.end(), r)); if (w > bw) { bw = w; best = r; } }
  lastRows.push_back(best);
  if (lastRows.size() > 6) lastRows.erase(lastRows.begin());
  return best;
}
static bool pickGrave(int& gr, int& gc) {
  std::vector<std::pair<int, int>> gs;
  for (int r = 0; r < geo->rows; r++) for (int c = 0; c < 9; c++) if (cells[r][c].grave) gs.push_back({r, c});
  if ((int)gs.size() < 3 + wave / 4) { int r, c; addGrave(3, 8, &r, &c); if (r >= 0) gs.push_back({r, c}); }
  if (gs.empty()) return false;
  auto g = U::pick(gs);
  gr = g.first; gc = g.second;
  return true;
}
static void spawnWave() {
  Wave w = makeWave(spec, wave, totalWaves, round);
  int idx = wave + round * 100, i = 0;
  for (Str id : w.list) {
    if (id == "bobsled" && std::none_of(ice.begin(), ice.end(), [](float x) { return x < INFINITY; })) id = "zamboni";
    if (id == "yeti" && U::random() > 0.3f) id = "walker";
    int r = spawnRow(id);
    if (r < 0) continue;
    float x = 1210 + U::rand(0, 50) + (id == "flag" ? 0 : i * 6);
    if (spec.whack) {
      int gr, gc;
      if (pickGrave(gr, gc)) { spawnZombie(id, gr, colX(gc), idx, true); i++; continue; }
    }
    if (spec.bungeeDrop && id != "flag" && U::chance(0.35f)) { ZombieP b = spawnZombie("bungee", r, 600, idx); b->deliver = id; i++; continue; }
    if (id == "bungee") { spawnZombie("bungee", r, 600, idx); i++; continue; }
    spawnZombie(id, r, x, idx);
    i++;
  }
  // graves release zombies on big waves
  if (w.flag || spec.graveGrow) {
    static const Strs G3 = {"walker", "cone", "bucket"};
    for (int r = 0; r < geo->rows; r++)
      for (int c = 0; c < 9; c++)
        if (cells[r][c].grave && (w.flag || U::chance(0.4f)) && !spec.whack) spawnZombie(U::pick(G3), r, colX(c), idx, true);
  }
  if (spec.graveGrow) { addGrave(4, 8); if (U::chance(0.5f)) addGrave(5, 8); }
  if (w.final && totalWaves > 3) { banner = Banner{"FINAL WAVE", 0, true}; say("Final wave!", 0.7f, true); }
  sfx("groan");
  wave++;
  sinceWave = 0;
  waveHp0 = std::max(1.f, waveHp());
  waveT = spec.survival ? U::rand(20, 24) : U::rand(25, 31);
  hugeShown = false;
  if (w.flag) flagsDone++;
}
static void updateWaves(float dt) {
  if (roundBreak || !result.empty() || award) return;
  if (wave < totalWaves) {
    waveT -= dt;
    sinceWave += dt;
    if (wave > 0 && waveT > 4 && sinceWave > 8 && waveHp() < waveHp0 * 0.45f) waveT = std::min(waveT, 3.f);
    bool nextFlag = (wave + 1) % 10 == 0 || wave == totalWaves - 1;
    if (nextFlag && totalWaves > 3 && !hugeShown && waveT <= 5) {
      hugeShown = true;
      banner = Banner{"A huge wave of zombies is approaching!", 0, true, true};
      sfx("huge"); say("A huge wave of zombies is approaching!", 0.7f, true);
    }
    if (waveT <= 0) spawnWave();
  }
}
static bool remainingHostiles() {
  for (auto& z : zombies) if (!z->dead && !z->hypno && !z->escaped) return true;
  return false;
}
static void checkEnd() {
  if (!result.empty() || !lost.empty()) return;
  if (award) return;
  if (spec.izombie) {
    if (std::all_of(brains.begin(), brains.end(), [](bool b) { return !b; })) dropAward(lastKill ? lastKill->first : 640, 400);
    else {
      bool anyZ = false, anySun = false, canBuy = false;
      for (auto& z : zombies) if (!z->dead) anyZ = true;
      for (auto& it : items) if (it->type == "sun") anySun = true;
      for (auto& s : seeds) if (sun >= izCost(s.id)) canBuy = true;
      if (!anyZ && !canBuy && !anySun) lose("You ran out of sun!");
    }
    return;
  }
  if (spec.vase) {
    bool any = false;
    for (auto& row : cells) for (auto& c : row) if (c.vase) any = true;
    if (!any && !remainingHostiles()) {
      if (spec.endless) {
        streak++; banner = Banner{"Streak: " + std::to_string(streak)}; sfx("award");
        items.erase(std::remove_if(items.begin(), items.end(), [](const ItemP& i) { return i->type == "packet"; }), items.end());
        tool.reset(); setupVases();
      } else dropAward(lastKill ? lastKill->first : 700, lastKill ? lastKill->second : 400);
    }
    return;
  }
  if (spec.slots || spec.boss) return;
  if (wave >= totalWaves && totalWaves > 0 && !remainingHostiles()) {
    if (spec.roundsSet() && (spec.rounds == 0 || round + 1 < spec.rounds)) {
      if (!roundBreak) { roundBreak = true; A::jingle("clear"); banner = Banner{"Flag complete!"}; }
      return;
    }
    auto k = lastKill ? *lastKill : std::make_pair(800.f, 400.f);
    dropAward(k.first, k.second);
  }
}
void lose(const Str& why) {
  if (!lost.empty()) return;
  lost = why.empty() ? "brains" : why;
  A::stopMusic();
}

/* ================= update ================= */
static void stepZombie(Zombie& z, float dt);
void update(float dt) {
  if (!started) return;
  t += dt;
  if (intro > 0) {
    intro -= dt;
    float tt = 2.4f - intro;
    banner = Banner{tt < 0.8f ? "Ready…" : tt < 1.6f ? "Set…" : "PLANT!", 0, true, false, true};
    if (intro <= 0) banner.reset();
  }
  if (banner && !banner->keep) { banner->t += dt; if (banner->t > 3.5f) banner.reset(); }
  if (shake > 0) shake = std::max(0.f, shake - dt * 30);
  if (flashA > 0) flashA = std::max(0.f, flashA - dt * 1.5f);
  if (coinShow > 0) coinShow -= dt;
  if (fogClear > 0) fogClear -= dt;
  if (hintT > 0) hintT -= dt;
  if (!lost.empty()) { for (auto& z : zombies) if (z->lostWalk) { z->x -= 30 * dt; z->walk += dt * 6; } return; }
  // sky sun
  if (spec.sky && !spec.izombie && result.empty()) {
    skyT -= dt;
    if (skyT <= 0) { skyT = U::rand(8, 11); addSun(U::rand(geo->x0 + 20, geo->x1 - 40), -30, 25, true, U::rand(geo->y0 + 60, H - 40)); }
  }
  for (auto& s : seeds) if (s.cd > 0) s.cd = std::max(0.f, s.cd - dt);
  // conveyor
  if (belt) {
    Belt& b = *belt;
    b.t -= dt;
    if (b.t <= 0 && b.items.size() < 9) {
      b.t = spec.special == "bowling" ? U::rand(2.2f, 3.4f) : U::rand(3.5f, 6);
      Str id = U::pick(b.list);
      int cnt = (int)std::count_if(b.items.begin(), b.items.end(), [&](const BeltItem& i) { return i.id == id; });
      if (cnt >= 3) id = U::pick(b.list);
      b.items.push_back({id, 770});
    }
    for (size_t i = 0; i < b.items.size(); i++) { float tx = BANK.px + i * (BANK.pw + BANK.gap); b.items[i].x = std::max(tx, b.items[i].x - 60 * dt); }
  }
  // slot machine
  if (slot) {
    Slot& s = *slot;
    if (s.spin > 0) {
      s.spin -= dt;
      for (auto& r : s.reels) r = U::pick(SLOT_SYMBOLS);
      if (U::random() < dt * 12) sfx("tick");
      if (s.spin <= 0) slotResult();
    }
    if (s.cool > 0) s.cool -= dt;
  }
  // raining seeds
  if (spec.raining && !award) {
    rainT -= dt;
    if (rainT <= 0) {
      rainT = U::rand(4, 7);
      static const Strs pool = {"pea", "double", "frost", "nut", "squash", "lily", "lily", "kelp", "cherry", "pepper", "torch", "tall", "trio", "spike"};
      addPacketItem(U::pick(pool), U::rand(geo->x0 + 40, geo->x1 - 40), -40, true, U::rand(geo->y0 + 60, H - 60), 14);
    }
  }
  // storm
  if (spec.storm) { stormT -= dt; if (stormT <= 0) { stormT = U::rand(4, 8); storm = 1; sfx("zap"); } if (storm > 0) storm = std::max(0.f, storm - dt * 0.6f); }
  updateWaves(dt);
  // plants
  for (size_t i = 0; i < plants.size(); i++) {
    PlantP pp = plants[i];
    Plant& p = *pp;
    if (p.dead) continue;
    p.age += dt;
    if (p.anim > 0 && !p.def->update) p.anim -= dt;
    if (p.asleep) continue;
    if (spec.izombie && p.def->sun) continue;
    if (p.def->update) {
      const Str& id = p.def->id;
      if (p.anim > 0 && id != "fume" && id != "gloom" && id != "umbrella" && !p.def->lobber) p.anim -= dt;
      p.def->update(p, dt);
    }
    if (p.def->tick) p.def->tick(p, dt);
  }
  // zombies (spawned ones join in this frame, as the browser's for-of loop over the growing array)
  for (size_t i = 0; i < zombies.size(); i++) { ZombieP z = zombies[i]; stepZombie(*z, dt); }
  if (boss) BossAI::update(*boss, dt);
  // shots
  {
    std::vector<Shot> keep;
    for (size_t i = 0; i < shots.size(); i++) { Shot b = shots[i]; if (updateShot(b, dt)) keep.push_back(b); }
    shots = keep;
  }
  // mowers
  for (size_t r = 0; r < mowers.size(); r++) {
    Mower& m = mowers[r];
    if (m.state != "run") continue;
    m.x += 520 * dt;
    for (size_t i = 0; i < zombies.size(); i++) {
      Zombie& z = *zombies[i];
      if (z.row == (int)r && !z.dead && !z.hypno && !z.flying && !z.underground && std::fabs(z.x - m.x) < 50 && z.def->id != "bungee") { z.mowed = true; killZombie(z, "mow"); z.dying = 0.6f; }
    }
    if (m.x > W + 80) m.state = "gone";
  }
  // items and effects
  {
    std::vector<ItemP> keep;
    for (size_t i = 0; i < items.size(); i++) { ItemP it = items[i]; if (!it->gone && updateItem(*it, dt)) keep.push_back(it); }
    items = keep;
  }
  for (auto& p : parts) {
    p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.grav) p.vy += p.grav * dt;
    if (p.kind == "head" || p.kind == "arm" || p.kind == "item" || p.kind == "cone") p.vy += 600 * dt;
  }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
  if (parts.size() > 700) parts.erase(parts.begin(), parts.begin() + (parts.size() - 700));
  for (auto& tx : texts) tx.t += dt;
  texts.erase(std::remove_if(texts.begin(), texts.end(), [](const FloatText& t) { return t.t >= 1.4f; }), texts.end());
  // cleanup
  plants.erase(std::remove_if(plants.begin(), plants.end(), [](const PlantP& p) { return p->dead; }), plants.end());
  zombies.erase(std::remove_if(zombies.begin(), zombies.end(), [](const ZombieP& z) { return z->gone || z->escaped || (z->dead && z->dying <= 0); }), zombies.end());
  for (int r = 0; r < geo->rows; r++) {
    if (ice[r] < INFINITY) {
      iceT[r] -= dt;
      bool zam = false;
      for (auto& z : zombies) if (z->row == r && z->id == "zamboni" && !z->dead) zam = true;
      if (iceT[r] <= 0 && !zam) ice[r] = INFINITY;
    }
    for (int c = 0; c < 9; c++) { Cell& cell = cells[r][c]; if (cell.crater > 0) cell.crater -= dt; if (cell.graveRise > 0) cell.graveRise -= dt; }
  }
  checkEnd();
  if (award && award->collected && result.empty()) collectAward();
  lanterns.clear();
  for (auto& p : plants) if (p->def->id == "lantern") lanterns.push_back({p->x, p->y});
}

/* ---------- zombie step ---------- */
static bool findTarget(Zombie& z, PlantP& tp, ZombieP& tz);
static void checkHouse(Zombie& z);
static void stepZombie(Zombie& z, float dt) {
  z.age += dt;
  if (z.hitT > 0) z.hitT -= dt;
  if (z.dead) {
    if (z.dying > 0) z.dying -= dt;
    if (z.blown) { z.x += 600 * dt; z.lift = (z.lift != 0 ? z.lift : 60) + 200 * dt; }
    return;
  }
  if (z.hypno && !z.hypnoSet) { z.hypnoSet = true; z.dir = -(z.dir != 0 ? z.dir : -1); z.state = "walk"; z.eatPlant = nullptr; z.eatZombie = nullptr; z.submerged = false; }
  if (z.rise > 0) { z.rise -= dt; return; }
  if (z.airT > 0) {
    z.airT -= dt;
    float k = 1 - std::max(0.f, z.airT) / z.airT0;
    z.x = U::lerp(z.airFrom, z.airTo, k); z.hop = std::sin(k * U::PI) * 220;
    if (z.airT <= 0) { z.airborne = false; z.hop = 0; }
    return;
  }
  if (z.freezeT > 0) { z.freezeT -= dt; z.moving = false; return; }
  if (z.butterT > 0) { z.butterT -= dt; z.moving = false; return; }
  if (z.pause > 0) { z.pause -= dt; z.moving = false; return; }
  float m = 1;
  if (z.slowT > 0) { z.slowT -= dt; m = 0.5f; }
  z.moving = false;
  if (z.def->update && z.def->update(z, dt * m)) { checkHouse(z); return; }
  // garlic: change lane
  if (z.divert) {
    auto& d = *z.divert;
    d.t += dt * m;
    float k = std::min(1.f, d.t / 1.2f);
    z.y = U::lerp(rowY(d.from), rowY(d.to), k);
    z.x += z.dir * z.speed * m * dt * 0.6f;
    z.walk += dt * m * 5; z.moving = true;
    if (k >= 1) { z.row = d.to; z.divert.reset(); z.state = "walk"; }
    return;
  }
  if (z.garlicT > 0 && z.state == "eat") {
    z.garlicT -= dt;
    if (z.garlicT <= 0) {
      std::vector<int> opts;
      for (int r : {z.row - 1, z.row + 1}) if (rowOk(r) && isWater(r) == isWater(z.row)) opts.push_back(r);
      if (!opts.empty()) { z.divert = Zombie::Divert{z.row, U::pick(opts), 0}; z.state = "walk"; z.eatPlant = nullptr; z.eatZombie = nullptr; sfx("menuBack"); return; }
    }
  }
  if (z.climb) {
    auto& c = *z.climb;
    c.t += dt * m;
    float k = std::min(1.f, c.t / 0.9f);
    z.x = U::lerp(c.x0, c.x1, k); z.hop = std::sin(k * U::PI) * 70;
    if (k >= 1) { z.climb.reset(); z.hop = 0; z.airborne = false; }
    return;
  }
  if (z.state == "eat") {
    bool valid = (z.eatPlant && !z.eatPlant->dead && z.eatPlant->row == z.row) ||
                 (z.eatZombie && !z.eatZombie->dead && z.eatZombie->row == z.row && z.eatZombie->hypno != z.hypno);
    if (!valid) { z.state = "walk"; z.eatPlant = nullptr; z.eatZombie = nullptr; }
    else {
      float dmg = 100 * m * z.eatMul * dt;
      if (z.eatPlant) {
        PlantP tp = z.eatPlant;
        Plant& t = *tp;
        if (t.def->onBite && !t.bitten) { t.bitten = true; if (t.def->onBite(t, z)) { z.state = "walk"; z.eatPlant = nullptr; return; } }
        if (t.def->id == "mine" && t.armed) return;
        t.hp -= dmg; t.chewed = 0.1f;
        if (U::random() < dt * 4) sfx("chomp");
        if (t.hp <= 0) { removePlant(t); sfx("gulp"); z.state = "walk"; z.eatPlant = nullptr; }
      } else {
        ZombieP tz = z.eatZombie;
        hurt(*tz, dmg, "eat");
        if (U::random() < dt * 4) sfx("chomp");
      }
      return;
    }
  }
  // walking: is there something to eat?
  PlantP tp;
  ZombieP tz;
  if (findTarget(z, tp, tz)) {
    if (tp && tp->ladder && !z.def->noClimb && !z.hypno && z.dir < 0 && !(z.id == "ladder" && z.shield)) { z.climb = Zombie::Climb{0, z.x, z.x - 110}; z.airborne = true; return; }
    if (tp && z.def->onPlant && z.def->onPlant(z, *tp)) return;
    if (!z.def->noEat || !tp) {
      if (z.def->noEat && !tp) { /* giants and vehicles ignore hypnotized zombies */ }
      else { z.state = "eat"; z.eatPlant = tp; z.eatZombie = tz; return; }
    }
  }
  z.x += z.dir * z.speed * m * dt;
  z.walk += dt * m * (z.speed / 18) * 4;
  z.moving = true;
  checkHouse(z);
}
static bool findTarget(Zombie& z, PlantP& tp, ZombieP& tz) {
  if (z.flying || z.underground || z.airborne || (z.def->noEat && !z.def->onPlant)) {
    if (!(z.def->noEat && z.def->onPlant)) return false;
  }
  float mouth = z.x + z.dir * 28 * std::max(0.6f, z.scale);
  // zombies fighting hypnotized zombies
  for (auto& o : zombies) {
    if (o.get() == &z || o->dead || o->row != z.row || o->hypno == z.hypno || o->flying || o->underground || o->airborne) continue;
    if (z.dir < 0 ? (o->x <= z.x && o->x >= mouth - 30) : (o->x >= z.x && o->x <= mouth + 30)) { tz = o; return true; }
  }
  if (z.hypno) return false;
  int c = (int)std::floor((mouth - geo->x0) / geo->cw);
  if (c < 0 || c > 8) return false;
  PlantP p = biteTarget(z.row, c);
  if (!p || (p->def->id == "mine" && p->armed)) return false;
  if (p->def->id == "kelp" || (p->def->id == "squash" && !p->state.empty())) return false;
  tp = p;
  return true;
}
static void checkHouse(Zombie& z) {
  if (z.hypno) { if (z.x > W + 60) z.escaped = true; return; }
  if (z.dead || z.dir > 0) return;
  if (spec.izombie) {
    if (z.x < geo->x0 - 30) {
      if (brains[z.row]) { brains[z.row] = false; sfx("gulp"); floatText("BRAINS!", geo->x0 - 60, z.y - 80, "#f4a6b5"); lastKill = std::make_pair(600.f, z.y); }
      z.escaped = true;
    }
    return;
  }
  Mower& m = mowers[z.row];
  if (m.state == "ready" && z.x < geo->x0 - 10 && !z.flying && !z.underground && z.def->id != "bungee") { m.state = "run"; sfx("mower"); }
  if (z.x < 150 && !z.flying && !z.underground) { z.lostWalk = true; lose("brains"); }
  if (z.flying && z.x < 120) { z.lostWalk = true; lose("brains"); }
}

/* ================= play input ================= */
static int bankCount() { return (belt ? 9 : (int)seeds.size()) + (spec.izombie ? 0 : 1); }
static Gfx::Rect shovelRect() {
  int n = belt ? 10 : (int)seeds.size();
  return {BANK.px + n * (BANK.pw + BANK.gap) + 8, BANK.y + 4, 80, BANK.ph};
}
static Gfx::Rect bankRect(int i) {
  int n = belt ? 9 : (int)seeds.size();
  if (i >= n) return shovelRect();
  return packetRect(i);
}
static bool selectPacket(int i, bool quiet = false) {
  if (belt) {
    if (i >= (int)belt->items.size()) return false;
    Tool tl; tl.kind = "belt"; tl.idx = i; tl.id = belt->items[i].id;
    tool = tl;
    if (!quiet) sfx("select");
    return true;
  }
  if (i >= (int)seeds.size()) return false;
  Seed& s = seeds[i];
  if (tool && tool->kind == "seed" && tool->idx == i) { tool.reset(); return true; }
  int cost = s.zombie ? izCost(s.id) : P(s.id).cost;
  if (s.cd > 0 || sun < cost) { if (!quiet) sfx("deny"); return false; }
  Tool tl; tl.kind = "seed"; tl.idx = i; tl.id = s.id; tl.zombie = s.zombie;
  tool = tl;
  sfx("select");
  return true;
}
static void consumeTool(const Tool& tl) {
  if (tl.kind == "seed") {
    Seed& s = seeds[tl.idx];
    sun -= P(s.id).cost;
    s.cd = s.max = P(s.id).recharge;
  } else if (tl.kind == "belt") belt->items.erase(belt->items.begin() + tl.idx);
  else if (tl.kind == "held") { tl.item->gone = true; items.erase(std::remove(items.begin(), items.end(), tl.item), items.end()); }
  tool.reset();
}
static void click(float x, float y) {
  // award
  if (award && !award->collected && std::hypot(x - award->x, y - award->y) < 60) { award->collected = true; return; }
  // sun and coins first
  for (int i = (int)items.size() - 1; i >= 0; i--) {
    Item& it = *items[i];
    if ((it.type == "sun" || it.type == "coin") && !it.collect && std::hypot(x - it.x, y - it.y) < (it.type == "sun" ? 42 : 30)) { collectItem(it); return; }
  }
  // slot lever
  if (slot && inR(x, y, slotRect)) { spinSlot(); return; }
  // packets on the lawn
  for (int i = (int)items.size() - 1; i >= 0; i--) {
    ItemP it = items[i];
    if (it->type == "packet" && std::fabs(x - it->x) < 34 && std::fabs(y - it->y) < 44) { Tool tl; tl.kind = "held"; tl.id = it->id; tl.item = it; tool = tl; sfx("select"); return; }
  }
  // the bank
  int nb = belt ? 9 : (int)seeds.size();
  for (int i = 0; i < nb; i++) if (inR(x, y, packetRect(i))) { selectPacket(i); return; }
  if (!spec.izombie && inR(x, y, shovelRect())) { if (tool && tool->kind == "shovel") tool.reset(); else { Tool tl; tl.kind = "shovel"; tool = tl; } sfx("shovel"); return; }
  // board
  int r, c;
  bool onBoard = cellAt(x, y, r, c);
  if (tool && tool->kind == "cob") {
    if (y > geo->y0 - 20) { PlantP p = tool->p; fireCob(*p, x, y); tool.reset(); }
    return;
  }
  if (!onBoard) return;
  if (tool && (tool->kind == "seed" || tool->kind == "belt" || tool->kind == "held") && !tool->zombie) {
    Tool tl = *tool;
    if (spec.special == "bowling") {
      if (c < spec.plantCols && rowOk(r)) { Shot b; b.kind = "roll"; b.nut = tl.id; b.x = colX(c); b.y = rowY(r); b.row = r; shots.push_back(b); sfx("bowl"); consumeTool(tl); }
      else sfx("deny");
      return;
    }
    std::vector<int> rows;
    if (spec.columns) for (int q = 0; q < geo->rows; q++) rows.push_back(q); else rows.push_back(r);
    bool placed = false;
    for (int rr : rows) if (canPlace(tl.id, rr, c)) { addPlant(tl.id, rr, c); placed = true; }
    if (placed) consumeTool(tl); else sfx("deny");
    return;
  }
  if (tool && tool->zombie) {
    if (c >= 9 - (spec.izombie->cols >= 5 ? 3 : 4) && rowOk(r)) {
      sun -= izCost(tool->id);
      spawnZombie(tool->id, r, std::max(colX(c), geo->x0 + 5.6f * geo->cw), 0);
      sfx("groan");
      if (sun < izCost(tool->id)) tool.reset();
    } else sfx("deny");
    return;
  }
  if (tool && tool->kind == "shovel") {
    Cell& cellO = cells[r][c];
    PlantP p = cellO.extra ? cellO.extra : cellO.shell ? cellO.shell : cellO.main ? cellO.main : cellO.base;
    if (p) { p->shoveled = true; removePlant(*p, true); sfx("shovel"); dirt(p->x, p->y); }
    tool.reset();
    return;
  }
  // no tool: vases, corn cannon, mallet
  if (cells[r][c].vase) { breakVase(r, c); return; }
  PlantP main = cells[r][c].main;
  if (main && main->def->id == "cob" && main->ready) { Tool tl; tl.kind = "cob"; tl.p = main; tool = tl; sfx("select"); return; }
  if (spec.whack) {
    ZombieP hit;
    for (auto& z : zombies) if (!z->dead && !z->hypno && std::fabs(z->x - x) < 45 && y > z->y - 140 * z->scale && y < z->y + 10 && (!hit || z->x < hit->x)) hit = z;
    malletT = 0.25f; malletX = x; malletY = y;
    sfx("whack");
    if (hit) hurt(*hit, 460, "explode");
  }
}
bool input(float) {
  if (!started || !lost.empty() || !result.empty()) return false;
  auto& m = I::mouse;
  // keyboard / D-pad: cell cursor
  bool moved = false;
  int nb = bankCount();
  if (I::hit("up")) { if (kc.r == -1) {} else if (kc.r == 0) { kc.r = -1; kc.b = std::min(kc.b, nb - 1); } else kc.r--; moved = true; }
  if (I::hit("down")) { if (kc.r == -1) kc.r = 0; else kc.r = std::min(geo->rows - 1, kc.r + 1); moved = true; }
  if (I::hit("left")) { if (kc.r == -1) kc.b = std::max(0, kc.b - 1); else kc.c = std::max(0, kc.c - 1); moved = true; }
  if (I::hit("right")) { if (kc.r == -1) kc.b = std::min(nb - 1, kc.b + 1); else kc.c = std::min(8, kc.c + 1); moved = true; }
  if (moved) {
    sfx("menuMove");
    if (kc.r == -1) { auto r = bankRect(kc.b); m.x = r.x + r.w / 2; m.y = r.y + r.h / 2; }
    else { m.x = colX(kc.c); m.y = geo->y0 + kc.r * geo->ch + geo->ch * 0.6f; }
  } else if (m.moved) {
    int r, c;
    if (cellAt(m.x, m.y, r, c)) { kc.r = r; kc.c = c; }
  }
  // number keys pick packets
  for (int i = 0; i < 10; i++) {
    Str d = std::to_string((i + 1) % 10);
    if (I::pressed.count("Digit" + d) || I::pressed.count("Numpad" + d)) selectPacket(i);
  }
  if (I::hit("shovel")) { if (tool && tool->kind == "shovel") tool.reset(); else { Tool tl; tl.kind = "shovel"; tool = tl; } sfx("shovel"); }
  if (I::hit("collect")) for (auto& it : std::vector<ItemP>(items)) if (it->type == "sun" || it->type == "coin") collectItem(*it);
  if (I::hit("prev") || I::hit("next")) {
    int n = !seeds.empty() ? (int)seeds.size() : (belt ? (int)belt->items.size() : 0);
    if (n) {
      int i = tool && (tool->kind == "seed" || tool->kind == "belt") ? tool->idx : -1;
      bool next = I::hit("next");
      for (int k = 0; k < n; k++) { i = (i + (next ? 1 : -1) + n) % n; if (selectPacket(i, true)) break; }
    }
  }
  if (m.rclicked || (I::hit("back") && tool)) { if (tool) { tool.reset(); sfx("menuBack"); } return true; }
  if (m.clicked) click(m.x, m.y);
  return false;
}

/* ================= drawing ================= */
Plant dummyPlant(const Str& id) {
  Plant p;
  p.def = &P(id); p.id = id; p.age = (float)::Main::clock(); p.hp = p.maxHp = p.def->hp; p.preview = true; p.t = 1e9f; p.layer = p.def->layer;
  return p;
}
Zombie dummyZombie(const Str& id, float age) {
  const ZombieDef& d = Z(id);
  Zombie z;
  z.def = &d; z.id = id; z.age = age; z.walk = age * 4; z.state = "walk"; z.hp = z.bodyMax = z.maxHp = d.hp; z.dir = -1; z.scale = 1; z.moving = true; z.mul = 1; z.speed = d.speed;
  if (d.armor) z.armor = d.armor;
  if (d.shield) z.shield = d.shield;
  if (d.init) d.init(z);
  if (id == "balloon") z.lift = 0;
  if (id == "miner") z.underground = false;
  return z;
}
void drawPlantIcon(Canvas& c, const Str& id, float x, float y, float s, bool zombie) {
  c.save(); c.translate(x, y); c.scale(s, s);
  if (zombie) { Zombie z = dummyZombie(id, (float)::Main::clock()); z.moving = false; ZOMBIES[id].draw(c, z); }
  else { Plant p = dummyPlant(id); p.def->draw(c, p); }
  c.restore();
}

static void drawZombie(Canvas& c, Zombie& z) {
  float alpha = 1;
  if (z.dead) alpha = U::clamp(z.dying / 0.4f, 0, 1);
  if (z.gone) return;
  bool water = isWater(z.row) && !z.airborne && !z.flying;
  c.save();
  c.translate(z.x, z.y);
  if (!water && !z.underground) D::shadow(c, 0, -2, 30 * z.scale, 0.22f);
  if (spec.invisible && !z.dead) { c.restore(); return; }
  if (z.underground) {
    D::ellipse(c, 0, -4, 26, 8, "#6a4a2a", D::OUT, 2);
    c.restore(); return;
  }
  c.globalAlpha(alpha);
  float sink = 0;
  if (water) {
    sink = z.submerged ? 112 : z.dolphin ? 10 : 46;
    if (z.drowning > 0) sink += (1 - z.dying) * 120;
    c.clipRect(-120, -400, 240, 400 - 6);
  }
  if (z.rise > 0) { c.clipRect(-120, -400, 240, 396); sink = std::max(sink, z.rise / 1.2f * 140); }
  c.translate(0, sink - z.hop - z.lift);
  if (z.dead && !(z.drowning > 0) && !z.blown && !z.ash) { float k = 1 - U::clamp(z.dying / 1.2f, 0, 1); c.rotate(k * 1.35f * (z.dir < 0 ? 1 : -1)); }
  if (z.ash && z.dead) {
    c.globalAlpha(alpha * 0.9f); D::ellipse(c, 0, -10, 26, 10, "#222", nullptr, 0);
    for (int i = 0; i < 5; i++) D::circle(c, -14 + i * 7, -14 - (i % 2) * 8, 6, "#333", nullptr, 0);
    c.restore(); return;
  }
  float s = z.scale;
  c.scale(s * (z.dir > 0 ? -1 : 1), s);
  z.def->draw(c, z);
  if (z.freezeT > 0) { c.globalAlpha(0.4f * alpha); D::rr(c, -36, -150, 72, 150, 10, "#bfefff", "#fff", 2); }
  c.restore();
  if (water && !z.submerged && !(z.drowning > 0) && (z.def->swim || z.id == "floatie")) {
    c.save(); c.translate(z.x, z.y); c.globalAlpha(alpha);
    c.scale(z.scale, z.scale); Gfx::spr(c, "it_ring");
    c.restore();
  } else if (water && z.submerged) {
    c.save(); c.translate(z.x - 8, z.y - 10); D::line(c, 0, 0, 0, -26, "#f0a020", 5); c.restore();
  }
}
static void drawPlant(Canvas& c, Plant& p) {
  c.save();
  float ox = 0, oy = 0;
  if (p.def->hasOffset) { ox = p.dx; oy = p.dy; }
  bool water = isWater(p.row);
  float lift = p.layer == Layer::Main || p.layer == Layer::Shell || p.layer == Layer::Extra ? (cells[p.row][p.col].base ? (water ? 12 : 30) * geo->scale : 0) : 0;
  c.translate(p.x + ox, p.y + oy - lift + (water && p.layer == Layer::Base ? 6 : 0));
  float s = geo->scale;
  c.scale(s, s);
  if (p.chewed > 0) { p.chewed -= (float)::Main::drawTime; c.translate(U::rand(-1.5f, 1.5f), 0); }
  if (!water && p.layer != Layer::Extra) D::shadow(c, 0, -2, 30, 0.18f);
  p.def->draw(c, p);
  if (p.ladder) Gfx::drawItem(c, "ladder", 26, -50, 0.8f);
  c.restore();
}
static void drawItem(Canvas& c, Item& it) {
  if (it.type == "sun") {
    float fade = !it.collect && it.life < 2 ? 0.4f + 0.6f * std::fabs(std::sin(it.t * 8)) : 1;
    c.globalAlpha(fade); D::sun(c, it.x, it.y, it.value < 25 ? 18 : 26, t, it.value < 25); c.globalAlpha(1);
  } else if (it.type == "coin") D::coin(c, it.x, it.y, it.kind, t);
  else if (it.type == "packet") {
    float fade = it.life < 3 ? 0.4f + 0.6f * std::fabs(std::sin(it.t * 8)) : 1;
    c.globalAlpha(fade);
    D::PacketOpt o; o.showCost = false;
    D::packet(c, it.id, it.x - 31, it.y - 43, o);
    c.globalAlpha(1);
  } else if (it.type == "award") {
    float y = it.y + it.bob;
    c.save(); c.translate(it.x, y);
    float gl = 0.5f + 0.5f * std::sin(it.t * 4);
    D::circle(c, 0, 0, 70 + gl * 10, rgba(255, 250, 200, 0.35f + gl * 0.2f), nullptr, 0);
    if (PLANTS.count(it.kind)) { D::PacketOpt o; o.w = 80; o.h = 110; o.showCost = false; D::packet(c, it.kind, -40, -55, o); }
    else Gfx::award(c, it.kind);
    c.restore();
    if (it.t > 1) D::text(c, "Click to collect!", it.x, y + 86, 20, "#fff");
  }
}
static void drawParts(Canvas& c) {
  for (auto& p : parts) {
    float a = U::clamp(p.life / p.max, 0, 1);
    c.globalAlpha(a);
    if (p.kind == "dot") D::circle(c, p.x, p.y, p.r * (0.5f + a * 0.5f), p.col, nullptr, 0);
    else if (p.kind == "ring") { c.beginPath(); c.arc(p.x, p.y, p.r * (2.5f - a * 1.5f), 0, U::TAU); c.lineWidth(10 * a); c.strokeStyle(p.rgb); c.stroke(); }
    else if (p.kind == "fire") D::circle(c, p.x, p.y, p.r * a, a > 0.5f ? "#ffd23a" : "#ff7020", nullptr, 0);
    else if (p.kind == "cloud") { for (int i = 0; i < 7; i++) D::circle(c, p.x + std::cos((float)i) * 70 * (1.6f - a), p.y - (1 - a) * 160 + std::sin(i * 2.f) * 30, 60 * (1.4f - a * 0.4f), "rgba(80,50,90,0.6)", nullptr, 0); }
    else if (p.kind == "burst") { for (int i = 0; i < 6; i++) { float ang = i / 6.f * U::TAU; D::circle(c, p.x + std::cos(ang) * 10 * (1.4f - a), p.y + std::sin(ang) * 10 * (1.4f - a), 4 * a, p.col, nullptr, 0); } }
    else {
      if (!p.hasY0) { p.hasY0 = true; p.y0 = p.y + (p.kind == "head" ? 90 : p.kind == "arm" ? 70 : 120); }
      float y = std::min(p.y, p.y0);
      // the browser draws the flying head with the sprite "zh0", which the atlas does not have: nothing shows
      if (p.kind == "head") Gfx::sprAt(c, "zh0", p.x, y, 0.9f, (p.max - p.life) * 3, p.skin ? "hyp" : "");
      else if (p.kind == "cone") Gfx::sprAt(c, "it_cone", p.x, y + 50, 0.8f);
      else if (p.kind == "arm") D::line(c, p.x, y, p.x - 16, y + 8, "#a9bb8e", 7);
      else if (p.kind == "item") Gfx::drawItem(c, p.item, p.x, y, 0.8f);
    }
    if (p.kind == "wind") D::line(c, p.x, p.y, p.x - 60, p.y, "rgba(255,255,255,0.6)", 3);
  }
  c.globalAlpha(1);
}

void drawBoard(Canvas& c, bool showPreview) {
  const Geo& g = *geo;
  D::background(c, area, g.rows);
  // inactive rows are bare soil
  for (int r = 0; r < g.rows; r++)
    if (!active[r]) {
      c.fillStyle(night ? "#3a2e22" : "#9a7444"); c.fillRect(g.x0, g.y0 + r * g.ch, 9 * g.cw, g.ch);
      c.fillStyle(rgba(0, 0, 0, 0.1f)); for (int k = 0; k < 9; k++) c.fillRect(g.x0 + k * g.cw + 20, g.y0 + r * g.ch + 40, 60, 6);
    }
  // ice
  for (int r = 0; r < g.rows; r++) if (ice[r] < INFINITY) { c.fillStyle(rgba(220, 245, 255, 0.75f)); c.fillRect(ice[r], g.y0 + r * g.ch + g.ch * 0.25f, W - ice[r], g.ch * 0.6f); }
  // bowling line / I, Zombie line
  if (spec.plantCols) { c.fillStyle("#d83030"); c.fillRect(g.x0 + spec.plantCols * g.cw - 3, g.y0, 6, g.rows * g.ch); }
  if (spec.izombie) {
    int lc = 9 - (spec.izombie->cols >= 5 ? 3 : 4);
    c.fillStyle("#d83030"); c.fillRect(g.x0 + lc * g.cw - 3, g.y0, 6, g.rows * g.ch);
    for (int r = 0; r < g.rows; r++) if (r < (int)brains.size() && brains[r]) D::brain(c, g.x0 - 50, rowY(r) - 30);
  }
  // craters
  for (int r = 0; r < g.rows; r++)
    for (int col = 0; col < 9; col++) { Cell& cell = cells[r][col]; if (cell.crater > 0) D::crater(c, colX(col), rowY(r), std::min(1.f, cell.crater / 10)); }
  // per row: graves, vases, plants, zombies, mowers, straight shots
  for (int r = 0; r < g.rows; r++) {
    for (int col = 0; col < 9; col++) {
      Cell& cell = cells[r][col];
      if (cell.grave) {
        c.save(); float k = cell.graveRise > 0 ? cell.graveRise : 0;
        c.clipRect(colX(col) - 50, rowY(r) - 120, 100, 124); c.translate(0, k * 80); D::grave(c, colX(col), rowY(r)); c.restore();
      }
      if (cell.vase) D::vase(c, colX(col), rowY(r), cell.vase->mark);
    }
    for (Layer layer : {Layer::Base, Layer::Main, Layer::Extra, Layer::Shell})
      for (auto& p : plants) if (p->row == r && !p->dead && p->layer == layer) drawPlant(c, *p);
    Mower& m = mowers[r];
    if (m.state == "ready" || m.state == "run") D::mower(c, m.x, rowY(r) + 4, m.kind);
    std::vector<Zombie*> zs;
    for (auto& z : zombies) if (z->row == r && !z->flying && !z->divert) zs.push_back(z.get());
    std::stable_sort(zs.begin(), zs.end(), [](Zombie* a, Zombie* b) { return a->x > b->x; });
    for (Zombie* z : zs) drawZombie(c, *z);
    for (auto& b : shots) if (!b.lob && !b.free && b.row == r && b.kind != "cob") Gfx::shot(c, b, t);
  }
  for (auto& z : zombies) if (z->flying || z->divert) drawZombie(c, *z);
  for (auto& b : shots) if (b.lob || b.free || b.kind == "cob") Gfx::shot(c, b, t);
  if (boss) BossAI::draw(c, *boss);
  // zombies waiting on the street while choosing seeds
  if (showPreview)
    for (auto& pz : preview) {
      c.save(); c.translate(pz.x, pz.y); c.scale(geo->scale * 0.95f, geo->scale * 0.95f);
      Zombie z = dummyZombie(pz.id, t + pz.age); z.moving = false; ZOMBIES[pz.id].draw(c, z); c.restore();
    }
  D::fog(c, t);
  if (spec.storm) { c.fillStyle(rgba(5, 5, 20, 0.9f * (1 - storm))); c.fillRect(164, g.y0 - 30, W, H); }
  for (auto& it : items) if (it->type != "award") drawItem(c, *it);
  drawParts(c);
  for (auto& tx : texts) D::text(c, tx.s, tx.x, tx.y - tx.t * 40, 30, tx.col);
}

void drawHud(Canvas& c) {
  auto& m = I::mouse;
  // top bar
  D::rr(c, 4, 2, (belt ? 10 : std::max((int)seeds.size(), 1)) * (BANK.pw + BANK.gap) + 196 + (spec.izombie ? -80 : 0), 100, 12, "#7a4a22", D::OUT, 3);
  // sun counter
  D::rr(c, BANK.x + 2, BANK.y + 4, 84, 86, 10, "#f2e6b7", "#5a4520", 2.5f);
  D::sun(c, BANK.x + 44, BANK.y + 34, 22, t);
  D::rr(c, BANK.x + 8, BANK.y + 62, 72, 24, 6, "#fffbe8", "#5a4520", 2);
  D::text(c, std::to_string(sun), BANK.x + 44, BANK.y + 75, 20, "#2a2a1a", Align::Center, D::body(900));
  if (belt) {
    c.fillStyle("#3a3a3a"); c.fillRect(BANK.px - 4, BANK.y + 10, 10 * (BANK.pw + BANK.gap), BANK.ph - 12);
    c.fillStyle("#555");
    for (float x = BANK.px - 4 + std::fmod(t * 60, 30.f); x < BANK.px + 9.5f * (BANK.pw + BANK.gap); x += 30) c.fillRect(x, BANK.y + 10, 4, BANK.ph - 12);
    for (size_t i = 0; i < belt->items.size(); i++) {
      D::PacketOpt o; o.showCost = false; o.selected = tool && tool->kind == "belt" && tool->idx == (int)i;
      D::packet(c, belt->items[i].id, belt->items[i].x, BANK.y + 4, o);
    }
  } else {
    for (size_t i = 0; i < seeds.size(); i++) {
      Seed& s = seeds[i];
      auto r = packetRect((int)i);
      int cost = s.zombie ? izCost(s.id) : P(s.id).cost;
      D::PacketOpt o; o.cost = cost; o.zombie = s.zombie; o.enabled = sun >= cost && s.cd <= 0; o.cd = s.cd > 0 ? s.cd / s.max : 0;
      o.selected = tool && tool->kind == "seed" && tool->idx == (int)i;
      D::packet(c, s.id, r.x, r.y, o);
      if (i < 10) { D::TextOpt to; to.lw = 3; D::text(c, std::to_string((i + 1) % 10), r.x + 10, r.y + 12, 13, "#fff", Align::Center, to); }
    }
  }
  if (!spec.izombie) {
    auto r = shovelRect();
    bool sh = tool && tool->kind == "shovel";
    D::rr(c, r.x, r.y, r.w, r.h, 10, sh ? "#8a6a3a" : "#b08a52", "#5a4520", 2.5f);
    if (!sh) D::shovel(c, r.x + r.w / 2, r.y + r.h / 2 + 4, 0.9f);
  }
  // slot machine
  if (slot) {
    Slot& s = *slot;
    D::rr(c, 400, 104, 480, 92, 14, "#c83030", D::OUT, 3);
    for (int i = 0; i < 3; i++) {
      D::rr(c, 420 + i * 92, 112, 84, 76, 8, "#fffbe8", D::OUT, 2.5f);
      const Str& sym = s.reels[i];
      if (sym == "sun") D::sun(c, 462 + i * 92, 150, 18, t);
      else if (sym == "diamond") D::coin(c, 462 + i * 92, 150, "diamond", t);
      else drawPlantIcon(c, sym, 462 + i * 92, 180, 0.42f);
    }
    Btn sb; sb.x = 704; sb.y = 126; sb.w = 160; sb.h = 50; sb.label = s.spin > 0 ? "…" : "Spin (25)";
    D::button(c, sb, inB(m.x, m.y, sb), nullptr, false, 22);
    slotRect = {704, 126, 160, 50};
    D::text(c, "Goal: " + std::to_string(spec.sunGoal) + " sun", 640, 210, 20, "#fff");
  }
  // menu button
  D::button(c, MENU_BTN, inB(m.x, m.y, MENU_BTN), "#8a5a2b", false, 24);
  // progress
  if (totalWaves > 0 && !spec.izombie) {
    float x = 1000, y = H - 34, w = 250, h = 18;
    D::rr(c, x, y, w, h, 9, "#3a2a10", D::OUT, 2.5f);
    float prog = U::clamp((wave + (1 - std::max(0.f, waveT) / 30) * (wave < totalWaves && wave > 0 ? 0.6f : 0)) / totalWaves, 0, 1);
    D::rr(c, x + w * (1 - prog), y + 3, w * prog - 3, h - 6, 6, "#7ad83a", nullptr, 0);
    for (int i = 9; i < totalWaves; i += 10) {
      float fx = x + w * (1 - (float)(i + 1) / totalWaves) + 4;
      D::line(c, fx, y - 14, fx, y + h, "#6a4a2a", 3); D::rr(c, fx, y - 14, 14, 10, 1, i < wave ? "#888" : "#c82828", nullptr, 0);
    }
    D::circle(c, x + w * (1 - prog), y + h / 2, 10, "#a9bb8e", D::OUT, 2);
    Str title = spec.title;
    if (spec.roundsSet()) title += " · " + (spec.endless ? "Flags " + std::to_string(flagsDone) : "Round " + std::to_string(round + 1) + "/" + std::to_string(spec.rounds));
    D::text(c, title, x - 10, y + h / 2, 18, "#fff", Align::Right);
  } else D::text(c, spec.title + (streak ? " · Streak " + std::to_string(streak) : ""), 1250, H - 25, 18, "#fff", Align::Right);
  if (boss) {
    Boss& b = *boss;
    D::rr(c, 900, H - 40, 350, 24, 10, "#3a1a1a", D::OUT, 3);
    D::rr(c, 904, H - 36, 342 * (b.hp / b.maxHp), 16, 7, "#e83030", nullptr, 0);
    D::text(c, "Dr. Zed", 890, H - 28, 20, "#fff", Align::Right);
  }
  // coins
  bool anyCoin = false;
  for (auto& it : items) if (it->type == "coin") anyCoin = true;
  if (coinShow > 0 || anyCoin) {
    D::rr(c, 10, H - 50, 150, 40, 12, "#f2e6b7", D::OUT, 2.5f);
    D::coin(c, 36, H - 30, "gold", 0);
    D::text(c, "$" + U::fmt(Save::coins), 96, H - 29, 20, "#2a2a1a", Align::Center, D::body(900));
  }
  // award on top of everything
  if (award) drawItem(c, *award);
  // tool preview and cursor
  int cr, cc;
  bool onCell = cellAt(m.x, m.y, cr, cc);
  if (tool && (tool->kind == "seed" || tool->kind == "belt" || tool->kind == "held") && !tool->zombie) {
    const PlantDef& d = P(tool->id);
    if (onCell && spec.special != "bowling" && canPlace(tool->id, cr, cc)) {
      c.save(); c.globalAlpha(0.45f);
      float base = cells[cr][cc].base && d.layer != Layer::Base ? (isWater(cr) ? 12 : 30) : 0;
      c.translate(colX(cc), rowY(cr) - base); c.scale(geo->scale, geo->scale);
      Plant p = dummyPlant(tool->id); d.draw(c, p); c.restore();
    }
    c.save(); c.globalAlpha(0.85f); c.translate(m.x, m.y + 30); c.scale(0.7, 0.7);
    Plant p = dummyPlant(tool->id); d.draw(c, p); c.restore();
  } else if (tool && tool->zombie) {
    c.save(); c.globalAlpha(0.8f); c.translate(m.x, m.y + 60); c.scale(0.6, 0.6);
    Zombie z = dummyZombie(tool->id, t); ZOMBIES[tool->id].draw(c, z); c.restore();
  } else if (tool && tool->kind == "shovel") D::shovel(c, m.x + 10, m.y - 10, 1);
  else if (tool && tool->kind == "cob") {
    c.save(); c.translate(m.x, m.y);
    c.beginPath(); c.arc(0, 0, 30, 0, U::TAU); c.moveTo(-44, 0); c.lineTo(44, 0); c.moveTo(0, -44); c.lineTo(0, 44);
    c.lineWidth(3); c.strokeStyle("#ff3030"); c.stroke(); c.restore();
  }
  if (spec.whack && !tool) {
    float k = malletT > 0 ? malletT / 0.25f : 0;
    if (malletT > 0) malletT -= (float)::Main::drawTime;
    c.save(); c.translate(m.x + 30, m.y - 20); c.rotate(-0.4f + k * 0.9f);
    D::rr(c, -5, -10, 10, 70, 4, "#a0632c", D::OUT, 2.5f); D::rr(c, -26, -34, 52, 30, 8, "#c8432c", D::OUT, 3);
    c.restore();
  }
  // keyboard / gamepad cell highlight
  if (I::lastDevice != "mouse" && kc.r >= 0 && tool) {
    const Geo& g = *geo;
    D::rr(c, g.x0 + kc.c * g.cw + 3, g.y0 + kc.r * g.ch + 3, g.cw - 6, g.ch - 6, 10, nullptr, "rgba(255,255,255,0.8)", 3);
  }
  // banners
  if (banner) {
    Banner& b = *banner;
    float a = b.keep ? 1 : U::clamp(std::min(b.t * 4, (3.5f - b.t) * 2), 0, 1);
    c.globalAlpha(a);
    D::text(c, b.text, W / 2, H / 2, b.big ? (b.text.size() > 20 ? 46 : 84) : 54, b.red ? "#ff4a3a" : "#fff");
    c.globalAlpha(1);
  }
  if (hintT > 0 && intro <= 0) {
    c.globalAlpha(std::min(1.f, hintT));
    c.font(800, 20, Family::Body);
    float w = std::min(1100.f, (float)c.measureText(spec.hint) + 40);
    D::rr(c, W / 2 - w / 2, H - 120, w, 48, 12, "rgba(20,30,10,0.82)", "#fff", 2);
    D::text(c, spec.hint, W / 2, H - 95, 20, "#fff", Align::Center, D::body(800));
    c.globalAlpha(1);
  }
  if (roundBreak) {
    D::panel(c, W / 2 - 260, H / 2 - 110, 520, 220);
    D::text(c, spec.endless ? std::to_string(flagsDone) + " flags survived!" : "Round " + std::to_string(round + 1) + " of " + std::to_string(spec.rounds) + " done!", W / 2, H / 2 - 50, 34, "#fff");
    Btn b; b.x = W / 2 - 150; b.y = H / 2 + 10; b.w = 300; b.h = 64; b.label = spec.laststand ? "Start onslaught" : "Continue";
    continueBtn = b;
    D::button(c, b, inB(m.x, m.y, b));
  } else continueBtn.reset();
  if (flashA > 0) { c.fillStyle(BLRgba32(flashRGB.r(), flashRGB.g(), flashRGB.b(), (uint32_t)std::lround(U::clamp(flashA, 0, 1) * 255))); c.fillRect(0, 0, W, H); }
}
}  // namespace G
}  // namespace GS

/* ---------- test mode helpers (--auto): a simple autopilot and a status line ---------- */
namespace GS {
namespace Test {
bool god = false;
static float autoT = 0;
void autopilot(float dt) {
  using namespace G;
  if (!started || !lost.empty() || !result.empty()) return;
  if (god) for (auto& z : zombies) if (z->x < geo->x0 + 20 && !z->hypno && !z->dead) { z->dead = true; z->dying = 0.3f; }
  autoT -= dt;
  if (autoT > 0) return;
  autoT = 0.4f;
  if (god && boss) BossAI::hurt(*boss, 200);
  for (auto& it : std::vector<ItemP>(items)) if (it->type == "sun" || it->type == "coin") collectItem(*it);
  if (award && !award->collected) { award->collected = true; return; }
  if (roundBreak) return;
  if (spec.vase) {
    for (auto& it : std::vector<ItemP>(items))
      if (it->type == "packet") {
        for (int k = 0; k < 30; k++) { int r = U::randi(0, geo->rows - 1), c = U::randi(0, 3); if (canPlace(it->id, r, c)) { addPlant(it->id, r, c); it->gone = true; items.erase(std::remove(items.begin(), items.end(), it), items.end()); break; } }
      }
    for (int r = 0; r < geo->rows; r++) for (int c = 0; c < 9; c++) if (cells[r][c].vase && U::chance(0.3f)) { breakVase(r, c); return; }
    return;
  }
  if (spec.izombie) {
    for (size_t i = 0; i < seeds.size(); i++) if (sun >= izCost(seeds[i].id)) { spawnZombie(seeds[i].id, U::randi(0, geo->rows - 1), geo->x0 + 6.5f * geo->cw, 0); sun -= izCost(seeds[i].id); return; }
    return;
  }
  if (spec.whack) for (auto& z : zombies) if (!z->dead && !z->hypno && z->x < 1100) { hurt(*z, 460, "explode"); break; }
  if (slot) { if (sun >= 125) spinSlot(); }
  for (auto& it : std::vector<ItemP>(items))
    if (it->type == "packet") {
      for (int k = 0; k < 40; k++) { int r = U::randi(0, geo->rows - 1), c = U::randi(0, 6); if (canPlace(it->id, r, c)) { addPlant(it->id, r, c); it->gone = true; items.erase(std::remove(items.begin(), items.end(), it), items.end()); break; } }
    }
  for (auto& p : plants) if (p->def->id == "cob" && p->ready) { for (auto& z : zombies) if (!z->dead && !z->hypno) { fireCob(*p, z->x, z->y - 40); break; } }
  auto place = [&](const Str& id, int c0, int c1) {
    for (int k = 0; k < 60; k++) {
      int r = U::randi(0, geo->rows - 1), c = U::randi(c0, c1);
      if (P(id).layer != Layer::Base && (isWater(r) || geo->roof) && !cells[r][c].base && canPlace(isWater(r) ? "lily" : "pot", r, c)) continue;
      if (canPlace(id, r, c)) { addPlant(id, r, c); return true; }
    }
    return false;
  };
  if (belt && !belt->items.empty()) {
    Str id = belt->items[0].id;
    bool ok = spec.special == "bowling" ? true : place(id, 0, 7);
    if (spec.special == "bowling") { int r = U::randi(0, geo->rows - 1); if (rowOk(r)) { Shot b; b.kind = "roll"; b.nut = id; b.x = colX(0); b.y = rowY(r); b.row = r; shots.push_back(b); } }
    if (ok) belt->items.erase(belt->items.begin());
    else if (belt->items.size() >= 8) belt->items.erase(belt->items.begin());
    return;
  }
  int sunPlants = 0;
  for (auto& p : plants) if (p->def->sun) sunPlants++;
  std::vector<int> order;
  for (size_t i = 0; i < seeds.size(); i++) order.push_back((int)i);
  std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return (P(seeds[a].id).sun && sunPlants < 8) > (P(seeds[b].id).sun && sunPlants < 8); });
  for (int i : order) {
    Seed& s = seeds[i];
    const PlantDef& d = P(s.id);
    if (s.cd > 0 || sun < d.cost) continue;
    if (d.instant && zombies.empty()) continue;
    int c0 = d.sun ? 0 : 1, c1 = d.sun ? 1 : d.defensive ? 7 : 5;
    if (d.layer == Layer::Base) { c0 = 0; c1 = 6; }
    if (place(s.id, c0, c1)) { sun -= d.cost; s.cd = s.max = d.recharge; return; }
  }
}
// fixed scenes to compare with the browser (the same setup runs there): all plants, all zombies
void scene(const Str& name) {
  using namespace G;
  Spec s;
  s.area = name == "garden" ? "night" : name == "zoo" ? "pool" : "roof";
  if (name == "garden") s.rows = 6;
  if (!s.rows || name != "garden") s.rows = AREAS[s.area].rows;
  s.title = name; s.mowers = true;
  prepare(s);
  if (name == "garden") {
    int i = 0;
    for (auto& id : PLANT_ORDER) {
      if (id == "cob") continue;
      int r = i / 9, c = i % 9;
      PlantP p = addPlant(id, r, c, true);
      p->age = 1; p->t = 0.5f; p->armed = true; p->ready = true;
      i++;
    }
  } else {
    std::vector<Strs> rows = name == "zoo"
      ? std::vector<Strs>{{"walker", "flag", "cone", "bucket", "pole"}, {"paper", "door", "football", "dancer", "backup"}, {"floatie", "snorkel", "dolphin", "walker", "cone"},
                          {"bucket", "floatie", "dolphin", "snorkel", "walker"}, {"jack", "balloon", "miner", "pogo", "yeti"}, {"ladder", "imp", "giant", "peahead", "nuthead"}}
      : std::vector<Strs>{{"zamboni", "catapult", "bobsled"}, {"redeye", "sledder", "imp"}, {"bungee", "walker", "giant"}, {"cone", "bucket", "football"}, {"pole", "pogo", "ladder"}};
    for (size_t r = 0; r < rows.size(); r++)
      for (size_t i = 0; i < rows[r].size(); i++) {
        ZombieP z = spawnZombie(rows[r][i], (int)r, 420 + i * 170.f + (name == "zoo" ? 0 : 60.f * i));
        z->age = 1 + i * 0.3f; z->walk = 1 + i * 0.7f; z->moving = true; z->speed = 0;
        if (z->id == "miner") z->underground = false;
        if (z->id == "bungee") { z->phase = "grab"; z->drop = 0; }
      }
  }
  started = false;
}
// documentation pictures: a planted garden for each area, zombies on the way, then the game runs normally
void stage(int L) {
  using namespace G;
  struct Layout { std::vector<Strs> rows; std::vector<std::vector<std::pair<Str, float>>> zs; };
  std::map<int, Layout> LAY = {
    {8, {{{"sunbloom", "pea", "double", "", "", "nut"}, {"sunbloom", "pea", "frost", "", "", "nut"}, {"sunbloom", "double", "pea", "snap", "", "nut"}, {"sunbloom", "pea", "frost", "", "", "nut"}, {"sunbloom", "pea", "double", "mine", "", "nut"}},
         {{{"walker", 820}, {"cone", 1000}}, {{"bucket", 900}}, {{"pole", 1080}, {"walker", 1180}}, {{"cone", 780}}, {{"walker", 960}, {"bucket", 1150}}}}},
    {16, {{{"dawn", "puff", "fume", "", "", "nut"}, {"dawn", "shy", "fume", "", "", ""}, {"dawn", "puff", "", "swirl", "", "nut"}, {"dawn", "shy", "fume", "", "", ""}, {"dawn", "puff", "fume", "", "", "nut"}},
          {{{"paper", 860}, {"walker", 1100}}, {{"door", 900}}, {{"football", 1000}}, {{"dancer", 950}}, {{"cone", 880}, {"bucket", 1120}}}}},
    {26, {{{"sunbloom", "pea", "torch", "", "", "nut"}, {"sunbloom", "trio", "pea", "", "", "tall"}, {"lily", "lily", "lily", "", "", "lily"}, {"lily", "lily", "lily", "", "", "kelp"}, {"sunbloom", "pea", "torch", "", "", "nut"}, {"sunbloom", "double", "frost", "", "spike", ""}},
          {{{"walker", 900}}, {{"cone", 980}, {"bucket", 1150}}, {{"floatie", 860}}, {{"snorkel", 1000}}, {{"zamboni", 1100}}, {{"pole", 950}}}}},
    {36, {{{"sea", "cactus", "star", "", "lantern", ""}, {"dawn", "cactus", "split", "", "", "pumpkin"}, {"lily", "lily", "lily", "lily", "lily", ""}, {"lily", "sea", "lily", "lily", "", ""}, {"dawn", "star", "magnet", "", "lantern", "pumpkin"}, {"dawn", "puff", "cactus", "", "", ""}},
          {{{"balloon", 900}}, {{"jack", 1000}}, {{"floatie", 880}, {"dolphin", 1150}}, {{"snorkel", 950}}, {{"pogo", 1000}}, {{"miner", 820}, {"walker", 1120}}}}},
    {46, {{{"pot", "pot", "pot", "pot", "pot", "pot"}, {"pot", "pot", "pot", "pot", "pot", "pot"}, {"pot", "pot", "pot", "pot", "pot", "pot"}, {"pot", "pot", "pot", "pot", "pot", "pot"}, {"pot", "pot", "pot", "pot", "pot", "pot"}},
          {{{"ladder", 980}}, {{"catapult", 1100}}, {{"giant", 1050}}, {{"cone", 900}, {"bungee", 600}}, {{"pogo", 1000}}}}},
  };
  static const std::vector<Strs> ROOF = {{"marigold", "cabbage", "melon", "", "umbrella", "garlic"}, {"marigold", "corn", "cabbage", "", "", ""}, {"marigold", "melon", "corn", "umbrella", "", "pumpkin"}, {"marigold", "cabbage", "melon", "", "", ""}, {"marigold", "corn", "cabbage", "", "umbrella", "garlic"}};
  Layout& lay = LAY.at(L);
  Spec s = ADVENTURE[L];
  s.hint.clear();
  prepare(s);
  Strs seeds;
  for (auto& r : lay.rows) for (auto& id : r) if (!id.empty() && !U::has(seeds, id) && seeds.size() < 8) seeds.push_back(id);
  if (L == 46) seeds = {"pot", "marigold", "cabbage", "corn", "melon", "umbrella", "garlic", "pumpkin"};
  G::begin(seeds);
  intro = 0; banner.reset();
  for (size_t r = 0; r < lay.rows.size(); r++)
    for (size_t c = 0; c < lay.rows[r].size(); c++) {
      const Str& id = lay.rows[r][c];
      if (!id.empty() && canPlace(id, (int)r, (int)c)) { PlantP p = addPlant(id, (int)r, (int)c, true); p->age = U::rand(3); }
      if (L == 46 && c < ROOF[r].size() && !ROOF[r][c].empty() && canPlace(ROOF[r][c], (int)r, (int)c)) addPlant(ROOF[r][c], (int)r, (int)c, true);
    }
  if (L == 26) { addPlant("pea", 2, 1, true); addPlant("pea", 3, 1, true); addPlant("frost", 2, 2, true); addPlant("pumpkin", 2, 0, true); }
  if (L == 36) { addPlant("cattail", 2, 1, true); addPlant("pumpkin", 3, 2, true); }
  for (size_t r = 0; r < lay.zs.size(); r++) for (auto& [id, x] : lay.zs[r]) spawnZombie(id, (int)r, x, 0);
  sun = 375;
  for (auto& sd : G::seeds) sd.cd = 0;
}
Str info() {
  using namespace G;
  if (!geo) return "-";
  char b[200];
  std::snprintf(b, sizeof b, "%s wave %d/%d round %d sun %d zombies %d plants %d%s%s", spec.title.c_str(), wave, totalWaves, round, sun, (int)zombies.size(), (int)plants.size(),
                lost.empty() ? "" : (" lost:" + lost).c_str(), result.empty() ? "" : " won");
  return b;
}
}  // namespace Test
}  // namespace GS
