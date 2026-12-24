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
void scene(int n) {
  startLevel(0, false);
  if (n == 3) { buildMachines(); R::centerOn(19, 8); return; }
  if (n >= 1) buildCottage();
  if (n >= 2) {
    // the room under construction and a few figures to look at
    Check r = buildRoom("shrinker", 6, 13, 5, 4, Door{'e', 10, 14}, true);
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
