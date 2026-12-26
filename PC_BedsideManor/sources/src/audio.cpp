// BEDSIDE MANOR (native): sound with miniaudio.
// The synthesizer (synth.cpp) runs as a node of the miniaudio graph and plays the songs and effects live, as the
// browser does with Web Audio. The spoken lines are recordings (tools/make_voice.py), played next to it like the
// browser's speech output: one line at a time, a new line interrupts the old one, volume = effect volume + 0.2.
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_GENERATION
#include "paths.h"
#include "miniaudio.h"
#include "audio.h"
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <memory>
#include <vector>
#include "core.h"
#include "store.h"
#include "synth.h"
#include "audiofiles.h"

namespace A {
float musicVol = 0.7f, sfxVol = 0.8f;
bool muted = false, voiceOn = true;
static bool ok = false;
static std::string dir, wavPath;
static ma_engine engine;
static ma_resource_manager resMgr;
static std::vector<float> wavBuf;
static double wavAcc = 0;
static double clock = 0, lastSay = -100;
static std::map<std::string, double> lastSfx;
static const int RATE = 48000;

/* ---------- the synthesizer as a node without inputs ---------- */
struct SynthNode { ma_node_base base; };
static SynthNode synthNode;
static void synthProcess(ma_node*, const float**, ma_uint32*, float** out, ma_uint32* outCount) { Synth::render(out[0], (int)*outCount); }
static ma_node_vtable synthVtable = {synthProcess, nullptr, 0, 1, MA_NODE_FLAG_CONTINUOUS_PROCESSING};

/* ---------- spoken lines ---------- */
struct Line { std::string file; float pitch, rate; };
static std::multimap<std::string, Line> lines;
static std::map<std::string, std::unique_ptr<ma_sound>> clips;
static ma_sound* speaking = nullptr;
static void loadLines() {
  std::ifstream f(osPath(dir + "/voice/index.txt"));
  std::string s;
  while (std::getline(f, s)) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
    size_t a = s.find('|'), b = s.find('|', a + 1), c = s.find('|', b + 1);
    if (c == std::string::npos) continue;
    lines.insert({s.substr(c + 1), {s.substr(0, a), std::stof(s.substr(a + 1, b - a - 1)), std::stof(s.substr(b + 1, c - b - 1))}});
  }
}
static ma_sound* clipOf(const std::string& file) {
  auto it = clips.find(file);
  if (it != clips.end()) return it->second.get();
  auto s = std::make_unique<ma_sound>();
  std::string path = dir + "/voice/" + file;
  if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, nullptr, s.get()) != MA_SUCCESS) {
    std::fprintf(stderr, "missing line %s\n", path.c_str());
    return nullptr;
  }
  return (clips[file] = std::move(s)).get();
}

void say(const std::string& text, SayOpt opt) {
  if (!ok || !voiceOn || muted) return;
  if (!opt.force && clock - lastSay < opt.gap) return;
  lastSay = clock;
  // the recording with this pitch and rate, else any recording of the text
  const Line* best = nullptr;
  auto r = lines.equal_range(text);
  for (auto it = r.first; it != r.second; ++it) {
    if (!best) best = &it->second;
    if (std::fabs(it->second.pitch - opt.pitch) < 0.01f && std::fabs(it->second.rate - opt.rate) < 0.01f) { best = &it->second; break; }
  }
  if (!best) { if (SDL_getenv("BM_SAY_LOG")) std::fprintf(stderr, "no recording: %s\n", text.c_str()); return; }
  if (SDL_getenv("BM_SAY_LOG")) std::fprintf(stderr, "say: %s (%s)\n", text.c_str(), best->file.c_str());
  if (speaking) ma_sound_stop(speaking);  // speechSynthesis.cancel()
  ma_sound* s = clipOf(best->file);
  if (!s) return;
  ma_sound_seek_to_pcm_frame(s, 0);
  ma_sound_set_volume(s, std::min(1.f, sfxVol + 0.2f));
  ma_sound_start(s);
  speaking = s;
}

/* ---------- the public address: recorded announcements through the hospital loudspeaker (data/pa) ---------- */
static ma_sound* paPlaying = nullptr;
static bool paDucked = false;
static std::map<std::string, std::unique_ptr<ma_sound>> paClips;
bool paClip(const std::string& key) {
  static const char* KEYS[] = {"welcome", "needGP", "needRecep", "needRoom", "breakdown", "queue", "cured", "litter", "vip", "month", "emergency", "epidemic", "quake", "raise"};
  bool known = false;
  for (const char* k : KEYS) if (key == k) known = true;
  if (!known) return false;
  if (!ok || !voiceOn || muted) return true;
  if (paPlaying && ma_sound_is_playing(paPlaying)) return true;  // never talk over itself
  auto it = paClips.find(key);
  if (it == paClips.end()) {
    auto s = std::make_unique<ma_sound>();
    std::string path = dir + "/pa/pa_" + key + ".mp3";
    if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, nullptr, nullptr, s.get()) != MA_SUCCESS) return false;
    it = paClips.emplace(key, std::move(s)).first;
  }
  ma_sound* a = it->second.get();
  ma_sound_seek_to_pcm_frame(a, 0);
  ma_sound_set_volume(a, std::min(1.f, 0.25f + sfxVol * 0.9f));
  ma_sound_start(a);
  paPlaying = a;
  // the music steps back while the loudspeaker talks
  Synth::duck(0.35f); paDucked = true;
  if (SDL_getenv("BM_SAY_LOG")) std::fprintf(stderr, "pa: %s\n", key.c_str());
  return true;
}

/* ---------- synthesizer commands ---------- */
static const std::map<std::string, double> GAP = {{"coin", 0.3}, {"can", 0.3}, {"flush", 1}, {"zap", 0.5}, {"boing", 0.5}, {"chime", 3}, {"bad", 1}};
void sfx(const std::string& name) {
  if (!ok || muted) return;
  auto g = GAP.find(name);
  double gap = g == GAP.end() ? 0.025 : g->second;
  auto it = lastSfx.find(name);
  if (it != lastSfx.end() && clock - it->second < gap) return;
  lastSfx[name] = clock;
  Synth::sfx(name);
}
void playSong(const std::string& name) { Synth::playSong(name); }
void stopMusic() { Synth::stopMusic(); }
void jingle(const std::string& name) { if (ok) Synth::jingle(name); }
void playList(const std::string& names, bool first) { Synth::playList(names, first); }
void setMusicVol(float v) { musicVol = v; Store::set("musicVol", (double)v); Synth::setMusicVol(v); }
void setSfxVol(float v) { sfxVol = v; Store::set("sfxVol", (double)v); Synth::setSfxVol(v); }
bool toggleMute() {
  muted = !muted;
  Synth::setMuted(muted);
  if (muted && speaking) ma_sound_stop(speaking);
  if (muted && paPlaying) ma_sound_stop(paPlaying);
  return muted;
}
void setVoice(bool on) { voiceOn = on; Store::setBool("voice", on); }
void tick(float dt) {
  clock += dt;
  if (paDucked && (!paPlaying || !ma_sound_is_playing(paPlaying))) { Synth::duck(1); paDucked = false; }
}

/* ---------- test hook: BM_AUDIO_WAV=file.wav renders the sound of a test run into a file ---------- */
void pump(float dt) {
  if (!ok || wavPath.empty()) return;
  wavAcc += dt * RATE;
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
  std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(RATE); u32(RATE * 4); u16(4); u16(16);
  std::fwrite("data", 1, 4, f); u32(bytes);
  for (float v : wavBuf) { int16_t x = (int16_t)std::lround(U::clamp(v, -1, 1) * 32767); std::fwrite(&x, 2, 1, f); }
  std::fclose(f);
}

bool init(const std::string& dataDir) {
  dir = dataDir;
  musicVol = (float)Store::getNum("musicVol", 0.7);
  sfxVol = (float)Store::getNum("sfxVol", 0.8);
  voiceOn = Store::getBool("voice", true);
  ma_resource_manager_config rc = ma_resource_manager_config_init();
  rc.pVFS = audioFiles();
  rc.decodedFormat = ma_format_s16;
  rc.decodedChannels = 0;
  rc.decodedSampleRate = 0;
  rc.jobThreadCount = 1;
  if (ma_resource_manager_init(&rc, &resMgr) != MA_SUCCESS) { std::fprintf(stderr, "no audio resource manager\n"); return false; }
  Synth::init(RATE);
  Synth::setMusicVol(musicVol);
  Synth::setSfxVol(sfxVol);
  ma_engine_config ec = ma_engine_config_init();
  ec.channels = 2;
  ec.sampleRate = RATE;
  ec.pResourceManager = &resMgr;
  if (const char* w = SDL_getenv("BM_AUDIO_WAV")) { ec.noDevice = MA_TRUE; wavPath = w; }
  if (ma_engine_init(&ec, &engine) != MA_SUCCESS) { std::fprintf(stderr, "no audio device\n"); return false; }
  ma_node_config nc = ma_node_config_init();
  nc.vtable = &synthVtable;
  nc.inputBusCount = 0;
  nc.outputBusCount = 1;
  ma_uint32 chans[1] = {2};
  nc.pOutputChannels = chans;
  if (ma_node_init(ma_engine_get_node_graph(&engine), &nc, nullptr, &synthNode) != MA_SUCCESS) { std::fprintf(stderr, "no synth node\n"); return false; }
  ma_node_attach_output_bus(&synthNode, 0, ma_engine_get_endpoint(&engine), 0);
  loadLines();
  ok = true;
  return true;
}
void shutdown() {
  if (!ok) return;
  if (!wavPath.empty()) writeWav();
  ma_engine_stop(&engine);
  ma_node_uninit(&synthNode, nullptr);
  for (auto& [k, s] : clips) ma_sound_uninit(s.get());
  clips.clear();
  ma_engine_uninit(&engine);
  ma_resource_manager_uninit(&resMgr);
  ok = false;
}
}  // namespace A
