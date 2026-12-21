// LOW END: Soundcheck – the band plays, something is wrong. Use the mixer (faders, mute, solo) to listen closely,
// then say what it is. Five rounds a level.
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
enum Fault { GTR_TUNE = 0, BASS_TUNE, F_RUSH, HUM, BOOM, WRONG_NOTE, NONE, FAULTS };
const char* faultName(int f) {
  static const char* EN[FAULTS] = {"The guitar is out of tune", "The bass is out of tune", "The drummer is rushing", "A hum on the bass", "Too much boom in the bass", "A wrong note in the bass line", "Everything sounds fine"};
  static const char* DE[FAULTS] = {"Die Gitarre ist verstimmt", "Der Bass ist verstimmt", "Der Schlagzeuger eilt", "Ein Brummen auf dem Bass", "Zu viel Wummern im Bass", "Ein falscher Ton in der Basslinie", "Alles klingt gut"};
  return L(EN[f], DE[f]);
}
const char* faultTip(int f) {
  static const char* EN[FAULTS] = {"Solo the guitar: the chord sounds sour against the bass.", "Solo the bass and compare it with the guitar's root.", "Listen to the drums against the guitar: they drift ahead and snap back every four bars.",
                                   "Mute the bass: the low buzz goes away with it.", "The bass covers everything below – it sounds woolly and loud.", "Solo the bass: one note of the loop doesn't fit the chord.", "Nothing to fix – the band is ready."};
  static const char* DE[FAULTS] = {"Gitarre solo: Der Akkord klingt schief gegen den Bass.", "Bass solo und mit dem Grundton der Gitarre vergleichen.", "Hör auf das Schlagzeug gegen die Gitarre: Es läuft davon und springt alle vier Takte zurück.",
                                   "Bass stumm schalten: Das tiefe Brummen verschwindet mit.", "Der Bass deckt unten alles zu – es klingt wollig und laut.", "Bass solo: Ein Ton der Schleife passt nicht zum Akkord.", "Nichts zu reparieren – die Band ist bereit."};
  return L(EN[f], DE[f]);
}
struct SLevel { const char *en, *de, *noteEn, *noteDe; std::vector<int> faults; float strength; };
const SLevel LV[5] = {
  {"Big problems", "Grobe Fehler", "loud and clear", "laut und deutlich", {GTR_TUNE, HUM, BOOM}, 1.0f},
  {"Tuning", "Stimmung", "who is out of tune?", "wer ist verstimmt?", {GTR_TUNE, BASS_TUNE, NONE}, 0.7f},
  {"Timing and notes", "Timing und Töne", "rushing drums, wrong notes", "eilendes Schlagzeug, falsche Töne", {F_RUSH, WRONG_NOTE, GTR_TUNE, BOOM}, 0.7f},
  {"Everything", "Alles", "any of seven answers", "eine von sieben Antworten", {GTR_TUNE, BASS_TUNE, F_RUSH, HUM, BOOM, WRONG_NOTE, NONE}, 0.65f},
  {"Golden ears", "Goldene Ohren", "small faults, all kinds", "kleine Fehler, alle Arten", {GTR_TUNE, BASS_TUNE, F_RUSH, HUM, BOOM, WRONG_NOTE, NONE}, 0.4f},
};
const int ROUNDS = 5;
const int BUS[3] = {Band::DRUMS, Band::GUITAR, Band::BASSBUS};
}  // namespace

struct Soundcheck : GameState {
  int round = 0, right = 0, fault = NONE, chosen = -1;
  Band::Faults cur;
  float vol[3] = {0.8f, 0.7f, 0.9f}; bool muted[3] = {}, solo[3] = {};
  float saveVol[Band::BUSES]; bool saveMute[Band::BUSES];
  float waitT = 0; bool real = false;
  int lastFault = -1; float autoT = 0;

  Soundcheck() : GameState(SOUNDCHECK, 5) { for (int b = 0; b < Band::BUSES; b++) { saveVol[b] = Band::vol[b]; saveMute[b] = Band::mute[b]; } }
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(LV[i].en, LV[i].de); }
  std::string levelNote(int i) override { return L(LV[i].noteEn, LV[i].noteDe); }
  std::string bgName() override { return "foh"; }
  const SLevel& lv() const { return LV[level]; }

  void start(int) override {
    for (int b = 0; b < Band::BUSES; b++) { saveVol[b] = Band::vol[b]; saveMute[b] = Band::mute[b]; }
    for (int k = 0; k < 3; k++) { vol[k] = saveVol[BUS[k]]; muted[k] = solo[k] = false; }
    round = 0; right = 0; chosen = -1; waitT = 0; lastFault = -1;
    real = BassIn::active() && !BassIn::faking();
    std::vector<BackChord> ch = {{0, 4, 33, 0}, {4, 4, 33, 0}, {8, 4, 38, 0}, {12, 4, 28, 0}};
    Band::Track tr = backing(ROCK8, ch, 112, false, true);
    for (auto& c : ch) {
      static const int N[8] = {0, 0, 0, 0, 7, 7, 10, 12};
      for (int i = 0; i < 8; i++) tr.ev.push_back({c.beat + i * 0.5, Band::BASS, c.root + N[i], 0.95f, 0.45});
    }
    std::sort(tr.ev.begin(), tr.ev.end(), [](const Band::Ev& a, const Band::Ev& b) { return a.beat < b.beat; });
    Band::play(tr, 0);
    newRound();
  }
  void leaving() override { Band::faults = Band::Faults(); for (int b = 0; b < Band::BUSES; b++) { Band::vol[b] = saveVol[b]; Band::mute[b] = saveMute[b]; } }
  void newRound() {
    chosen = -1;
    float s = lv().strength;
    do fault = lv().faults[U::randi(0, (int)lv().faults.size() - 1)]; while (fault == lastFault && lv().faults.size() > 1);
    lastFault = fault;
    cur = Band::Faults();
    float sign = U::randi(0, 1) ? 1.f : -1.f;
    switch (fault) {
      case GTR_TUNE: cur.guitarCents = sign * (12 + 40 * s); break;
      case BASS_TUNE: cur.bassCents = sign * (12 + 40 * s); cur.bassBelow = 128; break;
      case F_RUSH: cur.drumRush = 0.06f + 0.22f * s; break;
      case HUM: cur.hum = 0.008f + 0.05f * s; break;
      case BOOM: cur.boom = 4 + 9 * s; break;
      case WRONG_NOTE: { static const int B[6] = {1, 3, 5, 9, 11, 13}; cur.wrongNoteBeat = B[U::randi(0, 5)]; break; }
      default: break;
    }
    applyMix();
  }
  void applyMix() {
    bool anySolo = solo[0] || solo[1] || solo[2];
    bool silent[3];
    for (int k = 0; k < 3; k++) {
      silent[k] = muted[k] || (anySolo && !solo[k]);
      Band::vol[BUS[k]] = vol[k];
      Band::mute[BUS[k]] = silent[k];
    }
    Band::Faults f = cur;
    if (silent[2]) { f.hum = 0; f.boom = 0; }   // the bass channel's own noise goes with it
    if (chosen >= 0) f = Band::Faults();         // answered: fixed
    Band::faults = f;
  }
  void answer(int f) {
    if (chosen >= 0) return;
    chosen = f;
    bool ok = f == fault;
    if (ok) right++;
    A::sfx(ok ? "right" : "wrong", 0.8f);
    waitT = ok ? 2.6f : 4.5f;
    applyMix();
  }
  void play(double) override {
    if (doneInput()) return;
    keyNav(true);
    int c = clicked();
    int n = (int)lv().faults.size();
    if (c >= 40 && c < 40 + n) answer(lv().faults[c - 40]);
    for (int i = 0; i < n; i++) if (I::pressed.count("Digit" + std::to_string(i + 1))) answer(lv().faults[i]);
    for (int k = 0; k < 3; k++) {
      if (c == 100 + k * 10) { vol[k] = std::max(0.f, std::round(vol[k] * 10 - 1) / 10); applyMix(); }
      if (c == 101 + k * 10) { vol[k] = std::min(1.2f, std::round(vol[k] * 10 + 1) / 10); applyMix(); }
      if (c == 102 + k * 10) { muted[k] = !muted[k]; applyMix(); A::sfx("tap", 0.4f); }
      if (c == 103 + k * 10) { solo[k] = !solo[k]; applyMix(); A::sfx("tap", 0.4f); }
    }
    if (c == 130) { for (int k = 0; k < 3; k++) { muted[k] = solo[k] = false; vol[k] = saveVol[BUS[k]]; } applyMix(); }
  }
  void tick(double dt) override {
    BassIn::update();
    if (done) return;
    if (chosen >= 0) {
      waitT -= (float)dt;
      if (waitT <= 0) {
        round++;
        if (round >= ROUNDS) endWith(right >= 5 ? 3 : right >= 4 ? 2 : right >= 3 ? 1 : 0);
        else newRound();
      }
      return;
    }
    if (Test::autoplay) { autoT += (float)dt; if (autoT > 1.5f) { autoT = 0; answer(fault); } }
  }
  std::string info() override { return "round " + std::to_string(round) + " right " + std::to_string(right); }

  void strip(Canvas& ctx, int k, float x, float y) {
    static const char* EN[3] = {"DRUMS", "GUITAR", "BASS"};
    static const char* DE[3] = {"SCHLAGZEUG", "GITARRE", "BASS"};
    float w = 170, h = 470;
    ctx.fillStyle("rgba(22,24,30,0.92)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 12); ctx.fill();
    ctx.strokeStyle("rgba(255,255,255,0.18)"); ctx.lineWidth(1.5f); ctx.stroke();
    plain(ctx, L(EN[k], DE[k]), x + w / 2, y + 24, 15, "#ffe6b0", Align::Center, 800, w - 16);
    // the meter and the fader
    float my = y + 50, mh = 230;
    float pk = Band::mute[BUS[k]] ? 0 : Band::meter(BUS[k]);
    ctx.fillStyle("rgba(0,0,0,0.55)"); ctx.fillRect(x + 30, my, 16, mh);
    float lvl = U::clamp(pk * 1.2f, 0, 1);
    ctx.fillStyle(linear(0, my + mh, 0, my).stop(0, "#5ee07a").stop(0.7, "#ffd860").stop(1, "#ff5a4a"));
    ctx.fillRect(x + 30, my + mh * (1 - lvl), 16, mh * lvl);
    ctx.fillStyle("rgba(0,0,0,0.55)"); ctx.fillRect(x + 104, my, 8, mh);
    float fy = my + mh * (1 - vol[k] / 1.2f);
    ctx.fillStyle("#d8d8de"); ctx.beginPath(); ctx.roundRect(x + 88, fy - 12, 40, 24, 4); ctx.fill();
    ctx.fillStyle("#30303a"); ctx.fillRect(x + 92, fy - 1, 32, 2);
    plain(ctx, num(vol[k] * 10, 0), x + 108, my + mh + 16, 13, "#c8c0b8", Align::Center, 700);
    button(ctx, 100 + k * 10, x + 14, y + 312, 68, 36, "–", QUIET, true, 20);
    button(ctx, 101 + k * 10, x + 88, y + 312, 68, 36, "+", QUIET, true, 20);
    button(ctx, 102 + k * 10, x + 14, y + 360, w - 28, 40, L("MUTE", "STUMM"), muted[k] ? TOGGLE_ON : NORMAL, true, 15);
    button(ctx, 103 + k * 10, x + 14, y + 410, w - 28, 40, "SOLO", solo[k] ? PRIMARY : NORMAL, true, 15);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.4f, t);
    if (picking) return;
    topBar(ctx, gameName(SOUNDCHECK), levelName(level), L("round ", "Runde ") + std::to_string(std::min(round + 1, ROUNDS)) + "/" + std::to_string(ROUNDS) + "  ·  " + L("right ", "richtig ") + std::to_string(right),
           L("listen, solo, mute – then answer (1-7)", "hören, solo, stumm – dann antworten (1-7)"));
    for (int k = 0; k < 3; k++) strip(ctx, k, 50 + k * 186, 140);
    button(ctx, 130, 50, 622, 540, 40, L("RESET THE MIXER", "MISCHPULT ZURÜCKSETZEN"), QUIET, true, 14);
    // the question
    float px = 620, pw = 620;
    ctx.fillStyle("rgba(10,8,14,0.82)"); ctx.beginPath(); ctx.roundRect(px, 140, pw, 522, 16); ctx.fill();
    title(ctx, L("What's wrong?", "Was stimmt nicht?"), px + pw / 2, 180, 32);
    int n = (int)lv().faults.size();
    float sp = n > 4 ? 44 : 50;
    for (int i = 0; i < n; i++) {
      int f = lv().faults[i];
      int st = chosen < 0 ? CHOICE : f == fault ? TOGGLE_ON : f == chosen ? NORMAL : CHOICE;
      button(ctx, 40 + i, px + 30, 214 + i * sp, pw - 60, sp - 8, std::to_string(i + 1) + "   " + faultName(f), st, true, 16);
    }
    if (chosen >= 0) {
      float y = 214 + n * sp + 14;
      text(ctx, chosen == fault ? L("Right – fixed!", "Richtig – behoben!") : std::string(L("It was: ", "Es war: ")) + faultName(fault), px + pw / 2, y, 19, chosen == fault ? "#8ef0a8" : "#ff9a8a", Align::Center, 800);
      wrap(ctx, faultTip(fault), px + pw / 2, y + 30, pw - 60, 20, 14, "#c8c0b8", Align::Center, 700);
    }
    for (int i = 0; i < ROUNDS; i++) { ctx.fillStyle(i < round ? "#ffb060" : "rgba(255,255,255,0.2)"); ctx.beginPath(); ctx.arc(px + pw / 2 - 44 + i * 22, 644, 5, 0, U::TAU); ctx.fill(); }
    if (done) resultPanel(ctx, doneStars >= 2 ? L("Ready for the show!", "Bereit für die Show!") : L("Soundcheck over", "Soundcheck vorbei"), doneStars,
                          {L("right: ", "richtig: ") + std::to_string(right) + L(" of ", " von ") + std::to_string(ROUNDS)});
  }
};

void initSoundcheck() { registerState("game6", new Soundcheck()); }
}  // namespace LE
