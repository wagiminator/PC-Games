// HELIX DIVER (native): the three-voice SID-style synthesizer and tracker of the original (js/sid.js), playing the
// soundtrack note by note while it is heard, instead of rendering every tune into a buffer first.
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Sid {
// one step of a drum's wave table: wave, note (absolute above 20, else relative), pulse width (<0: keep), release
struct WtStep { char wave = 'p'; double note = 0; double pw = -1; bool rel = false; };
struct Ins {
  char wave = 0;
  int a = 0, d = 0, s = 0, r = 0;
  double pw = -1, pws = 0, pwMin = -1, pwMax = -1, vib = 0, vibSpeed = 0, vibDelay = 0, vol = 1, glide = 0, arpSpeed = 0;
  bool flt = false, hr = true, reset = false;
  std::vector<int> arp;
  std::vector<WtStep> wt;
};
// an event of a voice: instrument change, filter change, rest, hold, drum, note (optionally sliding or as an arpeggio chord)
struct Ev {
  enum Kind : uint8_t { INS, FX, REST, HOLD, DRUM, NOTE } k = NOTE;
  int len = 0;
  int note = 0;
  bool slide = false;
  char fx = 0, drum = 0;
  double v = 0;
  std::string ins;
  std::vector<int> arp;
};
struct Tune {
  std::string name;
  int speed = 6;
  double vol = 0.3, cut = 0.5, res = 0.3, sweep = 0;
  std::string mode = "lp";
  bool once = false;
  std::string start[3];
  std::map<char, std::string> drums;
  std::vector<Ev> intro[3], body[3];
};
struct Bank {
  std::map<std::string, Ins> ins;
  std::map<std::string, Tune> tunes;
  bool load(const std::string& file);
};

// plays one tune; render() fills mono samples at the given rate and loops the body like the original's loop points
class Player {
 public:
  Player(const Bank& bank, const Tune& tune, double sr);
  // returns the number of samples written (less than n only when a tune that plays once has ended)
  size_t render(float* out, size_t n);
  bool ended() const { return ended_; }
  double length() const { return lengthSec_; }

 private:
  struct Voice {
    double ph = 0, f = 0, base = 0, pw = 0.5, env = 0, a = 0, d = 0, s = 0, r = 0, vol = 1, vibT = 0, slideFrom = 0;
    int stage = 0;  // 0 off, 1 attack, 2 decay, 3 sustain, 4 release
    bool gate = false, flt = false, drum = false;
    const Ins* ins = nullptr;
    uint32_t lfsr = 0x7ffff8;
    double nz = 0, nzPh = 0;
    int frame = 0, slideT = 0, slideLen = 0, pwDir = 1;
    char wave = 0, curWave = 0;
    const std::vector<int>* arp = nullptr;
    const std::vector<WtStep>* wt = nullptr;
  };
  struct Pos { size_t i = 0; int left = 0; bool hr = false; };
  const Bank& bank_;
  const Tune& tune_;
  double sr_, spf_, vol_;
  std::vector<Ev> chans_[3];
  size_t loopIdx_[3];
  int frames_, loopFrame_, endFrame_, fr_ = 0;
  Voice v_[3];
  Pos pos_[3];
  std::string cur_[3];
  double cut_, res_, sweep_;
  int mode_;
  double lp_ = 0, bp_ = 0, sample_ = 0;
  size_t frameLeft_ = 0;  // samples left in the current 50 Hz frame
  double F_ = 0, Q_ = 0;
  bool ended_ = false;
  double lengthSec_ = 0;
  void trigger(Voice& v, const Ins* ins, double note, const std::vector<int>* arp, bool slide);
  void release(Voice& v);
  void frameUpdate(Voice& v);
  const Ev* nextTimed(int c, size_t k) const;
  void stepFrame();
};
}  // namespace Sid
