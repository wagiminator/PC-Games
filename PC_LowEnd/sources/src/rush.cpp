// LOW END: Fretboard Rush – a note name appears; find every place it lives on the neck before the clock runs out.
// With the real bass: play the note anywhere.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace LE {
using namespace UI;

namespace {
struct FLevel { const char *en, *de, *noteEn, *noteDe; int fmin, fmax; bool naturals, all; float seconds; int thr[3]; };
const FLevel LV[5] = {
  {"Frets 0-5", "Bünde 0-5", "natural notes, find them all", "Stammtöne, alle finden", 0, 5, true, true, 60, {14, 22, 30}},
  {"Frets 0-12", "Bünde 0-12", "natural notes, the whole neck", "Stammtöne, das ganze Griffbrett", 0, 12, true, true, 60, {20, 30, 40}},
  {"Sharps and flats", "Kreuz und b", "every note, sharp or flat", "alle Töne, mit Kreuz oder b", 0, 12, false, true, 60, {18, 27, 36}},
  {"Quick fire", "Schnellfeuer", "one place per note, fast", "ein Platz pro Ton, schnell", 0, 12, false, false, 40, {10, 16, 22}},
  {"High up the neck", "Hoch am Hals", "frets 5-15, every note", "Bünde 5-15, alle Töne", 5, 15, false, true, 60, {16, 25, 34}},
};
const int NATURAL[7] = {0, 2, 4, 5, 7, 9, 11};
}  // namespace

struct Rush : GameState {
  Neck neck; NeckPick cur;
  int pc = 0; bool flatName = false;
  std::vector<std::pair<int, int>> found;   // string, fret
  int points = 0, notesDone = 0, wrongs = 0;
  int lastPc = -1; float askedT = 0;
  float left = 60, autoT = 0, wrongT = 0, doneT = 0;
  int wrongS = -1, wrongF = -1;
  bool real = false, started = false;

  Rush() : GameState(RUSH, 5) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(LV[i].en, LV[i].de); }
  std::string levelNote(int i) override { return L(LV[i].noteEn, LV[i].noteDe); }
  std::string bgName() override { return "bench"; }
  const FLevel& lv() const { return LV[level]; }

  void start(int lvl) override {
    neck = Neck(); neck.frets = LV[lvl].fmax > 12 ? 15 : 12;
    cur = NeckPick(); cur.fmin = LV[lvl].fmin; cur.fmax = LV[lvl].fmax; cur.f = LV[lvl].fmin;
    points = notesDone = wrongs = 0; left = LV[lvl].seconds; autoT = 0; wrongT = 0; doneT = 0;
    real = (BassIn::active() && !BassIn::faking()) || Test::fakeBass;
    BassIn::clearNotes();
    pc = -1; next();
  }
  void next() {
    int old = pc;
    do pc = lv().naturals ? NATURAL[U::randi(0, 6)] : U::randi(0, 11); while (pc == old);
    bool accidental = std::find(std::begin(NATURAL), std::end(NATURAL), pc) == std::end(NATURAL);
    flatName = accidental ? U::randi(0, 1) == 1 : Store::getBool("flats", false);
    found.clear();
  }
  std::vector<std::pair<int, int>> places() const {
    std::vector<std::pair<int, int>> v;
    for (int s = 0; s < neck.strings(); s++)
      for (int f = lv().fmin; f <= lv().fmax; f++) if (Music::midiAt(s, f) % 12 == pc) v.push_back({s, f});
    return v;
  }
  bool isFound(int s, int f) const { for (auto& p : found) if (p.first == s && p.second == f) return true; return false; }
  void take(int s, int f) {
    int m = Music::midiAt(s, f);
    if (m % 12 != pc) {
      wrongs++; left = std::max(0.f, left - 2); wrongT = 0.6f; wrongS = s; wrongF = f;
      A::sfx("wrong", 0.6f); Band::note(Band::BASS, m, 0.5f, 0.4);
      Gfx::floatText(neck.fretX(f), neck.stringY(s) - 26, "-2 s", Rgb{255, 120, 110}, 20);
      return;
    }
    if (isFound(s, f)) return;
    found.push_back({s, f}); points++;
    Band::note(Band::BASS, m, 0.9f, 0.7);
    Gfx::burst(neck.fretX(f), neck.stringY(s), Rgb{140, 255, 170}, 8, 80);
    if (!lv().all || found.size() >= places().size()) noteDone();
    else A::sfx("tap", 0.6f);
  }
  void noteDone() {
    notesDone++;
    if (lv().all) { points++; Gfx::floatText(800, 250, "+1", Rgb{255, 220, 120}, 26); }
    A::sfx("right", 0.7f);
    doneT = 0.35f; lastPc = pc; askedT = 0.6f;
  }
  void play(double) override {
    if (doneInput()) return;
    keyNav(false);
    if (doneT > 0) return;
    int s, f;
    if (cur.pick(neck, s, f)) {
      if (real) Band::note(Band::BASS, Music::midiAt(s, f), 0.5f, 0.5);
      else take(s, f);
    }
    if (real) for (float m : playedPitches()) {
      int p = ((int)std::lround(m) % 12 + 12) % 12;
      if (p != pc && p == lastPc && askedT > 0) continue;
      if (p == pc) { points += 2; Gfx::burst(640, 260, Rgb{140, 255, 170}, 12, 110); noteDone(); }
      else { wrongs++; left = std::max(0.f, left - 2); A::sfx("wrong", 0.6f); Gfx::floatText(640, 330, Music::pcName(p, flatName) + "?", Rgb{255, 130, 120}, 26); }
    }
  }
  void tick(double dt) override {
    wrongT = std::max(0.f, wrongT - (float)dt);
    if (done) return;
    BassIn::update();
    if (doneT > 0) { doneT -= (float)dt; if (doneT <= 0) next(); return; }
    // what still rings from the note before is no answer to this one
    if (askedT > 0) askedT -= (float)dt;
    left -= (float)dt;
    if (Test::autoplay) {
      autoT += (float)dt;
      if (autoT > 0.45f) {
        autoT = 0;
        if (Test::fakeBass) BassIn::fake(Music::midiAt(1, 0) + ((pc - Music::midiAt(1, 0)) % 12 + 12) % 12, A::heardFrame() + 2400);
        else for (auto& p : places()) if (!isFound(p.first, p.second)) { take(p.first, p.second); break; }
      }
    }
    if (left <= 0) {
      left = 0;
      int st = 0; for (int k = 0; k < 3; k++) if (points >= lv().thr[k]) st = k + 1;
      endWith(st);
    }
  }
  std::string info() override { return "points " + std::to_string(points) + " notes " + std::to_string(notesDone) + " wrong " + std::to_string(wrongs); }

  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.3f, t);
    if (picking) return;
    topBar(ctx, gameName(RUSH), levelName(level), L("points ", "Punkte ") + std::to_string(points),
           real ? L("play the note on your bass", "spiel den Ton auf deinem Bass") : L("click the neck · arrows + Space", "Griffbrett klicken · Pfeile + Leertaste"));
    // the clock
    float k = left / lv().seconds;
    meter(ctx, 64, 106, 520, 10, k, k < 0.2f ? Rgb{255, 110, 100} : Rgb{255, 190, 90});
    plain(ctx, num(std::ceil(left), 0) + " s", 600, 111, 15, "#fff2e6", Align::Left, 800);
    // the note
    ctx.fillStyle("rgba(10,8,14,0.74)"); ctx.beginPath(); ctx.roundRect(390, 150, 500, 270, 18); ctx.fill();
    plain(ctx, L("find", "finde"), 640, 182, 18, "#ffd8b8", Align::Center, 800);
    title(ctx, Music::pcName(pc, flatName), 640, 270, 130, "#ffe6b0");
    std::string sub;
    if (real) sub = L("anywhere on your bass", "irgendwo auf deinem Bass");
    else if (lv().all) sub = std::to_string(found.size()) + L(" of ", " von ") + std::to_string(places().size()) + L(" found", " gefunden");
    else sub = L("one place is enough", "ein Platz genügt");
    plain(ctx, sub, 640, 380, 18, "#fff2e6", Align::Center, 800, 460);
    // the neck
    neck.draw(ctx, true);
    // outside the range
    if (lv().fmin > 0 || lv().fmax < neck.frets) {
      ctx.fillStyle("rgba(0,0,0,0.5)");
      if (lv().fmin > 0) { float x1 = (neck.fretX(lv().fmin) + neck.fretX(lv().fmin - 1)) / 2; ctx.fillRect(neck.x, neck.y, x1 - neck.x, neck.h); }
      if (lv().fmax < neck.frets) { float x0 = (neck.fretX(lv().fmax) + neck.fretX(lv().fmax + 1)) / 2; ctx.fillRect(x0, neck.y, neck.x + neck.w - x0, neck.h); }
    }
    for (auto& p : found) neck.dot(ctx, p.first, p.second, Rgb{120, 230, 150}, Music::pcName(pc, flatName), 14);
    if (doneT > 0 && lv().all) for (auto& p : places()) neck.dot(ctx, p.first, p.second, Rgb{120, 230, 150}, Music::pcName(pc, flatName), 14);
    if (wrongT > 0) neck.dot(ctx, wrongS, wrongF, Rgb{240, 100, 90}, Music::pcName(Music::midiAt(wrongS, wrongF) % 12, flatName), 14);
    cur.draw(ctx, neck);
    bassBadge(ctx, 40, 660);
    if (done) resultPanel(ctx, doneStars >= 2 ? L("You know your neck!", "Du kennst dein Griffbrett!") : L("Time's up", "Zeit um"), doneStars,
                          {L("points: ", "Punkte: ") + std::to_string(points), L("notes completed: ", "Töne geschafft: ") + std::to_string(notesDone),
                           L("wrong: ", "daneben: ") + std::to_string(wrongs),
                           L("for the next star: ", "für den nächsten Stern: ") + (doneStars < 3 ? std::to_string(lv().thr[doneStars]) : std::string("–"))});
  }
};

void initRush() { registerState("game3", new Rush()); }
}  // namespace LE
