// PRIMORDIA 2 (native): sound – the sampled soundtrack, sampled effects and voices (counterpart of audio.js)
#pragma once
#include <string>

namespace Audio {
extern int musicLvl, sfxLvl;  // 0..10, level 8 is the reference loudness
extern bool voiceOn, muted;
bool init(const std::string& dataDir);
void shutdown();
void setMusicLvl(int n);
void setSfxLvl(int n);
void setVoice(bool on);
bool toggleMute();
void sfx(const std::string& name);
// spoken announcement: plays the recording of the line if there is one
void say(const std::string& text, bool force = false);
bool voice(const std::string& key);
// the trader speaks his line if there is a recording of it
bool trader(const std::string& line);
void playSong(const std::string& name);
void stopMusic();
void jingle(const std::string& name);
// cross-fades at the loop points; call once per frame
void tick(float dt);
extern std::string songName;
}  // namespace Audio
