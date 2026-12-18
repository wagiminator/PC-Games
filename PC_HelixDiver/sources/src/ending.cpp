// HELIX DIVER (native): the ending – the transmitter dies, MERIDIAN races home, Ada wakes up, the nanites of the world
// go quiet, and the credits roll with everyone who was there. Fire skips to the next scene (ending.js).
#include <map>
#include <sstream>
#include "audio.h"
#include "input.h"
#include "states.h"
#include "world.h"

namespace A = Audio;
namespace I = Input;
static const float W = U::W, H = U::H;
std::map<std::string, std::unique_ptr<State>>& stateMap();

static std::vector<std::string> lines(Canvas& ctx, const std::string& s, float w) {
  std::vector<std::string> out;
  std::string line, word;
  std::istringstream in(s);
  while (std::getline(in, word, ' ')) { std::string t = line.empty() ? word : line + " " + word; if (ctx.measureText(t) > w && !line.empty()) { out.push_back(line); line = word; } else line = t; }
  if (!line.empty()) out.push_back(line);
  return out;
}
static size_t ulen(const std::string& s) { size_t n = 0; for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++; return n; }
static std::string uprefix(const std::string& s, size_t n) {
  size_t i = 0, k = 0;
  while (i < s.size() && k < n) { i++; while (i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) i++; k++; }
  return s.substr(0, i);
}
// a caption at the foot of the picture, typed out
static void caption(Canvas& ctx, const std::string& s, float t, float y = H - 112) {
  ctx.font(600, 26, Family::Rajdhani); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  long left = (long)std::floor(t * 55);
  auto ls = lines(ctx, s, 960);
  for (size_t i = 0; i < ls.size(); i++) {
    if (left <= 0) return;
    std::string part = uprefix(ls[i], (size_t)left);
    left -= (long)ulen(ls[i]) + 1;
    ctx.fillStyle("rgba(0,0,0,0.7)"); ctx.fillText(part, W / 2 + 2, y + i * 34 + 2);
    ctx.fillStyle("#f2f6ff"); ctx.fillText(part, W / 2, y + i * 34);
  }
}
// a still picture with a slow drift and zoom
static void still(Canvas& ctx, const std::string& key, float t, float dur, float panX = 30, float zoom = 0.06f) {
  const Img* im = Gfx::picture(key);
  if (!im) { ctx.fillStyle("#000"); ctx.fillRect(0, 0, W, H); return; }
  float u = std::min(1.f, t / dur), z = 1.04f + zoom * u;
  ctx.save(); ctx.translate(W / 2 - panX / 2 + panX * u, H / 2); ctx.scale(z, z);
  ctx.smoothing(false); ctx.drawImage(*im, -W / 2, -H / 2, W, H);
  ctx.restore();
}
static void bars(Canvas& ctx) { ctx.fillStyle("#000"); ctx.fillRect(0, 0, W, 46); ctx.fillRect(0, H - 46, W, 46); }

// the flight home through the bloodstream, drawn with the game's own layers
static float flightCamX = 0;
static bool flightReady = false;
static Terr flightTerr;
static void drawFlight(Canvas& ctx, float t, float dt) {
  const Gfx::Theme& th = Gfx::THEMES["blood"];
  if (!flightReady) { G::Level lv; lv.seed = 11; lv.floor = {660, 60, 460}; lv.ceil = {70, 50, 420}; flightTerr = G::makeTerrain(lv, false); flightReady = true; }
  flightCamX += 900 * dt;
  Gfx::drawBackground(ctx, th, flightCamX, t * 3);
  Gfx::drawTerrain(ctx, th, flightCamX, flightTerr, t);
  // speed lines and the sub
  ctx.comp(Comp::Lighter);
  for (int i = 0; i < 26; i++) { float y = std::fmod(i * 97.f, H - 160) + 80, x = W - std::fmod(t * 1800 + i * 263, W + 300); ctx.fillStyle("rgba(255,200,200,0.12)"); ctx.fillRect(x, y, 160, 2); }
  ctx.comp(Comp::SourceOver);
  float sx = W * 0.42f + std::sin(t * 1.3f) * 40, sy = H / 2 + std::sin(t * 2.1f) * 70;
  ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(90, 200, 255), sx - 50, sy, 40, 0.6f); ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "ship", sx, sy, std::cos(t * 2.1f) * 0.12f, 1.4f);
  Gfx::drawOverlay(ctx, th, flightCamX, t);
  // the shrink field running out
  float left = std::max(0.f, 540 - t * 7);
  char buf[64];
  std::snprintf(buf, sizeof buf, "SHRINK FIELD  %02d:%02d", (int)std::floor(left / 60), (int)std::floor(std::fmod(left, 60.f)));
  ctx.font(900, 30); ctx.textAlign(Align::Right); ctx.textBaseline(Baseline::Top);
  ctx.fillStyle((int)std::floor(t * 3) % 2 ? "#ffd0d0" : "#ff6060");
  ctx.fillText(buf, W - 40, 60);
}

// the credits: the people, the sub, and every boss
struct CRow { std::string kind, a, b, c; };
static const std::vector<CRow> CREDITS = {
  {"logo"}, {"sub", "T H E   W A R   W I T H I N"}, {"gap"},
  {"head", "STARRING"}, {"line", "Dr. Ada Lindqvist", "inventor of HELIX"}, {"line", "Dr. Mira Okafor", "mission control"}, {"line", "MERIDIAN", "the smallest submarine ever built"}, {"gap"},
  {"head", "AND THE SWARM"},
  {"boss", "clotCore", "The Clotmother", "bloodstream"}, {"boss", "pace_open", "The Pacemaker", "heart"}, {"boss", "bel_body", "The Bellows", "lungs"},
  {"boss", "sw_body", "The Scar Weaver", "liver"}, {"boss", "g_core", "The Biofilm", "gut"}, {"boss", "tri_t", "The Tribunal", "lymph node"},
  {"boss", "forge_core", "The Forge", "bone marrow"}, {"boss", "tx_eye", "Patch Zero", "brain stem"}, {"gap"},
  {"head", "HELIX DIVER"}, {"line", "A new take on D.N.A. Warrior (1989)", ""}, {"line", "wagiminator.github.io", "CC-BY-SA 3.0"}, {"gap"}, {"gap"},
  {"big", "THANK YOU FOR PLAYING"}, {"gap"}, {"gap"}, {"end", "THE END"},
};
static float rowH(const std::string& k) {
  static const std::map<std::string, float> R = {{"logo", 150}, {"sub", 60}, {"gap", 60}, {"head", 70}, {"line", 64}, {"boss", 110}, {"big", 80}, {"end", 0}};
  return R.at(k);
}
static bool drawCredits(Canvas& ctx, float t) {
  const Img* bg = Gfx::picture("title");
  if (bg) { ctx.smoothing(false); ctx.drawImage(*bg, 0, 0, W, H); ctx.smoothing(true); }
  ctx.fillStyle("rgba(6,0,10,0.78)"); ctx.fillRect(0, 0, W, H);
  float len = 0;
  for (auto& c : CREDITS) len += rowH(c.kind);
  const float speed = 62, stopAt = len - H / 2 + 20;
  float scroll = std::min(t * speed, stopAt);
  float y = H + 40 - scroll;
  ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  for (auto& c : CREDITS) {
    float h = rowH(c.kind);
    if (y > -160 && y < H + 160) {
      if (c.kind == "logo") { if (Gfx::get("logo")) Gfx::draw(ctx, "logo", W / 2, y + 60, 0, 0.9f); }
      else if (c.kind == "sub") { ctx.font(700, 20); ctx.fillStyle("rgba(150,240,255,0.95)"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "head") { ctx.font(900, 26); ctx.fillStyle("#ffd27a"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "line") {
        ctx.font(700, 28, Family::Rajdhani); ctx.fillStyle("#ffffff"); ctx.fillText(c.a, W / 2, y - 10);
        ctx.font(600, 19, Family::Rajdhani); ctx.fillStyle("rgba(200,220,240,0.85)"); ctx.fillText(c.b, W / 2, y + 16);
      } else if (c.kind == "boss") {
        const Img* im = Gfx::get(c.a);
        if (im) { float s = std::min(90 / im->h, 150 / im->w); Gfx::draw(ctx, c.a, W / 2 - 150, y, 0, s); }
        ctx.textAlign(Align::Left); ctx.font(700, 28, Family::Rajdhani); ctx.fillStyle("#ffffff"); ctx.fillText(c.b, W / 2 - 60, y - 10);
        ctx.font(600, 19, Family::Rajdhani); ctx.fillStyle("rgba(255,190,190,0.85)"); ctx.fillText(c.c, W / 2 - 60, y + 16); ctx.textAlign(Align::Center);
      } else if (c.kind == "big") { ctx.font(900, 40); ctx.fillStyle("#ffffff"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "end") { ctx.save(); ctx.font(900, 64); ctx.fillStyle("#ffffff"); ctx.shadow(css("rgba(255,80,100,0.9)"), 30); ctx.fillText(c.a, W / 2, y); ctx.restore(); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); }
    }
    y += h;
  }
  return scroll >= stopAt;
}

// the scenes: a picture or a scene drawn in the game, captions, and the voices of the people in the lab
struct Line { float at; std::string key, text; };
struct Scene { std::string key; bool flight = false, credits = false; float dur; float pan = 30; std::string text; std::vector<Line> lines; };
static const std::vector<Scene> SCENES = {
  {"end1", false, false, 10, 30, "The transmitter breaks apart. For one long moment Ada's brain stem lights up like a night sky full of fireworks \xE2\x80\x93 then Patch Zero falls silent.", {}},
  {"", true, false, 9, 30, "Nine minutes of shrink field left. MERIDIAN races back down through the vessels \xE2\x80\x93 faster than the blood.", {}},
  {"end2", false, false, 19, -30, "", {{0.8f, "e_ok1", "Dr. Okafor: \"Ada? Ada, can you hear me?\""}, {4.6f, "e_ada", "Ada: \"Mira... I had the strangest dream. Something was swimming in my blood.\""},
                                       {11.2f, "e_ok2", "Dr. Okafor: \"It wasn't a dream. Rest now \xE2\x80\x93 someone very small saved the world tonight.\""}}},
  {"end3", false, false, 11, 30, "Across the world, millions of HELIX nanites go quiet for a heartbeat \xE2\x80\x93 and then go back to work, mending, as they were made to.", {}},
  {"", false, true, 999, 30, "", {}},
};

struct Ending : State {
  float t = 0, dt = 0, doneT = 0;
  int i = 0;
  bool done = false;
  std::map<std::string, bool> said;
  void enter(const StateArg&) override {
    i = 0; t = 0; done = false; flightCamX = 0;
    A::playSong("ending"); Main::setCursor(false); Fx::clear();
    start();
  }
  void start() { t = 0; said.clear(); }
  void next() {
    if (i >= (int)SCENES.size() - 1) { Main::setState("victory"); return; }
    i++; start();
  }
  void input(float) override {
    if (t > 0.8f && (I::hit("confirm") || I::mouse.clicked)) {
      if (SCENES[i].credits && !done) { t = 9999; return; }
      next();
    }
  }
  void update(float d) override {
    t += d; dt = d;
    const Scene& s = SCENES[i];
    for (auto& l : s.lines) if (t >= l.at && !said[l.key]) { said[l.key] = true; A::voice(l.key); }
    if (!s.credits && t > s.dur) next();
    else if (s.credits && done && t > doneT + 6) Main::setState("victory");
  }
  void draw(Canvas& ctx) override {
    const Scene& s = SCENES[i];
    if (s.flight) drawFlight(ctx, t, dt);
    else if (s.credits) { bool end = drawCredits(ctx, std::min(t, 1e4f)); if (end && !done) { done = true; doneT = t; } }
    else still(ctx, s.key, t, s.dur, s.pan);
    if (!s.credits) {
      bars(ctx);
      if (!s.text.empty()) caption(ctx, s.text, t - 0.6f);
      // the latest line that has been spoken stays as a subtitle
      const Line* cur = nullptr;
      for (auto& l : s.lines) if (t >= l.at) cur = &l;
      if (cur) caption(ctx, cur->text, t - cur->at, H - 112);
    }
    // fade in and out of every scene
    float a = std::max({0.f, 1 - t / 0.8f, s.credits ? 0.f : (t - (s.dur - 0.8f)) / 0.8f});
    if (a > 0) { ctx.fillStyle(rgba(0, 0, 0, std::min(1.f, a))); ctx.fillRect(0, 0, W, H); }
    if (t > 1.5f && (int)std::floor(t * 2) % 2 && !s.credits) {
      ctx.font(600, 16, Family::Rajdhani); ctx.textAlign(Align::Right); ctx.textBaseline(Baseline::Alphabetic); ctx.fillStyle("rgba(220,230,240,0.5)");
      ctx.fillText("Fire to skip", W - 30, H - 22);
    }
  }
};

void UI::initEnding() { stateMap()["ending"] = std::make_unique<Ending>(); }
