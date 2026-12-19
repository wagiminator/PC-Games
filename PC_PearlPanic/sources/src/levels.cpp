// PEARL PANIC (native): the worlds and levels (js/levels.js). Every level has one or two tracks – a curve the pearls
// roll along from their start to the giant clam – and a spot for the pufferfish.
#include "game.h"

namespace PP {
static const double TAU = 2 * M_PI;

/* ---------- track shapes (lists of points) ---------- */
namespace Paths {
// spiral from radius r0 to r1, starting at angle a0, turning dir (+1 clockwise on screen)
static Pts spiral(double cx, double cy, double r0, double r1, double turns, double a0 = 0, double dir = 1, double sx = 1, double sy = 1) {
  Pts pts;
  int n = (int)std::ceil(turns * 220);
  for (int i = 0; i <= n; i++) {
    double f = (double)i / n, a = a0 + dir * f * turns * TAU, r = r0 + (r1 - r0) * f;
    pts.push_back({cx + std::cos(a) * r * sx, cy + std::sin(a) * r * sy});
  }
  return pts;
}
// a snake of horizontal runs joined by half circles
static Pts snake(int rows, double x0, double x1, double y0, double dy, bool fromRight = false, double lead = 80) {
  Pts pts;
  int dir = fromRight ? -1 : 1;
  double start = fromRight ? x1 + lead : x0 - lead;
  pts.push_back({start, y0});
  for (int r = 0; r < rows; r++) {
    double y = y0 + r * dy, xa = dir > 0 ? x0 : x1, xb = dir > 0 ? x1 : x0;
    for (int k = 0; k <= 40; k++) pts.push_back({xa + (xb - xa) * (k / 40.0), y});
    if (r < rows - 1) {
      double cx = xb, cy = y + dy / 2, rad = dy / 2;
      for (int k = 1; k < 40; k++) { double a = -M_PI / 2 + (k / 40.0) * M_PI; pts.push_back({cx + dir * std::cos(a) * rad, cy + std::sin(a) * rad}); }
    }
    dir = -dir;
  }
  return pts;
}
// a polyline with rounded corners
static Pts rounded(const Pts& ctrl, double rad) {
  Pts pts = {ctrl[0]};
  for (size_t i = 1; i + 1 < ctrl.size(); i++) {
    auto [ax, ay] = ctrl[i - 1];
    auto [bx, by] = ctrl[i];
    auto [cx, cy] = ctrl[i + 1];
    double l1 = std::hypot(bx - ax, by - ay), l2 = std::hypot(cx - bx, cy - by), r = std::min({rad, l1 / 2, l2 / 2});
    std::pair<double, double> p = {bx - ((bx - ax) / l1) * r, by - ((by - ay) / l1) * r}, q = {bx + ((cx - bx) / l2) * r, by + ((cy - by) / l2) * r};
    pts.push_back(p);
    for (int k = 1; k < 12; k++) { double t = k / 12.0, u = 1 - t; pts.push_back({u * u * p.first + 2 * u * t * bx + t * t * q.first, u * u * p.second + 2 * u * t * by + t * t * q.second}); }
    pts.push_back(q);
  }
  pts.push_back(ctrl.back());
  return pts;
}
// a rounded rectangle spiral
static Pts rectSpiral(double cx, double cy, double w0, double h0, double step, double loops, double corner = 60) {
  Pts ctrl;
  double w = w0, h = h0;
  ctrl.push_back({cx - w / 2 - 120, cy - h / 2});
  for (int l = 0; l < loops; l++) {
    ctrl.push_back({cx - w / 2, cy - h / 2}); ctrl.push_back({cx + w / 2, cy - h / 2}); ctrl.push_back({cx + w / 2, cy + h / 2}); ctrl.push_back({cx - w / 2 + step / 2, cy + h / 2});
    w -= step; h -= step;
    ctrl.push_back({cx - w / 2, cy - h / 2 + step / 4});
  }
  return rounded(ctrl, corner);
}
// a spiral with a wavy rim, like a starfish or a flower
static Pts flower(double cx, double cy, double r0, double r1, double turns, double petals, double amp, double a0 = 0, double dir = 1, double sx = 1, double sy = 1) {
  Pts pts;
  int n = (int)std::ceil(turns * 260);
  for (int i = 0; i <= n; i++) {
    double f = (double)i / n, a = a0 + dir * f * turns * TAU, r = (r0 + (r1 - r0) * f) * (1 + amp * std::sin(petals * a));
    pts.push_back({cx + std::cos(a) * r * sx, cy + std::sin(a) * r * sy});
  }
  return pts;
}
static Pts reverse(Pts p) { std::reverse(p.begin(), p.end()); return p; }
// lead-in from off screen to the first point
static Pts lead(const Pts& p, std::pair<double, double> from) { Pts o = {from}; o.insert(o.end(), p.begin(), p.end()); return o; }
}  // namespace Paths

/* ---------- worlds ---------- */
const std::vector<World> WORLDS = {
  {"reef", "Coral Reef", "reef", {"#3cc8e8", "#0a6fa0"}, "#f2d9a0", {"#d98a64", "#a85a3a"}, "coral"},
  {"kelp", "Kelp Forest", "kelp", {"#2aa890", "#0a4a50"}, "#c8c08a", {"#6a8a4a", "#3e5a2a"}, "kelp"},
  {"ruins", "Sunken Ruins", "ruins", {"#3a7ab8", "#0e2e58"}, "#c8b898", {"#9a8a7a", "#5e5246"}, "ruins"},
  {"abyss", "The Abyss", "abyss", {"#123050", "#02060e"}, "#3a3a52", {"#4a4a7a", "#24244a"}, "abyss"},
};

/* ---------- levels ---------- */
std::vector<Level> LEVELS;
void initLevels() {
  using namespace Paths;
  auto& L = LEVELS;
  L.clear();
  auto lv = [&](int world, const char* name, int colors, double speed, double sx, double sy, std::vector<TrackDef> tracks) {
    Level l; l.world = world; l.name = name; l.colors = colors; l.speed = speed; l.sx = sx; l.sy = sy; l.tracks = std::move(tracks);
    L.push_back(l);
  };
  const double PI = M_PI;
  // Coral Reef
  lv(0, "Shallow Spiral", 4, 34, 640, 380, {{[=] { return lead(spiral(640, 380, 330, 120, 1.55, PI, 1, 1.75, 1), {-60, 380}); }, 55}});
  lv(0, "Sea Snake", 4, 36, 640, 625, {{[] { return snake(3, 140, 1140, 120, 150); }, 60}});
  lv(0, "Lagoon Ring", 4, 38, 640, 390, {{[=] { return lead(spiral(640, 390, 300, 170, 1.15, -PI / 2, -1, 1.9, 1), {1340, 90}); }, 65}});
  lv(0, "Starfish Swirl", 5, 34, 640, 390, {{[=] { return lead(flower(640, 390, 320, 130, 1.4, 5, 0.1, PI, 1, 1.7, 1), {-60, 390}); }, 60}});
  lv(0, "Coral Corners", 5, 38, 640, 400, {{[] { return rectSpiral(640, 400, 1080, 560, 190, 1.5); }, 70}});
  // Kelp Forest
  lv(1, "Kelp Curls", 5, 44, 640, 390, {{[] { return lead(spiral(640, 390, 320, 110, 1.9, 0, -1, 1.8, 1), {1340, 390}); }, 80}});
  lv(1, "Swaying Weeds", 5, 44, 640, 120, {{[] { return reverse(snake(3, 150, 1130, 260, 150, false)); }, 80}});
  static const Pts zig = {{-60, 110}, {470, 110}, {490, 230}, {110, 240}, {100, 360}, {460, 370}, {470, 480}, {140, 500}, {150, 615}, {470, 620}};
  lv(1, "Twin Currents", 5, 22, 640, 360, {{[] { return rounded(zig, 60); }, 24}, {[] { Pts m; for (auto [x, y] : zig) m.push_back({1280 - x, 720 - y}); return rounded(m, 60); }, 24}});
  lv(1, "Sea Anemone", 5, 44, 640, 390, {{[] { return lead(flower(640, 390, 320, 110, 1.6, 6, 0.08, 0, -1, 1.75, 1), {1340, 390}); }, 80}});
  lv(1, "The Thicket", 5, 48, 640, 400, {{[] { return rectSpiral(640, 405, 1120, 600, 170, 2); }, 90}});
  // Sunken Ruins
  lv(2, "Temple Steps", 5, 52, 640, 640, {{[] { return snake(4, 130, 1150, 100, 120, true); }, 95}});
  lv(2, "Broken Columns", 6, 24, 640, 390, {{[=] { return lead(spiral(275, 390, 220, 70, 1.6, PI, 1, 1, 1.15), {-60, 390}); }, 24},
                                            {[] { return lead(spiral(1005, 390, 220, 70, 1.6, 0, 1, 1, 1.15), {1340, 390}); }, 24}});
  lv(2, "Mosaic Spiral", 6, 52, 640, 390, {{[=] { return lead(spiral(640, 390, 330, 100, 2.1, PI / 2, 1, 1.8, 1), {640, 780}); }, 100}});
  lv(2, "Old Aqueduct", 6, 27, 640, 390, {{[] { return snake(2, 120, 1160, 110, 120, false); }, 28}, {[] { return snake(2, 120, 1160, 490, 120, true); }, 28}});
  lv(2, "Throne Room", 6, 54, 640, 410, {{[] { return rectSpiral(640, 410, 1140, 600, 150, 2.4, 50); }, 110}});
  // The Abyss
  lv(3, "Deep Whirl", 6, 58, 640, 390, {{[=] { return lead(spiral(640, 390, 340, 95, 2.3, PI, -1, 1.8, 1), {-60, 390}); }, 110}});
  lv(3, "Lantern Trail", 6, 50, 640, 125, {{[] { return snake(4, 120, 1160, 250, 125, false); }, 95}});
  lv(3, "Two Tides", 6, 34, 640, 390, {{[=] { return lead(spiral(640, 390, 330, 150, 0.95, PI, 1, 1.75, 1), {-60, 390}); }, 38},
                                       {[] { return lead(spiral(640, 390, 330, 150, 0.95, 0, 1, 1.75, 1), {1340, 390}); }, 38}});
  lv(3, "Black Star", 6, 56, 640, 390, {{[=] { return lead(flower(640, 390, 305, 95, 1.9, 5, 0.07, PI, -1, 1.8, 1), {-60, 390}); }, 105}});
  lv(3, "The Last Pearl", 6, 62, 640, 410, {{[] { return rectSpiral(640, 410, 1160, 610, 140, 2.7, 50); }, 135}});
}
}  // namespace PP
