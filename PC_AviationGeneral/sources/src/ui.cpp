// AVIATION GENERAL (native): title, briefing, campaign and help screens (counterpart of js/ui.js)
#include <cmath>
#include "audio.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace AG {
namespace I = Input;
using D::Button;
static const double W = U::W, H = U::H;
static bool hitB(const Button& b) { return I::mouse.x >= b.x && I::mouse.x <= b.x + b.w && I::mouse.y >= b.y && I::mouse.y <= b.y + b.h; }

// a menu: buttons, keyboard/gamepad focus, click handling
static void menu(int& focus, std::vector<Button>& items) {
  if (focus < 0 || focus >= (int)items.size()) focus = 0;
  int n = (int)items.size();
  if (I::hit("down")) focus = (focus + 1) % n;
  if (I::hit("up")) focus = (focus + n - 1) % n;
  if (I::mouse.moved) for (int k = 0; k < n; k++) if (hitB(items[k])) focus = k;
  if (I::mouse.released) { for (auto& b : items) if (hitB(b) && !b.disabled) { A::sfx("click"); auto on = b.on; on(); return; } }
  else if (I::hit("click") && !items[focus].disabled) { A::sfx("click"); auto on = items[focus].on; on(); }
}

// the title picture (H145M LKH and T-90M), darkened behind the other menus
static void picture(Canvas& c, double dim) {
  c.drawImage(D::title(), 0, 0, W, H);
  if (dim) { c.fillStyle(BLRgba32(14, 18, 22, (uint32_t)std::lround(dim * 255))); c.fillRect(0, 0, W, H); }
}
static void background(Canvas& c) { picture(c, 0.62); }

/* ---------------- the title screen ---------------- */
struct Title : ::State {
  int focus = 0;
  std::vector<Button> items;
  void enter(const Arg&) override { focus = 0; }
  void input(float) override {
    items.clear();
    std::string save = loadSave();
    double bx = W - 400;
    auto add = [&](const std::string& label, std::function<void()> on, bool disabled = false) { Button b; b.label = label; b.on = on; b.disabled = disabled; items.push_back(b); };
    if (!save.empty()) add("Continue battle", [save] { Arg a; a.load = save; Main::setState("play", a); });
    add("Tutorial: Operation Brückenkopf", [] { Arg a; a.scen = SCENARIOS[0]; Main::setState("briefing", a); });
    bool tut = Campaign::tutDone();
    add(tut ? "Campaigns" : "Campaigns (win the tutorial)", [] { Main::setState("armies"); }, !tut);
    add("How to play", [] { Arg a; a.back = "title"; Main::setState("help", a); });
    add("Database", [] { Arg a; a.back = "title"; Main::setState("database", a); });
    add(std::string("Sound: ") + (A::muted ? "off" : "on") + " (M)", [] { A::toggleMute(); });
    add("Quit", [] { Main::quit(); });  // native: the program can be left from the menu
    for (size_t k = 0; k < items.size(); k++) { auto& b = items[k]; b.x = bx; b.y = 188 + k * 36.0; b.w = 340; b.h = 31; b.size = 16; }
    menu(focus, items);
  }
  void draw(Canvas& c) override {
    picture(c, 0);
    Grad g = linear(0, 0, 0, 200); g.stop(0, "rgba(10,12,16,0.55)").stop(1, "rgba(10,12,16,0)");
    c.fillStyle(g); c.fillRect(0, 0, W, 200);
    c.fillStyle("rgba(10,12,16,0.35)"); c.fillRect(W - 420, 180, 380, items.size() * 36.0 + 10);
    c.shadow(BLRgba32(0, 0, 0, 179), 14);
    D::text(c, "AVIATION GENERAL", W / 2, 78, 64, "#ffd36a", Align::Center, 900, Family::Logo);
    D::text(c, "Hex Strategy · Combined Arms Warfare · 2031", W / 2, 136, 24, "#ffffff", Align::Center, 700);
    D::text(c, "Attack helicopters, air assault, air defence, mines and bridges", W / 2, 166, 18, "#e8edf2", Align::Center, 600);
    c.shadow(BLRgba32(0), 0);
    for (size_t k = 0; k < items.size(); k++) D::button(c, items[k], (int)k == focus);
    c.fillStyle("rgba(10,12,16,0.55)"); c.fillRect(0, H - 50, W, 50);
    D::text(c, "Mouse, keyboard or gamepad · F fullscreen · M sound", W / 2, H - 32, 15, "#c9d2da", Align::Center, 600);
    D::text(c, "CC-BY-SA 3.0 wagiminator.github.io", W / 2, H - 12, 12, "#9aa6b1", Align::Center, 600);
  }
};

/* ---------------- the briefing ---------------- */
struct Briefing : ::State {
  int focus = 0;
  const Scenario* sc = nullptr;
  std::vector<Button> items;
  AG::State* built = nullptr;
  void enter(const Arg& a) override {
    focus = 0;
    sc = a.scen ? a.scen : SCENARIOS[0];
    // build the battle now: the briefing shows its map, and the battle starts from it
    G::setup(*sc); D::renderMap(); built = G::S;
  }
  void back() {
    if (sc->campIndex >= 0) { Arg a; a.army = sc->campArmy; Main::setState("campaign", a); }
    else Main::setState("title");
  }
  void input(float) override {
    auto go = [this] {
      clearSave();
      if (G::S == built) { Arg a; a.keep = true; a.ready = true; Main::setState("play", a); }
      else { Arg a; a.scen = sc; Main::setState("play", a); }
    };
    items.clear();
    Button s; s.label = sc->tutorial ? "Start tutorial" : "Start battle"; s.x = W / 2 + 20; s.y = H - 90; s.w = 260; s.h = 46; s.on = go; items.push_back(s);
    Button b; b.label = "Back"; b.x = W / 2 - 280; b.y = H - 90; b.w = 260; b.h = 46; b.on = [this] { back(); }; items.push_back(b);
    if (I::hit("back")) { back(); return; }
    menu(focus, items);
  }
  void draw(Canvas& c) override {
    background(c);
    const std::string me = sc->player, en = sc->sides[1];
    bool att = sc->attacker == me;
    c.fillStyle("rgba(20,26,32,0.92)"); c.fillRect(120, 50, W - 240, H - 160);
    D::text(c, upper(sc->title), 160, 90, 32, "#ffd36a", Align::Left, 900, Family::Logo);
    const Nation &N1 = NATIONS.at(me), &N2 = NATIONS.at(en);
    D::text(c, N1.name + (att ? " attacks" : " defends") + " · " + std::to_string(sc->maxTurn) + " turns · " + std::to_string(sc->W) + " × " + std::to_string(sc->H) + " hexes · you command the " + N1.army + " against the " + N2.army, 160, 128, 17, "#9fc6e8", Align::Left, 700);
    double tw = W - 320;
    if (G::S == built && D::mapReady()) {
      const Img& m = D::mapSmall();
      double mw = 380, mh = std::min(300.0, (mw * m.img.height()) / m.img.width()), mx = W - 160 - mw, my = 150;
      c.drawImage(m, mx, my, mw, mh);
      c.strokeStyle("#5d6b78"); c.lineWidth(1); c.strokeRect(mx + 0.5, my + 0.5, mw - 1, mh - 1);
      // objectives on the small map
      double k = mw / D::worldW();
      for (int i : G::objectives()) {
        c.fillStyle(D::side(G::S->hex[i].obj->owner)); c.fillRect(mx + D::cx(i) * k - 5, my + D::cy(i) * k - 5, 10, 10);
        c.strokeStyle("#fff"); c.strokeRect(mx + D::cx(i) * k - 5, my + D::cy(i) * k - 5, 10, 10);
      }
      tw = mx - 30 - 160;
    }
    double y = 156;
    y += D::para(c, sc->briefing, 160, y, 17, tw, "#e8edf2", 1.33) + 12;
    D::text(c, "TIPS", 160, y + 10, 16, "#ffd36a", Align::Left, 700); y += 26;
    for (auto& h : sc->hints) y += D::para(c, "• " + h, 160, y, 15, tw, "#c7d3df", 1.28) + 2;
    for (size_t k = 0; k < items.size(); k++) D::button(c, items[k], (int)k == focus);
  }
};

/* ---------------- campaigns: choose an army, then a battle ---------------- */
static const std::map<std::string, std::string> HERO = {{"DE", "leo2a8"}, {"RU", "t90m"}, {"US", "m1e3"}, {"CN", "ztz100"}};
struct Armies : ::State {
  int focus = 0;
  std::vector<Button> items;
  void enter(const Arg&) override { focus = 0; }
  void input(float) override {
    items.clear();
    for (int k = 0; k < 4; k++) { Button b; b.army = Campaign::ARMIES[k]; b.x = 90 + k * 280.0; b.y = 170; b.w = 260; b.h = 330; std::string a = b.army; b.on = [a] { Arg g; g.army = a; Main::setState("campaign", g); }; items.push_back(b); }
    Button bk; bk.label = "Back"; bk.x = W / 2 - 130; bk.y = H - 90; bk.w = 260; bk.h = 46; bk.on = [] { Main::setState("title"); }; items.push_back(bk);
    if (I::hit("back")) { Main::setState("title"); return; }
    int n = (int)items.size();
    if (I::hit("right")) focus = (focus + 1) % n;
    if (I::hit("left")) focus = (focus + n - 1) % n;
    menu(focus, items);
  }
  void draw(Canvas& c) override {
    background(c);
    D::text(c, "CHOOSE YOUR ARMY", W / 2, 90, 34, "#ffd36a", Align::Center, 900, Family::Logo);
    D::text(c, "Each army fights its own campaign of ten battles – harder enemies on ever larger maps.", W / 2, 132, 18, "#e8edf2", Align::Center, 600);
    for (size_t k = 0; k < items.size(); k++) {
      auto& b = items[k];
      if (b.army.empty()) { D::button(c, b, (int)k == focus); continue; }
      const Nation& n = NATIONS.at(b.army);
      auto p = Campaign::army(b.army);
      bool f = (int)k == focus;
      c.fillStyle(f ? "rgba(36,46,58,0.96)" : "rgba(22,28,36,0.92)"); c.fillRect(b.x, b.y, b.w, b.h);
      c.fillStyle(n.col); c.fillRect(b.x, b.y, b.w, 6);
      c.strokeStyle(f ? "#ffd36a" : "#3a4652"); c.lineWidth(f ? 2 : 1); c.strokeRect(b.x + 0.5, b.y + 0.5, b.w - 1, b.h - 1);
      D::text(c, upper(n.name), b.x + b.w / 2, b.y + 36, 26, "#ffffff", Align::Center, 900, Family::Logo);
      D::text(c, n.army, b.x + b.w / 2, b.y + 64, 16, "#9fc6e8", Align::Center, 700);
      if (const Img* im = D::sprite(HERO.at(b.army))) {
        c.save(); c.fillStyle(D::rgba(n.col, 0.35)); c.beginPath(); c.ellipse(b.x + b.w / 2, b.y + 170, 100, 44, 0, 0, U::TAU); c.fill();
        c.drawImage(*im, b.x + b.w / 2 - 95, b.y + 80, 190, 190); c.restore();
      }
      D::text(c, "vs " + NATIONS.at(Campaign::enemy(b.army)).name, b.x + b.w / 2, b.y + 280, 16, "#c7d3df", Align::Center, 600);
      int done = std::min(Campaign::COUNT, p.next);
      D::text(c, done >= Campaign::COUNT ? "CAMPAIGN WON ★" : done ? "Battle " + std::to_string(done + 1) + " of " + std::to_string(Campaign::COUNT) + " next" : "Not started",
              b.x + b.w / 2, b.y + 306, 17, done >= Campaign::COUNT ? "#9fe08a" : "#ffd36a", Align::Center, 700);
    }
  }
};

struct CampaignScreen : ::State {
  int focus = 0;
  std::string army = "DE";
  std::vector<Button> items;
  void enter(const Arg& a) override { if (!a.army.empty()) army = a.army; focus = std::min(Campaign::COUNT - 1, Campaign::army(army).next); }
  void input(float) override {
    auto p = Campaign::army(army);
    items.clear();
    for (int k = 0; k < Campaign::COUNT; k++) {
      Button b; b.k = k; b.x = 150 + (k % 2) * 500.0; b.y = 150 + (k / 2) * 86.0; b.w = 480; b.h = 76; b.disabled = k > p.next;
      std::string a = army; b.on = [a, k] { Arg g; g.scen = Campaign::scenario(a, k); Main::setState("briefing", g); };
      items.push_back(b);
    }
    Button bk; bk.label = "Back"; bk.x = W / 2 - 130; bk.y = H - 80; bk.w = 260; bk.h = 46; bk.on = [] { Main::setState("armies"); }; items.push_back(bk);
    if (I::hit("back")) { Main::setState("armies"); return; }
    menu(focus, items);
  }
  void draw(Canvas& c) override {
    background(c);
    const Nation& n = NATIONS.at(army);
    auto p = Campaign::army(army);
    D::text(c, upper(n.name) + " CAMPAIGN", W / 2, 80, 34, "#ffd36a", Align::Center, 900, Family::Logo);
    D::text(c, "The " + n.army + " against the " + NATIONS.at(Campaign::enemy(army)).army + " · win a battle to open the next · prestige carries over", W / 2, 120, 17, "#e8edf2", Align::Center, 600);
    for (size_t k = 0; k < items.size(); k++) {
      auto& b = items[k];
      if (b.k < 0) { D::button(c, b, (int)k == focus); continue; }
      const auto& bt = Campaign::battle(army, b.k);
      bool won = b.k < p.next, open = b.k <= p.next, f = (int)k == focus;
      c.fillStyle(!open ? "rgba(18,22,28,0.85)" : f ? "rgba(40,52,64,0.96)" : "rgba(24,30,38,0.94)"); c.fillRect(b.x, b.y, b.w, b.h);
      c.fillStyle(won ? "#9fe08a" : open ? n.col.c_str() : "#3a4048"); c.fillRect(b.x, b.y, 6, b.h);
      if (f && open) { c.strokeStyle("#ffd36a"); c.lineWidth(2); c.strokeRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2); }
      D::text(c, std::to_string(b.k + 1) + ". " + bt.title, b.x + 22, b.y + 26, 22, open ? "#ffffff" : "#68717b", Align::Left, 700);
      int pts = Campaign::points(b.k);
      std::string dots; for (int i = 0; i < 5; i++) dots += i < pts ? "●" : "○";
      D::text(c, std::string(bt.attack ? "Attack" : "Defence") + " · " + std::to_string(Campaign::mapW(b.k)) + " × " + std::to_string(Campaign::mapH(b.k)) + " hexes · difficulty " + dots,
              b.x + 22, b.y + 56, 15, open ? "#9fc6e8" : "#5a636c", Align::Left, 600);
      D::text(c, won ? "WON ✓" : open ? "NEXT ▶" : "LOCKED", b.x + b.w - 16, b.y + 26, 16, won ? "#9fe08a" : open ? "#ffd36a" : "#5a636c", Align::Right, 700);
    }
  }
};

/* ---------------- how to play ---------------- */
// Two sentences of the browser version contradicted the rules and are corrected here: helicopters have their full
// range into forests and towns (not two hexes), and each army fights ten battles (not eight).
static const std::vector<std::pair<std::string, std::string>> HELP = {
    {"Your turn", "Select a unit and click a lit hex to move it, or a red ring to attack. Each ground unit moves once and then may fire; it cannot move after firing. Press E or the button to end the turn, N to jump to the next unit with something to do. Units that stay put dig in a little each turn; infantry can also choose Dig in: no move or fire that turn, but two levels deeper (more defence) until it moves again."},
    {"Go · Slow Go · No Go", "Every hex is Go, Slow Go (costs two points) or No Go for each kind of running gear: tracked, wheeled or on foot. Forests are No Go for tracked vehicles except along a road. Roads are faster. Rivers are No Go except at bridges, at the ford, for amphibious vehicles, or for infantry who swim across with their whole move. Press G to colour the map for the selected unit."},
    {"Sight and range", "Forests, towns and higher ground block the view; from a hill you see one hex further. Units in forests and towns are only seen from next door or when they fire. In close terrain all direct fire from the ground is at one hex; helicopters keep their full range. Artillery needs another unit to spot its target. Press V to see what the selected unit sees."},
    {"Reconnaissance", "Reconnaissance vehicles are fast (10 hexes on wheels) and, like helicopters and UAVs, may move in several steps until their move is used up; firing or contact with an enemy next to them ends it. They see five hexes and move under cover: the enemy only spots them from two hexes away (UAVs and helicopters from three), unless they fire. Reconnaissance UAVs fly high over everything; every five turns each side receives a new one, which enters at its own map edge."},
    {"Helicopters", "Helicopters fly over everything, may move, fire and then fly on with the rest of their move, and use one fuel per hex. To fire, a helicopter pops up over the trees: it sees over forests and villages in between and has its full range into forests and towns, but air defence sees it better then. The Tiger also carries Stinger missiles (range 3) against enemy helicopters and drones and fires them back when one comes close. Land next to or on a FARP to refuel, rearm and repair – they then sit on the ground until your next turn, open to artillery and drones. Out of fuel means an emergency landing. The LKH carries one quad launcher with Spike ER2 on each side: it fires at anything a friendly unit spots, without its own line of sight. At a FARP it can swap to rockets and a 20 mm gun against soft targets. A red, struck-through crosshair marks a helicopter that has already fired this turn. The flight route goes around known air defence where the move allows it. A FARP that has moved is setting up for the rest of the turn and serves no helicopter until your next turn."},
    {"Air defence", "Skyranger, IRIS-T, Pantsir, Tor and infantry with MANPADS fire on every aircraft and drone that flies, lands or attacks within their reach – but only if they can see it. Fly low behind hills and forests. Press T to show the reach of the enemy air defence you know about; the flight path turns orange or red where it is in danger."},
    {"Air assault and parachutes", "A transport helicopter (NH90, Mi-8, Black Hawk, Z-20) picks up infantry or engineers from its own or a neighbouring hex, flies them and lands them on open ground or a road. A hot landing zone costs strength. Paratroopers (Fallschirmjäger, VDV, 82nd Airborne, PLA airborne) wait under SPECIALS in many battles and jump from a transport aircraft (A400M, Il-76, C-17, Y-20); air defence on the flight path fires at the aircraft, and the wind may scatter the jump."},
    {"Long range attack UAV", "Also under SPECIALS: once per turn the one-way attack drones strike any enemy you have reconnoitred, anywhere on the map. They take off from your map edge and fly around known air defence where they can; air defence they cannot avoid shoots some of them down – each system fires one salvo and downs at most 5 drones, so a swarm can saturate a single system. Every turn a fresh flight of 10 drones is ready again."},
    {"Mines and bridges", "Engineers and minelayers lay hidden minefields next to them; MARS II and ISDM scatter mines several hexes away that everyone can see and that last four turns. Reconnaissance, engineers and UAVs find mines nearby. The Kodiak clears a minefield in two steps (first a lane), engineers breach a lane. The Leguan lays an assault bridge over a river hex and can recover it. Engineers can blow bridges – the enemy will."},
    {"Winning", "The attacker must take all objectives (flags) before the last turn; the defender wins by holding at least one. Win the tutorial to unlock the campaigns: Germany, Russia, the USA and China each fight ten battles on growing maps. The battle also ends when one side has no ground forces left. Prestige comes from hits and captured objectives and pays for reinforcements and Spike ER2. The game saves itself at the start of each of your turns. The Database (title menu and Esc menu) shows every system with its ranges and how to play it."},
};
struct Help : ::State {
  std::string back = "title";
  int page = 0, focus = 0;
  struct Sec { std::string h, t; double x, y, w; };
  std::vector<std::vector<Sec>> pages;
  std::vector<Button> items;
  void enter(const Arg& a) override { back = a.back.empty() ? "title" : a.back; page = 0; pages.clear(); }
  // the sections flow into two columns and on to further pages as far as they need
  void layout(Canvas& c) {
    if (!pages.empty()) return;
    double colW = (W - 240) / 2, top = 92, bottom = H - 104;
    pages.assign(1, {});
    int col = 0; double y = top;
    for (auto& [h, t] : HELP) {
      double hgt = 22 + D::wrap(c, t, 14, colW).size() * 14 * 1.24 + 10;
      if (y + hgt > bottom && y > top) { col++; y = top; if (col > 1) { pages.push_back({}); col = 0; } }
      pages.back().push_back({h, t, col ? 140 + colW : 100, y, colW});
      y += hgt;
    }
  }
  void close() { Arg a; a.keep = back == "play"; Main::setState(back, a); }
  void input(float) override {
    int n = pages.empty() ? 1 : (int)pages.size();
    auto turn = [this, n](int d, bool snd) { int p = std::max(0, std::min(n - 1, page + d)); if (p != page) { page = p; if (snd) A::sfx("click"); } };
    items.clear();
    Button b; b.label = back == "play" ? "Back to the battle" : "Back"; b.x = W / 2 - 150; b.y = H - 70; b.w = 300; b.h = 44; b.on = [this] { close(); }; items.push_back(b);
    if (n > 1) {
      Button p; p.label = "◀ Previous"; p.x = W / 2 - 340; p.y = H - 70; p.w = 170; p.h = 44; p.disabled = page == 0; p.on = [turn] { turn(-1, false); }; items.push_back(p);
      Button q; q.label = "Next ▶"; q.x = W / 2 + 170; q.y = H - 70; q.w = 170; q.h = 44; q.disabled = page == n - 1; q.on = [turn] { turn(1, false); }; items.push_back(q);
      if (I::hit("right")) turn(1, true);
      if (I::hit("left")) turn(-1, true);
    }
    if (I::hit("back")) { close(); return; }
    menu(focus, items);
  }
  void draw(Canvas& c) override {
    background(c);
    c.fillStyle("rgba(20,26,32,0.94)"); c.fillRect(70, 30, W - 140, H - 120);
    D::text(c, "HOW TO PLAY", 100, 62, 28, "#ffd36a", Align::Left, 900, Family::Logo);
    layout(c);
    if (pages.size() > 1) D::text(c, "Page " + std::to_string(page + 1) + " of " + std::to_string(pages.size()) + "  ·  ← → turn the page", W - 100, 62, 14, D::C::dim, Align::Right, 600);
    for (auto& s : pages[std::min(page, (int)pages.size() - 1)]) {
      D::text(c, s.h, s.x, s.y + 10, 18, "#9fc6e8", Align::Left, 700);
      D::para(c, s.t, s.x, s.y + 22, 14, s.w, "#dfe6ec", 1.24);
    }
    for (size_t k = 0; k < items.size(); k++) D::button(c, items[k], (int)k == focus);
  }
};

void initUI() {
  registerState("title", new Title());
  registerState("briefing", new Briefing());
  registerState("armies", new Armies());
  registerState("campaign", new CampaignScreen());
  registerState("help", new Help());
}
}  // namespace AG
