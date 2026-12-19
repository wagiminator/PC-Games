// AVIATION GENERAL (native): unit types of the armies in 2031 (counterpart of js/data.js).
// Values are game abstractions (0–20 scale), not real-world performance data.
// mob: track | wheel | foot | air.  range: direct fire in hexes.  ind: indirect fire range.
// aaRange/air: air-defence reach and attack.  armor: false for soft-skinned trucks.
// squad: carries an infantry squad (not shown) that fights mounted or dismounted.
#include "rules.h"

namespace AG {
std::map<std::string, Type> TYPES;
std::vector<std::string> TYPE_ORDER;  // the order of data.js (the database lists them so)
std::map<std::string, std::vector<Rotor>> ROTORS;
std::map<std::string, Nation> NATIONS;
std::map<std::string, std::map<std::string, std::string>> ROLES;
// photo sprites that exist in data/units (top-down, facing right)
const std::vector<std::string> SPRITES = {"a400m", "farp_mob_DE", "farp_mob_RU", "farp_mob_US", "farp_mob_CN", "ah64e", "bmp3", "bmr3", "btr82a", "c17", "ch4", "csk", "farp", "fennek", "fsj", "gmz3", "himars", "hq17a", "il76", "irist", "isdm", "jltv", "ka52", "kodiak", "lancet", "leguan", "leo2a8", "lkh", "lkh_rkt", "lmteam", "lrauv", "luna", "m1074", "m109a7", "m1150", "m1a2", "m1e3", "m2a4", "mars2", "mi8", "mq1c", "mshorad", "msr", "msta", "mtu72", "nasams", "nh90", "orlan", "pantsir", "pcl181", "pgl625", "phl16", "pio", "plaab", "plabridge", "placlear", "plaeng", "plainf", "plalm", "plamine", "puma", "pzgren", "pzh2000", "sappers", "skyranger", "stryker", "swblade", "t80bvm", "t90m", "tiger", "tigr", "torm2", "tornados", "uh60m", "usab", "useng", "usinf", "vdv", "volcano", "y20", "z10", "z20", "zbd04a", "zbl08", "ztz100", "ztz99a"};

static void t(const char* id, std::map<std::string, std::string> s, std::map<std::string, double> n, std::vector<std::string> f) {
  Type T; T.id = id;
  for (auto& [k, v] : s) {
    if (k == "nat") T.nat = v; else if (k == "name") T.name = v; else if (k == "cls") T.cls = v; else if (k == "icon") T.icon = v;
    else if (k == "mob") T.mob = v; else if (k == "clear") T.clear = v; else if (k == "loadout") T.loadout = v; else if (k == "loadoutName") T.loadoutName = v;
  }
  for (auto& [k, v] : n) {
    if (k == "move") T.move = v; else if (k == "sight") T.sight = v; else if (k == "range") T.range = v; else if (k == "soft") T.soft = v; else if (k == "hard") T.hard = v;
    else if (k == "air") T.air = v; else if (k == "def") T.def = v; else if (k == "ammo") T.ammo = v; else if (k == "cost") T.cost = v; else if (k == "ind") T.ind = v;
    else if (k == "aaRange") T.aaRange = v; else if (k == "airSight") T.airSight = v; else if (k == "airDef") T.airDef = v; else if (k == "fuel") T.fuel = v;
    else if (k == "aam") T.aam = v; else if (k == "mines") T.mines = (int)v; else if (k == "mineRemote") T.mineRemote = (int)v; else if (k == "drone") T.drone = (int)v; else if (k == "cap") T.cap = (int)v;
  }
  bool armorSet = false;
  for (auto& k0 : f) {
    bool v = k0[0] != '!'; std::string k = v ? k0 : k0.substr(1);
    if (k == "aps") T.aps = v; else if (k == "atgm") T.atgm = v; else if (k == "squad") T.squad = v; else if (k == "airmobile") T.airmobile = v; else if (k == "para") T.para = v;
    else if (k == "engineer") T.engineer = v; else if (k == "mineLay") T.mineLay = v; else if (k == "recon") T.recon = v; else if (k == "missile") T.missile = v;
    else if (k == "heli") T.heli = v; else if (k == "uav") T.uav = v; else if (k == "bridge") T.bridge = v; else if (k == "amph") T.amph = v; else if (k == "strike") T.strike = v;
    else if (k == "farp") T.farp = v; else if (k == "nlos") T.nlos = v; else if (k == "armor") { T.armor = v; armorSet = true; }
  }
  T.isAir = T.mob == "air";
  if (!armorSet) T.armor = T.mob == "track" || T.mob == "wheel";
  if (!T.airSight) T.airSight = T.sight;
  if (!TYPES.count(id)) TYPE_ORDER.push_back(id);
  TYPES[id] = T;
}

void initData() {
  if (!TYPES.empty()) return;
  t("leo2a8", {{"nat", "DE"}, {"name", "Leopard 2A8"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 10}, {"hard", 18}, {"def", 17}, {"ammo", 8}, {"cost", 300}}, {"aps"});
  t("puma", {{"nat", "DE"}, {"name", "Puma S1"}, {"cls", "Infantry fighting vehicle"}, {"icon", "ifv"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 13}, {"hard", 12}, {"air", 2}, {"def", 13}, {"ammo", 8}, {"cost", 220}}, {"atgm", "squad"});
  t("pzgren", {{"nat", "DE"}, {"name", "Jäger"}, {"cls", "Light infantry"}, {"icon", "inf"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 11}, {"hard", 9}, {"def", 9}, {"ammo", 6}, {"cost", 120}}, {"airmobile"});
  t("fsj", {{"nat", "DE"}, {"name", "Fallschirmjäger"}, {"cls", "Airborne infantry"}, {"icon", "para"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 12}, {"hard", 10}, {"def", 9}, {"ammo", 6}, {"cost", 160}}, {"airmobile", "para", "atgm"});
  t("pio", {{"nat", "DE"}, {"name", "Pioniere"}, {"cls", "Combat engineers"}, {"icon", "eng"}, {"mob", "foot"}, {"clear", "lane"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 8}, {"hard", 7}, {"def", 8}, {"ammo", 4}, {"cost", 120}, {"mines", 2}}, {"airmobile", "engineer", "mineLay"});
  t("fennek", {{"nat", "DE"}, {"name", "Fennek"}, {"cls", "Reconnaissance vehicle"}, {"icon", "recon"}, {"mob", "wheel"}}, {{"move", 10}, {"sight", 5}, {"range", 1}, {"soft", 5}, {"hard", 3}, {"def", 7}, {"ammo", 4}, {"cost", 130}}, {"recon"});
  t("pzh2000", {{"nat", "DE"}, {"name", "PzH 2000"}, {"cls", "Self-propelled howitzer"}, {"icon", "arty"}, {"mob", "track"}}, {{"move", 5}, {"sight", 1}, {"ind", 6}, {"soft", 14}, {"hard", 9}, {"def", 7}, {"ammo", 6}, {"cost", 260}}, {});
  t("mars2", {{"nat", "DE"}, {"name", "MARS II"}, {"cls", "Rocket artillery (AT2 mines)"}, {"icon", "mlrs"}, {"mob", "track"}}, {{"move", 5}, {"sight", 1}, {"ind", 8}, {"soft", 16}, {"hard", 8}, {"def", 5}, {"ammo", 3}, {"cost", 300}, {"mineRemote", 7}, {"mines", 2}}, {});
  t("skyranger", {{"nat", "DE"}, {"name", "Skyranger 30"}, {"cls", "Short-range air defence"}, {"icon", "spaag"}, {"mob", "wheel"}}, {{"move", 7}, {"sight", 3}, {"airSight", 4}, {"aaRange", 2}, {"air", 15}, {"range", 1}, {"soft", 6}, {"hard", 3}, {"def", 9}, {"ammo", 12}, {"cost", 220}}, {});
  t("irist", {{"nat", "DE"}, {"name", "IRIS-T SLM"}, {"cls", "Medium-range air defence"}, {"icon", "sam"}, {"mob", "wheel"}}, {{"move", 5}, {"sight", 2}, {"airSight", 7}, {"aaRange", 5}, {"air", 18}, {"def", 4}, {"ammo", 6}, {"cost", 300}}, {"!armor", "missile"});
  t("tiger", {{"nat", "DE"}, {"name", "Tiger UHT"}, {"cls", "Attack helicopter"}, {"icon", "tiger"}, {"mob", "air"}}, {{"move", 12}, {"sight", 4}, {"range", 3}, {"soft", 11}, {"hard", 15}, {"airDef", 11}, {"ammo", 3}, {"fuel", 55}, {"cost", 360}, {"air", 13}, {"aaRange", 3}, {"aam", 4}}, {"heli", "atgm"});
  t("lkh", {{"nat", "DE"}, {"name", "H145M LKH"}, {"cls", "Light attack helicopter – 8 × Spike ER2"}, {"icon", "lkh"}, {"mob", "air"}, {"loadout", "lkh_rkt"}, {"loadoutName", "rockets + 20 mm"}}, {{"move", 12}, {"sight", 4}, {"range", 4}, {"soft", 12}, {"hard", 19}, {"airDef", 8}, {"ammo", 4}, {"fuel", 52}, {"cost", 300}}, {"heli", "atgm", "nlos"});
  t("lkh_rkt", {{"nat", "DE"}, {"name", "H145M LKH (rockets)"}, {"cls", "Light attack helicopter – 70 mm rockets, 20 mm gun"}, {"icon", "lkh"}, {"mob", "air"}, {"loadout", "lkh"}, {"loadoutName", "Spike ER2"}}, {{"move", 12}, {"sight", 4}, {"range", 2}, {"soft", 16}, {"hard", 9}, {"airDef", 8}, {"ammo", 3}, {"fuel", 52}, {"cost", 300}}, {"heli"});
  t("nh90", {{"nat", "DE"}, {"name", "NH90 TTH"}, {"cls", "Transport helicopter"}, {"icon", "nh90"}, {"mob", "air"}}, {{"move", 13}, {"sight", 3}, {"airDef", 9}, {"fuel", 55}, {"cost", 220}, {"cap", 1}}, {"heli"});
  t("luna", {{"nat", "DE"}, {"name", "LUNA NG"}, {"cls", "Reconnaissance UAV"}, {"icon", "uav"}, {"mob", "air"}}, {{"move", 13}, {"sight", 5}, {"airDef", 4}, {"fuel", 40}, {"cost", 100}}, {"uav", "recon"});
  t("lmteam", {{"nat", "DE"}, {"name", "Loitering munition team"}, {"cls", "Loitering munition"}, {"icon", "lm"}, {"mob", "wheel"}}, {{"move", 5}, {"sight", 2}, {"drone", 6}, {"soft", 10}, {"hard", 14}, {"def", 4}, {"ammo", 3}, {"cost", 180}}, {"!armor"});
  t("leguan", {{"nat", "DE"}, {"name", "Leguan"}, {"cls", "Bridge layer"}, {"icon", "bridge"}, {"mob", "track"}}, {{"move", 6}, {"sight", 2}, {"def", 12}, {"cost", 150}}, {"bridge"});
  t("kodiak", {{"nat", "DE"}, {"name", "Kodiak"}, {"cls", "Mine-clearing engineer vehicle"}, {"icon", "clear"}, {"mob", "track"}, {"clear", "full"}}, {{"move", 5}, {"sight", 2}, {"range", 1}, {"soft", 4}, {"hard", 2}, {"def", 14}, {"ammo", 3}, {"cost", 180}}, {});
  t("t90m", {{"nat", "RU"}, {"name", "T-90M"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 10}, {"hard", 16}, {"def", 15}, {"ammo", 8}, {"cost", 260}}, {});
  t("t80bvm", {{"nat", "RU"}, {"name", "T-80BVM"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 7}, {"sight", 3}, {"range", 2}, {"soft", 9}, {"hard", 14}, {"def", 13}, {"ammo", 8}, {"cost", 220}}, {});
  t("bmp3", {{"nat", "RU"}, {"name", "BMP-3"}, {"cls", "Infantry fighting vehicle"}, {"icon", "ifv"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 13}, {"hard", 10}, {"air", 2}, {"def", 9}, {"ammo", 8}, {"cost", 160}}, {"amph", "atgm", "squad"});
  t("btr82a", {{"nat", "RU"}, {"name", "BTR-82A"}, {"cls", "Armoured personnel carrier"}, {"icon", "apc"}, {"mob", "wheel"}}, {{"move", 7}, {"sight", 3}, {"range", 1}, {"soft", 10}, {"hard", 5}, {"air", 2}, {"def", 7}, {"ammo", 6}, {"cost", 110}}, {"amph", "squad"});
  t("msr", {{"nat", "RU"}, {"name", "Motor rifles"}, {"cls", "Motor rifle infantry (Verba MANPADS)"}, {"icon", "inf"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 10}, {"hard", 8}, {"air", 9}, {"aaRange", 1}, {"def", 8}, {"ammo", 6}, {"cost", 110}}, {"airmobile"});
  t("sappers", {{"nat", "RU"}, {"name", "Sappers"}, {"cls", "Combat engineers"}, {"icon", "eng"}, {"mob", "foot"}, {"clear", "lane"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 8}, {"hard", 7}, {"def", 8}, {"ammo", 4}, {"cost", 110}, {"mines", 2}}, {"airmobile", "engineer", "mineLay"});
  t("msta", {{"nat", "RU"}, {"name", "2S19M2 Msta-S"}, {"cls", "Self-propelled howitzer"}, {"icon", "arty"}, {"mob", "track"}}, {{"move", 5}, {"sight", 1}, {"ind", 6}, {"soft", 14}, {"hard", 9}, {"def", 7}, {"ammo", 6}, {"cost", 240}}, {});
  t("tornados", {{"nat", "RU"}, {"name", "Tornado-S"}, {"cls", "Rocket artillery"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 1}, {"ind", 9}, {"soft", 17}, {"hard", 8}, {"def", 4}, {"ammo", 2}, {"cost", 300}}, {"!armor"});
  t("isdm", {{"nat", "RU"}, {"name", "ISDM Zemledelie"}, {"cls", "Remote mine-laying system"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 1}, {"def", 4}, {"cost", 200}, {"mineRemote", 7}, {"mines", 2}}, {"!armor"});
  t("gmz3", {{"nat", "RU"}, {"name", "GMZ-3"}, {"cls", "Tracked minelayer"}, {"icon", "minelayer"}, {"mob", "track"}}, {{"move", 6}, {"sight", 2}, {"def", 8}, {"cost", 120}, {"mines", 3}}, {"mineLay"});
  t("pantsir", {{"nat", "RU"}, {"name", "Pantsir-S1"}, {"cls", "Short/medium-range air defence"}, {"icon", "spaag"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 3}, {"airSight", 6}, {"aaRange", 3}, {"air", 16}, {"range", 1}, {"soft", 7}, {"hard", 3}, {"def", 6}, {"ammo", 12}, {"cost", 280}}, {});
  t("torm2", {{"nat", "RU"}, {"name", "Tor-M2"}, {"cls", "Medium-range air defence"}, {"icon", "sam"}, {"mob", "track"}}, {{"move", 5}, {"sight", 2}, {"airSight", 7}, {"aaRange", 4}, {"air", 17}, {"def", 6}, {"ammo", 8}, {"cost", 300}}, {"missile"});
  t("ka52", {{"nat", "RU"}, {"name", "Ka-52M"}, {"cls", "Attack helicopter"}, {"icon", "ka52"}, {"mob", "air"}}, {{"move", 12}, {"sight", 4}, {"range", 3}, {"soft", 12}, {"hard", 15}, {"airDef", 11}, {"ammo", 3}, {"fuel", 55}, {"cost", 340}}, {"heli", "atgm"});
  t("orlan", {{"nat", "RU"}, {"name", "Orlan-10"}, {"cls", "Reconnaissance UAV"}, {"icon", "uav"}, {"mob", "air"}}, {{"move", 12}, {"sight", 5}, {"airDef", 3}, {"fuel", 40}, {"cost", 90}}, {"uav", "recon"});
  t("lancet", {{"nat", "RU"}, {"name", "Lancet team"}, {"cls", "Loitering munition"}, {"icon", "lm"}, {"mob", "wheel"}}, {{"move", 5}, {"sight", 2}, {"drone", 7}, {"soft", 10}, {"hard", 15}, {"def", 4}, {"ammo", 3}, {"cost", 180}}, {"!armor"});
  t("mi8", {{"nat", "RU"}, {"name", "Mi-8AMTSh"}, {"cls", "Transport helicopter"}, {"icon", "nh90"}, {"mob", "air"}}, {{"move", 12}, {"sight", 3}, {"airDef", 9}, {"fuel", 55}, {"cost", 200}, {"cap", 1}}, {"heli"});
  t("vdv", {{"nat", "RU"}, {"name", "VDV paratroopers"}, {"cls", "Airborne infantry (Verba MANPADS)"}, {"icon", "para"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 12}, {"hard", 10}, {"air", 8}, {"aaRange", 1}, {"def", 9}, {"ammo", 6}, {"cost", 160}}, {"airmobile", "para", "atgm"});
  t("tigr", {{"nat", "RU"}, {"name", "Tigr-M"}, {"cls", "Reconnaissance vehicle"}, {"icon", "recon"}, {"mob", "wheel"}}, {{"move", 10}, {"sight", 5}, {"range", 1}, {"soft", 6}, {"hard", 3}, {"def", 7}, {"ammo", 4}, {"cost", 120}}, {"recon"});
  t("mtu72", {{"nat", "RU"}, {"name", "MTU-72"}, {"cls", "Bridge layer"}, {"icon", "bridge"}, {"mob", "track"}}, {{"move", 6}, {"sight", 2}, {"def", 12}, {"cost", 140}}, {"bridge"});
  t("bmr3", {{"nat", "RU"}, {"name", "BMR-3M"}, {"cls", "Mine-clearing vehicle"}, {"icon", "clear"}, {"mob", "track"}, {"clear", "full"}}, {{"move", 5}, {"sight", 2}, {"range", 1}, {"soft", 4}, {"hard", 2}, {"def", 13}, {"ammo", 3}, {"cost", 170}}, {});
  t("m1e3", {{"nat", "US"}, {"name", "M1E3 Abrams"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 7}, {"sight", 3}, {"range", 2}, {"soft", 11}, {"hard", 19}, {"def", 17}, {"ammo", 8}, {"cost", 320}}, {"aps"});
  t("m1a2", {{"nat", "US"}, {"name", "M1A2 SEPv3"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 10}, {"hard", 18}, {"def", 17}, {"ammo", 8}, {"cost", 290}}, {"aps"});
  t("m2a4", {{"nat", "US"}, {"name", "M2A4 Bradley"}, {"cls", "Infantry fighting vehicle"}, {"icon", "ifv"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 13}, {"hard", 12}, {"air", 2}, {"def", 12}, {"ammo", 8}, {"cost", 210}}, {"atgm", "squad"});
  t("stryker", {{"nat", "US"}, {"name", "M1126 Stryker"}, {"cls", "Armoured personnel carrier"}, {"icon", "apc"}, {"mob", "wheel"}}, {{"move", 8}, {"sight", 3}, {"range", 1}, {"soft", 10}, {"hard", 6}, {"air", 2}, {"def", 8}, {"ammo", 6}, {"cost", 130}}, {"squad"});
  t("usinf", {{"nat", "US"}, {"name", "Infantry"}, {"cls", "Infantry (Javelin, Stinger)"}, {"icon", "inf"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 11}, {"hard", 10}, {"air", 9}, {"aaRange", 1}, {"def", 9}, {"ammo", 6}, {"cost", 130}}, {"airmobile", "atgm"});
  t("usab", {{"nat", "US"}, {"name", "82nd Airborne"}, {"cls", "Airborne infantry"}, {"icon", "para"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 12}, {"hard", 10}, {"def", 9}, {"ammo", 6}, {"cost", 160}}, {"airmobile", "para", "atgm"});
  t("useng", {{"nat", "US"}, {"name", "Combat engineers"}, {"cls", "Combat engineers"}, {"icon", "eng"}, {"mob", "foot"}, {"clear", "lane"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 8}, {"hard", 7}, {"def", 8}, {"ammo", 4}, {"cost", 120}, {"mines", 2}}, {"airmobile", "engineer", "mineLay"});
  t("jltv", {{"nat", "US"}, {"name", "JLTV recon"}, {"cls", "Reconnaissance vehicle"}, {"icon", "recon"}, {"mob", "wheel"}}, {{"move", 11}, {"sight", 5}, {"range", 1}, {"soft", 6}, {"hard", 3}, {"def", 7}, {"ammo", 4}, {"cost", 120}}, {"recon"});
  t("m109a7", {{"nat", "US"}, {"name", "M109A7 Paladin"}, {"cls", "Self-propelled howitzer"}, {"icon", "arty"}, {"mob", "track"}}, {{"move", 5}, {"sight", 1}, {"ind", 6}, {"soft", 14}, {"hard", 9}, {"def", 7}, {"ammo", 6}, {"cost", 250}}, {});
  t("himars", {{"nat", "US"}, {"name", "M142 HIMARS"}, {"cls", "Rocket artillery"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 7}, {"sight", 1}, {"ind", 10}, {"soft", 17}, {"hard", 9}, {"def", 4}, {"ammo", 2}, {"cost", 310}}, {"!armor"});
  t("volcano", {{"nat", "US"}, {"name", "Volcano"}, {"cls", "Mine-dispensing system"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 1}, {"def", 4}, {"cost", 180}, {"mineRemote", 5}, {"mines", 2}}, {"!armor"});
  t("mshorad", {{"nat", "US"}, {"name", "M-SHORAD"}, {"cls", "Short-range air defence"}, {"icon", "spaag"}, {"mob", "wheel"}}, {{"move", 8}, {"sight", 3}, {"airSight", 5}, {"aaRange", 2}, {"air", 15}, {"range", 1}, {"soft", 7}, {"hard", 4}, {"def", 8}, {"ammo", 12}, {"cost", 230}}, {});
  t("nasams", {{"nat", "US"}, {"name", "NASAMS"}, {"cls", "Medium-range air defence"}, {"icon", "sam"}, {"mob", "wheel"}}, {{"move", 5}, {"sight", 2}, {"airSight", 7}, {"aaRange", 5}, {"air", 17}, {"def", 4}, {"ammo", 6}, {"cost", 300}}, {"!armor", "missile"});
  t("ah64e", {{"nat", "US"}, {"name", "AH-64E Apache"}, {"cls", "Attack helicopter – Hellfire, 30 mm"}, {"icon", "tiger"}, {"mob", "air"}}, {{"move", 12}, {"sight", 4}, {"range", 3}, {"soft", 13}, {"hard", 17}, {"airDef", 12}, {"ammo", 3}, {"fuel", 55}, {"cost", 380}}, {"heli", "atgm"});
  t("uh60m", {{"nat", "US"}, {"name", "UH-60M Black Hawk"}, {"cls", "Transport helicopter"}, {"icon", "nh90"}, {"mob", "air"}}, {{"move", 13}, {"sight", 3}, {"airDef", 9}, {"fuel", 55}, {"cost", 210}, {"cap", 1}}, {"heli"});
  t("mq1c", {{"nat", "US"}, {"name", "MQ-1C Gray Eagle"}, {"cls", "Reconnaissance UAV"}, {"icon", "uav"}, {"mob", "air"}}, {{"move", 14}, {"sight", 6}, {"airDef", 4}, {"fuel", 52}, {"cost", 120}}, {"uav", "recon"});
  t("swblade", {{"nat", "US"}, {"name", "Switchblade 600 team"}, {"cls", "Loitering munition"}, {"icon", "lm"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 2}, {"drone", 7}, {"soft", 10}, {"hard", 15}, {"def", 4}, {"ammo", 3}, {"cost", 180}}, {"!armor"});
  t("m1074", {{"nat", "US"}, {"name", "M1074 JAB"}, {"cls", "Bridge layer"}, {"icon", "bridge"}, {"mob", "track"}}, {{"move", 6}, {"sight", 2}, {"def", 14}, {"cost", 160}}, {"bridge"});
  t("m1150", {{"nat", "US"}, {"name", "M1150 ABV"}, {"cls", "Assault breacher vehicle"}, {"icon", "clear"}, {"mob", "track"}, {"clear", "full"}}, {{"move", 5}, {"sight", 2}, {"range", 1}, {"soft", 4}, {"hard", 2}, {"def", 15}, {"ammo", 3}, {"cost", 190}}, {});
  t("ztz100", {{"nat", "CN"}, {"name", "Type 100 (ZTZ-100)"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 7}, {"sight", 4}, {"range", 2}, {"soft", 10}, {"hard", 17}, {"def", 15}, {"ammo", 8}, {"cost", 300}}, {"aps"});
  t("ztz99a", {{"nat", "CN"}, {"name", "ZTZ-99A"}, {"cls", "Main battle tank"}, {"icon", "tank"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 10}, {"hard", 16}, {"def", 15}, {"ammo", 8}, {"cost", 260}}, {});
  t("zbd04a", {{"nat", "CN"}, {"name", "ZBD-04A"}, {"cls", "Infantry fighting vehicle"}, {"icon", "ifv"}, {"mob", "track"}}, {{"move", 6}, {"sight", 3}, {"range", 2}, {"soft", 13}, {"hard", 10}, {"air", 2}, {"def", 9}, {"ammo", 8}, {"cost", 170}}, {"amph", "atgm", "squad"});
  t("zbl08", {{"nat", "CN"}, {"name", "ZBL-08"}, {"cls", "Wheeled infantry fighting vehicle"}, {"icon", "apc"}, {"mob", "wheel"}}, {{"move", 8}, {"sight", 3}, {"range", 1}, {"soft", 10}, {"hard", 6}, {"air", 2}, {"def", 8}, {"ammo", 6}, {"cost", 130}}, {"amph", "squad"});
  t("plainf", {{"nat", "CN"}, {"name", "Mechanised infantry"}, {"cls", "Infantry (FN-16 MANPADS)"}, {"icon", "inf"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 10}, {"hard", 8}, {"air", 9}, {"aaRange", 1}, {"def", 8}, {"ammo", 6}, {"cost", 110}}, {"airmobile"});
  t("plaab", {{"nat", "CN"}, {"name", "Airborne infantry"}, {"cls", "Airborne infantry"}, {"icon", "para"}, {"mob", "foot"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 12}, {"hard", 10}, {"def", 9}, {"ammo", 6}, {"cost", 160}}, {"airmobile", "para", "atgm"});
  t("plaeng", {{"nat", "CN"}, {"name", "Combat engineers"}, {"cls", "Combat engineers"}, {"icon", "eng"}, {"mob", "foot"}, {"clear", "lane"}}, {{"move", 3}, {"sight", 2}, {"range", 1}, {"soft", 8}, {"hard", 7}, {"def", 8}, {"ammo", 4}, {"cost", 110}, {"mines", 2}}, {"airmobile", "engineer", "mineLay"});
  t("csk", {{"nat", "CN"}, {"name", "CSK-181"}, {"cls", "Reconnaissance vehicle"}, {"icon", "recon"}, {"mob", "wheel"}}, {{"move", 10}, {"sight", 5}, {"range", 1}, {"soft", 6}, {"hard", 3}, {"def", 7}, {"ammo", 4}, {"cost", 120}}, {"recon"});
  t("pcl181", {{"nat", "CN"}, {"name", "PCL-181"}, {"cls", "Truck-mounted howitzer"}, {"icon", "arty"}, {"mob", "wheel"}}, {{"move", 7}, {"sight", 1}, {"ind", 6}, {"soft", 14}, {"hard", 9}, {"def", 5}, {"ammo", 6}, {"cost", 230}}, {"!armor"});
  t("phl16", {{"nat", "CN"}, {"name", "PHL-16"}, {"cls", "Rocket artillery"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 1}, {"ind", 10}, {"soft", 17}, {"hard", 9}, {"def", 4}, {"ammo", 2}, {"cost", 310}}, {"!armor"});
  t("plamine", {{"nat", "CN"}, {"name", "Remote minelayer"}, {"cls", "Rocket mine-laying system"}, {"icon", "mlrs"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 1}, {"def", 4}, {"cost", 190}, {"mineRemote", 7}, {"mines", 2}}, {"!armor"});
  t("pgl625", {{"nat", "CN"}, {"name", "PGL-625"}, {"cls", "Short-range air defence"}, {"icon", "spaag"}, {"mob", "wheel"}}, {{"move", 7}, {"sight", 3}, {"airSight", 5}, {"aaRange", 2}, {"air", 15}, {"range", 1}, {"soft", 7}, {"hard", 3}, {"def", 6}, {"ammo", 12}, {"cost", 230}}, {});
  t("hq17a", {{"nat", "CN"}, {"name", "HQ-17A"}, {"cls", "Medium-range air defence"}, {"icon", "sam"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 2}, {"airSight", 7}, {"aaRange", 4}, {"air", 17}, {"def", 5}, {"ammo", 8}, {"cost", 300}}, {"missile"});
  t("z10", {{"nat", "CN"}, {"name", "Z-10ME"}, {"cls", "Attack helicopter"}, {"icon", "tiger"}, {"mob", "air"}}, {{"move", 12}, {"sight", 4}, {"range", 3}, {"soft", 11}, {"hard", 15}, {"airDef", 10}, {"ammo", 3}, {"fuel", 55}, {"cost", 330}}, {"heli", "atgm"});
  t("z20", {{"nat", "CN"}, {"name", "Z-20"}, {"cls", "Transport helicopter"}, {"icon", "nh90"}, {"mob", "air"}}, {{"move", 13}, {"sight", 3}, {"airDef", 9}, {"fuel", 55}, {"cost", 210}, {"cap", 1}}, {"heli"});
  t("ch4", {{"nat", "CN"}, {"name", "CH-4"}, {"cls", "Reconnaissance UAV"}, {"icon", "uav"}, {"mob", "air"}}, {{"move", 13}, {"sight", 6}, {"airDef", 4}, {"fuel", 52}, {"cost", 110}}, {"uav", "recon"});
  t("plalm", {{"nat", "CN"}, {"name", "Loitering munition team"}, {"cls", "Loitering munition"}, {"icon", "lm"}, {"mob", "wheel"}}, {{"move", 6}, {"sight", 2}, {"drone", 7}, {"soft", 10}, {"hard", 14}, {"def", 4}, {"ammo", 3}, {"cost", 180}}, {"!armor"});
  t("plabridge", {{"nat", "CN"}, {"name", "Bridge layer"}, {"cls", "Bridge layer"}, {"icon", "bridge"}, {"mob", "track"}}, {{"move", 6}, {"sight", 2}, {"def", 12}, {"cost", 140}}, {"bridge"});
  t("placlear", {{"nat", "CN"}, {"name", "Mine-clearing vehicle"}, {"cls", "Mine-clearing vehicle"}, {"icon", "clear"}, {"mob", "track"}, {"clear", "full"}}, {{"move", 5}, {"sight", 2}, {"range", 1}, {"soft", 4}, {"hard", 2}, {"def", 13}, {"ammo", 3}, {"cost", 170}}, {});
  t("lrauv", {{"nat", "*"}, {"name", "Long Range Attack UAV"}, {"cls", "One-way attack drones (special)"}, {"icon", "uav"}, {"mob", "air"}}, {{"move", 0}, {"sight", 0}, {"soft", 14}, {"hard", 16}, {"airDef", 3}, {"def", 2}, {"cost", 300}}, {"uav", "strike"});
  t("farp", {{"nat", "*"}, {"name", "FARP"}, {"cls", "Forward arming and refuelling point"}, {"icon", "farp"}, {"mob", "wheel"}}, {{"move", 5}, {"sight", 1}, {"def", 4}, {"cost", 120}}, {"farp", "!armor"});
  // rotor hubs in the 256 x 256 helicopter pictures (the blades are drawn and turned by code)
  ROTORS["lkh"] = {{148, 94, 108, 0.72, 5}};
  ROTORS["lkh_rkt"] = {{152, 92, 108, 0.72, 5}};
  { Rotor r{148, 104, 104, 0.68, 4}; r.top = true; r.tx = 148; r.ty = 80; r.tr = 12; r.mast = 4; ROTORS["tiger"] = {r}; }
  ROTORS["nh90"] = {{152, 103, 100, 0.66, 4}};
  { Rotor a{130, 112, 112, 0.6, 3}; a.dir = -1; ROTORS["ka52"] = {a, {131, 76, 112, 0.6, 3}}; }
  ROTORS["mi8"] = {{148, 100, 118, 0.64, 5}};
  ROTORS["ah64e"] = {{150, 118, 104, 0.66, 4}};
  ROTORS["uh60m"] = {{152, 126, 106, 0.66, 4}};
  ROTORS["z10"] = {{146, 111, 104, 0.66, 5}};
  ROTORS["z20"] = {{157, 119, 106, 0.66, 5}};
  NATIONS["DE"] = {"Germany", "Bundeswehr", "German", "#2f6fd6", "#173a72"};
  NATIONS["RU"] = {"Russia", "Russian Ground Forces", "Russian", "#c8382e", "#5e1813"};
  NATIONS["US"] = {"USA", "US Army", "US", "#1f9a8a", "#0d4a42"};
  NATIONS["CN"] = {"China", "People's Liberation Army", "Chinese", "#e0a020", "#6b4a08"};
  // which unit type fills each role in an army
  ROLES["DE"] = {{"mbt", "leo2a8"}, {"mbt2", "leo2a8"}, {"ifv", "puma"}, {"apc", "puma"}, {"inf", "pzgren"}, {"para", "fsj"}, {"eng", "pio"}, {"recon", "fennek"}, {"arty", "pzh2000"}, {"mlrs", "mars2"}, {"rmine", "mars2"}, {"shorad", "skyranger"}, {"sam", "irist"}, {"atk", "tiger"}, {"atk2", "lkh"}, {"trans", "nh90"}, {"uav", "luna"}, {"lm", "lmteam"}, {"bridge", "leguan"}, {"clear", "kodiak"}, {"mlayer", "pio"}, {"lrauv", "lrauv"}};
  ROLES["RU"] = {{"mbt", "t90m"}, {"mbt2", "t80bvm"}, {"ifv", "bmp3"}, {"apc", "btr82a"}, {"inf", "msr"}, {"para", "vdv"}, {"eng", "sappers"}, {"recon", "tigr"}, {"arty", "msta"}, {"mlrs", "tornados"}, {"rmine", "isdm"}, {"shorad", "pantsir"}, {"sam", "torm2"}, {"atk", "ka52"}, {"atk2", "ka52"}, {"trans", "mi8"}, {"uav", "orlan"}, {"lm", "lancet"}, {"bridge", "mtu72"}, {"clear", "bmr3"}, {"mlayer", "gmz3"}, {"lrauv", "lrauv"}};
  ROLES["US"] = {{"mbt", "m1e3"}, {"mbt2", "m1a2"}, {"ifv", "m2a4"}, {"apc", "stryker"}, {"inf", "usinf"}, {"para", "usab"}, {"eng", "useng"}, {"recon", "jltv"}, {"arty", "m109a7"}, {"mlrs", "himars"}, {"rmine", "volcano"}, {"shorad", "mshorad"}, {"sam", "nasams"}, {"atk", "ah64e"}, {"atk2", "ah64e"}, {"trans", "uh60m"}, {"uav", "mq1c"}, {"lm", "swblade"}, {"bridge", "m1074"}, {"clear", "m1150"}, {"mlayer", "useng"}, {"lrauv", "lrauv"}};
  ROLES["CN"] = {{"mbt", "ztz100"}, {"mbt2", "ztz99a"}, {"ifv", "zbd04a"}, {"apc", "zbl08"}, {"inf", "plainf"}, {"para", "plaab"}, {"eng", "plaeng"}, {"recon", "csk"}, {"arty", "pcl181"}, {"mlrs", "phl16"}, {"rmine", "plamine"}, {"shorad", "pgl625"}, {"sam", "hq17a"}, {"atk", "z10"}, {"atk2", "z10"}, {"trans", "z20"}, {"uav", "ch4"}, {"lm", "plalm"}, {"bridge", "plabridge"}, {"clear", "placlear"}, {"mlayer", "plaeng"}, {"lrauv", "lrauv"}};
}
}  // namespace AG
