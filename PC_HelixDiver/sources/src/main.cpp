// HELIX DIVER (native): window, main loop, scaling, fullscreen, scanlines (counterpart of main.js).
// The game is drawn on the CPU with Blend2D into a 1280x720 picture; the graphics card only scales it to the
// window and lays the scanlines over it. That keeps memory and CPU use low on any machine.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include "audio.h"
#include "input.h"
#include "states.h"
#include "store.h"
#include "world.h"
#include "prof.h"
bool Prof::on = false;
std::map<std::string, double> Prof::ms;

namespace I = Input;
namespace A = Audio;
static const int W = 1280, H = 720;

std::map<std::string, std::unique_ptr<State>>& stateMap() { static std::map<std::string, std::unique_ptr<State>> m; return m; }
void pausePlay();
bool playPaused();

static SDL_Window* window = nullptr;
static SDL_Renderer* renderer = nullptr;
static SDL_Texture* frameTex = nullptr;
static bool running = true;
static State* cur = nullptr;
static SDL_FRect dst{0, 0, W, H};

namespace Main {
bool shakeOn = true, scanlines = false;
std::string state = "boot";
double drawTime = 1 / 60.0;
void setState(const std::string& name, const StateArg& arg) {
  std::string n = name;
  auto& m = stateMap();
  auto it = m.find(n);
  if (it == m.end()) return;
  state = n;
  cur = it->second.get();
  cur->enter(arg);
}
State* current() { return cur; }
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() {
  if (!window) return;
  bool fs = !isFullscreen();
  SDL_SetWindowFullscreen(window, fs);
  Store::setBool("fullscreen", fs);
}
static bool cursorOn = true;
void setCursor(bool visible) {
  if (visible == cursorOn || !window) return;
  cursorOn = visible;
  if (visible) SDL_ShowCursor(); else SDL_HideCursor();
}
void quit() { running = false; }
}  // namespace Main

// window pixels -> logical coordinates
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

/* ---------- secret ---------- */
static std::string typedBuf;
static void toggleSecret() {
  G::cheat = !G::cheat;
  if (G::cheat) G::run.cheated = true;
  A::sfx(G::cheat ? "secret" : "secretOff");
}
static void checkSecret() {
  if (Main::state == "nameentry") { typedBuf.clear(); return; }
  for (auto& ch : I::typed) { for (char c : ch) typedBuf += (char)std::toupper((unsigned char)c); if (typedBuf.size() > 12) typedBuf.erase(0, typedBuf.size() - 12); }
  static const char SECRET[] = {65, 78, 84, 73, 68, 79, 84, 69, 0};
  if (typedBuf.size() >= 8 && typedBuf.compare(typedBuf.size() - 8, 8, SECRET) == 0) { typedBuf.clear(); toggleSecret(); }
  static const std::vector<std::string> PADSEQ = {"p12", "p12", "p13", "p13", "p14", "p15", "p14", "p15", "p1", "p0"};
  if (I::seq.size() >= 10 && std::equal(PADSEQ.begin(), PADSEQ.end(), I::seq.end() - 10)) { I::seq.clear(); toggleSecret(); }
}
static void globalKeys() {
  if (Main::state == "nameentry") return;
  if (I::pressed.count("KeyF") || I::pressed.count("F11")) Main::toggleFullscreen();
  if (I::pressed.count("KeyM")) A::toggleMute();
}

/* ---------- drawing a frame ---------- */
static BLImage frame;
static Canvas canvas;
static int renderThreads = 0;

/* the game is drawn in logical pixels (1280x720, as in the browser) into a picture at the resolution of the screen or
   window, at most 2560x1440 (the browser version's limit); if frames take too long, the resolution goes down in steps.
   settings.txt: renderScale=0 (automatic) or a fixed 1 to 2 */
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
  canvas.begin(frame, renderScale, renderThreads);
  canvas.c.fill_all(BLRgba32(0xFF000000));
  float sx = 0, sy = 0;
  if (Main::shakeOn && Fx::shake > 0.3f && Main::state == "play") { sx = U::rand(-Fx::shake, Fx::shake); sy = U::rand(-Fx::shake, Fx::shake); }
  canvas.save();
  if (sx != 0 || sy != 0) {
    canvas.translate(sx, sy);
    // zoom in a little while shaking so that no empty edge becomes visible
    float z = 1 + (2 * Fx::shake + 2) / H;
    canvas.translate(W / 2, H / 2); canvas.scale(z, z); canvas.translate(-W / 2, -H / 2);
  }
  if (cur) cur->draw(canvas);
  if (Fx::flash > 0.01f) { canvas.fillStyle(rgba(Fx::flashRGB, std::min(1.f, Fx::flash))); canvas.fillRect(-30, -30, W + 60, H + 60); }
  canvas.restore();
  canvas.end();
}

/* ---------- scanlines like on a CRT: a thin dark line at the bottom of every Amiga pixel row (2 logical pixels) ---------- */
static std::vector<SDL_FRect> scanRects;
static float scanKey = -1;
static void drawScanlines() {
  float scale = dst.h / H;
  int p = std::max(2, (int)std::lround(2 * scale));
  if (scanKey != dst.y * 7919 + dst.h + p) {
    scanKey = dst.y * 7919 + dst.h + p;
    scanRects.clear();
    int d = std::max(1, p / 3);
    float y0 = std::round(dst.y), hh = std::round(H * scale);
    for (int y = 0; y + p <= hh + p - 1; y += p) scanRects.push_back({std::round(dst.x), y0 + y + p - d, std::round(dst.w), (float)d});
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
  float sc = std::min((float)ow / W, (float)oh / H);
  dst = {(ow - W * sc) / 2, (oh - H * sc) / 2, W * sc, H * sc};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  if (Main::scanlines) drawScanlines();
  SDL_RenderPresent(renderer);
  // the next frame at the resolution of the output (changes take effect from the next frame)
  setRenderScale(wantedScale(ow, oh));
}

/* ---------- loop: fixed steps of one display frame (1/60 s, or 1/120, 1/144 s on faster screens) ---------- */
static const double BASE = 1.0 / 60;
static double STEP = BASE;
static std::vector<double> dts;
static void measureRate(double dt) {
  if (dt <= 0 || dt > 0.1) return;
  dts.push_back(dt);
  if (dts.size() < 120) return;
  std::sort(dts.begin(), dts.end());
  double med = dts[dts.size() / 2];
  dts.clear();
  double hz = 1 / med;
  double want = hz > 75 ? 1 / std::min(240.0, std::round(hz)) : BASE;
  if (std::fabs(want - STEP) > 1e-5) { STEP = want; U::stepK = (float)(STEP / BASE); }
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), or in share/helixdiver/data (Linux install, Flatpak)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/gen/index.txt")) return b + "data";
  if (exists(b + "../share/helixdiver/data/gen/index.txt")) return b + "../share/helixdiver/data";
  return b + "data";
}
// settings and highscores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "HelixDiver-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "helixdiver");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
static int testMode(int argc, char** argv) {
  setRenderScale(1);
  std::string out = "shot.png", start = "title";
  double seconds = 2;
  int level = 0, frames = 0;
  bool fire = false, cheat = false, maxW = false;
  std::string weapon;
  int every = 1;
  bool bossNow = false;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (a == "--shot") out = next();
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--level") level = std::stoi(next());
    else if (a == "--fire") fire = true;
    else if (a == "--cheat") cheat = true;
    else if (a == "--threads") renderThreads = std::stoi(next());
    else if (a == "--prof") Prof::on = true;
    else if (a == "--max") maxW = true;
    else if (a == "--weapon") weapon = next();
    else if (a == "--god") G::god = true;
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--boss") bossNow = true;
  }
  G::cheat = cheat;
  G::newRun();
  G::run.next = level;
  if (maxW) {
    // a well armed sub, as after a few visits to the supply capsule
    G::run.power = 4; G::setHull(3); G::run.pods = 3; G::run.homing = G::run.torpedo = G::run.shield = G::run.side = G::run.rear = true; G::run.armor = 2; G::run.engine = 3; G::run.novas = 5;
    G::run.energy = G::maxEnergy();
  }
  if (!weapon.empty()) { G::run.weapon = weapon; G::run.owned[weapon] = true; }
  StateArg arg; arg.level = level; arg.next = "title";
  Main::setState(start, arg);
  // --boss: straight to the stage's boss (for screenshots and comparisons with the browser)
  if (bossNow && start == "play") { G::boss = G::BOSSES[G::L->boss](); G::setPhase(G::BOSS); }
  if (fire) I::keys.insert("Space");
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  for (int i = 0; i < n; i++) {
    auto t0 = std::chrono::steady_clock::now();
    if (cur) cur->input((float)STEP);
    if (cur) cur->update((float)STEP);
    I::endFrame();
    if (fire) I::keys.insert("Space");
    auto t1 = std::chrono::steady_clock::now();
    // (--every n: draw only every n-th frame, and the last one, to run long tests faster)
    if (i % every == 0 || i == n - 1) { renderFrame(); frames++; }
    auto t2 = std::chrono::steady_clock::now();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  for (auto& [k, v] : Prof::ms) std::printf("  %-8s %.3f ms\n", k.c_str(), v / std::max(1, frames));
  std::printf("state %s, level %d, score %.0f, ", Main::state.c_str(), G::run.level, G::run.score);
  std::printf("%d frames, update %.3f ms, render %.3f ms per frame, enemies %zu, particles %zu, phase %d, boss %s\n", frames, updateMs / std::max(1, n), renderMs / std::max(1, frames),
              G::enemies.size(), Fx::list.size(), (int)G::phase, G::boss ? (G::boss->name + " hp " + std::to_string((int)G::boss->hp)).c_str() : "-");
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Helix Diver", "1.0", "io.github.wagiminator.HelixDiver");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  Store::init(prefDir());
  Main::shakeOn = Store::getBool("shake", true);
  Main::scanlines = Store::getBool("scanlines", false);  // off by default, can be switched on in the options
  renderThreads = (int)Store::getNum("renderThreads", 0);
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  if (!Gfx::init(data)) { std::fprintf(stderr, "graphics missing in %s\n", data.c_str()); }
  G::initWorld();
  UI::init();
  if (test) { int r = testMode(argc, argv); SDL_Quit(); return r; }
  A::init(data);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Helix Diver", W, H, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  {
    int ow = 1280, oh = 720;
    SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
    frameW = frameH = 0;
    setRenderScale(wantedScale(ow, oh));
  }
  SDL_StartTextInput(window);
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
  // frame limiter for when vsync does not hold the loop back (driver setting, some compositors):
  // the loop then waits for the display's refresh period itself instead of spinning the CPU
  bool limiter = false;
  { int v = 0; SDL_GetRenderVSync(renderer, &v); limiter = v == 0; }
  auto period = [&] {
    const SDL_DisplayMode* dm = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float hz = dm && dm->refresh_rate > 20 ? dm->refresh_rate : 60;
    // optional cap from settings.txt (maxFps=60) to save CPU on fast displays
    float cap = (float)Store::getNum("maxFps", 0);
    if (cap >= 30 && cap < hz) { hz = cap; limiter = true; }
    return 1.0 / std::min(hz, 240.f);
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
      if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) { if (Main::state == "play") pausePlay(); }
      // the graphics card was reset: its memory is gone, so make the texture again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { frameW = frameH = 0; setRenderScale(renderScale); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    I::poll((float)dt);
    checkSecret();
    globalKeys();
    if (cur) cur->input((float)dt);
    measureRate(dt);
    acc += dt;
    // absorb the jitter of the frame timer: close to a whole number of steps counts as exactly that many
    double k = std::round(acc / STEP);
    if (k >= 1 && std::fabs(acc - k * STEP) < STEP * 0.3) acc = k * STEP;
    int n = 0, maxN = (int)std::ceil(0.1 / STEP);
    while (acc >= STEP - 1e-9 && n < maxN) { if (cur) cur->update((float)STEP); acc -= STEP; n++; }
    if (n == maxN) acc = 0;
    A::tick((float)dt);
    // keep the screen awake everywhere except in the pause (gamepad input does not reset the screen saver)
    bool awake = !playPaused();
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    if (!minimized) {
      Uint64 r0 = SDL_GetPerformanceCounter();
      Main::drawTime = dt;
      renderFrame();
      renderAcc += (SDL_GetPerformanceCounter() - r0) / freq;
      renderN++;
      present();
    }
    I::endFrame();
    // vsync check: if the frames come much faster than the display refreshes, switch the limiter on
    loopAcc += dt; loopN++;
    if (loopN == 120) {
      framePeriod = period();
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      // automatic resolution: when drawing takes most of the frame, go down a quarter step (not below 1280x720)
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (Store::getNum("renderScale", 0) < 1 && avgRender > framePeriod * 0.7 && renderScale > 1.01) {
        autoCap = std::max(1.0, std::ceil(renderScale * 4 - 1.01) / 4);
        if (SDL_getenv("HD_FPS")) SDL_Log("drawing takes %.1f ms: resolution down to %.2f", avgRender * 1000, autoCap);
      }
      if (SDL_getenv("HD_FPS")) SDL_Log("render %.2f ms at %dx%d", avgRender * 1000, frameW, frameH);
      renderAcc = 0; renderN = 0;
      if (SDL_getenv("HD_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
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
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
