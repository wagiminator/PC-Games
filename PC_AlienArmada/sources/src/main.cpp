// ALIEN ARMADA (native): window, main loop, scaling, fullscreen, the secret and the state machine (counterpart of main.js).
// The game is drawn on the CPU with Blend2D at the resolution of the screen (up to 2560x1440); the graphics card only scales it.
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
std::mt19937 U::rngEngine{std::random_device{}()};
float U::stepK = 1;
std::string U::fmt(double n) {
  long long v = (long long)std::floor(n);
  bool neg = v < 0;
  std::string s = std::to_string(neg ? -v : v), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return neg ? "-" + o : o;
}

namespace I = Input;
using AA::H;
using AA::W;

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
float shake = 0;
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
void setCursor(bool visible) { if (!window) return; if (visible) SDL_ShowCursor(); else SDL_HideCursor(); }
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
  // the next frame at the resolution of the output (changes take effect from the next frame)
  setRenderScale(wantedScale(ow, oh));
}

/* ---------- the secret: type PIXELWAR, or up up down down left right left right B A on the gamepad ---------- */
static std::string typedBuf;
static void toggleSecret() {
  AA::cheat = !AA::cheat;
  AA::onCheat(AA::cheat);
  A::sfx(AA::cheat ? "secret" : "secretOff");
}
static void checkSecret() {
  if (Main::state == "nameentry") { typedBuf.clear(); return; }
  for (auto& ch : I::typed) {
    std::string c = ch;
    for (auto& x : c) x = (char)std::toupper((unsigned char)x);
    typedBuf += c;
    if (typedBuf.size() > 12) typedBuf.erase(0, typedBuf.size() - 12);
  }
  if (typedBuf.size() >= 8 && typedBuf.compare(typedBuf.size() - 8, 8, "PIXELWAR") == 0) { typedBuf.clear(); toggleSecret(); }
  static const char* PADSEQ[10] = {"p12", "p12", "p13", "p13", "p14", "p15", "p14", "p15", "p1", "p0"};
  if (I::seq.size() >= 10) {
    bool m = true;
    for (int i = 0; i < 10; i++) m &= I::seq[I::seq.size() - 10 + i] == PADSEQ[i];
    if (m) { I::seq.clear(); toggleSecret(); }
  }
}
static void globalKeys() {
  if (Main::state == "nameentry") return;
  if (I::pressed.count("KeyF") || I::pressed.count("F11")) Main::toggleFullscreen();
  if (I::pressed.count("KeyM")) A::toggleMute();
}

/* ---------- one display frame: input once, then the simulation in steps of 1/60 s (as main.js) ---------- */
static const double STEP = 1.0 / 60;
static double acc = 0;
static void frameInput(double dt) {
  I::poll((float)dt);
  A::tick((float)dt);
  checkSecret();
  globalKeys();
  if (cur) cur->input(dt);
}
// (true when at least one step ran: only then is there something new to draw)
static bool steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP && n < 6) { if (cur) cur->update(STEP); Main::runTimers((float)STEP); acc -= STEP; n++; }
  if (n == 6) acc = 0;
  return n > 0;
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/alienarmada/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/fonts/PressStart2P-400.ttf")) return b + "data";
  if (exists(b + "../share/alienarmada/data/fonts/PressStart2P-400.ttf")) return b + "../share/alienarmada/data";
  return b + "data";
}
// settings and highscores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "AlienArmada-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "alienarmada");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
namespace AA::Test {
extern bool god;
void waveAt(int world, int wave);
void scene(int n);
std::string info();
void autopilot(float dt);
}
// --state S (title, options, controls, highscores, nameentry, waveintro, play, gameover, ending), --world N --wave N (start a
// game there; wave 4 = mothership), --auto (an autopilot plays), --cheat, --scene N (a still scene as in the browser comparison),
// --press KEY@seconds (held for --hold-keys seconds), --click X,Y@seconds, --move X,Y@seconds, --seconds N, --every N,
// --shot file.png, --scale K, --prof, --seed N, --song NAME, --sfx NAME@sec,..., --jingle NAME, --series SECONDS PREFIX
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start;
  double seconds = 2, holdKeys = 3 * STEP, seriesEvery = 0;
  std::string seriesPrefix;
  int every = 1, frames = 0, world = -1, wave = 0, scene = 0;
  bool autoP = false;
  struct Click { float x, y, at; bool click; };
  setRenderScale(1);
  std::vector<std::pair<std::string, float>> presses;
  std::vector<Click> clicks;
  std::string song, jingleName;
  std::vector<std::pair<std::string, float>> sfxAt;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    auto xyAt = [&](bool click) { std::string v = next(); float x = 0, y = 0, at = 0; std::sscanf(v.c_str(), "%f,%f@%f", &x, &y, &at); clicks.push_back({x, y, at, click}); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--world") world = std::stoi(next()) - 1;
    else if (a == "--wave") wave = std::stoi(next()) - 1;
    else if (a == "--scene") scene = std::stoi(next());
    else if (a == "--auto") autoP = true;
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--series") { seriesEvery = std::stod(next()); seriesPrefix = next(); }
    else if (a == "--hold-keys") holdKeys = std::stod(next());
    else if (a == "--cheat") AA::cheat = true;
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--song") song = next();
    else if (a == "--jingle") jingleName = next();
    else if (a == "--sfx") {
      std::string v = next() + ",";
      size_t p = 0, q;
      while ((q = v.find(',', p)) != std::string::npos) { std::string e = v.substr(p, q - p); size_t at = e.find('@'); if (at != std::string::npos) sfxAt.push_back({e.substr(0, at), std::stof(e.substr(at + 1))}); p = q + 1; }
    }
    else if (a == "--click") xyAt(true);
    else if (a == "--move") xyAt(false);
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
    else if (a == "--seed") U::rngEngine.seed((unsigned)std::stoul(next()));
  }
  if (scene) AA::Test::scene(scene);
  else if (world >= 0) {
    AA::Test::waveAt(world, wave);
    if (!start.empty()) Main::setState(start);
  } else {
    // screens that show a running game need one
    if (start == "gameover" || start == "ending" || start == "nameentry" || start == "play" || start == "waveintro") AA::Test::waveAt(0, 0);
    Main::setState(start.empty() ? "title" : start);
  }
  if (!song.empty()) A::playSong(song);
  if (!jingleName.empty()) A::jingle(jingleName);
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); }
      if (std::fabs(i * STEP - at - holdKeys) < STEP / 2) I::keys.erase(k);
    }
    for (auto& [nm, at] : sfxAt) if (std::fabs(i * STEP - at) < STEP / 2) A::sfx(nm);
    for (auto& c : clicks)
      if (std::fabs(i * STEP - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse"; if (c.click) I::mouse.clicked = true; }
    auto t0 = std::chrono::steady_clock::now();
    if (autoP) AA::Test::autopilot((float)STEP);
    frameInput(STEP);
    steps(STEP);
    A::pump((float)STEP);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", i * STEP, lastState.c_str(), Main::state.c_str(), AA::Test::info().c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    bool seriesShot = seriesEvery > 0 && i > 0 && i % (int)std::lround(seriesEvery / STEP) == 0;
    if (i % every == 0 || i == n - 1 || seriesShot) { renderFrame(); frames++; }
    if (seriesShot) { char fn[512]; std::snprintf(fn, sizeof fn, "%s%04d.png", seriesPrefix.c_str(), (int)std::lround(i * STEP * 10)); frame.write_to_file(fn); }
    auto t2 = std::chrono::steady_clock::now();
    I::endFrame();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame (%dx%d)\n", Main::state.c_str(), AA::Test::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames), frameW, frameH);
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Alien Armada", "1.0", "io.github.wagiminator.AlienArmada");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  AA::initGame();
  AA::UI::init();
  if (test) {
    if (SDL_getenv("AA_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init(data);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Alien Armada", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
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
        AA::pausePlay();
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
    frameInput(dt);
    bool fresh = steps(dt);
    // keep the screen awake everywhere except in the pause (gamepad input does not reset the screen saver)
    bool awake = !AA::paused();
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
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      // automatic resolution: when drawing takes most of the frame, go down a quarter step (not below 1280x720)
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (Store::getNum("renderScale", 0) < 1 && avgRender > std::max(framePeriod, STEP) * 0.7 && renderScale > 1.01) {
        autoCap = std::max(1.0, std::ceil(renderScale * 4 - 1.01) / 4);
        if (SDL_getenv("AA_FPS")) SDL_Log("drawing takes %.1f ms: resolution down to %.2f", avgRender * 1000, autoCap);
      }
      if (SDL_getenv("AA_FPS")) SDL_Log("render %.2f ms at %dx%d", avgRender * 1000, frameW, frameH);
      renderAcc = 0; renderN = 0;
      if (SDL_getenv("AA_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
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
