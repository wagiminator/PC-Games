// CRANE JOURNEY: flying a leg – steering the two cranes (or one and its partner), the picture of the way south,
// the bars, the leg card before take-off, take-off and landing, pause, the card after the leg and the arrival.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace CJ {
namespace Test {
bool autoplay = false;
double skip = 0;
std::function<std::string()> info;
}

static const Rgb PCOL[2] = {Rgb(255, 196, 107), Rgb(143, 208, 255)};
static const char* PHEX[2] = {"#ffc46b", "#8fd0ff"};
static std::string hex(Rgb c) { char b[16]; std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b); return b; }
static Rgb mixc(Rgb a, Rgb b, float k) { return Rgb((int)U::lerp(a.r, b.r, k), (int)U::lerp(a.g, b.g, k), (int)U::lerp(a.b, b.b, k)); }

static bool pausedFlag = false, flying = false;
bool paused() { return pausedFlag; }
void pauseGame() { if (flying && !pausedFlag) pausedFlag = true; }
bool hasJourney() { Journey j; return j.load(Store::getStr("journey", "")); }

static const char* TIP[LEGS] = {
  "Take turns at the front: the leader tires, the one behind rests in its slipstream.",
  "Rising warm air over the fields lifts you for free. Wind turbines: pass high above or below the blades.",
  "Rain clouds push you down and tire you. Fly over them – climb early, in the rising air.",
  "The mountains need height. The slopes facing you lift the air; behind a ridge it sinks. The wind helps high up.",
  "Lonely cranes rest on the plateau. Fly low and call them – both together, and they hear you twice as far.",
  "The last leg. Gather everyone you can – the whole flock lands in the dehesa."};

/* ---------- the picture of the way ---------- */
struct Scene {
  BLImage groundTex;
  double texScale = 0;
  int texLeg = -1;
  float t = 0;

  void prepareGround(double s, int leg) {
    if (texScale == s && texLeg == leg) return;
    texScale = s; texLeg = leg;
    const Img& g = Gfx::painting("ground");
    if (!g.ok()) return;
    int n = std::max(16, (int)std::lround(220 * s));
    groundTex.create(n, n, BL_FORMAT_PRGB32);
    BLContext c(groundTex);
    c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    c.blit_image(BLRect(0, 0, n, n), g.img);
    c.end();
    // the light of the leg on the grass
    Rgb tn = LEG[leg].tint;
    BLImageData d;
    groundTex.make_mutable(&d);
    for (int y = 0; y < n; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
      for (int x = 0; x < n; x++) {
        uint32_t p = row[x];
        uint32_t r = ((p >> 16) & 255) * tn.r / 255, gg = ((p >> 8) & 255) * tn.g / 255, b = (p & 255) * tn.b / 255;
        if (leg == 3) { r = r * 3 / 4 + 40; gg = gg * 3 / 4 + 44; b = b * 3 / 4 + 46; }  // frost in the mountains
        if (leg == 4) { r = std::min(255u, r * 11 / 10); gg = gg * 9 / 10; b = b * 8 / 10; }  // the dry red plateau
        row[x] = 0xFF000000u | r << 16 | gg << 8 | b;
      }
    }
  }

  // far clouds drifting slowly by
  void clouds(Canvas& ctx, const Flight& f, float par, float alpha, bool front) {
    const float span = 1500;
    float base = f.cam * par;
    int i0 = (int)std::floor(base / span) - 1;
    for (int i = i0; i < i0 + 3; i++) {
      for (int k = 0; k < 2; k++) {
        uint32_t h = (uint32_t)(i * 7919 + k * 104729 + f.leg * 31 + (front ? 977 : 0));
        h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
        float x = i * span + k * 700 + (h % 500) - base, y = front ? 90 + (h >> 8) % 80 : 70 + (h >> 8) % 180;
        float sz = front ? 150 + (h >> 16) % 60 : 70 + (h >> 16) % 90;
        if (f.leg == 4 || f.leg == 0) alpha *= 0.85f;
        Gfx::sprite(ctx, "cloud", x, y, sz, (h & 1) != 0, alpha, LEG[f.leg].tint);
      }
    }
  }
  void hills(Canvas& ctx, const Flight& f, float par, float lift, float alpha, Rgb col) {
    const LegDef& L = LEG[f.leg];
    float off = f.cam * par;
    ctx.save();
    ctx.beginPath();
    ctx.moveTo(-10, H + 10);
    for (float x = -10; x <= W + 20; x += 16) {
      float wx = (x + off) / 520;
      float n = std::sin(wx * 1.3f + f.leg) * 0.5f + std::sin(wx * 2.9f + 1.7f) * 0.3f + std::sin(wx * 0.6f + 4) * 0.4f;
      float y = L.ground - lift - n * (18 + L.hills * 0.6f + L.mountains * 80);
      ctx.lineTo(x, y);
    }
    ctx.lineTo(W + 20, H + 10);
    ctx.closePath();
    ctx.fillStyle(linear(0, L.ground - lift - 80, 0, H).stop(0, rgba(col.r, col.g, col.b, alpha)).stop(1, rgba(col.r * 3 / 4, col.g * 3 / 4, col.b * 3 / 4, alpha)));
    ctx.fill();
    ctx.restore();
  }
  void thermal(Canvas& ctx, const Flight& f, const Thing& th) {
    float x = th.x - f.cam, g = f.groundAt(th.x);
    if (x < -th.w || x > W + th.w) return;
    ctx.save();
    ctx.fillStyle(linear(x - th.w / 2, 0, x + th.w / 2, 0).stop(0, "rgba(255,240,200,0)").stop(0.5, "rgba(255,240,200,0.10)").stop(1, "rgba(255,240,200,0)"));
    ctx.fillRect(x - th.w / 2, th.y, th.w, g - th.y);
    // rising motes of dust and seeds
    for (int k = 0; k < 14; k++) {
      float h = g - th.y;
      float yy = g - std::fmod(t * (32 + k * 3) + k * 137.f, h);
      float xx = x + std::sin(t * 0.8f + k * 1.7f) * th.w * 0.32f;
      float a = 0.55f * std::min(1.f, (g - yy) / 60) * std::min(1.f, (yy - th.y) / 80);
      ctx.fillStyle(rgba(255, 246, 220, a));
      ctx.beginPath(); ctx.arc(xx, yy, 1.6f, 0, U::TAU); ctx.fill();
    }
    ctx.restore();
  }
  void storm(Canvas& ctx, const Flight& f, const Thing& th) {
    float x = th.x - f.cam;
    if (x < -th.w * 2 || x > W + th.w * 2) return;
    float g = f.groundAt(th.x);
    // rain to the ground
    ctx.save();
    ctx.fillStyle(linear(0, th.y, 0, g).stop(0, "rgba(70,80,96,0.32)").stop(1, "rgba(70,80,96,0.08)"));
    ctx.fillRect(x - th.w * 0.85f, th.y, th.w * 1.7f, g - th.y);
    ctx.strokeStyle("rgba(200,210,225,0.35)"); ctx.lineWidth(1.2f);
    ctx.beginPath();
    for (int k = 0; k < 40; k++) {
      float rx = x - th.w * 0.85f + std::fmod(k * 53.f + t * 20, th.w * 1.7f);
      float ry = th.y + std::fmod(k * 97.f + t * 520, std::max(1.f, g - th.y));
      ctx.moveTo(rx, ry); ctx.lineTo(rx - 3, ry + 16);
    }
    ctx.stroke();
    ctx.restore();
    Gfx::sprite(ctx, "storm", x, th.y, th.w * 1.5f, (th.x > 0 && ((int)th.x / 7) % 2), 0.95f, LEG[f.leg].tint);
  }
  void ground(Canvas& ctx, const Flight& f) {
    PROF("ground");
    const LegDef& L = LEG[f.leg];
    double s = ctx.scale();
    prepareGround(s, f.leg);
    // the land: a band of painted grass under the profile of the ground
    BLPath p;
    p.move_to(-20 * s, H * s + 10);
    for (float x = -20; x <= W + 24; x += 12) p.line_to(x * s, f.groundAt(f.cam + x) * s);
    p.line_to((W + 24) * s, H * s + 10);
    p.close();
    ctx.c.save();
    ctx.c.reset_transform();
    if (!groundTex.is_empty()) {
      BLMatrix2D m = BLMatrix2D::make_translation(-std::fmod(f.cam * s, (double)groundTex.width()), 0);
      ctx.c.set_fill_style(BLPattern(groundTex, BL_EXTEND_MODE_REPEAT, m));
    } else ctx.c.set_fill_style(BLRgba32(90, 120, 60));
    ctx.c.fill_path(p);
    // further down it gets darker, the top edge a little lighter in the haze
    BLGradient gr(BLLinearGradientValues(0, (L.ground - 40) * s, 0, H * s));
    gr.add_stop(0, BLRgba32(L.fog.r, L.fog.g, L.fog.b, 70));
    gr.add_stop(0.35, BLRgba32(0, 0, 0, 0));
    gr.add_stop(1, BLRgba32(10, 14, 6, 90));
    ctx.c.set_fill_style(gr);
    ctx.c.fill_path(p);
    if (L.mountains > 0) {
      // high up the mountains are rock and snow
      BLGradient rk(BLLinearGradientValues(0, 330 * s, 0, 600 * s));
      rk.add_stop(0, BLRgba32(244, 247, 252, 250));
      rk.add_stop(0.16, BLRgba32(222, 230, 240, 235));
      rk.add_stop(0.28, BLRgba32(128, 134, 146, 225));
      rk.add_stop(0.55, BLRgba32(100, 108, 114, 120));
      rk.add_stop(0.78, BLRgba32(100, 108, 114, 0));
      ctx.c.set_fill_style(rk);
      ctx.c.fill_path(p);
    }
    ctx.c.restore();
    // lakes and lagoons
    for (size_t i = 0; i + 1 < f.waterSpans.size(); i += 2) {
      float x0 = f.waterSpans[i] - f.cam, x1 = f.waterSpans[i + 1] - f.cam;
      if (x1 < -20 || x0 > W + 20) continue;
      float y = L.ground + 6;
      // the water mirrors the sky of the leg
      Rgb sky = mixc(mixc(L.fog, Rgb(150, 180, 205), f.leg == 4 ? 0.1f : 0.45f), Rgb(255, 255, 255), 0.2f);
      Rgb deep = mixc(L.fog, Rgb(40, 60, 80), 0.6f);
      ctx.fillStyle(linear(0, y, 0, H).stop(0, rgba(sky.r, sky.g, sky.b, 1)).stop(1, rgba(deep.r, deep.g, deep.b, 1)));
      ctx.fillRect(x0, y, x1 - x0, H - y);
      ctx.strokeStyle(rgba(255, 255, 255, 0.35f)); ctx.lineWidth(1.5f);
      ctx.beginPath();
      for (int k = 0; k < 8; k++) {
        float ly = y + 8 + k * 14 + 2 * std::sin(t + k);
        float lx = x0 + std::fmod(k * 173.f + (f.cam * 0) + k * 41, std::max(1.f, x1 - x0 - 60));
        ctx.moveTo(lx, ly); ctx.lineTo(lx + 30 + k * 4, ly);
      }
      ctx.stroke();
    }
    // the top edge: a darker line of grass
    ctx.save();
    ctx.strokeStyle(rgba(40, 52, 24, 0.45f)); ctx.lineWidth(2.5f);
    ctx.beginPath();
    bool first = true;
    for (float x = -20; x <= W + 24; x += 12) {
      float wx = f.cam + x;
      if (f.waterAt(wx)) { first = true; continue; }
      float y = f.groundAt(wx);
      if (first) { ctx.moveTo(x, y); first = false; } else ctx.lineTo(x, y);
    }
    ctx.stroke();
    ctx.restore();
  }
  void props(Canvas& ctx, const Flight& f) {
    PROF("props");
    // eight choices per leg (more trees than houses); the last one stands in the water where there is water
    static const char* SETS[6][8] = {{"reeds", "oak", "reeds", "oak", "farm", "reeds", "pine", "reeds"},
                                      {"pine", "pine", "oak", "pine", "oak", "farm", "pine", "church"},
                                      {"poplar", "poplar", "oak", "poplar", "oak", "church", "poplar", "reeds"},
                                      {"pine", "pine", "pine", "pine", "oak", "pine", "pine", "pine"},
                                      {"holmoak", "reeds", "holmoak", "village", "holmoak", "holmoak", "reeds", "reeds"},
                                      {"holmoak", "holmoak", "holmoak", "village", "holmoak", "holmoak", "holmoak", "holmoak"}};
    const LegDef& L = LEG[f.leg];
    for (const auto& th : f.things) {
      if (th.kind != T_PROP) continue;
      float x = th.x - f.cam;
      if (x < -200) continue;
      if (x > W + 200) break;
      const char* n = SETS[L.props][th.var & 7];
      std::string nm = n;
      float h = nm == "pine" ? 92 : nm == "oak" ? 70 : nm == "poplar" ? 96 : nm == "holmoak" ? 58 : nm == "reeds" ? 34 : nm == "farm" ? 52 : nm == "church" ? 92 : 50;
      uint32_t r = (uint32_t)th.x * 2654435761u;
      h *= 0.82f + ((r >> 8) & 255) / 255.f * 0.36f;
      float y = f.groundAt(th.x) + 4;
      if (th.h > 0) y = L.ground + 10;  // reeds standing in the water
      Gfx::sprite(ctx, n, x, y, h, (r >> 20) & 1, 1, L.tint);
    }
  }
  void turbine(Canvas& ctx, const Flight& f, const Thing& th) {
    float x = th.x - f.cam;
    if (x < -120 || x > W + 120) return;
    float g = f.groundAt(th.x), hy = g - th.h;
    Rgb tn = LEG[f.leg].tint;
    Rgb c = Rgb(236 * tn.r / 255, 238 * tn.g / 255, 240 * tn.b / 255);
    ctx.save();
    ctx.fillStyle(rgba(c.r, c.g, c.b, 1));
    ctx.strokeStyle("rgba(60,64,70,0.35)"); ctx.lineWidth(1);
    ctx.beginPath(); ctx.moveTo(x - 4.5f, g + 2); ctx.lineTo(x - 2, hy); ctx.lineTo(x + 2, hy); ctx.lineTo(x + 4.5f, g + 2); ctx.closePath(); ctx.fill(); ctx.stroke();
    ctx.beginPath(); ctx.roundRect(x - 8, hy - 5, 18, 9, 4); ctx.fill(); ctx.stroke();
    for (int b = 0; b < 3; b++) {
      float a = th.t + b * U::TAU / 3;
      ctx.save(); ctx.translate(x - 8, hy); ctx.rotate(a);
      ctx.beginPath(); ctx.moveTo(0, -2.5f); ctx.lineTo(th.w, -0.8f); ctx.lineTo(th.w, 0.8f); ctx.lineTo(0, 3.5f); ctx.closePath(); ctx.fill(); ctx.stroke();
      ctx.restore();
    }
    ctx.fillStyle("#c8ccd2"); ctx.beginPath(); ctx.arc(x - 8, hy, 3.5f, 0, U::TAU); ctx.fill();
    ctx.restore();
  }
  void line(Canvas& ctx, const Flight& f, const Thing& th) {
    float x0 = th.x - f.cam, x1 = x0 + th.w;
    if (x1 < -40 || x0 > W + 40) return;
    float g0 = f.groundAt(th.x), g1 = f.groundAt(th.x + th.w);
    float y0 = g0 - th.h, y1 = g1 - th.h;
    ctx.save();
    // the first pylon (the next one is the first of the next span)
    auto pylon = [&](float x, float g, float top) {
      ctx.strokeStyle("rgba(70,74,80,0.85)"); ctx.lineWidth(1.6f);
      ctx.beginPath();
      ctx.moveTo(x - 10, g); ctx.lineTo(x, top); ctx.lineTo(x + 10, g);
      for (float yy = top + 16; yy < g; yy += 18) { float w = (yy - top) / (g - top) * 10; ctx.moveTo(x - w, yy); ctx.lineTo(x + w, yy + 9); }
      ctx.moveTo(x - 14, top + 1); ctx.lineTo(x + 14, top + 1);
      ctx.moveTo(x - 11, top + 15); ctx.lineTo(x + 11, top + 15);
      ctx.stroke();
    };
    pylon(x0, g0, y0);
    pylon(x1, g1, y1);
    ctx.strokeStyle("rgba(40,44,48,0.8)"); ctx.lineWidth(1.2f);
    for (int w2 = 0; w2 < 2; w2++) {
      ctx.beginPath();
      for (int k = 0; k <= 16; k++) {
        float u = k / 16.f, x = U::lerp(x0, x1, u), y = U::lerp(y0, y1, u) + 22 * 4 * u * (1 - u) + w2 * 14;
        if (k == 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }
    ctx.restore();
  }
  void straggler(Canvas& ctx, const Flight& f, const Thing& th) {
    if (th.done) return;
    float x = th.x - f.cam;
    if (x < -80 || x > W + 80) return;
    const LegDef& L = LEG[f.leg];
    float pulse = 0.5f + 0.5f * std::sin(t * 3 + th.x);
    if (th.var) {
      float y = f.groundAt(th.x) + 2;
      Gfx::glow(ctx, x, y - 30, 46, Rgb(255, 244, 200), 0.18f + 0.12f * pulse);
      Gfx::sprite(ctx, "cstand", x, y, 56, false, 1, L.tint);
    } else {
      // circling slowly, waiting for company
      float cx = x + std::sin(t * 0.6f + th.x) * 30, cy = th.y + std::cos(t * 0.6f + th.x) * 12;
      Gfx::glow(ctx, cx, cy, 50, Rgb(255, 244, 200), 0.16f + 0.12f * pulse);
      Gfx::crane(ctx, cx, cy, 34, std::fmod(t * 1.1f + th.x * 0.01f, 1.f), 0.3f, 1, 0, L.tint);
    }
  }
};

/* ---------- playing a leg ---------- */
struct Play : State {
  enum Mode { INTRO, TAKEOFF, FLY, LANDING, DONE };
  int mode = INTRO;
  float t = 0, mt = 0;
  Scene scene;
  int players = 2;
  struct Toast { std::string text, sub; float t; Rgb col; };
  std::vector<Toast> toasts;
  int pauseSel = 0, doneSel = 0;
  bool help = false;
  float flapT[2] = {0, 0}, windT = 0;
  bool swapHint = false;
  float startY[2] = {0, 0};
  int startFlock = 0;

  void enter(const Arg&) override {
    flying = true; pausedFlag = false; help = false;
    players = setup.players;
    int leg = setup.journey ? journey.leg : setup.leg;
    int fl = setup.journey ? journey.flock : 6;
    flight.make(leg, fl, setup.pace);
    startFlock = fl;
    // the flock stands on the field before take-off
    float g = flight.groundAt(flight.cam + 400);
    flight.c[0].y = g - 18; flight.c[1].y = g - 18;
    for (auto& m : flight.flock) { m.y = g - 18; m.x = 300 - m.slot * 40; }
    mode = INTRO; mt = 0; t = 0;
    if (Test::skip > 0) {
      // the test mode: fly some way before the pictures start
      mode = FLY;
      flight.c[0].y = 330; flight.c[1].y = 360;
      for (auto& m : flight.flock) m.y = 340;
      for (double s = 0; s < Test::skip && !flight.done; s += 1.0 / 60) {
        Ctrl in[2] = {flight.autopilot(0), flight.autopilot(1)};
        flight.step(1.f / 60, in, setup.pace);
        flight.notes.clear();
      }
      Test::skip = 0;
    }
    toasts.clear();
    Gfx::fxClear();
    A::playSong(LEG[leg].song, 2.0f, true);
    A::ambience(0, "amb_wind", 0.25f);
    A::ambience(1, "", 0);
    Main::setCursor(false);
  }
  void toast(const std::string& s, const std::string& sub, Rgb c) {
    toasts.push_back({s, sub, 0, c});
    if (toasts.size() > 2) toasts.erase(toasts.begin());
  }

  /* ---------- input ---------- */
  int padOf(int p) const {
    int n = (int)I::pads.size();
    if (players == 1) return p == 0 && n > 0 ? 0 : -1;
    if (n >= 2) return p;
    if (n == 1) return p == 1 ? 0 : -1;
    return -1;
  }
  Ctrl read(int p) {
    Ctrl o;
    auto key = [](const char* k) { return I::keys.count(k) > 0; };
    auto press = [](const char* k) { return I::pressed.count(k) > 0; };
    bool kb1 = p == 0, kb2 = p == 1 || players == 1;
    if (kb1) {
      if (key("KeyW")) o.ay = -1;
      if (key("KeyS")) o.ay = 1;
      if (key("KeyA")) o.ax = -1;
      if (key("KeyD")) o.ax = 1;
      o.call |= press("Space") || press("KeyE") || press("KeyQ");
    }
    if (kb2) {
      if (key("ArrowUp")) o.ay = -1;
      if (key("ArrowDown")) o.ay = 1;
      if (key("ArrowLeft")) o.ax = -1;
      if (key("ArrowRight")) o.ax = 1;
      o.call |= press("Enter") || press("NumpadEnter") || press("ControlRight") || press("ShiftRight") || press("Numpad0");
    }
    int pi = padOf(p);
    if (pi >= 0 && pi < (int)I::pads.size()) {
      const auto& pd = I::pads[pi];
      if (std::fabs(pd.axes[1]) > 0.25f) o.ay = pd.axes[1];
      if (std::fabs(pd.axes[0]) > 0.25f) o.ax = pd.axes[0];
      if (pd.buttons[12]) o.ay = -1;
      if (pd.buttons[13]) o.ay = 1;
      if (pd.buttons[14]) o.ax = -1;
      if (pd.buttons[15]) o.ax = 1;
      for (int b : {0, 1, 2, 3, 4, 5}) if (pd.pressed.count(b)) o.call = true;
    }
    return o;
  }
  bool anyGo() {
    if (I::hit("confirm")) return true;
    for (auto& pd : I::pads) if (pd.pressed.count(0)) return true;
    return I::mouse.clicked;
  }
  void input(double) override {
    bool startBtn = false;
    for (auto& pd : I::pads) if (pd.pressed.count(9)) startBtn = true;
    if (mode == INTRO) {
      if (mt > 0.7f && (anyGo() || Test::autoplay)) { mode = TAKEOFF; mt = 0; A::sfx("crane_flock", 0.55f); A::sfx("crane_unison", 0.45f); }
      if (I::hit("back")) { A::sfx("back"); leave(); }
      return;
    }
    if (mode == DONE) { doneInput(); return; }
    if (pausedFlag) { pauseInput(startBtn); return; }
    if (I::pressed.count("Escape") || I::pressed.count("KeyP") || startBtn) { pausedFlag = true; pauseSel = 0; help = false; A::sfx("back"); A::ambience(0, "", 0); A::ambience(1, "", 0); return; }
  }
  void leave() {
    flying = false; pausedFlag = false;
    A::ambience(0, "", 0); A::ambience(1, "", 0);
    Main::setState("title");
  }
  void pauseInput(bool startBtn) {
    if (help) { if (I::hit("back") || I::hit("confirm") || I::mouse.clicked || startBtn) { help = false; A::sfx("back"); } return; }
    const int n = 3;
    if (I::hit("up")) { pauseSel = (pauseSel + n - 1) % n; A::sfx("move", 0.8f); }
    if (I::hit("down")) { pauseSel = (pauseSel + 1) % n; A::sfx("move", 0.8f); }
    int hi = -1;
    for (int i = 0; i < n; i++) if (UI::inRect(I::mouse.x, I::mouse.y, W / 2 - 220, 320 + i * 62.f - 26, 440, 52)) hi = i;
    if (I::mouse.moved && hi >= 0) pauseSel = hi;
    if (I::pressed.count("Escape") || I::pressed.count("KeyP") || startBtn) { pausedFlag = false; A::sfx("ok"); return; }
    if (!(I::hit("confirm") || (I::mouse.clicked && hi >= 0))) return;
    A::sfx("ok");
    if (pauseSel == 0) pausedFlag = false;
    else if (pauseSel == 1) help = true;
    else leave();
  }
  void doneInput() {
    if (mt < 1.2f) return;
    if (I::hit("left") || I::hit("right") || I::hit("up") || I::hit("down")) { doneSel = 1 - doneSel; A::sfx("move", 0.8f); }
    int hi = -1;
    for (int i = 0; i < 2; i++) if (UI::inRect(I::mouse.x, I::mouse.y, W / 2 - 330 + i * 340, 560, 320, 56)) hi = i;
    if (I::mouse.moved && hi >= 0) doneSel = hi;
    bool go = I::hit("confirm") || (I::mouse.clicked && hi >= 0) || (Test::autoplay && mt > 3);
    if (!go) return;
    A::sfx("ok");
    bool last = flight.leg == LEGS - 1;
    if (setup.journey && last) { flying = false; Main::setState("arrival"); return; }
    if (doneSel == 0) Main::setState("play");
    else leave();
  }

  /* ---------- the leg ---------- */
  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt; mt += dt; scene.t = t;
    for (auto& ts : toasts) ts.t += dt;
    toasts.erase(std::remove_if(toasts.begin(), toasts.end(), [](const Toast& x) { return x.t > 4.5f; }), toasts.end());
    if (pausedFlag) return;
    Gfx::fxUpdate(dt, flight.speed * (mode == FLY ? 1.f : 0.5f));
    Ctrl in[2];
    if (mode == FLY) {
      for (int p = 0; p < 2; p++) in[p] = (p < players && !Test::autoplay) ? read(p) : flight.autopilot(p);
      flight.step(dt, in, setup.pace);
      if (flight.done) { mode = LANDING; mt = 0; startY[0] = flight.c[0].y; startY[1] = flight.c[1].y; A::sfx("crane_duet", 0.55f); }
    } else if (mode == TAKEOFF) {
      // the flock runs a few steps and lifts off
      float k = U::clamp(mt / 3.2f, 0, 1), e = k * k * (3 - 2 * k);
      flight.speed = 135 * e;
      flight.step(dt, in, setup.pace, false);
      float g = flight.groundAt(flight.cam + 400) - 18;
      flight.c[0].y = U::lerp(g, 330, e); flight.c[1].y = U::lerp(g, 362, e);
      flight.c[0].x = U::lerp(420, 520, e); flight.c[1].x = U::lerp(330, 420, e);
      if (mt > 3.2f) { mode = FLY; mt = 0; toast(LEG[flight.leg].name, std::string("on to ") + LEG[flight.leg].place, Rgb(255, 244, 220)); }
    } else if (mode == LANDING) {
      // a long glide down to the resting place
      float k = U::clamp(mt / 4.5f, 0, 1), e = k * k * (3 - 2 * k);
      flight.speed = 135 * (1 - e);
      flight.step(dt, in, setup.pace, false);
      for (int i = 0; i < 2; i++) {
        float g = flight.groundAt(flight.cam + flight.c[i].x) - 18;
        flight.c[i].y = U::lerp(startY[i], g, e);
        flight.c[i].glide = 1;
      }
      // the whole flock glides down with them
      for (auto& m : flight.flock) {
        float g = flight.groundAt(flight.cam + m.x) - 18;
        m.y = mt > 4.0f ? g : U::lerp(m.y, g, std::min(1.f, dt * 2.5f * e));
      }
      if (mt > 4.6f) finishLeg();
    }
    notes();
    // nature sounds: wind high up, rain under storms
    float hi = U::clamp((flight.groundAt(flight.cam + flight.c[0].x) - flight.c[0].y) / 400, 0, 1);
    A::ambience(0, "amb_wind", 0.18f + 0.3f * hi);
    bool rain = flight.c[0].storm || flight.c[1].storm;
    for (const auto& th : flight.things) if (th.kind == T_STORM && std::fabs(th.x - flight.cam - W / 2) < W * 0.6f) rain = true;
    A::ambience(1, rain && mode == FLY ? "amb_rain" : "", 0.7f);
  }
  void finishLeg() {
    mode = DONE; mt = 0; doneSel = 0;
    int n = 0;
    for (auto& m : flight.flock) if (!m.leaving) n++;
    // records of the leg: the most cranes gathered
    char key[16]; std::snprintf(key, sizeof key, "leg%d", flight.leg);
    std::string old = Store::getStr(key, "");
    int oldJ = old.empty() ? -1 : std::atoi(old.c_str());
    time_t now = std::time(nullptr);
    char date[16]; std::strftime(date, sizeof date, "%d.%m.%Y", std::localtime(&now));
    std::string who = players == 2 ? UI::pairName() : UI::playerName(0);
    if (flight.joined > oldJ) Store::set(key, std::to_string(flight.joined) + "|" + std::to_string((int)flight.time) + "|" + who + "|" + date);
    if (setup.journey) {
      journey.flock = n; journey.joined += flight.joined; journey.lost += flight.lost; journey.time += flight.time;
      journey.leg = flight.leg + 1;
      journey.active = journey.leg < LEGS;
      if (journey.leg < LEGS) Store::set("journey", journey.save());
      else Store::set("journey", std::string());
    }
    A::sfx("land", 0.8f);
  }

  void notes() {
    for (auto& n : flight.notes) {
      float pan = (n.x - W / 2) / W;
      switch (n.kind) {
        case N_JOIN:
          A::sfx("crane_call" + std::to_string(U::randi(1, 6)), 0.38f, pan, U::rand(0.95f, 1.1f));
          A::sfx("join", 0.6f, pan);
          Gfx::burst(n.x, n.y, Rgb(255, 240, 190), 10, 70);
          Gfx::floatText(n.x, n.y - 30, "+1", Rgb(255, 236, 170));
          break;
        case N_BUMP:
          A::sfx("bump", 0.8f, pan);
          Gfx::feathers(n.x, n.y, 6);
          break;
        case N_LOST: toast("A crane took fright and turned back", "", Rgb(255, 210, 190)); break;
        case N_UNISON:
          A::sfx("crane_unison", 0.6f, pan);
          Gfx::burst(flight.c[0].x, flight.c[0].y, PCOL[0], 8, 50);
          Gfx::burst(flight.c[1].x, flight.c[1].y, PCOL[1], 8, 50);
          break;
        case N_CALL: A::sfx("crane_call" + std::to_string(n.who == 0 ? U::randi(1, 3) : U::randi(4, 6)), 0.55f, pan, n.who == 0 ? 1.04f : 0.96f); break;
        case N_THERMAL: if (n.who < players) A::sfx("thermal", 0.45f, pan); break;
        case N_STORM: if (n.who < players) A::sfx("thunder", 0.55f, pan); break;
        case N_TIRED:
          A::sfx("tired", 0.6f, pan);
          if (players == 2) toast(UI::playerName(n.who) + " is getting tired", "take turns at the front", PCOL[n.who]);
          else if (n.who == 0) toast("You are getting tired", "fall back – your partner takes the lead", PCOL[0]);
          break;
        case N_SWAP: A::sfx("swap", 0.5f, pan); break;
      }
    }
    flight.notes.clear();
  }

  /* ---------- drawing ---------- */
  void drawCranes(Canvas& ctx) {
    const LegDef& L = LEG[flight.leg];
    struct D { float y, depth; int kind, i; };
    std::vector<D> list;
    for (int i = 0; i < (int)flight.flock.size(); i++) list.push_back({flight.flock[i].y, flight.flock[i].depth, 0, i});
    for (int i = 0; i < 2; i++) list.push_back({flight.c[i].y, 1.0f, 1, i});
    std::stable_sort(list.begin(), list.end(), [](const D& a, const D& b) { return a.depth < b.depth; });
    bool ground = mode == INTRO || (mode == TAKEOFF && mt < 0.7f) || (mode == DONE) || (mode == LANDING && mt > 4.0f);
    for (auto& d : list) {
      if (d.kind == 0) {
        const Member& m = flight.flock[d.i];
        float h = 40 * m.depth;
        Rgb tn = mixc(L.tint, L.fog, (1 - m.depth) * 1.4f);
        float a = m.leaving ? std::max(0.f, 1 + m.x / 150) : 1;
        if (ground) Gfx::sprite(ctx, "cstand", m.x, m.y + 18, 62 * m.depth, false, a, tn);
        else Gfx::crane(ctx, m.x, m.y, h, m.phase, mode == LANDING ? 1.f : flight.c[flight.leader()].glide * 0.8f, a, U::clamp(m.vy / 700, -0.25f, 0.25f), tn);
      } else {
        const Crane& k = flight.c[d.i];
        if (ground) Gfx::sprite(ctx, "cstand", k.x, k.y + 18, 66, false, 1, L.tint);
        else if (mode == LANDING && mt > 2.8f) Gfx::sprite(ctx, "cland", k.x, k.y - 6, 60, false, 1, L.tint);
        else {
          float tilt = U::clamp(k.vy / 700, -0.28f, 0.28f) + (k.stun > 0 ? std::sin(k.stun * 18) * 0.35f : 0);
          Gfx::crane(ctx, k.x, k.y, 44, k.phase, k.glide, 1, tilt, L.tint);
        }
      }
    }
  }
  void markers(Canvas& ctx) {
    if (mode != FLY) return;
    for (int i = 0; i < 2; i++) {
      const Crane& k = flight.c[i];
      bool human = i < players;
      Rgb c = human ? PCOL[i] : Rgb(220, 220, 220);
      float x = k.x + 38, y = k.y - 30;
      ctx.save();
      // a small pointer above the head
      ctx.fillStyle(rgba(c.r, c.g, c.b, human ? 0.95f : 0.55f));
      ctx.strokeStyle("rgba(20,20,20,0.5)"); ctx.lineWidth(1.2f);
      ctx.beginPath(); ctx.moveTo(x - 6, y - 8); ctx.lineTo(x + 6, y - 8); ctx.lineTo(x, y); ctx.closePath(); ctx.fill(); ctx.stroke();
      // energy as an arc under the crane
      float e = k.energy;
      Rgb ec = e > 0.5f ? Rgb(150, 230, 120) : e > 0.25f ? Rgb(255, 214, 110) : Rgb(255, 130, 100);
      ctx.lineCap(BL_STROKE_CAP_ROUND);
      ctx.strokeStyle("rgba(0,0,0,0.3)"); ctx.lineWidth(4);
      ctx.beginPath(); ctx.arc(k.x - 8, k.y + 4, 30, 0.35f * U::PI, 0.65f * U::PI); ctx.stroke();
      ctx.strokeStyle(rgba(ec.r, ec.g, ec.b, 0.9f)); ctx.lineWidth(3);
      ctx.beginPath(); ctx.arc(k.x - 8, k.y + 4, 30, 0.65f * U::PI - 0.3f * U::PI * e, 0.65f * U::PI); ctx.stroke();
      if (k.callT > 0) {
        float a = k.callT / 0.8f;
        ctx.strokeStyle(rgba(c.r, c.g, c.b, a * 0.8f)); ctx.lineWidth(2);
        for (int r = 0; r < 2; r++) { ctx.beginPath(); ctx.arc(k.x + 36, k.y - 12, 16 + (1 - a) * 50 + r * 14, -0.7f, 0.7f); ctx.stroke(); }
      }
      ctx.restore();
    }
  }
  void topBar(Canvas& ctx) {
    const LegDef& L = LEG[flight.leg];
    ctx.fillStyle(linear(0, 0, 0, 54).stop(0, "rgba(16,20,28,0.62)").stop(1, "rgba(16,20,28,0.0)"));
    ctx.fillRect(0, 0, W, 64);
    UI::title(ctx, L.name, 24, 26, 32, "#fffaf0", Align::Left);
    // the route: six legs from Rügen to Extremadura
    float x0 = 380, x1 = 900, y = 26;
    ctx.save();
    ctx.strokeStyle("rgba(255,255,255,0.35)"); ctx.lineWidth(3); ctx.lineCap(BL_STROKE_CAP_ROUND);
    ctx.beginPath(); ctx.moveTo(x0, y); ctx.lineTo(x1, y); ctx.stroke();
    float pos = (flight.leg + flight.progress()) / LEGS;
    ctx.strokeStyle("#ffe8b0"); ctx.beginPath(); ctx.moveTo(x0, y); ctx.lineTo(U::lerp(x0, x1, pos), y); ctx.stroke();
    for (int i = 0; i <= LEGS; i++) {
      float x = U::lerp(x0, x1, (float)i / LEGS);
      ctx.fillStyle(i <= flight.leg ? "#ffe8b0" : "rgba(255,255,255,0.5)");
      ctx.beginPath(); ctx.arc(x, y, i == flight.leg + 1 ? 5.5f : 4, 0, U::TAU); ctx.fill();
    }
    ctx.restore();
    Gfx::crane(ctx, U::lerp(x0, x1, pos) + 4, y - 2, 12, std::fmod(t * 1.1f, 1.f), 0);
    UI::text(ctx, "Rügen", x0, y + 18, 12, "#e8e0d0", Align::Center, 700);
    UI::text(ctx, "Extremadura", x1, y + 18, 12, "#e8e0d0", Align::Center, 700);
    // the flock
    int n = 0;
    for (auto& m : flight.flock) if (!m.leaving) n++;
    Gfx::crane(ctx, 1010, 28, 16, std::fmod(t * 1.1f + 0.3f, 1.f), 0);
    UI::text(ctx, std::to_string(n + 2), 1040, 27, 26, "#ffffff", Align::Left, 800);
    UI::text(ctx, "cranes", 1084, 29, 15, "#e8e0d0", Align::Left, 700);
    // the wind at the leader's height
    float w = flight.windAt(flight.c[flight.leader()].y, flight.cam + flight.c[flight.leader()].x);
    std::string ws = std::fabs(w) < 6 ? "calm air" : w > 0 ? "tailwind" : "headwind";
    UI::text(ctx, (w > 6 ? "» " : w < -6 ? "« " : "") + ws, W - 24, 27, 16, w > 6 ? "#c8f0a0" : w < -6 ? "#ffc0a0" : "#e8e0d0", Align::Right, 800);
  }
  void bottomInfo(Canvas& ctx) {
    if (mode != FLY) return;
    for (int i = 0; i < players; i++) {
      const Crane& k = flight.c[i];
      float x = i == 0 ? 24 : W - 24;
      Align al = i == 0 ? Align::Left : Align::Right;
      std::string st = k.stun > 0 ? "bumped!" : k.lead ? (k.energy < 0.3f ? "leading – tired, fall back!" : "leading") : k.draft ? "resting in the slipstream" : k.thermal ? "rising in warm air" : "flying";
      if (k.storm) st = "in the rain – climb out";
      ctx.save();
      ctx.fillStyle("rgba(16,20,28,0.45)"); ctx.beginPath(); ctx.roundRect(i == 0 ? 12 : W - 332, H - 58, 320, 46, 12); ctx.fill();
      ctx.restore();
      UI::text(ctx, players == 1 ? std::string("you") : UI::playerName(i), x, H - 44, 16, PHEX[i], al, 800);
      UI::text(ctx, st, x, H - 24, 14, "#ffffff", al, 700);
      // energy bar
      float bx = i == 0 ? 150 : W - 150 - 160;
      ctx.fillStyle("rgba(255,255,255,0.15)"); ctx.beginPath(); ctx.roundRect(bx, H - 50, 160, 9, 4.5f); ctx.fill();
      Rgb ec = k.energy > 0.5f ? Rgb(150, 230, 120) : k.energy > 0.25f ? Rgb(255, 214, 110) : Rgb(255, 130, 100);
      ctx.fillStyle(rgba(ec.r, ec.g, ec.b, 0.95f)); ctx.beginPath(); ctx.roundRect(bx, H - 50, std::max(9.f, 160 * k.energy), 9, 4.5f); ctx.fill();
    }
    if (players == 1) {
      const Crane& k = flight.c[1];
      ctx.fillStyle("rgba(16,20,28,0.4)"); ctx.beginPath(); ctx.roundRect(W - 232, H - 46, 220, 34, 10); ctx.fill();
      UI::text(ctx, std::string("partner · ") + (k.lead ? "leading" : k.draft ? "resting" : "flying"), W - 24, H - 29, 14, "#e8e8e8", Align::Right, 700);
    }
  }
  void toastsDraw(Canvas& ctx) {
    float y = 86;
    for (auto& ts : toasts) {
      float a = std::min({1.f, ts.t / 0.3f, (4.5f - ts.t) / 0.8f});
      if (a <= 0) continue;
      ctx.save(); ctx.globalAlpha(a);
      ctx.font(700, 34, Family::Display);
      float w = std::max((float)ctx.measureText(ts.text) + 60, 300.f);
      if (!ts.sub.empty()) { ctx.font(700, 17, Family::Sans); w = std::max(w, (float)ctx.measureText(ts.sub) + 60); }
      float h = ts.sub.empty() ? 50 : 74;
      ctx.fillStyle(rgba(16, 20, 28, 0.55f)); ctx.beginPath(); ctx.roundRect(W / 2 - w / 2, y - 12, w, h, 16); ctx.fill();
      UI::title(ctx, ts.text, W / 2, y + 13, 32, hex(ts.col).c_str());
      if (!ts.sub.empty()) UI::text(ctx, ts.sub, W / 2, y + 44, 16, "#fff4e0", Align::Center, 700);
      ctx.restore();
      y += h + 8;
    }
  }
  void introDraw(Canvas& ctx) {
    const LegDef& L = LEG[flight.leg];
    float a = std::min(1.f, mt / 0.5f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle("rgba(10,14,20,0.35)"); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 430, 110, 860, 420, 0.75f);
    char b[64]; std::snprintf(b, sizeof b, "Leg %d of %d", flight.leg + 1, LEGS);
    UI::text(ctx, b, W / 2, 146, 17, "#e8dcc4", Align::Center, 700);
    UI::title(ctx, L.name, W / 2, 190, 58, "#fff6e4");
    UI::text(ctx, std::string("to ") + L.place, W / 2, 238, 20, "#ffe8b0", Align::Center, 800);
    UI::wrap(ctx, L.fact, W / 2, 284, 760, 26, 18, "#f2eadc", Align::Center);
    UI::wrap(ctx, TIP[flight.leg], W / 2, 350, 760, 26, 18, "#d8f0c0", Align::Center);
    std::string keys = players == 2 ? "Crane 1: W A S D, call with Space   ·   Crane 2: arrows, call with Enter" : "W A S D or arrows to fly, Space or Enter to call";
    UI::text(ctx, keys, W / 2, 438, 15, "#d8cfbe", Align::Center, 700);
    char fb[64]; std::snprintf(fb, sizeof fb, "the flock: %d cranes", (int)flight.flock.size() + 2);
    UI::text(ctx, fb, W / 2, 466, 15, "#d8cfbe", Align::Center, 700);
    ctx.globalAlpha(a * (0.6f + 0.4f * std::sin(t * 3)));
    UI::text(ctx, "Space, Enter or A: take off", W / 2, 500, 20, "#ffffff", Align::Center, 800);
    ctx.restore();
  }
  void doneDraw(Canvas& ctx) {
    float a = std::min(1.f, mt / 0.8f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle("rgba(10,14,20,0.4)"); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 420, 120, 840, 520, 0.75f);
    const LegDef& L = LEG[flight.leg];
    UI::text(ctx, "The flock rests at", W / 2, 160, 19, "#e8dcc4", Align::Center, 700);
    UI::title(ctx, L.place, W / 2, 204, 50, "#fff6e4");
    int n = 0;
    for (auto& m : flight.flock) if (!m.leaving) n++;
    char b[3][96];
    std::snprintf(b[0], sizeof b[0], "%d cranes in the flock", n + 2);
    std::snprintf(b[1], sizeof b[1], "%d lonely %s joined on the way%s", flight.joined, flight.joined == 1 ? "crane" : "cranes",
                  flight.lost ? (", " + std::to_string(flight.lost) + " turned back").c_str() : "");
    int bumps = flight.c[0].bumps + (players == 2 ? flight.c[1].bumps : 0);
    std::snprintf(b[2], sizeof b[2], "%d:%02d in the air  ·  %d %s", (int)flight.time / 60, (int)flight.time % 60, bumps, bumps == 1 ? "bump" : "bumps");
    UI::text(ctx, b[0], W / 2, 280, 30, "#ffffff", Align::Center, 800);
    UI::text(ctx, b[1], W / 2, 324, 20, "#ffe8b0", Align::Center, 700);
    UI::text(ctx, b[2], W / 2, 358, 18, "#e8dcc4", Align::Center, 700);
    bool last = flight.leg == LEGS - 1;
    if (!last && setup.journey) {
      UI::text(ctx, "next:", W / 2, 420, 16, "#d8cfbe", Align::Center, 700);
      UI::title(ctx, LEG[flight.leg + 1].name, W / 2, 456, 36, "#ffe8b0");
    } else if (last) UI::wrap(ctx, "The long way is behind you. In the dehesa there are acorns, mild air and a whole winter to rest.", W / 2, 430, 700, 26, 19, "#f2eadc", Align::Center);
    std::string bt[2] = {setup.journey ? (last ? "ARRIVE" : "FLY ON") : "FLY AGAIN", setup.journey ? "REST (MAIN MENU)" : "MAIN MENU"};
    for (int i = 0; i < 2; i++) {
      if (setup.journey && last && i == 1) continue;
      float x = setup.journey && last ? W / 2 - 160 : W / 2 - 330 + i * 340;
      bool sel = doneSel == i || (setup.journey && last);
      ctx.fillStyle(sel ? rgba(255, 214, 150, 0.4f + 0.08f * std::sin(t * 4)) : rgba(20, 18, 14, 0.5f)); ctx.beginPath(); ctx.roundRect(x, 560, 320, 56, 28); ctx.fill();
      UI::text(ctx, bt[i], x + 160, 588, sel ? 26 : 23, "#ffffff", Align::Center, 800);
    }
    if (setup.journey && !last) UI::text(ctx, "the journey is saved – CONTINUE in the main menu flies on from here", W / 2, 626 + 6, 14, "#c9bfae", Align::Center, 600);
    ctx.restore();
  }
  void pauseDraw(Canvas& ctx) {
    ctx.fillStyle("rgba(10,12,16,0.6)"); ctx.fillRect(0, 0, W, H);
    if (help) {
      UI::panel(ctx, 140, 90, W - 280, 540, 0.8f);
      UI::title(ctx, "How to fly", W / 2, 136, 48);
      const char* rows[] = {"Up and down: climb (it tires) or glide down. Forward and back: change places in the flock.",
                            "The crane at the front leads and tires; the one right behind it rests in its slipstream. Take turns.",
                            "Rising warm air (golden shimmer) lifts you and rests you. High up the wind is often behind you.",
                            "Rain clouds push you down. Pass wind turbines and power lines above or below.",
                            "Fly close to lonely cranes or call them. Calling together carries twice as far.",
                            "Crane 1: W A S D, call: Space · Crane 2: arrows, call: Enter · gamepad: stick, any button calls"};
      float y = 196;
      for (auto r : rows) y = UI::wrap(ctx, r, W / 2, y, W - 360, 26, 18, "#f2eadc", Align::Center) + 12;
      UI::text(ctx, "any button: back", W / 2, 600, 16, "#c9bfae", Align::Center, 600);
      return;
    }
    UI::title(ctx, "Pause", W / 2, 220, 64);
    static const char* ITEMS[3] = {"FLY ON", "HOW TO FLY", "MAIN MENU"};
    for (int i = 0; i < 3; i++) {
      float y = 320 + i * 62.f;
      if (i == pauseSel) { ctx.fillStyle(rgba(255, 214, 150, 0.32f + 0.08f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(W / 2 - 220, y - 26, 440, 52, 26); ctx.fill(); }
      UI::text(ctx, ITEMS[i], W / 2, y, i == pauseSel ? 28 : 25, i == pauseSel ? "#ffffff" : "#efe6d4", Align::Center, 800);
    }
    UI::text(ctx, setup.journey ? "the journey is saved at every resting place; this leg starts again next time" : "", W / 2, 560, 16, "#d8cfbe", Align::Center, 600);
  }

  void draw(Canvas& ctx) override {
    PROF("draw");
    const Flight& f = flight;
    const LegDef& L = LEG[f.leg];
    Gfx::panorama(ctx, L.painting, f.progress());
    scene.clouds(ctx, f, 0.12f, 0.75f, false);
    scene.hills(ctx, f, 0.25f, 46, 0.42f, L.fog);
    scene.hills(ctx, f, 0.5f, 18, 0.6f, mixc(L.fog, Rgb(60, 70, 60), 0.35f));
    for (const auto& th : f.things) {
      if (th.x - f.cam > W + 400) break;
      if (th.kind == T_THERMAL) scene.thermal(ctx, f, th);
    }
    scene.ground(ctx, f);
    scene.props(ctx, f);
    for (const auto& th : f.things) {
      if (th.x - f.cam < -600) continue;
      if (th.x - f.cam > W + 600) break;
      if (th.kind == T_LINE) scene.line(ctx, f, th);
      if (th.kind == T_TURBINE) scene.turbine(ctx, f, th);
      if (th.kind == T_STRAGGLER) scene.straggler(ctx, f, th);
    }
    drawCranes(ctx);
    for (const auto& th : f.things) {
      if (th.x - f.cam < -600) continue;
      if (th.x - f.cam > W + 600) break;
      if (th.kind == T_STORM) scene.storm(ctx, f, th);
    }
    markers(ctx);
    Gfx::fxDraw(ctx);
    topBar(ctx);
    bottomInfo(ctx);
    toastsDraw(ctx);
    if (mode == INTRO) introDraw(ctx);
    if (mode == DONE) doneDraw(ctx);
    if (pausedFlag) pauseDraw(ctx);
  }
};

/* ---------- the arrival in Extremadura ---------- */
struct Arrival : State {
  float t = 0;
  bool recorded = false;
  int best = 0;
  void enter(const Arg&) override {
    t = 0; recorded = false;
    A::playSong("finale", 1.5f, false);
    A::ambience(0, "amb_dehesa", 0.5f); A::ambience(1, "", 0);
    Main::setCursor(true);
    // the record of whole journeys: the biggest flock that arrived
    std::string old = Store::getStr("jrec", "");
    best = old.empty() ? 0 : std::atoi(old.c_str());
    if (journey.flock + 2 > best) {
      time_t now = std::time(nullptr);
      char date[16]; std::strftime(date, sizeof date, "%d.%m.%Y", std::localtime(&now));
      Store::set("jrec", std::to_string(journey.flock + 2) + "|" + std::to_string((int)journey.time) + "|" + (setup.players == 2 ? UI::pairName() : UI::playerName(0)) + "|" + PACE_NAME[setup.pace] + "|" + date);
      recorded = true;
    }
    A::sfx("crane_flock", 0.9f);
  }
  void input(double) override {
    if (t > 2 && (I::hit("confirm") || I::hit("back") || I::mouse.clicked)) { A::sfx("ok"); A::ambience(0, "", 0); Main::setState("title"); }
  }
  void update(double dt) override { t += (float)dt; if (t > 1 && std::fmod(t, 9.f) < (float)dt) A::sfx("crane_call" + std::to_string(U::randi(1, 6)), 0.5f, U::rand(-0.6f, 0.6f)); }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, "arrival", t);
    ctx.fillStyle(linear(0, 0, 0, H).stop(0, "rgba(20,16,10,0.28)").stop(0.4, "rgba(20,16,10,0.05)").stop(1, "rgba(20,16,10,0.4)"));
    ctx.fillRect(0, 0, W, H);
    float a = U::clamp(t / 1.5f, 0, 1);
    ctx.save(); ctx.globalAlpha(a);
    UI::title(ctx, "Arrived in Extremadura", W / 2, 90, 72, "#fff8ec");
    char b[200];
    std::snprintf(b, sizeof b, "%s brought %d cranes all the way from Rügen", setup.players == 2 ? UI::pairName().c_str() : UI::playerName(0).c_str(), journey.flock + 2);
    UI::text(ctx, b, W / 2, 156, 26, "#fff2dc", Align::Center, 800);
    char c2[160];
    std::snprintf(c2, sizeof c2, "%d joined on the way  ·  %d turned back  ·  %d:%02d in the air  ·  %s", journey.joined, journey.lost, (int)journey.time / 60, (int)journey.time % 60, PACE_NAME[setup.pace]);
    UI::text(ctx, c2, W / 2, 194, 18, "#f4ead8", Align::Center, 700);
    if (recorded) UI::text(ctx, "the biggest flock that ever arrived!", W / 2, 228, 18, "#ffe08c", Align::Center, 800);
    ctx.restore();
    if (t > 2) { ctx.save(); ctx.globalAlpha(0.6f + 0.4f * std::sin(t * 3)); UI::text(ctx, "any button: main menu", W / 2, H - 30, 16, "#ffffff", Align::Center, 700); ctx.restore(); }
  }
};

void initPlay() {
  registerState("play", new Play());
  registerState("arrival", new Arrival());
  Test::info = [] {
    char b[200];
    int n = 0;
    for (auto& m : flight.flock) if (!m.leaving) n++;
    std::snprintf(b, sizeof b, "leg %d %.0f%%, flock %d (+%d -%d), energy %.2f %.2f, lead %d", flight.leg + 1, flight.progress() * 100, n + 2, flight.joined, flight.lost, flight.c[0].energy, flight.c[1].energy, flight.leader());
    return std::string(b);
  };
}
}  // namespace CJ
