// DREAMHOP (native): the game on the screen - feeds the rules with input, moves the camera and draws the dream
// (counterpart of game.js)
#pragma once
#include <memory>
#include <set>
#include <string>
#include "gfx.h"
#include "rules.h"

namespace DH { namespace G {
constexpr double HOP = 0.55;  // seconds of the hop into bed at the end of a level
extern bool cheat, over, done, mouseMode;
extern Run run;
extern std::shared_ptr<Level> lv;
extern double t, al;
extern std::function<void(State&, Inp&)> bot;  // test runs: plays instead of the player

void newGame(int level = 0);
void need(int n);                        // asks for the pictures a level needs
bool have(int n);
std::vector<std::string> songs(int n);   // further tunes a level can switch to
void tidy(int n);                        // sets the pictures of other worlds free
void prepareScene(int n);                // paints the scenery in the background (the pictures must be there)
bool sceneReady(int n);
void start(int n, const Check* at = nullptr);
void input();
void clearHits();
void update(double dt);
void render(Canvas& g, double alpha = 1);
void lostGraphics();
Ent* bedIn();
} }  // namespace DH::G
