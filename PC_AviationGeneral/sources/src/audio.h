// AVIATION GENERAL (native): synthesized sound effects, movement and flight sounds and a quiet drum-and-pad loop
// (counterpart of js/audio.js, built from the same Web Audio nodes with webaudio.h, played with miniaudio)
#pragma once
#include <string>

namespace A {
extern bool muted;
extern double sfxVol, musicVol;
bool init();
void shutdown();
void toggleMute();
void sfx(const std::string& name);
// kind: tracks, wheels, foot, heli, uav; heavy: 0 (light) … 1 (main battle tank); pan: −1 left … 1 right
void move(const std::string& kind, double dur, double heavy = 0.5, double pan = 0);
// kind: turboprop, jet, swarm; peak: share of the flight when it is closest; p0, p1: pan at start and end
void flight(const std::string& kind, double dur, double peak = 0.5, double p0 = -0.6, double p1 = 0.6, int n = 6);
// test runs (AG_AUDIO_WAV=file.wav): render the sound of each game step into the file instead of playing it
void pump(double dt);
}  // namespace A
