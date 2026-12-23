#include "ships.h"
#include <SDL3/SDL.h>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace SH {
#include "tables_ships.inc"

const ShipDef& ship(const std::string& id) { for (auto& s : SHIPS) if (s.id == id) return s; return SHIPS[0]; }
const Laser& laser(const std::string& id) { for (auto& l : LASERS) if (l.id == id) return l; return LASERS[0]; }

std::shared_ptr<Body> buildShip(const std::string& type) {
  auto b = std::make_shared<Body>();
  b->type = type;
  if (type == "asteroid" || type == "boulder") {
    double r = ship(type).size * 0.5;
    b->rockScale.x = r * U::rand(0.85, 1.15); b->rockScale.y = r * U::rand(0.7, 1); b->rockScale.z = r * U::rand(0.85, 1.15);
    double ex = U::random() * 6, ey = U::random() * 6;
    b->rockTurn = Quat::euler(ex, ey, 0);
  }
  return b;
}

/* ---------- models ---------- */
static std::vector<ModelInfo> list;
static std::map<std::string, MeshData> meshes;
static std::map<std::string, std::vector<Light>> lightsOf;
const std::vector<ModelInfo>& modelList() { return list; }

void MeshData::bounds() {
  if (pos.empty()) return;
  double lo[3] = {1e30, 1e30, 1e30}, hi[3] = {-1e30, -1e30, -1e30};
  for (size_t i = 0; i < pos.size(); i++) { lo[i % 3] = std::min(lo[i % 3], (double)pos[i]); hi[i % 3] = std::max(hi[i % 3], (double)pos[i]); }
  center = Vec3((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2);
  radius = 0;
  for (size_t i = 0; i < pos.size(); i += 3) radius = std::max(radius, Vec3(pos[i], pos[i + 1], pos[i + 2]).distanceTo(center));
}

// positions, normals and uvs are stored as short integers; symmetric models hold one half only
static bool readMesh(const std::string& file, const ModelInfo& m, MeshData& out) {
  size_t size = 0;
  uint8_t* d = (uint8_t*)SDL_LoadFile(file.c_str(), &size);
  if (!d) return false;
  auto u16 = [&](size_t o) { return (uint32_t)(d[o] | d[o + 1] << 8); };
  size_t N = u16(0) | u16(2) << 16, T = u16(4) | u16(6) << 16, p = 8, n = p + N * 6, u = n + N * 3, x = u + N * 4;
  bool ok = size >= x + T * 2;
  if (ok) {
    int M = m.mirrored ? 2 : 1;
    double k = m.s / 32767;
    for (int c = 0; c < M; c++) for (size_t i = 0; i < N; i++) {
      double s = c ? -1 : 1;
      double nn[3];
      for (int a = 0; a < 3; a++) {
        out.pos.push_back((float)((int16_t)u16(p + (i * 3 + a) * 2) * k * (a ? 1 : s)));
        nn[a] = std::max(-1.0, (int8_t)d[n + i * 3 + a] / 127.0) * (a ? 1 : s);
      }
      for (double v : nn) out.nor.push_back((float)v);
      for (int a = 0; a < 2; a++) out.uv.push_back((float)(u16(u + (i * 2 + a) * 2) / 65535.0));
    }
    for (int c = 0; c < M; c++) for (size_t i = 0; i < T; i += 3) {
      uint32_t t[3] = {u16(x + i * 2), u16(x + (i + 1) * 2), u16(x + (i + 2) * 2)}, o = (uint32_t)(c * N);
      if (c) std::swap(t[1], t[2]);
      for (uint32_t v : t) out.idx.push_back(v + o);
    }
    out.bounds();
  }
  SDL_free(d);
  return ok;
}

// a small turned body (missile, escape pod) with colours instead of a texture: a profile of radius and length around the
// axis, eight-sided, with flat faces
static MeshData turned(const std::vector<std::array<double, 2>>& prof, const std::vector<uint32_t>& cols) {
  MeshData m;
  const int S = 8;
  auto pt = [&](int seg, size_t j) { double ph = seg * 2 * U::PI / S; return Vec3(prof[j][0] * std::sin(ph), prof[j][1], prof[j][0] * std::cos(ph)); };
  auto tri = [&](Vec3 a, Vec3 b, Vec3 c) {
    double y = (a.y + b.y + c.y) / 3;
    size_t k = 0;
    while (k < prof.size() - 2 && y > prof[k + 1][1]) k++;
    Col col = Col::hex(cols[k]);
    // turned from the Y axis to -Z ... +Z (rotateX(-90 degrees))
    auto turn = [](Vec3 v) { return Vec3(v.x, v.z, -v.y); };
    a = turn(a); b = turn(b); c = turn(c);
    Vec3 nn = (c - b).cross(a - b);
    nn = nn.normalized();
    for (const Vec3& v : {a, b, c}) {
      m.idx.push_back((uint32_t)(m.pos.size() / 3));
      m.pos.insert(m.pos.end(), {(float)v.x, (float)v.y, (float)v.z});
      m.nor.insert(m.nor.end(), {(float)nn.x, (float)nn.y, (float)nn.z});
      m.uv.insert(m.uv.end(), {0.f, 0.f});
      m.col.insert(m.col.end(), {(float)col.r, (float)col.g, (float)col.b});
    }
  };
  for (int i = 0; i < S; i++) for (size_t j = 0; j + 1 < prof.size(); j++) {
    Vec3 a = pt(i, j), b = pt(i + 1, j), c = pt(i + 1, j + 1), d = pt(i, j + 1);
    tri(a, b, d); tri(c, d, b);
  }
  m.bounds();
  return m;
}

// docking slot: a glowing frame around a lit entrance
static MeshData slotMesh() {
  MeshData m;
  using P2 = std::array<double, 2>;
  auto quad = [&](Vec3 a, Vec3 b, Vec3 e, Vec3 d, uint32_t ca, uint32_t cb) {
    const Vec3 v[6] = {a, b, e, a, e, d};
    const uint32_t c[6] = {ca, ca, cb, ca, cb, cb};
    for (int i = 0; i < 6; i++) {
      Col k = Col::hex(c[i]);
      m.idx.push_back((uint32_t)(m.pos.size() / 3));
      m.pos.insert(m.pos.end(), {(float)v[i].x, (float)v[i].y, (float)v[i].z});
      m.nor.insert(m.nor.end(), {0, 0, 1}); m.uv.insert(m.uv.end(), {0, 0});
      m.col.insert(m.col.end(), {(float)k.r, (float)k.g, (float)k.b});
    }
  };
  auto ring = [&](double w, double h, double z, double w2, double h2, double z2, uint32_t ca, uint32_t cb) {
    P2 A[4] = {{-w, -h}, {w, -h}, {w, h}, {-w, h}}, B[4] = {{-w2, -h2}, {w2, -h2}, {w2, h2}, {-w2, h2}};
    for (int i = 0; i < 4; i++) { int j = (i + 1) % 4; quad({A[i][0], A[i][1], z}, {A[j][0], A[j][1], z}, {B[j][0], B[j][1], z2}, {B[i][0], B[i][1], z2}, ca, cb); }
  };
  const double Z = 291;
  ring(86, 38, Z + 1, 78, 31, Z + 1, 0x58baff, 0x58baff);  // the frame
  ring(98, 50, Z - 12, 86, 38, Z + 1, 0x20262e, 0x3a4450);
  ring(78, 31, Z, 34, 13, Z, 0x0c2a4a, 0x04101e);          // walls of the entrance, drawn in perspective
  quad({-34, -13, Z}, {34, -13, Z}, {34, 13, Z}, {-34, 13, Z}, 0x9fd4ff, 0x3a7ab8);
  m.bounds();
  return m;
}

// the point of the hull that is farthest out (the tip of the wing), or the highest one near the middle
template <class F> static Vec3 hullPoint(const std::string& type, F score, double slack) {
  const auto& p = modelMesh(type).pos;
  double top = -1e9; int n = 0; Vec3 best;
  for (size_t i = 0; i < p.size(); i += 3) top = std::max(top, score(p[i], p[i + 1], p[i + 2]));
  for (size_t i = 0; i < p.size(); i += 3) if (score(p[i], p[i + 1], p[i + 2]) >= top - slack) { n++; best += Vec3(p[i], p[i + 1], p[i + 2]); }
  return best * (1.0 / n);
}
static const std::map<std::string, uint32_t> GLOW = {{"kestrel", 0x40a0ff}, {"wren", 0xff9040}, {"mule", 0xffd040}, {"falcon", 0xff5030}, {"atlas", 0xffc060}, {"vanguard", 0x80ff60}, {"seraph", 0xb060ff}, {"jackal", 0xff3030}, {"raptor", 0xff7020}, {"warden", 0x40a0ff}, {"drone", 0x60ff90}, {"xyrrid", 0x60ff90}};

static std::vector<Light> shipLights(const ModelInfo& d) {
  std::vector<Light> L;
  const std::string& type = d.id;
  bool alien = type == "drone" || type == "xyrrid";
  uint32_t glow = GLOW.at(type);
  if (type == "xyrrid") { Vec3 v = hullPoint(type, [](double a, double b, double c) { return std::hypot(a, c) < 12 ? b : -1e8; }, 1); L.push_back({{0, v.y, 0}, 34, glow, 3, 0, 0.7}); }
  else for (auto& e : d.engines) L.push_back({{e[0], e[1], e[2] - e[3] * 0.25}, e[3] * 2.7, glow, 0, e[0], 1.25, e[3] * 5.6});
  if (!alien) {
    Vec3 v = hullPoint(type, [](double a, double, double) { return a; }, d.w * 0.012);
    for (int s : {-1, 1}) L.push_back({{s * (v.x + 0.2), v.y, v.z}, std::max(3.2, d.w * 0.15), s < 0 ? 0xff2020u : 0x20ff40u, 1, (double)s});
  }
  if (type == "warden") for (int s : {-1, 1}) L.push_back({{s * 3.0, 3.1, 1}, 6.5, 0xffffff, 2, s > 0 ? 0 : U::PI, 1.2});
  return L;
}

bool loadModels(const std::string& dir) {
  size_t size = 0;
  char* txt = (char*)SDL_LoadFile((dir + "/index.txt").c_str(), &size);
  if (!txt) return false;
  std::istringstream in(std::string(txt, size));
  SDL_free(txt);
  std::string line;
  bool ok = true;
  while (std::getline(in, line)) {
    std::istringstream l(line);
    ModelInfo m; int mir = 0, n = 0;
    if (!(l >> m.id >> m.s >> mir >> m.w >> n)) continue;
    m.mirrored = mir;
    for (int i = 0; i < n; i++) { std::array<double, 4> e; l >> e[0] >> e[1] >> e[2] >> e[3]; m.engines.push_back(e); }
    ok &= readMesh(dir + "/" + m.id + ".mesh", m, meshes[m.id]);
    list.push_back(m);
  }
  if (!ok) return false;
  meshes["missile"] = turned({{0, -7}, {1.3, -6.9}, {1.3, -4.5}, {1.2, 5}, {0.9, 7}, {0, 10}}, {0x444444, 0x33363c, 0xc8ccd4, 0xe03020, 0xe03020, 0xe03020});
  meshes["pod"] = turned({{0, -5}, {2.2, -4.8}, {3.4, -3}, {3.4, 1}, {3.2, 2.2}, {1.6, 5}, {0, 5.8}}, {0x444444, 0x3a3e46, 0xd8dce2, 0xff7028, 0xd8dce2, 0x16305a, 0x16305a});
  meshes["slot"] = slotMesh();
  for (auto& m : list) if (GLOW.count(m.id)) lightsOf[m.id] = shipLights(m);
  lightsOf["canister"] = {{{0, 6.5, 0}, 9, 0xffa030, 1}};
  lightsOf["missile"] = {{{0, 0, 7.4}, 4.5, 0xffa040, 0, 0, 1.4, 16}};
  lightsOf["pod"] = {{{0, 0, 4.6}, 5, 0xffa040, 0, 0, 1.3, 9}};
  auto& L = lightsOf["station"];
  const double Z = 291;
  for (int i = 0; i < 8; i++) L.push_back({{-90.0 + (i % 4) * 60, i < 4 ? 58.0 : -58.0, Z + 4}, 30, i % 2 ? 0x60c0ffu : 0xffffffu, 4, (double)i, 0.9});
  for (int i = 0; i < 12; i++) { double a = (i / 12.0) * U::PI * 2; L.push_back({{std::cos(a) * 1000, std::sin(a) * 1000, 58}, 60, i % 2 ? 0xff5030u : 0xffffffu, 1, i * U::PI, 0.9}); }
  L.push_back({{0, 0, -310}, 130, 0xff3030, 5});
  return true;
}
const MeshData& modelMesh(const std::string& id) { return meshes[id]; }
const std::vector<Light>& modelLights(const std::string& type) { return lightsOf[type]; }
}  // namespace SH
