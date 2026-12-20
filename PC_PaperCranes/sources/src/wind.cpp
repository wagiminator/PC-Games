// PAPER CRANES: cranes on the wind. Paper cranes set off from the left and drift on the breeze across a painted
// valley; the players blow them home to the shrine on the hill. Together all cranes count, against each other only
// those in one's own colour.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace PC {
struct Pt { float x, y; };
struct Column { float x, w, lift; };            // rising warm air
struct Snag { float x, y, r; };                 // branches that catch cranes
struct Season {
  const char* bg; const char* song;
  std::vector<Pt> ground;                       // the top of the land, left to right
  float waterX0, waterX1, waterY;               // the river where it comes up to the land (lost there)
  Pt gate; float gateR;                         // the red gate of the shrine
  float breeze, swing;                          // the steady wind (px/s) and how much it changes
  float gusts;                                  // gusts from the hills against the cranes, per minute
  std::vector<Column> columns;
  std::vector<Snag> snags;
  float snow;                                   // snow settling on the cranes
  int particles;                                // 0 petals, 1 fireflies, 2 maple leaves, 3 snow
  const char* amb;                              // the sound of the place
};
static const Season SEASONS[4] = {
  {"spring", "wind_day", {{0, 522}, {160, 534}, {320, 540}, {480, 540}, {640, 544}, {720, 522}, {800, 492}, {880, 456}, {960, 446}, {1040, 448}, {1120, 440}, {1280, 432}},
   -1, -1, 0, {1012, 412}, 62, 36, 8, 0.6f, {{300, 90, 70}, {600, 110, 60}}, {}, 0, 0, "amb_wind"},
  {"summer", "wind_evening", {{0, 540}, {140, 546}, {160, 580}, {870, 580}, {880, 562}, {960, 472}, {1040, 412}, {1100, 398}, {1280, 396}},
   160, 870, 580, {1138, 352}, 60, 30, 6, 2.2f, {{292, 34, 120}, {465, 30, 110}, {545, 30, 115}, {650, 30, 105}, {745, 28, 100}}, {}, 0, 1, "amb_river"},
  {"autumn", "wind_day", {{0, 404}, {160, 412}, {240, 440}, {320, 470}, {400, 500}, {480, 520}, {560, 588}, {830, 588}, {880, 482}, {960, 440}, {1040, 386}, {1100, 376}, {1280, 372}},
   560, 830, 588, {1068, 352}, 56, 34, 34, 1.6f, {{720, 120, 90}}, {{330, 300, 44}, {470, 360, 40}, {985, 250, 46}, {1180, 190, 46}}, 0, 2, "amb_river"},
  {"winter", "wind_evening", {{0, 566}, {300, 570}, {420, 606}, {880, 606}, {960, 562}, {1040, 542}, {1120, 534}, {1280, 522}},
   420, 880, 606, {1112, 470}, 60, 28, 6, 0.8f, {{272, 60, 110}, {470, 54, 95}}, {}, 1, 3, "amb_wind"},
};

struct PCrane {
  float x, y, vx = 0, vy = 0;
  float phase = 0, snow = 0;
  int paper = 0, owner = -1;      // owner: player whose colour it is (against each other)
  enum { FLY, REST, SNAGGED, HOME, LOST } state = FLY;
  float t = 0, free = 0;          // time in the state, blowing on a caught crane
  float hx = 0, hy = 0;           // where it hangs at the shrine
};
struct Mote { float x, y, vx, vy, ph, s; };

struct Wind : State {
  float t = 0, mt = 0, roundT = 0;
  const float ROUND = 150;
  int players = 2;
  bool versus = false;
  const Season* S = &SEASONS[0];
  std::vector<PCrane> cranes;
  std::vector<Mote> motes;
  float spawnT = 0;
  int spawned = 0, home = 0, lost = 0, score[2] = {0, 0};
  float fx[2], fy[2], breath[2] = {1, 1};
  bool blowing[2] = {false, false}, drawing[2] = {false, false}, winded[2] = {false, false};
  float gustT = 0, gustLeft = 0, gustDir = -1, gustAmp = 0;
  U::Noise1 noise{77};
  enum { INTRO, PLAY, DONE } mode = INTRO;
  int doneSel = 0, best = 0;
  bool newBest = false;
  UI::Pause pause;
  float msgT = 0; std::string msg;
  float homeFlash = 0;
  void enter(const Arg&) override {
    players = setup.players; versus = players == 2 && setup.versus;
    S = &SEASONS[std::max(0, std::min(3, setup.season))];
    t = 0; mt = 0; roundT = 0; mode = INTRO; doneSel = 0; newBest = false;
    cranes.clear(); motes.clear();
    spawnT = 1.0f; spawned = 0; home = 0; lost = 0; score[0] = score[1] = 0;
    for (int p = 0; p < 2; p++) { fx[p] = players == 1 ? 420 : (p ? 700 : 360); fy[p] = 420; breath[p] = 1; blowing[p] = drawing[p] = winded[p] = false; }
    gustT = U::rand(6, 14); gustLeft = 0; gustAmp = 0;
    for (int i = 0; i < 70; i++) motes.push_back({U::rand(W), U::rand(H * 0.85f), 0, 0, U::rand(U::TAU), U::rand(0.6f, 1.3f)});
    pause = UI::Pause(); pause.game = WIND;
    inGame = true; pausedFlag = false;
    Main::setCursor(false);
    A::playSong(S->song, 1.0f, true);
    A::ambience(0, S->amb, S->amb == std::string("amb_river") ? 0.35f : 0.3f);
    A::ambience(1, S->particles == 2 ? "amb_wind" : "", 0.25f);
    A::ambience(2, "", 0);
    Gfx::fxClear();
    msg.clear(); msgT = 0;
    best = (int)Store::getNum("wind" + std::to_string(setup.season) + (players == 1 ? "a" : "b"), 0);
    Test::info = [this] { char s[96]; std::snprintf(s, sizeof s, "t %.0f, spawned %d, home %d, lost %d, score %d:%d", roundT, spawned, home, lost, score[0], score[1]); return std::string(s); };
  }
  void say(const std::string& s, float d = 2.2f) { msg = s; msgT = d; }
  float groundAt(float x) const {
    const auto& g = S->ground;
    if (x <= g.front().x) return g.front().y;
    for (size_t i = 1; i < g.size(); i++)
      if (x <= g[i].x) { float k = (x - g[i - 1].x) / std::max(1.f, g[i].x - g[i - 1].x); return U::lerp(g[i - 1].y, g[i].y, k); }
    return g.back().y;
  }
  bool waterAt(float x) const { return x > S->waterX0 && x < S->waterX1; }
  // the wind without the players
  void breezeAt(float x, float y, float& ax, float& ay) const {
    float base = S->breeze + S->swing * (U::fbm(noise, roundT * 0.15f) * 2 - 1) * 2.2f;
    ax = base * (0.7f + 0.3f * (1 - y / H));  // a little stronger high up
    ay = std::sin(x * 0.01f + roundT * 0.7f) * 6;
    // a gust from the hills, against the cranes
    if (gustLeft > 0) { float k = std::sin(U::PI * U::clamp(1 - gustLeft / 2.4f, 0, 1)); ax += gustDir * gustAmp * k; ay += 18 * k; }
    // rising warm air
    for (auto& c : S->columns) {
      float d = std::fabs(x - c.x) / c.w;
      if (d < 1 && y < groundAt(x)) ay -= c.lift * (1 - d * d) * (0.8f + 0.2f * std::sin(roundT * 2 + c.x));
    }
  }
  void input(double) override {
    if (mode == DONE) { doneInput(); return; }
    if (pausedFlag) {
      int r = pause.input();
      if (r == 1) { pausedFlag = false; A::ambience(0, S->amb, 0.3f); }
      if (r == 3) { pausedFlag = false; leave("title"); }
      return;
    }
    if (mode == INTRO) {
      if (mt > 0.6f && (anyGo() || Test::autoplay)) { mode = PLAY; mt = 0; A::sfx("whistle", 0.6f); }
      if (I::hit("back")) leave("title");
      return;
    }
    if (anyStart()) { pausedFlag = true; pause.sel = 0; pause.help = false; A::sfx("back"); A::ambience(2, "", 0); }
  }
  void leave(const std::string& to) {
    inGame = false; pausedFlag = false;
    A::ambience(0, "", 0); A::ambience(1, "", 0); A::ambience(2, "", 0);
    if (to == "title") A::stopMusic(0.8f);
    Main::setState(to);
  }
  void spawn() {
    PCrane c;
    c.x = -24; c.y = U::rand(130, std::min(380.f, groundAt(0) - 120));
    c.vx = U::rand(60, 95); c.vy = U::rand(-25, 10);
    c.phase = U::rand(1);
    if (versus) { c.owner = spawned % 2; c.paper = c.owner ? 0 : 3; }
    else c.paper = U::randi(0, Senbazuru::unlocked() - 1);
    cranes.push_back(c);
    spawned++;
    A::sfx("launch", 0.35f, -0.8f);
  }
  // test mode: each finger keeps the lowest crane of its half flying towards the gate
  Ctrl autoCtrl(int p) {
    Ctrl c;
    PCrane* tgt = nullptr; float worst = -1e9;
    for (auto& k : cranes) {
      if (k.state != PCrane::FLY && k.state != PCrane::REST && k.state != PCrane::SNAGGED) continue;
      if (players == 2 && ((k.x < W / 2) != (p == 0))) continue;
      // how far below the straight line to the gate it is
      float want = U::lerp(260, S->gate.y - 20, U::clamp(k.x / S->gate.x, 0, 1));
      float score = k.y - want + (k.state != PCrane::FLY ? 200 : 0);
      if (score > worst) { worst = score; tgt = &k; }
    }
    if (!tgt) return c;
    float wantY = U::lerp(260, S->gate.y - 20, U::clamp(tgt->x / S->gate.x, 0, 1));
    float tx = tgt->x - 50, ty = tgt->y + 60;
    if (tgt->x > S->gate.x - 60) { tx = tgt->x - 70; ty = tgt->y + (tgt->y > S->gate.y ? 50 : -40); }
    float dx = tx - fx[p], dy = ty - fy[p], d = std::hypot(dx, dy);
    if (d > 4) { c.ax = U::clamp(dx / 40, -1, 1); c.ay = U::clamp(dy / 40, -1, 1); }
    c.act = d < 60 && (tgt->y > wantY - 10 || tgt->state != PCrane::FLY || tgt->vx < 20) && breath[p] > 0.15f;
    return c;
  }
  void update(double dtd) override {
    float dt = (float)dtd;
    t += dt; mt += dt;
    if (msgT > 0) msgT -= dt;
    if (homeFlash > 0) homeFlash -= dt;
    Gfx::fxUpdate(dt, S->breeze);
    if (pausedFlag) return;
    float bx, by;
    breezeAt(W / 2, 300, bx, by);
    // the air motes drift with the wind (and the players' breath)
    for (auto& m : motes) {
      float ax, ay; breezeAt(m.x, m.y, ax, ay);
      addPlayers(m.x, m.y, ax, ay, 0.6f);
      float fall = S->particles == 3 ? 36 : S->particles == 0 ? 18 : S->particles == 2 ? 30 : -4;
      m.vx += (ax - m.vx) * 1.2f * dt; m.vy += (ay + fall - m.vy) * 1.2f * dt;
      m.x += m.vx * dt + std::sin(t * 1.3f + m.ph) * 10 * dt; m.y += m.vy * dt + std::cos(t * 1.1f + m.ph) * 8 * dt;
      m.ph += dt;
      if (m.x > W + 20) m.x = -20;
      if (m.x < -20) m.x = W + 20;
      if (m.y > (S->particles == 1 ? H : groundAt(m.x) + 40) || m.y < -30) { m.y = S->particles == 1 ? U::rand(380, 640) : -10; m.x = U::rand(W); }
    }
    if (mode == INTRO) return;
    if (mode == PLAY) roundT += dt;
    // gusts
    if (mode == PLAY && S->gusts > 0) {
      gustT -= dt;
      if (gustT <= 0) { gustLeft = 2.4f; gustDir = -1; gustAmp = U::rand(70, 120) * (S->particles == 2 ? 1.3f : 1); gustT = U::rand(0.6f, 1.4f) * 60 / S->gusts; A::sfx("gust", 0.6f, 0.6f); }
    }
    if (gustLeft > 0) gustLeft -= dt;
    // the players
    bool anyBlow = false;
    for (int p = 0; p < players; p++) {
      Ctrl c = Test::autoplay ? autoCtrl(p) : readCtrl(p, players);
      if (c.mouse && I::mouse.moved) { fx[p] = c.mx; fy[p] = c.my; }
      fx[p] = U::clamp(fx[p] + c.ax * 460 * dt, 10, W - 10);
      fy[p] = U::clamp(fy[p] + c.ay * 460 * dt, 10, H - 10);
      bool want = c.act && mode == PLAY;
      if (winded[p] && breath[p] > 0.3f) winded[p] = false;
      blowing[p] = want && !winded[p] && breath[p] > 0;
      drawing[p] = c.alt && !blowing[p] && mode == PLAY;
      if (blowing[p]) { breath[p] -= 0.42f * dt; if (breath[p] <= 0) { breath[p] = 0; winded[p] = true; A::sfx("bump", 0.3f); } }
      else breath[p] = std::min(1.f, breath[p] + (drawing[p] ? 0.12f : 0.3f) * dt);
      if (drawing[p]) breath[p] = std::max(0.f, breath[p] - 0.0f);
      anyBlow |= blowing[p];
    }
    A::ambience(2, "amb_blow", anyBlow ? 0.45f : 0);
    // spawning
    if (mode == PLAY && roundT < ROUND) {
      spawnT -= dt;
      if (spawnT <= 0) { spawn(); spawnT = U::lerp(3.4f, 2.1f, roundT / ROUND) * U::rand(0.8f, 1.2f); }
    }
    // the cranes
    for (auto& k : cranes) stepCrane(k, dt);
    // finished?
    if (mode == PLAY && roundT >= ROUND) {
      bool busy = false;
      for (auto& k : cranes) if (k.state == PCrane::FLY || k.state == PCrane::SNAGGED) busy = true;
      if (!busy || roundT > ROUND + 14) finish();
    }
  }
  // the air the players push or draw at (x, y)
  void addPlayers(float x, float y, float& ax, float& ay, float k) const {
    for (int p = 0; p < players; p++) {
      if (!blowing[p] && !drawing[p]) continue;
      float dx = x - fx[p], dy = y - fy[p], d = std::hypot(dx, dy);
      const float R = 160;
      if (d > R || d < 1) continue;
      float s = (blowing[p] ? 460 : -170) * (1 - d / R) * k;
      ax += dx / d * s; ay += dy / d * s;
    }
  }
  void stepCrane(PCrane& k, float dt) {
    k.t += dt;
    if (k.state == PCrane::HOME) {
      // flutters to its place on the garland at the shrine
      k.x += (k.hx - k.x) * 3 * dt; k.y += (k.hy - k.y) * 3 * dt; k.phase += dt * 0.5f;
      return;
    }
    if (k.state == PCrane::LOST) { k.x += (waterAt(k.x) ? 40 : 0) * dt; k.vy += 10 * dt; k.y += k.vy * dt * 0.1f; return; }
    float ax, ay;
    breezeAt(k.x, k.y, ax, ay);
    float before = ax * 0 + ay;
    addPlayers(k.x, k.y, ax, ay, 1);
    float push = std::hypot(ax - before * 0, ay - before);
    if (k.state == PCrane::SNAGGED) {
      // blowing on it shakes it free
      float blown = 0;
      for (int p = 0; p < players; p++) if (blowing[p] && std::hypot(k.x - fx[p], k.y - fy[p]) < 160) blown = 1;
      k.free += blown * dt;
      if (k.free > 0.45f) { k.state = PCrane::FLY; k.t = 0; k.vx = 40; k.vy = -60; A::sfx("rustle", 0.5f); }
      else if (k.t > 14) { k.state = PCrane::FLY; k.t = 0; k.vy = 30; }
      return;
    }
    if (k.state == PCrane::REST) {
      // blown up again with a strong enough push from below
      if (ay < -120) { k.state = PCrane::FLY; k.t = 0; k.vy = -90; k.vx = std::max(20.f, ax * 0.3f); A::sfx("launch", 0.3f); }
      return;
    }
    // flying: the crane goes with the air and sinks a little (more with snow on it)
    float sink = 34 + k.snow * 62;
    float rate = 1.3f;
    k.vx += (ax - k.vx) * rate * dt;
    k.vy += (ay + sink - k.vy) * rate * dt;
    k.x += k.vx * dt;
    k.y += k.vy * dt + std::sin(k.t * 3 + k.phase * 6) * 10 * dt;
    k.phase += dt * (0.9f + std::max(0.f, -k.vy) / 120 + push / 900);
    if (S->snow > 0) {
      k.snow = std::min(1.f, k.snow + 0.028f * dt);
      for (int p = 0; p < players; p++) if (blowing[p] && std::hypot(k.x - fx[p], k.y - fy[p]) < 160) k.snow = std::max(0.f, k.snow - 0.7f * dt);
    }
    if (k.y < 16) { k.y = 16; k.vy = std::max(k.vy, 0.f); }
    // home?
    if (std::hypot(k.x - S->gate.x, k.y - S->gate.y) < S->gateR) { goHome(k); return; }
    // branches
    for (auto& s : S->snags)
      if (std::hypot(k.x - s.x, k.y - s.y) < s.r && k.t > 0.6f) { k.state = PCrane::SNAGGED; k.t = 0; k.free = 0; A::sfx("snag", 0.5f); return; }
    // land, water, out of the picture
    float g = groundAt(k.x);
    if (k.y > g - 6) {
      if (waterAt(k.x)) { k.state = PCrane::LOST; k.t = 0; k.vy = 0; k.y = g - 4; lost++; A::sfx("splash", 0.55f); Gfx::burst(k.x, g - 4, Rgb(200, 220, 240), 10, 60); return; }
      k.state = PCrane::REST; k.t = 0; k.y = g - 6; k.vx = k.vy = 0; A::sfx("land", 0.4f);
    }
    if (k.x < -40 || k.x > W + 40) { k.state = PCrane::LOST; k.t = 0; lost++; A::sfx("lost", 0.4f); }
  }
  void goHome(PCrane& k) {
    k.state = PCrane::HOME; k.t = 0;
    int n = home;
    home++;
    if (k.owner >= 0) score[k.owner]++;
    // they hang in strings under the beam of the gate, eight to a string
    int col = n / 8, row = n % 8;
    int cols = 7;
    float cx = (col % cols - (cols - 1) / 2.f) * 9.5f;
    k.hx = S->gate.x + cx; k.hy = S->gate.y - S->gateR * 0.5f + row * 9.f + (col / cols) * 4;
    A::sfx("home", 0.6f, 0.7f, U::rand(0.95f, 1.06f));
    Gfx::burst(k.x, k.y, Rgb(255, 214, 140), 14, 90);
    homeFlash = 0.6f;
  }
  void finish() {
    mode = DONE; mt = 0; doneSel = 0;
    A::ambience(2, "", 0);
    std::string key = "wind" + std::to_string(setup.season) + (players == 1 ? "a" : "b");
    if (!versus && home > best) { Store::set(key, (double)home); newBest = best > 0 || home > 0; best = home; }
    Store::set("carried", Store::getNum("carried", 0) + home);
    A::sfx("solved", 0.6f);
  }
  void doneInput() {
    if (mt < 1.6f) return;
    int c = UI::choice(doneSel, 2, W / 2 - 330, 604, 320, 56, 20, true);
    if (Test::autoplay && mt > 4) c = 1;
    if (c < 0) return;
    inGame = false;
    A::ambience(0, "", 0); A::ambience(1, "", 0); A::ambience(2, "", 0);
    if (c == 0) reward(home, "wind");
    else { A::stopMusic(0.8f); reward(home, "title"); }
  }

  /* ---------- drawing ---------- */
  void drawColumns(Canvas& ctx) {
    for (auto& c : S->columns) {
      float top = 60, bottom = groundAt(c.x);
      for (int i = 0; i < 4; i++) {
        float x = c.x + (i - 1.5f) * c.w * 0.4f;
        ctx.strokeStyle(rgba(255, 226, 150, 0.12f)); ctx.lineWidth(3);
        ctx.beginPath();
        for (float y = bottom; y > top; y -= 12) {
          float xx = x + std::sin(y * 0.04f + t * 3 + i) * 6;
          if (y == bottom) ctx.moveTo(xx, y); else ctx.lineTo(xx, y);
        }
        ctx.stroke();
      }
    }
  }
  void drawMotes(Canvas& ctx) {
    for (auto& m : motes) {
      switch (S->particles) {
        case 0: ctx.save(); ctx.translate(m.x, m.y); ctx.rotate(m.ph); ctx.scale(1, 0.5 + 0.5 * std::sin(m.ph * 2));
                ctx.fillStyle(rgba(255, 210, 222, 0.85f)); ctx.beginPath(); ctx.ellipse(0, 0, 4 * m.s, 2.6 * m.s, 0, 0, U::TAU); ctx.fill(); ctx.restore(); break;
        case 1: { float a = 0.5f + 0.5f * std::sin(t * 3 + m.ph * 5); ctx.save(); ctx.comp(Comp::Lighter); Gfx::glow(ctx, m.x, m.y, 9 * m.s, Rgb(220, 255, 140), 0.55f * a); ctx.restore(); break; }
        case 2: ctx.save(); ctx.translate(m.x, m.y); ctx.rotate(m.ph * 2); ctx.scale(1, 0.4 + 0.6 * std::fabs(std::sin(m.ph * 1.7)));
                ctx.fillStyle(((int)(m.s * 10) % 2) ? rgba(222, 92, 40, 0.9f) : rgba(240, 170, 50, 0.9f));
                ctx.beginPath(); for (int i = 0; i < 10; i++) { float a = i * U::TAU / 10, r = (i % 2 ? 2.5f : 6.f) * m.s; if (!i) ctx.moveTo(std::cos(a) * r, std::sin(a) * r); else ctx.lineTo(std::cos(a) * r, std::sin(a) * r); } ctx.closePath(); ctx.fill();
                ctx.restore(); break;
        case 3: ctx.fillStyle(rgba(255, 255, 255, 0.85f)); ctx.beginPath(); ctx.arc(m.x, m.y, 2.2 * m.s, 0, U::TAU); ctx.fill(); break;
      }
    }
  }
  void drawCrane(Canvas& ctx, const PCrane& k) {
    if (k.state == PCrane::LOST) {
      float a = std::max(0.f, 1 - k.t / 1.5f);
      if (a > 0) Gfx::paperCrane(ctx, k.x, k.y, 30, k.paper, 0.25f, 1, 0.3f, a);
      return;
    }
    if (k.state == PCrane::HOME) {
      float s = U::lerp(54, 15, U::clamp(k.t / 1.2f, 0, 1));
      Gfx::paperCrane(ctx, k.x, k.y, s, k.paper, k.t < 1.2f ? k.phase : 0.25f, 1, 0, 1);
      return;
    }
    float tilt = k.state == PCrane::FLY ? U::clamp(std::atan2(k.vy, std::max(30.f, std::fabs(k.vx))) * 0.6f, -0.5f, 0.5f) : 0;
    float dir = k.vx < -15 ? -1 : 1;
    float flap = k.state == PCrane::FLY ? k.phase : k.state == PCrane::REST ? 0.25f : 0.1f + 0.08f * std::sin(t * 12);
    float x = k.x, y = k.y;
    if (k.state == PCrane::SNAGGED) { x += std::sin(t * 18) * 1.5f; }
    if (k.owner >= 0) {
      Rgb c = UI::playerColour(k.owner);
      ctx.save(); ctx.comp(Comp::Lighter); Gfx::glow(ctx, x, y, 34, c, 0.28f); ctx.restore();
    }
    Gfx::paperCrane(ctx, x, y, k.state == PCrane::REST ? 44 : 54, k.paper, flap, dir, tilt * dir);
    if (k.snow > 0.05f) {
      ctx.fillStyle(rgba(255, 255, 255, 0.9f * std::min(1.f, k.snow * 1.4f)));
      ctx.beginPath(); ctx.ellipse(x, y - 4, 4 + 9 * k.snow, 2 + 3 * k.snow, 0, 0, U::TAU); ctx.fill();
      ctx.beginPath(); ctx.ellipse(x - 10, y - 9, 2 + 4 * k.snow, 1.5f + 2 * k.snow, -0.6, 0, U::TAU); ctx.fill();
    }
  }
  void drawFinger(Canvas& ctx, int p) {
    float x = fx[p], y = fy[p];
    Rgb c = UI::playerColour(p);
    if (blowing[p]) {
      // rings of air going out
      for (int i = 0; i < 3; i++) {
        float k = std::fmod(t * 2.2f + i / 3.f, 1.f);
        ctx.strokeStyle(rgba(255, 255, 255, 0.35f * (1 - k))); ctx.lineWidth(2);
        ctx.beginPath(); ctx.arc(x, y, 20 + k * 140, 0, U::TAU); ctx.stroke();
      }
    } else if (drawing[p]) {
      for (int i = 0; i < 2; i++) {
        float k = 1 - std::fmod(t * 1.5f + i / 2.f, 1.f);
        ctx.strokeStyle(rgba(c.r, c.g, c.b, 0.3f * (1 - k))); ctx.lineWidth(2);
        ctx.beginPath(); ctx.arc(x, y, 20 + k * 120, 0, U::TAU); ctx.stroke();
      }
    }
    UI::finger(ctx, x, y, p, blowing[p]);
    // the breath: an arc around the fingertip
    ctx.strokeStyle(rgba(40, 30, 20, 0.5f)); ctx.lineWidth(6); ctx.lineCap(BL_STROKE_CAP_ROUND);
    ctx.beginPath(); ctx.arc(x, y, 24, -U::PI / 2, -U::PI / 2 + U::TAU * std::max(0.01f, breath[p])); ctx.stroke();
    ctx.strokeStyle(winded[p] ? rgba(255, 140, 120, 0.95f) : rgba(c.r, c.g, c.b, 0.95f)); ctx.lineWidth(3); ctx.stroke();
  }
  void draw(Canvas& ctx) override {
    Gfx::scenery(ctx, S->bg, t, 0, false);
    drawColumns(ctx);
    // the gate glows softly
    ctx.save(); ctx.comp(Comp::Lighter);
    Gfx::glow(ctx, S->gate.x, S->gate.y, S->gateR * 1.5f, Rgb(255, 200, 130), 0.18f + 0.06f * std::sin(t * 2) + homeFlash * 0.4f);
    ctx.restore();
    // a gust: streaks of air
    if (gustLeft > 0) {
      float k = std::sin(U::PI * U::clamp(1 - gustLeft / 2.4f, 0, 1));
      for (int i = 0; i < 14; i++) {
        float y = 80 + i * 34 + std::sin(i * 3.1f) * 14, x = std::fmod(W - (t * 520 + i * 173), W + 300) - 150;
        ctx.strokeStyle(rgba(255, 255, 255, 0.28f * k)); ctx.lineWidth(2);
        ctx.beginPath(); ctx.moveTo(x, y); ctx.quadraticCurveTo(x + 60, y - 6, x + 130, y); ctx.stroke();
      }
    }
    for (auto& k : cranes) if (k.state == PCrane::HOME && k.t > 1.2f) drawCrane(ctx, k);
    for (auto& k : cranes) if (!(k.state == PCrane::HOME && k.t > 1.2f)) drawCrane(ctx, k);
    drawMotes(ctx);
    Gfx::fxDraw(ctx);
    if (mode == PLAY) for (int p = 0; p < players; p++) drawFinger(ctx, p);
    // the score and the time
    if (mode != INTRO) {
      float left = std::max(0.f, ROUND - roundT);
      char tm[16]; std::snprintf(tm, sizeof tm, "%d:%02d", (int)left / 60, (int)left % 60);
      UI::panel(ctx, W / 2 - 170, 12, 340, 50, 0.45f);
      if (versus) {
        UI::text(ctx, std::to_string(score[0]), W / 2 - 110, 37, 28, Gfx::hex(UI::playerColour(0)).c_str(), Align::Center, 800);
        UI::text(ctx, tm, W / 2, 37, 24, "#ffffff", Align::Center, 800);
        UI::text(ctx, std::to_string(score[1]), W / 2 + 110, 37, 28, Gfx::hex(UI::playerColour(1)).c_str(), Align::Center, 800);
      } else {
        UI::text(ctx, "home " + std::to_string(home), W / 2 - 90, 37, 24, "#ffe8b0", Align::Center, 800);
        UI::text(ctx, tm, W / 2 + 90, 37, 24, "#ffffff", Align::Center, 800);
      }
    }
    if (mode == INTRO) {
      static const char* SN[4] = {"Spring", "Summer Evening", "Autumn Wind", "Winter"};
      UI::panel(ctx, W / 2 - 380, 230, 760, 200, 0.72f);
      UI::title(ctx, SN[setup.season], W / 2, 276, 46);
      UI::wrap(ctx, versus ? "Orange cranes count for player 1, blue ones for player 2. Hold the button to blow – everything near your fingertip is pushed away; the ring is your breath. Bring them to the red gate."
                           : "Hold the button to blow: everything near your fingertip is pushed away – blow from below to lift a crane, from behind to push it on. The ring is your breath. Bring the cranes to the red gate on the hill.",
               W / 2, 326, 700, 25, 18, "#f4ead8", Align::Center);
      if (mt > 0.6f) UI::text(ctx, "press a button to begin", W / 2, 408, 17, "#ffe0a8", Align::Center, 800);
    }
    if (msgT > 0 && !msg.empty()) UI::text(ctx, msg, W / 2, 96, 22, "#ffffff", Align::Center, 800);
    if (mode == DONE) drawDone(ctx);
    if (pausedFlag) pause.draw(ctx, t, "BLOW ON");
  }
  void drawDone(Canvas& ctx) {
    float a = std::min(1.f, mt / 0.8f);
    ctx.save(); ctx.globalAlpha(a);
    ctx.fillStyle(rgba(18, 14, 10, 0.45f)); ctx.fillRect(0, 0, W, H);
    UI::panel(ctx, W / 2 - 420, 150, 840, 530, 0.72f);
    if (versus) {
      int w = score[0] > score[1] ? 0 : score[1] > score[0] ? 1 : -1;
      UI::title(ctx, w < 0 ? "A draw!" : UI::playerName(w) + " wins!", W / 2, 210, 54);
      for (int i = 0; i < 2; i++) {
        float x = W / 2 + (i ? 180 : -180);
        Gfx::paperCrane(ctx, x, 320, 110, i ? 0 : 3, t * 0.8f + i * 0.4f, i ? -1 : 1);
        UI::text(ctx, UI::playerName(i), x, 400, 22, Gfx::hex(UI::playerColour(i)).c_str(), Align::Center, 800);
        UI::text(ctx, std::to_string(score[i]) + (score[i] == 1 ? " crane" : " cranes"), x, 440, 26, "#ffffff", Align::Center, 800);
      }
    } else {
      UI::title(ctx, home >= 35 ? "A wonderful flight!" : home >= 20 ? "Well carried!" : "Home at last", W / 2, 210, 54);
      Gfx::paperCrane(ctx, W / 2, 320, 140, 1, t * 0.8f, 1);
      UI::text(ctx, std::to_string(home) + (home == 1 ? " crane" : " cranes") + " brought home", W / 2, 420, 30, "#ffffff", Align::Center, 800);
      UI::text(ctx, newBest ? "a new best for this season!" : "best: " + std::to_string(best), W / 2, 460, 19, newBest ? "#ffd86b" : "#e6dccb", Align::Center, 800);
    }
    UI::text(ctx, std::to_string(lost) + " drifted away", W / 2, 500, 17, "#d8cfbe", Align::Center, 700);
    UI::text(ctx, "+" + std::to_string(home) + (home == 1 ? " crane" : " cranes") + " for the string  ·  " + std::to_string(std::min(1000, Senbazuru::onString() + home)) + " of 1000", W / 2, 550, 19, "#ffe0a8", Align::Center, 800);
    ctx.restore();
    if (mt > 1.6f) UI::choiceDraw(ctx, doneSel, {"FLY AGAIN", "MAIN MENU"}, W / 2 - 330, 604, 320, 56, 20, mt, true);
  }
};

void initWind() { registerState("wind", new Wind()); }
}  // namespace PC
