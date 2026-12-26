// KUMITE CROWN (native): fighters, moves, stages, settings and pictures (counterpart of fighters.js, data.js and
// the loading part of audio.js)
#include <cstdio>
#include <fstream>
#include <list>
#include <sstream>
#include "paths.h"
#include "game.h"
#include "store.h"

std::mt19937 U::rngEngine{std::random_device{}()};
float U::stepK = 1;
std::string U::fmt(double n) {
  long long v = (long long)std::floor(n);
  bool neg = v < 0;
  std::string s = std::to_string(neg ? -v : v), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return neg ? "-" + o : o;
}

namespace KC {
/* ---------- settings ---------- */
SettingsT Settings;
void SettingsT::load() {
  music = (int)Store::getNum("music", 7); sfx = (int)Store::getNum("sfx", 8); voice = (int)Store::getNum("voice", 8);
  difficulty = (int)Store::getNum("difficulty", 1); rounds = (int)Store::getNum("rounds", 2);
  shake = Store::getBool("shake", true);
  scanlines = Store::getBool("scanlines", true);  // on by default, as in the browser version
  timer = Store::getBool("timer", true);
}
void SettingsT::save() const {
  Store::set("music", (double)music); Store::set("sfx", (double)sfx); Store::set("voice", (double)voice);
  Store::set("difficulty", (double)difficulty); Store::set("rounds", (double)rounds);
  Store::setBool("shake", shake); Store::setBool("scanlines", scanlines); Store::setBool("timer", timer);
}

/* ---------- normal moves. Times in ticks (60 per second). level: high/mid hit standing and crouching guards,
   low must be blocked crouching, over (jump attacks) must be blocked standing. ---------- */
static Move mv(const char* frame, const char* pre, int start, int active, int rec, float dmg, float stun, int hs, int bs, float push, const char* level,
               const char* sfx, const char* whiff, float voice, std::function<void(Move&)> extra = nullptr) {
  Move m;
  m.frame = frame; m.pre = pre; m.start = start; m.active = active; m.rec = rec; m.dmg = dmg; m.stun = stun; m.hs = hs; m.bs = bs; m.push = push;
  m.level = level; m.sfx = sfx; m.whiff = whiff; m.voice = voice;
  if (extra) extra(m);
  return m;
}
const std::map<std::string, Move> NORMALS = {
  {"lp", mv("lp", "idle1", 3, 3, 7, 4, 4, 12, 8, 3.2f, "high", "lp", "swL", 0.25f, [](Move& m) { m.cancel = true; })},
  {"hp", mv("hp", "idle1", 6, 4, 16, 11, 12, 19, 13, 4.6f, "high", "hp", "swH", 0.6f, [](Move& m) { m.shake = 2; })},
  {"lk", mv("lk", "walk0", 4, 3, 9, 5, 5, 13, 9, 3.4f, "mid", "lk", "swL", 0.25f, [](Move& m) { m.cancel = true; })},
  {"hk", mv("hk", "lk", 8, 4, 18, 13, 14, 20, 14, 5.0f, "high", "hk", "swH", 0.6f, [](Move& m) { m.shake = 2; })},
  {"clp", mv("clp", "crouch", 3, 3, 7, 4, 4, 12, 8, 3.0f, "mid", "lp", "swL", 0.2f, [](Move& m) { m.crouch = true; m.cancel = true; })},
  {"chp", mv("clp", "crouch", 5, 4, 14, 9, 10, 17, 12, 4.0f, "mid", "hp", "swH", 0.5f, [](Move& m) { m.crouch = true; m.reach = 6; })},
  {"clk", mv("chk", "crouch", 4, 3, 9, 5, 4, 13, 9, 3.0f, "low", "lk", "swL", 0.2f, [](Move& m) { m.crouch = true; m.cancel = true; m.shortv = 14; })},
  {"chk", mv("chk", "crouch", 7, 4, 22, 11, 12, 0, 14, 2.0f, "low", "hk", "swH", 0.6f, [](Move& m) { m.crouch = true; m.kd = true; })},
  {"jlp", mv("jp", "", 3, 10, 0, 6, 6, 14, 9, 2.6f, "over", "lp", "swL", 0.2f, [](Move& m) { m.air = true; })},
  {"jhp", mv("jp", "", 5, 7, 0, 11, 12, 18, 12, 3.2f, "over", "hp", "swH", 0.5f, [](Move& m) { m.air = true; })},
  {"jlk", mv("jk", "", 3, 12, 0, 6, 6, 14, 9, 2.6f, "over", "lk", "swL", 0.2f, [](Move& m) { m.air = true; })},
  {"jhk", mv("jk", "", 5, 8, 0, 12, 13, 18, 12, 3.2f, "over", "hk", "swH", 0.5f, [](Move& m) { m.air = true; })},
};

/* ---------- special moves: S1 = down, down-forward, forward + punch; S2 = ... + kick (or the special buttons) ---------- */
static Special spc(const char* name, const char* type, std::function<void(Special&)> f) { Special s; s.name = name; s.type = type; f(s); return s; }
const std::vector<Def> ROSTER = {
  {"tora", "TORA", "JAPAN", 1, 168, 38, 2.3f, 1.8f, -9.6f, 3.0f, 1000, 1.0f, 1.0f, "#3a4fb8",
   {"Karate master of a mountain temple.", "Hunts the strongest fighters to", "test his tiger style."}, "Train harder. Then come back.",
   spc("TORA BLAST", "projectile", [](Special& s) { s.fx = "orb"; s.charge = 12; s.after = 22; s.speed = 4.6f; s.dmg = 11; s.chip = 3; s.stun = 10; }),
   spc("RISING FANG", "rising", [](Special& s) { s.vy = -10.5f; s.vx = 1.6f; s.invuln = 7; s.dmg = 14; s.stun = 14; s.rec = 14; }),
   "male", "Fireball. Uppercut that beats jumps."},
  {"valka", "VALKA", "NORWAY", 2, 170, 38, 2.1f, 1.7f, -9.4f, 2.9f, 1040, 1.08f, 0.95f, "#c23a2a",
   {"Shield-maiden from the frozen fjords.", "Her hammer fists shake the ground", "like a winter storm."}, "Go home and sing of your defeat!",
   spc("FROST HAMMER", "ground", [](Special& s) { s.fx = "ice"; s.charge = 16; s.after = 26; s.speed = 3.7f; s.dmg = 12; s.chip = 3; s.stun = 12; }),
   spc("STORM SPIN", "spin", [](Special& s) { s.time = 40; s.vx = 2.6f; s.hits = 3; s.every = 12; s.dmg = 4; s.stun = 5; s.rec = 20; }),
   "female", "Ground shockwave (block low). Spinning arms."},
  {"ginga", "GINGA", "BRAZIL", 3, 164, 34, 2.7f, 2.2f, -10.0f, 3.4f, 980, 1.0f, 1.12f, "#1f9a4e",
   {"Capoeira queen of the carnival streets.", "Never stops moving, never stops", "smiling, never stops kicking."}, "You can't stop the rhythm!",
   spc("MEIA LUA", "dashkick", [](Special& s) { s.pre = 6; s.time = 20; s.vx = 4.6f; s.dmg = 12; s.stun = 12; }),
   spc("SAMBA FLIP", "flip", [](Special& s) { s.vy = -9.0f; s.vx = 3.2f; s.invuln = 8; s.dmg = 12; s.stun = 12; s.rec = 10; }),
   "female", "Dashing spin kick. Flip kick from above."},
  {"batu", "BATU", "MONGOLIA", 4, 186, 48, 2.0f, 1.6f, -8.9f, 2.6f, 1140, 1.24f, 0.9f, "#b0283c",
   {"Undefeated wrestling champion of", "the steppe festival. Strong as a", "mountain, proud as an eagle."}, "The steppe has a new legend!",
   spc("STEPPE CHARGE", "charge", [](Special& s) { s.time = 32; s.vx = 5.0f; s.armor = 1; s.dmg = 13; s.stun = 12; }),
   spc("EAGLE SLAM", "grab", [](Special& s) { s.range = 84; s.dmg = 24; s.stun = 20; }),
   "male", "Armoured shoulder charge. Grab slam up close."},
  {"mirae", "MIRAE", "KOREA", 5, 160, 34, 2.6f, 2.1f, -10.0f, 3.3f, 950, 0.93f, 1.1f, "#ff6ab4",
   {"Pop idol and taekwondo black belt.", "Sells out stadiums at night and", "kicks the competition by day."}, "Thank you, fans! Saranghae!",
   spc("HEART BEAT", "projectile", [](Special& s) { s.fx = "wave"; s.charge = 12; s.after = 20; s.speed = 5.2f; s.dmg = 10; s.chip = 3; s.stun = 9; }),
   spc("ENCORE KICK", "rising", [](Special& s) { s.vy = -10.0f; s.vx = 2.2f; s.invuln = 6; s.dmg = 13; s.stun = 13; s.rec = 14; }),
   "female", "Fast sound wave. Spinning kick that beats jumps."},
  {"frida", "FRIDA", "SWEDEN", 6, 166, 36, 2.2f, 1.8f, -9.5f, 3.0f, 1000, 1.02f, 1.0f, "#7fd8ff",
   {"Princess of the ice palace in the", "far north. Her touch freezes rivers;", "her temper melts nothing."}, "Your fire has gone cold.",
   spc("FROST SHARD", "projectile", [](Special& s) { s.fx = "shard"; s.charge = 14; s.after = 22; s.speed = 3.6f; s.dmg = 12; s.chip = 3; s.stun = 12; }),
   spc("GLACIER GLIDE", "dashkick", [](Special& s) { s.pre = 5; s.time = 22; s.vx = 5.2f; s.dmg = 11; s.stun = 10; s.level = "low"; }),
   "female", "Slow ice shard. Sliding kick (block low)."},
  {"serafina", "SERAFINA", "ITALY", 7, 168, 36, 2.4f, 2.0f, -9.8f, 3.1f, 1000, 1.05f, 1.05f, "#d0203a",
   {"Queen of the Venetian carnival.", "One smile and you forget to block.", "One kiss and you forget your name."}, "Ciao, bello. Better luck next time.",
   spc("BACIO FATALE", "projectile", [](Special& s) { s.fx = "kiss"; s.charge = 10; s.after = 22; s.speed = 3.2f; s.dmg = 8; s.chip = 2; s.stun = 26; }),
   spc("TARANTELLA", "spin", [](Special& s) { s.time = 36; s.vx = 2.3f; s.hits = 3; s.every = 11; s.dmg = 5; s.stun = 6; s.rec = 18; }),
   "female", "Dizzying kiss. Spinning heel kicks."},
  {"xenth", "XENTH", "UNKNOWN", 8, 180, 38, 2.3f, 2.0f, -9.8f, 3.0f, 990, 1.04f, 1.0f, "#40e0b0",
   {"Visitor from a dying star. Came to", "study the strongest fighters on", "Earth. Up close. Very close."}, "Earthling specimen... analysed.",
   spc("PLASMA ORB", "projectile", [](Special& s) { s.fx = "plasma"; s.charge = 12; s.after = 22; s.speed = 4.0f; s.dmg = 11; s.chip = 3; s.stun = 11; }),
   spc("PHASE SHIFT", "teleport", [](Special& s) { s.dmg = 13; s.stun = 13; }),
   "alien", "Plasma orb. Teleports behind and slashes."},
};
const Def* byId(const std::string& id) { for (auto& r : ROSTER) if (r.id == id) return &r; return nullptr; }

const std::vector<StageDef> STAGES = {
  {},
  {"TIGER TEMPLE", "Japan", "mus_stage1", "petals", "#f08a3c"},
  {"FJORD HARBOR", "Norway", "mus_stage2", "snow", "#16235c"},
  {"CARNIVAL STREET", "Brazil", "mus_stage3", "confetti", "#0a1450"},
  {"STEPPE FESTIVAL", "Mongolia", "mus_stage4", "dust", "#2f8ee6"},
  {"NEON STAGE", "Korea", "mus_stage5", "confetti", "#1a0838"},
  {"ICE PALACE", "Sweden", "mus_stage6", "snow", "#0a1840"},
  {"GRAND CANAL", "Italy", "mus_stage7", "roses", "#f09050"},
  {"MOTHERSHIP", "Orbit", "mus_stage8", "spores", "#06020f"},
};

/* ---------- pictures ---------- */
namespace Assets {
std::unordered_map<std::string, std::unordered_map<std::string, Frame>> frames;
std::map<int, StageInfo> stages;
std::map<std::string, std::vector<Rect>> fx;
std::map<std::string, std::map<std::string, Rect>> portraits;
static std::string dir;
static std::map<std::string, Img> pics;
static Img empty;

static bool loadPng(const std::string& name, Img& out) {
  BLImage im;
  std::string path = dir + "/img/" + name + ".png";
  if (im.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing %s\n", path.c_str()); return false; }
  if (im.format() != BL_FORMAT_PRGB32) im.convert(BL_FORMAT_PRGB32);
  out.img = im; out.w = (float)im.width(); out.h = (float)im.height(); out.pix = true;
  return true;
}
const Img& img(const std::string& name) {
  auto it = pics.find(name);
  if (it != pics.end()) return it->second;
  Img im;
  if (!loadPng(name, im)) return empty;
  return pics[name] = im;
}
// fighter sheets (1024 pixels wide) and stage layers are big: only those of the current fight stay
void keepOnly(const std::vector<std::string>& names) {
  for (auto it = pics.begin(); it != pics.end();) {
    const std::string& k = it->first;
    bool big = k.rfind("stage", 0) == 0;
    for (auto& r : ROSTER) if (k.rfind(r.id, 0) == 0) big = true;
    bool keep = std::find(names.begin(), names.end(), k) != names.end();
    if (big && !keep) it = pics.erase(it); else ++it;
  }
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  std::ifstream f(osPath(dir + "/gen/data.txt"));
  if (!f) { std::fprintf(stderr, "missing %s/gen/data.txt\n", dir.c_str()); return false; }
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream s(line);
    std::string kind;
    s >> kind;
    if (kind == "frame") {
      std::string id, name; Frame fr{};
      s >> id >> name >> fr.x >> fr.y >> fr.w >> fr.h >> fr.ax >> fr.ay >> fr.front[0] >> fr.front[1] >> fr.box[0] >> fr.box[1] >> fr.box[2] >> fr.box[3];
      frames[id][name] = fr;
    } else if (kind == "stage") {
      int n; StageInfo si{};
      s >> n >> si.farW >> si.midW >> si.midH >> si.floorW >> si.floorH;
      stages[n] = si;
    } else if (kind == "fx") {
      std::string k; Rect r{};
      s >> k >> r.x >> r.y >> r.w >> r.h;
      fx[k].push_back(r);
    } else if (kind == "portrait") {
      std::string id, k; Rect r{};
      s >> id >> k >> r.x >> r.y >> r.w >> r.h;
      portraits[id][k] = r;
    }
  }
  bool ok = true;
  for (const char* k : {"fx", "fx2", "logo", "title", "portraits"}) ok &= img(k).ok();
  return ok && !frames.empty();
}
}  // namespace Assets
}  // namespace KC
