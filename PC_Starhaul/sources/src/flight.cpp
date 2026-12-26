#include "flight.h"
#include <map>
#include "audio.h"
#include "input.h"
#include "states.h"

namespace SH {
namespace I = Input;
static const Vec3 UPV(0, 1, 0), RIGHTV(1, 0, 0);
static const double SCANNER = 16000, MASSLOCK = 5000, JUMP_MULT = 26;
static const std::map<std::string, double> NPC_LASER = {{"jackal", 5}, {"raptor", 7}, {"warden", 7}, {"drone", 5}, {"xyrrid", 11}, {"kestrel", 4}, {"wren", 3}, {"mule", 4}, {"atlas", 5}, {"falcon", 8}, {"vanguard", 9}, {"seraph", 8}};

Vec3 rv(double s) { double a = U::random() - 0.5, b = U::random() - 0.5, c = U::random() - 0.5; return Vec3(a, b, c) * (2 * s); }
static std::string pick(std::initializer_list<const char*> l) { return *(l.begin() + (size_t)std::floor(U::random() * l.size())); }
// not a rock, a canister or a missile
static bool isShip(const EntP& e) { return e->role != "rock" && e->role != "cargo" && e->role != "missile"; }

/* ---------- setup ---------- */
void Flight::resetPlayer() {
  if (podOn) { w.remove(podMesh); podMesh.reset(); podOn = false; }
  const ShipDef& d = shipDef();
  Commander& c = G::cmdr;
  double shMax = d.shields * (c.equip.shield ? 1.5 : 1);
  p = PlayerState();
  hasP = true;
  p.max = d.speed; p.shF = p.shA = p.shMax = shMax; p.energy = p.eMax = d.energy;
  // the player's own ship model, seen in the chase view
  w.playerShip = buildShip(c.ship);
  w.playerShip->visible = false;
  w.playerShip->reach = 0.4;  // seen from behind, long flames would point at the camera
  setView(view == 4 ? 4 : 0);
}
// ships that leave the list let go of the others, so that two ships chasing each other do not keep one another in memory
static void letGo(Ent& e) { e.target = e.aggro = e.owner = Who(); }
void Flight::clearEnts() { for (auto& e : ents) { w.remove(e->mesh); e->alive = false; letGo(*e); } ents.clear(); p.lock.reset(); }

// called when a new system scene is ready
void Flight::begin(const std::string& how) {
  clearEnts();
  Scene& S = w.S;
  bool misjumped = how == "misjump";
  mode = "fly";
  encT = U::rand(20, 40);
  deadOn = false; launchFx = arriveFx = bombFlash = 0; stationAngry = false;
  w.sysVisible = w.skyVisible = true;
  Pose& pl = w.player;
  if (how == "launch") {
    Vec3 ax = S.stationAxis;
    pl.pos = S.station.pos.addScaled(ax, 420);
    pl.q = Quat::lookAt(Vec3(), ax, UPV);
    p.speed = p.max * 0.45;
    launchFx = 1.4;
    A::sfx("launch");
    encounter("police", S.station.pos.addScaled(ax, 5000), 1 + U::randi(0, 1));
    Vec3 at = S.station.pos.addScaled(ax, 9000) + rv(4000);
    encounter("traders", at, U::randi(1, 2));
  } else {
    Vec3 dir = (S.sunDir + rv(0.8)).normalized();
    double d = S.R * (misjumped ? 14 : 5.5 + U::random() * 2);
    pl.pos = dir * d;
    pl.q = Quat::lookAt(pl.pos, S.station.pos, UPV);
    p.speed = p.max * 0.5;
    arriveFx = 1.0;
    Vec3 ahead = pl.pos.addScaled(pl.fwd(), 7000);
    if (misjumped) { encounter("aliens", ahead, 1); msg("WARNING: hyperspace malfunction!", "#ff6060", 5); }
    else {
      const System& s = sys();
      if (U::random() < (0.1 + (7 - s.gov) * 0.07) * threat()) { Vec3 at = ahead + rv(3000); encounter("pirates", at, pirateGroup(s)); }
      if (U::random() < 0.45) { Vec3 at = pl.pos + rv(9000); encounter("traders", at, U::randi(1, 2)); }
      if (U::random() < 0.3) { Vec3 at = ahead + rv(4000); encounter("rocks", at, U::randi(3, 6)); }
      if (G::cmdr.legal >= 50 && U::random() < 0.5) { Vec3 at = ahead + rv(3000); encounter("hunters", at, U::randi(1, 2)); }
    }
  }
  shotT = 0; calmT = 0; waltz = false; since = 0;
  mood = misjumped ? "alien" : "calm"; A::playSong(mood);
}
// How dangerous space is for this commander: low for a beginner, rising with the combat rating and the flight time
// (0.3 .. 1). Anarchies stay rougher than safe systems.
// How dangerous space is for this commander, 0.15 to 1: it grows with the kills, with a better ship, lasers and shields,
// and only a little with the time played
double Flight::threat() const {
  const Commander& c = G::cmdr;
  const ShipDef& d = shipDef();
  double gear = ((d.shields + d.energy) / 160 - 1) * 0.5;  // the first ship, a Kestrel, has 160
  if (c.laserF == "beam") gear += 0.2; else if (c.laserF == "military") gear += 0.45;
  if (c.equip.shield) gear += 0.15;
  if (c.equip.energy) gear += 0.15;
  return U::clamp(0.15 + c.killPts / 60 + std::max(0.0, gear) * 0.6 + c.time / 18000, 0.15, 1);
}
// one enemy at a time for a beginner, five for a veteran
int Flight::maxFoes() const { return 1 + (int)std::floor((threat() - 0.15) / 0.85 * 4 + 0.25); }
int Flight::foes() const {
  int n = 0;
  for (auto& e : ents) if (e->alive && (e->role == "pirate" || e->role == "hunter" || e->role == "alien")) n++;
  return n;
}
int Flight::pirateGroup(const System& s) {
  int most = s.gov <= 1 ? 4 : 2;
  return U::randi(1, std::max(1, (int)std::floor(most * threat() + 0.5)));
}
// Chooses the music: calm while cruising, tense when an enemy closes in, a battle piece from the first shot until the
// last enemy is gone, and a waltz on the final approach to the station
void Flight::updateMood(double dt) {
  since += dt; shotT -= dt; moodT -= dt;
  if (moodT > 0) return;
  moodT = 0.25;
  Vec3 pp = w.player.pos;
  bool nearby = false, alien = false;
  for (auto& e : ents) {
    if (!e->alive || e->role == "rock" || e->role == "cargo") continue;
    double d = e->pos().distanceTo(pp);
    if (e->role == "alien" && d < 25000) alien = true;
    else if (e->role == "missile") { if (e->target.player()) nearby = true; }
    else if (e->hostile && e->target.player() && d < SCANNER) nearby = true;
  }
  if (nearby || alien || shotT > 0) calmT = 4; else calmT -= 0.25;
  Vec3 st = w.S.station.pos - pp;
  double sd = st.length(), ahead = st.dot(w.player.fwd()) / sd, front = -st.dot(w.S.stationAxis) / sd;
  waltz = p.dcOn || (since > 15 && !p.jump && (waltz ? sd < 8000 && ahead > 0 : sd < 5500 && ahead > 0.8 && front > 0.5));
  std::string m = mood;
  if (alien) m = "alien";
  else if (shotT > 0) m = m == "alien" ? m : "combat";
  else if (nearby) { if (m != "combat") m = "tension"; }
  else if (calmT <= 0 || (m != "combat" && m != "alien" && m != "tension")) m = waltz ? "waltz" : "calm";
  if (m == "tension") A::prepareSong("combat");
  if (m != mood) { mood = m; A::playSong(m); }
}

void Flight::setView(int v) {
  view = v;
  Camera& cam = w.cam;
  const ShipDef& d = shipDef();
  cam.onPlayer = true;
  cam.pos = Vec3(); cam.q = Quat();
  if (v == 1) cam.q = Quat::euler(0, U::PI, 0);
  if (v == 2) cam.q = Quat::euler(0, U::PI / 2, 0);
  if (v == 3) cam.q = Quat::euler(0, -U::PI / 2, 0);
  if (v == 4) { cam.pos = Vec3(0, d.size * 0.42, d.size * 1.9); cam.q = Quat::euler(-0.12, 0, 0); }
  if (w.playerShip) w.playerShip->visible = v == 4;
  camBase = cam.pos;
}

/* ---------- entities ---------- */
EntP Flight::spawn(const std::string& type, const Vec3& pos, const SpawnOpt& o) {
  const ShipDef& def = ship(type);
  auto e = std::make_shared<Ent>();
  e->mesh = buildShip(type);
  e->mesh->pos = pos;
  if (o.quat) e->mesh->q = *o.quat;
  else { double a = U::random() * 6, b = U::random() * 6, c = U::random() * 6; e->mesh->q = Quat::euler(a, b, c); }
  e->turn = e->mesh->q.toEuler();
  w.add(e->mesh);
  e->type = type; e->def = &def; e->role = o.role.empty() ? def.role : o.role;
  e->speed = o.speed >= 0 ? o.speed : def.speed * 0.6;
  e->shields = def.shields; e->energy = e->eMax = def.energy; e->r = def.size * 0.55;
  e->cool = U::rand(0.5, 1.5);
  e->skill = o.skill >= 0 ? o.skill : U::rand(0.3, 0.9);
  e->missiles = def.missiles; e->target = o.target; e->hostile = o.hostile; e->good = o.good; e->qty = o.qty; e->life = o.life; e->ecm = o.ecm; e->owner = o.owner;
  if (e->role == "rock" || e->role == "cargo") {
    double a = U::rand(-0.6, 0.6), b = U::rand(-0.6, 0.6), c = U::rand(-0.6, 0.6);
    e->spin = Vec3(a, b, c);
    e->drift = o.hasDrift ? o.drift : rv(def.speed);
    e->speed = 0;
  }
  ents.push_back(e);
  return e;
}
std::vector<EntP> Flight::encounter(const std::string& kind, const Vec3& center, int n) {
  std::vector<EntP> out;
  int ships = 0;
  for (auto& e : ents) if (isShip(e)) ships++;
  if (ships > 14 && kind != "aliens") return out;
  if (kind == "pirates" || kind == "hunters") n = std::min(n, maxFoes() - foes());
  const Vec3 pl = w.player.pos;
  Quat face;
  for (int i = 0; i < n; i++) {
    Vec3 at = center + rv(1200);
    face = Quat::lookAt(at, pl, UPV);
    EntP e;
    SpawnOpt o;
    if (kind == "pirates") {
      double th = threat();
      std::string t = U::random() < 0.3 * std::min(1.0, th * 1.5) ? "raptor" : "jackal";
      bool hasCargo = !G::cmdr.cargo.v.empty();
      bool aggressive = sys().gov <= 1 || U::random() < (hasCargo ? 0.35 + 0.55 * th : 0.6 * th);
      o.quat = &face; o.role = "pirate"; o.hostile = aggressive; if (aggressive) o.target = Who::Player;
      o.skill = U::rand(0.25, 0.6) * (0.7 + 0.3 * th) + std::min(0.35, G::cmdr.killPts / 600);
      e = spawn(t, at, o);
      if (th < 0.3) e->missiles = 0;  // a single hit costs a beginner half of what the ship can take
      e->ecm = t == "raptor" && U::random() < 0.4;
    } else if (kind == "traders") {
      std::string t = pick({"kestrel", "mule", "atlas", "wren", "mule"});
      o.role = "trader"; o.skill = U::rand(0.1, 0.5);
      e = spawn(t, at, o);
      e->goStation = U::random() < 0.6;
      e->quat() = Quat::lookAt(at, e->goStation ? w.S.station.pos : at + rv(1), UPV);
    } else if (kind == "police") {
      o.role = "police"; o.skill = U::rand(0.5, 0.85); o.ecm = true;
      e = spawn("warden", at, o);
      if (G::cmdr.legal >= 50) { e->hostile = true; e->target = Who::Player; }
    } else if (kind == "hunters") {
      std::string t = pick({"falcon", "vanguard", "falcon"});
      o.quat = &face; o.role = "hunter"; o.skill = U::rand(0.55, 0.9); o.hostile = G::cmdr.legal >= 50; if (o.hostile) o.target = Who::Player;
      e = spawn(t, at, o);
    } else if (kind == "rocks") {
      std::string t = U::random() < 0.75 ? "asteroid" : "boulder";
      e = spawn(t, center + rv(2500));
      e->mesh->scale = U::rand(0.7, 1.6); e->r *= e->mesh->scale;
    } else if (kind == "aliens") {
      o.quat = &face; o.role = "alien"; o.hostile = true; o.target = Who::Player; o.skill = 0.6;
      if (i == 0) e = spawn("xyrrid", at, o);
      for (int k = 0; k < 3; k++) { Vec3 a2 = at + rv(800); o.skill = U::rand(0.4, 0.7); out.push_back(spawn("drone", a2, o)); }
    }
    if (e) out.push_back(e);
    if (kind == "aliens") break;
  }
  return out;
}
void Flight::removeEnt(const EntP& e) { e->alive = false; w.remove(e->mesh); if (p.lock == e) p.lock.reset(); }

/* ---------- per frame ---------- */
void Flight::update(double dt) {
  time += dt;
  if (mode == "jump") { updateHyperTunnel(dt); return; }
  if (deadOn) { updateDead(dt); updateEnts(dt); return; }
  if (podOn) { updatePod(dt); updateEnts(dt); return; }
  controls(dt);
  updatePlayer(dt);
  if (mode != "fly") return;  // the jump has begun
  updateEnts(dt);
  collisions(dt);
  if (mode != "fly") return;
  spawner(dt);
  if (p.alive) updateMood(dt);
  w.updateDust(w.player.pos, w.player.fwd() * (p.jump ? p.max * 3 : p.speed));
  if (launchFx > 0) { launchFx -= dt; w.setTunnel(std::max(0.0, launchFx / 1.4) * 1.2, time, 0x9ad0ff); }
  else if (arriveFx > 0) { arriveFx -= dt; w.setTunnel(std::max(0.0, arriveFx) * 0.6, time * 2, 0x80a0ff); }
  else if (!p.jump) w.setTunnel(0, 0);
  // engine glow of the player's own ship
  if (w.playerShip) w.playerShip->thrust = 0.3 + 0.7 * (p.speed / p.max);
  A::setEngine(p.speed / p.max, p.jump);
}

// test runs: a simple pilot that hunts hostile ships
void Flight::autopilot(double dt) {
  Pose& pl = w.player;
  EntP best; double bd = 12000;
  for (auto& e : ents) if (e->alive && (e->hostile || e->role == "rock") && e->role != "missile") { double d = e->pos().distanceTo(pl.pos); if (d < bd) { bd = d; best = e; } }
  p.fireHeld = false;
  if (!best) { p.speed = p.max * 0.5; return; }
  Vec3 to = (best->pos() - pl.pos).normalized();
  pl.q = pl.q.rotateTowards(Quat::lookAt(Vec3(), to, pl.q.rotate(UPV)), 2.2 * dt);
  p.speed = bd > 1500 ? p.max : p.max * 0.3;
  p.fireHeld = pl.fwd().angleTo(to) < 0.05 && bd < 5000;
  if (G::cmdr.missiles > 0 && bd < 4000 && U::random() < dt * 0.1) { p.lock = best; fireMissile(); }
}
void Flight::controls(double dt) {
  if (G::autopilot) { autopilot(dt); return; }
  const I::Pad& pad = I::pad; const I::Mouse& m = I::mouse;
  double pitch = 0, roll = 0, yaw = 0;
  if (I::held("pitchUp")) pitch += 1;
  if (I::held("pitchDown")) pitch -= 1;
  if (I::held("rollL")) roll -= 1;
  if (I::held("rollR")) roll += 1;
  if (I::held("yawL")) yaw -= 1;
  if (I::held("yawR")) yaw += 1;
  if (pad.connected) { pitch += pad.axes[1]; roll += pad.axes[0]; yaw += pad.axes[2]; }
  // mouse flight: the cursor's offset from the screen centre steers
  if (I::lastDevice == "mouse" && m.inside && !p.dcOn) {
    auto dz = [](double v) { return std::fabs(v) < 0.05 ? 0 : (v - (v > 0 ? 0.05 : -0.05)) / 0.95; };
    roll += dz(m.nx) * 1.2; yaw += dz(m.nx) * 0.35; pitch += dz(m.ny) * 1.2;
  }
  if (I::invert) pitch = -pitch;
  pitch = U::clamp(pitch, -1, 1); roll = U::clamp(roll, -1, 1); yaw = U::clamp(yaw, -1, 1);
  double k = std::min(1.0, dt * 7);
  p.rp += (pitch - p.rp) * k; p.rr += (roll - p.rr) * k; p.ry += (yaw - p.ry) * k;
  // throttle
  double thr = 0;
  if (I::held("faster")) thr += 1;
  if (I::held("slower")) thr -= 1;
  if (pad.connected) thr += pad.values[7] - pad.values[6];
  if (m.wheel) p.speed = U::clamp(p.speed - m.wheel * p.max * 0.08, 0, p.max);
  p.speed = U::clamp(p.speed + thr * p.max * 0.9 * dt, 0, p.max);
  // actions
  if (I::key("KeyJ") || I::padHit(3)) toggleJump();
  if (I::key("KeyH") || I::padHit(12)) startHyper(false);
  if (I::key("KeyG")) startHyper(true);
  if (I::key("KeyT") || I::padHit(2) || m.mclicked) lockTarget();
  if (I::key("KeyM") || I::padHit(1) || m.rclicked) fireMissile();
  if (I::key("KeyZ") || I::padHit(4)) ecm(true);
  if (I::key("KeyB") || I::padHit(14)) energyBomb();
  if (I::key("KeyL") || I::padHit(13)) toggleDockComputer();
  if (I::key("Delete") || I::key("End")) escapePod();
  if (I::key("Digit1")) setView(0);
  if (I::key("Digit2")) setView(1);
  if (I::key("Digit3")) setView(2);
  if (I::key("Digit4")) setView(3);
  if (I::key("Digit5") || I::key("KeyC") || I::padHit(5)) setView(view == 4 ? 0 : 4);
  if (I::padHit(15)) setView(view == 1 ? 0 : 1);
  p.fireHeld = I::held("fire") || (pad.connected && pad.buttons[0]) || (I::lastDevice == "mouse" && (m.buttons & 1));
}

void Flight::updatePlayer(double dt) {
  Commander& c = G::cmdr; const ShipDef& d = shipDef(); Pose& pl = w.player; Scene& S = w.S;
  // docking computer flies for us
  if (p.dcOn) dockComputer(dt);
  else { pl.q = pl.q.rotatedX(p.rp * d.pitch * dt); pl.q = pl.q.rotatedZ(-p.rr * d.roll * dt); pl.q = pl.q.rotatedY(-p.ry * d.pitch * 0.5 * dt); }
  double v = p.jump ? p.max * JUMP_MULT : p.speed;
  pl.pos = pl.pos.addScaled(pl.fwd(), v * dt);
  // mass lock ends the jump drive
  if (p.jump && massLocked()) { p.jump = false; A::sfx("jumpOff"); msg("Mass locked", "#ffd060"); }
  if (p.jump) w.setTunnel(0.25, time * 0.5, 0x6080ff);
  // energy, shields and temperature
  double regen = c.equip.energy ? 2 : 1;
  p.energy = std::min(p.eMax, p.energy + p.eMax * 0.025 * regen * dt);
  for (double* s : {&p.shF, &p.shA}) if (*s < p.shMax && p.energy > p.eMax * 0.15) { double a = std::min(p.shMax - *s, p.shMax * 0.06 * regen * dt); *s += a; p.energy -= a * 0.35; }
  p.laserT = std::max(0.0, p.laserT - dt * 14);
  if (p.overheat && p.laserT < 60) p.overheat = false;
  // the sun heats the cabin, fuel scoops skim fuel
  double sunD = pl.pos.distanceTo(S.sunPos) - S.sunR, heat = U::clamp(1 - sunD / (S.sunR * 3), 0, 1);
  p.cabinT += ((20 + heat * 260) - p.cabinT) * std::min(1.0, dt * 0.8);
  if (p.cabinT > 100) { hurt((p.cabinT - 100) * 0.3 * dt, nullptr, true); if (U::random() < dt * 2) msg("Cabin temperature critical!", "#ff6060"); }
  if (c.equip.scoop && heat > 0.55 && p.speed > p.max * 0.4 && c.fuel < fuelMax()) {
    c.fuel = std::min(fuelMax(), c.fuel + dt * 0.25); p.scoopT += dt;
    if (p.scoopT > 0.4) { p.scoopT = 0; A::sfx("fuel"); }
    if (U::random() < dt) msg("Fuel scooping", "#ffd060", 1.5);
  }
  // altitude above the planet
  p.alt = pl.pos.length() - S.R;
  if (p.alt < 0) crash("planet");
  if (sunD < 0) crash("sun");
  // weapons
  p.cool -= dt;
  if (p.fireHeld && !p.dcOn) firePlayerLaser();
  p.flash = std::max(0.0, p.flash - dt * 2.5);
  // hyperspace countdown
  if (p.hyperOn) {
    p.hyper.t -= dt;
    if (std::floor(p.hyper.t + dt) != std::floor(p.hyper.t) && p.hyper.t > 0) A::sfx("beep");
    if (p.hyper.t <= 0) doHyper();
  }
  p.legalT = std::max(0.0, p.legalT - dt);
  p.ecmT = std::max(0.0, p.ecmT - dt);
  // camera shake
  if (w.shake > 0) {
    double s = w.shake; w.shake = std::max(0.0, s - dt * 30);
    double a = (U::random() - 0.5) * s * 0.3, b = (U::random() - 0.5) * s * 0.3;
    w.cam.pos = camBase + Vec3(a, b, 0);
  } else w.cam.pos = camBase;
}

bool Flight::massLocked() {
  Vec3 pp = w.player.pos;
  for (auto& e : ents) if (e->alive && isShip(e) && e->pos().distanceTo(pp) < MASSLOCK) return true;
  return pp.distanceTo(w.S.station.pos) < 6000 || pp.length() < w.S.R * 1.25 || pp.distanceTo(w.S.sunPos) < w.S.sunR * 2;
}
void Flight::toggleJump() {
  if (p.jump) { p.jump = false; A::sfx("jumpOff"); return; }
  if (massLocked()) { msg("Mass locked – jump drive unavailable", "#ffd060"); A::sfx("deny"); return; }
  p.jump = true; A::sfx("jumpOn");
}

/* ---------- player weapons ---------- */
void Flight::firePlayerLaser() {
  Commander& c = G::cmdr;
  bool rear = view == 1;
  const std::string& type = rear ? c.laserR : c.laserF;
  if (type.empty() || view == 2 || view == 3) return;
  if (p.cool > 0 || p.overheat || p.energy < 4) return;
  const Laser& L = laser(type);
  p.cool = L.cool; p.laserT += L.heat; p.energy -= 0.6;
  if (p.laserT >= 100) { p.overheat = true; msg("Laser overheated", "#ff9040", 2); }
  A::sfx(L.snd);
  Pose& pl = w.player;
  Vec3 dir = rear ? pl.fwd() * -1 : pl.fwd(), origin = pl.pos;
  Hit hit = rayHit(origin, dir, 7000);
  Vec3 end = hit ? hit.point : origin.addScaled(dir, 7000);
  Vec3 right = pl.q.rotate({1, 0, 0}), down = pl.q.rotate({0, -1, 0});
  for (int s : {-1, 1}) w.beam(origin.addScaled(right, s * 9).addScaled(down, 5).addScaled(dir, 6), end, L.color, 1.2, 0.08, (bool)hit);
  if (hit.ent) damageEnt(hit.ent, L.dmg * (0.85 + U::random() * 0.3), Who::Player, &L);
  else if (hit.station) stationHit();
}
Flight::Hit Flight::rayHit(const Vec3& o, const Vec3& d, double range) {
  Hit best; double bt = range;
  for (auto& e : ents) {
    if (!e->alive) continue;
    Vec3 v = e->pos() - o;
    double t = v.dot(d);
    if (t < 0 || t > bt) continue;
    double d2 = v.lengthSq() - t * t;
    if (d2 < e->r * e->r) { bt = t; best.ent = e; best.point = o.addScaled(d, std::max(0.0, t - std::sqrt(std::max(0.0, e->r * e->r - d2)))); }
  }
  // the station hub
  Vec3 v = w.S.station.pos - o; double t = v.dot(d);
  if (t > 0 && t < bt && v.lengthSq() - t * t < 300 * 300) { Hit h; h.station = true; h.point = o.addScaled(d, t - 250); return h; }
  return best;
}
void Flight::lockTarget() {
  Pose& pl = w.player;
  Vec3 fwd = view == 1 ? pl.fwd() * -1 : pl.fwd();
  EntP best; double ba = 0.35;
  for (auto& e : ents) {
    if (!e->alive || e->role == "cargo" || e->role == "missile") continue;
    Vec3 v = e->pos() - pl.pos;
    if (v.length() > SCANNER) continue;
    double a = v.normalized().angleTo(fwd);
    if (a < ba) { ba = a; best = e; }
  }
  if (!best) {
    // cycle through everything on the scanner instead
    std::vector<EntP> list;
    for (auto& e : ents) if (e->alive && e->role != "cargo" && e->role != "missile" && e->pos().distanceTo(pl.pos) < SCANNER) list.push_back(e);
    std::stable_sort(list.begin(), list.end(), [&](const EntP& a, const EntP& b) { return a->pos().distanceTo(pl.pos) < b->pos().distanceTo(pl.pos); });
    if (list.empty()) { msg("No target", "#9ad8ff", 1.5); return; }
    size_t i = 0;
    for (size_t k = 0; k < list.size(); k++) if (list[k] == p.lock) i = (k + 1) % list.size();
    best = list[i];
  }
  p.lock = best; A::sfx("lock"); msg("Target: " + best->def->name, "#ffd060", 2);
}
void Flight::fireMissile() {
  Commander& c = G::cmdr;
  if (c.missiles <= 0) { msg("No missiles left", "#ff9040", 2); A::sfx("deny"); return; }
  if (!p.lock || !p.lock->alive) { lockTarget(); if (!p.lock) return; }
  c.missiles--;
  Pose& pl = w.player;
  Vec3 pos = pl.pos.addScaled(pl.q.rotate({0, -1, 0}), 10).addScaled(pl.fwd(), 30);
  SpawnOpt o; Quat q = pl.q;
  o.quat = &q; o.role = "missile"; o.speed = std::max(p.speed, 300.0); o.target = p.lock; o.owner = Who::Player; o.life = 16;
  spawn("missile", pos, o);
  A::sfx("missile"); msg("Missile launched", "#ffd060", 2);
  if (p.lock->role != "pirate" && p.lock->role != "alien" && p.lock->role != "rock") p.lock->aggro = Who::Player;
}
void Flight::npcMissile(const EntP& e, const Who& target) {
  if (e->missiles <= 0) return;
  e->missiles--;
  SpawnOpt o; Quat q = e->quat();
  o.quat = &q; o.role = "missile"; o.speed = e->speed + 100; o.target = target; o.owner = e; o.life = 14;
  spawn("missile", e->pos().addScaled(e->mesh->fwd(), e->r + 15), o);
  A::sfx("missile");
  if (target.player()) { shotT = 6; msg("INCOMING MISSILE!", "#ff4040", 4); A::sfx("alarm"); }
}
void Flight::ecm(bool byPlayer) {
  if (byPlayer) {
    if (!G::cmdr.equip.ecm) { msg("No E.C.M. system fitted", "#ff9040", 2); A::sfx("deny"); return; }
    if (p.ecmT > 0) return;
    p.ecmT = 1.2;
  }
  A::sfx("ecm");
  for (size_t i = 0; i < ents.size(); i++) { EntP e = ents[i]; if (e->role == "missile" && e->alive && e->pos().distanceTo(w.player.pos) < 30000) { w.spark(e->pos(), 0x80c0ff, 30); removeEnt(e); } }
  if (!byPlayer) msg("E.C.M. detected", "#80c0ff", 2);
}
void Flight::energyBomb() {
  Commander& c = G::cmdr;
  if (!c.equip.bomb) { msg("No energy bomb fitted", "#ff9040", 2); A::sfx("deny"); return; }
  c.equip.bomb = false;
  A::sfx("bomb"); w.shake = 25;
  bombFlash = 1;
  auto all = ents;
  for (auto& e : all) {
    if (!e->alive || e->pos().distanceTo(w.player.pos) > 15000) continue;
    if (e->type == "xyrrid") { damageEnt(e, 300, Who::Player, nullptr); continue; }
    if (e->role == "cargo") continue;
    destroyEnt(e, Who::Player);
  }
}
void Flight::escapePod() {
  if (!G::cmdr.equip.pod) { msg("No escape pod fitted", "#ff9040", 2); A::sfx("deny"); return; }
  A::sfx("pod");
  p.jump = false; p.hyperOn = false; p.dcOn = false; w.setTunnel(0, 0);
  podOn = true; podBoom = false; podT = 0;
  podVel = w.player.fwd() * -150 + w.player.q.rotate({0, 60, 0});
  setView(4);
  podMesh = buildShip("pod"); podMesh->pos = w.player.pos; w.add(podMesh);
  msg("Escape pod launched", "#ffd060", 4);
}
void Flight::updatePod(double dt) {
  podT += dt;
  podMesh->pos = podMesh->pos.addScaled(podVel, dt);
  Camera& cam = w.cam;
  cam.onPlayer = false;
  cam.pos = podMesh->pos + Vec3(30, 20, 60);
  cam.q = Quat::lookAt(cam.pos, podT < 1.5 ? w.player.pos : podMesh->pos, UPV);
  if (podT > 1.3 && !podBoom) { podBoom = true; w.playerVisible = false; w.explode(w.player.pos, 70, 10); A::sfx("explodeL"); }
  Vec3 camPos = cam.pos, vel = podVel;
  if (podT > 4.5) { w.remove(podMesh); podMesh.reset(); podOn = false; w.playerVisible = true; if (cb.escape) cb.escape(); }
  w.updateDust(camPos, vel);
  A::setEngine(-1);
}

/* ---------- damage ---------- */
void Flight::hurt(double amount, const Vec3* from, bool internal) {
  if (!p.alive || podOn) return;
  Pose& pl = w.player;
  if (G::cheat) { if (from) w.spark(pl.pos + (*from - pl.pos).withLength(25), 0x80c0ff, 18); return; }
  if (!internal) {
    bool front = from ? pl.fwd().dot(*from - pl.pos) > 0 : true;
    double& sh = front ? p.shF : p.shA;
    double absorb = std::min(sh, amount);
    sh -= absorb; amount -= absorb;
    if (absorb > 0) A::sfx("hitShield");
    if (from) w.spark(pl.pos + (*from - pl.pos).withLength(28), absorb > 0 ? 0x60b0ff : 0xff8040, 22);
  }
  if (amount > 0) {
    p.energy -= amount; p.flash = std::min(1.0, p.flash + 0.5);
    if (!internal) A::sfx("hitHull");
    w.shake = std::max(w.shake, 6.0);
    if (p.energy < p.eMax * 0.25 && U::random() < 0.3) msg("ENERGY LOW", "#ff4040", 2);
    if (p.energy <= 0) die();
  }
}
void Flight::die() {
  if (!p.alive) return;
  p.alive = false; p.jump = false; p.dcOn = false; w.setTunnel(0, 0);
  deadOn = true; deadSecond = deadDone = false; deadT = 0; deadPos = w.player.pos;
  w.explode(w.player.pos, 90, 30);
  A::sfx("explodeL"); A::setEngine(-1); A::playSong("gameover");
  w.playerVisible = false;
  Pose cw = w.cameraWorld();
  w.cam.onPlayer = false; w.cam.pos = cw.pos; w.cam.q = cw.q;
  deadDir = rv(1).normalized();
  msg("GAME OVER", "#ff4040", 6);
}
void Flight::updateDead(double dt) {
  deadT += dt;
  w.cam.pos = deadPos.addScaled(deadDir, 120 + deadT * 70);
  w.cam.q = Quat::lookAt(w.cam.pos, deadPos, UPV);
  if (deadT > 1.2 && !deadSecond) { deadSecond = true; w.explode(deadPos + rv(30), 60); A::sfx("explodeS"); }
  if (deadT > 5 && !deadDone) { deadDone = true; if (cb.death) cb.death(); }
}
void Flight::crash(const std::string& what) {
  if (G::cheat) {
    // bounce off instead of dying
    Vec3& pl = w.player.pos;
    if (what == "planet") pl = pl.withLength(w.S.R + 60);
    else pl = (pl - w.S.sunPos).withLength(w.S.sunR + 200) + w.S.sunPos;
    p.speed *= 0.3; return;
  }
  msg(what == "sun" ? "You flew into the star" : "You crashed into the planet", "#ff4040", 5);
  p.energy = 0; die();
}

void Flight::damageEnt(const EntP& e, double dmg, const Who& by, const Laser* L) {
  if (!e->alive) return;
  e->flash = 0.1;
  if (L && L->mining && e->role == "rock") dmg *= 2.5;
  double absorb = std::min(e->shields, dmg * 0.8);
  e->shields -= absorb; e->energy -= dmg - absorb;
  if (by.player()) {
    if (isShip(e)) shotT = 6;
    A::sfx("hitEnemy");
    w.spark(e->pos() + (w.player.pos - e->pos()).withLength(e->r * 0.8), absorb > 0 ? 0x80c0ff : 0xffa040, e->r * 0.6);
    if (e->role == "police") crime(8, "Attacking the police");
    else if (e->role == "trader" && !e->hostile) crime(2, nullptr);
    if (isShip(e)) { e->aggro = Who::Player; if (e->role != "trader" || e->def->missiles > 2) e->hostile = true; }
    nearStationAlert(e->role);
  } else if (by && by.e->alive) e->aggro = by;
  if (e->energy <= 0) destroyEnt(e, by, L);
}
void Flight::crime(double n, const char* text) {
  Commander& c = G::cmdr; double before = c.legal;
  c.legal = std::min(255.0, c.legal + n);
  if (before < 50 && c.legal >= 50) { msg("You are now a FUGITIVE", "#ff4040", 4); for (auto& e : ents) if (e->role == "police" || e->role == "hunter") { e->hostile = true; e->target = Who::Player; } }
  else if (before == 0 && c.legal > 0) msg("Legal status: offender", "#ff9040", 3);
  else if (text && p.legalT <= 0) msg(text, "#ff9040", 2);
  p.legalT = 3;
}
void Flight::nearStationAlert(const std::string& role) {
  if (w.player.pos.distanceTo(w.S.station.pos) > 25000 || role == "pirate" || role == "alien" || role == "rock") return;
  if (!stationAngry) {
    stationAngry = true; msg("Station security alerted!", "#ff4040", 4); A::sfx("alarm");
    for (auto& q : encounter("police", w.S.station.pos.addScaled(w.S.stationAxis, 900), 3)) { q->hostile = true; q->target = Who::Player; q->quat() = Quat::lookAt(q->pos(), w.player.pos, UPV); }
  }
}
void Flight::stationHit() { crime(16, "Firing at the station!"); nearStationAlert("station"); }
void Flight::destroyEnt(const EntP& ref, const Who& by, const Laser* L) {
  EntP e = ref;  // the list may move while new things are spawned
  if (!e->alive) return;
  removeEnt(e);
  const Vec3 at = e->pos();
  bool big = e->def->size > 60;
  double d = w.player.pos.distanceTo(at);
  if (e->role == "missile") { w.explode(at, 25); A::sfx("explodeS"); return; }
  w.explode(at, e->def->size * (e->role == "cargo" ? 0.8 : 1.6), std::max(0.0, 14 - d / 400) * (big ? 2 : 1), e->role == "rock");
  if (big && !w.headless) {
    double r = e->r, size = e->def->size;
    Main::later(0.35, [this, at, r, size] { if (mode == "fly") w.explode(at + rv(r), size); });
  }
  A::sfx(big || e->def->size > 45 ? "explodeL" : "explodeS");
  // debris: rocks break apart, ships drop canisters
  if (e->role == "rock") {
    if (e->type == "asteroid" && L && L->mining) { for (int i = 0; i < U::randi(2, 3); i++) { Vec3 q = at + rv(e->r); spawn("boulder", q); } }
    else if (e->type == "boulder" && L && L->mining) { std::string g = U::random() < 0.15 ? "gems" : U::random() < 0.3 ? "radio" : "minerals"; dropCanister(at, g, U::randi(1, 2)); }
  } else if (e->role != "cargo") {
    int n;
    if (e->role == "alien") n = e->type == "xyrrid" ? 3 : U::random() < 0.3 ? 1 : 0;
    else n = U::random() < 0.6 ? U::randi(0, std::min(3, 1 + e->def->cargo / 20)) : 0;
    for (int i = 0; i < n; i++) dropCanister(at, e->role == "alien" ? "alien" : e->role == "pirate" ? pick({"narc", "arms", "gold", "lux", "comp"}) : pick({"food", "textiles", "mach", "comp", "spirits", "alloys", "lux"}), 1);
    if (e->role == "trader" && U::random() < 0.3) { Vec3 q = at + rv(e->r); SpawnOpt o; o.role = "cargo"; o.good = "droids"; o.hasDrift = true; o.drift = rv(60); spawn("pod", q, o); }
  }
  if (by.player()) {
    Commander& c = G::cmdr;
    if (e->role != "cargo") {
      std::string before = rankOf(c.killPts);
      c.killPts += e->def->kill; c.kills += e->def->kill >= 0.5 ? 1 : 0;
      addScore(e->def->kill * 100 + e->def->bounty);
      if (e->def->bounty > 0) { earn(e->def->bounty); msg("Bounty: " + std::to_string((int)e->def->bounty) + " Cr", "#60ff90", 3); A::sfx("sell"); }
      if (e->role == "police") crime(64, nullptr);
      if (e->role == "trader") crime(16, nullptr);
      if (rankOf(c.killPts) != before) { msg("Well done, Commander! Rank: " + rankOf(c.killPts), "#ffd060", 5); A::sfx("rank"); }
    }
  }
}
void Flight::dropCanister(const Vec3& pos, const std::string& good, int qty) {
  Vec3 q = pos + rv(30);
  SpawnOpt o; o.role = "cargo"; o.good = good; o.qty = qty; o.hasDrift = true; o.drift = rv(70);
  spawn("canister", q, o);
}

/* ---------- NPC behaviour ---------- */
void Flight::updateEnts(double dt) {
  for (size_t i = 0; i < ents.size(); i++) {  // ships spawned on the way take part at once
    EntP e = ents[i];
    if (!e->alive) continue;
    e->t += dt; e->flash = std::max(0.0, e->flash - dt);
    if (e->role == "rock" || e->role == "cargo") {
      e->pos() = e->pos().addScaled(e->drift, dt);
      e->turn.x += e->spin.x * dt; e->turn.y += e->spin.y * dt; e->turn.z += e->spin.z * dt;
      e->quat() = Quat::euler(e->turn);
    } else if (e->role == "missile") missileAI(e, dt);
    else shipAI(e, dt);
    e->mesh->thrust = 0.25 + 0.75 * U::clamp(e->speed / e->def->speed, 0, 1);
    // things far away are taken out, but not while they can be seen
    if (!deadOn) {
      Vec3 to = e->pos() - w.player.pos; double d = to.length();
      if (d > 60000 && (d > 150000 || w.cameraWorld().fwd().dot(to) < d * 0.4)) removeEnt(e);
    }
  }
  for (auto& e : ents) if (!e->alive) letGo(*e);
  ents.erase(std::remove_if(ents.begin(), ents.end(), [](const EntP& e) { return !e->alive; }), ents.end());
}
Flight::Aim Flight::targetOf(const EntP& e) {
  Aim a;
  if (e->target.player()) { if (p.alive) { a.ok = a.isPlayer = true; a.pos = w.player.pos; a.vel = w.player.fwd() * p.speed; a.r = shipDef().size * 0.5; } return a; }
  if (e->target && e->target.e->alive) { a.ok = true; a.ent = e->target.e; a.pos = a.ent->pos(); a.vel = a.ent->mesh->fwd() * a.ent->speed; a.r = a.ent->r; }
  return a;
}
void Flight::chooseTarget(const EntP& e) {
  Commander& c = G::cmdr;
  double dP = e->pos().distanceTo(w.player.pos);
  if (e->aggro) { e->target = e->aggro; e->hostile = true; return; }
  auto nearest = [&](const char* role, double range) { EntP b; double bd = range; for (auto& o : ents) if (o->alive && o != e && o->role == role) { double d = o->pos().distanceTo(e->pos()); if (d < bd) { bd = d; b = o; } } return b; };
  if (e->role == "pirate") e->target = e->hostile ? Who(Who::Player) : Who(nearest("trader", 9000));
  else if (e->role == "police") {
    if ((c.legal >= 50 && dP < 25000) || e->hostile) e->target = Who::Player;
    else { EntP t = nearest("pirate", 14000); e->target = t ? t : nearest("alien", 14000); }
  }
  else if (e->role == "hunter") e->target = c.legal >= 50 ? Who::Player : Who::None;
  else if (e->role == "alien") e->target = Who::Player;
  else e->target = Who();
}
void Flight::shipAI(const EntP& e, double dt) {
  Vec3 fwd = e->mesh->fwd();
  e->retarget -= dt;
  if (e->retarget <= 0) { e->retarget = 1; chooseTarget(e); }
  Aim T = targetOf(e);
  e->cool -= dt;
  Vec3 wantDir; bool want = false;
  double wantSpeed = e->def->speed * 0.6;
  if (e->state != Ent::Flee && e->energy < e->eMax * 0.25 && (e->role == "pirate" || e->role == "trader" || e->role == "hunter") && U::random() < dt * 0.6) { e->state = Ent::Flee; e->t = 0; }
  if (e->state == Ent::Flee) {
    Vec3 from = T.ok ? T.pos : w.player.pos;
    wantDir = (e->pos() - from).normalized(); want = true; wantSpeed = e->def->speed;
    if (e->t > 12) e->state = Ent::Cruise;
  } else if (T.ok) {
    e->dock = 0;
    Vec3 to = T.pos - e->pos();
    double d = to.length();
    want = true;
    if (e->state == Ent::Break) {
      wantDir = e->breakDir; wantSpeed = e->def->speed;
      if (e->t > e->breakT) e->state = Ent::Attack;
    } else {
      e->state = Ent::Attack;
      // aim with some lead depending on the pilot's skill
      wantDir = (T.pos.addScaled(T.vel, (d / 2200) * e->skill) - e->pos()).normalized();
      wantSpeed = d > 2500 ? e->def->speed : e->def->speed * (0.45 + 0.4 * e->skill);
      double ang = fwd.angleTo(wantDir);
      if (ang < 0.12 && d < 4200 && e->cool <= 0) npcShoot(e, T, ang, d);
      if (d < e->r + T.r + 220) { e->state = Ent::Break; e->t = 0; e->breakT = U::rand(1.2, 2.6); e->breakDir = ((to * -1).normalized() + rv(1.4)).normalized(); }
      if (e->missiles > 0 && d > 1500 && d < 7000 && U::random() < dt * 0.05 * (e->role == "police" ? 0.5 : 1)) npcMissile(e, T.isPlayer ? Who(Who::Player) : Who(T.ent));
      if (e->type == "xyrrid" && e->t > 0) {
        e->spawnT -= dt;
        int drones = 0;
        for (auto& o : ents) if (o->type == "drone") drones++;
        if (e->spawnT <= 0 && drones < 5) { e->spawnT = 9; Vec3 q = e->pos() + rv(e->r); SpawnOpt o; Quat qq = e->quat(); o.quat = &qq; o.role = "alien"; o.hostile = true; o.target = Who::Player; o.skill = 0.5; spawn("drone", q, o); }
      }
    }
    // defensive ECM against incoming missiles
    if (e->ecm && U::random() < dt * 2) for (size_t i = 0; i < ents.size(); i++) { EntP m = ents[i]; if (m->role == "missile" && m->target.e == e && m->pos().distanceTo(e->pos()) < 2500) { ecm(false); e->ecm = U::random() < 0.5; break; } }
  } else {
    // peaceful flying: traders head for the station, police patrol it
    Vec3 st = w.S.station.pos;
    want = true;
    if (e->role == "trader" && e->goStation) {
      if (e->dock == 2) { dockTrader(e, dt); return; }
      // to a point beside the lane of the slot, then onto the lane; the player goes first
      const Vec3& ax = w.S.stationAxis;
      Vec3 side = ax.cross(UPV).normalized(), wait = st.addScaled(ax, 2800).addScaled(side, 700), lane = st.addScaled(ax, 1500);
      Vec3 rel = w.player.pos - st; double along = rel.dot(ax);
      bool busy = along > 0 && along < 4000 && (rel - ax * along).length() < 400;
      if (e->dock == 0 && e->pos().distanceTo(wait) < 500 && !busy) e->dock = 1;
      Vec3 goal = e->dock ? lane : wait;
      double d = e->pos().distanceTo(goal);
      wantDir = (goal - e->pos()).normalized(); wantSpeed = std::min(e->def->speed * 0.7, 30 + d * 0.25);
      if (e->dock == 0 && d < 500) wantSpeed = 0;
      if (e->dock == 1 && d < 200) e->dock = 2;
    } else if (e->role == "police" || e->role == "hunter" || e->role == "pirate") {
      if (!e->hasDest || e->pos().distanceTo(e->dest) < 800) { e->hasDest = true; e->dest = (e->role == "police" ? st.addScaled(w.S.stationAxis, 4000) : e->pos()) + rv(6000); }
      wantDir = (e->dest - e->pos()).normalized();
    } else wantDir = fwd;
  }
  if (want) steer(e, wantDir, dt);
  e->speed += (wantSpeed - e->speed) * std::min(1.0, dt * 1.5);
  e->pos() = e->pos().addScaled(e->mesh->fwd(), e->speed * dt);
}
// the last stretch of a trader: in line with the slot, rolling with the station, until the ship is inside
void Flight::dockTrader(const EntP& e, double dt) {
  const Pose& st = w.S.station;
  Vec3 L = st.toLocal(e->pos()), P = st.toLocal(w.player.pos);
  bool blocked = P.z > 200 && P.z < L.z && U::hypot(P.x, P.y) < 250;
  e->quat() = e->quat().rotateTowards(st.q, 1.2 * dt);
  bool straight = e->quat().angleTo(st.q) < 0.1 && U::hypot(L.x, L.y) < 12;
  e->speed += ((blocked ? 0.0 : straight ? 150.0 : 25.0) - e->speed) * std::min(1.0, dt * 1.5);
  L.x *= 1 - std::min(1.0, dt * 0.9); L.y *= 1 - std::min(1.0, dt * 0.9);
  L.z -= e->speed * dt;
  e->pos() = st.toWorld(L);
  if (L.z < 292 - e->def->size) removeEnt(e);  // behind the face of the hub
}
void Flight::steer(const EntP& e, const Vec3& dir, double dt) { e->quat() = e->quat().rotateTowards(Quat::lookAt(Vec3(), dir, UPV), e->def->pitch * (0.8 + e->skill * 0.6) * dt); }
void Flight::npcShoot(const EntP& e, const Aim& T, double ang, double d) {
  e->cool = U::rand(0.35, 0.8) * (1.4 - e->skill * 0.6);
  Vec3 from = e->pos().addScaled(e->mesh->fwd(), e->r);
  double acc = 0.02 + e->skill * 0.05;  // angular tolerance
  bool hit = ang < acc + T.r / std::max(200.0, d) && U::random() < 0.55 + e->skill * 0.35;
  Vec3 aimAt = T.pos + (hit ? rv(T.r * 0.3) : rv(T.r * 3 + 40));
  uint32_t color = e->role == "alien" ? 0x60ff90 : e->role == "police" ? 0x60a0ff : 0xff4040;
  w.beam(from, aimAt, color, e->def->size > 60 ? 2.4 : 1.3, 0.1, hit);
  if (T.isPlayer) shotT = 6;
  if (d < 5000) A::sfx("enemyLaser");
  if (!hit) return;
  auto it = NPC_LASER.find(e->type);
  double dmg = it == NPC_LASER.end() ? 5 : it->second;
  Vec3 ep = e->pos();
  if (T.isPlayer) hurt(dmg, &ep);
  else damageEnt(T.ent, dmg, e, nullptr);
}
void Flight::missileAI(const EntP& e, double dt) {
  e->life -= dt;
  Aim T = targetOf(e);
  if (!T.ok || e->life <= 0) { destroyEnt(e, Who()); return; }
  Vec3 to = T.pos - e->pos();
  double d = to.length();
  steer(e, to.normalized(), dt * 2.6);
  e->speed = std::min(d < 600 ? 420 : e->def->speed, e->speed + 400 * dt);
  e->pos() = e->pos().addScaled(e->mesh->fwd(), e->speed * dt);
  if (d < T.r + 60) {
    removeEnt(e);
    Vec3 ep = e->pos();
    w.explode(ep, 45, T.isPlayer ? 18 : 4);
    A::sfx("explodeS");
    if (T.isPlayer) hurt(75, &ep);
    else damageEnt(T.ent, 260, e->owner, nullptr);
  }
}

/* ---------- collisions, scooping and docking ---------- */
void Flight::collisions(double dt) {
  Pose& pl = w.player;
  double pr = shipDef().size * 0.45;
  for (size_t i = 0; i < ents.size(); i++) {
    EntP e = ents[i];
    if (!e->alive || e->role == "missile") continue;
    double d = e->pos().distanceTo(pl.pos);
    if (d > e->r + pr) continue;
    Vec3 ep = e->pos();
    if (e->role == "cargo") {
      if (G::cmdr.equip.scoop && cargoFree() > 0 && pl.fwd().dot(ep - pl.pos) > -5) {
        const Good& g = good(e->good);
        G::cmdr.cargo.set(e->good, G::cmdr.cargo.get(e->good) + e->qty);
        if (!G::cmdr.cost.get(e->good)) G::cmdr.cost.set(e->good, 0);
        msg("Scooped: " + std::to_string(e->qty) + " " + g.unit + " " + g.name, "#60ff90", 2.5); A::sfx("scoop");
        removeEnt(e);
        if (g.legal && G::cmdr.legal < 50) crime(0, nullptr);
      } else { destroyEnt(e, Who()); hurt(10, &ep); }
      continue;
    }
    // ship or rock: bounce, both take damage
    Vec3 n = (pl.pos - ep).normalized();
    pl.pos = ep.addScaled(n, e->r + pr + 2);
    double dmg = 8 + p.speed * 0.08;
    hurt(dmg, &ep);
    damageEnt(e, dmg * 1.5, e->role == "trader" || e->role == "police" ? Who() : Who(Who::Player), nullptr);
    p.speed *= 0.4;
    A::sfx("hitHull");
  }
  stationCollide(dt);
}
void Flight::stationCollide(double) {
  Pose &st = w.S.station, &pl = w.player;
  if (pl.pos.distanceTo(st.pos) > 2500) return;
  Vec3 L = st.toLocal(pl.pos);
  double rxy = U::hypot(L.x, L.y);
  // docking slot on the hub face
  if (L.z > 250 && L.z < 310 && std::fabs(L.x) < 78 && std::fabs(L.y) < 32) {
    Vec3 fwdL = st.q.inverse().rotate(pl.fwd()), rightL = st.q.inverse().rotate(pl.q.rotate({1, 0, 0}));
    bool aligned = fwdL.z < -0.88 && std::fabs(rightL.y) < 0.5;
    if (aligned && (p.speed < p.max * 0.75 || p.dcOn)) { docked(); return; }
    if (!aligned) { bounceStation(L, "Misaligned with the docking slot!"); return; }
  }
  if (p.dcOn) return;
  // hub
  if (std::fabs(L.z) < 292 && rxy < 320) { bounceStation(L, "Collision with the station!"); return; }
  // ring
  double tube = U::hypot(rxy - 890, L.z - 58);
  if (tube < 95 + 15) bounceStation(L, "Collision with the station!");
}
void Flight::bounceStation(const Vec3& L, const std::string& text) {
  Vec3 out = L; out.z += 40;  // push away from the station
  w.player.pos = w.S.station.toWorld(L.addScaled(out.normalized(), 40));
  Vec3 at = w.S.station.pos;
  hurt(20 + p.speed * 0.25, &at);
  p.speed = 0;
  w.player.q = w.player.q * Quat::euler(0.3, 0, 0);
  msg(text, "#ff6060", 2.5);
  A::sfx("hitHull");
}
void Flight::docked() {
  A::sfx("dock");
  p.jump = false; p.dcOn = false;
  mode = "docked";
  A::setEngine(-1);
  clearEnts();
  w.setTunnel(0, 0);
  if (cb.dock) cb.dock();
}
void Flight::toggleDockComputer() {
  if (p.dcOn) { p.dcOn = false; msg("Docking computer off", "#9ad8ff"); moodT = 0; return; }
  if (!G::cmdr.equip.dock) { msg("No docking computer fitted", "#ff9040", 2); A::sfx("deny"); return; }
  if (w.player.pos.distanceTo(w.S.station.pos) > 120000) { msg("Station out of range", "#ff9040", 2); return; }
  p.dcOn = true; p.dcPhase = 0; p.jump = false;
  msg("Docking computer engaged", "#60ff90", 3); moodT = 0;
}
// the next point to fly to: the goal itself, or a point beside the planet if that is in the way
Vec3 Flight::aroundPlanet(const Vec3& from, const Vec3& goal) {
  Vec3 way = goal - from;
  double k = U::clamp(-from.dot(way) / way.lengthSq(), 0, 1), R = w.S.R;
  Vec3 nearPt = from.addScaled(way, k);
  if (k == 0 || k == 1 || nearPt.length() > R * 1.2) return goal;
  if (nearPt.length() < R * 0.05) nearPt = way.cross(std::fabs(way.y) < 0.9 * way.length() ? UPV : RIGHTV);
  return nearPt.withLength(R * 1.5);
}
void Flight::dockComputer(double dt) {
  Pose &pl = w.player, &st = w.S.station;
  Vec3 ap = st.pos.addScaled(w.S.stationAxis, 3200);
  if (p.dcPhase == 0) {
    double d = ap.distanceTo(pl.pos);
    Vec3 to = aroundPlanet(pl.pos, ap) - pl.pos;
    double leg = to.length();
    to = to.normalized();
    pl.q = pl.q.rotateTowards(Quat::lookAt(Vec3(), to, pl.q.rotate(UPV)), 1.2 * dt);
    bool facing = pl.fwd().dot(to) > 0.95, enemy = false;
    for (auto& e : ents) if (e->alive && isShip(e) && e->pos().distanceTo(pl.pos) < MASSLOCK && e->hostile) enemy = true;
    bool fast = d > 16000 && facing && !enemy;
    p.speed = facing ? std::min(p.max, d * 0.4) : p.max * 0.25;
    if (fast) pl.pos = pl.pos.addScaled(pl.fwd(), std::min({d - 12000, leg, p.max * JUMP_MULT}) * dt);
    if (d < 250) p.dcPhase = 1;
  } else {
    // line up with the slot and roll with the station, then glide in
    Quat target = st.q;
    pl.q = pl.q.rotateTowards(target, 1.6 * dt);
    Vec3 L = st.toLocal(pl.pos);
    L.x *= 1 - std::min(1.0, dt * 2); L.y *= 1 - std::min(1.0, dt * 2);
    pl.pos = st.toWorld(L);
    p.speed = pl.q.angleTo(target) < 0.08 ? std::min(p.max * 0.6, 240.0) : 20;
  }
}

/* ---------- encounters over time ---------- */
void Flight::spawner(double dt) {
  const System& s = sys();
  Vec3 pp = w.player.pos;
  encT -= dt * (p.jump ? 2.5 : 1);
  if (encT > 0) return;
  encT = U::rand(25, 50) * (1.6 - 0.6 * threat());
  bool nearSt = pp.distanceTo(w.S.station.pos) < 30000;
  Vec3 ahead = pp.addScaled(w.player.fwd(), p.jump ? 9000 : 8000) + rv(3000);
  double r = U::random();
  if (nearSt) { if (r < 0.5) encounter("traders", ahead, U::randi(1, 2)); else if (r < 0.75) encounter("police", ahead, 1); else if (G::cmdr.legal >= 50) encounter("hunters", ahead, 1); }
  else {
    double pir = (0.12 + (7 - s.gov) * 0.06) * (0.4 + 0.6 * threat());
    if (r < pir) { if (!encounter("pirates", ahead, pirateGroup(s)).empty() && p.jump) msg("Interdiction! Hostile ships nearby", "#ff6060"); }
    else if (r < pir + 0.25) encounter("traders", ahead, U::randi(1, 2));
    else if (r < pir + 0.4) encounter("rocks", ahead, U::randi(3, 6));
    else if (r < pir + 0.45 && G::cmdr.legal >= 50) encounter("hunters", ahead, U::randi(1, 2));
    else if (r < pir + 0.47 && G::cmdr.killPts > 40) encounter("aliens", ahead, 1);
  }
}

/* ---------- hyperspace ---------- */
void Flight::startHyper(bool galactic) {
  Commander& c = G::cmdr;
  if (p.hyperOn) { p.hyperOn = false; msg("Hyperspace cancelled", "#9ad8ff"); return; }
  if (galactic) {
    if (!c.equip.galactic) { msg("No galactic hyperdrive fitted", "#ff9040", 2); A::sfx("deny"); return; }
    p.hyperOn = true; p.hyper = {3.99, true, -1}; A::sfx("hyperCharge"); msg("Galactic hyperdrive charging", "#ffd060"); return;
  }
  if (c.target < 0 || c.target == c.si) { msg("Select a destination on the star map first (Tab)", "#ff9040", 3); A::sfx("deny"); return; }
  const System& t = galaxy(c.gi)[c.target];
  double dd = dist(sys(), t);
  if (dd > fuelMax()) { msg("Destination out of range", "#ff9040", 2); A::sfx("deny"); return; }
  if (dd > c.fuel) { msg("Not enough fuel", "#ff9040", 2); A::sfx("deny"); return; }
  p.hyperOn = true; p.hyper = {3.99, false, c.target}; A::sfx("hyperCharge");
  msg("Hyperspace to " + t.name, "#ffd060");
}
void Flight::doHyper() {
  Commander& c = G::cmdr; Hyper h = p.hyper;
  p.hyperOn = false; p.jump = false; p.dcOn = false;
  if (h.galactic) { c.equip.galactic = false; c.gi = (c.gi + 1) % 8; c.target = -1; }
  else { const System& t = galaxy(c.gi)[h.target]; c.fuel = std::max(0.0, c.fuel - dist(sys(), t)); c.si = h.target; c.target = -1; }
  c.legal = std::max(0.0, std::floor(c.legal * 0.9) - (c.legal < 50 ? 2 : 0));
  std::string key = std::to_string(c.gi) + ":" + std::to_string(c.si);
  if (std::find(c.visited.begin(), c.visited.end(), key) == c.visited.end()) { c.visited.push_back(key); addScore(25); }
  misjump = !h.galactic && U::random() < 0.025 && threat() >= 0.5;  // (the aliens there are too much for a beginner)
  mode = "jump";
  jumpT = 0; jumpReady = false;
  clearEnts();
  w.sysVisible = w.skyVisible = false;
  A::sfx("hyper"); mood = "calm"; A::playSong("calm"); A::setEngine(0.2, true);
  stationAngry = false;
  if (cb.hyper) cb.hyper([this] { jumpReady = true; });
}
void Flight::updateHyperTunnel(double dt) {
  jumpT += dt;
  double amp = std::min(1.0, jumpT * 2) * (jumpReady && jumpT > 2.6 ? std::max(0.0, 1 - (jumpT - 2.6) * 2) : 1);
  w.setTunnel(1.4 * amp + 0.01, jumpT * 1.5, 0x6a8aff);
  w.updateDust(w.player.pos, w.player.fwd() * (2600 * amp), dt);
  if (jumpReady && jumpT > 3.0) { w.setTunnel(0, 0); begin(misjump ? "misjump" : "hyper"); if (cb.arrived) cb.arrived(); }
}

/* ---------- information for the HUD ---------- */
std::vector<Flight::Blip> Flight::scanner() {
  Pose& pl = w.player;
  Quat inv = pl.q.inverse();
  std::vector<Blip> out;
  for (auto& e : ents) {
    if (!e->alive) continue;
    Vec3 rel = e->pos() - pl.pos;
    if (rel.length() > SCANNER) continue;
    Vec3 l = inv.rotate(rel);
    out.push_back({e, false, l.x, l.y, l.z});
  }
  Vec3 st = w.S.station.pos - pl.pos;
  if (st.length() < SCANNER * 1.5) { Vec3 l = inv.rotate(st); out.push_back({nullptr, true, l.x, l.y, l.z}); }
  return out;
}
// direction to the station (or planet when far) in camera space for the compass
Flight::Compass Flight::compass() {
  Pose& pl = w.player;
  bool station = (w.S.station.pos - pl.pos).length() < w.S.R * 3;
  Vec3 l = pl.q.inverse().rotate((station ? w.S.station.pos : Vec3()) - pl.pos).normalized();
  return {l.x, l.y, l.z, station};
}
}  // namespace SH
