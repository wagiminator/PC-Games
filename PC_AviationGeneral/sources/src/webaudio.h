// AVIATION GENERAL (native): a small audio graph with the semantics of the Web Audio API – oscillators, a noise buffer,
// biquad filters, gains, a stereo panner, a convolution reverb and the limiter, with sample-accurate parameter
// automation (setValueAtTime, linear and exponential ramps) and modulation of parameters by other nodes.
// The browser version builds every sound from such nodes at the moment it plays (js/audio.js); audio.cpp does the same
// with this graph, so the sounds keep their timing, filters and envelopes.
#pragma once
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace WA {
constexpr int BLOCK = 128;
extern double sampleRate;
// the graph is built by the game thread and rendered by the audio thread: hold this while building
std::recursive_mutex& lock();
double currentTime();

struct Node;
using NodeP = std::shared_ptr<Node>;

struct Param {
  double value = 0;  // the intrinsic value before the first event
  struct Ev { int type; double t, v; };  // 0 set, 1 linear ramp, 2 exponential ramp
  std::vector<Ev> ev;
  std::vector<NodeP> mod;  // nodes connected to the parameter (added to its value)
  void setValueAtTime(double v, double t) { add({0, t, v}); }
  void linearRampToValueAtTime(double v, double t) { add({1, t, v}); }
  void exponentialRampToValueAtTime(double v, double t) { add({2, t, v}); }
  double at(double t) const;
  bool automated() const { return !ev.empty() || !mod.empty(); }
  // values for one block starting at time t0
  void block(double t0, float* out, uint64_t blk);
 private:
  void add(const Ev& e);
};

struct Node {
  std::vector<NodeP> in;
  int channels = 1;
  float out[2][BLOCK] = {};
  uint64_t rendered = ~0ull;
  bool persistent = false;
  virtual ~Node() = default;
  void connect(const NodeP& dst);  // to another node
  void connect(Param& p);          // to a parameter
  const float* const* pull(uint64_t blk, double t0);
  virtual void process(double t0, uint64_t blk) = 0;
  virtual bool done(double t) const;
  // the inputs summed (mono inputs go to both channels of a stereo sum); returns the channel count
  int mix(uint64_t blk, double t0, float sum[2][BLOCK]);
  std::weak_ptr<Node> self;
};

struct Source : Node {
  double startT = 1e30, stopT = 1e30;
  void start(double t) { startT = t; }
  void stop(double t) { stopT = t; }
  bool done(double t) const override { return t > stopT + 0.01; }
};
struct Osc : Source {
  std::string type = "sine";
  Param frequency;
  double phase = 0;
  Osc() { frequency.value = 440; }
  void process(double t0, uint64_t blk) override;
};
struct Noise : Source {  // AudioBufferSourceNode with the game's noise buffer
  bool loop = false;
  double offset = 0;
  size_t pos = 0; bool begun = false;
  void start(double t, double off = 0) { startT = t; offset = off; }
  void process(double t0, uint64_t blk) override;
};
struct Biquad : Node {
  std::string type = "lowpass";
  Param frequency, Q;
  double z[2][2] = {};
  Biquad() { frequency.value = 350; Q.value = 1; }
  void process(double t0, uint64_t blk) override;
};
struct Gain : Node {
  Param gain;
  Gain() { gain.value = 1; }
  void process(double t0, uint64_t blk) override;
  bool done(double t) const override;
};
struct Panner : Node {
  Param pan;
  Panner() { channels = 2; }
  void process(double t0, uint64_t blk) override;
};
struct Convolver : Node {
  // a stereo impulse response, normalized like Chrome does (by its RMS power, −58 dB calibration)
  void setBuffer(const std::vector<float>& l, const std::vector<float>& r);
  void process(double t0, uint64_t blk) override;
  struct Impl;
  std::shared_ptr<Impl> impl;
  Convolver() { channels = 2; }
};
struct Compressor : Node {
  // DynamicsCompressorNode with Chrome's static curve, knee and automatic makeup gain
  double threshold = -24, knee = 30, ratio = 12, attack = 0.003, release = 0.25;
  void setup();
  void process(double t0, uint64_t blk) override;
  double linThr = 0, kneeThr = 0, kneeThrDb = 0, yKneeDb = 0, K = 1, slope = 1, makeup = 1;
  double detector = 1, gain = 1, maxAttackDb = -1, kA = 0, kB = 0, kC = 0, kD = 0, kE = 0;
  std::vector<float> delay[2]; size_t dpos = 0; int divPos = 0; double envRate = 1, scaledDesired = 1;
  bool ready = false;
  double curve(double x) const;
};

template <class T> std::shared_ptr<T> make() { auto p = std::make_shared<T>(); p->self = p; return p; }
// the noise buffer (1.5 s of white noise, as A.noiseBuf)
const std::vector<float>& noiseBuffer();
double random();

// the output: the destination node, rendered by render(); hook runs before each block (the music scheduler)
void setDestination(const NodeP& n);
void setHook(void (*fn)(double t));
void render(float* interleaved, int frames);
}  // namespace WA
