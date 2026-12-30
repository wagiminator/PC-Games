// MAGIC SMOKE: making boards, measuring, thinking
#include "board.h"
#include <algorithm>
#include <cstring>
#include <functional>
#include <set>

namespace MS {
std::vector<int> Board::seen(int i) const { const Part& p = parts[i]; if (p.kind == DIODE && p.to >= 0) return {p.to}; return p.links; }
int Board::neighbours(int i) const { int n = 0; for (int k : seen(i)) n += parts[k].bad; return n; }
std::string Board::name(int i) const { static const char* L[] = {"J", "R", "C", "D", "LED", "Q", "U"}; return L[parts[i].kind] + std::to_string(parts[i].no); }
int Board::known() const { int n = 0; for (auto& p : parts) n += p.state == BURNT || p.mark; return n; }
bool Board::done() const { for (auto& p : parts) if (!p.bad && p.state != MEASURED) return false; return true; }

bool Board::measure(int i, std::vector<int>* opened) {
  Part& p = parts[i];
  if (p.state != UNKNOWN) return true;
  p.mark = false;
  if (p.bad) { p.state = BURNT; return false; }
  std::vector<int> todo{i};                      // a part without faulty neighbours opens them by itself
  while (!todo.empty()) {
    int k = todo.back(); todo.pop_back(); Part& q = parts[k];
    if (q.state != UNKNOWN) continue;
    q.state = MEASURED; q.mark = false; if (opened) opened->push_back(k);
    if (neighbours(k) == 0) for (int n : seen(k)) if (parts[n].state == UNKNOWN) todo.insert(todo.begin(), n);
  }
  return true;
}

/* ---------- making ---------- */
// std::shuffle gives another order with every compiler; the board of the day has to be the same for all
template <class V> static void mix(V& v, std::mt19937& g) { for (size_t i = v.size(); i > 1; i--) std::swap(v[i - 1], v[(uint32_t)g() % (uint32_t)i]); }
bool Board::layout(const Size& s, std::mt19937& g) {
  auto rnd = [&](int n) { return (int)(g() % (unsigned)n); };
  cols = s.cols; rows = s.rows; parts.clear();
  std::vector<int> cell(cols * rows, 1);
  auto whole = [&] {
    int start = -1, n = 0; for (int i = 0; i < cols * rows; i++) if (cell[i]) { n++; start = i; }
    std::vector<int> todo{start}, vis(cols * rows, 0); vis[start] = 1; int m = 0;
    while (!todo.empty()) { int c = todo.back(); todo.pop_back(); m++; int x = c % cols, y = c / cols;
      static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}}; for (auto& d : D) { int nx = x + d[0], ny = y + d[1]; if (nx < 0 || ny < 0 || nx >= cols || ny >= rows) continue; int k = ny * cols + nx; if (cell[k] && !vis[k]) { vis[k] = 1; todo.push_back(k); } } }
    return m == n; };
  for (int h = 0, tries = 0; h < s.holes && tries < 200; tries++) { int c = rnd(cols * rows); if (!cell[c]) continue; cell[c] = 0; if (whole()) h++; else cell[c] = 1; }
  std::vector<int> id(cols * rows, -1);
  for (int i = 0; i < cols * rows; i++) if (cell[i]) { id[i] = (int)parts.size(); Part p; p.gx = i % cols; p.gy = i / cols; p.ox = (rnd(201) - 100) / 100.f; p.oy = (rnd(201) - 100) / 100.f; parts.push_back(p); }
  int n = (int)parts.size();
  struct E { int a, b; bool diag; }; std::vector<E> all;
  auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= cols || y >= rows ? -1 : id[y * cols + x]; };
  for (int y = 0; y < rows; y++) for (int x = 0; x < cols; x++) {
    int a = at(x, y), r = at(x + 1, y), d = at(x, y + 1), q = at(x + 1, y + 1);
    if (a >= 0 && r >= 0) all.push_back({a, r, false});
    if (a >= 0 && d >= 0) all.push_back({a, d, false});
    if (rnd(100) < 62) { if (rnd(2)) { if (a >= 0 && q >= 0) all.push_back({a, q, true}); } else if (r >= 0 && d >= 0) all.push_back({r, d, true}); }   // one diagonal per square: nothing crosses
  }
  mix(all, g);
  std::vector<int> root(n); for (int i = 0; i < n; i++) root[i] = i;
  std::function<int(int)> find = [&](int x) { return root[x] == x ? x : root[x] = find(root[x]); };
  std::vector<E> rest;
  auto link = [&](const E& e) { parts[e.a].links.push_back(e.b); parts[e.b].links.push_back(e.a); };
  for (auto& e : all) { int a = find(e.a), b = find(e.b); if (a != b) { root[a] = b; link(e); } else rest.push_back(e); }
  int extra = (int)(n * 0.62f);
  for (auto& e : rest) { if (extra <= 0) break; if (parts[e.a].links.size() > 5 || parts[e.b].links.size() > 5) continue; if (parts[e.a].links.size() + parts[e.b].links.size() > 8 && rnd(3)) continue; link(e); extra--; }
  // what a part is follows from the number of its legs
  std::vector<int> two;
  for (int i = 0; i < n; i++) {
    Part& p = parts[i]; size_t k = p.links.size();
    p.kind = k == 1 ? TESTPOINT : k == 3 ? TRANSISTOR : k >= 4 ? CHIP : RESISTOR;
    if (k == 2) {
      const Part &a = parts[p.links[0]], &b = parts[p.links[1]]; bool straight = a.gx - p.gx == p.gx - b.gx && a.gy - p.gy == p.gy - b.gy;
      p.kind = straight ? RESISTOR : CAPACITOR; two.push_back(i);
    }
  }
  mix(two, g);
  int leds = s.leds, dio = s.diodes;
  for (int i : two) {
    if (parts[i].kind == RESISTOR && dio > 0) { parts[i].kind = DIODE; parts[i].to = parts[i].links[rnd(2)]; dio--; }
    else if (parts[i].kind == CAPACITOR && leds > 0) { parts[i].kind = LED; leds--; }
  }
  if (leds > 0) for (int i : two) if (leds > 0 && parts[i].kind == RESISTOR) { parts[i].kind = LED; leds--; }
  if (leds > 0 || dio > 0) return false;
  int cnt[7] = {}; for (auto& p : parts) p.no = ++cnt[p.kind];
  return true;
}
void Board::make(uint32_t sd, const Size& s) {
  seed = sd; std::mt19937 g(sd * 2654435761u + 17);
  for (int round = 0;; round++) {
    if (!layout(s, g)) continue;
    int n = (int)parts.size();
    for (int tries = 0; tries < 60; tries++) {
      for (auto& p : parts) { p.bad = false; p.state = UNKNOWN; p.mark = false; }
      std::vector<int> o(n); for (int i = 0; i < n; i++) o[i] = i; mix(o, g);
      for (int i = 0; i < s.bad; i++) parts[o[i]].bad = true;
      total = s.bad;
      int start = -1;                                // the customer has already measured one part: a good one without faulty neighbours
      for (int i = s.bad; i < n && start < 0; i++) if (parts[o[i]].kind != LED && parts[o[i]].kind != DIODE && parts[o[i]].links.size() >= 2 && neighbours(o[i]) == 0) start = o[i];
      if (start < 0) continue;
      measure(start, nullptr);
      int open = 0; for (auto& p : parts) open += p.state == MEASURED;
      if (open > n * 2 / 5 && round < 3000) continue;     // too much given away
      int hard = 0;
      if (!solvable(&hard)) continue;
      if (hard < s.hard - (round > 1500) - (round > 3000)) continue;
      return;
    }
  }
}
bool Board::solvable(int* hard) const {
  Board b = *this;
  for (int guard = 0; guard < 200; guard++) {
    if (b.done()) return true;
    Step s = b.think();
    if (s.safe.empty() && s.bad.empty()) return false;
    if (s.level >= 2) ++*hard;
    for (int i : s.bad) b.parts[i].mark = true;
    for (int i : s.safe) b.measure(i, nullptr);
  }
  return false;
}

/* ---------- thinking ---------- */
Step Board::think() const {
  // marks count only where they are right: a hint must not build on a mistake of the player
  int n = (int)parts.size(); Step out;
  auto fault = [&](int i) { return parts[i].state == BURNT || (parts[i].mark && parts[i].bad); };
  auto open = [&](int i) { return parts[i].state == UNKNOWN && !fault(i); };
  struct C { std::vector<int> s; int lo, hi, from; }; std::vector<C> cs;
  int left = total; for (int i = 0; i < n; i++) left -= fault(i);
  for (int i = 0; i < n; i++) if (parts[i].state == MEASURED) {
    C c; c.from = i; int k = neighbours(i);
    int have = 0; for (int q : seen(i)) { if (fault(q)) have++; else if (open(q)) c.s.push_back(q); }
    if (c.s.empty()) continue;
    if (parts[i].kind == LED) { if (k == 0) c.lo = c.hi = 0; else if (have) continue; else { c.lo = 1; c.hi = (int)c.s.size(); } }
    else c.lo = c.hi = k - have;
    std::sort(c.s.begin(), c.s.end()); cs.push_back(c);
  }
  for (auto& c : cs) {
    if (c.hi == 0) { out.safe = c.s; out.from = {c.from}; out.level = 1; return out; }
    if (c.lo == (int)c.s.size()) { out.bad = c.s; out.from = {c.from}; out.level = 1; return out; }
  }
  if (left == 0) { for (int i = 0; i < n; i++) if (open(i)) out.safe.push_back(i); if (!out.safe.empty()) { out.level = 1; return out; } }
  for (auto& a : cs) for (auto& b : cs) if (&a != &b) {               // one reading lies inside or across another
    std::vector<int> only, both; for (int x : b.s) (std::binary_search(a.s.begin(), a.s.end(), x) ? both : only).push_back(x);
    if (both.empty() || only.empty()) continue;
    int amin = std::max(0, a.lo - (int)(a.s.size() - both.size())), amax = std::min((int)both.size(), a.hi);   // faults in the common part
    int lo = b.lo - amax, hi = b.hi - amin;
    if (hi <= 0) { out.safe = only; out.from = {a.from, b.from}; out.level = 2; return out; }
    if (lo >= (int)only.size()) { out.bad = only; out.from = {a.from, b.from}; out.level = 2; return out; }
  }
  // try every arrangement that fits all readings
  std::vector<int> var; { std::set<int> v; for (auto& c : cs) v.insert(c.s.begin(), c.s.end()); var.assign(v.begin(), v.end()); }
  std::vector<int> rest; for (int i = 0; i < n; i++) if (open(i) && !std::binary_search(var.begin(), var.end(), i)) rest.push_back(i);
  int m = (int)var.size(); if (m > 26) return out;
  // neighbouring variables together: the search fails early
  { std::vector<int> ord; std::set<int> in; for (auto& c : cs) for (int x : c.s) if (in.insert(x).second) ord.push_back(x); var = ord; }
  std::vector<int> pos(n, -1); for (int i = 0; i < m; i++) pos[var[i]] = i;
  struct K { std::vector<int> v; int lo, hi; }; std::vector<K> ks; std::vector<std::vector<int>> of(m);
  for (auto& c : cs) { K k; k.lo = c.lo; k.hi = c.hi; for (int x : c.s) { k.v.push_back(pos[x]); of[pos[x]].push_back((int)ks.size()); } ks.push_back(k); }
  std::vector<int> val(m, 0), sum(ks.size(), 0), free_(ks.size()); for (size_t i = 0; i < ks.size(); i++) free_[i] = (int)ks[i].v.size();
  std::vector<char> can0(m, 0), can1(m, 0); bool restFree = false, restFull = false, restMid = false, any = false; long nodes = 0;
  std::function<void(int, int)> go = [&](int i, int used) {
    if (++nodes > 400000 || used > left) return;
    if (i == m) {
      int r = left - used; if (r < 0 || r > (int)rest.size()) return;
      any = true; for (int k = 0; k < m; k++) (val[k] ? can1 : can0)[k] = 1;
      if (r == 0) restFree = true; else if (r == (int)rest.size()) restFull = true; else restMid = true;
      return;
    }
    for (int b = 0; b < 2; b++) {
      bool ok = true; val[i] = b;
      for (int k : of[i]) { sum[k] += b; free_[k]--; }
      for (int k : of[i]) if (sum[k] > ks[k].hi || sum[k] + free_[k] < ks[k].lo) ok = false;
      if (ok) go(i + 1, used + b);
      for (int k : of[i]) { sum[k] -= b; free_[k]++; }
    }
  };
  go(0, 0);
  if (!any || nodes > 400000) return out;
  for (int k = 0; k < m; k++) { if (!can1[k]) out.safe.push_back(var[k]); if (!can0[k]) out.bad.push_back(var[k]); }
  if (!rest.empty() && restFree && !restFull && !restMid) out.safe.insert(out.safe.end(), rest.begin(), rest.end());
  if (!rest.empty() && restFull && !restFree && !restMid) out.bad.insert(out.bad.end(), rest.begin(), rest.end());
  if (!out.safe.empty() || !out.bad.empty()) out.level = 3;
  return out;
}
}  // namespace MS
