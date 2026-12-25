// internal: what the generators share when they load a piece
#pragma once
#include "bank.h"
#include "generator.h"
#include <filesystem>
#include <fstream>
namespace Gen {
inline std::filesystem::path pathOf(const std::string& utf8) {
#ifdef __cpp_char8_t
  return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
#else
  return std::filesystem::u8path(utf8);
#endif
}
inline std::ifstream reading(const std::string& utf8, std::ios::openmode m = std::ios::in) { return std::ifstream(pathOf(utf8), m); }
std::shared_ptr<const Bank> findBank(const std::string& piece, const std::string& name, std::string* error);
std::shared_ptr<const Bank> findBanks(const std::string& piece, const std::vector<std::string>& names, std::string* error);   // several banks as one
std::unique_ptr<Generator> openOrchestra(const std::string& file, const std::string& mark, std::string* error);
}  // namespace Gen
