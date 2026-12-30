// THE LATE PORTER: sound with miniaudio – effects and the music.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol, voiceVol;
extern bool muted;
bool init(const std::string& dataDir);
void shutdown();
void suspend(bool away);
void music(const std::string& name, float level = 1);        // data/music/<name>.orc, "" stops it
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);   // data/sfx/<name>.ogg
void voice(const std::string& name, float wait = 0);          // data/voice/<name>_<language>.ogg after a pause, "" stops it; the music steps back meanwhile
void setVoiceVol(float v);
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void tick(float dt);
void pump(float dt);
}  // namespace A
