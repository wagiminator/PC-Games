// DINO HAVEN (native): sound (counterpart of XA.Audio in js/audio.js): the synthesizer for the effects,
// the orchestra and the spoken lines, which the browser version speaks with the Web Speech API.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted, voiceOn;
bool init(const std::string& dataDir);
void shutdown();
// title, park, storm, escape, won, lost
void playSong(const std::string& name);
void sfx(const std::string& name);
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void setVoice(bool on);
struct SayOpt { float pitch = 1, rate = 1; bool force = false; float gap = 0.9f; };
void say(const std::string& text, SayOpt opt = {});
// the game clock in seconds (for the gaps between effects and lines)
void tick(float dt);
// test runs (DH_AUDIO_WAV=file.wav): render the sound of the step into the file
void pump(float dt);
}  // namespace A
