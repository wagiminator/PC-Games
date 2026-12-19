// NEST DUEL: the rules – pieces with SRS rotation, the shared 7-bag, gravity, lock delay, woven rows, rain – and the
// magpie, the computer player.
#include <algorithm>
#include <cmath>
#include "game.h"

namespace ND {
const char* MATERIAL[9] = {"", "reed", "moss", "straw", "twig", "bark", "feather", "wool", "mud"};
const Rgb MATERIAL_COL[9] = {Rgb(0, 0, 0), Rgb(188, 192, 110), Rgb(110, 160, 70), Rgb(236, 200, 90), Rgb(150, 104, 64),
                             Rgb(160, 84, 56), Rgb(236, 236, 240), Rgb(176, 190, 214), Rgb(96, 84, 74)};

/* ---------- pieces (SRS) ---------- */
static const int SPAWN[KINDS][4][2] = {
  {{0, 1}, {1, 1}, {2, 1}, {3, 1}},  // I
  {{1, 0}, {2, 0}, {1, 1}, {2, 1}},  // O
  {{1, 0}, {0, 1}, {1, 1}, {2, 1}},  // T
  {{1, 0}, {2, 0}, {0, 1}, {1, 1}},  // S
  {{0, 0}, {1, 0}, {1, 1}, {2, 1}},  // Z
  {{0, 0}, {0, 1}, {1, 1}, {2, 1}},  // J
  {{2, 0}, {0, 1}, {1, 1}, {2, 1}},  // L
};
void cellsOf(int kind, int rot, int out[4][2]) {
  for (int i = 0; i < 4; i++) {
    int x = SPAWN[kind][i][0], y = SPAWN[kind][i][1];
    if (kind != O)
      for (int r = 0; r < (rot & 3); r++) {
        int n = kind == I ? 3 : 2;  // turn clockwise in the 4x4 (I) or 3x3 box
        int nx = n - y, ny = x;
        x = nx; y = ny;
      }
    out[i][0] = x; out[i][1] = y;
  }
}
// wall kicks (x right, y up as in the SRS tables; y is flipped when applied)
static const int KICK_JLSTZ[8][5][2] = {
  {{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}},  // 0->R
  {{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}},      // R->0
  {{0, 0}, {1, 0}, {1, -1}, {0, 2}, {1, 2}},      // R->2
  {{0, 0}, {-1, 0}, {-1, 1}, {0, -2}, {-1, -2}},  // 2->R
  {{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}},     // 2->L
  {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},   // L->2
  {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},   // L->0
  {{0, 0}, {1, 0}, {1, 1}, {0, -2}, {1, -2}},     // 0->L
};
static const int KICK_I[8][5][2] = {
  {{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}},   // 0->R
  {{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}},   // R->0
  {{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}},   // R->2
  {{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}},   // 2->R
  {{0, 0}, {2, 0}, {-1, 0}, {2, 1}, {-1, -2}},   // 2->L
  {{0, 0}, {-2, 0}, {1, 0}, {-2, -1}, {1, 2}},   // L->2
  {{0, 0}, {1, 0}, {-2, 0}, {1, -2}, {-2, 1}},   // L->0
  {{0, 0}, {-1, 0}, {2, 0}, {-1, 2}, {2, -1}},   // 0->L
};
static int kickIndex(int from, int to) {
  if (from == 0 && to == 1) return 0;
  if (from == 1 && to == 0) return 1;
  if (from == 1 && to == 2) return 2;
  if (from == 2 && to == 1) return 3;
  if (from == 2 && to == 3) return 4;
  if (from == 3 && to == 2) return 5;
  if (from == 3 && to == 0) return 6;
  return 7;  // 0 -> 3
}

/* ---------- the bag ---------- */
int Bag::at(size_t i) {
  while (seq.size() <= i) {
    // seven pieces in a shuffled order, again and again; both players draw from the same list
    int b[KINDS] = {0, 1, 2, 3, 4, 5, 6};
    for (int k = KINDS - 1; k > 0; k--) {
      seed = seed * 1664525u + 1013904223u;
      int j = (int)((seed >> 8) % (uint32_t)(k + 1));
      std::swap(b[k], b[j]);
    }
    for (int k : b) seq.push_back(k);
  }
  return seq[i];
}

/* ---------- the field ---------- */
void Field::reset(Bag* b, int startLvl, bool speeds) {
  for (auto& r : g) for (auto& c : r) c = 0;
  bag = b; next = 0; has = false; hold = -1; holdUsed = false;
  level = startLevel = startLvl; lines = 0; combo = -1; score = 0;
  gravityT = lockT = clearT = 0; spawnT = 0.3f; lockMoves = 0; lowest = 0;
  dasDir = 0; dasT = arrT = 0; dead = false; speedUp = speeds; slow = 1;
  clearing.clear(); rain.clear(); ev = Events();
  pieces = sentTotal = gotTotal = maxCombo = 0;
}
bool Field::fits(const Piece& p) const {
  int c[4][2];
  cellsOf(p.kind, p.rot, c);
  for (auto& k : c) {
    int x = p.x + k[0], y = p.y + k[1];
    if (x < 0 || x >= COLS || y >= ROWS) return false;
    if (y >= 0 && g[y][x]) return false;
  }
  return true;
}
void Field::spawn(int kind) {
  cur = Piece{kind, 0, 3, 0};
  has = true;
  gravityT = 0; lockT = 0; lockMoves = 0; lowest = 0;
  if (!fits(cur)) { dead = true; has = false; return; }
  // straight into view, if there is room
  Piece p = cur; p.y++;
  if (fits(p)) cur = p;
  lowest = cur.y;
}
bool Field::tryMove(int dx, int dy) {
  Piece p = cur; p.x += dx; p.y += dy;
  if (!fits(p)) return false;
  cur = p;
  return true;
}
bool Field::tryRotate(int dir) {
  if (cur.kind == O) return false;
  int to = (cur.rot + (dir > 0 ? 1 : 3)) & 3;
  int ki = kickIndex(cur.rot, to);
  for (int k = 0; k < 5; k++) {
    const int* d = cur.kind == I ? KICK_I[ki][k] : KICK_JLSTZ[ki][k];
    Piece p = cur; p.rot = to; p.x += d[0]; p.y -= d[1];
    if (fits(p)) { cur = p; return true; }
  }
  return false;
}
int Field::dropDistance() const {
  Piece p = cur;
  int n = 0;
  while (true) { p.y++; if (!fits(p)) break; n++; }
  return n;
}
int Field::height() const {
  for (int y = 0; y < ROWS; y++)
    for (int x = 0; x < COLS; x++) if (g[y][x]) return ROWS - y;
  return 0;
}
float Field::interval() const {
  float s = std::max(0.05f, (float)std::pow(0.85, level - 1));
  return s * slow;
}
void Field::addMud(int n, int hole) {
  if (n <= 0) return;
  // everything moves up; what is pushed over the top ends the round
  for (int y = 0; y < ROWS; y++)
    for (int x = 0; x < COLS; x++)
      if (g[y][x] && y - n < 0) dead = true;
  for (int y = 0; y < ROWS - n; y++)
    for (int x = 0; x < COLS; x++) g[y][x] = g[y + n][x];
  for (int y = ROWS - n; y < ROWS; y++)
    for (int x = 0; x < COLS; x++) g[y][x] = x == hole ? 0 : MUD;
  // the falling piece goes up with the nest, if it has to
  if (has) while (!fits(cur) && cur.y > -2) cur.y--;
  ev.mudIn += n;
  gotTotal += n;
}
void Field::lock() {
  int c[4][2];
  cellsOf(cur.kind, cur.rot, c);
  bool above = true;
  for (auto& k : c) {
    int x = cur.x + k[0], y = cur.y + k[1];
    if (y >= 0 && y < ROWS && x >= 0 && x < COLS) g[y][x] = cur.kind + 1;
    if (y >= ROWS - VISIBLE) above = false;
  }
  has = false;
  holdUsed = false;
  pieces++;
  ev.locked = true;
  if (above) { dead = true; return; }  // the piece lies entirely above the nest
  clearing.clear();
  for (int y = 0; y < ROWS; y++) {
    bool full = true;
    for (int x = 0; x < COLS; x++) if (!g[y][x]) { full = false; break; }
    if (full) clearing.push_back(y);
  }
  int n = (int)clearing.size();
  if (n) {
    static const int PTS[5] = {0, 100, 300, 500, 800};
    combo++;
    maxCombo = std::max(maxCombo, combo);
    score += (long long)PTS[n] * level + (combo > 0 ? 50LL * combo * level : 0);
    lines += n;
    ev.cleared = n;
    ev.rows = clearing;
    clearT = 0.42f;
    // spotless: nothing left in the nest after these rows
    int left = 0;
    for (int y = 0; y < ROWS; y++) {
      if (std::find(clearing.begin(), clearing.end(), y) != clearing.end()) continue;
      for (int x = 0; x < COLS; x++) if (g[y][x]) left++;
    }
    if (!left) { ev.spotless = true; score += 1000LL * level; }
    if (speedUp) {
      int lv = startLevel + lines / 10;
      if (lv > level) { level = lv; ev.levelUp = true; }
    }
  } else {
    combo = -1;
    // rain that has arrived falls now, at most 8 rows at once
    int room = 8;
    for (size_t i = 0; i < rain.size() && room > 0;) {
      if (rain[i].t > 0) { i++; continue; }
      int k = std::min(room, rain[i].lines);
      addMud(k, rain[i].hole);
      room -= k;
      rain[i].lines -= k;
      if (rain[i].lines <= 0) rain.erase(rain.begin() + i); else i++;
    }
    spawnT = 0.1f;
  }
}
int Field::step(const Pad& pad, float dt) {
  ev = Events();
  for (auto& r : rain) r.t -= dt;
  if (dead) return 0;
  if (clearT > 0) {
    clearT -= dt;
    if (clearT <= 0) {
      // the woven rows go into the nest; the rows above sink down
      for (int y : clearing) {
        for (int yy = y; yy > 0; yy--)
          for (int x = 0; x < COLS; x++) g[yy][x] = g[yy - 1][x];
        for (int x = 0; x < COLS; x++) g[0][x] = 0;
      }
      clearing.clear();
      spawnT = 0.05f;
    }
    return 0;
  }
  if (!has) {
    spawnT -= dt;
    if (spawnT > 0) return 0;
    spawn(bag->at(next++));
    if (dead) return 0;
  }
  // hold: put this piece aside (once per piece)
  if (pad.hold && !holdUsed) {
    int k = cur.kind;
    if (hold < 0) { hold = k; spawn(bag->at(next++)); }
    else { int h = hold; hold = k; spawn(h); }
    holdUsed = true;
    ev.held = true;
    if (dead) return 0;
  }
  auto onGround = [&] { Piece p = cur; p.y++; return !fits(p); };
  auto resetLock = [&] { if (onGround() && lockMoves < 15) { lockT = 0; lockMoves++; } };
  if (pad.cw && tryRotate(1)) { ev.rotated = true; resetLock(); }
  if (pad.ccw && tryRotate(-1)) { ev.rotated = true; resetLock(); }
  // sideways: one step at once, then after a short wait a steady glide (DAS 170 ms, then every 50 ms)
  int dir = pad.left && !pad.right ? -1 : pad.right && !pad.left ? 1 : 0;
  if (dir != dasDir) {
    dasDir = dir; dasT = 0; arrT = 0;
    if (dir && tryMove(dir, 0)) { ev.moved = true; resetLock(); }
  } else if (dir) {
    dasT += dt;
    if (dasT >= 0.17f) {
      arrT += dt;
      while (arrT >= 0.05f) { arrT -= 0.05f; if (tryMove(dir, 0)) { ev.moved = true; resetLock(); } else break; }
    }
  }
  if (pad.hard) {
    int d = dropDistance();
    cur.y += d;
    score += 2LL * d;
    ev.hard = true;
    ev.hardRows = d;
    lock();
  } else {
    float iv = interval();
    if (pad.down) iv = std::min(iv, std::max(0.025f, iv / 20));
    gravityT += dt;
    while (gravityT >= iv) {
      gravityT -= iv;
      if (tryMove(0, 1)) {
        if (pad.down) score += 1;
        if (cur.y > lowest) { lowest = cur.y; lockMoves = 0; lockT = 0; }
      } else { gravityT = 0; break; }
    }
    if (onGround()) {
      lockT += dt;
      if (lockT >= 0.5f || lockMoves >= 15) lock();
    } else lockT = 0;
  }
  if (!ev.cleared) return 0;
  // rows woven: rain for the other player, first used up against own rain still on its way
  static const int SEND[5] = {0, 0, 1, 2, 4};
  int send = SEND[ev.cleared] + (combo >= 6 ? 3 : combo >= 4 ? 2 : combo >= 2 ? 1 : 0) + (ev.spotless ? 4 : 0);
  for (size_t i = 0; i < rain.size() && send > 0;) {
    int k = std::min(send, rain[i].lines);
    rain[i].lines -= k; send -= k;
    if (rain[i].lines <= 0) rain.erase(rain.begin() + i); else i++;
  }
  ev.sent = send;
  sentTotal += send;
  return send;
}

/* ---------- the magpie ----------
   It tries every place for the falling piece and for the piece in the hold, rates the nest that would result
   (the weights of Islam El-Ashi's "El-Tetris": height of the piece, rows woven, row and column changes, holes,
   wells) and then moves the piece there at a pace that depends on the level, with a little carelessness. */
struct Grid { int g[ROWS][COLS]; };
static double rate(const Grid& gr, int landY, int removed, int eroded) {
  (void)removed;
  int rowT = 0, colT = 0, holes = 0, wells = 0;
  for (int y = 0; y < ROWS; y++) {
    bool prev = true;
    for (int x = 0; x < COLS; x++) { bool f = gr.g[y][x] != 0; if (f != prev) rowT++; prev = f; }
    if (!prev) rowT++;
  }
  for (int x = 0; x < COLS; x++) {
    bool prev = false, seen = false;
    for (int y = 0; y < ROWS; y++) {
      bool f = gr.g[y][x] != 0;
      if (f != prev) colT++;
      prev = f;
      if (f) seen = true; else if (seen) holes++;
    }
    if (!prev) colT++;
  }
  for (int x = 0; x < COLS; x++) {
    int depth = 0;
    for (int y = 0; y < ROWS; y++) {
      bool l = x == 0 || gr.g[y][x - 1], r = x == COLS - 1 || gr.g[y][x + 1];
      if (!gr.g[y][x] && l && r) { depth++; wells += depth; } else depth = 0;
    }
  }
  double h = ROWS - landY;
  return -4.500158825 * h + 3.418126810 * eroded - 3.217888287 * rowT - 9.348695305 * colT - 7.899265427 * holes - 3.385597225 * wells;
}
static bool place(const Field& f, int kind, int rot, int x, double& score) {
  Piece p{kind, rot, x, 0};
  int c[4][2];
  cellsOf(kind, rot, c);
  auto fitsAt = [&](const Piece& q) {
    for (auto& k : c) {
      int xx = q.x + k[0], yy = q.y + k[1];
      if (xx < 0 || xx >= COLS || yy >= ROWS) return false;
      if (yy >= 0 && f.g[yy][xx]) return false;
    }
    return true;
  };
  if (!fitsAt(p)) return false;
  while (true) { Piece q = p; q.y++; if (!fitsAt(q)) break; p = q; }
  Grid gr;
  for (int y = 0; y < ROWS; y++) for (int xx = 0; xx < COLS; xx++) gr.g[y][xx] = f.g[y][xx];
  double landY = 0;
  for (auto& k : c) { gr.g[p.y + k[1]][p.x + k[0]] = 1; landY += p.y + k[1]; }
  landY /= 4;
  int removed = 0, cellsIn = 0;
  for (int y = 0; y < ROWS; y++) {
    bool full = true;
    for (int xx = 0; xx < COLS; xx++) if (!gr.g[y][xx]) { full = false; break; }
    if (!full) continue;
    removed++;
    for (auto& k : c) if (p.y + k[1] == y) cellsIn++;
    for (int yy = y; yy > 0; yy--) for (int xx = 0; xx < COLS; xx++) gr.g[yy][xx] = gr.g[yy - 1][xx];
    for (int xx = 0; xx < COLS; xx++) gr.g[0][xx] = 0;
  }
  score = rate(gr, (int)std::lround(landY), removed, removed * cellsIn);
  return true;
}
Pad Magpie::think(Field& f, float dt) {
  Pad pad;
  if (f.dead || !f.has) { planned = false; return pad; }
  static const float THINK[3] = {0.9f, 0.45f, 0.16f}, MOVE[3] = {0.2f, 0.11f, 0.05f};
  static const float NOISE[3] = {30.0f, 10.0f, 1.0f};
  static const float BLUNDER[3] = {0.22f, 0.07f, 0.0f};  // now and then a careless choice among the eight best
  int id = f.pieces * 2 + (f.holdUsed ? 1 : 0);
  if (id != pieceId) { pieceId = id; planned = false; wait = THINK[level] * U::rand(0.7f, 1.3f); }
  if (!planned) {
    struct Cand { double s; int rot, x; bool hold; };
    std::vector<Cand> c;
    auto consider = [&](int kind, bool hold) {
      for (int rot = 0; rot < (kind == O ? 1 : 4); rot++)
        for (int x = -2; x < COLS; x++) {
          double s;
          if (!place(f, kind, rot, x, s)) continue;
          c.push_back({s + U::rand(-1, 1) * NOISE[level], rot, x, hold});
        }
    };
    consider(f.cur.kind, false);
    if (!f.holdUsed) consider(f.hold >= 0 ? f.hold : f.bag->at(f.next), true);
    if (!c.empty()) {
      std::sort(c.begin(), c.end(), [](const Cand& a, const Cand& b) { return a.s > b.s; });
      size_t k = U::random() < BLUNDER[level] ? (size_t)(U::random() * std::min<size_t>(8, c.size())) : 0;
      tRot = c[k].rot; tX = c[k].x; useHold = c[k].hold;
    }
    planned = true;
  }
  wait -= dt;
  if (wait > 0) return pad;
  if (useHold) { pad.hold = true; useHold = false; planned = false; wait = THINK[level] * 0.5f; return pad; }
  if (f.cur.rot != tRot) {
    if (((tRot - f.cur.rot) & 3) == 3) pad.ccw = true; else pad.cw = true;
    wait = MOVE[level];
    // a piece that cannot turn here: plan again
    Field probe = f;
    if (!probe.tryRotate(pad.cw ? 1 : -1)) planned = false;
    return pad;
  }
  if (f.cur.x != tX) {
    int d = tX < f.cur.x ? -1 : 1;
    Field probe = f;
    if (!probe.tryMove(d, 0)) { tX = f.cur.x; return pad; }
    // a fresh press for every step (the field moves one column per press)
    if (f.dasDir == 0) { if (d < 0) pad.left = true; else pad.right = true; }
    wait = MOVE[level];
    return pad;
  }
  pad.hard = true;
  wait = THINK[level];
  return pad;
}
}  // namespace ND
