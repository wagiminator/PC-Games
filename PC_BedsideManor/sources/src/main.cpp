// BEDSIDE MANOR (native): window, main loop, scaling, fullscreen, the secret and the state machine (counterpart of main.js).
// The game is drawn on the CPU with Blend2D into a 1280x720 picture (with a graphics card the floor goes under it as a texture);
// the graphics card scales it to the window or screen.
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
#include "render.h"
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
using BM::H;
using BM::W;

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
// the state says whether the pointer belongs on the screen; it shows when the mouse was used last (keyboard and gamepad
// move a pointer that the game draws itself)
static bool wantCursor = true, cursorShown = true;
void setCursor(bool visible) { wantCursor = visible; }
void applyCursor() {
  bool show = wantCursor && I::lastDevice == "mouse";
  if (!window || show == cursorShown) return;
  cursorShown = show;
  if (show) SDL_ShowCursor(); else SDL_HideCursor();
}
double drawTime = 0;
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

/* ---------- the game's own, larger mouse pointer as a hardware cursor (no lag behind the mouse) ---------- */
static SDL_Cursor* gameCursor = nullptr;
static int cursorKey = 0;
// a picture of the pointer at k pixels per logical pixel, as an SDL surface with straight alpha
static SDL_Surface* cursorSurface(double k) {
  const double pad = 2;
  int w = (int)std::ceil((BM::Ptr::POINTER_W + pad * 2) * k), h = (int)std::ceil((BM::Ptr::POINTER_H + pad * 2) * k);
  BLImage img(w, h, BL_FORMAT_PRGB32);
  Canvas c;
  c.begin(img, k, 0);
  c.c.clear_all();
  BM::Ptr::pointer(c, pad, pad);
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
  static const int threads = SDL_getenv("BM_THREADS") ? std::atoi(SDL_getenv("BM_THREADS")) : 2;
  canvas.begin(frame, renderScale, threads);
  canvas.smoothing(true);
  // with the floor on the graphics card the picture starts transparent (the floor shows through)
  if (BM::R::gpu) canvas.c.clear_all(); else canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) {
    canvas.save();
    canvas.clipRect(0, 0, W, H);
    cur->draw(canvas);
    canvas.restore();
  }
  canvas.end();
  Main::drawTime = 0;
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
  bool bg = BM::R::gpuActive();
  if (bg) BM::R::gpuDraw(renderer, dst);
  SDL_SetTextureBlendMode(frameTex, BM::R::gpu ? SDL_BLENDMODE_BLEND_PREMULTIPLIED : SDL_BLENDMODE_NONE);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  // development aid: BM_GRAB=file.bmp saves what the window shows after BM_GRAB_FRAME frames (default 90) and ends
  if (const char* g = SDL_getenv("BM_GRAB")) {
    static int n = 0;
    const char* fr = SDL_getenv("BM_GRAB_FRAME");
    if (++n == (fr ? std::atoi(fr) : 90)) { SDL_Surface* sf = SDL_RenderReadPixels(renderer, nullptr); if (sf) { SDL_SaveBMP(sf, g); SDL_DestroySurface(sf); } running = false; }
  }
  SDL_RenderPresent(renderer);
  updateCursor();
  // the next frame at the resolution of the output (changes take effect from the next frame)
  setRenderScale(wantedScale(ow, oh));
}

/* ---------- the secret: type TREX, or up up down down left right left right B A on the gamepad ---------- */
static std::string typedBuf;
static void toggleSecret() {
  BM::cheat = !BM::cheat;
  if (BM::cheat && BM::run) BM::run->cheated = true;
  BM::onCheat(BM::cheat);
  A::sfx(BM::cheat ? "secret" : "secretOff");
}
static void checkSecret() {
  if (Main::state == "nameentry") { typedBuf.clear(); return; }
  for (auto& ch : I::typed) {
    std::string c = ch;
    for (auto& x : c) x = (char)std::toupper((unsigned char)x);
    typedBuf += c;
    if (typedBuf.size() > 12) typedBuf.erase(0, typedBuf.size() - 12);
  }
  if (typedBuf.size() >= 4 && typedBuf.compare(typedBuf.size() - 4, 4, "TREX") == 0) { typedBuf.clear(); toggleSecret(); }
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
static void frameInput(float dt) {
  I::poll(dt);
  A::tick(dt);
  checkSecret();
  globalKeys();
  if (cur) cur->input(dt);
}
// has the map been moved or zoomed since the last call?
static bool viewMoved() {
  static BM::R::Cam last;
  const BM::R::Cam& c = BM::R::cam;
  bool m = c.x != last.x || c.y != last.y || c.z != last.z;
  last = c;
  return m;
}
// (true when at least one step ran: only then is there something new to draw)
static bool steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP && n < 6) { if (cur) cur->update((float)STEP); Main::runTimers((float)STEP); Main::drawTime += STEP; acc -= STEP; n++; }
  if (n == 6) acc = 0;
  return n > 0;
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/bedsidemanor/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/gen/frames.txt")) return b + "data";
  if (exists(b + "../share/bedsidemanor/data/gen/frames.txt")) return b + "../share/bedsidemanor/data";
  return b + "data";
}
// settings and highscores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "BedsideManor-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "bedsidemanor");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
namespace BM {
void initTitleMenu();
namespace Test {
std::string info();
void startLevel(int level, bool sandbox);
void setSpeed(int s);
void scene(int n);
void camera(double i, double j, double z);
void autopilot(float dt);
void select(const std::string& what);
void setCat(const std::string& c);
void setTool(const std::string& kind, const std::string& type);
void openModal(const std::string& k, const std::string& tab);
void quake();
void advance(double days);
}  // namespace Test
}  // namespace BM
// --state S (title, options, controls, highscores, intro, play ...), --level N (start hospital N, 1..3), --sandbox,
// --scene N (a prepared hospital), --days D (run the hospital that many game days first, without drawing), --cam I,J,Z (centre the view on tile I,J with zoom Z), --speed N, --auto (a script builds),
// --cheat, --press KEY@seconds, --click X,Y@seconds, --move X,Y@seconds, --seconds N, --every N, --shot file.png, --prof,
// --seed N, --scale K
static int testMode(int argc, char** argv) {
  setRenderScale(1);
  // BM_TESTGPU=1: leave the floor out as with a graphics card (to time the CPU part of a frame)
  if (SDL_getenv("BM_TESTGPU")) BM::R::gpu = true;
  std::string out = "shot.png", start = "title";
  double seconds = 2;
  int every = 1, frames = 0, level = -1, sceneN = -1, speedN = -1;
  bool sandbox = false, autoP = false, hasCam = false;
  double days = 0;
  double camI = 0, camJ = 0, camZ = 1;
  int holdFor = 3;
  struct Click { float x, y, at; bool click; };
  std::vector<std::pair<std::string, float>> presses;
  std::vector<Click> clicks;
  struct Drag { float x0, y0, x1, y1, at; };
  std::vector<Drag> drags;  // --drag X0,Y0,X1,Y1@seconds: press, move for 0.3 s, release
  std::string song;
  std::vector<std::pair<std::string, float>> sfxAt;
  std::vector<std::pair<std::string, std::string>> post;  // settings applied after the first second
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    auto xyAt = [&](bool click) { std::string v = next(); float x = 0, y = 0, at = 0; std::sscanf(v.c_str(), "%f,%f@%f", &x, &y, &at); clicks.push_back({x, y, at, click}); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--level") level = std::stoi(next()) - 1;
    else if (a == "--sandbox") sandbox = true;
    else if (a == "--scene") sceneN = std::stoi(next());
    else if (a == "--speed") speedN = std::stoi(next());
    else if (a == "--cam") { std::string v = next(); std::sscanf(v.c_str(), "%lf,%lf,%lf", &camI, &camJ, &camZ); hasCam = true; }
    else if (a == "--auto") autoP = true;
    else if (a == "--select") post.push_back({"select", next()});
    else if (a == "--tool") post.push_back({"tool", next()});
    else if (a == "--cat") post.push_back({"cat", next()});
    else if (a == "--modal") post.push_back({"modal", next()});
    else if (a == "--quake") post.push_back({"quake", ""});
    else if (a == "--days") days = std::stod(next());
    else if (a == "--hold") holdFor = std::max(3, (int)std::lround(std::stod(next()) / STEP));
    else if (a == "--cheat") BM::cheat = true;
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--song") song = next();
    else if (a == "--sfx") {
      std::string v = next() + ",";
      size_t p = 0, q;
      while ((q = v.find(',', p)) != std::string::npos) { std::string e = v.substr(p, q - p); size_t at = e.find('@'); if (at != std::string::npos) sfxAt.push_back({e.substr(0, at), std::stof(e.substr(at + 1))}); p = q + 1; }
    }
    else if (a == "--click") xyAt(true);
    else if (a == "--move") xyAt(false);
    else if (a == "--drag") { std::string v = next(); Drag d{}; std::sscanf(v.c_str(), "%f,%f,%f,%f@%f", &d.x0, &d.y0, &d.x1, &d.y1, &d.at); drags.push_back(d); }
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
    else if (a == "--seed") U::rngEngine.seed((unsigned)std::stoul(next()));
  }
  if (sceneN >= 0) BM::Test::scene(sceneN);
  else if (level >= 0 || sandbox) { BM::Test::startLevel(level, sandbox); if (start != "title" && start != "play") Main::setState(start); }
  else Main::setState(start);
  if (days > 0) BM::Test::advance(days);
  if (hasCam) BM::Test::camera(camI, camJ, camZ);
  if (speedN >= 0) BM::Test::setSpeed(speedN);
  if (!song.empty()) A::playSong(song);
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); }
      if (std::fabs(i * STEP - at - holdFor * STEP) < STEP / 2) I::keys.erase(k);
    }
    for (auto& [nm, at] : sfxAt) if (std::fabs(i * STEP - at) < STEP / 2) A::sfx(nm);
    for (auto& c : clicks)
      if (std::fabs(i * STEP - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse"; if (c.click) { I::mouse.clicked = true; I::mouse.buttons |= 1; } }
    for (auto& c : clicks) if (c.click && std::fabs(i * STEP - c.at - 2 * STEP) < STEP / 2) I::mouse.buttons &= ~1;
    for (auto& d : drags) {
      double k = (i * STEP - d.at) / 0.3;
      if (k < -STEP / 0.6 || k > 1 + STEP / 0.3) continue;
      k = std::max(0.0, std::min(1.0, k));
      I::mouse.x = d.x0 + (d.x1 - d.x0) * (float)k; I::mouse.y = d.y0 + (d.y1 - d.y0) * (float)k; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse";
      if (std::fabs(i * STEP - d.at) < STEP / 2) { I::mouse.clicked = true; I::mouse.buttons |= 1; }
      if (k >= 1) I::mouse.buttons &= ~1;
    }
    if (i == std::max(0, n - 30)) for (auto& [k, v] : post) {
      if (k == "select") BM::Test::select(v); else if (k == "cat") BM::Test::setCat(v);
      else if (k == "tool") { size_t c = v.find(':'); BM::Test::setTool(v.substr(0, c), c == std::string::npos ? "" : v.substr(c + 1)); }
      else if (k == "modal") { size_t c = v.find(':'); BM::Test::openModal(v.substr(0, c), c == std::string::npos ? "" : v.substr(c + 1)); }
      else if (k == "quake") BM::Test::quake();
    }
    auto t0 = std::chrono::steady_clock::now();
    if (autoP) BM::Test::autopilot((float)STEP);
    frameInput((float)STEP);
    steps(STEP);
    A::pump((float)STEP);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", i * STEP, lastState.c_str(), Main::state.c_str(), BM::Test::info().c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    if (i % every == 0 || i == n - 1) { renderFrame(); frames++; }
    auto t2 = std::chrono::steady_clock::now();
    I::endFrame();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame\n", Main::state.c_str(), BM::Test::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames));
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Bedside Manor", "1.0", "io.github.wagiminator.BedsideManor");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  if (!BM::Gfx::load(data)) std::fprintf(stderr, "game data missing in %s\n", data.c_str());
  BM::initGame();
  BM::UI::init();
  BM::initTitleMenu();
  if (test) {
    if (SDL_getenv("BM_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init(data);

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Bedside Manor", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, 640, 360);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  if (!SDL_getenv("BM_NOGPU")) BM::R::gpuInit(renderer);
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
  if (const char* lv = SDL_getenv("BM_LEVEL")) BM::Test::startLevel(std::atoi(lv) - 1, std::atoi(lv) == 0);  // development aid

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
  int renderN = 0;
  int loopN = 0;
  Uint64 frameStart = SDL_GetPerformanceCounter();
  while (running) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_EVENT_QUIT) running = false;
      // pause when the window loses the focus
      if ((e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_WINDOW_MINIMIZED) && Main::state == "play") {
        BM::pausePlay();
      }
      // the graphics card was reset: its memory is gone, so make the textures again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { BM::R::gpuReset(); frameW = frameH = 0; setRenderScale(renderScale); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    frameInput((float)dt);
    bool fresh = steps(dt), moved = viewMoved();
    Main::applyCursor();
    // keep the screen awake everywhere except in the pause (gamepad input does not reset the screen saver)
    bool awake = !BM::paused();
    if (awake != screenAwake) { screenAwake = awake; if (awake) SDL_DisableScreenSaver(); else SDL_EnableScreenSaver(); }
    bool minimized = SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED;
    bool draw = !minimized && (fresh || moved);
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
        if (SDL_getenv("BM_FPS")) SDL_Log("drawing takes %.1f ms: resolution down to %.2f", avgRender * 1000, autoCap);
      }
      if (SDL_getenv("BM_FPS")) SDL_Log("render %.2f ms at %dx%d", avgRender * 1000, frameW, frameH);
      renderAcc = 0; renderN = 0;
      if (SDL_getenv("BM_FPS")) SDL_Log("fps %.1f limiter %d renderer %s", loopN / loopAcc, (int)limiter, SDL_GetRendererName(renderer));
      loopAcc = 0; loopN = 0;
    }
    if (!draw && !minimized) {
      // nothing new to show: wait for the next step, or one picture of the screen, for the map can be moved in between
      double wait = std::min(STEP - acc, framePeriod);
      if (wait > 0) SDL_DelayNS((Uint64)(wait * 1e9));
    } else if (limiter || minimized) {
      double target = minimized ? 0.05 : framePeriod;
      double spent = (SDL_GetPerformanceCounter() - frameStart) / freq;
      if (target - spent > 0.0005) SDL_DelayPrecise((Uint64)((target - spent) * 1e9));
    }
    frameStart = SDL_GetPerformanceCounter();
  }
  BM::windowClosed();
  A::shutdown();
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
