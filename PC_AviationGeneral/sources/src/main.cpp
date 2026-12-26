// AVIATION GENERAL (native): window, main loop, scaling, fullscreen, screen saver and the state machine (counterpart
// of main.js). The game is drawn on the CPU with Blend2D into a 1280x720 picture at the resolution of the screen; with a
// graphics card the battle map goes under it as a texture, and the graphics card scales everything to the window.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include "ai.h"
#include "audio.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"
#include "store.h"
bool Prof::on = false;
std::map<std::string, double> Prof::ms;
std::mt19937 U::rngEngine{std::random_device{}()};
float U::stepK = 1;
std::string U::fmt(double n) { return std::to_string((long long)std::floor(n)); }

namespace I = Input;
static const float W = U::W, H = U::H;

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
  I::mouse.clicked = I::mouse.released = false;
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
void quit() { running = false; }
double clock() { return SDL_GetTicksNS() / 1e9 - clockStart; }
}  // namespace Main

namespace AG {
static std::string savePath() { return Store::folder() + "save.txt"; }
std::string loadSave() {
  size_t size = 0;
  char* data = (char*)SDL_LoadFile(savePath().c_str(), &size);
  std::string s = data ? std::string(data, size) : std::string();
  SDL_free(data);
  return s;
}
void writeSave(const std::string& text) {
  std::string tmp = savePath() + ".tmp";
  if (SDL_SaveFile(tmp.c_str(), text.data(), text.size())) SDL_RenamePath(tmp.c_str(), savePath().c_str());
}
void clearSave() { SDL_RemovePath(savePath().c_str()); }
std::string upper(const std::string& s) {
  std::string o;
  for (size_t k = 0; k < s.size(); k++) {
    unsigned char ch = (unsigned char)s[k];
    if (ch == 0xC3 && k + 1 < s.size()) { unsigned char n = (unsigned char)s[k + 1]; o += (char)0xC3; o += (char)(n >= 0xA0 && n <= 0xBE && n != 0xB7 ? n - 0x20 : n); k++; }
    else o += (char)std::toupper(ch);
  }
  return o;
}
}  // namespace AG

/* ---------- the game's own, larger mouse pointer as a hardware cursor (no lag behind the mouse) ---------- */
// an arrow in the game's gold with a dark edge and a small olive notch, like the markings of the panels
static const double POINTER_W = 26, POINTER_H = 36;
static void pointer(Canvas& c, double x, double y) {
  c.save();
  c.translate(x, y);
  c.beginPath();
  c.moveTo(0, 0); c.lineTo(0, 29); c.lineTo(7.5, 22.5); c.lineTo(12.5, 34); c.lineTo(18, 31.5); c.lineTo(13, 20.5); c.lineTo(23, 20.5); c.closePath();
  c.fillStyle("rgba(0,0,0,0.35)"); c.save(); c.translate(1.5, 2); c.fill(); c.restore();
  Grad g = linear(0, 0, 0, 34); g.stop(0, "#ffe7a0").stop(1, "#e8b440");
  c.fillStyle(g); c.fill();
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(2.2); c.strokeStyle("#11161b"); c.stroke();
  c.beginPath(); c.moveTo(3.2, 7); c.lineTo(3.2, 20); c.lineTo(8, 15.5); c.closePath();
  c.fillStyle("rgba(255,255,255,0.55)"); c.fill();
  c.restore();
}
static SDL_Cursor* gameCursor = nullptr;
static int cursorKey = 0;
static SDL_Surface* cursorSurface(double k) {
  const double pad = 2;
  int w = (int)std::ceil((POINTER_W + pad * 2) * k), h = (int)std::ceil((POINTER_H + pad * 2) * k);
  BLImage img(w, h, BL_FORMAT_PRGB32);
  Canvas c;
  c.begin(img, k, 0);
  c.c.clear_all();
  pointer(c, pad, pad);
  c.end();
  BLImageData d;
  img.get_data(&d);
  SDL_Surface* s = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
  if (!s) return nullptr;
  for (int y = 0; y < h; y++) {
    const uint32_t* src = (const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)y * d.stride);
    uint32_t* o = (uint32_t*)((uint8_t*)s->pixels + (size_t)y * s->pitch);
    for (int x = 0; x < w; x++) {
      uint32_t p = src[x], a = p >> 24;
      o[x] = a == 0 ? 0 : a == 255 ? p : (a << 24) | (std::min(255u, ((p >> 16) & 255) * 255 / a) << 16) | (std::min(255u, ((p >> 8) & 255) * 255 / a) << 8) | std::min(255u, (p & 255) * 255 / a);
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
  SDL_Cursor* c = SDL_CreateColorCursor(base, (int)std::lround(2 * kPt), (int)std::lround(2 * kPt));
  SDL_DestroySurface(base);
  if (!c) return;
  SDL_SetCursor(c);
  if (gameCursor) SDL_DestroyCursor(gameCursor);
  gameCursor = c;
}
// the system pointer shows unless the gamepad moves the game's crosshair
static bool cursorShown = true;
static void applyCursor() {
  bool show = !I::showCursor();
  if (!window || show == cursorShown) return;
  cursorShown = show;
  if (show) SDL_ShowCursor(); else SDL_HideCursor();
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
static double wantedScale(int ow, int oh) {
  double fixed = Store::getNum("renderScale", 0);
  if (fixed >= 1) return std::min(2.0, fixed);
  double fit = std::min(ow / (double)W, oh / (double)H);
  return std::max(1.0, std::min(autoCap, fit));
}
static void renderFrame() {
  static const int threads = SDL_getenv("AG_THREADS") ? std::atoi(SDL_getenv("AG_THREADS")) : 2;
  canvas.begin(frame, renderScale, threads);
  canvas.smoothing(true);
  // with the map on the graphics card the picture starts transparent (the map shows through)
  if (AG::D::gpu) canvas.c.clear_all(); else canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) {
    canvas.save();
    canvas.clipRect(0, 0, W, H);
    cur->draw(canvas);
    // the crosshair the gamepad moves (main.js draws it the same way)
    if (I::showCursor()) {
      auto& m = I::mouse;
      canvas.strokeStyle("#fff"); canvas.lineWidth(2); canvas.beginPath(); canvas.arc(m.x, m.y, 9, 0, U::TAU);
      canvas.moveTo(m.x - 14, m.y); canvas.lineTo(m.x + 14, m.y); canvas.moveTo(m.x, m.y - 14); canvas.lineTo(m.x, m.y + 14); canvas.stroke();
    }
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
  if (AG::D::gpuActive()) AG::D::gpuDraw(renderer, dst);
  SDL_SetTextureBlendMode(frameTex, AG::D::gpu ? SDL_BLENDMODE_BLEND_PREMULTIPLIED : SDL_BLENDMODE_NONE);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  // development aid: AG_GRAB=file.bmp saves what the window shows after AG_GRAB_FRAME frames (default 90) and ends
  if (const char* g = SDL_getenv("AG_GRAB")) {
    static int n = 0;
    const char* fr = SDL_getenv("AG_GRAB_FRAME");
    if (++n == (fr ? std::atoi(fr) : 90)) { SDL_Surface* sf = SDL_RenderReadPixels(renderer, nullptr); if (sf) { SDL_SaveBMP(sf, g); SDL_DestroySurface(sf); } running = false; }
  }
  SDL_RenderPresent(renderer);
  updateCursor();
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
  globalKeys();
  if (cur) cur->input(dt);
}
// (true when at least one step ran: only then is there something new to draw)
static bool steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP && n < 6) { if (cur) cur->update((float)STEP); acc -= STEP; n++; }
  if (n == 6) acc = 0;
  return n > 0;
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/aviationgeneral/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/title.jpg")) return b + "data";
  if (exists(b + "../share/aviationgeneral/data/title.jpg")) return b + "../share/aviationgeneral/data";
  if (exists(b + "../Resources/data/title.jpg")) return b + "../Resources/data";
  return b + "data";
}
// settings and the saved battle: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "AviationGeneral-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "aviationgeneral");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
// --state S, --battle ID (start a battle: bridgehead, camp-DE-0 …), --briefing ID, --select TID[:N], --cam C,R,Z,
// --ov mob|threat|sight|noplates|menu|nocoach, --hover C,R, --ai N (half-turns played by the computer first),
// --press KEY@seconds, --click X,Y@seconds, --move X,Y@seconds, --seconds N, --shot file.png, --scale K, --prof
static int testMode(int argc, char** argv) {
  setRenderScale(1);
  if (SDL_getenv("AG_TESTGPU")) { AG::D::gpu = true; AG::D::gpuTestMode(); }
  std::string out = "shot.png", start = "title", battle, briefing;
  double seconds = 2;
  int every = 1, frames = 0, ai = 0;
  struct Click { float x, y, at; bool click; };
  std::vector<std::pair<std::string, float>> presses;
  std::vector<Click> clicks;
  std::vector<std::pair<std::string, std::string>> post;
  std::vector<std::pair<std::string, float>> sfxAt;
  // --do sel:TID:N@t, hex:C,R@t (click on a hex), end@t (end the turn), strike:C,R@t, jump:C,R@t
  std::vector<std::pair<std::string, float>> dos;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    auto xyAt = [&](bool click) { std::string v = next(); float x = 0, y = 0, at = 0; std::sscanf(v.c_str(), "%f,%f@%f", &x, &y, &at); clicks.push_back({x, y, at, click}); };
    if (a == "--shot") out = next();
    else if (a == "--seconds") seconds = std::stod(next());
    else if (a == "--state") start = next();
    else if (a == "--battle") battle = next();
    else if (a == "--briefing") briefing = next();
    else if (a == "--select" || a == "--cam" || a == "--ov" || a == "--hover") post.push_back({a, next()});
    else if (a == "--ai") ai = std::stoi(next());
    else if (a == "--do") { std::string v = next(); size_t at = v.find('@'); dos.push_back({v.substr(0, at), std::stof(v.substr(at + 1))}); }
    else if (a == "--press") { std::string v = next(); size_t at = v.find('@'); presses.push_back({v.substr(0, at), at == std::string::npos ? 0.f : std::stof(v.substr(at + 1))}); }
    else if (a == "--sfx") { std::string v = next() + ","; size_t p = 0, q; while ((q = v.find(',', p)) != std::string::npos) { std::string e = v.substr(p, q - p); size_t at = e.find('@'); size_t at2 = e.rfind('@'); if (at2 != std::string::npos) sfxAt.push_back({e.substr(0, at2), std::stof(e.substr(at2 + 1))}); (void)at; p = q + 1; } }
    else if (a == "--click") xyAt(true);
    else if (a == "--move") xyAt(false);
    else if (a == "--scale") setRenderScale(std::stod(next()));
    else if (a == "--every") every = std::max(1, std::stoi(next()));
    else if (a == "--prof") Prof::on = true;
    else if (a == "--seed") { unsigned s = (unsigned)std::stoul(next()); U::rngEngine.seed(s); AG::Rnd::seed(s); }
  }
  if (!battle.empty()) AG::Test::startBattle(battle, false);
  else if (!briefing.empty()) AG::Test::startBattle(briefing, true);
  else Main::setState(start);
  if (ai > 0) AG::Test::aiTurns(ai);
  int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0;
  std::string lastState = Main::state;
  for (int i = 0; i < n; i++) {
    for (auto& [k, at] : presses) {
      if (std::fabs(i * STEP - at) < STEP / 2) { I::pressed.insert(k); I::rep.insert(k); I::keys.insert(k); }
      if (std::fabs(i * STEP - at - 3 * STEP) < STEP / 2) I::keys.erase(k);
    }
    for (auto& [nm, at] : sfxAt) if (std::fabs(i * STEP - at) < STEP / 2) {
      // move:KIND:DUR:HEAVY:PAN and flight:KIND:DUR:PEAK:P0:P1:N as in the browser's A.move and A.flight
      std::vector<std::string> p; size_t q = 0, k;
      while ((k = nm.find(':', q)) != std::string::npos) { p.push_back(nm.substr(q, k - q)); q = k + 1; }
      p.push_back(nm.substr(q));
      if (p[0] == "move" && p.size() >= 5) A::move(p[1], std::stod(p[2]), std::stod(p[3]), std::stod(p[4]));
      else if (p[0] == "flight" && p.size() >= 7) A::flight(p[1], std::stod(p[2]), std::stod(p[3]), std::stod(p[4]), std::stod(p[5]), std::stoi(p[6]));
      else A::sfx(nm);
    }
    for (auto& [cmd, at] : dos) if (std::fabs(i * STEP - at) < STEP / 2) {
      int c = 0, r = 0;
      if (cmd.rfind("sel:", 0) == 0) { std::string v = cmd.substr(4); size_t k = v.find(':'); AG::Test::selectUnit(v.substr(0, k), k == std::string::npos ? 0 : std::stoi(v.substr(k + 1))); }
      else if (cmd.rfind("hex:", 0) == 0) { std::sscanf(cmd.c_str() + 4, "%d,%d", &c, &r); AG::Test::clickHex(c, r); }
      else if (cmd == "end") AG::Test::endTurn();
      else if (cmd.rfind("strike:", 0) == 0) { std::sscanf(cmd.c_str() + 7, "%d,%d", &c, &r); AG::Test::special("strike", c, r); }
      else if (cmd.rfind("jump:", 0) == 0) { std::sscanf(cmd.c_str() + 5, "%d,%d", &c, &r); AG::Test::special("jump", c, r); }
    }
    for (auto& c : clicks)
      if (std::fabs(i * STEP - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::lastDevice = "mouse"; if (c.click) { I::mouse.clicked = true; I::mouse.down = true; I::mouse.dragDist = 0; } }
    for (auto& c : clicks) if (c.click && std::fabs(i * STEP - c.at - 2 * STEP) < STEP / 2) { I::mouse.down = false; I::mouse.released = true; }
    if (i == std::max(0, n - 30)) for (auto& [k, v] : post) {
      if (k == "--select") { size_t c = v.find(':'); AG::Test::selectUnit(v.substr(0, c), c == std::string::npos ? 0 : std::stoi(v.substr(c + 1))); }
      else if (k == "--cam") { double c = 0, r = 0, z = 1.15; std::sscanf(v.c_str(), "%lf,%lf,%lf", &c, &r, &z); AG::Test::camera(c, r, z); }
      else if (k == "--ov") AG::Test::overlay(v);
      else if (k == "--hover") { int c = 0, r = 0; std::sscanf(v.c_str(), "%d,%d", &c, &r); AG::Test::hover(c, r); }
    }
    auto t0 = std::chrono::steady_clock::now();
    frameInput((float)STEP);
    steps(STEP);
    A::pump(STEP);
    if (Main::state != lastState) { std::printf("  %.1f s: %s -> %s   %s\n", i * STEP, lastState.c_str(), Main::state.c_str(), AG::Test::info().c_str()); lastState = Main::state; }
    auto t1 = std::chrono::steady_clock::now();
    if (i % every == 0 || i == n - 1) { renderFrame(); frames++; if (AG::D::gpuActive()) { SDL_FRect fr{0, 0, W, H}; (void)fr; AG::D::gpuSkip(); } }
    auto t2 = std::chrono::steady_clock::now();
    I::endFrame();
    updateMs += std::chrono::duration<double, std::milli>(t1 - t0).count();
    renderMs += std::chrono::duration<double, std::milli>(t2 - t1).count();
  }
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame\n", Main::state.c_str(), AG::Test::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames));
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-10s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Aviation General", "1.0", "io.github.wagiminator.AviationGeneral");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  AG::initData();
  AG::initScenarios();
  if (!AG::D::load(data)) std::fprintf(stderr, "game data missing in %s\n", data.c_str());
  AG::initUI();
  AG::initDB();
  AG::initPlay();
  if (test) {
    if (SDL_getenv("AG_AUDIO_WAV")) A::init();
    int r = testMode(argc, argv);
    AG::AI::reset();
    A::shutdown();
    SDL_Quit();
    return r;
  }
  A::init();

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Aviation General", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { std::fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(window, 640, 360);
  renderer = SDL_CreateRenderer(window, nullptr);
  if (!renderer) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderVSync(renderer, 1);
  if (!SDL_getenv("AG_NOGPU")) AG::D::gpuInit(renderer);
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
  // like the other native builds: straight into the main menu with its music (the browser version has no start picture)
  Main::setState("title");
  if (const char* b = SDL_getenv("AG_BATTLE")) AG::Test::startBattle(b, false);  // development aid

  Uint64 last = SDL_GetPerformanceCounter();
  const double freq = (double)SDL_GetPerformanceFrequency();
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
      // the graphics card was reset: its memory is gone, so make the textures again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { AG::D::gpuReset(); frameW = frameH = 0; setRenderScale(renderScale); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    if (dt > 0.25) dt = 0.25;
    if (dt < 0) dt = 0;
    frameInput((float)dt);
    bool fresh = steps(dt);
    bool moved = cur && cur->viewMoved();
    applyCursor();
    // keep the screen awake everywhere except in the pause menu (gamepad input does not reset the screen saver)
    bool awake = !(cur && cur->paused());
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
      double avgRender = renderN ? renderAcc / renderN : 0;
      if (Store::getNum("renderScale", 0) < 1 && avgRender > std::max(framePeriod, STEP) * 0.7 && renderScale > 1.01) {
        autoCap = std::max(1.0, std::ceil(renderScale * 4 - 1.01) / 4);
        if (SDL_getenv("AG_FPS")) SDL_Log("drawing takes %.1f ms: resolution down to %.2f", avgRender * 1000, autoCap);
      }
      if (SDL_getenv("AG_FPS")) SDL_Log("render %.2f ms at %dx%d, fps %.1f, renderer %s", avgRender * 1000, frameW, frameH, loopN / loopAcc, SDL_GetRendererName(renderer));
      renderAcc = 0; renderN = 0; loopAcc = 0; loopN = 0;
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
  AG::AI::reset();
  A::shutdown();
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
