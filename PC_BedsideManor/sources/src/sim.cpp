// BEDSIDE MANOR (native): the hospital – data, map, walls and rooms, paths, patients, staff, money, reputation, events
// (counterpart of js/data.js and js/sim.js; the comments are the browser version's)
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <unordered_map>
#include "core.h"

namespace BM {
namespace Sim {
const char* MONTHS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

/* ---------- data (js/data.js) ---------- */
std::map<std::string, ObjDef> OBJ;
std::map<std::string, RoomDef> ROOMS;
std::map<std::string, Disease> DIS;
std::map<std::string, StaffDef> STAFF;
std::vector<std::string> CORRIDOR = {"reception", "bench", "drinks", "cooler", "plant", "bin", "magazines", "radiator", "extinguisher"};
std::vector<std::string> EQUIP = {"cabinet", "bookshelf", "screen", "basin", "medcab", "armchair", "sofa", "table", "coffee", "cubicle", "handbasin"};
std::vector<std::string> ROOM_ORDER = {"gp", "exam", "scope", "pharmacy", "psych", "sunlamp", "shrinker", "toilets", "staff", "research"};
std::vector<std::string> DIS_ORDER = {"raincloud", "bulbnose", "polkapox", "echoears", "jellyknees", "statichair", "disco", "mirror", "grumble", "teaspoon", "foggy", "honker"};
std::vector<std::string> CATCHING = {"polkapox", "echoears", "statichair", "grumble"};
std::vector<std::string> PATIENT_SPRITES = {"pat0", "pat1", "pat2", "pat3", "pat4", "pat5", "pat6", "pat7", "pat8", "pat9"};
std::vector<std::string> VIPS = {"Sir Reginald Pumphrey", "Lady Arabella Fothergill", "The Mayor of Wobbling", "Professor Ignatius Bunce", "Dame Prudence Willoughby", "Councillor Horace Tibbs"};
std::map<std::string, double> RESEARCH = {{"scope", 18}, {"sunlamp", 22}, {"shrinker", 26}, {"psych", 16}};
const double IMPROVE = 24;
std::vector<Level> LEVELS;
std::map<std::string, Diff> DIFF = {
  {"easy", {"easy", "Easy", 1.3, 1.3, 0.85, 0.9, 1.2}},
  {"normal", {"normal", "Normal", 1, 1, 1, 1, 1}},
  {"hard", {"hard", "Hard", 0.8, 0.8, 1.15, 1.12, 0.85}},
};
std::vector<std::pair<std::string, std::string>> PA = {
  {"welcome", "Welcome to Bedside Manor. Please mind the doctors."},
  {"needGP", "Patients are waiting. Is there a doctor in the house?"},
  {"needRecep", "Would a receptionist please report to the front desk."},
  {"needRoom", "A patient needs a room we do not have."},
  {"breakdown", "A machine has broken down. Handyman, please."},
  {"queue", "Thank you for waiting. And waiting. And waiting."},
  {"cured", "Another patient leaves in perfect health."},
  {"litter", "Please do not feed the floor."},
  {"vip", "Attention: we have a very important visitor."},
  {"month", "The monthly accounts are ready."},
  {"emergency", "Emergency! Emergency! Patients arriving at the front door."},
  {"epidemic", "Would all staff please wash their hands. Twice."},
  {"quake", "Please remain calm. The building is just a little nervous."},
  {"raise", "A member of staff would like a word about money."},
};
std::string paText(const std::string& key) { for (auto& p : PA) if (p.first == key) return p.second; return ""; }
static const std::vector<std::string> FIRST_F = {"Ada", "Cora", "Edna", "Gwen", "Iris", "Kitty", "Mabel", "Olive", "Queenie", "Sybil", "Ursula", "Winnie", "Yolanda", "Dot", "Hattie", "Peggy", "Rosalind", "Bunty"};
static const std::vector<std::string> FIRST_M = {"Basil", "Dexter", "Felix", "Hector", "Jasper", "Lionel", "Nigel", "Percy", "Rupert", "Theo", "Vernon", "Xander", "Zeb", "Cyril", "Monty", "Reggie", "Wilf", "Ambrose"};
static const std::set<std::string> FEMALE = {"doc2", "doc4", "nurse1", "nurse3", "recep", "handy2", "pat1", "pat3", "pat5", "pat6", "pat8"};
static const std::vector<std::string> LAST = {"Pockett", "Fumble", "Bandage", "Snodgrass", "Wobble", "Pillbury", "Plaster", "Sneezby", "Quill", "Murmur", "Splint", "Pottle", "Hiccup", "Bramble", "Tweedle", "Gauze", "Muddle", "Crumpet", "Fizzwick", "Noodle"};
bool female(const std::string& spr) { return FEMALE.count(spr) > 0; }

bool ObjDef::flag(const std::string& f) const {
  return f == "tidy" ? tidy : f == "smart" ? smart : f == "cosy" ? cosy : f == "clean" ? clean : f == "perk" ? perk : f == "machine" ? machine : false;
}

const char* SB_SIZES[4] = {"Small", "Medium", "Large", "Huge"};
static const MapDef SB_MAP[4] = {{34, 28, {5, 5, 24, 18}, 16}, {40, 32, {5, 5, 30, 21}, 19}, {44, 36, {5, 5, 34, 25}, 21}, {52, 42, {5, 5, 42, 31}, 25}};
static const double SB_CROWD[4] = {40, 50, 60, 75};
const double SB_MONEY[5] = {25000, 50000, 100000, 250000, 1000000}, SB_REP[4] = {100, 300, 500, 800}, SB_RATE[4] = {0.6, 1, 1.5, 2.2};
static const double OFTEN[4][4] = {{0, 90, 50, 28}, {0, 150, 90, 50}, {0, 120, 75, 40}, {0, 150, 95, 55}};  // emergency, vip, epidemic, quake
static const std::vector<std::pair<std::string, double>> SB_UNLOCK = {{"polkapox", 0}, {"echoears", 0}, {"grumble", 6}, {"jellyknees", 12}, {"statichair", 18}, {"disco", 24}, {"teaspoon", 32}, {"mirror", 40}, {"foggy", 50}, {"raincloud", 58}, {"bulbnose", 68}, {"honker", 80}};

void initData() {
  if (!OBJ.empty()) return;
  auto add = [](ObjDef d) { OBJ[d.key] = d; };
  auto o = [](const char* key, const char* name, const char* spr, int fw, int fh, double cost = 0) { ObjDef d; d.key = key; d.name = name; d.spr = spr; d.fw = fw; d.fh = fh; d.cost = cost; return d; };
  auto use = [](double a, double b, const char* pose) { Use u; u.has = true; u.a = a; u.b = b; u.pose = pose; return u; };
  /* fw x fh: footprint facing +j (front towards the lower left); turned objects swap it and face +i.
     use: where people stand or sit, relative to the object in its unturned direction ([di, dj], pose).
       "p" patient, "s" staff; pose "stand", "sit", "lie", "in" (inside a machine, hidden behind it) */
  // corridor
  // the counter is drawn facing the viewer, so it stands on a 2 x 2 square: receptionist at the back corner, patients at the front corner
  { auto d = o("reception", "Reception Desk", "reception", 3, 3, 1000); d.corridor = true; d.s = use(-1, -1, "stand"); d.p = use(2.6, 2.6, "stand"); d.hasStaffDraw = true; d.staffDraw[0] = 1.45; d.staffDraw[1] = 1.45; d.info = "Patients register here. Needs a receptionist."; add(d); }
  { auto d = o("bench", "Bench", "bench", 2, 1, 80); d.corridor = d.inRooms = true; d.seats = {{0.17, 0.5}, {0.5, 0.5}, {0.83, 0.5}}; d.seatPx = {{-49, -57.5}, {-21, -47.5}, {6, -36.5}}; d.info = "Waiting patients sit here."; add(d); }
  { auto d = o("drinks", "Drinks Machine", "drinks", 1, 1, 300); d.corridor = true; d.p = use(0, 1, "stand"); d.price = 20; d.info = "Thirsty patients buy a can – $20 a drink."; add(d); }
  { auto d = o("cooler", "Water Cooler", "cooler", 1, 1, 150); d.corridor = d.inRooms = true; d.p = use(0, 1, "stand"); d.info = "Free water for thirsty patients."; add(d); }
  { auto d = o("plant", "Plant", "plant", 1, 1, 50); d.corridor = d.inRooms = true; d.plant = true; d.info = "Cheers people up. The handyman waters it."; add(d); }
  { auto d = o("bin", "Bin", "bin", 1, 1, 40); d.corridor = d.inRooms = true; d.bin = true; d.info = "Patients throw their cans in here."; add(d); }
  { auto d = o("magazines", "Magazine Rack", "magazines", 1, 1, 60); d.corridor = d.inRooms = true; d.fun = true; d.info = "Less boredom in the waiting area."; add(d); }
  { auto d = o("radiator", "Radiator", "radiator", 1, 1, 100); d.corridor = d.inRooms = true; d.warm = true; d.info = "Keeps the corridor cosy."; add(d); }
  { auto d = o("extinguisher", "Fire Extinguisher", "extinguisher", 1, 1, 30); d.corridor = d.inRooms = true; d.info = "Safety first. Pure decoration."; add(d); }
  // rooms
  { auto d = o("gpdesk", "Desk", "gpdesk", 2, 1); d.chair = "chair_doc"; d.s = use(0.5, -1, "sit"); d.p = use(0.5, 1, "stand"); add(d); }
  { auto d = o("cabinet", "Filing Cabinet", "cabinet", 1, 1, 150); d.rooms = {"gp", "exam", "scope", "psych"}; d.tidy = true; d.info = "Tidy notes: treatments here go a little faster."; add(d); }
  { auto d = o("bookshelf", "Bookshelf", "bookshelf", 1, 1, 120); d.rooms = {"gp", "exam", "scope", "psych", "staff"}; d.smart = true; d.info = "Reference books: a little more certainty in every diagnosis."; add(d); }
  { auto d = o("couch", "Examination Couch", "couch", 2, 1); d.hasSitPx = true; d.sitPx[0] = -9; d.sitPx[1] = -53; d.hasLiePx = true; d.liePx[0] = -17; d.liePx[1] = -74; d.lieRot = 6.5; d.p = use(0.5, 0, "lie"); d.s = use(0.5, 1, "stand"); add(d); }
  { auto d = o("screen", "Privacy Screen", "screen", 2, 1, 90); d.rooms = {"gp", "exam", "scope", "pharmacy", "toilets"}; d.cosy = true; d.info = "Patients feel more at ease in this room."; add(d); }
  { auto d = o("basin", "Wash Basin", "basin", 1, 1, 200); d.rooms = {"gp", "exam", "scope", "pharmacy", "psych", "sunlamp", "shrinker"}; d.clean = true; d.info = "Clean hands: treatments here succeed a little more often."; add(d); }
  { auto d = o("scanner", "Brain-o-Scope", "scanner", 2, 2); d.hasSitPx = true; d.sitPx[0] = 6; d.sitPx[1] = -33; d.machine = true; d.p = use(0.5, 0.5, "in"); d.s = use(2, 0.5, "stand"); add(d); }
  { auto d = o("counter", "Pharmacy Counter", "counter", 2, 1); d.s = use(-1, 0.1, "stand"); d.p = use(0.5, 1, "stand"); add(d); }
  { auto d = o("medcab", "Medicine Cabinet", "medcab", 1, 1, 250); d.rooms = {"pharmacy", "gp"}; d.clean = true; d.info = "Well stocked: treatments here succeed a little more often."; add(d); }
  { auto d = o("chaise", "Chaise Longue", "chaise", 2, 1); d.hasSitPx = true; d.sitPx[0] = -10; d.sitPx[1] = -43; d.hasLiePx = true; d.liePx[0] = -23; d.liePx[1] = -49; d.p = use(0.5, 0, "lie"); add(d); }
  { auto d = o("armchair", "Armchair", "armchair", 1, 1, 200); d.rooms = {"staff", "psych"}; d.s = use(0, 0, "sit"); d.seats = {{0.5, 0.5}}; d.seatPx = {{-1, -27}}; d.hasSitPx = true; d.sitPx[0] = -1; d.sitPx[1] = -27; d.info = "One more comfy seat for tired staff."; add(d); }
  { auto d = o("sunlamp", "Sunlamp", "sunlamp", 2, 2); d.hasSitPx = true; d.sitPx[0] = 45; d.sitPx[1] = -44; d.inScale = 0.84; d.inTop = 46; d.machine = true; d.p = use(0.5, 0.5, "in"); d.s = use(2, 0.5, "stand"); add(d); }
  { auto d = o("shrinker", "Snoot Shrinker", "shrinker", 2, 2); d.hasSitPx = true; d.sitPx[0] = 1; d.sitPx[1] = -45; d.machine = true; d.p = use(0.5, 0.5, "in"); d.s = use(2, 0.5, "stand"); add(d); }
  { auto d = o("cubicle", "Toilet Cubicle", "cubicle", 1, 1, 300); d.rooms = {"toilets"}; d.info = "One more cubicle: shorter queues for the loo."; d.p = use(0, 0, "in"); add(d); }
  { auto d = o("handbasin", "Hand Basin", "handbasin", 1, 1, 150); d.rooms = {"toilets"}; d.cosy = true; d.info = "Patients leave the loo a little happier."; d.p = use(0, 1, "stand"); add(d); }
  { auto d = o("sofa", "Sofa", "sofa", 2, 1, 350); d.rooms = {"staff"}; d.s = use(0.5, 0, "sit"); d.seats = {{0.25, 0.5}, {0.75, 0.5}}; d.seatPx = {{-22.9, -43.1}, {-2.7, -33.8}}; d.info = "Two more seats for tired staff."; add(d); }
  { auto d = o("coffee", "Coffee Bar", "coffee", 1, 1, 300); d.rooms = {"staff"}; d.perk = true; d.info = "Staff recover faster after a coffee."; d.s = use(0, 1, "stand"); add(d); }
  { auto d = o("table", "Table & Chairs", "table", 2, 2, 180); d.rooms = {"staff"}; d.cosy = true; d.info = "A nice spot for a break: staff recover a little faster."; add(d); }

  /* rooms – items: what the room gets, in order of importance; "main" is the object a patient uses.
     need: what the player has to put in before the room opens (included in the price).
     staff: who works there; kind: diag (adds to the diagnosis), cure, gp, need (toilets), rest (staff room) */
  auto room = [](RoomDef r) { ROOMS[r.key] = r; };
  room({"gp", "GP's Office", "GP's Office", 2500, 4, 4, "doctor", false, "gp", 0, 2, "#cfe3d8", 4, false, {"gpdesk", "cabinet", "bookshelf"}, "gpdesk", {"gpdesk", "cabinet"}, "The first stop: the doctor finds out what is wrong and sends patients on."});
  room({"exam", "Examination Room", "Examination", 2000, 4, 4, "doctor", false, "diag", 0.32, 1, "#d7e6f2", 4, false, {"couch", "screen", "basin"}, "couch", {"couch", "screen"}, "A thorough check-up – the diagnosis gets more certain."});
  room({"scope", "Brain-o-Scope", "Brain-o-Scope", 6000, 5, 5, "doctor", false, "diag", 0.55, 1, "#e6dcf2", 6, true, {"scanner", "cabinet"}, "scanner", {"scanner"}, "Looks right inside the head. A big step towards the diagnosis."});
  room({"pharmacy", "Pharmacy", "Pharmacy", 3500, 4, 4, "nurse", false, "cure", 0, 1, "#f2e6cf", 3, false, {"counter", "medcab"}, "counter", {"counter"}, "Pills, syrups and drops. Cures four diseases."});
  room({"psych", "Psychiatry", "Psychiatry", 4000, 5, 4, "doctor", true, "cure", 0, 3, "#ead6e4", 8, false, {"chaise", "armchair", "bookshelf"}, "chaise", {"chaise", "armchair"}, "Talks people out of strange ideas. Needs a doctor trained in psychiatry."});
  room({"sunlamp", "Sunlamp Studio", "Sunlamp", 5000, 5, 5, "doctor", false, "cure", 0, 2, "#fbeec4", 6, true, {"sunlamp", "cabinet"}, "sunlamp", {"sunlamp"}, "Blasts away personal rain clouds with pure sunshine."});
  room({"shrinker", "Snoot Shrinker", "Snoot Shrinker", 6500, 5, 5, "doctor", false, "cure", 0, 1, "#d6eef0", 6, true, {"shrinker", "cabinet"}, "shrinker", {"shrinker"}, "Squeezes oversized noses back to normal. Mostly painless."});
  room({"toilets", "Toilets", "Toilets", 1500, 3, 4, "", false, "need", 0, 4, "#d8f0e6", 3, false, {"cubicle*", "handbasin"}, "cubicle", {"cubicle", "cubicle", "handbasin"}, "Everybody has to go sometime."});
  room({"staff", "Staff Room", "Staff Room", 2000, 4, 4, "", false, "rest", 0, 3, "#f0dccc", 0, false, {"sofa", "coffee", "table"}, "sofa", {"sofa"}, "Tired staff put their feet up here."});
  room({"research", "Research Lab", "Research", 5000, 4, 4, "doctor", false, "research", 0, 2, "#dfe6cf", 0, false, {"gpdesk", "bookshelf", "cabinet"}, "gpdesk", {"gpdesk", "bookshelf"}, "A doctor works out new rooms and better treatments here. The cleverer the doctor, the faster it goes."});

  auto dis = [](Disease d) { DIS[d.key] = d; };
  dis({"raincloud", "Personal Raincloud", "sunlamp", 1200, 0.45, "cloud", "A small, very personal rain cloud follows the patient everywhere. Umbrellas only make it sulk."});
  dis({"bulbnose", "Bulb Nose", "shrinker", 1500, 0.4, "nose", "The nose has swollen to the size of a pear and glows in the dark. Handy, but embarrassing."});
  dis({"polkapox", "Polka Pox", "pharmacy", 700, 0.25, "dots", "Bright green polka dots all over. Not contagious, just loud."});
  dis({"echoears", "Echo Ears", "pharmacy", 600, 0.35, "rings", "Everything is heard twice. Everything is heard twice. Drops quieten the echo."});
  dis({"jellyknees", "Jelly Knees", "pharmacy", 650, 0.3, "wobble", "The knees have turned to jelly. The patient wobbles like a pudding on a train."});
  dis({"statichair", "Static Hair", "pharmacy", 700, 0.3, "spark", "Hair stands on end and crackles. Shaking hands is not recommended."});
  dis({"disco", "Disco Fever", "psych", 1100, 0.5, "note", "The patient cannot stop dancing. The music is only in their head."});
  dis({"mirror", "Mirror Mania", "psych", 1000, 0.55, "mirror", "Utterly fascinated by their own reflection. Has not looked away since Tuesday."});
  dis({"grumble", "Grumble Tummy", "pharmacy", 650, 0.3, "note", "The stomach growls like a small dog. Lately it has started to answer back."});
  dis({"teaspoon", "Teaspoon Syndrome", "psych", 1050, 0.5, "spoon", "Firmly believes they are a teaspoon and refuses to be put away in a drawer."});
  dis({"foggy", "Foggy Noggin", "sunlamp", 1250, 0.45, "fog", "A thick grey fog hangs around the head. Thoughts wander off into it and get lost."});
  dis({"honker", "Honking Hooter", "shrinker", 1400, 0.4, "nose", "The nose has grown to twice its size and honks like a goose at every sneeze."});

  STAFF["doctor"] = {"doctor", "Doctor", {"doc1", "doc2", "doc3", "doc4"}, {900, 2300}, 2.2};
  STAFF["nurse"] = {"nurse", "Nurse", {"nurse1", "nurse2", "nurse3", "nurse4"}, {600, 1100}, 2.2};
  STAFF["handyman"] = {"handyman", "Handyman", {"handy", "handy2"}, {450, 600}, 2.0};
  STAFF["receptionist"] = {"receptionist", "Receptionist", {"recep", "recep2"}, {400, 550}, 2.0};

  /* the levels – rooms: what can be built; locked: rooms that need research first; events: how often (in days) things
     happen, 0 = never; maxCollapse: the hospital closes when more patients than this collapse */
  Level a;
  a.name = "Little Mumbling"; a.money = 50000; a.rep = 300; a.months = 12; a.loanMax = 30000; a.maxCollapse = 30;
  a.map = {34, 28, {5, 5, 24, 18}, 16}; a.goalCured = 130; a.goalRep = 600; a.goalMoney = 110000;
  a.rooms = {"gp", "exam", "scope", "pharmacy", "psych", "sunlamp", "shrinker", "toilets", "staff"};
  a.diseases = {"raincloud", "bulbnose", "polkapox", "echoears", "jellyknees", "statichair", "disco", "mirror"};
  // the day each ailment first turns up: the simple ones first, the ones that need special rooms later
  a.unlock = {{"polkapox", 0}, {"echoears", 0}, {"jellyknees", 8}, {"statichair", 14}, {"disco", 24}, {"mirror", 34}, {"raincloud", 44}, {"bulbnose", 60}};
  a.events = {75, 110, 0, 0, false};
  a.intro = "Welcome to Little Mumbling Cottage Hospital! The village is full of strange ailments and the old manor stands empty. Build a reception and a GP's office first, hire a receptionist and a doctor – then the patients can come.";
  LEVELS.push_back(a);
  Level b;
  b.name = "Upper Wobbling"; b.money = 45000; b.rep = 300; b.months = 12; b.loanMax = 40000; b.maxCollapse = 25;
  b.map = {40, 32, {5, 5, 30, 21}, 19}; b.goalCured = 180; b.goalRep = 650; b.goalMoney = 120000;
  b.rooms = ROOM_ORDER; b.locked = {"scope", "sunlamp"};
  b.diseases = {"raincloud", "bulbnose", "polkapox", "echoears", "jellyknees", "statichair", "disco", "mirror", "grumble", "teaspoon", "foggy"};
  b.unlock = {{"polkapox", 0}, {"grumble", 0}, {"echoears", 6}, {"jellyknees", 12}, {"disco", 20}, {"statichair", 26}, {"teaspoon", 34}, {"bulbnose", 44}, {"mirror", 52}, {"raincloud", 64}, {"foggy", 80}};
  b.events = {50, 95, 85, 0, true};
  b.intro = "The cottage hospital did so well that the trustees bought the old spa hotel in Upper Wobbling. It is bigger, the villagers are odder, and the Brain-o-Scope and the Sunlamp have to be worked out in a Research Lab first. Watch out for catching ailments – the health inspector is never far away.";
  LEVELS.push_back(b);
  Level c;
  c.name = "Muddlecombe"; c.money = 40000; c.rep = 250; c.months = 15; c.loanMax = 50000; c.maxCollapse = 20;
  c.map = {44, 36, {5, 5, 34, 25}, 21}; c.goalCured = 260; c.goalRep = 700; c.goalMoney = 150000;
  c.rooms = ROOM_ORDER; c.locked = {"scope", "psych", "sunlamp", "shrinker"};
  c.diseases = DIS_ORDER;
  c.unlock = {{"polkapox", 0}, {"grumble", 0}, {"echoears", 0}, {"statichair", 8}, {"jellyknees", 14}, {"disco", 22}, {"teaspoon", 28}, {"mirror", 40}, {"foggy", 50}, {"raincloud", 58}, {"bulbnose", 70}, {"honker", 84}};
  c.events = {40, 80, 70, 95, true};
  c.intro = "Muddlecombe sits on a wobbly bit of the map: the ground shakes now and then, and machines that are already worn can blow up. Everything special has to be researched. The town is large, impatient and expects the best hospital in the county.";
  LEVELS.push_back(c);
}

/* ---------- the sandbox: a level made from the player's settings ---------- */
Level sandboxLevel(const SandboxOpts& o) {
  Level L;
  L.sandbox = true; L.name = "Sandbox"; L.money = SB_MONEY[o.money]; L.rep = SB_REP[o.rep]; L.months = 0; L.loanMax = 100000; L.maxCollapse = 1e9;
  L.map = SB_MAP[o.size]; L.crowd = SB_CROWD[o.size]; L.rate = SB_RATE[o.patients]; L.hasGoals = false; L.bankrupt = !!o.bankrupt; L.noWinter = !o.winter;
  L.rooms = ROOM_ORDER; if (o.research) L.locked = {"scope", "psych", "sunlamp", "shrinker"};
  L.diseases = DIS_ORDER;
  if (o.ailments) for (auto& k : DIS_ORDER) L.unlock.push_back({k, 0}); else L.unlock = SB_UNLOCK;
  L.events = {OFTEN[0][o.emergency], OFTEN[1][o.vip], OFTEN[2][o.epidemic], OFTEN[3][o.quake], !!o.demands};
  L.intro = "Your own hospital, your own rules: no goals and no time limit. Build, experiment and see how big Bedside Manor can grow.";
  return L;
}

/* ---------- state ---------- */
Hosp* S = nullptr;
static Hosp game;
std::function<void(const std::string&)> onPA;
std::function<void(const std::string&, const std::string&)> onNews;
std::function<void(double, double, const std::string&, const std::string&)> onText;
std::function<void(const Person&, const Room&)> onCure;
std::function<void(const Person&)> onDrink, onSick, onCollapse;
std::function<void(const History&)> onMonth;
std::function<void(bool)> onEnd;
std::function<void()> onFax, onQuake, onResearch;
std::function<void(const Obj&)> onBoom;

static double rnd() { return U::random(); }
static double rand2(double a, double b) { return a + rnd() * (b - a); }
static int randi(int a, int b) { return (int)std::floor(rand2(a, b + 1)); }
template <class T> static const T& pick(const std::vector<T>& v) { return v[std::min(v.size() - 1, (size_t)std::floor(rnd() * v.size()))]; }
static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static int fl(double v) { return (int)std::floor(v); }
static std::string money(double v) { return U::fmt(v); }
template <class V, class T> static bool has(const V& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
template <class V, class T> static void erase1(V& v, const T& x) { auto it = std::find(v.begin(), v.end(), x); if (it != v.end()) v.erase(it); }

/* ---------- map ---------- */
// edges: eH[j*W+i] = edge on the upper (north-east) side of tile (i,j), eV[j*(W+1)+i] = edge on its west side
// 0 open, 1 wall, 2 door, 3 outer wall with window, 4 outer wall, 5 main entrance
static const bool OPEN[6] = {true, false, true, false, false, true};
static int edgeBetween(int i, int j, int di, int dj) {
  if (dj == 1) return eHat(i, j + 1);
  if (dj == -1) return eHat(i, j);
  if (di == 1) return eVat(i + 1, j);
  return eVat(i, j);
}
static bool canStep(int i, int j, int di, int dj) { return inMap(i + di, j + dj) && OPEN[edgeBetween(i, j, di, dj)]; }
static const int DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static void computeWalls();

static void newMap(const Level& L) {
  const MapDef& m = L.map; int W = m.W, H = m.H, bx = m.b[0], by = m.b[1], bw = m.b[2], bh = m.b[3];
  S->W = W; S->H = H; S->bld = {bx, by, bx + bw, by + bh, m.door};
  S->inside.assign(W * H, 0); S->room.assign(W * H, 0); S->block.assign(W * H, 0); S->path.assign(W * H, 0);
  for (int j = by; j < by + bh; j++) for (int i = bx; i < bx + bw; i++) S->inside[j * W + i] = 1;
  // the path from the road to the front door
  S->ent = {m.door, by + bh - 1};  // the hall tile just inside the door
  for (int j = by + bh; j < H; j++) { S->path[j * W + m.door] = 1; S->path[j * W + m.door - 1] = 1; }
  for (int i = 0; i < W; i++) S->path[(H - 2) * W + i] = 1;
  S->spawn = {0, H - 2}; S->exit = {W - 1, H - 2};
  computeWalls();
}
// all walls follow from the building outline, the rooms and their doors
static void computeWalls() {
  int W = S->W, H = S->H; auto& b = S->bld;
  S->eH.assign(W * (H + 1), 0); S->eV.assign((W + 1) * H, 0);
  auto ins = [&](int i, int j) { return inMap(i, j) && S->inside[idx(i, j)]; };
  auto rm = [&](int i, int j) { return inMap(i, j) ? S->room[idx(i, j)] : 0; };
  for (int j = 0; j <= H; j++) for (int i = 0; i < W; i++) {
    bool a = ins(i, j - 1), c = ins(i, j); int v = 0;
    if (a != c) v = (i % 3 == 1) ? 3 : 4;
    else if (a && rm(i, j - 1) != rm(i, j)) v = 1;
    if (v && j == b.j1 && i == b.door) v = 5;
    S->eH[j * W + i] = v;
  }
  for (int j = 0; j < H; j++) for (int i = 0; i <= W; i++) {
    bool a = ins(i - 1, j), c = ins(i, j); int v = 0;
    if (a != c) v = (j % 3 == 1) ? 3 : 4;
    else if (a && rm(i - 1, j) != rm(i, j)) v = 1;
    S->eV[j * (W + 1) + i] = v;
  }
  for (auto& r : S->rooms) {
    const Door& d = r->door;
    if (d.side == 'n') S->eH[d.j * W + d.i] = 2; else if (d.side == 's') S->eH[(d.j + 1) * W + d.i] = 2;
    else if (d.side == 'w') S->eV[d.j * (W + 1) + d.i] = 2; else S->eV[d.j * (W + 1) + d.i + 1] = 2;
  }
  S->mapVer++;
}

/* ---------- paths: one distance field per target tile, cached until the map changes ---------- */
static std::unordered_map<int, std::vector<int16_t>> fields;
static int fieldVer = -1;
static const Hosp* fieldOf = nullptr;
const std::vector<int16_t>& field(int t) {
  if (fieldVer != S->mapVer || fieldOf != S) { fields.clear(); fieldVer = S->mapVer; fieldOf = S; }
  auto it = fields.find(t);
  if (it != fields.end()) return it->second;
  if (fields.size() > 300) fields.clear();
  std::vector<int16_t>& f = fields[t];
  f.assign(S->W * S->H, -1);
  std::vector<int> q{t}; f[t] = 0;
  for (size_t h = 0; h < q.size(); h++) {
    int k = q[h], i = k % S->W, j = k / S->W;
    for (auto& d : DIRS) {
      if (!canStep(i, j, d[0], d[1])) continue;
      int n = idx(i + d[0], j + d[1]);
      if (f[n] >= 0 || S->block[n]) continue;
      f[n] = f[k] + 1; q.push_back(n);
    }
  }
  return f;
}
static double dist(double ax, double ay, int bi, int bj) { const auto& f = field(idx(bi, bj)); int v = f[idx(fl(ax), fl(ay))]; return v < 0 ? 9999 : v; }
static double dist(const Person& a, int bi, int bj) { return dist(a.x, a.y, bi, bj); }
bool reachable(int fi, int fj, int ti, int tj) { return field(idx(ti, tj))[idx(fi, fj)] >= 0; }

/* ---------- objects ---------- */
std::array<int, 2> foot(const std::string& type, bool turn) { const ObjDef& d = OBJ.at(type); return turn ? std::array<int, 2>{d.fh, d.fw} : std::array<int, 2>{d.fw, d.fh}; }
std::array<int, 2> foot(const Obj& o) { return foot(o.type, o.turn); }
std::optional<Spot> spot(const Obj& o, char who) {
  const ObjDef& d = o.def(); const Use& u = who == 'p' ? d.p : d.s;
  if (!u.has) return std::nullopt;
  Spot s; s.pose = u.pose;
  if (o.turn) { s.x = o.i + u.b + 0.5; s.y = o.j + u.a + 0.5; } else { s.x = o.i + u.a + 0.5; s.y = o.j + u.b + 0.5; }
  // a spot on the object itself (a chair, a sofa, a machine) is reached from next to it
  int fw = o.turn ? d.fh : d.fw, fh = o.turn ? d.fw : d.fh;
  s.on = s.x >= o.i && s.x < o.i + fw && s.y >= o.j && s.y < o.j + fh;
  return s;
}
std::vector<Seat> seats(const Obj& o) {
  const ObjDef& d = o.def(); std::vector<Seat> out;
  auto [fw, fh] = foot(o);
  for (size_t n = 0; n < d.seats.size(); n++) {
    double a = d.seats[n][0], b = d.seats[n][1];
    if (o.turn) out.push_back({o.i + fw - b, o.j + a * fh, (int)n}); else out.push_back({o.i + a * fw, o.j + fh - b, (int)n});
  }
  return out;
}
static OP addObj(const std::string& type, int i, int j, bool turn, int room = 0) {
  auto o = std::make_shared<Obj>(); o->id = S->nextId++; o->type = type; o->i = i; o->j = j; o->turn = turn; o->room = room;
  auto [fw, fh] = foot(*o);
  for (int y = j; y < j + fh; y++) for (int x = i; x < i + fw; x++) S->block[idx(x, y)] = o->id;
  S->objs.push_back(o); S->mapVer++;
  return o;
}
static void removeObj(const OP& o) {
  auto [fw, fh] = foot(*o);
  for (int y = o->j; y < o->j + fh; y++) for (int x = o->i; x < o->i + fw; x++) if (S->block[idx(x, y)] == o->id) S->block[idx(x, y)] = 0;
  erase1(S->objs, o); S->mapVer++;
  for (auto& p : S->people) if (p->useObj == o->id) p->useObj = 0;
}
OP objById(int id) { if (!id) return nullptr; for (auto& o : S->objs) if (o->id == id) return o; return nullptr; }
OP objAt(int i, int j) { if (!inMap(i, j)) return nullptr; return objById(S->block[idx(i, j)]); }
RP roomById(int id) { if (!id) return nullptr; for (auto& r : S->rooms) if (r->id == id) return r; return nullptr; }
RP roomAt(int i, int j) { if (!inMap(i, j)) return nullptr; return roomById(S->room[idx(i, j)]); }
PP personById(int id) { if (!id) return nullptr; for (auto& p : S->people) if (p->id == id) return p; return nullptr; }

Pt doorFront(const Room& r) { const Door& d = r.door; return {(double)d.i + (d.side == 'e' ? 1 : d.side == 'w' ? -1 : 0), (double)d.j + (d.side == 's' ? 1 : d.side == 'n' ? -1 : 0)}; }
Pt doorInner(const Room& r) { return {(double)r.door.i, (double)r.door.j}; }
// a tile just outside a door, the entrance hall tile – these must stay free and reachable
static std::vector<std::array<int, 2>> keyTiles() {
  std::vector<std::array<int, 2>> out{{S->ent.i, S->ent.j}};
  for (auto& r : S->rooms) { Pt f = doorFront(*r); out.push_back({(int)f.x, (int)f.y}); }
  return out;
}
static bool isKey(int i, int j) { for (auto& t : keyTiles()) if (t[0] == i && t[1] == j) return true; return false; }
// everything that people must be able to reach from the entrance
static bool allReachable() {
  const auto& f = field(idx(S->ent.i, S->ent.j));
  for (auto& t : keyTiles()) if (f[idx(t[0], t[1])] < 0) return false;
  for (auto& o : S->objs) {
    if (o->room) continue;
    for (char who : {'p', 's'}) { auto s = spot(*o, who); if (s && f[idx(fl(s->x), fl(s->y))] < 0) return false; }
  }
  return true;
}
std::vector<OP> roomObjs(const Room& r) { std::vector<OP> out; for (auto& o : S->objs) if (o->room == r.id) out.push_back(o); return out; }
OP mainObj(const Room& r) { const std::string& m = r.def().main; for (auto& o : S->objs) if (o->room == r.id && o->type == m) return o; return nullptr; }

// the floor in front of something people sit or lie on stays free, so they can always get up again
static std::vector<std::array<int, 2>> fronts(const Obj& o) {
  const ObjDef& d = o.def(); auto [fw, fh] = foot(o); std::vector<std::array<int, 2>> out;
  // the chair behind a desk stands on the line between two tiles: both stay clear
  if (!d.chair.empty()) { if (o.turn) for (int y = o.j; y < o.j + fh; y++) out.push_back({o.i - 1, y}); else for (int x = o.i; x < o.i + fw; x++) out.push_back({x, o.j - 1}); }
  bool onIt = !d.seats.empty();
  if (!onIt) for (char w : {'p', 's'}) { auto s = spot(o, w); if (s && s->on) onIt = true; }
  if (!onIt) return out;
  if (o.turn) for (int y = o.j; y < o.j + fh; y++) out.push_back({o.i + fw, y});
  else for (int x = o.i; x < o.i + fw; x++) out.push_back({x, o.j + fh});
  return out;
}
static bool roomUsable(const Room& r);
static bool furnish(const RP& r, const std::vector<std::string>* given = nullptr);
static std::string furnishWhy;

/* ---------- money and messages ---------- */
static void pay(double v, const std::string& kind) { S->money -= v; S->month.out[kind] += v; }
static void earn(double v, const std::string& kind) { S->money += v; S->month.in[kind] += v; }
// a key seen on day 0 counts as not seen, as in the browser
void news(const std::string& s, const std::string& kind) {
  double seen = S->newsSeen.count(s) ? S->newsSeen[s] : 0;
  if (seen && S->day - seen < 3) return;
  S->newsSeen[s] = S->day;
  S->news.push_back({s, kind, 0}); if (S->news.size() > 6) S->news.erase(S->news.begin());
  if (onNews) onNews(s, kind);
}
static void pa(const std::string& key) {
  double seen = S->paSeen.count(key) ? S->paSeen[key] : 0;
  if (seen && S->day - seen < 6) return;
  S->paSeen[key] = S->day; if (onPA) onPA(key);
}
static void fxText(double x, double y, const std::string& s, const std::string& col) { if (onText) onText(x, y, s, col); }
void repAdd(double v) { S->rep = clampd(S->rep + v, 0, 1000); }

/* ---------- corridor objects ---------- */
struct Zone { bool ok; std::string why; RP r; };
// which room a piece may go into: 0 = the corridor; -1 = not allowed here
static Zone zoneOf(const std::string& type, int i, int j, bool turn) {
  const ObjDef& d = OBJ.at(type); auto [fw, fh] = foot(type, turn); int rid = inMap(i, j) ? S->room[idx(i, j)] : 0;
  for (int y = j; y < j + fh; y++) for (int x = i; x < i + fw; x++) if (!inMap(x, y) || S->room[idx(x, y)] != rid) return {false, "Keep it on one side of the wall", nullptr};
  if (!rid) return d.corridor ? Zone{true, "", nullptr} : Zone{false, "This belongs in a room", nullptr};
  RP r = roomById(rid);
  if (d.inRooms || has(d.rooms, r->type)) return {true, "", r};
  if (r->building && has(r->def().need, type)) return {true, "", r};
  return {false, !d.rooms.empty() ? "Not for this room" : "Only in the corridor", nullptr};
}
static Check fail(const std::string& why) { Check c; c.ok = false; c.why = why; return c; }
Check checkObj(const std::string& type, int i, int j, bool turn, const RP& room) {
  const ObjDef& d = OBJ.at(type); auto [fw, fh] = foot(type, turn);
  bool free = room && needLeft(room, type) > 0;
  if (!free && S->money < d.cost && !cheat) return fail("Not enough money");
  if (!free && !d.cost) return fail("Only while building the room");
  Zone z = zoneOf(type, i, j, turn); if (!z.ok) return fail(z.why);
  RP r = z.r; int rid = r ? r->id : 0;
  if (room && r != room) return fail("Put it inside the new room");
  auto keys = keyTiles();
  for (int y = j; y < j + fh; y++) for (int x = i; x < i + fw; x++) {
    if (!inMap(x, y) || !S->inside[idx(x, y)]) return fail("Only inside the hospital");
    if (r && x == r->door.i && y == r->door.j) return fail("Keep doorways clear");
    if (S->block[idx(x, y)]) return fail("Something is in the way");
    for (auto& t : keys) if (t[0] == x && t[1] == y) return fail("Keep doorways clear");
    // inside the object there must be no wall
    if (x > i && !OPEN[eVat(x, y)]) return fail("A wall is in the way");
    if (y > j && !OPEN[eHat(x, y)]) return fail("A wall is in the way");
  }
  Obj g; g.type = type; g.i = i; g.j = j; g.turn = turn;
  for (char who : {'p', 's'}) {
    auto s = spot(g, who);
    if (s && !s->on) { int si = fl(s->x), sj = fl(s->y); if (!inMap(si, sj) || !S->inside[idx(si, sj)] || S->room[idx(si, sj)] != rid || S->block[idx(si, sj)]) return fail("Leave room in front of it"); }
  }
  for (auto& [x, y] : fronts(g)) if (!inMap(x, y) || S->room[idx(x, y)] != rid || S->block[idx(x, y)]) return fail("Leave room in front of it");
  for (char who : {'p', 's'}) {
    auto s = spot(g, who);
    if (s && !s->on) for (auto& t : keys) if (t[0] == fl(s->x) && t[1] == fl(s->y)) return fail("Keep doorways clear");
  }
  if (r) {
    // nothing may stand where the room's own furniture is used
    for (auto& o2 : roomObjs(*r)) {
      for (char who : {'p', 's'}) { auto s2 = spot(*o2, who); if (s2 && !s2->on && fl(s2->x) >= i && fl(s2->x) < i + fw && fl(s2->y) >= j && fl(s2->y) < j + fh) return fail("Leave room around the furniture"); }
      for (auto& [x, y] : fronts(*o2)) if (x >= i && x < i + fw && y >= j && y < j + fh) return fail("Leave room around the furniture");
    }
  }
  Check c; c.ok = true; c.cost = free ? 0 : d.cost; c.free = free; c.r = r;
  return c;
}
Check placeObj(const std::string& type, int i, int j, bool turn, const RP& room) {
  Check c = checkObj(type, i, j, turn, room); if (!c.ok) return c;
  OP o = addObj(type, i, j, turn, c.r ? c.r->id : 0);
  if (c.r && !c.free) o->extra = 1;
  if (!allReachable() || (c.r && !roomUsable(*c.r))) { removeObj(o); return fail("That would block the way"); }
  if (!c.free) pay(OBJ.at(type).cost, "build");
  c.obj = o;
  return c;
}

/* ---------- a room under construction: the player puts in its furniture ---------- */
// how many more of this piece the room still needs (the ones already in count first)
int needLeft(const RP& r, const std::string& type) {
  if (!r || !r->building) return 0;
  int want = (int)std::count(r->def().need.begin(), r->def().need.end(), type), have = 0;
  for (auto& o : S->objs) if (o->room == r->id && o->type == type && o->extra != 1) have++;
  return std::max(0, want - have);
}
std::vector<Need> needs(const Room& r) {
  std::vector<Need> out; RP rp = roomById(r.id);
  for (auto& t : r.def().need) {
    bool dup = false; for (auto& n : out) if (n.type == t) dup = true;
    if (dup) continue;
    int want = (int)std::count(r.def().need.begin(), r.def().need.end(), t);
    out.push_back({t, want, want - needLeft(rp, t)});
  }
  return out;
}
// pick a piece up again while the room is being built (bought extras are paid back in full)
std::optional<std::pair<std::string, bool>> pickUp(const OP& o) {
  RP r = roomById(o->room); if (!r || !r->building) return std::nullopt;
  if (o->extra == 1) S->money += o->def().cost;
  removeObj(o);
  return std::make_pair(o->type, o->turn);
}
Check finishRoom(const RP& r) {
  for (auto& n : needs(*r)) if (n.have < n.want) return fail("The " + OBJ.at(n.type).name + " is still missing");
  if (!roomUsable(*r) || !allReachable()) return fail("Some furniture cannot be reached");
  r->building = false; r->made = S->day; S->dirty = true; S->mapVer++;
  news("The " + r->def().name + " is open.", "good");
  Check c; c.ok = true; return c;
}
// put the remaining required pieces in by themselves
Check autoFurnish(const RP& r) {
  std::vector<std::string> list;
  for (auto& n : needs(*r)) for (int k = n.have; k < n.want; k++) list.push_back(n.type);
  Check ok; ok.ok = true;
  if (list.empty()) return ok;
  if (!furnish(r, &list)) return fail("There is not enough room left – move something");
  for (auto& o : roomObjs(*r)) if (has(list, o->type) && o->extra == -1) o->extra = 0;
  return ok;
}
static void undoRoom(const RP& r);
// give the room up while it is being built: everything is paid back
void cancelRoom(const RP& r) {
  if (!r->building) return;
  double back = r->cost;
  for (auto& o : roomObjs(*r)) if (o->extra == 1) back += o->def().cost;
  undoRoom(r); S->money += back; S->dirty = true; S->mapVer++;
}
bool canSell(const Obj& o) { return !o.room || o.extra == 1; }
void sellObj(const OP& o) {
  if (!canSell(*o)) return;
  for (auto it = S->seatTaken.begin(); it != S->seatTaken.end();) { if (std::atoi(it->first.c_str()) == o->id) it = S->seatTaken.erase(it); else ++it; }
  S->money += std::round(o->def().cost * 0.5);
  removeObj(o);
}

/* ---------- rooms ---------- */
Check checkRoom(const std::string& type, int i0, int j0, int w, int h) {
  const RoomDef& R = ROOMS.at(type);
  if (w < R.w || h < R.h) return fail("At least " + std::to_string(R.w) + " x " + std::to_string(R.h));
  if (w > 10 || h > 10) return fail("At most 10 x 10");
  for (int j = j0; j < j0 + h; j++) for (int i = i0; i < i0 + w; i++) {
    if (!inMap(i, j) || !S->inside[idx(i, j)]) return fail("Rooms go inside the hospital");
    if (S->room[idx(i, j)]) return fail("Overlaps another room");
    if (S->block[idx(i, j)]) return fail("Something is in the way");
    if (i == S->ent.i && j == S->ent.j) return fail("Keep the entrance hall free");
  }
  for (auto& p : S->people) if (p->x >= i0 && p->x < i0 + w && p->y >= j0 && p->y < j0 + h && p->state == "inRoom") return fail("Someone is in the way");
  double cost = R.cost + std::max(0, w * h - R.w * R.h) * 60;
  if (S->money < cost && !cheat) { Check c = fail("Not enough money"); c.cost = cost; return c; }
  Check c; c.ok = true; c.cost = cost; return c;
}
// which perimeter edges can take the door
bool doorOk(const Rect& rc, char side, int i, int j) {
  int ni = i + (side == 'e' ? 1 : side == 'w' ? -1 : 0), nj = j + (side == 's' ? 1 : side == 'n' ? -1 : 0);
  if (!inMap(ni, nj) || !S->inside[idx(ni, nj)] || S->room[idx(ni, nj)]) return false;
  if (S->block[idx(ni, nj)]) return false;
  if (ni >= rc.i0 && ni < rc.i0 + rc.w && nj >= rc.j0 && nj < rc.j0 + rc.h) return false;
  return true;
}
Check buildRoom(const std::string& type, int i0, int j0, int w, int h, Door door, bool manual) {
  if (!roomOffered(type)) return fail("Not available at this hospital");
  if (roomLocked(type)) return fail("Has to be researched first");
  Check c = checkRoom(type, i0, j0, w, h);
  if (!c.ok) return c;
  if (!doorOk({i0, j0, w, h}, door.side, door.i, door.j)) return fail("The door must open onto the corridor");
  auto r = std::make_shared<Room>(); r->id = S->nextRoom++; r->type = type; r->i0 = i0; r->j0 = j0; r->w = w; r->h = h; r->door = door; r->cost = c.cost; r->made = S->day;
  for (int j = j0; j < j0 + h; j++) for (int i = i0; i < i0 + w; i++) S->room[idx(i, j)] = r->id;
  S->rooms.push_back(r); computeWalls();
  // people standing in the new room walk out
  for (auto& p : S->people) if (S->room[idx(fl(p->x), fl(p->y))] == r->id) { Pt f = doorFront(*r); p->x = f.x + 0.5; p->y = f.y + 0.5; p->path = false; }
  if (manual) {
    if (!allReachable()) { undoRoom(r); return fail("That would block the way"); }
    r->building = true;
  } else if (!furnish(r) || !allReachable()) { undoRoom(r); return fail(!furnishWhy.empty() ? furnishWhy : "That would block the way"); }
  pay(c.cost, "build");
  S->dirty = true;
  Check ok; ok.ok = true; ok.room = r; return ok;
}
static void undoRoom(const RP& r) {
  for (auto& o : roomObjs(*r)) removeObj(o);
  for (int j = r->j0; j < r->j0 + r->h; j++) for (int i = r->i0; i < r->i0 + r->w; i++) S->room[idx(i, j)] = 0;
  erase1(S->rooms, r); computeWalls();
}
void sellRoom(const RP& r) {
  // everybody inside leaves first
  for (auto& p : S->people) {
    if (p->room == r->id) { p->room = 0; p->state = p->kind == "patient" ? "decide" : "idle"; p->useObj = 0; p->path = false; }
    if (p->kind == "staff" && p->job == r->id) p->job = 0;
    erase1(r->queue, p->id);
  }
  for (auto& p : S->people) if (S->room[idx(fl(p->x), fl(p->y))] == r->id) { Pt f = doorFront(*r); p->x = f.x + 0.5; p->y = f.y + 0.5; }
  S->money += std::round(r->cost * 0.5);
  undoRoom(r); S->dirty = true;
}

// the furniture of a room: every item in the first free place, near the back walls first, all of it reachable
static bool tryPlace(const Room& r, const std::string& type, int ci, int cj, bool turn, Pt di);
static bool furnish(const RP& r, const std::vector<std::string>* given) {
  const RoomDef& def = r->def();
  std::vector<std::string> list = given ? *given : std::vector<std::string>{};
  if (!given) for (auto& it : def.items) {
    if (!it.empty() && it.back() == '*') { std::string t = it.substr(0, it.size() - 1); int n = std::max(2, r->w - 1); for (int k = 0; k < std::min(n, 5); k++) list.push_back(t); }
    else list.push_back(it);
  }
  Pt di = doorInner(*r);
  for (int attempt = 0; attempt < 16; attempt++) {
    std::vector<OP> placed;
    bool failed = false;
    for (auto& type : list) {
      const ObjDef& d = OBJ.at(type);
      struct C { int i, j; bool turn; double score; };
      std::vector<C> cands;
      for (bool turn : {false, true}) {
        int fw = turn ? d.fh : d.fw, fh = turn ? d.fw : d.fh;
        for (int j = r->j0; j <= r->j0 + r->h - fh; j++) for (int i = r->i0; i <= r->i0 + r->w - fw; i++) {
          // against the back walls: unturned objects lean on the north wall, turned ones on the west wall
          int back = turn ? i - r->i0 : j - r->j0, side = turn ? j - r->j0 : i - r->i0;
          int need = d.s.has && d.s.b < 0 ? 1 : 0;  // a seat behind the desk
          double score = std::abs(back - need) * 10 + side * 0.6 + (attempt ? rnd() * attempt * 4 : 0);
          if (type == def.main) score -= 3;
          cands.push_back({i, j, turn, score});
        }
      }
      std::stable_sort(cands.begin(), cands.end(), [](const C& a, const C& b) { return a.score < b.score; });
      bool ok = false;
      for (auto& c : cands) if (tryPlace(*r, type, c.i, c.j, c.turn, di)) { placed.push_back(S->objs.back()); ok = true; break; }
      if (!ok) { failed = true; break; }
    }
    if (!failed && roomUsable(*r)) return true;
    for (auto& o : placed) removeObj(o);
  }
  furnishWhy = "The room is too small for its furniture";
  return false;
}
static bool tryPlace(const Room& r, const std::string& type, int ci, int cj, bool turn, Pt di) {
  const ObjDef& d = OBJ.at(type); int fw = turn ? d.fh : d.fw, fh = turn ? d.fw : d.fh;
  for (int y = cj; y < cj + fh; y++) for (int x = ci; x < ci + fw; x++) {
    if (S->block[idx(x, y)]) return false;
    if (x == di.x && y == di.y) return false;
  }
  Obj g; g.type = type; g.i = ci; g.j = cj; g.turn = turn;
  for (auto& [x, y] : fronts(g)) if (x >= r.i0 + r.w || y >= r.j0 + r.h || S->block[idx(x, y)]) return false;
  for (char who : {'p', 's'}) {
    auto s = spot(g, who); if (!s) continue;
    int si = fl(s->x), sj = fl(s->y);
    if (s->on) continue;
    if (si < r.i0 || sj < r.j0 || si >= r.i0 + r.w || sj >= r.j0 + r.h) return false;
    if (S->block[idx(si, sj)]) return false;
    if (si == di.x && sj == di.y && who == 's') return false;
  }
  addObj(type, ci, cj, turn, r.id);
  // a use spot of an earlier object must not be covered
  for (auto& o2 : roomObjs(r)) for (char who : {'p', 's'}) {
    auto s = spot(*o2, who); if (!s || s->on) continue;
    int id = S->block[idx(fl(s->x), fl(s->y))];
    if (id && id != o2->id) { removeObj(S->objs.back()); return false; }
  }
  for (auto& o2 : roomObjs(r)) for (auto& [x, y] : fronts(*o2)) {
    int id = S->block[idx(x, y)];
    if (id && id != o2->id) { removeObj(S->objs.back()); return false; }
  }
  return true;
}
static bool roomUsable(const Room& r) {
  const auto& f = field(idx(r.door.i, r.door.j));
  for (auto& o : S->objs) if (o->room == r.id) for (char who : {'p', 's'}) {
    auto s = spot(*o, who); if (!s) continue;
    int k = idx(fl(s->x), fl(s->y));
    if (s->on) {
      auto [fw, fh] = foot(*o); bool any = false;
      for (int y = o->j - 1; y <= o->j + fh; y++) for (int x = o->i - 1; x <= o->i + fw; x++) if (inMap(x, y) && S->room[idx(x, y)] == r.id && f[idx(x, y)] >= 0) any = true;
      if (!any) return false;
    } else if (f[k] < 0) return false;
  }
  return true;
}

/* ---------- people ---------- */
static std::string rname(const std::string& spr) { return pick(female(spr) ? FIRST_F : FIRST_M) + " " + pick(LAST); }
std::vector<Cand> candidates(const std::string& role) {
  const StaffDef& d = STAFF.at(role); std::vector<Cand> out;
  for (int n = 0; n < 3; n++) {
    int skill = randi(1, role == "doctor" || role == "nurse" ? 5 : 3);
    bool psych = role == "doctor" && rnd() < 0.35;
    double wage = std::round((d.wage[0] + (d.wage[1] - d.wage[0]) * ((skill - 1) / 4.0) * rand2(0.85, 1.1) + (psych ? 250 : 0)) / 10) * 10;
    std::string spr = pick(d.sprites);
    out.push_back({role, rname(spr), skill, psych, wage, spr});
  }
  return out;
}
PP hire(const Cand& c) {
  auto p = std::make_shared<Person>();
  p->id = S->nextId++; p->kind = "staff"; p->role = c.role; p->name = c.name; p->skill = c.skill; p->psych = c.psych; p->wage = c.wage; p->spr = c.spr;
  p->x = S->spawn.i + 0.5; p->y = S->spawn.j + 0.5; p->state = "idle"; p->speed = STAFF.at(c.role).speed; p->hired = S->day; p->morale = 0.8;
  S->people.push_back(p);
  auto& list = S->cands[c.role];
  for (size_t k = 0; k < list.size(); k++) if (list[k].name == c.name && list[k].wage == c.wage && list[k].skill == c.skill) { list.erase(list.begin() + k); break; }
  return p;
}
void fire(Person& p) {
  if (p.job) { RP r = roomById(p.job); if (r && r->staff == p.id) r->staff = 0; OP o = objById(p.job); if (o && o->staff == p.id) o->staff = 0; }
  p.job = 0; p.state = "leave"; p.fired = true; p.path = false;
}
const Level& level() { return S->custom ? *S->custom : LEVELS[S->level]; }
const Diff& diffSet() { auto it = DIFF.find(S->diff); return it != DIFF.end() ? it->second : DIFF.at("normal"); }
// ailments that have turned up so far
std::vector<std::string> knownDiseases() {
  const Level& L = level(); std::vector<std::string> out;
  for (auto& k : L.diseases) if (L.unlock.empty() || L.unlockDay(k) <= S->day) out.push_back(k);
  return out;
}
static void spawnPatient(const std::string& force = "") {
  std::string dk = !force.empty() ? force : pick(knownDiseases());
  std::string spr = pick(PATIENT_SPRITES);
  auto p = std::make_shared<Person>();
  p->id = S->nextId++; p->kind = "patient"; p->name = rname(spr); p->spr = spr; p->disease = dk;
  p->x = S->spawn.i + 0.5; p->y = S->spawn.j + 0.2 + rnd() * 0.6;
  p->state = "toReception"; p->happy = 0.85 + rnd() * 0.15; p->thirst = rnd() * 0.4; p->bladder = rnd() * 0.3;
  p->speed = 1.6 + rnd() * 0.3; p->arrived = S->day;
  S->people.push_back(p);
  S->stats.arrived++;
}

// walking: the next tile is the neighbour that is closest to the goal; the last bit goes straight to the exact point
static void setDir(Person& p, double dx, double dy) {
  // screen directions: +j = down-left (front), +i = down-right (front, flipped), -j = up-right (back), -i = up-left (back, flipped)
  if (std::fabs(dx) > std::fabs(dy)) { p.back = dx < 0; p.flip = true; }
  else { p.back = dy < 0; p.flip = false; }
}
static void face(Person& p, double x, double y) { setDir(p, x - p.x, y - p.y); }
// first step of the shortest way (through furniture, never through walls) to a tile the goal field knows
static std::optional<std::array<int, 2>> escapeStep(int ci, int cj, const std::vector<int16_t>& f) {
  int start = idx(ci, cj); std::unordered_map<int, int> from{{start, -1}}; std::vector<int> q{start};
  for (size_t h = 0; h < q.size() && h < 400; h++) {
    int k = q[h], i = k % S->W, j = k / S->W;
    if (k != start && f[k] >= 0 && !S->block[k]) return std::array<int, 2>{i, j};
    for (auto& d : DIRS) {
      if (!canStep(i, j, d[0], d[1])) continue;
      int n = idx(i + d[0], j + d[1]);
      if (!from.count(n)) { from[n] = k; q.push_back(n); }
    }
  }
  return std::nullopt;
}
static void goTo(Person& p, double x, double y) { p.goal = {x, y}; p.path = true; }
static bool stepWalk(Person& p, double dt) {
  if (!p.path) return true;
  Pt g = p.goal; int gi = fl(g.x), gj = fl(g.y);
  int ci = fl(p.x), cj = fl(p.y);
  double tx, ty;
  if (ci == gi && cj == gj) { tx = g.x; ty = g.y; }
  else {
    const auto& f = field(idx(gi, gj));
    int best = -1; int bv = f[idx(ci, cj)] >= 0 ? f[idx(ci, cj)] : 9999;
    for (int n = 0; n < 4; n++) {
      if (!canStep(ci, cj, DIRS[n][0], DIRS[n][1])) continue;
      int v = f[idx(ci + DIRS[n][0], cj + DIRS[n][1])];
      if (v >= 0 && v < bv) { bv = v; best = n; }
    }
    // standing up from a sofa, bench or machine: hop straight off the furniture onto the nearest open floor
    if (best < 0 && (S->block[idx(ci, cj)] || f[idx(ci, cj)] < 0)) {
      // first choice: the floor in front of the piece one is sitting in or on
      OP on = objById(S->block[idx(ci, cj)]);
      std::optional<std::array<int, 2>> e;
      if (on) {
        auto [fw, fh] = foot(*on); std::vector<std::array<int, 2>> cand;
        if (on->turn) for (int y = on->j; y < on->j + fh; y++) cand.push_back({on->i + fw, y}); else for (int x = on->i; x < on->i + fw; x++) cand.push_back({x, on->j + fh});
        for (auto& [x, y] : cand) if (inMap(x, y) && !S->block[idx(x, y)] && f[idx(x, y)] >= 0 && (!e || std::abs(x - ci) + std::abs(y - cj) < std::abs((*e)[0] - ci) + std::abs((*e)[1] - cj))) e = std::array<int, 2>{x, y};
      }
      if (!e) e = escapeStep(ci, cj, f);
      if (e) { p.x = (*e)[0] + 0.5; p.y = (*e)[1] + 0.5; return false; }
    }
    if (best < 0) { p.stuck += dt; if (p.stuck > 1.5) { p.path = false; p.stuck = 0; return true; } return false; }
    p.stuck = 0;
    int bi = DIRS[best][0], bj = DIRS[best][1];
    // getting onto furniture (into a machine, onto a couch): the last short step goes straight to the spot
    if (S->block[idx(ci + bi, cj + bj)] && ci + bi == gi && cj + bj == gj) {
      double dx = g.x - p.x, dy = g.y - p.y, l = std::hypot(dx, dy), st = p.speed * dt;
      setDir(p, dx, dy); p.walk += std::min(l, st);
      if (l <= st) { p.x = g.x; p.y = g.y; p.path = false; return true; }
      p.x += (dx / l) * st; p.y += (dy / l) * st; return false;
    }
    // straight for the centre of the next tile: the line stays inside the two tiles, so it never cuts through a wall
    tx = ci + bi + 0.5; ty = cj + bj + 0.5;
  }
  double dx = tx - p.x, dy = ty - p.y, l = std::hypot(dx, dy);
  double sp = p.speed * (p.kind == "staff" ? 1 - 0.35 * p.fatigue : p.disease == "jellyknees" ? 0.75 : 1);
  double st = sp * dt;
  if (l <= st) {
    p.x = tx; p.y = ty;
    if (ci == gi && cj == gj && std::fabs(p.x - g.x) < 0.01 && std::fabs(p.y - g.y) < 0.01) { p.path = false; return true; }
  } else { p.x += (dx / l) * st; p.y += (dy / l) * st; }
  if (l > 0.001) setDir(p, dx, dy);
  p.walk += st;
  return false;
}

/* ---------- level, difficulty, prices ---------- */
// can this kind of room be built at all here, and is it still waiting for research?
bool roomLocked(const std::string& type) { return has(level().locked, type) && !S->research.done.count(type); }
bool roomOffered(const std::string& type) { return has(level().rooms.empty() ? ROOM_ORDER : level().rooms, type); }
double fee(double v) { return std::round(v * S->charge); }

/* ---------- queues and waiting ---------- */
std::vector<RP> roomsOf(const std::string& type) { std::vector<RP> out; for (auto& r : S->rooms) if (r->type == type && !r->building) out.push_back(r); return out; }
static bool hasRoom(const std::string& type) { for (auto& r : S->rooms) if (r->type == type && !r->building) return true; return false; }
static bool roomReady(const Room& r) {
  const RoomDef& def = r.def();
  if (r.patient && r.type != "toilets") return false;
  if (def.machine) { OP m = mainObj(r); if (!m || m->broken) return false; }
  if (def.staff.empty()) return true;
  PP s = personById(r.staff);
  return s && s->state == "duty";
}
static void freeSeat(Person& p) {
  if (p.waitAt && !p.waitAt->seat.empty()) { auto it = S->seatTaken.find(p.waitAt->seat); if (it != S->seatTaken.end() && it->second == p.id) S->seatTaken.erase(it); }
  p.sitting = false;
}
// give up the waiting place: free the seat and stand up
static void dropWait(Person& p) { freeSeat(p); p.waitAt.reset(); p.onSeat = false; if (p.pose == "sit") p.pose.clear(); }
static bool movedUp(int id) { PP q = personById(id); return q && (q->emergency || q->urgent); }
static bool joinQueue(Person& p, const std::string& type, bool front = false) {
  auto rs = roomsOf(type);
  if (rs.empty()) return false;
  // the shortest queue, rooms with staff first
  RP best; double bs = 1e9;
  for (auto& r : rs) {
    double staffed = ROOMS.at(type).staff.empty() || r->staff ? 0 : 30;
    double sc = r->queue.size() * 3 + staffed + dist(p, r->door.i, r->door.j) * 0.05;
    if (sc < bs) { bs = sc; best = r; }
  }
  // emergencies and patients the player moved up go to the front (behind others who were moved up)
  if (front || p.emergency) { size_t k = 0; while (k < best->queue.size() && movedUp(best->queue[k])) k++; best->queue.insert(best->queue.begin() + k, p.id); }
  else best->queue.push_back(p.id);
  p.queueRoom = best->id; p.state = "queue"; dropWait(p);
  return true;
}
// the player moves a waiting patient to the front of the queue
bool treatFirst(Person& p) {
  RP r = p.queueRoom ? roomById(p.queueRoom) : nullptr;
  if (!r || p.state != "queue" || p.called) return false;
  auto it = std::find(r->queue.begin(), r->queue.end(), p.id); if (it == r->queue.end()) return false;
  r->queue.erase(it); p.urgent = true;
  size_t n = 0; while (n < r->queue.size() && movedUp(r->queue[n])) n++;
  r->queue.insert(r->queue.begin() + n, p.id); dropWait(p);
  return true;
}
static void leaveQueue(Person& p) {
  if (!p.queueRoom) return;
  RP r = roomById(p.queueRoom);
  if (r) {
    erase1(r->queue, p.id);
    if (r->patient == p.id) r->patient = 0;
    if (has(r->users, p.id) && p.state != "inRoom") erase1(r->users, p.id);
  }
  p.queueRoom = 0; p.called = false; p.goingIn = false;
}
// a place to wait near a door: a free bench seat, otherwise a free floor tile
static WaitAt waitSpot(Person& p, int ti, int tj) {
  const auto& f = field(idx(ti, tj));
  std::optional<WaitAt> best; double bd = 1e9;
  for (auto& o : S->objs) {
    if (o->type != "bench") continue;
    for (auto& s : seats(*o)) {
      std::string key = std::to_string(o->id) + ":" + std::to_string(s.n);
      auto it = S->seatTaken.find(key); if (it != S->seatTaken.end() && it->second && it->second != p.id) continue;
      auto [fw, fh] = foot(*o);
      // the seat is reached from the tile in front of the bench
      int fi = o->turn ? o->i + fw : fl(s.x), fj = o->turn ? fl(s.y) : o->j + fh;
      if (!inMap(fi, fj)) continue;
      int d = f[idx(fi, fj)]; if (d < 0 || d > 12) continue;
      if (d < bd) { bd = d; WaitAt w; w.x = s.x; w.y = s.y; w.seat = key; w.obj = o->id; w.hasFront = true; w.front = {fi + 0.5, fj + 0.5}; w.turn = o->turn; best = w; }
    }
  }
  if (best) { S->seatTaken[best->seat] = p.id; return *best; }
  struct C { int i, j; double s; };
  std::vector<C> cands;
  for (int j = tj - 6; j <= tj + 6; j++) for (int i = ti - 6; i <= ti + 6; i++) {
    if (!inMap(i, j) || !S->inside[idx(i, j)] || S->room[idx(i, j)] || S->block[idx(i, j)]) continue;
    int d = f[idx(i, j)]; if (d < 1 || d > 8) continue;
    if (isKey(i, j)) continue;
    // not squeezed in behind furniture (between a bench and the wall)
    if ((inMap(i + 1, j) && S->block[idx(i + 1, j)]) || (inMap(i, j + 1) && S->block[idx(i, j + 1)])) continue;
    int crowd = 0;
    for (auto& q : S->people) if (q.get() != &p) {
      if (fl(q->x) == i && fl(q->y) == j) crowd++;
      if (q->waitAt && q->waitAt->seat.empty() && fl(q->waitAt->x) == i && fl(q->waitAt->y) == j) crowd++;
    }
    cands.push_back({i, j, d + crowd * 40 + rnd() * 2});
  }
  std::stable_sort(cands.begin(), cands.end(), [](const C& a, const C& b) { return a.s < b.s; });
  C c = cands.empty() ? C{ti, tj, 0} : cands[0];
  WaitAt w; w.x = c.i + 0.2 + rnd() * 0.6; w.y = c.j + 0.2 + rnd() * 0.6;
  return w;
}
static void goWait(Person& p) { const WaitAt& w = *p.waitAt; if (w.hasFront) goTo(p, w.front.x, w.front.y); else goTo(p, w.x, w.y); }

/* ---------- patients ---------- */
static void sendHome(Person& p, const std::string& why, bool angry) {
  if (p.kind == "patient") S->stats.why[why]++;
  leaveQueue(p); freeSeat(p);
  erase1(S->regQueue, p.id);
  // a room that had called this patient is free again
  for (auto& r : S->rooms) { if (r->patient == p.id) r->patient = 0; erase1(r->users, p.id); }
  p.atDesk = false; p.goingDesk = false; p.called = false; p.goingIn = false; p.errand.clear();
  if (p.room) { RP r = roomById(p.room); if (r) { if (r->patient == p.id) r->patient = 0; erase1(r->users, p.id); } p.room = 0; }
  p.state = "home"; p.angry = angry; p.why = why; p.path = false; p.useObj = 0; p.sitting = false; p.pose.clear();
}
static void nextStep(Person& p) {
  // where does the patient go next?
  const Disease& dd = DIS.at(p.disease);
  if (p.cert >= THRESH) {
    p.known = true;
    if (joinQueue(p, dd.cure)) { p.need.clear(); return; }
    p.state = "needRoom"; p.need = dd.cure; p.needSince = S->day;
    news("A patient with " + dd.name + " needs a " + ROOMS.at(dd.cure).name + ".", "need");
    pa("needRoom");
    return;
  }
  // further diagnosis: a diagnosis room not yet used, else the GP once more
  for (const char* t : {"scope", "exam"}) if (hasRoom(t) && !p.seen.count(t)) { if (joinQueue(p, t)) return; break; }
  if (p.gpVisits < 3 && joinQueue(p, "gp")) return;
  // no more ideas: guess the cure if the doctors are sure enough (the hospital policy), otherwise send the patient home
  if (p.cert < S->policy.guess && !p.emergency) {
    S->stats.left++; repAdd(-3); news(p.name + " could not be diagnosed and was sent home.", "bad");
    sendHome(p, "not diagnosed", true); return;
  }
  p.known = true;
  if (joinQueue(p, dd.cure)) return;
  p.state = "needRoom"; p.need = dd.cure; p.needSince = S->day;
}

// extra furniture helps a little (each kind counts at most twice)
int perk(const RP& r, const std::string& flag) { if (!r) return 0; int n = 0; for (auto& o : S->objs) if (o->room == r->id && o->def().flag(flag)) n++; return std::min(2, n); }
static void payFee(Person& p, double v) {
  earn(v, "treatment"); fxText(p.x, p.y, "+$" + money(v), "#9fe08a");
  if (S->charge > 1.2) p.happy = std::max(0.0, p.happy - (S->charge - 1.2) * 0.12);
}
static void failCure(Person& p, const std::string& why) {
  S->stats.failed++; repAdd(-10);
  news(p.name + " went home – " + why + ".", "bad");
  sendHome(p, why, true);
}
static void wearOut(const Room& r) {
  OP m = mainObj(r); if (!m) return;
  m->wear = std::min(1.0, m->wear + 0.07 + rnd() * 0.03);
  if (m->wear >= 1 && !m->broken) { m->broken = true; news("The " + r.def().name + " has broken down!", "bad"); pa("breakdown"); }
}
static void treat(Person& p, const RP& r) {
  const RoomDef& def = r->def(); const Disease& dd = DIS.at(p.disease);
  PP st = r->staff ? personById(r->staff) : nullptr; double skill = st ? st->skill : 3;
  if (def.kind == "gp") {
    p.gpVisits++;
    p.cert = std::min(1.0, p.cert + (0.45 + skill * 0.05) * (1 - dd.diff * 0.4) * (1 + 0.08 * perk(r, "smart") + S->research.diag) / std::pow(p.gpVisits, 0.4));
    payFee(p, fee(80));
    p.seen.insert("gp");
  } else if (def.kind == "diag") {
    p.cert = std::min(1.0, p.cert + def.diag * (0.75 + skill * 0.08) * (1 - dd.diff * 0.3) * (1 + 0.08 * perk(r, "smart") + S->research.diag));
    payFee(p, fee(r->type == "scope" ? 300 : 120));
    p.seen.insert(r->type);
    if (def.machine) wearOut(*r);
  } else if (def.kind == "cure") {
    if (def.machine) wearOut(*r);
    if (dd.cure != r->type) { failCure(p, "the wrong treatment"); return; }
    double chance = 0.5 + 0.38 * p.cert + skill * 0.035 + 0.03 * perk(r, "clean") + S->research.cure;
    if (rnd() < chance) {
      double f = fee(dd.fee); earn(f, "treatment"); fxText(p.x, p.y, "+$" + money(f), "#ffe070");
      // high prices make people grumble about the bill, low ones make them sing the hospital's praises
      S->stats.cured++; S->month.cured++; repAdd((6 + p.happy * 4) * clampd(1.6 - 0.6 * S->charge, 0.3, 1.4) * diffSet().rep);
      if (p.emergency && S->emerg) S->emerg->cured++;
      if (p.infected) { p.infected = false; if (S->epi) S->epi->cured++; }
      p.cured = true; if (onCure) onCure(p, *r);
      sendHome(p, "cured", false);
      if (S->stats.cured % 10 == 0) pa("cured");
    } else failCure(p, "the treatment did not work");
    return;
  } else if (def.kind == "need") {
    p.bladder = 0; p.happy = std::min(1.0, p.happy + 0.05);
  }
  // back out of the room, then on
  p.room = 0;
  if (p.queueBack) {
    int qb = p.queueBack; p.queueBack = 0; RP r2 = roomById(qb);
    if (r2) { r2->queue.insert(r2->queue.begin() + std::min<size_t>(r2->queue.size(), 1), p.id); p.queueRoom = r2->id; p.state = "queue"; dropWait(p); return; }
  }
  nextStep(p);
}

// helpers the mood needs: things of a kind within 3 tiles, litter within 3 tiles
static int near(const Person& p, const std::string& type) {
  int n = 0;
  for (auto& o : S->objs) if (o->type == type && std::fabs(o->i + 0.5 - p.x) < 3.5 && std::fabs(o->j + 0.5 - p.y) < 3.5 && (type != "plant" || o->water > 0.3)) n++;
  return std::min(n, 2);
}
static int litterNear(const Person& p) { int n = 0; for (auto& l : S->litter) if (std::fabs(l.i - p.x) < 3 && std::fabs(l.j - p.y) < 3) n += l.kind == "sick" ? 2 : 1; return std::min(n, 6); }
bool winter() { if (level().noWinter) return false; int m = fl(S->day / MONTH) % 12; return m >= 10 || m <= 1; }

static void walkToWait(Person& p, double dt);
struct CallSpot { double x, y; std::string pose; int obj; bool hasFace = false; Pt face; };
static CallSpot callSpot(const Room& r, const Person& p);
static bool drinkErrand(Person& p, double dt);

static void patientUpdate(Person& p, double dt) {
  double days = dt / DAY;
  // needs and mood
  if (p.state != "home" && p.state != "inRoom") {
    p.thirst = std::min(1.0, p.thirst + days * 0.22);
    p.bladder = std::min(1.0, p.bladder + days * 0.1);
    if (p.state != "toReception") p.health = std::max(0.0, p.health - days * 0.045);
    double mood = -0.015;
    if (p.state == "queue" || p.state == "needRoom" || p.state == "regWait") {
      mood -= p.sitting ? 0.008 : 0.03;
      // nobody waits for ever: after a while (a bit longer with a seat) one gives up
      p.waitDays += days * (p.sitting ? 0.8 : 1);
      if (!p.patience) p.patience = (9 + rnd() * 5) * diffSet().patience * (p.emergency ? 3 : 1);
      if (p.waitDays > p.patience && !p.called) { S->stats.left++; repAdd(-5); news(p.name + " was tired of waiting and went home.", "bad"); sendHome(p, "fed up", true); return; }
      mood -= p.thirst > 0.8 ? 0.03 : 0; mood -= p.bladder > 0.9 ? 0.05 : 0;
    } else if (p.state == "inRoom") p.waitDays = 0;
    if (p.state == "inRoom") mood += 0.02 * perk(roomById(p.room), "cosy");
    mood += near(p, "plant") * 0.012 + near(p, "magazines") * 0.02 + near(p, "radiator") * 0.008 - litterNear(p) * 0.02;
    // winter: a radiator nearby keeps people happy, a cold corridor does not
    if (winter()) mood += near(p, "radiator") ? 0.01 : -0.012;
    // very unhappy or very ill people are sick on the floor now and then
    if ((p.happy < 0.25 || p.health < 0.3) && p.state != "inRoom" && rnd() < days * 0.12 && S->inside[idx(fl(p.x), fl(p.y))] && !S->room[idx(fl(p.x), fl(p.y))]) {
      S->litter.push_back({p.x + rand2(-0.2, 0.2), p.y + 0.3, S->nextId++, rnd() * 6, "sick"});
      for (auto& q : S->people) if (q.get() != &p && q->kind == "patient" && std::fabs(q->x - p.x) + std::fabs(q->y - p.y) < 3) q->happy = std::max(0.0, q->happy - 0.05);
      if (onSick) onSick(p);
    }
    p.happy = clampd(p.happy + mood * days, 0, 1);
    if (p.happy <= 0.08 && p.state != "toReception") { S->stats.left++; repAdd(-6); news(p.name + " got fed up with waiting and went home.", "bad"); sendHome(p, "fed up", true); return; }
    if (p.health <= 0) { S->stats.collapsed++; repAdd(-12); news(p.name + " collapsed and was rushed to St. Elsewhere.", "bad"); if (onCollapse) onCollapse(p); sendHome(p, "collapsed", true); p.carried = true; return; }
  }
  auto desk = [] { for (auto& o : S->objs) if (o->type == "reception") return o; return OP(); };
  if (p.state == "toReception") {
    OP d = desk();
    if (!d) {
      // nowhere to register: wait in the hall
      if (!p.waitAt) { p.waitAt = waitSpot(p, S->ent.i, S->ent.j); goWait(p); }
      walkToWait(p, dt);
      if (S->day - (p.arrivedHall ? p.arrivedHall : S->day) > 0.1) pa("needRecep");
      if (!p.arrivedHall) p.arrivedHall = S->day;
      return;
    }
    if (!has(S->regQueue, p.id)) { S->regQueue.push_back(p.id); dropWait(p); }
    p.state = "regWait";
  } else if (p.state == "regWait") {
    OP d = desk();
    if (!d) { p.state = "toReception"; return; }
    // a line in front of the desk: the first five stand in it, the others sit down nearby
    int k = (int)(std::find(S->regQueue.begin(), S->regQueue.end(), p.id) - S->regQueue.begin());
    if (k >= (int)S->regQueue.size()) k = -1;
    Spot sp = *spot(*d, 'p'); int dx = d->turn ? 1 : 0, dy = d->turn ? 0 : 1;
    double lx = sp.x + dx * k * 0.72, ly = sp.y + dy * k * 0.72;
    bool lineOk = k < 5 && inMap(fl(lx), fl(ly)) && S->inside[idx(fl(lx), fl(ly))] && !S->room[idx(fl(lx), fl(ly))] && !S->block[idx(fl(lx), fl(ly))];
    if (k == 0 && p.atDesk) {
      PP rec = d->staff ? personById(d->staff) : nullptr;
      if (rec && rec->state != "duty") rec = nullptr;
      if (rec) {
        p.t += dt;
        if (p.t > 1.0) {
          p.t = 0; S->regQueue.erase(S->regQueue.begin()); p.atDesk = false; p.regK = -1; S->stats.registered++;
          if (!joinQueue(p, "gp")) { p.state = "needRoom"; p.need = "gp"; p.needSince = S->day; }
        }
      } else if (S->day > (p.deskSince ? p.deskSince : S->day) + 0.5) {
        bool any = false; for (auto& q : S->people) if (q->role == "receptionist" && q->state != "leave") any = true;
        if (!any) pa("needRecep");
      }
      return;
    }
    if (lineOk || k == 0) {
      if (p.regK != k || !p.inLine) { dropWait(p); p.regK = k; p.inLine = true; goTo(p, k == 0 ? sp.x : lx, k == 0 ? sp.y : ly); }
      if (p.path) { if (stepWalk(p, dt) && k == 0) { p.atDesk = true; p.deskSince = S->day; face(p, sp.x - dx, sp.y - dy); } }
      else if (k == 0) { p.atDesk = true; p.deskSince = S->day; face(p, sp.x - dx, sp.y - dy); }
      else face(p, sp.x - dx, sp.y - dy);
      return;
    }
    if (p.inLine) { p.inLine = false; dropWait(p); }
    if (!p.waitAt) { p.waitAt = waitSpot(p, fl(sp.x), fl(sp.y)); goWait(p); }
    walkToWait(p, dt);
  } else if (p.state == "queue") {
    RP r = roomById(p.queueRoom);
    if (!r) { p.state = "decide"; return; }
    // little errands while waiting
    if (p.errand.empty() && !p.called && p.thirst > 0.7) {
      bool any = false; for (auto& o : S->objs) if (o->type == "drinks" || o->type == "cooler") any = true;
      if (any) { p.errand = "drink"; dropWait(p); p.path = false; }
    }
    if (p.errand.empty() && !p.called && p.bladder > 0.85 && hasRoom("toilets") && r->type != "toilets") { p.queueBack = r->id; leaveQueue(p); dropWait(p); joinQueue(p, "toilets"); return; }
    if (p.errand == "drink") { if (drinkErrand(p, dt)) { p.errand.clear(); dropWait(p); } return; }
    if (p.called) {
      CallSpot m = callSpot(*r, p);
      if (!p.goingIn) { dropWait(p); goTo(p, m.x, m.y); p.goingIn = true; }
      if (stepWalk(p, dt)) { p.goingIn = false; p.called = false; p.state = "inRoom"; p.room = r->id; p.t = 0; p.pose = m.pose; p.useObj = m.obj; if (m.hasFace) face(p, m.face.x, m.face.y); }
      return;
    }
    // the next in line waits right at the door, so the room is never idle for long
    bool head = !r->queue.empty() && r->queue[0] == p.id && r->type != "toilets";
    if (head && !(p.waitAt && p.waitAt->door)) {
      Pt f = doorFront(*r);
      freeSeat(p); WaitAt w; w.x = f.x + 0.5 + rand2(-0.15, 0.15); w.y = f.y + 0.5 + rand2(-0.15, 0.15); w.door = true; p.waitAt = w; goTo(p, w.x, w.y); p.onSeat = false; p.pose.clear();
    }
    if (!head && p.waitAt && p.waitAt->door) dropWait(p);
    if (!p.waitAt) { Pt f = doorFront(*r); p.waitAt = waitSpot(p, (int)f.x, (int)f.y); goWait(p); }
    walkToWait(p, dt);
    if (head && !p.path) { Pt di = doorInner(*r); face(p, di.x + 0.5, di.y + 0.5); }
  } else if (p.state == "inRoom") {
    RP r = roomById(p.room);
    if (!r) { p.state = "decide"; p.pose.clear(); return; }
    const RoomDef& def = r->def();
    PP st = !def.staff.empty() ? personById(r->staff) : nullptr;
    if (!def.staff.empty() && (!st || st->state != "duty")) { p.t = std::max(0.0, p.t - dt * 0.2); return; }  // waits for the doctor to come back
    double speed = st ? (0.75 + st->skill * 0.08) * (1 - 0.4 * st->fatigue) : 1;
    p.t += dt * speed;
    if (st) st->fatigue = std::min(1.0, st->fatigue + dt * 0.004);
    if (p.t >= def.time * (1 - 0.08 * perk(r, "tidy"))) {
      p.t = 0;
      if (r->type == "toilets") erase1(r->users, p.id); else r->patient = 0;
      // done: get off the furniture (a short step, not a jump) and walk out through the door; the result counts there
      OP on = objById(S->block[idx(fl(p.x), fl(p.y))]);
      p.pose.clear(); p.useObj = 0; p.state = "leaving"; p.path = false;
      if (on) {
        Pt di = doorInner(*r); const auto& f = field(idx((int)di.x, (int)di.y)); auto [fw, fh] = foot(*on); std::vector<std::array<int, 2>> cand;
        if (on->turn) for (int y = on->j; y < on->j + fh; y++) cand.push_back({on->i + fw, y}); else for (int x = on->i; x < on->i + fw; x++) cand.push_back({x, on->j + fh});
        for (int y = on->j - 1; y <= on->j + fh; y++) for (int x = on->i - 1; x <= on->i + fw; x++) cand.push_back({x, y});
        for (auto& [x, y] : cand) if (inMap(x, y) && !S->block[idx(x, y)] && S->room[idx(x, y)] == r->id && f[idx(x, y)] >= 0) { p.stepOff = StepOff{p.x, p.y, x + 0.5, y + 0.5, 0}; break; }
      }
    }
  } else if (p.state == "leaving") {
    RP r = roomById(p.room);
    if (!r) { p.state = "decide"; p.stepOff.reset(); return; }
    if (p.stepOff) {
      auto& so = *p.stepOff; so.k = std::min(1.0, so.k + dt * 2.6);
      p.x = so.x0 + (so.x1 - so.x0) * so.k; p.y = so.y0 + (so.y1 - so.y0) * so.k; p.moving = true; p.walk += dt * 1.5; setDir(p, so.x1 - so.x0, so.y1 - so.y0);
      if (so.k >= 1) p.stepOff.reset();
      return;
    }
    Pt di = doorInner(*r);
    if (!p.path && (fl(p.x) != di.x || fl(p.y) != di.y)) goTo(p, di.x + 0.5, di.y + 0.5);
    if (!p.path || stepWalk(p, dt)) { p.path = false; p.state = "inRoom"; treat(p, r); }
  } else if (p.state == "needRoom") {
    if (hasRoom(p.need)) { if (p.need == "gp") joinQueue(p, "gp"); else nextStep(p); return; }
    if (!p.waitAt) { p.waitAt = waitSpot(p, S->ent.i, S->ent.j - 2); goWait(p); }
    walkToWait(p, dt);
    if (S->day - p.needSince > 5) { S->stats.left++; repAdd(-4); news(p.name + " gave up waiting for a " + ROOMS.at(p.need).name + ".", "bad"); sendHome(p, "no room", true); }
  } else if (p.state == "decide") nextStep(p);
  else if (p.state == "home") {
    if (!p.path) goTo(p, S->exit.i + 0.5, S->exit.j + 0.5);
    if (p.carried) { p.x += dt * 4; if (p.x > S->W) p.gone = true; return; }
    if (stepWalk(p, dt) || (fl(p.x) == S->exit.i && fl(p.y) == S->exit.j)) p.gone = true;
  }
}
static void walkToWait(Person& p, double dt) {
  if (!p.waitAt) return;
  const WaitAt w = *p.waitAt;
  if (p.sitting) { p.sitT += dt; return; }
  if (stepWalk(p, dt)) {
    if (!w.seat.empty()) {
      p.onSeat = true;  // stays on the free tile in front; the drawing puts the figure onto the seat
      p.sitting = true; p.pose = "sit";
      // sit facing out of the bench
      OP o = objById(w.obj); if (o) { p.back = false; p.flip = o->turn; }
    } else if (!p.idleT || (p.idleT -= dt) < 0) { p.idleT = 2 + rnd() * 4; if (rnd() < 0.3) p.flip = !p.flip; }
  } else { p.onSeat = false; if (p.pose == "sit") p.pose.clear(); }
}
// the spot inside the room where the patient is treated
static CallSpot callSpot(const Room& r, const Person& p) {
  if (r.type == "toilets") {
    OP o;
    for (auto& c : roomObjs(r)) if (c->type == "cubicle") {
      bool used = false; for (auto& q : S->people) if (q.get() != &p && q->useObj == c->id) used = true;
      if (!used) { o = c; break; }
    }
    if (!o) o = mainObj(r);
    Spot s = *spot(*o, 'p'); return {s.x, s.y, "in", o->id};
  }
  OP m = mainObj(r); Spot s = *spot(*m, 'p'); auto st = spot(*m, 's');
  CallSpot c{s.x, s.y, s.pose, m->id};
  if (st) { c.hasFace = true; c.face = {st->x, st->y}; }
  return c;
}
static void dropCan(Person& p) {
  // a can goes into a bin nearby – or onto the floor
  int i = fl(p.x), j = fl(p.y);
  for (auto& o : S->objs) if (o->type == "bin" && std::abs(o->i - i) + std::abs(o->j - j) <= 6) return;
  if (rnd() < 0.6) S->litter.push_back({p.x + rand2(-0.3, 0.3), p.y + rand2(-0.3, 0.3), S->nextId++, rnd() * 6, ""});
}
static bool drinkErrand(Person& p, double dt) {
  if (!p.drinkObj) {
    OP best; double bd = 1e9;
    for (auto& o : S->objs) if (o->type == "drinks" || o->type == "cooler") {
      Spot s = *spot(*o, 'p'); int users = 0; for (auto& q : S->people) if (q.get() != &p && q->drinkObj == o->id) users++;
      double d = dist(p, fl(s.x), fl(s.y)) + users * 8; if (d < bd) { bd = d; best = o; }
    }
    if (!best || bd > 60) return true;
    p.drinkObj = best->id; Spot s = *spot(*best, 'p'); goTo(p, s.x, s.y); p.drinkT = 0;
  }
  OP o = objById(p.drinkObj); if (!o) { p.drinkObj = 0; return true; }
  Spot s = *spot(*o, 'p');
  // somebody else is at the machine: wait a step back until it is free
  bool before = false;
  for (auto& q : S->people) if (q.get() != &p && q->drinkObj == o->id && q->atMachine && q->errand == "drink" && q->state == "queue") before = true;
  if (before && !p.atMachine) {
    int bi = fl(s.x) + (o->turn ? 1 : 0), bj = fl(s.y) + (o->turn ? 0 : 1);
    if (!p.path && (fl(p.x) != bi || fl(p.y) != bj) && inMap(bi, bj) && !S->block[idx(bi, bj)]) goTo(p, bi + 0.5, bj + 0.5);
    if (p.path) stepWalk(p, dt);
    return false;
  }
  if (!p.atMachine && (std::fabs(p.x - s.x) > 0.05 || std::fabs(p.y - s.y) > 0.05)) { if (!p.path) goTo(p, s.x, s.y); stepWalk(p, dt); if (p.path) return false; }
  p.atMachine = true;
  face(p, s.x, s.y - 1);
  p.drinkT += dt;
  if (p.drinkT > 1.2) {
    p.thirst = 0; p.bladder = std::min(1.0, p.bladder + 0.3); p.happy = std::min(1.0, p.happy + 0.05);
    if (o->type == "drinks") { earn(OBJ.at("drinks").price, "drinks"); fxText(p.x, p.y, "+$20", "#9fe08a"); if (onDrink) onDrink(p); dropCan(p); }
    p.drinkObj = 0; p.atMachine = false;
    return true;
  }
  return false;
}

/* ---------- staff ---------- */
static Spot staffSpot(const Room& r) {
  OP m = mainObj(r); auto s = m ? spot(*m, 's') : std::nullopt;
  if (s) { s->obj = m->id; return *s; }
  for (auto& a : roomObjs(r)) if (a->def().s.has) { Spot s2 = *spot(*a, 's'); s2.obj = a->id; return s2; }
  Spot d; d.x = r.door.i + 0.5; d.y = r.door.j + 0.5; d.pose = "stand"; return d;
}
static void faceJob(Person& p, const RP& r, const OP& desk) {
  if (desk) { Spot s = *spot(*desk, 'p'); face(p, s.x, s.y); return; }
  OP m = mainObj(*r); if (!m) return;
  auto s = spot(*m, 'p'); if (s) face(p, s->x, s->y);
}
void unassign(Person& p) {
  if (!p.job) return;
  RP r = roomById(p.job); if (r && r->staff == p.id) r->staff = 0;
  OP o = objById(p.job); if (o && o->staff == p.id) o->staff = 0;
  p.job = 0; p.path = false; p.pose.clear();
}
// somebody already stands or sits on this tile (people on the move do not count)
static bool occupied(int i, int j, const Person* me) {
  for (auto& q : S->people) if (q.get() != me && !q->path && fl(q->x) == i && fl(q->y) == j && q->state != "home") return true;
  return false;
}
static std::optional<std::array<int, 2>> randomCorridor(const Person& p) {
  for (int n = 0; n < 20; n++) {
    int i = randi(S->bld.i0, S->bld.i1 - 1), j = randi(S->bld.j0, S->bld.j1 - 1);
    if (S->room[idx(i, j)] || S->block[idx(i, j)] || occupied(i, j, &p)) continue;
    if (isKey(i, j)) continue;
    // nearby, unless one is still outside (new staff come in from the street)
    bool outside = !S->inside[idx(fl(p.x), fl(p.y))];
    if (!outside && std::fabs(i - p.x) + std::fabs(j - p.y) > 8) continue;
    if (dist(p, i, j) < 9999) return std::array<int, 2>{i, j};
  }
  return std::nullopt;
}
static void research(Person& p, const RP& r, double dt);
static void handyUpdate(Person& p, double dt);
static void staffUpdate(Person& p, double dt) {
  if (p.state == "leave") {
    if (!p.path) goTo(p, S->exit.i + 0.5, S->exit.j + 0.5);
    if (stepWalk(p, dt) || (fl(p.x) == S->exit.i && fl(p.y) == S->exit.j)) p.gone = true;
    return;
  }
  // tired: off to the staff room (not in the middle of a treatment)
  bool busy = false;
  if (p.job) { RP r = roomById(p.job); if (r && r->patient) { PP q = personById(r->patient); busy = q && q->state == "inRoom"; } }
  if (p.state == "course") {
    // off on a course: walk out, stay away, come back cleverer
    if (!p.away) { if (!p.path) goTo(p, S->exit.i + 0.5, S->exit.j + 0.5); if (stepWalk(p, dt) || (fl(p.x) == S->exit.i && fl(p.y) == S->exit.j)) { p.away = true; p.path = false; } return; }
    if (S->day >= p.courseUntil) {
      p.away = false; p.state = "idle"; p.x = S->spawn.i + 0.5; p.y = S->spawn.j + 0.5; p.fatigue = 0; p.morale = std::min(1.0, (p.morale ? p.morale : 0.7) + 0.2);
      if (p.course == "psych") { p.psych = true; news(p.name + " is back from the course – a fully trained psychiatrist now.", "good"); }
      else { p.skill = std::min(5, p.skill + 1); p.wage = std::round(p.wage * 1.12 / 10) * 10; news(p.name + " is back from the course – now " + rank(p) + ", skill " + std::to_string(p.skill) + " of 5.", "good"); }
    }
    return;
  }
  if (p.state != "rest" && p.fatigue > 1 - S->policy.rest && hasRoom("staff") && !busy && !p.task) {
    unassign(p); p.state = "rest"; p.restAt.reset();
  }
  if (p.state == "rest") {
    auto srs = roomsOf("staff");
    if (srs.empty()) { p.state = "idle"; return; }
    RP sr = srs[0];
    if (!p.restAt) {
      std::set<std::string> taken;
      for (auto& q : S->people) if (q.get() != &p && q->state == "rest" && q->restAt) taken.insert(q->restAt->k);
      bool found = false;
      for (auto& o : roomObjs(*sr)) { for (auto& s : seats(*o)) { std::string k = std::to_string(o->id) + ":" + std::to_string(s.n); if (!taken.count(k)) { p.restAt = RestAt{s.x, s.y, k, true, o->turn}; found = true; break; } } if (found) break; }
      if (!found) {
        // no seat left: stand somewhere free in the room, not on top of somebody else
        std::set<std::string> taken2;
        for (auto& q : S->people) if (q.get() != &p && q->restAt && !q->restAt->sit) taken2.insert(std::to_string(fl(q->restAt->x)) + "," + std::to_string(fl(q->restAt->y)));
        std::vector<std::array<int, 2>> free2;
        auto objs = roomObjs(*sr);
        for (int j = sr->j0; j < sr->j0 + sr->h; j++) for (int i = sr->i0; i < sr->i0 + sr->w; i++) {
          if (S->block[idx(i, j)] || (i == sr->door.i && j == sr->door.j) || occupied(i, j, &p) || taken2.count(std::to_string(i) + "," + std::to_string(j))) continue;
          bool fr = false; for (auto& o : objs) for (auto& [x, y] : fronts(*o)) if (x == i && y == j) fr = true;
          if (fr) continue;
          free2.push_back({i, j});
        }
        std::array<int, 2> t = !free2.empty() ? pick(free2) : std::array<int, 2>{sr->door.i, sr->door.j};
        p.restAt = RestAt{t[0] + 0.5 + rand2(-0.15, 0.15), t[1] + 0.5 + rand2(-0.15, 0.15), "floor" + std::to_string(p.id), false, false};
      }
      if (p.restAt->sit) {
        OP sofa2 = objById(std::atoi(p.restAt->k.c_str())); auto [fw, fh] = foot(*sofa2);
        goTo(p, sofa2->turn ? sofa2->i + fw + 0.5 : p.restAt->x, sofa2->turn ? p.restAt->y : sofa2->j + fh + 0.5);
      } else goTo(p, p.restAt->x, p.restAt->y);
    }
    if (p.path) { stepWalk(p, dt); p.pose.clear(); return; }
    if (p.restAt->sit) { p.pose = "sit"; p.back = false; p.flip = p.restAt->turn; }
    p.fatigue = std::max(0.0, p.fatigue - dt * 0.06 * (1 + 0.35 * perk(sr, "perk") + 0.15 * perk(sr, "cosy")));
    if (p.fatigue < 0.05) { p.state = "idle"; p.restAt.reset(); p.pose.clear(); }
    return;
  }
  if (p.role == "handyman") { handyUpdate(p, dt); return; }
  // on duty in a room or at the desk
  if (p.job) {
    RP r = p.role == "receptionist" ? nullptr : roomById(p.job); OP desk = p.role == "receptionist" ? objById(p.job) : nullptr;
    if (!r && !desk) { p.job = 0; p.state = "idle"; return; }
    Spot sp = desk ? *spot(*desk, 's') : staffSpot(*r);
    if (p.state != "duty") {
      if (!p.path) { goTo(p, sp.x, sp.y); p.state = "toJob"; }
      if (stepWalk(p, dt)) {
        p.state = "duty"; p.pose = sp.pose == "sit" ? "sit" : ""; p.sitObj = sp.pose == "sit" ? (desk ? desk->id : sp.obj) : 0; faceJob(p, r, desk);
        if (p.sitObj) { OP so = objById(p.sitObj); if (so) { p.back = false; p.flip = so->turn; } }
      } else p.pose.clear();
    } else {
      p.fatigue = std::min(1.0, p.fatigue + dt * (hasRoom("staff") ? 0.0035 : 0.0018));
      if (r && r->type == "research") research(p, r, dt);
      if (std::fabs(p.x - sp.x) + std::fabs(p.y - sp.y) > 0.05) { p.state = "toJob"; p.path = false; }
    }
    return;
  }
  // nothing to do: stroll about a little
  p.state = "idle"; p.pose.clear();
  if (!p.path) { if ((p.idleT -= dt) < 0) { p.idleT = 3 + rnd() * 4; auto t = randomCorridor(p); if (t) goTo(p, (*t)[0] + 0.5, (*t)[1] + 0.5); } }
  else stepWalk(p, dt);
  p.fatigue = std::max(0.0, p.fatigue - dt * 0.002);
}
// every second: free staff take free jobs
static void assignJobs() {
  auto freeOf = [](const std::string& role, bool psych) {
    std::vector<PP> out;
    for (auto& q : S->people) if (q->kind == "staff" && q->role == role && !q->job && q->state != "rest" && q->state != "leave" && q->state != "course" && (!psych || q->psych) && q->fatigue < 1 - S->policy.rest) out.push_back(q);
    return out;
  };
  static const std::vector<std::string> order = {"gp", "pharmacy", "psych", "sunlamp", "shrinker", "scope", "exam", "research"};
  auto ord = [](const std::string& t) { auto it = std::find(order.begin(), order.end(), t); return it == order.end() ? -1 : (int)(it - order.begin()); };
  std::vector<RP> rooms;
  for (auto& r : S->rooms) if (!r->def().staff.empty() && !r->staff && !r->building) rooms.push_back(r);
  std::stable_sort(rooms.begin(), rooms.end(), [&](const RP& a, const RP& b) {
    int ra = a->type == "research", rb = b->type == "research";
    if (ra != rb) return ra < rb;
    if (a->queue.size() != b->queue.size()) return a->queue.size() > b->queue.size();
    return ord(a->type) < ord(b->type);
  });
  for (auto& r : rooms) {
    const RoomDef& def = r->def();
    auto cands = freeOf(def.staff, def.psych);
    // keep the psychiatrists for psychiatry if a psychiatry room is waiting
    bool psychWaits = false; for (auto& q : S->rooms) if (q->type == "psych" && !q->staff) psychWaits = true;
    if (!def.psych && def.staff == "doctor" && psychWaits) { std::vector<PP> non; for (auto& q : cands) if (!q->psych) non.push_back(q); if (!non.empty()) cands = non; }
    if (cands.empty()) continue;
    std::stable_sort(cands.begin(), cands.end(), [&](const PP& a, const PP& b) { return dist(*a, r->door.i, r->door.j) < dist(*b, r->door.i, r->door.j); });
    PP s = cands[0]; s->job = r->id; s->state = "toJob"; s->path = false; r->staff = s->id;
  }
  for (auto& desk : S->objs) if (desk->type == "reception" && !desk->staff) {
    auto c = freeOf("receptionist", false); if (c.empty()) continue;
    c[0]->job = desk->id; c[0]->state = "toJob"; c[0]->path = false; desk->staff = c[0]->id;
  }
  // a psychiatrist in an ordinary room moves on when the psychiatry is empty
  for (auto& r : S->rooms) if (r->type == "psych" && !r->staff && !r->building) {
    for (auto& q : S->people) {
      RP j = q->job ? roomById(q->job) : nullptr;
      if (q->kind == "staff" && q->psych && j && j->type != "psych" && !j->patient) { unassign(*q); break; }
    }
  }
}
// call the next patient into every room that is ready
static void callPatients() {
  for (auto& r : S->rooms) {
    if (r->building || r->queue.empty() || !roomReady(*r)) continue;
    if (r->type == "toilets") {
      int cubes = 0; for (auto& o : roomObjs(*r)) if (o->type == "cubicle") cubes++;
      if ((int)r->users.size() >= cubes) continue;
      int pid = 0; for (int id : r->queue) { PP q = personById(id); if (q && !q->called && q->errand.empty()) { pid = id; break; } }
      if (!pid) continue;
      PP q = personById(pid); erase1(r->queue, pid); r->users.push_back(pid); q->called = true; q->queueRoom = r->id;
      continue;
    }
    int pid = 0; for (int id : r->queue) { PP q = personById(id); if (q && q->errand.empty()) { pid = id; break; } }
    if (!pid) continue;
    PP q = personById(pid);
    erase1(r->queue, pid); r->patient = pid; q->called = true;
  }
}
static void handyUpdate(Person& p, double dt) {
  if (!p.task) {
    // the most urgent job nearby
    std::optional<Task> best; double bs = 1e9;
    for (auto& o : S->objs) {
      if (o->def().machine && o->wear > 0.55) { double s = (o->broken ? 0 : 30) + dist(p, o->i, o->j) * 0.3; if (s < bs) { bs = s; best = Task{"fix", o->id}; } }
      if (o->type == "plant" && o->water < 0.35) { double s = 40 + dist(p, o->i, o->j) * 0.3; if (s < bs) { bs = s; best = Task{"water", o->id}; } }
    }
    for (auto& l : S->litter) { double s = 25 + dist(p, fl(l.i), fl(l.j)) * 0.3; if (s < bs) { bs = s; best = Task{"litter", l.id}; } }
    if (best) {
      bool other = false; for (auto& q : S->people) if (q.get() != &p && q->task && q->task->id == best->id) other = true;
      if (!other) { p.task = best; p.path = false; p.t = 0; }
    }
  }
  if (p.task) {
    Task t = *p.task;
    double tx, ty;
    if (t.kind == "litter") {
      const Litter* l = nullptr; for (auto& x : S->litter) if (x.id == t.id) l = &x;
      if (!l) { p.task.reset(); return; }
      tx = l->i; ty = l->j;
    } else {
      OP o = objById(t.id); if (!o) { p.task.reset(); return; }
      if (!p.path && !p.working) {
        // a free tile next to the piece, not where the doctor or the patient belong
        auto [fw, fh] = foot(*o); std::set<std::string> sp;
        for (char w : {'s', 'p'}) { auto q = spot(*o, w); if (q) sp.insert(std::to_string(fl(q->x)) + "," + std::to_string(fl(q->y))); }
        std::optional<std::array<int, 2>> bt; double bd = 1e9;
        for (int j = o->j - 1; j <= o->j + fh; j++) for (int i = o->i - 1; i <= o->i + fw; i++) {
          bool inside = i >= o->i && i < o->i + fw && j >= o->j && j < o->j + fh, corner = (i < o->i || i >= o->i + fw) && (j < o->j || j >= o->j + fh);
          if (inside || corner || !inMap(i, j) || S->block[idx(i, j)] || S->room[idx(i, j)] != o->room || sp.count(std::to_string(i) + "," + std::to_string(j)) || occupied(i, j, &p)) continue;
          double d = dist(p, i, j); if (d < 9999 && d < bd) { bd = d; bt = std::array<int, 2>{i, j}; }
        }
        if (bt) p.taskAt = Pt{(*bt)[0] + 0.5, (*bt)[1] + 0.5};
        else { auto s = spot(*o, 's'); p.taskAt = s && s->pose != "in" ? Pt{s->x, s->y} : Pt{o->i + fw / 2.0, o->j + fh + 0.5}; }
      }
      tx = p.taskAt ? p.taskAt->x : o->i + 0.5; ty = p.taskAt ? p.taskAt->y : o->j + 0.5;
    }
    if (!p.path && !p.working) goTo(p, tx, ty);
    if (!p.working) { if (stepWalk(p, dt)) { p.working = true; p.t = 0; } else return; }
    p.t += dt; p.pose.clear();
    if (p.t > (t.kind == "fix" ? 3 : 1.2)) {
      if (t.kind == "litter") S->litter.erase(std::remove_if(S->litter.begin(), S->litter.end(), [&](const Litter& x) { return x.id == t.id; }), S->litter.end());
      else {
        OP o = objById(t.id);
        if (o) {
          if (t.kind == "fix") { o->wear = 0; if (o->broken) { RP r = roomById(o->room); news("The " + (r ? r->def().name : o->def().name) + " is working again.", "good"); } o->broken = false; }
          else o->water = 1;
        }
      }
      p.task.reset(); p.working = false; p.fatigue = std::min(1.0, p.fatigue + 0.03);
    }
    return;
  }
  p.state = "idle";
  if (!p.path) { if ((p.idleT -= dt) < 0) { p.idleT = 3 + rnd() * 3; auto t = randomCorridor(p); if (t) goTo(p, (*t)[0] + 0.5, (*t)[1] + 0.5); } }
  else stepWalk(p, dt);
}

/* ---------- running the hospital: bank, prices, policy, courses ---------- */
std::string rank(const Person& p) { return p.role != "doctor" ? STAFF.at(p.role).name : p.skill >= 5 ? "Consultant" : p.skill >= 3 ? "Doctor" : "Junior Doctor"; }
double borrow(double v) { double room = level().loanMax - S->loan; v = std::min(v, room); if (v <= 0) return 0; S->loan += v; earn(v, "loan"); return v; }
double repay(double v) { v = std::min({v, S->loan, std::max(0.0, S->money)}); if (v <= 0) return 0; S->loan -= v; pay(v, "repay"); return v; }
double courseCost(const Person& p, const std::string& kind) { return kind == "psych" ? 2500 : 600 * p.skill; }
bool canCourse(const Person& p, const std::string& kind) {
  return (p.role == "doctor" || p.role == "nurse") && p.state != "course" && !p.fired && (kind == "psych" ? p.role == "doctor" && !p.psych && p.skill >= 3 : p.skill < 5);
}
bool sendCourse(Person& p, const std::string& kind) {
  if (!canCourse(p, kind)) return false;
  pay(courseCost(p, kind), "training");
  unassign(p); p.state = "course"; p.course = kind; p.courseUntil = S->day + (kind == "psych" ? 12 : 8); p.path = false; p.pose.clear(); p.restAt.reset();
  return true;
}

/* ---------- research: rooms first, then better cures and diagnosis ---------- */
std::optional<Goal> researchGoal() {
  for (auto& t : level().locked) if (!S->research.done.count(t)) return Goal{"room", t, RESEARCH.count(t) ? RESEARCH[t] : 20};
  if (S->research.steps < 10) return Goal{S->research.steps % 2 ? "diag" : "cure", "", IMPROVE};
  return std::nullopt;
}
static void research(Person& p, const RP& r, double dt) {
  auto g = researchGoal(); if (!g) return;
  S->research.pts += (dt / DAY) * (0.5 + p.skill * 0.22) * (1 + 0.1 * perk(r, "smart")) * (1 - 0.3 * p.fatigue);
  if (S->research.pts < g->need) return;
  S->research.pts = 0;
  if (g->kind == "room") { S->research.done.insert(g->type); news("Research: the " + ROOMS.at(g->type).name + " can be built now!", "good"); if (onResearch) onResearch(); }
  else {
    S->research.steps++;
    double& v = g->kind == "cure" ? S->research.cure : S->research.diag; v = std::round((v + 0.04) * 100) / 100;
    news(g->kind == "cure" ? "Research: all treatments work a little better." : "Research: diagnosis is a little quicker now.", "good");
  }
}

/* ---------- staff morale and pay rises ---------- */
static double fairWage(const Person& p) { const StaffDef& d = STAFF.at(p.role); return d.wage[0] + (d.wage[1] - d.wage[0]) * ((p.skill - 1) / 4.0) + (p.psych ? 250 : 0); }
static void morale() {
  bool rest = hasRoom("staff");
  for (auto& p : std::vector<PP>(S->people)) {
    if (p->kind != "staff" || p->state == "leave" || p->state == "course") continue;
    double m = 0.012;
    if (p->fatigue > 0.85) m -= 0.05;
    if (!rest) m -= 0.012;
    if (p->wage < fairWage(*p) * 0.95) m -= 0.01;
    if (p->wage > fairWage(*p) * 1.1) m += 0.01;
    p->morale = clampd(p->morale + m, 0, 1);
    // fed up for too long: hands in the notice
    if (p->morale <= 0.02 && rnd() < 0.15) { news(p->name + " has had enough and quits.", "bad"); fire(*p); }
  }
}
/* ---------- the fax: news that needs an answer ---------- */
static void fax(Fax f) { S->fax.push_back(f); if (onFax) onFax(); }
static void demands() {
  PP p;
  for (auto& q : S->people) if (q->kind == "staff" && q->state != "leave" && q->state != "course" && q->morale < 0.4 && !(q->asked > S->day - 60)) { p = q; break; }
  if (!p) return;
  p->asked = S->day;
  double ask = std::round(std::max(60.0, p->wage * rand2(0.1, 0.2)) / 10) * 10;
  Fax f; f.kind = "raise"; f.id = p->id; f.ask = ask; f.title = "A WORD ABOUT MONEY";
  f.text = p->name + " (" + rank(*p) + ") is unhappy and asks for $" + money(ask) + " more a month. Refuse, and " + (female(p->spr) ? "she" : "he") + " may well leave.";
  f.yes = "Pay $" + money(ask) + " more"; f.no = "Refuse";
  fax(f);
  pa("raise");
}
static void startEmergency(const Fax& f);
std::vector<PP> infected() { std::vector<PP> out; for (auto& p : S->people) if (p->kind == "patient" && p->infected && p->state != "home") out.push_back(p); return out; }
void answerFax(bool yes) {
  if (S->fax.empty()) return;
  Fax f = S->fax.front(); S->fax.pop_front();
  if (f.kind == "raise") {
    PP p = personById(f.id); if (!p) return;
    if (yes) { p->wage += f.ask; p->morale = std::min(1.0, p->morale + 0.45); }
    else { p->morale = std::max(0.0, p->morale - 0.1); if (rnd() < 0.5) { news(p->name + " did not get the rise and walked out.", "bad"); fire(*p); } }
  } else if (f.kind == "emergency") { if (yes) startEmergency(f); }
  else if (f.kind == "epidemic") {
    if (!S->epi) return;
    if (yes) { pay(f.fine, "fines"); repAdd(-25); news("Epidemic declared: fine of $" + money(f.fine) + " paid. The infected patients are treated in peace.", "bad"); S->epi->declared = true; S->epi->until = S->day + 9999; }
    else news("Cover-up! Cure every " + DIS.at(S->epi->dis).name + " case before the inspector comes.", "need");
  }
}

/* ---------- events: emergencies, visitors, epidemics, earthquakes ---------- */
static bool due(const std::string& kind, double first) {
  const Events& e = level().events;
  double every = kind == "emergency" ? e.emergency : kind == "vip" ? e.vip : kind == "epidemic" ? e.epidemic : e.quake;
  if (!every) return false;
  if (!S->next.count(kind)) S->next[kind] = first + every * rand2(0.6, 1.1);
  if (S->day < S->next[kind]) return false;
  S->next[kind] = S->day + every * rand2(0.8, 1.25);
  return true;
}
// emergencies: a group of patients with one known ailment, a time limit and a bonus
static void offerEmergency() {
  auto ks = knownDiseases(); std::vector<std::string> ok;
  for (auto& k : ks) if (hasRoom(DIS.at(k).cure)) ok.push_back(k);
  if (ks.empty()) return;
  std::string dk = pick(!ok.empty() ? ok : ks);
  const Disease& d = DIS.at(dk);
  int n = randi(3, 4 + std::min(4, fl(S->day / 90))); double days = 7 + n, bonus = std::round(d.fee * n * 0.9 / 100) * 100;
  Fax f; f.kind = "emergency"; f.dis = dk; f.n = n; f.days = days; f.bonus = bonus; f.title = "EMERGENCY!";
  f.text = "A coach of " + std::to_string(n) + " day-trippers has come down with " + d.name + ". Can Bedside Manor take them? Cure them all within " + std::to_string((int)days) + " days and the county pays a bonus of $" + money(bonus) + "." + (hasRoom(d.cure) ? "" : " You will need a " + ROOMS.at(d.cure).name + "!");
  f.yes = "Bring them in"; f.no = "Turn them away";
  fax(f);
  pa("emergency");
}
static void startEmergency(const Fax& f) {
  S->emerg = Emerg{f.dis, f.n, 0, S->day + f.days, f.bonus};
  for (int k = 0; k < f.n; k++) {
    spawnPatient(f.dis);
    Person& p = *S->people.back();
    p.emergency = true; p.cert = 1; p.known = true; p.x = S->ent.i + 0.5 + rand2(-0.4, 0.4); p.y = S->bld.j1 + 0.6 + k * 0.3;
    if (!joinQueue(p, DIS.at(f.dis).cure, true)) { p.state = "needRoom"; p.need = DIS.at(f.dis).cure; p.needSince = S->day; }
  }
  news("The emergency patients are here: " + std::to_string(f.n) + " cases of " + DIS.at(f.dis).name + ".", "need");
}
static void endEmergency() {
  Emerg e = *S->emerg; S->emerg.reset();
  for (auto& p : std::vector<PP>(S->people)) if (p->emergency && p->state != "home") { p->emergency = false; S->stats.left++; sendHome(*p, "taken elsewhere", true); }
  if (e.cured >= e.n) { earn(e.bonus, "bonus"); repAdd(20); news("Emergency handled: all " + std::to_string(e.n) + " patients cured! Bonus $" + money(e.bonus) + ".", "good"); }
  else { repAdd(-6 * (e.n - e.cured)); news("Emergency over: only " + std::to_string(e.cured) + " of " + std::to_string(e.n) + " patients were cured in time.", "bad"); }
}
// a very important visitor walks round and gives the hospital marks
static void startVip() {
  std::string name = pick(VIPS);
  auto p = std::make_shared<Person>();
  p->id = S->nextId++; p->kind = "vip"; p->name = name; p->spr = pick(std::vector<std::string>{"pat9", "pat6", "pat2"});
  p->x = S->spawn.i + 0.5; p->y = S->spawn.j + 0.5; p->state = "visit"; p->speed = 1.5;
  std::vector<RP> rs; for (auto& r : S->rooms) if (!r->building) rs.push_back(r);
  for (size_t k = rs.size(); k > 1; k--) std::swap(rs[k - 1], rs[(size_t)std::floor(rnd() * k) % k]);
  for (auto& r : rs) { if (p->stops.size() >= 7) break; Pt f = doorFront(*r); p->stops.push_back({(int)f.x, (int)f.y, r->id}); }
  p->stops.push_back({S->ent.i, S->ent.j - 2, 0});
  S->people.push_back(p); S->vip = Hosp::VipRef{p->id, name};
  news(name + " has come to look round the hospital. Make a good impression!", "need"); pa("vip");
}
static void vipVerdict(Person& p) {
  auto& v = p.vseen; int plants = 0, wilted = 0, benches = 0;
  for (auto& o : S->objs) { if (o->type == "plant") { plants++; if (o->water < 0.3) wilted++; } if (o->type == "bench") benches++; }
  double sc = 52 + v.rooms * 2 + v.looks * 2 + v.mood * 4 - v.litter * 3 - v.broken * 10 - v.queue * 2 - wilted * 4 + std::min(8, plants) + std::min(6, benches);
  sc = std::round(clampd(sc, 0, 100));
  std::string name = p.name; S->vip.reset();
  std::string text, scs = std::to_string((int)sc);
  if (sc >= 72) { double b = std::round(sc * 60 / 100) * 100; earn(b, "bonus"); repAdd(25); text = name + " was delighted: " + scs + " out of 100. \"Spotless, cheerful and remarkably odd.\" A donation of $" + money(b) + " arrives."; }
  else if (sc >= 48) { repAdd(6); text = name + " gave the hospital " + scs + " out of 100. \"Perfectly adequate.\" No money, but no harm done."; }
  else { repAdd(-25); text = name + " was not impressed: " + scs + " out of 100. \"Litter, queues and broken machines!\" The local paper loves it."; }
  Fax f; f.kind = "info"; f.title = "THE VISITOR'S VERDICT"; f.text = text; f.yes = "OK";
  fax(f);
}
static void vipUpdate(Person& p, double dt) {
  if (p.state == "home") {
    if (!p.path) goTo(p, S->exit.i + 0.5, S->exit.j + 0.5);
    if (stepWalk(p, dt) || (fl(p.x) == S->exit.i && fl(p.y) == S->exit.j)) p.gone = true;
    return;
  }
  if (!p.path && !p.looking) {
    if (p.stops.empty()) { vipVerdict(p); p.state = "home"; return; }
    Stop st = p.stops.front(); p.stops.erase(p.stops.begin());
    goTo(p, st.i + 0.5, st.j + 0.5); p.at = st;
  }
  if (p.looking) {
    p.t += dt; if (p.t < 2.2) return;
    p.looking = false; auto& v = p.vseen;
    for (auto& l : S->litter) if (std::fabs(l.i - p.x) < 5 && std::fabs(l.j - p.y) < 5) v.litter++;
    for (auto& q : S->people) if (q->kind == "patient" && std::fabs(q->x - p.x) < 6 && std::fabs(q->y - p.y) < 6 && q->state != "home") v.mood += q->happy - 0.5;
    if (p.at && p.at->r) {
      RP r = roomById(p.at->r);
      if (r) { v.rooms++; v.queue += std::max(0, (int)r->queue.size() - 4); OP m = mainObj(*r); if (m && m->broken) v.broken++; v.looks += std::min(2, (int)roomObjs(*r).size() - (int)r->def().need.size()); }
    }
    return;
  }
  if (stepWalk(p, dt)) { p.path = false; p.looking = true; p.t = 0; }
}
// epidemics: a catching ailment spreads among the waiting patients; declare it or hide it from the inspector
static void startEpidemic() {
  auto kd = knownDiseases(); std::vector<std::string> ks;
  for (auto& k : CATCHING) if (has(kd, k)) ks.push_back(k);
  std::vector<PP> pats;
  for (auto& p : S->people) if (p->kind == "patient" && p->state != "home" && !p->emergency && has(ks, p->disease)) pats.push_back(p);
  if (pats.empty()) return;
  std::string dk = pick(pats)->disease; std::vector<PP> first;
  for (auto& p : pats) if (p->disease == dk && first.size() < 3) first.push_back(p);
  for (auto& p : first) p->infected = true;
  double fine = 1500 + 600 * first.size();
  S->epi = Epi{dk, S->day + 12, 0, fine, false};
  Fax f; f.kind = "epidemic"; f.fine = fine; f.title = "EPIDEMIC!";
  f.text = DIS.at(dk).name + " is spreading among your patients! The health inspector comes in 12 days. Declare it now and pay a fine of $" + money(fine) + " – or cover it up: cure every infected patient before the inspector arrives (use \"Treat first\").";
  f.yes = "Declare it"; f.no = "Cover it up";
  fax(f);
  pa("epidemic");
}
static void leaveQueueSafe(Person& q) { if (q.state == "queue" && !q.called) { leaveQueue(q); q.state = "decide"; } }
static void spread(double dt) {
  if (rnd() > dt * 0.25) return;
  for (auto& p : infected()) {
    if (p->state == "inRoom") continue;
    for (auto& q : S->people) {
      if (q->kind != "patient" || q->infected || q->emergency || q->state == "home" || q->state == "inRoom" || q->cured) continue;
      if (std::fabs(q->x - p->x) + std::fabs(q->y - p->y) > 1.8 || rnd() > 0.08) continue;
      if (q->disease != S->epi->dis) { leaveQueueSafe(*q); q->disease = S->epi->dis; q->cert *= 0.5; q->known = false; }
      q->infected = true;
    }
  }
}
static void inspector() {
  size_t n = infected().size();
  if (!n) { earn(2000, "bonus"); repAdd(15); news("The health inspector found nothing at all. $2,000 bonus!", "good"); }
  else { double f = 5000 + 1500.0 * n; pay(f, "fines"); repAdd(-60); news("The health inspector found " + std::to_string(n) + " infected patients! A fine of $" + money(f) + " and a scandal.", "bad"); for (auto& p : infected()) p->infected = false; }
  S->epi.reset();
}
// earthquakes shake the machines; a machine that is already broken blows up
static void quake() {
  if (onQuake) onQuake();
  pa("quake"); news("Earthquake! Every machine has taken a knock.", "bad");
  for (auto& o : std::vector<OP>(S->objs)) {
    if (!o->def().machine) continue;
    RP r = roomById(o->room);
    if (o->broken || o->wear > 0.9) {
      // boom
      removeObj(o);
      if (r) {
        r->building = true;
        for (auto& p : S->people) if (p->queueRoom == r->id || p->room == r->id) {
          if (p->state == "inRoom" || p->state == "leaving") { p->room = 0; p->pose.clear(); p->useObj = 0; }
          leaveQueue(*p); if (p->kind == "patient" && p->state != "home") p->state = "decide";
        }
        r->patient = 0; r->users.clear();
        if (r->staff) { PP st = personById(r->staff); if (st) unassign(*st); }
      }
      pay(std::round(ROOMS.at(r ? r->type : "scope").cost * 0.35), "build"); repAdd(-15);
      news("The " + o->def().name + " exploded! The room needs a new one (furnish it again).", "bad");
      if (onBoom) onBoom(*o);
      S->mapVer++;
      continue;
    }
    o->wear = std::min(1.0, o->wear + rand2(0.25, 0.45));
    if (o->wear >= 1 && !o->broken) { o->broken = true; pa("breakdown"); }
  }
}
static void events() {
  if (S->emerg && S->day > S->emerg->until) endEmergency();
  if (S->epi && !S->epi->declared && S->day > S->epi->until) inspector();
  if (S->epi && infected().empty() && (S->epi->declared || S->epi->cured > 0)) {
    if (!S->epi->declared) { earn(2000, "bonus"); repAdd(10); news("The epidemic is over before anyone found out. Well done – $2,000 from a grateful council.", "good"); }
    else news("The epidemic is over.", "good");
    S->epi.reset();
  }
  bool gp = false, desk = false;
  for (auto& r : S->rooms) if (!r->building && r->type == "gp") gp = true;
  for (auto& o : S->objs) if (o->type == "reception") desk = true;
  if (!gp || !desk) return;
  if (!S->emerg && due("emergency", 40)) offerEmergency();
  if (!S->vip && due("vip", 60)) startVip();
  if (!S->epi && due("epidemic", 70)) startEpidemic();
  if (due("quake", 90)) quake();
}

/* ---------- the game ---------- */
Hosp* newGame(int lv, const std::string& diff, const Level* custom) {
  initData();
  fields.clear(); fieldVer = -1;
  game = Hosp();
  S = &game;
  const Level& L = custom ? *custom : LEVELS[lv];
  const Diff& df = DIFF.count(diff) ? DIFF.at(diff) : DIFF.at("normal");
  S->level = custom ? -1 : lv; S->diff = diff; if (custom) S->custom = *custom;
  S->money = custom ? L.money : std::round(L.money * df.money / 1000) * 1000; S->rep = L.rep;
  newMap(L);
  for (auto& [r, d] : STAFF) S->cands[r] = candidates(r);
  S->cam = {S->ent.i - 4, S->ent.j - 6};
  return S;
}

static void checkGoals();
static void newMonth();
static void newDay() {
  int d = fl(S->day);
  // wages and upkeep are paid daily, the report comes monthly
  for (auto& p : S->people) if (p->kind == "staff") pay(p->wage / MONTH, "wages");
  for (auto& r : S->rooms) pay(r->cost * 0.006 / MONTH * 30 / MONTH, "upkeep");
  // heating in winter, interest on the loan
  if (winter()) { int n = 0; for (auto& o : S->objs) if (o->type == "radiator") n++; pay(n * 15 / MONTH, "heating"); }
  if (S->loan > 0) pay(S->loan * 0.012 / MONTH, "interest");
  morale();
  events();
  checkGoals();
  if (d % (int)MONTH == 0) newMonth();
}
static void newMonth() {
  History h{(int)S->history.size(), S->month, S->rep, std::round(S->money)};
  S->history.push_back(h);
  S->month = MonthBook();
  for (auto& [r, d] : STAFF) S->cands[r] = candidates(r);
  if (level().events.demands) demands();
  if (onMonth) onMonth(S->history.back());
  const Level& L = level();
  if (L.months && (int)S->history.size() >= L.months && !S->won && !S->endless) { S->lost = true; S->lostWhy = "The year is over and the goals were not reached."; if (onEnd) onEnd(false); }
}
static void checkGoals() {
  const Level& L = level();
  // the sandbox: no goals; losing only when bankruptcy is switched on
  if (L.sandbox) { if (L.bankrupt && S->money < -10000) { S->lost = true; S->lostWhy = "The hospital is bankrupt."; if (onEnd) onEnd(false); } return; }
  if (S->money < -10000) { S->lost = true; S->lostWhy = "The hospital is bankrupt."; if (onEnd) onEnd(false); return; }
  if (S->rep < 100 && S->day > 30) { S->lost = true; S->lostWhy = "Nobody trusts Bedside Manor any more."; if (onEnd) onEnd(false); return; }
  if (S->stats.collapsed > L.maxCollapse) { S->lost = true; S->lostWhy = "More than " + std::to_string((int)L.maxCollapse) + " patients collapsed in the corridors. The health authority has closed the hospital."; if (onEnd) onEnd(false); return; }
  if (S->stats.cured >= L.goalCured && S->rep >= L.goalRep && S->money >= L.goalMoney) { S->won = true; if (onEnd) onEnd(true); }
}
std::vector<GoalRow> goals() {
  const Level& L = level(); if (!L.hasGoals) return {};
  return {{"Patients cured", (double)S->stats.cured, L.goalCured}, {"Reputation", std::round(S->rep), L.goalRep}, {"Bank balance", std::round(S->money), L.goalMoney}};
}
Date date() { int d = fl(S->day), m = d / (int)MONTH; return {d % (int)MONTH + 1, m % 12, 1 + m / 12, m}; }

void update(double dt) {
  if (!S || S->won || S->lost) return;
  int before = fl(S->day);
  S->day += dt / DAY;
  const Level& LL = level();
  for (auto& [k, at] : LL.unlock) if (at > 0 && at <= S->day && !S->seenDis.count(k)) {
    S->seenDis.insert(k); const Disease& dd = DIS.at(k);
    news("A new ailment turned up in " + LL.name + ": " + dd.name + ". It needs a " + ROOMS.at(dd.cure).name + ".", hasRoom(dd.cure) ? "good" : "bad");
  }
  // new patients: more with a better reputation
  bool desk = false; for (auto& o : S->objs) if (o->type == "reception") desk = true;
  if (desk || S->day > 6) {
    // word gets round slowly: few patients at first, the full stream after about six weeks
    double ramp = clampd(0.25 + S->day / 45, 0.25, 1);
    double rate = (0.45 + S->rep / 500) * ramp * diffSet().rate * (LL.rate ? LL.rate : 1) * clampd(1.2 - 0.2 * S->charge, 0.7, 1.15);  // per day
    int crowd = 0; for (auto& p : S->people) if (p->kind == "patient" && p->state != "home") crowd++;
    if (crowd < std::min(LL.crowd ? LL.crowd : 45, 12 + S->day * 0.8)) S->spawnAcc += (dt / DAY) * rate;
    while (S->spawnAcc >= 1) { S->spawnAcc -= 1; spawnPatient(); }
  }
  for (size_t n = 0; n < S->people.size(); n++) {
    PP p = S->people[n];
    if (p->kind == "patient") patientUpdate(*p, dt); else if (p->kind == "vip") vipUpdate(*p, dt); else staffUpdate(*p, dt);
  }
  if (S->epi) spread(dt);
  bool anyGone = false; for (auto& p : S->people) if (p->gone) anyGone = true;
  if (anyGone) {
    for (auto& p : S->people) if (p->gone && p->kind == "patient") { leaveQueue(*p); freeSeat(*p); erase1(S->regQueue, p->id); }
    S->people.erase(std::remove_if(S->people.begin(), S->people.end(), [](const PP& p) { return p->gone; }), S->people.end());
  }
  S->secAcc += dt;
  if (S->secAcc >= 0.5) {
    S->secAcc = 0;
    assignJobs(); callPatients();
    for (auto& o : S->objs) if (o->type == "plant") o->water = std::max(0.0, o->water - 0.5 / DAY / 8);
    bool gpWait = false, doctor = false;
    for (auto& p : S->people) {
      if (p->kind == "patient" && p->state == "queue") { RP r = roomById(p->queueRoom); if (r && r->type == "gp") gpWait = true; }
      if (p->kind == "staff" && p->role == "doctor") doctor = true;
    }
    if (gpWait && !doctor) pa("needGP");
    if (S->litter.size() > 6) pa("litter");
  }
  for (auto& n : S->news) n.t += dt;
  if (fl(S->day) != before) newDay();
}

/* ---------- saving: a line-based text file (the browser version stores JSON in localStorage) ---------- */
static std::string esc(const std::string& s) { std::string o; for (char c : s) { if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else if (c == '|') o += "\\p"; else o += c; } return o.empty() ? "\\0" : o; }
static std::string unesc(const std::string& s) {
  if (s == "\\0") return "";
  std::string o;
  for (size_t i = 0; i < s.size(); i++) { if (s[i] == '\\' && i + 1 < s.size()) { char c = s[++i]; o += c == 'n' ? '\n' : c == 'p' ? '|' : c; } else o += s[i]; }
  return o;
}
static std::string num(double v) { char b[40]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
template <class T> static std::string arr(const std::vector<T>& v) { std::string o = std::to_string(v.size()); for (auto x : v) o += " " + std::to_string((long long)x); return o; }
static std::string ids(const std::vector<int>& v) { return arr(v); }

std::string serialize() {
  std::ostringstream o;
  auto L = [&](const std::string& k, const std::string& v) { o << k << "|" << v << "\n"; };
  L("version", "1");
  L("level", std::to_string(S->level)); L("diff", S->diff);
  if (S->custom) {
    const Level& c = *S->custom;
    std::string u; for (auto& [k, v] : c.unlock) u += " " + k + "=" + num(v);
    L("custom", std::to_string(c.map.W) + " " + std::to_string(c.map.H) + " " + std::to_string(c.map.b[0]) + " " + std::to_string(c.map.b[1]) + " " + std::to_string(c.map.b[2]) + " " + std::to_string(c.map.b[3]) + " " + std::to_string(c.map.door) + " " +
               num(c.money) + " " + num(c.rep) + " " + num(c.crowd) + " " + num(c.rate) + " " + std::to_string(c.bankrupt) + " " + std::to_string(c.noWinter) + " " + std::to_string(c.locked.size()) + " " +
               num(c.events.emergency) + " " + num(c.events.vip) + " " + num(c.events.epidemic) + " " + num(c.events.quake) + " " + std::to_string(c.events.demands) + u);
  }
  L("state", num(S->money) + " " + num(S->rep) + " " + num(S->day) + " " + std::to_string(S->nextId) + " " + std::to_string(S->nextRoom) + " " + num(S->spawnAcc) + " " + num(S->secAcc) + " " +
                 std::to_string(S->won) + " " + std::to_string(S->lost) + " " + std::to_string(S->endless) + " " + num(S->charge) + " " + num(S->policy.guess) + " " + num(S->policy.rest) + " " + num(S->loan) + " " +
                 std::to_string(S->cam.i) + " " + std::to_string(S->cam.j) + " " + std::to_string(S->stepsDone));
  L("lostWhy", esc(S->lostWhy));
  auto& st = S->stats;
  L("stats", std::to_string(st.arrived) + " " + std::to_string(st.registered) + " " + std::to_string(st.cured) + " " + std::to_string(st.failed) + " " + std::to_string(st.left) + " " + std::to_string(st.collapsed));
  for (auto& [k, v] : st.why) L("why", esc(k) + "|" + std::to_string(v));
  L("research", num(S->research.pts) + " " + num(S->research.cure) + " " + num(S->research.diag) + " " + std::to_string(S->research.steps));
  for (auto& k : S->research.done) L("done", k);
  for (auto& k : S->seenDis) L("seenDis", k);
  for (auto& [k, v] : S->next) L("next", k + "|" + num(v));
  for (auto& [k, v] : S->newsSeen) L("newsSeen", esc(k) + "|" + num(v));
  for (auto& [k, v] : S->paSeen) L("paSeen", k + "|" + num(v));
  for (auto& [k, v] : S->seatTaken) L("seat", k + "|" + std::to_string(v));
  auto book = [&](const char* key, const MonthBook& b) {
    std::string s = std::to_string(b.cured);
    for (auto& [k, v] : b.in) s += " +" + k + "=" + num(v);
    for (auto& [k, v] : b.out) s += " -" + k + "=" + num(v);
    L(key, s);
  };
  book("month", S->month);
  for (auto& h : S->history) { L("hist", std::to_string(h.m) + " " + num(h.rep) + " " + num(h.money)); book("histbook", h.b); }
  for (auto& n : S->news) L("news", esc(n.s) + "|" + n.kind + "|" + num(n.t));
  L("regQueue", ids(S->regQueue));
  if (S->emerg) L("emerg", S->emerg->dis + " " + std::to_string(S->emerg->n) + " " + std::to_string(S->emerg->cured) + " " + num(S->emerg->until) + " " + num(S->emerg->bonus));
  if (S->epi) L("epi", S->epi->dis + " " + num(S->epi->until) + " " + std::to_string(S->epi->cured) + " " + num(S->epi->fine) + " " + std::to_string(S->epi->declared));
  if (S->vip) L("vip", std::to_string(S->vip->id) + "|" + esc(S->vip->name));
  for (auto& f : S->fax) L("fax", f.kind + "|" + std::to_string(f.id) + "|" + num(f.ask) + "|" + f.dis + "|" + std::to_string(f.n) + "|" + num(f.days) + "|" + num(f.bonus) + "|" + num(f.fine) + "|" + esc(f.title) + "|" + esc(f.text) + "|" + esc(f.yes) + "|" + esc(f.no));
  for (auto& [role, list] : S->cands) for (auto& c : list) L("cand", c.role + "|" + esc(c.name) + "|" + std::to_string(c.skill) + "|" + std::to_string(c.psych) + "|" + num(c.wage) + "|" + c.spr);
  L("map", arr(S->room) + " " + arr(S->block));
  for (auto& r : S->rooms)
    L("room", std::to_string(r->id) + " " + r->type + " " + std::to_string(r->i0) + " " + std::to_string(r->j0) + " " + std::to_string(r->w) + " " + std::to_string(r->h) + " " + r->door.side + " " + std::to_string(r->door.i) + " " + std::to_string(r->door.j) + " " +
              std::to_string(r->staff) + " " + std::to_string(r->patient) + " " + num(r->cost) + " " + num(r->made) + " " + std::to_string(r->building) + " " + ids(r->users) + " " + ids(r->queue));
  for (auto& b : S->objs)
    L("obj", std::to_string(b->id) + " " + b->type + " " + std::to_string(b->i) + " " + std::to_string(b->j) + " " + std::to_string(b->turn) + " " + std::to_string(b->room) + " " + num(b->wear) + " " + num(b->water) + " " + std::to_string(b->broken) + " " + std::to_string(b->extra) + " " + std::to_string(b->staff));
  for (auto& l : S->litter) L("litter", num(l.i) + " " + num(l.j) + " " + std::to_string(l.id) + " " + num(l.rot) + " " + (l.kind.empty() ? "-" : l.kind));
  // people: the state that matters; walking goals and waiting places are found again after loading
  for (auto& p : S->people) {
    std::string seen; for (auto& s : p->seen) seen += s + ",";
    std::string stops; for (auto& s : p->stops) stops += std::to_string(s.i) + ":" + std::to_string(s.j) + ":" + std::to_string(s.r) + ",";
    L("person", std::to_string(p->id) + "|" + p->kind + "|" + esc(p->name) + "|" + p->spr + "|" + num(p->x) + "|" + num(p->y) + "|" + p->state + "|" + esc(p->disease) + "|" + std::to_string(p->room) + "|" + num(p->cert) + "|" +
                    num(p->health) + "|" + num(p->happy) + "|" + num(p->thirst) + "|" + num(p->bladder) + "|" + esc(seen) + "|" + std::to_string(p->gpVisits) + "|" + num(p->waitDays) + "|" + num(p->arrived) + "|" + esc(p->need) + "|" +
                    std::to_string(p->queueRoom) + "|" + std::to_string(p->known) + "|" + std::to_string(p->emergency) + "|" + std::to_string(p->urgent) + "|" + std::to_string(p->called) + "|" + num(p->needSince) + "|" + num(p->patience) + "|" +
                    std::to_string(p->infected) + "|" + std::to_string(p->cured) + "|" + esc(p->why) + "|" + std::to_string(p->carried) + "|" + esc(p->role) + "|" + std::to_string(p->skill) + "|" + std::to_string(p->psych) + "|" + num(p->wage) + "|" +
                    std::to_string(p->job) + "|" + num(p->fatigue) + "|" + num(p->hired) + "|" + num(p->morale) + "|" + std::to_string(p->fired) + "|" + std::to_string(p->away) + "|" + esc(p->course) + "|" + num(p->courseUntil) + "|" + num(p->asked) + "|" +
                    esc(stops) + "|" + std::to_string(p->queueBack) + "|" + num(p->t) + "|" + esc(p->pose) + "|" + std::to_string(p->useObj) + "|" + num(p->speed) + "|" + std::to_string(p->flip) + "|" + std::to_string(p->back) + "|" +
                    num(p->vseen.litter) + "|" + num(p->vseen.broken) + "|" + num(p->vseen.queue) + "|" + num(p->vseen.mood) + "|" + num(p->vseen.rooms) + "|" + num(p->vseen.looks) + "|" + std::to_string(p->atDesk) + "|" + std::to_string(p->regK));
  }
  return o.str();
}

static std::vector<std::string> split(const std::string& s, char c) {
  std::vector<std::string> out; std::string cur; bool escp = false;
  for (char ch : s) { if (escp) { cur += '\\'; cur += ch; escp = false; } else if (ch == '\\') escp = true; else if (ch == c) { out.push_back(cur); cur.clear(); } else cur += ch; }
  out.push_back(cur); return out;
}
static void book(const std::string& s, MonthBook& b) {
  std::istringstream in(s); in >> b.cured; std::string t;
  while (in >> t) { size_t e = t.find('='); if (e == std::string::npos || t.size() < 2) continue; (t[0] == '+' ? b.in : b.out)[t.substr(1, e - 1)] = std::atof(t.c_str() + e + 1); }
}
// games saved before the reception desk got its 3 x 3 tiles: it moves to the nearest place where it fits
static void fixOldDesks() {
  std::vector<OP> all(S->objs.begin(), S->objs.end());
  for (auto& o : all) {
    if (o->type != "reception" || std::count(S->block.begin(), S->block.end(), o->id) == 9) continue;
    for (auto& b : S->block) if (b == o->id) b = 0;
    erase1(S->objs, o);
    struct T { int di, dj; bool turn; double score; };
    std::vector<T> tries;
    for (bool turn : {o->turn, !o->turn}) for (int dj = -7; dj <= 6; dj++) for (int di = -7; di <= 6; di++) tries.push_back({di, dj, turn, std::hypot(di + 0.5, dj + 0.5) + (turn != o->turn ? 0.3 : 0)});
    std::stable_sort(tries.begin(), tries.end(), [](const T& a, const T& b) { return a.score < b.score; });
    double money = S->money; auto month = S->month; OP placed;
    S->money = 1e9;  // the move costs nothing
    for (auto& t : tries) if (placeObj("reception", o->i + t.di, o->j + t.dj, t.turn).ok) { placed = S->objs.back(); break; }
    S->money = money + (placed ? 0 : o->def().cost); S->month = month;
    if (placed) {
      // the desk keeps its number, so the receptionist stays at it
      for (auto& b : S->block) if (b == placed->id) b = o->id;
      placed->id = o->id; placed->staff = o->staff; S->mapVer++;
    } else {
      for (auto& p : S->people) if (p->role == "receptionist" && p->job == o->id) { p->job = 0; p->state = "idle"; }
      news("The reception desk was taken down to be rebuilt \u2013 please put up a new one.", "bad");
    }
  }
}
// games saved before the privacy screen and the table got their larger floor areas: they move to the nearest place in
// their room where they fit; a piece that finds none is paid back
static void fixOldAreas() {
  std::vector<OP> all(S->objs.begin(), S->objs.end());
  for (auto& o : all) {
    if (!o->room || o->type == "reception") continue;
    auto [fw, fh] = foot(*o); RP r = roomById(o->room);
    if (!r || std::count(S->block.begin(), S->block.end(), o->id) == fw * fh) continue;
    removeObj(o);
    struct C { int i, j; bool turn; double score; };
    std::vector<C> cands; const ObjDef& d = o->def();
    for (bool turn : {o->turn, !o->turn}) for (int j = r->j0; j < r->j0 + r->h; j++) for (int i = r->i0; i < r->i0 + r->w; i++) {
      int w = turn ? d.fh : d.fw, h = turn ? d.fw : d.fh;
      if (i + w <= r->i0 + r->w && j + h <= r->j0 + r->h) cands.push_back({i, j, turn, std::abs(i - o->i) + std::abs(j - o->j) + (turn != o->turn ? 0.5 : 0)});
    }
    std::stable_sort(cands.begin(), cands.end(), [](const C& a, const C& b) { return a.score < b.score; });
    bool placed = false;
    for (auto& c : cands) {
      if (!tryPlace(*r, o->type, c.i, c.j, c.turn, doorInner(*r))) continue;
      OP n = S->objs.back();
      if (roomUsable(*r)) { n->extra = o->extra; placed = true; break; }
      removeObj(n);
    }
    if (!placed) { S->money += d.cost; news("The " + d.name + " no longer fits its room and was paid back.", "info"); }
  }
}
bool load(const std::string& text) {
  initData();
  std::istringstream in(text); std::string line;
  Hosp h; bool okVersion = false; std::optional<Level> custom; int lockedN = 0;
  std::vector<int16_t> room; std::vector<int32_t> block;
  auto rdIds = [](std::istream& s) { size_t n = 0; s >> n; std::vector<int> v(n); for (auto& x : v) s >> x; return v; };
  while (std::getline(in, line)) {
    size_t bar = line.find('|'); if (bar == std::string::npos) continue;
    std::string k = line.substr(0, bar), v = line.substr(bar + 1);
    std::istringstream s(v);
    auto f = split(v, '|');
    if (k == "version") okVersion = v == "1";
    else if (k == "level") h.level = std::atoi(v.c_str());
    else if (k == "diff") h.diff = v;
    else if (k == "custom") {
      Level c; c.sandbox = true; c.name = "Sandbox"; c.months = 0; c.loanMax = 100000; c.maxCollapse = 1e9; c.hasGoals = false; c.rooms = ROOM_ORDER; c.diseases = DIS_ORDER;
      int bk, nw, dm;
      s >> c.map.W >> c.map.H >> c.map.b[0] >> c.map.b[1] >> c.map.b[2] >> c.map.b[3] >> c.map.door >> c.money >> c.rep >> c.crowd >> c.rate >> bk >> nw >> lockedN >> c.events.emergency >> c.events.vip >> c.events.epidemic >> c.events.quake >> dm;
      c.bankrupt = bk; c.noWinter = nw; c.events.demands = dm;
      if (lockedN) c.locked = {"scope", "psych", "sunlamp", "shrinker"};
      std::string t; while (s >> t) { size_t e = t.find('='); if (e != std::string::npos) c.unlock.push_back({t.substr(0, e), std::atof(t.c_str() + e + 1)}); }
      c.intro = "Your own hospital, your own rules: no goals and no time limit. Build, experiment and see how big Bedside Manor can grow.";
      custom = c;
    } else if (k == "state") {
      int won, lost, endless, sd = 0;
      s >> h.money >> h.rep >> h.day >> h.nextId >> h.nextRoom >> h.spawnAcc >> h.secAcc >> won >> lost >> endless >> h.charge >> h.policy.guess >> h.policy.rest >> h.loan >> h.cam.i >> h.cam.j >> sd;
      h.won = won; h.lost = lost; h.endless = endless; h.stepsDone = sd;
    } else if (k == "lostWhy") h.lostWhy = unesc(v);
    else if (k == "stats") s >> h.stats.arrived >> h.stats.registered >> h.stats.cured >> h.stats.failed >> h.stats.left >> h.stats.collapsed;
    else if (k == "why" && f.size() >= 2) h.stats.why[unesc(f[0])] = std::atoi(f[1].c_str());
    else if (k == "research") s >> h.research.pts >> h.research.cure >> h.research.diag >> h.research.steps;
    else if (k == "done") h.research.done.insert(v);
    else if (k == "seenDis") h.seenDis.insert(v);
    else if (k == "next" && f.size() >= 2) h.next[f[0]] = std::atof(f[1].c_str());
    else if (k == "newsSeen" && f.size() >= 2) h.newsSeen[unesc(f[0])] = std::atof(f[1].c_str());
    else if (k == "paSeen" && f.size() >= 2) h.paSeen[f[0]] = std::atof(f[1].c_str());
    else if (k == "seat" && f.size() >= 2) h.seatTaken[f[0]] = std::atoi(f[1].c_str());
    else if (k == "month") book(v, h.month);
    else if (k == "hist") { History x; s >> x.m >> x.rep >> x.money; h.history.push_back(x); }
    else if (k == "histbook" && !h.history.empty()) book(v, h.history.back().b);
    else if (k == "news" && f.size() >= 3) h.news.push_back({unesc(f[0]), f[1], std::atof(f[2].c_str())});
    else if (k == "regQueue") h.regQueue = rdIds(s);
    else if (k == "emerg") { Emerg e; s >> e.dis >> e.n >> e.cured >> e.until >> e.bonus; h.emerg = e; }
    else if (k == "epi") { Epi e; int d; s >> e.dis >> e.until >> e.cured >> e.fine >> d; e.declared = d; h.epi = e; }
    else if (k == "vip" && f.size() >= 2) h.vip = Hosp::VipRef{std::atoi(f[0].c_str()), unesc(f[1])};
    else if (k == "fax" && f.size() >= 12) {
      Fax x; x.kind = f[0]; x.id = std::atoi(f[1].c_str()); x.ask = std::atof(f[2].c_str()); x.dis = f[3]; x.n = std::atoi(f[4].c_str()); x.days = std::atof(f[5].c_str()); x.bonus = std::atof(f[6].c_str()); x.fine = std::atof(f[7].c_str());
      x.title = unesc(f[8]); x.text = unesc(f[9]); x.yes = unesc(f[10]); x.no = unesc(f[11]); h.fax.push_back(x);
    } else if (k == "cand" && f.size() >= 6) h.cands[f[0]].push_back({f[0], unesc(f[1]), std::atoi(f[2].c_str()), f[3] == "1", std::atof(f[4].c_str()), f[5]});
    else if (k == "map") { size_t n; s >> n; room.resize(n); for (auto& x : room) s >> x; s >> n; block.resize(n); for (auto& x : block) s >> x; }
    else if (k == "room") {
      auto r = std::make_shared<Room>(); int b;
      s >> r->id >> r->type >> r->i0 >> r->j0 >> r->w >> r->h >> r->door.side >> r->door.i >> r->door.j >> r->staff >> r->patient >> r->cost >> r->made >> b;
      r->building = b; r->users = rdIds(s); r->queue = rdIds(s);
      if (!ROOMS.count(r->type)) return false;
      h.rooms.push_back(r);
    } else if (k == "obj") {
      auto b = std::make_shared<Obj>(); int t, br;
      s >> b->id >> b->type >> b->i >> b->j >> t >> b->room >> b->wear >> b->water >> br >> b->extra >> b->staff;
      b->turn = t; b->broken = br;
      if (!OBJ.count(b->type)) return false;
      h.objs.push_back(b);
    } else if (k == "litter") { Litter l; std::string kd; s >> l.i >> l.j >> l.id >> l.rot >> kd; l.kind = kd == "-" ? "" : kd; h.litter.push_back(l); }
    else if (k == "person" && f.size() >= 59) {
      auto p = std::make_shared<Person>(); size_t n = 0;
      auto S_ = [&] { return unesc(f[n++]); }; auto D_ = [&] { return std::atof(f[n++].c_str()); }; auto I_ = [&] { return std::atoi(f[n++].c_str()); };
      p->id = I_(); p->kind = f[n++]; p->name = S_(); p->spr = f[n++]; p->x = D_(); p->y = D_(); p->state = f[n++]; p->disease = S_(); p->room = I_(); p->cert = D_();
      p->health = D_(); p->happy = D_(); p->thirst = D_(); p->bladder = D_();
      for (auto& x : split(S_(), ',')) if (!x.empty()) p->seen.insert(x);
      p->gpVisits = I_(); p->waitDays = D_(); p->arrived = D_(); p->need = S_();
      p->queueRoom = I_(); p->known = I_(); p->emergency = I_(); p->urgent = I_(); p->called = I_(); p->needSince = D_(); p->patience = D_();
      p->infected = I_(); p->cured = I_(); p->why = S_(); p->carried = I_(); p->role = S_(); p->skill = I_(); p->psych = I_(); p->wage = D_();
      p->job = I_(); p->fatigue = D_(); p->hired = D_(); p->morale = D_(); p->fired = I_(); p->away = I_(); p->course = S_(); p->courseUntil = D_(); p->asked = D_();
      for (auto& x : split(S_(), ',')) { int a, b, c; if (std::sscanf(x.c_str(), "%d:%d:%d", &a, &b, &c) == 3) p->stops.push_back({a, b, c}); }
      p->queueBack = I_(); p->t = D_(); p->pose = S_(); p->useObj = I_(); p->speed = D_(); p->flip = I_(); p->back = I_();
      p->vseen.litter = D_(); p->vseen.broken = D_(); p->vseen.queue = D_(); p->vseen.mood = D_(); p->vseen.rooms = D_(); p->vseen.looks = D_(); p->atDesk = I_(); p->regK = I_();
      if (p->kind == "patient" && !DIS.count(p->disease)) return false;
      if (p->kind == "staff" && !STAFF.count(p->role)) return false;
      h.people.push_back(p);
    }
  }
  if (!okVersion) return false;
  if (h.level < 0 && !custom) return false;
  if (h.level >= (int)LEVELS.size()) return false;
  if (custom) { custom->locked.clear(); if (lockedN) custom->locked = {"scope", "psych", "sunlamp", "shrinker"}; }
  h.custom = custom;
  game = std::move(h); S = &game;
  fields.clear(); fieldVer = -1;
  newMap(level());
  if (room.size() != S->room.size() || block.size() != S->block.size()) return false;
  S->room = room; S->block = block;
  computeWalls();
  // after loading: everybody finds the way again, waiting places are chosen anew
  S->seatTaken.clear();
  for (auto& p : S->people) {
    p->path = false; p->goingIn = false; p->goingDesk = false; p->working = false; p->inLine = false; p->waitAt.reset(); p->sitting = false; p->onSeat = false;
    if (p->pose == "sit" && p->state != "duty" && p->state != "rest") p->pose.clear();
    if (p->state == "rest") p->restAt.reset();
    if (p->kind == "vip" && p->state == "visit" && !p->looking) p->at.reset();
  }
  S->mapVer++;
  fixOldDesks();
  fixOldAreas();
  return true;
}
}  // namespace Sim
}  // namespace BM
