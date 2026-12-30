#include "parts.h"
#include "sid.h"
#include <cctype>
#include <map>
#ifndef __wasm__
#include <mutex>
#endif

namespace Gen {
int noteNumber(const std::string& s, size_t& i) {
  static const int N[7] = {9, 11, 0, 2, 4, 5, 7}; if (i >= s.size()) return -1; int c = std::tolower((unsigned char)s[i]); if (c < 'a' || c > 'g') return -1;
  int n = N[c - 'a']; size_t k = i + 1; if (k < s.size() && s[k] == '#') { n++; k++; } else if (k < s.size() && s[k] == 'b') { n--; k++; }
  int sign = 1; if (k < s.size() && s[k] == '-') { sign = -1; k++; } if (k >= s.size() || !std::isdigit((unsigned char)s[k])) return -1; int o = s[k] - '0'; i = k + 1; return n + 12 * (o * sign + 1);
}
static bool exists(const std::string& p) { return (bool)reading(p); }
std::shared_ptr<const Bank> findBank(const std::string& piece, const std::string& name, std::string* error) {
  size_t q = piece.find_last_of("/\\"); std::string dir = q == std::string::npos ? "" : piece.substr(0, q + 1), f = dir + name + ".bank"; 
  if (!exists(f)) {   // the folder "banks" beside the folder of the piece, written without ".." (files in an Android package have no such paths)
    size_t u = dir.size() > 1 ? dir.find_last_of("/\\", dir.size() - 2) : std::string::npos, k = u == std::string::npos ? 0 : u + 1; std::string last = dir.substr(k);
    f = (dir.empty() || last == "../" || last == "./" || dir == "/" ? dir + "../" : dir.substr(0, k)) + "banks/" + name + ".bank";
  }
  return Bank::get(f, error);
}
std::shared_ptr<const Bank> findBanks(const std::string& piece, const std::vector<std::string>& names, std::string* error) {
  if (names.size() == 1) return findBank(piece, names[0], error);
#ifndef __wasm__
  static std::mutex m; std::lock_guard<std::mutex> g(m);
#endif
  static std::map<std::string, std::weak_ptr<const Bank>> seen; size_t q = piece.find_last_of("/\\"); std::string key = q == std::string::npos ? "" : piece.substr(0, q); for (auto& n : names) key += "|" + n;
  if (auto b = seen[key].lock()) return b;                                       // pieces with the same banks share one set
  std::shared_ptr<const Bank> r; for (auto& n : names) { auto b = findBank(piece, n, error); if (!b) return nullptr; r = r ? Bank::join(*r, *b) : b; }
  seen[key] = r; return r;
}
bool preload(const std::string& f) { static std::vector<std::shared_ptr<const Bank>> kept; auto b = Bank::get(f, nullptr); if (b) kept.push_back(b); return (bool)b; }

namespace {
struct SidFile { Sid::Bank bank; };
std::shared_ptr<SidFile> sidFile(const std::string& f) {
#ifndef __wasm__
  static std::mutex m; std::lock_guard<std::mutex> g(m);
#endif
  static std::map<std::string, std::shared_ptr<SidFile>> seen; auto& p = seen[f];
  if (!p) { auto n = std::make_shared<SidFile>(); if (n->bank.load(f)) p = n; } return p;
}
class SidGen : public Generator {
  std::shared_ptr<SidFile> f_; Sid::Player p_; std::vector<float> b_;
 public:
  SidGen(std::shared_ptr<SidFile> f, const Sid::Tune& t) : f_(std::move(f)), p_(f_->bank, t, 32000) {}
  size_t render(float* out, size_t n) override { if (b_.size() < n) b_.resize(n); size_t k = p_.render(b_.data(), n); for (size_t i = 0; i < k; i++) out[2 * i] = out[2 * i + 1] = b_[i]; return k; }
  int rate() const override { return 32000; }
  double length() const override { return p_.length(); }
  int voices() const override { return 3; }
};
}  // namespace
std::unique_ptr<Generator> openSid(const std::string& file, const std::string& name, std::string* error) {
  auto f = sidFile(file); if (!f) { if (error) *error = file + ": not found or no tune in it"; return nullptr; }
  auto it = name.empty() ? f->bank.tunes.begin() : f->bank.tunes.find(name); if (it == f->bank.tunes.end()) { if (error) *error = file + ": no tune " + name; return nullptr; }
  return std::make_unique<SidGen>(f, it->second);
}
std::vector<std::string> listSid(const std::string& file) { std::vector<std::string> r; if (auto f = sidFile(file)) for (auto& t : f->bank.tunes) r.push_back(t.first); return r; }

static std::string ext(const std::string& f) { size_t d = f.rfind('.'); return d == std::string::npos ? "" : f.substr(d); }
std::unique_ptr<Generator> open(const std::string& file, const std::string& name, std::string* error) {
  std::string e = ext(file); if (e == ".tune") return openSid(file, name, error); if (e == ".trk") return openTracker(file, error); if (e == ".orc") return openOrchestra(file, name, error);
  if (error) *error = file + ": unknown kind of file"; return nullptr;
}
std::vector<std::string> list(const std::string& file) { return ext(file) == ".tune" ? listSid(file) : std::vector<std::string>{}; }
}  // namespace Gen
