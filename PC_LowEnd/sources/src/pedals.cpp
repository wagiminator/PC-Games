// LOW END: Pedalboard – a sound is described and can be heard (TARGET); build it with up to four stompboxes and
// the amp (YOURS), switch between both, CHECK how close you are. The real bass plays through the same chain.
#include <algorithm>
#include <array>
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
using Band::Chain;
const int KNOBS[Band::PEDALS] = {3, 3, 3, 2, 3};
const char* pedalTitle(int p) {
  static const char* EN[Band::PEDALS] = {"Compressor", "Overdrive", "Fuzz", "Octaver", "Chorus"};
  static const char* DE[Band::PEDALS] = {"Kompressor", "Overdrive", "Fuzz", "Oktaver", "Chorus"};
  return p < 0 ? L("empty", "leer") : L(EN[p], DE[p]);
}
const char* knobName(int p, int k) {
  static const char* EN[Band::PEDALS][3] = {{"sustain", "level", "attack"}, {"drive", "tone", "blend"}, {"fuzz", "tone", "level"}, {"sub", "dry", ""}, {"rate", "depth", "mix"}};
  static const char* DE[Band::PEDALS][3] = {{"Sustain", "Pegel", "Attack"}, {"Drive", "Ton", "Mischung"}, {"Fuzz", "Ton", "Pegel"}, {"Sub", "Direkt", ""}, {"Tempo", "Tiefe", "Mischung"}};
  return L(EN[p][k], DE[p][k]);
}
const char* ampName(int k) {
  static const char* EN[4] = {"gain", "bass", "mid", "treble"};
  static const char* DE[4] = {"Gain", "Bass", "Mitten", "Höhen"};
  return L(EN[k], DE[k]);
}
Rgb pedalColor(int p) {
  static const Rgb C[Band::PEDALS] = {{60, 110, 200}, {230, 140, 40}, {170, 50, 70}, {70, 160, 90}, {60, 180, 190}};
  return p < 0 ? Rgb{60, 60, 66} : C[p];
}
// what a missing pedal sounds like, for the hints
const char* pedalSound(int p) {
  static const char* EN[Band::PEDALS] = {"squeeze (even, punchy notes)", "warm grit", "a buzzing, broken-up sound", "a deep sub note below", "a shimmering wobble"};
  static const char* DE[Band::PEDALS] = {"Zusammendrücken (gleichmäßige, knackige Töne)", "warmen Dreck", "einen sägenden, zerrissenen Klang", "einen tiefen Unterton", "ein schimmerndes Schweben"};
  return L(EN[p], DE[p]);
}
struct Preset { const char *en, *de, *descEn, *descDe; int style; Chain c; };
Chain chainOf(std::initializer_list<std::array<float, 4>> pedals, float gain, float bass, float mid, float treble) {
  Chain c; int i = 0;
  for (auto& p : pedals) { c.slot[i].type = (int)p[0]; c.slot[i].k[0] = p[1]; c.slot[i].k[1] = p[2]; c.slot[i].k[2] = p[3]; i++; }
  c.gain = gain; c.bass = bass; c.mid = mid; c.treble = treble;
  return c;
}
std::vector<Preset> presets() {
  return {
    {"Clean and round", "Sauber und rund", "A soft, even tone with a fat bottom – for ballads.", "Ein weicher, gleichmäßiger Ton mit viel Fundament – für Balladen.", QUARTERS, chainOf({{0, 0.5f, 0.5f, 0.5f}}, 0.2f, 0.7f, 0.5f, 0.3f)},
    {"Punk grit", "Punk-Dreck", "Mids and a bit of dirt so the bass cuts through loud guitars.", "Mitten und etwas Dreck, damit der Bass durch laute Gitarren kommt.", PUNK, chainOf({{1, 0.6f, 0.7f, 0.6f}}, 0.4f, 0.5f, 0.7f, 0.6f)},
    {"Fuzz bomb", "Fuzz-Bombe", "Fat, buzzing fuzz for a heavy riff.", "Fetter, sägender Fuzz für ein schweres Riff.", RIFF, chainOf({{2, 0.8f, 0.4f, 0.5f}}, 0.3f, 0.6f, 0.4f, 0.5f)},
    {"Octave dive", "Oktav-Tauchgang", "A sub octave under a little drive – the floor shakes.", "Eine Unteroktave unter etwas Drive – der Boden bebt.", RIFF, chainOf({{3, 0.8f, 0.6f, 0.5f}, {1, 0.3f, 0.5f, 0.4f}}, 0.3f, 0.6f, 0.5f, 0.4f)},
    {"80s chorus", "80er-Chorus", "Even and shimmering, with bright highs.", "Gleichmäßig und schimmernd, mit hellen Höhen.", ROCK8, chainOf({{0, 0.6f, 0.5f, 0.3f}, {4, 0.4f, 0.6f, 0.6f}}, 0.2f, 0.5f, 0.4f, 0.7f)},
    {"Funk squash", "Funk-Quetsche", "Hard compression, scooped mids, snappy highs.", "Starke Kompression, ausgehöhlte Mitten, spritzige Höhen.", FUNK, chainOf({{0, 0.9f, 0.6f, 0.1f}}, 0.25f, 0.65f, 0.3f, 0.7f)},
  };
}
const int CHECKS = 3;
BLRgba32 col(Rgb c) { return rgba(c.r, c.g, c.b, 1); }
Rgb mixC(Rgb a, Rgb b, float t) { return {(int)U::lerp(a.r, b.r, t), (int)U::lerp(a.g, b.g, t), (int)U::lerp(a.b, b.b, t)}; }
}  // namespace

struct Pedals : GameState {
  Chain mine, target;
  bool hearTarget = false, synthBass = true;
  int checksLeft = CHECKS; float best = 0, last = -1;
  std::vector<std::string> hints;
  bool real = false;
  Preset pre;

  Pedals() : GameState(PEDALS, 6) {}
  std::string levelName(int i) override { return std::to_string(i + 1) + " · " + L(presets()[i].en, presets()[i].de); }
  std::string levelNote(int i) override { return i < 2 ? L("one pedal, named", "ein Pedal, genannt") : i < 4 ? L("you hear how many pedals", "du erfährst, wie viele Pedale") : L("only your ears", "nur deine Ohren"); }
  std::string bgName() override { return "floor"; }

  void start(int lvl) override {
    pre = presets()[lvl];
    target = pre.c; mine = Chain();
    hearTarget = false; synthBass = true; checksLeft = CHECKS; best = 0; last = -1; hints.clear();
    real = BassIn::active() && !BassIn::faking();
    Band::setChain(mine);
    Band::mute[Band::BASSBUS] = false;
    // a four-bar loop with a bass part that shows the sound
    std::vector<BackChord> ch = {{0, 4, 33, 0}, {4, 4, 33, 0}, {8, 4, 38, 0}, {12, 4, 28, 0}};
    Band::Track tr = backing(pre.style, ch, pre.style == PUNK ? 150 : pre.style == FUNK ? 96 : 108, false, true);
    for (auto& c : ch) {
      static const double B8[8] = {0, 0.5, 1, 1.5, 2, 2.5, 3, 3.5};
      static const int N8[8] = {0, 0, 12, 0, 7, 0, 10, 12};
      static const double BF[6] = {0, 0.75, 1.5, 2, 2.75, 3.5};
      static const int NF[6] = {0, 0, 12, 10, 7, 0};
      if (pre.style == FUNK) for (int i = 0; i < 6; i++) tr.ev.push_back({c.beat + BF[i], Band::BASS, c.root + NF[i], 0.95f, 0.2});
      else if (pre.style == QUARTERS) for (int i = 0; i < 4; i++) tr.ev.push_back({c.beat + i, Band::BASS, c.root + (i == 2 ? 7 : 0), 0.9f, 0.9});
      else for (int i = 0; i < 8; i++) tr.ev.push_back({c.beat + B8[i], pre.style == PUNK || pre.style == RIFF ? Band::BASS_PICK : Band::BASS, c.root + (pre.style == PUNK ? 0 : N8[i]), 0.95f, 0.45});
    }
    std::sort(tr.ev.begin(), tr.ev.end(), [](const Band::Ev& a, const Band::Ev& b) { return a.beat < b.beat; });
    Band::play(tr, 0);
    focus(70);
  }
  void leaving() override { Band::setChain(Chain()); Band::mute[Band::BASSBUS] = false; }
  void apply() { Band::setChain(hearTarget ? target : mine); }

  // how close: 0..1, and hints about the biggest differences
  float compare(std::vector<std::string>* why) const {
    struct Miss { float w; std::string s; };
    std::vector<Miss> m;
    int nT = 0; float pScore = 0;
    bool used[4] = {};
    for (auto& ts : target.slot) {
      if (ts.type < 0) continue;
      nT++;
      int found = -1;
      for (int i = 0; i < 4; i++) if (!used[i] && mine.slot[i].type == ts.type && mine.slot[i].on) { found = i; break; }
      if (found < 0) { m.push_back({1, std::string(L("Something is missing: listen for ", "Es fehlt etwas: Hör auf ")) + pedalSound(ts.type) + "."}); continue; }
      used[found] = true;
      float err = 0; int n = KNOBS[ts.type];
      for (int k = 0; k < n; k++) {
        float d = mine.slot[found].k[k] - ts.k[k];
        err += std::fabs(d);
        if (std::fabs(d) >= 0.15f) m.push_back({std::fabs(d), std::string(pedalTitle(ts.type)) + ": " + knobName(ts.type, k) + (d > 0 ? L(" is too high.", " ist zu hoch.") : L(" is too low.", " ist zu niedrig."))});
      }
      pScore += 1 - std::min(1.f, 2 * err / n);
    }
    int extras = 0;
    for (int i = 0; i < 4; i++) if (!used[i] && mine.slot[i].type >= 0 && mine.slot[i].on) { extras++; m.push_back({0.9f, std::string(L("The target has no ", "Der Zielklang hat keinen ")) + pedalTitle(mine.slot[i].type) + "."}); }
    float ps = nT ? pScore / nT : 1;
    ps = U::clamp(ps - 0.3f * extras, 0, 1);
    float a[4] = {mine.gain - target.gain, mine.bass - target.bass, mine.mid - target.mid, mine.treble - target.treble}, ae = 0;
    for (int k = 0; k < 4; k++) {
      ae += std::fabs(a[k]);
      if (std::fabs(a[k]) >= 0.15f) m.push_back({std::fabs(a[k]) * 0.9f, std::string(L("Amp: ", "Verstärker: ")) + ampName(k) + (a[k] > 0 ? L(" is too high.", " ist zu hoch.") : L(" is too low.", " ist zu niedrig."))});
    }
    float as = 1 - std::min(1.f, 2.5f * ae / 4);
    if (why) {
      std::sort(m.begin(), m.end(), [](const Miss& x, const Miss& y) { return x.w > y.w; });
      why->clear();
      for (size_t i = 0; i < m.size() && i < 3; i++) why->push_back(m[i].s);
    }
    return 0.6f * ps + 0.4f * as;
  }
  int starsFor(float s) const { return s >= 0.9f ? 3 : s >= 0.75f ? 2 : s >= 0.55f ? 1 : 0; }
  void check() {
    float s = compare(&hints);
    last = s; best = std::max(best, s); checksLeft--;
    if (s >= 0.9f || checksLeft <= 0) { hearTarget = false; apply(); endWith(starsFor(best)); return; }
    A::sfx(s >= 0.75f ? "star" : "wrong", 0.7f);
  }
  void step(float& v, float d) { v = U::clamp(std::round((v + d) * 10) / 10, 0, 1); hearTarget = false; apply(); A::sfx("tap", 0.3f); }
  void play(double) override {
    if (doneInput()) return;
    keyNav(true);
    int c = clicked();
    if (c == 70 || c == 71) { hearTarget = c == 71; apply(); A::sfx("tap", 0.5f); }
    if (I::keyHit({"KeyT"})) { hearTarget = !hearTarget; apply(); }
    if (c == 61 || I::keyHit({"KeyC"})) check();
    if (c == 72) { synthBass = !synthBass; Band::mute[Band::BASSBUS] = !synthBass; }
    if (c >= 200 && c < 204) {   // the pedal's type: next one
      auto& s = mine.slot[c - 200];
      s.type = s.type + 1 >= Band::PEDALS ? -1 : s.type + 1;
      s.on = true; s.k[0] = s.k[1] = s.k[2] = 0.5f;
      hearTarget = false; apply(); A::sfx("ok", 0.5f);
    }
    if (c >= 250 && c < 254 && mine.slot[c - 250].type >= 0) { mine.slot[c - 250].on = !mine.slot[c - 250].on; hearTarget = false; apply(); A::sfx("bump", 0.5f); }
    if (c >= 300 && c < 340) { int sl = (c - 300) / 10, k = (c - 300) % 10 / 2; step(mine.slot[sl].k[k], (c % 2) ? 0.1f : -0.1f); }
    if (c >= 400 && c < 408) { int k = (c - 400) / 2; float* v[4] = {&mine.gain, &mine.bass, &mine.mid, &mine.treble}; step(*v[k], (c % 2) ? 0.1f : -0.1f); }
  }
  void tick(double) override {
    BassIn::update();
    if (done || !Test::autoplay) return;
    if (t > 1.5f) { mine = target; apply(); check(); }
  }
  std::string info() override { return "best " + num(best * 100, 0) + " last " + num(last * 100, 0) + " checks " + std::to_string(CHECKS - checksLeft); }

  /* ---------- drawing ---------- */
  void knob(Canvas& ctx, float cx, float cy, float v, const std::string& label, int idMinus, Rgb c, bool enabled) {
    ctx.fillStyle("rgba(0,0,0,0.4)"); ctx.beginPath(); ctx.arc(cx + 2, cy + 3, 23, 0, U::TAU); ctx.fill();
    ctx.fillStyle(col(Rgb{30, 30, 34})); ctx.beginPath(); ctx.arc(cx, cy, 22, 0, U::TAU); ctx.fill();
    ctx.strokeStyle(LE::col(c)); ctx.lineWidth(4); ctx.beginPath(); ctx.arc(cx, cy, 27, 2.356f, 2.356f + 4.712f * v); ctx.stroke();
    float a = 2.356f + 4.712f * v;
    ctx.strokeStyle("#fff6e6"); ctx.lineWidth(3); ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(cx + std::cos(a) * 18, cy + std::sin(a) * 18); ctx.stroke();
    plain(ctx, label, cx, cy + 42, 13, "#fff2e6", Align::Center, 800, 84);
    plain(ctx, num(v * 10, 0), cx, cy - 38, 12, "#ffd8b8", Align::Center, 800);
    button(ctx, idMinus, cx - 40, cy + 54, 36, 28, "–", QUIET, enabled, 16);
    button(ctx, idMinus + 1, cx + 4, cy + 54, 36, 28, "+", QUIET, enabled, 16);
  }
  void scene(Canvas& ctx) override {
    Gfx::scenery(ctx, bgName(), picking ? 0.1f : 0.35f, t);
    if (picking) return;
    topBar(ctx, gameName(PEDALS), levelName(level), L("checks left: ", "Prüfungen übrig: ") + std::to_string(checksLeft),
           real ? L("play your bass – it goes through the chain", "spiel deinen Bass – er läuft durch die Kette") : L("T: target/yours · C: check", "T: Ziel/deins · C: prüfen"));
    // the brief
    ctx.fillStyle("rgba(10,8,14,0.78)"); ctx.beginPath(); ctx.roundRect(40, 136, 560, 120, 14); ctx.fill();
    plain(ctx, L("the sound:", "der Klang:"), 60, 158, 13, "#ffd8b8", Align::Left, 800);
    wrap(ctx, L(pre.descEn, pre.descDe), 60, 184, 520, 22, 16, "#fff2e6", Align::Left, 700);
    int nT = 0; std::string uses;
    for (auto& s : target.slot) if (s.type >= 0) { nT++; uses += (uses.empty() ? "" : " + ") + std::string(pedalTitle(s.type)); }
    std::string clue = level < 2 ? std::string(L("uses: ", "mit: ")) + uses : level < 4 ? std::string(L("pedals: ", "Pedale: ")) + std::to_string(nT) : L("no clue – trust your ears", "kein Hinweis – vertrau deinen Ohren");
    plain(ctx, clue, 60, 238, 14, "#8ee6d0", Align::Left, 800, 520);
    // the amp
    float ax = 620;
    ctx.fillStyle("rgba(28,24,22,0.92)"); ctx.beginPath(); ctx.roundRect(ax, 136, 620, 150, 14); ctx.fill();
    ctx.strokeStyle("rgba(200,170,120,0.5)"); ctx.lineWidth(2); ctx.stroke();
    plain(ctx, L("AMP", "VERSTÄRKER"), ax + 20, 156, 14, "#e8c890", Align::Left, 800);
    float* av[4] = {&mine.gain, &mine.bass, &mine.mid, &mine.treble};
    for (int k = 0; k < 4; k++) knob(ctx, ax + 160 + k * 128, 196, *av[k], ampName(k), 400 + k * 2, Rgb{230, 190, 120}, true);
    // the pedals
    for (int i = 0; i < 4; i++) {
      auto& s = mine.slot[i];
      float x = 50 + i * 300, y = 302, w = 280, h = 280;
      Rgb pc = pedalColor(s.type);
      ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(x + 6, y + 8, w, h, 16); ctx.fill();
      if (s.type >= 0) {
        ctx.fillStyle(linear(0, y, 0, y + h).stop(0, col(mixC(pc, Rgb{255, 255, 255}, 0.15f))).stop(1, col(mixC(pc, Rgb{0, 0, 0}, 0.35f))));
        ctx.beginPath(); ctx.roundRect(x, y, w, h, 16); ctx.fill();
      } else { ctx.fillStyle("rgba(30,30,36,0.7)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, 16); ctx.fill(); ctx.strokeStyle("rgba(255,255,255,0.3)"); ctx.lineWidth(2); ctx.stroke(); }
      button(ctx, 200 + i, x + 14, y + 12, w - 28, 40, std::string(pedalTitle(s.type)) + "  ▸", s.type >= 0 ? NORMAL : CHOICE, true, 17);
      if (s.type >= 0) {
        int n = KNOBS[s.type];
        for (int k = 0; k < n; k++) knob(ctx, x + w / 2 + (k - (n - 1) / 2.f) * 88, y + 104, s.k[k], knobName(s.type, k), 300 + i * 10 + k * 2, Rgb{255, 246, 220}, true);
        // the footswitch with its LED
        ctx.fillStyle(s.on ? "#ff4a3a" : "#401814"); ctx.beginPath(); ctx.arc(x + 40, y + 236, 8, 0, U::TAU); ctx.fill();
        if (s.on) Gfx::glow(ctx, x + 40, y + 236, 22, Rgb{255, 80, 60}, 0.5f);
        button(ctx, 250 + i, x + 64, y + 214, w - 84, 44, s.on ? L("ON", "AN") : L("OFF", "AUS"), s.on ? TOGGLE_ON : NORMAL, true, 16);
      } else plain(ctx, L("click above to add a pedal", "oben klicken für ein Pedal"), x + w / 2, y + 150, 14, "#c8c0b8", Align::Center, 700, w - 30);
      if (i < 3) { ctx.strokeStyle("rgba(30,30,30,0.9)"); ctx.lineWidth(5); ctx.beginPath(); ctx.moveTo(x + w, y + 60); ctx.lineTo(x + 300, y + 60); ctx.stroke(); }
    }
    // the switch, the check, the hints
    float by = 606;
    button(ctx, 70, 50, by, 170, 50, L("YOURS", "DEINS"), hearTarget ? NORMAL : TOGGLE_ON, true, 17);
    button(ctx, 71, 228, by, 170, 50, L("TARGET", "ZIEL"), hearTarget ? TOGGLE_ON : NORMAL, true, 17);
    button(ctx, 61, 418, by, 190, 50, L("CHECK", "PRÜFEN"), PRIMARY, true, 18);
    if (real) button(ctx, 72, 618, by, 150, 50, synthBass ? L("BAND BASS ON", "BANDBASS AN") : L("BAND BASS OFF", "BANDBASS AUS"), synthBass ? NORMAL : TOGGLE_ON, true, 13);
    float hx = real ? 790 : 640;
    if (last >= 0) plain(ctx, L("last check: ", "letzte Prüfung: ") + num(last * 100, 0) + " %", hx, by + 2, 16, "#fff2e6", Align::Left, 800);
    for (size_t k = 0; k < hints.size(); k++) plain(ctx, "• " + hints[k], hx, by + 26 + k * 20, 13, "#ffd0a0", Align::Left, 700, 1240 - hx);
    if (done) resultPanel(ctx, doneStars >= 2 ? L("That's the sound!", "Das ist der Klang!") : (doneStars >= 1 ? L("Close enough to gig", "Bühnentauglich") : L("Not quite yet", "Noch nicht ganz")), doneStars,
                          {L("best match: ", "beste Übereinstimmung: ") + num(best * 100, 0) + " %", L("Keep playing – the band still runs your sound.", "Spiel weiter – die Band läuft mit deinem Klang.")});
  }
};

void initPedals() { registerState("game5", new Pedals()); }
}  // namespace LE
