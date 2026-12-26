// Sound with miniaudio. The routing follows the browser version:
//   effects and voices -> sfx bus (effect volume) -> master -> compressor -> output
//   sampled soundtrack -> track bus (music volume) -> output, past the compressor
// The tracks are streamed from their MP3 files and loop with a cross-fade, as in the browser; effects that only exist
// as synthesizer code in the original were rendered once with that code (tools/export_assets.py).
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

namespace Audio {
int musicLvl = 8, sfxLvl = 8;
bool voiceOn = true, muted = false;
std::string songName;

static const float MUSIC_STEP = 1.f / 8, SFX_STEP = 0.5f / 8, MUSIC_K = 0.9f;
static float musicVol = 1, sfxVol = 0.5f;
static bool ok = false;
static std::string dir;
static ma_engine engine;
static ma_resource_manager resMgr;
static ma_sound_group master, sfxBus, trackBus;

/* ---------- compressor: the static curve of the browser's DynamicsCompressor with the game's settings
   (threshold -8 dB, ratio 3.5, attack 4 ms, release 200 ms), measured in Chrome: peak level in dB -> gain in dB ---------- */
static const float CURVE[][2] = {{-60, 0.16f}, {-8, 0.16f}, {-5, 0.13f}, {-2, 0.03f}, {0, -0.09f}, {3, -0.33f}, {6, -0.71f}, {9, -1.23f}, {12, -1.98f}, {18, -4.35f}, {24, -8.16f}};
static float curveGain(float db) {
  const int n = sizeof CURVE / sizeof CURVE[0];
  if (db <= CURVE[0][0]) return CURVE[0][1];
  for (int i = 1; i < n; i++) if (db <= CURVE[i][0]) { float t = (db - CURVE[i - 1][0]) / (CURVE[i][0] - CURVE[i - 1][0]); return CURVE[i - 1][1] + (CURVE[i][1] - CURVE[i - 1][1]) * t; }
  return CURVE[n - 1][1] - (db - CURVE[n - 1][0]) * 0.7f;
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
  {"pulse", {"pulse", 1, 0.3f}}, {"spread", {"pulse", 0.8f, 0.3f}}, {"wave", {"pulse", 0.62f, 0.33f}}, {"laser", {"laser", 1.1f, 0.3f}}, {"pod", {"pulse", 1.05f, 0.15f}},
  {"missile", {"missile", 1, 0.55f}}, {"torpedo", {"torpedo", 1, 0.55f}}, {"eshot", {"eshot", 1, 0.28f}}, {"eshot2", {"eshot2", 1, 0.35f}},
  {"boom", {"boom", 1.25f, 0.55f}}, {"boomBig", {"boomBig", 1, 0.67f}}, {"boomHuge", {"boomHuge", 1, 0.74f}},
  {"nova", {"nova", 1, 0.65f}}, {"alarm", {"alarm", 1, 0.7f}}, {"roar", {"roar", 1, 0.9f}}, {"beam", {"beam", 1, 0.6f}}, {"erupt", {"boomBig", 0.6f, 0.45f}},
  // rendered from the synthesizer at effect level 8 (volume 0.5), so they are played back at twice the gain
  {"hit", {"synth_hit", 1, 2}}, {"ping", {"synth_ping", 1, 2}}, {"dart", {"synth_dart", 1, 2}}, {"playerHit", {"synth_playerHit", 1, 2}},
  {"playerDie", {"synth_playerDie", 1, 2}}, {"shield", {"synth_shield", 1, 2}}, {"gem", {"synth_gem", 1, 2}}, {"pickup", {"synth_pickup", 1, 2}},
  {"power", {"synth_power", 1, 2}}, {"formation", {"synth_formation", 1, 2}}, {"menuMove", {"synth_menuMove", 1, 2}}, {"menuOk", {"synth_menuOk", 1, 2}},
  {"menuBack", {"synth_menuBack", 1, 2}}, {"buy", {"synth_buy", 1, 2}}, {"deny", {"synth_deny", 1, 2}}, {"bounce", {"synth_bounce", 1, 2}},
  {"charge", {"synth_charge", 1, 2}}, {"extra", {"synth_extra", 1, 2}}, {"secret", {"synth_secret", 1, 2}}, {"secretOff", {"synth_secretOff", 1, 2}},
};
static const std::map<std::string, float> GAP = {{"pulse", 0.05f}, {"spread", 0.06f}, {"pod", 0.08f}, {"hit", 0.04f}, {"ping", 0.06f}, {"eshot", 0.06f},
  {"eshot2", 0.08f}, {"boom", 0.05f}, {"gem", 0.04f}, {"bounce", 0.1f}};
// synthesized effects are played without the random detune of the samples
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

/* ---------- voices: recorded lines ---------- */
static const float VOICE = 1.8f;  // voices stand out above the effects
static double lastSay = -10;
static std::string voiceKey(std::string s) {
  for (auto& c : s) c = (char)std::tolower((unsigned char)c);
  auto st = [&](const char* p) { return s.rfind(p, 0) == 0; };
  if (st("warning")) return "v_warning";
  if (st("maximum")) return "v_maxpower";
  if (st("power")) return "v_power";
  if (st("stage clear")) return "v_clear";
  if (st("mission")) return "v_mission";
  if (st("satellite")) return "v_sat";
  if (st("nova")) return "v_nova";
  if (st("energy")) return "v_energy";
  if (st("bonus")) return "v_bonus";
  if (st("extra")) return "v_extra";
  if (st("game over")) return "v_gameover";
  return "";
}
static void speak(const std::string& key) {
  if (voiceSrc && voiceSrc->live) ma_sound_stop(&voiceSrc->s);
  voiceSrc = playBuf(key, 1, VOICE);
}
void say(const std::string& text, bool force) {
  if (!ok || !voiceOn || muted) return;
  double t = now();
  if (!force && t - lastSay < 0.7) return;
  lastSay = t;
  std::string key = voiceKey(text);
  if (!key.empty() && proto.count(key)) speak(key);
}
void voice(const std::string& key) { if (ok && voiceOn && !muted && proto.count(key)) speak(key); }

/* ---------- sampled soundtrack: two copies per track that cross-fade at the loop point ---------- */
static const float XF = 1.6f;
struct Track { ma_sound s; float v = 0; bool live = false; ~Track() { if (live) ma_sound_uninit(&s); } };
struct Song { std::string name; std::unique_ptr<Track> els[2]; int act = 0; bool once = false, xf = false; float len = 0; };
static std::unique_ptr<Song> cur;
static std::vector<std::unique_ptr<Track>> old;

static float trackGain() { return muted ? 0 : musicVol * MUSIC_K; }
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
float jingle(const std::string& name) {
  stopMusic();
  if (ok) musPlay("j_" + name, true);
  static const std::map<std::string, float> LEN = {{"clear", 7}, {"gameover", 7}, {"victory", 25}};
  auto it = LEN.find(name);
  return it == LEN.end() ? 0 : it->second;
}

/* ---------- volume ---------- */
static void applyVolumes() {
  if (!ok) return;
  ma_sound_group_set_volume(&sfxBus, sfxVol);
  ma_sound_group_set_volume(&master, muted ? 0 : 1);
  ma_sound_group_set_volume(&trackBus, trackGain());
}
void setMusicLvl(int n) { musicLvl = n; musicVol = n * MUSIC_STEP; Store::set("musicLvl", n); applyVolumes(); }
void setSfxLvl(int n) { sfxLvl = n; sfxVol = n * SFX_STEP; Store::set("sfxLvl", n); applyVolumes(); }
void setVoice(bool on) { voiceOn = on; Store::setBool("voice", on); if (!on && voiceSrc && voiceSrc->live) ma_sound_stop(&voiceSrc->s); }
bool toggleMute() { muted = !muted; applyVolumes(); return muted; }

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicLvl = (int)U::clamp((float)Store::getNum("musicLvl", 8), 0, 10);
  sfxLvl = (int)U::clamp((float)Store::getNum("sfxLvl", 8), 0, 10);
  musicVol = musicLvl * MUSIC_STEP; sfxVol = sfxLvl * SFX_STEP;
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
  ok = true;
  applyVolumes();
  // decode every effect and voice once
  std::vector<std::string> names;
  for (auto& [k, v] : SMAP) names.push_back(v.sample);
  for (const char* v : {"v_warning", "v_maxpower", "v_power", "v_clear", "v_mission", "v_sat", "v_nova", "v_energy", "v_bonus", "v_extra", "v_gameover",
                        "k_welcome", "k_buy", "k_bye", "k_hull", "k_poor", "e_adm1", "e_adm2", "e_ozzo"}) names.push_back(v);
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

void shutdown() {
  if (!ok) return;
  cur.reset();
  old.clear();
  for (auto& v : voices) if (v->live) ma_sound_uninit(&v->s);
  for (auto& [k, p] : proto) ma_sound_uninit(p.get());
  ma_engine_uninit(&engine);
  ma_resource_manager_uninit(&resMgr);
  ok = false;
}
}  // namespace Audio
