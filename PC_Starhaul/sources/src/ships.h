// STARHAUL (native): ship classes and equipment, and the low-poly models of ships, station, rocks and canisters with
// their lights (counterpart of ships.js). Models face -Z, +Y is up. Drawing is done by world.cpp.
#pragma once
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "math3.h"

namespace SH {
struct Laser { std::string id, name; double dmg, cool, heat; uint32_t color; std::string snd; int price, tech; bool mining; };
struct Equip { std::string id, name; int price, tech; std::string laser, desc; };
// speed in units/s, roll/pitch in rad/s, shields/energy in points, fuel in light years
struct ShipDef { std::string id, name, role; int price, cargo; double speed, roll, pitch, shields, energy; int missiles; double fuel, size, kill, bounty; };
extern const std::vector<Laser> LASERS;
extern const std::vector<Equip> EQUIP;
extern const std::vector<ShipDef> SHIPS;
extern const std::vector<std::string> PLAYER_SHIPS;
const ShipDef& ship(const std::string& id);
const Laser& laser(const std::string& id);

// something that flies: which model, where it is, and what its lights need to know
struct Body : Pose {
  std::string type;
  double scale = 1, thrust = 1, reach = 1;
  bool visible = true;
  // rocks have a shape of their own inside: uneven scale and a turn
  Vec3 rockScale{1, 1, 1};
  Quat rockTurn;
};
// a new body of a type (buildShip); rocks take five random numbers
std::shared_ptr<Body> buildShip(const std::string& type);

/* ---------- model data, as read from data/models ---------- */
struct MeshData {
  std::vector<float> pos;       // x y z
  std::vector<float> nor;       // x y z
  std::vector<float> uv;        // u v
  std::vector<float> col;       // r g b (missile, escape pod, docking slot)
  std::vector<uint32_t> idx;
  double radius = 0;            // of the bounding sphere around center
  Vec3 center;
  void bounds();
};
// one light of a ship or of the station. Kinds: 0 engine flame (follows the thrust), 1 position light (flashes),
// 2 siren (red and blue), 3 steady, 4 running light, 5 beacon
struct Light { Vec3 p; double size; uint32_t color; int kind; double ph = 0, k = 1, len = 0; };
struct ModelInfo { std::string id; double s = 1, w = 0; bool mirrored = false; std::vector<std::array<double, 4>> engines; };
bool loadModels(const std::string& dir);
const std::vector<ModelInfo>& modelList();
const MeshData& modelMesh(const std::string& id);            // also "missile", "pod" and "slot"
const std::vector<Light>& modelLights(const std::string& type);  // also "station"
}  // namespace SH
