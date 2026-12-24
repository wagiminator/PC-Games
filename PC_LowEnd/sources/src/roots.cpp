// LOW END: Root Notes – the band plays chords, you play the root of every chord on its first beat
// (later also the fifth on beat 3). Click the fretboard, use the cursor, or play your real bass.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "songs.h"
#include "store.h"

namespace I = Input;

namespace LE {
using namespace UI;

namespace {
struct RLevel { const char *en, *de, *noteEn, *noteDe; int style; double bpm; double per; bool fifth; bool hints; };
const RLevel LV[6] = {
  {"E and A", "E und A", "two open strings, hints on the neck", "zwei leere Saiten, mit Hilfen", QUARTERS, 80, 4, false, true},
  {"I-IV-V in A", "I-IV-V in A", "the three chords of rock", "die drei Akkorde des Rock", ROCK8, 88, 4, false, true},
  {"G, C and D", "G, C und D", "new keys, hints after a mistake", "neue Tonarten, Hilfe nach Fehlern", ROCK8, 92, 4, false, false},
  {"Pop with minor", "Pop mit Moll", "I-V-vi-IV, the minor chord too", "I-V-vi-IV, auch der Mollakkord", QUARTERS, 96, 4, false, false},
  {"Root and fifth", "Grundton und Quinte", "root on 1, fifth on 3", "Grundton auf 1, Quinte auf 3", QUARTERS, 84, 4, true, false},
  {"All keys", "Alle Tonarten", "a new chord every two beats", "alle zwei Schläge ein neuer Akkord", ROCK8, 90, 2, false, false},
};
const double COUNT = 4;   // the count-in
int bassRoot(int pc) { return 28 + ((pc - 4) % 12 + 12) % 12; }
}  // namespace

struct Roots : GameState {
  struct Target { double beat; int pc; int midi; bool fifth; int grade = -1; bool wrong = false; };   // grade: -1 open, 0 missed, 1..3
  std::vector<BackChord> chords;
  std::vector<Target> targets;
  Neck neck; NeckPick cur;
  bool real = false;
  int wrongs = 0, autoNext = 0;
  double endBeat = 0;
  std::string flash; float flashT = 0; Rgb flashC{255, 255, 255};
  int lastS = -1, lastF = -1; float lastT = 0;
  bool showHelp = false;

  Roots() : GameState(ROOTS, 6) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(LV[i].en, LV[i].de); }
  std::string levelNote(int i) override { return L(LV[i].noteEn, LV[i].noteDe); }
  std::string bgName() override { return "practice"; }
  double spb() const { return 60.0 / LV[level].bpm; }

  void start(int lvl) override {
    const RLevel& v = LV[lvl];
    chords.clear(); targets.clear();
    U::Rng r((unsigned)U::randi(1, 1 << 30));
    int bars = 12;
    auto add = [&](int pc, int q) { double b = chords.empty() ? 0 : chords.back().beat + chords.back().beats; chords.push_back({b, v.per, bassRoot(pc), q}); };
    if (lvl == 0) {
      static const int P[2][12] = {{4, 4, 9, 9, 4, 4, 9, 4, 9, 9, 4, 4}, {4, 9, 4, 9, 9, 9, 4, 4, 9, 4, 9, 4}};
      int k = (int)(r() * 2);
      for (int i = 0; i < bars; i++) add(P[k][i], 0);
    } else {
      static const int KEYS3[3] = {7, 0, 2};
      static const int KEYS4[5] = {0, 7, 2, 9, 4};
      int key = lvl == 1 ? 9 : lvl == 2 ? KEYS3[(int)(r() * 3)] : lvl == 3 ? KEYS4[(int)(r() * 5)] : lvl == 4 ? (r() < 0.5 ? 9 : 4) : (int)(r() * 12);
      std::vector<std::vector<std::pair<int, int>>> progs;
      if (lvl == 3) progs = {{{0, 0}, {7, 0}, {9, 1}, {5, 0}}, {{9, 1}, {5, 0}, {0, 0}, {7, 0}}};
      else if (lvl == 5) progs = {{{0, 0}, {9, 1}, {5, 0}, {7, 0}}, {{0, 0}, {2, 1}, {7, 0}, {0, 0}}, {{0, 0}, {4, 1}, {5, 0}, {7, 0}}, {{9, 1}, {5, 0}, {0, 0}, {7, 0}}};
      else progs = {{{0, 0}, {5, 0}, {7, 0}, {0, 0}}, {{0, 0}, {0, 0}, {5, 0}, {7, 0}}, {{0, 0}, {5, 0}, {0, 0}, {7, 0}}, {{0, 0}, {7, 0}, {5, 0}, {0, 0}}};
      int n = lvl == 5 ? bars * 2 : bars;
      for (int i = 0; i < n; i += 4) {
        auto& p = progs[(int)(r() * progs.size())];
        for (int j = 0; j < 4 && i + j < n; j++) add(key + p[j].first, p[j].second);
        if (lvl == 5 && r() < 0.4) key = (key + (r() < 0.5 ? 5 : 7)) % 12;   // the key moves on
      }
      chords.back().root = bassRoot(key); chords.back().q = 0;
    }
    for (auto& c : chords) {
      targets.push_back({COUNT + c.beat, c.root % 12, c.root, false});
      if (v.fifth) targets.push_back({COUNT + c.beat + 2, (c.root + 7) % 12, c.root + 7, true});
    }
    endBeat = COUNT + chords.back().beat + chords.back().beats;
    real = (BassIn::active() && !BassIn::faking()) || Test::fakeBass;
    wrongs = 0; autoNext = 0; flashT = 0; lastT = 0; showHelp = v.hints;
    cur = NeckPick(); cur.f = 0; cur.s = 0; cur.fmax = 12;
    BassIn::clearNotes();
    Band::play(backing(v.style, chords, v.bpm, true, false), 0);
  }

  int openTarget(double b) {
    int bi = -1; double bd = 1e9;
    for (size_t i = 0; i < targets.size(); i++) {
      auto& t = targets[i];
      if (t.grade >= 0) continue;
      if (b < t.beat - 0.6 || b > t.beat + 1.2) continue;
      double d = std::fabs(b - t.beat);
      if (d < bd) { bd = d; bi = (int)i; }
    }
    return bi;
  }
  void judge(int pc, double b) {
    int i = openTarget(b);
    if (i < 0) return;
    auto& t = targets[i];
    if (pc != t.pc) {
      wrongs++; t.wrong = true;
      flash = L("that was ", "das war ") + Music::pcName(pc, Store_flats()) + " – " + L("play ", "spiel ") + Music::pcName(t.pc, Store_flats());
      flashC = Rgb{255, 130, 120}; flashT = 1.2f; A::sfx("bump", 0.5f);
      return;
    }
    double off = (b - t.beat) * spb(), a = std::fabs(off);
    t.grade = a <= 0.1 ? 3 : a <= 0.2 ? 2 : 1;
    static const char* EN[4] = {"", "late", "good", "exact!"};
    static const char* DE[4] = {"", "spät", "gut", "genau!"};
    flash = t.grade == 1 && off < 0 ? L("early", "früh") : L(EN[t.grade], DE[t.grade]);
    flashC = t.grade == 3 ? Rgb{140, 255, 160} : t.grade == 2 ? Rgb{200, 240, 150} : Rgb{255, 200, 120};
    flashT = 0.6f;
    if (t.grade >= 2) Gfx::burst(640, 250, Rgb{255, 210, 140}, 10, 100);
  }
  static bool Store_flats();
  float score() const {
    double s = 0;
    for (auto& t : targets) if (t.grade > 0) s += (t.grade == 3 ? 1 : t.grade == 2 ? 0.8 : 0.5) * (t.wrong ? 0.6 : 1);
    return targets.empty() ? 0 : (float)(s / targets.size());
  }
  int starsFor(float s) const { return s >= 0.85f ? 3 : s >= 0.65f ? 2 : s >= 0.4f ? 1 : 0; }

  void play(double) override {
    if (doneInput()) return;
    keyNav(false);
    double b = Band::beat();
    int ps, pf;
    if (cur.pick(neck, ps, pf)) {
      int m = Music::midiAt(ps, pf);
      lastS = ps; lastF = pf; lastT = 0.4f;
      if (!real) { Band::note(Band::BASS, m, 0.95f, 0.9); judge(m % 12, b); }
      else Band::note(Band::BASS, m, 0.5f, 0.5);   // with the real bass the neck is only a map
    }
    if (I::keyHit({"KeyH"})) showHelp = !showHelp;
    if (real) for (auto& p : playedNotes()) judge(((int)std::lround(p.midi) % 12 + 12) % 12, p.beat);
  }
  void tick(double dt) override {
    flashT = std::max(0.f, flashT - (float)dt); lastT = std::max(0.f, lastT - (float)dt);
    if (done) return;
    BassIn::update();
    double b = Band::beat();
    double bd = real ? Band::beatAtFrame(BassIn::decidedFrame()) : b;   // the real bass is heard a little later
    for (auto& t : targets) if (t.grade < 0 && bd > t.beat + 1.2) { t.grade = 0; flash = L("missed", "verpasst"); flashC = Rgb{255, 120, 110}; flashT = 0.6f; }
    if (Test::autoplay) {
      while (autoNext < (int)targets.size()) {
        auto& t = targets[autoNext];
        if (Test::fakeBass) { if (t.beat - b < 1.0) { BassIn::fake(t.midi, Band::frameOfBeat(t.beat)); autoNext++; } else break; }
        else if (b >= t.beat) { judge(t.pc, b); autoNext++; } else break;
      }
    }
    if (b > endBeat + 1.5) {
      int hits = 0; for (auto& t : targets) hits += t.grade > 0;
      endWith(starsFor(score()));
      (void)hits;
    }
  }
  std::string info() override {
    int n[4] = {}; for (auto& t : targets) if (t.grade >= 0) n[t.grade]++;
    return "exact " + std::to_string(n[3]) + " good " + std::to_string(n[2]) + " late " + std::to_string(n[1]) + " miss " + std::to_string(n[0]) + " wrong " + std::to_string(wrongs) + " score " + num(score() * 100, 0);
  }

  /* ---------- drawing ---------- */
  int chordAt(double musicBeat) const {
    int k = 0;
    for (size_t i = 0; i < chords.size(); i++) if (chords[i].beat <= musicBeat + 1e-6) k = (int)i;
    return k;
  }
  void chart(Canvas& ctx) {
    double b = Band::beat(), mb = b - COUNT;
    int k = mb < 0 ? 0 : chordAt(mb);
    ctx.fillStyle("rgba(10,8,14,0.74)"); ctx.beginPath(); ctx.roundRect(40, 140, 1200, 300, 16); ctx.fill();
    // the chords: now and the next ones
    float x = 70;
    for (int i = k; i < (int)chords.size() && x < 1200; i++) {
      bool now = i == k && mb >= 0;
      float w = now ? 300 : 170, h = now ? 170 : 120, y = now ? 166 : 191;
      if (x + w > 1222) break;
      ctx.fillStyle(now ? rgba(255, 170, 70, 0.95f) : rgba(40, 46, 58, 0.92f)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 14); ctx.fill();
      ctx.strokeStyle(now ? "rgba(255,236,200,0.95)" : "rgba(220,226,236,0.35)"); ctx.lineWidth(now ? 3 : 1.5f); ctx.stroke();
      title(ctx, chordName(chords[i].root % 12, chords[i].q), x + w / 2, y + h / 2 - (now ? 14 : 8), now ? 70 : 44, now ? "#1c1208" : "#fff2e6");
      if (showHelp || (now && hintNow())) {
        std::string hint = L("root ", "Grundton ") + Music::pcName(chords[i].root % 12, Store_flats());
        if (LV[level].fifth) hint += std::string(L(" · fifth ", " · Quinte ")) + Music::pcName((chords[i].root + 7) % 12, Store_flats());
        plain(ctx, hint, x + w / 2, y + h - 22, now ? 17 : 13, now ? "#2a1a0a" : "#ffd8b8", Align::Center, 800, w - 16);
      }
      x += w + 18;
    }
    // the beats of the bar
    double inBar = mb < 0 ? b : std::fmod(mb, 4.0);
    for (int i = 0; i < 4; i++) {
      bool on = (int)std::floor(inBar) == i;
      float cx = 70 + 40 + i * 70.f, cy = 395;
      ctx.fillStyle(on ? (i == 0 ? "#ffb060" : "#fff2e6") : "rgba(255,255,255,0.15)");
      ctx.beginPath(); ctx.arc(cx, cy, on ? 15 : 11, 0, U::TAU); ctx.fill();
      plain(ctx, std::to_string(i + 1), cx, cy, 13, on ? "#1c1208" : "#c8c0b8", Align::Center, 800);
    }
    plain(ctx, LV[level].fifth ? L("root on 1 · fifth on 3", "Grundton auf 1 · Quinte auf 3") : L("root on 1", "Grundton auf 1"), 420, 395, 16, "#ffd8b8", Align::Left, 800);
    if (flashT > 0) text(ctx, flash, 900, 395, 22, Gfx::hex(flashC).c_str(), Align::Center, 800);
    if (b < COUNT && b > -0.5) text(ctx, std::to_string((int)std::floor(b) + 1), 640, 260, 90, "#fff2e0", Align::Center, 800);
  }
  bool hintNow() const {
    double b = Band::beat();
    for (auto& t : targets) if (t.wrong && t.grade < 0 && std::fabs(b - t.beat) < 2) return true;
    return false;
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.35f, t);
    if (picking) return;
    float s = score();
    double b = Band::beat();
    float prog = (float)U::clamp((b - COUNT) / (endBeat - COUNT), 0, 1);
    topBar(ctx, gameName(ROOTS), levelName(level) + "  ·  " + num(LV[level].bpm, 0) + " BPM",
           L("score ", "Punkte ") + num(s * 100, 0) + " %",
           real ? L("play the roots on your bass", "spiel die Grundtöne auf deinem Bass") : L("click the neck · arrows + Space · H: hints", "Griffbrett klicken · Pfeile + Leertaste · H: Hilfen"));
    meter(ctx, 64, 110, 520, 6, prog, Rgb{255, 160, 90});
    chart(ctx);
    neck.draw(ctx, true);
    // where the root lies (hints)
    int tk = -1;
    for (size_t i = 0; i < targets.size(); i++) if (targets[i].grade < 0 && targets[i].beat > b - 1.2) { tk = (int)i; break; }
    if (tk >= 0 && (showHelp || hintNow()) && targets[tk].beat - b < 2.5)
      for (int st = 0; st < neck.strings(); st++)
        for (int f = 0; f <= 12; f++)
          if (Music::midiAt(st, f) % 12 == targets[tk].pc) neck.dot(ctx, st, f, targets[tk].fifth ? Rgb{140, 200, 255} : Rgb{255, 190, 100}, Music::pcName(targets[tk].pc, Store_flats()), 13);
    if (lastT > 0 && lastS >= 0) neck.dot(ctx, lastS, lastF, Rgb{140, 255, 170}, Music::noteName(Music::midiAt(lastS, lastF)), 15);
    cur.draw(ctx, neck);
    bassBadge(ctx, 40, 660);
    if (done) {
      int n[4] = {}; for (auto& t : targets) if (t.grade >= 0) n[t.grade]++;
      resultPanel(ctx, doneStars >= 2 ? L("Solid foundation!", "Starkes Fundament!") : L("Song over", "Song vorbei"), doneStars,
                  {L("score ", "Punkte ") + num(s * 100, 0) + " %",
                   std::string(L("exact ", "genau ")) + std::to_string(n[3]) + "  ·  " + L("good ", "gut ") + std::to_string(n[2]) + "  ·  " + L("late ", "spät ") + std::to_string(n[1]) + "  ·  " + L("missed ", "verpasst ") + std::to_string(n[0]),
                   L("wrong notes: ", "falsche Töne: ") + std::to_string(wrongs)});
    }
  }
};
bool Roots::Store_flats() { return Store::getBool("flats", false); }

void initRoots() { registerState("game1", new Roots()); }
}  // namespace LE
