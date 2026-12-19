// AVIATION GENERAL (native): the computer commander (js/ai.js)
#pragma once
#include "rules.h"

namespace AG {
namespace AI {
extern bool busy;
void start(const std::string& side);
// advance by one action; returns false when the turn is over
bool step();
void reset();
const std::vector<float>& flow(const Unit& u, const std::string& side);
}  // namespace AI
}  // namespace AG
