// AVIATION GENERAL (native): synthesized sound effects and a quiet drum-and-pad loop (counterpart of js/audio.js).
// Every sound is built from Web Audio nodes when it plays, as in the browser; webaudio.cpp renders the graph and
// miniaudio sends it to the speakers.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#define MA_NO_RESOURCE_MANAGER
#define MA_NO_NODE_GRAPH
#define MA_NO_ENGINE
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <functional>
#include <cstdio>
#include <map>
#include <vector>
#include "store.h"
#include "webaudio.h"

namespace A {
using namespace WA;
bool muted = false;
double sfxVol = 0.7, musicVol = 0.35;
static const double BOOST = 1.65, MUSIC_BOOST = 1.25;
static bool ok = false, device = false;
static ma_device dev;
static std::shared_ptr<Gain> master, sfxBus, musBus, verbIn;
static std::map<std::string, double> last;
static std::string wavPath;
static std::vector<float> wavBuf;
static double wavAcc = 0;

static void callback(ma_device*, void* out, const void*, ma_uint32 frames) { render((float*)out, (int)frames); }

/* ---------- building blocks ---------- */
using P = std::shared_ptr<Gain>;
static NodeP to(const NodeP& d) { return d ? d : NodeP(sfxBus); }
static void noise(double t, double dur, double f0, double f1, double vol, const char* type = "lowpass", double q = 0.7, NodeP dest = nullptr) {
  auto n = make<Noise>(); auto f = make<Biquad>(); auto g = make<Gain>();
  f->type = type; f->Q.value = q;
  f->frequency.setValueAtTime(f0, t); f->frequency.exponentialRampToValueAtTime(std::max(20.0, f1), t + dur);
  g->gain.setValueAtTime(0.0001, t); g->gain.exponentialRampToValueAtTime(vol, t + 0.01); g->gain.exponentialRampToValueAtTime(0.0001, t + dur);
  n->connect(f); f->connect(g); g->connect(to(dest)); n->start(t); n->stop(t + dur + 0.05);
}
static void tone(double t, double dur, double f0, double f1, double vol, const char* type = "sine", NodeP dest = nullptr) {
  auto o = make<Osc>(); auto g = make<Gain>();
  o->type = type; o->frequency.setValueAtTime(f0, t); o->frequency.exponentialRampToValueAtTime(std::max(20.0, f1), t + dur);
  g->gain.setValueAtTime(0.0001, t); g->gain.exponentialRampToValueAtTime(vol, t + 0.01); g->gain.exponentialRampToValueAtTime(0.0001, t + dur);
  o->connect(g); g->connect(to(dest)); o->start(t); o->stop(t + dur + 0.05);
}
// a sound source that also feeds the echo
static P wet(double amount) {
  auto g = make<Gain>(); g->connect(sfxBus);
  auto s = make<Gain>(); s->gain.value = amount; g->connect(s); s->connect(verbIn);
  return g;
}
// one shot: a sharp crack, a body of filtered noise and a low thump
struct Shot { double crack = 0, crackDur = 0.04, body = 0, bodyDur = 0.25, bodyF = 2200, bodyF1 = 150, thump = 0, thumpDur = 0.3, thumpF = 110, thumpF1 = 35, verb = 0.6; };
static void shot(double t, const Shot& o) {
  auto out = wet(o.verb);
  if (o.crack) noise(t, o.crackDur, 9000, 2500, o.crack, "highpass", 0.7, out);
  if (o.body) noise(t, o.bodyDur, o.bodyF, o.bodyF1, o.body, "lowpass", 0.8, out);
  if (o.thump) tone(t, o.thumpDur, o.thumpF, o.thumpF1, o.thump, "sine", out);
}
// a rocket motor: ignition pop, then a roaring hiss that sweeps and fades as it flies away
static void rocket(double t, double dur, double vol, double f0, double f1, NodeP out) {
  noise(t, 0.08, 3000, 400, vol * 1.2, "lowpass", 0.7, out);
  noise(t + 0.02, dur, f0, f1, vol * 2.8, "bandpass", 0.9, out);
  noise(t + 0.02, dur * 0.8, 6000, 2500, vol * 0.9, "highpass", 0.7, out);
}
static void chop(double t, double dur, double rate, double vol) { for (int k = 0; k < dur * rate; k++) noise(t + k / rate, 0.06, 900, 200, vol, "lowpass"); }

/* ---------- movement sounds: as long as the move is shown, from where the unit is on screen ---------- */
void move(const std::string& kind, double dur, double heavy, double pan) {
  if (!ok || muted) return;
  std::lock_guard<std::recursive_mutex> lk(lock());
  // the sound lingers for about a second after the unit stops, fading away
  double t = currentTime() + 0.01, Dd = std::max(0.35, dur), TAIL = 1.0, T = Dd + TAIL;
  auto fade = [&](double tt) { return tt < t + Dd ? 1.0 : std::max(0.05, 1 - (tt - t - Dd) / TAIL); };
  // levels balanced against the weapon sounds (offline render): movement stays below the shots
  auto out = make<Gain>();
  out->gain.value = kind == "tracks" ? 0.55 : kind == "wheels" ? 0.8 : kind == "foot" ? 2.4 : kind == "heli" ? 3.4 : kind == "uav" ? 1.5 : 1;
  { auto p = make<Panner>(); p->pan.value = std::max(-0.8, std::min(0.8, pan)); out->connect(p); p->connect(sfxBus); }
  { auto send = make<Gain>(); send->gain.value = 0.3; out->connect(send); send->connect(verbIn); }
  // a sustained voice with fade in and fade out
  auto env = [&](NodeP node, double vol, double fadeIn = 0.15, double fadeOut = -1) {
    if (fadeOut < 0) fadeOut = TAIL;
    auto g = make<Gain>();
    g->gain.setValueAtTime(0.0001, t); g->gain.exponentialRampToValueAtTime(vol, t + fadeIn);
    g->gain.setValueAtTime(vol, t + T - fadeOut); g->gain.exponentialRampToValueAtTime(0.0001, t + T);
    node->connect(g); g->connect(out); return g;
  };
  auto osc = [&](const char* type, double f, double f1 = 0) {
    auto o = make<Osc>(); o->type = type; o->frequency.setValueAtTime(f, t);
    if (f1) o->frequency.linearRampToValueAtTime(f1, t + std::min(T, 1.2));
    o->start(t); o->stop(t + T + 0.05); return o;
  };
  auto lfo = [&](double rate, double depth, Param& target) {
    auto l = make<Osc>(); auto g = make<Gain>(); l->frequency.value = rate; g->gain.value = depth; l->connect(g); g->connect(target); l->start(t); l->stop(t + T + 0.05);
  };
  auto filt = [&](const char* type, double f, double q = 0.7) { auto b = make<Biquad>(); b->type = type; b->frequency.value = f; b->Q.value = q; return b; };
  auto hiss = [&]() { auto n = make<Noise>(); n->loop = true; n->start(t, WA::random()); n->stop(t + T + 0.05); return n; };
  auto ticks = [&](double rate, const std::function<void(double, int)>& fn) { for (int k = 0, n = (int)std::floor(T * rate); k < n; k++) fn(t + k / rate + WA::random() * 0.25 / rate, k); };
  auto R = [] { return WA::random(); };
  if (kind == "tracks" || kind == "wheels") {
    bool tr = kind == "tracks";
    double f0 = tr ? 42 - 10 * heavy : 62, f1 = tr ? 50 - 10 * heavy : 92;
    // diesel engine: a sawtooth growl, low-passed, with a slow throb
    auto e = osc("sawtooth", f0, f1); auto lp = filt("lowpass", tr ? 420 : 650, 1.2); e->connect(lp);
    auto eg = env(lp, tr ? 0.16 + 0.06 * heavy : 0.12); lfo(tr ? 7 : 11, 0.04, eg->gain);
    auto sub = osc("sine", f0 / 2, f1 / 2); env(sub, tr ? 0.12 + 0.08 * heavy : 0.05);
    // exhaust and ground noise
    auto n = hiss(); auto nl = filt("lowpass", tr ? 260 : 900, 0.8); n->connect(nl); env(nl, tr ? 0.10 : 0.07);
    if (tr) {
      // a short squeal of metal on metal: a gliding, slightly wavering tone, filtered narrow
      auto squeal = [&](double tt, double d, double fa, double fb, double vol, double vib) {
        auto o = make<Osc>(); auto bp = filt("bandpass", (fa + fb) / 2, 5); auto g = make<Gain>();
        o->type = "triangle"; o->frequency.setValueAtTime(fa, tt); o->frequency.linearRampToValueAtTime(fb, tt + d);
        auto l = make<Osc>(); auto lg = make<Gain>(); l->frequency.value = vib; lg->gain.value = fa * 0.012; l->connect(lg); lg->connect(o->frequency);
        g->gain.setValueAtTime(0.0001, tt); g->gain.exponentialRampToValueAtTime(vol, tt + std::min(0.03, d / 3)); g->gain.exponentialRampToValueAtTime(0.0001, tt + d);
        o->connect(bp); bp->connect(g); g->connect(out); o->start(tt); o->stop(tt + d + 0.02); l->start(tt); l->stop(tt + d + 0.02);
      };
      // a heavy clatter of the links, the long groan of the road wheels and now and then a short squeak
      ticks(11 - 3 * heavy, [&](double tt, int) { double f = fade(tt) * fade(tt); noise(tt, 0.07, 1700, 800, (0.05 + 0.02 * heavy) * f, "bandpass", 3, out); noise(tt + 0.015, 0.04, 600, 300, 0.04 * f, "bandpass", 2, out); });
      ticks(0.9, [&](double tt, int) { double a = R(), b = R(), c = R(), d = R(); squeal(tt + a * 0.3, 0.35 + b * 0.2, 900 + c * 200, 1150 + d * 200, 0.026 * fade(tt), 18); });
      ticks(2.5, [&](double tt, int) { if (R() < 0.4) { double a = R(); squeal(tt, 0.08, 2200 + a * 500, 2500, 0.016 * fade(tt), 40); } });
    } else {
      // tyres on the road
      auto r = hiss(); auto rb = filt("bandpass", 1100, 0.6); r->connect(rb); env(rb, 0.035, 0.4);
    }
  } else if (kind == "foot") {
    // a squad marching in step at 120 steps a minute; even a short move is heard as at least four steps,
    // the last ones falling quiet as the squad halts
    double rate = 2; int n = std::max(4, (int)std::ceil((Dd + 0.5) * rate));
    for (int k = 0; k < n; k++) {
      double tt = t + 0.05 + k / rate, f = k < n - 2 ? 1 : k == n - 2 ? 0.6 : 0.3; bool left = k % 2 == 0;
      // heavy combat boots on soft ground, deep and muffled; every boot lands within a few milliseconds
      for (int b = 0; b < 5; b++) { double bt = tt + R() * 0.02; noise(bt, 0.16, left ? 340 : 300, 80, 0.12 * f, "lowpass", 0.9, out); noise(bt + 0.01, 0.05, 900, 500, 0.012 * f, "bandpass", 1.5, out); }
      tone(tt, 0.13, left ? 72 : 66, 42, 0.16 * f, "sine", out);
    }
  } else if (kind == "heli") {
    // main rotor blade slap ("wop-wop") and the buzz of the tail rotor
    ticks(6.2, [&](double tt, int) { double f = fade(tt); noise(tt, 0.09, 700, 180, 0.13 * f, "lowpass", 1.4, out); tone(tt, 0.08, 85, 55, 0.07 * f, "sine", out); });
    auto w = hiss(); auto wl = filt("lowpass", 500, 0.7); w->connect(wl); auto wg = env(wl, 0.07, 0.25); lfo(6.2, 0.03, wg->gain);
    auto trr = hiss(); auto tbp = filt("bandpass", 380, 3); trr->connect(tbp); auto tg = env(tbp, 0.03, 0.25); lfo(28, 0.02, tg->gain);
  } else if (kind == "uav") {
    // a small two-stroke engine and propeller, buzzing with a slight wobble
    auto e = osc("sawtooth", 150, 165); auto lp = filt("lowpass", 1800, 1.5); e->connect(lp);
    env(lp, 0.04, 0.2); lfo(5, 3, e->frequency);
    auto p = osc("square", 300, 330); auto pl = filt("bandpass", 900, 2); p->connect(pl); env(pl, 0.012, 0.2);
  }
}

/* ---------- aircraft passing over: the transport for the paratroopers and the attack drone swarm ---------- */
void flight(const std::string& kind, double dur, double peak, double p0, double p1, int n) {
  if (!ok || muted) return;
  std::lock_guard<std::recursive_mutex> lk(lock());
  double t = currentTime() + 0.01; bool swarm = kind == "swarm";
  double tc = t + dur * peak, tail = swarm ? 0.12 : 1.4, T = dur + tail;
  auto out = make<Gain>();
  out->gain.setValueAtTime(0.0001, t);
  if (swarm) {  // growing louder all the way in, cut off at the impact
    out->gain.exponentialRampToValueAtTime(0.35, t + 0.25); out->gain.exponentialRampToValueAtTime(1, t + dur);
    out->gain.exponentialRampToValueAtTime(0.0001, t + dur + tail);
  } else {  // far away, overhead, far away again
    out->gain.exponentialRampToValueAtTime(0.25, t + std::min(0.4, dur * 0.2)); out->gain.exponentialRampToValueAtTime(1, tc);
    out->gain.exponentialRampToValueAtTime(0.3, t + dur); out->gain.exponentialRampToValueAtTime(0.0001, t + T);
  }
  NodeP dest = out;
  { auto p = make<Panner>(); p->pan.setValueAtTime(std::max(-0.9, std::min(0.9, p0)), t); p->pan.linearRampToValueAtTime(std::max(-0.9, std::min(0.9, p1)), t + dur); out->connect(p); p->connect(sfxBus); }
  { auto send = make<Gain>(); send->gain.value = swarm ? 0.25 : 0.45; out->connect(send); send->connect(verbIn); }
  auto src = [&](std::shared_ptr<Source> node, double stop) { node->start(t); node->stop(t + stop + 0.05); };
  auto filt = [&](const char* type, double f, double q = 0.7) { auto b = make<Biquad>(); b->type = type; b->frequency.value = f; b->Q.value = q; return b; };
  auto hiss = [&](double stop) { auto s = make<Noise>(); s->loop = true; s->start(t); s->stop(t + stop + 0.05); return s; };
  auto gain = [&](double v) { auto g = make<Gain>(); g->gain.value = v; return g; };
  // the pitch is a little higher while it comes in and lower once it has passed (Doppler)
  auto doppler = [&](Param& param, double f) { param.setValueAtTime(f * 1.05, t); param.setValueAtTime(f * 1.05, tc - 0.25); param.linearRampToValueAtTime(f * 0.93, tc + 0.35); };
  if (kind == "turboprop") {
    // four turboprops with eight-blade propellers: a deep, beating drone and the roar of the props
    for (int e = 0; e < 2; e++) {
      auto o = make<Osc>(); src(o, T); o->type = "sawtooth"; doppler(o->frequency, 92 + e * 2.3);
      auto lp = filt("lowpass", 700, 1.2); auto g = gain(0.09); o->connect(lp); lp->connect(g); g->connect(dest);
    }
    auto h = make<Osc>(); src(h, T); h->type = "triangle"; doppler(h->frequency, 184); auto hg = gain(0.03); h->connect(hg); hg->connect(dest);
    auto n1 = hiss(T); auto b1 = filt("bandpass", 450, 0.6); auto g1 = gain(0.22); n1->connect(b1); b1->connect(g1); g1->connect(dest); doppler(b1->frequency, 450);
    auto n2 = hiss(T); auto l2 = filt("lowpass", 160, 0.7); auto g2 = gain(0.3); n2->connect(l2); l2->connect(g2); g2->connect(dest);
  } else if (kind == "jet") {
    // four turbofans: a broad roar with a low rumble, the roar's colour falling as it passes
    auto n1 = hiss(T); auto b1 = filt("bandpass", 900, 0.45); auto g1 = gain(0.3); n1->connect(b1); b1->connect(g1); g1->connect(dest); doppler(b1->frequency, 900);
    auto n2 = hiss(T); auto l2 = filt("lowpass", 220, 0.7); auto g2 = gain(0.35); n2->connect(l2); l2->connect(g2); g2->connect(dest);
    auto n3 = hiss(T); auto l3 = filt("lowpass", 2400, 0.5); auto g3 = gain(0.05); n3->connect(l3); l3->connect(g3); g3->connect(dest); doppler(l3->frequency, 2400);
  } else if (swarm) {
    // a swarm of drones with small two-stroke engines: buzzing, slightly out of tune with each other
    for (int k = 0; k < n; k++) {
      double f = 105 + WA::random() * 40;
      auto o = make<Osc>(); src(o, dur + tail); o->type = "sawtooth"; o->frequency.setValueAtTime(f, t); o->frequency.linearRampToValueAtTime(f * 1.04, t + dur);
      auto l = make<Osc>(); src(l, dur + tail); auto lg = gain(2 + WA::random() * 3); l->frequency.value = 5 + WA::random() * 4; l->connect(lg); lg->connect(o->frequency);
      auto lp = filt("lowpass", 1400, 1.5); auto g = gain(0.045); o->connect(lp); lp->connect(g); g->connect(dest);
    }
    auto nb = hiss(dur + tail); auto bp = filt("bandpass", 700, 1.2); auto gb = gain(0.07); nb->connect(bp); bp->connect(gb); gb->connect(dest);
  }
}

void sfx(const std::string& name) {
  if (!ok || muted) return;
  std::lock_guard<std::recursive_mutex> lk(lock());
  double now = currentTime();
  auto it = last.find(name);
  if (it != last.end() && it->second && now - it->second < 0.06) return;
  last[name] = now;
  double t = now + 0.01;
  auto S = [](std::initializer_list<std::pair<const char*, double>> kv) {
    Shot s;
    for (auto& [k, v] : kv) {
      std::string n = k;
      if (n == "crack") s.crack = v; else if (n == "crackDur") s.crackDur = v; else if (n == "body") s.body = v; else if (n == "bodyDur") s.bodyDur = v;
      else if (n == "bodyF") s.bodyF = v; else if (n == "bodyF1") s.bodyF1 = v; else if (n == "thump") s.thump = v; else if (n == "thumpF") s.thumpF = v;
      else if (n == "thumpF1") s.thumpF1 = v; else if (n == "thumpDur") s.thumpDur = v; else if (n == "verb") s.verb = v;
    }
    return s;
  };
  auto R = [] { return WA::random(); };
  if (name == "click") tone(t, 0.05, 900, 700, 0.08, "square");
  else if (name == "select") tone(t, 0.07, 600, 900, 0.07, "triangle");
  else if (name == "deny") tone(t, 0.12, 220, 160, 0.1, "square");
  else if (name == "engine") { noise(t, 0.6, 180, 90, 0.25, "lowpass", 2); tone(t, 0.6, 55, 48, 0.12, "sawtooth"); }
  else if (name == "steps") { for (int k = 0; k < 4; k++) noise(t + k * 0.11, 0.05, 1500, 600, 0.06, "bandpass"); }
  else if (name == "rotor") { chop(t, 0.7, 14, 0.18); noise(t, 0.7, 3000, 1500, 0.04, "highpass"); }
  else if (name == "uav") tone(t, 0.6, 180, 190, 0.05, "sawtooth");
  /* ---- weapons, one sound per kind of weapon system ---- */
  // 120/125 mm tank gun: a hard crack, a heavy blast and a long rolling echo
  else if (name == "tankgun") shot(t, S({{"crack", 0.5}, {"crackDur", 0.05}, {"body", 0.75}, {"bodyDur", 0.6}, {"bodyF", 2600}, {"bodyF1", 60}, {"thump", 0.55}, {"thumpF", 95}, {"thumpF1", 28}, {"thumpDur", 0.6}, {"verb", 0.9}}));
  // 25-35 mm autocannon (Puma, Bradley, BMP-3): a measured burst of heavy thuds
  else if (name == "autocannon") { for (int k = 0; k < 5; k++) shot(t + k * 0.13, S({{"crack", 0.22}, {"body", 0.32}, {"bodyDur", 0.16}, {"bodyF", 2400}, {"bodyF1", 200}, {"thump", 0.22}, {"thumpF", 140}, {"thumpF1", 60}, {"thumpDur", 0.14}, {"verb", 0.5}})); }
  // heavy machine gun (recon vehicles, APCs): a fast, dry rattle
  else if (name == "mg") { for (int k = 0; k < 10; k++) shot(t + k * 0.075 + (k % 3) * 0.005, S({{"crack", 0.26}, {"body", 0.26}, {"bodyDur", 0.07}, {"bodyF", 3000}, {"bodyF1", 500}, {"verb", 0.4}})); }
  // infantry: rifles and a light machine gun, irregular overlapping bursts
  else if (name == "rifle") { for (int k = 0; k < 14; k++) { double dt = k * 0.07 + R() * 0.05 + (k > 6 ? 0.18 : 0); double cr = 0.28 + R() * 0.1; shot(t + dt, S({{"crack", cr}, {"crackDur", 0.025}, {"body", 0.16}, {"bodyDur", 0.05}, {"bodyF", 3500}, {"bodyF1", 700}, {"verb", 0.45}})); } }
  // revolver / Gatling air-defence gun (Skyranger, Pantsir, M-SHORAD): a buzzing, very fast stream
  else if (name == "revolver") { for (int k = 0; k < 18; k++) shot(t + k * 0.035, S({{"crack", 0.24}, {"body", 0.26}, {"bodyDur", 0.05}, {"bodyF", 2600}, {"bodyF1", 400}, {"thump", 0.06}, {"thumpF", 160}, {"thumpF1", 90}, {"thumpDur", 0.05}, {"verb", 0.35}})); }
  // helicopter chain gun (30 mm): short, slower bursts
  else if (name == "chaingun") { for (int k = 0; k < 8; k++) shot(t + k * 0.1, S({{"crack", 0.22}, {"body", 0.3}, {"bodyDur", 0.09}, {"bodyF", 2400}, {"bodyF1", 300}, {"thump", 0.1}, {"thumpF", 130}, {"thumpF1", 70}, {"thumpDur", 0.08}, {"verb", 0.5}})); }
  // ground anti-tank missile (Javelin, Spike, Kornet): soft launch pop, then the flight motor hisses away
  else if (name == "atgm") { auto o = wet(0.5); noise(t, 0.06, 1800, 300, 0.45, "lowpass", 0.7, o); rocket(t + 0.18, 1.1, 0.14, 1800, 700, o); }
  // helicopter missile (Hellfire, Spike ER2, HOT, Vikhr): a loud ignition and a long roar
  else if (name == "heliatgm") { auto o = wet(0.7); rocket(t, 1.3, 0.24, 2200, 500, o); tone(t, 0.25, 160, 60, 0.12, "sine", o); }
  // 70 mm rocket pods: a ripple of rockets
  else if (name == "rockets") { auto o = wet(0.7); for (int k = 0; k < 7; k++) rocket(t + k * 0.09, 0.5, 0.09, 2600, 900, o); }
  // shoulder-fired air-defence missile (Stinger, Verba, FN-16): eject pop, short pause, then the motor
  else if (name == "manpads") { auto o = wet(0.5); noise(t, 0.05, 2500, 500, 0.45, "lowpass", 0.7, o); rocket(t + 0.28, 1.0, 0.15, 2500, 1200, o); }
  // vehicle air-defence missile (IRIS-T, Tor, NASAMS, HQ-17): a violent launch blast and a fast climbing roar
  else if (name == "sam") { auto o = wet(0.85); noise(t, 0.35, 2000, 80, 0.55, "lowpass", 0.7, o); tone(t, 0.4, 80, 30, 0.35, "sine", o); rocket(t + 0.05, 1.6, 0.26, 900, 3200, o); }
  // 155/152 mm howitzer: a deep blast with a big, long echo
  else if (name == "howitzer") shot(t, S({{"crack", 0.35}, {"crackDur", 0.06}, {"body", 0.7}, {"bodyDur", 0.9}, {"bodyF", 1600}, {"bodyF1", 40}, {"thump", 0.55}, {"thumpF", 75}, {"thumpF1", 22}, {"thumpDur", 0.9}, {"verb", 1.0}}));
  // rocket artillery (MARS, Tornado-S, HIMARS, PHL-16): a ripple of heavy rocket launches
  else if (name == "mlrs") { auto o = wet(0.9); for (int k = 0; k < 6; k++) { double dt = k * 0.22; noise(t + dt, 0.3, 1500, 60, 0.4, "lowpass", 0.7, o); rocket(t + dt + 0.02, 1.0, 0.18, 1200, 2600, o); } }
  // the shell arriving far away (indirect fire)
  else if (name == "impact") shot(t, S({{"body", 0.5}, {"bodyDur", 0.7}, {"bodyF", 900}, {"bodyF1", 40}, {"thump", 0.4}, {"thumpF", 70}, {"thumpF1", 25}, {"thumpDur", 0.6}, {"verb", 0.9}}));
  // old names, still used by a few events
  else if (name == "cannon") { last[name] = 0; sfx("tankgun"); }
  else if (name == "flak") { last[name] = 0; sfx("revolver"); }
  else if (name == "missile") { last[name] = 0; sfx("heliatgm"); }
  else if (name == "artillery") { last[name] = 0; sfx("howitzer"); }
  else if (name == "explode") { auto o = wet(0.8); noise(t, 1.1, 1100, 35, 0.6, "lowpass", 0.7, o); tone(t, 0.8, 60, 22, 0.45, "sine", o); noise(t + 0.08, 0.6, 3000, 800, 0.08, "bandpass", 0.8, o); }
  else if (name == "mine") { auto o = wet(0.8); noise(t, 0.9, 1400, 40, 0.65, "lowpass", 0.7, o); tone(t, 0.6, 55, 25, 0.4, "sine", o); }
  else if (name == "drone") tone(t, 0.9, 260, 300, 0.05, "sawtooth");
  else if (name == "plane") { noise(t, 2.2, 300, 120, 0.2, "lowpass", 1); tone(t, 2.2, 110, 95, 0.05, "sawtooth"); }
  else if (name == "chute") noise(t, 0.4, 800, 300, 0.12, "bandpass");
  else if (name == "supply") { tone(t, 0.08, 520, 520, 0.08, "triangle"); tone(t + 0.1, 0.12, 780, 780, 0.08, "triangle"); }
  else if (name == "dig") { for (int k = 0; k < 3; k++) noise(t + k * 0.15, 0.08, 600, 200, 0.12, "bandpass"); }
  else if (name == "flag") { tone(t, 0.12, 523, 523, 0.09, "triangle"); tone(t + 0.12, 0.12, 659, 659, 0.09, "triangle"); tone(t + 0.24, 0.25, 784, 784, 0.09, "triangle"); }
  else if (name == "turn") { tone(t, 0.15, 330, 330, 0.07, "triangle"); tone(t + 0.15, 0.2, 440, 440, 0.07, "triangle"); }
  else if (name == "win") { double f[4] = {523, 659, 784, 1046}; for (int k = 0; k < 4; k++) tone(t + k * 0.18, 0.35, f[k], f[k], 0.1, "triangle"); }
  else if (name == "lose") { double f[4] = {392, 349, 311, 262}; for (int k = 0; k < 4; k++) tone(t + k * 0.22, 0.4, f[k], f[k], 0.1, "triangle"); }
}

/* ---------- a low, tense loop: muffled drums and a slow minor pad ---------- */
static long step = 0;
static double nextT = 0.2;
static double mtof(double m) { return 440 * std::pow(2, (m - 69) / 12); }
static void sched(double now) {
  static const int chords[4][4] = {{45, 52, 57, 60}, {41, 48, 53, 57}, {43, 50, 55, 59}, {40, 47, 52, 56}};
  const double beat = 60.0 / 84 / 2;
  // the browser schedules every 100 ms what falls into the next 0.4 s; here at every block
  while (nextT < now + 0.4) {
    int bar = (int)((step / 16) % 4), s = (int)(step % 16);
    double next = nextT;
    if (s == 0) for (int m : chords[bar]) {
      auto o = make<Osc>(); auto g = make<Gain>(); auto f = make<Biquad>();
      o->type = "sawtooth"; o->frequency.value = mtof(m); f->type = "lowpass"; f->frequency.value = 700;
      g->gain.setValueAtTime(0.0001, next); g->gain.exponentialRampToValueAtTime(0.03, next + 1.2); g->gain.exponentialRampToValueAtTime(0.0001, next + beat * 16);
      o->connect(f); f->connect(g); g->connect(musBus); o->start(next); o->stop(next + beat * 16 + 0.1);
    }
    if (s == 0 || s == 6 || s == 10) tone(next, 0.3, 90, 45, 0.25, "sine", musBus);
    if (s == 4 || s == 12) noise(next, 0.18, 1800, 600, 0.08, "bandpass", 1, musBus);
    if (s % 2 == 1) noise(next, 0.04, 8000, 6000, 0.015, "highpass", 1, musBus);
    if (s == 0 && bar % 2 == 1) tone(next, beat * 6, mtof(chords[bar][3] + 12), mtof(chords[bar][3] + 12), 0.02, "triangle", musBus);
    nextT += beat; step++;
  }
}

bool init() {
  {
  // the graph is built under the lock; the device is started after it is released: PulseAudio (also PipeWire) and
  // WASAPI fill the first buffers from miniaudio's audio thread while ma_device_start() waits for it, and that thread
  // must be able to take the lock in render()
  std::lock_guard<std::recursive_mutex> lk(lock());
  sfxVol = Store::getNum("sfxVol", 0.7); musicVol = Store::getNum("musicVol", 0.35); muted = Store::getBool("muted", false);
  sampleRate = 48000;
  // everything a little louder (+4.4 dB), with a limiter in front of the speakers so that explosions do not clip
  master = make<Gain>(); master->persistent = true; master->gain.value = muted ? 0 : BOOST;
  auto lim = make<Compressor>(); lim->persistent = true; lim->threshold = -6; lim->knee = 4; lim->ratio = 12; lim->attack = 0.003; lim->release = 0.25;
  master->connect(lim);
  sfxBus = make<Gain>(); sfxBus->persistent = true; sfxBus->gain.value = sfxVol; sfxBus->connect(master);
  musBus = make<Gain>(); musBus->persistent = true; musBus->gain.value = SDL_getenv("AG_NOMUSIC") ? 0 : musicVol * MUSIC_BOOST; musBus->connect(master);
  noiseBuffer();
  // outdoor echo: a convolution reverb with a long, dark, slightly uneven tail (valleys and tree lines)
  std::vector<float> ir[2];
  size_t len = (size_t)std::floor(sampleRate * 2.6);
  for (int ch = 0; ch < 2; ch++) {
    ir[ch].resize(len);
    for (size_t i = 0; i < len; i++) {
      double tt = i / sampleRate;
      double slap = std::exp(-std::pow((tt - 0.32 - ch * 0.05) / 0.03, 2)) * 0.6 + std::exp(-std::pow((tt - 0.71 + ch * 0.04) / 0.05, 2)) * 0.35;
      ir[ch][i] = (float)((WA::random() * 2 - 1) * (std::exp(-tt * 2.2) * 0.5 + slap));
    }
  }
  auto verb = make<Convolver>(); verb->persistent = true; verb->setBuffer(ir[0], ir[1]);
  auto dark = make<Biquad>(); dark->persistent = true; dark->type = "lowpass"; dark->frequency.value = 1400;
  verbIn = make<Gain>(); verbIn->persistent = true; verbIn->gain.value = 1.6;
  verbIn->connect(verb); verb->connect(dark); dark->connect(sfxBus);
  setDestination(lim);
  nextT = currentTime() + 0.2; step = 0;
  setHook(sched);
  ok = true;
  }
  if (const char* w = SDL_getenv("AG_AUDIO_WAV")) { wavPath = w; return true; }
  ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
  cfg.playback.format = ma_format_f32;
  cfg.playback.channels = 2;
  cfg.sampleRate = 48000;
  cfg.dataCallback = callback;
  if (ma_device_init(nullptr, &cfg, &dev) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  if (ma_device_start(&dev) != MA_SUCCESS) { ma_device_uninit(&dev); return false; }
  device = true;
  return true;
}
void toggleMute() {
  std::lock_guard<std::recursive_mutex> lk(lock());
  muted = !muted; Store::setBool("muted", muted);
  if (master) master->gain.value = muted ? 0 : BOOST;
}
void pump(double dt) {
  if (wavPath.empty() || !ok) return;
  wavAcc += dt * sampleRate;
  int n = (int)wavAcc;
  wavAcc -= n;
  size_t at = wavBuf.size();
  wavBuf.resize(at + 2 * (size_t)n);
  render(wavBuf.data() + at, n);
}
void shutdown() {
  if (device) { ma_device_uninit(&dev); device = false; }
  if (!wavPath.empty() && !wavBuf.empty()) {
    FILE* f = std::fopen(wavPath.c_str(), "wb");
    if (f) {
      uint32_t dataBytes = (uint32_t)(wavBuf.size() * 2), rate = 48000, byteRate = rate * 4;
      auto w32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
      auto w16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
      std::fwrite("RIFF", 1, 4, f); w32(36 + dataBytes); std::fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(rate); w32(byteRate); w16(4); w16(16);
      std::fwrite("data", 1, 4, f); w32(dataBytes);
      for (float v : wavBuf) { int s = (int)std::lround(std::max(-1.f, std::min(1.f, v)) * 32767); w16((uint16_t)(int16_t)s); }
      std::fclose(f);
    }
  }
  ok = false;
}
}  // namespace A
