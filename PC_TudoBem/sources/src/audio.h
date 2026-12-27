// TUDO BEM?: sound with miniaudio – the band (scores played live), the voices and the effects.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol, voiceVol;
extern bool muted;
bool init(const std::string& dataDir);
void shutdown();
// Android: the app goes to the background (silence, the sound device is released) or comes back
void suspend(bool away);

// pieces: data/music/<name>.orc, played by the band in src/music; the same name again only changes the level (0..1)
void music(const std::string& name, float level = 1);

// voices: data/voice/index.txt says which file belongs to a speaker and a sentence
void say(const std::string& who, const std::string& text, bool slow = false);      // stops what is being said
void sayNext(const std::string& who, const std::string& text, bool slow = false);  // after what is being said
void hush();
bool has(const std::string& who, const std::string& text);   // is there a recording?
bool hasSlow(const std::string& who, const std::string& text);   // ... and a slow one?
bool speaking();
const std::string& speaker();   // who is speaking, "" if nobody

// effects: data/sfx/<name>.ogg; vol 0..1 on top of the effect volume
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);

void setMusicVol(float v);
void setSfxVol(float v);
void setVoiceVol(float v);
bool toggleMute();
void tick(float dt);
// test runs (TB_AUDIO_WAV=file.wav): render the sound of the step into the file
void pump(float dt);
}  // namespace A
