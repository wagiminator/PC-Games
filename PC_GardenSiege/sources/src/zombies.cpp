// GARDEN SIEGE (native): all zombies – stats and special behaviour – and the final boss Dr. Zed (js/zombies.js).
// The drawing is in gfx.cpp.
#include "game.h"

namespace GS {
std::map<Str, ZombieDef> ZOMBIES;
Strs ZOMBIE_ORDER;
const ZombieDef& Z(const Str& id) { return ZOMBIES.at(id); }
static const float SPEED = 16.5f;  // px per second for a normal zombie

static ZombieDef& def(const Str& id, const Str& name, const Str& desc, const Str& tough, float hp = 270, float speed = 1) {
  ZombieDef& d = ZOMBIES[id];
  d.id = id; d.name = name; d.desc = desc; d.tough = tough; d.hp = hp; d.speed = speed * SPEED;
  ZOMBIE_ORDER.push_back(id);
  return d;
}

/* ---------- special behaviour ---------- */
static void startJump(Zombie& z, float T, float dist, float h) {
  z.jump = Zombie::Jump{0, T, z.x, z.x + dist * (z.dir != 0 ? z.dir : -1), h};
  z.airborne = true; z.state = "walk"; z.eatPlant = nullptr; z.eatZombie = nullptr;
}
static bool jumpStep(Zombie& z, float dt, const std::function<void()>& done) {
  auto& j = *z.jump;
  j.t += dt;
  float k = std::min(1.f, j.t / j.T);
  z.x = U::lerp(j.x0, j.x1, k);
  z.hop = std::sin(k * U::PI) * j.h;
  z.walk += dt * 10;
  if (k >= 1) { z.jump.reset(); z.airborne = false; z.hop = 0; done(); }
  return true;
}
static void vehicleCrush(Zombie& z, float dt) {
  z.x -= z.speed * dt;
  z.moving = true;
  for (auto& p : G::plantsInRow(z.row)) {
    if (p->def->spiky) continue;
    if (std::fabs(p->x - (z.x - 55)) < 40) G::crushPlant(*p);
  }
}
static bool giantStep(Zombie& z, float dt) {
  if (z.throwing > 0) {
    z.throwing -= dt;
    if (z.throwing <= 0) G::throwImp(z);
    return true;
  }
  if (!z.thrown && !z.hypno && z.hp < z.maxHp / 2 && z.x > G::geo->x0 + 4 * G::geo->cw) { z.throwing = 0.9f; return true; }
  if (z.smash) {
    z.smash->t += dt;
    if (z.smash->t >= 0.9f && !z.smash->done) {
      z.smash->done = true;
      G::crushCell(z.smash->p->row, z.smash->p->col);
      G::sfx("stomp"); G::shakeIt(8);
    }
    if (z.smash->t >= 1.5f) z.smash.reset();
    return true;
  }
  return false;
}
static bool bungeeStep(Zombie& z, float dt) {
  if (z.phase.empty()) {
    z.phase = "warn"; z.t = 2.2f;
    auto [row, col] = G::bungeeTarget(z);
    z.row = row; z.col = col; z.x = G::colX(col); z.y = G::rowY(row);
    z.drop = 800;
  }
  z.t -= dt;
  if (z.phase == "warn") { if (z.t <= 0) { z.phase = "fall"; z.t = 0.5f; G::sfx("fall"); } return true; }
  if (z.phase == "fall") {
    z.drop = std::max(0.f, (z.t / 0.5f) * 800);
    if (z.t <= 0) {
      z.drop = 0;
      if (G::umbrellaCovers(z.row, z.col)) { G::umbrellaBlock(z.row, z.col); z.phase = "rise"; z.t = 0.8f; G::sfx("bonk"); return true; }
      if (!z.deliver.empty()) { G::spawnZombie(z.deliver, z.row, z.x + 10, z.wave); z.phase = "rise"; z.t = 1; return true; }
      z.phase = "grab"; z.t = 2.6f;
    }
    return true;
  }
  if (z.phase == "grab") {
    if (z.t <= 0) {
      PlantP p = G::topPlant(z.row, z.col);
      if (p) { z.carry = p->def; G::removePlant(*p, true); }
      z.phase = "rise"; z.t = 1;
    }
    return true;
  }
  if (z.phase == "rise") {
    z.drop = (1 - z.t) * 900;
    if (z.t <= 0) z.escaped = true;
    return true;
  }
  return true;
}

void initZombies() {
  ZOMBIES.clear(); ZOMBIE_ORDER.clear();
  { auto& d = def("walker", "Walker", "A regular zombie. Slow, hungry and not very bright.", "Low"); d.swim = true; }
  { auto& d = def("flag", "Flag Bearer", "Marks the arrival of a big wave of zombies.", "Low", 270, 1.15f); d.swim = true; }
  { auto& d = def("cone", "Cone Walker", "Wears a traffic cone that takes some extra hits.", "Medium"); d.armor = Armor{"cone", 370, 370}; d.swim = true; }
  {
    auto& d = def("pole", "Pole Jumper", "Runs fast and vaults over the first plant in its way. Tall plants stop it.", "Medium", 430, 2.1f);
    d.update = [](Zombie& z, float dt) {
      if (z.jump) return jumpStep(z, dt, [&z] { z.jumped = true; z.speed = SPEED * z.mul; });
      return false;
    };
    d.onPlant = [](Zombie& z, Plant& p) {
      if (z.jumped) return false;
      if (p.def->tall) { z.jumped = true; z.speed = SPEED * z.mul; G::sfx("bonk"); return false; }
      startJump(z, 0.9f, 150, 90); G::sfx("lob");
      return true;
    };
  }
  { auto& d = def("bucket", "Pail Walker", "A metal pail makes it very tough.", "High"); d.armor = Armor{"bucket", 1100, 1100}; d.swim = true; }
  {
    auto& d = def("paper", "Paper Reader", "Gets angry and fast when its newspaper is destroyed.", "Low", 270, 0.9f); d.armor = Armor{"paper", 150, 150};
    d.update = [](Zombie& z, float) { if (!z.armor && !z.rage) { z.rage = true; z.pause = 1; z.speed = SPEED * 2.3f * z.mul; z.eatMul = 2; } return false; };
  }
  { auto& d = def("door", "Door Shield", "Carries a screen door that blocks straight shots. Lobbed and fume attacks go past it.", "High"); d.shield = Armor{"door", 1100, 1100}; }
  { auto& d = def("football", "Linebacker", "Fast, and its helmet takes a lot of punishment.", "Very high", 270, 1.8f); d.armor = Armor{"helmet", 1400, 1400}; }
  {
    auto& d = def("dancer", "Disco Dancer", "Calls up backup dancers around it.", "Medium", 500); d.noSwim = true;
    d.update = [](Zombie& z, float dt) {
      if (z.pause > 0) return false;
      z.callT -= dt;
      if (z.x < G::geo->x1 - 40 && z.callT <= 0) { z.callT = 8; if (G::summonDancers(z)) { z.pause = 1.2f; G::sfx("jack"); } }
      return false;
    };
  }
  { auto& d = def("backup", "Backup Dancer", "Dances along with the Disco Dancer.", "Low"); d.noSwim = true; }
  { auto& d = def("floatie", "Floatie", "A walker with a rubber ring. Appears in the pool.", "Low"); d.water = true; }
  {
    auto& d = def("snorkel", "Snorkeler", "Swims under water where most plants cannot hit it.", "Low"); d.water = true;
    d.update = [](Zombie& z, float) { z.submerged = z.state != "eat" && G::isWater(z.row); return false; };
  }
  {
    auto& d = def("zamboni", "Ice Resurfacer", "Crushes plants and leaves an ice trail. Spikes pop its tires.", "High", 1350, 0.9f);
    d.vehicle = true; d.noEat = true; d.noHypno = true; d.noSwim = true;
    d.update = [](Zombie& z, float dt) { vehicleCrush(z, dt); G::setIce(z.row, z.x - 40); return true; };
  }
  {
    auto& d = def("bobsled", "Bobsled Crew", "Four zombies on a sled. They need an ice trail to ride on.", "Medium", 4 * 270, 2.4f);
    d.armor = Armor{"sled", 300, 300}; d.noEat = true; d.noSwim = true; d.noHypno = true;
    d.update = [](Zombie& z, float dt) {
      z.x -= z.speed * dt;
      if (!z.armor || z.x < G::iceX(z.row) + 30) G::splitSled(z);
      return true;
    };
  }
  { auto& d = def("sledder", "Sledder", "", "Low"); d.hidden = true; d.noSwim = true; ZOMBIE_ORDER.pop_back(); }
  {
    auto& d = def("dolphin", "Dolphin Rider", "Rides a dolphin and jumps over the first plant in the water.", "Medium", 500, 1); d.water = true;
    d.init = [](Zombie& z) { z.dolphin = true; z.speed = SPEED * 2.3f * z.mul; };
    d.update = [](Zombie& z, float dt) { if (z.jump) return jumpStep(z, dt, [&z] { z.dolphin = false; z.speed = SPEED * z.mul; }); return false; };
    d.onPlant = [](Zombie& z, Plant& p) {
      if (!z.dolphin) return false;
      if (p.def->tall) { z.dolphin = false; z.speed = SPEED * z.mul; return false; }
      startJump(z, 0.8f, 140, 70); G::sfx("splash");
      return true;
    };
  }
  {
    auto& d = def("jack", "Jack-in-the-Box", "Its music box explodes after a while and takes plants with it.", "Medium", 500, 1.6f); d.noSwim = true;
    d.init = [](Zombie& z) { z.box = true; z.jackT = U::rand(4, 16); };
    d.update = [](Zombie& z, float dt) {
      if (!z.box || z.x > G::geo->x1) return false;
      z.jackT -= dt;
      if (U::random() < dt * 0.6f) G::sfx("jack");
      if (z.jackT <= 0) { G::jackBoom(z); return true; }
      return false;
    };
  }
  {
    auto& d = def("balloon", "Balloon Floater", "Floats over your plants. Pop the balloon with needles or blow it away.", "Low"); d.armor = Armor{"balloon", 20, 20};
    d.init = [](Zombie& z) { z.flying = true; };
    d.update = [](Zombie& z, float dt) {
      if (z.flying && !z.armor) { z.flying = false; z.fall = 0.6f; }
      if (z.fall > 0) { z.fall -= dt; z.lift = std::max(0.f, z.fall) * 100; }
      else if (z.flying) z.lift = 60 + std::sin(z.age * 2) * 6;
      else z.lift = 0;
      return false;
    };
  }
  {
    auto& d = def("miner", "Miner", "Digs under your plants and attacks them from behind.", "Medium"); d.armor = Armor{"minerhat", 100, 100}; d.noSwim = true;
    d.init = [](Zombie& z) { z.pick = true; z.underground = true; z.speed = SPEED * 3 * z.mul; };
    d.update = [](Zombie& z, float dt) {
      if (z.emerge > 0) { z.emerge -= dt; if (z.emerge <= 0) z.underground = false; return true; }
      if (z.underground) {
        if (!z.pick) { z.emerge = 0.8f; z.speed = SPEED * z.mul; G::sfx("shovel"); return true; }
        z.x -= z.speed * dt;
        if (U::random() < dt * 8) G::dirt(z.x, z.y);
        if (z.x < G::geo->x0 + 30) { z.emerge = 1; z.dir = 1; z.speed = SPEED * z.mul; G::sfx("shovel"); }
        return true;
      }
      if (z.dir > 0 && z.x > W + 60) z.escaped = true;
      return false;
    };
  }
  {
    auto& d = def("pogo", "Pogo Hopper", "Hops over every plant. Tall plants and magnets stop it.", "Medium", 500, 1.4f); d.noSwim = true;
    d.init = [](Zombie& z) { z.pogo = true; };
    d.update = [](Zombie& z, float dt) {
      if (z.jump) return jumpStep(z, dt, [] {});
      z.hop = z.pogo ? std::fabs(std::sin(z.age * 6)) * 30 : 0;
      if (!z.pogo && z.speed > SPEED * z.mul) z.speed = SPEED * z.mul;
      return false;
    };
    d.onPlant = [](Zombie& z, Plant& p) {
      if (!z.pogo) return false;
      if (p.def->tall) { z.pogo = false; z.hop = 0; G::sfx("bonk"); return false; }
      startJump(z, 0.6f, 110, 100);
      return true;
    };
  }
  {
    auto& d = def("yeti", "Yeti", "A rare sight. It runs away if you do not defeat it quickly, and drops diamonds.", "High", 1350, 0.8f); d.noSwim = true;
    d.update = [](Zombie& z, float) { if (z.age > 35 && z.dir < 0 && !z.hypno) z.dir = 1; if (z.dir > 0 && z.x > W + 60) z.escaped = true; return false; };
  }
  {
    auto& d = def("bungee", "Bungee Dropper", "Drops from the sky and steals a plant. Shield Leaves stop it.", "Medium", 450); d.noHypno = true; d.noEat = true;
    d.update = [](Zombie& z, float dt) { return bungeeStep(z, dt); };
    d.targetable = [](const Zombie& z) { return z.phase == "grab"; };
  }
  {
    auto& d = def("ladder", "Ladder Carrier", "Puts a ladder on your defensive plants so others can climb over them.", "Medium", 500, 1.5f); d.shield = Armor{"ladder", 500, 500}; d.noSwim = true;
    d.update = [](Zombie& z, float dt) {
      if (z.placing > 0) { z.placing -= dt; if (z.placing <= 0) { z.placeOn->ladder = true; z.shield.reset(); z.speed = SPEED * z.mul; G::sfx("metal"); } return true; }
      if (!z.shield && z.speed > SPEED * z.mul) z.speed = SPEED * z.mul;
      return false;
    };
    d.onPlant = [](Zombie& z, Plant& p) {
      if (!z.shield || !p.def->defensive || p.ladder) return false;
      z.placing = 0.8f;
      for (auto& q : G::plants) if (q.get() == &p) z.placeOn = q;
      return true;
    };
  }
  {
    auto& d = def("catapult", "Basket Catapult", "Lobs basketballs at your plants from a distance. Spikes pop it.", "Medium", 850, 0.8f);
    d.vehicle = true; d.noEat = true; d.noHypno = true; d.noSwim = true;
    d.init = [](Zombie& z) { z.balls = 20; z.throwT = 2; };
    d.update = [](Zombie& z, float dt) {
      float stopX = G::colX(7) + 30;
      if (z.balls > 0 && z.x <= stopX) {
        z.throwT -= dt;
        if (z.anim > 0) z.anim -= dt;
        if (z.throwT <= 0) { z.throwT = 3; if (G::basketball(z)) { z.balls--; z.anim = 0.5f; } }
        return true;
      }
      vehicleCrush(z, dt);
      return true;
    };
  }
  {
    auto& d = def("giant", "Gargantuar", "Huge and very tough. Smashes plants flat and throws an imp when hurt.", "Extreme", 3000, 0.75f); d.noEat = true; d.noSwim = true; d.scale = 1.45f;
    d.update = [](Zombie& z, float dt) { return giantStep(z, dt); };
    d.onPlant = [](Zombie& z, Plant& p) {
      z.smash = Zombie::Smash{};
      for (auto& q : G::plants) if (q.get() == &p) z.smash->p = q;
      return true;
    };
  }
  {
    auto& d = def("redeye", "Red-Eye Gargantuar", "An even bigger and angrier Gargantuar.", "Extreme", 6000, 0.75f); d.noEat = true; d.noSwim = true; d.scale = 1.5f;
    d.update = ZOMBIES["giant"].update;
    d.onPlant = ZOMBIES["giant"].onPlant;
  }
  { auto& d = def("imp", "Imp", "Small and quick. Gets thrown into your garden by Gargantuars.", "Low", 270, 1.3f); d.scale = 0.7f; d.noSwim = true; }
  {
    auto& d = def("peahead", "Pea Head", "A zombie with a Pea Popper for a head. It shoots at your plants.", "Low"); d.noSwim = true;
    d.update = [](Zombie& z, float dt) {
      z.shootT -= dt;
      if (z.shootT <= 0 && !z.hypno && z.x < G::geo->x1) { z.shootT = 1.425f; if (G::plantAhead(z)) G::shoot("zpea", z.x - 50, z.y - 118, z.row, -1); }
      return false;
    };
  }
  { auto& d = def("nuthead", "Nut Head", "A zombie with a Stone Nut for a head. Very hard to stop.", "High", 270, 0.85f); d.armor = Armor{"nut", 1100, 1100}; d.noSwim = true; }
  { auto& d = def("zed", "Dr. Zed", "The mad scientist behind it all, inside his giant robot.", "Extreme", 40000); d.boss = true; d.noEat = true; d.noHypno = true; }
}

/* ---------- the boss: Dr. Zed and his robot ---------- */
namespace BossAI {
Boss create(float hp) { Boss b; b.hp = b.maxHp = hp; return b; }
static void endAct(Boss& b) { b.state = "idle"; b.act = U::rand(4, 7) * (0.6f + 0.4f * b.hp / b.maxHp); }
void update(Boss& b, float dt) {
  b.t += dt;
  if (b.hit > 0) b.hit -= dt;
  if (b.dead) {
    b.deadT += dt;
    if (U::random() < dt * 8) G::boomFx(U::rand(1000, 1260), U::rand(150, 600), 0.8f, BLRgba32(255, 140, 60));
    if (b.deadT > 3 && !b.done) { b.done = true; G::bossDefeated(); }
    return;
  }
  if (b.state == "intro") {
    b.st -= dt; b.rise = std::min(1.f, 1 - b.st / 3);
    if (b.st <= 0) { b.state = "idle"; b.rise = 1; G::say("Prepare to meet your doom!", 0.7f, true); }
    return;
  }
  if (b.frozen > 0) { b.frozen -= dt; return; }
  b.act -= dt;
  if (b.state == "idle" && b.act <= 0) {
    static const Strs opts = {"summon", "summon", "bungee", "stomp", "rv", "ball"};
    Str a = U::pick(opts);
    b.state = a; b.st = 0;
    if (a == "summon") {
      int n = 2 + (int)std::floor((1 - b.hp / b.maxHp) * 3);
      for (int i = 0; i < n; i++) G::spawnZombie(U::pick(G::spec.pool), U::randi(0, G::geo->rows - 1), 1030 + i * 15);
      G::sfx("roar");
    }
    if (a == "bungee") for (int i = 0; i < 3; i++) G::spawnZombie("bungee", 0, 600);
    if (a == "stomp") b.foot = Boss::Foot{U::randi(0, G::geo->rows - 2)};
    if (a == "rv") b.rv = Boss::Rv{U::randi(0, G::geo->rows - 2), U::randi(3, 5)};
    if (a == "ball") {
      b.ball = Boss::Ball{U::chance(0.5f) ? "fire" : "ice", U::randi(0, G::geo->rows - 1)};
      G::say(b.ball->kind == "fire" ? "Fireball!" : "Iceball!", 0.2f);
    }
  }
  if (b.state == "summon" || b.state == "bungee") { b.st += dt; if (b.st > 1.2f) endAct(b); }
  if (b.state == "stomp" && b.foot) {
    auto& f = *b.foot; f.t += dt;
    if (f.t > 1.2f && !f.done) {
      f.done = true; G::sfx("stomp"); G::shakeIt(14);
      for (int r = f.row; r <= f.row + 1; r++) for (int col = 6; col < 9; col++) G::crushCell(r, col);
    }
    if (f.t > 2) { b.foot.reset(); endAct(b); }
  }
  if (b.state == "rv" && b.rv) {
    auto& v = *b.rv; v.t += dt;
    if (v.t > 1.6f && !v.done) {
      v.done = true; G::sfx("stomp"); G::shakeIt(12);
      for (int r = v.row; r <= v.row + 1; r++) for (int col = v.col; col <= v.col + 1; col++) G::crushCell(r, col);
    }
    if (v.t > 3) { b.rv.reset(); endAct(b); }
  }
  if (b.state == "ball") {
    if (b.ball) {
      auto& ball = *b.ball; ball.t += dt;
      b.head = std::min(1.f, ball.t / 1.2f);
      if (ball.t > 3.5f) {
        ball.rolling = true;
        ball.x -= 110 * dt;
        for (auto& p : G::plantsInRow(ball.row)) if (std::fabs(p->x - ball.x) < 50) G::crushPlant(*p);
        if (ball.x < G::geo->x0 - 60) { b.ball.reset(); endAct(b); }
      }
    }
  } else if (b.head > 0) b.head = std::max(0.f, b.head - dt);
}
bool counter(Boss& b, const Str& kind, int row) {
  if (!b.ball) return false;
  if ((kind == "freeze" && b.ball->kind == "fire") || (kind == "burn" && b.ball->kind == "ice" && b.ball->row == row)) { b.ball.reset(); endAct(b); return true; }
  return false;
}
void hurt(Boss& b, float dmg) {
  if (b.dead || b.state == "intro") return;
  b.hp -= dmg; b.hit = 0.1f;
  if (b.hp <= 0) { b.hp = 0; b.dead = true; b.ball.reset(); b.foot.reset(); b.rv.reset(); G::sfx("roar"); G::say("Nooo! My robot!", 0.7f, true); }
}
}  // namespace BossAI
}  // namespace GS
