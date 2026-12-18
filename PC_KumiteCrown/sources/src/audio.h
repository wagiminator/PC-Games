// KUMITE CROWN (native): music, sound effects and voices (counterpart of the sound part of audio.js)
#pragma once
#include <string>

namespace Audio {
extern bool muted;
bool init(const std::string& dataDir);
void shutdown();
void music(const std::string& name);       // loops (mus_win plays once)
void musicStop();
void sfxMusic(const std::string& name);    // the victory fanfare
void updateVolumes();
void sfx(const std::string& name, float v = 1);
// announcer (side < 0) or a fighter's voice (side 0 / 1): one line per channel at a time
void voice(const std::string& name, int side = -1);
void toggleMute();
// test runs: mix dt seconds of sound into the capture of KC_AUDIO_WAV
void pump(float dt);
}  // namespace Audio
