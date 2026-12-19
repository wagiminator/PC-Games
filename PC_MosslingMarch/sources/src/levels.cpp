// MOSSLING MARCH (native): the levels (js/levels.js), generated from the browser version. Coordinates are terrain cells
// (the map is 180 cells high). ops paint the ground: rect x y w h · ell cx cy rx ry · poly [x,y,…] · hill x0 x1 y amp depth ·
// pillar x y0 w y1 – a last argument "steel", "left"/"right" (one-way stone) or "cut" (carve) changes the material.
#include "game.h"

namespace ML {
std::vector<Level> LEVELS;

static T::Op op(const char* k, std::vector<float> a, const char* m = "") { T::Op o; o.k = k; o.a = std::move(a); o.m = m; return o; }
static SolStep sol(const char* skill, int x, int dir, const char* st, int n = 1, int tol = 0, int y = -1, int ytol = 0, int after = 0) {
  SolStep s; s.skill = skill; s.x = x; s.dir = dir; s.st = st; s.n = n; s.tol = tol; s.y = y; s.ytol = ytol; s.after = after; return s;
}

void initLevels() {
  LEVELS.clear();
  {
    Level L;
    L.name = "Dig Down"; L.theme = "meadow"; L.tip = "The way out is below. Pick the digger and click a mossling on the upper floor.";
    L.w = 560; L.count = 10; L.need = 8; L.rate = 50; L.time = 300; L.seed = 3; L.dir = 0;
    L.skills = {{"dig", 2}};
    L.ex = 140; L.ey = 50; L.edir = 0; L.xx = 280; L.xy = 149;
    L.ops = {op("rect", {0, 150, 560, 30}), op("rect", {60, 96, 440, 12}), op("rect", {60, 40, 8, 56}), op("rect", {492, 40, 8, 56}), op("rect", {150, 108, 8, 42}), op("rect", {400, 108, 8, 42}), op("ell", {30, 150, 40, 12}), op("ell", {530, 150, 40, 14})};
    L.sol = {sol("dig", 220, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Mind the Gap"; L.theme = "meadow"; L.tip = "A builder lays a bridge of twelve steps. Start right at the edge.";
    L.w = 640; L.count = 8; L.need = 6; L.rate = 1; L.time = 300; L.seed = 20; L.dir = 0;
    L.skills = {{"build", 4}};
    L.ex = 60; L.ey = 80; L.edir = 0; L.xx = 560; L.xy = 119;
    L.ops = {op("rect", {0, 120, 300, 60}), op("rect", {324, 120, 316, 60}), op("ell", {140, 122, 50, 6}), op("ell", {440, 122, 40, 5})};
    L.sol = {sol("build", 296, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Stand Firm"; L.theme = "meadow"; L.tip = "A blocker stands still and turns everyone around. The others will find the exit on the left.";
    L.w = 600; L.count = 10; L.need = 8; L.rate = 40; L.time = 300; L.seed = 37; L.dir = 0;
    L.skills = {{"block", 2}};
    L.ex = 300; L.ey = 70; L.edir = 0; L.xx = 60; L.xy = 119;
    L.ops = {op("rect", {0, 120, 420, 60}), op("ell", {200, 122, 60, 6}), op("rect", {0, 30, 14, 90})};
    L.sol = {sol("block", 340, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Bash On"; L.theme = "meadow"; L.tip = "A basher tunnels straight ahead until there is nothing left to bash.";
    L.w = 640; L.count = 10; L.need = 9; L.rate = 50; L.time = 300; L.seed = 54; L.dir = 0;
    L.skills = {{"bash", 2}};
    L.ex = 80; L.ey = 80; L.edir = 0; L.xx = 560; L.xy = 129;
    L.ops = {op("rect", {0, 130, 640, 50}), op("ell", {320, 130, 70, 50}), op("ell", {300, 95, 30, 20})};
    L.sol = {sol("bash", 240, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Over the Top"; L.theme = "meadow"; L.tip = "Climbers scale walls, floaters glide down from any height. Some need both.";
    L.w = 640; L.count = 10; L.need = 8; L.rate = 20; L.time = 300; L.seed = 71; L.dir = 0;
    L.skills = {{"climb", 10}, {"float", 10}};
    L.ex = 80; L.ey = 100; L.edir = 0; L.xx = 520; L.xy = 149;
    L.ops = {op("rect", {0, 150, 640, 30}), op("rect", {250, 50, 20, 100}), op("ell", {260, 50, 9, 5})};
    L.sol = {sol("climb", 150, 1, "walk", 10, 0, -1, 0, 0), sol("float", 150, 1, "walk", 10, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Miner's Path"; L.theme = "forest"; L.tip = "A miner digs down at a slant. Start early enough to reach the cave.";
    L.w = 640; L.count = 15; L.need = 13; L.rate = 50; L.time = 300; L.seed = 88; L.dir = 0;
    L.skills = {{"mine", 2}};
    L.ex = 60; L.ey = 40; L.edir = 0; L.xx = 480; L.xy = 159;
    L.ops = {op("rect", {0, 90, 640, 90}), op("rect", {380, 130, 200, 30}, "cut"), op("ell", {470, 132, 70, 10}, "cut"), op("ell", {200, 92, 60, 5})};
    L.sol = {sol("mine", 325, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Stairway Up"; L.theme = "forest"; L.tip = "One builder is not enough. Give the next job when the builder shrugs.";
    L.w = 600; L.count = 12; L.need = 10; L.rate = 30; L.time = 300; L.seed = 105; L.dir = 0;
    L.skills = {{"build", 6}};
    L.ex = 80; L.ey = 100; L.edir = 0; L.xx = 540; L.xy = 125;
    L.ops = {op("rect", {0, 150, 600, 30}), op("rect", {400, 126, 200, 24}), op("rect", {0, 50, 10, 100})};
    L.sol = {sol("build", 350, 1, "walk", 1, 0, -1, 0, 0), sol("build", 374, 0, "shrug", 1, 1, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Bombs Away"; L.theme = "forest"; L.tip = "Steel stops bashers. A bomber blasts earth – but not steel.";
    L.w = 640; L.count = 12; L.need = 10; L.rate = 50; L.time = 300; L.seed = 122; L.dir = 0;
    L.skills = {{"block", 2}, {"bomb", 2}};
    L.ex = 120; L.ey = 90; L.edir = 0; L.xx = 500; L.xy = 139;
    L.ops = {op("rect", {0, 140, 640, 40}), op("rect", {300, 60, 8, 80}), op("rect", {300, 128, 8, 3}, "steel"), op("rect", {292, 50, 24, 10}, "steel"), op("rect", {0, 40, 10, 100})};
    L.sol = {sol("block", 298, 1, "walk", 1, 0, -1, 0, 0), sol("bomb", 298, 0, "block", 1, 2, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Wet Feet"; L.theme = "forest"; L.tip = "Hold the crowd back while the bridge grows – and free them when it is done.";
    L.w = 700; L.count = 15; L.need = 12; L.rate = 1; L.time = 300; L.seed = 139; L.dir = 0;
    L.skills = {{"build", 4}, {"block", 1}, {"bomb", 1}};
    L.ex = 80; L.ey = 80; L.edir = 0; L.xx = 600; L.xy = 119;
    L.hazards = {{300, 150, 44, 30, "water"}};
    L.ops = {op("rect", {0, 120, 300, 60}), op("rect", {344, 120, 356, 60}), op("rect", {300, 165, 44, 15}), op("rect", {0, 40, 10, 80})};
    L.sol = {sol("build", 296, 1, "walk", 1, 0, -1, 0, 0), sol("block", 240, 1, "walk", 1, 0, -1, 0, 250), sol("build", 320, 0, "shrug", 1, 1, -1, 0, 0), sol("bomb", 240, 0, "block", 1, 3, -1, 0, 416)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Read the Arrows"; L.theme = "forest"; L.tip = "Stone with arrows only gives way in the direction they point.";
    L.w = 640; L.count = 15; L.need = 13; L.rate = 50; L.time = 300; L.seed = 156; L.dir = -1;
    L.skills = {{"build", 2}, {"bash", 2}};
    L.ex = 220; L.ey = 90; L.edir = 0; L.xx = 540; L.xy = 139;
    L.ops = {op("rect", {0, 140, 640, 40}), op("rect", {60, 60, 30, 80}, "right"), op("rect", {380, 60, 40, 80}, "right"), op("rect", {380, 132, 40, 8}, "steel"), op("rect", {0, 40, 10, 100})};
    L.sol = {sol("build", 358, 1, "walk", 1, 0, -1, 0, 0), sol("bash", 377, 1, "walk", 1, 2, 130, 1, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Crystal Floors"; L.theme = "caves"; L.tip = "";
    L.w = 520; L.count = 20; L.need = 15; L.rate = 50; L.time = 300; L.seed = 173; L.dir = 0;
    L.skills = {{"block", 1}, {"dig", 2}, {"float", 2}};
    L.ex = 80; L.ey = 20; L.edir = 0; L.xx = 160; L.xy = 149;
    L.ops = {op("rect", {0, 50, 520, 10}), op("rect", {0, 100, 520, 10}), op("rect", {0, 150, 520, 30}), op("rect", {420, 50, 26, 10}, "cut"), op("rect", {420, 100, 26, 10}, "cut"), op("rect", {0, 0, 10, 180}), op("rect", {510, 0, 10, 180}), op("ell", {300, 0, 120, 14})};
    L.sol = {sol("block", 400, 1, "walk", 1, 0, 49, 0, 0), sol("dig", 300, 0, "walk", 1, 0, 49, 0, 300)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Steel Floor"; L.theme = "caves"; L.tip = "";
    L.w = 620; L.count = 20; L.need = 16; L.rate = 60; L.time = 300; L.seed = 190; L.dir = 0;
    L.skills = {{"mine", 2}, {"dig", 2}};
    L.ex = 120; L.ey = 20; L.edir = 0; L.xx = 520; L.xy = 149;
    L.ops = {op("rect", {0, 60, 620, 120}), op("rect", {100, 70, 260, 8}, "steel"), op("rect", {400, 40, 10, 20}), op("rect", {420, 110, 170, 40}, "cut"), op("ell", {505, 112, 70, 10}, "cut"), op("rect", {0, 30, 20, 30})};
    L.sol = {sol("mine", 370, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Pillars"; L.theme = "caves"; L.tip = "";
    L.w = 800; L.count = 20; L.need = 16; L.rate = 50; L.time = 300; L.seed = 207; L.dir = 0;
    L.skills = {{"bash", 4}, {"build", 2}, {"climb", 2}};
    L.ex = 70; L.ey = 100; L.edir = 0; L.xx = 730; L.xy = 149;
    L.ops = {op("rect", {0, 150, 800, 30}), op("rect", {200, 90, 12, 60}), op("rect", {330, 90, 12, 60}), op("rect", {460, 90, 12, 60}), op("rect", {460, 140, 12, 10}, "steel"), op("rect", {590, 90, 12, 60}), op("rect", {0, 60, 10, 90}), op("ell", {400, 0, 400, 30})};
    L.sol = {sol("bash", 190, 1, "walk", 1, 0, -1, 0, 0), sol("bash", 320, 1, "walk", 1, 0, -1, 0, 0), sol("build", 432, 1, "walk", 1, 0, -1, 0, 0), sol("bash", 458, 1, "walk", 1, 2, 137, 1, 0), sol("bash", 580, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Lava Lakes"; L.theme = "caves"; L.tip = "";
    L.w = 760; L.count = 20; L.need = 17; L.rate = 30; L.time = 300; L.seed = 224; L.dir = 0;
    L.skills = {{"build", 6}, {"block", 1}, {"bomb", 1}};
    L.ex = 80; L.ey = 90; L.edir = 0; L.xx = 680; L.xy = 129;
    L.hazards = {{250, 150, 44, 30, "lava"}, {470, 150, 44, 30, "lava"}};
    L.ops = {op("rect", {0, 130, 760, 50}), op("rect", {250, 130, 44, 50}, "cut"), op("rect", {470, 130, 44, 50}, "cut"), op("rect", {250, 168, 44, 12}), op("rect", {470, 168, 44, 12}), op("rect", {0, 40, 10, 90}), op("ell", {380, 0, 380, 26})};
    L.sol = {sol("build", 246, 1, "walk", 1, 0, -1, 0, 0), sol("block", 200, 1, "walk", 1, 0, -1, 0, 200), sol("build", 270, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 466, 1, "walk", 1, 0, -1, 0, 0), sol("build", 490, 0, "shrug", 1, 1, -1, 0, 0), sol("bomb", 200, 0, "block", 1, 3, -1, 0, 640)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Tight Squeeze"; L.theme = "caves"; L.tip = "";
    L.w = 700; L.count = 20; L.need = 18; L.rate = 60; L.time = 300; L.seed = 241; L.dir = 0;
    L.skills = {{"bash", 2}, {"dig", 1}};
    L.ex = 60; L.ey = 108; L.edir = 0; L.xx = 520; L.xy = 164;
    L.ops = {op("rect", {0, 120, 700, 60}), op("rect", {0, 70, 700, 36}), op("rect", {40, 100, 40, 6}, "cut"), op("rect", {250, 106, 20, 14}), op("rect", {420, 106, 30, 14}), op("rect", {600, 60, 30, 120}, "cut"), op("rect", {450, 140, 140, 25}, "cut"), op("rect", {0, 100, 10, 20})};
    L.sol = {sol("bash", 245, 1, "walk", 1, 0, -1, 0, 0), sol("bash", 415, 1, "walk", 1, 0, -1, 0, 0), sol("dig", 520, 1, "walk", 1, 0, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Avalanche"; L.theme = "frost"; L.tip = "";
    L.w = 900; L.count = 30; L.need = 24; L.rate = 40; L.time = 420; L.seed = 258; L.dir = 0;
    L.skills = {{"mine", 2}, {"build", 5}, {"block", 1}, {"bomb", 1}};
    L.ex = 60; L.ey = 10; L.edir = 0; L.xx = 830; L.xy = 109;
    L.hazards = {{600, 140, 70, 40, "water"}};
    L.ops = {op("rect", {0, 40, 250, 140}), op("rect", {250, 110, 650, 70}), op("rect", {420, 102, 10, 8}, "steel"), op("rect", {600, 110, 70, 70}, "cut"), op("rect", {600, 168, 70, 12}), op("rect", {0, 0, 10, 40})};
    L.sol = {sol("mine", 200, 1, "walk", 1, 0, -1, 0, 0), sol("build", 404, 1, "walk", 1, 0, -1, 0, 0), sol("build", 596, 1, "walk", 1, 0, -1, 0, 0), sol("block", 540, 1, "walk", 1, 0, -1, 0, 740), sol("build", 620, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 644, 0, "shrug", 1, 1, -1, 0, 0), sol("bomb", 540, 0, "block", 1, 3, -1, 0, 1060)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Ice Bridge"; L.theme = "frost"; L.tip = "";
    L.w = 800; L.count = 25; L.need = 20; L.rate = 20; L.time = 420; L.seed = 275; L.dir = 0;
    L.skills = {{"build", 6}, {"block", 1}, {"bomb", 1}};
    L.ex = 100; L.ey = 60; L.edir = 0; L.xx = 700; L.xy = 109;
    L.ops = {op("rect", {0, 110, 300, 70}), op("rect", {390, 110, 410, 70}), op("ell", {345, 0, 70, 36}), op("rect", {0, 40, 10, 70})};
    L.sol = {sol("build", 296, 1, "walk", 1, 0, -1, 0, 0), sol("block", 240, 1, "walk", 1, 0, -1, 0, 230), sol("build", 320, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 344, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 368, 0, "shrug", 1, 1, -1, 0, 0), sol("bomb", 240, 0, "block", 1, 3, -1, 0, 640)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Frozen Fortress"; L.theme = "frost"; L.tip = "";
    L.w = 720; L.count = 20; L.need = 18; L.rate = 50; L.time = 300; L.seed = 292; L.dir = 0;
    L.skills = {{"build", 3}, {"bash", 2}};
    L.ex = 100; L.ey = 90; L.edir = 0; L.xx = 620; L.xy = 149;
    L.ops = {op("rect", {0, 150, 720, 30}), op("rect", {380, 30, 24, 120}, "steel"), op("rect", {380, 134, 24, 16}, "left"), op("rect", {380, 112, 24, 22}, "right"), op("rect", {360, 20, 64, 10}, "steel"), op("rect", {0, 40, 10, 110})};
    L.sol = {sol("build", 336, 1, "walk", 1, 0, -1, 0, 0), sol("build", 360, 0, "shrug", 1, 1, -1, 0, 0), sol("bash", 378, 1, "walk", 1, 1, 128, 1, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Glacier Leap"; L.theme = "frost"; L.tip = "";
    L.w = 760; L.count = 20; L.need = 16; L.rate = 30; L.time = 360; L.seed = 309; L.dir = 0;
    L.skills = {{"float", 18}, {"build", 2}};
    L.ex = 60; L.ey = 10; L.edir = 0; L.xx = 690; L.xy = 149;
    L.ops = {op("rect", {0, 40, 300, 140}), op("rect", {300, 150, 460, 30}), op("rect", {480, 140, 12, 10}, "steel"), op("rect", {486, 132, 12, 18}, "steel"), op("rect", {0, 0, 10, 40}), op("ell", {150, 42, 60, 6}), op("rect", {750, 100, 10, 50})};
    L.sol = {sol("float", 200, 1, "walk", 18, 0, -1, 0, 0), sol("build", 456, 1, "walk", 1, 0, -1, 0, 0), sol("build", 480, 0, "shrug", 1, 1, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
  {
    Level L;
    L.name = "Summit"; L.theme = "frost"; L.tip = "";
    L.w = 820; L.count = 20; L.need = 18; L.rate = 40; L.time = 480; L.seed = 326; L.dir = 0;
    L.skills = {{"build", 10}, {"climb", 4}};
    L.ex = 70; L.ey = 110; L.edir = 0; L.xx = 770; L.xy = 69;
    L.ops = {op("rect", {0, 160, 820, 20}), op("rect", {300, 130, 520, 30}), op("rect", {480, 100, 340, 30}), op("rect", {660, 70, 160, 30}), op("rect", {0, 60, 10, 100})};
    L.sol = {sol("build", 240, 1, "walk", 1, 0, -1, 0, 0), sol("build", 264, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 288, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 420, 1, "walk", 1, 0, -1, 0, 0), sol("build", 444, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 468, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 600, 1, "walk", 1, 0, -1, 0, 0), sol("build", 624, 0, "shrug", 1, 1, -1, 0, 0), sol("build", 648, 0, "shrug", 1, 1, -1, 0, 0)};
    LEVELS.push_back(std::move(L));
  }
}
}  // namespace ML
