#include "store.h"
#include <SDL3/SDL.h>
#include <string>
#include <map>
#include <sstream>

namespace Store {
static std::map<std::string, std::string> kv;
static std::string file;

// one "key=value" per line; newlines inside values are escaped
static std::string esc(const std::string& s) {
  std::string o;
  for (char c : s) { if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else o += c; }
  return o;
}
static std::string unesc(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '\\' && i + 1 < s.size()) { i++; o += s[i] == 'n' ? '\n' : s[i]; } else o += s[i];
  }
  return o;
}
static void save() {
  if (file.empty()) return;
  // SDL takes the path as UTF-8 on every system; the C library of Windows would not find a user folder like "Jörg".
  // The new file takes the place of the old one in one step.
  std::string tmp = file + ".tmp", out;
  for (auto& [k, v] : kv) out += k + '=' + esc(v) + '\n';
  if (!SDL_SaveFile(tmp.c_str(), out.data(), out.size())) return;
  SDL_RenamePath(tmp.c_str(), file.c_str());
}

void init(const std::string& folder) {
  file = folder + "settings.txt";
  size_t size = 0;
  char* data = (char*)SDL_LoadFile(file.c_str(), &size);
  std::istringstream f(data ? std::string(data, size) : std::string());
  SDL_free(data);
  std::string line;
  while (std::getline(f, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    size_t p = line.find('=');
    if (p != std::string::npos) kv[line.substr(0, p)] = unesc(line.substr(p + 1));
  }
}
bool has(const std::string& k) { return kv.count(k) > 0; }
std::string getStr(const std::string& k, const std::string& d) { auto it = kv.find(k); return it == kv.end() ? d : it->second; }
double getNum(const std::string& k, double d) {
  auto it = kv.find(k);
  if (it == kv.end()) return d;
  try { return std::stod(it->second); } catch (...) { return d; }
}
bool getBool(const std::string& k, bool d) { auto it = kv.find(k); return it == kv.end() ? d : it->second == "true"; }
void set(const std::string& k, const std::string& v) { kv[k] = v; save(); }
void set(const std::string& k, double v) { std::ostringstream o; o.precision(15); o << v; kv[k] = o.str(); save(); }
std::vector<std::string> keys(const std::string& prefix) { std::vector<std::string> v; for (auto it = kv.lower_bound(prefix); it != kv.end() && it->first.compare(0, prefix.size(), prefix) == 0; ++it) v.push_back(it->first); return v; }
void drop(const std::string& k) { if (kv.erase(k)) save(); }
void setBool(const std::string& k, bool v) { kv[k] = v ? "true" : "false"; save(); }
}  // namespace Store
