// SUNSET HIGHWAY (native): sound – sampled radio stations, sampled engine and tyres, effects and voices
// (counterpart of audio.js)
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace Audio {
extern float musicVol, sfxVol;  // 0..1 in steps of 0.1
extern bool voiceOn, muted;
extern std::string songName;
// the radio stations: key (music file) and name
extern const std::vector<std::pair<std::string, std::string>> STATIONS;
bool init(const std::string& dataDir);
void shutdown();
void setMusicVol(float v);
void setSfxVol(float v);
void setVoice(bool on);
bool toggleMute();
void sfx(const std::string& name);
// what the two in the car and the announcer say; false if there is no recording of the line
bool line(const std::string& text);
void playSong(const std::string& name);
void stopMusic();
void jingle(const std::string& name);
// engine, tyre squeal, off-road rumble and wind
void engineOn(bool on);
void engineSet(float rpm, float throttle, float squeal, float rumble, float wind);
// fades and smoothing; call once per frame
void tick(float dt);
// test runs: mix dt seconds of sound into the capture of SH_AUDIO_WAV
void pump(float dt);
}  // namespace Audio
