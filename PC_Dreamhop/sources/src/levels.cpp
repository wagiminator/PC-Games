// DREAMHOP (native): the five worlds and fifteen levels (counterpart of levels.js).
// A level is laid out from left to right with a small builder: g = ground, gap, up/dn = slopes, T = tiles by
// character, E = things and enemies. Heights count upwards from the ground (1 = standing on it).
#include <cstring>
#include "rules.h"

namespace DH {
const std::vector<std::string> Levels::WORLDS = {"Patchwork Meadow", "Crystal Caverns", "Sugar Hills", "The Toy Room", "Nightmare Sky"};

// characters of the level builder
static int CH(char ch) {
  static const char* K = ".#SB?P!hu=^~w/\\abcd%RQ><HI&vXYZVC";
  static const int V[] = {T::AIR, T::ROCK, T::STONE, T::BRICK, T::GEMB, T::POW, T::SURP, T::HGEM, T::HUP, T::ONE, T::SPIKE, T::LIQ, T::WATER, T::UP, T::DOWN, T::UA, T::UB, T::DA, T::DB,
                          T::CRUMB, T::RED, T::BLUE, T::CONVR, T::CONVL, T::VINE, T::ICE, T::JELLY, T::SPIKED, T::BEATA, T::BEATB, T::GLOW, T::VBLOCK, T::CLOUD};
  const char* p = std::strchr(K, ch);
  return p && ch ? V[p - K] : 0;
}

// options of a thing or a zone, written like O().ty("v").A(110).per(4)
struct O {
  Ent e;
  double max_ = 0, fx_ = 0, fy_ = 0;
#define NUM(n) O& n(double v) { e.n = v; return *this; }
#define INT(n) O& n(double v) { e.n = (int)v; return *this; }
#define STR(n) O& n(const std::string& v) { e.n = v; return *this; }
  NUM(A) NUM(per) NUM(ph) NUM(R) NUM(w0) NUM(v) NUM(L) NUM(x1) NUM(y1) NUM(a) NUM(da) NUM(dx) NUM(dy) NUM(trig) NUM(ly) NUM(span) NUM(dur) NUM(sc) NUM(g)
  INT(n) INT(i) INT(dir) STR(sk) STR(ty) STR(to) STR(txt) STR(mode) STR(fn)
#undef NUM
#undef INT
#undef STR
  O& lock(int v) { e.lock = v; return *this; }
  O& seg(const std::vector<std::pair<int, int>>& s) { e.seg = s; return *this; }
  O& max(double v) { max_ = v; return *this; }
  O& fx(double v) { fx_ = v; return *this; }
  O& fy(double v) { fy_ = v; return *this; }
};

struct Builder {
  int h, gr, sec_ = 0, star = 0;
  std::vector<std::vector<uint8_t>> cols;
  struct Late { int c, r, id; };
  std::vector<Late> late;
  std::vector<Ent> ents;
  std::vector<Zone> zones;
  std::map<std::string, std::pair<double, double>> marks;
  std::vector<Room> rooms;
  Room cur;
  static constexpr int NONE = -1000, DEF = -100000;

  Builder(int h_, int ground) : h(h_), gr(ground) { cur.y1 = h; }
  int x() const { return (int)cols.size(); }
  void col(int top, int id = 0, int liqRow = NONE, int liqId = 0) {
    std::vector<uint8_t> c(h, 0);
    if (top != NONE) for (int r = std::max(0, top); r < h; r++) c[r] = T::ROCK;
    if (id) c[top] = (uint8_t)id;
    if (liqRow != NONE) for (int r = liqRow; r < h; r++) c[r] = (uint8_t)liqId;
    cols.push_back(std::move(c));
  }
  Builder& sec() { sec_ = x(); return *this; }
  Builder& to(int r) { gr = r; return *this; }
  Builder& by(int d) { gr -= d; return *this; }
  // n columns of ground; top tile other than rock on request
  Builder& g(int n, const char* id = nullptr) { sec_ = x(); for (int i = 0; i < n; i++) col(gr, id ? CH(id[0]) : 0); return *this; }
  Builder& gap(int n, const char* liq = nullptr, int dep = 1) { sec_ = x(); for (int i = 0; i < n; i++) { if (liq) col(NONE, 0, gr + dep, CH(liq[0])); else col(NONE); } return *this; }
  Builder& up(int n) { sec_ = x(); for (int i = 0; i < n; i++) { gr--; col(gr, T::UP); } return *this; }
  Builder& dn(int n) { sec_ = x(); for (int i = 0; i < n; i++) { col(gr, T::DOWN); gr++; } return *this; }
  Builder& gu(int n) { sec_ = x(); for (int i = 0; i < n; i++) { gr--; col(gr, T::UA); col(gr, T::UB); } return *this; }
  Builder& gd(int n) { sec_ = x(); for (int i = 0; i < n; i++) { col(gr, T::DA); col(gr, T::DB); gr++; } return *this; }
  // a string of tiles; g = gem, * = golden star, k = spring, o = checkpoint
  Builder& T(int dx, double up, const std::string& str, int G = DEF, int X = DEF) {
    if (G == DEF) G = gr;
    if (X == DEF) X = sec_;
    for (int i = 0; i < (int)str.size(); i++) {
      char ch = str[i];
      if (ch == ' ' || ch == '.') continue;
      if (ch == 'g') E("gem", dx + i, up, O(), G, X);
      else if (ch == '*') E("star", dx + i, up, O().i(star++), G, X);
      else if (ch == 'k') E("spring", dx + i, up, O(), G, X);
      else if (ch == 'o') E("check", dx + i, up, O(), G, X);
      else late.push_back({X + dx + i, G - (int)up, CH(ch)});
    }
    return *this;
  }
  Builder& R(int dx, int up, int w, int hh, const char* ch) { for (int j = 0; j < hh; j++) T(dx, up + j, std::string(ch).empty() ? "" : std::string(w, ch[0])); return *this; }
  // clears tiles: absolute rows
  Builder& cut(int dx, int n, int r0, int r1, int id = T::AIR) { for (int i = 0; i < n; i++) for (int r = r0; r <= r1; r++) late.push_back({sec_ + dx + i, r, id}); return *this; }
  Builder& E(const char* k, double dx, double up, const O& opt = O(), int G = DEF, int X = DEF) {
    Ent e = opt.e;
    e.k = C::kindOf(k);
    e.x = ((X == DEF ? sec_ : X) + dx) * TS + TS / 2; e.y = ((G == DEF ? gr : G) - up + 1) * TS;
    ents.push_back(std::move(e));
    return *this;
  }
  Builder& E(const char* k, std::initializer_list<double> dx, double up, const O& opt = O()) { for (double d : dx) E(k, d, up, opt); return *this; }
  // gems on an arc or in a line
  Builder& arc(int dx, double up, int n, double hi) {
    for (int i = 0; i < n; i++) { double f = n > 1 ? i / (double)(n - 1) : 0.5; Ent e; e.k = K_gem; e.x = (sec_ + dx + i) * TS + 32; e.y = (gr - up + 1) * TS - std::sin(f * U::PI) * hi * TS; ents.push_back(std::move(e)); }
    return *this;
  }
  Builder& plat(double dx, double up, O opt, int G = DEF, int X = DEF) { if (!opt.e.w0) opt.e.w0 = 150; return E("plat", dx, up, opt, G, X); }
  Builder& ceil(int dx, int n, int rows, int id = T::ROCK) { for (int i = 0; i < n; i++) for (int r = 0; r < rows; r++) late.push_back({sec_ + dx + i, r, id}); return *this; }
  Builder& zone(const char*, int dx, int n, int up0, int up1, const O& opt) { Zone z{(sec_ + dx) * TS, (sec_ + dx + n) * TS, (gr - up1 + 1) * TS, (gr - up0 + 1) * TS}; z.fx = opt.fx_; z.fy = opt.fy_; z.max = opt.max_; zones.push_back(z); return *this; }
  // gusts that come and go
  void zoneGust(int dx, int n) { Zone z{(x() + dx) * TS, (x() + dx + n) * TS, (gr - 9) * TS, (gr + 1) * TS}; z.fx = -110; z.per = 3.6; z.duty = 0.45; zones.push_back(z); }
  Builder& mark(const std::string& name, int dx, int up) { marks[name] = {(sec_ + dx) * TS + 32, (gr - up + 1) * TS}; return *this; }
  Builder& trig(double dx, const char* fn) { return E("trig", dx, 1, O().fn(fn)); }
  Builder& tip(double dx, const char* txt) { return E("sign", dx, 1, O().txt(txt)); }
  // closes the current room with a solid wall and starts another one that can only be reached through a burrow or door
  Builder& room(int r) { cur.x1 = x(); rooms.push_back(cur); for (int i = 0; i < 24; i++) col(0); cur = Room(); cur.x0 = x(); cur.y1 = h; cur.side = true; gr = r; return *this; }
  void done(Level& lv) {
    for (auto& l : late) if (l.c >= 0 && l.c < x() && l.r >= 0 && l.r < h) cols[l.c][l.r] = (uint8_t)l.id;  // tiles may lie ahead of the ground laid so far
    cur.x1 = x(); rooms.push_back(cur);
    lv.w = x(); lv.h = h; lv.map.assign((size_t)lv.w * h, 0);
    for (int c = 0; c < lv.w; c++) for (int r = 0; r < h; r++) lv.map[(size_t)r * lv.w + c] = cols[c][r];
    lv.ents = std::move(ents); lv.zones = zones; lv.marks = marks; lv.rooms = rooms; lv.stars = star;
  }
};
static void arenaEnt(Builder& o, int n, int X, int w, int r) {
  Ent e;
  e.k = K_arena; e.x = X * TS; e.y = r * TS; e.n = n; e.x0a = X * TS; e.x1a = (X + w) * TS; e.fy = r * TS;
  for (int q = 0; q < r; q++) e.wall.push_back({X + w, q});
  o.ents.push_back(std::move(e));
}
// the arena of a boss: a wall on the right that breaks afterwards; behind it stands the bed
static void arena(Builder& o, int n, int w = 22) {
  o.g(4).T(1, 1, "o").g(w);
  const int X = o.x() - w, r = o.gr;
  o.g(1).R(0, 1, 1, r, "S");
  arenaEnt(o, n, X, w, r);
  o.g(12).E("bed", 6, 1, O().lock(1)).arc(1, 2, 4, 1);
}

// 1-1
static void L0(LevelDef& def, Level& lv) {
  Builder o(24, 19);
  o.g(16).tip(4, "WALK with the arrow keys - JUMP with SPACE or UP. Hold it to jump higher!").T(9, 1, "g.g.g").g(12).T(4, 4, "?B?").E("bug", 9, 1);
  o.gap(3).arc(0, 2, 3, 1.4).g(15).tip(2, "Bump the golden blocks from below.").T(5, 4, "BPB").E("snail", 10, 1).T(12, 1, "g.g");
  o.up(2).g(5).arc(0, 1, 5, 0).E("bug", 3, 1).up(2).g(7).E("bee", 5, 4).T(2, 4, "?h?").dn(4).g(8).E("burrow", 5, 1, O().to("cellar")).tip(3, "Rabbit holes lead to secret places: press DOWN.").mark("cellarBack", 6, 1);
  o.gap(2).g(3).gap(3).T(0, 3, "===").arc(0, 4, 3, 0).g(9).E("frog", 6, 1).T(3, 4, "?!");
  // the vine to the clouds
  o.g(12).T(1, 1, "o").T(5, 4, "BVB").T(8, 2, "==").tip(3, "Some blocks hide a magic beanstalk...").E("bug", 10, 1);
  o.T(-1, 14, "CCCC").T(4, 14, "CCCCC").T(11, 14, "CCC").T(16, 13, "CCCC").T(22, 14, "CCCCCC").T(30, 15, "CCC").E("bee", 18, 15, O().span(200)) ;
  // Bertha: the hill wakes up
  const int bx = o.x(); o.to(20).g(44).E("bertha", 6, 1, O().x1((bx + 37) * TS)).R(12, 1, 22, 1, "^").arc(13, 6, 6, 1).arc(24, 7, 7, 2).E("bee", {20, 30}, 6, O().A(30));
  o.T(12, 12, "CCCC").T(20, 13, "CC*CC").T(18, 14, "gg.gg.gg", 20);
  o.to(19).g(10).T(3, 1, "o").T(6, 4, "?P?").E("hedge", 9, 1).tip(1, "Do not jump on anything prickly!");
  o.gap(4).plat(1.5, 1, O().ty("v").A(110).per(4)).g(5).by(2).g(4).E("bug", 1, 1).by(2).g(6).T(1, 4, "???").E("snail", 4, 1).gap(3).g(4).dn(4).g(3).E("bug", 1, 1).gap(4).T(1, 3, "==").arc(0, 4, 4, 1).T(2, 6, "*");
  o.g(10).E("frog", 5, 1).T(4, 4, "B?B").by(1).g(3).by(1).g(3).by(1).g(3).T(1, 4, "g").g(1).to(19).g(12).E("bed", 7, 1).arc(0, 4, 5, -1);
  o.room(19).g(26).ceil(0, 26, 9).mark("cellar", 2, 3).R(6, 1, 12, 1, "g").R(7, 2, 10, 1, "g").T(8, 4, "?B?B?B?").T(12, 7, "*").T(10, 5, "=====").E("bug", 15, 1).E("burrow", 22, 1, O().to("cellarBack"));
  o.done(lv);
}

// 1-2
static void L1(LevelDef& def, Level& lv) {
  Builder o(22, 17);
  o.g(14).tip(4, "Sheep are wonderful trampolines. Hold JUMP to bounce higher!").E("spring", 10, 1, O().sk("sheep").v(1750)).arc(8, 6, 5, 1);
  o.by(4).g(8).E("bug", {4, 6}, 1).to(17).g(8).E("spring", 2, 1, O().sk("sheep").v(1750)).E("snail", 6, 1).gap(5).plat(2, 1, O().ty("h").A(60).per(3.4).w0(130)).g(5).T(2, 4, "P").E("hedge", 3, 1);
  // a staircase of sheep on haystacks
  o.gap(3).T(0, 1, "SSS").E("spring", 1, 2, O().sk("sheep").v(1500)).gap(3).T(0, 4, "SSS").E("spring", 1, 5, O().sk("sheep").v(1650)).gap(4).T(1, 7, "SSS").arc(1, 9, 3, 0).T(2, 11, "*").gap(3);
  o.g(12).T(1, 1, "o").E("frog", {6, 10}, 1).T(5, 4, "?!?");
  // the stampede
  o.tip(3, "The flock is coming! Ride on their backs.").g(4); const int n = 38; o.gap(n); for (int i = 0; i < 9; i++) o.plat(-3, 1, O().ty("loop").L((n + 6) * TS).v(215).ph((i * (n + 6) * TS) / 9).A(46).w0(120).sk("sheep"));
  o.arc(3, 4, 6, 1).arc(14, 5, 6, 1).arc(26, 4, 6, 1).E("bee", {12, 24}, 5, O().A(70).span(150)).T(18, 7, "*").T(17, 4, "===");
  o.g(10).T(2, 1, "o").E("bug", {6, 8}, 1).T(4, 4, "B?B").gu(3).g(4).E("hedge", 2, 1).gd(3).g(4).E("burrow", 2, 1, O().to("barn")).mark("barnBack", 3, 1);
  // second herd, two decks high
  o.gap(26); for (int i = 0; i < 6; i++) { o.plat(-3, 1, O().ty("loop").L(32 * TS).v(190).ph(i * 32 * TS / 6).A(30).w0(120).sk("sheep")); o.plat(-3, 4, O().ty("loop").L(32 * TS).v(260).ph(i * 32 * TS / 6 + 90).A(30).w0(120).sk("sheep")); } o.arc(6, 8, 12, 1);
  // over the moon
  o.g(12).T(1, 1, "o").tip(4, "Ready to jump over the moon?").E("spring", 8, 1, O().v(2500)); o.T(9, 11, "CCC").T(14, 13, "CCCC").T(15, 15, "g*g").gap(8).T(1, 9, "CCC").arc(4, 5, 4, 1).g(6).E("snail", 3, 1).g(12).E("frog", 2, 1).E("bed", 8, 1);
  o.room(17).g(24).ceil(0, 24, 6).mark("barn", 2, 4).E("spring", {6, 10, 14}, 1, O().sk("sheep").v(1650)).arc(4, 5, 14, 2).R(5, 7, 12, 1, "g").E("burrow", 21, 1, O().to("barnBack"));
  o.done(lv);
}

// 1-3
static void L2(LevelDef& def, Level& lv) {
  Builder o(26, 21);
  auto mill = [&](double dx, double up, double R, double per, int n = 4) -> Builder& { o.E("mill", dx, up, O().R(R).per(per).n(n)); for (int i = 0; i < n; i++) o.plat(dx, up, O().ty("circ").R(R).per(per).ph((i * U::PI * 2) / n).w0(130).sk("sail")); return o; };
  o.g(12).tip(4, "Windmill sails carry you round - jump off at the right moment.").gap(9); mill(4, 1, 190, 9); o.arc(2, 6, 5, 1).g(8).E("bug", 5, 1).T(3, 4, "?P?");
  o.gap(16); mill(4, 2, 210, 8); mill(11, 4, 210, -9); o.T(7, 8, "g*g").by(3).g(8).E("hedge", 5, 1).T(2, 1, "o");
  // updraughts
  o.tip(4, "The wind blows upwards here. Just let yourself be carried!").gap(5).zone("wind", 0, 5, -6, 9, O().fy(-9000).max(-600)).arc(1, 5, 3, 0).by(6).g(5).E("bee", 2, 4, O().span(150)).T(1, 4, "??").gap(6).zone("wind", 0, 6, -12, 6, O().fy(-9000).max(-520)).g(4).to(21).gap(3).g(9).E("frog", 5, 1).E("snail", 7, 1);
  // gusts that come and go
  o.gap(3).g(4).gap(3).g(4).T(1, 4, "!").gap(3); o.sec(); o.zoneGust(-17, 17); o.g(10).T(2, 1, "o").E("bee", {6, 9}, 3);
  o.gap(12); mill(5.5, 3, 260, 10, 6); o.arc(3, 9, 6, 1).T(5, 12, "*").by(2).g(6).E("bug", {2, 4}, 1).dn(2).g(5).T(1, 4, "B?B").E("hedge", 3, 1);
  // three little mills in a row over the abyss
  o.gap(24); mill(3.5, 0, 170, 6, 3); mill(11, 2, 170, -6, 3); mill(18.5, 0, 170, 6, 3); o.arc(9, 7, 5, 0).T(11, 9, "*").g(6);
  arena(o, 0); o.done(lv);
}

// 2-1
static void L3(LevelDef& def, Level& lv) {
  Builder o(20, 15);
  o.g(14).ceil(0, 14, 4).tip(4, "It is dark in here. Touch the lanterns!").E("lamp", 9, 1).g(10).ceil(0, 10, 5).E("bug", 6, 1).T(2, 4, "?P");
  o.gap(8).ceil(0, 8, 4).T(0, 1, "ZZ.ZZ.ZZ").arc(1, 3, 6, 1).g(8).ceil(0, 8, 5).E("lamp", 2, 1).E("miner", 6, 1).tip(1, "Crystal bridges are only solid while the lanterns glow.");
  o.gap(11).ceil(0, 11, 3).T(1, 1, "ZZ").T(4, 3, "ZZ").T(7, 5, "ZZ").T(9, 8, "*").T(7, 9, "Z").arc(4, 5, 2, 0).by(3).g(9).ceil(0, 9, 3).E("bat", {3, 6}, 8).T(2, 1, "o").E("crab", 6, 1);
  // stalactites and crumbling ground
  o.gap(12).ceil(0, 12, 3).T(0, 1, "%%%.%%%.%%%%").E("stal", {2, 6, 10}, 7).arc(1, 3, 10, 0).g(6).ceil(0, 6, 4).E("lamp", 3, 1).to(15).gap(3).ceil(0, 3, 4).g(10).ceil(0, 10, 6).E("miner", 6, 1).T(3, 4, "B?!B").E("burrow", 2, 1, O().to("vault")).mark("vaultBack", 3, 1);
  // the shaft: up by light only
  o.g(3).ceil(0, 3, 2).T(1, 1, "o").g(10).ceil(0, 10, 1).cut(0, 10, 1, 14).E("lamp", 1, 1).T(4, 3, "ZZZ").T(7, 5, "ZZ").T(3, 7, "ZZZ").E("lamp", 4, 8, O().dur(9)).T(7, 9, "ZZZ").E("bat", 6, 12).by(9).g(8).ceil(0, 8, 1).E("crab", 5, 1).T(2, 3, "gg");
  o.to(15).gap(4).ceil(0, 4, 1).g(8).ceil(0, 8, 5).E("bat", {2, 5}, 8).E("lamp", 4, 1).gap(14).ceil(0, 14, 3).plat(1.5, 1, O().ty("h").A(40).per(3).sk("rock")).T(5, 2, "ZZ").plat(9, 3, O().ty("v").A(90).per(3.6).sk("rock")).T(12, 3, "ZZ").arc(4, 5, 9, 1).T(9, 8, "*").g(8).ceil(0, 8, 5).T(2, 1, "o").E("miner", 6, 1);
  // the great crystal
  o.g(6).ceil(0, 6, 5).trig(4, "bright").E("deco", 5, 1, O().sk("crystal").sc(1.5)).g(8).E("deco", 4, 1, O().sk("arch").sc(1.6)).gap(18).T(1, 1, "ZZZ").T(6, 3, "ZZZ").T(11, 5, "ZZZ").T(15, 3, "ZZ").arc(2, 3, 2, 0).arc(6, 5, 3, 0).arc(11, 7, 3, 0).g(16).E("deco", 3, 1, O().sk("crystal").sc(1.3)).E("crab", 6, 1).E("bed", 12, 1);
  o.room(15).g(20).ceil(0, 20, 6).mark("vault", 2, 4).E("lamp", 4, 1).T(6, 3, "ZZZ").T(10, 5, "ZZZ").R(6, 4, 3, 2, "g").R(10, 6, 3, 2, "g").T(14, 7, "Z*Z").T(15, 5, ".").E("burrow", 17, 1, O().to("vaultBack"));
  o.done(lv);
}

// 2-2
static void L4(LevelDef& def, Level& lv) {
  Builder o(26, 17);
  o.g(16).ceil(0, 16, 5).E("miner", 10, 1).T(5, 4, "?P?").g(8).E("cart", 3, 1).tip(1, "All aboard! JUMP over the holes.");
  o.g(14).arc(6, 1, 6, 0).gd(4).g(6).gap(3).arc(0, 3, 3, 1).g(10).arc(3, 1, 4, 0).gap(4).arc(0, 3, 4, 1).g(8).E("bug", 5, 1).gu(5).g(6).E("bat", 5, 5).gap(4).g(6).T(2, 1, "S").T(2, 3, "g").g(9).T(4, 1, "S").T(4, 3, "g");
  // upper and lower track
  o.g(8).E("check", 3, 1, O().mode("cart")).up(3).g(3).gap(4).arc(0, 3, 4, 1).g(7).to(o.gr + 3).g(4).T(-6, 7, "======").T(0, 7, "==").T(-3, 8, "g*g").gap(5).arc(0, 3, 5, 1).g(10).ceil(1, 10, 10).E("stal", {4, 8}, 9).gd(3).g(7).T(3, 1, "SS").T(3, 4, "gg");
  // the great trestle: hops over missing rails
  o.gap(3).g(4).gap(3).g(4).gap(4).g(5).arc(0, 2, 5, 0).gap(4).g(4).gap(3).g(9).E("bat", 5, 6).gu(6).g(5).E("check", 2, 1, O().mode("cart"));
  // the leap of faith
  o.up(3).g(2).gap(13).zone("wind", 0, 12, -2, 9, O().fy(-3300).max(-420)).arc(0, 5, 13, 3).T(6, 9, "*").by(-4).g(8).gap(4).g(4).gap(4).g(5).dn(4).g(6).T(2, 1, "S").g(6).T(1, 1, "S").T(5, 1, "S").gap(4).arc(0, 3, 4, 1).g(8).gd(2).g(8).E("bat", {2, 6}, 5).gap(4).T(0, 5, "gg*g").g(8).T(3, 1, "SS").gap(4).g(10).E("cartend", 7, 1);
  o.to(o.gr).g(14).E("bed", 9, 1);
  o.done(lv);
}

// 2-3
static void L5(LevelDef& def, Level& lv) {
  Builder o(30, 8);
  o.g(10).tip(3, "SWIM with the arrow keys - JUMP gives you a push.").E("bug", 7, 1);
  // the lake: walls of rock with passages
  auto W = [&](int n, int bed, int (*hill)(int) = nullptr) { o.sec(); o.gap(n, "w", 1); for (int i = 0; i < n; i++) o.cut(i, 1, bed - (hill ? hill(i) : 0), o.h - 1, T::ROCK); };
  W(16, 26, [](int i) { return i > 11 ? (i - 11) * 2 : 0; }); o.arc(4, -4, 6, -3).E("nib", 9, -8).T(3, -12, "gggg").T(12, -5, "");
  W(5, 16); o.cut(0, 5, 9, 11, T::WATER).E("jellyf", 2, -4, O().A(130));
  W(18, 27); o.cut(3, 2, 9, 19, T::ROCK).cut(9, 2, 16, 27, T::ROCK).cut(14, 2, 9, 20, T::ROCK).E("jellyf", {7, 12}, -12, O().A(200)).E("nib", 6, -15).R(4, -15, 3, 2, "g").T(16, -5, "*").arc(9, -4, 4, 1);
  // the current
  W(22, 27); o.cut(0, 22, 9, 19, T::ROCK).zone("wind", 0, 22, -19, -11, O().fx(420)).R(3, -14, 5, 1, "g").R(11, -16, 6, 1, "g").E("jellyf", {9, 18}, -14, O().A(120));
  W(6, 28); o.cut(0, 6, 9, 10, T::ROCK).T(2, -20, "").R(2, -8, 2, 3, "g");
  // an island with a checkpoint
  W(6, 27); o.g(9).T(3, 1, "o").T(5, 4, "?P!").E("crab", 7, 1);
  // the maze
  W(26, 28); o.cut(3, 2, 9, 21, T::ROCK).cut(5, 7, 20, 21, T::ROCK).cut(8, 8, 14, 15, T::ROCK).cut(16, 2, 9, 24, T::ROCK).cut(20, 2, 13, 28, T::ROCK).E("nib", {9, 13}, -10).E("jellyf", {6, 18, 23}, -14, O().A(190)).T(10, -11, "g*g").R(6, -16, 4, 1, "g").R(18, -6, 2, 5, "g");
  // riding the bubbles up
  W(12, 28); o.cut(0, 4, 13, 28, T::ROCK).zone("wind", 7, 3, -22, -1, O().fy(-1500).max(-700)).R(8, -16, 1, 9, "g").E("nib", 6, -12);
  o.g(6).T(2, 1, "o").by(3).g(6).E("miner", 4, 1).T(2, 4, "?h?").gap(4).plat(1.5, 1, O().ty("fall").sk("rock")).g(4);
  W(10, 20); o.T(5, -7, "*").R(2, -6, 2, 2, "g"); o.g(4);
  arena(o, 1); o.done(lv);
}

// 3-1
static void L6(LevelDef& def, Level& lv) {
  Builder o(42, 9);
  o.g(12).tip(4, "Icing is slippery: whoosh down the slopes and bowl everybody over!").T(7, 1, "ggg").dn(8).g(4).E("gummy", {1, 3}, 1).g(8).E("gummy", {2, 5}, 1).T(3, 4, "?P?");
  o.up(2).g(3).dn(10).g(6).E("loop", 4, 1, O().R(190)).arc(1, 7, 7, 0).g(12).E("sour", 9, 1).T(4, 1, "g.g.g");
  // ramp over the chocolate
  o.up(2).gap(9, "~", 3).arc(0, 4, 9, 2).by(-2).g(8).T(3, 1, "o").E("lolly", 6, 1);
  o.by(3).g(6).T(0, 4, "B?B").by(3).g(6).E("muffin", 4, 1).by(3).g(5).T(1, 1, "&").T(1, 7, "g").T(1, 9, "g").T(3, 9, "=====").T(5, 10, "g*g");
  o.dn(12).g(3).up(3).gap(8, "~", 6).arc(0, 5, 8, 2).by(-3).g(8).E("gummy", {2, 4, 6}, 1);
  // jelly over chocolate
  o.gap(3, "~", 2).T(1, 0, "&").gap(4, "~", 2).T(2, 0, "&").gap(5, "~", 2).T(3, 0, "&").arc(-8, 6, 12, 1).E("donut", 0, 7, O().span(260)).g(10).T(2, 1, "o").E("sour", 7, 1).T(5, 4, "?!?");
  // geysers of hot chocolate
  o.gap(20, "~", 1); for (int i = 0; i < 4; i++) o.plat(2 + i * 5, 0.25, O().ty("gey").A(214).per(4).ph(i * 1.1).w0(140).sk("choc")); o.arc(2, 6, 16, 1).T(17, 8, "*");
  o.g(5).by(3).g(5).E("lolly", 3, 1).by(3).g(5).by(3).g(6).T(2, 1, "o").tip(3, "Two loops in a row? Hold on tight!");
  o.dn(11).g(5).E("loop", 3, 1, O().R(200)).arc(0, 7, 7, 0).dn(4).g(5).E("loop", 3, 1, O().R(170)).g(4).E("gummy", {0, 2}, 1).up(3).gap(10, "~", 6).arc(0, 2, 10, 2).T(5, 4.5, "*").by(-3).g(20).E("bed", 14, 1).arc(3, 1, 8, 0);
  o.done(lv);
}

// 3-2
static void L7(LevelDef& def, Level& lv) {
  Builder o(24, 16);
  o.g(16).tip(5, "Did the ground just shake...?").T(8, 1, "g.g.g").E("deco", 3, 1, O().sk("cake").sc(1)).g(10).T(3, 4, "?P?").E("gummy", 7, 1).g(8);
  const int gx = o.x(); o.E("gob", -26, 1, O().trig((gx - 3) * TS).x1(0).ly(0)); const size_t gob = o.ents.size() - 1;
  o.g(10).arc(2, 1, 6, 0).E("sour", 8, 1).gap(3).arc(0, 3, 3, 1).g(7).by(1).g(5).T(2, 3, "BB").by(2).g(5).E("gummy", 3, 1).gap(3).g(7).T(2, 1, "S").T(2, 3, "g").to(o.gr + 2).g(8).T(2, 4, "?B?").E("muffin", 6, 1);
  o.gap(12, "~", 3).T(0, 0, "%%%%%%%%%%%%").arc(1, 2, 10, 0).g(6).T(2, 1, "o").gu(3).g(4).E("gummy", 2, 1).gap(4).arc(0, 3, 4, 1).g(6).T(1, 1, "k").T(3, 1, "SSS").T(3, 2, "SSS").T(4, 7, "*").gd(4).g(8).E("sour", 5, 1).T(2, 4, "g.g");
  o.gap(4).T(1, 2, "==").g(6).by(3).g(5).T(3, 4, "g").to(o.gr + 3).gap(3).g(8).T(3, 1, "SS").T(3, 4, "gg").g(5).T(1, 1, "o").by(2).g(4).by(2).g(4).by(2).g(5).E("gummy", 3, 1).dn(6).g(6).gap(5).arc(0, 3, 5, 1).g(6).E("muffin", 4, 1).gap(9, "~", 3).T(0, 0, "%%%%%%%%%").g(8).T(3, 1, "S").T(3, 3, "g").T(6, 5, "*").T(5, 3, "==");
  o.gap(3).g(5).gap(4).g(6);
  const int e = o.x(); o.gap(9, "~", 4).T(0, 0, "%%%%%%%%%"); o.ents[gob].x1 = (e + 1.5) * TS; o.ents[gob].ly = (o.gr + 4) * TS;
  o.g(10).T(2, 1, "o").E("lolly", 8, 1).T(4, 4, "???").g(6).E("donut", 3, 4, O().span(200)).gap(4, "~", 3).plat(1.5, 1, O().ty("h").A(50).per(3)).g(6).by(3).T(5, 6, "*").g(5).E("sour", 3, 1).to(16).g(14).E("bed", 9, 1);
  o.done(lv);
}

// 3-3
static void L8(LevelDef& def, Level& lv) {
  const int H = 92; Builder o(H, H - 5); def.rise.y = (H + 4) * TS; def.rise.start = (H - 14) * TS; def.rise.end = 15 * TS;
  // walls left and right, everything in between is climbing: rows are counted from the bottom
  o.g(2).cut(0, 2, 0, H - 1, T::ROCK).g(20).tip(4, "Up, up, up - and do not look down.").T(12, 1, "gg"); const int X = o.x() - 20; o.sec();
  auto P = [&](int c, int up, const char* s) { o.T(c, up, s, H - 5, X); };
  auto Q = [&](const char* k, double c, double up, const O& q = O()) { o.E(k, c, up, q, H - 5, X); };
  auto PL = [&](double c, double up, const O& q) { o.plat(c, up, q, H - 5, X); };
  P(3, 3, "SSSS"); P(9, 5, "===="); P(15, 4, "SSS"); P(15, 8, "SSSS"); P(8, 9, "SSSS"); Q("gummy", 10, 10); P(2, 11, "===="); P(3, 13, "gg"); P(9, 13, "?P?"); P(8, 9, "SSSS"); P(1, 14, "SSS"); P(6, 16, "SSSSS"); P(14, 17, "===="); P(15, 19, "gg");
  PL(9, 20, O().ty("h").A(190).per(5).w0(190)); P(1, 21, "SSS"); Q("lolly", 1, 22); P(5, 23, "&&&"); P(10, 23, "==="); P(9, 28, "===="); P(9, 30, "gggg"); P(14, 25, "SSSS"); P(17, 26, "o"); P(2, 27, "SSS");
  P(1, 31, "SSSS"); P(7, 33, "SSSS"); P(13, 34, "%%%%"); P(17, 37, "SS"); P(17, 38, "*"); P(10, 37, "===="); Q("donut", 8, 40, O().span(300)); P(4, 39, "SSS"); P(1, 42, "==="); P(6, 44, "SSSS"); Q("gummy", 8, 45); P(12, 46, "==="); P(16, 48, "SSS"); P(17, 49, "o");
  PL(8, 50, O().ty("v").A(130).per(4.6).w0(190)); P(12, 51, "==="); P(2, 53, "SSSS"); Q("muffin", 4, 54); P(8, 54, "%%%%"); P(13, 56, "SSS"); P(15, 58, "&&&"); P(11, 60, "==="); P(15, 64, "==="); P(10, 63, "===="); P(10, 65, "g*gg"); P(4, 62, "SSS"); P(1, 65, "===");
  PL(6, 68, O().ty("circ").R(150).per(8).w0(190).ph(0)); PL(6, 68, O().ty("circ").R(150).per(8).w0(190).ph(U::PI)); P(12, 69, "SSSS"); P(17, 72, "SS"); P(18, 73, "o"); P(9, 73, "===="); P(3, 74, "SSS"); P(1, 77, "SSS"); P(2, 80, "*"); P(5, 79, "==");
  // the roof: arena on top
  const int r0 = H - 5 - 81; o.sec(); for (int c = 6; c < 20; c++) o.T(c, 81, "S", H - 5, X); P(6, 81, "=="); P(8, 82, "o"); o.sec();
  o.to(r0 + 0); o.g(4); o.T(1, 1, "o"); const int w = 21, X2 = o.x(); o.g(w); o.g(1).R(0, 1, 1, r0, "S"); 
  arenaEnt(o, 2, X2, w, r0); o.g(12).E("bed", 6, 1, O().lock(1));
  o.done(lv); lv.rooms = {Room{0, 22, 0, H, false, true}, Room{0, lv.w, 0, r0 + 4}}; lv.topRow = r0 + 1;
}

// 4-1
static void L9(LevelDef& def, Level& lv) {
  Builder o(24, 17);
  o.g(14).tip(4, "Red and blue blocks swap places every time you jump!").T(9, 1, "g.g").gap(3).T(0, 0, "QQQ").arc(0, 2, 3, 1).g(5).gap(2).T(0, 0, "RR").g(3).gap(3).T(0, 0, "QQQ").g(8).E("mouse", 5, 1).T(3, 4, "?P?");
  o.gap(12); o.T(1, 0, "QQ").T(4, 1, "RR").T(7, 2, "QQ").T(10, 3, "RR").arc(1, 3, 11, 2).by(3).g(6).E("soldier", 4, 1).g(6).T(1, 1, "o").T(3, 4, "B!B");
  // the toy train
  o.tip(3, "Tschu-tschu! Climb on the train.").to(17).gap(32).plat(2, 2, O().ty("lift").x1((o.x() - 4) * TS).y1(0).v(235).w0(380).sk("train")); o.ents.back().y1 = o.ents.back().y;
  o.arc(6, 4, 6, 1).T(12, 5, "SS").T(12, 6, "SS").T(19, 3, "S").E("plane", {16, 24}, 6).arc(18, 6, 4, 1).T(25, 5, "SS").T(25, 9, "*").T(24, 7, "====");
  o.by(1).g(8).T(2, 1, "o").E("ball", 6, 1).gap(3).T(0, 0, "RRR").T(0, 1, "...").g(3).R(1, 1, 1, 3, "Q").T(2, 1, "").g(5).E("mouse", 3, 1).R(4, 1, 1, 3, "R").g(5);
  // cannons
  o.tip(2, "Climb into the cannon - and JUMP when it points where you want.").E("cannon", 4, 1, O().a(0.95).dx(13 * TS).dy(-2 * TS)).gap(34).E("cannon", 12, 3, O().a(0.97).da(0.32).dx(12 * TS).dy(-2 * TS)).E("cannon", 24, 5, O().a(0.85).dx(12 * TS).dy(2 * TS)).arc(3, 5.4, 7, 0.9).arc(15, 7.6, 7, 1.2).T(18, 13, "*").by(2).g(10).T(3, 1, "o").E("soldier", 8, 1).T(4, 4, "B??B");
  // a ladder of blocks
  o.gap(5).T(1, 1, "RR").T(3, 3, "QQ").by(5).g(5).E("ball", 3, 1).to(17).gap(10).T(0, 3, "QQ").T(3, 2, "RR").T(6, 1, "QQ").T(8, 0, "RR").arc(1, 5, 8, -1).g(8).E("mouse", {4, 6}, 1).gap(8).T(0, 0, "QQ").T(3, 0, "RR").T(6, 0, "QQ").T(3, 4, "QQ").T(3, 6, "*").g(16).E("soldier", 5, 1).E("bed", 11, 1);
  o.done(lv);
}

// 4-2
static void L10(LevelDef& def, Level& lv) {
  Builder o(12, 9);
  auto c = [&](int n, int k = 2) { o.ceil(0, n, k); };
  o.g(12); c(12); o.tip(3, "Jump into the pink arrow. Trust me.").E("flip", 9, 4, O().g(-1)).g(8, "."); c(8); o.cut(2, 6, 9, 11).R(3, 3, 1, 1, "");
  o.gap(10); c(10); o.arc(1, 5, 8, 0).T(4, 6, "v").E("bug", 0, 1); o.ents.pop_back();
  o.g(8); c(8); o.E("flip", 3, 4, O().g(1)).E("mouse", 6, 1).g(8); c(8); o.T(3, 4, "?P?").T(2, 1, "o");
  // zigzag between spikes
  o.g(5); c(5); o.E("flip", 2, 4, O().g(-1)).g(8); c(8); o.R(0, 1, 8, 1, "^").g(4); c(4); o.E("flip", 1, 5, O().g(1)).R(2, 6, 2, 1, "v").g(9); c(9); o.R(1, 6, 8, 1, "v").T(2, 1, "g.g.g").E("ball", 6, 1).g(5); c(5); o.E("flip", 2, 4, O().g(-1)).R(4, 1, 1, 1, "^").g(10); c(10); o.R(0, 1, 10, 1, "^").arc(1, 5, 8, 0).cut(4, 2, 0, 1).T(4, 8, "g*");
  o.cut(4, 2, 0, 0, T::ROCK).g(5); c(5); o.E("flip", 2, 5, O().g(1)).g(8); c(8); o.T(2, 1, "o").E("soldier", 6, 1);
  // floor and ceiling full of holes
  o.gap(3); c(3); o.g(3); c(3); o.E("flip", 1, 4, O().g(-1)).gap(4); c(4); o.arc(0, 5, 4, 0).gap(3); o.T(0, 0, "").gap(4); c(4, 2); o.E("flip", 2, 5, O().g(1)).g(8); c(8); o.T(3, 1, "g.g").E("ball", 5, 1).T(1, 1, "").gap(4); c(4); o.g(4); c(4); o.E("flip", 2, 4, O().g(-1)).gap(12); c(12, 2); o.cut(3, 2, 0, 1).cut(8, 2, 0, 1).arc(1, 5, 2, 0).arc(5, 5, 3, 0).g(4); c(4); o.E("flip", 1, 5, O().g(1)).g(9); c(9); o.T(3, 1, "o").T(5, 4, "?!?");
  // the staircase room
  o.g(3); c(3); o.E("door", 1, 1, O().to("attic")).mark("atticBack", 1, 1).g(8); c(8); o.E("mouse", 6, 1).T(3, 4, "B?B").g(4); c(4); o.E("flip", 2, 4, O().g(-1)).g(16); c(16); o.R(0, 1, 16, 1, "^").R(4, 6, 1, 2, "S").R(10, 5, 1, 3, "S").E("plane", 13, 3).arc(5, 5, 4, 0).g(5); c(5); o.E("flip", 2, 5, O().g(1)).g(6); c(6); o.E("soldier", 4, 1);
  // floating free: four arrows in a row across the abyss
  o.gap(20); c(4, 2); o.sec(); o.E("flip", -19, 3, O().g(-1)).E("flip", -14, 7, O().g(1)).E("flip", -9, 2, O().g(-1)).E("flip", -1.75, 6, O().g(1)).cut(-20, 4, 0, 1).cut(-17, 3, 0, 1, T::ROCK).cut(-12, 3, 9, 11, T::ROCK).cut(-7, 3, 0, 1, T::ROCK).T(-11, 4, "*");
  o.g(18); c(18); o.E("ball", 5, 1).E("bed", 12, 1);
  o.room(9).g(18); c(18); o.mark("attic", 2, 1).E("flip", 5, 3, O().g(-1)).R(7, 6, 6, 1, "g").R(7, 5, 6, 1, "g").T(14, 5, "*").E("flip", 14, 6, O().g(1)).E("door", 16, 1, O().to("atticBack"));
  o.done(lv);
}

// 4-3
static void L11(LevelDef& def, Level& lv) {
  Builder o(24, 18);
  o.g(14).tip(4, "Tick, tock: the violet and orange blocks take turns.").gap(8).T(0, 0, "XX").T(3, 0, "YY").T(6, 0, "XX").arc(0, 2, 8, 1).g(8).E("clocky", 5, 1).T(3, 4, "?P?");
  o.gap(12).T(0, 1, "XXX").T(4, 3, "YYY").T(8, 5, "XXX").arc(1, 3, 10, 2).by(5).g(6).E("soldier", 4, 1).to(18).gap(3).g(7).T(2, 1, "o").E("mouse", 5, 1);
  // pendulums
  o.gap(22); for (int i = 0; i < 3; i++) o.plat(3.5 + i * 7, 11, O().ty("pend").R(620).A(0.42).per(4.2).ph(i * 1.4).w0(150).sk("pend")); o.arc(2, 4, 18, 1).T(10, 6, "*").g(6);
  // stamps
  o.tip(1, "Mind the stamps!").g(16).E("stamp", 3, 5, O().A(256).per(2.6)).E("stamp", 7, 5, O().A(256).per(2.6).ph(0.9)).E("stamp", 11, 5, O().A(256).per(2.6).ph(1.8)).arc(4, 1, 8, 0).g(6).T(2, 1, "o").E("clocky", 5, 1);
  // the great gears
  auto gear = [&](double dx, double up, double R, double per, int n) { o.E("mill", dx, up, O().R(R).per(per).n(n).sk("gear")); for (int i = 0; i < n; i++) o.plat(dx, up, O().ty("circ").R(R).per(per).ph((i * U::PI * 2) / n).w0(110).sk("cog")); };
  o.gap(22); gear(5, 2, 230, 9, 5); gear(14.5, 5, 230, -9, 5); o.T(9, 10, "g*g").arc(3, 8, 5, 0).by(6).g(8).E("ball", 5, 1).T(2, 4, "!");
  o.dn(6).g(6).E("clocky", {2, 4}, 1).T(1, 1, "o");
  // conveyor belts with stamps and blocks to the beat
  o.g(20, ">").E("stamp", 5, 5, O().A(256).per(2.4)).E("stamp", 14, 5, O().A(256).per(2.4).ph(1.2)).T(9, 4, "?B?").E("mouse", 11, 1).gap(16).T(0, 0, "XX").T(3, 2, "YY").T(6, 4, "XX").T(9, 4, "YY").T(12, 2, "XX").T(14, 0, "YY").arc(0, 3, 15, 4).T(7, 9, "*").T(6, 7, "YYY").g(6);
  arena(o, 3); o.done(lv);
}

// 5-1
static void L12(LevelDef& def, Level& lv) {
  Builder o(30, 24);
  // draws a bridge of stars along these points (column, height)
  auto con = [&](double dx, double up, const std::vector<std::pair<int, int>>& pts) {
    const int X = o.x(); std::vector<std::pair<int, int>> seg; o.sec();
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      auto [a, b] = pts[i]; auto [c, d] = pts[i + 1]; const int n = std::max(std::abs(c - a), std::abs(d - b));
      for (int k = 0; k <= n; k++) { std::pair<int, int> q{X + (int)jsRound(a + ((c - a) * k) / (double)n), o.gr - (int)jsRound(b + ((d - b) * k) / (double)n)}; if (seg.empty() || seg.back().first != q.first) seg.push_back(q); }
    }
    o.E("cstar", dx, up, O().seg(seg));
  };
  o.g(12).tip(4, "Gravity is asleep up here. Fly, Lulu!").arc(6, 4, 5, 2).gap(8).arc(0, 5, 8, 3).g(4).E("clocky", 2, 1).gap(7).arc(0, 5, 7, 3).by(5).g(5).T(2, 5, "?P?").E("ghost", 3, 4).gap(8).T(3, 3, "CC").by(4).g(7).T(2, 1, "o").E("cloudy", 4, 6, O().span(200));
  o.tip(3, "Touch a sleeping star and see what happens."); con(-2, 3, {{0, 0}, {6, 3}, {12, -2}, {18, 2}, {23, 0}}); o.gap(24).arc(2, 3, 20, 2).E("comet", {14, 22}, 4, O().A(60)).g(6).T(2, 5, "!").E("clocky", 4, 1);
  // little planets
  o.to(24).gap(7).T(3, 5, "SS").g(3).E("spring", 1, 1, O().v(1800)).gap(6).T(1, 14, "CCC").T(2, 16, "*").g(4).gap(11).T(4, 5, "SS").T(8, 9, "SS").E("ghost", 6, 8).by(10).g(6).T(2, 1, "o").E("cloudy", 4, 5, O().span(150));
  con(-1, 3, {{1, 2}, {5, 6}, {9, 2}, {13, -2}, {17, 2}, {21, 6}, {25, 2}, {28, 0}}); o.gap(29).arc(3, 9, 6, 1).arc(18, 9, 7, 1).T(13, 1, "g*g").E("comet", {12, 20, 28}, 6, O().A(90)).g(5).E("clocky", 3, 1);
  o.to(24).gap(10).T(2, 6, "CC").T(6, 3, "CC").g(6).T(2, 1, "o").E("ghost", 5, 5).gap(12).plat(3, 4, O().ty("v").A(180).per(6).sk("cloud")).plat(8, 7, O().ty("v").A(180).per(6).ph(2).sk("cloud")).T(6, 14, "*").by(4).g(6).E("cloudy", 3, 6, O().span(150));
  con(-2, 4, {{0, 0}, {4, 5}, {8, 8}, {12, 9}, {17, 5}, {21, 0}}); o.gap(22).arc(4, 9, 12, 2).g(16).E("bed", 10, 1).arc(2, 3, 6, 2);
  o.done(lv);
}

// 5-2
static void L13(LevelDef& def, Level& lv) {
  Builder o(12, 9);
  o.g(12).tip(3, "A flying pillow! Steer in all directions - your wand shoots by itself.").E("pillow", 9, 1, O().v(230)).g(3);
  auto S = [&](int n) { o.gap(n); };
  S(18); o.E("comet", {12, 15, 18}, 4); o.arc(4, 5, 10, 2); S(16); o.E("bee", {4, 6, 8}, 7, O().A(60)); o.E("bee", {5, 7, 9}, 3, O().A(60)); o.arc(2, 4, 8, -1);
  // cloud pillars
  auto pil = [&](int a, int b) { o.gap(3); for (int r = 0; r < a; r++) o.T(0, 9 - r, "SSS"); for (int r = 0; r < b; r++) o.T(0, -2 + r, "SSS"); };
  pil(3, 3); S(7); o.E("ghost", 5, 5); o.T(2, 4, "ggg"); pil(5, 1); S(7); o.E("donut", {2, 5}, 3, O().A(90)); pil(1, 5); S(7); o.T(3, 7, "g*g"); pil(4, 3); S(6); o.T(2, 1, "ggg"); pil(2, 5);
  S(18); o.E("comet", {6, 9, 12, 15}, 7, O().A(100)); o.E("comet", {7, 10, 13, 16}, 2, O().A(100)); o.E("cloudy", {5, 11}, 8, O().span(200)); o.arc(3, 4, 12, 2); o.E("check", 9, 5, O().mode("fly"));
  S(20); o.E("plane", {6, 10, 14, 18}, 8); o.E("bat", {8, 12, 16}, 8); o.arc(4, 3, 12, -1).T(10, 9, "*");
  // the tunnel
  o.gap(26); for (int c = 0; c < 26; c++) { const int q = (int)jsRound(2 + std::sin(c / 4.0) * 2), a = q, b = 4 - q; for (int r = 0; r < a; r++) o.T(c, 9 - r, "S"); for (int r = 0; r < b; r++) o.T(c, -2 + r, "S"); if (c % 2) o.T(c, 9 - a - 3, "g"); }
  S(12); o.E("blimp", 8, 5); S(46); o.E("comet", {20, 26, 32, 38}, 6, O().A(200)); o.E("comet", {23, 29, 35, 41}, 3, O().A(160)); o.E("ghost", {24, 34}, 6); o.arc(4, 6, 10, 1).arc(20, 3, 10, 1); o.E("check", 14, 5, O().mode("fly"));
  pil(4, 2); S(5); pil(2, 4); S(5); pil(4, 2); S(5); pil(1, 6); S(8); o.T(3, 3, "g*g"); S(14); o.E("donut", {2, 4, 6, 8}, 5, O().A(170)); o.E("cloudy", {4, 8}, 9, O().span(160)); o.arc(2, 5, 10, 2);
  S(14); o.g(26).E("flyend", 4, 1).E("clocky", 14, 1).E("bed", 20, 1);
  o.done(lv);
}

// 5-3
static void L14(LevelDef& def, Level& lv) {
  Builder o(26, 20);
  o.g(14).E("ghost", 10, 4).tip(4, "Sock ghosts are shy: they stop when you look at them.").T(9, 4, "?P?").gap(4).T(0, 0, "%%%%").g(6).E("stamp", 3, 5, O().A(256).per(2.6)).gap(5).T(1, 1, "%%").g(4).E("clocky", 2, 1).by(3).g(5).E("cloudy", 2, 6, O().span(150)).T(1, 1, "o");
  // the hall of doors: only one of them is right
  o.g(28).ceil(0, 28, 9).mark("hall", 2, 1).tip(3, "Three doors. One of them is not telling the truth. Or two.").E("door", 8, 1, O().to("hall")).E("door", 14, 1, O().to("gallery")).E("door", 20, 1, O().to("hall")).E("deco", 14, 1, O().sk("bloom").sc(0.7)).E("ghost", 24, 4).R(26, 1, 2, 8, "S");
  o.g(8).mark("landing", 2, 1).T(4, 1, "o").E("clocky", 6, 1);
  // blocks to the beat above the void, lightning clouds
  o.gap(24).T(1, 1, "XX").T(4, 2, "YY").T(7, 4, "XX").T(10, 4, "%%").T(13, 3, "YY").T(16, 1, "XX").T(19, 2, "YY").T(22, 1, "XX").arc(1, 4, 21, 2).T(10, 9, "*").T(9, 7, "===").E("cloudy", {6, 17}, 9, O().span(160));
  o.g(6).T(2, 1, "o").E("flip", 4, 4, O().g(-1)).ceil(0, 6, 10).g(20).ceil(0, 20, 10).R(0, 1, 20, 1, "^").R(6, 6, 1, 2, "S").R(13, 6, 1, 2, "S").arc(1, 5, 18, 0).g(6).ceil(0, 6, 10).E("flip", 2, 5, O().g(1)).E("clocky", 4, 1);
  // cannon over the thorn sea, then up the tower
  o.g(6).T(1, 1, "o").E("cannon", 4, 1, O().a(1.1).v(1550).da(0.3)).gap(16).T(6, 9, "g*g").arc(3, 7, 10, 2).g(4).E("ghost", 2, 5).T(2, 1, "k").T(2, 9, "").by(8).g(8).E("stamp", 4, 5, O().A(256).per(2.2)).T(6, 1, "o").to(20).gap(4).plat(1.5, 8, O().ty("v").A(220).per(5).sk("cloud")).g(6).E("clocky", {3, 5}, 1);
  arena(o, 4, 22);
  o.room(20).g(26).ceil(0, 26, 10).mark("gallery", 2, 1).E("deco", 10, 1, O().sk("mirror").sc(0.9)).T(5, 4, "?!?").R(9, 6, 6, 2, "g").T(9, 4, "======").E("ghost", 16, 4).T(18, 7, "*").T(17, 5, "XXX").E("door", 23, 1, O().to("landing"));
  o.done(lv);
}

std::vector<LevelDef>& Levels::defs() {
  static std::vector<LevelDef> D;
  if (!D.empty()) return D;
  auto add = [&](const char* name, const char* sub, int world, const char* music, int sky, double time, void (*build)(LevelDef&, Level&)) -> LevelDef& {
    LevelDef d; d.name = name; d.sub = sub; d.world = world; d.music = music; d.sky = sky; d.time = time; d.build = build; D.push_back(d); return D.back();
  };
  add("Good Night, Lulu!", "Is that hill snoring?", 0, "meadow", 1, 300, L0);
  add("Counting Sheep", "One sheep, two sheep, three... run!", 0, "sheep", 2, 300, L1);
  add("Windmill Row", "Hold on to your hair!", 0, "mill", 3, 320, L2).storm = true;
  add("Lights Out", "Who switched off the light?", 1, "dark", 4, 340, L3).dark = true;
  add("The Crystal Express", "Please keep your arms inside the cart!", 1, "cart", 5, 300, L4).rails = true;
  add("The Whale's Bedroom", "Take a deep breath.", 1, "deep", 6, 360, L5).sea = true;
  add("Sugar Rush", "No brakes. No regrets.", 2, "sugar", 7, 280, L6).slip = true;
  add("The Big Gobstopper", "Do not look back. RUN!", 2, "chase", 8, 260, L7);
  { LevelDef& d = add("The Leaning Cake of Pisa", "The strawberry milk is rising!", 2, "cake", 9, 340, L8); d.tower = true; d.hasRise = true; d.rise.v = 50; d.rise.gap = 850; d.rise.pull = 1; }
  add("Hop, Click, Hop", "Every jump changes the world.", 3, "toy", 10, 320, L9).flipJump = true;
  add("Topsy-Turvy", "The ceiling is the new floor.", 3, "topsy", 11, 340, L10);
  add("Clockwork", "Tick. Tock. Hop.", 3, "clock", 12, 340, L11).beat = true;
  add("Moon Hop", "One small step for Lulu...", 4, "moon", 13, 320, L12).grav = 0.42;
  add("Pillow Fight", "Fasten your pillow case.", 4, "flight", 14, 300, L13).fly = true;
  add("The Nightmare", "It ends where it began: in the dark.", 4, "castle", 15, 420, L14).storm = true;
  return D;
}

std::shared_ptr<Level> Levels::build(int n) {
  auto lvp = std::make_shared<Level>();
  Level& lv = *lvp;
  LevelDef& def = defs()[n];
  def.build(def, lv);
  lv.def = def;
  lv.n = n; lv.startX = 2.5 * TS;
  auto at = [&](int c, int r) -> uint8_t& { return lv.map[(size_t)r * lv.w + c]; };
  int r = 0;
  while (r < lv.h && at(2, r) != T::ROCK) r++;
  if (def.tower) { lv.startX = 6 * TS; lv.startY = (lv.h - 5) * TS; }
  else {
    if (r == 0) { while (r < lv.h && at(2, r) == T::ROCK) r++; while (r < lv.h && at(2, r) != T::ROCK) r++; }
    lv.startY = r * TS;
  }
  // what hangs from a ceiling touches it
  for (int c = 0; c < lv.w; c++) for (int r = 1; r < lv.h; r++) if (at(c, r) == T::SPIKED && at(c, r - 1) != T::ROCK) {
    int q = r - 1;
    while (q > 0 && r - q < 5 && at(c, q) == T::AIR) q--;
    if (at(c, q) == T::ROCK) { at(c, r) = T::AIR; at(c, q + 1) = T::SPIKED; }
  }
  auto look = [&](int c, int r) { return c < 0 || c >= lv.w || r >= lv.h ? -1 : (int)at(c, r); };
  // sleeping bats need a ceiling to hang from; where there is none they flutter on the spot
  for (Ent& e : lv.ents) if (e.k == K_bat) { int c = fl(e.x / TS), q = fl((e.y - 40) / TS), q0 = q; while (q >= 0 && look(c, q) != T::ROCK) q--; if (q >= 0 && q0 - q < 7) { e.hang = (q + 1) * TS; e.y = e.hang + 62; } }
  for (Ent& e : lv.ents) if (e.k == K_stal) { int c = fl(e.x / TS), q = fl((e.y - 80) / TS); while (q > 0 && look(c, q) != T::ROCK) q--; if (look(c, q) == T::ROCK) e.y = (q + 1) * TS + 90; }
  return lvp;
}
}  // namespace DH
