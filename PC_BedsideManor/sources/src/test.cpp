// BEDSIDE MANOR (native): test scenes and a building script for the test mode (not part of the browser version).
// scene 1 builds a working cottage hospital at Little Mumbling; the same script exists for the browser version
// (in the comparison tools), so that both can be run side by side.
#include <SDL3/SDL.h>
#include <cstdio>
#include "game.h"
#include "render.h"
#include "sim.h"
#include "states.h"

namespace BM {
namespace Test {
using namespace Sim;
void startLevel(int lv, bool sandbox);
void advance(double days);
static int hireBest(const std::string& role, bool psych = false) {
  // the first applicant (with psychiatry training if wanted); new ones come if the list is empty
  auto& l = S->cands[role];
  if (l.empty()) l = candidates(role);
  size_t k = 0;
  if (psych) { bool f = false; for (size_t n = 0; n < l.size(); n++) if (l[n].psych) { k = n; f = true; break; } if (!f) { l[0].psych = true; } }
  hire(l[k]);
  return 1;
}
static void room(const std::string& type, int i0, int j0, int w, int h, char side, int di, int dj) {
  Check r = buildRoom(type, i0, j0, w, h, Door{side, di, dj}, false);
  if (!r.ok) std::fprintf(stderr, "room %s at %d,%d: %s\n", type.c_str(), i0, j0, r.why.c_str());
}
static void obj(const std::string& type, int i, int j, bool turn = false) {
  Check r = placeObj(type, i, j, turn);
  if (!r.ok) std::fprintf(stderr, "%s at %d,%d: %s\n", type.c_str(), i, j, r.why.c_str());
}
// the cottage hospital: rooms along the back walls, a waiting hall with benches in the middle
void buildCottage() {
  room("gp", 6, 6, 4, 4, 's', 7, 9);
  room("pharmacy", 11, 6, 4, 4, 's', 12, 9);
  room("exam", 16, 6, 4, 4, 's', 17, 9);
  room("toilets", 21, 6, 3, 4, 's', 22, 9);
  room("psych", 24, 6, 5, 4, 's', 25, 9);
  room("staff", 6, 18, 4, 4, 'n', 8, 18);
  obj("reception", 13, 16);
  for (int i : {8, 12, 16, 20}) obj("bench", i, 12);
  obj("drinks", 24, 13); obj("plant", 11, 14); obj("plant", 19, 14); obj("bin", 23, 13); obj("radiator", 10, 13); obj("magazines", 15, 14);
  hireBest("receptionist"); hireBest("doctor"); hireBest("doctor"); hireBest("nurse"); hireBest("handyman"); hireBest("doctor", true);
}
// a hospital with the three machines, run until all of them have a patient at the same time
static void buildMachines() {
  S->money = 1e6;
  room("gp", 6, 6, 4, 4, 's', 7, 9);
  room("scope", 11, 6, 5, 5, 's', 13, 10);
  room("sunlamp", 17, 6, 5, 5, 's', 19, 10);
  room("shrinker", 23, 6, 5, 5, 's', 25, 10);
  room("pharmacy", 6, 18, 4, 4, 'n', 8, 18);
  obj("reception", 13, 16);
  for (int i : {8, 19, 23}) obj("bench", i, 13);
  for (const char* r : {"receptionist", "doctor", "doctor", "doctor", "doctor", "nurse", "handyman"}) hireBest(r);
  for (int n = 0; n < 60 * 60 * 60; n++) {
    for (auto& p : S->people) {
      if (p->kind == "staff") p->fatigue = 0;
      if (p->kind != "patient" || p->state != "queue" || p->useObj) continue;
      int k = p->id % 3;
      p->disease = k == 0 ? "bulbnose" : k == 1 ? "raincloud" : "foggy"; p->happy = 1; p->thirst = p->bladder = 0;
      if (p->gpVisits) { p->cert = k == 2 ? 0.1 : 1; if (k != 2) p->seen.insert("scope"); }
    }
    S->rep = 700; S->emerg.reset();
    Sim::update(1 / 60.0);
    while (!S->fax.empty()) answerFax(true);
    int busy = 0;
    for (auto& p : S->people) if (p->pose == "in" && p->state == "inRoom" && p->t < 3) busy++;
    if (busy == 3) break;
  }
}
// an empty hall to put things into; nothing happens there, only the pictures move (use --speed 0)
static void emptyHall() {
  startLevel(6, false); S->people.clear(); S->objs.clear(); S->rooms.clear(); S->litter.clear(); S->stepsDone = true;
  std::fill(S->eH.begin(), S->eH.end(), 0); std::fill(S->eV.begin(), S->eV.end(), 0); std::fill(S->inside.begin(), S->inside.end(), 1); std::fill(S->room.begin(), S->room.end(), 0);
  S->mapVer++; R::invalidate();
}
static PP figure(const std::string& kind, const std::string& spr, double x, double y) {
  auto p = std::make_shared<Person>(); p->id = 1000 + (int)S->people.size(); p->kind = kind; p->spr = spr; p->x = x; p->y = y; S->people.push_back(p); return p;
}
static OP thing(const std::string& type, int i, int j, bool turn, int room = 0) {
  auto o = std::make_shared<Obj>(); o->id = 900 + (int)S->objs.size(); o->type = type; o->i = i; o->j = j; o->turn = turn; o->room = room; S->objs.push_back(o); return o;
}
// the eight newer machines at work, in both directions
static void machineShow() {
  emptyHall();
  const char* M[8][2] = {{"toaster", "permafrost"}, {"bath", "cabbage"}, {"washer", "dizzy"}, {"magnet", "floating"}, {"painter", "zebra"}, {"xray", "monday"}, {"treadmill", "sniffles"}, {"optable", "heartbreak"}};
  for (int turn = 0; turn < 2; turn++) for (int k = 0; k < 8; k++) {
    int i = 8 + k * 6 - turn * 0, j = 8 + turn * 8 , id = 20 + turn * 8 + k; std::string rt;
    for (auto& t : ROOM_ORDER) if (ROOMS.at(t).main == M[k][0]) rt = t;
    auto o = thing(M[k][0], i, j, turn, id); auto r = std::make_shared<Room>(); r->id = id; r->type = rt; r->i0 = i - 2; r->j0 = j - 3; r->w = 6; r->h = 7; r->door = {'s', i, j + 3};
    for (int a = 0; a < r->w; a++) for (int b = 0; b < r->h; b++) S->room[idx(r->i0 + a, r->j0 + b)] = (int16_t)id;
    auto p = figure("patient", "pat" + std::to_string((k + turn * 8) % 16), i + 1, j + 1); auto ps = spot(*o, 'p'); p->pose = ps && !ps->pose.empty() ? ps->pose : "in"; p->useObj = o->id; p->room = id; p->disease = M[k][1]; p->state = "inRoom"; r->patient = p->id;
    for (char w : {'s', '2'}) if (auto sp = spot(*o, w)) {
      auto d = figure("staff", ROOMS.at(rt).staff == "nurse" ? "nurse1" : w == 's' ? "doc1" : "doc2", sp->x, sp->y); d->role = ROOMS.at(rt).staff; d->job = id; d->state = "duty"; (w == 's' ? r->staff : r->staff2) = d->id;
      double dx = i + 1 - sp->x, dy = j + 1 - sp->y; if (std::fabs(dx) > std::fabs(dy)) { d->back = dx < 0; d->flip = true; } else d->back = dy < 0;
    }
    S->rooms.push_back(r);
  }
  R::centerOn(20, 12);
}
// all ailments from number first on: walking, sitting and in bed
static void ailmentShow(int first) {
  emptyHall(); int n = 0;
  for (size_t k = first; k < DIS_ORDER.size(); k++, n++) {
    int i = 6 + (n % 5) * 9, j = 5 + (n / 5) * 8; std::string sp[3] = {"pat" + std::to_string((k * 3) % 16), "pat" + std::to_string((k * 3 + 1) % 16), "pat" + std::to_string((k * 3 + 2) % 16)};
    auto a = figure("patient", sp[0], i, j + 1.5), a2 = figure("patient", sp[1], i + 1.5, j + 1); a->path = a2->path = true; a2->back = true;
    auto b = thing("bench", i + 3, j, false); auto s1 = figure("patient", sp[1], i + 4, j + 0.9); s1->pose = "sit"; s1->sitting = true; WaitAt w; w.obj = b->id; w.seat = std::to_string(b->id) + ":1"; s1->waitAt = w;
    auto d = thing("bed", i + 6, j - 2, k % 2); auto l = figure("patient", sp[2], i + 6.5, j - 1.5); l->pose = "lie"; l->useObj = d->id; l->state = "inRoom";
    for (auto& p : {a, a2, s1, l}) { p->disease = DIS_ORDER[k]; if (p->state.empty()) p->state = "queue"; }
  }
  R::centerOn(24, 18);
}
// full benches, sofas and dining corners in rows, back to back and next to each other, with people standing around them: who is drawn in front of whom?
static void crowdShow() {
  emptyHall(); int n = 0; const char* T[6] = {"bench", "bench", "sofa", "dinette", "bench", "bench"};
  for (int b = 0; b < 12; b++) {
    int bi = 6 + (b % 6) * 8, bj = 6 + (b / 6) * 10; bool turn = b >= 6;
    for (int r = 0; r < 4; r++) for (int q = 0; q < 2; q++) {
      const char* t = T[b % 6]; int step = t[0] == 'd' ? 3 : 1, along = q * 2 + (b % 6 == 1 ? r % 2 : 0) - (b % 6 == 5 ? r : 0), i = turn ? bi + r * step : bi + along, j = turn ? bj + along : bj + r * step;
      if (t[0] == 'd' && r > 1) continue;
      if (b % 6 == 4 && r % 2) { if (turn) i++; else j++; }
      auto o = thing(t, i, j, turn);
      for (size_t k = o->def().seats.size(); k-- > 0;) {   // the nearest seat first: the order in the list must not matter
        double u = o->def().seats[k][0], v = o->def().seats[k][1]; auto p = figure("patient", "pat" + std::to_string(n++ * 7 % 16), turn ? i + v : i + u * 2, turn ? j + u * 2 : j + v);
        p->pose = "sit"; p->sitting = true; p->disease = DIS_ORDER[0]; p->cured = true; p->state = "queue"; WaitAt w; w.obj = o->id; w.seat = std::to_string(o->id) + ":" + std::to_string(k); p->waitAt = w;
      }
    }
    for (int k = 0; k < 5 && b % 6 < 3; k++) { auto p = figure("patient", "pat" + std::to_string(n++ * 5 % 16), turn ? bi + 4.4 - k * 0.1 : bi + 0.3 + k * 0.8, turn ? bj + 0.3 + k * 0.8 : bj + 4.4 + k * 0.1); p->disease = DIS_ORDER[0]; p->cured = true; p->state = "queue"; p->back = k % 2; }
  }
  R::centerOn(24, 16);
}
// a big hospital with every kind of room, furnished automatically, with a full crew
static void bigHospital() {
  startLevel(6, false); S->money = 3e6; for (auto& k : level().locked) S->research.done.insert(k);
  auto& b = S->bld; std::vector<std::string> list; for (auto& k : ROOM_ORDER) if (roomOffered(k)) list.push_back(k);
  for (const char* k : {"gp", "gp", "gp", "pharmacy", "exam", "toilets", "staff", "ward", "psych", "gp", "canteen"}) list.push_back(k);
  int x = b.i0; size_t row = 0; const std::pair<int, char> RY[5] = {{b.j0, 's'}, {b.j0 + 9, 'n'}, {b.j0 + 15, 's'}, {b.j0 + 24, 'n'}, {b.j0 + 30, 's'}};
  for (auto& k : list) {
    int w = ROOMS.at(k).w, h = 6; if (x + w > b.i1) { row++; x = b.i0; }
    if (row >= 5 || RY[row].first + h > b.j1 - 3) { std::fprintf(stderr, "no space for %s\n", k.c_str()); continue; }
    auto [y, sd] = RY[row]; room(k, x, y, w, h, sd, x + w / 2, sd == 's' ? y + h - 1 : y); x += w;
  }
  obj("reception", S->ent.i - 4, b.j1 - 6); int n = 0;
  const char* T[17] = {"bench", "plant", "bench", "drinks", "bin", "bench", "snacks", "aquarium", "bench", "bin", "radiator", "bench", "jukebox", "gel", "bin", "statue", "magazines"};
  for (int y : {b.j0 + 7, b.j0 + 22}) for (int i = b.i0 + 2; i < b.i1 - 3; i += 3) placeObj(T[n++ % 17], i, y, false);
  for (auto [r, m] : {std::pair<const char*, int>{"doctor", 26}, {"nurse", 14}, {"cook", 4}, {"handyman", 8}, {"receptionist", 1}}) for (int k = 0; k < m; k++) { Cand c = candidates(r)[0]; c.skill = 5; if (c.role == "doctor") { c.psych = k % 3 == 0; c.surgeon = k % 3 != 0 || k == 0; } hire(c); }
  S->day = 110; S->rep = 900; S->stepsDone = true; if (!SDL_getenv("BM_EVENTS")) for (const char* k : {"quake", "epidemic", "vip", "emergency"}) S->next[k] = 1e9;
  std::printf("%d rooms\n", (int)S->rooms.size());
}
void scene(int n) {
  if (n == 4) { machineShow(); return; }
  if (n == 5 || n == 6) { ailmentShow(n == 5 ? 12 : 0); return; }
  if (n == 9) { crowdShow(); return; }
  if (n == 7) { bigHospital(); R::centerOn(S->cam.i, S->cam.j); return; }
  if (n == 8) {
    // the same hospital with pupils in the training room and hungry patients, seen while a class is running
    bigHospital(); int k = 0; std::vector<PP> pupils;
    for (auto& p : S->people) if (p->role == "doctor" && (k++ < 4)) { p->skill = 3; p->psych = p->surgeon = false; if (k > 1) pupils.push_back(p); }
    advance(6); for (auto& p : pupils) sendClass(*p, "skill");
    for (auto& p : S->people) if (p->kind == "patient") p->hunger = 0.9;
    advance(3); for (auto& r : S->rooms) if (r->type == "training") R::centerOn(r->i0 + 2.5, r->j0 + 3);
    return;
  }
  startLevel(0, false);
  if (n == 3) { buildMachines(); R::centerOn(19, 8); return; }
  if (n >= 1) buildCottage();
  if (n >= 2) {
    // the room under construction and a few figures to look at
    Check r = buildRoom("shrinker", 19, 18, 5, 5, Door{'n', 21, 18}, true);
    if (!r.ok) std::fprintf(stderr, "shrinker: %s\n", r.why.c_str());
  }
  R::centerOn(S->cam.i, S->cam.j);
  if (SDL_getenv("BM_DUMP")) for (auto& o : S->objs) std::printf("obj %s %d %d %d room %d\n", o->type.c_str(), o->i, o->j, (int)o->turn, o->room);
}
void advance(double days) {
  int n = (int)std::lround(days * DAY * 60);
  // BM_KEEPFAX=1: stop at the first fax (to look at it), else every fax is answered with yes
  bool keep = SDL_getenv("BM_KEEPFAX") != nullptr;
  for (int i = 0; i < n && !S->won && !S->lost; i++) { Sim::update(1 / 60.0); if (!S->fax.empty()) { if (keep) break; answerFax(true); } }
}
// an autopilot: answers faxes, hires more staff when the queues get long
void autopilot(float) {
  if (!S || Main::state != "play") return;
  while (!S->fax.empty()) answerFax(true);
}
}  // namespace Test
}  // namespace BM
