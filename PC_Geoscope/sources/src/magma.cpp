// GEOSCOPE: Magma Kitchen – mix a magma, watch the volcano erupt, fill the orders
// Silica makes magma sticky, dissolved water makes it explosive, heat makes it runny. From the three (and sea water)
// follow the viscosity, the rock name (by silica, as in the TAS diagram), the eruption style and its size.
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
enum Style { FROZEN = 0, HAWAIIAN, STROMBOLIAN, LAVAFLOW, VULCANIAN, DOME, OBSIDIAN, COLLAPSE, PLINIAN, SURTSEYAN, STYLES };
struct StyleInfo { const char* en; const char* de; const char* textEn; const char* textDe; const char* award; float mer; int vei; };
const StyleInfo ST[STYLES] = {
  {"Frozen in the conduit", "Im Schlot erstarrt", "Too cold: the magma is a crystal mush that cannot move. Only steam escapes.",
   "Zu kalt: Das Magma ist ein Kristallbrei, der sich nicht bewegt. Nur Dampf entweicht.", "", 0, 0},
  {"Hawaiian fire fountain", "Hawaiianische Lavafontäne", "Runny basalt sprays up in fountains and runs down as lava rivers. Wind spins the spray into Pele's hair.",
   "Dünnflüssiger Basalt spritzt in Fontänen empor und fließt als Lavastrom ab. Der Wind zieht die Spritzer zu Peles Haar aus.", "peleshair", 3e4f, 0},
  {"Strombolian bursts", "Strombolianische Ausbrüche", "Big gas bubbles burst at the top of the magma and throw glowing lumps – volcanic bombs.",
   "Große Gasblasen platzen an der Oberfläche des Magmas und schleudern glühende Fetzen – vulkanische Bomben.", "bomb", 1e5f, 1},
  {"Lava flow", "Lavastrom", "Gas-poor andesite oozes out as a thick, blocky lava flow.",
   "Gasarmer Andesit quillt als dicker, blockiger Lavastrom hervor.", "andesite", 1e4f, 0},
  {"Vulcanian explosions", "Vulkanianische Explosionen", "Sticky magma seals the vent; gas pressure builds up and blasts out in short cannon-shot explosions.",
   "Zähes Magma verstopft den Schlot; der Gasdruck steigt und entlädt sich in kurzen, kanonenschussartigen Explosionen.", "", 1e6f, 2},
  {"Lava dome", "Lavadom", "Gas-poor, stiff magma piles up over the vent like toothpaste and forms a dome.",
   "Gasarmes, steifes Magma türmt sich wie Zahnpasta über dem Schlot zu einem Dom auf.", "", 5e3f, 1},
  {"Obsidian flow", "Obsidianstrom", "Dry rhyolite is so stiff that it cannot crystallize as it cools – it freezes into black volcanic glass.",
   "Trockener Rhyolith ist so zäh, dass er beim Abkühlen nicht kristallisieren kann – er erstarrt zu schwarzem Glas.", "obsidian", 3e3f, 0},
  {"Column collapse", "Säulenkollaps", "The eruption column is too heavy to rise and falls back: glowing pyroclastic flows race down the slopes and leave ignimbrite.",
   "Die Eruptionssäule ist zu schwer zum Aufsteigen und stürzt zurück: Glutlawinen rasen die Hänge hinab und hinterlassen Ignimbrit.", "ignimbrite", 5e7f, 4},
  {"Plinian eruption", "Plinianischer Ausbruch", "Gas-rich rhyolite tears itself apart: a column of pumice and ash shoots up tens of kilometres and spreads as an umbrella cloud.",
   "Gasreicher Rhyolith zerreißt sich selbst: Eine Säule aus Bims und Asche schießt Dutzende Kilometer hoch und breitet sich als Schirmwolke aus.", "pumice", 1e8f, 5},
  {"Surtseyan (steam blast)", "Surtseyanisch (Dampfexplosion)", "Sea water meets magma and flashes to steam: black jets of ash shoot up like cock's tails.",
   "Meerwasser trifft auf Magma und verdampft schlagartig: Schwarze Aschefontänen schießen hoch wie Hahnenschwänze.", "", 3e6f, 3},
};
float viscosity(float s, float w, float T) { return 2 + 0.24f * (s - 50) - 0.0085f * (T - 1200) - 2.0f * std::log10(1 + w * (s - 45) / 10); }
float liquidus(float s, float w) { return 1200 - 9 * (s - 50) - 25 * w; }
int styleOf(float s, float w, float T, bool sea) {
  if (T < liquidus(s, w) - 180) return FROZEN;
  if (sea && s < 63) return SURTSEYAN;
  if (s < 53) return w < 1.5f ? HAWAIIAN : STROMBOLIAN;
  if (s < 62) return w < 1.0f ? LAVAFLOW : w < 2.0f ? STROMBOLIAN : VULCANIAN;
  if (w < 1.0f) return s > 70 && T < 950 ? OBSIDIAN : DOME;
  if (w < 3.0f) return VULCANIAN;
  if (w < 4.2f) return COLLAPSE;
  return PLINIAN;
}
const char* rockOf(float s) {
  if (s < 52) return L("basalt", "Basalt");
  if (s < 57) return L("basaltic andesite", "basaltischer Andesit");
  if (s < 63) return L("andesite", "Andesit");
  if (s < 69) return L("dacite", "Dazit");
  return L("rhyolite", "Rhyolith");
}
const float SX = 640, SY = 276;   // the crater in the painting
struct P { float x, y, vx, vy, life, max, r; int kind; };   // 0 glowing bomb, 1 ash puff, 2 steam, 3 dark jet, 4 pumice
}  // namespace

struct MagmaKitchen : GameState {
  float sio2 = 50, h2o = 0.5f, temp = 1180; bool sea = false;
  std::vector<int> orders; int cur = 0, attempts = 0;
  int style = -1; float et = 0; bool erupting = false;
  std::vector<P> ps;
  std::vector<std::vector<std::pair<float, float>>> flows;   // lava rivers down the flanks
  float dome = 0;
  int slider = -1;
  bool success = false, isNew = false; std::string award;
  bool endPanel = false; float autoT = 0;
  std::vector<int> done;

  MagmaKitchen() : GameState(MAGMA, 4) {}
  std::string levelName(int i) override {
    static const char* EN[4] = {"Runny basalt", "Sticky magma", "Big bangs", "Mixed orders"};
    static const char* DE[4] = {"Dünnflüssiger Basalt", "Zähes Magma", "Große Knalle", "Gemischte Aufträge"};
    return L(EN[i], DE[i]);
  }
  std::vector<int> ordersOf(int lvl) {
    switch (lvl) {
      case 0: return {HAWAIIAN, STROMBOLIAN, SURTSEYAN};
      case 1: return {LAVAFLOW, VULCANIAN, DOME};
      case 2: return {OBSIDIAN, COLLAPSE, PLINIAN};
      default: { std::vector<int> v = {HAWAIIAN, STROMBOLIAN, LAVAFLOW, VULCANIAN, DOME, OBSIDIAN, COLLAPSE, PLINIAN, SURTSEYAN, FROZEN}; std::shuffle(v.begin(), v.end(), U::rngEngine); v.resize(4); return v; }
    }
  }
  std::string levelNote(int i) override {
    static const char* EN[4] = {"fountains, bursts, steam blasts", "flows, explosions, a dome", "glass, glowing avalanches, pumice", "four orders drawn from all"};
    static const char* DE[4] = {"Fontänen, Explosionen, Dampf", "Ströme, Explosionen, ein Dom", "Glas, Glutlawinen, Bims", "vier Aufträge aus allen"};
    return L(EN[i], DE[i]);
  }
  void start(int lvl) override {
    orders = ordersOf(lvl); cur = 0; attempts = 0; done.assign(orders.size(), 0);
    sio2 = 50; h2o = 0.5f; temp = 1180; sea = false;
    resetErupt(); endPanel = false; autoT = 0; focus(60);
  }
  void resetErupt() { erupting = false; style = -1; et = 0; ps.clear(); flows.clear(); dome = 0; success = false; award.clear(); A::ambience(0, "", 0); }

  /* ---------- the eruption ---------- */
  void erupt() {
    resetErupt();
    attempts++;
    style = styleOf(sio2, h2o, temp, sea);
    erupting = true; et = 0;
    success = style == orders[cur];
    A::sfx(style == FROZEN ? "tremor" : style >= VULCANIAN && style != DOME && style != OBSIDIAN ? "boom" : "quake");
    if (style == HAWAIIAN || style == LAVAFLOW || style == OBSIDIAN) A::ambience(0, "burn", 0.35f);
    if (success) {
      done[cur] = 1;
      award = ST[style].award;
      if (!award.empty()) { isNew = !Cabinet::has(award); Main::later(4.f, [this, a = award] { found(a); }); }
    }
    focus(70);
  }
  float column() const {
    // column height from the eruption rate (Mastin et al. 2009: H ≈ 2.0 km · V^0.241, V in m³/s of magma, here MER / 2500 kg/m³)
    if (style < 0) return 0;
    float mer = ST[style].mer * (0.5f + h2o / 4);
    return mer > 0 ? 2.0f * std::pow(mer / 2500, 0.241f) : 0;
  }
  void spawn(float dt) {
    auto add = [&](float x, float y, float vx, float vy, float life, float r, int k) { ps.push_back({x, y, vx, vy, 0, life, r, k}); };
    float g = et;
    switch (style) {
      case FROZEN: if (U::chance(0.15f)) add(SX + U::rand(-20, 20), SY, U::rand(-5, 5), -U::rand(20, 40), 3, 8, 2); break;
      case HAWAIIAN:
        for (int i = 0; i < 6; i++) add(SX + U::rand(-12, 12), SY, U::rand(-40, 40), -U::rand(160, 260), 2.4f, U::rand(2, 3.5f), 0);
        if (U::chance(0.1f)) add(SX, SY - 10, U::rand(-5, 5), -30, 4, 12, 1);
        break;
      case STROMBOLIAN:
        if (std::fmod(g, 1.1f) < dt) { for (int i = 0; i < 40; i++) { float a = U::rand(-2.4f, -0.74f); float v = U::rand(120, 300); add(SX, SY, std::cos(a) * v, std::sin(a) * v, 3, U::rand(2, 4.5f), 0); } A::sfx("boom", 0.45f); add(SX, SY - 10, 0, -40, 3, 14, 1); }
        break;
      case LAVAFLOW: case OBSIDIAN: if (U::chance(0.04f)) add(SX + U::rand(-15, 15), SY, 0, -20, 3, 8, 2); break;
      case DOME: if (U::chance(0.05f)) add(SX + U::rand(-40, 40), SY - dome * 30, U::rand(-60, 60), U::rand(-20, 10), 2.5f, U::rand(2, 3.5f), 4); break;
      case VULCANIAN:
        if (std::fmod(g, 2.2f) < dt) { for (int i = 0; i < 26; i++) add(SX + U::rand(-10, 10), SY, U::rand(-30, 30), -U::rand(120, 260), 6, U::rand(14, 26), 1); for (int i = 0; i < 14; i++) { float a = U::rand(-2.5f, -0.6f), v = U::rand(150, 280); add(SX, SY, std::cos(a) * v, std::sin(a) * v, 3, 3, 0); } A::sfx("boom", 0.7f); Main::shake = 6; }
        break;
      case SURTSEYAN:
        if (std::fmod(g, 0.9f) < dt) { float a = U::rand(-2.0f, -1.1f); for (int i = 0; i < 18; i++) { float v = U::rand(160, 320); add(SX, SY, std::cos(a + U::rand(-0.08f, 0.08f)) * v, std::sin(a + U::rand(-0.08f, 0.08f)) * v, 2.5f, U::rand(5, 9), 3); } A::sfx("boom", 0.5f); }
        for (int i = 0; i < 2; i++) add(SX + U::rand(-40, 40), SY, U::rand(-10, 10), -U::rand(40, 90), 5, U::rand(16, 28), 2);
        break;
      case PLINIAN: case COLLAPSE: {
        bool col = style == COLLAPSE;
        for (int i = 0; i < 5; i++) add(SX + U::rand(-12, 12), SY, U::rand(-14, 14), -U::rand(col ? 160 : 260, col ? 230 : 340), col ? 3.5f : 6, U::rand(16, 26), 1);
        if (!col && U::chance(0.6f)) add(U::rand(SX - 40, SX + 380), U::rand(70, 120), U::rand(10, 30), U::rand(30, 70), 6, 1.6f, 4);
        if (col && g > 1.5f) for (int s2 = -1; s2 <= 1; s2 += 2) add(SX + s2 * U::rand(30, 60), SY + U::rand(0, 20), s2 * U::rand(80, 150), U::rand(40, 80), 4, U::rand(16, 30), 5);
        if (U::chance(0.04f)) A::sfx("tremor", 0.5f);
        break;
      }
    }
  }
  void updateParticles(float dt) {
    for (auto& p : ps) {
      p.life += dt;
      switch (p.kind) {
        case 0: case 4: p.vy += 200 * dt; break;                       // ballistic
        case 1: p.vx += 18 * dt; p.vy *= 1 - 0.6f * dt; p.r += 9 * dt;  // ash rises, drifts, grows
          if (style == PLINIAN && p.y < 90) { p.vy = 0; p.vx += 30 * dt * (p.x > SX ? 1 : -1); p.r += 10 * dt; }
          if (style == COLLAPSE && p.life > 1.3f && p.vy < 60) p.vy += 220 * dt;
          break;
        case 2: p.vy *= 1 - 0.3f * dt; p.r += 7 * dt; p.vx += 8 * dt; break;
        case 3: p.vy += 140 * dt; break;
        case 5: { // pyroclastic flow: hugs the flank
          float flankY = SY + std::fabs(p.x - SX) * 0.78f;
          p.y += (flankY - p.y) * std::min(1.f, 3 * dt); p.vx *= 1 + 0.2f * dt; p.r += 8 * dt; break;
        }
      }
      p.x += p.vx * dt; p.y += p.vy * dt;
      if ((p.kind == 0 || p.kind == 4) && p.y > SY + std::fabs(p.x - SX) * 0.78f && p.vy > 0) p.life = p.max;   // lands on the flank
    }
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const P& p) { return p.life >= p.max || p.y < -80 || p.y > H + 40; }), ps.end());
    // lava rivers
    if ((style == HAWAIIAN || style == LAVAFLOW || style == OBSIDIAN) && et < 8) {
      if (flows.empty()) { int n = style == HAWAIIAN ? 3 : 1; for (int i = 0; i < n; i++) flows.push_back({{SX + (i - 1) * 14.f, SY + 4}}); }
      float speed = style == HAWAIIAN ? 45 : style == LAVAFLOW ? 14 : 8;
      for (size_t i = 0; i < flows.size(); i++) {
        auto& f = flows[i];
        auto b = f.back();
        float dir = (float)i - (flows.size() - 1) / 2.f + (style != HAWAIIAN ? 0.5f : 0);
        float nx = b.first + (dir * 0.8f + U::rand(-0.3f, 0.3f)) * speed * dt, ny = b.second + speed * (0.45f + std::fabs(dir) * 0.35f) * dt;
        ny = std::max(ny, SY + std::fabs(nx - SX) * 0.6f);
        if (f.size() < 2 || U::dist2(nx, ny, f[f.size() - 2].first, f[f.size() - 2].second) > 36) f.push_back({nx, ny}); else f.back() = {nx, ny};
      }
    }
    if (style == DOME) dome = std::min(1.f, dome + dt * 0.18f);
  }

  /* ---------- play ---------- */
  void setFromMouse(int s, float mx) {
    float k = U::clamp((mx - 60) / 300, 0, 1);
    if (s == 0) sio2 = 45 + k * 32;
    if (s == 1) h2o = 0.2f + k * 5.8f;
    if (s == 2) temp = 700 + k * 550;
  }
  void play(double dt) override {
    int c = clicked();
    if (endPanel) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); toPicker(); }
      if (c == 32) leave();
      return;
    }
    if (erupting) {
      if (et > 2.5f && (c == 70 || I::hit("confirm"))) {
        A::sfx("ok");
        bool wasSuccess = success;
        resetErupt();
        if (wasSuccess) {
          cur++;
          if (cur >= (int)orders.size()) {
            endPanel = true;
            int n = (int)orders.size();
            finish(attempts <= n ? 3 : attempts <= n + 2 ? 2 : 1);
            A::sfx("done"); focus(30);
          }
        }
        focus(60);
      }
      return;
    }
    // sliders: drag, or focus one and use A/D
    float mx = I::mouse.x, my = I::mouse.y;
    if (I::mouse.clicked) for (int s = 0; s < 3; s++) if (inRect(mx, my, 50, 438 + s * 62 - 6, 320, 34)) slider = s;
    if (slider >= 0) { if (I::mouse.buttons & 1) setFromMouse(slider, mx); else slider = -1; }
    int f = hovered();
    float step = (float)dt;
    auto adj = [&](int s, float d) { if (s == 0) sio2 = U::clamp(sio2 + d * 12 * step, 45, 77); if (s == 1) h2o = U::clamp(h2o + d * 2 * step, 0.2f, 6); if (s == 2) temp = U::clamp(temp + d * 200 * step, 700, 1250); };
    if (f >= 50 && f < 53) {
      if (I::keyHeld({"KeyA", "Minus", "NumpadSubtract"}) || I::pad.buttons[4]) adj(f - 50, -1);
      if (I::keyHeld({"KeyD", "Equal", "NumpadAdd"}) || I::pad.buttons[5]) adj(f - 50, 1);
    }
    if (c == 53) { sea = !sea; A::sfx("tap"); }
    if (c == 60 || I::pressed.count("KeyE")) erupt();
  }
  void tick(double dt) override {
    if (erupting) { et += (float)dt; if (et < 9) spawn((float)dt); updateParticles((float)dt); }
    if (Test::autoplay && !endPanel) {
      autoT += (float)dt;
      if (!erupting && autoT > 0.8f) {
        autoT = 0;
        int want = orders[cur];
        // a recipe for each style
        struct R { float s, w, t; bool sea; };
        static const R REC[STYLES] = {{70, 1, 720, false}, {49, 0.5f, 1180, false}, {50, 2.5f, 1150, false}, {58, 0.6f, 1050, false}, {60, 3, 1050, false},
                                      {66, 0.5f, 1000, false}, {74, 0.4f, 900, false}, {70, 3.6f, 900, false}, {72, 5.2f, 880, false}, {50, 1, 1150, true}};
        sio2 = REC[want].s; h2o = REC[want].w; temp = REC[want].t; sea = REC[want].sea;
        erupt();
      } else if (erupting && autoT > 6) { autoT = 0; bool ok = success; resetErupt(); if (ok && ++cur >= (int)orders.size()) { endPanel = true; finish(3); } }
    }
  }
  std::string info() override { return "style " + std::to_string(style) + " order " + std::to_string(cur) + " attempts " + std::to_string(attempts); }

  /* ---------- drawing ---------- */
  void sliderDraw(Canvas& ctx, int s, float y, const std::string& label, const std::string& value, float k, const char* col) {
    region(50 + s, 40, y - 26, 340, 60);
    bool on = hovered() == 50 + s || slider == s;
    plain(ctx, label, 50, y - 10, 15, "#f4ecdc", Align::Left, 800, 230);
    plain(ctx, value, 370, y - 10, 15, "#ffd890", Align::Right, 800);
    ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(60, y + 6, 300, 10, 5); ctx.fill();
    ctx.fillStyle(col); ctx.beginPath(); ctx.roundRect(60, y + 6, std::max(10.f, 300 * k), 10, 5); ctx.fill();
    ctx.fillStyle(on ? "#ffe2a8" : "#f4ecdc"); ctx.beginPath(); ctx.arc(60 + 300 * k, y + 11, on ? 11 : 9, 0, U::TAU); ctx.fill();
    ctx.strokeStyle("rgba(0,0,0,0.4)"); ctx.lineWidth(1.5f); ctx.stroke();
  }
  void drawEruption(Canvas& ctx) {
    // lava rivers
    for (auto& f : flows) {
      if (f.size() < 2) continue;
      bool obs = style == OBSIDIAN;
      for (int pass = 0; pass < 2; pass++) {
        ctx.strokeStyle(pass == 0 ? (obs ? "rgba(20,18,24,0.95)" : "rgba(90,30,20,0.9)") : (obs ? "rgba(120,120,150,0.6)" : "rgba(255,150,50,0.95)"));
        ctx.lineWidth(pass == 0 ? (style == HAWAIIAN ? 9 : 18) : (style == HAWAIIAN ? 4 : 6)); ctx.lineCap(BL_STROKE_CAP_ROUND);
        ctx.beginPath(); ctx.moveTo(f[0].first, f[0].second); for (auto& p : f) ctx.lineTo(p.first, p.second); ctx.stroke();
      }
      ctx.lineCap(BL_STROKE_CAP_BUTT);
      if (!obs) Gfx::glow(ctx, f.back().first, f.back().second, 30, Rgb{255, 120, 40}, 0.4f);
    }
    if (style == DOME && dome > 0) {
      ctx.fillStyle("rgba(70,60,58,1)"); ctx.beginPath(); ctx.ellipse(SX, SY + 4, 30 + dome * 30, 6 + dome * 30, 0, 3.1416f, 6.2832f); ctx.fill();
      Gfx::glow(ctx, SX, SY - dome * 10, 40, Rgb{255, 120, 50}, 0.25f);
    }
    for (auto& p : ps) {
      float a = 1 - p.life / p.max;
      switch (p.kind) {
        case 0: Gfx::glow(ctx, p.x, p.y, p.r * 3, Rgb{255, 140, 50}, 0.5f * a); ctx.fillStyle(rgba(255, 210, 120, a)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); break;
        case 1: case 5: { int v = p.kind == 5 ? 120 : 100 + (int)(30 * (1 - a)); ctx.fillStyle(rgba(v, v - 4, v - 8, 0.55f * std::min(1.f, a * 2))); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); if (p.kind == 5) Gfx::glow(ctx, p.x, p.y + p.r * 0.4f, p.r, Rgb{255, 110, 40}, 0.15f * a); break; }
        case 2: ctx.fillStyle(rgba(245, 245, 245, 0.45f * a)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); break;
        case 3: ctx.fillStyle(rgba(30, 28, 30, 0.8f * a)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); break;
        default: ctx.fillStyle(rgba(200, 196, 186, a)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r, 0, U::TAU); ctx.fill(); break;
      }
    }
    if (style == HAWAIIAN || style == STROMBOLIAN) Gfx::glow(ctx, SX, SY, 60, Rgb{255, 130, 40}, 0.5f);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, "volcano", 0);
    if (picking) return;
    if (erupting && (style == PLINIAN || style == COLLAPSE || style == VULCANIAN || style == SURTSEYAN)) { ctx.fillStyle(rgba(30, 26, 30, std::min(0.35f, et * 0.05f))); ctx.fillRect(0, 0, W, H); }
    drawEruption(ctx);
    // the kitchen: three sliders and the sea
    panel(ctx, 24, 300, 372, 396, 0.84f);
    title(ctx, L("The magma", "Das Magma"), 44, 330, 28, "#fff6e6", Align::Left);
    sliderDraw(ctx, 0, 438, L("Silica  SiO₂", "Kieselsäure  SiO₂"), num(sio2, 0) + " %", (sio2 - 45) / 32, "#d8c8a8");
    sliderDraw(ctx, 1, 500, L("Water  H₂O (dissolved)", "Wasser  H₂O (gelöst)"), num(h2o, 1) + " %", (h2o - 0.2f) / 5.8f, "#7fb4ff");
    sliderDraw(ctx, 2, 562, L("Temperature", "Temperatur"), num(temp, 0) + " °C", (temp - 700) / 550, "#ff8a4a");
    button(ctx, 53, 44, 600, 160, 38, sea ? L("SEA WATER: yes", "MEERWASSER: ja") : L("SEA WATER: no", "MEERWASSER: nein"), sea ? TOGGLE_ON : CHOICE, !erupting, 15);
    button(ctx, 60, 216, 600, 160, 38, L("ERUPT!", "AUSBRUCH!"), PRIMARY, !erupting, 18);
    float v = viscosity(sio2, h2o, temp);
    bool frozen = temp < liquidus(sio2, h2o) - 180;
    plain(ctx, L("rock: ", "Gestein: ") + std::string(rockOf(sio2)), 44, 372, 16, "#e6f0d8", Align::Left, 800);
    plain(ctx, frozen ? L("viscosity: solid – too cold!", "Viskosität: fest – zu kalt!") : L("viscosity: 10^", "Viskosität: 10^") + num(v, 1) + " Pa·s", 44, 396, 15, frozen ? "#ffb0a0" : "#cfd8e6", Align::Left, 700);
    plain(ctx, L("honey ≈ 10 · toothpaste ≈ 100", "Honig ≈ 10 · Zahnpasta ≈ 100"), 44, 662, 13, "#a8b0bc", Align::Left, 600);
    plain(ctx, L("sliders: drag, or point and use A/D", "Regler: ziehen, oder zeigen und A/D"), 44, 682, 13, "#a8b0bc", Align::Left, 600);
    // the orders
    float ox = 900, ow = 356;
    panel(ctx, ox, 24, ow, 64 + orders.size() * 66.f, 0.84f);
    title(ctx, L("Orders", "Aufträge"), ox + 20, 54, 28, "#fff6e6", Align::Left);
    plain(ctx, L("eruptions: ", "Ausbrüche: ") + std::to_string(attempts), ox + ow - 18, 54, 14, "#c8d0dc", Align::Right, 800);
    for (int i = 0; i < (int)orders.size(); i++) {
      float y = 84 + i * 66.f;
      bool on = i == cur && !endPanel;
      ctx.fillStyle(done[i] ? rgba(40, 70, 44, 0.6f) : on ? rgba(110, 80, 40, 0.7f) : rgba(255, 255, 255, 0.05f));
      ctx.beginPath(); ctx.roundRect(ox + 14, y, ow - 28, 58, 8); ctx.fill();
      const char* aw = ST[orders[i]].award;
      if (aw[0]) Gfx::picture(ctx, Gfx::specimen(aw), ox + 44, y + 29, 46, 46, done[i] ? 1 : 0.55f);
      plain(ctx, L(ST[orders[i]].en, ST[orders[i]].de), ox + 76, y + 20, 15.5f, done[i] ? "#c8f6b8" : on ? "#fff0d0" : "#c8c2b6", Align::Left, 800, ow - 96);
      plain(ctx, aw[0] ? std::string(L("makes: ", "liefert: ")) + nameOf(*spec(aw)) : std::string(L("for the logbook", "fürs Logbuch")), ox + 76, y + 42, 13, "#b8c0cc", Align::Left, 700, ow - 96);
    }
    // what happened
    if (erupting) {
      float px = 420, pw = 460;
      panel(ctx, px, 470, pw, 226, 0.88f);
      title(ctx, L(ST[style].en, ST[style].de), px + 20, 502, 24, success ? "#c8f0a8" : "#ffe0b0", Align::Left);
      float y = wrap(ctx, L(ST[style].textEn, ST[style].textDe), px + 20, 534, pw - 40, 19, 14.5f, "#f0ece4", Align::Left, 600);
      float col = column();
      plain(ctx, "VEI " + std::to_string(ST[style].vei) + (col > 0.4f && style != DOME && style != OBSIDIAN && style != LAVAFLOW && style != FROZEN ? std::string(L("  ·  column ≈ ", "  ·  Säule ≈ ")) + num(col, 0) + " km" : std::string()),
            px + 20, y + 8, 15, "#ffd890", Align::Left, 800);
      plain(ctx, success ? L("Order fulfilled!", "Auftrag erfüllt!") : L("Not what the order asked for – try another mix.", "Nicht das Bestellte – versuch eine andere Mischung."), px + 20, 646, 14.5f, success ? "#b8f0a0" : "#ffb8a0", Align::Left, 800);
      button(ctx, 70, px + pw - 170, 636, 150, 42, success ? L("NEXT", "WEITER") : L("AGAIN", "NOCHMAL"), PRIMARY, et > 2.5f, 17);
    }
    if (endPanel) {
      clearFrame();
      ctx.fillStyle(rgba(8, 10, 14, 0.55f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 290, 160, 700, 400, 0.92f);
      title(ctx, L("All orders done", "Alle Aufträge erledigt"), W / 2, 220, 44);
      int n = (int)orders.size();
      stars(ctx, W / 2, 284, 22, attempts <= n ? 3 : attempts <= n + 2 ? 2 : 1);
      text(ctx, std::to_string(attempts) + L(" eruptions for ", " Ausbrüche für ") + std::to_string(n) + L(" orders", " Aufträge"), W / 2, 340, 19, "#fff2dc", Align::Center, 800);
      button(ctx, 30, 330, 460, 200, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
      button(ctx, 31, 540, 460, 200, 50, L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 750, 460, 200, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
    }
  }
};

void initMagma() { registerState("game4", new MagmaKitchen()); }
}  // namespace GEO
