// STARHAUL (native): window, main loop, scaling, fullscreen, the state machine and the glue between flight and station
// (counterpart of main.js). The 3D view is drawn by the graphics card (world.cpp); menus and HUD are drawn with Blend2D
// into a transparent picture that is laid over it.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include "audio.h"
#include "canvas.h"
#include "glx.h"
#include "hud.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"
#include "ui.h"
bool Prof::on = false;
std::map<std::string, double> Prof::ms;
// Math.random(): a Mersenne twister, or (test runs with --seed) the xorshift generator of U.rng, which the browser
// version can be given too
static std::mt19937_64 mt{std::random_device{}()};
static bool seeded = false;
static U::Rng seededRng(1);
double U::random() { return seeded ? seededRng() : std::uniform_real_distribution<double>(0.0, 1.0)(mt); }
void U::seedRandom(uint32_t seed) { seeded = true; seededRng = U::Rng(seed); }
std::string U::fmt(double n) {
  long long v = (long long)std::floor(n);
  bool neg = v < 0;
  std::string s = std::to_string(neg ? -v : v), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return neg ? "-" + o : o;
}

namespace I = Input;
using namespace SH;

static std::map<std::string, std::unique_ptr<State>>& stateMap() { static std::map<std::string, std::unique_ptr<State>> m; return m; }
void registerState(const std::string& name, State* s) { stateMap()[name].reset(s); }

static SDL_Window* window = nullptr;
static SDL_GLContext context = nullptr;
static bool running = true, loading = false, redraw = true;
static double loadingT = 0, gameTime = 0, clockStart = 0;
static State* cur = nullptr;

/* ---------- sizing ----------
   The menus are laid out in units of 1/720 of the height of the window; a wider window shows more to the left and right.
   winW, winH: window in points, outW, outH: in pixels, hudW, hudH: the picture with the menus (at most 2560x1440). */
static double winW = 1280, winH = 720; static int outW = 1280, outH = 720, hudW = 0, hudH = 0;
static double viewW = 1280, viewH = 720, viewScale = 1, ox = 0, oy = 0, hudCap = 1440;
static BLImage hud; static Canvas canvas;
// pixels of the 3D view per point, at most, and the largest picture in megapixels
static const struct { double dpr, mp; } DETAIL[3] = {{0.75, 1.1}, {1.5, 2.6}, {2, 8.3}};
static struct { double scale = 1, time = 0, wait = 2, before = 0, peak = 0; int frames = 0, calm = 0, useless = 0, noRise = 0; bool rose = false; } load_;
static void resize() {
  if (window) {
    int w, h; SDL_GetWindowSize(window, &w, &h); winW = std::max(1, w); winH = std::max(1, h);
    SDL_GetWindowSizeInPixels(window, &outW, &outH); outW = std::max(1, outW); outH = std::max(1, outH);
  }
  auto& D = DETAIL[Main::quality];
  double page = outW / winW;
  UI::world.resize(winW, winH, std::min({page, D.dpr, std::sqrt(D.mp * 1e6 / (winW * winH))}) * load_.scale, Main::quality);
  redraw = true;
  viewH = 720; viewW = std::max(1120.0, std::floor(720 * winW / winH + 0.5));
  double k = std::min({1.0, hudCap / outH, hudCap * 16 / 9 / outW * std::max(1.0, (viewW / viewH) / (16.0 / 9))});
  int w = std::max(16, (int)std::lround(outW * k)), h = std::max(16, (int)std::lround(outH * k));
  if (w != hudW || h != hudH) { hudW = w; hudH = h; hud.create(w, h, BL_FORMAT_PRGB32); }
  viewScale = std::min(hudW / viewW, hudH / viewH);
  ox = (hudW - viewW * viewScale) / 2; oy = (hudH - viewH * viewScale) / 2;
}
// Watches the frame rate and draws the 3D view a little coarser when the graphics card cannot keep up, and finer again
// when it has time to spare. ULTRA always keeps the full picture.
static void adapt(double ms) {
  auto& L = load_;
  if (Main::quality == 2 || ms > 300) { L.time = L.frames = 0; return; }
  L.time += ms; L.frames++;
  if (L.time < 1000) return;
  double fps = 1000 * L.frames / L.time;
  auto step = [&](double s) { L.scale = U::clamp(s, 0.5, 1); L.wait = 1; resize(); };
  L.time = L.frames = 0;
  L.noRise--;
  if (L.wait > 0) { L.wait--; return; }
  L.peak = std::max(L.peak * 0.995, std::min(60.0, fps));
  if (L.before > 0) {  // was the last step of any use?
    L.useless = fps < L.before * 1.05 ? L.useless + 1 : 0; L.before = 0;
    if (L.useless >= 2) { L.useless = 0; step(1); L.wait = 60; return; }  // no: something else is slow, so keep the good picture
  }
  if (fps < 47 && L.scale > 0.5) { L.before = fps; L.calm = 0; if (L.rose) { L.noRise = 60; L.rose = false; } step(L.scale - 0.125); }
  else if (fps > L.peak * 0.95 && fps > 47 && L.scale < 1 && L.noRise <= 0) { if (++L.calm >= 6) { L.calm = 0; L.rose = true; step(L.scale + 0.125); } }
  else { L.calm = 0; L.rose = false; }
}

/* ---------- frame rate display (key V) ---------- */
static struct { double time = 0, work = 0; int frames = 0; std::string text; } fpsBox;
static void countFrame(double ms, double work) {
  auto& F = fpsBox;
  F.time += ms; F.frames++; F.work += work;
  if (F.time < 500) return;
  char b[96]; std::snprintf(b, sizeof b, "%d FPS · %.1f ms · %d × %d", (int)std::lround(1000 * F.frames / F.time), F.work / F.frames, UI::world.width(), UI::world.height());
  F.text = b; F.time = F.work = 0; F.frames = 0;
}

namespace Main {
std::string state = "title";
int quality = 1;
bool fps = false;
void setState(const std::string& name, const Arg& arg) {
  auto it = stateMap().find(name);
  if (it == stateMap().end()) return;
  state = name; cur = it->second.get();
  cur->enter(arg);
}
State* get(const std::string& name) { auto it = stateMap().find(name); return it == stateMap().end() ? nullptr : it->second.get(); }
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() { if (!window) return; bool fs = !isFullscreen(); SDL_SetWindowFullscreen(window, fs); Store::setBool("fullscreen", fs); }
void quit() { running = false; }
void setQuality(int q) { quality = q; Store::set("quality", (double)q); double peak = load_.peak; load_ = {}; load_.peak = peak; resize(); }
void setFps(bool on) { fps = on; fpsBox = {}; Store::setBool("fps", on); }
double scale() { return viewScale; }
double clock() { return SDL_GetTicksNS() / 1e9 - clockStart; }

/* ---------- things that happen a moment later ---------- */
struct Timer { double t; std::function<void()> fn; };
static std::vector<Timer> timers;
void later(double seconds, std::function<void()> fn) { timers.push_back({seconds, std::move(fn)}); }
void clearLater() { timers.clear(); }
static void runTimers(double dt) {
  std::vector<std::function<void()>> due;
  for (size_t i = 0; i < timers.size();) { if ((timers[i].t -= dt) <= 0) { due.push_back(std::move(timers[i].fn)); timers.erase(timers.begin() + i); } else i++; }
  for (auto& f : due) f();
}

/* ---------- the pointer disappears when the mouse is not used for a while ---------- */
static struct { bool arrow = true; double idle = 0; int shown = -1; } pointer;
void setCursor(bool arrow) { pointer.arrow = arrow; }
static void updatePointer(double dt) {
  static SDL_Cursor* look[2] = {nullptr, nullptr};
  if (!look[0]) { look[0] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_CROSSHAIR); look[1] = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT); }
  auto& m = I::mouse;
  pointer.idle = m.moved || m.clicked || m.rclicked || m.mclicked || m.wheel || m.buttons ? 0 : pointer.idle + dt;
  int want = pointer.idle > 2.5 ? 2 : pointer.arrow ? 1 : 0;
  if (want == pointer.shown) return;
  pointer.shown = want;
  if (want == 2) SDL_HideCursor(); else { SDL_SetCursor(look[want]); SDL_ShowCursor(); }
}

/* ---------- station and flight ---------- */
static void withSystem(std::function<void()> then) {
  const System& s = sys(); World& w = UI::world;
  if (w.S.sys == &s && w.S.ready) { then(); return; }
  loading = true; loadingT = 0;
  w.buildSystem(s, [then] { loading = false; then(); });
}
static void toStation(int tab) { Arg a; a.tab = tab; setState("docked", a); }
void dockAt() {
  withSystem([] {
    Flight& F = *UI::flight;
    F.resetPlayer();
    UI::world.playerVisible = UI::world.sysVisible = UI::world.skyVisible = true;
    F.mode = "docked";
    enterMarket();
    toStation(1);
  });
}
void launch() {
  Commander& c = G::cmdr;
  int illegal = illegalCargo();
  if (illegal > 0) { c.legal = std::min(255.0, c.legal + illegal); msg("Customs logged your illegal cargo", "#ff9040", 4); }
  save("career");
  UI::flight->resetPlayer();
  UI::flight->setView(0);
  UI::flight->begin("launch");
  setState("flight");
}
void endCareer() {
  dropSave("career");
  setState(!G::cmdr.cheated && !G::cheat && HS::rank(G::cmdr.score) >= 0 ? "nameentry" : "highscores");
}
static void connect() {
  Flight& F = *UI::flight;
  F.cb.dock = [] {
    Commander& c = G::cmdr;
    // offenders pay a fine on docking
    if (c.legal > 0 && c.legal < 50) {
      double fine = c.legal * 10;
      if (canPay(fine)) { pay(fine); c.legal = 0; msg("Fine paid: " + U::fmt(fine) + " Cr – your record is clean", "#ffd060", 4); }
    }
    UI::flight->resetPlayer();
    enterMarket();
    save("career");
    toStation(1);
  };
  F.cb.hyper = [](std::function<void()> done) { UI::world.buildSystem(sys(), std::move(done)); };
  F.cb.arrived = [] { msg("Welcome to " + sys().name, "#9ad8ff", 3); };
  F.cb.death = [] { G::cmdr.deaths++; setState("gameover"); };
  F.cb.escape = [] {
    Commander& c = G::cmdr;
    c.ship = "kestrel"; c.cargo = Hold(); c.cost = Hold(); c.equip = Fitted(); c.laserF = "pulse"; c.laserR = ""; c.missiles = 0; c.legal = 0; c.fuel = 7;
    msg("Your insurance replaced your ship with a Kestrel Mk II", "#ffd060", 5);
    UI::flight->resetPlayer();
    enterMarket();
    save("career");
    toStation(6);
  };
}
}  // namespace Main

/* ---------- secret ---------- */
static void toggleSecret() { G::cheat = !G::cheat; if (G::cheat && G::hasCmdr) G::cmdr.cheated = true; A::sfx(G::cheat ? "secret" : "secretOff"); }
static void checkSecret() {
  static std::string buf;
  static const char SECRET[] = {77, 73, 76, 75, 89, 87, 65, 89, 0};
  if (Main::state == "nameentry" || Main::state == "newcareer") { buf.clear(); return; }
  for (auto& ch : I::typed) { if (ch.size() == 1) buf += (char)std::toupper((unsigned char)ch[0]); if (buf.size() > 12) buf.erase(0, buf.size() - 12); }
  if (buf.size() >= 8 && buf.compare(buf.size() - 8, 8, SECRET) == 0) { buf.clear(); toggleSecret(); }
  static const std::vector<int> PADSEQ = {12, 12, 13, 13, 14, 15, 14, 15, 1, 0};
  if (I::seq.size() >= 10 && std::equal(PADSEQ.begin(), PADSEQ.end(), I::seq.end() - 10)) { I::seq.clear(); toggleSecret(); }
}
static void globalKeys() {
  if (I::key("F11")) Main::toggleFullscreen();
  if (UI::typing()) return;  // letters belong to a name, a question or the star map
  if (I::key("KeyF")) Main::toggleFullscreen();
  if (I::key("KeyN")) A::toggleMute();
  if (I::key("KeyV")) { Main::setFps(!Main::fps); A::sfx("menuMove"); }
}

// window -> units of the menus
static void toLogical(float x, float y, I::Mouse& m) {
  double k = hudW / winW;
  m.x = (x * k - ox) / viewScale; m.y = (y * hudH / winH - oy) / viewScale;
  m.nx = (m.x - viewW / 2) / (viewH / 2); m.ny = (m.y - viewH / 2) / (viewH / 2);
}

/* ---------- one frame ---------- */
static void advance(double dt) {
  if (loading) { loadingT += dt; return; }
  Main::runTimers(UI::still() ? 0 : dt);
  if (cur) cur->update(dt);
  if (Main::state != "flight") updateMessages(dt);
}
static void frameInput(double dt) {
  I::poll(dt);
  A::tick(dt);
  checkSecret();
  globalKeys();
  if (!loading && cur) cur->input(dt, viewW, viewH);
}
static void render(double dt, double ms) {
  static bool stillShown = false, odd = false;
  World& w = UI::world;
  bool show3D = cur && cur->uses3D() && (w.S.ready || UI::flight->mode == "jump"), still = UI::still(), havePreview = false;
  double pr[4], ang = 0; std::string pship;
  if (show3D) {
    // a paused flight is a still picture: it is drawn once. The slow view behind the station menus gets every second frame.
    if (!still) w.update(dt, gameTime);
    odd = !odd;
    if (redraw || !(still ? stillShown : Main::state == "docked" && odd && ms < 25)) { w.render(Main::clock()); redraw = false; }
    stillShown = still;
  } else redraw = true;
  { PROF("menus");
    canvas.begin(hud, viewScale, 2);
    canvas.c.clear_all();
    canvas.smoothing(true); canvas.lineJoin(BL_STROKE_JOIN_MITER_CLIP); canvas.lineCap(BL_STROKE_CAP_BUTT); canvas.c.set_stroke_miter_limit(10);
    canvas.c.translate(ox / viewScale, oy / viewScale);
    if (cur && !(loading && Main::state == "docked")) cur->draw(canvas, viewW, viewH);
    if (loading) {
      canvas.fillStyle("rgba(2,4,10,0.6)"); canvas.fillRect(0, 0, viewW, viewH);
      text(canvas, "Charting the system" + std::string(1 + (int)std::floor(loadingT * 3) % 3, '.'), viewW / 2, viewH / 2, 22, "#9ad8ff", Align::Center, Family::Logo, 700);
    }
    if (Main::fps && !fpsBox.text.empty()) {
      canvas.font(600, 13);
      double tw = canvas.measureText(fpsBox.text) + 20;
      canvas.fillStyle("rgba(2,6,14,0.75)"); canvas.fillRect(viewW / 2 - tw / 2, 1, tw, 17);
      text(canvas, fpsBox.text, viewW / 2, 10, 13, "#ffd040", Align::Center);
    }
    canvas.end();
  }
  if (show3D && UI::preview(pr, pship, ang)) {
    const double kx = (double)outW / hudW, ky = (double)outH / hudH;
    pr[0] = (pr[0] * viewScale + ox) * kx; pr[1] = (pr[1] * viewScale + oy) * ky; pr[2] *= viewScale * kx; pr[3] *= viewScale * ky;
    w.renderPreview(pship, ang, (int)std::lround(pr[2]), (int)std::lround(pr[3]), Main::clock());
    havePreview = true;
  }
  w.compose(outW, outH, show3D, havePreview ? pr : nullptr);
  BLImageData d; hud.get_data(&d);
  w.overlay((const uint8_t*)d.pixel_data, hudW, hudH, (int)d.stride);
  if (show3D && !still) adapt(ms);
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/starhaul/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/fonts/Orbitron-700.ttf")) return b + "data";
  if (exists(b + "../share/starhaul/data/fonts/Orbitron-700.ttf")) return b + "../share/starhaul/data";
  return b + "data";
}
// settings and the career: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  if (const char* t = SDL_getenv("SH_PREF")) return std::string(t) + "/";
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "Starhaul-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "starhaul");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}
// a window with OpenGL 3.3, or OpenGL ES 3.0 where that is all there is
static bool openWindow(int w, int h, SDL_WindowFlags flags) {
  struct { int profile, major, minor; } tries[3] = {{SDL_GL_CONTEXT_PROFILE_CORE, 3, 3}, {SDL_GL_CONTEXT_PROFILE_ES, 3, 0}, {0, 0, 0}};
  int first = SDL_getenv("SH_GLES") ? 1 : 0;
  for (int i = first; i < 2; i++) {
    SDL_GL_ResetAttributes();
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, tries[i].profile);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, tries[i].major);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, tries[i].minor);
    if (i == 0) SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    window = SDL_CreateWindow("Starhaul", w, h, SDL_WINDOW_OPENGL | flags);
    if (!window) continue;
    context = SDL_GL_CreateContext(window);
    if (context && gl::load()) return true;
    if (context) SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    window = nullptr; context = nullptr;
  }
  return false;
}

/* ---------- test mode: used to compare with the browser version ----------
   --test, --size WxH, --quality 0-2, --seconds N, --shot FILE.png, --series SECONDS PREFIX, --state NAME, --back flight,
   --career (new commander at the station), --system GALAXY,INDEX, --ship ID, --fit (all equipment), --tab N, --row N,
   --launch, --arrive (out of hyperspace), --view 0-4, --orbit DISTANCE,AZIMUTH,HEIGHT (in planet radii, looking at it),
   --near DISTANCE,AZIMUTH,HEIGHT (looking at the station), --spawn KIND,N,DISTANCE@seconds (kinds of encounters or ship:TYPE), --boom SIZE@seconds, --pause, --map, --cheat,
   --autopilot, --jump GALAXY,INDEX@seconds, --dock SECONDS (docking computer on), --legal N, --kills N, --missiles N, --press KEY@seconds, --click X,Y@seconds, --move X,Y@seconds, --seed N, --prof,
   --headless (rules only), --galaxies FILE, --song MOOD, --sfx NAME@seconds,..., --log (state every second), --step SECONDS */
static std::vector<double> numbers(const std::string& s) { std::vector<double> v; size_t p = 0; while (p <= s.size()) { size_t q = s.find(',', p); if (q == std::string::npos) q = s.size(); v.push_back(std::atof(s.substr(p, q - p).c_str())); p = q + 1; } return v; }
static bool writePng(const std::string& file) {
  std::vector<uint8_t> px; UI::world.readBack(px, outW, outH);
  BLImage im(outW, outH, BL_FORMAT_XRGB32); BLImageData d; im.make_mutable(&d);
  for (int y = 0; y < outH; y++) { uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride); const uint8_t* s = &px[(size_t)y * outW * 4]; for (int x = 0; x < outW; x++, s += 4) o[x] = 0xFF000000u | s[0] << 16 | s[1] << 8 | s[2]; }
  return im.write_to_file(file.c_str()) == BL_SUCCESS;
}
struct TestOpt {
  std::string shot, prefix, state, back, ship, song;
  double seconds = 1, series = 0, step = 1.0 / 60, dock = -1, legal = 0, kills = 0; int missiles = -1; long seed = -1;
  int w = 1280, h = 720, tab = -1, row = -1, view = -1, gi = -1, si = -1;
  bool career = false, fit = false, launch = false, arrive = false, misjump = false, pause = false, map = false, headless = false, log = false, autopilot = false;
  std::vector<double> orbit, close;
  std::vector<std::pair<std::string, double>> spawn, press, boom, jump, sfx, click, move;
};
static TestOpt T;
static void parseTest(int argc, char** argv) {
  auto at = [](std::string v, std::vector<std::pair<std::string, double>>& to) { size_t p = v.find('@'); to.push_back({v.substr(0, p), p == std::string::npos ? 0 : std::atof(v.c_str() + p + 1)}); };
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--size") { std::string v = next(); T.w = std::atoi(v.c_str()); T.h = std::atoi(v.c_str() + v.find('x') + 1); }
    else if (a == "--quality") Main::quality = std::atoi(next().c_str());
    else if (a == "--seconds") T.seconds = std::atof(next().c_str());
    else if (a == "--step") T.step = std::atof(next().c_str());
    else if (a == "--shot") T.shot = next();
    else if (a == "--series") { T.series = std::atof(next().c_str()); T.prefix = next(); }
    else if (a == "--state") T.state = next(); else if (a == "--back") T.back = next();
    else if (a == "--career") T.career = true;
    else if (a == "--system") { auto v = numbers(next()); T.gi = (int)v[0]; T.si = (int)v[1]; }
    else if (a == "--ship") T.ship = next(); else if (a == "--fit") T.fit = true;
    else if (a == "--tab") T.tab = std::atoi(next().c_str()); else if (a == "--row") T.row = std::atoi(next().c_str());
    else if (a == "--launch") T.launch = true; else if (a == "--arrive") T.arrive = true; else if (a == "--misjump") T.arrive = T.misjump = true;
    else if (a == "--view") T.view = std::atoi(next().c_str());
    else if (a == "--orbit") T.orbit = numbers(next()); else if (a == "--near") T.close = numbers(next());
    else if (a == "--spawn") at(next(), T.spawn); else if (a == "--boom") at(next(), T.boom); else if (a == "--jump") at(next(), T.jump);
    else if (a == "--press") at(next(), T.press); else if (a == "--click") at(next(), T.click); else if (a == "--move") at(next(), T.move);
    else if (a == "--sfx") { std::string v = next() + ","; size_t p = 0, q; while ((q = v.find(',', p)) != std::string::npos) { at(v.substr(p, q - p), T.sfx); p = q + 1; } }
    else if (a == "--pause") T.pause = true; else if (a == "--map") T.map = true; else if (a == "--cheat") G::cheat = true; else if (a == "--autopilot") T.autopilot = true;
    else if (a == "--seed") { T.seed = std::atol(next().c_str()); U::seedRandom((uint32_t)T.seed); }
    else if (a == "--dock") T.dock = std::atof(next().c_str()); else if (a == "--legal") T.legal = std::atof(next().c_str()); else if (a == "--kills") T.kills = std::atof(next().c_str()); else if (a == "--missiles") T.missiles = std::atoi(next().c_str());
    else if (a == "--galaxies") {  // all star systems and one market each as text
      if (FILE* f = std::fopen(next().c_str(), "w")) {
        for (int g = 0; g < GALAXIES; g++) for (auto& s : galaxy(g)) {
          std::fprintf(f, "%d,%d|%s|%s|%s|%s|%.17g|%.17g|%.17g|%.17g|%d|%d|%d|%d|%d|%u|%d|%s|%.17g|%.17g|%.17g|%s|%s|%.17g|%d%d|%.17g|%.17g|%.17g", g, s.i, s.name.c_str(), s.species.c_str(), s.desc.c_str(), s.ptype.c_str(), s.x, s.y, s.pop, s.prod, s.gov, s.econ, s.tech, s.radius, s.moons, s.seed, s.rings ? 1 : 0, s.star->cls.c_str(), s.nebula[0], s.nebula[1], s.nebula[2], s.looks.map.c_str(), s.looks.ring.c_str(), s.looks.turn, s.looks.mirror ? 1 : 0, s.looks.flip ? 1 : 0, s.looks.tint[0], s.looks.rx, s.looks.ry);
          for (auto& m : market(s, (s.i * 7) % 256)) std::fprintf(f, "|%.17g:%d", m.price, m.qty);
          std::fprintf(f, "\n");
        }
        std::fclose(f);
      }
    }
    else if (a == "--prof") Prof::on = true; else if (a == "--headless") T.headless = true; else if (a == "--log") T.log = true; else if (a == "--song") T.song = next();
  }
}
static void testStart() {
  World& w = UI::world; Flight& F = *UI::flight;
  Main::setState("title");
  if (T.career || T.launch || T.arrive || T.gi >= 0) {
    G::cmdr = newCommander("JAMESON"); G::hasCmdr = true;
    if (T.gi >= 0) { G::cmdr.gi = T.gi; G::cmdr.si = T.si; }
    if (!T.ship.empty()) { G::cmdr.ship = T.ship; G::cmdr.fuel = fuelMax(); G::cmdr.missiles = shipDef().missiles; }
    if (T.fit) { for (auto& e : EQUIP) if (bool* on = G::cmdr.equip.slot(e.id)) *on = true; G::cmdr.laserF = "military"; G::cmdr.laserR = "beam"; G::cmdr.credits = 100000; }
    Main::dockAt(); w.waitReady();
    if (T.tab >= 0) { Arg a; a.tab = T.tab; Main::setState("docked", a); }
    if (T.row >= 0) UI::shipyardRow(T.row);
    G::cmdr.legal = T.legal; G::cmdr.killPts = T.kills; if (T.missiles >= 0) G::cmdr.missiles = T.missiles;
    if (T.seed >= 0) U::seedRandom((uint32_t)T.seed);
    if (T.launch) Main::launch();
    if (T.arrive) { F.resetPlayer(); F.setView(0); F.begin(T.misjump ? "misjump" : "hyper"); Main::setState("flight"); }
    G::autopilot = T.autopilot;
    auto look = [&](const std::vector<double>& o, const Vec3& at, double unit) { double a = o[1] * U::PI / 180; Vec3 d(std::sin(a), o.size() > 2 ? o[2] : 0, std::cos(a)); w.player.pos = at + d.normalized() * (o[0] * unit); w.player.q = Quat::lookAt(w.player.pos, at, Vec3(0, 1, 0)); F.p.speed = 0; };
    if (!T.orbit.empty()) look(T.orbit, Vec3(), w.S.R);
    if (!T.close.empty()) look(T.close, w.S.station.pos, 1);
    if (!T.orbit.empty() || !T.close.empty()) F.clearEnts();
    if (T.view >= 0) F.setView(T.view);
    if (T.map) UI::openMap();
    if (T.pause) UI::openPause();
  }
  if (!T.state.empty()) { Arg a; a.back = T.back; Main::setState(T.state, a); }
  if (!T.song.empty()) A::playSong(T.song);
}
static int testRun() {
  testStart();
  int n = std::max(1, (int)std::lround(T.seconds / T.step)), frames = 0; double upd = 0, ren = 0, longest = 0;
  auto now = [] { return std::chrono::steady_clock::now(); };
  auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
  auto due = [&](double t, int i) { return std::fabs(i * T.step - t) < T.step / 2; };
  std::string last = Main::state + "/" + UI::flight->mode;
  for (int i = 0; i < n && running; i++) {
    for (auto& [k, t] : T.press) { if (due(t, i)) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); I::lastDevice = "keyboard"; if (k.size() == 4 && k.rfind("Key", 0) == 0) I::typed.push_back(k.substr(3)); } if (due(t + 0.1, i)) I::keys.erase(k); }
    for (int k = 0; k < 2; k++) for (auto& [c, t] : k ? T.move : T.click) if (due(t, i)) { auto v = numbers(c); auto& m = I::mouse; m.x = v[0]; m.y = v[1]; m.nx = (m.x - viewW / 2) / (viewH / 2); m.ny = (m.y - viewH / 2) / (viewH / 2); m.moved = m.inside = true; I::lastDevice = "mouse"; if (!k) m.clicked = true; }
    for (auto& [s, t] : T.sfx) if (due(t, i)) A::sfx(s);
    for (auto& [s, t] : T.spawn) if (due(t, i)) {
      World& w = UI::world; Flight& F = *UI::flight;
      auto v = numbers(s.substr(s.find(',') + 1)); std::string kind = s.substr(0, s.find(','));
      Vec3 at = w.player.pos.addScaled(w.player.fwd(), v.size() > 1 ? v[1] : 1500);
      if (kind.rfind("ship:", 0) == 0) { SpawnOpt o; Quat q = Quat::euler(0.3, 0.9, 0); o.quat = &q; o.speed = 0; F.spawn(kind.substr(5), at, o); } else F.encounter(kind, at, (int)v[0]);
    }
    if (T.dock >= 0 && due(T.dock, i)) UI::flight->toggleDockComputer();
    for (auto& [s, t] : T.boom) if (due(t, i)) UI::world.explode(UI::world.player.pos.addScaled(UI::world.player.fwd(), 900), std::atof(s.c_str()));
    for (auto& [s, t] : T.jump) if (due(t, i)) { auto v = numbers(s); G::cmdr.target = (int)v[1]; UI::flight->startHyper(false); if (!UI::flight->p.hyperOn) std::printf("no jump: %s\n", G::msgs.empty() ? "" : G::msgs.back().text.c_str()); }
    auto t0 = now();
    UI::world.waitReady();
    frameInput(T.step); advance(T.step); gameTime += T.step;
    A::pump(T.step);
    auto t1 = now();
    double u = ms(t0, t1); upd += u; longest = std::max(longest, u);
    bool shotNow = T.series > 0 && i % std::max(1, (int)std::lround(T.series / T.step)) == 0;
    if (!T.headless) {
      if (i == n - 1 || shotNow || Prof::on) { redraw = true; render(T.step, 16); gl::Finish(); frames++; ren += ms(t1, now()); if (shotNow) { char f[600]; std::snprintf(f, sizeof f, "%s%04d.png", T.prefix.c_str(), (int)std::lround(i * T.step * 10)); writePng(f); } SDL_GL_SwapWindow(window); }
      else if (!UI::still()) UI::world.update(T.step, gameTime);
    } else if (!UI::still()) UI::world.update(T.step, gameTime);
    I::endFrame();
    std::string st = Main::state + "/" + UI::flight->mode;
    if (st != last) { std::printf("%7.2f s: %s -> %s\n", i * T.step, last.c_str(), st.c_str()); last = st; }
    if (T.log && i % (int)std::lround(1 / T.step) == 0) {
      auto& F = *UI::flight; auto& p = F.p; auto& q = UI::world.player;
      std::printf("%5.0f s pos %.3f %.3f %.3f q %.5f %.5f %.5f %.5f v %.2f sh %.2f %.2f en %.2f ents %zu cr %.1f kills %g legal %g mood %s", i * T.step, q.pos.x, q.pos.y, q.pos.z, q.q.x, q.q.y, q.q.z, q.q.w, p.speed, p.shF, p.shA, p.energy, F.ents.size(), G::cmdr.credits, G::cmdr.killPts, G::cmdr.legal, F.mood.c_str());
      for (auto& e : F.ents) std::printf(" | %s %.2f %.2f %.2f %.2f", e->type.c_str(), e->pos().x, e->pos().y, e->pos().z, e->energy);
      if (SDL_getenv("SH_AUDIO_WAV")) std::printf(" | music %s", A::nowPlaying().c_str());
      std::printf("\n");
    }
  }
  if (!T.shot.empty() && !T.headless) writePng(T.shot);
  std::printf("%s, 3D %dx%d, menus %dx%d, update %.3f ms (longest %.1f), %d pictures %.2f ms\n", (Main::state + "/" + UI::flight->mode).c_str(), UI::world.width(), UI::world.height(), hudW, hudH, upd / n, longest, frames, ren / std::max(1, frames));
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

static void setIcon(const std::string& file) {
  // Blend2D keeps premultiplied pixels, SDL wants straight alpha
  BLImage icon;
  if (icon.read_from_file(file.c_str()) != BL_SUCCESS) return;
  icon.convert(BL_FORMAT_PRGB32);
  BLImageData d; icon.make_mutable(&d);
  for (int y = 0; y < d.size.h; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
    for (int x = 0; x < d.size.w; x++) { uint32_t p = row[x], a = p >> 24; if (a && a < 255) row[x] = (a << 24) | (std::min(255u, ((p >> 16) & 255) * 255 / a) << 16) | (std::min(255u, ((p >> 8) & 255) * 255 / a) << 8) | std::min(255u, (p & 255) * 255 / a); }
  }
  if (SDL_Surface* ic = SDL_CreateSurfaceFrom(d.size.w, d.size.h, SDL_PIXELFORMAT_ARGB8888, d.pixel_data, (int)d.stride)) { SDL_SetWindowIcon(window, ic); SDL_DestroySurface(ic); }
}
static int fail(const char* text) {
  std::fprintf(stderr, "%s\n", text);
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Starhaul", text, window);
  return 1;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Starhaul", "1.0", "io.github.wagiminator.Starhaul");
  Store::init(prefDir());
  Main::quality = (int)U::clamp(Store::getNum("quality", 1), 0, 2);
  if (test) parseTest(argc, argv);
  bool visible = !(test && T.headless);
  if (!SDL_Init(visible ? SDL_INIT_VIDEO | (test ? 0 : SDL_INIT_GAMEPAD) : 0)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts") || !loadModels(data + "/models")) return fail(("The game data are missing in " + data).c_str());
  Main::fps = Store::getBool("fps", false);
  World& w = UI::world;
  if (visible) {
    bool fs = !test && !windowed && Store::getBool("fullscreen", true);
    if (!openWindow(test ? T.w : 1280, test ? T.h : 720, test ? 0 : SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0)))
      return fail("Starhaul needs OpenGL 3.3 or OpenGL ES 3.0. Please check the driver of your graphics card.");
    if (!test) { SDL_SetWindowMinimumSize(window, 640, 360); setIcon(data + "/icon.png"); }
    if (SDL_getenv("SH_FPS") || test) std::printf("%s, %s\n", (const char*)gl::GetString(gl::RENDERER), (const char*)gl::GetString(gl::VERSION));
  } else { w.headless = true; winW = outW = T.w; winH = outH = T.h; }
  if (!w.init(data)) return fail(("The pictures are missing in " + data).c_str());
  UI::init(data);
  Main::connect();
  if (visible) resize();
  if (test) {
    if (SDL_getenv("SH_AUDIO_WAV")) A::init(data);
    int r = testRun();
    A::shutdown(); UI::shutdown(); w.shutdown();
    if (context) SDL_GL_DestroyContext(context);
    SDL_Quit();
    return r;
  }
  A::init(data);
  SDL_GL_SetSwapInterval(1);
  SDL_StartTextInput(window);
  // like the other native builds: no start picture, straight into the main menu with its music
  Main::setState("title");

  const double freq = (double)SDL_GetPerformanceFrequency();
  Uint64 last = SDL_GetPerformanceCounter(), frameStart = last;
  int interval = 0;
  SDL_GL_GetSwapInterval(&interval);
  bool limiter = interval == 0, screenAwake = false;  // frame limiter for when vsync does not hold the loop back
  auto period = [&] {
    const SDL_DisplayMode* dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    double hz = dm && dm->refresh_rate > 20 ? dm->refresh_rate : 60, cap = Store::getNum("maxFps", 0);
    if (cap >= 30 && cap < hz) { hz = cap; limiter = true; }
    return 1.0 / std::min(hz, 240.0);
  };
  SDL_EnableScreenSaver();
  double framePeriod = period(), loopAcc = 0, workAcc = 0; int loopN = 0;
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) UI::pauseFlight();
      if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) resize();
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double ms = (now - last) * 1000 / freq, dt = U::clamp(ms / 1000, 0, 0.05);
    last = now;
    gameTime += dt;
    UI::world.poll();
    Main::updatePointer(dt);
    frameInput(dt);
    advance(dt);
    // keep the screen awake (gamepad input does not reset the screen saver), except in the pause
    bool awake = !UI::still(), minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    A::setHidden(minimized);
    if (!minimized) render(dt, ms);
    I::endFrame();
    double work = (SDL_GetPerformanceCounter() - now) * 1000 / freq;
    if (Main::fps) countFrame(ms, work);
    if (!minimized) SDL_GL_SwapWindow(window);
    loopAcc += ms / 1000; workAcc += work;
    if (++loopN == 120) {
      framePeriod = period();
      double load = Prof::ms["menus"] / 120 / 1000;
      // drawing the menus takes most of the frame: their picture gets smaller, not below 720 lines
      if (load > framePeriod * 0.5 && hudH > 720) { hudCap = std::max(720.0, std::min(hudCap, (double)hudH) - 180); resize(); }
      if (SDL_getenv("SH_FPS")) std::printf("%.1f fps, work %.2f ms, menus %.2f ms, 3D %.2f ms, upload %.2f ms, 3D %dx%d, menus %dx%d, limiter %d\n", loopN / loopAcc, workAcc / loopN, Prof::ms["menus"] / 120, Prof::ms["3D"] / 120, Prof::ms["overlay"] / 120, UI::world.width(), UI::world.height(), hudW, hudH, (int)limiter);
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      Prof::ms.clear(); loopAcc = workAcc = 0; loopN = 0;
    }
    Prof::on = true;
    if (limiter || minimized) {
      double target = minimized ? 0.05 : framePeriod, spent = (SDL_GetPerformanceCounter() - frameStart) / freq;
      if (target - spent > 0.0005) SDL_DelayPrecise((Uint64)((target - spent) * 1e9));
    }
    frameStart = SDL_GetPerformanceCounter();
  }
  A::shutdown();
  UI::shutdown();
  UI::world.shutdown();
  SDL_GL_DestroyContext(context);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
