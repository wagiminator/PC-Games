// LOW END: the band – synthesized instruments, a sample-exact sequencer, the mixer and the bass effects chain.
// Everything is rendered in the audio callback (A::render) on top of the songs and sounds of miniaudio's engine.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace Band {
const int RATE = 48000;

// instruments: drums are one-shots, BASS / GTR_* take a MIDI note
enum Inst { KICK = 0, SNARE, GHOST, HAT, HAT_OPEN, CRASH, RIDE, TOM_HI, TOM_LO, STICK, CLICK, CLICK_HI,
            BASS, BASS_PICK, GTR_POWER, GTR_MUTE, GTR_MAJ, GTR_MIN, GTR_7, INSTS };
enum Bus { DRUMS = 0, GUITAR, BASSBUS, LIVE, CLICKS, BUSES };
int busOf(int inst);

struct Ev { double beat; int inst; int note = 0; float vel = 1; double len = 0; int tag = -1; };   // len in beats (0: let it ring); tag: for the game
struct Track {
  std::vector<Ev> ev;
  double bpm = 120, length = 16;   // beats; the track loops when loop is set
  bool loop = false;
  float swing = 0;                 // 0 straight, 0.33 a shuffle: every second eighth comes later
  int beatsPerBar = 4;
};

void init();                       // builds the instruments (about 0.3 s)
void play(const Track& t, double fromBeat = 0);
void replace(const Track& t);      // a changed track keeps playing at the same beat
void stop(float fade = 0.15f);
void setPaused(bool p);            // the beat stands still, the voices fade
bool playing();
double beat();                     // the beat the listener hears now (latency removed, smooth)
double beatAtFrame(double outputFrame);
double frameOfBeat(double beat);   // the output frame (heard) at which a beat sounds
double seconds();                  // seconds since play() as heard
const Track& track();
int loops();                       // completed loops of a looping track

// play a single note now (clicks on a fretboard, answers); returns nothing, the voice fades by itself
void note(int inst, int midi, float vel = 1, double seconds = 1.2);
void noteAt(int inst, int midi, double beat, float vel = 1, double lenBeats = 0);   // scheduled on the running track

// mixer
extern float vol[BUSES];
extern bool mute[BUSES];
extern float master;

// faults for the soundcheck
struct Faults {
  float guitarCents = 0;     // the guitar out of tune
  float bassCents = 0; int bassBelow = 0;   // bass notes below this MIDI note are out of tune by bassCents
  float drumRush = 0;        // beats per bar the drums move ahead (+) or lag (-), reset every 4 bars
  float hum = 0;             // 50 Hz hum on the bass DI
  float boom = 0;            // dB of extra low end on the bass
  int wrongNoteBeat = -1;    // this beat of the loop the bass plays a semitone off
};
extern Faults faults;

// the bass effects chain (also for the live bass)
enum Pedal { COMP = 0, DRIVE, FUZZ, OCTAVE, CHORUS, PEDALS };
struct Slot { int type = -1; bool on = true; float k[3] = {0.5f, 0.5f, 0.5f}; };
struct Chain {
  Slot slot[4];
  float gain = 0.3f, bass = 0.5f, mid = 0.5f, treble = 0.5f, level = 0.7f;   // the amp, 0..1 (0.5 = flat)
};
void setChain(const Chain& c);
const Chain& chain();
const char* pedalName(int p);

// the levels of the buses for meters (peak, 0..1)
float meter(int bus);

// audio thread: adds the band into an interleaved stereo float buffer
void render(float* out, int frames, int64_t firstFrame);
}  // namespace Band
