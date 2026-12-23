// STARHAUL (native): the cockpit HUD drawn over the 3D view - scanner, gauges, compass, target brackets, messages,
// countdowns and warnings (counterpart of hud.js), and the text helpers of the menus
#pragma once
#include <string>
#include "canvas.h"
#include "flight.h"

namespace SH {
extern const char* const CY;
void text(Canvas& g, const std::string& s, double x, double y, double size, const std::string& color = "#fff", Align a = Align::Left, Family f = Family::Body, int weight = 600);
void glowText(Canvas& g, const std::string& s, double x, double y, double size, const std::string& color, Align a = Align::Center, Family f = Family::Logo);
std::string rgbaS(int r, int g, int b, double a);
void drawHUD(Canvas& g, double W, double H, Flight& F, double t);
void drawMessages(Canvas& g, double W, double H);
}  // namespace SH
