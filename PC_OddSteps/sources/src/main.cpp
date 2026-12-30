// ODD STEPS: window, main loop, scaling, full screen and the state machine.
// The game is drawn on the CPU with Blend2D at the resolution of the screen; the graphics card puts the desert and the texts together.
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
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), OS::english ? ',' : '.'); }
  return neg ? "-" + o : o;
}

namespace I = Input;
using OS::H;
using OS::W;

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
   window (up to 3840x2160). During a crossing there are two pictures: the desert, at most 2560x1440 and coarser when
   drawing takes too long, and over it the texts and buttons, always at the resolution of the screen, so that they stay sharp.
   settings.txt: renderScale=0 (automatic) or a fixed 1 to 3 for the desert. */
static BLImage frame, scene;             // the texts (or a whole menu); the desert
static Canvas canvas;
static SDL_Texture* sceneTex = nullptr;
static double renderScale = 1, sceneScale = 1, autoCap = 2;
static int frameW = 0, frameH = 0, sceneW = 0, sceneH = 0;
static bool layered = false;             // this frame has the desert below it
static uint32_t shown = 0, changed = 0;  // rows of the texts that hold something, and that have to go to the graphics card
static const uint32_t ALL = 0x3FFFF;
static SDL_Texture* makeTexture(SDL_Texture* old, int w, int h, SDL_BlendMode blend) {
  if (old) SDL_DestroyTexture(old);
  SDL_Texture* t = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
  SDL_SetTextureBlendMode(t, blend);
  SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
  return t;
}
static void setRenderScale(double k) {
  int pw = (int)std::lround(W * k), ph = (int)std::lround(H * k);
  if (pw == frameW && ph == frameH) return;
  frameW = pw; frameH = ph;
  renderScale = (double)pw / W;
  frame.create(pw, ph, BL_FORMAT_PRGB32);
  { BLContext g(frame); g.clear_all(); }
  shown = 0; changed = ALL;
  if (renderer) frameTex = makeTexture(frameTex, pw, ph, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
}
static void setSceneScale(double k) {
  int pw = (int)std::lround(W * k), ph = (int)std::lround(H * k);
  if (pw == sceneW && ph == sceneH) return;
  sceneW = pw; sceneH = ph;
  sceneScale = (double)pw / W;
  scene.create(pw, ph, BL_FORMAT_PRGB32);
  if (renderer) sceneTex = makeTexture(sceneTex, pw, ph, SDL_BLENDMODE_NONE);
}
// the resolutions for an output of ow x oh pixels
static void setScales(int ow, int oh) {
  double fit = std::max(1.0, std::min(ow / (double)W, oh / (double)H)), fixed = Store::getNum("renderScale", 0);
  setRenderScale(std::min(3.0, fit));
  setSceneScale(fixed >= 1 ? std::min(3.0, fixed) : std::min(autoCap, fit));
}
// device rows of the texts that belong to the bands from a to b (without b)
static BLRectI bandRect(int a, int b) { int y0 = (int)((int64_t)frameH * a / 18), y1 = (int)((int64_t)frameH * b / 18); return BLRectI(0, y0, frameW, y1 - y0); }
template <class F> static void eachBand(uint32_t bits, F f) { for (int a = 0; a < 18;) { if (!(bits >> a & 1)) { a++; continue; } int b = a; while (b < 18 && (bits >> b & 1)) b++; f(bandRect(a, b)); a = b; } }
static void renderFrame() {
  // with many cores (tablets have many slow ones): draw with up to four of them
  static const int threads = std::max(2, std::min(4, SDL_GetNumLogicalCPUCores() / 2));
  layered = cur && cur->layered();
  if (layered) {
    canvas.begin(scene, sceneScale, threads);
    canvas.smoothing(true);
    canvas.c.fill_all(BLRgba32(0xFF000000));
    canvas.clipRect(0, 0, W, H);
    cur->scene(canvas);
    canvas.end();
  }
  uint32_t now = layered ? cur->bands() & ALL : ALL;
  if (layered && !I::pads.empty() && I::lastDevice == "mouse") now = ALL;   // the pointer of a gamepad may be anywhere
  canvas.begin(frame, renderScale, threads);
  canvas.smoothing(true);
  if (layered) {
    canvas.c.save(); canvas.c.reset_transform();
    eachBand(now | shown, [](BLRectI r) { canvas.c.clear_rect(r); });
    canvas.c.restore();
  } else canvas.c.fill_all(BLRgba32(0xFF000000));
  changed = now | shown; shown = now;
  if (cur) {
    canvas.save();
    OS::UI::beginFrame();
    canvas.clipRect(0, 0, W, H);
    cur->draw(canvas);
    OS::UI::cursor(canvas);
    canvas.restore();
  }
  canvas.end();
}
/* tablets with 4:3 or 16:10 screens: the borders beside the 16:9 picture continue its colours, blurred and dimmed */
static SDL_Texture* edgeTex = nullptr;
static double uploadTime = 0;
static void drawBorders(const BLImageData& d) {
  const int GW = 32, GH = 18;
  static float col[GH][GW][3];
  static bool first = true;
  static uint32_t px[GH][GW];
  float now[GH][GW][3];
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      float s[3] = {0, 0, 0};
      for (int j = 0; j < 5; j++) {
        const uint32_t* row = (const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)((y * 5 + j) * 2 + 1) * d.size.h / (GH * 10) * d.stride);
        for (int i = 0; i < 5; i++) { uint32_t p = row[(size_t)((x * 5 + i) * 2 + 1) * d.size.w / (GW * 10)]; s[0] += (p >> 16) & 255; s[1] += (p >> 8) & 255; s[2] += p & 255; }
      }
      for (int k = 0; k < 3; k++) now[y][x][k] = s[k] / 25;
    }
  for (int y = 0; y < GH; y++)
    for (int x = 0; x < GW; x++) {
      uint32_t p = 0xFF;
      for (int k = 0; k < 3; k++) {
        float s = 0; int n = 0;
        for (int j = -1; j <= 1; j++) for (int i = -2; i <= 2; i++) if (y + j >= 0 && y + j < GH && x + i >= 0 && x + i < GW) { s += now[y + j][x + i][k]; n++; }
        float v = s / n;
        col[y][x][k] = first ? v : col[y][x][k] + (v - col[y][x][k]) * 0.12f;
        p = (p << 8) | (uint32_t)U::clamp(col[y][x][k] * 0.42f, 0, 255);
      }
      px[y][x] = p;
    }
  first = false;
  if (!edgeTex) {
    edgeTex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, GW, GH);
    SDL_SetTextureBlendMode(edgeTex, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(edgeTex, SDL_SCALEMODE_LINEAR);
  }
  SDL_UpdateTexture(edgeTex, nullptr, px, GW * 4);
  SDL_RenderTexture(renderer, edgeTex, nullptr, nullptr);
}
static void present() {
  BLImageData d, sd;
  frame.get_data(&d);
  Uint64 t0 = SDL_GetPerformanceCounter();
  eachBand(changed, [&](BLRectI r) { SDL_Rect q{0, r.y, r.w, r.h}; SDL_UpdateTexture(frameTex, &q, (const uint8_t*)d.pixel_data + (intptr_t)r.y * d.stride, (int)d.stride); });
  changed = 0;
  if (layered) { scene.get_data(&sd); SDL_UpdateTexture(sceneTex, nullptr, sd.pixel_data, (int)sd.stride); }
  uploadTime = (SDL_GetPerformanceCounter() - t0) / (double)SDL_GetPerformanceFrequency();
  int ow, oh;
  SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
  float s = std::min((float)ow / W, (float)oh / H);
  float vw = std::round(W * s), vh = std::round(H * s);
  dst = {std::round((ow - vw) / 2), std::round((oh - vh) / 2), vw, vh};
  SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
  SDL_RenderClear(renderer);
  if (OS::touchUI && (ow - vw > 4 || oh - vh > 4)) drawBorders(layered ? sd : d);
  if (layered) SDL_RenderTexture(renderer, sceneTex, nullptr, &dst);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  SDL_RenderPresent(renderer);
  // the next frame at the resolution of the output (changes take effect from the next frame)
  setScales(ow, oh);
}
// test mode: both pictures as the graphics card would put them together
static BLImage composed() {
  if (!layered) return frame;
  BLImage out(frameW, frameH, BL_FORMAT_PRGB32);
  BLContext g(out); g.set_comp_op(BL_COMP_OP_SRC_COPY); g.blit_image(BLRect(0, 0, frameW, frameH), scene); g.set_comp_op(BL_COMP_OP_SRC_OVER); g.blit_image(BLPointI(0, 0), frame); g.end();
  return out;
}

static void globalKeys() {
  if (I::pressed.count("KeyF") || I::pressed.count("F11")) Main::toggleFullscreen();
  if (I::pressed.count("KeyM")) A::toggleMute();
}

/* ---------- one display frame: input once, then the simulation in steps of 1/60 s (as main.js) ---------- */
static const double STEP = 1.0 / 60;
static double acc = 0;
static void frameInput(double dt) {
  I::poll((float)dt);
  OS::UI::padPointer((float)dt);
  A::tick((float)dt);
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
// game data next to the program (Windows, portable), in share/oddsteps/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string findData() {
#ifdef __ANDROID__
  return "data";   // inside the app package
#endif
  std::string b = basePath();
  if (exists(b + "data/fonts/Italiana-400.ttf")) return b + "data";
  if (exists(b + "../share/oddsteps/data/fonts/Italiana-400.ttf")) return b + "../share/oddsteps/data";
  if (exists(b + "../Resources/data/fonts/Italiana-400.ttf")) return b + "../Resources/data";
  return b + "data";
}
// settings and highscores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "OddSteps-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "oddsteps");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

// the prototype had four crossings and kept its results under another name: they come along once
static void carryOver(const std::string& dir) {
  size_t at = dir.rfind("oddsteps"); if (at == std::string::npos) return;
  std::string old = dir; old.replace(at, 8, "withoutrhythm"); size_t n = 0; char* data = exists(old + "settings.txt") ? (char*)SDL_LoadFile((old + "settings.txt").c_str(), &n) : nullptr; if (!data) return;
  std::string text(data, n); SDL_free(data); const int to[4] = {0, 1, 3, 8};
  for (size_t i = 0; i < text.size();) {
    size_t e = std::min(text.find('\n', i), text.size()), q = text.find('=', i); std::string k = q < e ? text.substr(i, q - i) : "", v = q < e ? text.substr(q + 1, e - q - 1) : ""; i = e + 1;
    bool b = k.compare(0, 4, "best") == 0 && k.size() == 7, d = k.compare(0, 4, "done") == 0 && k.size() == 5; if (b || d) { int s = k[4] - '0'; if (s < 0 || s > 3 || (d && s == 3)) continue; k = k.substr(0, 4) + std::to_string(to[s]) + k.substr(5); }
    if (b || d || k == "lang" || k == "ease" || k == "sight" || k == "musicVol" || k == "sfxVol" || k == "fullscreen") Store::set(k, v);
  }
}

/* ---------- test mode: run without a window and save a picture ---------- */
// --state S (title, options, walk), --board SEED, --stage N,
// --set KEY=VALUE (a saved value), --lang de|en, --auto, --touch,
// --press KEY@seconds, --hold-keys S, --click X,Y@seconds, --move X,Y@seconds, --seconds N, --every N,
// --shot file.png, --scale K (--scene K: the desert alone), --prof, --seed N, --series SECONDS PREFIX, --drag X0,Y0,X1,Y1@SECONDS,DURATION (mouse held), --rdrag the same with the right button
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start = "title";
  double seconds = 2, holdKeys = 3 * STEP, seriesEvery = 0;
  std::string seriesPrefix;
  int every = 1, frames = 0;
  struct Click { float x, y, at; bool click; };
  struct Drag { float x0, y0, x1, y1, at, dur; int b = 1; };
  std::vector<Drag> drags;
  setRenderScale(1); setSceneScale(1);
  std::vector<std::pair<std::string, float>> presses;
  std::vector<Click> clicks;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    auto xyAt = [&](bool click) { std::string v = next(); float x = 0, y = 0, at = 0; std::sscanf(v.c_str(), "%f,%f@%f", &x, &y, &at); clicks.push_back({x, y, at, click}); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--board") OS::Test::seed = std::stoi(next());
    else if (a == "--lang") OS::setEnglish(next() == "en");
    else if (a == "--set") { std::string v = next(); size_t e = v.find('='); Store::set(v.substr(0, e), v.substr(e + 1)); }
    else if (a == "--level") OS::Test::level = std::stoi(next());
    else if (a == "--touch") { OS::touchUI = true; I::touch = true; I::lastDevice = "mouse"; }
    else if (a == "--stage") OS::chosen = std::stoi(next());
    else if (a == "--ease") OS::ease = std::stoi(next());
    else if (a == "--day") OS::Test::day = std::stoi(next());
    else if (a == "--auto") OS::Test::autoplay = true;
    else if (a == "--scale") { double k = std::stod(next()); setRenderScale(k); setSceneScale(std::min(2.0, k)); }
    else if (a == "--scene") setSceneScale(std::stod(next()));
    else if (a == "--series") { seriesEvery = std::stod(next()); seriesPrefix = next(); }
    else if (a == "--hold-keys") holdKeys = std::stod(next());
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--click") xyAt(true);
    else if (a == "--drag") { Drag d{}; d.b = 1; std::sscanf(next().c_str(), "%f,%f,%f,%f@%f,%f", &d.x0, &d.y0, &d.x1, &d.y1, &d.at, &d.dur); drags.push_back(d); }
    else if (a == "--rdrag") { Drag d{}; d.b = 4; std::sscanf(next().c_str(), "%f,%f,%f,%f@%f,%f", &d.x0, &d.y0, &d.x1, &d.y1, &d.at, &d.dur); drags.push_back(d); }
    else if (a == "--move") xyAt(false);
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
    else if (a == "--seed") U::rngEngine.seed((unsigned)std::stoul(next()));
  }
  Main::setState(start, {"", "", OS::Test::level});
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  std::string lastState = Main::state;
  auto info = [] { return OS::Test::info ? OS::Test::info() : std::string(); };
  for (int i = 0; i < n; i++) {
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); }
      if (std::fabs(i * STEP - at - holdKeys) < STEP / 2) I::keys.erase(k);
    }
    // --touch: clicks and drags are played as events of a finger
    auto touchEv = [](Uint32 type, float x, float y) { SDL_Event e{}; e.type = type; e.tfinger.fingerID = 1; e.tfinger.x = x; e.tfinger.y = y; I::event(e, toLogical); };
    if (OS::touchUI) {
      for (auto& c : clicks) if (c.click) {
        if (std::fabs(i * STEP - c.at) < STEP / 2) touchEv(SDL_EVENT_FINGER_DOWN, c.x, c.y);
        if (std::fabs(i * STEP - c.at - 0.05) < STEP / 2) touchEv(SDL_EVENT_FINGER_UP, c.x, c.y);
      }
      for (auto& d : drags) {
        double tt = i * STEP - d.at;
        if (tt < -STEP / 2 || tt > d.dur + STEP) continue;
        float k = (float)std::max(0.0, std::min(1.0, tt / d.dur)), x = d.x0 + (d.x1 - d.x0) * k, y = d.y0 + (d.y1 - d.y0) * k;
        touchEv(std::fabs(tt) < STEP / 2 ? SDL_EVENT_FINGER_DOWN : tt > d.dur ? SDL_EVENT_FINGER_UP : SDL_EVENT_FINGER_MOTION, x, y);
      }
    }
    for (auto& c : clicks) if (!OS::touchUI || !c.click)
      if (std::fabs(i * STEP - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse"; if (c.click) I::mouse.clicked = true; }
    for (auto& d : drags) if (!OS::touchUI) {
      double tt = i * STEP - d.at;
      if (tt < -STEP / 2 || tt > d.dur + STEP) continue;
      float k = (float)std::max(0.0, std::min(1.0, tt / d.dur));
      I::mouse.x = d.x0 + (d.x1 - d.x0) * k; I::mouse.y = d.y0 + (d.y1 - d.y0) * k;
      I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse";
      if (std::fabs(tt) < STEP / 2) { if (d.b == 1) I::mouse.clicked = true; else I::mouse.rclicked = true; I::mouse.buttons |= d.b; }
      if (tt > d.dur) I::mouse.buttons &= ~d.b;
    }
    auto t0 = std::chrono::steady_clock::now();
    std::string before = info();
    frameInput(STEP);
    steps(STEP);
    A::pump((float)STEP);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", i * STEP, lastState.c_str(), Main::state.c_str(), before.c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    bool seriesShot = seriesEvery > 0 && i > 0 && i % (int)std::lround(seriesEvery / STEP) == 0;
    if (i % every == 0 || i == n - 1 || seriesShot) { renderFrame(); frames++; }
    if (seriesShot) { char fn[512]; std::snprintf(fn, sizeof fn, "%s%04d.png", seriesPrefix.c_str(), (int)std::lround(i * STEP * 10)); composed().write_to_file(fn); }
    auto t2 = std::chrono::steady_clock::now();
    I::endFrame();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  composed().write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame (%dx%d)\n", Main::state.c_str(), info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames), frameW, frameH);
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; if (!std::strcmp(argv[i], "--touch")) OS::touchUI = true; }
  if (OS::touchUI) {
    I::touch = true; I::lastDevice = "mouse";
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");   // fingers are read directly
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
  }
  SDL_SetAppMetadata("Odd Steps", "1.0", "io.github.wagiminator.OddSteps");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  { std::string d = prefDir(); bool fresh = !exists(d + "settings.txt"); Store::init(d); if (fresh && !test) carryOver(d); }
  std::string data = findData();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  OS::dataDir = data;
  OS::UI::beginFrame();
  OS::initLanguage();
  OS::initMenus();
  OS::initWalk();
  if (test) {
    if (!SDL_getenv("OS_AUDIO_WAV")) SDL_setenv_unsafe("OS_SILENT", "1", 1);
    A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init(data);
  // Android stops the program while another app is in front; the sound has to be stopped before that
  SDL_AddEventWatch([](void*, SDL_Event* e) {
    if (e->type == SDL_EVENT_WILL_ENTER_BACKGROUND) { OS::pauseGame(); A::suspend(true); }
    if (e->type == SDL_EVENT_DID_ENTER_FOREGROUND) A::suspend(false);
    return true;
  }, nullptr);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Odd Steps", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, 640, 360);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  {
    int ow = 1280, oh = 720;
    SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
    frameW = frameH = sceneW = sceneH = 0;
    setScales(ow, oh);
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
  if (!OS::touchUI) SDL_StartTextInput(window);   // (it would open the keyboard on the screen)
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
    float cap = (float)Store::getNum("maxFps", OS::touchUI ? 60 : 0);   // 60 pictures per second are enough, also on a 120 Hz tablet
    if (cap >= 30 && cap < hz) { hz = cap; limiter = true; }
    return 1.0 / std::min(hz, 60.f);  // the game moves in steps of 1/60 s, more pictures would only repeat
  };
  bool screenAwake = false;
  SDL_EnableScreenSaver();
  double framePeriod = period(), loopAcc = 0, renderAcc = 0;
  int renderN = 0;
  int loopN = 0, slow = 0;
  bool calmMenus = false, odd = false, wasLayered = false;
  Uint64 frameStart = SDL_GetPerformanceCounter();
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      // the graphics memory was lost (Android): make the textures again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { double k = renderScale, q = sceneScale; if (edgeTex) { SDL_DestroyTexture(edgeTex); edgeTex = nullptr; } frameW = frameH = sceneW = sceneH = 0; setRenderScale(k); setSceneScale(q); }
      // pause when the window loses the focus
      if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) OS::pauseGame();
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    frameInput(dt);
    bool fresh = steps(dt);
    // no screensaver during a crossing
    bool awake = Main::state == "walk";
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    bool draw = !minimized && fresh;
    if (draw && calmMenus && cur && !cur->layered() && (odd = !odd)) draw = false;
    if (draw) {
      Uint64 r0 = SDL_GetPerformanceCounter();
      renderFrame();
      renderAcc += (SDL_GetPerformanceCounter() - r0) / freq;
      renderN++;
      present();
      renderAcc += uploadTime;
    }
    I::endFrame();
    loopAcc += dt;
    if (draw || minimized) loopN++;
    if (loopN == 120) {
      framePeriod = period();
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      // when drawing takes most of the frame twice in a row (loading a picture does not count), the desert goes down a
      // quarter step, not below 1280x720; the texts keep their resolution. Menus are drawn at half the rate instead
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (layered != wasLayered) slow = 0;
      wasLayered = layered;
      slow = avgRender > std::max(framePeriod, STEP) * 0.7 ? slow + 1 : 0;
      if (slow >= 2 && layered && Store::getNum("renderScale", 0) < 1 && sceneScale > 1.01) {
        autoCap = std::max(1.0, std::ceil(sceneScale * 4 - 1.01) / 4); slow = 0;
        if (SDL_getenv("OS_FPS")) SDL_Log("drawing takes %.1f ms: desert down to %.2f", avgRender * 1000, autoCap);
      }
      if (!layered && slow >= 2) calmMenus = true;
      if (SDL_getenv("OS_FPS")) SDL_Log("render %.2f ms, texts %dx%d, desert %dx%d%s", avgRender * 1000, frameW, frameH, layered ? sceneW : 0, layered ? sceneH : 0, calmMenus ? ", calm menus" : "");
      renderAcc = 0; renderN = 0;
      if (SDL_getenv("OS_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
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
  if (edgeTex) SDL_DestroyTexture(edgeTex);
  SDL_DestroyTexture(frameTex);
  SDL_DestroyTexture(sceneTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
