// LOW END: the real bass – an input device (USB guitar cable, audio interface, microphone), monitoring through the
// effects chain, pitch detection (YIN), note onsets and the tuner.
#pragma once
#include <string>
#include <vector>

namespace BassIn {
struct Note { double frame; float midi; float level; };   // frame: on the heard timeline (Band::beatAtFrame)
std::vector<std::string> devices();     // input devices of the system
bool open(int device);                  // -1: none
void close();
bool active();                          // a device is open, or test input
int device();
std::string deviceName();
void update();                          // main thread, every frame: analysis
bool pop(Note& n);                      // the next detected note
void clearNotes();
double decidedFrame();                  // every note played before this heard-timeline frame has been reported
float pitch();                          // the current pitch as a MIDI number (0: none), for the tuner
float level();                          // input level 0..1
extern float monitor;                   // how loud the live bass is heard (0..1)
extern double offsetFrames;             // calibration: subtracted from note times
void loadSettings();
void saveSettings();
// test runs: a synthesized note enters the input as if played (heard-timeline frame)
void fake(int midi, double atFrame);
bool faking();
// audio thread
void monitorRead(float* dst, int frames);
void produce(int frames, long long firstOutputFrame);   // feeds the test input
}  // namespace BassIn
