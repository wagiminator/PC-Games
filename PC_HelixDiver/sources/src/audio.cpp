// Sound with miniaudio. The routing follows the browser version:
//   effects and voices -> sfx bus (effect volume) -> master -> compressor -> output
//   SID soundtrack -> track bus (music volume) -> output, past the compressor
// The tunes are generated note by note while they play (sid.cpp); effects that only exist as synthesizer code in the
// original were rendered once with that code (tools/export_assets.py).
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "miniaudio.h"
#include "audio.h"
#include "core.h"
#include "sid.h"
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
static Sid::Bank bank;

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
  {"pulse", {"shot", 1, 0.28f}}, {"spread", {"shot", 0.85f, 0.24f}}, {"wave", {"zap", 0.85f, 0.3f}}, {"laser", {"laser", 1, 0.3f}}, {"pod", {"shot", 1.3f, 0.14f}},
  {"missile", {"missile", 1, 0.4f}}, {"torpedo", {"mine", 0.85f, 0.45f}}, {"eshot", {"eshot", 1, 0.3f}}, {"eshot2", {"eshot2", 1, 0.32f}},
  {"boom", {"boom", 1.1f, 2.1f}}, {"boomBig", {"boom", 0.82f, 2.3f}}, {"boomHuge", {"boomHuge", 1, 2.2f}}, {"erupt", {"boom", 0.6f, 1.2f}},
  {"hit", {"hit", 1, 0.25f}}, {"playerHit", {"playerHit", 1, 0.7f}}, {"playerDie", {"playerDie", 1, 0.8f}}, {"roar", {"roar", 1, 0.85f}}, {"alarm", {"alarm", 1, 0.55f}},
  {"nova", {"bomb", 1, 0.7f}}, {"charge", {"charge", 1, 0.55f}}, {"beam", {"beam", 1, 0.6f}},
  {"power", {"power", 1, 0.55f}}, {"pickup", {"pickup", 1, 0.45f}}, {"extra", {"extra", 1, 0.6f}}, {"gem", {"credit", 1.1f, 0.3f}},
  {"buy", {"buy", 1, 0.55f}}, {"deny", {"deny", 1, 0.45f}}, {"shield", {"zap", 1.5f, 0.25f}},
  {"pop", {"boom", 1.6f, 1.7f}}, {"splat", {"boom", 1.25f, 2.1f}}, {"burst", {"boom", 0.95f, 2.4f}},
  // rendered from the synthesizer at effect level 8 (volume 0.5), so they are played back at twice the gain
  {"ping", {"synth_ping", 1, 2}}, {"dart", {"synth_dart", 1, 2}}, {"formation", {"synth_formation", 1, 2}}, {"menuMove", {"synth_menuMove", 1, 2}},
  {"menuOk", {"synth_menuOk", 1, 2}}, {"menuBack", {"synth_menuBack", 1, 2}}, {"bounce", {"synth_bounce", 1, 2}}, {"secret", {"synth_secret", 1, 2}},
  {"secretOff", {"synth_secretOff", 1, 2}}, {"heartvalve", {"synth_heartvalve", 1, 2}}, {"veinvalve", {"synth_veinvalve", 1, 2}},
};
// bursting cells: the pitched-up explosion sample with a wet squelch on top
static const std::map<std::string, std::string> LAYER = {{"pop", "synth_squish"}, {"splat", "synth_squishBig"}, {"burst", "synth_squishBig"}};
static const std::map<std::string, float> GAP = {{"heartvalve", 0.15f}, {"veinvalve", 0.1f}, {"pop", 0.035f}, {"splat", 0.05f}, {"pulse", 0.05f}, {"spread", 0.06f}, {"pod", 0.08f},
  {"hit", 0.04f}, {"ping", 0.06f}, {"eshot", 0.06f}, {"eshot2", 0.08f}, {"boom", 0.05f}, {"gem", 0.04f}, {"bounce", 0.1f}};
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
  auto l = LAYER.find(name);
  if (l != LAYER.end()) playBuf(l->second, 1, 2);
  auto m = SMAP.find(name);
  if (m != SMAP.end()) playBuf(m->second.sample, m->second.rate, m->second.gain);
}

/* ---------- voices: recorded lines ---------- */
static const float VOICE = 1.8f;  // voices stand out above the effects
static double lastSay = -10;
static std::string voiceKey(std::string s) {
  for (auto& c : s) c = (char)std::tolower((unsigned char)c);
  auto st = [&](const char* p) { return s.rfind(p, 0) == 0; };
  if (st("warning! the pacemaker")) return "v_warn_pace";
  if (st("warning! the bellows")) return "v_warn_bellows";
  if (st("warning! the scar")) return "v_warn_weaver";
  if (st("warning! the biofilm")) return "v_warn_bio";
  if (st("warning! the tribunal")) return "v_warn_tri";
  if (st("warning! the forge")) return "v_warn_forge";
  if (st("warning! patch zero")) return "v_warn_patch";
  if (st("mission accomplished")) return "v_mission";
  if (st("warning")) return "v_bosswarn";
  if (st("maximum")) return "v_maxpower";
  if (st("power")) return "v_power";
  if (st("stage clear. well")) return "v_clear0";
  if (st("stage clear")) return "v_clear1";
  if (st("nanobot")) return "v_nanobot";
  if (st("smart")) return "v_bomb";
  if (st("health")) return "v_health";
  if (st("bonus")) return "v_bonus";
  if (st("extra")) return "v_extra";
  if (st("game over")) return "v_gameover";
  if (st("voice on")) return "v_voice";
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

/* ---------- music: the SID player as a miniaudio data source (mono, 32 kHz) ---------- */
struct SidSource {
  ma_data_source_base base;
  std::unique_ptr<Sid::Player> p;
};
static ma_result srcRead(ma_data_source* ds, void* out, ma_uint64 n, ma_uint64* read) {
  SidSource* s = (SidSource*)ds;
  size_t k = s->p->render((float*)out, (size_t)n);
  if (read) *read = k;
  return k == 0 && n > 0 ? MA_AT_END : MA_SUCCESS;
}
static ma_result srcSeek(ma_data_source*, ma_uint64) { return MA_NOT_IMPLEMENTED; }
static ma_result srcFormat(ma_data_source*, ma_format* f, ma_uint32* ch, ma_uint32* sr, ma_channel* map, size_t cap) {
  *f = ma_format_f32; *ch = 1; *sr = 32000;
  if (map && cap) ma_channel_map_init_standard(ma_standard_channel_map_default, map, cap, 1);
  return MA_SUCCESS;
}
static ma_result srcCursor(ma_data_source*, ma_uint64* c) { *c = 0; return MA_SUCCESS; }
static ma_result srcLength(ma_data_source*, ma_uint64* l) { *l = 0; return MA_NOT_IMPLEMENTED; }
static ma_data_source_vtable srcVtable = {srcRead, srcSeek, srcFormat, srcCursor, srcLength, nullptr, 0};

struct Track {
  SidSource src;
  ma_sound s;
  bool live = false;
  float v = 1, fade = 0;  // fade: seconds of fading out left (0 = playing on)
  ~Track() { if (live) { ma_sound_uninit(&s); ma_data_source_uninit(&src.base); } }
};
static std::unique_ptr<Track> cur;
static std::vector<std::unique_ptr<Track>> old;

static float trackGain() { return muted ? 0 : musicVol * MUSIC_K; }
static void fadeOut(float sec) {
  if (!cur) return;
  cur->fade = sec;
  old.push_back(std::move(cur));
}
static bool start(const std::string& name) {
  auto it = bank.tunes.find(name);
  if (it == bank.tunes.end()) return false;
  fadeOut(0.35f);
  auto t = std::make_unique<Track>();
  ma_data_source_config dc = ma_data_source_config_init();
  dc.vtable = &srcVtable;
  if (ma_data_source_init(&dc, &t->src.base) != MA_SUCCESS) return false;
  t->src.p = std::make_unique<Sid::Player>(bank, it->second, 32000);
  if (ma_sound_init_from_data_source(&engine, &t->src, MA_SOUND_FLAG_NO_SPATIALIZATION, &trackBus, &t->s) != MA_SUCCESS) { ma_data_source_uninit(&t->src.base); return false; }
  t->live = true;
  ma_sound_start(&t->s);
  cur = std::move(t);
  return true;
}

void tick(float dt) {
  if (!ok) return;
  for (auto& e : old) {
    if (!e->live) continue;
    // a linear fade to silence over the time that was left when it began
    float step = e->fade > 0 ? e->v * dt / e->fade : 1;
    e->fade = std::max(0.f, e->fade - dt);
    e->v = std::max(0.f, e->v - step);
    ma_sound_set_volume(&e->s, e->v);
    if (e->v <= 0) ma_sound_stop(&e->s);
  }
  old.erase(std::remove_if(old.begin(), old.end(), [](const std::unique_ptr<Track>& e) { return !e->live || !ma_sound_is_playing(&e->s); }), old.end());
}

void playSong(const std::string& name) {
  if (songName == name) return;
  songName = name;
  if (ok) start(name);
}
void stopMusic() { songName.clear(); fadeOut(0.4f); }
void jingle(const std::string& name) {
  if (!ok) return;
  stopMusic();
  songName = "j_" + name;
  start(songName);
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
  if (!bank.load(dir + "/music/tunes.txt")) std::fprintf(stderr, "no soundtrack in %s/music\n", dir.c_str());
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
  for (auto& [k, v] : LAYER) names.push_back(v);
  for (const char* v : {"v_warn_pace", "v_warn_bellows", "v_warn_weaver", "v_warn_bio", "v_warn_tri", "v_warn_forge", "v_warn_patch", "v_mission", "v_bosswarn",
                        "v_maxpower", "v_power", "v_clear0", "v_clear1", "v_nanobot", "v_bomb", "v_health", "v_bonus", "v_extra", "v_gameover", "v_voice",
                        "k_welcome", "k_buy", "k_bye", "k_hull", "k_poor", "e_ada", "e_ok1", "e_ok2"}) names.push_back(v);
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
