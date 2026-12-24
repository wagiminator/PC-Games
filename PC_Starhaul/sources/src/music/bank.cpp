#include "bank.h"
#include "parts.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

namespace Gen {
const Zone& Inst::pick(int take, float note) const {
  const auto& zs = z[take % z.size()]; const Zone* b = &zs[0];
  for (auto& q : zs) if (std::fabs(q.root - note) < std::fabs(b->root - note)) b = &q;
  return *b;
}
int Bank::find(const std::string& n) const { for (size_t i = 0; i < ins.size(); i++) if (ins[i].name == n) return (int)i; return -1; }

std::shared_ptr<const Bank> Bank::get(const std::string& file, std::string* error) {
  static std::mutex lock; static std::map<std::string, std::weak_ptr<const Bank>> seen;
  std::lock_guard<std::mutex> g(lock);
  if (auto b = seen[file].lock()) return b;
  auto fail = [&](const std::string& m) { if (error) *error = file + ": " + m; return std::shared_ptr<const Bank>(); };
  auto f = reading(file); if (!f) return fail("not found");
  auto b = std::make_shared<Bank>(); std::string line, k;
  while (std::getline(f, line)) {
    std::istringstream s(line); if (!(s >> k) || k[0] == '#') continue;
    if (k == "inst") {
      Inst i; std::string kv; s >> i.name;
      while (s >> kv) {
        size_t e = kv.find('='); if (e == std::string::npos) continue;
        std::string n = kv.substr(0, e); float v = (float)std::atof(kv.c_str() + e + 1);
        if (n == "vol") i.vol = v; else if (n == "pan") i.pan = v; else if (n == "send") i.send = v; else if (n == "att") i.att = v; else if (n == "rel") i.rel = v;
        else if (n == "bright") i.bright = v; else if (n == "spread") i.spread = v; else if (n == "wide") i.wide = v != 0; else return fail("unknown setting " + n);
      }
      b->ins.push_back(i);
    } else if (k == "zone" && !b->ins.empty()) {
      size_t take = 0; Zone z; s >> take >> z.root >> z.start >> z.len >> z.loopA >> z.loopB;
      auto& t = b->ins.back().z; if (take > 15) return fail("bad zone"); if (t.size() <= take) t.resize(take + 1); t[take].push_back(z);
    } else return fail("cannot read: " + line);
  }
  int ch = 0, sr = 0; short* d = nullptr; std::string ogg = file.substr(0, file.rfind('.')) + ".ogg";
  auto of = reading(ogg, std::ios::binary); if (!of) return fail(ogg + " not found");
  std::string raw((std::istreambuf_iterator<char>(of)), {});
  int n = stb_vorbis_decode_memory((const unsigned char*)raw.data(), (int)raw.size(), &ch, &sr, &d);
  if (n <= 0 || ch != 1 || sr != 44100) { std::free(d); return fail(ogg + " must be mono, 44.1 kHz"); }
  b->pcm.assign(d, d + n); std::free(d);
  for (auto& i : b->ins) { if (i.z.empty()) return fail("no samples for " + i.name); for (auto& t : i.z) { if (t.empty()) return fail("missing take of " + i.name); for (auto& z : t) if (z.start < 0 || z.len < 8 || z.start + z.len > n || z.loopB > z.len || z.loopA < 0 || (z.loopB && z.loopB <= z.loopA)) return fail("sample outside the file: " + i.name); } }
  seen[file] = b; return b;
}
}  // namespace Gen
