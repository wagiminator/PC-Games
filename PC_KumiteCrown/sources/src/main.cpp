// KUMITE CROWN (native): window, main loop, pixel scaling, fullscreen, scanlines (counterpart of main.js).
// The whole game is drawn on the CPU with Blend2D into a 640x360 picture, as in the original; the graphics card scales it
// to the window with hard pixels (whole-number scales when that still fills most of the screen) and lays the scanlines over it.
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

namespace I = Input;
namespace A = Audio;
using KC::H;
using KC::W;

std::map<std::string, std::unique_ptr<State>>& stateMap() { static std::map<std::string, std::unique_ptr<State>> m; return m; }

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* frameTex = nullptr;
static bool running = true;
static State* cur = nullptr;
static SDL_FRect dst{0, 0, W, H};
static float viewScale = 1;

namespace Main {
std::string state = "title";
void setState(const std::string& name) {
  auto& m = stateMap();
  auto it = m.find(name);
  if (it == m.end()) return;
  state = name;
  cur = it->second.get();
  cur->enter();
}
State* current() { return cur; }
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() {
  if (!window) return;
  bool fs = !isFullscreen();
  SDL_SetWindowFullscreen(window, fs);
  Store::setBool("fullscreen", fs);
}
void quit() { running = false; }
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

/* ---------- drawing a frame ---------- */
static BLImage frame;
static Canvas canvas;
static void renderFrame() {
  canvas.begin(frame, 1.0, 0);
  canvas.smoothing(false);  // pixel art: no smoothing, as imageSmoothingEnabled = false in the browser
  canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) cur->draw(canvas);
  canvas.end();
}

/* ---------- scanlines: a dark line (a third of the row, 22 %) at the bottom of every pixel row of the 640 x 360 picture ---------- */
static std::vector<SDL_FRect> scanRects;
static float scanKey = -1;
static void drawScanlines() {
  if (viewScale < 2) return;
  int p = std::max(2, (int)std::lround(viewScale));
  if (scanKey != dst.y * 7919 + dst.h + p) {
    scanKey = dst.y * 7919 + dst.h + p;
    scanRects.clear();
    int d = std::max(1, p / 3);
    for (int y = 0; y < (int)dst.h; y += p) scanRects.push_back({dst.x, dst.y + y + p - d, dst.w, (float)std::min(d, (int)dst.h - y - p + d)});
  }
  SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 56);  // rgba(0,0,0,0.22)
  SDL_RenderFillRects(renderer, scanRects.data(), (int)scanRects.size());
}

static void present() {
  BLImageData d;
  frame.get_data(&d);
  SDL_UpdateTexture(frameTex, nullptr, d.pixel_data, (int)d.stride);
  int ow, oh;
  SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
  // keep 16:9; use whole-number scales when that still fills most of the window
  float s = std::min((float)ow / W, (float)oh / H);
  if (s >= 2 && std::floor(s) / s > 0.9f) s = std::floor(s);
  viewScale = s;
  float vw = std::round(W * s), vh = std::round(H * s);
  dst = {std::round((ow - vw) / 2), std::round((oh - vh) / 2), vw, vh};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  if (KC::Settings.scanlines) drawScanlines();
  SDL_RenderPresent(renderer);
}

/* ---------- one simulation step (60 per second, as in the browser version) ---------- */
static const double STEP = 1.0 / 60;
static void step() {
  I::poll();
  if (I::key("KeyF") || I::key("F11")) Main::toggleFullscreen();
  if (I::key("KeyM")) A::toggleMute();
  if (cur) cur->update((float)STEP);
  I::endFrame();
  Main::runTimers((float)STEP);
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/kumitecrown/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/gen/data.txt")) return b + "data";
  if (exists(b + "../share/kumitecrown/data/gen/data.txt")) return b + "../share/kumitecrown/data";
  return b + "data";
}
// settings and highscores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "KumiteCrown-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "kumitecrown");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
namespace KC {
void testArcade(const std::string& id);
void testMatch(const std::string& a, const std::string& b, int stage, bool shadow);
Fight* currentFight();
}
// --state S (title, select, options, help, ladder, vs, fight, continue, ending), --p1 ID --p2 ID --stage N --shadow (the match),
// --arcade ID (a whole arcade run), --auto (the CPU plays player 1), --seconds N, --every N, --shot file.png
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start = "title", p1 = "tora", p2 = "valka", arcade;
  double seconds = 2;
  int stage = 1, every = 1, frames = 0;
  bool shadow = false;
  float hp2 = -1;
  std::vector<std::pair<std::string, float>> presses;  // --press KEY@seconds: a key press at that time
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--p1") p1 = next();
    else if (a == "--p2") p2 = next();
    else if (a == "--stage") stage = std::stoi(next());
    else if (a == "--shadow") shadow = true;
    else if (a == "--arcade") arcade = next();
    else if (a == "--auto") UI::autoPlay = true;
    else if (a == "--cmd") UI::testCmd = next();
    else if (a == "--hp2") hp2 = std::stof(next());
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
  }
  if (!arcade.empty()) KC::testArcade(arcade);
  else {
    KC::testMatch(p1, p2, stage, shadow);
    Main::setState(start);
  }
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    // a pressed key is held for three steps
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressedKeys.insert(k); I::keys.insert(k); }
      if (std::fabs(i * STEP - at - 3 * STEP) < STEP / 2) I::keys.erase(k);
    }
    if (hp2 >= 0 && KC::currentFight() && KC::currentFight()->phase == "fight") { KC::currentFight()->f[1]->hp = hp2; hp2 = -1; }
    auto t0 = std::chrono::steady_clock::now();
    step();
    A::pump((float)STEP);
    if (Main::state != lastState) {
      KC::Fight* F = KC::currentFight();
      std::printf("  %.1f s: %s -> %s", i * STEP, lastState.c_str(), Main::state.c_str());
      if (F && lastState == "fight") std::printf(" (%s %d : %d %s, score %lld)", F->f[0]->id.c_str(), F->f[0]->wins, F->f[1]->wins, F->f[1]->id.c_str(), F->score[0]);
      std::printf("\n");
      lastState = Main::state;
    }
    auto t1 = std::chrono::steady_clock::now();
    if (i % every == 0 || i == n - 1) { renderFrame(); frames++; }
    auto t2 = std::chrono::steady_clock::now();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  KC::Fight* F = KC::currentFight();
  std::printf("state %s", Main::state.c_str());
  if (F) std::printf(", fight %s vs %s, phase %s, round %d, wins %d:%d, hp %.0f:%.0f, time %d", F->f[0]->id.c_str(), F->f[1]->id.c_str(), F->phase.c_str(), F->round,
                     F->f[0]->wins, F->f[1]->wins, F->f[0]->hp, F->f[1]->hp, F->time);
  std::printf(", %d frames, update %.3f ms, render %.3f ms per frame\n", frames, updateMs / std::max(1, n), renderMs / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Kumite Crown", "1.0", "io.github.wagiminator.KumiteCrown");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  Store::init(prefDir());
  KC::Settings.load();
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  if (!KC::Assets::init(data)) std::fprintf(stderr, "game data missing in %s\n", data.c_str());
  frame.create(W, H, BL_FORMAT_PRGB32);
  UI::init();
  if (test) {
    if (SDL_getenv("KC_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init(data);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Kumite Crown", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, W, H);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  auto makeTexture = [] {
    if (frameTex) SDL_DestroyTexture(frameTex);
    frameTex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    SDL_SetTextureBlendMode(frameTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(frameTex, SDL_SCALEMODE_NEAREST);  // hard pixels
  };
  makeTexture();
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
  // like the other native builds: no start picture, straight into the main menu with its music
  Main::setState("title");

  Uint64 last = SDL_GetPerformanceCounter();
  const double freq = (double)SDL_GetPerformanceFrequency();
  double acc = 0;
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
  double framePeriod = period(), loopAcc = 0;
  int loopN = 0;
  Uint64 frameStart = SDL_GetPerformanceCounter();
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) UI::pauseFight();
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) makeTexture();  // the graphics card was reset and its memory is gone
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    acc += dt;
    int n = 0;
    while (acc >= STEP && n < 5) { step(); acc -= STEP; n++; }
    if (n == 5) acc = 0;
    // keep the screen awake everywhere except in the pause (gamepad input does not reset the screen saver)
    bool awake = !UI::fightPaused();
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    bool draw = !minimized && n > 0;  // only a new step gives something new to draw
    if (draw) { renderFrame(); present(); }
    loopAcc += dt;
    if (draw || minimized) loopN++;
    if (loopN == 120) {
      framePeriod = period();
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      if (SDL_getenv("KC_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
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
