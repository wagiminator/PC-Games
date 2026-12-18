// X-FATHOM (native): sound – the sampled soundtrack, sampled effects and voices
// (counterpart of audio.js)
#pragma once
#include <string>

namespace Audio {
extern int musicLvl, sfxLvl;  // 0..10, level 8 is the reference loudness
extern bool voiceOn, muted;
extern std::string songName;
bool init(const std::string& dataDir);
void shutdown();
void setMusicLvl(int n);
void setSfxLvl(int n);
void setVoice(bool on);
bool toggleMute();
void sfx(const std::string& name);
// spoken announcement: plays the recording of the line if there is one
void say(const std::string& text, bool force = false);
// a recorded line by its key (the trader, the voices of the ending)
void voice(const std::string& key);
void playSong(const std::string& name);
void stopMusic();
// a short tune that plays once; returns its length in seconds
float jingle(const std::string& name);
// fades; call once per frame
void tick(float dt);
}  // namespace Audio
