#include "parts.h"
#include <cctype>
#include <fstream>
#include <map>
#include <mutex>

namespace Gen {
int noteNumber(const std::string& s, size_t& i) {
  static const int N[7] = {9, 11, 0, 2, 4, 5, 7}; if (i >= s.size()) return -1; int c = std::tolower((unsigned char)s[i]); if (c < 'a' || c > 'g') return -1;
  int n = N[c - 'a']; size_t k = i + 1; if (k < s.size() && s[k] == '#') { n++; k++; } else if (k < s.size() && s[k] == 'b') { n--; k++; }
  int sign = 1; if (k < s.size() && s[k] == '-') { sign = -1; k++; } if (k >= s.size() || !std::isdigit((unsigned char)s[k])) return -1; int o = s[k] - '0'; i = k + 1; return n + 12 * (o * sign + 1);
}
static bool exists(const std::string& p) { return (bool)reading(p); }
std::shared_ptr<const Bank> findBank(const std::string& piece, const std::string& name, std::string* error) {
  size_t q = piece.find_last_of("/\\"); std::string dir = q == std::string::npos ? "" : piece.substr(0, q + 1), f = dir + name + ".bank"; if (!exists(f)) f = dir + "../banks/" + name + ".bank";
  return Bank::get(f, error);
}
bool preload(const std::string& f) { static std::vector<std::shared_ptr<const Bank>> kept; auto b = Bank::get(f, nullptr); if (b) kept.push_back(b); return (bool)b; }

static std::string ext(const std::string& f) { size_t d = f.rfind('.'); return d == std::string::npos ? "" : f.substr(d); }
std::unique_ptr<Generator> open(const std::string& file, const std::string& name, std::string* error) {
  std::string e = ext(file); if (e == ".orc") return openOrchestra(file, name, error);
  if (error) *error = file + ": unknown kind of file"; return nullptr;
}
}  // namespace Gen
