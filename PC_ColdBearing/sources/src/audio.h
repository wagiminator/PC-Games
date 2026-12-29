// COLD BEARING: sound with miniaudio – the sea (calculated live), effects, voices of the crew, the music of the menus.
#pragma once
#include <string>
#include "seasound.h"

namespace A {
extern float musicVol, sfxVol;
extern bool muted;
extern Ear ear;
bool init(const std::string& dataDir);
void shutdown();
void suspend(bool away);
void music(const std::string& name, float level = 1);        // data/music/<name>.orc, "" stops it
void sea(bool on);                                            // the hydrophone
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);   // data/sfx/<name>.ogg
void say(const std::string& name, bool urgent = false);      // data/voice/<en|de>/<name>.ogg; urgent ones interrupt
void say2(const std::string& name);                           // after the last one
void hush();
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void tick(float dt);
void pump(float dt);
}  // namespace A
