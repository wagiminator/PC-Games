// DREAMHOP (native): list and loader of the pictures (counterpart of assets.js). The WebP files are unpacked by a thread
// of their own, so that the game goes on moving while a level is prepared.
#pragma once
#include <set>
#include <string>
#include <vector>
#include "canvas.h"

namespace DH { namespace As {
constexpr double D = 1.6;  // picture pixels per world pixel
struct Sprite { std::string name; int page; int x, y, w, h; double ax, ay; };
extern const std::vector<std::vector<int>>& GROUPS;
struct Cap { double w, h, y; };
extern Cap CAP[5];

void init(const std::string& dir);
void shutdown();
int find(const std::string& name);                         // number of a sprite, -1 if there is none
const Sprite& sprite(int id);
int frames(const std::string& name);                       // number of frames of an animation
int frame(const std::string& name, double t, double fps = 12);  // sprite of an animation at a time
int count();

void load(const std::string& name);                        // asks for a picture (nothing happens if it is there already)
void group(int g);
bool has(const std::string& name);                         // loaded (or missing for good)
const Img* img(const std::string& name);                   // the picture, or null while it is loading
const Img* page(int i);
void keep(const std::set<std::string>& names);             // forgets the pages and skies that are not named
void pump();                                               // takes over what the loader has finished; once per frame
void waitAll();                                            // for test runs: until everything asked for is there
int pending();
} }  // namespace DH::As
