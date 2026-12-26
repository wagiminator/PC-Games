// miniaudio opens its files here. The names are UTF-8; Windows needs them in wide characters to find a folder like
// "C:\Users\Jörg", every other system takes them as they are.
#pragma once
#include <SDL3/SDL.h>
#include "miniaudio.h"
inline ma_vfs* audioFiles() {
#ifdef _WIN32
  static ma_default_vfs files;
  static bool ready = false;
  if (!ready) {
    if (ma_default_vfs_init(&files, nullptr) != MA_SUCCESS) return nullptr;
    files.cb.onOpen = [](ma_vfs* v, const char* name, ma_uint32 mode, ma_vfs_file* out) -> ma_result {
      wchar_t* wide = (wchar_t*)SDL_iconv_string("UTF-16LE", "UTF-8", name, SDL_strlen(name) + 1);
      if (!wide) return MA_INVALID_ARGS;
      ma_result r = ((ma_default_vfs*)v)->cb.onOpenW(v, wide, mode, out);
      SDL_free(wide);
      return r;
    };
    ready = true;
  }
  return &files;
#else
  return nullptr;
#endif
}
