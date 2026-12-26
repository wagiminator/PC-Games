// Plays a generator in a miniaudio engine like any other sound: volume, fades and the target rate are miniaudio's work.
//   Gen::Music m;  m.start(engine, group, Gen::open(dir + "/songs/castle.trk"), 0.8f);  m.fadeOut(0.5f);
#pragma once
#include "generator.h"
#include "miniaudio.h"

namespace Gen {
class Music {
  struct Src { ma_data_source_base base; Generator* g; };
  std::unique_ptr<Generator> g_; Src src_{}; ma_sound s_{}; bool live_ = false;
  static ma_result read(ma_data_source* d, void* out, ma_uint64 n, ma_uint64* got) { size_t k = ((Src*)d)->g->render((float*)out, (size_t)n); if (got) *got = k; return k == 0 && n > 0 ? MA_AT_END : MA_SUCCESS; }
  static ma_result seek(ma_data_source*, ma_uint64) { return MA_NOT_IMPLEMENTED; }
  static ma_result format(ma_data_source* d, ma_format* f, ma_uint32* c, ma_uint32* r, ma_channel* m, size_t cap) { *f = ma_format_f32; *c = 2; *r = (ma_uint32)((Src*)d)->g->rate(); if (m && cap) ma_channel_map_init_standard(ma_standard_channel_map_default, m, cap, 2); return MA_SUCCESS; }
  static ma_result cursor(ma_data_source*, ma_uint64* c) { *c = 0; return MA_NOT_IMPLEMENTED; }
  static ma_result length(ma_data_source*, ma_uint64* l) { *l = 0; return MA_NOT_IMPLEMENTED; }
 public:
  Music() = default; Music(const Music&) = delete; Music& operator=(const Music&) = delete;
  ~Music() { stop(); }
  bool start(ma_engine* e, ma_sound_group* group, std::unique_ptr<Generator> g, float volume = 1, float fadeIn = 0) {
    stop(); if (!g) return false; g_ = std::move(g); src_.g = g_.get(); static ma_data_source_vtable vt = {read, seek, format, cursor, length, nullptr, 0};
    ma_data_source_config c = ma_data_source_config_init(); c.vtable = &vt; if (ma_data_source_init(&c, &src_.base) != MA_SUCCESS) return false;
    if (ma_sound_init_from_data_source(e, &src_, MA_SOUND_FLAG_NO_SPATIALIZATION | MA_SOUND_FLAG_NO_PITCH, group, &s_) != MA_SUCCESS) { ma_data_source_uninit(&src_.base); return false; }
    live_ = true; ma_sound_set_volume(&s_, volume); if (fadeIn > 0) ma_sound_set_fade_in_milliseconds(&s_, 0, 1, (ma_uint64)(fadeIn * 1000)); return ma_sound_start(&s_) == MA_SUCCESS;
  }
  void volume(float v) { if (live_) ma_sound_set_volume(&s_, v); }
  void fadeOut(float seconds) { if (live_) ma_sound_stop_with_fade_in_milliseconds(&s_, (ma_uint64)(seconds * 1000)); }
  bool playing() const { return live_ && ma_sound_is_playing(&s_); }
  void stop() { if (!live_) return; ma_sound_uninit(&s_); ma_data_source_uninit(&src_.base); g_.reset(); live_ = false; }
};
}  // namespace Gen
