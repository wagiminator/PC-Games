// PAPER CRANES: flat folding of a sheet of paper (see fold.h)
#include "fold.h"
#include <algorithm>
#include <cstdio>

namespace Fold {
static const double EPS = 1e-9;

Aff Aff::then(const Aff& o) const {
  // o(this(p))
  Aff r;
  r.a = o.a * a + o.c * b; r.b = o.b * a + o.d * b;
  r.c = o.a * c + o.c * d; r.d = o.b * c + o.d * d;
  r.e = o.a * e + o.c * f + o.e; r.f = o.b * e + o.d * f + o.f;
  return r;
}
Aff Aff::inverse() const {
  double k = det();
  if (std::fabs(k) < 1e-15) return Aff();
  Aff r;
  r.a = d / k; r.b = -b / k; r.c = -c / k; r.d = a / k;
  r.e = -(r.a * e + r.c * f); r.f = -(r.b * e + r.d * f);
  return r;
}
Aff reflect(V2 p0, V2 p1) {
  V2 d = p1 - p0; double l = len(d); d = d * (1 / l);
  // mirror matrix: [[cos2t, sin2t], [sin2t, -cos2t]] with d = (cos t, sin t)
  double c2 = d.x * d.x - d.y * d.y, s2 = 2 * d.x * d.y;
  Aff m; m.a = c2; m.b = s2; m.c = s2; m.d = -c2;
  V2 q = m(p0);
  m.e = p0.x - q.x; m.f = p0.y - q.y;
  return m;
}
Aff rotate(V2 pv, double ang) {
  double c = std::cos(ang), s = std::sin(ang);
  Aff m; m.a = c; m.b = s; m.c = -s; m.d = c;
  V2 q = m(pv);
  m.e = pv.x - q.x; m.f = pv.y - q.y;
  return m;
}
Aff affineOf(const V2 s[3], const V2 t[3]) {
  // solve for the map taking s[i] to t[i]
  V2 u = s[1] - s[0], v = s[2] - s[0], U = t[1] - t[0], V = t[2] - t[0];
  double k = cross(u, v);
  if (std::fabs(k) < 1e-15) return Aff();
  // M * [u v] = [U V]  ->  M = [U V] * inv([u v])
  double i00 = v.y / k, i01 = -v.x / k, i10 = -u.y / k, i11 = u.x / k;
  Aff m;
  m.a = U.x * i00 + V.x * i10; m.c = U.x * i01 + V.x * i11;
  m.b = U.y * i00 + V.y * i10; m.d = U.y * i01 + V.y * i11;
  m.e = t[0].x - (m.a * s[0].x + m.c * s[0].y);
  m.f = t[0].y - (m.b * s[0].x + m.d * s[0].y);
  return m;
}

double Facet::area() const {
  double a = 0;
  for (size_t i = 0; i < cur.size(); i++) a += cross(cur[i], cur[(i + 1) % cur.size()]);
  return std::fabs(a) / 2;
}
V2 Facet::centre() const {
  V2 c;
  for (auto& p : cur) c = c + p;
  return cur.empty() ? c : c * (1.0 / cur.size());
}

std::vector<V2> clip(const std::vector<V2>& poly, const Line& l, int sign) {
  std::vector<V2> out;
  size_t n = poly.size();
  for (size_t i = 0; i < n; i++) {
    V2 a = poly[i], b = poly[(i + 1) % n];
    double sa = sign * l.side(a), sb = sign * l.side(b);
    if (sa >= -EPS) out.push_back(a);
    if ((sa > EPS && sb < -EPS) || (sa < -EPS && sb > EPS)) out.push_back(lerp(a, b, sa / (sa - sb)));
  }
  // drop points that fell onto each other
  std::vector<V2> o2;
  for (auto& p : out) if (o2.empty() || len(p - o2.back()) > 1e-9) o2.push_back(p);
  while (o2.size() > 1 && len(o2.front() - o2.back()) < 1e-9) o2.pop_back();
  return o2;
}
static double polyArea(const std::vector<V2>& p) {
  double a = 0;
  for (size_t i = 0; i < p.size(); i++) a += cross(p[i], p[(i + 1) % p.size()]);
  return std::fabs(a) / 2;
}

Sheet Sheet::square(double s) {
  Sheet sh;
  Facet f;
  double h = s / 2;
  f.cur = {{-h, -h}, {h, -h}, {h, h}, {-h, h}};
  sh.f.push_back(f);
  return sh;
}
int Sheet::topZ() const { int z = 0; for (auto& x : f) z = std::max(z, x.z); return z; }
void Sheet::sortZ() { std::stable_sort(f.begin(), f.end(), [](const Facet& a, const Facet& b) { return a.z < b.z; }); }

bool Sheet::crosses(const Line& l, uint32_t groups) const {
  bool pos = false, neg = false;
  for (auto& x : f) {
    if (!((groups >> x.group) & 1)) continue;
    for (auto& p : x.cur) { double s = l.side(p); if (s > 1e-7) pos = true; if (s < -1e-7) neg = true; }
  }
  return pos && neg;
}

void Sheet::split(const Line& l, uint32_t groups) {
  std::vector<Facet> out;
  for (auto& x : f) {
    if (!((groups >> x.group) & 1)) { out.push_back(x); continue; }
    for (int sg : {1, -1}) {
      Facet y = x;
      y.cur = clip(x.cur, l, sg);
      if (y.cur.size() >= 3 && polyArea(y.cur) > 1e-10) out.push_back(y);
    }
  }
  f.swap(out);
}

bool Sheet::fold(const Line& l, int sign, uint32_t groups, float shadeMoved, int movedGroup) {
  // anything to fold, and anything left in place?
  bool mv = false, st = false;
  for (auto& x : f) {
    if (!((groups >> x.group) & 1)) continue;
    for (auto& p : x.cur) { double s = sign * l.side(p); if (s > 1e-7) mv = true; if (s < -1e-7) st = true; }
  }
  if (!mv || !st) return false;
  int top = topZ();
  std::vector<Facet> keep, moved;
  int maxMovedZ = -1;
  for (auto& x : f) {
    if (!((groups >> x.group) & 1)) { keep.push_back(x); continue; }
    Facet a = x, b = x;
    a.cur = clip(x.cur, l, -sign);  // stays
    b.cur = clip(x.cur, l, sign);   // folds over
    if (a.cur.size() >= 3 && polyArea(a.cur) > 1e-10) keep.push_back(a);
    if (b.cur.size() >= 3 && polyArea(b.cur) > 1e-10) { moved.push_back(b); maxMovedZ = std::max(maxMovedZ, x.z); }
  }
  Aff r = reflect(l.p, l.p + l.d);
  for (auto& m : moved) {
    for (auto& p : m.cur) p = r(p);
    std::reverse(m.cur.begin(), m.cur.end());
    m.map = m.map.then(r);
    // the layer order of the lifted part turns round, and it lies on top of everything
    m.z = top + 1 + (maxMovedZ - m.z);
    m.shade = std::min(0.3f, m.shade + shadeMoved);
    if (movedGroup >= 0) m.group = movedGroup;
    keep.push_back(m);
  }
  f.swap(keep);
  sortZ();
  return true;
}

void Sheet::turnOver(double cx) {
  Aff r = reflect({cx, 0}, {cx, 1});
  int top = topZ();
  for (auto& x : f) {
    for (auto& p : x.cur) p = r(p);
    std::reverse(x.cur.begin(), x.cur.end());
    x.map = x.map.then(r);
    x.z = top - x.z;
  }
  sortZ();
}

void Sheet::turnPart(const std::vector<Line>& region, uint32_t groups, V2 pivot, double ang, int newGroup, bool toBottom) {
  for (auto& l : region) split(l, groups);
  Aff r = rotate(pivot, ang);
  int lo = 0;
  for (auto& x : f) lo = std::min(lo, x.z);
  for (auto& x : f) {
    if (!((groups >> x.group) & 1)) continue;
    V2 c = x.centre();
    bool in = true;
    for (auto& l : region) if (l.side(c) <= 0) in = false;
    if (!in) continue;
    for (auto& p : x.cur) p = r(p);
    x.map = x.map.then(r);
    if (newGroup >= 0) x.group = newGroup;
    if (toBottom) x.z = lo - 100000 + x.z;  // below everything, keeping their own order
  }
  if (toBottom) {
    // renumber: the turned facets below the rest, each set in its old order
    std::vector<std::pair<int, size_t>> order;
    for (size_t i = 0; i < f.size(); i++) order.push_back({f[i].z, i});
    std::stable_sort(order.begin(), order.end());
    for (size_t k = 0; k < order.size(); k++) f[order[k].second].z = (int)k;
  }
  sortZ();
}

void Sheet::bounds(V2& lo, V2& hi) const {
  lo = {1e9, 1e9}; hi = {-1e9, -1e9};
  for (auto& x : f) for (auto& p : x.cur) { lo.x = std::min(lo.x, p.x); lo.y = std::min(lo.y, p.y); hi.x = std::max(hi.x, p.x); hi.y = std::max(hi.y, p.y); }
}

/* ---------- top view ---------- */
static bool inside(const std::vector<V2>& p, V2 q) {
  int s = 0;
  for (size_t i = 0; i < p.size(); i++) {
    double c = cross(p[(i + 1) % p.size()] - p[i], q - p[i]);
    int k = c > 1e-12 ? 1 : c < -1e-12 ? -1 : 0;
    if (k == 0) continue;
    if (s == 0) s = k; else if (k != s) return false;
  }
  return true;
}
TopView topView(const Sheet& s, int res) {
  TopView t;
  V2 lo, hi;
  s.bounds(lo, hi);
  if (hi.x < lo.x) return t;
  t.w = (int)std::ceil((hi.x - lo.x) * res - 1e-6);
  t.h = (int)std::ceil((hi.y - lo.y) * res - 1e-6);
  t.w = std::max(1, t.w); t.h = std::max(1, t.h);
  t.c.assign((size_t)t.w * t.h, 0);
  std::vector<const Facet*> order;
  for (auto& x : s.f) order.push_back(&x);
  std::stable_sort(order.begin(), order.end(), [](const Facet* a, const Facet* b) { return a->z < b->z; });
  for (auto* x : order) {
    V2 a{1e9, 1e9}, b{-1e9, -1e9};
    for (auto& p : x->cur) { a.x = std::min(a.x, p.x); a.y = std::min(a.y, p.y); b.x = std::max(b.x, p.x); b.y = std::max(b.y, p.y); }
    int x0 = std::max(0, (int)std::floor((a.x - lo.x) * res)), x1 = std::min(t.w - 1, (int)std::ceil((b.x - lo.x) * res));
    int y0 = std::max(0, (int)std::floor((a.y - lo.y) * res)), y1 = std::min(t.h - 1, (int)std::ceil((b.y - lo.y) * res));
    uint8_t col = x->back() ? 2 : 1;
    for (int yy = y0; yy <= y1; yy++)
      for (int xx = x0; xx <= x1; xx++) {
        V2 q{lo.x + (xx + 0.5) / res, lo.y + (yy + 0.5) / res};
        if (inside(x->cur, q)) t.c[(size_t)yy * t.w + xx] = col;
      }
  }
  return t;
}
uint64_t TopView::hash() const {
  uint64_t h = 1469598103934665603ull;
  auto mix = [&](uint64_t v) { h ^= v; h *= 1099511628211ull; };
  mix((uint64_t)w); mix((uint64_t)h);
  for (uint8_t v : c) mix(v);
  return h;
}
int TopView::diff(const TopView& o) const {
  if (w != o.w || h != o.h) return std::max(w * h, o.w * o.h);
  int n = 0;
  for (size_t i = 0; i < c.size(); i++) n += c[i] != o.c[i];
  return n;
}

Line gridLine(int orient, int k) {
  double v = k / 4.0;
  static const double R = 1 / std::sqrt(2.0);
  switch (orient & 3) {
    case 0: return {{v, 0}, {0, 1}};
    case 1: return {{0, v}, {1, 0}};
    case 2: return {{v / 2, v / 2}, {R, -R}};
    default: return {{v / 2, -v / 2}, {R, R}};
  }
}
std::string moveCode(const Move& m) { char b[32]; std::snprintf(b, sizeof b, "%d,%d,%d", m.orient, m.k, m.sign); return b; }
}  // namespace Fold
