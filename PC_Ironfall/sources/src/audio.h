// IRONFALL (native): sound - recorded music in seamless loops, sound effects and the announcer (counterpart of audio.js)
#pragma once
#include <string>

namespace A {
extern int musicLvl, sfxLvl;   // 0 to 10, 8 is the normal loudness
extern bool muted, voiceOn;
bool init(const std::string& dataDir);
void shutdown();
void setMusicLvl(int n);
void setSfxLvl(int n);
bool toggleMute();                             // true: silent now
void setVoice(bool on);
void sfx(const std::string& name);
void loop(const char* name, bool on);          // running sounds: asked for again and again, they fade out by themselves otherwise
void say(const std::string& key, double gapMs = 700, bool force = false);  // the announcer: one voice at a time
void prepare(const std::string& name);         // unpacks a tune ahead of time
bool prepared(const std::string& name);
void playSong(const std::string& name);
void jingle(const std::string& name);          // a short tune, played once
void stopMusic(double fade = 0.4);
bool ready();
void pump(double dt, bool end);  // test runs: the sound of a stretch of time into a file
}  // namespace A
