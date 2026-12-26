// GARDEN SIEGE (native): the painted sprites (js/gfx.js, js/sprites.js) and the zombie skeleton (js/rig.js).
// Every frame of the atlas is cut out once and halved step by step (a mipmap chain); a sprite is drawn from the level
// closest above its size on screen. Tinted copies (slowed, hypnotized, asleep, ...) are made on first use, like the
// browser's source-atop canvases.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <array>
#include <unordered_map>
#include "paths.h"
#include "game.h"
#include "states.h"

namespace GS {
namespace D { bool loadBackgrounds(const Str& dir); }
namespace Gfx {
struct Frame { int atlas = 0; float sx, sy, sw, sh, dx, dy, dw, dh; std::vector<BLImage> mips; BLImage crop; };
static std::unordered_map<Str, Frame> F;
static std::unordered_map<Str, std::vector<BLImage>> tinted;
// fitZombie: while measuring, sprites only extend this box
static float* measureBB = nullptr;

static std::vector<BLImage> mipChain(const BLImage& src) {
  std::vector<BLImage> m{src};
  while (m.back().width() > 4 && m.back().height() > 4) {
    const BLImage& last = m.back();
    int w = (last.width() + 1) / 2, h = (last.height() + 1) / 2;
    BLImage im(w, h, BL_FORMAT_PRGB32);
    BLContext g(im);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, w, h), last);
    g.end();
    m.push_back(im);
  }
  return m;
}
static const BLImage& level(const std::vector<BLImage>& mips, const BLMatrix2D& m, float sw, float sh, float dw, float dh) {
  double kx = std::hypot(m.m00, m.m01), ky = std::hypot(m.m10, m.m11);
  double ratio = std::min(sw / std::max(1e-6, std::fabs(dw) * kx), sh / std::max(1e-6, std::fabs(dh) * ky));
  int l = ratio >= 2 ? (int)std::floor(std::log2(ratio)) : 0;
  return mips[std::min<size_t>(l, mips.size() - 1)];
}

bool load(const Str& dir) {
  std::ifstream f(osPath(dir + "/gen/frames.txt"));
  if (!f) return false;
  BLImage atlas;
  if (atlas.read_from_file((dir + "/img/atlas0.png").c_str()) != BL_SUCCESS) return false;
  atlas.convert(BL_FORMAT_PRGB32);
  Str line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    Str kind, name;
    in >> kind;
    if (kind != "frame") continue;
    Frame fr;
    in >> name >> fr.atlas >> fr.sx >> fr.sy >> fr.sw >> fr.sh >> fr.dx >> fr.dy >> fr.dw >> fr.dh;
    BLImage crop((int)fr.sw, (int)fr.sh, BL_FORMAT_PRGB32);
    BLContext g(crop);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    g.blit_image(BLPointI(0, 0), atlas, BLRectI((int)fr.sx, (int)fr.sy, (int)fr.sw, (int)fr.sh));
    g.end();
    fr.mips = mipChain(crop);
    F[name] = std::move(fr);
  }
  return !F.empty() && D::loadBackgrounds(dir);
}
bool has(const Str& key) { return F.count(key) > 0; }
Rect rect(const Str& key) {
  auto it = F.find(key);
  if (it == F.end()) return {0, 0, 0, 0};
  return {it->second.dx, it->second.dy, it->second.dw, it->second.dh};
}

static BLRgba32 tintOf(const Str& m) {
  if (m == "slow") return rgba(110, 185, 255, 0.42f);
  if (m == "hyp") return rgba(190, 100, 235, 0.42f);
  if (m == "dark") return rgba(0, 0, 0, 0.2f);
  if (m == "sleep") return rgba(30, 30, 70, 0.38f);
  if (m == "red") return rgba(255, 40, 20, 0.35f);
  return rgba(10, 20, 60, 0.5f);  // night
}
static const std::vector<BLImage>& tintedOf(const Str& key, const Frame& f, const Str& mode) {
  Str id = key + "|" + mode;
  auto it = tinted.find(id);
  if (it != tinted.end()) return it->second;
  BLImage im((int)f.sw, (int)f.sh, BL_FORMAT_PRGB32);
  BLContext g(im);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.blit_image(BLPointI(0, 0), f.mips[0]);
  g.set_comp_op(BL_COMP_OP_SRC_ATOP);
  size_t a = 0;
  while (a <= mode.size()) {
    size_t p = mode.find('+', a);
    g.set_fill_style(tintOf(mode.substr(a, p == Str::npos ? Str::npos : p - a)));
    g.fill_all();
    if (p == Str::npos) break;
    a = p + 1;
  }
  g.end();
  return tinted.emplace(id, mipChain(im)).first->second;
}

// draw a sprite into its game-unit rectangle (relative to the current origin)
void spr(Canvas& c, const Str& key, const Str& mode) {
  auto it = F.find(key);
  if (it == F.end()) return;
  const Frame& f = it->second;
  if (measureBB) {
    const BLMatrix2D& m = c.c.user_transform();
    for (float px : {f.dx, f.dx + f.dw})
      for (float py : {f.dy, f.dy + f.dh}) {
        BLPoint p = m.map_point(px, py);
        measureBB[0] = std::min(measureBB[0], (float)p.x); measureBB[1] = std::min(measureBB[1], (float)p.y);
        measureBB[2] = std::max(measureBB[2], (float)p.x); measureBB[3] = std::max(measureBB[3], (float)p.y);
      }
    return;
  }
  const auto& mips = mode.empty() ? f.mips : tintedOf(key, f, mode);
  const BLImage& im = level(mips, c.c.final_transform(), f.sw, f.sh, f.dw, f.dh);
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(f.dx, f.dy, f.dw, f.dh), im);
}
void sprAt(Canvas& c, const Str& key, float x, float y, float s, float rot, const Str& mode) {
  c.save(); c.translate(x, y); if (rot != 0) c.rotate(rot); if (s != 1) c.scale(s, s); spr(c, key, mode); c.restore();
}

/* ================= items ================= */
void drawItem(Canvas& c, const Str& kind, float x, float y, float s) {
  static const std::map<Str, Str> ITEM = {{"bucket", "it_bucket"}, {"helmet", "it_helmet"}, {"door", "it_door"}, {"ladder", "it_ladder"}, {"pogo", "it_pogo"}, {"jack", "it_jack"}, {"pick", "it_pick"}};
  auto it = ITEM.find(kind);
  if (it != ITEM.end()) sprAt(c, it->second, x, y, s);
}

/* ================= plants ================= */
static float ageOf(const Plant& p) { return p.age; }
static void sway(Canvas& c, const Plant& p, float amt = 1, float ph = 0) {
  float a = ageOf(p) * 2.1f + ph + p.col * 0.7f + p.row * 1.3f;
  c.transform(1, 0, std::sin(a) * 0.035 * amt, 1 + std::sin(a * 1.3f) * 0.02 * amt, 0, 0);
}
static void recoil(Canvas& c, const Plant& p, float T = 0.25f) {
  if (!(p.anim > 0)) return;
  float k = U::clamp(p.anim / T, 0, 1);
  c.translate(-4 * k, 0); c.scale(1 - 0.07 * k, 1 + 0.05 * k);
}
static Str sleepy(const Plant& p) { return p.asleep ? "sleep" : ""; }
static void zzz(Canvas& c, const Plant& p) {
  if (p.asleep) D::text(c, "z", 22 + std::sin(ageOf(p) * 2) * 3, -70 - std::fmod(ageOf(p) * 12, 16.f), 16, "#fff");
}
struct StdOpt { float sway = 1; bool doSway = true, doRecoil = true; float T = 0.25f; };
static void stdDraw(Canvas& c, const Plant& p, const Str& key, StdOpt o = {}) {
  c.save(); if (o.doSway) sway(c, p, o.sway); if (o.doRecoil) recoil(c, p, o.T);
  spr(c, key, sleepy(p)); c.restore(); zzz(c, p);
}
static std::function<void(Canvas&, Plant&)> stdF(const Str& key, StdOpt o = {}) { return [key, o](Canvas& c, Plant& p) { stdDraw(c, p, key, o); }; }
static StdOpt sw(float v) { StdOpt o; o.sway = v; return o; }
static StdOpt rT(float T) { StdOpt o; o.T = T; return o; }
static StdOpt noRecoil() { StdOpt o; o.doRecoil = false; return o; }
static std::function<void(Canvas&, Plant&)> swell(const Str& key) {
  return [key](Canvas& c, Plant& p) {
    float t = p.t, mx = key == "cherry" ? 1.1f : 1.f;
    float s = t < mx ? 1 + (mx - t) * (key == "cherry" ? 0.35f : 0.3f) : 1;
    c.save(); c.scale(s, s); spr(c, key, s > 1.15f && std::sin(ageOf(p) * 30) > 0 ? "red" : sleepy(p)); c.restore(); zzz(c, p);
  };
}
static std::function<void(Canvas&, Plant&)> damaged(Strs keys, std::vector<float> steps) {
  return [keys, steps](Canvas& c, Plant& p) {
    float r = p.hp / (p.maxHp > 0 ? p.maxHp : (p.hp > 0 ? p.hp : 1));
    Str k = keys[0];
    for (size_t i = 0; i < steps.size(); i++) if (r < steps[i]) k = keys[i + 1];
    c.save(); sway(c, p, 0.4f); spr(c, k); c.restore();
  };
}
static void glowSun(Canvas& c, const Plant& p, float x, float y, float r = 40) {
  if (p.glow > 0) D::circle(c, x, y, r, rgba(255, 240, 140, p.glow * 0.55f), nullptr, 0);
}
static void fumeCloud(Canvas& c, float a, float len) {
  for (int i = 0; i < 9; i++) {
    float x = 50 + (1 - a) * len * (i / 9.f + 0.1f) * 1.2f;
    D::circle(c, x, -30 + std::sin(i * 2.f) * 8, 16 + i * 1.5f, rgba(205, 150, 255, a * 0.55f), nullptr, 0);
  }
}
static void setPlantDraws() {
  std::map<Str, std::function<void(Canvas&, Plant&)>> PD = {
    {"pea", stdF("pea")}, {"frost", stdF("frost")}, {"double", stdF("double")}, {"gatling", stdF("gatling")}, {"split", stdF("split")}, {"trio", stdF("trio")},
    {"cactus", stdF("cactus")}, {"star", stdF("star", sw(1.4f))}, {"puff", stdF("puff")}, {"sea", stdF("sea")}, {"cattail", stdF("cattail")},
    {"cabbage", stdF("cabbage", rT(0.4f))}, {"corn", stdF("corn", rT(0.4f))}, {"melon", stdF("melon", rT(0.4f))}, {"wmelon", stdF("wmelon", rT(0.4f))},
    {"swirl", stdF("swirl")}, {"lily", [](Canvas& c, Plant& p) { StdOpt o; o.sway = 0.3f; o.doRecoil = false; stdDraw(c, p, "lily", o); }},
    {"pot", [](Canvas& c, Plant& p) { StdOpt o; o.doSway = false; o.doRecoil = false; stdDraw(c, p, "pot", o); }},
    {"kelp", stdF("kelp", sw(2.2f))},
    {"lantern", [](Canvas& c, Plant& p) { float g = 0.6f + std::sin(ageOf(p) * 3) * 0.15f; D::circle(c, 0, -62, 46, rgba(255, 240, 150, 0.22f * g), nullptr, 0); stdDraw(c, p, "lantern"); }},
    {"sunbloom", [](Canvas& c, Plant& p) { glowSun(c, p, 0, -58); stdDraw(c, p, "sunbloom", sw(1.3f)); }},
    {"twinsun", [](Canvas& c, Plant& p) { glowSun(c, p, -20, -62, 32); glowSun(c, p, 20, -62, 32); stdDraw(c, p, "twinsun", sw(1.3f)); }},
    {"marigold", stdF("marigold", sw(1.3f))},
    {"coffee", [](Canvas& c, Plant& p) { c.save(); c.translate(0, std::sin(ageOf(p) * 4) * 3); spr(c, "coffee"); c.restore(); }},
    {"torch", [](Canvas& c, Plant& p) { c.save(); c.transform(1, 0, 0, 1 + std::sin(ageOf(p) * 9) * 0.025, 0, 0); spr(c, "torch"); c.restore(); }},
    {"cherry", swell("cherry")}, {"doom", swell("doom")}, {"icecap", swell("icecap")}, {"pepper", swell("pepper")},
    {"nut", damaged({"nut", "nut_1", "nut_2"}, {0.66f, 0.33f})}, {"tall", damaged({"tall", "tall_1", "tall_2"}, {0.66f, 0.33f})},
    {"pumpkin", damaged({"pumpkin", "pumpkin_1"}, {0.5f})}, {"garlic", damaged({"garlic", "garlic_1"}, {0.4f})},
    {"bnut", [](Canvas& c, Plant&) { spr(c, "bnut"); }}, {"gnut", [](Canvas& c, Plant&) { c.save(); c.scale(1.8, 1.8); spr(c, "nut"); c.restore(); }},
    {"spike", [](Canvas& c, Plant& p) { c.save(); if (p.anim > 0) c.scale(1, 1.25); spr(c, "spike"); c.restore(); }},
    {"spikerock", [](Canvas& c, Plant& p) { c.save(); if (p.anim > 0) c.scale(1, 1.2); spr(c, "spikerock"); c.restore(); }},
    {"muncher", [](Canvas& c, Plant& p) { float ch = std::fabs(std::sin(ageOf(p) * 8)); c.save(); c.scale(1 + ch * 0.06, 1 - ch * 0.08); spr(c, "muncher"); c.restore(); }},
    {"dawn", [](Canvas& c, Plant& p) { float s = p.grow > 0 ? 0.55f / 0.8f : 1; c.save(); c.scale(s, s); stdDraw(c, p, "dawn", noRecoil()); c.restore(); }},
    {"fume", [](Canvas& c, Plant& p) { stdDraw(c, p, "fume", rT(0.6f)); if (p.anim > 0) fumeCloud(c, p.anim / 0.6f, 360); }},
    {"gloom", [](Canvas& c, Plant& p) {
       stdDraw(c, p, "gloom", rT(0.8f));
       if (p.anim > 0) for (int i = 0; i < 10; i++) { float a = i / 10.f * U::TAU, r = 40 + (0.8f - p.anim) * 140; D::circle(c, std::cos(a) * r, -40 + std::sin(a) * r * 0.7f, 20, rgba(190, 130, 255, p.anim * 0.6f), nullptr, 0); }
     }},
    {"shy", [](Canvas& c, Plant& p) { float h = 1 - p.hide * 0.65f; c.save(); c.scale(1 + (1 - h) * 0.25, h); spr(c, "shy", sleepy(p)); c.restore(); zzz(c, p); }},
    {"magnet", [](Canvas& c, Plant& p) { stdDraw(c, p, "magnet", noRecoil()); if (!p.item.empty()) drawItem(c, p.item, 0, -96, 0.6f); }},
    {"goldmag", stdF("goldmag", noRecoil())},
    {"umbrella", [](Canvas& c, Plant& p) { float up = p.anim > 0 ? 1 : 0; c.save(); c.translate(0, -up * 18); c.scale(1 + up * 0.25, 1 + up * 0.1); sway(c, p, 0.6f); spr(c, "umbrella"); c.restore(); }},
    {"blover", [](Canvas& c, Plant& p) { c.save(); if (p.blown) c.transform(1, 0, std::sin(ageOf(p) * 40) * 0.25, 1, 0, 0); else sway(c, p, 1.5f); spr(c, "blover"); c.restore(); }},
    {"snap", [](Canvas& c, Plant& p) {
       bool chewing = p.chew > 0, closed = chewing || p.bite > 0;
       c.save();
       if (chewing) { float k = std::fabs(std::sin(ageOf(p) * 3)); c.scale(1.04 + k * 0.05, 1 - k * 0.05); } else sway(c, p, 1.2f);
       spr(c, closed ? "snap_c" : "snap"); c.restore();
     }},
    {"squash", [](Canvas& c, Plant& p) { float sq = p.state == "land" ? 0.45f : 1; c.save(); c.scale(1 + (1 - sq) * 0.6, sq); if (p.state.empty()) sway(c, p, 0.6f); spr(c, "squash"); c.restore(); }},
    {"mine", [](Canvas& c, Plant& p) {
       if (!(p.armed || p.preview)) { spr(c, "mine_0"); return; }
       float up = 1 - std::max(0.f, p.rise) / 0.4f;
       c.save(); c.clipRect(-60, -140, 120, 150); c.translate(0, (1 - up) * 40); spr(c, "mine"); c.restore();
       Rect r = rect("mine");
       if (p.armed && std::sin(ageOf(p) * 10) > 0) D::circle(c, r.x + r.w / 2, r.y + 6 + (1 - up) * 40, 9, "rgba(255,60,40,0.55)", nullptr, 0);
     }},
    {"cob", [](Canvas& c, Plant& p) {
       spr(c, p.ready ? "cob" : "cob_0");
       if (!p.ready && p.t < 1e8f) { D::rr(c, -10, 4, 90, 6, 3, "#333", nullptr, 0); D::rr(c, -10, 4, 90 * (1 - p.t / 35), 6, 3, "#ffd23a", nullptr, 0); }
     }},
  };
  for (auto& [id, f] : PD) PLANTS[id].draw = f;
}

/* ================= the zombie skeleton (rig.js) ================= */
// Cut-out parts (head, jaw, torso, upper arm, forearm, hand, thigh, shin) driven by two-bone inverse kinematics.
// Facing left, origin on the ground between the feet.
static const float HIP_Y = -47, HIP_N = -1, HIP_F = 4;
struct V2 { float x, y; };
static const V2 PIV{1, -47}, SF{-12, -85}, SB{9, -86}, NECK{-2, -98}, HEAD{-4, -117}, JAW{4, 15};
static const float UA = 20, FA = 20, PALM = 7, TH = 22, SH = 20;
static const std::map<Str, std::array<int, 4>> RIG = {
  {"walker", {0, 0, 0, 0}}, {"flag", {0, 0, 0, 0}}, {"cone", {0, 0, 0, 0}}, {"bucket", {0, 0, 0, 0}}, {"door", {0, 0, 0, 0}}, {"floatie", {0, 0, 0, 0}}, {"balloon", {0, 0, 0, 0}},
  {"pole", {0, 1, 0, 1}}, {"paper", {0, 2, 0, 0}}, {"football", {0, 3, 0, 2}}, {"dancer", {1, 4, 0, 3}}, {"backup", {2, 5, 0, 4}}, {"snorkel", {3, 0, 0, 0}},
  {"dolphin", {0, 6, 0, 0}}, {"jack", {0, 7, 0, 5}}, {"miner", {4, 8, 0, 0}}, {"pogo", {0, 9, 0, 0}}, {"yeti", {5, 10, 2, 6}}, {"bungee", {0, 11, 0, 0}},
  {"ladder", {0, 12, 0, 0}}, {"imp", {0, 13, 0, 0}}, {"giant", {0, 14, 0, 7}}, {"redeye", {10, 15, 1, 8}}, {"sledder", {6, 16, 0, 0}},
  {"peahead", {7, 0, 0, 0}}, {"nuthead", {8, 0, 0, 0}},
  {"zed", {9, 17, 0, 0}}, {"driver", {0, 18, 0, 0}}, {"driver2", {0, 19, 0, 0}},
};
static const int SLEEVE[20] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 16, 16, 17, 13, 4, 14, 15};
struct Info { Str id; std::array<int, 4> r; };
static Info infoOf(const Str& look) {
  auto it = RIG.find(look);
  if (it == RIG.end()) return {"walker", {0, 0, 0, 0}};
  return {look == "driver2" ? "driver" : look, it->second};
}
// gait: stride, foot lift, lean
static std::array<float, 3> gaitOf(const Str& id) {
  if (id == "pole" || id == "paperRage") return {9, 9, 0.2f};
  if (id == "football") return {9, 8, 0.24f};
  if (id == "giant" || id == "redeye") return {9, 7, 0.05f};
  if (id == "imp") return {6, 7, 0.1f};
  if (id == "yeti") return {7.5f, 6, 0.1f};
  return {6.5f, 6, 0.07f};
}
// two-bone IK from root r to target t: joint and end; bend chooses the side of the joint
static std::pair<V2, V2> ik(V2 r, V2 t, float a, float b, float bend) {
  float dx = t.x - r.x, dy = t.y - r.y, d = std::hypot(dx, dy);
  float mx = a + b - 0.01f, mn = std::fabs(a - b) + 0.5f;
  if (d > mx) { dx *= mx / d; dy *= mx / d; d = mx; }
  if (d < mn) { float k = mn / std::max(d, 0.001f); dx *= k; dy *= k; d = mn; }
  float th = std::atan2(dy, dx), al = std::acos(U::clamp((a * a + d * d - b * b) / (2 * a * d), -1, 1));
  float an = th + bend * al;
  return {{r.x + a * std::cos(an), r.y + a * std::sin(an)}, {r.x + dx, r.y + dy}};
}
static void seg(Canvas& c, const Str& key, V2 a, V2 b, float len, const Str& mode) {
  float dx = b.x - a.x, dy = b.y - a.y;
  c.save(); c.translate(a.x, a.y); c.rotate(std::atan2(dy, dx) - U::PI / 2); c.scale(1, U::clamp(std::hypot(dx, dy) / len, 0.5f, 1.4f));
  spr(c, key, mode); c.restore();
}
static V2 add(V2 p, float x, float y) { return {p.x + x, p.y + y}; }
static void drawArm(Canvas& c, const Info& I, V2 sh, V2 target, bool grip, const Str& mode, bool lost) {
  auto [e, p] = ik(sh, target, UA, FA + PALM, -1);
  seg(c, "zu" + std::to_string(SLEEVE[I.r[1]]), sh, e, UA, mode);
  if (lost) return;
  V2 w{e.x + (p.x - e.x) * (FA / (FA + PALM)), e.y + (p.y - e.y) * (FA / (FA + PALM))};
  seg(c, "zf" + std::to_string(I.r[2]), e, w, FA, mode);
  c.save(); c.translate(w.x, w.y); c.rotate(std::atan2(p.y - e.y, p.x - e.x) - U::PI / 2);
  spr(c, Str(grip ? "zg" : "zo") + std::to_string(I.r[2]), mode); c.restore();
}
static void drawLeg(Canvas& c, const Info& I, V2 hip, V2 ankle, const Str& mode) {
  auto [k, a] = ik(hip, ankle, TH, SH, 1);
  seg(c, "zq" + std::to_string(I.r[3]), hip, k, TH, mode);
  seg(c, "zn" + std::to_string(I.r[3]), k, a, SH, mode);
}
static void centred(Canvas& c, const Str& key, float cx, float cy, float s = 1, float rot = 0) {
  Rect r = rect(key);
  c.save(); c.translate(cx, cy); if (rot != 0) c.rotate(rot); if (s != 1) c.scale(s, s); c.translate(-(r.x + r.w / 2), -(r.y + r.h / 2)); spr(c, key); c.restore();
}

struct Pose {
  float sw, lean, up, tilt, jaw;
  V2 an, af, hn{0, 0}, hf{0, 0};
  bool gn = false, gf = false;
  float stick = 0;
  bool hasClub = false; V2 clubH{0, 0}; float clubR = 0;
  std::function<void(Canvas&)> item;
};
// the item held in the hands: hand targets and its drawing in the upper-body frame
static bool items(const Str& id, const Zombie& z, Pose& P, float t) {
  struct It { V2 f; V2 b; bool hasB = false, gf = true, gb = true; float tilt = 0; std::function<void(Canvas&)> draw; };
  std::optional<It> it;
  if (id == "pogo" && z.pogo) { float y = P.stick; it = It{{-12, y - 28}, {8, y - 28}, true, true, true, 0, [y](Canvas& c) { sprAt(c, "it_pogo", -2, y, 1); }}; }
  else if (id == "door" && z.shield) { float cx = -50, cy = -72 + P.sw * 1.5f; it = It{{cx + 21, cy - 13}, {cx + 21, cy + 13}, true, true, true, 0, [cx, cy](Canvas& c) { sprAt(c, "it_door", cx, cy, 1.05f); }}; }
  else if (id == "paper" && z.armor) { float cx = -27, cy = -80 + P.sw; it = It{{cx - 15, cy + 19}, {cx + 17, cy + 7}, true, true, true, 0.12f, [cx, cy](Canvas& c) { centred(c, "it_paper", cx, cy, 1, -0.06f); }}; }
  else if (id == "flag") {
    float hx = -34, hy = -80 + P.sw, swv = P.sw;
    it = It{{hx, hy}, {0, 0}, false, true, true, 0, [hx, swv, t](Canvas& c) { c.save(); c.translate(hx - 22, swv - 26); c.translate(22, -150); c.transform(1, std::sin(t * 3) * 0.04, 0, 1, 0, 0); c.translate(-22, 150); spr(c, "it_flag"); c.restore(); }};
  } else if (id == "ladder" && z.shield) {
    float push = z.placing > 0 ? (0.8f - z.placing) * 45 : 0, cx = -40 - push, cy = -70 + P.sw;
    it = It{{cx, cy - 14}, {cx + 12, cy + 6}, true, true, true, 0, [cx, cy](Canvas& c) { sprAt(c, "it_ladder", cx, cy, 1); }};
  } else if (id == "jack" && z.box) {
    float cx = -24, cy = -62 + P.sw, a = t * 7, ax = cx + 21.5f, ay = cy;
    it = It{{ax + std::cos(a) * 5, ay + std::sin(a) * 5}, {cx + 6, cy + 11}, true, true, false, 0, [cx, cy](Canvas& c) { sprAt(c, "it_jack", cx, cy, 0.9f); }};
  } else if (id == "miner" && z.pick) { float cx = -32, cy = -84 + P.sw; it = It{{cx, cy + 12}, {0, 0}, false, true, true, 0, [cx, cy](Canvas& c) { sprAt(c, "it_pick", cx, cy, 0.8f, -0.15f); }}; }
  else if (id == "pole" && !z.jumped) {
    float cx = -8, cy = -72 + P.sw * 1.5f, a = 0.12f;
    it = It{{cx - 24 * std::cos(a), cy - 24 * std::sin(a)}, {cx + 13 * std::cos(a), cy + 13 * std::sin(a)}, true, true, true, 0, [cx, cy](Canvas& c) { sprAt(c, "it_pole", cx, cy, 1, 0.3f); }};
  } else if (id == "balloon" && z.flying) {
    float hx = -36, hy = -116 + std::sin(t * 2) * 2;
    it = It{{hx, hy}, {0, 0}, false, true, true, 0, [hx, hy, t](Canvas& c) { c.save(); c.translate(hx, hy + 120); c.rotate(std::sin(t * 1.7f) * 0.05f); spr(c, "it_balloon"); c.restore(); }};
  }
  if (!it) return false;
  P.item = it->draw; P.hn = it->f; P.gn = it->gf;
  if (it->hasB) { P.hf = it->b; P.gf = it->gb; }
  P.tilt += it->tilt;
  return true;
}
static Pose pose(const Zombie& z, const Info& I) {
  const Str& id = I.id;
  float t = z.age, ph = z.walk;
  bool mv = z.moving, eat = z.state == "eat";
  auto g = gaitOf(z.rage && id == "paper" ? "paperRage" : id);
  float S = mv ? g[0] : 0, LF = mv ? g[1] : 0;
  float s = std::sin(ph), co = std::cos(ph);
  Pose P;
  P.sw = mv ? s : std::sin(t * 1.6f) * 0.6f;
  P.lean = g[2] + (mv ? std::sin(ph * 2) * 0.02f : 0);
  P.up = mv ? (1 - std::fabs(s)) * 1.8f : 0;
  P.tilt = mv ? std::sin(ph + 0.6f) * 0.07f : std::sin(t * 1.3f) * 0.04f;
  P.jaw = 0.1f + std::sin(t * 2.3f) * 0.06f;
  P.an = {-2 - S * s, -6 - LF * std::max(0.f, co)};
  P.af = {3 + S * s, -6 - LF * 0.55f * std::max(0.f, -co)};
  // arms reach forward like a zombie
  P.hn = add(SF, -41, 3 + P.sw * 3); P.hf = add(SB, -38, 10 - P.sw * 3);
  if (eat) {
    float k = std::sin(t * 14);
    P.lean = 0.17f; P.jaw = 0.08f + std::fabs(k) * 0.55f; P.tilt = 0.1f + k * 0.05f; P.up = 0;
    P.hn = add(SF, -37, 13 + k * 6); P.hf = add(SB, -34, 18 - k * 6);
  }
  if (id == "football" && !eat) { P.hn = add(SF, -37, 15 + P.sw * 2); P.hf = add(SB, -34, 18 - P.sw * 2); }
  if (id == "paper" && z.rage && !eat) { P.hn = add(SF, -40, -16 + std::sin(t * 22) * 4); P.hf = add(SB, -36, -10 + std::cos(t * 22) * 4); P.gn = P.gf = true; P.tilt = std::sin(t * 18) * 0.08f; P.jaw = 0.45f; }
  if (id == "dancer" && z.pause > 0) { P.hn = add(SF, -26, -58); P.hf = add(SB, 6, 22); P.lean = -0.08f; P.tilt = -0.1f; P.gn = false; }
  if (id == "backup" && mv) P.lean = std::sin(t * 6) * 0.08f;
  if (id == "zed") { P.hn = add(SF, -28, -8 + std::sin(t * 3) * 10); P.hf = add(SB, -24, 4 + std::cos(t * 3) * 8); P.jaw = 0.15f + std::fabs(std::sin(t * 5)) * 0.3f; }
  if (id == "driver") { P.hn = add(SF, -36, 9); P.hf = add(SB, -33, 11); P.gn = P.gf = true; P.lean = 0.04f; }
  if (id == "sledder") { P.up = -9; P.an = {-8, -6}; P.af = {6, -6}; P.hn = add(SF, -24, 26); P.hf = add(SB, -22, 28); P.gn = P.gf = true; P.lean = 0.2f; }
  if (id == "bungee") { P.hn = add(SF, -6, -38); P.hf = add(SB, -2, -40); P.an = {-3 + std::sin(t * 2) * 3, -4}; P.af = {5 - std::sin(t * 2) * 3, -8}; P.up = 0; }
  if (id == "peahead" && z.shootT > 1.25f) P.tilt = -0.18f;
  if (id == "giant" || id == "redeye") {
    P.hasClub = true;
    if (z.smash) {
      float k = std::min(1.f, z.smash->t / 0.9f), b = U::lerp(-U::PI / 2 + 0.7f, U::PI - 0.25f, k * k);
      P.clubH = add(SF, std::cos(b) * 34, std::sin(b) * 34); P.clubR = b + U::PI / 2; P.lean = 0.05f + k * 0.2f;
    } else if (z.throwing > 0) {
      P.hf = add(SB, 10, -36); P.lean = -0.1f;
      P.clubH = add(SF, -24, 6); P.clubR = -0.3f;
    } else { P.clubH = add(SF, -22, 7 + P.sw * 2); P.clubR = -0.3f + P.sw * 0.05f; }
    P.hn = P.clubH; P.gn = true;
  }
  if (id == "pogo" && z.pogo) {
    P.stick = -40 + z.hop * 0.2f;
    P.an = {-7, P.stick + 14}; P.af = {3, P.stick + 14}; P.up = -2;
    P.hn = {-11, P.stick - 28}; P.hf = {9, P.stick - 28}; P.gn = P.gf = true; P.lean = 0.02f;
  }
  if (id == "dolphin" && z.dolphin) { P.an = {-16, -16}; P.af = {10, -14}; P.up = -6; P.hn = add(SF, -26, 28); P.hf = add(SB, -24, 30); P.lean = 0.15f; }
  if (id == "balloon" && z.flying) { P.an = {-3 + std::sin(t * 2) * 3, -3}; P.af = {5 - std::sin(t * 2 + 1) * 3, -7}; P.up = 0; P.lean = 0; }
  items(id, z, P, t);
  return P;
}
static void armor(Canvas& c, const Str& kind, const Str& m) {
  if (kind == "cone") spr(c, "it_cone", m);
  else if (kind == "bucket") sprAt(c, "it_bucket", 0, -26, 1, 0, m);
  else if (kind == "helmet") sprAt(c, "it_helmet", 0, -10, 1.15f, 0, m);
  else if (kind == "nut") spr(c, "it_nut", m);
}
void zombieBody(Canvas& c, const Zombie& z, const Str& look) {
  Info I = infoOf(look);
  Pose P = pose(z, I);
  Str tint = z.hypno ? "hyp" : z.slowT > 0 || z.freezeT > 0 ? "slow" : "";
  Str far = tint.empty() ? "dark" : tint + "+dark";
  float up = P.up;
  // the giant carries an imp on its back
  if ((I.id == "giant" || I.id == "redeye") && !z.thrown) {
    c.save(); c.translate(24, -64 - up); c.rotate(0.2); c.scale(0.45, 0.45);
    Zombie imp; imp.age = z.age; imp.hp = imp.maxHp = 1;
    zombieBody(c, imp, "imp");
    c.restore();
  }
  drawLeg(c, I, {HIP_F, HIP_Y - up}, P.af, far);
  drawLeg(c, I, {HIP_N, HIP_Y - up}, P.an, tint);
  // upper body, leaning around the hips
  c.save();
  c.translate(PIV.x, PIV.y - up); c.rotate(-P.lean); c.translate(-PIV.x, -PIV.y);
  drawArm(c, I, SB, P.hf, P.gf, far, false);
  spr(c, "zt" + std::to_string(I.r[1]), tint);
  if (!z.headless) {
    c.save(); c.translate(NECK.x, NECK.y); c.rotate(-P.tilt); c.translate(HEAD.x - NECK.x, HEAD.y - NECK.y);
    if (I.r[0] != 7) { c.save(); c.translate(JAW.x, JAW.y); c.rotate(-P.jaw); spr(c, "zj" + std::to_string(I.r[2]), tint); c.restore(); }
    spr(c, "zhn" + std::to_string(I.r[0]), tint);
    if (z.armor) armor(c, z.armor->kind, tint);
    if (z.butterT > 0) sprAt(c, "s_butter", 0, -20, 1.1f);
    c.restore();
  }
  if (P.item) P.item(c);
  if (P.hasClub) { c.save(); c.translate(P.clubH.x, P.clubH.y); c.rotate(P.clubR); c.translate(0, 4); spr(c, "it_club"); c.restore(); }
  drawArm(c, I, SF, P.hn, P.gn, tint, z.armLost);
  c.restore();
  if (I.id == "dolphin" && z.dolphin) spr(c, "it_dolphin");
}

/* ================= zombies with their own drawing ================= */
static Zombie dummyOf(const Zombie& z) { Zombie d = z; d.state = "walk"; d.moving = false; return d; }
static void setZombieDraws() {
  for (auto& [id, d] : ZOMBIES) {
    Str look = id;
    if (!d.draw) d.draw = [look](Canvas& c, Zombie& z) { zombieBody(c, z, look); };
  }
  ZOMBIES["zamboni"].draw = [](Canvas& c, Zombie& z) {
    c.save(); c.translate(36, -46); c.scale(0.62, 0.62); zombieBody(c, dummyOf(z), "driver"); c.restore();
    spr(c, "v_zamboni_e");
  };
  ZOMBIES["catapult"].draw = [](Canvas& c, Zombie& z) {
    c.save(); if (z.anim > 0) c.rotate(std::sin(z.anim * 30) * 0.02); spr(c, "v_catapult_e"); c.restore();
    c.save(); c.translate(30, -30); c.scale(0.6, 0.6); zombieBody(c, dummyOf(z), "driver2"); c.restore();
  };
  ZOMBIES["bobsled"].draw = [](Canvas& c, Zombie& z) {
    for (int i = 0; i < 4; i++) { c.save(); c.translate(-36 + i * 26, 0); c.scale(0.7, 0.7); zombieBody(c, dummyOf(z), "sledder"); c.restore(); }
    if (z.armor) spr(c, "v_sled");
  };
  ZOMBIES["bungee"].draw = [](Canvas& c, Zombie& z) {
    float h = z.drop;
    if (z.phase == "warn") { D::ellipse(c, 0, -8, 30 + std::sin(z.age * 10) * 4, 10, "rgba(0,0,0,0.3)", nullptr, 0); D::text(c, "!", 0, -40, 30, "#ff4040"); return; }
    c.save(); c.translate(0, -h);
    D::line(c, 0, -150, 0, -900, "#333", 2);
    c.save(); c.scale(1, -1); c.translate(0, 150); zombieBody(c, dummyOf(z), "bungee"); c.restore();
    if (z.carry) { c.save(); c.translate(0, -10); c.scale(0.8, 0.8); Plant p; p.def = z.carry; p.id = z.carry->id; p.hp = p.maxHp = 1; p.t = 1e9f; z.carry->draw(c, p); c.restore(); }
    c.restore();
  };
}

/* ================= shots and awards ================= */
bool shot(Canvas& c, const Shot& b, float t) {
  const Str& k = b.kind;
  if (k == "roll") { c.save(); c.translate(b.x, b.y - 36); c.rotate(b.rot); if (b.nut == "gnut") c.scale(1.8, 1.8); c.translate(0, 36); spr(c, b.nut == "bnut" ? "bnut" : "nut"); c.restore(); return true; }
  if (k == "cob") { sprAt(c, "s_cob", b.x, b.y, 1, 1.2f); return true; }
  if (k == "needle" || k == "homing") { sprAt(c, "s_needle", b.x, b.y, 1, std::atan2(b.vy, b.vx != 0 ? b.vx : 1)); return true; }
  if (k == "star") { sprAt(c, "s_star", b.x, b.y, 1, t * 8); return true; }
  static const std::map<Str, Str> SHOT = {{"pea", "s_pea"}, {"zpea", "s_pea"}, {"snow", "s_snow"}, {"fire", "s_fire"}, {"spore", "s_spore"}, {"cabbage", "s_cabbage"},
                                          {"kernel", "s_kernel"}, {"butter", "s_butter"}, {"melon", "s_melon"}, {"wmelon", "s_wmelon"}, {"ball", "s_ball"}};
  auto it = SHOT.find(k);
  if (it != SHOT.end()) { sprAt(c, it->second, b.x, b.y, 1, b.lob ? t * 6 : 0); return true; }
  return false;
}
bool award(Canvas& c, const Str& kind) {
  if (kind != "money" && kind != "note" && kind != "trophy") return false;
  spr(c, kind);
  return true;
}

/* ================= fitting figures into boxes ================= */
static std::map<Str, std::array<float, 4>> fitCache;
static void zombieDraw(Canvas& c, const Str& id, bool anim, float t) {
  if (id == "zed") { BossAI::drawZed(c, 0, 0, 1); return; }
  Zombie z = G::dummyZombie(id, t);
  z.moving = anim;
  ZOMBIES[id].draw(c, z);
}
// draw zombie id so that it fills the box completely (all animation phases included)
bool fitZombie(Canvas& c, const Str& id, float x, float y, float w, float h, bool anim) {
  Str key = id + (anim ? ":a" : ":s");
  auto it = fitCache.find(key);
  if (it == fitCache.end()) {
    std::array<float, 4> bb{1e9f, 1e9f, -1e9f, -1e9f};
    BLImage tiny(4, 4, BL_FORMAT_PRGB32);
    Canvas mc;
    mc.begin(tiny, 1.0, 0);
    measureBB = bb.data();
    for (int i = 0; i < 12; i++) zombieDraw(mc, id, anim, i * 0.17f);
    measureBB = nullptr;
    mc.end();
    if (!(bb[2] > bb[0])) return false;
    it = fitCache.emplace(key, bb).first;
  }
  auto& bb = it->second;
  float bw = bb[2] - bb[0], bh = bb[3] - bb[1], s = std::min(w / bw, h / bh);
  c.save();
  c.translate(x + w / 2 - (bb[0] + bb[2]) / 2 * s, y + h / 2 - (bb[1] + bb[3]) / 2 * s); c.scale(s, s);
  zombieDraw(c, id, anim, (float)::Main::clock());
  c.restore();
  return true;
}

void setDraws() { setPlantDraws(); setZombieDraws(); }
}  // namespace Gfx

/* ================= the boss (gfx.js Boss.draw) ================= */
namespace BossAI {
void draw(Canvas& c, Boss& b) {
  using namespace Gfx;
  float oy = (1 - b.rise) * 600 + (b.dead ? b.deadT * 120 : 0);
  c.save(); c.translate(0, oy);
  Str hit = b.hit > 0 ? "slow" : "";
  spr(c, "r_body", hit);
  D::rr(c, 1052, 304, 196, 62, 12, "#262c36", D::OUT, 3);
  for (int i = 0; i < 6; i++) D::rr(c, 1062 + i * 31, 312, 20, 46, 4, b.hp / b.maxHp > i / 6.f ? "#5aff6a" : "#333", nullptr, 0);
  c.save(); c.translate(1020, 220); c.rotate(-0.4 + std::sin(b.t) * 0.1); spr(c, "r_arm", hit); c.restore();
  float hy = 70 + b.head * 300, hx = 1080 - b.head * 40;
  // the head, then Dr. Zed inside the glass dome, then the glass again on top
  c.save(); c.translate(hx, hy); spr(c, "r_head", hit);
  c.save();
  c.clipRect(37, -54, 94, 70);  // the dome (the browser clips to its half ellipse)
  c.translate(85, 34); c.scale(0.7, 0.7);
  Zombie zed; zed.age = b.t; zed.hp = zed.maxHp = 1;
  zombieBody(c, zed, "zed");
  c.restore();
  c.globalAlpha(0.38); spr(c, "r_head"); c.restore();
  if (b.ball && !b.ball->rolling) sprAt(c, b.ball->kind == "fire" ? "fireball" : "iceball", hx + 60, hy + 170, (26 + std::sin(b.t * 10) * 3) / 30, b.t * 3);
  c.restore();
  if (b.foot) {
    auto& f = *b.foot;
    float y1 = G::rowY(f.row + 1), k = std::min(1.f, f.t / 1.2f), drop = f.done ? 0 : (1 - k) * 400;
    c.globalAlpha(0.25); D::rr(c, G::colX(6) - 50, G::rowY(f.row) - G::geo->ch + 20, 300, G::geo->ch * 2 - 10, 10, "#000", nullptr, 0); c.globalAlpha(1);
    sprAt(c, "r_foot", G::colX(6) - 40, y1 - 140 - drop);
  }
  if (b.rv) {
    auto& v = *b.rv;
    float k = std::min(1.f, v.t / 1.6f), x = G::colX(v.col) + 50, y = G::rowY(v.row + 1);
    c.globalAlpha(0.3); D::ellipse(c, x, y - 10, 100 * k, 30 * k, "#000", nullptr, 0); c.globalAlpha(1);
    sprAt(c, "v_rv", x, U::lerp(-200, y, k * k));
  }
  if (b.ball && b.ball->rolling) sprAt(c, b.ball->kind == "fire" ? "fireball" : "iceball", b.ball->x, G::rowY(b.ball->row) - 50, 48 / 30.f, -b.ball->t * 4);
}
void drawZed(Canvas& c, float x, float y, float s) {
  c.save(); c.translate(x, y); c.scale(s, s);
  Zombie zed; zed.age = (float)::Main::clock(); zed.hp = zed.maxHp = 1;
  Gfx::zombieBody(c, zed, "zed");
  c.restore();
}
}  // namespace BossAI
}  // namespace GS
