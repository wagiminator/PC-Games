// LOW END: sound with miniaudio – the songs (streamed MP3) and the effects.
#pragma once
#include <string>

namespace A {
extern float musicVol, sfxVol;
extern bool muted;
bool init(const std::string& dataDir, bool test = false);
// the output clock: frames rendered, the device latency, the frame being rendered now and the frame heard now
long long renderedFrames();
int latencyFrames();
double nowFrame();
double heardFrame();
bool realDevice();
void shutdown();

// songs: data/music/<name>.mp3, streamed. fade: seconds of fade-in. loop: start again at the end.
void playSong(const std::string& name, float fade = 0.4f, bool loop = false, double from = 0);
void stopMusic(float fade = 0.6f);
void pauseSong(bool pause);
const std::string& song();
// the song's position in seconds as the listener hears it (smoothed; without a sound device it runs on the game clock).
// When the song loops the time keeps counting up (length * loops + position).
double songTime();
bool songEnded();
double songLength();

// effects: data/sfx/<name>.mp3; vol 0..1 on top of the effect volume, pan -1 (left) .. 1 (right)
void sfx(const std::string& name, float vol = 1, float pan = 0, float pitch = 1);
// a long sound in the background (the flock over the title), faded in and out
void ambience(const std::string& name, float vol);
// three looping nature sounds side by side (slot 0..2); the same name again only changes the volume, "" fades out
void ambience(int slot, const std::string& name, float vol);

void setMusicVol(float v);
void setSfxVol(float v);
bool toggleMute();
// the game clock in seconds (gaps between effects), and the music time of test runs without a sound device
void tick(float dt);
// test runs (LE_AUDIO_WAV=file.wav): render the sound of the step into the file
void pump(float dt);
}  // namespace A
