// GEOSCOPE: Lava Barrier – steer a lava flow away from a town with earth walls and water
// The flow is a cellular automaton on a grid: every cell has terrain height, a wall, liquid lava (thickness and
// temperature) and solid lava. Lava runs to lower neighbours if it is thicker than its yield thickness (a Bingham
// fluid); cooling is fastest where the flow is thin, and cold lava freezes into new ground.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace I = Input;

namespace GEO {
using namespace UI;

namespace {
const int GW = 200, GH = 112;
const float CS = W / GW;        // pixels per cell
const int OW = 400, OH = 224;   // overlay picture
const int TW = 640, TH = 360;   // terrain picture

struct Scenario {
  const char* en; const char* de; const char* noteEn; const char* noteDe;
  float fluid, yield;           // how runny; the thickness below which it does not move
  float rate, duration;         // effusion (m of lava per second over all vents) and its length in seconds
  float earth, maxWall;         // earth budget, highest wall
  float waterRefill;            // per second, of 100
  int houses; bool sea; int vents; const char* award;
};
const Scenario SC[5] = {
  {"First flow", "Der erste Strom", "runny pāhoehoe, a small village", "dünnflüssiges Pāhoehoe, ein kleines Dorf", 1.0f, 0.22f, 22.0f, 55, 700, 6, 9, 8, false, 1, "pahoehoe"},
  {"Pāhoehoe fields", "Pāhoehoe-Felder", "fast lobes from two vents", "schnelle Zungen aus zwei Schloten", 1.15f, 0.2f, 26.0f, 65, 850, 6, 9, 12, false, 2, "pahoehoe"},
  {"Harbour town", "Hafenstadt", "pump sea water on the front", "Meerwasser auf die Front pumpen", 0.8f, 0.4f, 26.0f, 70, 800, 7, 22, 12, true, 1, "aa"},
  {"Blocky lava", "Blocklava", "thick and slow – it climbs low walls", "zäh – klettert über niedrige Wälle", 0.45f, 1.1f, 30.0f, 75, 1300, 11, 9, 10, false, 1, "aa"},
  {"Fissure", "Spalte", "a whole crack opens above the town", "ein ganzer Riss öffnet sich über dem Ort", 0.9f, 0.3f, 36.0f, 65, 1500, 7, 10, 14, false, 6, "scoria"},
};
struct House { int x, y; bool alive; float burn; };
float vn(float x, float y, int seed) {
  float fx = std::floor(x), fy = std::floor(y); int ix = (int)fx, iy = (int)fy;
  float tx = x - fx, ty = y - fy; tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
  auto h = [&](int a, int b) { return (float)U::hash(a * 7919 + b * 104729, seed); };
  float a = h(ix, iy), b = h(ix + 1, iy), c = h(ix, iy + 1), d = h(ix + 1, iy + 1);
  return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}
float fbm(float x, float y, int seed) { return 0.55f * vn(x, y, seed) + 0.3f * vn(x * 2.07f, y * 2.07f, seed + 1) + 0.15f * vn(x * 4.1f, y * 4.1f, seed + 2); }
}  // namespace

struct LavaBarrier : GameState {
  std::vector<float> h, wall, lav, tmp, sol, fl;   // terrain, wall, liquid lava, its temperature, solid lava, flow buffer
  std::vector<int> vents;
  std::vector<House> houses;
  Img terrain, over; int overlayTick = 0; int bx0 = 0, by0 = 0, bx1 = -1, by1 = -1;   // where the overlay has something
  float simT = 0, prep = 0, earth = 0, water = 100;
  bool erupting = false, fast = false, over_ = false;
  int sc = 0;
  float autoT = 0, steamT = 0;
  bool isNew = false; std::string award;
  struct Puff { float x, y, t; };
  std::vector<Puff> puffs;

  LavaBarrier() : GameState(LAVA, 5) {}
  std::string levelName(int i) override { return L(SC[i].en, SC[i].de); }
  std::string levelNote(int i) override { return L(SC[i].noteEn, SC[i].noteDe); }

  int id(int x, int y) const { return y * GW + x; }
  float surf(int i) const { return h[i] + sol[i] + wall[i] + lav[i]; }

  /* ---------- a landscape ---------- */
  void generate(int s) {
    const Scenario& c = SC[s];
    int seed = U::randi(1, 99999);
    h.assign(GW * GH, 0); wall.assign(GW * GH, 0); lav.assign(GW * GH, 0); tmp.assign(GW * GH, 0); sol.assign(GW * GH, 0); fl.assign(GW * GH, 0);
    float vx = GW * U::rand(0.4f, 0.6f);
    float tx = GW * U::rand(0.42f, 0.58f), ty = GH * (c.sea ? 0.7f : 0.78f);
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < GW; x++) {
        float fy = (float)y / GH;
        float v = 70 * (1 - fy) + (c.sea ? 0 : 6) + 30 * std::exp(-y / 5.f) + 20 * (std::exp(-x / 5.f) + std::exp(-(GW - 1 - x) / 5.f));
        // rolling ground
        v += 7 * (fbm(x / 22.f, y / 22.f, seed) - 0.5f) + 2 * (fbm(x / 6.f, y / 6.f, seed + 7) - 0.5f);
        // a shallow valley from the vent down to the town, and two side valleys the lava can be pushed into
        float mid = vx + (tx - vx) * fy;
        v -= 3.2f * std::exp(-std::pow((x - mid) / 16.f, 2.f));
        v -= 4.2f * std::exp(-std::pow((x - (mid - 52)) / 14.f, 2.f)) * U::clamp(fy * 3, 0, 1);
        v -= 4.2f * std::exp(-std::pow((x - (mid + 52)) / 14.f, 2.f)) * U::clamp(fy * 3, 0, 1);
        if (c.sea) v -= 28 * U::clamp((fy - 0.72f) / 0.12f, 0, 1.4f) + 3 * std::sin(x / 9.f);
        h[id(x, y)] = v;
      }
    vents.clear();
    if (c.vents == 1) vents.push_back(id((int)vx, 10));
    else if (c.vents == 2) { vents.push_back(id((int)vx - 22, 12)); vents.push_back(id((int)vx + 22, 9)); }
    else for (int i = 0; i < c.vents; i++) vents.push_back(id((int)vx - 30 + i * 12, 12 + (i % 2)));
    for (int v : vents) for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int x = v % GW + dx, y = v / GW + dy; h[id(x, y)] -= 1.2f * std::exp(-(dx * dx + dy * dy) / 3.f); }
    // the houses: around the town centre, on dry ground
    houses.clear();
    for (int tries = 0; tries < 4000 && (int)houses.size() < c.houses; tries++) {
      float a = U::rand(U::TAU), r = std::sqrt(U::rand()) * (c.vents > 2 ? 34 : 22);
      int x = (int)(tx + std::cos(a) * r * 1.5f), y = (int)(ty + std::sin(a) * r * 0.55f);
      if (x < 4 || y < 4 || x >= GW - 4 || y >= GH - 4 || h[id(x, y)] < 1) continue;
      bool ok = true; for (auto& o : houses) if (std::abs(o.x - x) < 5 && std::abs(o.y - y) < 4) ok = false;
      if (ok) houses.push_back({x, y, true, 0});
    }
    buildTerrain();
  }
  float sample(const std::vector<float>& f, float gx, float gy) const {
    gx = U::clamp(gx, 0, GW - 1.001f); gy = U::clamp(gy, 0, GH - 1.001f);
    int x = (int)gx, y = (int)gy; float tx = gx - x, ty = gy - y;
    float a = f[id(x, y)], b = f[id(x + 1, y)], c = f[id(x, y + 1)], d = f[id(x + 1, y + 1)];
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
  }
  void buildTerrain() {
    Gfx::forget(&terrain);
    terrain.img.create(TW, TH, BL_FORMAT_PRGB32); terrain.w = TW; terrain.h = TH;
    BLImageData d; terrain.img.make_mutable(&d);
    for (int py = 0; py < TH; py++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)py * d.stride);
      for (int px = 0; px < TW; px++) {
        float gx = (px + 0.5f) / TW * GW - 0.5f, gy = (py + 0.5f) / TH * GH - 0.5f;
        float v = sample(h, gx, gy);
        float dx = sample(h, gx + 0.6f, gy) - sample(h, gx - 0.6f, gy), dy = sample(h, gx, gy + 0.6f) - sample(h, gx, gy - 0.6f);
        float shade = U::clamp(0.82f - (dx * 0.5f + dy * 0.25f) * 0.55f, 0.45f, 1.2f);
        float r, g, b;
        float grain = (float)U::hash(px * 7 + py * 7919, 3) * 0.08f;
        if (v < 0) { float dep = U::clamp(-v / 20, 0, 1); r = 0.25f - dep * 0.12f; g = 0.5f - dep * 0.2f; b = 0.62f - dep * 0.12f; shade = 1; if (v > -1.5f) { r += 0.25f; g += 0.2f; b += 0.12f; } }
        else {
          float t = U::clamp(v / 70, 0, 1);
          r = U::lerp(0.42f, 0.55f, t); g = U::lerp(0.55f, 0.48f, t); b = U::lerp(0.3f, 0.36f, t);
          if (v < 3) { r = U::lerp(0.78f, r, v / 3); g = U::lerp(0.72f, g, v / 3); b = U::lerp(0.52f, b, v / 3); }
          r += grain - 0.04f; g += grain - 0.04f;
        }
        int ir = (int)U::clamp(r * shade * 255, 0, 255), ig = (int)U::clamp(g * shade * 255, 0, 255), ib = (int)U::clamp(b * shade * 255, 0, 255);
        row[px] = 0xFF000000u | (uint32_t)ir << 16 | (uint32_t)ig << 8 | (uint32_t)ib;
      }
    }
  }
  void start(int lvl) override {
    sc = lvl;
    generate(lvl);
    over.img.create(OW, OH, BL_FORMAT_PRGB32); over.w = OW; over.h = OH;
    simT = 0; prep = 12; earth = SC[lvl].earth; water = 100; erupting = false; fast = false; over_ = false; autoT = 0; puffs.clear();
    A::ambience(0, "", 0);
  }

  /* ---------- the flow ---------- */
  void step(float dt) {
    const Scenario& c = SC[sc];
    if (erupting && simT < c.duration) {
      float q = c.rate * dt / vents.size() * (simT < 6 ? simT / 6 : 1);
      injected += q * vents.size();
      for (int v : vents) { float add = q; float tot = lav[v] + add; tmp[v] = (tmp[v] * lav[v] + 1.0f * add) / std::max(tot, 1e-4f); lav[v] = tot; }
    }
    std::fill(fl.begin(), fl.end(), 0.f);
    std::vector<float> heat(GW * GH, 0.f), out_(GW * GH, 0.f);
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    for (int y = 1; y < GH - 1; y++)
      for (int x = 1; x < GW - 1; x++) {
        int i = id(x, y);
        float Lq = lav[i];
        if (Lq < 1e-3f) continue;
        float mob = c.fluid * U::clamp((tmp[i] - 0.35f) / 0.5f, 0, 1);
        float ex = Lq - c.yield * (1.4f - tmp[i] * 0.5f);
        if (ex <= 0 || mob <= 0) continue;
        float s0 = surf(i), out[4], sum = 0;
        for (int k = 0; k < 4; k++) {
          int j = id(x + DX[k], y + DY[k]);
          float d = s0 - surf(j);
          out[k] = d > 0 ? d : 0; sum += out[k];
        }
        if (sum <= 0) continue;
        // a viscous sheet: the flux grows with the square of the moving thickness and with the slope
        float kf = 2.2f * mob * ex * ex * (float)dt;
        float tot = kf * sum, cap = Lq * 0.22f;
        float scale = tot > cap ? cap / tot : 1;
        for (int k = 0; k < 4; k++) {
          if (out[k] <= 0) continue;
          int j = id(x + DX[k], y + DY[k]);
          float f = kf * out[k] * scale;
          out_[i] += f; fl[j] += f; heat[j] += f * tmp[i];
        }
      }
    for (int i = 0; i < GW * GH; i++) {
      float stay = std::max(0.f, lav[i] - out_[i]), tot = stay + fl[i];
      if (fl[i] > 0) tmp[i] = (tmp[i] * stay + heat[i]) / std::max(tot, 1e-6f);
      lav[i] = tot;
      if (lav[i] <= 1e-4f) { lav[i] = 0; continue; }
      // cooling: thin lava cools fast; sea water much faster
      float cool = 0.0065f / (0.3f + lav[i]);
      if (h[i] + sol[i] < 0) cool += 0.25f;
      tmp[i] -= cool * dt;
      if (tmp[i] < 0.33f) { sol[i] += lav[i]; lav[i] = 0; tmp[i] = 0; }
    }
    // the edges of the map let lava leave
    for (int x = 0; x < GW; x++) lav[id(x, GH - 1)] = 0;
    // houses
    for (auto& ho : houses) {
      if (!ho.alive) continue;
      int i = id(ho.x, ho.y);
      if (lav[i] > 0.15f && tmp[i] > 0.4f) {
        ho.alive = false; ho.burn = 1;
        A::sfx("burn", 0.7f);
        Gfx::burst(ho.x * CS, ho.y * CS, Rgb{255, 140, 60}, 24, 90);
      }
    }
    simT += dt;
  }
  bool finished() const {
    if (!erupting || simT < SC[sc].duration) return false;
    for (int i = 0; i < GW * GH; i++) if (lav[i] > 0.05f && tmp[i] > 0.42f) return false;
    return true;
  }
  int saved() const { int n = 0; for (auto& ho : houses) n += ho.alive; return n; }
  int starsNow() const { float f = (float)saved() / houses.size(); return f >= 0.9f ? 3 : f >= 0.7f ? 2 : f >= 0.4f ? 1 : 0; }
  void end() {
    over_ = true; A::ambience(0, "", 0);
    int st = starsNow();
    finish(st);
    award.clear(); isNew = false;
    if (st > 0) {
      award = SC[sc].award;
      if (Cabinet::has(award)) for (const char* a : {"pahoehoe", "aa", "scoria"}) if (!Cabinet::has(a)) { award = a; break; }
      isNew = !Cabinet::has(award);
      found(award);
      if (!isNew) A::sfx("done");
    } else A::sfx("wrong");
    focus(30);
  }

  /* ---------- play ---------- */
  bool overUI(float mx, float my) const { return my < 64 || (!erupting && my > H - 140 && mx > W - 474); }
  void play(double dt) override {
    int c = clicked();
    if (over_) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); toPicker(); }
      if (c == 32) leave();
      return;
    }
    if (c == 40 && !erupting) { erupting = true; A::sfx("quake"); }
    if (I::pressed.count("Space") || I::pad.pressed.count(2)) { fast = !fast; A::sfx("tap"); }
    float mx = I::mouse.x, my = I::mouse.y;
    float gx = mx / CS, gy = my / CS;
    bool build = ((I::mouse.buttons & 1) || I::pad.values[7] > 0.5f) && !overUI(mx, my);
    bool spray = ((I::mouse.buttons & 4) || (I::mouse.buttons & 2) || I::pad.values[6] > 0.5f) && !overUI(mx, my);
    const Scenario& s = SC[sc];
    if (build && earth > 0) {
      float add = 0;
      for (int dy = -2; dy <= 2; dy++)
        for (int dx = -2; dx <= 2; dx++) {
          int x = (int)gx + dx, y = (int)gy + dy;
          if (x < 1 || y < 1 || x >= GW - 1 || y >= GH - 1) continue;
          float d2 = U::dist2(x + 0.5f, y + 0.5f, gx, gy);
          if (d2 > 2.4f * 2.4f) continue;
          int i = id(x, y);
          if (lav[i] > 0.05f || h[i] + sol[i] < 0) continue;
          float k = (1 - d2 / (2.4f * 2.4f));
          float inc = std::min(s.maxWall - wall[i], 9.f * k * (float)dt);
          if (inc > 0) { wall[i] += inc; add += inc; }
        }
      earth = std::max(0.f, earth - add);
      if (add > 0 && U::chance(0.12f)) A::sfx("dig", 0.35f, (mx / W - 0.5f) * 1.4f);
    }
    if (spray && water > 1) {
      water = std::max(0.f, water - 28 * (float)dt);
      bool hit = false;
      for (int dy = -3; dy <= 3; dy++)
        for (int dx = -3; dx <= 3; dx++) {
          int x = (int)gx + dx, y = (int)gy + dy;
          if (x < 0 || y < 0 || x >= GW || y >= GH) continue;
          float d2 = U::dist2(x + 0.5f, y + 0.5f, gx, gy);
          if (d2 > 9) continue;
          int i = id(x, y);
          if (lav[i] > 0.02f) { tmp[i] -= 0.9f * (1 - d2 / 9) * (float)dt * (s.sea ? 1.4f : 1); hit = true; }
        }
      if (hit) { steamT += (float)dt; if (steamT > 0.06f) { steamT = 0; puffs.push_back({mx + U::rand(-20, 20), my + U::rand(-14, 14), 0}); } if (U::chance(0.05f)) A::sfx("hiss", 0.5f); }
      else if (U::chance(0.04f)) A::sfx("pump", 0.4f);
    }
  }
  void tick(double dt) override {
    if (over_) return;
    water = std::min(100.f, water + SC[sc].waterRefill * (float)dt);
    for (auto& p : puffs) p.t += (float)dt;
    puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& p) { return p.t > 1.4f; }), puffs.end());
    if (!erupting) {
      prep -= (float)dt;
      if (prep <= 0) { erupting = true; A::sfx("quake"); }
    }
    if (Test::autoplay) { autoT += (float)dt; if (autoT > 1 && !erupting) erupting = true; fast = true; }
    int n = fast ? 4 : 1;
    for (int k = 0; k < n; k++) for (int s = 0; s < 3; s++) step((float)dt / 3 * 1.0f);
    float hot = 0; for (int v : vents) hot += lav[v];
    A::ambience(0, "burn", erupting && simT < SC[sc].duration + 10 ? 0.35f : 0);
    if (erupting && simT < SC[sc].duration && U::chance(0.08f)) { int v = vents[U::randi(0, (int)vents.size() - 1)]; Gfx::burst((v % GW + 0.5f) * CS, (v / GW + 0.5f) * CS, Rgb{255, 170, 70}, 6, 70); }
    if (finished() || saved() == 0) end();
    (void)hot;
  }
  float injected = 0;
  std::string info() override { if (lav.empty() || picking) return ""; double v = 0; for (int i = 0; i < GW * GH; i++) v += lav[i] + sol[i]; int nan = 0; float tmax = 0; for (int i = 0; i < GW * GH; i++) { if (!(lav[i] == lav[i]) || !(tmp[i] == tmp[i])) nan++; tmax = std::max(tmax, tmp[i]); } int front = 0; for (int i = 0; i < GW * GH; i++) if (lav[i] > 0.1f || sol[i] > 0.1f) front = std::max(front, i / GW); return "nan " + std::to_string(nan) + " tmax " + num(tmax, 2) + " front " + std::to_string(front) + " vol " + num(v, 1) + " inj " + num(injected, 1) + " t " + num(simT, 1) + " saved " + std::to_string(saved()) + "/" + std::to_string(houses.size()) + " earth " + num(earth); }

  /* ---------- drawing ---------- */
  void buildOverlay() {
    BLImageData d; over.img.make_mutable(&d);
    bx0 = OW; by0 = OH; bx1 = -1; by1 = -1;
    for (int py = 0; py < OH; py++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)py * d.stride);
      for (int px = 0; px < OW; px++) {
        float gx = (px + 0.5f) / OW * GW - 0.5f, gy = (py + 0.5f) / OH * GH - 0.5f;
        float L = sample(lav, gx, gy), S = sample(sol, gx, gy), B = sample(wall, gx, gy);
        float r = 0, g = 0, b = 0, a = 0;
        auto shadeOf = [&](const std::vector<float>& f) { float dx = sample(f, gx + 0.7f, gy) - sample(f, gx - 0.7f, gy), dy = sample(f, gx, gy + 0.7f) - sample(f, gx, gy - 0.7f); return U::clamp(0.85f - (dx * 0.6f + dy * 0.3f) * 0.6f, 0.4f, 1.3f); };
        if (B > 0.15f) {
          float k = shadeOf(wall);
          float al = U::clamp((B - 0.15f) * 2, 0, 1);
          r = 0.55f * k; g = 0.42f * k; b = 0.28f * k; a = al;
        }
        if (S > 0.08f) {
          float k = shadeOf(sol);
          float tex = 0.85f + 0.3f * (float)U::hash(px + py * 977, 5);
          float al = U::clamp((S - 0.08f) * 4, 0, 1);
          float sr = 0.17f * k * tex, sg = 0.16f * k * tex, sb = 0.17f * k * tex;
          r = U::lerp(r, sr, al); g = U::lerp(g, sg, al); b = U::lerp(b, sb, al); a = std::max(a, al);
        }
        if (L > 0.03f) {
          float T = sample(tmp, gx, gy);
          float hot = U::clamp((T - 0.35f) / 0.65f, 0, 1);
          // a dark skin of crust plates over the glowing core; more of it where the lava is cooler
          float thr = 0.3f + 0.6f * U::clamp((0.97f - T) / 0.4f, 0, 1);
          float n = vn(px / 3.2f + simT * 0.05f, py / 3.2f, 77) * 0.8f + vn(px / 1.6f, py / 1.6f, 78) * 0.2f;
          float lr = U::lerp(0.75f, 1.0f, hot), lg = U::lerp(0.18f, 0.66f, hot * hot), lb = U::lerp(0.04f, 0.2f, hot * hot * hot);
          if (n < thr) { float k = U::clamp((thr - n) * 8, 0, 1); lr = U::lerp(lr, 0.2f + 0.12f * hot, k); lg = U::lerp(lg, 0.1f + 0.03f * hot, k); lb = U::lerp(lb, 0.09f, k); }
          float al = U::clamp((L - 0.03f) * 6, 0, 1);
          r = U::lerp(r, lr, al); g = U::lerp(g, lg, al); b = U::lerp(b, lb, al); a = std::max(a, al);
        }
        int ia = (int)(a * 255);
        if (ia > 0) { bx0 = std::min(bx0, px); bx1 = std::max(bx1, px); by0 = std::min(by0, py); by1 = std::max(by1, py); }
        row[px] = (uint32_t)ia << 24 | (uint32_t)(int)(U::clamp(r, 0, 1) * ia) << 16 | (uint32_t)(int)(U::clamp(g, 0, 1) * ia) << 8 | (uint32_t)(int)(U::clamp(b, 0, 1) * ia);
      }
    }
  }
  void bar(Canvas& ctx, float x, float y, float w, float v, const char* label, const char* col) {
    plain(ctx, label, x, y, 14, "#f4ecdc", Align::Left, 800, w + 16);
    ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(x, y + 12, w, 12, 6); ctx.fill();
    ctx.fillStyle(col); ctx.beginPath(); ctx.roundRect(x, y + 12, std::max(6.f, w * U::clamp(v, 0, 1)), 12, 6); ctx.fill();
  }
  void scene(Canvas& ctx) override {
    if (picking) { Gfx::scenery(ctx, "lava", 0.1f, t, true); return; }
    Gfx::picture(ctx, terrain, W / 2, H / 2, W, H);   // static: drawn from a copy at the screen's size
    if (++overlayTick % 2 == 0 || simT == 0) buildOverlay();   // 30 Hz is enough for lava
    if (bx1 >= bx0) {
      // only the part that holds lava, walls or rock
      int x0 = std::max(0, bx0 - 2), y0 = std::max(0, by0 - 2), x1 = std::min(OW, bx1 + 3), y1 = std::min(OH, by1 + 3);
      float k = W / OW;
      ctx.drawImage(over, x0, y0, x1 - x0, y1 - y0, x0 * k, y0 * k, (x1 - x0) * k, (y1 - y0) * k);
    }
    // glow over hot lava (coarse)
    for (int y = 4; y < GH; y += 8)
      for (int x = 4; x < GW; x += 8) {
        int i = id(x, y);
        if (lav[i] > 0.3f && tmp[i] > 0.7f) Gfx::glow(ctx, (x + 0.5f) * CS, (y + 0.5f) * CS, 46, Rgb{255, 120, 40}, 0.14f * (tmp[i] - 0.6f) * 2.5f);
      }
    // vents
    for (int v : vents) {
      float x = (v % GW + 0.5f) * CS, y = (v / GW + 0.5f) * CS;
      float pulse = 0.6f + 0.4f * std::sin(t * 5 + v);
      Gfx::glow(ctx, x, y, erupting ? 40 : 18, Rgb{255, 150, 60}, erupting ? 0.6f * pulse : 0.25f * pulse);
      ctx.fillStyle(erupting ? "#ffd27a" : "#6a3a2a"); ctx.beginPath(); ctx.arc(x, y, erupting ? 5 : 4, 0, U::TAU); ctx.fill();
    }
    // houses
    for (auto& ho : houses) {
      float x = (ho.x + 0.5f) * CS, y = (ho.y + 0.5f) * CS;
      ctx.fillStyle("rgba(0,0,0,0.3)"); ctx.fillRect(x - 8, y - 4, 18, 12);
      if (ho.alive) {
        ctx.fillStyle("#f2ead8"); ctx.fillRect(x - 9, y - 7, 18, 13);
        ctx.fillStyle("#b5473a"); ctx.beginPath(); ctx.moveTo(x - 11, y - 1); ctx.lineTo(x, y - 12); ctx.lineTo(x + 11, y - 1); ctx.closePath(); ctx.fill();
        ctx.fillStyle("#5a3b2a"); ctx.fillRect(x - 2, y + 1, 4, 5);
      } else {
        ctx.fillStyle("#2a2422"); ctx.fillRect(x - 9, y - 6, 18, 12);
        Gfx::glow(ctx, x, y, 16, Rgb{255, 110, 40}, 0.35f * (0.6f + 0.4f * std::sin(t * 7 + ho.x)));
      }
    }
    // water and steam
    bool spraying = ((I::mouse.buttons & 2) || (I::mouse.buttons & 4) || I::pad.values[6] > 0.5f) && water > 1 && !over_;
    if (spraying) for (int k = 0; k < 14; k++) { float a = U::rand(U::TAU), r = U::rand(30); ctx.fillStyle("rgba(150,200,255,0.7)"); ctx.beginPath(); ctx.arc(I::mouse.x + std::cos(a) * r, I::mouse.y + std::sin(a) * r, 2, 0, U::TAU); ctx.fill(); }
    for (auto& p : puffs) { float k = p.t / 1.4f; ctx.fillStyle(rgba(240, 240, 240, 0.45f * (1 - k))); ctx.beginPath(); ctx.arc(p.x, p.y - k * 40, 8 + k * 22, 0, U::TAU); ctx.fill(); }
    // the brush
    if (!over_ && !overUI(I::mouse.x, I::mouse.y)) { ctx.strokeStyle(spraying ? "rgba(150,210,255,0.9)" : "rgba(255,240,200,0.8)"); ctx.lineWidth(2); ctx.beginPath(); ctx.arc(I::mouse.x, I::mouse.y, spraying ? 3 * CS : 2.4f * CS, 0, U::TAU); ctx.stroke(); }
    // the top bar
    ctx.fillStyle("rgba(16,12,10,0.72)"); ctx.fillRect(0, 0, W, 60);
    plain(ctx, levelName(level), 20, 22, 20, "#fff2dc", Align::Left, 800, 290);
    plain(ctx, L("houses ", "Häuser ") + std::to_string(saved()) + " / " + std::to_string(houses.size()), 20, 46, 15, "#ffd6a0", Align::Left, 800);
    bar(ctx, 330, 12, 220, earth / SC[sc].earth, L("earth for walls  (left button)", "Erde für Wälle  (linke Taste)"), "#b08850");
    bar(ctx, 580, 12, 220, water / 100, L("water  (right button)", "Wasser  (rechte Taste)"), "#6fb0ff");
    float prog = erupting ? std::min(1.f, simT / SC[sc].duration) : 0;
    bar(ctx, 830, 12, 220, prog, erupting ? (simT < SC[sc].duration ? L("eruption", "Ausbruch") : L("eruption over – cooling", "Ausbruch vorbei – kühlt ab")) : L("calm before the eruption", "Ruhe vor dem Ausbruch"), "#ff8a4a");
    plain(ctx, fast ? L("SPACE: fast", "LEERTASTE: schnell") : L("SPACE: speed up", "LEERTASTE: schneller"), W - 20, 30, 14, fast ? "#ffd27a" : "#d8cdb8", Align::Right, 800);
    if (!erupting) {
      float px = W - 470, py = H - 136;
      panel(ctx, px, py, 450, 116, 0.86f);
      wrap(ctx, L("The ground is shaking. Build walls now – the eruption starts in ", "Der Boden bebt. Baue jetzt Wälle – der Ausbruch beginnt in ") + std::to_string((int)std::ceil(prep)) + " s.",
           px + 18, py + 22, 414, 19, 15, "#fff2dc", Align::Left, 700);
      button(ctx, 40, px + 95, py + 60, 260, 44, L("START NOW", "JETZT STARTEN"), PRIMARY, true, 18);
    }
    if (over_) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.55f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 190, 70, 900, 580, 0.92f);
      int st = starsNow();
      title(ctx, st >= 2 ? L("The town is safe", "Der Ort ist gerettet") : st == 1 ? L("Part of the town is saved", "Ein Teil des Ortes ist gerettet") : L("The lava took the town", "Die Lava hat den Ort genommen"), W / 2, 120, 38,
            st >= 2 ? "#c8f0a8" : st == 1 ? "#ffe0a0" : "#ffb8a0");
      text(ctx, std::to_string(saved()) + L(" of ", " von ") + std::to_string(houses.size()) + L(" houses saved", " Häusern gerettet"), W / 2, 164, 20, "#fff2dc", Align::Center, 800);
      stars(ctx, W / 2, 200, 16, st);
      if (!award.empty()) specCard(ctx, *spec(award), 230, 236, 820, 320, isNew);
      else wrap(ctx, L("Walls never stop an eruption – they steer it. Build early, at an angle, and lead the lava into a valley that is empty.",
                       "Wälle halten keinen Ausbruch auf – sie lenken ihn. Baue früh, schräg zum Strom, und führe die Lava in ein leeres Tal."), 260, 300, 760, 26, 18, "#f2efe6", Align::Left, 600);
      button(ctx, 30, 250, 580, 250, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
      button(ctx, 31, 515, 580, 250, 50, L("OTHER ERUPTION", "ANDERER AUSBRUCH"), NORMAL, true, 19);
      button(ctx, 32, 780, 580, 250, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
    }
  }
};

void initLava() { registerState("game3", new LavaBarrier()); }
}  // namespace GEO
