// STARHAUL (native): flying in space - player controls, ships and their AI, lasers, missiles, ECM, energy bomb,
// collisions, docking (by hand or by computer), in-system jump drive, hyperspace, fuel scooping, mining and encounters
// (counterpart of flight.js, line by line and in double precision)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "state.h"
#include "world.h"

namespace SH {
struct Ent;
using EntP = std::shared_ptr<Ent>;
// who: nobody, the player or a ship
struct Who {
  enum Kind { None, Player, Ship } kind = None;
  EntP e;
  Who() = default;
  Who(Kind k) : kind(k) {}
  Who(const EntP& p) : kind(p ? Ship : None), e(p) {}
  bool player() const { return kind == Player; }
  explicit operator bool() const { return kind != None; }
};
struct Ent {
  std::string type, role, good;
  const ShipDef* def = nullptr;
  std::shared_ptr<Body> mesh;
  Vec3& pos() { return mesh->pos; }
  Quat& quat() { return mesh->q; }
  double speed = 0, shields = 0, energy = 0, eMax = 0, r = 0, t = 0, cool = 0, skill = 0, life = 0, flash = 0, retarget = 0, spawnT = 6, breakT = 0;
  enum { Cruise, Attack, Break, Flee } state = Cruise;
  int missiles = 0, qty = 1, dock = 0;  // dock: a trader waits beside the lane of the station (0), flies to the lane (1), glides into the slot (2)
  bool hostile = false, ecm = false, alive = true, goStation = false, hasDest = false;
  Who target, aggro, owner;
  Euler turn;
  Vec3 spin, drift, dest, breakDir;
};
struct SpawnOpt {
  const Quat* quat = nullptr;
  std::string role, good;
  double speed = -1, skill = -1, life = 0;
  int qty = 1;
  bool hostile = false, hasDrift = false, ecm = false;
  Vec3 drift;
  Who target, owner;
};

class Flight {
 public:
  explicit Flight(World& world) : w(world) {}
  World& w;
  struct Hyper { double t; bool galactic; int target; };
  struct PlayerState {
    double speed = 0, max = 0, shF = 0, shA = 0, shMax = 0, energy = 0, eMax = 0, laserT = 0, cabinT = 20, alt = 1e9;
    double rp = 0, rr = 0, ry = 0, cool = 0, flash = 0, legalT = 0, scoopT = 0, ecmT = 0;
    bool jump = false, dcOn = false, alive = true, overheat = false, fireHeld = false, hyperOn = false;
    int dcPhase = 0;
    Hyper hyper{0, false, -1};
    EntP lock;
  };
  bool hasP = false;
  PlayerState p;
  std::vector<EntP> ents;
  int view = 0;
  std::string mode = "title", mood;
  double time = 0, bombFlash = 0;
  struct { std::function<void()> dock, arrived, death, escape; std::function<void(std::function<void()>)> hyper; } cb;
  bool dead() const { return deadOn; }
  bool pod() const { return podOn; }

  void resetPlayer();
  void clearEnts();
  void begin(const std::string& how);  // launch, hyper or misjump
  void setView(int v);
  void update(double dt);
  EntP spawn(const std::string& type, const Vec3& pos, const SpawnOpt& o = {});
  std::vector<EntP> encounter(const std::string& kind, const Vec3& center, int n);

  // information for the HUD
  struct Blip { EntP e; bool station; double x, y, z; };
  std::vector<Blip> scanner();
  struct Compass { double x, y, z; bool station; };
  Compass compass();
  void toggleDockComputer();
  void startHyper(bool galactic);
  double threat() const;
  int maxFoes() const;  // enemies at the same time
  int foes() const;

 private:
  double encT = 0, launchFx = 0, arriveFx = 0, shotT = 0, calmT = 0, since = 0, moodT = 0;
  bool stationAngry = false, waltz = false, misjump = false;
  bool deadOn = false, deadSecond = false, deadDone = false;
  double deadT = 0; Vec3 deadPos, deadDir;
  bool podOn = false, podBoom = false;
  double podT = 0; Vec3 podVel; std::shared_ptr<Body> podMesh;
  double jumpT = 0; bool jumpReady = false;
  Vec3 camBase;

  int pirateGroup(const System& s);
  void dockTrader(const EntP& e, double dt);
  void updateMood(double dt);
  void removeEnt(const EntP& e);
  void autopilot(double dt);
  void controls(double dt);
  void updatePlayer(double dt);
  bool massLocked();
  void toggleJump();
  void firePlayerLaser();
  struct Hit { EntP ent; bool station = false; Vec3 point; explicit operator bool() const { return ent || station; } };
  Hit rayHit(const Vec3& o, const Vec3& d, double range);
  void lockTarget();
  void fireMissile();
  void npcMissile(const EntP& e, const Who& target);
  void ecm(bool byPlayer);
  void energyBomb();
  void escapePod();
  void updatePod(double dt);
  void hurt(double amount, const Vec3* from, bool internal = false);
  void die();
  void updateDead(double dt);
  void crash(const std::string& what);
  void damageEnt(const EntP& e, double dmg, const Who& by, const Laser* laser);
  void crime(double n, const char* text);
  void nearStationAlert(const std::string& role);
  void stationHit();
  void destroyEnt(const EntP& e, const Who& by, const Laser* laser = nullptr);
  void dropCanister(const Vec3& pos, const std::string& good, int qty);
  void updateEnts(double dt);
  struct Aim { bool ok = false, isPlayer = false; EntP ent; Vec3 pos, vel; double r = 0; };
  Aim targetOf(const EntP& e);
  void chooseTarget(const EntP& e);
  void shipAI(const EntP& e, double dt);
  void steer(const EntP& e, const Vec3& dir, double dt);
  void npcShoot(const EntP& e, const Aim& T, double ang, double d);
  void missileAI(const EntP& e, double dt);
  void collisions(double dt);
  void stationCollide(double dt);
  void bounceStation(const Vec3& L, const std::string& text);
  void docked();
  Vec3 aroundPlanet(const Vec3& from, const Vec3& goal);
  void dockComputer(double dt);
  void spawner(double dt);
  void doHyper();
  void updateHyperTunnel(double dt);
};
Vec3 rv(double s);  // a random vector, every part between -s and s
}  // namespace SH
