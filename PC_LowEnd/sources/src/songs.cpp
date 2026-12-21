// LOW END: songs from styles. A song is a chord progression, a drum pattern with fills and crashes, a guitar part
// and a bass part; the bass notes get tab positions near the hand.
#include "songs.h"
#include <algorithm>
#include <cmath>
#include "core.h"
#include "game.h"
#include "store.h"

namespace LE {
using Band::Ev;

const char* styleName(int s) {
  static const char* EN[STYLES] = {"Rock in quarters", "Rock eighths", "Punk", "Classic riff", "Funk rock", "Blues shuffle"};
  static const char* DE[STYLES] = {"Rock in Vierteln", "Rock-Achtel", "Punk", "Klassisches Riff", "Funkrock", "Blues-Shuffle"};
  return L(EN[std::clamp(s, 0, STYLES - 1)], DE[std::clamp(s, 0, STYLES - 1)]);
}
std::string chordName(int pc, int q) {
  std::string n = Music::pcName(pc, Store::getBool("flats", false));
  return q == 1 ? n + "m" : q == 2 ? n + "7" : n;
}

void placeNotes(std::vector<BassNote>& notes, int strings, int firstOpen) {
  static const int O5[5] = {23, 28, 33, 38, 43};
  const int* open = strings == 5 ? O5 : O5 + 1;
  (void)firstOpen;
  float hand = -1;
  for (auto& n : notes) {
    int bs = 0, bf = 0; float best = 1e9f;
    for (int s = 0; s < strings; s++) {
      int f = n.midi - open[s];
      if (f < 0 || f > 15) continue;
      float h = hand < 0 ? 3 : hand;
      float c = std::fabs(f - h) * (f == 0 ? 0.3f : 1) + (f > 7 ? (f - 7) * 0.6f : 0) + s * 0.15f;
      if (c < best) { best = c; bs = s; bf = f; }
    }
    n.string = bs; n.fret = bf;
    if (bf > 0) hand = hand < 0 ? bf : hand * 0.5f + bf * 0.5f;
  }
}

namespace {
struct Chord { int root; int q; };   // root: MIDI of the bass note
void drums(std::vector<Ev>& ev, std::vector<std::pair<double, int>>& marks, int style, double b0, int bar, int bars, U::Rng& r) {
  bool fill = (bar % 8 == 7) || bar == bars - 2;
  bool crash = bar % 8 == 0;
  double B = b0 + bar * 4;
  auto k = [&](double x, float v = 1) { ev.push_back({B + x, Band::KICK, 0, v}); marks.push_back({B + x, 0}); };
  auto s = [&](double x, float v = 1) { ev.push_back({B + x, Band::SNARE, 0, v}); marks.push_back({B + x, 1}); };
  auto g = [&](double x) { ev.push_back({B + x, Band::GHOST, 0, 0.8f}); };
  auto h = [&](double x, float v = 0.7f) { ev.push_back({B + x, Band::HAT, 0, v}); };
  auto ride = [&](double x, float v = 0.6f) { ev.push_back({B + x, Band::RIDE, 0, v}); };
  if (crash) ev.push_back({B, Band::CRASH, 0, 0.9f});
  if (bar == bars - 1) { k(0); ev.push_back({B, Band::CRASH, 0, 1}); return; }
  switch (style) {
    case QUARTERS: k(0); s(1); k(2); s(3); for (int i = 0; i < 8; i++) if (!(crash && i == 0)) h(i * 0.5); break;
    case ROCK8: k(0); s(1); k(1.5, 0.8f); k(2); s(3); for (int i = 0; i < 8; i++) if (!(crash && i == 0)) h(i * 0.5, i % 2 ? 0.55f : 0.75f); break;
    case PUNK: k(0); s(1); k(2); k(2.5, 0.8f); s(3); for (int i = 0; i < 8; i++) if (!(crash && i == 0)) ride(i * 0.5, 0.45f); break;
    case RIFF: k(0); k(0.5, 0.7f); s(1); k(2); s(3); k(3.5, 0.7f); for (int i = 0; i < 8; i++) if (!(crash && i == 0)) h(i * 0.5, i == 7 ? 0.9f : 0.65f); if (r() < 0.3) ev.push_back({B + 3.5, Band::HAT_OPEN, 0, 0.6f}); break;
    case FUNK: k(0); k(0.75, 0.8f); s(1); g(1.75); k(2.5); g(2.75); s(3); g(3.25); k(3.5, 0.7f);
      for (int i = 0; i < 16; i++) if (!(crash && i == 0)) h(i * 0.25, i % 2 ? 0.4f : 0.65f); break;
    default: k(0); s(1); k(2); s(3); for (int i = 0; i < 4; i++) { ride(i, 0.6f); ride(i + 0.5, 0.4f); } break;
  }
  if (fill) {
    // the last beat becomes a little fill
    ev.erase(std::remove_if(ev.begin(), ev.end(), [&](const Ev& e) { return e.beat >= B + 3 && e.beat < B + 4 && e.inst != Band::KICK; }), ev.end());
    for (int i = 0; i < 4; i++) ev.push_back({B + 3 + i * 0.25, i < 2 ? Band::TOM_HI : Band::TOM_LO, 0, 0.8f});
  }
}
}  // namespace

Chart makeSong(int style, unsigned seed, int bars) {
  U::Rng r(seed * 2654435761u + 17);
  Chart c;
  Band::Track& t = c.track;
  static const double BPM[STYLES] = {100, 116, 168, 104, 96, 122};
  t.bpm = BPM[style] + std::floor(r() * 8) - 4;
  t.swing = style == SHUFFLE ? 0.33f : 0;
  t.loop = false;
  // the key: a root between E1 and A1 for most styles
  static const int KEYS[5] = {28, 33, 31, 30, 26};
  int key = KEYS[(int)(r() * 5)];
  if (style == PUNK || style == RIFF) key = r() < 0.5 ? 28 : 33;
  std::vector<std::vector<int>> progs;   // in semitones from the key, per bar of a four-bar phrase
  std::vector<int> quals;
  switch (style) {
    case SHUFFLE: break;
    case FUNK: progs = {{0, 0, 5, 7}, {0, 3, 5, 0}}; break;
    case RIFF: progs = {{0, 0, 10, 5}, {0, 5, 0, 7}}; break;
    default: progs = {{0, 5, 7, 0}, {0, 8, 10, 0}, {0, 7, 9, 5}, {0, 10, 5, 0}};
  }
  std::vector<Chord> chords;
  if (style == SHUFFLE) {
    static const int BLUES[12] = {0, 5, 0, 0, 5, 5, 0, 0, 7, 5, 0, 7};
    for (int i = 0; i < bars; i++) chords.push_back({key + BLUES[i % 12], 2});
  } else {
    auto& p = progs[(int)(r() * progs.size())];
    auto& p2 = progs[(int)(r() * progs.size())];
    for (int i = 0; i < bars; i++) {
      int iv = (i / 8) % 2 ? p2[i % 4] : p[i % 4];
      int q = (iv == 9 || iv == 4) ? 1 : 0;   // the vi and the iii are minor
      chords.push_back({key + iv, style == FUNK ? 2 : q});
    }
  }
  chords.back() = {key, chords.back().q};
  // count-in: four sticks
  for (int i = 0; i < 4; i++) t.ev.push_back({(double)i, Band::STICK, 0, 1});
  double b0 = c.startBeat;
  for (int bar = 0; bar < bars; bar++) drums(t.ev, c.drums, style, b0, bar, bars, r);
  // guitar
  for (int bar = 0; bar < bars; bar++) {
    double B = b0 + bar * 4;
    int gr = chords[bar].root + 12;
    while (gr < 40) gr += 12;
    while (gr > 52) gr -= 12;
    if (bar == bars - 1) { t.ev.push_back({B, Band::GTR_POWER, gr, 0.9f}); continue; }
    switch (style) {
      case QUARTERS: t.ev.push_back({B, Band::GTR_POWER, gr, 0.8f, 1.9}); t.ev.push_back({B + 2, Band::GTR_POWER, gr, 0.75f, 1.9}); break;
      case ROCK8: case PUNK: for (int i = 0; i < 8; i++) t.ev.push_back({B + i * 0.5, Band::GTR_MUTE, gr, i % 2 ? 0.6f : 0.8f}); if (bar % 4 == 3) t.ev.push_back({B + 3.5, Band::GTR_POWER, gr, 0.8f}); break;
      case RIFF: t.ev.push_back({B, Band::GTR_POWER, gr, 0.85f, 1.4}); t.ev.push_back({B + 1.5, Band::GTR_MUTE, gr, 0.7f}); t.ev.push_back({B + 2.5, Band::GTR_POWER, gr, 0.8f, 1.4}); break;
      case FUNK: t.ev.push_back({B + 1.5, Band::GTR_7, gr, 0.6f, 0.2}); t.ev.push_back({B + 3.5, Band::GTR_7, gr, 0.6f, 0.2}); t.ev.push_back({B + 2.75, Band::GTR_7, gr, 0.45f, 0.15}); break;
      default: t.ev.push_back({B + 1, Band::GTR_7, gr, 0.55f, 0.6}); t.ev.push_back({B + 3, Band::GTR_7, gr, 0.55f, 0.6}); break;
    }
  }
  // the bass part
  auto add = [&](double b, int m, double len) { c.notes.push_back({b, m, 0, 0, len}); };
  for (int bar = 0; bar < bars; bar++) {
    double B = b0 + bar * 4;
    int R = chords[bar].root, next = bar + 1 < bars ? chords[bar + 1].root : R;
    int third = chords[bar].q == 1 ? 3 : 4;
    if (bar == bars - 1) { add(B, R, 3.5); continue; }
    switch (style) {
      case QUARTERS: for (int i = 0; i < 4; i++) add(B + i, R, 0.9); break;
      case ROCK8: case PUNK:
        for (int i = 0; i < 8; i++) {
          int m = R;
          if (style == ROCK8 && bar % 4 == 3 && i == 7 && next != R) m = next + (next > R ? -1 : 1);   // a passing note into the next chord
          add(B + i * 0.5, m, 0.45);
        }
        break;
      case RIFF: {
        static const double RB[7] = {0, 0.5, 1, 1.5, 2, 3, 3.5};
        static const int RN[7] = {0, 0, 7, 12, 10, 7, 5};
        for (int i = 0; i < 7; i++) add(B + RB[i], R + RN[i], 0.45);
        break;
      }
      case FUNK: {
        static const double FB[7] = {0, 0.75, 1.5, 2, 2.5, 2.75, 3.5};
        static const int FN[7] = {0, 0, 12, 10, 7, 10, 0};
        for (int i = 0; i < 7; i++) add(B + FB[i], R + FN[i], 0.22);
        break;
      }
      default: {   // boogie: up in one bar, down in the next
        static const int UP[4] = {0, 4, 7, 9}, DOWN[4] = {10, 9, 7, 4};
        for (int i = 0; i < 4; i++) add(B + i, R + (bar % 2 ? DOWN[i] : UP[i]), 0.9);
        (void)third;
      }
    }
  }
  placeNotes(c.notes, Music::stringCount(), 0);
  int bassInst = style == PUNK || style == RIFF ? Band::BASS_PICK : Band::BASS;
  for (size_t i = 0; i < c.notes.size(); i++) { Ev e{c.notes[i].beat, bassInst, c.notes[i].midi, 0.95f, c.notes[i].len, (int)i}; t.ev.push_back(e); }
  std::sort(t.ev.begin(), t.ev.end(), [](const Ev& a, const Ev& b) { return a.beat < b.beat; });
  c.endBeat = b0 + bars * 4;
  t.length = c.endBeat + 2;
  c.name = styleName(style);
  return c;
}

int guitarRoot(int bassRoot) { int g = bassRoot + 12; while (g < 40) g += 12; while (g > 51) g -= 12; return g; }

Band::Track backing(int style, const std::vector<BackChord>& chords, double bpm, bool countIn, bool loop) {
  Band::Track t;
  t.bpm = bpm; t.loop = loop; t.swing = style == SHUFFLE ? 0.33f : 0;
  double b0 = countIn ? 4 : 0;
  if (countIn) for (int i = 0; i < 4; i++) t.ev.push_back({(double)i, Band::STICK, 0, 1});
  double end = 0;
  for (auto& c : chords) end = std::max(end, c.beat + c.beats);
  int bars = (int)std::ceil(end / 4);
  U::Rng r(bars * 7919u + (unsigned)bpm);
  std::vector<std::pair<double, int>> marks;
  for (int bar = 0; bar < bars; bar++) drums(t.ev, marks, style, b0, bar, loop ? bars + 2 : bars + 1, r);
  if (!loop) { t.ev.push_back({b0 + bars * 4, Band::KICK, 0, 1}); t.ev.push_back({b0 + bars * 4, Band::CRASH, 0, 1}); }
  for (auto& c : chords) {
    int g = guitarRoot(c.root);
    int inst = c.q == 1 ? Band::GTR_MIN : c.q == 2 ? Band::GTR_7 : Band::GTR_MAJ;
    double B = b0 + c.beat;
    if (style == ROCK8 || style == PUNK || style == RIFF) {
      t.ev.push_back({B, Band::GTR_POWER, g, 0.75f, std::min(c.beats, 2.0) - 0.1});
      if (c.beats > 2) t.ev.push_back({B + 2, Band::GTR_POWER, g, 0.7f, c.beats - 2.1});
      t.ev.push_back({B, inst, g, 0.45f, c.beats - 0.1});
    } else if (style == SHUFFLE || style == FUNK) {
      for (double k = 1; k < c.beats; k += 2) t.ev.push_back({B + k, inst, g, 0.55f, 0.6});
      t.ev.push_back({B, inst, g, 0.45f, 0.4});
    } else {
      t.ev.push_back({B, inst, g, 0.6f, std::min(c.beats, 2.0) - 0.05});
      if (c.beats > 2) t.ev.push_back({B + 2, inst, g, 0.5f, c.beats - 2.05});
    }
  }
  if (!loop && !chords.empty()) t.ev.push_back({b0 + bars * 4, Band::GTR_POWER, guitarRoot(chords.front().root), 0.85f});
  std::sort(t.ev.begin(), t.ev.end(), [](const Ev& a, const Ev& b) { return a.beat < b.beat; });
  t.length = loop ? bars * 4 : b0 + bars * 4 + 3;
  return t;
}
}  // namespace LE
