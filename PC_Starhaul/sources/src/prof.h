// tiny section timer for the test mode (--test --prof)
#pragma once
#include <chrono>
#include <map>
#include <string>
namespace Prof {
extern bool on;
extern std::map<std::string, double> ms;
struct Scope {
  const char* n; std::chrono::steady_clock::time_point t0;
  explicit Scope(const char* name) : n(name), t0(std::chrono::steady_clock::now()) {}
  ~Scope() { if (on) ms[n] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); }
};
}
#define PROF_CAT2(a, b) a##b
#define PROF_CAT(a, b) PROF_CAT2(a, b)
#define PROF(name) Prof::Scope PROF_CAT(prof_scope_, __LINE__)(name)
