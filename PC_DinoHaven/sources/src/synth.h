// DINO HAVEN (native): the sound effects of the browser version (js/audio.js + js/sound.js) as a small Web Audio
// engine in C++. Every effect is built from the same oscillators, noise, biquad filters and gain envelopes, through
// the same reverb (a convolver with the generated impulse response) and compressor. The music runs through here too.
#pragma once
#include <string>

namespace Synth {
void init(int sampleRate);
// called on the audio thread: interleaved stereo float, effects and music
void render(float* out, int frames);
// from the game thread; applied at the start of the next audio block
void sfx(const std::string& name);
void setMusicVol(float v);
void setSfxVol(float v);
void setMuted(bool m);
}  // namespace Synth
