// ODD STEPS: sound with miniaudio – effects and the music.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted;
bool init(const std::string& dataDir);
void shutdown();
void suspend(bool away);
void music(const std::string& name, float level = 1);        // data/music/<name>.orc, "" stops it
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);   // data/sfx/<name>.ogg
void loop(const std::string& name, float vol);              // data/sfx/<name>.ogg without end, call it every frame with the volume it should have
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void tick(float dt);
void pump(float dt);
}  // namespace A
