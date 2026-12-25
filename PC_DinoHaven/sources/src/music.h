// DINO HAVEN (native): the music: an orchestra of recorded notes plays the pieces live (counterpart of js/music.js).
#pragma once
#include <string>

namespace Music {
void init(const std::string& dataDir, int sampleRate);
void shutdown();
// what is to be heard: title, park, storm, escape, won, lost. The change comes when it suits the music
void play(const std::string& name);
// on the game thread, every frame, with the game clock in seconds
void tick(double clock);
// on the audio thread: adds the music to both channels
void mix(float* left, float* right, int frames);
// test runs: waits until everything that was opened is ready
void sync();
std::string info();
}  // namespace Music
