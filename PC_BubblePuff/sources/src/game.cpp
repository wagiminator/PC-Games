// BUBBLE PUFF (native): a little dragon traps monsters in bubbles and pops them – 15 rounds in five worlds plus a boss,
// alone or with a friend. (counterpart of js/game.js and js/gfx.js; only the painted look of the browser version for
// the figures, the tiles, backgrounds and bubbles are drawn with code as there)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace BP {
const char* OUT = "#2a1440";
using U::TAU;
static const float TS = 32, FX = 128, FY = 24;
static const int COLS = 32, ROWS = 21;
static const float FW = COLS * TS, FH = ROWS * TS;
static const float GRAV = 1650, JUMP = 810, MAXFALL = 430;
// random numbers of the drawing code (Math.random in draw functions), kept apart from the game's
static U::Rng drawRng(12345);

/* ---------- worlds ---------- */
struct World { const char* name; const char* e; const char* f; const char* song; const char* bg1; const char* bg2; const char* tile[3]; const char* deco; };
static const World WORLDS[6] = {
  {"Candy Cave", "windup", "windup", "candy", "#3a1a5a", "#1a0a30", {"#ff8ac8", "#ffffff", "#c04a90"}, "sprinkles"},
  {"Jungle Ruins", "frog", "bee", "jungle", "#1a5a3a", "#0a2a1a", {"#8ac04a", "#5a8a2a", "#3a5a1a"}, "leaves"},
  {"Ice Palace", "penguin", "snowman", "ice", "#3a7ac8", "#1a3a7a", {"#c8f0ff", "#ffffff", "#6ab0e0"}, "snow"},
  {"Volcano", "imp", "blob", "volcano", "#6a1a10", "#2a0a08", {"#7a4a3a", "#ff8a2a", "#3a1a14"}, "embers"},
  {"Ghost Castle", "ghost", "bat", "castle", "#2a2a5a", "#0a0a20", {"#8a8aa0", "#b0b0c8", "#4a4a60"}, "stars"},
  {"Grumble's Throne", "windup", "windup", "boss", "#4a0a3a", "#10020c", {"#d0a030", "#ffe080", "#7a5010"}, "stars"},
};
struct EnemyDef { const char* kind; float speed; const char* shot; };
static const std::map<std::string, EnemyDef> ENEMY = {
  {"windup", {"walker", 85, ""}}, {"frog", {"hopper", 90, ""}}, {"bee", {"flyer", 95, ""}}, {"penguin", {"walker", 140, ""}},
  {"snowman", {"shooter", 55, "snow"}}, {"imp", {"shooter", 80, "fire"}}, {"blob", {"hopper", 80, ""}}, {"ghost", {"chaser", 55, ""}},
  {"bat", {"flyer", 120, ""}},
};
static const std::pair<const char*, int> FRUITS[7] = {{"cherry", 100}, {"banana", 200}, {"melon", 400}, {"donut", 600}, {"icecream", 800}, {"cake", 1200}, {"diamond", 3000}};
static const char* LETTER_COL[6] = {"#ff6ab0", "#ffe060", "#6ad0ff", "#80ff90", "#ff9a40", "#c080ff"};

bool cheat = false;
std::unique_ptr<Run> run;
static std::string sfmt(const char* f, double a) { char b[64]; std::snprintf(b, sizeof b, f, a); return b; }
static std::string rgba(int r, int g, int b, double a) { char s[64]; std::snprintf(s, sizeof s, "rgba(%d,%d,%d,%.4f)", r, g, b, a); return s; }
// hsla(h, s%, l%, a) as rgba
static std::string hsla(double h, double s, double l, double a) {
  h = std::fmod(h, 360); if (h < 0) h += 360;
  double c = (1 - std::fabs(2 * l - 1)) * s, x = c * (1 - std::fabs(std::fmod(h / 60, 2) - 1)), m = l - c / 2, r = 0, g = 0, b = 0;
  int k = (int)(h / 60);
  if (k == 0) { r = c; g = x; } else if (k == 1) { r = x; g = c; } else if (k == 2) { g = c; b = x; } else if (k == 3) { g = x; b = c; } else if (k == 4) { r = x; b = c; } else { r = c; b = x; }
  return rgba((int)std::lround((r + m) * 255), (int)std::lround((g + m) * 255), (int)std::lround((b + m) * 255), a);
}

/* ---------- map ---------- */
static std::vector<std::vector<bool>> grid;
static Img mapImg;
static int worldIdx = 0;
struct Spawn { char ch; int c, r; };
static void renderMap();
static std::vector<Spawn> loadMap(int n) {
  const auto& half = Gfx::maps()[n];
  grid.assign(ROWS, std::vector<bool>(COLS, false));
  std::vector<Spawn> spawns;
  for (int r = 0; r < ROWS; r++) {
    std::string row = half[r] + std::string(half[r].rbegin(), half[r].rend());
    for (int c = 0; c < COLS; c++) { grid[r][c] = row[c] == '#'; if (row[c] == 'e' || row[c] == 'f') spawns.push_back({row[c], c, r}); }
  }
  renderMap();
  return spawns;
}
static bool solid(int c, int r) { return r >= 0 && r < ROWS && c >= 0 && c < COLS && grid[r][c]; }
// can something stand on top of tile (c, r)?
static bool standable(int c, int r) { return solid(c, r) && !solid(c, r - 1); }
static float tileTop(int r) { return FY + r * TS; }
static void tile(Canvas& g, float x, float y, const World& wd, int v, bool top, int col, int r) {
  const char *c1 = wd.tile[0], *c2 = wd.tile[1], *c3 = wd.tile[2];
  std::string s = wd.deco;
  g.fillStyle(c1); g.fillRect(x, y, TS, TS);
  if (s == "sprinkles") {  // candy: striped blocks with icing
    g.save(); g.clipRect(x, y, TS, TS); g.fillStyle(c2);
    for (int k = -2; k < 4; k++) { g.beginPath(); g.moveTo(x + k * 16, y + TS); g.lineTo(x + k * 16 + 8, y + TS); g.lineTo(x + k * 16 + 8 + TS, y); g.lineTo(x + k * 16 + TS, y); g.fill(); }
    g.restore();
    if (top) { g.fillStyle("#fff4fa"); g.beginPath(); g.moveTo(x, y); g.lineTo(x + TS, y); g.lineTo(x + TS, y + 8); for (int k = 3; k >= 0; k--) g.quadraticCurveTo(x + k * 8 + 4, y + 14 + (k % 2) * 3, x + k * 8, y + 8); g.fill(); }
  } else if (s == "leaves") {  // mossy stone
    g.fillStyle(c3); g.fillRect(x, y + TS - 6, TS, 6); g.fillRect(x + TS - 4, y, 4, TS);
    g.fillStyle("rgba(255,255,255,0.18)"); g.fillRect(x + 3, y + 3, 10, 5);
    if (top) {
      g.fillStyle("#4ab030"); for (int k = 0; k < 4; k++) { g.beginPath(); g.ellipse(x + 4 + k * 8, y + 2, 6, 5, 0, 0, TAU); g.fill(); }
      g.fillStyle("#ff6ab0"); if (v == 2) { g.beginPath(); g.arc(x + 20, y - 2, 3, 0, TAU); g.fill(); }
    }
  } else if (s == "snow") {  // ice blocks
    g.fillStyle(linear(x, y, x + TS, y + TS).stop(0, c2).stop(1, c3)); g.fillRect(x, y, TS, TS);
    g.strokeStyle("rgba(255,255,255,0.9)"); g.lineWidth(2); g.beginPath(); g.moveTo(x + 5, y + 8); g.lineTo(x + 14, y + 4); g.stroke();
    if (top) {
      g.fillStyle("#ffffff"); g.beginPath(); g.moveTo(x, y + 6); for (int k = 0; k <= 4; k++) g.quadraticCurveTo(x + k * 8 - 4, y - 3, x + k * 8, y + 4); g.lineTo(x + TS, y); g.lineTo(x, y); g.fill();
      if (v == 1) { g.beginPath(); g.moveTo(x + 10, y + 6); g.lineTo(x + 13, y + 16); g.lineTo(x + 16, y + 6); g.fill(); }
    }
  } else if (s == "embers") {  // lava rock with glowing cracks
    g.fillStyle(c3); g.fillRect(x, y + TS - 5, TS, 5);
    g.strokeStyle(c2); g.lineWidth(2); g.beginPath(); g.moveTo(x + 4 + v * 3, y + 4); g.lineTo(x + 12, y + 14); g.lineTo(x + 8, y + 26); g.moveTo(x + 12, y + 14); g.lineTo(x + 24, y + 18); g.stroke();
    if (top) { g.fillStyle("#ff6a1a"); g.fillRect(x, y, TS, 4); }
  } else {  // castle bricks
    g.fillStyle(c3); g.fillRect(x, y + 15, TS, 2); g.fillRect(x + (r % 2 ? 16 : 0), y, 2, 15); g.fillRect(x + (r % 2 ? 0 : 16), y + 17, 2, 15);
    g.fillStyle("rgba(255,255,255,0.2)"); g.fillRect(x + 3, y + 3, 10, 3);
    if (top && std::string(wd.name) != "Ghost Castle") { g.fillStyle("#ffe080"); g.fillRect(x, y, TS, 4); }
  }
  (void)col;
  g.strokeStyle("rgba(20,0,30,0.55)"); g.lineWidth(2); g.strokeRect(x + 1, y + 1, TS - 2, TS - 2);
}
// the blocks of the round, drawn once at the resolution of the screen (mapK: pixels per logical pixel)
static double mapK = 1;
static void renderMap() {
  mapImg.img.create((int)std::lround(FW * mapK), (int)std::lround(FH * mapK), BL_FORMAT_PRGB32);
  mapImg.w = FW; mapImg.h = FH; mapImg.dropScaled();
  Canvas g;
  g.begin(mapImg.img, mapK);
  g.c.clear_all();
  g.smoothing(true);
  const World& wd = WORLDS[worldIdx];
  for (int r = 0; r < ROWS; r++)
    for (int col = 0; col < COLS; col++) {
      if (!grid[r][col]) continue;
      float x = col * TS, y = r * TS;
      // shadow on the background below the block
      g.fillStyle("rgba(0,0,0,0.25)"); if (!(r + 1 < ROWS && grid[r + 1][col])) g.fillRect(x + 6, y + TS, TS, 8);
      tile(g, x, y, wd, (col * 7 + r * 13) % 5, !solid(col, r - 1), col, r);
    }
  g.end();
}

/* ---------- backgrounds ---------- */
static void drawBackground(Canvas& ctx, int wi, float t) {
  const World& wd = WORLDS[wi];
  ctx.fillStyle(linear(0, 0, 0, H).stop(0, wd.bg1).stop(1, wd.bg2)); ctx.fillRect(0, 0, W, H);
  std::string d = wd.deco;
  auto hsh = [](int i, int s = 0) { return U::hash(i, s); };
  if (d == "sprinkles") {
    // floating candy and big soft circles
    ctx.fillStyle("rgba(255,120,200,0.08)");
    for (int i = 0; i < 8; i++) { ctx.beginPath(); ctx.arc(std::fmod(i * 211 + t * 8, W + 200) - 100, 100 + (i * 97) % 500, 60 + (i % 3) * 30, 0, TAU); ctx.fill(); }
    static const char* C[5] = {"#ff6ab0", "#6ad0ff", "#ffe060", "#80ff90", "#ffffff"};
    for (int i = 0; i < 60; i++) {
      float x = std::fmod(hsh(i) * W + t * (10 + hsh(i, 2) * 20), W), y = std::fmod(hsh(i, 5) * H + t * 15, H);
      ctx.save(); ctx.translate(x, y); ctx.rotate(t + i); ctx.fillStyle(C[i % 5]); ctx.fillRect(-5, -1.5, 10, 3); ctx.restore();
    }
  } else if (d == "leaves") {
    ctx.fillStyle("rgba(0,40,10,0.35)");
    for (int i = 0; i < 12; i++) { float x = i * 120 + 20; ctx.beginPath(); ctx.moveTo(x, H); ctx.quadraticCurveTo(x + 30, H - 300 - (i % 3) * 80, x + 60, H); ctx.fill(); }
    for (int i = 0; i < 30; i++) {
      float x = std::fmod(hsh(i) * W + std::sin(t + i) * 40, W), y = std::fmod(hsh(i, 3) * H + t * (25 + hsh(i, 4) * 25), H);
      ctx.save(); ctx.translate(x, y); ctx.rotate(std::sin(t * 2 + i)); ctx.fillStyle(i % 2 ? "#6ac040" : "#a0d050"); ctx.beginPath(); ctx.ellipse(0, 0, 7, 3.5, 0, 0, TAU); ctx.fill(); ctx.restore();
    }
  } else if (d == "snow") {
    ctx.fillStyle("rgba(255,255,255,0.12)"); ctx.beginPath(); ctx.moveTo(0, H);
    for (int x = 0; x <= (int)W; x += 80) ctx.lineTo(x, H - 160 - std::fabs(std::sin(x * 0.01f)) * 160);
    ctx.lineTo(W, H); ctx.fill();
    ctx.fillStyle("#ffffff");
    for (int i = 0; i < 90; i++) {
      float x = std::fmod(hsh(i) * W + std::sin(t + i) * 20, W), y = std::fmod(hsh(i, 3) * H + t * (30 + hsh(i, 4) * 40), H);
      ctx.globalAlpha(0.4 + hsh(i, 6) * 0.6); ctx.beginPath(); ctx.arc(x, y, 1 + hsh(i, 7) * 2.5, 0, TAU); ctx.fill();
    }
    ctx.globalAlpha(1);
  } else if (d == "embers") {
    ctx.fillStyle("rgba(255,80,20,0.15)"); ctx.beginPath(); ctx.moveTo(0, H);
    for (int x = 0; x <= (int)W; x += 40) ctx.lineTo(x, H - 90 - std::sin(x * 0.02f + t) * 12);
    ctx.lineTo(W, H); ctx.fill();
    for (int i = 0; i < 50; i++) {
      float x = std::fmod(hsh(i) * W + std::sin(t * 2 + i) * 15, W), y = H - std::fmod(hsh(i, 3) * H + t * (40 + hsh(i, 4) * 50), H);
      ctx.fillStyle(rgba(255, (int)(120 + hsh(i, 5) * 120), 40, 0.5 + 0.5 * std::sin(t * 5 + i))); ctx.fillRect(x, y, 3, 3);
    }
  } else {
    ctx.fillStyle("#ffffff");
    for (int i = 0; i < 80; i++) { ctx.globalAlpha(0.3 + 0.7 * std::fabs(std::sin(t * 1.5f + i))); ctx.fillRect(hsh(i) * W, hsh(i, 2) * H * 0.8f, 2, 2); }
    ctx.globalAlpha(1);
    ctx.fillStyle("#fff8d0"); ctx.beginPath(); ctx.arc(W - 220, 130, 60, 0, TAU); ctx.fill(); ctx.fillStyle(wd.bg1); ctx.beginPath(); ctx.arc(W - 195, 115, 52, 0, TAU); ctx.fill();
    if (wi == 4) {
      ctx.fillStyle("rgba(10,10,30,0.6)");
      for (int i = 0; i < 6; i++) {
        float x = i * 230;
        ctx.fillRect(x, H - 260 - (i % 2) * 80, 90, 300);
        for (int k = 0; k < 4; k++) ctx.fillRect(x + k * 24, H - 280 - (i % 2) * 80, 14, 22);
        ctx.fillStyle("rgba(255,220,120,0.5)"); ctx.fillRect(x + 36, H - 200 - (i % 2) * 80, 14, 20); ctx.fillStyle("rgba(10,10,30,0.6)");
      }
    }
  }
}

/* ---------- characters (the painted sprites of gfx.js) ---------- */
static const float BIG = 1.2f, BOSS_BIG = 1.1f;  // painted figures are drawn a little larger than the originals (from the feet up)
struct PuffOpt { float t = 0, s = 1, walk = 0, spin = 0; bool moving = false, jump = false, blow = false, blink = false, dizzy = false, gold = false, p2 = false, body = false; };
static void puff(Canvas& c, float x, float y, float face, const PuffOpt& o) {
  std::string key = "puff_stand";
  if (o.dizzy) key = "puff_hurt";
  else if (o.blow) key = "puff_blow";
  else if (o.jump) key = "puff_jump";
  else if (o.moving) key = std::sin(o.walk * 10) >= 0 ? "puff_walk1" : "puff_walk2";
  else if (o.blink) key = "puff_blink";
  c.save(); c.translate(x, y); c.scale(face * o.s * BIG, o.s * BIG);
  if (o.spin) c.rotate(o.spin);
  if (o.moving) c.translate(0, -std::fabs(std::sin(o.walk * 10)) * 3);
  else if (!o.jump && !o.dizzy) c.scale(1 + std::sin(o.t * 3) * 0.012, 1 - std::sin(o.t * 3) * 0.018);  // breathing
  if (o.jump) c.scale(0.97, 1.05);
  Gfx::spr(c, key, o.gold || (o.body && !o.p2) ? Tint::Gold : o.p2 ? Tint::P2 : Tint::None);
  c.restore();
}
// what enemyDraw needs of a monster; onGround: -1 not set (title bubbles), 0 or 1
struct EDraw { std::string type; float x, y, face, ph; bool angry; int onGround; };
static void enemyDraw(Canvas& c, const EDraw& e, float t, float s = 0, float spin = 0) {
  const std::string& ty = e.type;
  float ph = t * 10 + e.ph;
  bool pair = ty == "windup" || ty == "penguin" || ty == "imp", hop = ty == "frog" || ty == "blob", flap = ty == "bee" || ty == "bat";
  std::string key = ty;
  if (pair) key = ty + (std::sin(ph) >= 0 ? "_1" : "_2");
  else if (hop) key = ty + (e.onGround == 0 ? "_jump" : "_sit");
  else if (flap) key = ty + (std::sin(t * 30 + e.ph) >= 0 ? "_1" : "_2");
  float k = s ? s : BIG;  // monsters in bubbles keep their size so they fit inside
  c.save(); c.translate(e.x, e.y); c.scale((e.face ? e.face : 1) * k, k);
  if (spin) c.rotate(spin);
  if (ty == "ghost") { c.globalAlpha(c.globalAlpha() * 0.92); c.translate(0, std::sin(t * 3 + e.ph) * 2); }
  else if (ty == "skel") c.translate(0, std::sin(t * 4) * 2);
  else if (ty == "snowman") c.rotate(std::sin(t * 3 + e.ph) * 0.04);
  else if (flap) c.translate(0, std::sin(t * 6 + e.ph) * 1.5);
  else if (hop && e.onGround != 0) c.scale(1 + std::sin(ph * 0.4) * 0.03, 1 - std::sin(ph * 0.4) * 0.03);
  Gfx::spr(c, key, e.angry && ty != "skel" ? Tint::Angry : Tint::None);
  c.restore();
}
struct Bubble;
static void bubbleDraw(Canvas& ctx, const Bubble& b, float t);
static void fruitDraw(Canvas& c, const std::string& kind, float x, float y, float t) {
  c.save(); c.translate(x, y);
  if (kind == "diamond") { float s = 1 + std::sin(t * 6) * 0.08f; c.translate(0, -14); c.scale(s, s); c.translate(0, 14); }
  Gfx::spr(c, kind); c.restore();
}

/* ---------- game objects ---------- */
struct Body { float x = 0, y = 0, vx = 0, vy = 0, w = 28, h = 30, face = 1; bool onGround = false, hitWall = false; };
struct Enemy : Body {
  std::string type; float t = 0, ph = 0, jumpT = 0, shotT = 0, think = 0, spin = 0; bool angry = false, caught = false, dead = false, gone = false; int fruitIdx = 0;
  EDraw draw() const { return {type, x, y, face, ph, angry, onGround ? 1 : 0}; }
};
using EnemyP = std::shared_ptr<Enemy>;
struct Bubble {
  float x = 0, y = 0, vx = 0, vy = 0, r = 20, t = 0, life = 10, ph = 0, own = 0, popT = 0;
  bool shoot = false, zap = false, hasChain = false; EnemyP e; char letter = 0; int li = 0; float chainAt = 0; int chain = 0;
};
struct Item { float x, y, vy; std::string kind; int pts; float t = 0; bool landed = false, gone = false; };
struct Shot { float x, y, vx, vy; std::string kind; float t = 0; bool friendly = false, gone = false; float w, h; };
struct Pop { float x, y; std::string text, col; float t = 0, size = 24; bool big = false; };
struct Part { int k; float x, y, vx, vy, g, t, life, r; };  // k: 0 drop, 1 star
struct Boss { float x, y, vx, vy, r, hp, maxHp, throwT, hitT, dead, ph; bool gone = false; };
struct Player : Body {
  int idx = 0; PlayerStat* st = nullptr; bool out = false; float blowT = 0, cool = 0, inv = 2, dead = 0, walk = 0, blinkT = 3, spin = 0; bool blink = false, jumpHeld = false;
  std::shared_ptr<Pow> pow;
};

static void bubbleDraw(Canvas& ctx, const Bubble& b, float t) {
  float r = b.r * (b.popT ? 1 + b.popT * 3 : 1) * (1 + std::sin(t * 6 + b.ph) * 0.04f);
  bool blink = b.life < 2 && (int)std::floor(t * 10) % 2;
  if (b.e) { EDraw d = b.e->draw(); d.x = b.x; d.y = b.y + 18; d.face = std::sin(t * 8 + b.ph) > 0 ? 1 : -1; enemyDraw(ctx, d, t, 0.8f); }
  if (b.letter) UI::txt(ctx, std::string(1, b.letter), b.x, b.y + 2, 26, LETTER_COL[std::string("EXTEND").find(b.letter)]);
  if (b.zap) {
    ctx.fillStyle("#ffe040"); ctx.strokeStyle(OUT); ctx.lineWidth(2); ctx.beginPath();
    ctx.moveTo(b.x + 3, b.y - 12); ctx.lineTo(b.x - 6, b.y + 2); ctx.lineTo(b.x, b.y + 2); ctx.lineTo(b.x - 3, b.y + 12); ctx.lineTo(b.x + 7, b.y - 2); ctx.lineTo(b.x + 1, b.y - 2); ctx.closePath(); ctx.fill(); ctx.stroke();
  }
  ctx.save();
  ctx.globalAlpha(b.popT ? 1 - b.popT * 5 : blink ? 0.4 : 0.85);
  double hue = std::fmod(t * 60 + b.ph * 50, 360);
  const char* mid = b.e ? (b.e->angry ? "rgba(255,80,120,0.35)" : "rgba(120,220,255,0.3)") : b.zap ? "rgba(255,230,80,0.35)" : "rgba(140,255,200,0.25)";
  ctx.fillStyle(radial(b.x - r * 0.3, b.y - r * 0.3, r * 0.1, b.x, b.y, r).stop(0, "rgba(255,255,255,0.15)").stop(0.75, mid).stop(1, hsla(hue, 0.9, 0.7, 0.7).c_str()));
  ctx.beginPath(); ctx.arc(b.x, b.y, r, 0, TAU); ctx.fill();
  ctx.strokeStyle(hsla(hue, 0.9, 0.8, 0.9)); ctx.lineWidth(2.5); ctx.stroke();
  ctx.fillStyle("rgba(255,255,255,0.85)"); ctx.beginPath(); ctx.ellipse(b.x - r * 0.4, b.y - r * 0.42, r * 0.28, r * 0.15, -0.7, 0, TAU); ctx.fill();
  ctx.beginPath(); ctx.arc(b.x + r * 0.45, b.y + r * 0.35, r * 0.08, 0, TAU); ctx.fill();
  ctx.restore();
}

/* ---------- logo and title animation ---------- */
void logo(Canvas& ctx, float t, float y) {
  const std::string s = "BUBBLE PUFF";
  static const char* cols[11] = {"#ff6ab0", "#ffb030", "#ffe040", "#60e080", "#40c8ff", "#a070ff", "#ff6ab0", "#ffffff", "#ffb030", "#60e080", "#40c8ff"};
  ctx.save(); ctx.font(700, 104, Family::Comic); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  float x = W / 2 - ctx.measureText(s) / 2;
  for (size_t i = 0; i < s.size(); i++) {
    std::string ch(1, s[i]);
    float w = ctx.measureText(ch);
    if (ch != " ") {
      float yy = y + std::sin(t * 3 + i * 0.7f) * 10, sc = 1 + std::sin(t * 3 + i * 0.7f) * 0.05f;
      ctx.save(); ctx.translate(x + w / 2, yy); ctx.scale(sc, sc);
      ctx.fillStyle("rgba(255,255,255,0.18)"); ctx.beginPath(); ctx.arc(0, 0, 48, 0, TAU); ctx.fill(); ctx.strokeStyle("rgba(255,255,255,0.6)"); ctx.lineWidth(3); ctx.stroke();
      ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(14); ctx.strokeStyle(OUT); ctx.strokeText(ch, 0, 4);
      ctx.fillStyle(cols[i]); ctx.fillText(ch, 0, 4);
      ctx.fillStyle("rgba(255,255,255,0.8)"); ctx.beginPath(); ctx.ellipse(-24, -30, 12, 6, -0.6, 0, TAU); ctx.fill();
      ctx.restore();
    }
    x += w;
  }
  ctx.restore();
  UI::txt(ctx, "TRAP · POP · COLLECT!", W / 2, y + 90, 32, "#ffffff");
}
static std::vector<Bubble> titleBubbles;
static void attract(Canvas& ctx, float t) {
  for (auto& b : titleBubbles) {
    b.y -= 0.8f; b.x += std::sin(t + b.ph) * 0.4f;
    if (b.y < -40) { b.y = H + 40; b.x = drawRng() * W; }
    bubbleDraw(ctx, b, t);
  }
  float x = std::fmod(t * 120, W + 200) - 100;
  PuffOpt o; o.t = t; o.walk = t; o.moving = true; o.blow = std::sin(t * 3) > 0.7f;
  puff(ctx, x, 690, 1, o);
}
void back(Canvas& ctx, float t, const std::string& kind) {
  drawBackground(ctx, kind == "menu" ? 4 : 0, t);
  if (kind != "menu") attract(ctx, t);
  else { ctx.fillStyle("rgba(20,0,40,0.35)"); ctx.fillRect(0, 0, W, H); }
}

/* ---------- game ---------- */
static std::vector<Player> PL;
static Player* P = nullptr;
static std::vector<EnemyP> enemies;
static std::vector<Bubble> bubbles;
static std::vector<Item> items;
static std::vector<Shot> shots;
static std::vector<Pop> pops;
static std::vector<Part> parts;
static std::unique_ptr<Boss> boss;
static std::unique_ptr<Enemy> skel;
static int round = 0, chainId = 0;
static float roundT = 0, clearT = -1, letterT = 0;
static bool hurry = false;
// two-player co-op: player 1 starts bottom left (green), player 2 bottom right (blue); shared score, own lives
static const float SPAWN[2][2] = {{FX + 3.5f * TS, 1}, {FX + FW - 3.5f * TS, -1}};
struct PlayState;
static PlayState* play = nullptr;
static void startRound(int n);

void newGame(int players) {
  run = std::make_unique<Run>();
  run->cheated = cheat; run->players = players;
  for (int i = 0; i < players; i++) run->pl.push_back(PlayerStat());
  startRound(0);
}
static bool alive(const Player& p) { return !p.out && p.dead <= 0; }
// the player a monster goes after: the nearest one still in play
static Player& near(float x, float y) {
  Player* best = nullptr; float bd = 1e9f;
  for (auto& p : PL) { if (!alive(p)) continue; float d = std::fabs(p.x - x) + std::fabs(p.y - y); if (d < bd) { bd = d; best = &p; } }
  if (best) return *best;
  for (auto& p : PL) if (!p.out) return p;
  return PL[0];
}
static void extraLife() { for (auto& st : run->pl) if (!st.out) st.lives++; }
static EnemyP mkEnemy(const std::string& type, float x, float y, float face) {
  auto e = std::make_shared<Enemy>();
  e->type = type; e->x = x; e->y = y; e->face = face; e->w = 28; e->h = 30; e->ph = U::random() * 6; e->jumpT = U::rand(1, 3); e->shotT = U::rand(2, 4);
  return e;
}
static void startRound(int n) {
  run->round = n; round = n;
  worldIdx = n >= 15 ? 5 : n / 3;
  auto spawns = loadMap(n);
  enemies.clear(); bubbles.clear(); items.clear(); shots.clear(); pops.clear(); parts.clear(); boss.reset(); skel.reset();
  roundT = 0; hurry = false; clearT = -1; letterT = U::rand(10, 18);
  const World& wd = WORLDS[worldIdx];
  for (auto& s : spawns) enemies.push_back(mkEnemy(s.ch == 'e' ? wd.e : wd.f, FX + (s.c + 0.5f) * TS, FY + (s.r + 1) * TS, s.c < COLS / 2 ? 1 : -1));
  if (n == 15) boss.reset(new Boss{FX + FW * 0.7f, FY + 200, -140, 90, 70, 60, 60, 2, 0, 0, 0});
  PL.clear();
  for (int i = 0; i < (int)run->pl.size(); i++) {
    Player p; p.idx = i; p.st = &run->pl[i]; p.out = p.st->out; p.x = SPAWN[i][0]; p.y = FY + 20 * TS; p.face = SPAWN[i][1]; p.onGround = true; p.w = 26; p.h = 40; p.inv = 2; p.blinkT = 3.f + i; p.pow = p.st->pow;
    PL.push_back(p);
  }
  P = &PL[0];
  Main::setState("roundintro");
}
static void addScore(long long n, float x = NAN, float y = 0, const char* col = "#ffffff") {
  if (cheat) { run->cheated = true; if (!std::isnan(x)) pops.push_back({x, y, "+0", "#aaa"}); return; }
  run->score += n;
  if (!std::isnan(x)) pops.push_back({x, y, U::fmt((double)n), col});
  if (run->score >= run->nextLife) { run->nextLife += 80000; extraLife(); A::sfx("extend"); A::say("One up!", {1.5f}); }
}
static A::SayOpt so(float pitch, bool force = false, float gap = 0.9f) { A::SayOpt o; o.pitch = pitch; o.force = force; o.gap = gap; return o; }

// shared platform physics for everything that walks
static void physics(Body& o, float dt) {
  o.vy = std::min(MAXFALL, o.vy + GRAV * dt);
  o.x += o.vx * dt;
  float minX = FX + 2 * TS + o.w / 2, maxX = FX + FW - 2 * TS - o.w / 2;
  o.hitWall = false;
  if (o.x < minX) { o.x = minX; o.hitWall = true; }
  if (o.x > maxX) { o.x = maxX; o.hitWall = true; }
  float oldY = o.y;
  o.y += o.vy * dt;
  o.onGround = false;
  if (o.vy >= 0) {
    int r0 = (int)std::floor((oldY - FY) / TS), r1 = (int)std::floor((o.y - FY) / TS);
    for (int r = std::max(1, r0); r <= r1; r++) {  // the ceiling row (r = 0) is never stood on: it lies outside the visible field
      float top = tileTop(r);
      if (oldY <= top + 1 && o.y >= top) {
        int c0 = (int)std::floor((o.x - o.w * 0.35f - FX) / TS), c1 = (int)std::floor((o.x + o.w * 0.35f - FX) / TS);
        bool hit = false;
        for (int c = c0; c <= c1; c++) if (standable(c, r)) hit = true;
        if (hit) { o.y = top; o.vy = 0; o.onGround = true; break; }
      }
    }
  }
  // falling out at the bottom wraps around to the top, jumping out at the top wraps to the bottom
  if (o.y > FY + FH + 40) o.y = FY - 10;
  if (o.y < FY - 50) o.y = FY + FH;
}
static bool groundAhead(const Body& o, float dir) { int c = (int)std::floor((o.x + dir * (o.w * 0.6f) - FX) / TS), r = (int)std::floor((o.y + 2 - FY) / TS); return standable(c, r); }
static bool overlap(const Body& a, const Body& b) { return std::fabs(a.x - b.x) < (a.w + b.w) / 2 * 0.8f && std::fabs((a.y - a.h / 2) - (b.y - b.h / 2)) < (a.h + b.h) / 2 * 0.8f; }

static void popBubble(Bubble& b, int chain);
static void hurtPlayer(Player& P);
static void dropItem(float x, float y, int fi);
static void collect(Item& it, Player& P);
static void updateBoss(float dt);
static void hitBoss(int n);
static void nextRound();
static void gameOver();
static void updatePlayer(Player& P, float dt);
namespace Test { bool god = false; }
static std::map<int, int> chains;
static bool over();

static void update(float dt) {
  roundT += dt;
  // hurry up and the ghost that cannot be trapped
  if (!hurry && roundT > 40 && !boss && clearT < 0) {
    hurry = true; A::sfx("hurry"); A::say("Hurry up!", so(1.4f, true)); A::playSong("hurry");
    pops.push_back({FX + FW / 2, FY + FH / 2, "HURRY UP!", "#ff4a6a", 0, 64, true});
    for (auto& e : enemies) e->angry = true;
  }
  if (hurry && !skel && roundT > 55 && clearT < 0) {
    skel.reset(new Enemy()); skel->x = FX + FW / 2; skel->y = FY + 60; skel->type = "skel"; skel->w = 30; skel->h = 36; skel->face = 1;
    A::say("Uh oh! Here comes Skully!", so(1.2f));
  }
  // players
  for (auto& pl : PL) { if (pl.out) continue; P = &pl; updatePlayer(pl, dt); if (over()) return; }

  // bubbles
  const float topY = FY + TS + 24, cx = FX + FW / 2;
  for (auto& b : bubbles) {
    if (b.popT) { b.popT += dt; continue; }
    b.t += dt; b.life -= dt; b.own -= dt;
    if (b.shoot) {
      b.x += b.vx * dt; b.vx *= std::pow(0.0025f, dt);
      if (b.x < FX + 2 * TS + b.r) { b.x = FX + 2 * TS + b.r; b.vx = 0; }
      if (b.x > FX + FW - 2 * TS - b.r) { b.x = FX + FW - 2 * TS - b.r; b.vx = 0; }
      // trap an enemy
      for (auto& e : enemies)
        if (!e->dead && !e->caught && std::hypot(e->x - b.x, e->y - 15 - b.y) < b.r + 14) { e->caught = true; b.e = e; b.shoot = false; b.life = 8 + (e->angry ? -2 : 0); A::sfx("capture"); break; }
      if (boss && !boss->dead && std::hypot(boss->x - b.x, boss->y - b.y) < boss->r + b.r) { b.popT = 0.01f; hitBoss(1); continue; }
      if (std::fabs(b.vx) < 70) b.shoot = false;
    } else {
      b.vy += ((b.y > topY ? -70 : 0) - b.vy) * std::min(1.f, dt * 3);
      b.y += b.vy * dt + std::sin(b.t * 3 + b.ph) * 0.4f;
      float tx = cx + std::sin(b.ph) * 120;
      if (b.y <= topY + 30) b.x += U::sign(tx - b.x) * std::min(40 * dt, std::fabs(tx - b.x));
      if (b.y < topY) b.y = topY;
    }
    // keep bubbles apart
    for (auto& o : bubbles)
      if (&o != &b && !o.popT) {
        float dx = b.x - o.x, dy = b.y - o.y, d = std::hypot(dx, dy); if (d == 0) d = 1;
        float mn = b.r + o.r - 4;
        if (d < mn) { b.x += (dx / d) * (mn - d) * 0.25f; b.y += (dy / d) * (mn - d) * 0.25f; }
      }
    if (b.life <= 0) {
      if (b.e) {
        auto e = b.e; e->caught = false; e->angry = true; e->x = b.x; e->y = b.y + 18; e->vy = -200;
        A::say(U::pick(std::vector<std::string>{"It escaped!", "Grr!"}), so(1.4f, false, 4)); b.e = nullptr;
      }
      b.popT = 0.01f; A::sfx("pop");
    }
    // the players pop bubbles – or bounce on them
    for (auto& pl : PL) {
      if (!alive(pl) || b.own > 0 || b.popT) continue;
      float dx = pl.x - b.x, dy = (pl.y - 20) - b.y;
      if (std::hypot(dx, dy) < b.r + 18) {
        if (pl.jumpHeld && pl.vy > 0 && pl.y - 10 < b.y && !b.e) { pl.vy = -JUMP * 0.8f; A::sfx("bounce"); b.y += 6; }
        else { P = &pl; popBubble(b, ++chainId); }
      }
    }
  }
  bubbles.erase(std::remove_if(bubbles.begin(), bubbles.end(), [](const Bubble& b) { return b.popT && b.popT >= 0.2f; }), bubbles.end());
  // chain reaction
  for (auto& b : bubbles) if (b.hasChain && !b.popT) { b.chainAt -= dt; if (b.chainAt <= 0) popBubble(b, b.chain); }

  // enemies
  for (auto& ep : enemies) {
    Enemy& e = *ep;
    if (e.caught) continue;
    e.t += dt;
    if (e.dead) {
      // flying corpse: lands and turns into fruit
      e.spin += dt * 12; e.vy = std::min(MAXFALL, e.vy + GRAV * dt); e.x += e.vx * dt; e.y += e.vy * dt;
      float minX = FX + 2 * TS + 14, maxX = FX + FW - 2 * TS - 14;
      if (e.x < minX || e.x > maxX) { e.vx = -e.vx; e.x = U::clamp(e.x, minX, maxX); }
      if (e.y > FY + FH + 30) e.y = FY;
      if (e.t > 0.6f && e.vy > 0) {
        int r = (int)std::floor((e.y - FY) / TS), c = (int)std::floor((e.x - FX) / TS);
        if (r >= 1 && standable(c, r) && e.y - tileTop(r) < 14) { e.gone = true; dropItem(e.x, tileTop(r), e.fruitIdx); }
      }
      if (e.t > 5 && !e.gone) { e.gone = true; dropItem(U::clamp(e.x, FX + 80, FX + FW - 80), FY + 20 * TS, e.fruitIdx); }
      continue;
    }
    const EnemyDef& d = ENEMY.at(e.type);
    std::string kind = d.kind;
    float spd = d.speed * (e.angry ? 1.6f : 1) * (1 + round * 0.02f);
    Player& T = near(e.x, e.y);
    if (kind == "flyer") {
      if (!e.vx) { e.vx = spd * (U::random() < 0.5f ? 1 : -1); e.vy = spd * 0.7f * (U::random() < 0.5f ? 1 : -1); }
      e.vx = U::sign(e.vx) * spd; e.vy = U::sign(e.vy) * spd * 0.7f;
      e.x += e.vx * dt; e.y += e.vy * dt;
      if (e.x < FX + 2 * TS + 16 || e.x > FX + FW - 2 * TS - 16) { e.vx = -e.vx; e.x = U::clamp(e.x, FX + 2 * TS + 16, FX + FW - 2 * TS - 16); }
      if (e.y < FY + TS + 34 || e.y > FY + FH - TS) { e.vy = -e.vy; e.y = U::clamp(e.y, FY + TS + 34, FY + FH - TS); }
      e.face = U::sign(e.vx);
    } else if (kind == "chaser") {
      float tx = T.x - e.x, ty = T.y - 20 - e.y, l = std::hypot(tx, ty); if (l == 0) l = 1;
      e.x += (tx / l) * spd * dt + std::sin(e.t * 2) * 0.5f; e.y += (ty / l) * spd * dt * 0.8f + std::cos(e.t * 3) * 0.6f;
      e.face = U::sign(tx); if (!e.face) e.face = 1;
    } else {
      // walkers, hoppers, shooters
      if (e.onGround) {
        if (kind == "hopper") {
          e.vx = 0; e.jumpT -= dt;
          if (e.jumpT <= 0) {
            e.jumpT = U::rand(0.4f, 1.0f) / (e.angry ? 1.6f : 1); e.face = T.x > e.x ? 1 : -1; if (U::random() < 0.3f) e.face = -e.face;
            e.vx = e.face * spd * 1.6f; e.vy = -JUMP * U::rand(0.7f, 1.0f);
          }
        } else {
          e.think -= dt;
          if (e.think <= 0) { e.think = U::rand(0.5f, 1.5f); if (U::random() < 0.35f) e.face = T.x > e.x ? 1 : -1; }
          if (!groundAhead(e, e.face) && U::random() < 0.6f) e.face = -e.face;
          e.vx = e.face * spd;
          e.jumpT -= dt;
          if (e.jumpT <= 0) { e.jumpT = U::rand(1, 3); if ((T.y < e.y - 50 && std::fabs(T.x - e.x) < 240) || U::random() < 0.15f) e.vy = -JUMP; }
          if (kind == "shooter") {
            e.shotT -= dt;
            if (e.shotT <= 0 && std::fabs(T.y - e.y) < 30 && U::sign(T.x - e.x) == e.face && alive(T)) {
              e.shotT = U::rand(2, 3.5f) / (e.angry ? 1.5f : 1);
              shots.push_back({e.x + e.face * 18, e.y - 18, e.face * 260, 0, d.shot, 0, false, false, 16, 16}); A::sfx("shoot");
            }
          }
        }
      }
      physics(e, dt);
      if (e.hitWall) e.face = -e.face;
    }
    // touching a player hurts
    for (auto& pl : PL) if (alive(pl) && pl.inv <= 0 && overlap(pl, e)) hurtPlayer(pl);
  }
  enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EnemyP& e) { return e->gone; }), enemies.end());
  if (skel) {
    Player& T = near(skel->x, skel->y);
    float tx = T.x - skel->x, ty = T.y - 20 - skel->y, l = std::hypot(tx, ty); if (l == 0) l = 1;
    skel->x += (tx / l) * 95 * dt; skel->y += (ty / l) * 95 * dt; skel->face = U::sign(tx); if (!skel->face) skel->face = 1;
    for (auto& pl : PL) if (alive(pl) && pl.inv <= 0 && std::hypot(pl.x - skel->x, pl.y - 20 - skel->y) < 32) hurtPlayer(pl);
  }
  // enemy shots
  for (auto& s : shots) {
    s.t += dt; s.x += s.vx * dt; s.y += s.vy * dt;
    if (s.kind == "bottle") s.vy += 600 * dt;
    if (!s.friendly) for (auto& pl : PL) if (!s.gone && alive(pl) && pl.inv <= 0 && std::hypot(pl.x - s.x, pl.y - 20 - s.y) < 22) { hurtPlayer(pl); s.gone = true; }
    if (s.x < FX || s.x > FX + FW || s.y > FY + FH + 20) s.gone = true;
  }
  shots.erase(std::remove_if(shots.begin(), shots.end(), [](const Shot& s) { return s.gone; }), shots.end());
  // boss
  if (boss) updateBoss(dt);
  // items
  for (auto& it : items) {
    it.t += dt;
    if (!it.landed) {
      it.vy = std::min(MAXFALL, it.vy + GRAV * dt);
      float oldY = it.y; it.y += it.vy * dt;
      int r = (int)std::floor((it.y - FY) / TS);
      for (int rr = std::max(1, (int)std::floor((oldY - FY) / TS)); rr <= r; rr++) {
        int c = (int)std::floor((it.x - FX) / TS);
        if (standable(c, rr) && oldY <= tileTop(rr) + 1 && it.y >= tileTop(rr)) { it.y = tileTop(rr); it.landed = true; break; }
      }
      if (it.y > FY + FH) it.y = FY + 40;
    }
    for (auto& pl : PL) if (!it.gone && alive(pl) && std::fabs(pl.x - it.x) < 28 && std::fabs(pl.y - it.y) < 34) collect(it, pl);
    if (it.t > 12) it.gone = true;
  }
  items.erase(std::remove_if(items.begin(), items.end(), [](const Item& i) { return i.gone; }), items.end());
  // EXTEND letters float up from the bottom now and then
  letterT -= dt;
  if (letterT <= 0 && clearT < 0) {
    letterT = U::rand(14, 22);
    std::vector<int> need;
    for (int i = 0; i < 6; i++) if (std::find(run->extend.begin(), run->extend.end(), i) == run->extend.end()) need.push_back(i);
    int letterIdx = !need.empty() && U::random() < 0.65f ? need[0] : U::randi(0, 5);
    Bubble b; b.x = FX + U::rand(200, FW - 200); b.y = FY + FH - 30; b.vy = -70; b.r = 22; b.life = 12; b.ph = U::random() * 6; b.letter = "EXTEND"[letterIdx]; b.li = letterIdx;
    bubbles.push_back(b);
  }
  // particles and popups
  for (auto& p : parts) { p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += p.g * dt; }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.t >= p.life; }), parts.end());
  for (auto& p : pops) p.t += dt;
  pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& p) { return p.t >= (p.big ? 2 : 1); }), pops.end());
  // round cleared?
  if (clearT < 0 && enemies.empty() && (!boss || boss->gone)) {
    clearT = 3.5f; skel.reset();
    if (!boss) { A::say(U::pick(std::vector<std::string>{"Round clear!", "Yay! All popped!", "Great job!", "Super!"}), so(1.5f, true)); A::playSong(WORLDS[worldIdx].song); }
  }
  if (clearT >= 0) { clearT -= dt; if (clearT <= 0) nextRound(); }
}
struct Ctl { float mx = 0; bool jumpHeld = false, jumpHit = false, blowHit = false; };
static Ctl readInput(const Player& pl) {
  auto& m = I::mouse;
  Ctl c;
  if (PL.size() < 2) {
    if (I::held("left")) c.mx -= 1;
    if (I::held("right")) c.mx += 1;
    if (I::pad.connected && std::fabs(I::pad.axes[0]) > 0.3f) c.mx = U::sign(I::pad.axes[0]);
    if (I::lastDevice == "mouse" && m.inside) { float dx = m.x - pl.x; if (std::fabs(dx) > 18) c.mx = U::sign(dx); }
    c.jumpHeld = I::held("jump") || (m.buttons & 4) || (m.buttons & 2);
    c.jumpHit = I::hit("jump") || m.rclicked || m.mclicked;
    c.blowHit = I::hit("fire") || m.clicked || (I::pad.connected && (I::pad.pressed.count(1) || I::pad.pressed.count(2)));
    return c;
  }
  // two players: own keys; with two pads each player has one, a single pad belongs to player 2
  if (pl.idx == 0) {
    if (I::keyHeld({"KeyA"})) c.mx -= 1;
    if (I::keyHeld({"KeyD"})) c.mx += 1;
    c.jumpHeld = I::keyHeld({"KeyW"}); c.jumpHit = I::keyHit({"KeyW"}); c.blowHit = I::keyHit({"Space", "ShiftLeft", "KeyC", "KeyX"});
  } else {
    if (I::keyHeld({"ArrowLeft"})) c.mx -= 1;
    if (I::keyHeld({"ArrowRight"})) c.mx += 1;
    c.jumpHeld = I::keyHeld({"ArrowUp"}); c.jumpHit = I::keyHit({"ArrowUp"}); c.blowHit = I::keyHit({"Enter", "NumpadEnter", "ShiftRight", "Numpad0"});
  }
  int n = (int)I::pads.size(), pi = n >= 2 ? pl.idx : n == 1 && pl.idx == 1 ? 0 : -1;
  if (pi >= 0) {
    const auto& pd = I::pads[pi];
    if (std::fabs(pd.axes[0]) > 0.3f) c.mx = U::sign(pd.axes[0]);
    if (pd.buttons[14]) c.mx = -1;
    if (pd.buttons[15]) c.mx = 1;
    c.jumpHeld = c.jumpHeld || pd.buttons[0] || pd.buttons[3];
    c.jumpHit = c.jumpHit || pd.pressed.count(0) || pd.pressed.count(3);
    c.blowHit = c.blowHit || pd.pressed.count(1) || pd.pressed.count(2) || pd.pressed.count(5) || pd.pressed.count(7);
  }
  if (pl.idx == 0 && I::lastDevice == "mouse" && m.inside) {
    float dx = m.x - pl.x; if (std::fabs(dx) > 18) c.mx = U::sign(dx);
    c.jumpHeld = c.jumpHeld || (m.buttons & 6); c.jumpHit = c.jumpHit || m.rclicked || m.mclicked; c.blowHit = c.blowHit || m.clicked;
  }
  return c;
}
static void updatePlayer(Player& P, float dt) {
  Ctl in = readInput(P);
  P.jumpHeld = in.jumpHeld;
  if (P.dead > 0) {
    P.dead -= dt; P.spin += dt * 14; P.vy = std::min(P.vy + GRAV * 0.5f * dt, 200.f); P.y += P.vy * dt * 0.3f;
    if (P.dead <= 0) {
      if (P.st->lives <= 0) {
        P.out = P.st->out = true;
        bool all = true; for (auto& p : PL) all &= p.out;
        if (all) { gameOver(); return; }
        A::say("Player " + std::to_string(P.idx + 1) + " is out!", so(1.4f, true));
        return;
      }
      P.x = SPAWN[P.idx][0]; P.y = FY + 20 * TS; P.vx = 0; P.vy = 0; P.inv = 2.5f; P.spin = 0; P.face = SPAWN[P.idx][1];
    }
  } else {
    float sp = 175 * (P.pow->shoe ? 1.35f : 1);
    P.vx = in.mx * sp;
    if (in.mx) P.face = in.mx;
    if (in.jumpHit && P.onGround) { P.vy = -JUMP; A::sfx("jump"); }
    physics(P, dt);
    P.walk += dt * (in.mx ? 1 : 0);
    P.inv = std::max(0.f, P.inv - dt);
    P.cool -= dt; P.blowT = std::max(0.f, P.blowT - dt);
    if (in.blowHit && P.cool <= 0) {
      P.cool = P.pow->pink ? 0.16f : 0.32f; P.blowT = 0.18f;
      Bubble b; b.x = P.x + P.face * 22; b.y = P.y - 26; b.vx = P.face * 640 * (P.pow->blue ? 1.45f : 1); b.r = 20; b.life = 10; b.ph = U::random() * 6; b.shoot = true; b.own = 0.25f;
      bubbles.push_back(b);
      A::sfx("blow");
    }
  }
  P.blinkT -= dt; if (P.blinkT < 0) { P.blink = !P.blink; P.blinkT = P.blink ? 0.12f : U::rand(2, 4); }
}
static void popBubble(Bubble& b, int chain) {
  if (b.popT) return;
  b.popT = 0.01f;
  A::sfx("pop");
  for (int i = 0; i < 6; i++) parts.push_back({0, b.x, b.y, U::rand(-150, 150), U::rand(-150, 100), 400, 0, 0.5f, 3});
  if (b.e) {
    auto e = b.e; b.e = nullptr;
    int k = ++chains[chain];
    e->caught = false; e->dead = true; e->t = 0; e->spin = 0; e->vx = U::rand(-260, 260); e->vy = -U::rand(450, 650); e->x = b.x; e->y = b.y + 18;
    e->fruitIdx = std::min(6, k - 1 + round / 5);
    long long pts = std::min(64000LL, (long long)(1000 * std::pow(2, k - 1)));
    addScore(pts, b.x, b.y - 30, k > 1 ? "#ffe040" : "#ffffff");
    A::sfx("kill");
    if (k == 2) A::say(U::pick(std::vector<std::string>{"Double pop!", "Combo!"}), so(1.5f));
    else if (k == 3) A::say("Triple pop!", so(1.6f, true));
    else if (k >= 4) A::say(U::pick(std::vector<std::string>{"Amazing!", "Bubble master!", "Wow wow wow!"}), so(1.6f, true));
    else if (U::random() < 0.15f) A::say(U::pick(std::vector<std::string>{"Pop!", "Bye bye!", "Gotcha!", "Hee hee!"}), so(1.6f, false, 2.5f));
    for (int i = 0; i < 6; i++) parts.push_back({1, b.x, b.y, U::rand(-200, 200), U::rand(-250, 50), 300, 0, 0.8f, 6});
  }
  if (b.letter) {
    if (std::find(run->extend.begin(), run->extend.end(), b.li) == run->extend.end()) run->extend.push_back(b.li);
    A::sfx("letter"); pops.push_back({b.x, b.y - 30, std::string(1, b.letter), "#ffe040", 0, 40});
    if (run->extend.size() >= 6) {
      run->extend.clear(); extraLife(); A::sfx("extend"); A::say("Extend! Extra life!", so(1.4f, true));
      pops.push_back({FX + FW / 2, FY + FH / 2, "EXTEND!", "#ff6ab0", 0, 80, true});
    }
  }
  if (b.zap) { shots.push_back({b.x, b.y, P->face * 760, 0, "zap", 0, true, false, 40, 20}); A::sfx("zap"); }
  // neighbours pop too, one after another
  for (auto& o : bubbles) if (&o != &b && !o.popT && !o.hasChain && std::hypot(o.x - b.x, o.y - b.y) < b.r + o.r + 10) { o.hasChain = true; o.chainAt = 0.07f; o.chain = chain; }
}
static void dropItem(float x, float y, int fi) {
  if (U::random() < 0.09f) { items.push_back({x, y - 10, -200, U::pick(std::vector<std::string>{"candy_pink", "candy_blue", "shoe"}), 100}); return; }
  auto& f = FRUITS[std::max(0, std::min(6, fi))];
  items.push_back({x, y - 10, -200, f.first, f.second});
}
static void collect(Item& it, Player& P) {
  it.gone = true;
  if (it.kind.rfind("candy", 0) == 0 || it.kind == "shoe") {
    if (it.kind == "candy_pink") P.pow->pink = true; else if (it.kind == "candy_blue") P.pow->blue = true; else P.pow->shoe = true;
    A::sfx("power"); A::say(it.kind == "shoe" ? "Speedy shoes!" : it.kind == "candy_pink" ? "Rapid bubbles!" : "Long range bubbles!", so(1.5f));
    pops.push_back({it.x, it.y - 40, "POWER UP!", "#80ff90"});
    return;
  }
  A::sfx("fruit");
  addScore(it.pts, it.x, it.y - 30, "#80ff90");
  if (U::random() < 0.12f) A::say(U::pick(std::vector<std::string>{"Yummy!", "Nom nom!", "Delicious!", "Sweet!"}), so(1.6f, false, 3));
}
static void hurtPlayer(Player& P) {
  if (cheat || Test::god) { P.inv = 0.5f; return; }
  P.dead = 1.8f; P.vy = -300; P.spin = 0; P.st->lives--;
  P.pow = P.st->pow = std::make_shared<Pow>();
  A::sfx("hurt");
  A::say(P.st->lives > 0 ? U::pick(std::vector<std::string>{"Ouch!", "Oopsie!", "Owie!", "That hurt!"}) : std::string("Oh no!"), so(1.5f, true));
  for (int i = 0; i < 10; i++) parts.push_back({1, P.x, P.y - 20, U::rand(-200, 200), U::rand(-300, 0), 400, 0, 0.9f, 6});
  // enemies near the start are pushed away so a respawn is fair
  float sx = SPAWN[P.idx][0];
  for (auto& e : enemies) if (!e->caught && !e->dead && std::fabs(e->x - sx) < 140 && std::fabs(e->y - (FY + 20 * TS)) < 80) e->x += sx < FX + FW / 2 ? 200 : -200;
}
static void nextRound() {
  if (round + 1 >= (int)Gfx::maps().size()) { run->won = true; Main::setState("ending"); return; }
  startRound(round + 1);
}

/* ---------- the boss ---------- */
static void hitBoss(int n) {
  if (!boss || boss->dead) return;
  boss->hp -= n; boss->hitT = 0.15f; A::sfx("bossHit");
  addScore(100 * n);
  if (boss->hp <= 0) {
    boss->dead = 0.01f; A::sfx("boom"); A::say("You did it! The boss is bubbled!", so(1.4f, true));
    for (int i = 0; i < 40; i++) parts.push_back({1, boss->x, boss->y, U::rand(-400, 400), U::rand(-400, 200), 300, 0, 1.5f, 8});
    addScore(100000, boss->x, boss->y - 90, "#ffe040");
  }
}
static void updateBoss(float dt) {
  Boss& b = *boss;
  if (b.dead) { b.dead += dt; b.y -= 40 * dt; if (b.dead > 3) b.gone = true; return; }
  b.ph += dt; b.hitT = std::max(0.f, b.hitT - dt);
  float speedUp = 1 + (1 - b.hp / b.maxHp) * 0.8f;
  b.x += b.vx * dt * speedUp; b.y += b.vy * dt * speedUp;
  if (b.x < FX + 2 * TS + b.r || b.x > FX + FW - 2 * TS - b.r) { b.vx = -b.vx; b.x = U::clamp(b.x, FX + 2 * TS + b.r, FX + FW - 2 * TS - b.r); }
  if (b.y < FY + TS + b.r || b.y > FY + FH - TS - b.r) { b.vy = -b.vy; b.y = U::clamp(b.y, FY + TS + b.r, FY + FH - TS - b.r); }
  b.throwT -= dt;
  if (b.throwT <= 0) {
    b.throwT = U::rand(1.6f, 2.6f) / speedUp;
    Player& T = near(b.x, b.y);
    for (int i = -1; i <= 1; i++) { float dx = T.x - b.x, sp = U::rand(200, 300); shots.push_back({b.x, b.y, U::sign(dx) * sp + i * 90, -320.f + i * 40, "bottle", 0, false, false, 18, 18}); }
    A::sfx("shoot");
  }
  // lightning bubbles rise from the floor
  if (U::random() < dt * 0.6f) { Bubble z; z.x = FX + U::rand(120, FW - 120); z.y = FY + FH - 30; z.vy = -70; z.r = 22; z.life = 10; z.ph = U::random() * 6; z.zap = true; bubbles.push_back(z); }
  for (auto& pl : PL) if (alive(pl) && pl.inv <= 0 && std::hypot(pl.x - b.x, pl.y - 20 - b.y) < b.r + 14) hurtPlayer(pl);
  for (auto& s : shots) if (s.friendly && std::hypot(s.x - b.x, s.y - b.y) < b.r + 20 && !s.gone) { s.gone = true; hitBoss(6); }
}
static void drawBoss(Canvas& ctx, float t) {
  const Boss& b = *boss;
  ctx.save(); ctx.translate(b.x, b.y);
  if (b.dead) ctx.globalAlpha(std::max(0.f, 1 - b.dead / 3));
  float face = U::sign(near(b.x, b.y).x - b.x); if (!face) face = 1;
  float sq = 1 + std::sin(t * 5) * 0.04f;
  ctx.save(); ctx.scale(face * sq * BOSS_BIG, BOSS_BIG / sq); Gfx::spr(ctx, "boss", b.hitT > 0 ? Tint::Bright : Tint::None); ctx.restore();
  ctx.restore();
  if (b.dead) { ctx.save(); ctx.globalAlpha(0.6); Bubble bb; bb.x = b.x; bb.y = b.y; bb.r = b.r * 1.3f; bb.life = 9; bubbleDraw(ctx, bb, t); ctx.restore(); }
  // health bar
  if (!b.dead) {
    float w = 400;
    ctx.fillStyle("rgba(0,0,0,0.6)"); ctx.fillRect(W / 2 - w / 2, FY + 6, w, 14); ctx.fillStyle("#ff4a6a"); ctx.fillRect(W / 2 - w / 2, FY + 6, (w * b.hp) / b.maxHp, 14);
    ctx.strokeStyle("#fff"); ctx.lineWidth(2); ctx.strokeRect(W / 2 - w / 2, FY + 6, w, 14);
  }
}

/* ---------- drawing ---------- */
static void star(Canvas& ctx, float x, float y, float r) {
  ctx.beginPath();
  for (int i = 0; i < 10; i++) { float a = -U::PI / 2 + (i * U::PI) / 5, rr = i % 2 ? r * 0.45f : r; ctx.lineTo(x + std::cos(a) * rr, y + std::sin(a) * rr); }
  ctx.closePath(); ctx.fill();
}
static void drawSidebars(Canvas& ctx, float t);
static void drawGame(Canvas& ctx, float t) {
  drawBackground(ctx, worldIdx, t);
  ctx.save(); ctx.clipRect(FX, FY, FW, FH);
  ctx.fillStyle("rgba(0,0,0,0.25)"); ctx.fillRect(FX, FY, FW, FH);
  if (ctx.scale() != mapK) { mapK = ctx.scale(); renderMap(); }
  ctx.drawImage(mapImg, FX, FY);
  for (auto& it : items) { if (it.t > 9 && (int)std::floor(t * 8) % 2) continue; fruitDraw(ctx, it.kind, it.x, it.y, t); }
  for (auto& e : enemies) if (!e->caught) enemyDraw(ctx, e->draw(), t, 0, e->dead ? e->spin : 0);
  if (skel) enemyDraw(ctx, skel->draw(), t);
  if (boss) drawBoss(ctx, t);
  for (auto& P : PL)
    if (!P.out && (P.dead > 0 || !(P.inv > 0 && (int)std::floor(t * 12) % 2))) {
      PuffOpt o; o.t = t; o.walk = P.walk; o.moving = P.vx != 0 && P.onGround; o.jump = !P.onGround; o.blow = P.blowT > 0; o.blink = P.blink;
      o.spin = P.dead > 0 ? P.spin : 0; o.dizzy = P.dead > 0; o.gold = cheat; o.p2 = P.idx == 1; o.body = cheat || P.idx;
      puff(ctx, P.x, P.y, P.face, o);
    }
  for (auto& b : bubbles) bubbleDraw(ctx, b, t);
  for (auto& s : shots) {
    std::string key = s.kind == "snow" ? "shot_snow" : s.kind == "fire" ? "shot_fire" : s.kind == "bottle" ? "shot_bottle" : "";
    if (!key.empty()) {
      ctx.save(); ctx.translate(s.x, s.y);
      if (s.kind == "fire") { float f = U::sign(s.vx); ctx.scale(f ? f : 1, 1); ctx.scale(1 + std::sin(t * 30) * 0.06f, 1 - std::sin(t * 30) * 0.06f); }
      else ctx.rotate(s.t * (s.kind == "bottle" ? 10 : 6));
      Gfx::spr(ctx, key); ctx.restore();
    } else if (s.kind == "zap") {
      float dir = U::sign(s.vx);
      ctx.strokeStyle("#fff8a0"); ctx.lineWidth(6); ctx.beginPath(); float x = s.x - dir * 60; ctx.moveTo(x, s.y);
      for (int i = 0; i < 6; i++) { x += dir * 12; ctx.lineTo(x, s.y + (drawRng() - 0.5f) * 24); }
      ctx.stroke(); ctx.strokeStyle("#ffe040"); ctx.lineWidth(2); ctx.stroke();
    }
  }
  for (auto& p : parts) {
    float k = p.t / p.life;
    if (p.k == 0) { ctx.fillStyle(rgba(200, 255, 255, 1 - k)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, TAU); ctx.fill(); }
    else { ctx.fillStyle(rgba(255, 240, 120, 1 - k)); star(ctx, p.x, p.y, p.r); }
  }
  ctx.restore();
  // frame around the playfield
  ctx.strokeStyle(OUT); ctx.lineWidth(6); ctx.strokeRect(FX - 3, FY - 3, FW + 6, FH + 6);
  for (auto& p : pops) {
    float k = p.t / (p.big ? 2 : 1);
    ctx.save(); ctx.translate(p.x, p.y - k * 40); float s = k < 0.1f ? 0.5f + k * 5 : 1; ctx.scale(s, s); ctx.globalAlpha(k > 0.75f ? (1 - k) * 4 : 1);
    UI::txt(ctx, p.text, 0, 0, p.size, p.col.c_str());
    ctx.restore();
  }
  drawSidebars(ctx, t);
}
static void drawSidebars(Canvas& ctx, float t) {
  UI::txt(ctx, "SCORE", 64, 60, 24, "#ff8ac8");
  UI::txt(ctx, U::fmt((double)run->score), 64, 92, 22, "#ffffff");
  UI::txt(ctx, "HI", 64, 140, 22, "#ffe060");
  UI::txt(ctx, U::fmt((double)std::max(run->score, UI::bestScore())), 64, 168, 18, "#ffffff");
  UI::txt(ctx, "LIVES", 64, 230, 22, "#80ff90");
  if (PL.size() < 2) {
    const Player& P = PL[0];
    for (int i = 0; i < std::min(5, P.st->lives); i++) { PuffOpt o; o.t = t; o.s = 0.75f; puff(ctx, 40 + (i % 2) * 48.f, 290 + (i / 2) * 60.f, 1, o); }
    if (P.pow->pink) fruitDraw(ctx, "candy_pink", 40, 520, t);
    if (P.pow->blue) fruitDraw(ctx, "candy_blue", 88, 520, t);
    if (P.pow->shoe) fruitDraw(ctx, "shoe", 64, 570, t);
  } else
    for (int i = 0; i < (int)PL.size(); i++) {
      // two players: a dragon with the number of lives, power-ups underneath
      const Player& P = PL[i];
      float y = 322 + i * 150.f;
      UI::bodyText(ctx, "PLAYER " + std::to_string(i + 1), 64, y - 58, 16, i ? "#8ac8ff" : "#80ff90");
      PuffOpt o; o.t = t; o.s = 0.7f; o.p2 = i == 1; o.body = i == 1; o.dizzy = P.out;
      puff(ctx, 36, y, 1, o);
      UI::txt(ctx, P.out ? "OUT" : "×" + std::to_string(P.st->lives), 92, y - 20, 24, P.out ? "#ff6a8a" : "#ffffff");
      if (P.pow->pink) fruitDraw(ctx, "candy_pink", 30, y + 50, t);
      if (P.pow->blue) fruitDraw(ctx, "candy_blue", 66, y + 50, t);
      if (P.pow->shoe) fruitDraw(ctx, "shoe", 100, y + 50, t);
    }
  float rx = W - 64;
  UI::txt(ctx, "ROUND", rx, 60, 24, "#6ad0ff");
  UI::txt(ctx, std::to_string(round + 1), rx, 96, 40, "#ffffff");
  UI::bodyText(ctx, WORLDS[worldIdx].name, rx, 132, 15, "#ffe0f8");
  for (int i = 0; i < 6; i++) {
    bool got = std::find(run->extend.begin(), run->extend.end(), i) != run->extend.end();
    float y = 200 + i * 60.f;
    Bubble b; b.x = rx; b.y = y; b.r = 24; b.ph = (float)i; b.life = 9;
    bubbleDraw(ctx, b, t);
    UI::txt(ctx, std::string(1, "EXTEND"[i]), rx, y + 2, 26, got ? LETTER_COL[i] : "rgba(255,255,255,0.25)", Align::Center, got);
  }
  if (hurry && (int)std::floor(t * 3) % 2) UI::txt(ctx, "HURRY!", rx, 600, 24, "#ff4a6a");
  if (cheat) { ctx.fillStyle("#ffd040"); ctx.beginPath(); ctx.arc(W - 12, H - 12, 4, 0, TAU); ctx.fill(); }
}

/* ---------- states ---------- */
static bool tapped() { return I::hit("confirm") || I::hit("fire") || I::mouse.clicked; }
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }
struct RoundIntro : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0; Main::setCursor(false);
    const World& wd = WORLDS[worldIdx];
    A::playSong(wd.song);
    std::string n = std::to_string(round + 1);
    std::string line = round == 15 ? "Final round! Here comes the boss!"
                       : round % 3 == 0 ? "Round " + n + ". Welcome to the " + wd.name + "!"
                                        : U::pick(std::vector<std::string>{"Round " + n + ". Ready? Go!", "Round " + n + ". Bubble time!", "Round " + n + ". Let's pop!"});
    Main::later(0.25f, [line] { A::say(line, so(1.4f, true)); });
  }
  void input(float) override { if (t > 0.6f && tapped()) t = 99; }
  void update(float dt) override { t += dt; if (t > 2.4f) Main::setState("play"); }
  void draw(Canvas& ctx) override {
    drawGame(ctx, t);
    float k = std::min(1.f, t * 3);
    ctx.fillStyle(rgba(20, 0, 40, 0.45 * k)); ctx.fillRect(FX, FY, FW, FH);
    ctx.save(); ctx.translate(W / 2, H / 2); ctx.scale(k, k);
    UI::txt(ctx, round == 15 ? "FINAL ROUND" : "ROUND " + std::to_string(round + 1), 0, -40, 84, "#ffe060");
    UI::txt(ctx, upper(WORLDS[worldIdx].name), 0, 30, 40, "#ffffff");
    if (t > 1.2f) UI::txt(ctx, "READY?", 0, 100, 44, "#ff8ac8");
    ctx.restore();
  }
};
struct PlayState : State {
  float t = 0;
  bool paused = false, isOver = false;
  UI::Menu pauseMenu;
  PlayState() {
    auto fixed = [](const char* s) { return std::function<std::string()>([s] { return std::string(s); }); };
    pauseMenu.items = {
      {fixed("RESUME"), [this] { paused = false; Main::setCursor(false); }, nullptr, nullptr},
      {fixed("HOW TO PLAY"), [] { Arg a; a.back = "play"; Main::setState("controls", a); }, nullptr, nullptr},
      {fixed("OPTIONS"), [] { Arg a; a.back = "play"; Main::setState("options", a); }, nullptr, nullptr},
      {fixed("QUIT TO TITLE"), [this] { paused = false; Main::setState("title"); }, nullptr, nullptr}};
    pauseMenu.y = 300;
  }
  void enter(const Arg& a) override { if (a.resume) { paused = true; return; } paused = false; isOver = false; chains.clear(); Main::setCursor(false); }
  void pause() { if (!paused && !isOver) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); Main::setCursor(true); } }
  void input(float) override {
    if (paused) { if (I::hit("pause") && t > 0) { paused = false; Main::setCursor(false); return; } UI::menuInput(pauseMenu); return; }
    if (I::hit("pause")) pause();
  }
  bool frozen = false;  // test scenes: the picture stands still
  void update(float dt) override { if (paused || frozen) return; t += dt; if (!isOver) BP::update(dt); }
  void draw(Canvas& ctx) override {
    drawGame(ctx, t);
    if (clearT >= 0 && clearT < 3.3f) UI::txt(ctx, boss ? "THE BOSS IS POPPED!" : "ROUND CLEAR!", W / 2, H / 2, 64, "#80ff90");
    if (paused) { ctx.fillStyle("rgba(20,0,40,0.65)"); ctx.fillRect(0, 0, W, H); UI::txt(ctx, "PAUSED", W / 2, 210, 84, "#ffe060"); UI::menuDraw(ctx, pauseMenu, (float)Main::clock()); }
  }
};
static bool over() { return play->isOver; }
static void gameOver() { play->isOver = true; A::jingle("gameover"); A::say("Game over. Bubble trouble!", so(1.3f, true)); Main::setState("gameover"); }
struct GameOver : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(float) override { if (t > 1.5f && tapped()) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 8) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawBackground(ctx, worldIdx, t);
    ctx.fillStyle("rgba(20,0,40,0.5)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "GAME OVER", W / 2, 220, 100, "#ff6ab0");
    UI::txt(ctx, "SCORE " + U::fmt((double)run->score), W / 2, 330, 48, "#ffffff");
    UI::bodyText(ctx, "You reached round " + std::to_string(round + 1) + " – " + WORLDS[worldIdx].name, W / 2, 390, 26, "#ffe0f8");
    if (PL.size() < 2) { PuffOpt o; o.t = t; o.dizzy = true; o.spin = std::sin(t * 2) * 0.3f; o.s = 2; puff(ctx, W / 2, 560, 1, o); }
    else
      for (int i = 0; i < 2; i++) { PuffOpt o; o.t = t; o.dizzy = true; o.spin = std::sin(t * 2 + i) * 0.3f; o.s = 2; o.p2 = i == 1; o.body = i == 1; puff(ctx, W / 2 + (i ? 110 : -110), 560, i ? -1.f : 1.f, o); }
  }
};
struct Ending : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; A::playSong("ending"); A::say("Hooray! You popped them all. Thank you for playing!", so(1.4f, true)); Main::setCursor(true); addScore(50000); }
  void input(float) override { if (t > 2 && tapped()) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 25) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawBackground(ctx, 0, t);
    attract(ctx, t);
    UI::txt(ctx, "HOORAY!", W / 2, 130, 110, "#ffe060");
    for (int i = 0; i < 5; i++) {
      bool two = PL.size() > 1 && i % 2 == 1;
      PuffOpt o; o.t = t; o.s = 1.6f; o.jump = true; o.p2 = two; o.body = two;
      puff(ctx, W / 2 - 240 + i * 120.f, 380 - std::fabs(std::sin(t * 4 + i)) * 60, i % 2 ? -1.f : 1.f, o);
    }
    UI::txt(ctx, "FINAL SCORE " + U::fmt((double)run->score), W / 2, 500, 48, "#ffffff");
    UI::bodyText(ctx, "King Grumble is bubbled and peace returns to the bubble lands. +50,000 bonus", W / 2, 556, 24, "#ffe0f8");
    if (t > 2) UI::bodyText(ctx, "Click or press a button", W / 2, 650, 22, "#ffe0f8");
  }
};

std::string stageLabel() { return run->won ? "ALL" : std::to_string(run->round + 1); }
void onCheat(bool on) { if (on && run) run->cheated = true; }
void pausePlay() { if (play && Main::state == "play") play->pause(); }
bool paused() {
  if (Main::state == "play") return play && play->paused;
  return (Main::state == "options" || Main::state == "controls") && UI::fromPlay();
}
bool playing() { return play && Main::state == "play" && !play->paused; }

void initGame() {
  static const char* T[6] = {"windup", "frog", "bee", "penguin", "imp", "ghost"};
  for (int i = 0; i < 14; i++) {
    Bubble b; b.x = U::random() * W; b.y = H + U::random() * H; b.r = 16 + U::random() * 18; b.ph = U::random() * 6; b.life = 9;
    if (i % 3 == 0) { b.e = std::make_shared<Enemy>(); b.e->type = T[i % 6]; b.e->ph = (float)i; b.e->onGround = true; }
    titleBubbles.push_back(b);
  }
  play = new PlayState();
  registerState("roundintro", new RoundIntro());
  registerState("play", play);
  registerState("gameover", new GameOver());
  registerState("ending", new Ending());
}

/* ---------- test hooks ---------- */
namespace Test {
void roundAt(int n, int players) { newGame(players); startRound(n); }
// pop every monster (as if trapped and popped at once)
void clear() { for (auto& e : enemies) if (!e->dead) { Bubble b; b.x = e->x; b.y = e->y - 18; b.e = e; e->caught = true; bubbles.push_back(b); } for (auto& b : bubbles) if (b.e) popBubble(b, ++chainId); if (boss) hitBoss(1000); }
// the same still scene as /tmp/bp/scene.js builds in the browser: round 5, two players, monsters, bubbles and fruit
void scene() {
  newGame(2); startRound(4); Main::setState("play"); play->frozen = true; play->t = 0;
  run->score = 12340; run->extend = {0, 2};
  for (size_t i = 0; i < enemies.size(); i++) { auto& e = enemies[i]; e->ph = 0; e->angry = i % 3 == 1; e->face = i % 2 ? -1 : 1; }
  auto caught = enemies[0]; caught->caught = true;
  Bubble a; a.x = 400; a.y = 300; a.r = 20; a.life = 9; a.ph = 0; a.e = caught; bubbles.push_back(a);
  Bubble b; b.x = 700; b.y = 180; b.r = 20; b.life = 9; b.ph = 1; bubbles.push_back(b);
  Bubble c; c.x = 900; c.y = 420; c.r = 22; c.life = 9; c.ph = 2; c.letter = 'X'; c.li = 1; bubbles.push_back(c);
  for (auto [x, k, pts] : std::vector<std::tuple<float, const char*, int>>{{560.f, "cherry", 100}, {820.f, "donut", 600}, {640.f, "shoe", 100}}) { Item it{x, 664, 0, k, pts}; it.landed = true; items.push_back(it); }
  auto& d = *enemies[2]; d.dead = true; d.spin = 0.8f; d.x = 1000; d.y = 300;
  PL[0].x = 300; PL[0].y = 664; PL[0].inv = 0; PL[0].blink = false; PL[1].x = 1000; PL[1].y = 664; PL[1].inv = 0; PL[1].face = -1; PL[1].blink = false;
  PL[0].pow->pink = true;
}
std::string info() {
  if (!run) return "";
  char b[300];
  std::snprintf(b, sizeof b, "round %d, score %lld, lives %d%s, enemies %d, bubbles %d, items %d, time %.0f", round + 1, run->score, run->pl.empty() ? 0 : run->pl[0].lives,
                run->pl.size() > 1 ? (", P2 " + std::to_string(run->pl[1].lives)).c_str() : "", (int)enemies.size(), (int)bubbles.size(), (int)items.size(), roundT);
  return b;
}
// a simple autopilot for test runs (one player, keyboard): pop the trapped monsters, collect fruit, blow bubbles at
// monsters on the same height, otherwise walk towards the nearest one and jump when it is higher up
static float jumpWait = 0, fireWait = 0;
static void key(const char* k, bool down) { if (down) I::keys.insert(k); else I::keys.erase(k); }
void autopilot(float dt) {
  if (!run || Main::state != "play" || play->paused || PL.empty()) { key("ArrowLeft", false); key("ArrowRight", false); return; }
  Player& p = PL[0];
  I::lastDevice = "keyboard";
  jumpWait -= dt; fireWait -= dt;
  float tx = p.x, ty = p.y; bool shoot = false;
  const Bubble* bb = nullptr; float bd = 1e9f;
  for (auto& b : bubbles) if (b.e && !b.popT) { float d = std::hypot(b.x - p.x, b.y - p.y); if (d < bd) { bd = d; bb = &b; } }
  const Item* it = nullptr;
  for (auto& i : items) if (std::hypot(i.x - p.x, i.y - p.y) < 250) { it = &i; break; }
  if (bb) { tx = bb->x; ty = bb->y + 20; }
  else if (it) { tx = it->x; ty = it->y; }
  else {
    const Enemy* best = nullptr; float ed = 1e9f;
    for (auto& e : enemies) if (!e->dead && !e->caught) { float d = std::fabs(e->x - p.x) + std::fabs(e->y - p.y) * 2; if (d < ed) { ed = d; best = e.get(); } }
    if (boss && !boss->dead) { tx = boss->x; ty = boss->y; shoot = std::fabs(boss->y - p.y + 20) < 120; }
    else if (best) {
      tx = best->x; ty = best->y;
      if (std::fabs(best->y - p.y) < 30 && std::fabs(best->x - p.x) < 420) { shoot = true; tx = best->x - U::sign(best->x - p.x) * 120; if (U::sign(best->x - p.x) != p.face) tx = best->x; }
    }
  }
  float dx = tx - p.x;
  key("ArrowLeft", dx < -10); key("ArrowRight", dx > 10);
  if (shoot && fireWait <= 0) { I::pressed.insert("KeyX"); fireWait = 0.35f; }
  if (ty < p.y - 40 && p.onGround && jumpWait <= 0) { I::pressed.insert("ArrowUp"); I::keys.insert("ArrowUp"); jumpWait = 0.5f; }
  else if (jumpWait < 0.2f) I::keys.erase("ArrowUp");
}
}  // namespace Test
}  // namespace BP
