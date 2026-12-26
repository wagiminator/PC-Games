// SUNSET HIGHWAY (native): sound with miniaudio. The routing follows the browser version:
//   engine, tyres, effects and voices -> sfx bus (effect volume) -> master -> compressor -> output
//   radio stations and jingles -> track bus (music volume) -> output, past the compressor (audio elements in the browser)
// The stations are streamed from their MP3 files and loop with a cross-fade, as in the browser. The engine and tyre squeal are
// sampled loops whose speed follows the revs; off-road rumble and wind are filtered noise, as in the original. Effects that only
// exist as synthesizer code in the original were rendered once with that code (tools/export_assets.py).
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "miniaudio.h"
#include "audio.h"
#include "core.h"
#include "store.h"
#include "audiofiles.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <vector>
#include <atomic>

namespace Audio {
float musicVol = 0.7f, sfxVol = 0.8f;
bool voiceOn = true, muted = false;
std::string songName;
const std::vector<std::pair<std::string, std::string>> STATIONS = {{"coast", "Coastline Cruise"}, {"avenue", "Palm Avenue"}, {"breeze", "Breeze Rider"}};

static bool ok = false;
static std::string dir, wavPath;
static std::vector<float> wavBuf;
static double wavAcc = 0;
static ma_engine engine;
static ma_resource_manager resMgr;
static ma_sound_group master, sfxBus, trackBus;

/* ---------- compressor: the static curve of the browser's DynamicsCompressor with the game's settings
   (threshold -12 dB, ratio 4, attack 4 ms, release 200 ms), measured in Chrome: level in dB -> gain in dB ---------- */
static const float CURVE[][2] = {{-60, 0.42f}, {-12, 0.42f}, {-9, 0.38f}, {-6, 0.26f}, {-3, 0.05f}, {0, -0.28f}, {3, -0.75f}, {6, -1.42f}, {9, -2.34f},
                                 {12, -3.57f}, {15, -5.19f}, {18, -7.23f}, {21, -9.48f}, {24, -11.73f}};
static float curveGain(float db) {
  const int n = sizeof CURVE / sizeof CURVE[0];
  if (db <= CURVE[0][0]) return CURVE[0][1];
  for (int i = 1; i < n; i++) if (db <= CURVE[i][0]) { float t = (db - CURVE[i - 1][0]) / (CURVE[i][0] - CURVE[i - 1][0]); return CURVE[i - 1][1] + (CURVE[i][1] - CURVE[i - 1][1]) * t; }
  return CURVE[n - 1][1] - (db - CURVE[n - 1][0]) * 0.75f;
}
struct Comp { ma_node_base base; float env = 0, atk = 0, rel = 0; };
static Comp comp;
static void compProcess(ma_node* node, const float** in, ma_uint32* inCount, float** out, ma_uint32* outCount) {
  Comp* c = (Comp*)node;
  const float* src = in[0];
  float* dst = out[0];
  for (ma_uint32 i = 0; i < *outCount; i++) {
    float l = src[i * 2], r = src[i * 2 + 1], pk = std::max(std::fabs(l), std::fabs(r));
    c->env = pk > c->env ? c->env + (pk - c->env) * c->atk : c->env + (pk - c->env) * c->rel;
    float db = c->env > 1e-6f ? 20 * std::log10(c->env) : -120;
    float g = std::pow(10.f, curveGain(db) / 20);
    dst[i * 2] = l * g; dst[i * 2 + 1] = r * g;
  }
  (void)inCount;
}
static ma_node_vtable compVtable = {compProcess, nullptr, 1, 1, 0};

/* ---------- effects ---------- */
struct SMapE { const char* sample; float rate, gain; };
// effect: sample, playback rate, gain (as in the browser version)
static const std::map<std::string, SMapE> SMAP = {
  {"crash", {"crash", 1, 0.75f}}, {"bump", {"bump", 1, 0.6f}}, {"slap", {"slap", 1, 0.55f}}, {"cheer", {"cheer", 1, 0.5f}}, {"gull", {"gull", 1, 0.35f}},
  {"moo", {"moo", 1, 0.5f}}, {"shift", {"shift", 1, 0.45f}}, {"horn", {"horn", 1, 0.45f}}, {"tune", {"tune", 1, 0.35f}}, {"land", {"land", 1, 0.6f}},
  {"boing", {"boing", 1, 0.45f}}, {"checkpoint", {"checkpoint", 1, 0.55f}}, {"extend", {"extend", 1, 0.5f}}, {"goal", {"checkpoint", 0.9f, 0.6f}},
  // rendered from the synthesizer at effect volume 1
  {"beep", {"synth_beep", 1, 1}}, {"beepHi", {"synth_beepHi", 1, 1}}, {"tick", {"synth_tick", 1, 1}}, {"whee", {"synth_whee", 1, 1}},
  {"menuMove", {"synth_menuMove", 1, 1}}, {"menuOk", {"synth_menuOk", 1, 1}}, {"menuBack", {"synth_menuBack", 1, 1}},
  {"secret", {"synth_secret", 1, 1}}, {"secretOff", {"synth_secretOff", 1, 1}},
};
static const std::map<std::string, float> GAP = {{"bump", 0.25f}, {"tick", 0.05f}, {"gull", 0.8f}, {"moo", 1.5f}, {"whee", 1.2f}, {"ouch", 0.5f}};
static std::map<std::string, double> lastSfx;

// one decoded copy of every sample, played through copies
static std::map<std::string, std::unique_ptr<ma_sound>> proto;
struct Voice { ma_sound s; bool live = false; };
static std::vector<std::unique_ptr<Voice>> voices;
static Voice* voiceSrc = nullptr;
static double now() { return SDL_GetTicks() / 1000.0; }

static Voice* playBuf(const std::string& key, float rate, float gain) {
  auto it = proto.find(key);
  if (!ok || it == proto.end()) return nullptr;
  Voice* v = nullptr;
  for (auto& p : voices) if (!p->live || !ma_sound_is_playing(&p->s)) { if (p->live) { ma_sound_uninit(&p->s); p->live = false; } v = p.get(); break; }
  if (!v) { if (voices.size() >= 64) return nullptr; voices.push_back(std::make_unique<Voice>()); v = voices.back().get(); }
  if (ma_sound_init_copy(&engine, it->second.get(), MA_SOUND_FLAG_NO_SPATIALIZATION, &sfxBus, &v->s) != MA_SUCCESS) return nullptr;
  v->live = true;
  ma_sound_set_pitch(&v->s, rate * (1 + (U::random() - 0.5f) * 0.04f));
  ma_sound_set_volume(&v->s, gain);
  ma_sound_start(&v->s);
  return v;
}

void sfx(const std::string& name) {
  if (!ok || muted) return;
  double t = now(), last = lastSfx.count(name) ? lastSfx[name] : -1;
  auto g = GAP.find(name);
  if (t - last < (g != GAP.end() ? g->second : 0.025f)) return;
  lastSfx[name] = t;
  auto m = SMAP.find(name);
  if (m != SMAP.end()) playBuf(m->second.sample, m->second.rate, m->second.gain);
}

/* ---------- voices: what the two in the car and the announcer say ---------- */
static const float VOICE = 1.6f;  // voices stand out above the engine and the effects
static const std::map<std::string, std::string> VKEY = {
  {"HEY!", "d_hey"}, {"ROAD HOG!", "d_hog"}, {"BEEP BEEP!", "d_beep"},
  {"OUCH!", "p_ouch"}, {"MY HAIR!", "p_hair"}, {"NICE ONE...", "p_nice"}, {"WHO PUT THAT THERE?", "p_who"}, {"EYES ON THE ROAD!", "p_eyes"},
  {"THIS IS NOT A ROAD!", "p_notroad"}, {"MY SHOES!", "p_shoes"}, {"WOO-HOO!", "p_woohoo"}, {"WE MADE IT!", "p_made"}, {"WE DID IT!!", "p_did"},
  {"LET'S GO!", "p_go"}, {"OH NO...", "p_ohno"}, {"WHEEEE!", "p_whee"}, {"FASTER!", "p_faster"}, {"I LOVE THIS SONG!", "p_song"},
  {"TOO FAST!", "p_toofast"}, {"LOOK, THE SEA!", "p_sea"}, {"HOLD ON!", "p_hold"}, {"WHOA!", "p_whoa"}, {"AAAAH!", "p_aah"},
  {"checkpoint", "a_cp"}, {"extended", "a_ext"}, {"congrats", "a_congrats"}, {"gameover", "a_over"}, {"ready", "a_ready"},
};
bool line(const std::string& text) {
  auto k = VKEY.find(text);
  if (k == VKEY.end() || !ok || !voiceOn || muted || !proto.count(k->second)) return false;
  if (voiceSrc && voiceSrc->live) ma_sound_stop(&voiceSrc->s);
  voiceSrc = playBuf(k->second, 1, VOICE);
  return true;
}

/* ---------- engine: sampled engine and tyre loops, filtered noise for the off-road rumble and the wind ---------- */
// RBJ biquad, as the browser's BiquadFilterNode
struct Biquad {
  float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void lowpass(float f, float qdb, float sr) {
    float w = 2 * U::PI * f / sr, q = std::pow(10.f, qdb / 20), al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
    b0 = (1 - c) / 2 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  void bandpass(float f, float q, float sr) {
    float w = 2 * U::PI * f / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al;
    b0 = al / a0; b1 = 0; b2 = -al / a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
  }
  float operator()(float x) { float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y; }
};
struct NoiseNode {
  ma_node_base base;
  Biquad rumble, wind;
  std::atomic<float> rumbleT{0}, windT{0};
  float rumbleG = 0, windG = 0, kr = 0, kw = 0;
  uint32_t seed = 22222;
};
static NoiseNode noise;
static void noiseProcess(ma_node* node, const float**, ma_uint32*, float** out, ma_uint32* outCount) {
  NoiseNode* n = (NoiseNode*)node;
  float rt = n->rumbleT.load(), wt = n->windT.load();
  float* dst = out[0];
  for (ma_uint32 i = 0; i < *outCount; i++) {
    n->seed ^= n->seed << 13; n->seed ^= n->seed >> 17; n->seed ^= n->seed << 5;
    float w = (float)(n->seed / 2147483648.0) - 1;
    n->rumbleG += (rt - n->rumbleG) * n->kr;
    n->windG += (wt - n->windG) * n->kw;
    float v = n->rumble(w) * n->rumbleG + n->wind(w) * n->windG;
    dst[i * 2] = dst[i * 2 + 1] = v;
  }
}
static ma_node_vtable noiseVtable = {noiseProcess, nullptr, 0, 1, MA_NODE_FLAG_CONTINUOUS_PROCESSING};

struct Loop { ma_sound s; bool live = false; float rate = 0.55f, gain = 0, rateT = 0.55f, gainT = 0; };
static Loop engLoop, sqLoop;
static bool engOn = false;
static float stopIn = -1;
void engineOn(bool on) {
  if (!ok) return;
  if (on && !engOn) {
    engOn = true; stopIn = -1;
    for (auto [lp, key] : {std::make_pair(&engLoop, "engine"), std::make_pair(&sqLoop, "squeal")}) {
      auto it = proto.find(key);
      if (it == proto.end()) continue;
      if (lp->live) ma_sound_uninit(&lp->s);
      lp->live = ma_sound_init_copy(&engine, it->second.get(), MA_SOUND_FLAG_NO_SPATIALIZATION, &sfxBus, &lp->s) == MA_SUCCESS;
      if (!lp->live) continue;
      lp->gain = lp->gainT = 0; lp->rate = lp->rateT = 0.55f;
      ma_sound_set_looping(&lp->s, MA_TRUE);
      ma_sound_set_volume(&lp->s, 0);
      ma_sound_start(&lp->s);
    }
  } else if (!on && engOn) {
    engOn = false;
    engLoop.gainT = sqLoop.gainT = 0;
    noise.rumbleT = 0; noise.windT = 0;
    stopIn = 0.4f;
  }
}
// rpm 0..1, throttle 0..1, squeal 0..1, rumble 0..1, wind 0..1
void engineSet(float rpm, float throttle, float squeal, float rumble, float wind) {
  if (!ok || !engOn) return;
  engLoop.rateT = 0.55f + rpm * 1.05f;
  engLoop.gainT = 0.22f + throttle * 0.2f + rpm * 0.1f;
  sqLoop.gainT = squeal * 0.45f;
  noise.rumbleT = rumble * 0.35f;
  noise.windT = wind * 0.05f;
}
static void engineTick(float dt) {
  // setTargetAtTime with the time constants of the browser version
  auto approach = [dt](float& v, float target, float tc) { v += (target - v) * (1 - std::exp(-dt / tc)); };
  if (engLoop.live) {
    approach(engLoop.rate, engLoop.rateT, 0.04f); approach(engLoop.gain, engLoop.gainT, 0.05f);
    ma_sound_set_pitch(&engLoop.s, engLoop.rate); ma_sound_set_volume(&engLoop.s, engLoop.gain);
  }
  if (sqLoop.live) { approach(sqLoop.gain, sqLoop.gainT, 0.04f); ma_sound_set_volume(&sqLoop.s, sqLoop.gain); }
  if (stopIn > 0 && (stopIn -= dt) <= 0) {
    for (Loop* lp : {&engLoop, &sqLoop}) if (lp->live) { ma_sound_uninit(&lp->s); lp->live = false; }
  }
}

/* ---------- sampled soundtrack: two copies per track that cross-fade at the loop point ---------- */
static const float XF = 1.6f;
struct Track { ma_sound s; float v = 0; bool live = false; ~Track() { if (live) ma_sound_uninit(&s); } };
struct Song { std::string name; std::unique_ptr<Track> els[2]; int act = 0; bool once = false, xf = false; float len = 0; };
static std::unique_ptr<Song> cur;
static std::vector<std::unique_ptr<Track>> old;

static float trackGain() { return muted ? 0 : musicVol * 0.9f; }
static std::unique_ptr<Track> openTrack(const std::string& name) {
  auto t = std::make_unique<Track>();
  std::string path = dir + "/music/" + name + ".mp3";
  if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, &trackBus, nullptr, &t->s) != MA_SUCCESS) return nullptr;
  t->live = true;
  ma_sound_set_volume(&t->s, 0);
  return t;
}
static void setV(Track* t, float v) { t->v = v; ma_sound_set_volume(&t->s, U::clamp(v, 0, 1)); }
static void musStop() {
  if (!cur) return;
  for (auto& e : cur->els) if (e && e->live && ma_sound_is_playing(&e->s)) old.push_back(std::move(e));
  cur.reset();
}
static void musPlay(const std::string& name, bool once) {
  musStop();
  auto s = std::make_unique<Song>();
  s->name = name; s->once = once;
  s->els[0] = openTrack(name);
  if (!s->els[0]) return;
  if (!once) s->els[1] = openTrack(name);
  ma_sound_get_length_in_seconds(&s->els[0]->s, &s->len);
  setV(s->els[0].get(), 1);
  ma_sound_start(&s->els[0]->s);
  cur = std::move(s);
}

void tick(float dt) {
  if (!ok) return;
  engineTick(dt);
  for (auto& e : old) { setV(e.get(), std::max(0.f, e->v - dt / 0.5f)); if (e->v <= 0) ma_sound_stop(&e->s); }
  for (size_t i = 0; i < old.size();) {
    if (!ma_sound_is_playing(&old[i]->s)) old.erase(old.begin() + i); else i++;
  }
  Song* c = cur.get();
  if (!c || c->once || !c->els[1]) return;
  Track* a = c->els[c->act].get();
  Track* b = c->els[1 - c->act].get();
  if (c->len <= 0) return;
  float pos = 0;
  ma_sound_get_cursor_in_seconds(&a->s, &pos);
  if (!c->xf && pos > c->len - XF) {
    c->xf = true;
    ma_sound_seek_to_pcm_frame(&b->s, 0);
    setV(b, 0);
    ma_sound_start(&b->s);
  }
  if (c->xf) {
    setV(b, std::min(1.f, b->v + dt / XF));
    setV(a, std::max(0.f, 1 - b->v));
    if (b->v >= 1 || ma_sound_at_end(&a->s)) { ma_sound_stop(&a->s); c->act = 1 - c->act; c->xf = false; }
  }
}

void playSong(const std::string& name) {
  if (songName == name) return;
  songName = name;
  if (!ok) return;
  musPlay(name, false);
}
void stopMusic() { songName.clear(); musStop(); }
void jingle(const std::string& name) {
  stopMusic();
  if (ok) musPlay("j_" + name, true);
}

/* ---------- volume ---------- */
static void applyVolumes() {
  if (!ok) return;
  ma_sound_group_set_volume(&sfxBus, sfxVol);
  ma_sound_group_set_volume(&master, muted ? 0 : 1);
  ma_sound_group_set_volume(&trackBus, trackGain());
}
void setMusicVol(float v) { musicVol = v; Store::set("musicVol", v); applyVolumes(); }
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", v); applyVolumes(); }
void setVoice(bool on) { voiceOn = on; Store::setBool("voice", on); if (!on && voiceSrc && voiceSrc->live) ma_sound_stop(&voiceSrc->s); }
bool toggleMute() { muted = !muted; applyVolumes(); return muted; }

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicVol = U::clamp((float)Store::getNum("musicVol", 0.7), 0, 1);
  sfxVol = U::clamp((float)Store::getNum("sfxVol", 0.8), 0, 1);
  voiceOn = Store::getBool("voice", true);
  // effects and voices stay decoded in their own format (16 bit, mostly mono): a quarter of the memory or less
  ma_resource_manager_config rc = ma_resource_manager_config_init();
  rc.pVFS = audioFiles();
  rc.decodedFormat = ma_format_s16;
  rc.decodedChannels = 0;
  rc.decodedSampleRate = 0;
  rc.jobThreadCount = 1;
  if (ma_resource_manager_init(&rc, &resMgr) != MA_SUCCESS) { std::fprintf(stderr, "no audio resource manager\n"); return false; }
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = 48000;
  ec.pResourceManager = &resMgr;
  // test hook: SH_AUDIO_WAV=file.wav renders the sound of a test run into a file instead of playing it
  if (const char* w = SDL_getenv("SH_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ma_uint32 ch = 2;
  ma_node_config nc = ma_node_config_init();
  nc.vtable = &compVtable;
  nc.pInputChannels = &ch;
  nc.pOutputChannels = &ch;
  ma_node_init(ma_engine_get_node_graph(&engine), &nc, nullptr, &comp);
  ma_node_attach_output_bus(&comp, 0, ma_engine_get_endpoint(&engine), 0);
  float sr = (float)ma_engine_get_sample_rate(&engine);
  comp.atk = 1 - std::exp(-1.f / (0.004f * sr));
  comp.rel = 1 - std::exp(-1.f / (0.2f * sr));
  ma_sound_group_init(&engine, 0, nullptr, &master);
  ma_node_attach_output_bus(&master, 0, &comp, 0);
  ma_sound_group_init(&engine, 0, &master, &sfxBus);
  ma_sound_group_init(&engine, 0, nullptr, &trackBus);
  ma_node_config nn = ma_node_config_init();
  nn.vtable = &noiseVtable;
  nn.pInputChannels = nullptr;
  nn.pOutputChannels = &ch;
  ma_node_init(ma_engine_get_node_graph(&engine), &nn, nullptr, &noise);
  ma_node_attach_output_bus(&noise, 0, &sfxBus, 0);
  noise.rumble.lowpass(300, 1, sr);
  noise.wind.bandpass(800, 0.5f, sr);
  noise.kr = 1 - std::exp(-1.f / (0.04f * sr));
  noise.kw = 1 - std::exp(-1.f / (0.1f * sr));
  ok = true;
  applyVolumes();
  // decode every effect and voice once
  std::vector<std::string> names;
  for (auto& [k, v] : SMAP) names.push_back(v.sample);
  for (auto& [k, v] : VKEY) names.push_back(v);
  names.push_back("engine"); names.push_back("squeal");
  for (auto& n : names) {
    if (proto.count(n)) continue;
    auto s = std::make_unique<ma_sound>();
    std::string path = dir + "/sfx/" + n + (n.rfind("synth_", 0) == 0 ? ".wav" : ".mp3");
    if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION, &sfxBus, nullptr, s.get()) == MA_SUCCESS) proto[n] = std::move(s);
    else std::fprintf(stderr, "missing sound %s\n", path.c_str());
  }
  if (!songName.empty()) { std::string s = songName; songName.clear(); playSong(s); }
  return true;
}

// test hook: mix dt seconds of sound into the capture buffer
void pump(float dt) {
  if (!ok || wavPath.empty()) return;
  wavAcc += dt * 48000;
  ma_uint64 n = (ma_uint64)wavAcc;
  wavAcc -= n;
  size_t at = wavBuf.size();
  wavBuf.resize(at + n * 2);
  ma_engine_read_pcm_frames(&engine, wavBuf.data() + at, n, nullptr);
}
static void writeWav() {
  FILE* f = std::fopen(wavPath.c_str(), "wb");
  if (!f) return;
  uint32_t frames = (uint32_t)(wavBuf.size() / 2), bytes = frames * 4;
  auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(48000); u32(48000 * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f); u32(bytes);
  for (float v : wavBuf) { int16_t x = (int16_t)std::lround(U::clamp(v, -1, 1) * 32767); std::fwrite(&x, 2, 1, f); }
  std::fclose(f);
}

void shutdown() {
  if (!ok) return;
  if (!wavPath.empty()) writeWav();
  cur.reset();
  old.clear();
  for (Loop* lp : {&engLoop, &sqLoop}) if (lp->live) ma_sound_uninit(&lp->s);
  ma_node_uninit(&noise, nullptr);
  for (auto& v : voices) if (v->live) ma_sound_uninit(&v->s);
  for (auto& [k, p] : proto) ma_sound_uninit(p.get());
  ma_engine_uninit(&engine);
  ma_resource_manager_uninit(&resMgr);
  ok = false;
}
}  // namespace Audio
