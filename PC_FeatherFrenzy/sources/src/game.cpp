// FEATHER FRENZY (native): one hunting round – camera and parallax, grouse, props, movers, shooting, effects and HUD
// (js/game.js).
#include <algorithm>
#include <map>
#include <optional>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"

namespace FF {
namespace I = Input;

namespace G {
static const float ROUND = 90;
static const int MAG = 8;
// height of each hiding place (at scale 1): peeking grouse show their head above it
static float coverTop(const Str& c) {
  static const std::map<Str, float> T = {{"bush", 70}, {"heather", 67}, {"rock", 64}, {"wall", 48}, {"hay", 96}, {"bale", 56}, {"stump", 60}, {"reeds", 70},
    {"crate", 70}, {"barrel", 72}, {"igloo", 80}, {"drift", 62}, {"chimney", 46}, {"battlement", 34}, {"well", 56}, {"pumpkins", 60}};
  auto it = T.find(c);
  return it == T.end() || it->second == 0 ? 60 : it->second;
}

struct Bird {
  Str kind;  // fly, walk, peek, chute
  int l = 0;
  float x = 0, y = 0, base = 0, vx = 0, vy = 0;
  int dir = 1;
  float t = 0, s = 1, amp = 0, fr = 0, turnT = 99, climb = 0, stepT = 0;
  bool golden = false;
  Str skin = "brown";
  int prop = -1;
  float y0 = 0, y1 = 0, pt = 0, stay = 0;
  bool dead = false, landed = false, gone = false;
  float rot = 0, vr = 0, fade = 0;
};
struct Part {
  Str kind;
  int l = 0;
  float x = 0, y = 0, vx = 0, vy = 0, grav = 400, life = 1, max = 1, a = 0, va = 0, ph = 0, s = 1, r = 3;
  BLRgba32 col{0};
};
struct Text { Str s; float x, y, t; const char* col; };
struct Plane { float x, y; int dir; float t; bool hit; float eng; };
struct Flyby { float x, y; int dir; float t; };
struct Star { float x, y, t; };
struct Balloon { float x, y, vx; bool popped; float t, fall; };
struct Boat { float x; int dir; float y; bool hasBird; float birdT, t; };
struct GBird { float t, stay; };
struct Gondola { float x; std::optional<GBird> bird; float birdT; };
struct Flake { float x, y, v, r, ph; const char* col; };

int idx = 0;
float t = 0, time = ROUND, countdown = 2.4f, endT = 0, score_ = 0, shake = 0, flash = 0, cam = RANGE / 2, camV = 0, cool = 0, reloadT = 0, emptyHint = 0;
bool over = false, done = false, goSaid = false;
int shots = 0, hits = 0, ammo = MAG;
bool reloading = false;
Stats stats;
static std::vector<std::shared_ptr<Bird>> birds;
static std::vector<Part> parts;
static std::vector<Text> texts;
static std::vector<Flake> weather;
static std::vector<Prop> props;
static float spawnT = 0, flybyT = 0, planeT = 0, starT = 0, balloonT = 0;
static std::optional<Plane> plane;
static std::optional<Flyby> flyby;
static std::optional<Star> star;
static std::optional<Balloon> balloon;
static std::optional<Boat> boat;
static std::vector<Gondola> gondolas;
static bool hasGondolas = false;
const Level& L() { return LEVELS[idx]; }

/* ---------- cached layer pictures ---------- */
static std::map<int, Pics> cache;
const Pics& layers(int level, double k) {
  auto it = cache.find(level);
  if (it != cache.end() && it->second.k == k) return it->second;
  Pics& P = cache[level];
  P.k = k;
  const Level& lv = LEVELS[level];
  for (int i = 0; i < 3; i++) {
    auto im = std::make_unique<Img>();
    int w = layerWidth(i);
    im->img.create((int)std::lround(w * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
    im->w = (float)w; im->h = H;
    Canvas g;
    g.begin(im->img, k, 0);
    g.c.clear_all();
    lv.paint[i](g, (float)w);
    g.end();
    P.l[i] = std::move(im);
  }
  // the rows worth drawing: not the empty ones on top, not those that a nearer layer hides on its whole width
  int hidden = (int)std::lround(H * k);
  for (int i = 2; i >= 0; i--) {
    BLImageData d;
    P.l[i]->img.get_data(&d);
    auto row = [&](int y) { return (const uint32_t*)((const uint8_t*)d.pixel_data + (intptr_t)y * d.stride); };
    auto empty = [&](int y) { const uint32_t* p = row(y); return std::all_of(p, p + d.size.w, [](uint32_t v) { return v == 0; }); };
    auto solid = [&](int y) { const uint32_t* p = row(y); return std::all_of(p, p + d.size.w, [](uint32_t v) { return v >> 24 == 255; }); };
    int a = 0, b = d.size.h;
    while (a < d.size.h && empty(a)) a++;
    while (b > a && solid(b - 1)) b--;
    P.from[i] = a; P.to[i] = std::max(a, hidden);
    hidden = std::min(hidden, b);
  }
  return P;
}
void drawLayer(Canvas& c, const Pics& p, int l, float sx) {
  double k = p.k;  // the source rectangle is given in pixels of the picture
  int a = p.from[l], n = p.to[l] - a;
  if (n > 0) c.drawImage(*p.l[l], sx * k, a, W * k, n, 0, a / k, W, n / k);
}
// the browser keeps every level it has painted; here only the menu backdrop (level 1) and the one being played stay
void dropLayers(int keep) {
  for (auto it = cache.begin(); it != cache.end();) { if (it->first != 0 && it->first != keep) it = cache.erase(it); else ++it; }
}

/* ---------- coordinates ---------- */
static float off(int l) { return cam * PAR[l]; }
static float toScreen(int l, float x) { return x - off(l); }
static float layerW(int l) { return (float)layerWidth(l); }

static Balloon newBalloon() { return {U::rand(300, layerW(1) - 300), U::rand(170, 230), pm1() * U::rand(14, 22), false, U::rand(9), 0}; }

/* ---------- grouse ---------- */
static const float BANDS[3][2] = {{90, 320}, {80, 390}, {70, 430}};
static void spawnFlyer(bool anywhere) {
  const Level& lv = L();
  float r = U::random();
  int l = r < lv.mix[0] ? 0 : r < lv.mix[0] + lv.mix[1] ? 1 : 2;
  bool golden = U::random() < lv.golden;
  if (golden) l = 1;
  float lw = layerW(l), o = off(l);
  float x, dir;
  if (anywhere) { x = U::rand(o - 200, o + W + 200); dir = pm1(); }
  else if (U::random() < 0.7f) { dir = pm1(); x = dir > 0 ? o - U::rand(60, 260) : o + W + U::rand(60, 260); }
  else { dir = pm1(); x = dir > 0 ? -60 : lw + 60; }
  float spd[3] = {U::rand(55, 95), U::rand(95, 150), U::rand(140, 215)};
  float sp = spd[l] * lv.speed * (golden ? 1.7f : 1);
  auto b = std::make_shared<Bird>();
  b->kind = "fly"; b->l = l; b->x = x; b->y = U::rand(BANDS[l][0], BANDS[l][1]); b->vx = sp * dir; b->dir = (int)dir; b->t = U::rand(9);
  b->s = SCALE[l] * U::rand(0.92f, 1.08f); b->amp = U::rand(8, 28); b->fr = U::rand(1, 2.4f); b->golden = golden; b->skin = golden ? "gold" : lv.skin; b->turnT = U::rand(4, 12);
  b->base = b->y;
  birds.push_back(b);
}
static void spawnWalker() {
  const Level& lv = L();
  std::vector<int> opts;
  for (int l : {1, 2}) if (lv.ground[l]) opts.push_back(l);
  if (opts.empty()) return;
  int l = U::pick(opts);
  float s = SCALE[l];
  auto b = std::make_shared<Bird>();
  b->kind = "walk"; b->l = l; b->x = U::rand(100, layerW(l) - 100); b->y = lv.ground[l] - 42 * s; b->vx = 0; b->dir = (int)pm1(); b->t = U::rand(9); b->s = s; b->skin = lv.skin; b->stepT = U::rand(1, 3);
  birds.push_back(b);
}
static void takeOff(Bird& b) {
  static const float V[3] = {0, 140, 200};
  b.kind = "fly"; b.base = b.y - 60; b.amp = 14; b.fr = 2; b.vx = b.dir * V[b.l] * L().speed; b.climb = 1; b.turnT = 99;
  A::sfx("flap");
}

/* ---------- setup ---------- */
void start(int i) {
  idx = i;
  const Level& lv = L();
  dropLayers(i);
  layers(i);
  cam = RANGE / 2; camV = 0;
  t = 0; time = ROUND; countdown = 2.4f; over = false; endT = 0; done = false; goSaid = false;
  score_ = 0; shots = 0; hits = 0; ammo = MAG; reloading = false; reloadT = 0; cool = 0; emptyHint = 0;
  stats = Stats();
  birds.clear(); parts.clear(); texts.clear(); weather.clear();
  props = lv.props;
  for (auto& p : props) { p.timer = U::rand(1, 6); p.cool = 0; p.done = false; p.hitT = 0; p.ang = 0; p.spin = 0; p.peeker = false; }
  spawnT = 0; flybyT = U::rand(12, 20); planeT = U::rand(8, 16); starT = U::rand(6, 12);
  plane.reset(); flyby.reset(); star.reset();
  balloon.reset(); if (lv.balloon) balloon = newBalloon();
  balloonT = 0;
  boat.reset(); if (lv.boat) boat = Boat{lv.boatX0, 1, lv.boatY, true, 0, 0};
  gondolas.clear(); hasGondolas = lv.gondolas;
  if (lv.gondolas) for (int k = 0; k < lv.gondN; k++) gondolas.push_back({(float)k / lv.gondN * layerW(1), std::nullopt, U::rand(2, 8)});
  shake = 0; flash = 0;
  for (int k = 0; k < lv.walkers; k++) spawnWalker();
  for (int k = 0; k < 3; k++) spawnFlyer(true);
  static const char* LEAF[4] = {"#c8602a", "#e8a030", "#a8402a", "#d8c040"};
  if (lv.weather == "snow") for (int k = 0; k < 140; k++) weather.push_back({U::rand(W), U::rand(H), U::rand(30, 70), U::rand(1.5f, 3.5f), U::rand(9), nullptr});
  if (lv.weather == "leaves") for (int k = 0; k < 26; k++) weather.push_back({U::rand(W), U::rand(H), U::rand(30, 60), U::rand(5, 9), U::rand(9), LEAF[std::min(3, (int)(U::random() * 4))]});
  A::playSong(lv.song);
}

/* ---------- update ---------- */
static void scroll(float dt);
static void updateBirds(float dt);
static void updateProps(float dt);
static void updateMovers(float dt);
static void splash(float x, float y, float s);
void update(float dt) {
  const Level& lv = L();
  t += dt;
  if (shake > 0) shake = std::max(0.f, shake - dt * 30);
  if (flash > 0) flash = std::max(0.f, flash - dt * 6);
  if (emptyHint > 0) emptyHint -= dt;
  scroll(dt);
  if (countdown > 0) {
    float before = std::ceil(countdown - 0.4f);
    countdown -= dt;
    float after = std::ceil(countdown - 0.4f);
    if (after != before && after > 0) A::sfx("tick");
    if (countdown <= 0.4f && !goSaid) { goSaid = true; A::sfx("go"); A::SayOpt o; o.force = true; A::say("Go!", o); }
  } else if (!over) {
    float before = std::ceil(time);
    time -= dt;
    if (time <= 10 && std::ceil(time) != before && time > 0) A::sfx("tick");
    if (time <= 0) { time = 0; over = true; endT = 0; A::sfx("timeup"); A::SayOpt o; o.force = true; A::say("Time's up!", o); A::stopMusic(); }
  } else {
    endT += dt;
    if (endT > 2.4f) done = true;
  }
  if (cool > 0) cool -= dt;
  // reloading: one shell after the other, then the pump
  if (reloading) {
    reloadT += dt;
    if (reloadT >= 0.085f) { reloadT = 0; if (ammo < MAG) { ammo++; A::sfx("shell"); } else { reloading = false; A::sfx("pump"); cool = 0.15f; } }
  }
  // spawning
  if (!over) {
    int fl = 0, wk = 0;
    for (auto& b : birds) if (!b->dead) { if (b->kind == "fly") fl++; else if (b->kind == "walk") wk++; }
    spawnT -= dt;
    if (fl < lv.active && spawnT <= 0) { spawnFlyer(false); spawnT = U::rand(0.25f, 0.9f); }
    if (wk < lv.walkers && U::random() < dt * 0.15f) spawnWalker();
    flybyT -= dt;
    if (flybyT <= 0 && !flyby) { flybyT = U::rand(16, 28); int dir = (int)pm1(); flyby = Flyby{dir > 0 ? -260.f : W + 260, U::rand(260, 470), dir, 0}; A::sfx("whoosh"); A::sfx("squawk"); }
    if (!lv.plane.empty()) { planeT -= dt; if (planeT <= 0 && !plane) { planeT = U::rand(26, 38); int dir = (int)pm1(); plane = Plane{dir > 0 ? -400.f : layerW(0) + 400, U::rand(110, 170), dir, 0, false, 0}; } }
    if (lv.stars) { starT -= dt; if (starT <= 0 && !star) { starT = U::rand(10, 18); star = Star{U::rand(off(0) + 200, off(0) + W), U::rand(40, 160), 0}; } }
    if (lv.balloon && !balloon) { balloonT -= dt; if (balloonT <= 0) balloon = newBalloon(); }
  }
  updateBirds(dt);
  updateProps(dt);
  updateMovers(dt);
  // particles and texts
  for (auto& p : parts) {
    p.life -= dt;
    if (p.kind == "feather") {
      p.vy = std::min(p.vy + 160 * dt, 50.f); p.vx *= 1 - dt * 2;
      p.x += (p.vx + std::sin(t * 4 + p.ph) * 30) * dt; p.y += p.vy * dt; p.a += p.va * dt;
    } else { p.vy += p.grav * dt; p.x += p.vx * dt; p.y += p.vy * dt; p.a += p.va * dt; }
  }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
  for (auto& tx : texts) tx.t += dt;
  texts.erase(std::remove_if(texts.begin(), texts.end(), [](const Text& x) { return x.t >= 1.3f; }), texts.end());
  for (auto& w : weather) {
    if (lv.weather == "snow") { w.y += w.v * dt; w.x += std::sin(t + w.ph) * 20 * dt - camV * 0.3f * dt; }
    else { w.y += w.v * dt; w.x += (std::sin(t * 1.3f + w.ph) * 50 - camV * 0.5f) * dt; w.ph += dt; }
    if (w.y > H + 10) { w.y = -10; w.x = U::rand(W); }
    if (w.x < -20) w.x += W + 40;
    if (w.x > W + 20) w.x -= W + 40;
  }
}

static void scroll(float dt) {
  auto& m = I::mouse;
  float v = 0;
  const float zone = 110;
  if (m.inside && I::lastDevice != "keyboard") {
    if (m.x < zone) v = -(1 - std::max(0.f, m.x) / zone) * 1500;
    else if (m.x > W - zone) v = (1 - std::max(0.f, W - m.x) / zone) * 1500;
  }
  if (I::lastDevice == "keyboard" || I::lastDevice == "pad") {
    if (m.x < 70) v = -900; else if (m.x > W - 70) v = 900;
  }
  if (I::held("scrollL")) v = -1100;
  if (I::held("scrollR")) v = 1100;
  if (I::pad.rx) v = I::pad.rx * 1300;
  v *= ::Main::scrollSpeed;
  camV = U::lerp(camV, v, std::min(1.f, dt * 10));
  float c0 = cam;
  cam = U::clamp(cam + camV * dt, 0, RANGE);
  camV = (cam - c0) / std::max(dt, 1e-4f);
}

static void updateBirds(float dt) {
  const Level& lv = L();
  for (auto& bp : birds) {
    Bird& b = *bp;
    b.t += dt;
    if (b.dead) {
      b.vy += 700 * dt; b.y += b.vy * dt; b.x += b.vx * dt; b.vx *= 1 - dt; b.rot += b.vr * dt;
      float gy = b.l == 1 && lv.water ? lv.water + 30 : lv.ground[b.l] ? lv.ground[b.l] - 20 * b.s : H + 200;
      if (b.y > gy && !b.landed) {
        b.landed = true; b.y = gy; b.vy = 0; b.vx = 0; b.vr = 0;
        if (b.l == 1 && lv.water) { splash(toScreen(b.l, b.x), gy, b.s); b.gone = true; }
        else A::sfx("thud");
      }
      if (b.landed) { b.fade += dt; if (b.fade > 1.6f) b.gone = true; }
      if (b.y > H + 150) b.gone = true;
      continue;
    }
    if (b.kind == "fly") {
      b.x += b.vx * dt;
      // the browser tests "if (b.climb)", which stays true once the timer has run below zero, so that a startled or
      // flushed grouse climbs on until it has left the screen; here it climbs for the time it was given
      if (b.climb > 0) { b.base -= 80 * dt; b.climb -= dt; }
      b.y = b.base + std::sin(b.t * b.fr) * b.amp;
      b.turnT -= dt;
      if (b.turnT <= 0 && !over) {
        b.turnT = U::rand(5, 12);
        if (U::random() < 0.35f) b.vx = -b.vx;
        else b.base = U::clamp(b.base + U::rand(-60, 60), BANDS[b.l][0], BANDS[b.l][1]);
      }
      b.dir = b.vx > 0 ? 1 : -1;
      if (b.x < -400 || b.x > layerW(b.l) + 400) b.gone = true;
    } else if (b.kind == "walk") {
      b.stepT -= dt;
      if (b.stepT <= 0) {
        b.stepT = U::rand(1, 3.5f);
        b.vx = U::random() < 0.4f ? 0 : pm1() * U::rand(14, 30) * b.s;
        if (b.vx) b.dir = b.vx > 0 ? 1 : -1;
        if (U::random() < 0.2f) A::sfx("cluck");
      }
      b.x = U::clamp(b.x + b.vx * dt, 40, layerW(b.l) - 40);
      if (b.x <= 40 || b.x >= layerW(b.l) - 40) b.vx = -b.vx;
    } else if (b.kind == "peek") {
      Prop& p = props[b.prop];
      b.pt += dt;
      float up = std::min(1.f, b.pt / 0.25f), down = b.pt > b.stay ? std::min(1.f, (b.pt - b.stay) / 0.25f) : 0;
      b.y = U::lerp(b.y0, b.y1, U::ease(up) - U::ease(down));
      if (down >= 1) { b.gone = true; p.peeker = false; p.timer = U::rand(3, 8); }
      b.dir = std::sin(b.t * 1.7f) > 0 ? 1 : -1;
    } else if (b.kind == "chute") {
      b.y += 46 * dt; b.x += std::sin(b.t * 1.5f) * 20 * dt;
      float g = lv.ground[b.l] ? lv.ground[b.l] : lv.water ? lv.water : 520;
      if (b.y > g - 30) { if (lv.water) splash(toScreen(b.l, b.x), b.y, b.s); b.gone = true; }
    }
  }
  birds.erase(std::remove_if(birds.begin(), birds.end(), [](const std::shared_ptr<Bird>& b) { return b->gone; }), birds.end());
}

static void updateProps(float dt) {
  for (size_t i = 0; i < props.size(); i++) {
    Prop& p = props[i];
    if (p.cool > 0) p.cool -= dt;
    if (p.hitT > 0) p.hitT -= dt;
    if (p.done) p.doneT += dt;
    if (p.lit > 0) p.lit -= dt;
    if (p.type == "windmill") { p.spin = std::max(0.6f, p.spin - dt * 0.6f); p.ang += p.spin * dt; }
    if (p.type == "signpost") p.spin *= 1 - dt * 2;
    if (p.wob) p.wob = std::max(0.f, p.wob - dt * 0.2f);
    if (p.kind == PK::Peek && !p.peeker && !over) {
      p.timer -= dt;
      if (p.timer <= 0) {
        float s = SCALE[p.layer] * (p.cover == "window" ? p.s : p.cover == "chimney" ? 0.8f : 1);
        float xo = p.cover == "window" ? 0 : U::rand(-0.25f, 0.25f) * p.w * p.s;
        float y0, y1;
        if (p.hasClip) { float h = p.clip[3]; y1 = p.y - h * 0.45f + 22 * s; y0 = p.y + 48 * s; }
        else { float top = p.y - coverTop(p.cover) * p.s; y1 = top + 12 * s; y0 = top + 56 * s; }
        auto b = std::make_shared<Bird>();
        b->kind = "peek"; b->l = p.layer; b->prop = (int)i; b->x = p.x + xo; b->y0 = y0; b->y1 = y1; b->y = y0; b->t = 0; b->pt = 0;
        b->stay = U::rand(1.1f, 2.1f) * (1.15f - idx * 0.03f); b->s = s; b->skin = L().skin; b->dir = 1;
        birds.push_back(b);
        p.peeker = true;
      }
    }
    if (p.kind == PK::Critter) {
      if (p.hit > 0) p.hit -= dt * 1.5f;
      if (!p.perch) {
        p.x += p.dir * p.speed * dt;
        if (p.x > p.x1) p.dir = -1;
        if (p.x < p.x0) p.dir = 1;
        if (U::random() < dt * 0.15f) p.dir = -p.dir;
      }
    }
  }
}

static void updateMovers(float dt) {
  const Level& lv = L();
  if (flyby) { auto& f = *flyby; f.t += dt; f.x += f.dir * 1500 * dt; if (f.x < -400 || f.x > W + 400) flyby.reset(); }
  if (plane) {
    auto& p = *plane;
    p.t += dt; p.x += p.dir * (p.hit ? 210 : 170) * dt;
    if (p.hit) {
      p.y += 18 * dt;
      if (U::random() < dt * 20) { Part s; s.kind = "smoke"; s.l = 0; s.x = p.x - p.dir * 50; s.y = p.y; s.vy = -10; s.grav = -20; s.life = s.max = 1.2f; s.r = U::rand(6, 12); parts.push_back(s); }
    }
    float sx = toScreen(0, p.x);
    p.eng -= dt;
    if (sx > -200 && sx < W + 200 && p.eng <= 0) { p.eng = 2.3f; A::sfx("engine"); }
    if (p.x < -500 || p.x > layerW(0) + 500) plane.reset();
  }
  if (star) { auto& s = *star; s.t += dt; s.x += 700 * dt; s.y += 260 * dt; if (s.t > 1.3f) star.reset(); }
  if (balloon) {
    auto& b = *balloon;
    b.t += dt;
    if (!b.popped) { b.x += b.vx * dt; if (b.x < 150 || b.x > layerW(1) - 150) b.vx = -b.vx; }
    else { b.fall += 400 * dt; b.y += b.fall * dt; if (b.y > 800) { balloon.reset(); balloonT = U::rand(20, 30); } }
  }
  if (boat) {
    auto& bt = *boat;
    bt.t += dt;
    bt.x += bt.dir * 40 * dt;
    if (bt.x > lv.boatX1) bt.dir = -1;
    if (bt.x < lv.boatX0) bt.dir = 1;
    if (!bt.hasBird) { bt.birdT -= dt; if (bt.birdT <= 0) { bt.hasBird = true; A::sfx("cluck"); } }
  }
  if (hasGondolas) {
    float lw = layerW(1);
    for (auto& g : gondolas) {
      g.x = std::fmod(g.x + 34 * dt, lw);
      if (!g.bird) { g.birdT -= dt; if (g.birdT <= 0) g.bird = GBird{0, U::rand(2, 3.2f)}; }
      else { g.bird->t += dt; if (g.bird->t > g.bird->stay) { g.bird.reset(); g.birdT = U::rand(3, 8); } }
    }
  }
}

/* ---------- shooting ---------- */
void reload() {
  if (over || reloading || ammo >= MAG) return;
  reloading = true; reloadT = 0.05f;
}
static bool hitTest(float sx, float sy);
static Part dust(float x, float y, float vx, float vy, float grav, float life, float r, BLRgba32 col) {
  Part p; p.kind = "dust"; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.grav = grav; p.life = p.max = life; p.r = r; p.col = col; return p;
}
void shoot(float sx, float sy) {
  if (countdown > 0 || over) return;
  if (cool > 0) return;
  if (reloading) { if (ammo > 0) reloading = false; else return; }
  if (ammo <= 0) { A::sfx("empty"); emptyHint = 1.5f; cool = 0.15f; A::SayOpt o; o.gap = 2.5f; A::say("Reload!", o); return; }
  ammo--; shots++; cool = 0.2f;
  A::sfx("shot");
  shake = 5; flash = 1;
  { Part r; r.kind = "ring"; r.x = sx; r.y = sy; r.grav = 0; r.life = r.max = 0.18f; parts.push_back(r); }
  if (hitTest(sx, sy)) return;
  // a miss: dust on the ground, startle walkers nearby
  if (sy > 430) for (int i = 0; i < 6; i++) parts.push_back(dust(sx, sy, U::rand(-60, 60), U::rand(-120, -20), 300, 0.5f, U::rand(3, 7), css(L().weather == "snow" ? "#ffffff" : "#b8a080")));
  for (auto& b : birds) if (!b->dead && b->kind == "walk" && std::hypot(toScreen(b->l, b->x) - sx, b->y - sy) < 140) takeOff(*b);
}

static bool birdHit(const Bird& b, float sx, float sy) {
  float x = toScreen(b.l, b.x), s = b.s;
  if (b.kind == "peek") {
    const Prop& p = props[b.prop];
    if (p.hasClip) {
      float px = toScreen(b.l, p.x);
      if (sx < px + p.clip[0] || sx > px + p.clip[0] + p.clip[2] || sy < p.y + p.clip[1] || sy > p.y + p.clip[1] + p.clip[3]) return false;
    } else if (sy > p.y - coverTop(p.cover) * p.s) return false;
  }
  float dx = (sx - x) / (46 * s), dy = (sy - b.y + 8 * s) / (40 * s);
  return dx * dx + dy * dy < 1;
}
static void score(int pts, float x, float y, const Str& label = "") {
  score_ = std::max(0.f, score_ + pts);
  texts.push_back({(label.empty() ? "" : label + " ") + (pts > 0 ? "+" : "") + std::to_string(pts), x, y, 0, pts < 0 ? "#ff5a4a" : pts >= 50 ? "#ffe24a" : "#fffbe8"});
}
static void feathers(float x, float y, float s, const Str& skinName) {
  const S::Skin& k = S::skin(skinName);
  for (int i = 0; i < 14; i++) {
    Part p; p.kind = "feather"; p.x = x; p.y = y; p.vx = U::rand(-220, 220) * s; p.vy = U::rand(-260, 40) * s; p.life = U::rand(1.2f, 2.2f); p.max = 2;
    p.a = U::rand(6); p.va = U::rand(-5, 5); p.ph = U::rand(9); p.s = (0.6f + U::random() * 0.8f) * std::max(0.5f, s); p.col = css(i % 3 ? k.body : k.belly);
    parts.push_back(p);
  }
}
static void killBird(Bird& b, float sx, float sy, int pts, const Str& kind) {
  b.dead = true; b.vy = -140; b.vx = b.vx * 0.2f; b.rot = 0; b.vr = U::rand(-6, 6);
  if (b.kind == "peek") { props[b.prop].peeker = false; props[b.prop].timer = U::rand(3, 7); }
  hits++;
  if (kind == "far") stats.far++; else if (kind == "mid") stats.mid++; else if (kind == "near") stats.near_++; else if (kind == "peek") stats.peek++; else stats.special++;
  score(pts, sx, sy - 30);
  feathers(sx, sy, b.s, b.skin);
  A::sfx("squawk");
  if (b.golden) { A::sfx("golden"); A::SayOpt o; o.gap = 1.5f; A::say("Golden!", o); }
}
static void splash(float x, float y, float s) {
  A::sfx("splash");
  for (int i = 0; i < 14; i++) { Part p; p.kind = "drop"; p.x = x; p.y = y; p.vx = U::rand(-90, 90); p.vy = U::rand(-300, -80); p.grav = 700; p.life = p.max = 0.8f; p.r = U::rand(2, 5) * std::max(0.6f, s); parts.push_back(p); }
}
static bool inHB(const Prop& p, float sx, float sy) {
  float x = toScreen(p.layer, p.x), k = p.ps ? p.ps : 1;
  return sx >= x + p.hb[0] * k && sx <= x + p.hb[2] * k && sy >= p.y + p.hb[1] * k && sy <= p.y + p.hb[3] * k;
}
static void bonusHit(Prop& p, float sx, float sy);
static bool moverHit(float sx, float sy);
static bool skyHit(float sx, float sy);
static std::shared_ptr<Bird> deadBird(int l, float x, float y, float s, float vy, float vx, float vr, const Str& skin) {
  auto b = std::make_shared<Bird>();
  b->kind = "fly"; b->l = l; b->x = x; b->y = y; b->s = s; b->dead = true; b->vy = vy; b->vx = vx; b->rot = 0; b->vr = vr; b->skin = skin; b->t = 0;
  return b;
}

static bool hitTest(float sx, float sy) {
  const Level& lv = L();
  // the close fly-by first
  if (flyby) {
    auto& f = *flyby;
    if (std::fabs(sx - f.x) < 120 && std::fabs(sy - f.y) < 90) {
      hits++; stats.special++; score(PTS::flyby, sx, sy - 40); feathers(sx, sy, 2.4f, lv.skin); A::sfx("squawk");
      birds.push_back(deadBird(2, f.x + off(2), f.y, 2.4f, -100, f.dir * 300.f, 4, lv.skin));
      flyby.reset();
      return true;
    }
  }
  for (int l = 2; l >= 0; l--) {
    // grouse, nearest (largest) first
    std::vector<std::shared_ptr<Bird>> bs;
    for (auto& b : birds) if (b->l == l && !b->dead) bs.push_back(b);
    std::stable_sort(bs.begin(), bs.end(), [](const std::shared_ptr<Bird>& a, const std::shared_ptr<Bird>& b) { return a->s > b->s; });
    for (auto& bp : bs) {
      Bird& b = *bp;
      if (!birdHit(b, sx, sy)) continue;
      int pts; Str kind;
      static const int PT[3] = {PTS::far, PTS::mid, PTS::near_};
      static const char* KN[3] = {"far", "mid", "near"};
      if (b.golden) { pts = PTS::golden; kind = "special"; }
      else if (b.kind == "peek") { pts = PTS::peek; kind = "peek"; }
      else if (b.kind == "chute") { pts = PTS::chute; kind = "special"; }
      else if (b.kind == "walk") { pts = l == 2 ? PTS::walkNear : PTS::walkMid; kind = l == 2 ? "near" : "mid"; }
      else { pts = PT[l]; kind = KN[l]; }
      killBird(b, sx, sy, pts, kind);
      return true;
    }
    if (l == 1 && moverHit(sx, sy)) return true;
    if (l == 0 && skyHit(sx, sy)) return true;
    // props of this layer
    for (auto& p : props) {
      if (p.layer != l) continue;
      if (p.kind == PK::Critter) {
        float x = toScreen(l, p.x);
        if (std::fabs(sx - x) < 60 * SCALE[l] / 0.58f && sy > p.y - 90 * SCALE[l] / 0.58f && sy < p.y + 4 && p.hit <= 0.2f) {
          p.hit = 1; score(PTS::critter, sx, sy - 30, "Ouch!"); stats.penalty++;
          static const std::map<Str, Str> CRY = {{"sheep", "baa"}, {"cow", "moo"}, {"deer", "squeak"}, {"swan", "honk"}, {"horse", "neigh"}, {"hare", "squeak"}, {"cat", "meow"}, {"owl", "hoot"}};
          auto it = CRY.find(p.animal);
          A::sfx(it == CRY.end() ? "penalty" : it->second);
          A::sfx("penalty");
          return true;
        }
        continue;
      }
      if (!p.hasHB || !inHB(p, sx, sy)) continue;
      if (p.kind == PK::Flush) {
        A::sfx("rustle");
        for (int i = 0; i < 10; i++) {
          Part q; q.kind = "leaf"; q.x = sx; q.y = sy; q.vx = U::rand(-80, 80); q.vy = U::rand(-60, 40); q.grav = 90; q.life = q.max = 1.6f; q.a = U::rand(6); q.va = U::rand(-4, 4);
          q.col = css(p.snow ? "#ffffff" : p.type == "spooky" ? "#2a2028" : "#5a8a2a"); q.r = 5;
          parts.push_back(q);
        }
        if (p.cool <= 0) {
          p.cool = 6; p.used++;
          int n = U::randi(1, 2);
          static const float K[3] = {0.6f, 1, 1.4f};
          for (int i = 0; i < n; i++) {
            float dir = pm1();
            auto b = std::make_shared<Bird>();
            b->kind = "fly"; b->l = l; b->x = p.x + U::rand(-40, 40); b->y = p.y + p.hb[1] + 40; b->base = p.y + p.hb[1] - 20; b->vx = dir * U::rand(110, 170) * K[l];
            b->dir = (int)dir; b->t = 0; b->s = SCALE[l]; b->amp = 14; b->fr = 2; b->skin = lv.skin; b->climb = 0.8f; b->turnT = 8;
            birds.push_back(b);
          }
          A::sfx("flap");
        }
        return true;
      }
      if (p.kind == PK::Bonus) { bonusHit(p, sx, sy); return true; }
    }
  }
  return false;
}
static void bonusHit(Prop& p, float sx, float sy) {
  p.hitT = 0.5f;
  bool first = !p.done;
  bool repeatOk = p.repeat && p.cool <= 0;
  if (p.lamp) { p.lit = 10; A::sfx("ding"); return; }
  static const std::map<Str, Str> SOUND = {{"windmill", "wood"}, {"signpost", "wood"}, {"scarecrow", "rustle"}, {"weathervane", "metal"}, {"tractor", "metal"},
    {"mushroom", "boing"}, {"beehive", "wood"}, {"lighthouse", "ding"}, {"buoy", "ding"}, {"flag", "wood"}, {"armor", "clank"}, {"snowman", "crunch"},
    {"clock", "ding"}, {"laundry", "rustle"}, {"pumpkin", "crunch"}, {"bell", "ding"}};
  auto it = SOUND.find(p.type);
  A::sfx(it == SOUND.end() ? "wood" : it->second);
  if (p.type == "windmill") p.spin += 5;
  if (p.type == "signpost") p.spin += 0.6f;
  if (p.type == "scarecrow") p.wob = 0.3f;
  if (p.type == "weathervane") p.ang += 8;
  if (first && !p.repeat) {
    p.done = true; p.doneT = 0;
    auto flying = [&](const char* kind, float y, float vxr, float vy, float life, float va) {
      Part q; q.kind = kind; q.x = toScreen(p.layer, p.x); q.y = y; q.vx = U::rand(-vxr, vxr); q.vy = vy; q.grav = 600; q.life = q.max = life; q.a = 0; q.va = va; q.l = p.layer;
      parts.push_back(q);
    };
    if (p.type == "scarecrow") flying("hat", p.y - 180, 80, -300, 1.6f, 6);
    if (p.type == "armor") flying("helmet", p.y - 150, 60, -260, 1.6f, 7);
    if (p.type == "snowman") flying("snowhead", p.y - 162, 60, -200, 1.5f, 4);
    if (p.type == "pumpkin" || p.type == "beehive")
      for (int i = 0; i < 12; i++) parts.push_back(dust(sx, sy, U::rand(-160, 160), U::rand(-260, -40), 500, 0.8f, U::rand(3, 7), css(p.type == "pumpkin" ? "#e8832a" : "#e8b030")));
    if (p.type == "beehive")
      for (int i = 0; i < 10; i++) { Part q; q.kind = "bee"; q.x = sx; q.y = sy; q.vx = U::rand(-120, 120); q.vy = U::rand(-120, 120); q.grav = 0; q.life = q.max = 2.5f; q.ph = U::rand(9); parts.push_back(q); }
    if (p.points) { score(p.points, sx, sy - 30, "Bonus"); stats.bonus++; A::sfx("bonus"); A::SayOpt o; o.gap = 2; A::say("Bonus!", o); }
  } else if (repeatOk) {
    p.cool = p.repeat;
    if (p.points) { score(p.points, sx, sy - 30, "Bonus"); stats.bonus++; A::sfx("bonus"); }
  }
}
static bool moverHit(float sx, float sy) {
  const Level& lv = L();
  if (balloon && !balloon->popped) {
    auto& b = *balloon;
    float x = toScreen(1, b.x), s = 0.7f;
    if (std::hypot((sx - x) / (62 * s), (sy - (b.y - 110 * s)) / (74 * s)) < 1) {
      b.popped = true; A::sfx("pop"); score(PTS::balloon, sx, sy - 30);
      stats.bonus++;
      for (int i = 0; i < 12; i++) parts.push_back(dust(sx, sy, U::rand(-200, 200), U::rand(-200, 100), 300, 0.6f, 5, css(i % 2 ? "#e84a3a" : "#ffd23a")));
      auto c = std::make_shared<Bird>();
      c->kind = "chute"; c->l = 1; c->x = b.x; c->y = b.y - 10; c->t = 0; c->s = SCALE[1] * 0.9f; c->skin = lv.skin; c->dir = 1;
      birds.push_back(c);
      return true;
    }
  }
  if (boat && boat->hasBird) {
    auto& bt = *boat;
    float x = toScreen(1, bt.x), s = SCALE[1];
    if (std::fabs(sx - x) < 34 && sy > bt.y - 70 && sy < bt.y - 10) {
      bt.hasBird = false; bt.birdT = 10; hits++; stats.special++;
      score(PTS::boat, sx, sy - 30); feathers(sx, sy, s, lv.skin); A::sfx("squawk");
      birds.push_back(deadBird(1, bt.x, bt.y - 40, s, -160, 30, 5, lv.skin));
      return true;
    }
  }
  if (hasGondolas) {
    float cy = lv.gondY;
    for (auto& g : gondolas) {
      if (!g.bird || g.bird->t < 0.2f) continue;
      float x = toScreen(1, g.x);
      if (std::fabs(sx - x) < 24 && sy > cy + 30 && sy < cy + 60) {
        g.bird.reset(); g.birdT = U::rand(4, 8); hits++; stats.special++;
        score(PTS::gondola, sx, sy - 30); feathers(sx, sy, 0.5f, lv.skin); A::sfx("squawk");
        birds.push_back(deadBird(1, g.x, cy + 44, 0.45f, -100, 0, 5, lv.skin));
        return true;
      }
    }
  }
  return false;
}
static bool skyHit(float sx, float sy) {
  if (plane && !plane->hit) {
    auto& p = *plane;
    float x = toScreen(0, p.x), s = 0.6f;
    float bx0 = x + (p.dir > 0 ? -370 : 40) * s, bx1 = x + (p.dir > 0 ? 70 : 370) * s;
    if (sx > std::min(bx0, bx1) && sx < std::max(bx0, bx1) && std::fabs(sy - p.y) < 34) {
      p.hit = true; A::sfx("sputter"); score(PTS::plane, sx, sy - 30, "Plane"); stats.bonus++; A::SayOpt o; o.gap = 2; A::say("Bonus!", o);
      return true;
    }
  }
  if (star) {
    auto& s = *star;
    float x = toScreen(0, s.x);
    if (std::hypot(sx - x, sy - s.y) < 40) { star.reset(); A::sfx("chime"); score(PTS::star, sx, sy - 30, "Star"); stats.bonus++; return true; }
  }
  return false;
}

/* ---------- input during a round ---------- */
void input(float dt) {
  auto& m = I::mouse;
  // arrow keys and D-pad move the crosshair smoothly
  float kx = 0, ky = 0;
  if (I::held("left")) kx -= 1;
  if (I::held("right")) kx += 1;
  if (I::held("up")) ky -= 1;
  if (I::held("down")) ky += 1;
  if (kx || ky) { m.x = U::clamp(m.x + kx * 720 * dt, 0, W); m.y = U::clamp(m.y + ky * 720 * dt, 0, H); I::lastDevice = I::lastDevice == "pad" ? "pad" : "keyboard"; }
  if (I::hit("reload") || m.rclicked) reload();
  if (m.clicked) shoot(m.x, m.y);
}

/* ---------- drawing ---------- */
static void drawBird(Canvas& c, const Bird& b, float sx) {
  c.save();
  c.translate(sx, b.y);
  if (b.dead) c.rotate(b.rot);
  c.scale(b.s * (b.dir < 0 && !b.dead ? -1 : 1), b.s);
  if (b.fade) c.globalAlpha(c.globalAlpha() * std::max(0.f, 1 - b.fade / 1.6f));
  Str pose = b.dead ? "dead" : b.kind == "walk" ? (b.vx ? "walk" : "sit") : b.kind == "peek" ? "sit" : b.kind == "chute" ? "glide" : "fly";
  if (b.kind == "chute" && !b.dead) S::parachute(c, b.t);
  S::grouse(c, {b.t, pose, b.skin, b.kind == "peek" ? "scared" : ""});
  c.restore();
}
static void drawProp(Canvas& c, const Prop& p, float tt) {
  float x0 = off(p.layer);
  c.save(); c.translate(-x0, 0);
  if (p.ps) { c.translate(p.x, p.y); c.scale(p.ps, p.ps); c.translate(-p.x, -p.y); }
  if (p.kind == PK::Peek) drawCover(c, p);
  else if (p.kind == PK::Bonus) drawBonus(c, p, tt);
  else if (p.kind == PK::Flush) drawFlush(c, p, tt);
  else { c.translate(p.x, p.y); c.scale(p.dir * SCALE[p.layer] / 0.58f, SCALE[p.layer] / 0.58f); S::critter(c, p.animal, tt, p.hit); }
  c.restore();
}
static bool visible(int l, float x, float m = 300) { float sx = toScreen(l, x); return sx > -m && sx < W + m; }
static void drawBanner(Canvas& c, const Plane& p);
static void drawDark(Canvas& c);

void drawWorld(Canvas& c) {
  const Level& lv = L();
  const Pics& pics = layers(idx, c.scale());
  lv.sky(c, t, cam);
  for (int l = 0; l < 3; l++) {
    // the painted layer
    drawLayer(c, pics, l, std::round(off(l)));
    // movers behind this layer's birds
    if (l == 0) {
      if (star) { c.save(); c.translate(toScreen(0, star->x), star->y); S::star(c, star->t); c.restore(); }
      if (plane) {
        auto& p = *plane;
        c.save(); c.translate(toScreen(0, p.x), p.y); c.scale(0.6f * p.dir, 0.6f); S::plane(c, p.t, p.hit); c.restore();
        drawBanner(c, p);
      }
    }
    if (l == 1) {
      if (balloon) {
        auto& b = *balloon;
        c.save(); c.translate(toScreen(1, b.x), b.y); c.scale(0.7, 0.7); c.rotate(std::sin(b.t) * 0.03f);
        S::balloon(c, b.t, b.popped);
        if (!b.popped) { c.save(); c.clipRect(-40, -60, 80, 46); c.translate(0, -24); c.scale(0.36, 0.36); S::grouse(c, {b.t, "sit", lv.skin}); c.restore(); }
        c.restore();
      }
      if (hasGondolas) {
        float cy = lv.gondY;
        for (auto& g : gondolas) {
          if (!visible(1, g.x)) continue;
          c.save(); c.translate(toScreen(1, g.x), cy + 60); c.scale(0.8, 0.8);
          if (g.bird) {
            float k = std::min({1.f, g.bird->t / 0.25f, (g.bird->stay - g.bird->t) / 0.25f});
            c.save(); c.clipRect(-22, -28, 44, 20); c.translate(0, -2 - k * 18); c.scale(0.5, 0.5); S::grouse(c, {g.bird->t, "sit", lv.skin, "scared"}); c.restore();
          }
          S::gondola(c, t);
          c.restore();
        }
      }
    }
    // props behind the birds (bonus objects, trees, animals)
    for (auto& p : props) if (p.layer == l && p.kind != PK::Peek && visible(l, p.x, 400)) drawProp(c, p, t);
    // birds of this layer
    for (auto& bp : birds) {
      const Bird& b = *bp;
      if (b.l != l) continue;
      float sx = toScreen(l, b.x);
      if (sx < -200 || sx > W + 200) continue;
      if (b.kind == "peek" && props[b.prop].hasClip) {
        const Prop& p = props[b.prop];
        c.save(); c.clipRect(toScreen(l, p.x) + p.clip[0], p.y + p.clip[1], p.clip[2], p.clip[3]); drawBird(c, b, sx); c.restore();
      } else drawBird(c, b, sx);
    }
    if (l == 1 && boat) {
      auto& bt = *boat;
      c.save(); c.translate(toScreen(1, bt.x), bt.y); c.scale(bt.dir * 0.8f, 0.8f);
      if (bt.hasBird) { c.save(); c.translate(-6, -46); c.scale(0.55, 0.55); S::grouse(c, {bt.t, "sit", lv.skin}); c.restore(); }
      S::boat(c, bt.t);
      c.restore();
    }
    // covers in front of the peeking birds
    for (auto& p : props) if (p.layer == l && p.kind == PK::Peek && visible(l, p.x)) drawProp(c, p, t);
  }
  // the close fly-by
  if (flyby) { auto& f = *flyby; c.save(); c.translate(f.x, f.y); c.scale(2.4f * f.dir, 2.4f); S::grouse(c, {f.t * 1.5f, "fly", lv.skin}); c.restore(); }
  // particles
  for (auto& p : parts) {
    float a = U::clamp(p.life / p.max, 0, 1);
    c.globalAlpha(std::min(1.f, a * 2));
    if (p.kind == "feather") S::feather(c, p.x, p.y, p.a, p.s, p.col);
    else if (p.kind == "dust") D::circle(c, p.x, p.y, p.r * (0.5f + a * 0.5f), p.col, nullptr, 0);
    else if (p.kind == "drop") D::circle(c, p.x, p.y, p.r * (0.5f + a * 0.5f), "rgba(200,230,255,0.9)", nullptr, 0);
    else if (p.kind == "leaf") { c.save(); c.translate(p.x, p.y); c.rotate(p.a); D::ellipse(c, 0, 0, p.r, p.r * 0.5f, p.col, nullptr, 0); c.restore(); }
    else if (p.kind == "smoke") D::circle(c, toScreen(0, p.x), p.y, p.r * (2 - a), "rgba(80,80,80,0.5)", nullptr, 0);
    else if (p.kind == "ring") { c.beginPath(); c.arc(p.x, p.y, 10 + (1 - a) * 24, 0, U::TAU); c.lineWidth(3); c.strokeStyle("rgba(255,240,180,0.9)"); c.stroke(); }
    else if (p.kind == "hat") { c.save(); c.translate(p.x, p.y); c.rotate(p.a); D::ellipse(c, 0, 10, 40, 8, "#7a5a2a", D::OUT, 2); D::rr(c, -22, -16, 44, 28, 6, "#7a5a2a", D::OUT, 2); c.restore(); }
    else if (p.kind == "helmet") { c.save(); c.translate(p.x, p.y); c.rotate(p.a); D::rr(c, -20, -21, 40, 42, 16, "#c8d0dc", D::OUT, 2.5f); c.restore(); }
    else if (p.kind == "snowhead") D::circle(c, p.x, p.y, 24, "#f8fbff", "#b8c6d8", 2);
    else if (p.kind == "bee") { float x = p.x + std::sin(t * 9 + p.ph) * 14; D::ellipse(c, x, p.y, 5, 3.5f, "#e8b030", D::OUT, 1); }
    c.globalAlpha(1);
  }
  // weather
  for (auto& w : weather) {
    if (lv.weather == "snow") D::circle(c, w.x, w.y, w.r, "rgba(255,255,255,0.85)", nullptr, 0);
    else { c.save(); c.translate(w.x, w.y); c.rotate(w.ph); D::ellipse(c, 0, 0, w.r, w.r * 0.5f, w.col, nullptr, 0); c.restore(); }
  }
  if (lv.night) drawDark(c);
  for (auto& tx : texts) { c.globalAlpha(U::clamp(1.3f - tx.t, 0, 1)); D::text(c, tx.s, tx.x, tx.y - tx.t * 50, 30, tx.col); c.globalAlpha(1); }
}
static void drawBanner(Canvas& c, const Plane& p) {
  float sx = toScreen(0, p.x), s = 0.6f, bw = 260 * s;
  float bx = sx - p.dir * (100 * s + bw / 2);
  D::line(c, sx - p.dir * 36 * s, p.y, bx + p.dir * bw / 2, p.y, "#444", 1.5f);
  c.beginPath(); c.moveTo(bx - bw / 2, p.y - 11);
  for (float x = -bw / 2; x <= bw / 2; x += 10) c.lineTo(bx + x, p.y - 11 + std::sin(p.t * 8 + x * 0.06f) * 3);
  for (float x = bw / 2; x >= -bw / 2; x -= 10) c.lineTo(bx + x, p.y + 11 + std::sin(p.t * 8 + x * 0.06f) * 3);
  c.closePath(); c.fillStyle("#fffbe8"); c.fill(); c.lineWidth(1.5); c.strokeStyle(D::OUT); c.stroke();
  D::text(c, L().plane, bx, p.y + 1, 14, "#b02a2a", Align::Center, D::plain());
}
// night: everything dark except the lamp at the crosshair, lit lanterns and the glowing eyes
static BLImage dark;
static void drawDark(Canvas& c) {
  double k = c.scale();  // the layer at the resolution of the screen
  int dw = (int)std::lround(W * k), dh = (int)std::lround(H * k);
  if (dark.width() != dw || dark.height() != dh) dark.create(dw, dh, BL_FORMAT_PRGB32);
  {
    Canvas d;
    d.begin(dark, k, 0);
    d.c.clear_all();
    d.fillStyle("rgba(4,6,20,0.9)"); d.fillRect(0, 0, W, H);
    d.comp(Comp::DestinationOut);
    auto hole = [&](float x, float y, float r) {
      d.fillStyle(radial(x, y, r * 0.3f, x, y, r).stop(0, "rgba(0,0,0,1)").stop(1, "rgba(0,0,0,0)"));
      d.beginPath(); d.arc(x, y, r, 0, U::TAU); d.fill();
    };
    hole(I::mouse.x, I::mouse.y, 190);
    hole(980, 120, 150);
    for (auto& p : props) if (p.lamp && p.lit > 0) hole(toScreen(p.layer, p.x + 34), p.y - 120, 280 * std::min(1.f, p.lit));
    if (flash > 0) { d.fillStyle(rgba(0, 0, 0, flash * 0.6f)); d.fillRect(0, 0, W, H); }
    d.end();
  }
  Img im; im.img = dark; im.w = W; im.h = H;
  c.drawImage(im, 0, 0, W, H);
  // glowing eyes in the dark
  for (auto& bp : birds) {
    const Bird& b = *bp;
    if (b.dead) continue;
    float sx = toScreen(b.l, b.x);
    if (sx < -50 || sx > W + 50) continue;
    if (b.kind == "peek" && b.y > b.y1 + 10) continue;
    float ex = sx + b.dir * 34 * b.s, ey = b.y - 24 * b.s, r = std::max(1.5f, 3 * b.s);
    c.fillStyle("rgba(255,230,80,0.9)");
    c.beginPath(); c.arc(ex - b.dir * 5 * b.s, ey, r, 0, U::TAU); c.arc(ex + b.dir * 6 * b.s, ey, r, 0, U::TAU); c.fill();
  }
}

void drawHud(Canvas& c) {
  const Level& lv = L();
  auto& m = I::mouse;
  // score
  D::rr(c, 14, 12, 250, 62, 14, "rgba(30,20,10,0.55)", nullptr, 0);
  c.save(); c.translate(52, 43); c.scale(0.38, 0.38); S::grouse(c, {t, "glide", lv.skin == "white" ? "brown" : lv.skin}); c.restore();
  D::text(c, U::fmt(score_), 160, 46, 40, "#fff6dc");
  // time
  int tl = (int)std::ceil(time);
  bool low = time <= 10 && !over;
  D::rr(c, W - 196, 12, 182, 62, 14, low ? "rgba(140,20,10,0.7)" : "rgba(30,20,10,0.55)", nullptr, 0);
  D::circle(c, W - 160, 43, 20, "#fff6dc", D::OUT, 2.5f);
  float a = -U::PI / 2 + (1 - time / ROUND) * U::TAU;
  D::line(c, W - 160, 43, W - 160 + std::cos(a) * 14, 43 + std::sin(a) * 14, "#c8302a", 3);
  char buf[16];
  std::snprintf(buf, sizeof buf, "%d:%02d", tl / 60, tl % 60);
  D::text(c, buf, W - 82, 46, 38, low && std::sin(t * 10) > 0 ? "#ffd23a" : "#fff6dc");
  // ammo
  D::rr(c, W - 330, H - 96, 316, 84, 14, "rgba(30,20,10,0.55)", nullptr, 0);
  for (int i = 0; i < MAG; i++) D::shell(c, W - 300 + i * 37, H - 62, 1, i >= ammo);
  if (reloading) D::text(c, "Reloading…", W - 172, H - 110, 20, "#fff6dc");
  else if (ammo == 0 && !over) D::text(c, I::pad.connected ? "Reload: B / X" : "Reload: right click or R", W - 172, H - 110, 20, std::sin(t * 10) > 0 ? "#ffd23a" : "#fff6dc");
  // panorama bar
  float bw = 300, bx = W / 2 - bw / 2, by = H - 26;
  D::rr(c, bx, by, bw, 12, 6, "rgba(30,20,10,0.5)", nullptr, 0);
  float vw = bw * (W / (W + RANGE));
  D::rr(c, bx + (bw - vw) * (cam / RANGE), by, vw, 12, 6, "rgba(255,246,220,0.85)", nullptr, 0);
  D::text(c, lv.name, 24, H - 26, 22, "#fff6dc", Align::Left);
  // countdown and end
  if (countdown > 0) {
    int n = (int)std::ceil(countdown - 0.4f);
    D::text(c, n > 0 ? std::to_string(n) : "GO!", W / 2, H / 2 - 40, 120, "#ffe24a");
    D::text(c, lv.name, W / 2, H / 2 + 50, 40, "#fff6dc");
  }
  if (over) D::text(c, "Time's up!", W / 2, H / 2 - 20, 96, "#ffe24a");
  // crosshair
  if (flash > 0.5f) D::circle(c, m.x, m.y, 30 * flash, "rgba(255,240,180,0.5)", nullptr, 0);
  D::crosshair(c, m.x, m.y, 1, t, lv.night ? "#ffe680" : "#fff");
}
}  // namespace G

/* ---------- test helpers: an autopilot and frozen scenes for the comparison with the browser ---------- */
namespace Test {
bool god = false, autoAim = false;
static float aimT = 0;
// aims at the most valuable target on screen and shoots; reloads when empty
void autopilot(float dt) {
  using namespace G;
  if (::Main::state != "play" || UI::paused()) return;
  aimT -= dt;
  if (reloading) return;
  if (ammo == 0) { reload(); return; }
  if (aimT > 0 || countdown > 0 || over) return;
  float bx = -1, by = -1, best = 0;
  for (auto& bp : birds) {
    const Bird& b = *bp;
    if (b.dead) continue;
    float sx = toScreen(b.l, b.x);
    if (sx < 30 || sx > W - 30 || b.y < 20 || b.y > H - 20) continue;
    if (b.kind == "peek" && b.pt < 0.3f) continue;
    float v = b.golden ? 75 : b.kind == "peek" ? 25 : b.l == 0 ? 25 : b.l == 1 ? 10 : 5;
    // aim where the bird will be in a moment (it is hit on the next frame)
    float px = sx + b.vx / 60, py = b.y;
    if (b.kind == "peek") py = b.y1 - 4 * b.s;
    v -= std::hypot(px - I::mouse.x, py - I::mouse.y) * 0.002f;
    if (v > best) { best = v; bx = px; by = py - 6 * b.s; }
  }
  if (bx < 0) {
    // nothing worth shooting: look around
    I::mouse.x = U::clamp(I::mouse.x + (cam < RANGE / 2 ? 400 : -400) * dt, 0, W);
    return;
  }
  I::mouse.x = bx; I::mouse.y = by; I::mouse.clicked = true; I::lastDevice = "mouse";
  aimT = 0.22f;
}
Str info() {
  char b[160];
  std::snprintf(b, sizeof b, "level %d score %d shots %d hits %d time %.1f birds %d", G::idx + 1, (int)G::score_, G::shots, G::hits, G::time, (int)G::birds.size());
  return b;
}
// frozen scenes for the comparison with the browser: a fixed set of grouse, movers and effects at fixed places
void scene(int level, const Str& name) {
  using namespace G;
  start(level);
  countdown = 0; t = 0;
  birds.clear(); parts.clear(); texts.clear(); weather.clear();
  for (auto& p : props) p.timer = 999;
  plane.reset(); flyby.reset(); star.reset(); balloon.reset(); spawnT = 999; flybyT = 999; planeT = 999; starT = 999; balloonT = 999;
  cam = RANGE / 2;
  const Level& lv = L();
  auto fly = [&](int l, float x, float y, int dir, float tt, const Str& skin, float s = 0) {
    auto b = std::make_shared<Bird>();
    b->kind = "fly"; b->l = l; b->x = x + off(l); b->y = y; b->base = y; b->vx = 0; b->dir = dir; b->t = tt; b->s = s ? s : SCALE[l]; b->amp = 0; b->fr = 0; b->skin = skin; b->turnT = 999;
    birds.push_back(b);
  };
  if (name == "birds") {
    fly(0, 200, 150, 1, 0.1f, lv.skin); fly(0, 520, 260, -1, 0.3f, lv.skin);
    fly(1, 360, 200, 1, 0.2f, lv.skin); fly(1, 820, 300, -1, 0.5f, "gold");
    fly(2, 640, 380, 1, 0.05f, lv.skin); fly(2, 1060, 250, -1, 0.4f, lv.skin);
    auto w = std::make_shared<Bird>();
    w->kind = "walk"; w->l = 2; w->x = 980 + off(2); w->y = lv.ground[2] ? lv.ground[2] - 42 * SCALE[2] : 600; w->dir = -1; w->t = 0.2f; w->s = SCALE[2]; w->skin = lv.skin; w->stepT = 999;
    birds.push_back(w);
    if (!lv.plane.empty()) plane = Plane{off(0) + 300, 130, 1, 0.3f, false, 99};
    if (lv.balloon) balloon = Balloon{off(1) + 1000, 200, 0, false, 0.5f, 0};
    parts.push_back(Part()); parts.back().kind = "ring"; parts.back().x = 700; parts.back().y = 420; parts.back().life = 0.1f; parts.back().max = 0.18f; parts.back().grav = 0;
    texts.push_back({"+25", 300, 200, 0.4f, "#fffbe8"});
    I::mouse.x = 760; I::mouse.y = 330;
  }
}
}  // namespace Test
}  // namespace FF
