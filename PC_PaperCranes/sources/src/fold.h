// PAPER CRANES: flat folding of a sheet of paper. The sheet is a set of convex facets, each with its place on the table
// (cur), the affine map from the original sheet to that place (so that the paper's pattern stays on the paper), the side
// that faces up, a layer and a group. A valley fold along a line lifts everything on one side over onto the other side,
// mirrored and on top. No SDL here: the puzzle generator (tools/gen_puzzles.cpp) uses this file on its own.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace Fold {
struct V2 {
  double x = 0, y = 0;
  V2() = default;
  V2(double x_, double y_) : x(x_), y(y_) {}
  V2 operator+(V2 o) const { return {x + o.x, y + o.y}; }
  V2 operator-(V2 o) const { return {x - o.x, y - o.y}; }
  V2 operator*(double k) const { return {x * k, y * k}; }
};
inline double dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline double cross(V2 a, V2 b) { return a.x * b.y - a.y * b.x; }
inline double len(V2 a) { return std::sqrt(dot(a, a)); }
inline V2 lerp(V2 a, V2 b, double t) { return a + (b - a) * t; }

// x' = a*x + c*y + e, y' = b*x + d*y + f (the canvas' order)
struct Aff {
  double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
  V2 operator()(V2 p) const { return {a * p.x + c * p.y + e, b * p.x + d * p.y + f}; }
  Aff then(const Aff& o) const;   // first this, then o
  Aff inverse() const;
  double det() const { return a * d - b * c; }
};
Aff reflect(V2 p0, V2 p1);         // mirror across the line through p0 and p1
Aff rotate(V2 pivot, double ang);  // turn about pivot (radians, y down: positive turns clockwise on the screen)
Aff affineOf(const V2 src[3], const V2 dst[3]);

// a directed fold line: points with side() > 0 are on its left (the side that folds when side = +1)
struct Line {
  V2 p, d;  // a point and the unit direction
  double side(V2 q) const { return cross(d, q - p); }
  V2 foot(V2 q) const { return p + d * dot(q - p, d); }
  static Line through(V2 a, V2 b) { V2 d = b - a; double l = len(d); return {a, d * (1 / l)}; }
};

struct Facet {
  std::vector<V2> cur;   // convex polygon on the table
  Aff map;               // original sheet -> table
  int z = 0;             // layer, larger is on top
  int group = 0;         // which part of the model (origami: front/back half, legs ...)
  float shade = 0;       // darker for flaps deep inside, lighter for those on top
  bool back() const { return map.det() < 0; }  // the back of the paper faces up
  double area() const;
  V2 centre() const;
};

struct Sheet {
  std::vector<Facet> f;
  // a square sheet of side s, centred on the origin
  static Sheet square(double s = 1);
  // the folding: parts with sign * line.side() > eps fold over (mirrored, on top). Only facets in `groups`
  // (bit mask of group numbers, ~0 = all) take part. Returns false if nothing or everything would fold.
  bool fold(const Line& l, int sign, uint32_t groups = ~0u, float shadeMoved = 0.06f, int movedGroup = -1);
  // split the facets of `groups` along the line (both parts stay where they are); used before turning parts
  void split(const Line& l, uint32_t groups = ~0u);
  bool crosses(const Line& l, uint32_t groups = ~0u) const;  // facets on both sides
  void turnOver(double cx = 0);  // turn the whole sheet over around the vertical line x = cx
  // turn the facets of `groups` whose middle lies on the positive side of every line in `region` about pivot; they get
  // `newGroup` (unless -1) and go to the bottom of the layers (inside reverse folds: between the layers, behind)
  void turnPart(const std::vector<Line>& region, uint32_t groups, V2 pivot, double ang, int newGroup, bool toBottom);
  void bounds(V2& lo, V2& hi) const;
  void sortZ();
  int topZ() const;
};

// clip a convex polygon to the half plane sign * l.side(q) >= 0
std::vector<V2> clip(const std::vector<V2>& poly, const Line& l, int sign);

/* ---------- the top view, for comparing a folded sheet with a puzzle's goal ---------- */
// cells: 0 empty, 1 the front of the paper, 2 the back. The grid starts at the lower-left of the sheet's bounds
// (so that the same shape in another place counts as the same), cell size 1/res.
struct TopView {
  int w = 0, h = 0;
  std::vector<uint8_t> c;
  uint64_t hash() const;
  int diff(const TopView& o) const;  // cells that differ (shapes of other sizes: all cells)
};
TopView topView(const Sheet& s, int res = 32);

/* ---------- the fold lines of the puzzles: | — / \ on a grid of quarters ---------- */
// orientation 0: x = k/4, 1: y = k/4, 2: x + y = k/4 ("/"), 3: x - y = k/4 ("\"); the sheet spans -0.5 .. 0.5
Line gridLine(int orient, int k);
struct Move { int orient = 0, k = 0, sign = 1; };
std::string moveCode(const Move& m);  // "o,k,s"
}  // namespace Fold
