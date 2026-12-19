// AVIATION GENERAL (native): what the screens share – the saved battle, small text helpers and the registration of
// the screens
#pragma once
#include <string>
#include "rules.h"

namespace AG {
// the battle in progress, saved at the start of each of the player's turns (the browser keeps it in localStorage)
std::string loadSave();
void writeSave(const std::string& text);
void clearSave();
// upper case for the titles, the umlauts included
std::string upper(const std::string& s);
void initUI();
void initDB();
void initPlay();
// the pause menu of the battle is open (main.cpp lets the screen saver run then)
bool battlePaused();
namespace Test {
// test mode helpers (main.cpp)
void startBattle(const std::string& scenId, bool briefing);
void selectUnit(const std::string& tid, int nth);
void camera(double hexCol, double hexRow, double z);
void overlay(const std::string& key);
void hover(int col, int row);
void aiTurns(int halves);
void clickHex(int c, int r);
void endTurn();
void special(const std::string& kind, int c, int r);
std::string info();
}  // namespace Test
}  // namespace AG
