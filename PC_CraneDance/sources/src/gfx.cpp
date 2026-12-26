// CRANE DANCE: the painted scenery, the cranes and the small effects
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "paths.h"
#include "game.h"
#include "prof.h"

namespace CD {
std::string dataDir = "data";
const char* MOVE_NAME[4] = {"LEAP", "BOW", "WINGS", "CALL"};
const Rgb MOVE_COL[4] = {Rgb(96, 170, 236), Rgb(108, 184, 112), Rgb(232, 176, 64), Rgb(226, 110, 132)};
const Rgb PLAYER_COL[2] = {Rgb(130, 200, 255), Rgb(255, 184, 120)};
const Stage STAGES[5] = {
  {"Morning Mist", "a moor at dawn", "stage1", "bg1"},
  {"Reed Lake", "a lake in the late morning", "stage2", "bg2"},
  {"Autumn Fields", "harvested fields in October", "stage3", "bg3"},
  {"Golden Hour", "a wet meadow at sunset", "stage4", "bg4"},
  {"Moonlight", "a frosty marsh at night", "stage5", "bg5"},
};


namespace Gfx {
static std::map<std::string, Sprite> sprites;
void light(int stage);
static std::map<std::string, Img> paintings;
static float sprH = 764;  // height of the standing crane in the picture files

void init(const std::string& dir) {
  dataDir = dir;
  std::ifstream f(osPath(dir + "/spr/index.txt"));
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string name;
    float w, h, ax, ay;
    if (!(in >> name >> w >> h >> ax >> ay)) continue;
    Sprite& s = sprites[name];
    if (s.img.img.read_from_file((dir + "/spr/" + name + ".png").c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing sprite %s\n", name.c_str()); continue; }
    s.img.img.convert(BL_FORMAT_PRGB32);
    s.img.w = w; s.img.h = h; s.ax = ax; s.ay = ay;
    if (name == "idle") sprH = h;
  }
}
const Sprite& sprite(const std::string& name) {
  static Sprite none;
  auto it = sprites.find(name);
  return it == sprites.end() ? none : it->second;
}
const Img& painting(const std::string& name) {
  Img& im = paintings[name];
  if (!im.ok()) {
    if (im.img.read_from_file((dataDir + "/bg/" + name + ".jpg").c_str()) != BL_SUCCESS) std::fprintf(stderr, "missing painting %s\n", name.c_str());
    im.img.convert(BL_FORMAT_PRGB32);
    im.w = W; im.h = H;
  }
  return im;
}

/* ---------- pictures prepared at the size of the screen ----------
   Big pictures are scaled once to device pixels and then copied 1:1 at whole pixels, which is much cheaper than
   scaling them every frame. The caches keep one size; a new resolution rebuilds them. */
struct Scaled { BLImage img; int w = 0, h = 0; };
static Scaled scaledOf(const BLImage& src, int w, int h) {
  Scaled s; s.w = w; s.h = h;
  s.img.create(w, h, BL_FORMAT_PRGB32);
  BLContext g(s.img);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  g.blit_image(BLRect(0, 0, w, h), src);
  g.end();
  return s;
}
// copy a device-sized picture at device position (x, y), with the canvas alpha; ignores the user transform
static void blitDevice(Canvas& ctx, const BLImage& im, double x, double y, double alpha = 1) {
  ctx.c.save();
  ctx.c.reset_transform();
  ctx.c.set_global_alpha(alpha * ctx.globalAlpha());
  ctx.c.blit_image(BLPointI((int)std::floor(x + 0.5), (int)std::floor(y + 0.5)), im);
  ctx.c.restore();
}

/* ---------- scenery ---------- */
struct Mote { float x, y, vx, vy, r, a, rot, vr, ph; int kind; };
static std::vector<Mote> motes;
static int motesFor = -1;
static float sceneT = 0;
static Scaled bgCache, mistCache;
static std::string bgCacheName;
static double bgCacheScale = 0;
static BLImage mistSrc;

static void makeMist() {
  // a soft band of mist: value noise, blurred by drawing at low resolution and scaling up
  const int w = 512, h = 96;
  mistSrc.create(w, h, BL_FORMAT_PRGB32);
  BLImageData d;
  mistSrc.make_mutable(&d);
  U::Noise1 n1(11), n2(23);
  for (int y = 0; y < h; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    float fy = (float)y / h, band = std::sin(fy * U::PI);
    band *= band;
    for (int x = 0; x < w; x++) {
      // seamless across the width: blend two noise positions
      float u = (float)x / w;
      float v = U::fbm(n1, u * 9) * (1 - u) + U::fbm(n1, (u + 1) * 9) * u;
      v = v * 0.7f + 0.3f * (U::fbm(n2, u * 23 + fy * 3) * (1 - u) + U::fbm(n2, (u + 1) * 23 + fy * 3) * u);
      float a = U::clamp((v - 0.35f) * 2.2f, 0, 1) * band;
      uint32_t A = (uint32_t)(a * 255);
      row[x] = (A << 24) | (A << 16) | (A << 8) | A;  // premultiplied white
    }
  }
}

static void seedMotes(int stage) {
  motes.clear();
  motesFor = stage;
  int n = stage == 4 ? 90 : stage == 2 ? 26 : stage == 3 ? 40 : 34;
  for (int i = 0; i < n; i++) {
    Mote m{};
    m.x = U::rand(W); m.y = U::rand(H);
    m.ph = U::rand(U::TAU);
    m.rot = U::rand(U::TAU);
    m.vr = U::rand(-2, 2);
    m.kind = stage == 4 ? 0 : stage == 2 ? 1 : stage == 3 ? 2 : 3;
    switch (m.kind) {
      case 0: m.vx = U::rand(-12, 6); m.vy = U::rand(18, 42); m.r = U::rand(1.2f, 3.2f); m.a = U::rand(0.5f, 0.95f); break;  // snow
      case 1: m.vx = U::rand(-40, -14); m.vy = U::rand(22, 46); m.r = U::rand(5, 9); m.a = U::rand(0.7f, 1); break;         // leaves
      case 2: m.vx = U::rand(-8, 8); m.vy = U::rand(-10, 4); m.r = U::rand(1.5f, 3); m.a = 1; m.y = U::rand(330, 700); break;  // fireflies
      default: m.vx = U::rand(4, 16); m.vy = U::rand(-6, 4); m.r = U::rand(1.2f, 2.6f); m.a = U::rand(0.35f, 0.8f); break;      // pollen, seeds
    }
    motes.push_back(m);
  }
}
void sceneryUpdate(int stage, float dt) {
  sceneT += dt;
  if (stage != motesFor) seedMotes(stage);
  for (auto& m : motes) {
    m.ph += dt;
    m.rot += m.vr * dt;
    float sway = std::sin(m.ph * 0.9f) * (m.kind == 1 ? 30 : m.kind == 2 ? 14 : 8);
    m.x += (m.vx + sway) * dt;
    m.y += m.vy * dt + (m.kind == 2 ? std::sin(m.ph * 1.3f) * 10 * dt : 0);
    if (m.y > H + 12) { m.y = -10; m.x = U::rand(W); }
    if (m.y < -12) m.y = H + 10;
    if (m.x < -20) m.x = W + 15;
    if (m.x > W + 20) m.x = -15;
    if (m.kind == 2 && m.y < 300) m.vy = std::fabs(m.vy);
  }
}

void scenery(Canvas& ctx, int stage, float t) {
  PROF("scenery");
  light(stage);
  const char* name = stage >= 0 && stage < STAGE_COUNT ? STAGES[stage].bg : "title";
  const Img& p = painting(name);
  double s = ctx.scale();
  // the painting 4 % larger than the screen, drifting slowly
  const double over = 1.04;
  int dw = (int)std::lround(W * s * over), dh = (int)std::lround(H * s * over);
  if (bgCacheName != name || bgCacheScale != s) {
    bgCache = scaledOf(p.img, dw, dh);
    bgCacheName = name;
    bgCacheScale = s;
  }
  double ex = dw - W * s, ey = dh - H * s;
  double ox = ex * (0.5 + 0.5 * std::sin(t * 0.021)), oy = ey * (0.65 + 0.35 * std::sin(t * 0.017 + 1));
  blitDevice(ctx, bgCache.img, -ox, -oy);

  // mist bands over the horizon (more in the morning, a little at night)
  static const float MIST[6] = {0.42f, 0.16f, 0.14f, 0.18f, 0.22f, 0.38f};
  static const float MISTY[6] = {372, 360, 330, 380, 380, 395};
  if (mistSrc.is_empty()) makeMist();
  int mw = (int)std::lround(W * s), mh = (int)std::lround(150 * s);
  if (mistCache.w != mw || mistCache.h != mh) mistCache = scaledOf(mistSrc, mw, mh);
  int si = stage >= 0 && stage < 6 ? stage : 5;
  for (int k = 0; k < 2; k++) {
    double sp = k ? 9 : 5;
    double x = std::fmod(t * sp * s * (k ? -1 : 1) + k * mw * 0.37, (double)mw);
    if (x > 0) x -= mw;
    double y = (MISTY[si] + k * 70) * s;
    float a = MIST[si] * (k ? 0.75f : 1);
    blitDevice(ctx, mistCache.img, x, y, a);
    blitDevice(ctx, mistCache.img, x + mw, y, a);
  }

  // motes: snow, leaves, fireflies, pollen
  ctx.save();
  for (auto& m : motes) {
    switch (m.kind) {
      case 0:
        ctx.fillStyle(rgba(255, 255, 255, m.a));
        ctx.beginPath(); ctx.arc(m.x, m.y, m.r, 0, U::TAU); ctx.fill();
        break;
      case 1: {
        static const Rgb LEAF[4] = {Rgb(214, 104, 40), Rgb(232, 150, 52), Rgb(180, 70, 40), Rgb(240, 190, 80)};
        Rgb c = LEAF[(int)(m.r * 7) % 4];
        ctx.save(); ctx.translate(m.x, m.y); ctx.rotate(m.rot); ctx.scale(1, 0.45f + 0.35f * std::fabs(std::sin(m.ph * 2)));
        ctx.fillStyle(rgba(c.r, c.g, c.b, m.a * 0.9f));
        ctx.beginPath(); ctx.ellipse(0, 0, m.r, m.r * 0.55f, 0, 0, U::TAU); ctx.fill();
        ctx.restore();
        break;
      }
      case 2: {
        float a = 0.5f + 0.5f * std::sin(m.ph * 2.1f + m.rot);
        glow(ctx, m.x, m.y, 9, Rgb(255, 220, 120), a * 0.55f);
        ctx.fillStyle(rgba(255, 246, 200, a));
        ctx.beginPath(); ctx.arc(m.x, m.y, m.r * 0.7f, 0, U::TAU); ctx.fill();
        break;
      }
      default: {
        float a = m.a * (0.6f + 0.4f * std::sin(m.ph * 1.7f));
        ctx.fillStyle(rgba(255, 252, 236, a));
        ctx.beginPath(); ctx.arc(m.x, m.y, m.r, 0, U::TAU); ctx.fill();
      }
    }
  }
  // twinkling stars at night
  if (stage == 4) {
    for (int i = 0; i < 26; i++) {
      float x = (float)U::hash(i, 3) * W, y = 20 + (float)U::hash(i, 5) * 230;
      float a = 0.5f + 0.5f * std::sin(t * (1.2f + (float)U::hash(i, 7) * 2) + i);
      a = a * a * 0.9f;
      ctx.strokeStyle(rgba(230, 240, 255, a));
      ctx.lineWidth(1.2f);
      float r = 3 + 3 * a;
      ctx.beginPath(); ctx.moveTo(x - r, y); ctx.lineTo(x + r, y); ctx.moveTo(x, y - r); ctx.lineTo(x, y + r); ctx.stroke();
    }
  }
  ctx.restore();
}

void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a) {
  if (a <= 0.003f || r <= 0) return;
  ctx.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(c.r, c.g, c.b, a)).stop(0.45, rgba(c.r, c.g, c.b, a * 0.35f)).stop(1, rgba(c.r, c.g, c.b, 0)));
  ctx.fillRect(x - r, y - r, r * 2, r * 2);
}

void stepIcon(Canvas& ctx, float x, float y, float r, int move, float alpha, bool ghost) {
  if (alpha <= 0.01f) return;
  Rgb c = MOVE_COL[move & 3];
  ctx.save();
  ctx.globalAlpha(ctx.globalAlpha() * alpha);
  if (!ghost) {
    ctx.fillStyle(radial(x - r * 0.3f, y - r * 0.35f, 0, x, y, r).stop(0, rgba(std::min(255, c.r + 70), std::min(255, c.g + 70), std::min(255, c.b + 70), 1)).stop(1, rgba(c.r, c.g, c.b, 1)));
    ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.fill();
    ctx.strokeStyle("rgba(255,255,255,0.95)"); ctx.lineWidth(std::max(2.f, r * 0.1f)); ctx.stroke();
  } else {
    ctx.fillStyle(rgba(c.r, c.g, c.b, 0.25f));
    ctx.beginPath(); ctx.arc(x, y, r, 0, U::TAU); ctx.fill();
    ctx.strokeStyle(rgba(c.r, c.g, c.b, 0.9f)); ctx.lineWidth(std::max(2.f, r * 0.08f)); ctx.stroke();
  }
  // the arrow
  ctx.translate(x, y);
  static const float ANG[4] = {-U::PI / 2, U::PI / 2, U::PI, 0};
  ctx.rotate(ANG[move & 3]);
  float k = r / 30;
  ctx.fillStyle(ghost ? rgba(255, 255, 255, 0.85f) : rgba(255, 255, 255, 1));
  ctx.beginPath();
  ctx.moveTo(17 * k, 0); ctx.lineTo(1 * k, -15 * k); ctx.lineTo(1 * k, -6 * k); ctx.lineTo(-15 * k, -6 * k);
  ctx.lineTo(-15 * k, 6 * k); ctx.lineTo(1 * k, 6 * k); ctx.lineTo(1 * k, 15 * k); ctx.closePath();
  ctx.fill();
  if (!ghost) { ctx.strokeStyle(rgba(c.r / 2, c.g / 2, c.b / 2, 0.6f)); ctx.lineWidth(1.5f * k); ctx.stroke(); }
  ctx.restore();
}

/* ---------- effects ---------- */
struct Fx { float x, y, vx, vy, life, max, r, rot, vr; Rgb c; int kind; };
static std::vector<Fx> fx;
void burst(float x, float y, Rgb c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.3f, 1) * speed;
    fx.push_back({x, y, std::cos(a) * v, std::sin(a) * v - 20, 0, U::rand(0.5f, 0.9f), U::rand(1.5f, 3.5f), 0, 0, c, 0});
  }
}
void feathers(float x, float y, int n) {
  for (int i = 0; i < n; i++)
    fx.push_back({x + U::rand(-20, 20), y + U::rand(-20, 20), U::rand(-60, 60), U::rand(-90, -20), 0, U::rand(1.4f, 2.2f), U::rand(7, 11), U::rand(U::TAU), U::rand(-3, 3), Rgb(236, 236, 240), 1});
}
void hearts(float x, float y, int n) {
  for (int i = 0; i < n; i++)
    fx.push_back({x + U::rand(-24, 24), y + U::rand(-10, 10), U::rand(-25, 25), U::rand(-70, -40), 0, U::rand(1.3f, 2), U::rand(7, 12), U::rand(-0.3f, 0.3f), 0, Rgb(255, 140, 170), 2});
}
void fxClear() { fx.clear(); }
void fxUpdate(float dt) {
  for (size_t i = 0; i < fx.size();) {
    Fx& f = fx[i];
    f.life += dt;
    if (f.life >= f.max) { fx[i] = fx.back(); fx.pop_back(); continue; }
    f.x += f.vx * dt; f.y += f.vy * dt; f.rot += f.vr * dt;
    if (f.kind == 0) { f.vx *= 0.96f; f.vy = f.vy * 0.96f + 30 * dt; }
    else if (f.kind == 1) { f.vx = f.vx * 0.97f + std::sin(f.life * 4) * 30 * dt; f.vy = std::min(f.vy + 120 * dt, 40.f); }
    else { f.vx *= 0.98f; }
    i++;
  }
}
void fxDraw(Canvas& ctx) {
  ctx.save();
  for (auto& f : fx) {
    float k = f.life / f.max, a = 1 - k;
    if (f.kind == 0) {
      ctx.comp(Comp::Lighter);
      glow(ctx, f.x, f.y, f.r * 3.2f, f.c, a * 0.8f);
      ctx.comp(Comp::SourceOver);
    } else if (f.kind == 1) {
      ctx.save(); ctx.translate(f.x, f.y); ctx.rotate(f.rot);
      ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, a * 0.9f));
      ctx.beginPath(); ctx.ellipse(0, 0, f.r, f.r * 0.32f, 0, 0, U::TAU); ctx.fill();
      ctx.strokeStyle(rgba(120, 120, 130, a * 0.7f)); ctx.lineWidth(1);
      ctx.beginPath(); ctx.moveTo(-f.r, 0); ctx.lineTo(f.r, 0); ctx.stroke();
      ctx.restore();
    } else {
      ctx.save(); ctx.translate(f.x, f.y); ctx.rotate(f.rot);
      float r = f.r * (0.7f + 0.3f * std::min(1.f, f.life * 4));
      ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, a * 1.4f)));
      ctx.beginPath();
      ctx.moveTo(0, r * 0.9f);
      ctx.bezierCurveTo(-r * 1.3f, -r * 0.1f, -r * 0.6f, -r * 1.1f, 0, -r * 0.35f);
      ctx.bezierCurveTo(r * 0.6f, -r * 1.1f, r * 1.3f, -r * 0.1f, 0, r * 0.9f);
      ctx.fill();
      ctx.restore();
    }
  }
  ctx.restore();
}

/* ---------- crane pictures at the size of the screen (and mirrored), built on first use ---------- */
struct CraneCache { BLImage img; double ax = 0, ay = 0; };
static std::map<std::string, CraneCache> craneCache;
static double craneCacheKey = 0;
// the light of the stage on the birds: dawn, late morning, autumn afternoon, sunset, moonlight, title
static int tintIdx = 5;
static const float TINT[6][3] = {{1.0f, 0.96f, 0.95f}, {1.0f, 1.0f, 1.0f}, {1.03f, 0.98f, 0.9f}, {1.06f, 0.88f, 0.8f}, {0.66f, 0.74f, 0.92f}, {1.02f, 0.97f, 0.93f}};
void light(int stage) { tintIdx = stage >= 0 && stage < 5 ? stage : 5; }
static const CraneCache& craneImg(const std::string& pose, double scale, bool mirror) {
  if (craneCacheKey != scale) { craneCache.clear(); craneCacheKey = scale; }
  std::string key = pose + (mirror ? "<" : ">") + std::to_string(tintIdx);
  auto it = craneCache.find(key);
  if (it != craneCache.end()) return it->second;
  const Sprite& s = sprite(pose);
  CraneCache cc;
  int w = std::max(1, (int)std::lround(s.img.w * scale)), h = std::max(1, (int)std::lround(s.img.h * scale));
  cc.img.create(w, h, BL_FORMAT_PRGB32);
  BLContext g(cc.img);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.fill_all(BLRgba32(0));
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  if (mirror) { g.translate(w, 0); g.scale(-1, 1); }
  g.blit_image(BLRect(0, 0, w, h), s.img.img);
  g.end();
  const float* tt = TINT[tintIdx];
  if (tt[0] != 1 || tt[1] != 1 || tt[2] != 1) {
    BLImageData d;
    cc.img.make_mutable(&d);
    for (int y = 0; y < h; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
      for (int x = 0; x < w; x++) {
        uint32_t p = row[x], a = p >> 24;
        if (!a) continue;
        uint32_t r = std::min(a, (uint32_t)(((p >> 16) & 255) * tt[0])), gg = std::min(a, (uint32_t)(((p >> 8) & 255) * tt[1])), b = std::min(a, (uint32_t)((p & 255) * tt[2]));
        row[x] = (a << 24) | (r << 16) | (gg << 8) | b;
      }
    }
  }
  cc.ax = (mirror ? s.img.w - s.ax : s.ax) * scale;
  cc.ay = s.ay * scale;
  return craneCache.emplace(key, std::move(cc)).first->second;
}
void flyingCrane(Canvas& ctx, float x, float y, float h, float phase, bool left, float alpha) {
  // five registered pictures (the flying crane of CRANE JOURNEY): fly1 wings up, fly2 level, fly3 a little down,
  // fly4 half down, fly5 down. phase runs 0..1: down-stroke in the first half, up-stroke in the second. All share their
  // anchor (the red crown), so the head stays in place and only the wings move.
  double s = ctx.scale(), k = h / sprH * s;
  const BLMatrix2D& m = ctx.c.final_transform();
  double bx = m.m00 * x + m.m20, by = m.m11 * y + m.m21;
  auto put = [&](const char* p, double a) {
    if (a <= 0.01) return;
    const auto& ci = craneImg(p, k, left);
    ctx.c.save(); ctx.c.reset_transform(); ctx.c.set_global_alpha(a * alpha * ctx.globalAlpha());
    ctx.c.blit_image(BLPointI((int)std::floor(bx - ci.ax + 0.5), (int)std::floor(by - ci.ay + 0.5)), ci.img);
    ctx.c.restore();
  };
  static const char* N[5] = {"fly1", "fly2", "fly3", "fly4", "fly5"};
  phase -= std::floor(phase);
  float f = phase < 0.5f ? phase * 8 : (1 - phase) * 8;  // 0 up .. 4 down
  int a = std::min(3, (int)f);
  float t = f - a;
  // one picture at a time; only a fifth of each step, around the change, blends into the next (a longer blend makes the
  // bird seem to have two pairs of wings)
  int show = t < 0.5f ? a : a + 1, other = show == a ? a + 1 : a;
  float d = std::fabs(t - 0.5f);
  put(N[show], 1);
  if (d < 0.1f) put(N[other], 0.5f - d / 0.2f);
}
}  // namespace Gfx

/* ---------- the crane ---------- */
void Crane::reset() { seq.clear(); ki = 0; pose = prev = "idle"; fade = 1; lift = 0; wobble = 0; holdT = 0; idleT = U::rand(2, 5); }
void Crane::setPose(const char* p) {
  if (pose == p) return;
  prev = pose;
  pose = p;
  fade = 0;
}
void Crane::dance(int move) {
  seq.clear();
  switch (move) {
    case LEAP: seq = {{"crouch", 0.08f, 0, 0}, {"leap", 0.2f, 0, 62}, {"leap", 0.22f, 62, 0}, {"crouch", 0.08f, 0, 0}}; break;
    case BOW: seq = {{"bowhalf", 0.08f, 0, 0}, {"bow", 0.42f, 0, 0}, {"bowhalf", 0.1f, 0, 0}}; break;
    case WINGS: seq = {{"wingshalf", 0.07f, 0, 0}, {"wings", 0.45f, 0, 0}, {"wingshalf", 0.1f, 0, 0}}; break;
    default: seq = {{"call", 0.6f, 0, 0}}; break;
  }
  ki = 0;
  holdT = 0;
  glowA = 1;
  setPose(seq[0].pose);
}
void Crane::stumble() {
  seq = {{"startled", 0.38f, 0, 0}};
  ki = 0;
  holdT = 0;
  wobble = 1;
  setPose("startled");
}
void Crane::update(float dt) {
  t += dt;
  fade = std::min(1.f, fade + dt / 0.06f);
  glowA = std::max(0.f, glowA - dt * 2.2f);
  wobble = std::max(0.f, wobble - dt * 2.6f);
  if (ki < seq.size()) {
    Key& k = seq[ki];
    holdT += dt;
    float q = U::clamp(holdT / k.dur, 0, 1);
    float e = k.lift1 > k.lift0 ? 1 - (1 - q) * (1 - q) : q * q;  // up: ease out, down: ease in
    lift = k.lift0 + (k.lift1 - k.lift0) * e;
    if (holdT >= k.dur) {
      holdT -= k.dur;
      ki++;
      if (ki < seq.size()) setPose(seq[ki].pose);
      else { seq.clear(); ki = 0; lift = 0; setPose("idle"); idleT = U::rand(2.5f, 5); }
    }
  } else {
    // standing: now and then the head goes down to listen and up again
    idleT -= dt;
    if (idleT <= 0) { setPose(pose == "idle" ? "idle2" : "idle"); idleT = pose == "idle" ? U::rand(3, 6) : U::rand(1.2f, 2.4f); }
  }
}
float Crane::headX() const { return x + (left ? -1 : 1) * h * 0.36f; }
float Crane::headY() const { return y - lift - h * 0.9f; }
void Crane::draw(Canvas& ctx, float alpha) {
  double s = ctx.scale();
  double k = h / Gfx::sprH * s;  // picture pixels -> device pixels
  float wob = wobble > 0 ? std::sin(t * 38) * 6 * wobble : 0;
  // shadow and the player's light on the ground
  float sh = 1 - lift / 160;
  ctx.save();
  ctx.globalAlpha(ctx.globalAlpha() * alpha);
  ctx.translate(x, y);
  ctx.scale(1, 0.22f);
  ctx.fillStyle(radial(0, 0, 0, 0, 0, 90 * sh).stop(0, "rgba(10,14,20,0.42)").stop(1, "rgba(10,14,20,0)"));
  ctx.fillRect(-100, -100, 200, 200);
  Rgb pc = PLAYER_COL[player & 1];
  float ga = 0.16f + 0.3f * glowA;
  ctx.fillStyle(radial(0, 0, 40, 0, 0, 120).stop(0, rgba(pc.r, pc.g, pc.b, ga)).stop(1, rgba(pc.r, pc.g, pc.b, 0)));
  ctx.fillRect(-130, -130, 260, 260);
  ctx.restore();
  // the poses, the new one fading in over the old
  const BLMatrix2D& m = ctx.c.final_transform();
  double bx = m.m00 * (x + wob) + m.m20, by = m.m11 * (y - lift) + m.m21;
  auto put = [&](const std::string& p, double a) {
    if (a <= 0.01) return;
    const auto& ci = Gfx::craneImg(p, k, left);
    ctx.c.save();
    ctx.c.reset_transform();
    ctx.c.set_global_alpha(a * alpha * ctx.globalAlpha());
    ctx.c.blit_image(BLPointI((int)std::floor(bx - ci.ax + 0.5), (int)std::floor(by - ci.ay + 0.5)), ci.img);
    ctx.c.restore();
  };
  if (fade < 1) {
    float f = fade * fade * (3 - 2 * fade);
    put(prev, (1 - f) * (1 - f * 0.5f));
    put(pose, f);
  } else put(pose, 1);
}
}  // namespace CD
