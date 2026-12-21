// LOW END: Ear Trainer – ten questions a round: higher or lower, intervals, major or minor, which string,
// play a phrase back, find the root of a chord. Answers by buttons, on the neck, or with the real bass.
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
struct ELevel { const char *en, *de, *noteEn, *noteDe; bool neck; };
const ELevel LV[6] = {
  {"Higher or lower", "Höher oder tiefer", "two notes, which way?", "zwei Töne, welche Richtung?", false},
  {"Intervals", "Intervalle", "thirds, fourth, fifth, octave", "Terzen, Quarte, Quinte, Oktave", false},
  {"Major or minor", "Dur oder Moll", "the guitar plays a chord", "die Gitarre spielt einen Akkord", false},
  {"Which string?", "Welche Saite?", "after the E as a reference", "nach dem E als Bezugston", false},
  {"Play it back", "Nachspielen", "three notes, on the neck or bass", "drei Töne, am Griffbrett oder Bass", true},
  {"Find the root", "Grundton finden", "a chord, you play its root", "ein Akkord, du spielst den Grundton", true},
};
const int ROUND = 10;
const int IVS[5] = {3, 4, 5, 7, 12};
struct Sound { float at; int inst; int midi; float vel; double len; };
}  // namespace

struct Ear : GameState {
  int q = 0, right = 0;
  int answer = -1;                 // the correct choice (button levels) or pitch class (root)
  std::vector<int> phrase;         // play it back: MIDI notes
  std::vector<int> given;          // what was played back so far
  int a = 0, b = 0, qual = 0;      // the question's notes / chord
  std::vector<Sound> queue; float clock = 0, playEnd = 0;
  float resultT = 0; bool wasRight = false; std::string verdict;
  int chosen = -1;
  Neck neck; NeckPick cur;
  bool real = false;
  int lastS = -1, lastF = -1; float lastT = 0;

  Ear() : GameState(EAR, 6) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(LV[i].en, LV[i].de); }
  std::string levelNote(int i) override { return L(LV[i].noteEn, LV[i].noteDe); }
  std::string bgName() override { return "bedroom"; }
  bool flats() const { return Store::getBool("flats", false); }

  void start(int) override {
    q = 0; right = 0; neck = Neck(); neck.frets = 7; neck.x = 200; neck.w = 880; neck.y = 440; neck.h = 160;
    cur = NeckPick(); cur.fmax = 7;
    real = (BassIn::active() && !BassIn::faking()) || Test::fakeBass;
    ask();
  }
  int choices() const {
    switch (level) { case 0: return 2; case 1: return 5; case 2: return 2; case 3: return Music::stringCount(); default: return 0; }
  }
  std::string choiceName(int i) const {
    switch (level) {
      case 0: return i == 0 ? L("HIGHER", "HÖHER") : L("LOWER", "TIEFER");
      case 1: return Music::intervalName(IVS[i]);
      case 2: return i == 0 ? L("MAJOR", "DUR") : L("MINOR", "MOLL");
      case 3: return Music::noteName(Music::openString(i)) + L(" string", "-Saite");
    }
    return "";
  }
  void say(int inst, int midi, float at, float vel = 0.95f, double len = 1.0) { queue.push_back({clock + at, inst, midi, vel, len}); playEnd = std::max(playEnd, clock + at + 0.4f); }
  void ask() {
    queue.clear(); given.clear(); phrase.clear(); chosen = -1; resultT = 0; verdict.clear();
    switch (level) {
      case 0: {
        a = U::randi(28, 50);
        int d = q < 4 ? U::randi(3, 7) : q < 8 ? U::randi(2, 4) : U::randi(1, 2);
        bool up = U::randi(0, 1) == 1;
        b = a + (up ? d : -d);
        answer = up ? 0 : 1;
        break;
      }
      case 1: { int k = U::randi(0, 4); answer = k; a = U::randi(28, 38); b = a + IVS[k]; break; }
      case 2: { qual = U::randi(0, 1); answer = qual; a = U::randi(40, 51); break; }
      case 3: { answer = U::randi(0, Music::stringCount() - 1); a = Music::openString(answer); break; }
      case 4: {
        // three notes within the first frets, small steps
        int s = U::randi(0, std::min(2, Music::stringCount() - 1)), f = U::randi(0, 5);
        int m = Music::midiAt(s, f);
        phrase.push_back(m);
        for (int i = 0; i < 2; i++) {
          int step;
          do { static const int ST[8] = {-5, -3, -2, -1, 2, 3, 5, 7}; step = ST[U::randi(0, 7)]; } while (m + step < Music::openString(0) || m + step > Music::midiAt(neck.strings() - 1, 7));
          m += step; phrase.push_back(m);
        }
        break;
      }
      default: { qual = U::randi(0, 1); a = U::randi(40, 51); answer = a % 12; break; }
    }
    replay(0.5f);
  }
  void replay(float delay) {
    queue.clear(); playEnd = clock;
    switch (level) {
      case 0: case 1: say(Band::BASS, a, delay, 0.95f, 0.9); say(Band::BASS, b, delay + 1.0f, 0.95f, 0.9); break;
      case 2: say(qual ? Band::GTR_MIN : Band::GTR_MAJ, a, delay, 0.8f, 1.6); break;
      case 3: say(Band::BASS, Music::openString(Music::stringCount() == 5 ? 1 : 0), delay, 0.9f, 0.9); say(Band::BASS, a, delay + 1.3f, 0.95f, 1.0); break;
      case 4: for (size_t i = 0; i < phrase.size(); i++) say(Band::BASS, phrase[i], delay + i * 0.55f, 0.95f, 0.5); break;
      default: say(qual ? Band::GTR_MIN : Band::GTR_MAJ, a, delay, 0.8f, 1.8); break;
    }
  }
  void reveal(bool ok) {
    wasRight = ok; if (ok) right++;
    A::sfx(ok ? "right" : "wrong", 0.8f);
    resultT = ok ? 1.0f : 2.2f;
    switch (level) {
      case 0: case 2: case 3: verdict = choiceName(answer); break;
      case 1: verdict = Music::intervalName(IVS[answer]); break;
      case 4: { verdict.clear(); for (size_t i = 0; i < phrase.size(); i++) verdict += (i ? " – " : "") + Music::noteName(phrase[i]); break; }
      default: verdict = std::string(L("root ", "Grundton ")) + chordNameOf(); break;
    }
    if (!ok && level == 4) replay(0.2f);
  }
  std::string chordNameOf() const { return Music::pcName(a % 12, flats()) + (qual ? "m" : ""); }
  void choose(int i) {
    if (resultT > 0 || chosen >= 0) return;
    chosen = i; reveal(i == answer);
  }
  void playedNote(int midi, bool exact) {
    if (resultT > 0) return;
    if (level == 4) {
      given.push_back(midi);
      size_t k = given.size() - 1;
      bool ok = exact ? given[k] == phrase[k] : (given[k] - phrase[k]) % 12 == 0;
      if (!ok) { reveal(false); return; }
      if (given.size() == phrase.size()) reveal(true);
    } else if (level == 5) {
      reveal(((midi % 12) + 12) % 12 == answer);
    }
  }
  void play(double) override {
    if (doneInput()) return;
    bool neckLevel = LV[level].neck;
    keyNav(!neckLevel);
    int c = clicked();
    if (c == 50 || I::keyHit({"KeyR"}) || I::pad.pressed.count(3)) { replay(0.1f); A::sfx("tap", 0.4f); }
    if (!neckLevel) {
      if (c >= 40 && c < 40 + choices()) choose(c - 40);
      for (int i = 0; i < choices(); i++) { std::string k = "Digit" + std::to_string(i + 1); if (I::pressed.count(k)) choose(i); }
    } else {
      int s, f;
      if (cur.pick(neck, s, f)) {
        int m = Music::midiAt(s, f);
        Band::note(Band::BASS, m, 0.9f, 0.6);
        lastS = s; lastF = f; lastT = 0.4f;
        if (!real) playedNote(m, true);
      }
      if (real) for (float m : playedPitches()) playedNote((int)std::lround(m), false);
    }
  }
  void tick(double dt) override {
    clock += (float)dt; lastT = std::max(0.f, lastT - (float)dt);
    for (size_t i = 0; i < queue.size();) {
      if (queue[i].at <= clock) { Band::note(queue[i].inst, queue[i].midi, queue[i].vel, queue[i].len); queue.erase(queue.begin() + i); }
      else i++;
    }
    if (done) return;
    BassIn::update();
    if (resultT > 0) {
      resultT -= (float)dt;
      if (resultT <= 0) {
        q++;
        if (q >= ROUND) endWith(right >= 9 ? 3 : right >= 7 ? 2 : right >= 5 ? 1 : 0);
        else ask();
      }
      return;
    }
    if (Test::autoplay && queue.empty() && clock > playEnd + 0.3f) {
      if (!LV[level].neck) choose(answer);
      else if (Test::fakeBass) {
        if (level == 4) for (size_t i = 0; i < phrase.size(); i++) BassIn::fake(phrase[i], A::heardFrame() + 2400 + i * 18000);
        else BassIn::fake(28 + ((answer - 4) % 12 + 12) % 12, A::heardFrame() + 2400);
        playEnd = clock + 5;
      } else {
        if (level == 4) for (int m : phrase) playedNote(m, true);
        else playedNote(answer, true);
      }
    }
  }
  std::string info() override { return "q " + std::to_string(q) + " right " + std::to_string(right); }

  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.4f, t);
    if (picking) return;
    topBar(ctx, gameName(EAR), levelName(level), L("question ", "Frage ") + std::to_string(std::min(q + 1, ROUND)) + "/" + std::to_string(ROUND) + "  ·  " + L("right ", "richtig ") + std::to_string(right),
           LV[level].neck ? (real ? L("play on your bass · R: again", "spiel auf deinem Bass · R: nochmal") : L("click the neck · R: again", "Griffbrett klicken · R: nochmal"))
                          : L("click or 1-5 · R: again", "klicken oder 1-5 · R: nochmal"));
    ctx.fillStyle("rgba(10,8,14,0.74)"); ctx.beginPath(); ctx.roundRect(240, 152, 800, LV[level].neck ? 264 : 414, 18); ctx.fill();
    static const char* QEN[6] = {"Is the second note higher or lower?", "Which interval is this?", "Is this chord major or minor?", "Which open string was the second note?", "Play the three notes back.", "Play the root of this chord."};
    static const char* QDE[6] = {"Ist der zweite Ton höher oder tiefer?", "Welches Intervall ist das?", "Ist dieser Akkord Dur oder Moll?", "Welche leere Saite war der zweite Ton?", "Spiel die drei Töne nach.", "Spiel den Grundton dieses Akkords."};
    title(ctx, L(QEN[level], QDE[level]), 640, 196, fit(ctx, L(QEN[level], QDE[level]), 740, 32, 800, "question"));
    bool sounding = !queue.empty() || clock < playEnd;
    // a little speaker
    float sx = 640, sy = 262;
    ctx.fillStyle(sounding ? "#ffb060" : "rgba(255,255,255,0.4)");
    ctx.beginPath(); ctx.moveTo(sx - 30, sy - 10); ctx.lineTo(sx - 16, sy - 10); ctx.lineTo(sx, sy - 24); ctx.lineTo(sx, sy + 24); ctx.lineTo(sx - 16, sy + 10); ctx.lineTo(sx - 30, sy + 10); ctx.closePath(); ctx.fill();
    if (sounding) for (int k = 1; k <= 3; k++) { ctx.strokeStyle(rgba(255, 176, 96, 1 - k * 0.25f)); ctx.lineWidth(3); ctx.beginPath(); ctx.arc(sx + 2, sy, 10.f + k * 9, -0.8f, 0.8f); ctx.stroke(); }
    if (level == 3 && sounding) plain(ctx, L("first the ", "erst die ") + Music::noteName(Music::openString(Music::stringCount() == 5 ? 1 : 0)) + L(" string", "-Saite"), 640, 306, 15, "#ffd8b8", Align::Center, 700);
    button(ctx, 50, 690, 242, 180, 40, L("AGAIN (R)", "NOCHMAL (R)"), NORMAL, true, 15);
    if (!LV[level].neck) {
      int n = choices();
      float bw = n <= 2 ? 300 : n <= 4 ? 176 : 142, gap = 12, total = n * bw + (n - 1) * gap, x0 = 640 - total / 2;
      for (int i = 0; i < n; i++) {
        int st = chosen < 0 ? CHOICE : i == answer ? TOGGLE_ON : i == chosen ? NORMAL : CHOICE;
        button(ctx, 40 + i, x0 + i * (bw + gap), 370, bw, 70, choiceName(i), st, true, n > 4 ? 15 : 20);
        plain(ctx, std::to_string(i + 1), x0 + i * (bw + gap) + 12, 384, 11, "#9aa4b2", Align::Left, 800);
      }
    } else {
      if (level == 4) {
        for (size_t i = 0; i < phrase.size(); i++) {
          float x = 560 + i * 80.f;
          bool g = i < given.size();
          ctx.fillStyle(g ? "#8ee6a0" : "rgba(255,255,255,0.15)"); ctx.beginPath(); ctx.arc(x, 350, 22, 0, U::TAU); ctx.fill();
          if (g) plain(ctx, Music::noteName(given[i]), x, 350, 15, "#10140c", Align::Center, 800);
        }
      }
      neck.draw(ctx, true);
      if (lastT > 0 && lastS >= 0) neck.dot(ctx, lastS, lastF, Rgb{255, 200, 120}, Music::noteName(Music::midiAt(lastS, lastF)), 14);
      cur.draw(ctx, neck);
    }
    if (resultT > 0) {
      float y = LV[level].neck ? 385 : 500;
      if (LV[level].neck && level == 4) y = 395;
      text(ctx, (wasRight ? L("Right! ", "Richtig! ") : L("Not quite: ", "Nicht ganz: ")) + verdict, 640, LV[level].neck ? 640 + 30 : y, 24, wasRight ? "#8ef0a8" : "#ff9a8a", Align::Center, 800);
    }
    // progress
    for (int i = 0; i < ROUND; i++) { ctx.fillStyle(i < q ? "#ffb060" : "rgba(255,255,255,0.2)"); ctx.beginPath(); ctx.arc(640 - 9 * 22 / 2.f + i * 22, 136, 5, 0, U::TAU); ctx.fill(); }
    bassBadge(ctx, 40, 660);
    if (done) resultPanel(ctx, doneStars >= 2 ? L("Good ears!", "Gute Ohren!") : L("Round over", "Runde vorbei"), doneStars,
                          {L("right: ", "richtig: ") + std::to_string(right) + L(" of ", " von ") + std::to_string(ROUND)});
  }
};

void initEar() { registerState("game4", new Ear()); }
}  // namespace LE
