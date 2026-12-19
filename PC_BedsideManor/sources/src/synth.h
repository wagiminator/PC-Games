// BEDSIDE MANOR (native): the synthesizer of the browser version (js/audio.js + js/sound.js) as a small Web Audio
// engine in C++. Songs are sequenced and played live, as in the browser; every effect is built from the same
// oscillators, noise, biquad filters and gain envelopes, through the same reverb (a convolver with the generated
// impulse response), lead echo and compressor.
#pragma once
#include <string>

namespace Synth {
void init(int sampleRate);
// called on the audio thread: interleaved stereo float
void render(float* out, int frames);
// from the game thread; applied at the start of the next audio block
void playSong(const std::string& name);
void stopMusic();
void sfx(const std::string& name);
void jingle(const std::string& name);
// several songs one after another in a shuffled order (names separated by commas); with first the first name opens the list
void playList(const std::string& names, bool first);
void setMusicVol(float v);  // 0..1 as A.musicVol (bus gain v * 0.5)
void setSfxVol(float v);
void setMuted(bool m);
void duck(float f);  // music bus factor while the loudspeaker talks (1 = normal)
// test runs: render offline without a device
double time();
void addTestSongs();
extern bool noComp;
}  // namespace Synth
