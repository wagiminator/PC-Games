// NOTHING ON TONIGHT: sound with miniaudio – effects and the music.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted, quiet;                                     // quiet: nothing starts (a programme is being wound forward)
bool init(const std::string& dataDir);
void shutdown();
void suspend(bool away);
void music(const std::string& name, float level = 1);        // data/music/<name>.orc, "" stops it
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);   // data/sfx/<name>.ogg
void loop(const std::string& name, float vol);              // data/sfx/<name>.ogg without end, call it every frame with the volume it should have
void band(const std::string& tune);                         // <tune>_band, _mouth and _hush, in step with each other; "" stops them
void mix(float band, float mouth, float hush);
void voice(const std::string& name);                        // data/voice/<language>/<name>.ogg, cuts off what she was saying
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void tick(float dt);
void pump(float dt);
}  // namespace A
