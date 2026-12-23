// STARHAUL (native): the 3D world - star systems (planet, rings, moons, sun, sky, station), space dust, laser beams,
// explosions and the hyperspace tunnel, and the renderer (counterpart of world.js, planet.js and post.js)
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "galaxy.h"
#include "math3.h"
#include "ships.h"

namespace SH {
// the scene of a star system, as far as the game rules need it
struct Scene {
  const System* sys = nullptr;
  double R = 0, sunR = 0, stationSpin = 0;
  Vec3 sunDir, sunPos, stationAxis;
  Pose station;
  Pose planet;          // the turning ball
  Euler planetTurn;
  double cloudTurn = 0;
  bool ready = false;
};
// the camera sits in the player's ship or free in space
struct Camera {
  bool onPlayer = false;
  Vec3 pos;
  Quat q;
};

class World {
 public:
  bool headless = false;                                // no graphics card: rules only
  Scene S;
  Camera cam;
  Pose player;                                          // the player's ship (its place is needed for the camera)
  std::shared_ptr<Body> playerShip;                     // drawn in the chase view
  std::vector<std::shared_ptr<Body>> bodies;            // everything else that flies
  bool sysVisible = true, skyVisible = true, playerVisible = true;
  double shake = 0;

  bool init(const std::string& dataDir);
  void shutdown();
  // window size in points, pixels of the 3D view per point, 0 FAST, 1 NICE, 2 ULTRA
  void resize(double w, double h, double k, int quality);
  int width() const { return w3; }
  int height() const { return h3; }

  // loads the pictures of a system in the background; then is called when the scene is ready
  void buildSystem(const System& s, std::function<void()> then);
  bool loading() const { return (bool)onReady; }
  void poll();                                          // once per frame: takes over what has been loaded
  void waitReady();                                     // test runs

  void add(const std::shared_ptr<Body>& b) { bodies.push_back(b); }
  void remove(const std::shared_ptr<Body>& b);
  void beam(const Vec3& from, const Vec3& to, uint32_t color, double width = 1.4, double life = 0.09, bool flash = true);
  void explode(const Vec3& pos, double size, double shake = 0, bool rock = false);
  void spark(const Vec3& pos, uint32_t color, double size = 20);
  void setTunnel(double amp, double t, uint32_t color = 0);
  void updateDust(const Vec3& camPos, const Vec3& vel, double flowDt = 0);
  void update(double dt, double time);

  void render(double clock);                            // the scene into the 3D picture
  // the ship in the shipyard: into a picture of its own of w x h pixels
  void renderPreview(const std::string& ship, double angle, int w, int h, double clock);
  // the 3D picture (and the preview at x, y, w, h in pixels) into the window of ow x oh pixels
  void compose(int ow, int oh, bool show3D, const double* previewRect);
  // the menus on top: premultiplied pixels, blue first; only what has changed goes to the graphics card
  void overlay(const uint8_t* px, int w, int h, int stride);
  void readBack(std::vector<uint8_t>& rgba, int w, int h);              // test runs

  Pose cameraWorld() const;
  // place of a point on the screen: x, y in -1..1, z above 1 means behind the camera or too far
  Vec3 project(const Vec3& p) const;
  double aspect = 16.0 / 9;

 private:
  struct Gfx;
  std::shared_ptr<Gfx> g;
  std::function<void()> onReady;
  int w3 = 0, h3 = 0;
  double winW = 1280;
  void setupScene(const System& s);
};
}  // namespace SH
