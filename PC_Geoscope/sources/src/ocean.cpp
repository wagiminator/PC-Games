// GEOSCOPE: Ocean Survey – map the sea floor with a multibeam echo sounder and take samples
// The sea floor is hidden until the ship's swath passes over it. The swath is about 3.5 times as wide as the water
// is deep. Features (seamount, canyon, gas seep, ridge with black smokers, pillow lava, nodule field) count as found
// when enough of them is mapped; then the ship stops over them and lowers a dredge, grab or corer.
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
const int GW = 256, GH = 130;      // km
const float CPX = 5, TOP = 70;     // pixels per km, map top
enum Feat { SEAMOUNT = 0, CANYON, SEEP, RIDGE, SMOKERS, PILLOWS, NODULES, PLAIN, FEATS };
const char* FEAT_EN[FEATS] = {"Seamount", "Submarine canyon", "Gas seep", "Ridge axis", "Black smokers", "Pillow lava field", "Nodule field", "Abyssal plain"};
const char* FEAT_DE[FEATS] = {"Seeberg", "Untermeerischer Canyon", "Gasaustritt", "Rückenachse", "Schwarze Raucher", "Kissenlava-Feld", "Manganknollen-Feld", "Tiefseeebene"};
enum Tool { DREDGE = 0, GRAB, CORER, TOOLS };
const char* TOOL_EN[TOOLS] = {"DREDGE", "GRAB", "CORER"};
const char* TOOL_DE[TOOLS] = {"DREDGE", "GREIFER", "LOT"};
struct Goal { int feat; int tool; const char* spec; bool done; };   // tool < 0: only map / find it
float vn(float x, float y, int seed) {
  float fx = std::floor(x), fy = std::floor(y); int ix = (int)fx, iy = (int)fy;
  float tx = x - fx, ty = y - fy; tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty);
  auto h = [&](int a, int b) { return (float)U::hash(a * 7919 + b * 104729, seed); };
  float a = h(ix, iy), b = h(ix + 1, iy), c = h(ix, iy + 1), d = h(ix + 1, iy + 1);
  return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
}
Rgb depthColour(float d) {
  // red – yellow – green – cyan – blue – violet, as on bathymetric charts
  static const float D[7] = {0, 800, 1600, 2400, 3200, 4200, 5500};
  static const Rgb C[7] = {{214, 80, 50}, {236, 176, 60}, {170, 206, 80}, {70, 190, 150}, {60, 150, 210}, {60, 80, 190}, {90, 50, 140}};
  for (int i = 0; i < 6; i++) if (d < D[i + 1]) { float t = (d - D[i]) / (D[i + 1] - D[i]); return {(int)U::lerp(C[i].r, C[i + 1].r, t), (int)U::lerp(C[i].g, C[i + 1].g, t), (int)U::lerp(C[i].b, C[i + 1].b, t)}; }
  return C[6];
}
}  // namespace

struct OceanSurvey : GameState {
  std::vector<float> depth;
  std::vector<uint8_t> mapped;
  std::vector<int8_t> feat;        // the feature of each km², -1 none
  std::vector<int> featCells, featMapped;
  std::vector<bool> featKnown;
  std::vector<std::pair<float, float>> smokers, seeps;
  std::vector<Goal> goals;
  Img map;
  float sx = 20, sy = 20, hd = 0, speed = 0, tx = -1, ty = -1;   // ship (km), heading, knots, target
  float hours = 0, budget = 96;
  int sampling = -1; float sampT = 0, sampDur = 0;
  bool over = false, fast = false;
  std::vector<std::pair<float, std::string>> log;
  float autoT = 0; int autoLeg = 0;
  std::string lastFind; bool lastNew = false; float showFind = 0;

  OceanSurvey() : GameState(OCEANG, 3) {}
  std::string levelName(int i) override {
    static const char* EN[3] = {"Continental margin", "Mid-ocean ridge", "Grand expedition"};
    static const char* DE[3] = {"Kontinentalrand", "Mittelozeanischer Rücken", "Große Expedition"};
    return L(EN[i], DE[i]);
  }
  std::string levelNote(int i) override {
    static const char* EN[3] = {"seamount, canyon and a gas seep · 4 days", "smokers, pillow lava, nodules · 4 days", "everything at once · 6 days"};
    static const char* DE[3] = {"Seeberg, Canyon und ein Gasaustritt · 4 Tage", "Raucher, Kissenlava, Knollen · 4 Tage", "alles auf einmal · 6 Tage"};
    return L(EN[i], DE[i]);
  }
  int id(int x, int y) const { return y * GW + x; }

  /* ---------- the hidden sea floor ---------- */
  void generate(int lvl) {
    int seed = U::randi(1, 99999);
    depth.assign(GW * GH, 4000); mapped.assign(GW * GH, 0); feat.assign(GW * GH, -1);
    smokers.clear(); seeps.clear();
    bool margin = lvl == 0, ridge = lvl >= 1;
    float rx0 = GW * U::rand(0.45f, 0.6f), roff = U::rand(18, 30), ry = GH * U::rand(0.4f, 0.6f);   // ridge axis with a transform offset
    auto ridgeX = [&](float y) { return y < ry ? rx0 : rx0 + roff; };
    float smx = margin ? GW * U::rand(0.55f, 0.75f) : (rx0 < GW / 2 ? GW * 0.8f : GW * 0.2f), smy = GH * U::rand(0.3f, 0.7f);
    float cx0 = GW * U::rand(0.2f, 0.35f);   // canyon head
    float nx = ridge ? (rx0 < GW / 2 ? GW * 0.82f : GW * 0.18f) : 0, ny = ridge ? (smy < GH / 2 ? GH * 0.75f : GH * 0.25f) : 0;
    for (int y = 0; y < GH; y++)
      for (int x = 0; x < GW; x++) {
        float d;
        float n = (vn(x / 12.f, y / 12.f, seed) - 0.5f) * 220 + (vn(x / 4.f, y / 4.f, seed + 1) - 0.5f) * 60;
        if (margin) {
          // shelf in the north, slope, rise, abyssal plain in the south
          float t = U::clamp((y - 22 + 6 * std::sin(x / 30.f)) / 70.f, 0, 1);
          d = 150 + 4300 * t * t * (3 - 2 * t) + n * (0.3f + t);
          // the canyon cuts the slope
          float cxl = cx0 + 0.35f * y + 8 * std::sin(y / 9.f);
          float k = std::exp(-std::pow((x - cxl) / 3.2f, 2.f)) * U::clamp((y - 12) / 10.f, 0, 1) * U::clamp((95 - y) / 15.f, 0, 1);
          d += 700 * k;
          if (k > 0.35f) feat[id(x, y)] = CANYON;
        } else {
          float dx = std::fabs(x - ridgeX((float)y));
          d = 2500 + 330 * std::sqrt(dx) + n;
          d += 220 * std::exp(-std::pow(dx / 2.2f, 2.f));   // the axial valley
          if (dx < 3) feat[id(x, y)] = RIDGE;
          else if (dx < 16 && vn(x / 7.f, y / 7.f, seed + 5) > 0.55f) feat[id(x, y)] = PILLOWS;
        }
        // a seamount
        float r2 = U::dist2((float)x, (float)y, smx, smy);
        float sm = std::exp(-r2 / (2 * 9.f * 9.f));
        d -= (margin ? 3200 : 2400) * sm;
        if (sm > 0.3f) feat[id(x, y)] = SEAMOUNT;
        if (ridge && U::dist2((float)x, (float)y, nx, ny) < 22 * 22 && feat[id(x, y)] < 0) { feat[id(x, y)] = NODULES; d += 300; }
        if (d > 4600 && feat[id(x, y)] < 0) feat[id(x, y)] = PLAIN;
        depth[id(x, y)] = std::max(60.f, d);
      }
    if (ridge) for (int i = 0; i < 3; i++) { float yy = ry + (i - 1) * U::rand(14, 22) + (i == 1 ? -9 : 0); yy = U::clamp(yy, 6, GH - 6); float xx = ridgeX(yy) + U::rand(-1, 1); smokers.push_back({xx, yy}); }
    for (auto& s : smokers) for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) feat[id((int)s.first + dx, (int)s.second + dy)] = SMOKERS;
    // a gas seep on the slope (margin) or on the flank of the seamount
    if (lvl != 1) {
      float sx2 = margin ? cx0 + 35 + U::rand(0, 30) : smx + 12, sy2 = margin ? 48 + U::rand(0, 12) : smy + 6;
      seeps.push_back({sx2, sy2});
      for (int dy = -3; dy <= 3; dy++) for (int dx = -3; dx <= 3; dx++) feat[id((int)sx2 + dx, (int)sy2 + dy)] = SEEP;
    }
    if (lvl == 2) {   // the grand expedition also has a nodule field and a margin-like seep was added above
      for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (U::dist2((float)x, (float)y, nx, ny) < 20 * 20 && feat[id(x, y)] == PLAIN) feat[id(x, y)] = NODULES;
    }
    featCells.assign(FEATS, 0); featMapped.assign(FEATS, 0); featKnown.assign(FEATS, false);
    for (int i = 0; i < GW * GH; i++) if (feat[i] >= 0) featCells[feat[i]]++;
    goals.clear();
    if (lvl == 0) goals = {{SEAMOUNT, -1, "", false}, {CANYON, -1, "", false}, {SEEP, GRAB, "hydrate", false}, {PLAIN, CORER, "ooze", false}};
    else if (lvl == 1) goals = {{RIDGE, -1, "", false}, {SMOKERS, DREDGE, "chimney", false}, {PILLOWS, DREDGE, "pillow", false}, {NODULES, GRAB, "nodule", false}};
    else goals = {{SEAMOUNT, -1, "", false}, {SMOKERS, DREDGE, "chimney", false}, {PILLOWS, DREDGE, "pillow", false}, {NODULES, GRAB, "nodule", false}, {SEEP, GRAB, "hydrate", false}, {PLAIN, CORER, "ooze", false}};
    // the map picture: dark until mapped
    map.img.create(GW, GH, BL_FORMAT_PRGB32); map.w = GW; map.h = GH;
    BLImageData d; map.img.make_mutable(&d);
    for (int y = 0; y < GH; y++) { uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride); for (int x = 0; x < GW; x++) row[x] = 0xFF0C1A2Au; }
  }
  void paint(int x, int y) {
    BLImageData d; map.img.make_mutable(&d);
    float v = depth[id(x, y)];
    float gx = depth[id(std::min(GW - 1, x + 1), y)] - depth[id(std::max(0, x - 1), y)], gy = depth[id(x, std::min(GH - 1, y + 1))] - depth[id(x, std::max(0, y - 1))];
    float shade = U::clamp(1 + (gx * 0.6f + gy * 0.4f) / 900, 0.55f, 1.3f);
    Rgb c = depthColour(v);
    int f = feat[id(x, y)];
    float k = shade;
    if (f == NODULES) k *= 0.85f + 0.3f * (float)U::hash(x * 31 + y * 7, 3);   // rough backscatter
    uint32_t px = 0xFF000000u | (uint32_t)U::clamp(c.r * k, 0, 255) << 16 | (uint32_t)U::clamp(c.g * k, 0, 255) << 8 | (uint32_t)U::clamp(c.b * k, 0, 255);
    ((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride))[x] = px;
  }
  void start(int lvl) override {
    generate(lvl);
    sx = 12; sy = GH / 2.f; hd = 0; speed = 0; tx = ty = -1; hours = 0; budget = lvl == 2 ? 144 : 96;
    sampling = -1; over = false; fast = false; log.clear(); autoT = 0; autoLeg = 0; showFind = 0;
    log.push_back({0, L("The ship leaves port. Click the map to set a course.", "Das Schiff verlässt den Hafen. Klicke auf die Karte, um Kurs zu setzen.")});
    A::ambience(0, "", 0);
  }

  /* ---------- mapping and sampling ---------- */
  float depthAt(float x, float y) const { int ix = (int)U::clamp(x, 0, GW - 1), iy = (int)U::clamp(y, 0, GH - 1); return depth[id(ix, iy)]; }
  void sweep() {
    float half = depthAt(sx, sy) * 3.5f / 1000 / 2;   // km to each side
    float px = -std::sin(hd), py = std::cos(hd);
    for (float s = -half; s <= half; s += 0.25f) {
      int x = (int)std::floor(sx + px * s), y = (int)std::floor(sy + py * s);
      if (x < 0 || y < 0 || x >= GW || y >= GH || mapped[id(x, y)]) continue;
      mapped[id(x, y)] = 1; paint(x, y);
      int f = feat[id(x, y)];
      if (f >= 0) {
        featMapped[f]++;
        float need = f == SMOKERS || f == SEEP ? 0.35f : 0.4f;
        if (!featKnown[f] && featMapped[f] >= featCells[f] * need) {
          featKnown[f] = true;
          std::string msg = f == SEEP ? L("Gas flares rise from the sea floor – a seep!", "Gasfahnen steigen vom Meeresboden auf – ein Gasaustritt!")
                           : f == SMOKERS ? L("Hot water plumes over the ridge – black smokers!", "Heiße Wasserfahnen über dem Rücken – Schwarze Raucher!")
                           : std::string(L("Mapped: ", "Kartiert: ")) + L(FEAT_EN[f], FEAT_DE[f]);
          log.push_back({hours, msg}); A::sfx("ping");
          for (auto& g : goals) if (g.feat == f && g.tool < 0 && !g.done) { g.done = true; A::sfx("right"); }
        }
      }
    }
  }
  void lower(int tool) {
    if (sampling >= 0 || speed > 0.5f) return;
    if (!mapped[id((int)sx, (int)sy)]) { log.push_back({hours, L("Map the sea floor here first – the winch needs to know the depth.", "Kartiere hier zuerst den Meeresboden – die Winde muss die Tiefe kennen.")}); A::sfx("bump"); return; }
    sampling = tool; sampT = 0; sampDur = 1 + depthAt(sx, sy) / 1500;   // hours: down and up again
    tx = ty = -1; speed = 0;
    A::sfx("winch");
  }
  void sampleDone() {
    int f = feat[id((int)sx, (int)sy)];
    // a sample counts within 2 km of the feature
    if (f < 0) for (int dy = -2; dy <= 2 && f < 0; dy++) for (int dx = -2; dx <= 2 && f < 0; dx++) { int x = (int)sx + dx, y = (int)sy + dy; if (x >= 0 && y >= 0 && x < GW && y < GH && feat[id(x, y)] >= 0) f = feat[id(x, y)]; }
    Goal* hit = nullptr;
    for (auto& g : goals) if (!g.done && g.tool == sampling && (g.feat == f || (g.feat == PLAIN && depthAt(sx, sy) > 4400 && (f < 0 || f == PLAIN)))) hit = &g;
    static const char* EMPTY_EN[TOOLS] = {"The dredge comes up with a few pebbles and mud.", "The grab brings up soft mud – nothing special.", "The core is plain mud, but nothing we asked for."};
    static const char* EMPTY_DE[TOOLS] = {"Die Dredge bringt ein paar Steine und Schlamm.", "Der Greifer bringt weichen Schlamm – nichts Besonderes.", "Der Kern ist einfacher Schlamm, aber nicht das Gesuchte."};
    if (hit) {
      hit->done = true;
      lastFind = hit->spec; lastNew = !Cabinet::has(lastFind); showFind = 5;
      found(lastFind);
      if (!lastNew) A::sfx("right");
      log.push_back({hours, std::string(L("On deck: ", "An Deck: ")) + nameOf(*spec(lastFind)) + "!"});
    } else { log.push_back({hours, L(EMPTY_EN[sampling], EMPTY_DE[sampling])}); A::sfx("wrong", 0.6f); }
    sampling = -1;
  }
  int doneCount() const { int n = 0; for (auto& g : goals) n += g.done; return n; }
  void end() {
    over = true; A::ambience(0, "", 0);
    float f = (float)doneCount() / goals.size();
    finish(f >= 0.99f ? 3 : f >= 0.6f ? 2 : f >= 0.3f ? 1 : 0);
    A::sfx(f >= 0.6f ? "done" : "horn"); focus(30);
  }

  /* ---------- play ---------- */
  void play(double dt) override {
    int c = clicked();
    if (over) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); toPicker(); }
      if (c == 32) leave();
      return;
    }
    float mx = I::mouse.x, my = I::mouse.y;
    bool onMap = my > TOP && my < TOP + GH * CPX && !(mx > W - 330 && my > H - 230);
    if (I::mouse.clicked && onMap && c < 0 && sampling < 0) { tx = mx / CPX; ty = (my - TOP) / CPX; A::sfx("tap"); }
    if (c == 50) { tx = ty = -1; A::sfx("tap"); }
    if (c >= 40 && c < 40 + TOOLS) lower(c - 40);
    if (c == 51) end();
    if (I::pressed.count("Space") || I::pad.pressed.count(2)) { fast = !fast; A::sfx("tap"); }
    if (sampling < 0) {
      float turn = 0;
      if (I::keyHeld({"KeyA"}) || I::pad.axes[0] < -0.5f) turn = -1;
      if (I::keyHeld({"KeyD"}) || I::pad.axes[0] > 0.5f) turn = 1;
      if (turn != 0) { tx = ty = -1; hd += turn * 1.2f * (float)dt; }
      if (I::keyHeld({"KeyW"})) { tx = ty = -1; speed = std::min(12.f, speed + 8 * (float)dt); }
      if (I::keyHeld({"KeyS"})) { tx = ty = -1; speed = std::max(0.f, speed - 10 * (float)dt); }
    }
  }
  void tick(double dt) override {
    if (over) return;
    float k = fast ? 4.f : 1.f;
    float h = (float)dt * k / 2;   // sim hours: 2 seconds per hour
    showFind = std::max(0.f, showFind - (float)dt);
    if (Test::autoplay) autopilot((float)dt);
    if (sampling >= 0) {
      sampT += h;
      if (sampT >= sampDur) sampleDone();
    } else if (tx >= 0) {
      float want = std::atan2(ty - sy, tx - sx);
      float d = U::angDiff(want, hd);
      hd += U::clamp(d, -1.5f * h * 4, 1.5f * h * 4);
      float dist = std::sqrt(U::dist2(sx, sy, tx, ty));
      float target = dist < 2 ? 0 : std::fabs(d) > 1.2f ? 4 : 12;
      speed += U::clamp(target - speed, -12 * h * 4, 6 * h * 4);
      if (dist < 0.6f) { tx = ty = -1; speed = 0; }
    }
    float km = speed * 1.852f * h;
    sx = U::clamp(sx + std::cos(hd) * km, 1, GW - 2); sy = U::clamp(sy + std::sin(hd) * km, 1, GH - 2);
    sweep();
    hours += h;
    A::ambience(0, speed > 1 ? "winch" : "", 0.0f);
    if (hours >= budget || doneCount() == (int)goals.size()) end();
  }
  // test runs: survey lines, then sample what is known
  void autopilot(float dt) {
    autoT += dt;
    if (sampling >= 0) return;
    for (auto& g : goals) if (!g.done && g.tool >= 0 && featKnown[g.feat]) {
      // go to a mapped cell of the feature and sample
      for (int i = 0; i < GW * GH; i++) if (feat[i] == g.feat && mapped[i]) {
        float x = i % GW + 0.5f, y = i / GW + 0.5f;
        if (U::dist2(x, y, sx, sy) < 1.5f) { speed = 0; lower(g.tool); return; }
        if (tx < 0) { tx = x; ty = y; }
        return;
      }
    }
    if (tx < 0) { float lines[] = {20, 60, 100, 40, 80, 115}; int l = autoLeg++ % 6; tx = (autoLeg % 2) ? GW - 8 : 8; ty = lines[l]; }
  }
  std::string info() override { return "hours " + num(hours, 0) + " goals " + std::to_string(doneCount()) + "/" + std::to_string(goals.size()); }

  /* ---------- drawing ---------- */
  void scene(Canvas& ctx) override {
    if (picking) { Gfx::scenery(ctx, "ship", 0.1f, t, true); return; }
    ctx.fillStyle("#081420"); ctx.fillRect(0, 0, W, H);
    bool smooth = true; (void)smooth;
    ctx.drawImage(map, 0, 0, GW, GH, 0, TOP, GW * CPX, GH * CPX);
    // faint grid over the unknown
    ctx.strokeStyle("rgba(120,180,220,0.07)"); ctx.lineWidth(1);
    for (int x = 0; x <= GW; x += 16) { ctx.beginPath(); ctx.moveTo(x * CPX, TOP); ctx.lineTo(x * CPX, TOP + GH * CPX); ctx.stroke(); }
    for (int y = 0; y <= GH; y += 16) { ctx.beginPath(); ctx.moveTo(0, TOP + y * CPX); ctx.lineTo(W, TOP + y * CPX); ctx.stroke(); }
    // found features: flares, plumes
    for (auto& s : seeps) if (featKnown[SEEP]) for (int i = 0; i < 6; i++) { float ph = std::fmod(t * 0.6f + i * 0.17f, 1.f); ctx.fillStyle(rgba(230, 245, 255, 0.8f * (1 - ph))); ctx.beginPath(); ctx.arc(s.first * CPX + std::sin(i * 2.1f + t) * 4, TOP + s.second * CPX - ph * 26, 2.5f, 0, U::TAU); ctx.fill(); }
    for (auto& s : smokers) if (featKnown[SMOKERS]) { Gfx::glow(ctx, s.first * CPX, TOP + s.second * CPX, 14, Rgb{40, 40, 40}, 0.6f); ctx.fillStyle("#1a1a1a"); ctx.fillRect(s.first * CPX - 2, TOP + s.second * CPX - 6, 4, 8); }
    // the course
    if (tx >= 0) { ctx.strokeStyle("rgba(255,240,200,0.6)"); ctx.lineWidth(1.5f); ctx.beginPath(); ctx.moveTo(sx * CPX, TOP + sy * CPX); ctx.lineTo(tx * CPX, TOP + ty * CPX); ctx.stroke(); ctx.beginPath(); ctx.arc(tx * CPX, TOP + ty * CPX, 6, 0, U::TAU); ctx.stroke(); }
    // the swath and the ship
    float half = depthAt(sx, sy) * 3.5f / 1000 / 2;
    float px = -std::sin(hd), py = std::cos(hd), X = sx * CPX, Y = TOP + sy * CPX;
    ctx.strokeStyle("rgba(140,230,255,0.55)"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(X - px * half * CPX, Y - py * half * CPX); ctx.lineTo(X + px * half * CPX, Y + py * half * CPX); ctx.stroke();
    ctx.save(); ctx.translate(X, Y); ctx.rotate(hd);
    ctx.fillStyle("#f4f0e6"); ctx.beginPath(); ctx.moveTo(14, 0); ctx.lineTo(4, -6); ctx.lineTo(-12, -6); ctx.lineTo(-12, 6); ctx.lineTo(4, 6); ctx.closePath(); ctx.fill();
    ctx.fillStyle("#2a5a8a"); ctx.fillRect(-8, -4, 8, 8);
    ctx.restore();
    if (sampling >= 0) {
      float p = sampT / sampDur;
      float dep = (p < 0.5f ? p * 2 : (1 - p) * 2);
      ctx.strokeStyle("rgba(255,255,255,0.8)"); ctx.lineWidth(1.5f); ctx.beginPath(); ctx.moveTo(X, Y); ctx.lineTo(X, Y + 6 + dep * 40); ctx.stroke();
      ctx.fillStyle("#ffd27a"); ctx.beginPath(); ctx.arc(X, Y + 6 + dep * 40, 4, 0, U::TAU); ctx.fill();
    }
    // the top bar
    ctx.fillStyle("rgba(8,16,24,0.92)"); ctx.fillRect(0, 0, W, TOP);
    plain(ctx, levelName(level), 20, 24, 20, "#e8f4ff", Align::Left, 800);
    int day = (int)(hours / 24) + 1;
    plain(ctx, L("day ", "Tag ") + std::to_string(std::min(day, (int)(budget / 24))) + L(" of ", " von ") + std::to_string((int)(budget / 24)) + "  ·  " + num(budget - hours, 0) + L(" h left", " h übrig"), 20, 50, 15, "#9fd0ff", Align::Left, 800);
    // the goals as chips; samples shrink to their picture when the row would be too long
    auto chipLabel = [&](const Goal& g) { return g.tool < 0 ? std::string(L(FEAT_EN[g.feat], FEAT_DE[g.feat])) : std::string(nameOf(*spec(g.spec))); };
    ctx.font(800, 13.5f, Family::Sans);
    float total = 0; for (auto& g : goals) total += (float)ctx.measureText(chipLabel(g)) + 42;
    bool compact = total > W - 340;
    float gx = 330;
    for (auto& g : goals) {
      std::string lbl = chipLabel(g);
      bool icon = compact && g.tool >= 0;
      ctx.font(800, 13.5f, Family::Sans);
      float w = icon ? 36 : (float)ctx.measureText(lbl) + 34;
      ctx.fillStyle(g.done ? "rgba(70,140,80,0.8)" : "rgba(255,255,255,0.08)"); ctx.beginPath(); ctx.roundRect(gx, 18, w, 34, 17); ctx.fill();
      if (g.tool >= 0) Gfx::picture(ctx, Gfx::specimen(g.spec), gx + (icon ? 18 : 16), 35, 24, 24, g.done ? 1 : 0.6f);
      else { ctx.strokeStyle(g.done ? "#b8f0a0" : "#7fa8c8"); ctx.lineWidth(2); ctx.beginPath(); ctx.arc(gx + 16, 35, 6, 0, U::TAU); ctx.stroke(); ctx.beginPath(); ctx.moveTo(gx + 10, 35); ctx.lineTo(gx + 22, 35); ctx.stroke(); }
      if (!icon) plain(ctx, lbl, gx + 30, 35, 13.5f, g.done ? "#e8ffe0" : "#c8d8e8", Align::Left, 800);
      gx += w + 8;
    }
    plain(ctx, compact ? L("goals: map the features, bring up the samples (pictures)", "Ziele: Formen kartieren, Proben bergen (Bilder)") : "", 330, 62, 11, "#7f98ac", Align::Left, 700);
    // the bridge: depth under the keel, tools
    float bx = W - 320, by = H - 222, bw = 304;
    panel(ctx, bx, by, bw, 206, 0.9f);
    float dd = depthAt(sx, sy);
    plain(ctx, L("depth ", "Tiefe ") + (mapped[id((int)sx, (int)sy)] ? num(dd, 0) + " m" : std::string("?")) + "  ·  " + num(speed, 1) + L(" kn", " kn"), bx + 16, by + 22, 15, "#e8f4ff", Align::Left, 800, bw - 32);
    plain(ctx, L("swath ", "Fächer ") + num(dd * 3.5f / 1000, 1) + " km", bx + 16, by + 44, 13, "#9fd0ff", Align::Left, 700);
    if (sampling >= 0) {
      plain(ctx, std::string(L(TOOL_EN[sampling], TOOL_DE[sampling])) + L(" on the cable …", " am Kabel …"), bx + 16, by + 76, 15, "#ffd890", Align::Left, 800);
      ctx.fillStyle("rgba(0,0,0,0.4)"); ctx.beginPath(); ctx.roundRect(bx + 16, by + 92, bw - 32, 10, 5); ctx.fill();
      ctx.fillStyle("#ffd27a"); ctx.beginPath(); ctx.roundRect(bx + 16, by + 92, (bw - 32) * sampT / sampDur, 10, 5); ctx.fill();
    } else {
      plain(ctx, speed > 0.5f ? L("stop the ship to lower a tool", "zum Absenken anhalten") : L("lower a tool:", "Gerät absenken:"), bx + 16, by + 74, 13, "#c8d0dc", Align::Left, 700, bw - 32);
      for (int k = 0; k < TOOLS; k++) button(ctx, 40 + k, bx + 16 + k * 94, by + 88, 88, 38, L(TOOL_EN[k], TOOL_DE[k]), NORMAL, speed <= 0.5f, 14);
    }
    button(ctx, 50, bx + 16, by + 140, 130, 38, L("STOP", "STOPP"), NORMAL, tx >= 0, 15);
    button(ctx, 51, bx + 158, by + 140, 130, 38, L("TO PORT", "IN DEN HAFEN"), QUIET, true, 14);
    plain(ctx, fast ? L("SPACE: fast", "LEERTASTE: schnell") : L("SPACE: speed up · W/A/S/D: steer", "LEERTASTE: schneller · W/A/S/D: steuern"), bx + 16, by + 194, 12, "#8aa0b4", Align::Left, 700, bw - 32);
    // the log
    float ly = H - 26;
    for (int i = (int)log.size() - 1; i >= std::max(0, (int)log.size() - 3); i--) {
      ctx.font(700, 14, Family::Sans);
      float w = (float)ctx.measureText(log[i].second) + 24;
      ctx.fillStyle("rgba(8,16,24,0.78)"); ctx.beginPath(); ctx.roundRect(12, ly - 14, w, 26, 8); ctx.fill();
      plain(ctx, log[i].second, 24, ly, 14, i == (int)log.size() - 1 ? "#ffffff" : "#a8b8c8", Align::Left, 700);
      ly -= 30;
    }
    // the depth scale
    for (int k = 0; k < 60; k++) { Rgb c = depthColour(k * 100.f); ctx.fillStyle(rgba(c.r, c.g, c.b, 1)); ctx.fillRect(W - 320 + k * 5, H - 240, 5, 8); }
    plain(ctx, "0 m", W - 320, H - 250, 11, "#c8d8e8", Align::Left, 700); plain(ctx, "6000 m", W - 20, H - 250, 11, "#c8d8e8", Align::Right, 700);
    if (showFind > 0 && !lastFind.empty()) specCard(ctx, *spec(lastFind), 220, 150, 840, 300, lastNew);
    if (over) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.6f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 240, 120, 800, 480, 0.94f);
      int n = doneCount();
      title(ctx, L("Back in port", "Zurück im Hafen"), W / 2, 176, 44, "#c8e8ff");
      float f = (float)n / goals.size();
      stars(ctx, W / 2, 230, 20, f >= 0.99f ? 3 : f >= 0.6f ? 2 : f >= 0.3f ? 1 : 0);
      int pct = 0; for (int i = 0; i < GW * GH; i++) pct += mapped[i];
      text(ctx, std::to_string(n) + L(" of ", " von ") + std::to_string(goals.size()) + L(" goals · ", " Zielen · ") + std::to_string(pct * 100 / (GW * GH)) + L(" % of the area mapped", " % der Fläche kartiert"), W / 2, 284, 19, "#fff2dc", Align::Center, 800);
      float y = 330;
      for (auto& g : goals) {
        std::string lbl = g.tool < 0 ? std::string(L("map: ", "kartieren: ")) + L(FEAT_EN[g.feat], FEAT_DE[g.feat]) : std::string(nameOf(*spec(g.spec))) + " (" + L(TOOL_EN[g.tool], TOOL_DE[g.tool]) + ", " + L(FEAT_EN[g.feat], FEAT_DE[g.feat]) + ")";
        plain(ctx, (g.done ? "✓  " : "–  ") + lbl, 330, y, 16, g.done ? "#b8f0a0" : "#c8b8a8", Align::Left, 700);
        y += 28;
      }
      button(ctx, 30, 290, 520, 220, 50, L("NEW VOYAGE", "NEUE FAHRT"), PRIMARY, true, 19);
      button(ctx, 31, 530, 520, 220, 50, L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 770, 520, 220, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
    }
  }
};

void initOcean() { registerState("game6", new OceanSurvey()); }
}  // namespace GEO
