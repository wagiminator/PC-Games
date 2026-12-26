// STARLANE COMMAND (native): window, main loop, scaling, fullscreen and the state machine (counterpart of main.js).
// The game is drawn on the CPU with Blend2D into a 1280x720 picture; the graphics card only scales it to the window or screen.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"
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
using SL::H;
using SL::W;

static std::map<std::string, std::unique_ptr<State>>& stateMap() { static std::map<std::string, std::unique_ptr<State>> m; return m; }
void registerState(const std::string& name, State* s) { stateMap()[name].reset(s); }

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* frameTex = nullptr;
static bool running = true;
static State* cur = nullptr;
static SDL_FRect dst{0, 0, W, H};
static double clockStart = 0;

namespace Main {
std::string state = "title";
bool keepAwake = true;
void setState(const std::string& name, const Arg& arg) {
  auto& m = stateMap();
  auto it = m.find(name);
  if (it == m.end()) return;
  state = name;
  cur = it->second.get();
  cur->enter(arg);
}
State* current() { return cur; }
State* get(const std::string& name) { auto it = stateMap().find(name); return it == stateMap().end() ? nullptr : it->second.get(); }
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() {
  if (!window) return;
  bool fs = !isFullscreen();
  SDL_SetWindowFullscreen(window, fs);
  Store::setBool("fullscreen", fs);
}
void quit() { running = false; }
static void setCursor(bool visible) { if (!window) return; if (visible) SDL_ShowCursor(); else SDL_HideCursor(); }
}  // namespace Main

/* ---------- the game's own, larger mouse pointer as a hardware cursor (no lag behind the mouse) ---------- */
static SDL_Cursor* gameCursor = nullptr;
static int cursorKey = 0;
// a picture of the pointer at k pixels per logical pixel, as an SDL surface with straight alpha
static SDL_Surface* cursorSurface(double k) {
  const double pad = 2;
  int w = (int)std::ceil((SL::D::POINTER_W + pad * 2) * k), h = (int)std::ceil((SL::D::POINTER_H + pad * 2) * k);
  BLImage img(w, h, BL_FORMAT_PRGB32);
  Canvas c;
  c.begin(img, k, 0);
  c.c.clear_all();
  SL::D::pointer(c, pad - 2, pad - 2);  // the tip lies at (pad, pad)
  c.end();
  BLImageData d;
  img.get_data(&d);
  SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
  if (!s) return nullptr;
  for (int y = 0; y < h; y++) {
    const uint32_t* src = (const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)y * d.stride);
    uint32_t* dst = (uint32_t*)((uint8_t*)s->pixels + (size_t)y * s->pitch);
    for (int x = 0; x < w; x++) {
      uint32_t p = src[x], a = p >> 24;
      dst[x] = a == 0 ? 0 : a == 255 ? p : (a << 24) | (std::min(255u, ((p >> 16) & 255) * 255 / a) << 16) | (std::min(255u, ((p >> 8) & 255) * 255 / a) << 8) | std::min(255u, (p & 255) * 255 / a);
    }
  }
  return s;
}
// the pointer grows with the game on the screen: built again when the scale changes
static void updateCursor() {
  if (!window || dst.w <= 0) return;
  int ww, wh, pw, ph;
  SDL_GetWindowSize(window, &ww, &wh);
  SDL_GetWindowSizeInPixels(window, &pw, &ph);
  double density = ww > 0 ? (double)pw / ww : 1;
  double kPix = std::max(0.75, (double)dst.w / W), kPt = kPix / density;
  int key = (int)std::lround(kPix * 100) * 1000 + (int)std::lround(density * 100);
  if (key == cursorKey) return;
  cursorKey = key;
  SDL_Surface* base = cursorSurface(kPt);
  if (!base) return;
  if (density > 1.01) { SDL_Surface* hi = cursorSurface(kPix); if (hi) { SDL_AddSurfaceAlternateImage(base, hi); SDL_DestroySurface(hi); } }
  SDL_Cursor* cur = SDL_CreateColorCursor(base, (int)std::lround(2 * kPt), (int)std::lround(2 * kPt));
  SDL_DestroySurface(base);
  if (!cur) return;
  SDL_SetCursor(cur);
  if (gameCursor) SDL_DestroyCursor(gameCursor);
  gameCursor = cur;
}
namespace Main {
double clock() { return SDL_GetTicksNS() / 1e9 - clockStart; }
struct Timer { float t; std::function<void()> fn; };
static std::vector<Timer> timers;
void later(float seconds, std::function<void()> fn) { timers.push_back({seconds, std::move(fn)}); }
void runTimers(float dt) {
  std::vector<std::function<void()>> due;
  for (size_t i = 0; i < timers.size();) {
    if ((timers[i].t -= dt) <= 0) { due.push_back(std::move(timers[i].fn)); timers.erase(timers.begin() + i); }
    else i++;
  }
  for (auto& f : due) f();
}
}  // namespace Main

// window pixels -> game pixels
static void toLogical(float x, float y, float& lx, float& ly) {
  float px = x, py = y;
  if (window) {
    int ww, wh, pw, ph;
    SDL_GetWindowSize(window, &ww, &wh);
    SDL_GetWindowSizeInPixels(window, &pw, &ph);
    if (ww > 0) { px = x * pw / ww; py = y * ph / wh; }
  }
  lx = (px - dst.x) * W / dst.w;
  ly = (py - dst.y) * H / dst.h;
}

/* ---------- drawing a frame ----------
   The game is drawn in logical pixels (1280x720, as in the browser) into a picture at the resolution of the screen or
   window, at most 2560x1440 (the browser version's limit). If frames take too long, the resolution goes down in steps.
   settings.txt: renderScale=0 (automatic) or a fixed 1 to 2. */
static BLImage frame;
static Canvas canvas;
static double renderScale = 1, autoCap = 2;
static int frameW = 0, frameH = 0;
static void setRenderScale(double k) {
  int pw = (int)std::lround(W * k), ph = (int)std::lround(H * k);
  if (pw == frameW && ph == frameH) return;
  frameW = pw; frameH = ph;
  renderScale = (double)pw / W;
  frame.create(pw, ph, BL_FORMAT_PRGB32);
  if (renderer) {
    if (frameTex) SDL_DestroyTexture(frameTex);
    frameTex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, pw, ph);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(frameTex, SDL_SCALEMODE_LINEAR);
  }
}
// the resolution for an output of ow x oh pixels
static double wantedScale(int ow, int oh) {
  double fixed = Store::getNum("renderScale", 0);
  if (fixed >= 1) return std::min(2.0, fixed);
  double fit = std::min(ow / (double)W, oh / (double)H);
  return std::max(1.0, std::min(autoCap, fit));
}
static void renderFrame() {
  canvas.begin(frame, renderScale, 2);
  canvas.smoothing(true);
  // the canvas defaults: butt caps, miter joins with a limit of 10
  canvas.lineJoin(BL_STROKE_JOIN_MITER_CLIP);
  canvas.lineCap(BL_STROKE_CAP_BUTT);
  canvas.c.set_stroke_miter_limit(10);
  canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) {
    canvas.save();
    canvas.clipRect(0, 0, W, H);
    cur->draw(canvas);
    canvas.restore();
  }
  canvas.end();
}
static void present() {
  BLImageData d;
  frame.get_data(&d);
  SDL_UpdateTexture(frameTex, nullptr, d.pixel_data, (int)d.stride);
  int ow, oh;
  SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
  float s = std::min((float)ow / W, (float)oh / H);
  float vw = std::round(W * s), vh = std::round(H * s);
  dst = {std::round((ow - vw) / 2), std::round((oh - vh) / 2), vw, vh};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  SDL_RenderPresent(renderer);
  updateCursor();
  // the next frame at the resolution of the output; not before this one is shown, since a new size needs a new, empty texture
  setRenderScale(wantedScale(ow, oh));
}

static void globalKeys() {
  if (I::pressed.count("KeyF") || I::pressed.count("F11")) Main::toggleFullscreen();
  if (I::pressed.count("KeyM")) A::toggleMute();
}

/* ---------- one display frame: input once, then the simulation in steps of 1/60 s (as main.js) ---------- */
static const double STEP = 1.0 / 60;
static double acc = 0;
static void frameInput(float dt) {
  I::poll(dt);
  A::tick(dt);
  globalKeys();
  if (cur) cur->input(dt);
}
// (true when at least one step ran: only then is there something new to draw)
static bool steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP && n < 6) { if (cur) cur->update(STEP); Main::runTimers((float)STEP); acc -= STEP; n++; }
  if (n == 6) acc = 0;
  Main::setCursor(!I::showCursor());
  return n > 0;
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/starlanecommand/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/fonts/Orbitron-700.ttf")) return b + "data";
  if (exists(b + "../share/starlanecommand/data/fonts/Orbitron-700.ttf")) return b + "../share/starlanecommand/data";
  return b + "data";
}
// settings and the campaign progress: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "StarlaneCommand-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "starlanecommand");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
// --state S (title, missions, skirmish, options, help, results), --briefing N, --mission N (campaign operation 1-8),
// --skirmish PLAYERS,SIZE,LEVEL,SEED, --auto (the computer also commands Blue), --sim SECONDS (run the operation that
// long without drawing first, like Main.simulate in the browser), --dump FILE (the state of the simulation as text),
// --select KEY (select a system), --menu (open the pause menu), --freeze (a still picture: no more steps), --speed N (0-2), --press KEY@seconds,
// --click X,Y@seconds, --rclick X,Y@seconds, --move X,Y@seconds, --hold X,Y@seconds, --release @seconds, --seconds N,
// --every N, --shot file.png, --scale K, --prof, --seed N (Math.random as U.rng(N), as the browser test harness does),
// --song NAME, --sfx NAME@sec,..., --jingle NAME, --say TEXT, --series SECONDS PREFIX (a picture every few seconds)
namespace SL { namespace Test {
void startMission(int idx); void startSkirmish(const SkirmishOpt& o); void autoBlue(); void simulate(double seconds);
void dump(const std::string& file); void select(const std::string& key); void openMenu(); void setSpeed(int i); void freeze();
} }
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start, song, jingle, dumpFile, selectKey, sayText;
  std::vector<std::pair<std::string, float>> sfxAt;
  double seconds = 2, holdKeys = 3 * STEP, simSeconds = 0;
  int every = 1, frames = 0, mission = 0, briefing = 0, speed = -1;
  bool autoOn = false, menuOn = false, skirmishOn = false, freezeOn = false;
  SL::SkirmishOpt sk;
  double seriesEvery = 0;
  std::string seriesPrefix;
  std::vector<std::pair<std::string, float>> presses;
  struct Click { float x, y, at; int kind; };  // 0 click, 1 move, 2 hold, 3 release, 4 right click
  std::vector<Click> clicks;
  setRenderScale(1);
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--mission") mission = std::stoi(next());
    else if (a == "--briefing") briefing = std::stoi(next());
    else if (a == "--skirmish") {
      std::string v = next() + ",";
      std::vector<std::string> p;
      size_t q = 0, r;
      while ((r = v.find(',', q)) != std::string::npos) { p.push_back(v.substr(q, r - q)); q = r + 1; }
      skirmishOn = true;
      if (p.size() > 0) sk.players = std::stoi(p[0]);
      if (p.size() > 1) sk.size = p[1];
      if (p.size() > 2) sk.level = p[2];
      if (p.size() > 3) sk.seed = std::stod(p[3]);
    }
    else if (a == "--auto") autoOn = true;
    else if (a == "--sim") simSeconds = std::stod(next());
    else if (a == "--dump") dumpFile = next();
    else if (a == "--select") selectKey = next();
    else if (a == "--menu") menuOn = true;
    else if (a == "--freeze") freezeOn = true;
    else if (a == "--speed") speed = std::stoi(next());
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--song") song = next();
    else if (a == "--jingle") jingle = next();
    else if (a == "--say") sayText = next();
    else if (a == "--hold-keys") holdKeys = std::stod(next());
    else if (a == "--sfx") {
      std::string v = next() + ",";
      size_t p = 0, q;
      while ((q = v.find(',', p)) != std::string::npos) { std::string e = v.substr(p, q - p); size_t at = e.find('@'); if (at != std::string::npos) sfxAt.push_back({e.substr(0, at), std::stof(e.substr(at + 1))}); p = q + 1; }
    }
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--release") { std::string v = next(); clicks.push_back({0, 0, std::stof(v.substr(v.find('@') + 1)), 3}); }
    else if (a == "--click" || a == "--move" || a == "--hold" || a == "--rclick") {
      std::string v = next(); size_t cm = v.find(','), at = v.find('@');
      clicks.push_back({std::stof(v.substr(0, cm)), std::stof(v.substr(cm + 1)), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1)),
                        a == "--click" ? 0 : a == "--move" ? 1 : a == "--hold" ? 2 : 4});
    }
    else if (a == "--series") { seriesEvery = std::stod(next()); seriesPrefix = next(); }
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
    else if (a == "--seed") U::seedRandom((uint32_t)std::stoul(next()));
    else if (a == "--gendump") {
      // the generated maps of seeds 1-300 in three sizes (compared with the browser version's generator)
      FILE* f = std::fopen(next().c_str(), "w");
      for (int seed = 1; seed <= 300; seed++)
        for (auto [n, p] : {std::pair<int, int>{16, 2}, {24, 3}, {32, 4}}) {
          SL::GenOpt g; g.seed = seed; g.n = n; g.players = p; g.bank = {10}; g.bankArr = g.bankSet = true;
          auto d = SL::generate(g);
          std::fprintf(f, "%d %d", seed, n);
          const char* sep = " ";
          for (auto& sd : d->systems) { std::fprintf(f, "%s%s:%g,%g,%s,%g,%d", sep, sd.n.c_str(), sd.x, sd.y, sd.t.c_str(), sd.tr, sd.st ? 1 : 0); }
          std::fprintf(f, " |");
          for (auto& [a2, b2] : d->lanes) std::fprintf(f, " %s-%s", a2.c_str(), b2.c_str());
          std::fprintf(f, "\n");
        }
      std::fclose(f);
      return 0;
    }
  }
  if (mission) SL::Test::startMission(mission - 1);
  else if (skirmishOn) SL::Test::startSkirmish(sk);
  else if (briefing) { Arg a; a.idx = briefing - 1; Main::setState("briefing", a); }
  else if (!start.empty()) {
    if (start == "results") { SL::Test::startMission(0); SL::Test::autoBlue(); SL::Test::simulate(300); }
    Arg a; a.back = "title";
    if (start == "results") a.mission = SL::MISSIONS[0];
    Main::setState(start, a);
  } else Main::setState("title");
  if (mission || skirmishOn) {
    if (autoOn) SL::Test::autoBlue();
    if (speed >= 0) SL::Test::setSpeed(speed);
    if (simSeconds > 0) SL::Test::simulate(simSeconds);
    if (!dumpFile.empty()) SL::Test::dump(dumpFile);
    if (!selectKey.empty()) SL::Test::select(selectKey);
    if (menuOn) SL::Test::openMenu();
    if (freezeOn) SL::Test::freeze();
  }
  if (!song.empty()) A::playSong(song);
  if (!jingle.empty()) A::jingle(jingle);
  if (!sayText.empty()) { A::SayOpt so; so.force = true; A::say(sayText, so); }
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0, maxUpdate = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); if (k.rfind("Arrow", 0) == 0) I::lastDevice = "keyboard"; }
      if (std::fabs(i * STEP - at - holdKeys) < STEP / 2) I::keys.erase(k);
    }
    for (auto& c : clicks)
      if (std::fabs(i * STEP - c.at) < STEP / 2) {
        if (c.kind == 3) { I::mouse.down = false; I::mouse.released = true; continue; }
        I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse";
        if (c.kind == 4) { I::mouse.rclicked = true; continue; }
        if (c.kind == 0 || c.kind == 2) { I::mouse.clicked = true; I::mouse.down = true; }
        if (c.kind == 0) I::mouse.released = false;
      }
    // a click lets go one step later
    for (auto& c : clicks) if (c.kind == 0 && std::fabs(i * STEP - c.at - STEP) < STEP / 2) { I::mouse.down = false; I::mouse.released = true; }
    for (auto& [nm, at] : sfxAt) if (std::fabs(i * STEP - at) < STEP / 2) A::sfx(nm);
    auto t0 = std::chrono::steady_clock::now();
    frameInput((float)STEP);
    steps(STEP);
    A::pump((float)STEP);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", i * STEP, lastState.c_str(), Main::state.c_str(), SL::Test::info().c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    bool seriesShot = seriesEvery > 0 && i > 0 && i % (int)std::lround(seriesEvery / STEP) == 0;
    if (i % every == 0 || i == n - 1 || seriesShot) { renderFrame(); frames++; }
    if (seriesShot) { char fn[512]; std::snprintf(fn, sizeof fn, "%s%04d.png", seriesPrefix.c_str(), (int)std::lround(i * STEP * 10)); frame.write_to_file(fn); }
    auto t2 = std::chrono::steady_clock::now();
    I::endFrame();
    double um = std::chrono::duration<double, std::milli>(t1 - t0).count();
    updateMs += um;
    maxUpdate = std::max(maxUpdate, um);
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame (%dx%d), longest update %.1f ms\n", Main::state.c_str(), SL::Test::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames), frameW, frameH, maxUpdate);
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Starlane Command", "1.0", "io.github.wagiminator.StarlaneCommand");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  Main::keepAwake = Store::getBool("keepAwake", true);
  SL::UI::init();
  if (test) {
    if (SDL_getenv("SL_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init(data);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Starlane Command", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, 640, 360);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  {
    int ow = 1280, oh = 720;
    SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
    frameW = frameH = 0;
    setRenderScale(wantedScale(ow, oh));
  }
  {
    // window icon (the Faenza-style game icon); Blend2D keeps premultiplied pixels, SDL wants straight alpha
    BLImage icon;
    if (icon.read_from_file((data + "/icon.png").c_str()) == BL_SUCCESS) {
      icon.convert(BL_FORMAT_PRGB32);
      BLImageData d;
      icon.make_mutable(&d);
      for (int y = 0; y < d.size.h; y++) {
        uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
        for (int x = 0; x < d.size.w; x++) {
          uint32_t p = row[x], a = p >> 24;
          if (a && a < 255) row[x] = (a << 24) | (std::min(255u, ((p >> 16) & 255) * 255 / a) << 16) | (std::min(255u, ((p >> 8) & 255) * 255 / a) << 8) | std::min(255u, (p & 255) * 255 / a);
        }
      }
      SDL_Surface* ic = SDL_CreateSurfaceFrom(d.size.w, d.size.h, SDL_PIXELFORMAT_ARGB8888, d.pixel_data, (int)d.stride);
      if (ic) { SDL_SetWindowIcon(window, ic); SDL_DestroySurface(ic); }
    }
  }
  SDL_StartTextInput(window);
  // like the other native builds: no start picture, straight into the main menu with its music
  Main::setState("title");

  Uint64 last = SDL_GetPerformanceCounter();
  const double freq = (double)SDL_GetPerformanceFrequency();
  // frame limiter for when vsync does not hold the loop back
  bool limiter = false;
  { int v = 0; SDL_GetRenderVSync(renderer, &v); limiter = v == 0; }
  auto period = [&] {
    const SDL_DisplayMode* dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float hz = dm && dm->refresh_rate > 20 ? dm->refresh_rate : 60;
    float cap = (float)Store::getNum("maxFps", 0);
    if (cap >= 30 && cap < hz) { hz = cap; limiter = true; }
    return 1.0 / std::min(hz, 60.f);  // the game moves in steps of 1/60 s, more pictures would only repeat
  };
  bool screenAwake = false;
  SDL_EnableScreenSaver();
  double framePeriod = period(), loopAcc = 0, renderAcc = 0;
  int renderN = 0;
  int loopN = 0;
  Uint64 frameStart = SDL_GetPerformanceCounter();
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      // pause when the window loses the focus
      if ((e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) && Main::state == "play") {
        SL::UI::pausePlay();
      }
      // the graphics card was reset: its memory is gone, so make the texture again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { frameW = frameH = 0; setRenderScale(renderScale); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    frameInput((float)dt);
    bool fresh = steps(dt);
    // keep the screen awake (gamepad input does not reset the screen saver), except in the pause, if the option is on
    bool awake = Main::keepAwake && !SL::UI::paused();
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    bool draw = !minimized && fresh;
    if (draw) {
      Uint64 r0 = SDL_GetPerformanceCounter();
      renderFrame();
      renderAcc += (SDL_GetPerformanceCounter() - r0) / freq;
      renderN++;
      present();
    }
    I::endFrame();
    loopAcc += dt;
    if (draw || minimized) loopN++;
    if (loopN == 120) {
      framePeriod = period();
      // automatic resolution: when drawing takes most of the frame, go down a quarter step (not below 1280x720)
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (Store::getNum("renderScale", 0) < 1 && avgRender > std::max(framePeriod, STEP) * 0.7 && renderScale > 1.01) {
        autoCap = std::max(1.0, std::ceil(renderScale * 4 - 1.01) / 4);
        if (SDL_getenv("SL_FPS")) SDL_Log("drawing takes %.1f ms: resolution down to %.2f", avgRender * 1000, autoCap);
      }
      if (SDL_getenv("SL_FPS")) SDL_Log("render %.2f ms at %dx%d", avgRender * 1000, frameW, frameH);
      renderAcc = 0; renderN = 0;
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      if (SDL_getenv("SL_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
      loopAcc = 0; loopN = 0;
    }
    if (!draw && !minimized) {
      // nothing new to show: wait for the next step
      double wait = STEP - acc;
      if (wait > 0) SDL_DelayNS((Uint64)(wait * 1e9));
    } else if (limiter || minimized) {
      double target = minimized ? 0.05 : framePeriod;
      double spent = (SDL_GetPerformanceCounter() - frameStart) / freq;
      if (target - spent > 0.0005) SDL_DelayPrecise((Uint64)((target - spent) * 1e9));
    }
    frameStart = SDL_GetPerformanceCounter();
  }
  A::shutdown();
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
