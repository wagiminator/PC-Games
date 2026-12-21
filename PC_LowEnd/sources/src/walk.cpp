// LOW END: Walk the Line – build a walking bass line, one note per beat, from the notes of each chord;
// CHECK it against the rules of a good walking line, then PLAY it with the band (and along on the real bass).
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
enum Deg { R = 0, D3, D5, D6, B7, OCT, APP, DEGS };
const char* DEG_LABEL[DEGS] = {"R", "3", "5", "6", "b7", "8", "→"};
struct WLevel { const char *en, *de, *noteEn, *noteDe; std::vector<std::pair<int, int>> chords; unsigned palette; };   // chords: pitch class, quality
const unsigned ALL = 0x7f;
const WLevel LV[6] = {
  {"One chord", "Ein Akkord", "two bars of A: root, fifth, octave", "zwei Takte A: Grundton, Quinte, Oktave", {{9, 2}, {9, 2}}, (1 << R) | (1 << D5) | (1 << OCT)},
  {"Two chords", "Zwei Akkorde", "A to D, the third and the approach", "A nach D, Terz und Annäherung", {{9, 2}, {9, 2}, {2, 2}, {2, 2}}, (1 << R) | (1 << D3) | (1 << D5) | (1 << OCT) | (1 << APP)},
  {"I-IV-V", "I-IV-V", "A, D, E and home", "A, D, E und zurück", {{9, 2}, {2, 2}, {4, 2}, {9, 2}}, ALL},
  {"In minor", "In Moll", "Am, Dm, E7: the minor third", "Am, Dm, E7: die kleine Terz", {{9, 1}, {2, 1}, {4, 2}, {9, 1}}, ALL},
  {"Eight bars", "Acht Takte", "a longer line", "eine längere Linie", {{9, 2}, {9, 2}, {2, 2}, {2, 2}, {9, 2}, {4, 2}, {2, 2}, {9, 2}}, ALL},
  {"Twelve-bar blues", "Zwölftakt-Blues", "the classic: A7, D7, E7", "der Klassiker: A7, D7, E7", {{9, 2}, {2, 2}, {9, 2}, {9, 2}, {2, 2}, {2, 2}, {9, 2}, {9, 2}, {4, 2}, {2, 2}, {9, 2}, {4, 2}}, ALL},
};
int bassRoot(int pc) { return 28 + ((pc - 4) % 12 + 12) % 12; }
const double BPM = 100;
}  // namespace

struct Walk : GameState {
  std::vector<int> line;          // degree per beat, -1 empty
  std::vector<std::string> err;   // per beat: the broken rule
  std::vector<std::string> messages;
  int sel = 0, fails = 0, checks = 0;
  bool playingLine = false, passed = false, bandOnly = false;
  bool real = false; int matched = 0;
  int autoStep = 0; float autoT = 0;

  Walk() : GameState(WALK, 6) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(LV[i].en, LV[i].de); }
  std::string levelNote(int i) override { return L(LV[i].noteEn, LV[i].noteDe); }
  std::string bgName() override { return "blues"; }
  const WLevel& lv() const { return LV[level]; }
  int bars() const { return (int)lv().chords.size(); }
  int root(int bar) const { return bassRoot(lv().chords[(bar + bars()) % bars()].first); }
  int qual(int bar) const { return lv().chords[(bar + bars()) % bars()].second; }
  bool flats() const { return Store::getBool("flats", false); }

  void start(int) override {
    line.assign(bars() * 4, -1); err.assign(bars() * 4, ""); messages.clear();
    sel = 0; fails = 0; checks = 0; playingLine = false; passed = false; bandOnly = false; matched = 0; autoStep = 0; autoT = 0;
    real = (BassIn::active() && !BassIn::faking()) || Test::fakeBass;
    Band::mute[Band::BASSBUS] = false; Band::stop(0.1f);
    focus(100);
  }
  void leaving() override { Band::mute[Band::BASSBUS] = false; }

  // the MIDI note of a beat (-1: empty)
  int beat1(int bar) const {
    int d = line[((bar % bars()) + bars()) % bars() * 4];
    return root(bar) + (d == OCT ? 12 : 0);
  }
  int midi(int i) const {
    int d = line[i];
    if (d < 0) return -1;
    int bar = i / 4, r = root(bar);
    switch (d) {
      case R: return r;
      case D3: return r + (qual(bar) == 1 ? 3 : 4);
      case D5: return r + 7;
      case D6: return r + 9;
      case B7: return r + 10;
      case OCT: return r + 12;
      default: {
        int target = beat1(bar + 1);
        int prev = i % 4 ? midi(i - 1) : r;
        if (prev < 0) prev = r;
        return target + (prev <= target ? -1 : 1);
      }
    }
  }
  Band::Track track() const {
    std::vector<BackChord> ch;
    for (int b = 0; b < bars(); b++) ch.push_back({b * 4.0, 4.0, root(b), qual(b)});
    Band::Track t = backing(level >= 5 ? SHUFFLE : QUARTERS, ch, BPM, false, true);
    for (int i = 0; i < (int)line.size(); i++) { int m = midi(i); if (m > 0) t.ev.push_back({(double)i, Band::BASS, m, 0.95f, 0.92}); }
    std::sort(t.ev.begin(), t.ev.end(), [](const Band::Ev& a, const Band::Ev& b) { return a.beat < b.beat; });
    t.length = bars() * 4;
    return t;
  }
  void changed() { err.assign(line.size(), ""); if (playingLine) Band::replace(track()); }
  void set(int d) {
    if (sel < 0 || sel >= (int)line.size()) return;
    if (d >= 0 && !(lv().palette & (1u << d))) return;
    line[sel] = d;
    int m = midi(sel);
    if (m > 0 && !playingLine) Band::note(Band::BASS, m, 0.9f, 0.7);
    if (d >= 0 && sel + 1 < (int)line.size()) sel++;
    focus(100 + sel);
    changed();
  }
  void check() {
    checks++;
    err.assign(line.size(), ""); messages.clear();
    int n = (int)line.size();
    auto mark = [&](int i, const std::string& m) { if (err[i].empty()) err[i] = m; if (std::find(messages.begin(), messages.end(), m) == messages.end()) messages.push_back(m); };
    for (int i = 0; i < n; i++) {
      if (line[i] < 0) { mark(i, L("Fill every beat.", "Füll jeden Schlag.")); continue; }
      int beat = i % 4;
      if (beat == 0 && line[i] != R && line[i] != OCT) mark(i, L("Beat 1 is the root of the chord (R or 8).", "Auf Schlag 1 gehört der Grundton (R oder 8)."));
      if (line[i] == APP && beat != 3) mark(i, L("The approach note (→) belongs on beat 4.", "Der Annäherungston (→) gehört auf Schlag 4."));
    }
    for (int i = 0; i < n; i++) {
      int j = (i + 1) % n;
      int a = midi(i), b = midi(j);
      if (a < 0 || b < 0) continue;
      if (a == b) mark(j, L("Keep walking: change the note on every beat.", "Weiterlaufen: Wechsle auf jedem Schlag den Ton."));
      int d = std::abs(a - b);
      bool octave = d == 12 && i / 4 == j / 4 && ((line[i] == R && line[j] == OCT) || (line[i] == OCT && line[j] == R));
      if (d > 9 && !octave) mark(j, L("Too big a jump – try the other octave (R or 8).", "Zu großer Sprung – nimm die andere Oktave (R oder 8)."));
      if (i % 4 == 3 && !(d <= 2 || d == 5 || d == 7)) mark(i, L("Beat 4 leads into the next chord: a step away, or its fifth.", "Schlag 4 führt zum nächsten Akkord: einen Schritt daneben oder seine Quinte."));
    }
    if (messages.empty()) {
      passed = true;
      int st = fails == 0 ? 3 : fails <= 2 ? 2 : 1;
      if (!playingLine) togglePlay();
      endWith(st);
    } else {
      fails++; A::sfx("wrong", 0.7f);
      for (int i = 0; i < n; i++) if (!err[i].empty()) { sel = i; focus(100 + i); break; }
    }
  }
  void togglePlay() {
    playingLine = !playingLine;
    if (playingLine) { Band::play(track(), 0); matched = 0; BassIn::clearNotes(); Band::mute[Band::BASSBUS] = bandOnly; }
    else Band::stop(0.2f);
    A::sfx("tap", 0.5f);
  }
  void play(double) override {
    if (doneInput()) return;
    keyNav(true);
    int c = clicked();
    if (c >= 100 && c < 100 + (int)line.size()) { sel = c - 100; int m = midi(sel); if (m > 0 && !playingLine) Band::note(Band::BASS, m, 0.8f, 0.6); else A::sfx("tap", 0.4f); }
    if (c >= 20 && c < 20 + DEGS) set(c - 20);
    if (c == 27) set(-1);
    if (c == 60 || I::keyHit({"Space"})) togglePlay();
    if (c == 61 || I::keyHit({"KeyC"})) check();
    if (c == 62) { line.assign(line.size(), -1); sel = 0; changed(); messages.clear(); A::sfx("page", 0.5f); }
    if (c == 63) { bandOnly = !bandOnly; Band::mute[Band::BASSBUS] = bandOnly && playingLine; }
    // digits put a degree on the selected beat
    int slot = 0;
    for (int d = 0; d < DEGS; d++) {
      if (!(lv().palette & (1u << d))) continue;
      slot++;
      if (I::pressed.count("Digit" + std::to_string(slot))) set(d);
    }
    if (I::keyHit({"Backspace", "Delete"})) { set(-1); }
    if (I::keyHit({"Tab"})) { sel = (sel + 1) % (int)line.size(); focus(100 + sel); }
    // playing along
    if (real && playingLine) for (auto& p : playedNotes()) {
      double len = bars() * 4.0, b = std::fmod(std::max(0.0, p.beat), len);
      int i = (int)std::lround(b) % (int)line.size();
      if (std::fabs(b - std::lround(b)) < 0.25 && midi(i) > 0 && ((int)std::lround(p.midi) - midi(i)) % 12 == 0) { matched++; Gfx::burst(slotX(i) + 28, slotY(i) + 30, Rgb{140, 255, 170}, 6, 70); }
    }
  }
  void tick(double dt) override {
    BassIn::update();
    if (done || !Test::autoplay) return;
    // the autoplay builds a line that follows the rules
    autoT += (float)dt;
    if (autoT < 0.08f) return;
    autoT = 0;
    if (autoStep < (int)line.size()) {
      int i = autoStep, bar = i / 4, beat = i % 4;
      bool hasApp = lv().palette & (1u << APP), has3 = lv().palette & (1u << D3);
      int d;
      if (beat == 0) {
        int prev = i > 0 ? midi(i - 2) : -1;   // compare with beat 3 of the bar before
        int r = root(bar);
        d = prev < 0 ? R : (std::abs(prev - r) <= std::abs(prev - r - 12) ? R : OCT);
        if (prev > 0 && d == R && std::abs(prev - r) == 0) d = OCT;
      } else {
        bool down = line[bar * 4] == OCT;
        if (beat == 1) d = down ? (lv().palette & (1u << B7) ? B7 : D5) : (has3 ? D3 : D5);
        else if (beat == 2) d = down ? (lv().palette & (1u << B7) ? D5 : R) : (has3 ? D5 : OCT);
        else d = hasApp ? APP : D5;
      }
      sel = i; set(d);
      autoStep++;
    } else if (autoStep == (int)line.size()) { autoStep++; check(); }
  }
  std::string info() override {
    std::string s = "checks " + std::to_string(checks) + " fails " + std::to_string(fails) + (passed ? " passed" : "");
    for (auto& m : messages) s += " | " + m;
    return s;
  }

  /* ---------- drawing ---------- */
  float slotX(int i) const { int bar = i / 4, col = bar % 4; return 60 + col * 292 + 8 + (i % 4) * 66; }
  float slotY(int i) const { int bar = i / 4, row = bar / 4; return 168 + row * 112 + 26; }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.4f, t);
    if (picking) return;
    topBar(ctx, gameName(WALK), levelName(level) + "  ·  " + num(BPM, 0) + " BPM",
           L("checks ", "Prüfungen ") + std::to_string(checks),
           L("click a beat, then a note · keys 1-7 · C: check · Space: play", "Schlag anklicken, dann Ton · Tasten 1-7 · C: prüfen · Leertaste: spielen"));
    int rows = (bars() + 3) / 4;
    ctx.fillStyle("rgba(10,8,14,0.74)"); ctx.beginPath(); ctx.roundRect(40, 146, 1200, rows * 112 + 20, 16); ctx.fill();
    double pb = playingLine ? std::fmod(std::max(0.0, Band::beat()), bars() * 4.0) : -1;
    for (int bar = 0; bar < bars(); bar++) {
      float bx = 60 + (bar % 4) * 292, by = 168 + (bar / 4) * 112;
      plain(ctx, chordName(root(bar) % 12, qual(bar)), bx + 6, by + 12, 17, "#ffe6b0", Align::Left, 800);
      plain(ctx, std::to_string(bar + 1), bx + 272, by + 12, 12, "#9aa4b2", Align::Right, 800);
      ctx.strokeStyle("rgba(255,255,255,0.25)"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(bx + 280, by + 26); ctx.lineTo(bx + 280, by + 96); ctx.stroke();
      for (int k = 0; k < 4; k++) {
        int i = bar * 4 + k;
        float x = slotX(i), y = slotY(i), w = 58, h = 66;
        region(100 + i, x, y, w, h);
        bool s = i == sel, hov = hovered() == 100 + i, now = pb >= 0 && (int)std::floor(pb) == i;
        Rgb bg = !err[i].empty() ? Rgb{150, 52, 46} : line[i] < 0 ? Rgb{36, 40, 50} : line[i] == APP ? Rgb{70, 90, 140} : line[i] == R || line[i] == OCT ? Rgb{150, 96, 40} : Rgb{58, 96, 80};
        if (now) bg = Rgb{240, 190, 90};
        ctx.fillStyle(rgba(bg.r, bg.g, bg.b, 0.95f)); ctx.beginPath(); ctx.roundRect(x, y, w, h, 10); ctx.fill();
        ctx.strokeStyle(s ? "#ffe08a" : hov ? "rgba(255,255,255,0.7)" : "rgba(255,255,255,0.2)"); ctx.lineWidth(s ? 3.5f : 1.5f); ctx.stroke();
        if (line[i] >= 0) {
          text(ctx, DEG_LABEL[line[i]], x + w / 2, y + 26, 24, now ? "#1c1208" : "#fff6e6", Align::Center, 800);
          plain(ctx, Music::noteName(midi(i)), x + w / 2, y + 52, 13, now ? "#2a1a0a" : "#ffd8b8", Align::Center, 700);
        } else plain(ctx, std::to_string(k + 1), x + w / 2, y + h / 2, 16, "rgba(255,255,255,0.3)", Align::Center, 700);
      }
    }
    // the palette
    float py = 168 + rows * 112 + 14;
    plain(ctx, L("notes of the chord:", "Töne des Akkords:"), 60, py + 26, 15, "#ffd8b8", Align::Left, 800);
    int slot = 0;
    float x = 230;
    for (int d = 0; d < DEGS; d++) {
      if (!(lv().palette & (1u << d))) continue;
      slot++;
      button(ctx, 20 + d, x, py, 64, 52, DEG_LABEL[d], CHOICE, true, 22);
      plain(ctx, std::to_string(slot), x + 8, py + 10, 10, "#9aa4b2", Align::Left, 800);
      x += 72;
    }
    button(ctx, 27, x + 8, py, 110, 52, L("CLEAR", "LEEREN"), QUIET, true, 15);
    // what the degree means, for the selected beat
    if (sel >= 0 && sel < (int)line.size()) {
      int bar = sel / 4;
      std::string third = qual(bar) == 1 ? L("minor third", "kleine Terz") : L("major third", "große Terz");
      std::string help = chordName(root(bar) % 12, qual(bar)) + ":  R " + Music::pcName(root(bar), flats()) + "  ·  3 " + Music::pcName(root(bar) + (qual(bar) == 1 ? 3 : 4), flats()) + " (" + third + ")  ·  5 " +
                         Music::pcName(root(bar) + 7, flats()) + "  ·  6 " + Music::pcName(root(bar) + 9, flats()) + "  ·  b7 " + Music::pcName(root(bar) + 10, flats()) + "  ·  → " + L("a step to the next root", "Schritt zum nächsten Grundton");
      plain(ctx, help, 60, py + 76, 15, "#c8c0b8", Align::Left, 700, 1160);
    }
    // buttons and messages
    float ay = py + 100;
    button(ctx, 60, 60, ay, 200, 50, playingLine ? L("STOP", "STOPP") : L("PLAY", "ABSPIELEN"), playingLine ? TOGGLE_ON : NORMAL, true, 18);
    button(ctx, 61, 272, ay, 200, 50, L("CHECK", "PRÜFEN"), PRIMARY, true, 18);
    button(ctx, 62, 484, ay, 160, 50, L("CLEAR ALL", "ALLES LEEREN"), QUIET, true, 15);
    if (real) button(ctx, 63, 656, ay, 180, 50, bandOnly ? L("BAND ONLY", "NUR BAND") : L("WITH BASS", "MIT BASS"), bandOnly ? TOGGLE_ON : NORMAL, true, 15);
    float my = ay + 4;
    if (real && playingLine) { plain(ctx, L("played along: ", "mitgespielt: ") + std::to_string(matched), 860, my + 20, 15, "#8ef0a8", Align::Left, 800); my += 30; }
    for (size_t k = 0; k < messages.size() && k < 3; k++) plain(ctx, "• " + messages[k], 860, my + 20 + k * 22, 14, "#ffb0a0", Align::Left, 700, 380);
    bassBadge(ctx, 40, 660);
    if (done) resultPanel(ctx, L("That line walks!", "Diese Linie läuft!"), doneStars,
                          {L("checks needed: ", "Prüfungen gebraucht: ") + std::to_string(checks), L("The band keeps playing your line.", "Die Band spielt deine Linie weiter.")});
  }
};

void initWalk() { registerState("game2", new Walk()); }
}  // namespace LE
