// IRONFALL (native): window, main loop, scaling, fullscreen and the state machine (counterpart of main.js).
// The game is drawn on the CPU with Blend2D in logical pixels (1280x720) at the resolution of the screen; the graphics card
// draws the layers behind it (backdrops and the painted pieces of the map) and brings everything to the screen.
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

static std::mt19937 wildMt{std::random_device{}()};
void U::seedRandom(uint32_t seed) { seeded = true; seededRng = U::Rng(seed); wildMt.seed(seed); }
double U::wild(double a, double b) { return std::uniform_real_distribution<double>(a, b)(wildMt); }
std::string U::fmt(double n) {
  std::string s = std::to_string((long long)std::floor(std::fabs(n))), o;
  int k = 0;
  for (int i = (int)s.size() - 1; i >= 0; i--) { o.insert(o.begin(), s[i]); if (++k % 3 == 0 && i > 0) o.insert(o.begin(), ','); }
  return n < 0 ? "-" + o : o;
}

namespace I = Input;
using namespace IR;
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
bool scanlines = false, shakeOn = true;
void setState(const std::string& name, const Arg& arg) {
  auto& m = stateMap();
  auto it = m.find(name);
  if (it == m.end()) return;
  state = name;
  cur = it->second.get();
  const Arg a = arg;  // (may belong to the state that is left)
  cur->enter(a);
}
bool isFullscreen() { return window && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
void toggleFullscreen() {
  if (!window) return;
  bool fs = !isFullscreen();
  SDL_SetWindowFullscreen(window, fs);
  Store::setBool("fullscreen", fs);
}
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
// scanlines like on a CRT: a thin dark line at the bottom of every row of the graphics (2 logical pixels)
static void drawScanlines() {
  const int p = std::max(2, (int)std::lround(2 * scale_)), d = std::max(1, p / 3);
  canvas.save();
  canvas.c.reset_transform();
  for (int y = p - d; y < frameH; y += p) canvas.c.fill_rect(BLRect(0, y, frameW, d), BLRgba32(0, 0, 0, 56));
  canvas.restore();
}
static void renderFrame() {
  static const int threads = SDL_getenv("IF_THREADS") ? std::atoi(SDL_getenv("IF_THREADS")) : 2;
  canvas.begin(frame, scale_, threads);
  Back::begin(&canvas);
  canvas.smoothing(false);
  canvas.lineJoin(BL_STROKE_JOIN_MITER_CLIP);
  canvas.lineCap(BL_STROKE_CAP_BUTT);
  canvas.c.set_stroke_miter_limit(10);
  // with the layers on the graphics card the picture starts transparent: they show through
  if (Back::gpu) canvas.c.clear_all(); else canvas.c.fill_all(BLRgba32(0xFF000000));
  if (cur) {
    canvas.save();
    if (Main::shakeOn && Fx::shake > 0.3 && Main::state == "play") {
      // zoom in a little while shaking so that no empty edge becomes visible
      const double sx = U::wild(-Fx::shake, Fx::shake), sy = U::wild(-Fx::shake, Fx::shake), z = 1 + (2 * Fx::shake + 2) / H;
      canvas.translate(sx + W / 2, sy + H / 2); canvas.scale(z, z); canvas.translate(-W / 2, -H / 2);
    }
    cur->draw(canvas);
    canvas.restore();
    if (Fx::flash > 0.01 && Main::state != "title") { canvas.fillStyle(BLRgba32((uint32_t)std::lround(std::min(1.0, Fx::flash) * 255) << 24 | Fx::flashRGB)); canvas.fillRect(0, 0, W, H); }
  }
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
  if (Back::gpu) Back::present(renderer, dst, scale_);
  SDL_RenderTexture(renderer, frameTex, nullptr, &dst);
  // development aid: IF_GRAB=file.bmp saves what the window shows after IF_GRAB_FRAME frames (default 90) and ends
  if (const char* g = SDL_getenv("IF_GRAB")) {
    static int n = 0;
    const char* fr = SDL_getenv("IF_GRAB_FRAME");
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
  I::poll((float)dt);
  globalKeys();
  if (cur) cur->input(dt);
}
// (true when at least one step ran: only then is there something new to draw)
static bool steps(double dt) {
  acc += dt;
  int n = 0;
  while (acc >= STEP - 1e-9 && n < 6) { if (cur) cur->update(STEP); I::stepDone(); acc -= STEP; n++; }
  if (n == 6 || acc < 0) acc = 0;
  return n > 0;
}

static std::string basePath() { const char* b = SDL_GetBasePath(); return b ? b : "./"; }
static bool exists(const std::string& p) { SDL_PathInfo info; return SDL_GetPathInfo(p.c_str(), &info); }
// game data next to the program (Windows, portable), in share/ironfall/data (Linux install, Flatpak) or in the app bundle (macOS)
static std::string dataDir() {
  std::string b = basePath();
  if (exists(b + "data/fonts/PressStart2P.ttf")) return b + "data";
  if (exists(b + "../share/ironfall/data/fonts/PressStart2P.ttf")) return b + "../share/ironfall/data";
  return b + "data";
}
// settings, progress and scores: in the user's data folder, or next to the program when portable.txt lies there
static std::string prefDir() {
  std::string b = basePath();
  if (exists(b + "portable.txt")) { std::string d = b + "Ironfall-Data/"; SDL_CreateDirectory(d.c_str()); return d; }
  char* pref = SDL_GetPrefPath("wagiminator", "ironfall");
  std::string d = pref ? pref : "";
  SDL_free(pref);
  return d;
}

/* ---------- test mode: run without a window and save a picture (used to compare with the browser version) ---------- */
// --state S (title, options, controls, gameover, victory, highscores, nameentry), --level N (1-12), --boss (jump to the boss at once), --hunter (the random player aims at the boss),
// --at X,Y (put the player there, in tiles), --foe TYPE[,TYPE...] (these enemies next to the player), --weapon W, --power N, --cheat, --bot SEED (random player),
// --hold KEY@FROM-TO, --press KEY@seconds, --click X,Y@seconds, --move X,Y@seconds, --set KEY=VALUE (a setting), --seconds N, --every N, --shot file.png,
// --series SECONDS PREFIX, --scale K, --prof, --noback (without the layers that the graphics card draws in the game), --seed N, --dump FILE (one line per step),
// --song NAME, --sfx NAME@sec,..., --say NAME@sec (sound goes to the WAV file named by IF_AUDIO_WAV)
static int testMode(int argc, char** argv) {
  std::string out = "shot.png", start, song, seriesPrefix, dump, foe, weapon;
  std::vector<std::pair<std::string, double>> sfxAt;
  double seconds = 2, seriesEvery = 0, atX = -1, atY = 0;
  int every = 1, frames = 0, level = -1, power = -1;
  uint32_t botSeed = 0, seed = 0;
  bool boss = false, hunter = false;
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
    else if (a == "--level") level = std::stoi(next()) - 1;
    else if (a == "--at") { auto [x, y] = split(next(), ','); atX = std::stod(x) * T + 20; atY = std::stod(y) * T; }
    else if (a == "--foe") foe = next() + ",";
    else if (a == "--boss") boss = true;
    else if (a == "--hunter") hunter = true;
    else if (a == "--weapon") weapon = next();
    else if (a == "--power") power = std::stoi(next());
    else if (a == "--cheat") G::cheat = true;
    else if (a == "--dump") dump = next();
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
    else if (a == "--seed") seed = (uint32_t)std::stoul(next());
    else if (a == "--song") song = next();
    else if (a == "--say") { auto [n, t] = split(next(), '@'); sfxAt.push_back({"say:" + n, std::stod(t)}); }
    else if (a == "--sfx") { std::string v = next() + ","; size_t p = 0, q; while ((q = v.find(',', p)) != std::string::npos) { auto [n, t] = split(v.substr(p, q - p), '@'); sfxAt.push_back({n, std::stod(t)}); p = q + 1; } }
  }
  Main::scanlines = Store::getBool("scanlines", false); Main::shakeOn = Store::getBool("shake", true);
  testClock = 0;
  if (seed) U::seedRandom(seed);
  G::newRun(std::max(0, level));
  if (!weapon.empty()) G::run.weapon = weapon;
  if (power >= 0) G::run.power = power;
  if (level >= 0) {
    Arg a; a.stage = level;
    Main::setState("play", a);
    if (atX >= 0) { G::player.x = atX; G::player.y = atY; G::cp = {atX, atY}; }
    for (size_t p = 0, q, k = 0; (q = foe.find(',', p)) != std::string::npos; p = q + 1, k++) G::spawnEnemy(foe.substr(p, q - p), G::player.x + 220 + k * 110, G::player.y - 4);
    if (boss) G::toBoss();
  } else {
    if (start == "nameentry" || start == "gameover" || start == "victory") { Main::setState("play"); G::run.cheated = false; G::run.score = 123456; }
    Main::setState(start.empty() ? "title" : start);
  }
  if (!song.empty()) A::playSong(song);
  if (botSeed) {
    // the same random player as in the comparison script for the browser version
    auto rn = std::make_shared<U::Rng>(botSeed);
    auto st = std::make_shared<std::vector<int>>(std::vector<int>{1, 0, 0, 0, 0, 0});
    G::bot = [rn, st, hunter] {
      auto& r = *rn; auto& v = *st;
      Intent it;
      if (r() < 0.02) v[0] = r() < 0.75 ? 1 : r() < 0.5 ? -1 : 0;
      const bool j = v[1] > 0;
      if (v[1] > 0) v[1]--; else if (r() < 0.06) v[1] = (int)(r() * 30) + 3;
      if (v[2] > 0) v[2]--; else if (r() < 0.006) v[2] = (int)(r() * 40) + 1;
      if (v[3] > 0) v[3]--; else if (r() < 0.01) v[3] = (int)(r() * 60) + 1;
      if (v[4] > 0) v[4]--; else if (r() < 0.03) v[4] = (int)(r() * 90) + 10;
      if (v[5] > 0) v[5]--; else if (r() < 0.004) v[5] = (int)(r() * 60) + 10;
      it.left = v[0] < 0; it.right = v[0] > 0; it.jump = v[1] > 0; it.jumpHit = it.jump && !j; it.down = v[2] > 0; it.up = v[3] > 0; it.fire = v[4] > 0; it.beam = v[5] > 0;
      it.line = r() < 0.002; it.gyro = r() < 0.002;
      double tx, ty;
      if (hunter && G::boss && G::boss->target(tx, ty)) {
        // aims at the weak spot and wanders through the arena
        it.aimed = it.fire = true; it.beam = false; it.aim = std::atan2(ty - (G::player.y - 51), tx - G::player.x);
        if (G::player.x < G::boss->a.x0 + 120) v[0] = 1; else if (G::player.x > G::boss->a.x1 - 420) v[0] = -1;
      }
      return it;
    };
  }
  FILE* df = dump.empty() ? nullptr : std::fopen(dump.c_str(), "w");
  G::decor = !df;
  const int n = (int)std::round(seconds / STEP);
  double renderMs = 0, updateMs = 0, maxUpdate = 0, maxRender = 0;
  std::string lastState = Main::state;
  int lastStage = G::run.stage;
  for (int i = 0; i < n && running; i++) {
    const double now = i * STEP;
    testClock = now;
    for (auto& h : holds) {
      if (std::fabs(now - h.a) < STEP / 2) { I::pressed.insert(h.k); I::rep.insert(h.k); I::keys.insert(h.k); if (h.k.size() == 4 && h.k.rfind("Key", 0) == 0) I::typed.push_back(h.k.substr(3)); }
      if (std::fabs(now - h.b) < STEP / 2) I::keys.erase(h.k);
    }
    for (auto& c : clicks) if (std::fabs(now - c.at) < STEP / 2) { I::mouse.x = c.x; I::mouse.y = c.y; I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = I::Device::mouse; if (c.click) I::mouse.clicked = true; }
    for (auto& [nm, t] : sfxAt) if (std::fabs(now - t) < STEP / 2) { if (nm.rfind("say:", 0) == 0) A::say(nm.substr(4), 700, true); else A::sfx(nm); }
    auto t0 = std::chrono::steady_clock::now();
    frameInput(STEP);
    steps(STEP);
    A::pump(STEP, i == n - 1);
    if (df && G::lv) {
      const Player& p = G::player;
      double ex = 0, ey = 0, eh = 0, bx = 0, by = 0, sx = 0, sy = 0;
      std::string kinds;
      for (auto& e : G::enemies) { ex += e->x; ey += e->y; eh += e->hp; kinds += e->def->name; kinds += ' '; }
      for (auto& b : G::pb) { bx += b.x; by += b.y; }
      for (auto& b : G::eb) { sx += b.x; sy += b.y; }
      std::fprintf(df, "%d %s %u %.6f %.6f %.6f %.6f %.4f %d %.0f %.4f %.5f %.5f | %d %.5f %.5f %.4f | %d %.4f %.4f | %d %.4f %.4f | %d %d %d | %.4f %.4f %.4f %s | %s\n", i, G::phase.s, seededRng.s, p.x, p.y, p.vx, p.vy, G::run.energy, G::run.lives, G::run.score, G::time, G::cam.x, G::cam.y,
        (int)G::enemies.size(), ex, ey, eh, (int)G::pb.size(), bx, by, (int)G::eb.size(), sx, sy, (int)G::items.size(), (int)G::ambient.size(), (int)Fx::list.size(), G::boss ? G::boss->hp : 0, G::boss ? G::boss->x : 0, G::boss ? G::boss->y : 0, G::boss ? G::boss->state.s : "-", kinds.c_str());
    }
    if (Main::state != lastState || G::run.stage != lastStage) { std::printf("  %.1f s: %s -> %s   %s\n", now, lastState.c_str(), Main::state.c_str(), UI::info().c_str()); lastState = Main::state; lastStage = G::run.stage; }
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
  if (df) std::fclose(df);
  frame.write_to_file(out.c_str());
  std::printf("state %s, %s, %d frames, update %.3f ms, render %.3f ms per frame (%dx%d), longest update %.1f, render %.1f ms\n", Main::state.c_str(), UI::info().c_str(), frames, updateMs / std::max(1, n), renderMs / std::max(1, frames), frameW, frameH, maxUpdate, maxRender);
  if (Prof::on) for (auto& [k, v] : Prof::ms) std::printf("  %-16s %.3f ms per frame\n", k.c_str(), v / std::max(1, frames));
  return 0;
}

int main(int argc, char** argv) {
  bool test = false, windowed = false;
  for (int i = 1; i < argc; i++) { if (!std::strcmp(argv[i], "--test")) test = true; if (!std::strcmp(argv[i], "--window")) windowed = true; }
  SDL_SetAppMetadata("Ironfall", "1.0", "io.github.wagiminator.Ironfall");
  if (!SDL_Init(test ? 0 : SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { std::fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  clockStart = SDL_GetTicksNS() / 1e9;
  if (!test) Store::init(prefDir());
  std::string data = dataDir();
  if (!loadFonts(data + "/fonts")) std::fprintf(stderr, "fonts missing in %s/fonts\n", data.c_str());
  Main::scanlines = Store::getBool("scanlines", false); Main::shakeOn = Store::getBool("shake", true);
  if (!As::load(data + "/img")) std::fprintf(stderr, "pictures missing in %s/img\n", data.c_str());
  if (!Levels::load(data + "/maps.txt")) { std::fprintf(stderr, "maps.txt missing in %s\n", data.c_str()); return 1; }
  Enemies::init();
  UI::init();
  if (test) {
    if (SDL_getenv("IF_AUDIO_WAV")) A::init(data);
    int r = testMode(argc, argv);
    A::shutdown();
      SDL_Quit();
    return r;
  }

  bool fs = !windowed && Store::getBool("fullscreen", true);
  window = SDL_CreateWindow("Ironfall", 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (fs ? SDL_WINDOW_FULLSCREEN : 0));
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
  Main::setState("title");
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
    return 1.0 / std::min(hz, 60.f);  // the game moves in steps of 1/60 s, more pictures would only repeat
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
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET || e.type == SDL_EVENT_RENDER_TARGETS_RESET) Back::reset();
      // the graphics card was reset: its memory is gone, so make the texture again
      if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { frameW = frameH = 0; setRenderScale(scale_); }
      I::event(e, toLogical);
    }
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = (now - last) / freq;
    last = now;
    dt = even(std::max(0.0, std::min(0.25, dt)));
    frameInput(dt);
    bool fresh = steps(dt);
    A::pump(dt, false);
    // keep the screen awake (gamepad input does not reset the screen saver), except in the pause
    bool awake = !UI::paused();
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
      if (Store::getNum("renderScale", 0) < 1 && avgRender > std::max(framePeriod, STEP) * 0.7 && scale_ > 1.01) autoCap = std::max(1.0, std::ceil(scale_ * 4 - 1.01) / 4);
      renderAcc = 0; renderN = 0;
      if (loopAcc / loopN < framePeriod * 0.85) limiter = true;
      if (SDL_getenv("IF_FPS")) SDL_Log("fps %.1f, drawing %.1f ms at %dx%d, renderer %s%s", loopN / loopAcc, avgRender * 1000, frameW, frameH, SDL_GetRendererName(renderer), limiter ? ", limiter" : "");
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
  Back::reset();
  SDL_DestroyTexture(frameTex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}
