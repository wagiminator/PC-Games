// internal: what the generators share when they load a piece
#pragma once
#include "bank.h"
#include "generator.h"
#if defined(__wasm__) || defined(GEN_MEMORY)
#include <map>
#include <sstream>
#else
#include <filesystem>
#include <fstream>
#endif
namespace Gen {
#if defined(__wasm__) || defined(GEN_MEMORY)
inline std::map<std::string, std::string>& files() { static std::map<std::string, std::string> f; return f; }   // in the browser the page hands over the contents
inline std::istringstream reading(const std::string& name, std::ios::openmode m = std::ios::in) { auto f = files().find(name); std::istringstream s(f == files().end() ? std::string() : f->second, m | std::ios::in); if (f == files().end()) s.setstate(std::ios::failbit); return s; }
#else
inline std::filesystem::path pathOf(const std::string& utf8) {
#ifdef __cpp_char8_t
  return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
#else
  return std::filesystem::u8path(utf8);
#endif
}
inline std::ifstream reading(const std::string& utf8, std::ios::openmode m = std::ios::in) { return std::ifstream(pathOf(utf8), m); }
#endif
std::shared_ptr<const Bank> findBank(const std::string& piece, const std::string& name, std::string* error);
std::shared_ptr<const Bank> findBanks(const std::string& piece, const std::vector<std::string>& names, std::string* error);   // several banks as one
std::unique_ptr<Generator> openTracker(const std::string& file, std::string* error);
std::unique_ptr<Generator> openOrchestra(const std::string& file, const std::string& mark, std::string* error);
std::unique_ptr<Generator> openSid(const std::string& file, const std::string& name, std::string* error);
std::vector<std::string> listSid(const std::string& file);
}  // namespace Gen
