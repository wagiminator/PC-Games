// SHOULD BE GOING: sound with miniaudio – effects and the music.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted, quiet;                                     // quiet: nothing starts (a programme is being wound forward)
bool init(const std::string& dataDir);
void shutdown();
void suspend(bool away);
void music(const std::string& name, float level = 1);        // data/music/<name>.orc, "" stops it
void jingle(const std::string& name, float level = 1);       // once, over whatever is playing
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);   // data/sfx/<name>.ogg
void loop(const std::string& name, float vol);              // data/sfx/<name>.ogg without end, call it every frame with the volume it should have
void layers(const std::string& tune);                       // a tune in five layers that run in step (<tune>_lead, _deco, _drum, _bass, _box); "" stops them
void mix(float lead, float deco, float drum, float bass, float box);
void duck(float v);                                         // all five softer for a moment
double beat();                                              // where the tune is
int bar();                                                  // beats in a bar
bool chord(double beat, int tone[3]);                       // root, third and fifth there, 0 = c
void voice(const std::string& name);                        // data/voice/<language>/<name>.ogg, cuts off what she was saying
void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
void tick(float dt);
void pump(float dt);
}  // namespace A
