// DREAMHOP (native): sound - recorded music in seamless loops, sound effects, the story teller (counterpart of audio.js)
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
void setDuck(bool d);                          // quieter music under a menu or a story
void sfx(const std::string& name, double vol = 1);
void speak(const std::string& name);           // the story teller; the music steps back while she speaks
bool speaking();
void hush();
void prepare(const std::string& name);         // unpacks a tune ahead of time
bool prepared(const std::string& name);
void playSong(const std::string& name);
void stopMusic(double fade = 0.4);
void ambient(const char* kind, double level);  // steady sounds: "wind", "deep" or null
bool ready();
void pump(double dt, bool end);  // test runs: the sound of a stretch of time into a file
}  // namespace A
