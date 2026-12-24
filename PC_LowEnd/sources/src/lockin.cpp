// LOW END: Lock In – play the bass part of a song in time, judged by how exactly you hit each note.
// Also the gigs: three songs in a row in front of a crowd.
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "songs.h"

namespace I = Input;

namespace LE {
using namespace UI;

namespace {
const float HIT_X = 250, PX_PER_SEC = 330;
// how far off the beat a note may be, in seconds: exact, good, just counted. The first levels forgive more.
struct Windows { double perfect, good, ok; };
const Windows WINDOWS[3] = {{0.060, 0.120, 0.180}, {0.050, 0.100, 0.150}, {0.040, 0.080, 0.130}};
const int LEVEL_STYLE[6] = {QUARTERS, ROCK8, PUNK, RIFF, FUNK, SHUFFLE};
const int GIG_STYLES[6][3] = {{QUARTERS, ROCK8, QUARTERS}, {ROCK8, RIFF, PUNK}, {RIFF, PUNK, FUNK}, {FUNK, SHUFFLE, RIFF}, {PUNK, FUNK, SHUFFLE}, {RIFF, FUNK, PUNK}};
}  // namespace

struct LockIn : GameState {
  Chart chart;
  std::vector<int> judge;          // -1 open, 0 miss, 1 ok, 2 good, 3 exact, 4 wrong note
  std::vector<float> offs;         // seconds, + late
  std::vector<float> recent;       // the last offsets for the groove meter
  int streak = 0, best = 0, extra = 0;
  std::string flash; float flashT = 0; Rgb flashC{255, 255, 255};
  bool over = false, real = false;
  int song = 0, songs = 1; std::vector<int> songStars;
  float hype = 0.5f, breakT = 0;
  int autoNext = 0;
  std::vector<Played> played;      // everything the bass played in this song
  Windows win = WINDOWS[0];
  bool adjusted = false;           // the timing has been adjusted to the input during this song

  LockIn() : GameState(LOCKIN, 6) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + styleName(LEVEL_STYLE[i]); }
  std::string levelNote(int i) override {
    static const char* EN[6] = {"one note on every beat", "eighth notes, a passing note", "fast and steady", "root, fifth, octave, seventh", "sixteenths and space", "a swinging twelve-bar"};
    static const char* DE[6] = {"ein Ton auf jedem Schlag", "Achtel, ein Durchgangston", "schnell und gleichmäßig", "Grundton, Quinte, Oktave, Septime", "Sechzehntel und Pausen", "ein swingender Zwölftakter"};
    return L(EN[i], DE[i]);
  }
  std::string bgName() override { return gig >= 0 ? venues()[gig].bg : "lockin"; }
  void start(int lvl) override {
    songs = gig >= 0 ? 3 : 1; song = 0; songStars.clear();
    hype = 0.5f;
    startSong(gig >= 0 ? GIG_STYLES[std::clamp(gig, 0, 5)][0] : LEVEL_STYLE[lvl]);
    if (gig >= 0) A::ambience(0, "crowd", 0.25f);
  }
  void startSong(int style) {
    chart = makeSong(style, (unsigned)U::randi(1, 1 << 30), gig >= 0 ? 16 : 20);
    win = WINDOWS[std::clamp(gig >= 0 ? gig : level, 0, 5) / 2];
    judge.assign(chart.notes.size(), -1); offs.assign(chart.notes.size(), 0);
    recent.clear(); streak = 0; best = 0; extra = 0; over = false; breakT = 0; autoNext = 0; played.clear(); adjusted = false; tried = 0;
    real = BassIn::active() && !BassIn::faking();
    if (Test::fakeBass) real = true;
    Band::mute[Band::BASSBUS] = real;
    BassIn::clearNotes();
    Band::play(chart.track, 0);
  }
  void leaving() override { Band::mute[Band::BASSBUS] = false; A::ambience(0, "", 0); }
  double spb() const { return 60.0 / chart.track.bpm; }
  // the best open note near beat b (within the widest window)
  int nearest(double b) {
    int bi = -1; double bd = 1e9;
    for (size_t i = 0; i < chart.notes.size(); i++) {
      if (judge[i] >= 0) continue;
      double d = std::fabs(b - chart.notes[i].beat) * spb();
      if (d < bd) { bd = d; bi = (int)i; }
      if (chart.notes[i].beat > b + 1) break;
    }
    return bd <= win.ok ? bi : -1;
  }
  void hit(int i, double b, bool pitchOk) {
    double off = (b - chart.notes[i].beat) * spb();
    double a = std::fabs(off);
    int j = a <= win.perfect ? 3 : a <= win.good ? 2 : 1;
    if (!pitchOk) j = 4;
    judge[i] = j; offs[i] = (float)off;
    if (j != 4) { recent.push_back((float)off); if (recent.size() > 8) recent.erase(recent.begin()); }
    streak = j >= 2 && j != 4 ? streak + 1 : 0; best = std::max(best, streak);
    if (!real) Band::mute[Band::BASSBUS] = false;
    static const char* EN[5] = {"", "", "good", "exact!", "wrong note"};
    static const char* DE[5] = {"", "", "gut", "genau!", "falscher Ton"};
    if (j == 1) flash = off < 0 ? L("early", "zu früh") : L("late", "zu spät");
    else flash = L(EN[j], DE[j]);
    flashC = j == 3 ? Rgb{140, 255, 160} : j == 2 ? Rgb{200, 240, 150} : j == 4 ? Rgb{255, 130, 120} : Rgb{255, 200, 120};
    flashT = 0.5f;
    hype = U::clamp(hype + (j == 3 ? 0.02f : j == 2 ? 0.01f : -0.01f), 0, 1);
    if (j >= 2 && j != 4) Gfx::burst(HIT_X, stringY(chart.notes[i].string), Rgb{255, 210, 140}, 8, 90);
  }
  float stringY(int s) const { int n = Music::stringCount(); float top = 280, bottom = 500; return bottom - (bottom - top) * s / std::max(1, n - 1); }
  float accuracy() const {
    double sum = 0; int n = 0;
    for (int j : judge) { if (j < 0) continue; n++; sum += j == 3 ? 1 : j == 2 ? 0.75 : j == 1 ? 0.45 : j == 4 ? 0.25 : 0; }
    return n ? (float)(sum / n) : 0;
  }
  int starsFor(float acc) const { return acc >= 0.88f ? 3 : acc >= 0.72f ? 2 : acc >= 0.5f ? 1 : 0; }
  float groove() const { if (recent.empty()) return 0; float s = 0; for (float o : recent) s += o; return s / recent.size(); }
  void songDone() {
    int st = starsFor(accuracy());
    songStars.push_back(st);
    if (song + 1 < songs) { breakT = 3.5f; A::sfx("cheer", 0.6f + hype * 0.4f); return; }
    over = true;
    int sum = 0; for (int s : songStars) sum += s;
    int total = (int)std::lround((float)sum / songStars.size());
    if (gig >= 0) { setGigPlayed(gig, total); A::sfx("cheer"); }
    else finish(total);
    A::sfx(total >= 2 ? "done" : "wrong");
    focus(30);
  }
  void play(double) override {
    int c = clicked();
    if (over) {
      if (c == 30) { A::sfx("ok"); start(level); }
      if (c == 31) { A::sfx("back"); if (gig >= 0) leave(); else toPicker(); }
      if (c == 32) leave();
      return;
    }
    if (breakT > 0) return;
    double b = Band::beat();
    bool press = I::pressed.count("Space") || I::pressed.count("Enter") || I::pressed.count("NumpadEnter") || I::mouse.clicked || I::pad.pressed.count(0) ||
                 I::pressed.count("KeyJ") || I::pressed.count("KeyF");
    if (press && !real) { int i = nearest(b); if (i >= 0) hit(i, b, true); else if (b > chart.startBeat - 0.5) { extra++; streak = 0; } }
  }
  bool samePitch(int i, float midi) const { int d = (int)std::lround(midi) - chart.notes[i].midi; return ((d % 12) + 12) % 12 == 0; }
  // a note of the real bass
  void judgePlayed(const Played& p) {
    // a stray sound just before (a fret, a finger) may have taken the note: the right pitch still gets it
    int i = -1; double bd = win.ok;
    for (size_t k = 0; k < chart.notes.size() && chart.notes[k].beat < p.beat + 1; k++) {
      if (judge[k] != -1 && judge[k] != 4) continue;
      double d = std::fabs(p.beat - chart.notes[k].beat) * spb();
      if (d <= bd && samePitch((int)k, p.midi)) { bd = d; i = (int)k; }
    }
    if (i >= 0) { hit(i, p.beat, true); return; }
    i = nearest(p.beat);
    if (i >= 0) { hit(i, p.beat, false); return; }
    if (p.beat > chart.startBeat - 0.5) extra++;
  }
  // Sound card, cable and speakers delay every note by the same time. When the input was never calibrated, that time
  // shows as soon as a few notes came equally late: take it out and judge the song again from its start.
  size_t tried = 0;
  void adjustTiming() {
    if (adjusted || played.size() < 6 || played.size() == tried) return;
    tried = played.size();
    // try every delay: how many notes meet the right pitch on the beat?
    const int STEPS = 81; const double UNIT = 0.005;   // 0 .. 400 ms
    int fits[STEPS]; double sum[STEPS];
    for (int s = 0; s < STEPS; s++) {
      fits[s] = 0; sum[s] = 0;
      for (auto& p : played) {
        double bd = 0.045, be = 0; bool ok = false;
        for (size_t k = 0; k < chart.notes.size(); k++) {
          double d = (p.beat - chart.notes[k].beat) * spb() - s * UNIT;
          if (d < -0.1) break;
          if (std::fabs(d) < bd && samePitch((int)k, p.midi)) { bd = std::fabs(d); be = d; ok = true; }
        }
        if (ok) { fits[s]++; sum[s] += be; }
      }
    }
    int top = *std::max_element(fits, fits + STEPS);
    if (top < 6 || top * 3 < (int)played.size() * 2) return;
    int from = 0; while (fits[from] < top) from++;
    int to = from; while (to + 1 < STEPS && fits[to + 1] == top) to++;
    // even eighth notes fit one note later as well: wait until the changing pitches have decided it
    for (int s = 0; s < STEPS; s++) if ((s < from - 16 || s > to + 16) && fits[s] > top - 3) return;
    int mid = (from + to) / 2;
    double m = mid * UNIT + sum[mid] / top;
    if (m < 0.045) return;
    adjusted = true;
    BassIn::offsetFrames += m * Band::RATE;
    if (!BassIn::faking()) BassIn::saveSettings();
    judge.assign(chart.notes.size(), -1); offs.assign(chart.notes.size(), 0);
    recent.clear(); streak = best = extra = 0;
    for (auto& p : played) { p.beat -= m / spb(); judgePlayed(p); }
    markMisses(Band::beatAtFrame(BassIn::decidedFrame()));
    flash = std::string(L("timing adjusted: ", "Timing angepasst: ")) + num((float)(m * 1000), 0) + " ms"; flashC = Rgb{160, 210, 255}; flashT = 1.6f;
  }
  void markMisses(double b) {
    for (size_t i = 0; i < chart.notes.size(); i++) {
      if (judge[i] >= 0) continue;
      if ((b - chart.notes[i].beat) * spb() > win.ok) {
        judge[i] = 0; streak = 0; hype = U::clamp(hype - 0.03f, 0, 1);
        if (!real) Band::mute[Band::BASSBUS] = true;
        flash = L("miss", "verpasst"); flashC = Rgb{255, 120, 110}; flashT = 0.4f;
      } else if (chart.notes[i].beat > b + 1) break;
    }
  }
  void tick(double dt) override {
    flashT = std::max(0.f, flashT - (float)dt);
    if (over) return;
    if (breakT > 0) {
      breakT -= (float)dt;
      if (breakT <= 0) { song++; startSong(GIG_STYLES[std::clamp(gig, 0, 5)][song]); }
      return;
    }
    BassIn::update();
    double b = Band::beat();
    // A note of the real bass is known a tenth of a second after it was plucked, later still with a slow cable: a chart
    // note counts as missed only when everything played up to the end of its window has been heard.
    if (real) {
      for (auto& p : playedNotes()) { played.push_back(p); judgePlayed(p); }
      adjustTiming();
      markMisses(Band::beatAtFrame(BassIn::decidedFrame()));
    } else markMisses(b);
    // the autoplay
    if (Test::autoplay) {
      while (autoNext < (int)chart.notes.size()) {
        auto& n = chart.notes[autoNext];
        if (Test::fakeBass) { if (n.beat - b < 1.0) { BassIn::fake(n.midi, Band::frameOfBeat(n.beat)); autoNext++; } else break; }
        else { if (b >= n.beat) { if (judge[autoNext] < 0) hit(autoNext, b, true); autoNext++; } else break; }
      }
    }
    if (b > chart.endBeat + 1.5) songDone();
  }
  std::string info() override {
    int n[5] = {}; for (int j : judge) if (j >= 0) n[j]++;
    return "song " + std::to_string(song) + " exact " + std::to_string(n[3]) + " good " + std::to_string(n[2]) + " ok " + std::to_string(n[1]) + " miss " + std::to_string(n[0]) + " wrong " + std::to_string(n[4]) + " acc " + num(accuracy() * 100, 0);
  }

  /* ---------- drawing ---------- */
  void highway(Canvas& ctx) {
    double b = Band::beat();
    int ns = Music::stringCount();
    float x0 = 40, x1 = 1240;
    ctx.fillStyle("rgba(10,8,14,0.78)"); ctx.beginPath(); ctx.roundRect(x0, 196, x1 - x0, 340, 16); ctx.fill();
    // beat lines
    float pxb = (float)(PX_PER_SEC * spb());
    for (double k = std::floor(b) - 2; k < b + 14; k += 1) {
      float x = HIT_X + (float)(k - b) * pxb;
      if (x < x0 || x > x1) continue;
      bool bar = std::fmod(k - chart.startBeat + 400, 4.0) == 0;
      ctx.strokeStyle(bar ? "rgba(255,255,255,0.22)" : "rgba(255,255,255,0.08)"); ctx.lineWidth(bar ? 2 : 1);
      ctx.beginPath(); ctx.moveTo(x, 250); ctx.lineTo(x, 525); ctx.stroke();
    }
    // the drums above
    for (auto& d : chart.drums) {
      float x = HIT_X + (float)(d.first - b) * pxb;
      if (x < x0 + 10 || x > x1 - 10) continue;
      if (d.second == 0) { ctx.fillStyle("rgba(255,170,120,0.7)"); ctx.beginPath(); ctx.arc(x, 226, 8, 0, U::TAU); ctx.fill(); }
      else { ctx.strokeStyle("rgba(170,200,255,0.75)"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(x - 6, 220); ctx.lineTo(x + 6, 232); ctx.moveTo(x + 6, 220); ctx.lineTo(x - 6, 232); ctx.stroke(); }
    }
    plain(ctx, L("kick", "Bassdrum"), x0 + 14, 214, 11, "rgba(255,190,150,0.8)", Align::Left, 800);
    plain(ctx, "snare", x0 + 14, 238, 11, "rgba(180,210,255,0.8)", Align::Left, 800);
    // strings
    for (int s = 0; s < ns; s++) {
      float y = stringY(s);
      ctx.strokeStyle("rgba(230,224,210,0.55)"); ctx.lineWidth(4.2f - 2.4f * s / std::max(1, ns - 1));
      ctx.beginPath(); ctx.moveTo(x0 + 50, y); ctx.lineTo(x1 - 10, y); ctx.stroke();
      text(ctx, Music::noteName(Music::openString(s)), x0 + 26, y, 17, "#ffe6b0", Align::Center, 800);
    }
    // the hit line
    ctx.fillStyle("rgba(255,200,120,0.15)"); ctx.fillRect(HIT_X - 22, 250, 44, 275);
    ctx.strokeStyle("#ffc878"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(HIT_X, 250); ctx.lineTo(HIT_X, 525); ctx.stroke();
    // notes (clipped to the highway)
    ctx.save(); ctx.clipRect(x0, 196, x1 - x0, 340);
    for (size_t i = 0; i < chart.notes.size(); i++) {
      const auto& n = chart.notes[i];
      float x = HIT_X + (float)(n.beat - b) * pxb;
      if (x > x1 + 30) break;
      float len = (float)(n.len * pxb);
      if (x + len < x0) continue;
      float y = stringY(n.string);
      int j = judge[i];
      float a = j == 0 ? 0.35f : 1;
      Rgb c = j >= 2 && j != 4 ? Rgb{120, 230, 140} : j == 1 ? Rgb{240, 200, 110} : j == 0 || j == 4 ? Rgb{220, 90, 80} : Rgb{255, 140, 70};
      ctx.globalAlpha(a);
      if (len > 30) { ctx.fillStyle(rgba(c.r, c.g, c.b, 0.35f)); ctx.beginPath(); ctx.roundRect(x, y - 6, len, 12, 6); ctx.fill(); }
      ctx.fillStyle(rgba(c.r, c.g, c.b, 1)); ctx.beginPath(); ctx.roundRect(x - 17, y - 15, 34, 30, 9); ctx.fill();
      ctx.strokeStyle("rgba(0,0,0,0.5)"); ctx.lineWidth(1.5f); ctx.stroke();
      text(ctx, std::to_string(n.fret), x, y, 17, "#1a1008", Align::Center, 800);
      ctx.globalAlpha(1);
    }
    ctx.restore();
    if (flashT > 0) text(ctx, flash, HIT_X, 180, 22, Gfx::hex(flashC).c_str(), Align::Center, 800);
    // count-in
    if (b < chart.startBeat && b > -0.5) text(ctx, std::to_string((int)std::floor(b) + 1), W / 2, 380, 80, "#fff2e0", Align::Center, 800);
  }
  void grooveMeter(Canvas& ctx, float cx, float cy) {
    ctx.fillStyle("rgba(10,8,14,0.78)"); ctx.beginPath(); ctx.roundRect(cx - 190, cy - 60, 380, 112, 14); ctx.fill();
    float g = groove() * 1000;
    ctx.strokeStyle("rgba(255,255,255,0.25)"); ctx.lineWidth(10); ctx.beginPath(); ctx.arc(cx, cy + 30, 70, 3.6652f, 5.7596f); ctx.stroke();
    ctx.strokeStyle("rgba(140,255,160,0.6)"); ctx.lineWidth(10); ctx.beginPath(); ctx.arc(cx, cy + 30, 70, 4.5379f - 0.17f, 4.5379f + 0.17f + 0.35f); ctx.stroke();
    float a = -1.5708f + U::clamp(g / 60, -1, 1) * 1.05f;
    ctx.strokeStyle("#fff2e0"); ctx.lineWidth(4); ctx.beginPath(); ctx.moveTo(cx, cy + 30); ctx.lineTo(cx + std::cos(a) * 66, cy + 30 + std::sin(a) * 66); ctx.stroke();
    std::string word = recent.size() < 3 ? L("groove", "Groove") : g < -18 ? L("pushing ahead", "drückt nach vorn") : g > 18 ? L("laid back", "liegt hinten") : L("in the pocket", "im Pocket");
    plain(ctx, word, cx, cy - 42, 15, "#ffe2b8", Align::Center, 800);
    plain(ctx, L("early", "früh"), cx - 112, cy + 32, 12, "#c8c0b8", Align::Center, 700);
    plain(ctx, L("late", "spät"), cx + 112, cy + 32, 12, "#c8c0b8", Align::Center, 700);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.35f, t, gig >= 0);
    if (picking) return;
    // the top bar
    ctx.fillStyle("rgba(10,8,14,0.8)"); ctx.beginPath(); ctx.roundRect(40, 20, 1200, 140, 16); ctx.fill();
    std::string head = gig >= 0 ? std::string(L(venues()[gig].en, venues()[gig].de)) + "  ·  " + L("song ", "Song ") + std::to_string(song + 1) + "/3" : std::string(gameName(LOCKIN));
    title(ctx, head, 64, 54, 30, "#fff2e6", Align::Left);
    plain(ctx, chart.name + "  ·  " + num(chart.track.bpm, 0) + " BPM", 64, 92, 17, "#ffd8b8", Align::Left, 700);
    double b = Band::beat();
    float prog = (float)U::clamp((b - chart.startBeat) / (chart.endBeat - chart.startBeat), 0, 1);
    meter(ctx, 64, 118, 520, 10, prog, Rgb{255, 160, 90});
    float acc = accuracy();
    plain(ctx, L("accuracy ", "Genauigkeit ") + num(acc * 100, 0) + " %", 1216, 54, 20, "#fff2e6", Align::Right, 800);
    plain(ctx, L("streak ", "Serie ") + std::to_string(streak) + "  ·  " + L("best ", "beste ") + std::to_string(best), 1216, 86, 15, "#ffd8b8", Align::Right, 700);
    plain(ctx, real ? L("playing with your bass", "du spielst mit deinem Bass") : L("Space / click / A on the beat", "Leertaste / Klick / A im Takt"), 1216, 116, 13, "#c8c0b8", Align::Right, 700);
    if (gig >= 0) { plain(ctx, L("crowd", "Publikum"), 640, 62, 13, "#ffd8b8", Align::Left, 800); meter(ctx, 640, 74, 240, 12, hype, Rgb{255, 110, 150}); }
    highway(ctx);
    grooveMeter(ctx, W / 2, 610);
    bassBadge(ctx, 40, 640);
    if (breakT > 0) {
      ctx.fillStyle(rgba(8, 6, 12, 0.5f)); ctx.fillRect(0, 0, W, H);
      title(ctx, L("Great! Next song …", "Super! Nächster Song …"), W / 2, 330, 48);
      stars(ctx, W / 2, 392, 18, songStars.back());
    }
    if (over) {
      clearFrame();
      ctx.fillStyle(rgba(8, 6, 12, 0.6f)); ctx.fillRect(0, 0, W, H);
      panel(ctx, 290, 120, 700, 480, 0.92f);
      int sum = 0; for (int s : songStars) sum += s;
      int st = (int)std::lround((float)sum / std::max<size_t>(1, songStars.size()));
      title(ctx, gig >= 0 ? (st >= 2 ? L("What a gig!", "Was für ein Auftritt!") : L("The gig is over", "Der Auftritt ist vorbei")) : (st >= 2 ? L("Locked in!", "Eingerastet!") : L("Song over", "Song vorbei")), W / 2, 180, 44);
      stars(ctx, W / 2, 240, 22, st);
      int n[5] = {}; for (int j : judge) if (j >= 0) n[j]++;
      std::string line = std::string(L("exact ", "genau ")) + std::to_string(n[3]) + "  ·  " + L("good ", "gut ") + std::to_string(n[2]) + "  ·  " + L("early/late ", "früh/spät ") + std::to_string(n[1]) + "  ·  " + L("missed ", "verpasst ") + std::to_string(n[0]);
      if (real) line += std::string("  ·  ") + L("wrong ", "falsch ") + std::to_string(n[4]);
      text(ctx, line, W / 2, 300, 17, "#fff2e6", Align::Center, 700);
      float sumO = 0; int k = 0; for (size_t i = 0; i < judge.size(); i++) if (judge[i] >= 1 && judge[i] <= 3) { sumO += offs[i]; k++; }
      float mean = k ? sumO / k * 1000 : 0;
      std::string g = k < 4 ? "" : mean < -12 ? L("You played a little ahead of the beat (", "Du hast etwas vor dem Schlag gespielt (") + num(-mean, 0) + " ms)." :
                      mean > 12 ? L("You played a little behind the beat (", "Du hast etwas hinter dem Schlag gespielt (") + num(mean, 0) + " ms)." : L("Right in the pocket.", "Genau im Pocket.");
      text(ctx, g, W / 2, 336, 17, "#ffd8b8", Align::Center, 700);
      text(ctx, L("longest streak: ", "längste Serie: ") + std::to_string(best), W / 2, 372, 16, "#c8c0b8", Align::Center, 700);
      if (gig >= 0) for (size_t i = 0; i < songStars.size(); i++) { text(ctx, L("song ", "Song ") + std::to_string(i + 1), 470 + i * 170.f, 430, 15, "#fff2e6", Align::Center, 700); stars(ctx, 470 + i * 170.f, 456, 9, songStars[i]); }
      button(ctx, 30, 330, 520, 200, 50, L("AGAIN", "NOCHMAL"), PRIMARY, true, 19);
      button(ctx, 31, 540, 520, 200, 50, gig >= 0 ? L("GIGS", "AUFTRITTE") : L("CHOOSE", "AUSWAHL"), NORMAL, true, 19);
      button(ctx, 32, 750, 520, 200, 50, L("MAIN MENU", "HAUPTMENÜ"), QUIET, true, 19);
    }
  }
};

void initLockIn() { registerState("game0", new LockIn()); }
}  // namespace LE
