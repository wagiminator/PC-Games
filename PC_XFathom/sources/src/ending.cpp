// X-FATHOM (native): the ending – the Omega Heart bursts, the ship races up through every stage to the surface,
// Tidewatch welcomes the pilot home, Ozzo counts his crystals, the reef grows over the machines, and the credits roll
// with every hull and every boss. Fire skips to the next scene (ending.js).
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
    ctx.fillStyle("#f2f8ff"); ctx.fillText(part, W / 2, y + i * 34);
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

// the race to the surface: up through every stage, from the abyss core to the coral shelf, drawn with the game's own layers
static const std::vector<std::string> ROUTE = {"core", "ice", "crystal", "foundry", "hive", "lava", "wreck", "coral"};
static const float FLIGHT = 11;
static float flightCamX = 0;
static bool flightReady = false;
static Terr flightTerr;
static void drawFlight(Canvas& ctx, float t, float dt) {
  if (!flightReady) { G::Level lv; lv.seed = 31; lv.floor = {650, 60, 440}; lv.ceil = {70, 45, 400}; flightTerr = G::makeTerrain(lv, false); flightReady = true; }
  flightCamX += 1000 * dt;
  float seg = FLIGHT / ROUTE.size();
  int i = std::min((int)ROUTE.size() - 1, (int)std::floor(t / seg));
  float u = (t - i * seg) / seg;
  const Gfx::Theme& th = Gfx::THEMES[ROUTE[i]];
  Gfx::drawBackground(ctx, th, flightCamX, t);
  Gfx::drawTerrain(ctx, th, flightCamX, flightTerr, t);
  // bubbles streaming past, rushing up
  ctx.comp(Comp::Lighter);
  for (int k = 0; k < 28; k++) { float y = std::fmod(k * 97.f, H - 160) + 80, x = W - std::fmod(t * 1900 + k * 263, W + 300); ctx.fillStyle("rgba(200,240,255,0.13)"); ctx.fillRect(x, y, 170, 2); }
  ctx.comp(Comp::SourceOver);
  float sx = W * 0.42f + std::sin(t * 1.3f) * 40, sy = H / 2 + std::sin(t * 2.1f) * 70;
  ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(90, 200, 255), sx - 60, sy, 44, 0.6f); ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "ship", sx, sy, -0.08f + std::cos(t * 2.1f) * 0.1f, 1.6f);
  Gfx::drawOverlay(ctx, th, flightCamX, t);
  // a flash of light between two stages
  float edge = std::min(u, 1 - u) * seg;
  if (edge < 0.22f && t > 0.3f && t < FLIGHT - 0.3f) { ctx.fillStyle(rgba(220, 245, 255, (0.22f - edge) / 0.22f * 0.55f)); ctx.fillRect(0, 0, W, H); }
  // the depth gauge running down to zero
  int depth = (int)std::max(0.f, std::round(10912 * std::pow(1 - std::min(1.f, t / (FLIGHT - 0.6f)), 1.3f)));
  ctx.font(900, 30); ctx.textAlign(Align::Right); ctx.textBaseline(Baseline::Top);
  ctx.fillStyle(depth > 0 ? "#bfefff" : "#fff7b0");
  ctx.fillText("DEPTH  " + U::fmt(depth) + " m", W - 40, 60);
}

// the credits: the hulls, the people, and every boss
struct CRow { std::string kind, a, b, c; };
static const std::vector<CRow> CREDITS = {
  {"logo"}, {"sub", "B E Y O N D   T H E   A B Y S S"}, {"gap"},
  {"head", "STARRING"},
  {"ship", "hull0", "Sprat", "scout"}, {"ship", "hull1", "Marlin", "fighter"}, {"ship", "hull2", "Manta", "gunship"}, {"ship", "hull3", "Orca", "cruiser"},
  {"line", "Ozzo", "trader of the deep"}, {"line", "Admiral Vance", "Tidewatch command"}, {"gap"},
  {"head", "AND FROM THE DEEP"},
  {"boss", "bossCrab", "Carcinus", "coral shelf"}, {"boss", "angler", "The Abyssal Angler", "wreck graveyard"}, {"boss", "serpHead", "The Magma Serpent", "magma vents"},
  {"boss", "bossHive", "The Hive Mother", "the hive"}, {"boss", "bossLev", "The Iron Leviathan", "trench gate"}, {"boss", "bossPrism", "The Prism Colossus", "crystal caverns"},
  {"boss", "bossKraken", "The Cryo Kraken", "frozen rift"}, {"boss", "bossOmega", "The Omega Heart", "abyss core"}, {"gap"},
  {"head", "X-FATHOM"}, {"line", "An homage to X-Out (1990)", ""}, {"line", "wagiminator.github.io", "CC-BY-SA 3.0"}, {"gap"}, {"gap"},
  {"big", "THANK YOU FOR PLAYING"}, {"gap"}, {"gap"}, {"end", "THE END"},
};
static float rowH(const std::string& k) {
  static const std::map<std::string, float> R = {{"logo", 150}, {"sub", 60}, {"gap", 60}, {"head", 70}, {"line", 64}, {"ship", 76}, {"boss", 110}, {"big", 80}, {"end", 0}};
  return R.at(k);
}
static bool drawCredits(Canvas& ctx, float t) {
  const Img* bg = Gfx::picture("title");
  if (bg) { ctx.smoothing(false); ctx.drawImage(*bg, 0, 0, W, H); ctx.smoothing(true); }
  ctx.fillStyle("rgba(0,6,16,0.8)"); ctx.fillRect(0, 0, W, H);
  float len = 0;
  for (auto& c : CREDITS) len += rowH(c.kind);
  const float speed = 62, stopAt = len - H / 2 + 20;
  float scroll = std::min(t * speed, stopAt);
  float y = H + 40 - scroll;
  ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  for (auto& c : CREDITS) {
    float h = rowH(c.kind);
    if (y > -160 && y < H + 160) {
      if (c.kind == "logo") { const Img* lg = Gfx::get("logo"); if (lg) Gfx::draw(ctx, "logo", W / 2, y + 60, 0, std::min(0.9f, 640 / lg->w)); }
      else if (c.kind == "sub") { ctx.font(700, 20); ctx.fillStyle("rgba(255,200,120,0.95)"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "head") { ctx.font(900, 26); ctx.fillStyle("#7fe6ff"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "line") {
        ctx.font(700, 28, Family::Rajdhani); ctx.fillStyle("#ffffff"); ctx.fillText(c.a, W / 2, y - 10);
        ctx.font(600, 19, Family::Rajdhani); ctx.fillStyle("rgba(190,225,240,0.85)"); ctx.fillText(c.b, W / 2, y + 16);
      } else if (c.kind == "ship" || c.kind == "boss") {
        bool ship = c.kind == "ship";
        const Img* im = Gfx::get(c.a);
        if (im) { float mw = ship ? 130.f : 160.f, mh = ship ? 56.f : 96.f; Gfx::draw(ctx, c.a, W / 2 - 150, y, 0, std::min({mh / im->h, mw / im->w, 1.4f})); }
        ctx.textAlign(Align::Left); ctx.font(700, 28, Family::Rajdhani); ctx.fillStyle("#ffffff"); ctx.fillText(c.b, W / 2 - 50, y - 10);
        ctx.font(600, 19, Family::Rajdhani); ctx.fillStyle(ship ? "rgba(190,225,240,0.85)" : "rgba(255,200,160,0.85)"); ctx.fillText(c.c, W / 2 - 50, y + 16); ctx.textAlign(Align::Center);
      } else if (c.kind == "big") { ctx.font(900, 40); ctx.fillStyle("#ffffff"); ctx.fillText(c.a, W / 2, y); }
      else if (c.kind == "end") { ctx.save(); ctx.font(900, 64); ctx.fillStyle("#ffffff"); ctx.shadow(css("rgba(40,200,255,0.9)"), 30); ctx.fillText(c.a, W / 2, y); ctx.restore(); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle); }
    }
    y += h;
  }
  return scroll >= stopAt;
}

// the scenes: a picture or a scene drawn in the game, captions, and the voices
struct Line { float at; std::string key, text; };
struct Scene { std::string key; bool flight = false, credits = false; float dur; float pan = 30; std::string text; std::vector<Line> lines; };
static const std::vector<Scene> SCENES = {
  {"end1", false, false, 10, 30, "The Omega Heart bursts. A shock wave rolls through the abyss \xE2\x80\x93 and one by one, the lights of its machines go out.", {}},
  {"", true, false, FLIGHT, 30, "The trench is caving in. Full throttle \xE2\x80\x93 straight up, towards the light.", {}},
  {"end2", false, false, 16.5f, -30, "", {{1.0f, "e_adm1", "Admiral Vance: \"Tidewatch to pilot \xE2\x80\x93 we have you on sonar. The deep has gone quiet. All the way down.\""},
                                         {8.6f, "e_adm2", "Admiral Vance: \"Welcome back to the surface, pilot. Take a breath of real air \xE2\x80\x93 you've earned it.\""}}},
  {"end3", false, false, 13.5f, 30, "", {{1.0f, "e_ozzo", "Ozzo: \"Hehehe... best customer I ever had! Come back soon, pilot \xE2\x80\x93 the ocean is big, and Ozzo always has new stock.\""}}},
  {"end4", false, false, 12, 30, "On the coral shelf, the reef grows over the silent machines and the fish come back. The deep is quiet again \xE2\x80\x93 but it is old, and it remembers.", {}},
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
      // a dark band behind the captions, so that they stay readable on bright pictures
      if (!s.text.empty() || !s.lines.empty()) {
        ctx.fillStyle(linear(0, H - 190, 0, H - 46).stop(0, "rgba(0,0,0,0)").stop(0.45, "rgba(0,0,0,0.5)").stop(1, "rgba(0,0,0,0.7)"));
        ctx.fillRect(0, H - 190, W, 144);
      }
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
