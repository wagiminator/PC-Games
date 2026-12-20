// PAPER CRANES: makes the folding puzzles (data/puzzles.txt).
// A puzzle is a short sequence of valley folds along the lines of the quarter grid; its goal is the top view of the
// result. A sequence is kept only if the result shows both sides of the paper, covers a fair part of the sheet, looks
// different from all puzzles so far and cannot be reached with fewer folds (breadth-first search over all folds).
// Build: g++ -O2 -std=c++17 -I../src gen_puzzles.cpp ../src/fold.cpp -o gen_puzzles ; run: ./gen_puzzles > ../data/puzzles.txt
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
#include <unordered_set>
#include <vector>
#include "fold.h"
using namespace Fold;

static std::vector<Move> movesOf(const Sheet& s) {
  std::vector<Move> out;
  V2 lo, hi;
  s.bounds(lo, hi);
  for (int o = 0; o < 4; o++) {
    // range of k that can cross the sheet
    double a, b;
    if (o == 0) { a = lo.x; b = hi.x; }
    else if (o == 1) { a = lo.y; b = hi.y; }
    else if (o == 2) { a = lo.x + lo.y; b = hi.x + hi.y; }
    else { a = lo.x - hi.y; b = hi.x - lo.y; }
    for (int k = (int)std::floor(a * 4) - 1; k <= (int)std::ceil(b * 4) + 1; k++) {
      Line l = gridLine(o, k);
      if (!s.crosses(l)) continue;
      for (int sg : {1, -1}) out.push_back({o, k, sg});
    }
  }
  return out;
}
// the whole state, for the search (layers and the hidden parts included)
static uint64_t stateKey(const Sheet& s) {
  std::vector<std::vector<long long>> fs;
  int rank = 0;
  for (auto& f : s.f) {
    std::vector<long long> v;
    v.push_back(f.back());
    v.push_back(rank++);
    std::vector<std::pair<long long, long long>> pts;
    for (auto& p : f.cur) pts.push_back({std::llround(p.x * 1e5), std::llround(p.y * 1e5)});
    auto mn = std::min_element(pts.begin(), pts.end()) - pts.begin();
    std::rotate(pts.begin(), pts.begin() + mn, pts.end());
    for (auto& q : pts) { v.push_back(q.first); v.push_back(q.second); }
    fs.push_back(v);
  }
  uint64_t h = 1469598103934665603ull;
  for (auto& v : fs) for (long long x : v) { h ^= (uint64_t)x; h *= 1099511628211ull; }
  return h;
}
// can the goal be reached in fewer than n folds? (the size of the shape is compared first, the top view only if it fits;
// the last level is only tested, not kept)
static bool shorter(const TopView& goal, double gw, double gh, int n) {
  if (n <= 1) return false;
  std::vector<Sheet> level{Sheet::square()};
  std::unordered_set<uint64_t> seen{stateKey(level[0])};
  for (int d = 1; d < n; d++) {
    std::vector<Sheet> next;
    bool last = d == n - 1;
    for (auto& s : level)
      for (auto& m : movesOf(s)) {
        Sheet t = s;
        if (!t.fold(gridLine(m.orient, m.k), m.sign)) continue;
        V2 lo, hi; t.bounds(lo, hi);
        if (std::fabs(hi.x - lo.x - gw) < 1e-6 && std::fabs(hi.y - lo.y - gh) < 1e-6 && topView(t).diff(goal) == 0) return true;
        if (last) continue;
        uint64_t k = stateKey(t);
        if (seen.insert(k).second) next.push_back(std::move(t));
      }
    level.swap(next);
  }
  return false;
}

int main(int argc, char** argv) {
  std::mt19937 rng(argc > 1 ? std::atoi(argv[1]) : 7);
  struct P { int n; std::vector<Move> mv; double score; };
  std::vector<P> out;
  std::vector<TopView> used;
  // 12 puzzles each with 2, 3, 4 and 5 folds
  int want[6] = {0, 0, 12, 12, 12, 12};
  for (int n = 2; n <= 5; n++) {
    int got = 0, tries = 0;
    std::vector<P> cand;
    while (got < want[n] * 3 && tries < 20000) {
      tries++;
      Sheet s = Sheet::square();
      std::vector<Move> seq;
      bool ok = true;
      for (int i = 0; i < n && ok; i++) {
        auto ms = movesOf(s);
        if (ms.empty()) { ok = false; break; }
        Move m = ms[rng() % ms.size()];
        Sheet t = s;
        if (!t.fold(gridLine(m.orient, m.k), m.sign)) { ok = false; break; }
        s = t; seq.push_back(m);
      }
      if (!ok) continue;
      TopView tv = topView(s);
      int front = 0, back = 0;
      for (uint8_t c : tv.c) { front += c == 1; back += c == 2; }
      double vis = (front + back) / 1024.0;
      if (vis < 0.16 || vis > 0.72) continue;
      if (front < 0.08 * (front + back) || back < 0.08 * (front + back)) continue;
      bool dup = false;
      for (auto& u : used) if (u.diff(tv) < 6) dup = true;
      if (dup) continue;
      { V2 lo, hi; s.bounds(lo, hi); if (shorter(tv, hi.x - lo.x, hi.y - lo.y, n)) continue; }
      // prefer shapes with some character: many cells on the outline, a balanced mix of the two sides
      int edge = 0;
      for (int y = 0; y < tv.h; y++)
        for (int x = 0; x < tv.w; x++) {
          uint8_t c = tv.c[(size_t)y * tv.w + x];
          if (!c) continue;
          for (int k = 0; k < 4; k++) {
            int xx = x + (k == 0) - (k == 1), yy = y + (k == 2) - (k == 3);
            uint8_t o = xx < 0 || yy < 0 || xx >= tv.w || yy >= tv.h ? 0 : tv.c[(size_t)yy * tv.w + xx];
            if (o != c) { edge++; break; }
          }
        }
      double score = edge / std::sqrt((double)(front + back)) + 4 * std::min(front, back) / (double)(front + back) + (rng() % 100) / 200.0;
      used.push_back(tv);
      cand.push_back({n, seq, score});
      got++;
      std::fprintf(stderr, "n=%d got %d (tries %d)\n", n, got, tries);
    }
    std::sort(cand.begin(), cand.end(), [](const P& a, const P& b) { return a.score > b.score; });
    if ((int)cand.size() > want[n]) cand.resize(want[n]);
    // easier-looking first within the group
    std::sort(cand.begin(), cand.end(), [](const P& a, const P& b) { return a.score < b.score; });
    for (auto& c : cand) out.push_back(c);
  }
  std::printf("# PAPER CRANES puzzles: par, then the folds of one solution (orientation,k,side); made by tools/gen_puzzles.cpp\n");
  for (auto& p : out) {
    std::printf("%d", p.n);
    for (auto& m : p.mv) std::printf(" %s", moveCode(m).c_str());
    std::printf("\n");
  }
  return 0;
}
