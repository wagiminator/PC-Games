// STARHAUL (native): orchestral music that follows the flight, the engine hum and synthesized sound effects
// (counterpart of js/audio.js)
#pragma once
#include <string>

namespace A {
extern double musicVol, sfxVol;  // 0..1
extern bool muted;
bool init(const std::string& dataDir);
void shutdown();
void setMusicVol(double v);
void setSfxVol(double v);
void toggleMute();
void sfx(const std::string& name);
void setEngine(double level, bool jump = false);  // the hum follows the throttle; below 0: off
void playSong(const std::string& mood);           // title, docked, calm, tension, combat, alien, waltz, gameover
void prepareSong(const std::string& mood);        // opens the next piece of a mood ahead of time
std::string nowPlaying();
void tick(double dt);                             // once per frame: fading, pauses between the pieces
void setHidden(bool h);                           // the window is minimized: the music waits
void pump(double dt);                             // test runs (SH_AUDIO_WAV=file): the sound of a stretch of time into a file
}  // namespace A
