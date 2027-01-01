// NOTHING ON TONIGHT: settings and highscores in the user's data folder (counterpart of localStorage)
#pragma once
#include <string>
#include <vector>

namespace Store {
void init(const std::string& folder);
bool has(const std::string& k);
std::string getStr(const std::string& k, const std::string& d);
double getNum(const std::string& k, double d);
bool getBool(const std::string& k, bool d);
void set(const std::string& k, const std::string& v);
void set(const std::string& k, double v);
std::vector<std::string> keys(const std::string& prefix);
void drop(const std::string& k);
void setBool(const std::string& k, bool v);
}  // namespace Store
