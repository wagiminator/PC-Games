// ALL AS USUAL: a visit. They read, look up and remember what they saw last; the burglar only has one long arm and a crate of rubbish.
#include <algorithm>
#include <cmath>
#include <vector>
#include "arm.h"
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace AU {
using namespace UI;
Loot result; Job job;
int ease = 1;
namespace Test { int level = 0, seed = 0, day = 0; bool autoplay = false; std::function<std::string()> info; }
std::string money(int n) { std::string s = U::fmt(n); return s + (english ? " pounds" : " Mark"); }

namespace {
constexpr float HX = 640, HY = 236, LX = 640, LY = 622, TRAY = 630;   // where the hand rests below the window frame, where the chair stands, top of the crate
constexpr float BX = 512, BY = 606;                                    // the parrot's perch
enum Mood { READ, TELL, LOOK, TURN, NAP, GO, AWAY, BACK, SCREAM };
struct Puff { float x, y, t; std::string s; const char* col; float size; };
enum { B_LEAVE = 1, B_RESUME, B_QUIT, PROP = 100 };
struct L { const char *id, *en, *de; };
// what they say: always, wrong, usual, thief, tea; and one line each for some of the treasures
const L SAYS[HOMES][5] = {
  {{"always", "Has that always been like this?", "War das schon immer so?"}, {"wrong", "Something is not right here.", "Da stimmt doch was nicht."}, {"usual", "There we are. All as usual.", "Na also. Alles wie immer."}, {"thief", "Burglars! Stop thief!", "Einbrecher! Haltet den Dieb!"}, {"tea", "Right, time for a nice cup of tea.", "So, jetzt erst mal ein Tässchen Tee."}},
  {{"always", "Has it always looked like that?", "Hat das schon immer so ausgesehen?"}, {"wrong", "Something smells fishy on board.", "Da ist doch was faul an Bord."}, {"usual", "There. All shipshape.", "Na bitte. Alles klar Schiff."}, {"thief", "Mutiny! Stop thief!", "Meuterei! Haltet den Dieb!"}, {"tea", "Time for a stiff grog.", "Zeit für einen steifen Grog."}},
  {{"always", "Was that always standing there?", "Stand das schon immer da?"}, {"wrong", "That is not in the catalogue.", "Das steht so nicht im Katalog."}, {"usual", "All quiet. All as usual.", "Alles ruhig. Alles wie immer."}, {"thief", "Alarm! Alarm! Stop thief!", "Alarm! Alarm! Haltet den Dieb!"}, {"tea", "Time for a cheese sandwich.", "Zeit für ein Käsebrot."}},
  {{"always", "Was that blue always quite so blue?", "War dieses Blau schon immer so blau?"}, {"wrong", "The light is all wrong.", "Das Licht stimmt nicht."}, {"usual", "Divine! All as usual.", "Herrlich! Alles wie immer."}, {"thief", "A thief! A philistine! Stop him!", "Ein Dieb! Ein Banause! Haltet ihn!"}, {"tea", "I need a milky coffee.", "Ich brauche einen Milchkaffee."}}};
const L OWN[HOMES][8] = {
  {{"clock", "That clock is running slow.", "Die Uhr geht ja nach."}, {"portrait", "Humphrey, you have put on weight.", "Karl-Heinz, du hast zugenommen."}, {"vase", "I am sure that pattern was smaller.", "Das Muster war doch mal kleiner."}, {"gram", "The record must be scratched.", "Die Platte hat einen Sprung."}, {"candle", "Now who blew out the candles?", "Wer hat denn die Kerzen ausgeblasen?"}, {"egg", "That egg is still perfectly good.", "Das Ei ist ja noch gut."}, {"bust", "That composer needs a haircut.", "Der Komponist braucht einen Friseur."}, {"lamp", "I really ought to dust in here.", "Ich müsste mal wieder Staub wischen."}},
  {{}, {"a", "That mermaid has put on weight.", "Die Meerjungfrau hat zugelegt."}, {"b", "My ship is listing.", "Mein Schiff hat Schlagseite."}, {}, {}, {}, {"c", "That pearl used to be rounder.", "Die Perle war auch schon mal runder."}, {}},
  {{"b", "That armour sounds a bit tinny.", "Die Rüstung klappert so blechern."}, {"a", "His Majesty looks rather woolly tonight.", "Seine Majestät sieht heute so wollig aus."}, {}, {}, {"c", "That dinosaur smells of breakfast.", "Der Saurier riecht nach Frühstück."}, {}, {}, {"d", "Did that mummy just wink?", "Hat die Mumie gerade gezwinkert?"}},
  {{}, {"d", "Modern art! Who made this?", "Moderne Kunst! Von wem ist das?"}, {"b", "My dancer looks so crispy today.", "Meine Tänzerin wirkt heute so knusprig."}, {"c", "That radio plays nothing but crumbs.", "Das Radio spielt nur noch Krümel."}, {"a", "Those sunflowers smell of breakfast.", "Die Sonnenblumen riechen nach Frühstück."}, {}, {}, {}}};

struct Visit : State {
  const Home* at = &HOME[0]; int base = 0; float day = 240;
  int there[SLOTS], memory[SLOTS]; float seen[SLOTS], tilt[SLOTS], spin[SLOTS]; bool crate[THINGS]; int held = NONE, from = -1, want = NONE;   // things by their number, the crate by the place in the home's own list
  float hx = HX, hy = HY, speed = 0, t = 0, clock = 0, busy = 0, snap = 0; bool paused = false, over = false, putBack = false, creep = false; Arm limb;
  Mood mood = READ; float mt = 0, len = 6, wx = LX; int side = 0, looks = 0, step = 0, lastBreak = 0, focusOn = -1; float dwell = 0; bool groggy = false, judged = false, stirred = false, noticed = false; std::vector<int> foci; float suspicion = 0, spotted = 0, still = 0, glee = 0, snore = 0; bool scared = false; int passed = 0;
  int bird = -1; float birdT = 0, birdLen = 4, birdFast = 0, squawk = 0, rest = 0; bool trusted = true, called = false;
  std::string say; float sayT = 0; std::vector<Puff> puffs; int learnt = 0; float tipT = 0, ruleT = 0; uint32_t rnd = 1; int moved = 0; Img night;
  float R() { rnd = rnd * 1664525u + 1013904223u; return (rnd >> 8) / 16777216.f; }
  float threshold() const { const float v[3] = {0.50f, 0.42f, 0.35f}; return v[ease] - job.sharper + (groggy ? 0.12f : 0); }
  static bool left(int s) { return s < 4; }
  const Slot& slot(int s) const { return at->slot[s]; }
  float standing(int s) const { return THING[there[s] == NONE ? base + s : there[s]].h; }
  void grip(int s, float& x, float& y) const { x = slot(s).x; float h = standing(s); y = slot(s).kind == WALL ? slot(s).y + 60 : slot(s).y - h * (slot(s).kind == TALL ? 0.55f : 0.72f); }
  bool band() const { return there[3] == base + 3; }            // the thing that makes the music is still there

  void enter(const Arg&) override {
    tidy(); at = &HOME[home]; base = home * THINGS; day = job.day; rnd = Test::seed ? Test::seed * 7919u + 1 : job.daily ? job.seed * 7919u + 1 : (uint32_t)(SDL_GetTicksNS() >> 10) | 1;
    for (int i = 0; i < SLOTS; i++) { there[i] = memory[i] = base + i; seen[i] = 20 * R(); tilt[i] = spin[i] = 0; } for (int i = 0; i < THINGS; i++) crate[i] = i >= SLOTS && !(job.missing >> (i - SLOTS) & 1);
    held = want = NONE; from = -1; hx = HX; hy = HY; clock = busy = snap = suspicion = spotted = glee = still = speed = 0; paused = over = groggy = putBack = scared = noticed = called = false; tipT = 0; looks = lastBreak = moved = 0; puffs.clear(); say.clear(); sayT = 0; learnt = (int)Store::getNum("learnt", 0); ruleT = home && learnt >= 3 ? 12 : 0;
    bird = -1; birdT = birdFast = squawk = rest = 0; birdLen = 4; trusted = true; limb = Arm(); side = -1;
    result = Loot(); go(READ, 9); A::music("", 0); A::band(at->tune); focus(-1);
    switch (Test::level) { case 1: go(NAP, 9); break; case 2: go(GO, 9); wx = LX + 20; tell(4, 9); break; case 3: go(BACK, 9); wx = 1370; passed = 0; break; case 4: there[1] = fake(home, 1, 1); there[2] = NONE; choose(-1); go(LOOK, 99); break; case 5: suspicion = 1; break; case 6: finish(true); break; case 7: finish(false); break; case 8: for (int i = 0; i < SLOTS; i++) there[i] = fake(home, i, 1); result.count = 8; for (int i = 0; i < SLOTS; i++) result.money += THING[base + i].price; finish(false); break; case 9: choose(1); go(LOOK, 99); break; case 10: squawk = 9; break; }
    for (int i = 0; i < THINGS; i++) differs(base + i, base + (i ? 0 : 1));        // looks at all pictures now, not in the middle of the visit
  }
  void go(Mood m, float l) { mood = m; mt = 0; len = l; if (m == READ) { stirred = false; focusOn = -1; } }
  void line(const char* id, const std::string& s, float sec = 2.4f) { say = s; sayT = sec; if (id) A::voice(std::string(at->who) + "/" + id); }
  void tell(int which, float sec = 2.8f) { const L& l = SAYS[home][which]; line(l.id, english ? l.en : l.de, sec); }
  void gasp(const char* id) { A::voice(std::string(at->who) + "/" + id); }
  void puff(float x, float y, const std::string& s, const char* col, float size = 24) { puffs.push_back({x, y, 0, s, col, size}); }

  /* ---------- the one in the chair ---------- */
  float reading() { const float b[3] = {8.6f, 7.2f, 5.8f}; return b[ease] * (0.72f + 0.56f * R()) * (1 - 0.25f * clock / day); }
  float strike = 1; void count(bool l) { int n = 0; for (int i = 0; i < SLOTS; i++) n += left(i) == l && there[i] != memory[i]; strike = 1 + 0.35f * std::max(0, n - 1); }   // taken when the glance begins
  void choose(int s) {                                         // what they look at on this side: what they have not seen for longest
    side = s; count(s < 0); foci.clear(); std::vector<std::pair<float, int>> v; for (int i = 0; i < SLOTS; i++) if (left(i) == (s < 0)) v.push_back({-seen[i] * (0.6f + 0.8f * R()), i}); std::sort(v.begin(), v.end()); int n = 2 + (R() < 0.35f + 0.2f * ease); for (int i = 0; i < n; i++) foci.push_back(v[i].second);
    std::sort(foci.begin(), foci.end(), [&](int a, int b) { return s < 0 ? slot(a).x > slot(b).x : slot(a).x < slot(b).x; }); step = 0; dwell = 0; judged = false; focusOn = foci[0];
  }
  float crowd(int s, int now) const {                          // how much the change strikes them: several new things on one side at once are more than the sum
    float d = differs(memory[s], now); int n = 0; for (int i = 0; i < SLOTS; i++) n += i != s && left(i) == left(s) && there[i] != memory[i]; return U::clamp(d * (1 + 0.35f * std::min(n, 3)), 0, 1);
  }
  void judge(int s) {
    seen[s] = 0; float plain = differs(memory[s], there[s]), d = U::clamp(plain * strike, 0, 1), T0 = threshold(); int now = there[s]; if (d < 0.02f) return; float x, y; grip(s, x, y); y = std::max(90.f, y - standing(s) * 0.4f);
    if (d < T0) { memory[s] = now; moved++; if (now != NONE && !isGem(now)) Store::set("sold" + std::to_string(now), 1.0); puff(x, y, std::string(T("Cheeky! +", "Frech! +")) + std::to_string((int)std::lround(plain * 100)), "#2f7f7c", 27); A::sfx("pop2", 0.8f); glee = 1.2f; return; }
    memory[s] = now; noticed = true; bool gone = now == NONE; float add = gone ? 0.46f : 0.14f + 0.9f * (d - T0); suspicion += add; puff(x, y, gone ? "?!" : "?", RED, 44); A::sfx("j_hmm", 0.8f);
    if (suspicion >= 1) return; const L& own = OWN[home][s]; if (gone && home == 0 && R() < 0.5f) line("glasses", T("Oh, my glasses!", "Ach, meine Brille!")); else if (gone) tell(1); else if (own.id && (home ? !isGem(now) && (now % 2 == 0) : d < T0 + 0.30f)) line(own.id, english ? own.en : own.de, 3.2f); else tell(R() < 0.65f ? 0 : 1);
  }
  bool sees(float x) const {                                   // is this part of the room in front of their eyes?
    if (mood == LOOK) return mt > 0.40f && (side < 0) == (x < HX); if (mood == GO) return x > wx + 30; if (mood == BACK) return x < wx - 20 && x > wx - 460; return false;
  }
  void lives(float dt) {
    mt += dt; for (float& s : seen) s += dt;
    if (mood == READ) {
      if (mt > len) { looks++; if (looks - lastBreak >= 3 && clock < day - 30 && !job.noBreaks) { lastBreak = looks; if (R() < 0.5f) { go(NAP, 8 + 4 * R()); snore = 0; } else { go(GO, 9); wx = LX + 20; tell(4, 3); } } else { go(TELL, 0.75f); A::sfx("page2", 0.8f); } }
      else if (!stirred && mt > len * 0.45f) { stirred = true; A::sfx("page", 0.45f); }
    } else if (mood == TELL) { if (mt > len) { noticed = false; if (called) choose(bird); else { float a = 0, b = 0; for (int i = 0; i < SLOTS; i++) (left(i) ? a : b) += seen[i]; choose(R() * (a + b) < a ? -1 : 1); } go(LOOK, 99); if (home == 2) A::sfx("switch", 0.8f); gasp("hm"); } }
    else if (mood == LOOK) {
      dwell += dt; if (!judged && dwell > (step ? 0.62f : 0.80f)) { judged = true; judge(foci[step]); }
      if (dwell > (step ? 1.15f : 1.35f)) { step++; dwell = 0; judged = false; if (step >= (int)foci.size()) {
        if (called) { called = false; if (!noticed && spotted <= 0) trusted = false; }
        if (len > 98 && R() < 0.36f + 0.1f * ease) { go(TURN, 0.35f); } else { groggy = false; if (sayT <= 0 && R() < 0.3f) tell(2, 2.6f); go(READ, reading()); } } else focusOn = foci[step]; }
    } else if (mood == TURN) { if (mt > len) { choose(-side); go(LOOK, 98); } }
    else if (mood == NAP) { snore -= dt; if (snore <= 0 && mt < len - 1.2f) { snore = 2.75f; A::sfx("snore", 0.75f, 0, home == 0 ? 1 : home == 3 ? 0.95f : 0.8f); } if (mt > len) { groggy = true; go(TELL, 0.7f); gasp("ooh"); } }
    else if (mood == GO) { wx += 215 * dt; steps(dt); if (wx > 1370) { go(AWAY, 8 + 4 * R()); A::sfx("door", 0.7f, 0.8f); } }
    else if (mood == AWAY) { if (mt > len) { go(BACK, 9); wx = 1370; passed = 0; count(false); A::sfx("door", 0.9f, 0.8f); } }
    else if (mood == BACK) { if (mt < 0.9f) return; wx -= 190 * dt; steps(dt); static const int way[4] = {7, 6, 5, 4}; while (passed < 4 && wx - 150 < slot(way[passed]).x) { focusOn = way[passed]; judge(way[passed++]); } if (wx < LX + 10) { called = false; go(READ, reading()); A::sfx("clink", 0.6f); } }
    else if (mood == SCREAM) { if (mt > 3.0f && !over) finish(true); }
    if (suspicion >= 1 && mood != SCREAM && mood != GO) { suspicion = 1; go(SCREAM, 3); tell(3, 3.4f); snap = 1; }
    if (mood == READ || mood == NAP || mood == AWAY) suspicion = std::max(0.f, suspicion - dt * (ease == 0 ? 0.012f : 0.007f));
  }
  float stepT = 0; void steps(float dt) { stepT -= dt; if (stepT <= 0) { stepT = 0.36f; A::sfx("step" + std::to_string((int)(R() * 4)), 0.35f, U::clamp((wx - HX) / 640, -1, 1), 0.8f); } }

  /* the parrot looks to one side, then to the other, never sleeps and tells on everybody who is in a hurry. Who raises a false
     alarm is not believed the next time. */
  void parrot(float dt) {
    if (home != 1 || mood == SCREAM) return; squawk -= dt; rest -= dt; if ((birdT += dt) > birdLen && squawk <= 0) { birdT = 0; birdLen = 2.6f + 3 * R(); bird = -bird; birdFast = 0; }
    bool out = std::hypot(hx - HX, hy - HY) > 90 && (bird < 0) == (hx < HX) && snap <= 0; birdFast = out && speed > 330 ? birdFast + dt : std::max(0.f, birdFast - dt); if (birdFast < 0.16f || rest > 0 || birdT < 0.35f) return;
    birdFast = 0; squawk = 1.5f; rest = 5; A::sfx("squawk", 0.9f, -0.2f); puff(BX, BY - 190, T("Thief! Thief!", "Dieb! Dieb!"), RED, 27); if (mood == LOOK || mood == TURN || mood == TELL || mood == BACK || mood == GO) return;
    if (!trusted) { trusted = true; if (mood == READ) line("d", T("Quiet, Polly!", "Ruhe, Kuddel!"), 2.2f); return; }
    called = true; if (mood == NAP) groggy = true; if (mood == AWAY) len = std::min(len, mt + 1.0f); else go(TELL, 0.75f);
  }

  /* ---------- the arm ---------- */
  bool inside() const { return std::hypot(hx - HX, hy - HY) < 26; }
  int slotAt(float x, float y) const { int best = -1; float bd = 1e9; for (int i = 0; i < SLOTS; i++) { const Slot& q = slot(i); float h = standing(i), w = q.kind == TALL ? 62 : 58, y0 = q.kind == WALL ? q.y - 10 : q.y - h - 12, y1 = q.kind == WALL ? q.y + 170 : q.y + 14; if (x < q.x - w || x > q.x + w || y < y0 || y > y1) continue; float d = std::fabs(x - q.x); if (q.kind != TALL) d -= 20; if (d < bd) bd = d, best = i; } return best; }
  void swap(int s) {
    if (held != NONE && THING[held].kind != slot(s).kind) { A::sfx("boing", 0.6f); puff(hx, hy - 40, T("does not fit", "passt nicht"), PLUM, 20); return; }
    int old = there[s]; if (old == NONE && held == NONE) return; there[s] = held; held = old; from = s; busy = 0.22f; spin[s] += (R() < 0.5f ? -1 : 1) * 2.2f; A::sfx(there[s] == NONE ? "swish0" : "put", 0.8f, U::clamp((slot(s).x - HX) / 640, -1, 1)); if (held != NONE) A::sfx("pop", 0.7f);
    if (learnt == 1 && isGem(held)) learnt = 2;
  }
  bool wished(int id) const { return job.daily && (slotOf(id) == job.wish[0] || slotOf(id) == job.wish[1]); }
  void deposit() {
    if (held == NONE) return; if (isGem(held)) { int worth = THING[held].price * (wished(held) ? 3 : 1); result.money += worth; result.count++; Store::set("got" + std::to_string(held), 1.0); glee = 2.2f; puff(HX, 176, "+" + money(worth), "#c98a1e", 30); A::sfx("j_swipe", 0.9f); A::sfx("cash", 0.6f); if (learnt == 2) learnt = 3, tipT = 0; if (result.count == SLOTS) result.allAt = clock, puff(HX, 278, T("That was everything!", "Das war alles!"), RED, 34); } else { crate[held - base] = true; A::sfx("put", 0.5f); }
    held = NONE; from = -1;
  }
  void caughtMoving() {
    spotted = 1.1f; scared = noticed = true; suspicion += ease == 0 ? 0.30f : 0.40f; snap = 1; gasp("ooh"); A::sfx("boing", 0.8f); puff(hx, hy - 46, "!", RED, 52);
    if (held != NONE && isGem(held) && from >= 0) { int now = there[from]; there[from] = held; if (now != NONE) crate[now - base] = true; memory[from] = held; held = NONE; } else if (held != NONE) { crate[held - base] = true; held = NONE; } want = NONE;
  }
  void reach(float dt) {
    float mx = I::mouse.x, my = I::mouse.y, tx = mx, ty = my; bool freeze = I::keyHeld({"Space"}) || (I::mouse.buttons & 2), slow = creep || I::keyHeld({"ShiftLeft", "ShiftRight"});
    if (my > TRAY - 6 || my < 60 || std::hypot(mx - HX, (my - HY) * 0.8f) < 84 || want != NONE || putBack || scared) tx = HX, ty = HY;   // after a fright the arm stays in until things have settled
    if (mood == READ || mood == NAP || mood == AWAY || mood == GO) scared = false;
    ty = std::max(ty, 150.f);
    if (snap > 0 || mood == SCREAM) { tx = HX; ty = HY; freeze = false; }
    float v = snap > 0 ? 2600 : held == NONE ? 900 : THING[held].kind == TALL ? 430 : 580; if (ease == 0 && snap <= 0) v *= 1.15f; if (slow && snap <= 0) v = std::min(v, 280.f); float dx = tx - hx, dy = ty - hy, d = std::hypot(dx, dy), k = std::min(d, v * dt); float ox = hx, oy = hy;
    if (busy > 0) { busy -= dt; k = 0; } if (freeze) k = 0; if (d > 0.01f) hx += dx / d * k, hy += dy / d * k; speed = std::hypot(hx - ox, hy - oy) / std::max(dt, 1e-4f);
    if (inside()) { snap = 0; if (held != NONE && from >= 0) deposit(); if (putBack) { putBack = false; if (held != NONE) { crate[held - base] = true; held = NONE; A::sfx("put", 0.5f); } } if (want != NONE) { if (held != NONE) { crate[held - base] = true; held = NONE; } held = want; crate[want - base] = false; from = -1; want = NONE; A::sfx("swish1", 0.6f); if (learnt == 0) learnt = 1; } }
    bool out = std::hypot(hx - HX, hy - HY) > 80;
    if (out && mood != SCREAM && snap <= 0 && sees(hx)) { if (speed > 60 || busy > 0) { still = 0; caughtMoving(); } else { still += dt; suspicion += dt * 0.015f; if (still > 0.5f && still - dt <= 0.5f) { puff(hx, hy - 44, T("coat hook?", "Garderobe?"), PLUM, 21); if (learnt == 3) learnt = 4; } } } else still = 0;
    limb.follow(HX, hx, dt);
  }
  void finish(bool caught) {
    over = true; if (held != NONE) { if (!isGem(held)) crate[held - base] = true; else if (!caught && from >= 0 && there[from] == NONE) there[from] = held; held = NONE; }
    float c = 0, all = 0; for (int i = 0; i < SLOTS; i++) { result.there[i] = there[i]; c += differs(base + i, there[i]); all += differs(base + i, fake(home, i, 1)); } result.cheek = std::min(100, (int)std::lround(c / all * 100)); result.caught = caught; result.left = std::max(0.f, day - clock);   // 100 %: the boldest stand-in everywhere
    Store::set("learnt", (double)std::max(learnt, 3)); A::band(""); Main::setState("end");
  }

  /* ---------- a player for tests ---------- */
  int botSlot = -1, botThing = NONE; float botWait = 0;
  void bot(float dt) {
    I::mouse.clicked = false; botWait -= dt; auto to = [&](float x, float y) { I::mouse.x = x; I::mouse.y = y; creep = home == 1 && (bird < 0) == (hx < HX || (inside() && x < HX)); }; if (held != NONE && !isGem(held) && from < 0 && inside() && botSlot < 0) { crate[held - base] = true; held = NONE; } bool safe = (mood == READ && mt < len - 1.3f) || (mood == NAP && mt < len - 1.2f) || mood == AWAY || (mood == GO && wx > 900);
    if (!safe && !inside()) { if (mood == READ || mood == NAP || mood == TELL) to(HX, HY); else if (mood == LOOK) to(hx, hy); else to(HX, HY); return; } if (!safe) { to(HX, HY); return; }
    if (held == NONE || isGem(held)) { if (!inside()) { to(HX, HY); return; } if (botWait > 0) return; botSlot = -1; float best = 0; float T0 = threshold() * 0.96f; for (int s = 0; s < SLOTS; s++) for (int i = SLOTS; i < THINGS; i++) if (int id = base + i; crate[i] && THING[id].kind == slot(s).kind) { float d = crowd(s, id); if (memory[s] != there[s] || d >= T0) continue; float gain = isGem(there[s]) ? 5 + d : differs(base + s, id) - differs(base + s, there[s]) - 0.05f; if (gain > best) best = gain, botSlot = s, botThing = id; } if (botSlot < 0) { if (result.count == SLOTS && clock > 60) { finish(false); } return; } want = botThing; botWait = 0.4f; return; }
    if (botSlot >= 0) { float x, y; grip(botSlot, x, y); to(x, y); if (std::hypot(hx - x, hy - y) < 20) I::mouse.clicked = true, botWait = 0.5f, botSlot = -1; } else to(HX, HY);
  }

  void input(double) override {
    if (over) return; if (paused) { int c = clicked(); if (c == B_RESUME || I::hit("back") || I::hit("pause")) { paused = false; A::sfx("put", 0.6f); focus(-1); } else if (c == B_QUIT) { A::band(""); Main::setState(job.daily ? "title" : "route"); } return; }
    if (I::hit("back") || I::hit("pause")) { pause(); return; }
    if (!I::mouse.clicked || mood == SCREAM) return; int c = hovered(); if (c == B_LEAVE && I::lastDevice != "keyboard") { if (result.count) finish(false); return; }
    if (c >= PROP && c < PROP + THINGS && !crate[c - PROP]) { putBack = true; return; }
    if (c >= PROP && c < PROP + THINGS) { putBack = false; if (held != NONE && isGem(held)) return; want = base + c - PROP; A::sfx("put", 0.5f); return; }
    if (snap > 0 || busy > 0) return; int s = slotAt(hx, hy); if (s < 0) s = slotAt(I::mouse.x, I::mouse.y); if (s < 0) return; float x, y; grip(s, x, y); if (std::fabs(hx - slot(s).x) < 90 && std::fabs(hy - y) < std::max(80.f, standing(s) * 0.6f)) swap(s);
  }
  void pause() { if (over) return; paused = true; focus(B_RESUME); }
  void update(double ddt) override {
    float dt = (float)ddt; t += dt; if (paused || over) { A::mix(0.12f, 0, 0); return; } if (Test::autoplay) { bot(dt); input(0); if (over) return; }
    if (mood != SCREAM) clock += dt; lives(dt); if (over) return; reach(dt); parrot(dt); if (clock >= day && mood != SCREAM) { finish(false); return; }
    for (int i = 0; i < SLOTS; i++) { spin[i] += (-tilt[i] * 160 - spin[i] * 4.2f) * dt; tilt[i] += spin[i] * dt; } sayT -= dt; spotted -= dt; glee -= dt; ruleT -= dt; if (learnt == 3 && (tipT += dt) > 16) learnt = 4; for (auto& p : puffs) p.t += dt; puffs.erase(std::remove_if(puffs.begin(), puffs.end(), [](const Puff& p) { return p.t > 1.6f; }), puffs.end());
    bool hush = mood == TELL || mood == LOOK || mood == TURN || (mood == BACK && wx < 1300); float l = mood == SCREAM ? 0 : 1; A::mix(hush ? 0 : band() ? 0.85f * l : 0, hush ? 0 : band() ? 0 : 0.9f * l, hush ? 0.9f * l : 0);
  }

  /* ---------- drawing ---------- */
  void drawBurglar(Canvas& c) {
    float d = std::hypot(hx - HX, hy - HY); bool grab = held != NONE || busy > 0, out = d > 5 || grab; if (out && held != NONE) { const Thing& h = THING[held]; float k = 0.5f + 0.5f * U::clamp(d / 170, 0, 1), sw = U::clamp(0.05f * std::sin(t * 5) + (speed > 30 ? 0.10f * (hx < HX ? 1 : -1) : 0), -0.2f, 0.2f); drawThing(c, held, hx, h.kind == WALL ? hy - 40 * k : hy + h.h * k * (h.kind == TALL ? 0.55f : 0.72f), k, sw, k > 0.99f ? "hand" : "small"); }
    if (out) limb.draw(c, HX, hx, hy, grab, t, Sleeve::STRIPES);
    const char* f = mood == SCREAM || spotted > 0 || squawk > 0.6f || (mood == LOOK && d > 80) || (mood == BACK && wx < 1290) ? "t_panic" : glee > 0 ? "t_glee" : !band() && mood != LOOK && mood != TELL ? "t_whistle" : "t_sly"; float hide = mood == SCREAM ? U::clamp(mt * 2 - 1, 0, 1) * 130 : 0, bob = f[2] == 'w' ? 2.2f * std::fabs(std::sin(t * U::PI * 116 / 60)) : 0;
    hangingHead(c, f, HX, hide, bob, out ? limb.side : 0);
    if (f[2] == 'w') notes(c, HX + 54, 196, 1, 34);
  }
  void notes(Canvas& c, float x, float y, int dir, float drift) { for (int i = 0; i < 3; i++) { float q = std::fmod(t * 0.48f + i / 3.f, 1.f); c.globalAlpha(0.9f * (1 - q)); UI::text(c, i & 1 ? "♪" : "♫", x + dir * drift * q + 6 * std::sin(q * 9 + i), y - 62 * q, 23, home == 2 ? "#fff0c0" : INK, Align::Center, 700); c.globalAlpha(1); } }
  void drawSitter(Canvas& c) {
    const float K = at->tall / at->px; std::string who = std::string(at->who) + "_";
    auto put = [&](const char* pose, float mid, bool mirror, float dy = 0) { Img& im = pic(who + pose); float w = im.w * K, h = im.h * K; if (mirror) c.drawImage(im, LX + w * mid, LY + dy - h, -w, h); else c.drawImage(im, LX - w * mid, LY + dy - h, w, h); };
    c.fillStyle(rgba(60, 30, 20, 0.22f)); c.beginPath(); c.ellipse(LX, LY - 5, 92, 11, 0, 0, U::TAU); c.fill();
    if (mood == GO || mood == AWAY || mood == BACK) { put("chair", at->mid.chair, false); if (mood == AWAY || (mood == BACK && mt < 0.9f)) return; float hop = std::fabs(std::sin(t * 8.7f)); Img& im = pic(who + "walk"); float w = im.w * K, h = im.h * K; c.fillStyle(rgba(60, 30, 20, 0.20f)); c.beginPath(); c.ellipse(wx, LY + 4, 60, 8, 0, 0, U::TAU); c.fill(); c.save(); c.translate(wx, LY + 6 - 5 * hop); c.rotate(0.035f * std::sin(t * 8.7f)); if (mood == GO) c.drawImage(im, w / 2, -h, -w, h); else c.drawImage(im, -w / 2, -h, w, h); c.restore(); return; }
    if (mood == SCREAM) { c.save(); c.translate(3 * std::sin(t * 60), 0); put("scream", at->mid.scream, false); c.restore(); return; }
    if (mood == NAP) { float br = std::sin(mt * U::TAU / 2.75f); c.save(); c.translate(LX, LY); c.scale(1, 1 + 0.012f * br); c.translate(-LX, -LY); put("nap", at->mid.nap, false); c.restore(); for (int i = 0; i < 3; i++) { float q = std::fmod(t * 0.4f + i / 3.f, 1.f); c.globalAlpha(1 - q); label(c, "Z", LX + 60 + 46 * q, 340 - 70 * q, 18 + 16 * q, home == 2 ? "#d8c8f0" : PLUM, Align::Center); c.globalAlpha(1); } return; }
    if (mood == LOOK || mood == TURN) put("left", at->mid.look, side > 0); else put("read", 0.5f, false, mood == TELL ? -2 * std::fabs(std::sin(mt * 14)) : 0);
    if (mood == TELL) label(c, "?", LX + 72, 330 - 8 * std::fabs(std::sin(mt * 7)), 44, home == 2 ? "#ff8a6a" : RED, Align::Center);
  }
  void drawBird(Canvas& c) {
    if (home != 1) return; bool loud = squawk > 0; Img& im = pic(loud ? "cap_squawk" : "cap_bird"); float k = 150 / 590.f, w = im.w * k, h = im.h * k, turn = loud ? 1 : U::clamp(birdT / 0.22f, 0, 1), sx = std::fabs(1 - 2 * std::fabs(0.5f - turn)) < 0.12f ? 0.12f : 1; (void)sx;
    c.fillStyle(rgba(60, 30, 20, 0.2f)); c.beginPath(); c.ellipse(BX, BY - 3, 34, 6, 0, 0, U::TAU); c.fill(); float mid = loud ? 0.50f : 0.44f, wide = 0.25f + 0.75f * turn, jump = loud ? 5 * std::fabs(std::sin(t * 22)) : 0; if (bird > 0) c.drawImage(im, BX + w * mid * wide, BY - h - jump, -w * wide, h); else c.drawImage(im, BX - w * mid * wide, BY - h - jump, w * wide, h);
  }
  void gazeAt(float& gx, float& gy, float& x0, float& y0, float& a) const {
    float px, py; grip(focusOn, gx, gy); a = U::clamp(mt * 4, 0, 1); x0 = LX + side * 26; y0 = at->eyeY; int before = step ? foci[step - 1] : focusOn; grip(before, px, py); float k = U::clamp(dwell / 0.32f, 0, 1); k = k * k * (3 - 2 * k); gx = px + (gx - px) * k; gy = py + (gy - py) * k; if (slot(focusOn).kind == TALL) gy -= 60;
  }
  void gaze(Canvas& c) {
    if (mood == BACK && wx < 1290 && mt > 0.9f) { float x = wx - 40, y = 424; c.beginPath(); c.moveTo(x, y); c.lineTo(x - 210, y - 110); c.lineTo(x - 210, y + 110); c.closePath(); c.fillStyle(linear(x, 0, x - 210, 0).stop(0, rgba(255, 250, 205, 0.45f)).stop(1, rgba(255, 250, 205, 0))); c.fill(); }
    if (mood != LOOK || focusOn < 0) return; float gx, gy, x0, y0, a; gazeAt(gx, gy, x0, y0, a);
    float dx = gx - x0, dy = gy - y0, d = std::max(1.f, std::hypot(dx, dy)), nx = -dy / d, ny = dx / d, r = 74; c.beginPath(); c.moveTo(x0, y0); c.lineTo(gx + nx * r + dx * 0.10f, gy + ny * r + dy * 0.10f); c.lineTo(gx - nx * r + dx * 0.10f, gy - ny * r + dy * 0.10f); c.closePath(); c.fillStyle(rgba(255, 252, 210, (home == 2 ? 0.20f : 0.34f) * a)); c.fill(); c.strokeStyle(rgba(255, 252, 230, 0.75f * a)); c.lineWidth(2); c.lineDash({9, 7}); c.beginPath(); c.arc(gx, gy, r, 0, U::TAU); c.stroke(); c.lineDash({});
  }
  void darkness(Canvas& c) {                                    // the museum at night: a small picture of the shade, drawn large
    if (home != 2 || (mood == SCREAM && mt > 0.2f)) return; float gx = 0, gy = 0, x0, y0, a = 0; if (mood == LOOK && focusOn >= 0) gazeAt(gx, gy, x0, y0, a); if (mood == BACK && wx < 1290 && mt > 0.9f) gx = wx - 150, gy = 440, a = 1; if (mood == GO) gx = wx + 130, gy = 440, a = 1;
    auto lit = [](float x, float y, float cx, float cy, float in, float out) { float dx = x - cx, dy = y - cy, q = dx * dx + dy * dy; if (q >= out * out) return 0.f; q = std::sqrt(q); return q < in ? 1 : 1 - (q - in) / (out - in); }; float all = mood == SCREAM ? U::clamp(mt * 5, 0, 1) : 0;
    darken(c, night, 0.68f, BLRgba32(12, 16, 46), [&](float X, float Y) { float l = 0.60f * lit(X, Y, HX, 230, 60, 250); l = std::max(l, 0.70f * lit(X, Y, hx, hy, 40, 120)); l = std::max(l, 0.45f * lit(X, Y, LX, 480, 60, 190)); if (a > 0) l = std::max(l, a * lit(X, Y, gx, gy, 78, 128)); return std::max(l, all); });
  }
  void bubble(Canvas& c) {
    if (sayT <= 0) return; float a = U::clamp(sayT * 4, 0, 1); bool walking = mood == GO || mood == BACK; float x = walking ? U::clamp(wx - 330, 60, 900) : 726, y = walking ? 330 : 268; c.font(400, 25, Family::Hand); float w = std::min(264.f, (float)c.measureText(say) + 34), h = c.measureText(say) > 232 ? 78 : 50; c.globalAlpha(a);
    c.beginPath(); c.roundRect(x, y - h / 2, w, h, 20); c.fillStyle("#fffdf4"); c.fill(); c.strokeStyle(INK); c.lineWidth(3); c.stroke(); if (!walking) { c.beginPath(); c.moveTo(x + 14, y + h / 2 - 3); c.lineTo(x - 24, y + h / 2 + 26); c.lineTo(x + 36, y + h / 2 - 3); c.closePath(); c.fillStyle("#fffdf4"); c.fill(); c.beginPath(); c.moveTo(x + 14, y + h / 2); c.lineTo(x - 24, y + h / 2 + 26); c.lineTo(x + 36, y + h / 2); c.stroke(); } box(c, say, x + 14, y - h / 2 + 5, w - 28, h - 12, 25, INK, Align::Center, true, Family::Hand); c.globalAlpha(1);
  }
  void face(Canvas& c, float x, float y, float r, float d) {      // how it would strike them
    float T0 = threshold(); int k = d < T0 ? 0 : d < T0 + 0.25f ? 1 : 2; c.beginPath(); c.arc(x, y, r, 0, U::TAU); c.fillStyle(k == 0 ? "#7fbf6a" : k == 1 ? "#f0c048" : "#e0604a"); c.fill(); c.strokeStyle(INK); c.lineWidth(2.5f); c.stroke(); c.fillStyle(INK); for (int s : {-1, 1}) { c.beginPath(); c.arc(x + s * r * 0.34f, y - r * 0.18f, r * 0.12f, 0, U::TAU); c.fill(); } c.beginPath(); c.lineCap(BL_STROKE_CAP_ROUND); float m = k == 0 ? 0.34f : k == 1 ? 0 : -0.34f; c.moveTo(x - r * 0.42f, y + r * 0.34f); c.quadraticCurveTo(x, y + r * (0.34f + m), x + r * 0.42f, y + r * 0.34f); c.stroke(); c.lineCap(BL_STROKE_CAP_BUTT);
  }
  void asSeen(Canvas& c, int id, float x, float y, const char* use) {   // the way it looks to them
    if (id == NONE) return; bool dim = at->eyes != (FORM | COLOUR); Img& im = dim ? blurred(id, at->eyes == FORM) : pic(THING[id].img, use); float k = std::min(52 / im.h, 46 / im.w), w = im.w * k, h = im.h * k; if (dim) c.drawImage(im, 0, 0, im.w, im.h, x - w / 2, y - h / 2, w, h); else c.drawImage(im, x - w / 2, y - h / 2, w, h);
  }
  void hud(Canvas& c) {
    int mins = 14 * 60 + (int)(clock / 240 * 240); char b[16]; if (home == 2) mins += 9 * 60; std::snprintf(b, sizeof b, "%d:%02d", mins / 60 % 24, mins % 60); paper(c, 14, 12, 120, 40, PAPER, -0.012f); label(c, b, 74, 34, 27, clock > day - 30 && std::fmod(t, 1.f) < 0.5f ? RED : INK, Align::Center); paper(c, 146, 12, 216, 40, PAPER, 0.008f); label(c, money(result.money), 254, 34, 25, "#a8741a", Align::Center, 200);
    paper(c, 856, 12, 262, 40, PAPER, 0.006f); UI::text(c, T("Suspicion", "Verdacht"), 868, 33, 19, INK, Align::Left, 700, 84); c.fillStyle(rgba(43, 29, 26, 0.18f)); c.beginPath(); c.roundRect(960, 23, 146, 18, 9); c.fill(); float s = U::clamp(suspicion, 0, 1); if (s > 0.01f) { c.fillStyle(s > 0.66f ? "#d0432f" : s > 0.33f ? "#e58f2e" : "#6da659"); c.beginPath(); c.roundRect(960, 23, std::max(16.f, 146 * s), 18, 9); c.fill(); } c.strokeStyle(INK); c.lineWidth(2); c.beginPath(); c.roundRect(960, 23, 146, 18, 9); c.stroke();
    button(c, B_LEAVE, 1130, 11, 136, 42, T("Leave", "Abhauen"), result.count == SLOTS ? PRIMARY : NORMAL, result.count > 0, 21);
    // the crate
    c.fillStyle("#7b5232"); c.fillRect(0, TRAY, W, H - TRAY); c.fillStyle("#946642"); c.fillRect(0, TRAY + 5, W, 38); c.fillStyle("#8a5d3a"); c.fillRect(0, TRAY + 47, W, 38); c.fillStyle(INK); c.fillRect(0, TRAY - 3, W, 4); c.fillStyle(rgba(43, 29, 26, 0.5f)); c.fillRect(0, TRAY + 43, W, 3); int hot = hovered(), over = -1;
    for (int i = SLOTS; i < THINGS; i++) { float x = 64 + (i - SLOTS) * 76.8f, y = TRAY + 45; region(PROP + i, x - 38, TRAY, 76, 90, crate[i] || (held != NONE && !isGem(held))); c.fillStyle(rgba(43, 29, 26, hot == PROP + i && crate[i] ? 0.55f : 0.30f)); c.beginPath(); c.roundRect(x - 35, TRAY + 8, 70, 74, 8); c.fill(); if (!crate[i]) continue; const Thing& th = THING[base + i]; Img& im = pic(th.img); bool big = hot == PROP + i, tall = th.kind == TALL; float k = (tall ? 50 / im.w : std::min(66 / im.h, 60 / im.w)) * (big ? 1.10f : 1); Img& q = pic(th.img, big ? "hot" : "crate"); if (tall) { c.save(); c.clipRect(x - 35, TRAY + 8, 70, 74); } c.drawImage(q, x - im.w * k / 2, tall ? TRAY + (big ? 10 : 14) : y - im.h * k / 2, im.w * k, im.h * k); if (tall) c.restore(); if (hot == PROP + i) over = i; if (want == base + i) { c.strokeStyle(ORANGE); c.lineWidth(3); c.beginPath(); c.roundRect(x - 35, TRAY + 8, 70, 74, 8); c.stroke(); } }
    if (over >= 0 && I::lastDevice != "keyboard") { std::string n = english ? THING[base + over].en : THING[base + over].de; c.font(600, 20, Family::Sans); float w = (float)c.measureText(n) + 24, x = U::clamp(64 + (over - SLOTS) * 76.8f, w / 2 + 6, W - w / 2 - 6); paper(c, x - w / 2, TRAY - 38, w, 32); UI::text(c, n, x, TRAY - 21, 20, INK, Align::Center); }
    // what they remember of this place, what is coming, and how it would strike them
    int s2 = I::mouse.y < TRAY - 6 && !inside() ? slotAt(hx, hy) : -1; if (s2 >= 0 && held != NONE && mood != SCREAM && THING[held].kind == slot(s2).kind && busy <= 0) { bool wall = slot(s2).kind == WALL, dim = at->eyes != (FORM | COLOUR); float x = wall ? slot(s2).x - 144 : U::clamp(slot(s2).x, 96, W - 96), y = slot(s2).kind == TALL ? slot(s2).y - 372 : wall ? 190 : slot(s2).y - standing(s2) - 62; y = std::max(y, s2 < 4 && (learnt < 4 || ruleT > 0) ? 164.f : 104.f); paper(c, x - 86, y - 32, 172, 64, at->eyes == COLOUR ? "#cdb890" : "#fffdf4"); asSeen(c, memory[s2], x - 56, y, "memo"); UI::text(c, "→", x - 25, y, 22, SOFT, Align::Center, 700); asSeen(c, held, x + 7, y, "memo"); (void)dim; face(c, x + 58, y, 20, crowd(s2, held)); }
    if (learnt < 4 && mood != SCREAM) {
      const char* tip[4] = {T("Pick something from the crate that looks like one of the treasures.", "Such dir unten etwas aus, das einem der Schätze ähnlich sieht."), T("Move the arm to the treasure and click: one goes in, the other comes out.", "Führ den Arm zum Schatz und klick: Eins kommt hin, das andere nimmst du mit."), T("Now back to the window with it, before anybody looks up!", "Jetzt zurück zum Fenster damit, bevor jemand aufschaut!"), T("If somebody looks and your arm is out: do not move! Space bar helps.", "Schaut jemand hin und dein Arm ist draußen: nicht bewegen! Die Leertaste hilft.")};
      paper(c, 14, 62, 430, 62, "#fff7cf", -0.006f); box(c, tip[learnt], 26, 66, 406, 54, 22, INK, Align::Left, true, Family::Hand);
    } else if (ruleT > 0 && mood != SCREAM) { c.globalAlpha(U::clamp(ruleT * 2, 0, 1)); paper(c, 14, 62, 430, 62, "#fff7cf", -0.006f); std::string r = english ? at->ruleEn : at->ruleDe; if (home == 1) r += T(" Shift: move slowly.", " Umschalttaste: langsam."); box(c, r, 26, 66, 406, 54, 22, INK, Align::Left, true, Family::Hand); c.globalAlpha(1); }
    if (job.daily) for (int i = 0; i < 2; i++) { float x = 398 + i * 48; c.beginPath(); c.arc(x, 32, 21, 0, U::TAU); c.fillStyle("#fff7cf"); c.fill(); c.strokeStyle(ORANGE); c.lineWidth(3); c.stroke(); Img& im = pic(THING[base + job.wish[i]].img, "wish"); float k = std::min(30 / im.h, 30 / im.w); c.drawImage(im, x - im.w * k / 2, 32 - im.h * k / 2, im.w * k, im.h * k); }
  }
  void draw(Canvas& c) override {
    drawRoom(c, home, there, tilt); drawBird(c); drawBurglar(c); if (home != 2 && mood != SCREAM) gaze(c); drawSitter(c); darkness(c); if (home == 2 && mood != SCREAM) gaze(c); if (band() && mood != SCREAM && mood != LOOK && mood != TELL) notes(c, slot(3).x - 34, slot(3).y - 128, -1, 46);
    for (auto& p : puffs) { float k = p.t < 0.14f ? p.t / 0.14f : 1; c.globalAlpha(U::clamp((1.6f - p.t) * 2.5f, 0, 1)); for (int i = 0; i < 8; i++) label(c, p.s, U::clamp(p.x, 90, W - 90) + 2.4f * std::cos(i * U::PI / 4), p.y - 30 * p.t + 2.4f * std::sin(i * U::PI / 4), p.size * (0.4f + 0.6f * k), "#fffaf0", Align::Center); label(c, p.s, U::clamp(p.x, 90, W - 90), p.y - 30 * p.t, p.size * (0.4f + 0.6f * k), p.col, Align::Center); c.globalAlpha(1); }
    bubble(c); hud(c);
    if (paused) { c.fillStyle(rgba(30, 16, 20, 0.62f)); c.fillRect(0, 0, W, H); paper(c, 440, 200, 400, 310); label(c, T("Hold your breath", "Luft anhalten"), 640, 256, 40, INK, Align::Center, 360); box(c, english ? at->ruleEn : at->ruleDe, 456, 276, 368, 44, 19, SOFT, Align::Center, true, Family::Hand); button(c, B_RESUME, 500, 326, 280, 56, T("Carry on", "Weiter"), PRIMARY, true, 25); button(c, B_QUIT, 500, 400, 280, 50, T("Give up", "Aufgeben"), QUIET, true, 22); }
  }
};
Visit* visit = nullptr;
}  // namespace
void pauseGame() { if (Test::autoplay) return; if (Main::state == "visit") visit->pause(); if (Main::state == "den") pauseDen(); }
void initVisit() {
  registerState("visit", visit = new Visit); initDen(); Test::info = [] { if (Main::state == "den") return denInfo(); if (Main::state != "visit") return std::string(result.caught ? "caught" : "away") + " count " + std::to_string(result.count) + " money " + std::to_string(result.money) + " cheek " + std::to_string(result.cheek) + " left " + std::to_string((int)result.left) + " all at " + std::to_string((int)result.allAt); return "clock " + std::to_string((int)visit->clock) + " mood " + std::to_string(visit->mood) + " suspicion " + std::to_string(visit->suspicion) + " count " + std::to_string(result.count); };
}
}  // namespace AU
