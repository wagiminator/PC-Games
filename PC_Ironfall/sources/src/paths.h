// File names are UTF-8 everywhere in the game. The C++ streams of Windows would read them in the local code page and not
// find a folder like "C:\Users\Jörg", so they get the name in wide characters there.
#pragma once
#include <string>
#ifdef _WIN32
#include <filesystem>
inline std::filesystem::path osPath(const std::string& s) { return std::filesystem::u8path(s); }
#else
inline std::string osPath(const std::string& s) { return s; }
#endif
