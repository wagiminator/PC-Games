// KUMITE CROWN (native): the fighters, their moves, the stages, the assets and the fight
// (counterpart of fighters.js, data.js, draw.js, stage.js, fighter.js, fight.js and cpu.js)
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "canvas.h"
#include "input.h"

namespace KC {
constexpr int W = 640, H = 360;  // the game draws into a 640 x 360 pixel screen that is scaled up without smoothing
constexpr float GROUND = 334;    // feet line on screen
constexpr float WORLD = 1000;    // width of a stage

/* ---------- settings (audio.js) ---------- */
struct SettingsT {
  int music = 7, sfx = 8, voice = 8, difficulty = 1, rounds = 2;
  bool shake = true, scanlines = true, timer = true;
  void load();
  void save() const;
};
extern SettingsT Settings;

/* ---------- moves (fighters.js) ---------- */
// one attack: a normal move, or the hit box of a special move or a projectile
struct Move {
  std::string name, frame, pre;
  int start = 0, active = 0, rec = 0;
  float dmg = 0, stun = 0;
  int hs = 0, bs = 0;
  float push = 0;
  std::string level = "mid", sfx, whiff;
  float voice = 0;
  bool cancel = false, crouch = false, air = false, kd = false, special = false;
  float reach = 0, shortv = 0, shake = 0, chip = 0, launch = 0;
  int multi = 0;
};
extern const std::map<std::string, Move> NORMALS;

struct Special {
  std::string name, type, fx, level;
  float charge = 0, after = 0, speed = 0, dmg = 0, chip = 0, stun = 0, vy = 0, vx = 0, invuln = 0, rec = 0, time = 0, hits = 0, every = 0, pre = 0,
        armor = 0, range = 0;
};
struct Def {
  std::string id, name, country;
  int stage;
  float h, push, walk, back, jumpV, jumpX;
  int hp;
  float power, speed;
  std::string color;
  std::vector<std::string> bio;
  std::string quote;
  Special s1, s2;
  std::string voice, desc;
};
extern const std::vector<Def> ROSTER;
const Def* byId(const std::string& id);

struct StageDef { std::string name, place, music, fx, sky; };
extern const std::vector<StageDef> STAGES;  // index 1..8

/* ---------- sprite data (data.js) and pictures ---------- */
struct Frame { int x, y, w, h, ax, ay; int front[2]; int box[4]; };
struct Rect { int x, y, w, h; };
struct StageInfo { int farW, midW, midH, floorW, floorH; };
namespace Assets {
extern std::unordered_map<std::string, std::unordered_map<std::string, Frame>> frames;  // fighter -> frame name -> frame
extern std::map<int, StageInfo> stages;
extern std::map<std::string, std::vector<Rect>> fx;
extern std::map<std::string, std::map<std::string, Rect>> portraits;  // id -> body / bust
bool init(const std::string& dataDir);
// a picture from img/ by name; big ones (fighters, stages) are loaded on first use
const Img& img(const std::string& name);
// keep only the fighter and stage pictures of the coming fight in memory
void keepOnly(const std::vector<std::string>& names);
}  // namespace Assets

/* ---------- drawing helpers (draw.js) ---------- */
namespace Draw {
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align = Align::Left, bool outline = false);
void text(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, Align align = Align::Left, bool outline = false);
float measure(Canvas& ctx, const std::string& s, float size);
void star(Canvas& ctx, float x, float y, float r, const char* color);
void panel(Canvas& ctx, float x, float y, float w, float h, float alpha = 0.78f);
void medal(Canvas& ctx, float x, float y, bool won);
}  // namespace Draw

class Fight;
class Fighter;

/* ---------- stage (stage.js) ---------- */
class Stage {
 public:
  explicit Stage(int n);
  void update();
  void draw(Canvas& ctx, float cam);
  void drawFront(Canvas& ctx, float cam);
  std::string dustColor;
 private:
  struct Part { float x, y, z, ph, vx, vy; std::string c; bool front; };
  struct Flash { float x, y; int t; std::string c; };
  int n;
  const StageDef* def;
  StageInfo info;
  const Img *farImg, *midImg, *floorImg;  // (not "far": a macro on Windows)
  std::vector<Part> parts;
  std::vector<Flash> flashes;
  Part newPart(bool any);
  void drawParts(Canvas& ctx, float cam, bool front);
};

/* ---------- a fighter (fighter.js) ---------- */
struct Ctrl {
  Input::Dirs h;
  unsigned held = 0, pressed = 0;
  std::string cmd;
};
using CtrlFn = std::function<Ctrl(Fighter&)>;
struct Box { float x, y, w, h; Move m; bool valid = false; };

class Fighter {
 public:
  Fighter(const Def* def, int side, const std::string& palette);
  const Def* def;
  std::string id, palette;
  int side;
  const std::unordered_map<std::string, Frame>* fr;
  const Img* img;
  int maxHp;
  CtrlFn ctrl;
  std::vector<int> hist;
  int wins = 0;
  Fight* fight = nullptr;

  float x = 0, y = GROUND, vx = 0, vy = 0;
  int face = 1;
  float hp = 0, shownHp = 0, redHp = 0;
  std::string state = "intro", frame = "idle0", thrownFrame = "hit";
  int t = 0;
  bool spinFlip = false;
  std::optional<Move> move, airAtk;
  int airAtkT = 0;
  struct Sp { Special d; std::string which; Box box; bool caught = false; };
  std::optional<Sp> sp;
  int hitDone = 0, hits = 0, hitstop = 0, stunT = 0, invuln = 0, armor = 0;
  float stun = 0;
  int dizzyT = 0, flash = 0, combo = 0, comboShow = 0, comboN = 0;
  bool crouchBlock = false, crouchHit = false, koed = false, jflip = false, throwBack = false, bounced = false;
  Fighter* grabbed = nullptr;
  Fighter* holder = nullptr;
  int jdir = 0, lastDx = 99;  // (undefined at first in the browser version)
  float rot = 0, alpha = 1;
  struct In { int dx = 0, dy = 0, num = 5; unsigned held = 0, pressed = 0; std::string cmd; } in;

  void reset(float x0);
  bool grounded() const { return y >= GROUND - 0.01f; }
  Fighter& opp();
  void set(const std::string& st, const std::string& fr = "");
  bool canAct() const { return state == "stand" || state == "crouch" || state == "walk" || state == "land"; }
  void faceOpp();
  void voice(const std::string& kind, float chance = 1);
  void update();
  bool throwable() const;
  Box activeBox();
  Box hurtBox();
  void draw(Canvas& ctx, float camX, bool shadowOnly = false);
  void startDizzy();

 private:
  void readInput();
  bool qcf() const;
  const char* pressedAny(unsigned mask) const;
  void idleAnim();
  bool tryActions();
  void startAttack(const std::string& name);
  void attackTick();
  Box boxAtFront(const std::string& frameName, float reach = 0, float shortv = 0);
  void airTick(bool live);
  void startThrow(bool backwards);
  void throwTick();
  bool startSpecial(const std::string& which);
  void specialTick();
  void fallTick();
  void blit(Canvas& ctx, const Frame& f, float dx, float dy);
};

/* ---------- one match (fight.js) ---------- */
struct FightOpts {
  const Def *def1, *def2;
  std::string pal1, pal2, mode;
  int stage = 1;
  CtrlFn ctrl1, ctrl2;
  int toWin = 2;
  bool timer = true, showScore = true;
  long long score[2] = {0, 0};
  struct Result { int winner; long long score[2]; };
  std::function<void(const Result&)> onEnd;
};
struct Projectile {
  std::string type, level;
  float x, y, vx, dmg, chip, stun;
  bool ground = false, dead = false;
  Fighter* owner = nullptr;
  int t = 0;
  float w = 44, h = 30;
};
struct Effect { std::string type, kind, color; float x, y, vx = 0, vy = 0, r = 0, rot = 0; int t = 0, life = 10; };

class Fight {
 public:
  explicit Fight(const FightOpts& o);
  FightOpts o;
  std::unique_ptr<Fighter> f[2];
  std::unique_ptr<Stage> stage;
  int round = 0, toWin = 2;
  bool timerOn = true;
  long long score[2] = {0, 0};
  int tick = 0;
  struct { float x; } cam{(WORLD - W) / 2};
  int shakeT = 0, flashT = 0, slow = 0;
  float shakeA = 0;
  std::vector<Effect> fx;
  std::vector<Projectile> projectiles;
  struct Banner { std::string text; int t, life; float y, size; std::string color; };
  std::vector<Banner> texts;
  bool paused = false;
  std::string phase = "intro";
  int pt = 0, time = 99, timeT = 0;
  Fighter* winner = nullptr;
  Fighter* loser = nullptr;
  bool perfect = false;
  int downAt = 0, declared = 0;
  struct Bonus { int side, t; long long time, vit; bool perfect; };
  std::optional<Bonus> bonusText;
  float roundDmg[2] = {0, 0};

  void update();
  void draw(Canvas& ctx);
  // attX: where the blow came from (a projectile is not where its owner stands)
  void onKO(Fighter* att, Fighter* def, const float* attX = nullptr);
  void applyDamage(Fighter* att, Fighter* def, float dmg, float stun, bool chip = false);
  void spawnProjectile(Fighter* owner, Projectile p);
  void dust(float x, float s = 1, const std::string& color = "");
  void shake(float a);
  void flashScreen(int n);
  void spark(float x, float y, const std::string& kind);
  void drawStars(Canvas& ctx, float x, float y, int t);

 private:
  void startRound();
  void banner(const std::string& text, int t, float size = 32, const std::string& color = "#ffd23f");
  void phaseTick();
  void timeOver();
  void declare();
  void endRound();
  void separate();
  void camera();
  void hits();
  bool canBlock(Fighter& d, const std::string& level);
  // projectile: the attacker is the projectile (x), its owner gives side and power
  void resolve(Fighter* att, Fighter* def, const Move& m, const Box* box, const Projectile* proj = nullptr);
  void updateProjectiles();
  void updateFx();
  void drawHud(Canvas& ctx);
  void drawProjectile(Canvas& ctx, const Projectile& p, float cam);
  void drawEffect(Canvas& ctx, const Effect& e, float cam);
};

/* ---------- the CPU opponent (cpu.js) ---------- */
CtrlFn makeCPU(int level);
}  // namespace KC
