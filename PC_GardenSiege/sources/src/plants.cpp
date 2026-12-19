// GARDEN SIEGE (native): all plants – stats and behaviour (js/plants.js). The drawing is in gfx.cpp.
#include "game.h"

namespace GS {
std::map<Str, PlantDef> PLANTS;
Strs PLANT_ORDER;
const PlantDef& P(const Str& id) { return PLANTS.at(id); }

static const float F = 7.5f, S = 30, V = 50;
static PlantDef& def(const Str& id, const Str& name, int cost, float recharge, float hp) {
  PlantDef& d = PLANTS[id];
  d.id = id; d.name = name; d.cost = cost; d.recharge = recharge; d.hp = hp;
  return d;
}

/* ---------- shared behaviour ---------- */
static const float PEA_RATE = 1.425f;
static void burst(Plant& p, float dt, const std::function<void()>& fire) {
  if (p.burstN > 0) {
    p.burstT -= dt;
    if (p.burstT <= 0) { fire(); p.burstN--; p.burstT = 0.16f; }
  }
}
struct ShooterOpt { float range = 2000; Str kind = "straight"; int n = 1; float rate = PEA_RATE; };
static void shooter(Plant& p, float dt, const std::function<void(Plant&)>& fire, ShooterOpt o = {}) {
  burst(p, dt, [&] { fire(p); });
  p.t -= dt;
  if (p.t > 0) return;
  if (G::anyAhead(p.row, p.x, o.range, o.kind)) {
    fire(p);
    p.anim = 0.25f;
    if (o.n > 1) { p.burstN = o.n - 1; p.burstT = 0.16f; }
    p.t = o.rate;
  } else p.t = 0.15f;
}
static std::function<void(Plant&)> firePea(const Str& kind) {
  return [kind](Plant& p) { float s = G::geo->scale; G::shoot(kind, p.x + 36 * s, p.y - 56 * s, p.row); };
}
static void lobber(Plant& p, float dt, const std::function<Str()>& kind, float rate) {
  if (p.anim > 0) p.anim -= dt;
  p.t -= dt;
  if (p.t > 0) return;
  bool boss = false;
  ZombieP z = G::lobTargetZ(p.row, p.x, boss);
  if (z || boss) { G::lob(kind(), p, z, boss); p.anim = 0.4f; p.t = rate; G::sfx("lob"); } else p.t = 0.2f;
}
static void spikes(Plant& p, float dt, float dmg) {
  p.t -= dt;
  if (p.anim > 0) p.anim -= dt;
  for (auto& zp : std::vector<ZombieP>(G::zombies)) {
    Zombie& z = *zp;
    if (z.row != p.row || z.dead || z.hypno || std::fabs(z.x - p.x) > 55) continue;
    if (z.def->vehicle && G::targetable(z, "ground")) {
      G::popVehicle(z);
      p.charges--;
      if (p.charges <= 0) { G::removePlant(p); return; }
    }
  }
  if (p.t > 0) return;
  p.t = 1;
  bool hit = false;
  for (auto& zp : std::vector<ZombieP>(G::zombies)) {
    Zombie& z = *zp;
    if (z.row == p.row && !z.hypno && std::fabs(z.x - p.x) < 55 && G::targetable(z, "ground")) { G::hurt(z, dmg, "spike"); hit = true; }
  }
  if (hit) p.anim = 0.3f;
}

void initPlants() {
  PLANTS.clear(); PLANT_ORDER.clear();
  /* ================= DAY ================= */
  {
    auto& d = def("pea", "Pea Popper", 100, F, 300); d.desc = "Shoots peas at zombies in its lane."; d.stats = "Damage: normal";
    d.update = [](Plant& p, float dt) { shooter(p, dt, firePea("pea")); };
  }
  {
    auto& d = def("sunbloom", "Sunbloom", 50, F, 300); d.sun = true; d.desc = "Makes extra sun. Plant plenty of them early on."; d.stats = "Sun production: normal";
    d.init = [](Plant& p) { p.t = U::rand(3, 12.5f); };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.glow > 0) p.glow -= dt;
      if (p.t <= 0) { p.t = 24; p.glow = 1; G::addSun(p.x, p.y - 50 * G::geo->scale, 25); }
    };
  }
  {
    auto& d = def("cherry", "Cherry Blast", 150, V, 300); d.instant = true; d.desc = "Blows up all zombies in a small area."; d.stats = "Damage: massive (3x3)";
    d.init = [](Plant& p) { p.t = 1.1f; };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.t <= 0) { G::blast(p.x, p.y, 155, 1.5f, 1800); G::boomFx(p.x, p.y - 30, 1.2f, BLRgba32(255, 90, 40)); G::say("Kaboom!"); G::removePlant(p); }
    };
  }
  { auto& d = def("nut", "Stone Nut", 50, S, 4000); d.defensive = true; d.desc = "A hard shell that keeps zombies busy."; d.stats = "Toughness: high"; }
  {
    auto& d = def("mine", "Spud Mine", 25, S, 300); d.ground = true; d.desc = "Explodes when a zombie steps on it. Needs some time to arm."; d.stats = "Damage: massive (one tile), arms in 15 s";
    d.init = [](Plant& p) { p.t = 15; p.armed = false; };
    d.update = [](Plant& p, float dt) {
      if (!p.armed) { p.t -= dt; if (p.t <= 0) { p.armed = true; p.rise = 0.4f; G::sfx("arm"); } return; }
      if (p.rise > 0) p.rise -= dt;
      for (auto& zp : G::zombies) {
        Zombie& z = *zp;
        if (z.row == p.row && G::targetable(z, "ground") && std::fabs(z.x - p.x) < 45) {
          G::blast(p.x, p.y, 75, 0, 1800);
          G::boomFx(p.x, p.y - 10, 0.8f, BLRgba32(200, 140, 60));
          G::floatText("SPUDOW!", p.x, p.y - 60, "#ffe070");
          G::removePlant(p);
          return;
        }
      }
    };
  }
  {
    auto& d = def("frost", "Frost Popper", 175, F, 300); d.desc = "Shoots frozen peas that slow zombies down."; d.stats = "Damage: normal, slows";
    d.update = [](Plant& p, float dt) { shooter(p, dt, firePea("snow")); };
  }
  {
    auto& d = def("snap", "Snapjaw", 150, F, 300); d.desc = "Swallows a zombie whole, but chews for a long time."; d.stats = "Damage: massive, very slow";
    d.init = [](Plant& p) { p.chew = 0; };
    d.update = [](Plant& p, float dt) {
      if (p.bite > 0) p.bite -= dt;
      if (p.chew > 0) { p.chew -= dt; return; }
      ZombieP z = G::firstInRange(p.row, p.x - 20, p.x + 150, "ground");
      if (!z) return;
      p.bite = 0.35f;
      if (z->def->noEat) { G::hurt(*z, 40, "eat"); p.chew = 1.2f; return; }
      G::swallow(*z);
      p.chew = 42;
      G::sfx("gulp");
    };
  }
  {
    auto& d = def("double", "Double Popper", 200, F, 300); d.desc = "Fires two peas at a time."; d.stats = "Damage: normal (x2)";
    d.update = [](Plant& p, float dt) { ShooterOpt o; o.n = 2; shooter(p, dt, firePea("pea"), o); };
  }

  /* ================= NIGHT ================= */
  {
    auto& d = def("puff", "Puffcap", 0, F, 300); d.mushroom = true; d.desc = "Free, short range spore shooter."; d.stats = "Range: 3 tiles. Sleeps during the day.";
    d.update = [](Plant& p, float dt) {
      ShooterOpt o; o.range = 330;
      shooter(p, dt, [](Plant& p) { float s = G::geo->scale; G::shoot("spore", p.x + 18 * s, p.y - 18 * s, p.row, 1, 330); }, o);
    };
  }
  {
    auto& d = def("dawn", "Dawncap", 25, F, 300); d.mushroom = true; d.sun = true; d.desc = "Makes small sun at first and normal sun once grown."; d.stats = "Grows after 2 minutes. Sleeps during the day.";
    d.init = [](Plant& p) { p.t = U::rand(3, 12.5f); p.grow = 120; };
    d.update = [](Plant& p, float dt) {
      if (p.grow > 0) p.grow -= dt;
      p.t -= dt;
      if (p.t <= 0) { p.t = 24; G::addSun(p.x, p.y - 30, p.grow > 0 ? 15 : 25); }
    };
  }
  {
    auto& d = def("fume", "Fumecap", 75, F, 300); d.mushroom = true; d.desc = "Shoots fumes that pass through screen doors and hit every zombie in range."; d.stats = "Range: 4 tiles, hits all in range";
    d.update = [](Plant& p, float dt) {
      if (p.anim > 0) p.anim -= dt;
      p.t -= dt;
      if (p.t > 0) return;
      if (G::anyAhead(p.row, p.x, 420, "fume")) { G::fume(p.row, p.x + 20, p.x + 430, 20); p.anim = 0.6f; p.t = 1.5f; G::sfx("lob"); }
      else p.t = 0.15f;
    };
  }
  {
    auto& d = def("muncher", "Grave Muncher", 75, F, 300); d.onGrave = true; d.desc = "Plant it on a grave to eat the grave."; d.stats = "Only on graves";
    d.init = [](Plant& p) { p.t = 4.5f; };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (U::random() < dt * 6) G::sfx("chomp");
      if (p.t <= 0) { G::removeGrave(p.row, p.col); G::removePlant(p); if (U::chance(0.4f)) G::addCoin(p.x, p.y - 40, "silver"); }
    };
  }
  {
    auto& d = def("swirl", "Swirlcap", 75, S, 300); d.mushroom = true; d.desc = "A zombie that eats it turns around and fights for you."; d.stats = "Single use";
    d.onBite = [](Plant& p, Zombie& z) { if (p.asleep || z.def->noHypno) return false; z.hypno = true; z.state = "walk"; G::sfx("magnet"); G::removePlant(p); return true; };
  }
  {
    auto& d = def("shy", "Shycap", 25, F, 300); d.mushroom = true; d.desc = "Long range shooter that hides when zombies come close."; d.stats = "Range: whole lane";
    d.update = [](Plant& p, float dt) {
      bool near = false;
      for (auto& zp : G::zombies) { Zombie& z = *zp; if (!z.dead && !z.hypno && std::abs(z.row - p.row) <= 1 && std::fabs(z.x - p.x) < 150 && G::targetable(z, "ground")) { near = true; break; } }
      p.hide = U::clamp(p.hide + (near ? dt : -dt) * 4, 0, 1);
      if (near) return;
      shooter(p, dt, [](Plant& p) { G::shoot("spore", p.x + 12, p.y - 60 * G::geo->scale, p.row); });
    };
  }
  {
    auto& d = def("icecap", "Frostcap", 75, V, 300); d.mushroom = true; d.instant = true; d.desc = "Freezes every zombie on the screen for a moment."; d.stats = "Freezes all, then slows";
    d.init = [](Plant& p) { p.t = 1; };
    d.update = [](Plant& p, float dt) { p.t -= dt; if (p.t <= 0) { G::freezeAll(); G::removePlant(p); } };
  }
  {
    auto& d = def("doom", "Doomcap", 125, V, 300); d.mushroom = true; d.instant = true; d.desc = "Destroys everything in a huge area and leaves a crater."; d.stats = "Damage: massive, huge radius";
    d.init = [](Plant& p) { p.t = 1; };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.t <= 0) {
        G::blast(p.x, p.y, 265, 2.6f, 1800);
        G::addCrater(p.row, p.col);
        G::boomFx(p.x, p.y - 40, 3, BLRgba32(120, 60, 160), true);
        G::sfx("doom"); G::shakeIt(18); G::flash(BLRgba32(255, 255, 255), 0.9f);
        G::removePlant(p);
      }
    };
  }

  /* ================= POOL ================= */
  { auto& d = def("lily", "Lily Raft", 25, F, 300); d.aquatic = true; d.layer = Layer::Base; d.desc = "Lets you put other plants on the water."; d.stats = "Aquatic base"; }
  {
    auto& d = def("squash", "Squasher", 50, S, 300); d.desc = "Jumps on the first zombie that comes near and flattens it."; d.stats = "Damage: massive (one tile)"; d.hasOffset = true;
    d.update = [](Plant& p, float dt) {
      if (p.state.empty()) {
        ZombieP z = G::firstInRange(p.row, p.x - 90, p.x + 115, "ground");
        if (z) { p.state = "aim"; p.t = 0.45f; p.tx = z->x; p.target = z; G::say("Hmm!", 0.3f); }
        return;
      }
      p.t -= dt;
      if (p.target && !p.target->dead) p.tx = p.target->x;
      if (p.state == "aim" && p.t <= 0) { p.state = "jump"; p.t = 0.45f; p.x0 = p.x; }
      else if (p.state == "jump") {
        float k = 1 - p.t / 0.45f;
        p.dx = (p.tx - p.x0) * k; p.dy = -std::sin(k * U::PI) * 90;
        if (p.t <= 0) { p.state = "land"; p.t = 0.5f; G::blast(p.tx, p.y, 55, 0, 1800, "squash"); G::sfx("squash"); G::shakeIt(6); p.dy = 0; }
      } else if (p.state == "land" && p.t <= 0) G::removePlant(p);
    };
  }
  {
    auto& d = def("trio", "Trio Popper", 325, F, 300); d.desc = "Shoots peas in three lanes at once."; d.stats = "Damage: normal (3 lanes)";
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.t > 0) return;
      std::vector<int> rows;
      for (int r : {p.row - 1, p.row, p.row + 1}) if (G::rowOk(r)) rows.push_back(r);
      bool any = false;
      for (int r : rows) any |= G::anyAhead(r, p.x, 2000, "straight");
      if (any) {
        float s = G::geo->scale, x = p.x + 30 * s, y = p.y - 56 * s;
        for (int r : rows) G::shoot("pea", x, y + (r - p.row) * 22, r, 1, 3000, std::nullopt, nullptr, true);
        p.anim = 0.25f; p.t = PEA_RATE;
      } else p.t = 0.15f;
    };
  }
  {
    auto& d = def("kelp", "Kelp Snare", 25, S, 300); d.aquatic = true; d.waterOnly = true; d.desc = "Drags the first zombie that swims by under water."; d.stats = "Aquatic, single use";
    d.update = [](Plant& p, float dt) {
      if (p.grab) { p.t -= dt; if (p.t <= 0) G::removePlant(p); return; }
      ZombieP z = G::firstInRange(p.row, p.x - 50, p.x + 70, "kelp");
      if (z) { G::drown(*z); p.grab = z; p.t = 1.2f; G::sfx("splash"); }
    };
  }
  {
    auto& d = def("pepper", "Fire Pepper", 125, V, 300); d.instant = true; d.desc = "Burns every zombie in its lane."; d.stats = "Damage: massive (whole lane)";
    d.init = [](Plant& p) { p.t = 1; };
    d.update = [](Plant& p, float dt) { p.t -= dt; if (p.t <= 0) { G::burnRow(p.row); G::removePlant(p); } };
  }
  {
    auto& d = def("spike", "Spikegrass", 100, F, 300); d.ground = true; d.spiky = 1; d.desc = "Hurts zombies that walk over it and pops vehicles. Cannot be eaten."; d.stats = "Damage: normal, all zombies on it";
    d.init = [](Plant& p) { p.t = 0; p.charges = 1; };
    d.update = [](Plant& p, float dt) { spikes(p, dt, 20); };
  }
  { auto& d = def("torch", "Torchstump", 175, F, 300); d.torch = true; d.desc = "Peas that pass through it turn into fireballs."; d.stats = "Doubles pea damage"; }
  { auto& d = def("tall", "Tower Nut", 125, S, 8000); d.defensive = true; d.tall = true; d.desc = "A very tall nut that zombies cannot jump over."; d.stats = "Toughness: very high, blocks jumpers"; }

  /* ================= FOG ================= */
  {
    auto& d = def("sea", "Seacap", 0, S, 300); d.mushroom = true; d.aquatic = true; d.waterOnly = true; d.desc = "A short range spore shooter that floats on water."; d.stats = "Range: 3 tiles, aquatic";
    d.update = [](Plant& p, float dt) { ShooterOpt o; o.range = 330; shooter(p, dt, [](Plant& p) { G::shoot("spore", p.x + 18, p.y - 16, p.row, 1, 330); }, o); };
  }
  { auto& d = def("lantern", "Lantern Bloom", 25, S, 300); d.desc = "Lights up the fog around it."; d.stats = "Clears fog in a large radius"; }
  {
    auto& d = def("cactus", "Needle Cactus", 125, F, 300); d.desc = "Shoots needles that pop balloons and hit ground zombies."; d.stats = "Damage: normal, hits balloons";
    d.update = [](Plant& p, float dt) { ShooterOpt o; o.kind = "spike"; shooter(p, dt, [](Plant& p) { G::shoot("needle", p.x + 30, p.y - 64 * G::geo->scale, p.row); }, o); };
  }
  {
    auto& d = def("blover", "Gust Clover", 100, F, 300); d.instant = true; d.desc = "Blows away all balloon zombies and clears the fog for a while."; d.stats = "Instant";
    d.init = [](Plant& p) { p.t = 1.4f; p.blown = false; };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (!p.blown && p.t < 1.0f) { p.blown = true; G::blowAway(); }
      if (p.t <= 0) G::removePlant(p);
    };
  }
  {
    auto& d = def("split", "Twin Popper", 125, F, 300); d.desc = "Shoots forward and twice backward."; d.stats = "Damage: normal, both directions";
    d.update = [](Plant& p, float dt) {
      float s = G::geo->scale;
      burst(p, dt, [&] { G::shoot("pea", p.x - 36, p.y - 56 * s, p.row, -1); });
      p.t -= dt; p.t2 -= dt;
      if (p.t <= 0) {
        if (G::anyAhead(p.row, p.x, 2000, "straight")) { firePea("pea")(p); p.anim = 0.25f; p.t = PEA_RATE; } else p.t = 0.15f;
      }
      if (p.t2 <= 0) {
        if (G::anyBehind(p.row, p.x)) { G::shoot("pea", p.x - 36, p.y - 56 * s, p.row, -1); p.burstN = 1; p.burstT = 0.16f; p.t2 = PEA_RATE; } else p.t2 = 0.15f;
      }
    };
  }
  {
    auto& d = def("star", "Star Fruit", 125, F, 300); d.desc = "Shoots stars in five directions."; d.stats = "Damage: normal (5 directions)";
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.t > 0) return;
      if (G::starSees(p)) {
        float y = p.y - 44 * G::geo->scale;
        const float dirs[5][2] = {{-1, 0}, {0, -1}, {0, 1}, {0.866f, -0.5f}, {0.866f, 0.5f}};
        for (auto& v : dirs) G::shoot("star", p.x, y, p.row, 1, 3000, std::make_pair(v[0] * 400, v[1] * 400));
        p.anim = 0.25f; p.t = PEA_RATE;
      } else p.t = 0.15f;
    };
  }
  { auto& d = def("pumpkin", "Gourd Shell", 125, S, 4000); d.layer = Layer::Shell; d.defensive = true; d.desc = "Protects the plant inside it."; d.stats = "Toughness: high, can hold another plant"; }
  {
    auto& d = def("magnet", "Magnetcap", 100, F, 300); d.mushroom = true; d.desc = "Pulls metal objects like buckets, helmets and doors off zombies."; d.stats = "Recharge after use: 15 s";
    d.update = [](Plant& p, float dt) {
      if (p.t > 0) { p.t -= dt; if (p.t <= 0) p.item.clear(); return; }
      Str it = G::magnetPull(p);
      if (!it.empty()) { p.item = it; p.t = 15; G::sfx("magnet"); }
    };
  }

  /* ================= ROOF ================= */
  {
    auto& d = def("cabbage", "Cabbage Catapult", 100, F, 300); d.lobber = true; d.desc = "Lobs cabbages over obstacles."; d.stats = "Damage: double";
    d.update = [](Plant& p, float dt) { lobber(p, dt, [] { return Str("cabbage"); }, 3); };
  }
  { auto& d = def("pot", "Clay Pot", 25, F, 300); d.layer = Layer::Base; d.desc = "Lets you plant on the roof."; d.stats = "Roof base"; }
  {
    auto& d = def("corn", "Corn Catapult", 100, F, 300); d.lobber = true; d.desc = "Lobs kernels and sometimes butter that holds zombies in place."; d.stats = "Damage: light, butter stuns";
    d.update = [](Plant& p, float dt) { lobber(p, dt, [] { return Str(U::chance(0.25f) ? "butter" : "kernel"); }, 3); };
  }
  {
    auto& d = def("coffee", "Wake Bean", 75, F, 300); d.layer = Layer::Extra; d.desc = "Wakes up a sleeping mushroom. Plant it on the mushroom."; d.stats = "Single use";
    d.init = [](Plant& p) { p.t = 1.1f; };
    d.update = [](Plant& p, float dt) {
      p.t -= dt;
      if (p.t <= 0) { PlantP m = G::cells[p.row][p.col].main; if (m) { m->asleep = false; m->coffee = true; } G::sfx("menuOk"); G::removePlant(p); }
    };
  }
  {
    auto& d = def("garlic", "Garlic Clove", 50, F, 400); d.desc = "Zombies that bite it walk into another lane."; d.stats = "Diverts zombies";
    d.onBite = [](Plant&, Zombie& z) { if (z.def->noDivert) return false; if (!(z.garlicT > 0)) z.garlicT = 0.6f; return false; };
  }
  {
    auto& d = def("umbrella", "Shield Leaf", 100, F, 300); d.umbrella = true; d.desc = "Protects nearby plants from bungee zombies and basketballs."; d.stats = "Protects 3x3 tiles";
    d.update = [](Plant& p, float dt) { if (p.anim > 0) p.anim -= dt; };
  }
  {
    auto& d = def("marigold", "Coin Flower", 50, S, 300); d.desc = "Drops silver and gold coins."; d.stats = "Makes money";
    d.init = [](Plant& p) { p.t = U::rand(10, 20); };
    d.update = [](Plant& p, float dt) { p.t -= dt; if (p.t <= 0) { p.t = 24; G::addCoin(p.x, p.y - 50, U::chance(0.2f) ? "gold" : "silver"); } };
  }
  {
    auto& d = def("melon", "Melon Catapult", 300, F, 300); d.lobber = true; d.desc = "Lobs heavy melons that also hurt zombies nearby."; d.stats = "Damage: heavy, splash";
    d.update = [](Plant& p, float dt) { lobber(p, dt, [] { return Str("melon"); }, 3); };
  }

  /* ================= UPGRADES ================= */
  {
    auto& d = def("twinsun", "Twin Sunbloom", 150, V, 300); d.upgradeOf = "sunbloom"; d.sun = true; d.price = 3000;
    d.desc = "Makes twice as much sun. Plant it on a Sunbloom."; d.stats = "Sun production: double";
    d.init = [](Plant& p) { p.t = U::rand(3, 10); };
    d.update = [](Plant& p, float dt) {
      p.t -= dt; if (p.glow > 0) p.glow -= dt;
      if (p.t <= 0) { p.t = 24; p.glow = 1; G::addSun(p.x - 15, p.y - 60, 25); G::addSun(p.x + 15, p.y - 60, 25); }
    };
  }
  {
    auto& d = def("gatling", "Quad Popper", 250, V, 300); d.upgradeOf = "double"; d.price = 5000; d.desc = "Fires four peas at a time. Plant it on a Double Popper."; d.stats = "Damage: normal (x4)";
    d.update = [](Plant& p, float dt) { ShooterOpt o; o.n = 4; shooter(p, dt, firePea("pea"), o); };
  }
  {
    auto& d = def("gloom", "Gloomcap", 150, V, 300); d.mushroom = true; d.upgradeOf = "fume"; d.price = 7500; d.desc = "Releases fumes in all directions. Plant it on a Fumecap."; d.stats = "Hits everything around it";
    d.update = [](Plant& p, float dt) {
      if (p.anim > 0) p.anim -= dt;
      p.t -= dt;
      if (p.t > 0) return;
      bool any = false;
      for (auto& z : G::zombies) if (G::inGloom(p, *z)) { any = true; break; }
      if (any) { p.anim = 0.8f; p.t = 2; p.puffs = 4; p.pt = 0; } else p.t = 0.2f;
    };
    d.tick = [](Plant& p, float dt) {
      if (!(p.puffs > 0)) return;
      p.pt -= dt;
      if (p.pt <= 0) { p.pt = 0.2f; p.puffs--; for (auto& z : std::vector<ZombieP>(G::zombies)) if (G::inGloom(p, *z)) G::hurt(*z, 20, "fume"); }
    };
  }
  {
    auto& d = def("cattail", "Reed Cat", 225, V, 300); d.upgradeOf = "lily"; d.aquatic = true; d.price = 10000;
    d.desc = "Shoots homing spikes at any zombie and pops balloons. Plant it on a Lily Raft."; d.stats = "Damage: normal (x2), any lane";
    d.update = [](Plant& p, float dt) {
      burst(p, dt, [&] { bool boss = false; ZombieP z = G::anyTarget(true, boss); if (z || boss) G::shoot("homing", p.x + 10, p.y - 56, p.row, 1, 3000, std::nullopt, z, false, boss); });
      p.t -= dt;
      if (p.t > 0) return;
      bool boss = false;
      ZombieP z = G::anyTarget(true, boss);
      if (z || boss) { G::shoot("homing", p.x + 10, p.y - 56, p.row, 1, 3000, std::nullopt, z, false, boss); p.burstN = 1; p.burstT = 0.2f; p.t = PEA_RATE; p.anim = 0.25f; } else p.t = 0.2f;
    };
  }
  {
    auto& d = def("wmelon", "Frost Melon", 200, V, 300); d.lobber = true; d.upgradeOf = "melon"; d.price = 10000;
    d.desc = "Lobs frozen melons that slow down every zombie they splash. Plant it on a Melon Catapult."; d.stats = "Damage: heavy, splash, slows";
    d.update = [](Plant& p, float dt) { lobber(p, dt, [] { return Str("wmelon"); }, 3); };
  }
  {
    auto& d = def("goldmag", "Gold Magnet", 50, V, 300); d.upgradeOf = "magnet"; d.price = 3000; d.desc = "Collects coins for you. Plant it on a Magnetcap."; d.stats = "Collects coins";
    d.init = [](Plant& p) { p.gold = true; p.t = 2; };
    d.update = [](Plant& p, float dt) { p.t -= dt; if (p.t <= 0) { p.t = 2.5f; G::magnetCoin(); } };
  }
  {
    auto& d = def("spikerock", "Spike Rock", 125, V, 300); d.ground = true; d.upgradeOf = "spike"; d.spiky = 2; d.price = 7500;
    d.desc = "Stronger spikes that survive several vehicles. Plant it on Spikegrass."; d.stats = "Damage: double, pops 9 vehicles";
    d.init = [](Plant& p) { p.t = 0; p.charges = 9; };
    d.update = [](Plant& p, float dt) { spikes(p, dt, 40); };
  }
  {
    auto& d = def("cob", "Corn Cannon", 500, V, 300); d.upgradeOf = "corn"; d.wide = 2; d.price = 20000;
    d.desc = "Fire it anywhere: click the cannon, then the target. Plant it on two Corn Catapults side by side."; d.stats = "Damage: massive (3x3), reloads in 35 s";
    d.init = [](Plant& p) { p.t = 35; p.ready = false; };
    d.update = [](Plant& p, float dt) { if (!p.ready) { p.t -= dt; if (p.t <= 0) { p.ready = true; G::sfx("arm"); } } };
  }
  /* ---------- hidden plants: bowling nuts ---------- */
  { auto& d = def("bnut", "Blast Nut", 0, F, 4000); d.hidden = true; d.desc = "Explodes on contact."; }
  { auto& d = def("gnut", "Giant Nut", 0, F, 4000); d.hidden = true; d.desc = "Rolls over everything."; }

  // the order of definition (plants.js), which the almanac and the seed chooser use
  static const char* ORDER[] = {"pea", "sunbloom", "cherry", "nut", "mine", "frost", "snap", "double", "puff", "dawn", "fume", "muncher", "swirl", "shy", "icecap", "doom",
                                "lily", "squash", "trio", "kelp", "pepper", "spike", "torch", "tall", "sea", "lantern", "cactus", "blover", "split", "star", "pumpkin", "magnet",
                                "cabbage", "pot", "corn", "coffee", "garlic", "umbrella", "marigold", "melon", "twinsun", "gatling", "gloom", "cattail", "wmelon", "goldmag", "spikerock", "cob"};
  for (const char* id : ORDER) PLANT_ORDER.push_back(id);
}
}  // namespace GS
