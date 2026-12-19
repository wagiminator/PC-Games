// BEDSIDE MANOR (native): sound (counterpart of XA.Audio in js/audio.js): the synthesizer for music and effects,
// and the spoken lines, which the browser version speaks with the Web Speech API.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted, voiceOn;
bool init(const std::string& dataDir);
void shutdown();
void playSong(const std::string& name);
void stopMusic();
void sfx(const std::string& name);
void jingle(const std::string& name);
void playList(const std::string& names, bool first);
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void setVoice(bool on);
struct SayOpt { float pitch = 1, rate = 1; bool force = false; float gap = 0.9f; };
void say(const std::string& text, SayOpt opt = {});
// a recorded loudspeaker announcement (true: the key has a recording, played or deliberately not)
bool paClip(const std::string& key);
// the game clock in seconds (for the gaps between effects and lines)
void tick(float dt);
// test runs (BM_AUDIO_WAV=file.wav): render the sound of the step into the file
void pump(float dt);
}  // namespace A
