// LOW END: songs made from styles – drums, guitar and a bass part with tab positions
#pragma once
#include <string>
#include <vector>
#include "band.h"

namespace LE {
enum Style { QUARTERS = 0, ROCK8, PUNK, RIFF, FUNK, SHUFFLE, STYLES };
struct BassNote { double beat; int midi; int string; int fret; double len; };
struct Chart {
  Band::Track track;
  std::vector<BassNote> notes;     // the bass part (also in the track, as BASS events tagged with the note's index)
  std::vector<std::pair<double, int>> drums;   // kick (0) and snare (1) for the drawing
  std::string name;
  double startBeat = 4;            // after the count-in
  double endBeat = 0;
};
const char* styleName(int s);
Chart makeSong(int style, unsigned seed, int bars = 20);
// tab positions: the lowest comfortable place near the hand
void placeNotes(std::vector<BassNote>& notes, int strings, int firstOpen);
// a backing track without bass: drums and guitar over chords (beats from the start of the music; the count-in of
// four sticks, if any, comes before beat 0, so the music then starts at track beat 4)
struct BackChord { double beat; double beats; int root; int q; };   // root: MIDI of the bass root, q: 0 major, 1 minor, 2 seventh
Band::Track backing(int style, const std::vector<BackChord>& chords, double bpm, bool countIn, bool loop);
int guitarRoot(int bassRoot);
// chords as text: root pitch class and quality (0 major, 1 minor, 2 seventh)
std::string chordName(int pc, int quality);
}  // namespace LE
