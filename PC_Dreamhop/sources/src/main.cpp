// DREAMHOP (native): window, main loop, scaling, fullscreen and the state machine (counterpart of main.js).
// The game is drawn on the CPU with Blend2D in logical pixels (1280x720) at the resolution of the screen; the graphics card
// draws the large pictures behind it (skies, hills, story) and brings everything to the screen.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include "assets.h"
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
  std::string s = std::to_string((long long)std::floor(std::fabs(n))), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return n < 0 ? "-" + o : o;
}

namespace I = Input;
using namespace DH;
static constexpr double W = U::W, H = U::H;

static std::map<std::string, std::unique_ptr<Screen>>& stateMap() { static std::map<std::string, std::unique_ptr<Screen>> m; return m; }
void registerState(const std::string& name, Screen* s) { stateMap()[name].reset(s); }

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* frameTex = nullptr;
static bool running = true;
static Screen* cur = nullptr;
static SDL_FRect dst{0, 0, U::W, U::H};
static double clockStart = 0, testClock = -1;
static BLImage frame;
static Canvas canvas;
static double scale_ = 1, autoCap = 2;
static int frameW = 0, frameH = 0;

namespace Main {
std::string state = "boot";
double alpha = 1;
bool scanlines = false;
void setState(const std::string& name, const Arg& arg) {
  auto& m = stateMap();
  auto it = m.find(name);
  if (it == m.end()) return;
  state = name;
  cur = it->second.get();
  const Arg a = arg;  // (may belong to the state that is left)
  cur->enter(a);
}
Screen* get(const std::string& name) { auto it = stateMap().find(name); return it == stateMap().end() ? nullptr : it->second.get(); }
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() {
  if (!window) return;
  bool fs = !isFullscreen();
  SDL_SetWindowFullscreen(window, fs);
  Store::setBool("fullscreen", fs);
}
double renderScale() { return scale_; }
void quit() { running = false; }
void setCursor(bool visible) { if (!window || visible == SDL_CursorVisible()) return; if (visible) SDL_ShowCursor(); else SDL_HideCursor(); }
double clock() { return testClock >= 0 ? testClock : SDL_GetTicksNS() / 1e9 - clockStart; }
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
  lx = (px - dst.x) * U::W / dst.w;
  ly = (py - dst.y) * U::H / dst.h;
}

/* ---------- drawing a frame ----------
   The game is drawn in logical pixels (1280x720, as in the browser) into a picture at the resolution of the screen or
   window, at most 2560x1440 (the browser version's limit). If frames take too long, the resolution goes down in steps.
   settings.txt: renderScale=0 (automatic) or a fixed 1 to 2. */
static void setRenderScale(double k) {
  int pw = (int)std::lround(W * k), ph = (int)std::lround(H * k);
  if (pw == frameW && ph == frameH) return;
  frameW = pw; frameH = ph;
  scale_ = (double)pw / W;
  frame.create(pw, ph, BL_FORMAT_PRGB32);
  if (renderer) {
    if (frameTex) SDL_DestroyTexture(frameTex);
    frameTex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, pw, ph);
    SDL_SetTextureBlendMode(frameTex, Back::gpu ? SDL_BLENDMODE_BLEND_PREMULTIPLIED : SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(frameTex, SDL_SCALEMODE_LINEAR);
  }
}
// the resolution for an output of ow x oh pixels
static double wantedScale(int ow, int oh) {
  double fixed = Store::getNum("renderScale", 0);
  if (fixed >= 1) return std::min(2.0, fixed);
  return std::max(1.0, std::min(autoCap, std::min(ow / W, oh / H)));
}
// scanlines like on a CRT: every line of the television is three logical pixels high
static void drawScanlines() {
  const int p = std::max(2, (int)std::lround(3 * scale_)), d = std::max(1, (int)std::lround(p * 0.4));
  canvas.save();
  canvas.c.reset_transform();
  for (int y = p - d; y < frameH; y += p) canvas.c.fill_rect(BLRect(0, y, frameW, d), BLRgba32(20, 0, 40, 51));
  canvas.restore();
}
static void renderFrame() {
  static const int threads = SDL_getenv("DH_THREADS") ? std::atoi(SDL_getenv("DH_THREADS")) : 2;
  canvas.begin(frame, scale_, threads);
  Back::begin(&canvas);
  canvas.smoothing(true);
  canvas.lineJoin(BL_STROKE_JOIN_MITER_CLIP);
  canvas.lineCap(BL_STROKE_CAP_BUTT);
  canvas.c.set_stroke_miter_limit(10);
  // with the large pictures on the graphics card the picture starts transparent: they show through
  if (Back::gpu) canvas.c.clear_all(); else canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) { canvas.save(); canvas.clipRect(0, 0, W, H); cur->draw(canvas); UI::irisDraw(canvas); canvas.restore(); }
  if (Main::scanlines) drawScanlines();
  canvas.end();
}
static void present() {
  BLImageData d;
  frame.get_data(&d);
  SDL_UpdateTexture(frameTex, nullptr, d.pixel_data, (int)d.stride);
  int ow, oh;
  SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
  float s = std::min((float)ow / U::W, (float)oh / U::H);
  float vw = std::round(U::W * s), vh = std::round(U::H * s);
  dst = {std::round((ow - vw) / 2), std::round((oh - vh) / 2), vw, vh};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  if (Back::gpu) Back::present(renderer, dst);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  // development aid: DH_GRAB=file.bmp saves what the window shows after DH_GRAB_FRAME frames (default 90) and ends
  if (const char* g = SDL_getenv("DH_GRAB")) {
    static int n = 0;
    const char* fr = SDL_getenv("DH_GRAB_FRAME");
    if (++n == (fr ? std::atoi(fr) : 90)) { SDL_Surface* sf = SDL_RenderReadPixels(renderer, nullptr); if (sf) { SDL_SaveBMP(sf, g); SDL_DestroySurface(sf); } running = false; }
  }
  SDL_RenderPresent(renderer);
  // the next frame at the resolution of the output
  setRenderScale(wantedScale(ow, oh));
}

static void globalKeys() {
  UI::secretInput();
  if (I::pressed.count("F11")) Main::toggleFullscreen();
  if (Main::state == "nameentry") return;
  if (I::pressed.count("KeyF")) Main::toggleFullscreen();
  if (I::pressed.count("KeyM")) A::toggleMute();
}

/* ---------- one display frame: input once, then the simulation in steps of 1/60 s (as main.js) ---------- */
static const double STEP = 1.0 / 60;
static double acc = 0;
// the times that arrive waver a little although the screen shows its pictures evenly: small deviations are spread over many pictures
static double even(double dt) {
  static double per = 1.0 / 60, drift = 0;
  if (dt < 0.003 || std::fabs(dt - per) > per * 0.35) { if (dt > 0.003 && dt < 0.03) per += (dt - per) * 0.1; drift = 0; return dt; }
  per += (dt - per) * 0.02; drift += dt - per;
  const double c = drift * 0.05;
  drift -= c;
  return per + c;
}
static void frameInput(double dt) {
  As::pump();
  I::poll((float)dt);
  globalKeys();
  if (cur) cur->input(dt);
}
static void steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP - 1e-9 && n < 6) { if (cur) cur->update(STEP); UI::irisUpdate(STEP); acc -= STEP; n++; }
  if (n == 6 || acc < 0) acc = 0;
  Main::alpha = std::min(1.0, acc / STEP);
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/dreamhop/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/fonts/LilitaOne.ttf")) return b + "data";
  if (exists(b + "../share/dreamhop/data/fonts/LilitaOne.ttf")) return b + "../share/dreamhop/data";
  return b + "data";
}
// settings, progress and scores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "Dreamhop-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "dreamhop");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
// --state S (title, options, controls, story, storyend, map, card, gameover, ending, highscores, nameentry), --level W-L (e.g. 2-3),
// --at X,Y[,fly|cart] (start there, in tiles), --boss (start in front of the arena), --power N, --cheat, --bot SEED (random player), --hold KEY@FROM-TO, --press KEY@seconds,
// --click X,Y@seconds, --move X,Y@seconds, --set KEY=VALUE (a setting), --seconds N, --every N, --shot file.png, --series SECONDS PREFIX,
// --scale K, --prof, --noback (without the large pictures, which the graphics card draws in the game), --seed N, --song NAME, --sfx NAME@sec,..., --say NAME@sec (sound goes to the WAV file named by DH_AUDIO_WAV)
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start, song, seriesPrefix;
  std::vector<std::pair<std::string, double>> sfxAt;
  double seconds = 2, seriesEvery = 0;
  int every = 1, frames = 0, level = -1, power = -1;
  uint32_t botSeed = 0;
  bool boss = false, hasAt = false;
  Check at{0, 0};
  struct Hold { std::string k; double a, b; };
  std::vector<Hold> holds;
  struct Click { float x, y; double at; bool click; };
  std::vector<Click> clicks;
  setRenderScale(1);
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    auto split = [](const std::string& v, char c) { size_t p = v.find(c); return std::pair<std::string, std::string>(v.substr(0, p), p == std::string::npos ? "" : v.substr(p + 1)); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--level") { std::string v = next(); level = (v[0] - '1') * 3 + (v[2] - '1'); }
    else if (a == "--at") { std::string v = next(); auto [x, r] = split(v, ','); auto [y, m] = split(r, ','); at.x = std::stod(x) * TS + 32; at.y = std::stod(y) * TS; at.mode = m; hasAt = true; }
    else if (a == "--boss") boss = true;
    else if (a == "--power") power = std::stoi(next());
    else if (a == "--cheat") G::cheat = true;
    else if (a == "--bot") botSeed = (uint32_t)std::stoul(next());
    else if (a == "--hold") { auto [k, r] = split(next(), '@'); auto [x, y] = split(r, '-'); holds.push_back({k, std::stod(x), std::stod(y)}); }
    else if (a == "--press") { auto [k, r] = split(next(), '@'); double t = std::stod(r); holds.push_back({k, t, t + 0.05}); }
    else if (a == "--click" || a == "--move") { auto [p, t] = split(next(), '@'); auto [x, y] = split(p, ','); clicks.push_back({std::stof(x), std::stof(y), std::stod(t), a == "--click"}); }
    else if (a == "--set") { auto [k, v] = split(next(), '='); Store::set(k, v); }
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--series") { seriesEvery = std::stod(next()); seriesPrefix = next(); }
    else if (a == "--prof") Prof::on = true;
    else if (a == "--noback") Back::gpu = true;
    else if (a == "--seed") U::seedRandom((uint32_t)std::stoul(next()));
    else if (a == "--song") song = next();
    else if (a == "--say") { auto [n, t] = split(next(), '@'); sfxAt.push_back({"say:" + n, std::stod(t)}); }
    else if (a == "--sfx") { std::string v = next() + ","; size_t p = 0, q; while ((q = v.find(',', p)) != std::string::npos) { auto [n, t] = split(v.substr(p, q - p), '@'); sfxAt.push_back({n, std::stod(t)}); p = q + 1; } }
  }
  Main::scanlines = Store::getBool("scanlines", false);
  testClock = 0;
  As::load("title"); As::load("logo"); As::group(0); As::load("map"); As::load("over"); As::waitAll();
  G::newGame(std::max(0, level));
  if (power >= 0) G::run.power = power;
  if (level >= 0) {
    G::need(level); As::waitAll();
    Arg a;
    if (boss) { auto lb = Levels::build(level); for (Ent& e : lb->ents) if (e.k == K_arena) { at.x = e.x0a - 64; at.y = e.fy; hasAt = true; } }
    if (hasAt) a.at = std::make_shared<Check>(at);
    Main::setState("play", a);
  } else {
    Arg a;
    if (start == "storyend") { start = "story"; a.from = "end"; } else if (start == "story") a.from = "in";
    if (start == "ending") { for (int g = 0; g < 6; g++) As::group(g); }
    if (start == "nameentry") { G::run.cheated = false; G::run.score = 123456; }
    a.next = [] { Main::setState("title"); };
    Main::setState(start.empty() ? "title" : start, a);
    As::waitAll();
  }
  if (!song.empty()) A::playSong(song);
  if (botSeed) {
    auto rn = std::make_shared<U::Rng>(botSeed);
    auto st = std::make_shared<std::vector<int>>(std::vector<int>{0, 1, 0, 0});
    G::bot = [rn, st](DH::State& s, Inp& in) {
      auto& r = *rn; auto& v = *st;
      if (r() < 0.02) v[1] = r() < 0.8 ? 1 : r() < 0.5 ? -1 : 0;
      if (s.boss && r() < 0.1) v[1] = (undef(s.boss->hx) ? s.boss->x : s.boss->hx) > s.p.x ? 1 : -1;
      in.l = v[1] < 0; in.r = v[1] > 0;
      const bool j = in.jump, d0 = in.d;
      if (v[0] > 0) v[0]--; else if (r() < 0.08) v[0] = (int)(r() * 26) + 2;
      in.jump = v[0] > 0; in.jumpHit = in.jump && !j;
      if (v[2] > 0) v[2]--; else if (r() < 0.008) v[2] = (int)(r() * 40) + 1;
      in.d = v[2] > 0; in.dHit = in.d && !d0;
      if (v[3] > 0) v[3]--; else if (r() < 0.01) v[3] = (int)(r() * 60) + 1;
      in.u = v[3] > 0; in.fire = r() < 0.1;
    };
  }
  const int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0, maxUpdate = 0, maxRender = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    const double now = i * STEP;
    testClock = now;
    As::waitAll();
    for (auto& h : holds) {
      if (std::fabs(now - h.a) < STEP / 2) { I::pressed.insert(h.k); I::rep.insert(h.k); I::keys.insert(h.k); if (h.k.size() == 4 && h.k.rfind("Key", 0) == 0) I::typed.push_back(h.k.substr(3)); }
      if (std::fabs(now - h.b) < STEP / 2) I::keys.erase(h.k);
    }
    for (auto& c : clicks) if (std::fabs(now - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; if (c.click) I::mouse.clicked = true; }
    for (auto& [nm, t] : sfxAt) if (std::fabs(now - t) < STEP / 2) { if (nm.rfind("say:", 0) == 0) A::speak(nm.substr(4)); else A::sfx(nm); }
    auto t0 = std::chrono::steady_clock::now();
    frameInput(STEP);
    steps(STEP);
    Main::alpha = 1;
    A::pump(STEP, i == n - 1);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", now, lastState.c_str(), Main::state.c_str(), UI::info().c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    const bool shot = seriesEvery > 0 && i > 0 && i % (int)std::lround(seriesEvery / STEP) == 0;
    if (i % every == 0 || i == n - 1 || shot) { renderFrame(); frames++; }
    auto t2 = std::chrono::steady_clock::now();
    if (shot) { char fn[512]; std::snprintf(fn, sizeof fn, "%s%04d.png", seriesPrefix.c_str(), (int)std::lround(now * 10)); frame.write_to_file(fn); }
    I::endFrame();
    const double um = std::chrono::duration<double, std::milli>(t1 - t0).count(), rm = std::chrono::duration<double, std::milli>(t2 - t1).count();
    updateMs += um; renderMs += rm;
    if (i > 10) { maxUpdate = std::max(maxUpdate, um); maxRender = std::max(maxRender, rm); }
  }
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame (%dx%d), longest update %.1f, render %.1f ms\n", Main::state.c_str(), UI::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames), frameW, frameH, maxUpdate, maxRender);
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-16s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Dreamhop", "1.0", "io.github.wagiminator.Dreamhop");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  if (!test) Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  Main::scanlines = Store::getBool("scanlines", false);
  As::init(data);
  UI::init();
  if (test) {
    if (SDL_getenv("DH_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    As::shutdown();
    SDL_Quit();
    return r;
  }

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Dreamhop", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, 640, 360);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  Back::init(renderer);
  {
    int ow = 1280, oh = 720;
    SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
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
  // like the other native builds: no picture to click away, straight into the main menu with its music
  Main::setState("boot");
  A::init(data);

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
    return 1.0 / std::min(hz, 240.f);
  };
  bool screenAwake = false;
  SDL_EnableScreenSaver();
  double framePeriod = period(), loopAcc = 0, renderAcc = 0;
  int renderN = 0, loopN = 0;
  Uint64 frameStart = SDL_GetPerformanceCounter();
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      // pause when the window loses the focus
      if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) UI::pausePlay();
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET || e.type == SDL_EVENT_RENDER_TARGETS_RESET) G::lostGraphics();
      // the graphics card was reset: its memory is gone, so make the texture again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { frameW = frameH = 0; setRenderScale(scale_); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    dt = even(std::max(0.0, std::min(0.25, dt)));
    frameInput(dt);
    steps(dt);
    // keep the screen awake (gamepad input does not reset the screen saver), except in the pause
    bool awake = !UI::paused();
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    if (!minimized) {
      Uint64 r0 = SDL_GetPerformanceCounter();
      renderFrame();
      renderAcc += (SDL_GetPerformanceCounter() - r0) / freq;
      renderN++;
      present();
    }
    I::endFrame();
    loopAcc += dt; loopN++;
    if (loopN == 120) {
      framePeriod = period();
      // automatic resolution: when drawing takes most of the frame, go down a quarter step (not below 1280x720)
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (Store::getNum("renderScale", 0) < 1 && avgRender > std::max(framePeriod, 1 / 75.0) * 0.7 && scale_ > 1.01) autoCap = std::max(1.0, std::ceil(scale_ * 4 - 1.01) / 4);
      renderAcc = 0; renderN = 0;
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      if (SDL_getenv("DH_FPS")) SDL_Log("fps %.1f, drawing %.1f ms at %dx%d, renderer %s%s", loopN / loopAcc, avgRender * 1000, frameW, frameH, SDL_GetRendererName(renderer), limiter ? ", limiter" : "");
      loopAcc = 0; loopN = 0;
    }
    if (limiter || minimized) {
      double target = minimized ? 0.05 : framePeriod;
      double spent = (SDL_GetPerformanceCounter() - frameStart) / freq;
      if (target - spent > 0.0005) SDL_DelayPrecise((Uint64)((target - spent) * 1e9));
    }
    frameStart = SDL_GetPerformanceCounter();
  }
  A::shutdown();
  As::shutdown();
  Back::shutdown();
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
