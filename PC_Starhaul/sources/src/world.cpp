#include "world.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <cstring>
#include <future>
#include "glx.h"
#include "planet.h"
#include "prof.h"
#include "shaders.h"

namespace SH {
using gl::Mesh; using gl::Program; using gl::Target;
static const double SUN_DIST = 450000, FOV = 70, NEARP = 0.5, FARP = 4e6;

// effects have random numbers of their own: the rules do not depend on what is drawn
static U::Rng fxr(4711);
static Vec3 randomDirection() { double th = fxr() * U::PI * 2, u = fxr() * 2 - 1, c = std::sqrt(1 - u * u); return {c * std::cos(th), u, c * std::sin(th)}; }
static double logFC(double farP) { return 2.0 / (std::log(farP + 1.0) / 0.6931471805599453); }

struct M9 { float m[9]; };  // column by column
static M9 mat(const Quat& q, const Vec3& s = {1, 1, 1}) {
  Mat3 a = q.matrix();
  const double k[3] = {s.x, s.y, s.z};
  M9 o;
  for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) o.m[c * 3 + r] = (float)(a.m[r][c] * k[c]);
  return o;
}
static void projection(float* m, double fov, double aspect, double n, double f) {
  double t = 1 / std::tan(fov * U::PI / 360);
  std::memset(m, 0, 64);
  m[0] = (float)(t / aspect); m[5] = (float)t; m[10] = (float)(-(f + n) / (f - n)); m[11] = -1; m[14] = (float)(-2 * f * n / (f - n));
}

/* ---------- explosions: painted fireball (16 pictures), sparks, shockwave, debris and a light ---------- */
struct Explosion {
  Vec3 pos; double size = 0, t = 0, max = 0; bool small = false, rock = false;
  struct Fire { Vec3 at; double size, delay, life, gain, rot; }; std::vector<Fire> fires;
  Col flash, tint; double flashSize = 0, sparkSize = 0, sparkLife = 0, speed = 0; int sparks = 0;
  Quat ringQ; struct Chunk { Vec3 v, r; double s; }; std::vector<Chunk> chunks;
  int lamp = -1;
  double flashOpacity() const { return std::max(0.0, 1 - t / (small ? 0.3 : 0.4)); }
};
struct Lamp { Vec3 pos; double intensity = 0, distance = 1, decay = 1.5; Col color; bool busy = false; };
struct Beam { bool on = false, lit = false; double life = 0, max = 1, width = 1; Vec3 from, to; Col color; };
struct Moon { Vec3 pos; Quat q; double r; Col color; };

// pictures of a system, read and painted in the background
struct Load { const System* sys = nullptr; int skyId = -1; Pic map, ring, moon, sky, air; std::future<void> done; };

struct World::Gfx {
  std::string dir;
  int quality = 1, out = 0;                       // out: see shaders.h
  std::vector<Explosion> fx; std::vector<Beam> beams; Lamp lamps[2];
  Vec3 dustFlow, dustAt, dustTail; double dustK = 0.5;
  struct { double amp = 0, t = 0; Col col = Col::hex(0x60a0ff); } tunnel;
  std::vector<Moon> moons;
  Quat ringQ; bool hasRing = false, hasAir = false;
  double cloudy = 0, lava = 0;
  Col haze, sunTint, sunCol, dirCol; Vec3 lampPos, sunDir{0, 0, 1};
  Quat skyQ; Col skyTint;
  std::unique_ptr<Load> load; std::vector<std::unique_ptr<Load>> old;
  int skyId = -1;
  bool gpu = false;

  std::map<std::string, Program> programs;
  std::map<std::string, Mesh> models, lights;
  std::map<int, Mesh> sparkMesh;
  std::map<std::string, gl::GLuint> tex;
  gl::GLuint glow = 0, boom = 0, blank = 0, sky = 0, map = 0, ring = 0, moon = 0, air = 0;
  Mesh ball, sphere, haloBall, beamMesh, tunnelMesh, chunk, quad, shock, ringMesh, dust, stars[3], screen;
  Target pic, hdr, small[4], preview;
  gl::GLenum light = gl::R11F_G11F_B10F;
  // the menus
  gl::GLuint hudTex = 0; int hudW = 0, hudH = 0; std::vector<uint8_t> hudOld;

  // what is the same for everything drawn in one picture
  struct View { Vec3 eye; Quat q; float proj[16], rot[9]; double fc, px, pr; bool pre = false; } v;

  std::string defs(int o, const std::string& d) const { return "#define OUT " + std::to_string(o) + "\n" + d; }
  Program& prog(const char* name, const char* vert, const char* frag, const std::string& d = "", int o = -1) {
    if (o < 0) o = out;
    std::string key = std::string(name) + "|" + d + "|" + std::to_string(o);
    auto it = programs.find(key);
    if (it == programs.end()) {
      it = programs.emplace(key, Program()).first;
      gl::compile(it->second, key, defs(o, d), (std::string(GLSL::VERT) + vert).c_str(), (std::string(GLSL::FRAG) + frag).c_str());
    }
    Program& p = it->second;
    p.use();
    p.m4("proj", v.proj); p.m3("view", v.rot); p.f("depthFC", v.fc);
    return p;
  }
  Program& post(const char* name, const char* frag, const std::string& d = "", int o = 0) {
    std::string key = std::string("post ") + name + d;
    auto it = programs.find(key);
    if (it == programs.end()) {
      it = programs.emplace(key, Program()).first;
      gl::compile(it->second, key, defs(o, d), (std::string("in vec3 position;\n") + GLSL::POST_V).c_str(), (std::string(GLSL::FRAG) + GLSL::POST_HEAD + frag).c_str());
    }
    it->second.use();
    it->second.v4("rect", -1, -1, 1, 1);
    return it->second;
  }
  static void bindTex(int unit, gl::GLuint t) { gl::ActiveTexture(gl::TEXTURE0 + unit); gl::BindTexture(gl::TEXTURE_2D, t); }
  void place(Program& p, const Vec3& pos, const M9& model) { Vec3 a = pos - v.eye; p.v3("at", a.x, a.y, a.z); p.m3("model", model.m); }
  static void col(Program& p, const char* n, const Col& c) { p.v3(n, c.r, c.g, c.b); }
  static void vec(Program& p, const char* n, const Vec3& c) { p.v3(n, c.x, c.y, c.z); }
  // is a ball in the picture?
  bool seen(const Vec3& pos, double r) const {
    Vec3 e = v.q.inverse().rotate(pos - v.eye);
    if (e.z > r) return false;
    double tx = 1 / v.proj[0], ty = 1 / v.proj[5], d = -e.z;
    return std::fabs(e.x) - d * tx < r * std::sqrt(1 + tx * tx) && std::fabs(e.y) - d * ty < r * std::sqrt(1 + ty * ty);
  }
  enum Blend { Opaque, Add, Normal };
  static void blend(Blend b) {
    if (b == Opaque) { gl::Disable(gl::BLEND); gl::DepthMask(1); return; }
    gl::Enable(gl::BLEND); gl::DepthMask(0);
    if (b == Add) gl::BlendFuncSeparate(gl::SRC_ALPHA, gl::ONE, gl::ZERO, gl::ONE);
    else gl::BlendFuncSeparate(gl::SRC_ALPHA, gl::ONE_MINUS_SRC_ALPHA, gl::ZERO, gl::ONE);
  }
  static void cull(int side) { if (!side) { gl::Disable(gl::CULL_FACE); return; } gl::Enable(gl::CULL_FACE); gl::CullFace(side > 0 ? gl::BACK : gl::FRONT); }

  bool init(const std::string& dataDir);
  void setView(const Pose& cam, double fov, double aspect, double n, double f, int h, double pr);
  Program& lit(const std::string& kind);
  void drawBody(const Body& b, const Pose& at);
  void drawLights(const Body& b, const Pose& at, double clock);
  void sprite(const Vec3& pos, const Col& c, double size, double opacity, bool tone);
  void explode(const Vec3& pos, double size, bool rock);
};

/* ---------- geometry (as made by three.js) ---------- */
static Mesh sphereMesh(int ws, int hs) {
  std::vector<float> p, n, u; std::vector<uint32_t> ix;
  for (int y = 0; y <= hs; y++) {
    double vv = (double)y / hs, uo = y == 0 ? 0.5 / ws : y == hs ? -0.5 / ws : 0;
    for (int x = 0; x <= ws; x++) {
      double uu = (double)x / ws, ph = uu * U::PI * 2, th = vv * U::PI;
      Vec3 a(-std::cos(ph) * std::sin(th), std::cos(th), std::sin(ph) * std::sin(th));
      for (double k : {a.x, a.y, a.z}) { p.push_back((float)k); n.push_back((float)k); }
      u.push_back((float)(uu + uo)); u.push_back((float)(1 - vv));
    }
  }
  for (int y = 0; y < hs; y++) for (int x = 0; x < ws; x++) {
    uint32_t w = ws + 1, a = y * w + x + 1, b = y * w + x, c = (y + 1) * w + x, d = (y + 1) * w + x + 1;
    if (y != 0) ix.insert(ix.end(), {a, b, d});
    if (y != hs - 1) ix.insert(ix.end(), {b, c, d});
  }
  Mesh m;
  gl::attrib(m, 0, p, 3); gl::attrib(m, 1, n, 3); gl::attrib(m, 2, u, 2); gl::indices(m, ix);
  return m;
}
// open cylinder, top at y = h/2 (v = 1); turn maps its points
template <class F> static Mesh cylinder(double rt, double rb, double h, int seg, F turn) {
  std::vector<float> p, u; std::vector<uint32_t> ix;
  for (int y = 0; y < 2; y++) for (int x = 0; x <= seg; x++) {
    double r = y ? rb : rt, th = (double)x / seg * U::PI * 2;
    Vec3 a = turn(Vec3(r * std::sin(th), y ? -h / 2 : h / 2, r * std::cos(th)));
    p.insert(p.end(), {(float)a.x, (float)a.y, (float)a.z}); u.insert(u.end(), {(float)x / seg, (float)(1 - y)});
  }
  for (int x = 0; x < seg; x++) { uint32_t a = x, b = seg + 1 + x, c = b + 1, d = a + 1; ix.insert(ix.end(), {a, b, d, b, c, d}); }
  Mesh m;
  gl::attrib(m, 0, p, 3); gl::attrib(m, 2, u, 2); gl::indices(m, ix);
  return m;
}
static Mesh ringShape(double r0, double r1, int ts, int ps, bool shock) {
  std::vector<float> p, u, c; std::vector<uint32_t> ix;
  for (int j = 0; j <= ps; j++) for (int i = 0; i <= ts; i++) {
    double r = r0 + (r1 - r0) * j / ps, th = (double)i / ts * U::PI * 2;
    p.insert(p.end(), {(float)(r * std::cos(th)), (float)(r * std::sin(th)), 0.f});
    u.insert(u.end(), {0.f, (float)((double)i / ts * 30)});
    float k = shock ? (j == 1 ? 1.f : 0.f) : 1.f;  // the shockwave fades towards both of its edges
    c.insert(c.end(), {k, k, k});
  }
  for (int j = 0; j < ps; j++) for (int i = 0; i < ts; i++) { uint32_t s = j * (ts + 1) + i, a = s, b = s + ts + 1, d = s + ts + 2, e = s + 1; ix.insert(ix.end(), {a, b, e, b, d, e}); }
  Mesh m;
  gl::attrib(m, 0, p, 3); gl::attrib(m, 2, u, 2); gl::attrib(m, 3, c, 3); gl::indices(m, ix);
  return m;
}
static Mesh tetra() {
  const double v[4][3] = {{1, 1, 1}, {-1, -1, 1}, {-1, 1, -1}, {1, -1, -1}}; const int f[12] = {2, 1, 0, 0, 3, 2, 1, 3, 0, 2, 3, 1};
  std::vector<float> p, n, u;
  for (int t = 0; t < 4; t++) {
    Vec3 q[3];
    for (int i = 0; i < 3; i++) { const double* a = v[f[t * 3 + i]]; q[i] = Vec3(a[0], a[1], a[2]).normalized(); }
    Vec3 nn = (q[2] - q[1]).cross(q[0] - q[1]).normalized();
    for (const Vec3& a : q) {
      p.insert(p.end(), {(float)a.x, (float)a.y, (float)a.z}); n.insert(n.end(), {(float)nn.x, (float)nn.y, (float)nn.z});
      u.insert(u.end(), {(float)(std::atan2(a.z, -a.x) / 2 / U::PI + 0.5), (float)(1 - (std::atan2(-a.y, std::hypot(a.x, a.z)) / U::PI + 0.5))});
    }
  }
  Mesh m;
  gl::attrib(m, 0, p, 3); gl::attrib(m, 1, n, 3); gl::attrib(m, 2, u, 2);
  return m;
}
static Mesh lightMesh(const std::vector<Light>& L) {
  std::vector<float> p, l, c, k; std::vector<uint32_t> ix;
  const int CARD[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (size_t i = 0; i < L.size(); i++) {
    Col q = Col::hex(L[i].color);
    for (auto& a : CARD) {
      p.insert(p.end(), {(float)L[i].p.x, (float)L[i].p.y, (float)L[i].p.z});
      l.insert(l.end(), {(float)L[i].size, (float)L[i].kind, (float)L[i].ph, (float)L[i].k});
      c.insert(c.end(), {(float)q.r, (float)q.g, (float)q.b});
      k.insert(k.end(), {(float)a[0], (float)a[1], (float)L[i].len});
    }
    uint32_t b = (uint32_t)i * 4;
    ix.insert(ix.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
  }
  Mesh m;
  gl::attrib(m, 0, p, 3); gl::attrib(m, 3, c, 3); gl::attrib(m, 4, l, 4); gl::attrib(m, 5, k, 3); gl::indices(m, ix);
  return m;
}
static gl::GLuint upload(const Pic& p, const gl::TexOpt& o) { return p.ok() ? gl::texture(p.px.data(), p.w, p.h, o) : 0; }

bool World::Gfx::init(const std::string& d) {
  dir = d;
  // all pictures are decoded at the start, otherwise a ship that is seen for the first time would be black for a moment
  std::vector<std::pair<std::string, std::future<Pic>>> jobs;
  for (auto& m : modelList()) jobs.push_back({m.id, std::async(std::launch::async, loadWebp, d + "/models/" + m.id + ".webp")});
  auto boomJob = std::async(std::launch::async, loadWebp, d + "/img/boom.webp");
  for (auto& m : modelList()) {
    const MeshData& a = modelMesh(m.id);
    Mesh g;
    gl::attrib(g, 0, a.pos, 3); gl::attrib(g, 1, a.nor, 3); gl::attrib(g, 2, a.uv, 2); gl::indices(g, a.idx);
    models[m.id] = g;
  }
  for (const char* n : {"missile", "pod", "slot"}) {
    const MeshData& a = modelMesh(n);
    Mesh g;
    gl::attrib(g, 0, a.pos, 3); gl::attrib(g, 1, a.nor, 3); gl::attrib(g, 3, a.col, 3); gl::indices(g, a.idx);
    models[n] = g;
  }
  bool ok = true;
  for (auto& j : jobs) { gl::TexOpt o; o.flip = false; o.wrapS = gl::CLAMP_TO_EDGE; Pic p = j.second.get(); ok &= p.ok(); tex[j.first] = upload(p, o); }
  { gl::TexOpt o; o.wrapS = gl::CLAMP_TO_EDGE; o.aniso = 1; Pic p = boomJob.get(); ok &= p.ok(); boom = upload(p, o); }
  {  // the soft glow of lamps, stars and flashes
    std::vector<uint8_t> px(128 * 128 * 4, 255);
    const double st[4][2] = {{0, 1}, {0.2, 0.8}, {0.45, 0.25}, {1, 0}};
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
      double r = std::hypot(x + 0.5 - 64, y + 0.5 - 64) / 64, a = 0;
      for (int i = 0; i < 3; i++) if (r >= st[i][0] && r < st[i + 1][0]) a = U::lerp(st[i][1], st[i + 1][1], (r - st[i][0]) / (st[i + 1][0] - st[i][0]));
      px[(y * 128 + x) * 4 + 3] = (uint8_t)std::lround(a * 255);
    }
    gl::TexOpt o; o.srgb = false; o.wrapS = gl::CLAMP_TO_EDGE; o.aniso = 1;
    glow = gl::texture(px.data(), 128, 128, o);
    const uint8_t none[4] = {0, 0, 0, 0};
    o.mipmaps = false;
    blank = gl::texture(none, 1, 1, o);
  }
  ball = sphereMesh(96, 48); sphere = sphereMesh(32, 16); haloBall = sphereMesh(40, 20);
  beamMesh = cylinder(1, 0.6, 1, 6, [](Vec3 a) { a.y += 0.5; return Vec3(a.x, -a.z, a.y); });
  tunnelMesh = cylinder(70, 70, 6000, 48, [](Vec3 a) { return Vec3(a.x, -a.z, a.y - 1500); });
  chunk = tetra();
  shock = ringShape(0.86, 1, 64, 2, true); ringMesh = ringShape(1.45 * 0.999, 2.4 * 1.002, 96, 1, false);
  { std::vector<float> p = {-0.5f, 0.5f, 0, 0.5f, 0.5f, 0, -0.5f, -0.5f, 0, 0.5f, -0.5f, 0}; gl::attrib(quad, 0, p, 3); gl::indices(quad, {0, 2, 1, 2, 3, 1}); }
  gl::attrib(screen, 0, {-1, -1, 0, 1, -1, 0, -1, 1, 0, 1, 1, 0}, 3); gl::indices(screen, {0, 1, 2, 2, 1, 3});
  // the stars: denser along a band
  U::Rng r(42);
  const int N[3] = {2600, 900, 140};
  for (int k = 0; k < 3; k++) {
    std::vector<float> p, c;
    for (int i = 0; i < N[k]; i++) {
      Vec3 a; a.x = r() * 2 - 1; a.y = r() * 2 - 1; a.z = r() * 2 - 1;
      a = a.normalized() * 1.4e6;
      if (r() < 0.5) a.y *= 0.35;
      a = a.normalized() * 1000;
      double t = r(), b = 0.3 + r() * 0.55;
      Col q = t < 0.2 ? Col{1, 0.75, 0.6} : t < 0.4 ? Col{0.7, 0.8, 1} : Col{1, 1, 1};
      p.insert(p.end(), {(float)a.x, (float)a.y, (float)a.z}); c.insert(c.end(), {(float)(q.r * b), (float)(q.g * b), (float)(q.b * b)});
    }
    gl::attrib(stars[k], 0, p, 3); gl::attrib(stars[k], 3, c, 3); stars[k].mode = gl::POINTS;
  }
  { std::vector<float> p, e;
    for (int i = 0; i < 500; i++) { float a[3]; for (float& x : a) x = (float)(fxr() * 1600); for (int j = 0; j < 2; j++) { p.insert(p.end(), {a[0], a[1], a[2]}); e.insert(e.end(), {(float)j, 0, 0}); } }
    gl::attrib(dust, 0, p, 3); gl::attrib(dust, 5, e, 3); dust.mode = gl::LINES; }
  for (int n : {24, 80, 160}) {
    std::vector<float> p;
    for (int i = 0; i < n; i++) { Vec3 a = randomDirection() * (2 + fxr() * 7); p.insert(p.end(), {(float)a.x, (float)a.y, (float)a.z}); }
    gl::attrib(sparkMesh[n], 0, p, 3); sparkMesh[n].mode = gl::POINTS;
  }
  if (!gl::es) gl::Enable(gl::PROGRAM_POINT_SIZE);
  gl::DepthFunc(gl::LEQUAL);
  gpu = true;
  return ok;
}

/* ---------- drawing ---------- */
void World::Gfx::setView(const Pose& cam, double fov, double aspect, double n, double f, int h, double pr) {
  v.eye = cam.pos; v.q = cam.q; v.fc = logFC(f); v.px = h * 0.5; v.pr = pr;
  projection(v.proj, fov, aspect, n, f);
  M9 m = mat(cam.q.inverse());
  std::memcpy(v.rot, m.m, sizeof v.rot);
}
// kinds: "lit" (ships and station), "plain" (coloured, missile and pod), "map" (rocks and moons), "bare" (debris)
Program& World::Gfx::lit(const std::string& kind) {
  static const std::map<std::string, std::string> D = {{"lit", "#define MAP\n#define LIT\n#define SPEC\n"}, {"plain", "#define VCOLOR\n#define SPEC\n"}, {"map", "#define MAP\n"}, {"bare", ""}};
  Program& p = prog("model", GLSL::MODEL_V, GLSL::MODEL_F, D.at(kind));
  Vec3 a, b; Col ca{0, 0, 0}, cb{0, 0, 0}, hs, hg;
  if (v.pre) {
    a = Vec3(3, 4, 5).normalized(); ca = Col{1, 1, 1} * 3; b = Vec3(-4, -1, -3).normalized(); cb = Col::hex(0x6aa0ff) * 1.5;
    hs = Col::hex(0xb0bcd8) * 2.4; hg = Col::hex(0x505468) * 2.4;
  } else { a = sunDir; ca = dirCol; b = a; hs = Col::hex(0x9aa4c4) * 2.7; hg = Col::hex(0x70748c) * 2.7; }
  const float dl[6] = {(float)a.x, (float)a.y, (float)a.z, (float)b.x, (float)b.y, (float)b.z}, dc[6] = {(float)ca.r, (float)ca.g, (float)ca.b, (float)cb.r, (float)cb.g, (float)cb.b};
  gl::Uniform3fv(p.at("dirL"), 2, dl); gl::Uniform3fv(p.at("dirC"), 2, dc);
  col(p, "hemiS", hs); col(p, "hemiG", hg);
  float lp[9] = {}, lc[9] = {}, ld[3] = {}, lk[3] = {1, 1.5f, 1.5f};
  if (!v.pre) for (int i = 0; i < 3; i++) {
    const Lamp* L = i ? &lamps[i - 1] : nullptr;
    double in = L ? L->intensity : 2;
    if (in <= 0) continue;
    Vec3 q = (L ? L->pos : lampPos) - v.eye; Col k = (L ? Col::hex(0xffa050) : Col::hex(0xa0c0ff)) * in;
    lp[i * 3] = (float)q.x; lp[i * 3 + 1] = (float)q.y; lp[i * 3 + 2] = (float)q.z; lc[i * 3] = (float)k.r; lc[i * 3 + 1] = (float)k.g; lc[i * 3 + 2] = (float)k.b;
    ld[i] = (float)(L ? L->distance : 7000);
  }
  gl::Uniform3fv(p.at("lampP"), 3, lp); gl::Uniform3fv(p.at("lampC"), 3, lc); gl::Uniform1fv(p.at("lampD"), 3, ld); gl::Uniform1fv(p.at("lampK"), 3, lk);
  p.v3("tint", 1, 1, 1); p.v3("emissive", 0, 0, 0); p.i("map", 0);
  return p;
}
void World::Gfx::drawBody(const Body& b, const Pose& at) {
  bool rock = b.type == "asteroid" || b.type == "boulder", plainOne = b.type == "missile" || b.type == "pod" || b.type == "slot";
  const std::string id = rock ? "rock" : b.type;
  const MeshData& d = modelMesh(id);
  Quat q = at.q;
  double k = b.scale * (rock ? std::max({b.rockScale.x, b.rockScale.y, b.rockScale.z}) : 1);
  if (rock) q = q * b.rockTurn;
  if (!seen(at.toWorld((rock ? b.rockTurn.rotate(d.center) : d.center) * k), d.radius * k)) return;
  Program& p = lit(rock ? "map" : plainOne ? "plain" : "lit");
  M9 turn, m = mat(q, rock ? b.rockScale * b.scale : Vec3(b.scale, b.scale, b.scale));
  turn = rock ? mat(q, Vec3(1 / b.rockScale.x, 1 / b.rockScale.y, 1 / b.rockScale.z)) : mat(q);
  place(p, at.pos, m); p.m3("turn", turn.m);
  if (!rock) { col(p, "specular", Col::hex(plainOne ? 0x404040 : 0x3a4048)); p.f("shine", plainOne ? 30 : 28); }
  if (!plainOne) bindTex(0, tex[id]);
  models[id].draw();
}
void World::Gfx::drawLights(const Body& b, const Pose& at, double clock) {
  const auto& L = modelLights(b.type);
  if (L.empty()) return;
  if (!lights.count(b.type)) lights[b.type] = lightMesh(L);
  Program& p = prog("lights", GLSL::LIGHTS_V, GLSL::LIGHTS_F);
  place(p, at.pos, mat(at.q, Vec3(b.scale, b.scale, b.scale)));
  p.f("thrust", b.thrust); p.f("reach", b.reach); p.f("time", std::fmod(clock, 1000)); p.f("px", v.px);
  lights[b.type].draw();
}
void World::Gfx::sprite(const Vec3& pos, const Col& c, double size, double opacity, bool tone) {
  if (!seen(pos, size)) return;
  Program& p = prog("sprite", GLSL::SPRITE_V, GLSL::SPRITE_F, "", out && !tone ? 2 : out);
  Vec3 a = pos - v.eye;
  p.v3("at", a.x, a.y, a.z); p.f("size", size); col(p, "tint", c); p.f("opacity", opacity); p.i("map", 0);
  bindTex(0, glow);
  quad.draw();
}

void World::render(double clock) {
  PROF("3D");
  Gfx& G = *g;
  G.out = G.quality ? 0 : 1;
  Target& T = G.quality ? G.hdr : G.pic;
  T.bind();
  gl::ColorMask(1, 1, 1, 1); gl::DepthMask(1); gl::Disable(gl::BLEND);
  gl::ClearColor(0, 0, 0, 1); gl::Clear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);
  G.v.pre = false;
  G.setView(cameraWorld(), FOV, aspect, NEARP, FARP, T.h, w3 / std::max(1.0, winW));
  const int flat = G.out ? 2 : 0;  // for what is not tone mapped
  bool sys = sysVisible && S.ready, haveSky = skyVisible;

  /* the sky */
  gl::Disable(gl::DEPTH_TEST); G.blend(Gfx::Opaque); gl::DepthMask(0);
  if (haveSky && G.sky) {
    Program& p = G.prog("basic", GLSL::BASIC_V, GLSL::BASIC_F, "#define MAP\n#define NODEPTH\n");
    p.v3("at", 0, 0, 0); p.m3("model", mat(G.skyQ, Vec3(1.5e6, 1.5e6, 1.5e6)).m);
    G.col(p, "tint", G.skyTint); p.f("opacity", 1); p.i("map", 0);
    G.bindTex(0, G.sky); G.cull(-1); G.sphere.draw();
  }
  if (haveSky) {
    Program& p = G.prog("stars", GLSL::STARS_V, GLSL::STARS_F, "#define NODEPTH\n");
    G.blend(Gfx::Add); G.cull(0); G.bindTex(0, G.glow); p.i("map", 0);
    const double size[3] = {2, 3.4, 6};
    for (int i = 0; i < 3; i++) { p.f("size", size[i] * G.v.pr); G.stars[i].draw(); }
  }

  /* solid things */
  gl::Enable(gl::DEPTH_TEST); G.blend(Gfx::Opaque); G.cull(1);
  if (playerShip && playerVisible && playerShip->visible) G.drawBody(*playerShip, player);
  for (auto& b : bodies) if (b->visible) G.drawBody(*b, *b);
  Body stationBody; stationBody.type = "station";
  if (sys) {
    G.drawBody(stationBody, S.station);
    { Program& p = G.prog("basic", GLSL::BASIC_V, GLSL::BASIC_F, "#define VCOLOR\n"); G.place(p, S.station.pos, mat(S.station.q)); p.v3("tint", 1, 1, 1); p.f("opacity", 1); G.models["slot"].draw(); }
    if (G.moon && !G.moons.empty()) {
      G.bindTex(0, G.moon);
      for (auto& m : G.moons) if (G.seen(m.pos, m.r)) { Program& p = G.lit("map"); G.place(p, m.pos, mat(m.q, Vec3(m.r, m.r, m.r))); p.m3("turn", mat(m.q).m); G.col(p, "tint", m.color); G.sphere.draw(); }
    }
    if (G.seen(S.sunPos, S.sunR)) { Program& p = G.prog("basic", GLSL::BASIC_V, GLSL::BASIC_F, "", flat); G.place(p, S.sunPos, mat(Quat(), Vec3(S.sunR, S.sunR, S.sunR))); G.col(p, "tint", G.sunCol * 2.2); p.f("opacity", 1); G.sphere.draw(); }
  }
  for (auto& e : G.fx) if (!e.small) {
    Program& p = G.lit(e.rock ? "map" : "bare");
    if (e.rock) G.bindTex(0, G.tex["rock"]);
    else { G.col(p, "tint", Col::hex(0x8a8a90)); G.col(p, "emissive", Col::hex(0x551800)); }
    for (auto& c : e.chunks) {
      double s = c.s * std::min(1.0, (e.max - e.t) * 2);
      if (s <= 0) continue;
      Quat q = Quat::euler(c.r.x * e.t, c.r.y * e.t, c.r.z * e.t);
      G.place(p, e.pos + c.v * e.t, mat(q, Vec3(s, s, s))); p.m3("turn", mat(q).m);
      G.chunk.draw();
    }
  }
  if (sys && G.seen(Vec3(), S.R)) {  // the planet last: much of it can be hidden by the station
    Program& p = G.prog("ground", GLSL::GROUND_V, GLSL::GROUND_F, G.quality ? "#define SIMPLE 0\n" : "#define SIMPLE 1\n");
    const Looks& L = S.sys->looks;
    G.place(p, S.planet.pos, mat(S.planet.q, Vec3(S.R, S.R, S.R))); p.m3("turn", mat(S.planet.q).m);
    G.bindTex(0, G.map ? G.map : G.blank); G.bindTex(1, G.air ? G.air : G.blank); G.bindTex(2, G.hasRing ? G.ring : G.blank);
    p.i("map", 0); p.i("air", 1); p.i("ringMap", 2);
    p.v4("place", L.turn, L.flip ? 1 : 0, L.mirror ? -1 : 1, L.flip ? -1 : 1); p.v3("tint", L.tint[0], L.tint[1], L.tint[2]);
    G.vec(p, "sunDir", S.sunDir); G.col(p, "sunCol", G.sunTint); G.col(p, "haze", G.haze); G.vec(p, "ringN", G.ringQ.rotate({0, 0, 1}));
    p.f("cloudTurn", S.cloudTurn); p.f("cloudy", G.cloudy); p.f("lava", G.lava); p.f("ringed", G.hasRing);
    G.ball.draw();
  }

  /* shining things: they add their light, so their order does not matter */
  G.blend(Gfx::Add); G.cull(0);
  if (playerShip && playerVisible && playerShip->visible) G.drawLights(*playerShip, player, clock);
  for (auto& b : bodies) if (b->visible) G.drawLights(*b, *b, clock);
  if (sys) {
    G.drawLights(stationBody, S.station, clock);
    G.sprite(S.sunPos, G.sunCol, S.sunR * 3.6, 0.7, false);
    G.sprite(S.sunPos, G.sunCol, S.sunR * 11, 0.1, true);
  }
  { Program& p = G.prog("dust", GLSL::DUST_V, GLSL::DUST_F); G.vec(p, "pos", G.dustAt); G.vec(p, "tail", G.dustTail); p.f("k", G.dustK); G.dust.draw(); }
  G.cull(1);
  for (auto& b : G.beams) if (b.on) {
    Program& p = G.prog("basic", GLSL::BASIC_V, GLSL::BASIC_F, "", flat);
    double o = std::max(0.0, b.life / b.max);
    G.place(p, b.from, mat(Quat::lookAt(b.to, b.from, Vec3(0, 1, 0)), Vec3(b.width, b.width, b.from.distanceTo(b.to))));
    G.col(p, "tint", b.color * 3); p.f("opacity", o);
    G.beamMesh.draw();
    if (b.lit) G.sprite(b.to, b.color, b.width * 30, o, true);
  }
  for (auto& e : G.fx) {
    double o = e.flashOpacity();
    if (o > 0) G.sprite(e.pos, e.flash, e.flashSize, o, false);
    if (!e.small && e.t < 0.9) {
      double s = e.size * (1 + e.t * 12), a = std::max(0.0, 0.5 - e.t * 0.6);
      if (a > 0) { Program& p = G.prog("basic", GLSL::BASIC_V, GLSL::BASIC_F, "#define VCOLOR\n", flat); G.place(p, e.pos, mat(e.ringQ, Vec3(s, s, s))); G.col(p, "tint", Col::hex(0x9ad0ff)); p.f("opacity", a); G.cull(0); G.shock.draw(); G.cull(1); }
    }
  }
  if (sys && G.hasAir) {
    Program& p = G.prog("halo", GLSL::HALO_V, GLSL::HALO_F);
    G.place(p, Vec3(), mat(Quat(), Vec3(1, 1, 1) * (S.R * 1.09))); G.vec(p, "centre", Vec3() - G.v.eye); p.f("radius", S.R); G.vec(p, "sunDir", S.sunDir); G.col(p, "haze", G.haze);
    G.cull(-1); G.haloBall.draw();
  }
  G.cull(0);
  if (sys && G.hasRing) {
    Program& p = G.prog("ring", GLSL::RING_V, GLSL::RING_F);
    G.place(p, Vec3(), mat(G.ringQ, Vec3(S.R, S.R, S.R))); p.m3("turn", mat(G.ringQ).m); G.vec(p, "sunDir", S.sunDir); G.col(p, "sunCol", G.sunTint); p.i("map", 0);
    G.bindTex(0, G.ring); G.blend(Gfx::Normal); G.ringMesh.draw(); G.blend(Gfx::Add);
  }
  for (auto& e : G.fx) for (auto& f : e.fires) {
    double k = (e.t - f.delay) / f.life;
    if (k < 0 || k >= 1 || !G.seen(f.at, f.size)) continue;
    Program& p = G.prog("fire", GLSL::FIRE_V, GLSL::FIRE_F);
    Vec3 a = f.at - G.v.eye;
    p.v3("at", a.x, a.y, a.z); p.f("size", f.size); p.f("rot", f.rot); p.f("k", std::pow(k, 0.8)); p.f("gain", f.gain); p.i("map", 0);
    G.bindTex(0, G.boom); G.quad.draw();
  }
  for (auto& e : G.fx) {
    Program& p = G.prog("sparks", GLSL::SPARKS_V, GLSL::SPARKS_F);
    G.place(p, e.pos, mat(Quat(), Vec3(e.speed, e.speed, e.speed)));
    p.f("t", e.t); p.f("size", e.sparkSize); p.f("life", e.sparkLife); p.f("px", G.v.px); G.col(p, "tint", e.tint);
    G.sparkMesh[e.sparks].draw();
  }
  if (G.tunnel.amp > 0.01) {
    Program& p = G.prog("tunnel", GLSL::TUNNEL_V, GLSL::TUNNEL_F, "#define NODEPTH\n");
    p.f("t", G.tunnel.t); p.f("amp", G.tunnel.amp); G.col(p, "col", G.tunnel.col);
    gl::Disable(gl::DEPTH_TEST); G.cull(-1); G.tunnelMesh.draw();
  }
  G.blend(Gfx::Opaque); gl::Disable(gl::DEPTH_TEST); G.cull(0);
  T.resolve();

  /* a glow made from small copies of the picture, and everything put together in one pass */
  if (!G.quality) return;
  auto run = [&](Program& p, const Target& from, const Target& to) { to.bind(); p.i("map", 0); p.v2("stp", 1.0 / from.w, 1.0 / from.h); Gfx::bindTex(0, from.tex); G.screen.draw(); };
  run(G.post("pick", GLSL::PICK_F), G.hdr, G.small[0]);
  for (int i = 1; i < 4; i++) run(G.post("down", GLSL::DOWN_F), G.small[i - 1], G.small[i]);
  gl::Enable(gl::BLEND); gl::BlendFuncSeparate(gl::ONE, gl::ONE, gl::ZERO, gl::ONE);
  for (int i = 3; i > 0; i--) run(G.post("up", GLSL::UP_F), G.small[i], G.small[i - 1]);
  gl::Disable(gl::BLEND);
  Program& p = G.post("final", GLSL::FINAL_F, G.quality == 2 ? "#define SMOOTH 0\n" : "#define SMOOTH 1\n", 1);
  p.i("glow", 1); Gfx::bindTex(1, G.small[0].tex);
  run(p, G.hdr, G.pic);
}

void World::renderPreview(const std::string& ship, double angle, int w, int h, double clock) {
  Gfx& G = *g;
  w = std::max(8, w); h = std::max(8, h);
  if (G.preview.w != w || G.preview.h != h) G.preview.make(w, h, gl::RGBA8, true, 4);
  G.preview.bind();
  G.out = 1; G.v.pre = true;
  double as = (double)w / h, fr = modelMesh(ship).radius * 1.04 / std::sin(std::min(1.0, as) * 35 / 2 * U::PI / 180);  // every ship fills the window without being cut off
  Pose cam; cam.pos = Vec3(0, fr * 0.3, fr * 0.954); cam.q = Quat::lookAt(cam.pos, Vec3(), Vec3(0, 1, 0));
  G.setView(cam, 35, as, 1, 5000, h, 1);
  gl::DepthMask(1); gl::ClearColor(3 / 255.f, 10 / 255.f, 24 / 255.f, 1); gl::Clear(gl::COLOR_BUFFER_BIT | gl::DEPTH_BUFFER_BIT);
  Body b; b.type = ship; Pose at; at.q = Quat::euler(0.35, angle, 0);
  gl::Enable(gl::DEPTH_TEST); G.blend(Gfx::Opaque); G.cull(1); G.drawBody(b, at);
  G.blend(Gfx::Add); G.cull(0); G.drawLights(b, at, clock);
  G.blend(Gfx::Opaque); gl::Disable(gl::DEPTH_TEST);
  G.preview.resolve();
  G.v.pre = false;
}

void World::compose(int ow, int oh, bool show3D, const double* R) {
  Gfx& G = *g;
  gl::BindFramebuffer(gl::FRAMEBUFFER, 0);
  gl::Viewport(0, 0, ow, oh);
  gl::Disable(gl::DEPTH_TEST); gl::Disable(gl::BLEND); gl::Disable(gl::CULL_FACE); gl::ColorMask(1, 1, 1, 1);
  gl::ClearColor(2 / 255.f, 4 / 255.f, 10 / 255.f, 1); gl::Clear(gl::COLOR_BUFFER_BIT);
  if (!show3D) return;
  Program& p = G.post("copy", GLSL::COPY_F);
  p.i("map", 0); Gfx::bindTex(0, G.pic.tex); G.screen.draw();
  if (R && G.preview.tex) {
    p.v4("rect", R[0] / ow * 2 - 1, 1 - (R[1] + R[3]) / oh * 2, (R[0] + R[2]) / ow * 2 - 1, 1 - R[1] / oh * 2);
    Gfx::bindTex(0, G.preview.tex); G.screen.draw();
  }
}
void World::overlay(const uint8_t* px, int w, int h, int stride) {
  PROF("overlay");
  Gfx& G = *g;
  bool fresh = G.hudW != w || G.hudH != h;
  gl::PixelStorei(gl::UNPACK_ALIGNMENT, 4);
  if (fresh) {
    if (G.hudTex) gl::DeleteTextures(1, &G.hudTex);
    gl::TexOpt o; o.srgb = false; o.mipmaps = false; o.flip = false; o.wrapS = gl::CLAMP_TO_EDGE; o.aniso = 1;
    G.hudTex = gl::texture(nullptr, w, h, o);
    G.hudW = w; G.hudH = h; G.hudOld.assign((size_t)w * h * 4, 0);
  }
  Gfx::bindTex(0, G.hudTex);
  // bands of 32 rows, tiles of 256 columns: only what has changed
  gl::PixelStorei(gl::UNPACK_ROW_LENGTH, stride / 4);
  const int BH = 32, BW = 256;
  for (int y = 0; y < h; y += BH) {
    int bh = std::min(BH, h - y), x0 = -1, x1 = 0;
    for (int x = 0; x < w; x += BW) {
      int bw = std::min(BW, w - x); bool diff = fresh;
      for (int r = y; r < y + bh && !diff; r++) diff = std::memcmp(px + (size_t)r * stride + x * 4, &G.hudOld[((size_t)r * w + x) * 4], (size_t)bw * 4) != 0;
      if (diff) { if (x0 < 0) x0 = x; x1 = x + bw; }
    }
    if (x0 < 0) continue;
    for (int r = y; r < y + bh; r++) std::memcpy(&G.hudOld[((size_t)r * w + x0) * 4], px + (size_t)r * stride + x0 * 4, (size_t)(x1 - x0) * 4);
    gl::TexSubImage2D(gl::TEXTURE_2D, 0, x0, y, x1 - x0, bh, gl::RGBA, gl::UNSIGNED_BYTE, px + (size_t)y * stride + x0 * 4);
  }
  gl::PixelStorei(gl::UNPACK_ROW_LENGTH, 0);
  gl::Enable(gl::BLEND); gl::BlendFuncSeparate(gl::ONE, gl::ONE_MINUS_SRC_ALPHA, gl::ZERO, gl::ONE);
  Program& p = G.post("hud", GLSL::HUD_F);
  p.i("map", 0);
  G.screen.draw();
  gl::Disable(gl::BLEND);
}
void World::readBack(std::vector<uint8_t>& out, int w, int h) {
  std::vector<uint8_t> t((size_t)w * h * 4);
  gl::PixelStorei(gl::PACK_ALIGNMENT, 4);
  gl::BindFramebuffer(gl::FRAMEBUFFER, 0);
  gl::ReadPixels(0, 0, w, h, gl::RGBA, gl::UNSIGNED_BYTE, t.data());
  out.resize(t.size());
  for (int y = 0; y < h; y++) std::memcpy(&out[(size_t)y * w * 4], &t[(size_t)(h - 1 - y) * w * 4], (size_t)w * 4);
}

/* ---------- setting up ---------- */
bool World::init(const std::string& dataDir) {
  g = std::make_shared<Gfx>();
  g->dir = dataDir;
  if (headless) return true;
  return g->init(dataDir);
}
void World::shutdown() {
  if (!g) return;
  if (g->load && g->load->done.valid()) g->load->done.wait();
  for (auto& l : g->old) if (l->done.valid()) l->done.wait();
  g.reset();  // the graphics card's things go with the window
}
void World::resize(double w, double h, double k, int q) {
  winW = w; aspect = w / h;
  int W = std::max(16, (int)std::floor(w * k)), H = std::max(16, (int)std::floor(h * k));
  Gfx& G = *g;
  if (W == w3 && H == h3 && q == G.quality && G.pic.tex) return;
  bool change = q != G.quality || !G.pic.tex;
  w3 = W; h3 = H; G.quality = q;
  G.pic.make(W, H, gl::RGBA8, q == 0, q == 0 ? 4 : 0);
  if (q) {
    if (!G.hdr.make(W, H, G.light, true, q == 2 ? 4 : 0) && G.light != gl::RGBA16F) { G.light = gl::RGBA16F; G.hdr.make(W, H, G.light, true, q == 2 ? 4 : 0); }
    for (int i = 0; i < 4; i++) G.small[i].make(std::max(2, W >> (i + 2)), std::max(2, H >> (i + 2)), G.light, false, 0);
  } else { G.hdr.drop(); for (auto& s : G.small) s.drop(); }
  if (change) {
    // builds the shaders of ships and explosions before they are needed, so the first shot does not make the picture stop
    auto keep = std::move(G.fx); auto kb = std::move(G.beams); auto kl = std::move(bodies); bool r = S.ready, sv = sysVisible; double amp = G.tunnel.amp;
    G.fx.clear(); G.beams.clear(); bodies.clear();
    Vec3 at = cameraWorld().pos + cameraWorld().fwd() * 200;
    G.explode(at, 80, true); G.explode(at, 80, false); G.fx.push_back({}); G.fx.back().small = true; G.fx.back().sparks = 24; G.fx.back().pos = at; G.fx.back().max = 1;
    for (const char* t : {"kestrel", "missile", "asteroid"}) { auto b = std::make_shared<Body>(); b->type = t; b->pos = at; bodies.push_back(b); }
    beam(at, at + Vec3(0, 0, -5), 0xffffff); G.tunnel.amp = 0.02;
    render(0);
    renderPreview("kestrel", 0, 64, 64, 0);
    G.fx = std::move(keep); G.beams = std::move(kb); bodies = std::move(kl); S.ready = r; sysVisible = sv; G.tunnel.amp = amp;
    for (auto& l : G.lamps) { l.busy = false; l.intensity = 0; }
    for (auto& e : G.fx) e.lamp = -1;
  }
}
void World::remove(const std::shared_ptr<Body>& b) { bodies.erase(std::remove(bodies.begin(), bodies.end(), b), bodies.end()); }

/* ---------- star systems ---------- */
void World::buildSystem(const System& s, std::function<void()> then) {
  S = Scene(); S.sys = &s; S.R = s.radius * 2.5;
  onReady = std::move(then);
  if (headless) return;
  Gfx& G = *g;
  if (G.load) G.old.push_back(std::move(G.load));
  G.load = std::make_unique<Load>();
  Load* L = G.load.get();
  L->sys = &s;
  const PlanetType& T = PLANET_TYPES.at(s.ptype);
  int id = s.seed % 4;
  L->skyId = id;
  bool needSky = G.skyId != id;
  std::string dir = G.dir;
  L->done = std::async(std::launch::async, [L, &s, T, dir, id, needSky] {
    const std::string w = dir + "/world/";
    std::vector<std::future<void>> f;
    auto go = [&](Pic& p, const std::string& file) { f.push_back(std::async(std::launch::async, [&p, file] { p = loadWebp(file); })); };
    go(L->map, w + s.looks.map + ".webp");
    if (!s.looks.ring.empty()) go(L->ring, w + s.looks.ring + ".webp");
    if (s.moons) go(L->moon, w + (s.ptype == "barren" ? "barren1" : "barren0") + ".webp");
    if (needSky) go(L->sky, dir + "/img/sky" + std::to_string(id) + ".webp");
    if (T.clouds > 0 || s.econ <= 3) L->air = paintAir(s.seed, 1024, 512, T.clouds, s.econ <= 3 && T.clouds > 0 ? 1.4 - s.econ * 0.3 : 0);
    for (auto& x : f) x.get();
  });
}
void World::poll() {
  if (!onReady) return;
  if (!headless) {
    Gfx& G = *g;
    if (!G.load || G.load->done.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    G.old.erase(std::remove_if(G.old.begin(), G.old.end(), [](auto& l) { return l->done.wait_for(std::chrono::seconds(0)) == std::future_status::ready; }), G.old.end());
  }
  setupScene(*S.sys);
  if (g) g->load.reset();
  auto f = std::move(onReady);
  onReady = nullptr;
  f();
}
void World::waitReady() { while (onReady) { if (!headless && g->load) g->load->done.wait(); poll(); } }

void World::setupScene(const System& s) {
  U::Rng r(s.seed);
  Vec3 d; d.x = r() * 2 - 1; d.y = (r() - 0.5) * 0.6; d.z = r() * 2 - 1;
  S.sunDir = d.normalized(); S.sunPos = S.sunDir * SUN_DIST; S.sunR = 26000 * s.star->size;
  S.planet = Pose(); S.planetTurn = Euler{0, 0, 0.3}; S.planet.q = Quat::euler(S.planetTurn);
  // station: on the day side, its docking slot points away from the planet
  Vec3 k; k.x = r() - 0.5; k.y = (r() - 0.5) * 0.6; k.z = r() - 0.5;
  S.stationAxis = (S.sunDir + k).normalized();
  S.station.pos = S.stationAxis * (S.R * 1.7); S.station.q = Quat::unitVectors(Vec3(0, 0, 1), S.stationAxis);
  S.stationSpin = 0; S.cloudTurn = 0; S.ready = true;
  if (headless || !g) return;
  Gfx& G = *g; Load& L = *G.load;
  const PlanetType& T = PLANET_TYPES.at(s.ptype); const Looks& K = s.looks;
  bool airless = s.ptype == "barren";
  for (gl::GLuint* t : {&G.map, &G.ring, &G.moon, &G.air}) if (*t) { gl::DeleteTextures(1, t); *t = 0; }
  { gl::TexOpt o; o.wrapT = gl::MIRRORED_REPEAT; G.map = upload(L.map, o); }
  { gl::TexOpt o; o.wrapS = gl::CLAMP_TO_EDGE; o.wrapT = gl::MIRRORED_REPEAT; o.aniso = 4; G.ring = upload(L.ring, o); }
  G.moon = upload(L.moon, {});
  { gl::TexOpt o; o.srgb = false; o.flip = false; G.air = upload(L.air, o); }
  if (L.sky.ok()) { if (G.sky) gl::DeleteTextures(1, &G.sky); gl::TexOpt o; o.mipmaps = false; o.aniso = 1; G.sky = upload(L.sky, o); G.skyId = L.skyId; }
  G.hasRing = !K.ring.empty() && G.ring; G.hasAir = !airless; G.cloudy = T.clouds > 0; G.lava = T.glow;
  G.haze = Col::hex(T.atmo) * (airless ? 0.12 : 1);
  G.sunCol = Col::hex(s.star->color); G.sunTint = G.sunCol.lerp({1, 1, 1}, 0.6); G.dirCol = G.sunCol.lerp({1, 1, 1}, 0.5) * 2.7;
  G.sunDir = S.sunDir; G.ringQ = Quat::euler(K.rx, K.ry, 0);
  G.lampPos = S.station.pos + S.stationAxis * 700;
  // sky: one of four painted ones, turned and tinted differently in every system
  G.skyTint = {0.55 + s.nebula[0] * 0.35, 0.55 + s.nebula[1] * 0.35, 0.55 + s.nebula[2] * 0.35};
  G.skyQ = Quat::euler((s.nebula[0] - 0.5) * 1.2, s.nebula[1] * 6.283, (s.nebula[2] - 0.5) * 1.2);
  G.moons.clear();
  U::Rng q(s.seed + 41);
  for (int i = 0; i < s.moons; i++) {
    Moon m;
    m.r = S.R * (0.12 + q() * 0.15);
    double a = q() * U::PI * 2, dd = S.R * (3 + q() * 3);
    m.color = Col::hsl(q() * 0.15, 0.25, 0.75);
    m.pos = Vec3(std::cos(a) * dd, (q() - 0.5) * S.R, std::sin(a) * dd);
    double ex = q() * 3, ey = q() * 6; m.q = Quat::euler(ex, ey, 0);
    G.moons.push_back(m);
  }
}

/* ---------- per frame ---------- */
void World::update(double dt, double) {
  if (S.ready) {
    S.cloudTurn -= dt * 0.0005;
    S.planetTurn.y += dt * 0.0015; S.planet.q = Quat::euler(S.planetTurn);
    S.stationSpin += dt * 0.25;
    S.station.q = Quat::unitVectors(Vec3(0, 0, 1), S.stationAxis).rotatedZ(S.stationSpin);
  }
  if (!g) return;
  Gfx& G = *g;
  for (auto& b : G.beams) if (b.on) { b.life -= dt; b.on = b.life > 0; }
  for (auto& e : G.fx) {
    e.t += dt;
    for (auto& f : e.fires) f.rot += dt * 0.15;
    if (e.lamp >= 0) G.lamps[e.lamp].intensity = std::max(0.0, 60 * (1 - e.t / 1.2));
    if (e.t > e.max && e.lamp >= 0) { G.lamps[e.lamp].intensity = 0; G.lamps[e.lamp].busy = false; }
  }
  G.fx.erase(std::remove_if(G.fx.begin(), G.fx.end(), [](const Explosion& e) { return e.t > e.max; }), G.fx.end());
}
// flowDt: the camera rests (hyperspace), the dust streams past it instead
void World::updateDust(const Vec3& camPos, const Vec3& vel, double flowDt) {
  if (!g) return;
  Gfx& G = *g;
  auto m = [](double v) { return std::fmod(std::fmod(v, 1600) + 1600, 1600); };
  double sp = vel.length();
  if (flowDt) G.dustFlow = G.dustFlow.addScaled(vel, flowDt);
  G.dustFlow = Vec3(m(G.dustFlow.x), m(G.dustFlow.y), m(G.dustFlow.z));
  G.dustAt = Vec3(m(camPos.x + G.dustFlow.x), m(camPos.y + G.dustFlow.y), m(camPos.z + G.dustFlow.z));
  // the streak is where the grain was a moment ago, seen from the ship: ahead of it
  G.dustTail = vel * (std::min(0.06, (sp > 700 ? 90 : 40) / std::max(1.0, sp)) * std::min(1.0, sp / 100)); G.dustTail.x += 0.5;
  G.dustK = U::clamp(sp / 150, 0.15, 1);
}
void World::setTunnel(double amp, double t, uint32_t color) {
  if (!g) return;
  g->tunnel.amp = amp; g->tunnel.t = t;
  if (color) g->tunnel.col = Col::hex(color);
}

/* ---------- weapons and effects ---------- */
void World::beam(const Vec3& from, const Vec3& to, uint32_t color, double width, double life, bool flash) {
  if (!g) return;
  Beam b; b.on = true; b.lit = flash; b.life = b.max = life; b.width = width; b.from = from; b.to = to; b.color = Col::hex(color);
  for (auto& o : g->beams) if (!o.on) { o = b; return; }
  g->beams.push_back(b);
}
void World::Gfx::explode(const Vec3& pos, double size, bool rock) {
  Explosion e;
  e.pos = pos; e.size = size; e.rock = rock; e.max = 4;
  auto fire = [&](double s, double delay, double life, double off, double gain) { e.fires.push_back({off ? pos + randomDirection() * off : pos, s, delay, life, gain, fxr() * 6.28}); };
  fire(size * 5.4, 0, 1.5, 0, 1.7);
  if (size > 30) fire(size * 4, 0.12, 1.4, size * 0.9, 1.3);
  if (size > 70) { fire(size * 4.4, 0.25, 1.6, size * 1.2, 1.3); fire(size * 3, 0.4, 1.3, size * 1.4, 1.3); }
  e.flash = Col::hex(0xfff0d8); e.flashSize = size * 9;
  e.sparks = size > 40 ? 160 : 80; e.tint = Col::hex(0xffe0a0); e.sparkSize = std::max(1.5, size * 0.055); e.sparkLife = 2; e.speed = size;
  e.ringQ = Quat::euler(U::PI / 2 + fxr() - 0.5, fxr() - 0.5, 0);
  int n = std::min(10, 3 + (int)std::floor(size / 10));
  for (int i = 0; i < n; i++) { Explosion::Chunk c; c.v = randomDirection() * (size * (0.8 + fxr() * 2.4)); c.r = Vec3(fxr(), fxr(), fxr()) * 6; c.s = size * (0.05 + fxr() * 0.1); e.chunks.push_back(c); }
  for (int i = 0; i < 2; i++) if (!lamps[i].busy) { lamps[i].busy = true; lamps[i].distance = size * 40; lamps[i].pos = pos; lamps[i].intensity = 60; e.lamp = i; break; }
  fx.push_back(e);
}
void World::explode(const Vec3& pos, double size, double shk, bool rock) {
  shake = std::max(shake, shk);
  if (g) g->explode(pos, size, rock);
}
void World::spark(const Vec3& pos, uint32_t color, double size) {
  if (!g) return;
  Explosion e;
  e.small = true; e.pos = pos; e.size = size; e.max = 0.55;
  e.flash = e.tint = Col::hex(color); e.flashSize = size * 2.2;
  e.sparks = 24; e.sparkSize = std::max(1.0, size * 0.07); e.sparkLife = 0.5; e.speed = size * 0.9;
  g->fx.push_back(e);
}

Pose World::cameraWorld() const {
  Pose p;
  if (cam.onPlayer) { p.pos = player.toWorld(cam.pos); p.q = player.q * cam.q; }
  else { p.pos = cam.pos; p.q = cam.q; }
  return p;
}
Vec3 World::project(const Vec3& pt) const {
  Pose c = cameraWorld();
  Vec3 e = c.toLocal(pt);
  double t = 1 / std::tan(FOV * U::PI / 360), w = -e.z;
  double z = -(FARP + NEARP) / (FARP - NEARP) * e.z - 2 * FARP * NEARP / (FARP - NEARP);
  return {e.x * t / aspect / w, e.y * t / w, z / w};
}
}  // namespace SH
