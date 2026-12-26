  {
    auto m = std::make_shared<MapDef>();
    m->id = "first-light"; m->name = "First Light"; m->song = "ops3";
    m->brief = "Your first command. The Halcyon sector is unclaimed – only local militias hold its worlds.\nInvasion fleets (stripe at the base) land troops and take systems whose garrison is beaten. Battle fleets (stripe at the tip) protect them.\nDrag from your shipyard to a neighbouring system to send your fleets. Take all six systems.";
    m->hint = "Drag from Halcyon to Vega to send your fleets.";
    m->players = 1;
    m->bank = {4}; m->bankSet = true;
    for (const char* l : {"HAL 150 380 ind 0 12 I5 B2", "VEG 330 250 out - 3", "RHO 340 510 res - 3", "KEP 540 300 out - 4", "TAU 560 540 res - 4", "LYR 780 400 ind - 6"}) m->systems.push_back(sys(l));
    m->lanes = lanes("HAL-VEG HAL-RHO VEG-RHO VEG-KEP RHO-TAU KEP-TAU KEP-LYR TAU-LYR");
    names(*m, {{"HAL", "Halcyon"}, {"VEG", "Vega"}, {"RHO", "Rho Ceti"}, {"KEP", "Kepler"}, {"TAU", "Tau Ori"}, {"LYR", "Lyra"}});
    m->goal.type = "ownAll";
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "supply-lines"; m->name = "Supply Lines"; m->song = "ops1";
    m->brief = "Mining colonies ship supply along your lanes to the nearest shipyard. Supply builds ships and defences.\nPirates have fortified three mines with battle stations. Siege fleets (stripe in the middle) tear down stations and shields.\nDeliver 40 supply to your shipyards.";
    m->hint = "Siege fleets break stations. Invade the mines and keep the lanes open.";
    m->players = 1;
    m->bank = {4}; m->bankSet = true;
    for (const char* l : {"ARC 130 360 ind 0 12 B3 S2 I4", "NAO 300 220 out - 3", "MIR 300 520 res - 4", "SPI 480 140 res - 5 st", "CAS 500 380 out - 4", "POL 480 600 res - 5 st", "WEZ 690 260 out - 4", "ZOS 690 500 rep - 4", "DEN 850 380 res - 6 st sh"}) m->systems.push_back(sys(l));
    m->lanes = lanes("ARC-NAO ARC-MIR NAO-SPI NAO-CAS MIR-CAS MIR-POL SPI-WEZ CAS-WEZ CAS-ZOS POL-ZOS WEZ-DEN ZOS-DEN");
    names(*m, {{"ARC", "Arcadia"}, {"NAO", "Naos"}, {"MIR", "Mirach"}, {"SPI", "Spica"}, {"CAS", "Castor"}, {"POL", "Pollux"}, {"WEZ", "Wezen"}, {"ZOS", "Zosma"}, {"DEN", "Deneb"}});
    m->goal.type = "collect"; m->goal.n = 40;
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "contact"; m->name = "Contact"; m->song = "ops1";
    m->brief = "Red Hegemony scouts have crossed into the Orion gap. Their shipyard lies across the sector.\nBattle fleets win fights between fleets. Your shipyards build the type you select in the system panel.\nDestroy the Hegemony presence in the sector.";
    m->hint = "Select your shipyard to choose what it builds. Mix battle and invasion fleets.";
    m->players = 2;
    m->ai = {"easy"};
    m->bank = {6, 4}; m->bankArr = true; m->bankSet = true;
    for (const char* l : {"ORI 120 380 ind 0 12 B3 I3 S1", "AL1 270 230 res - 4", "AL2 270 530 out - 3", "BE1 450 180 out - 4", "BE2 460 380 rep - 5", "BE3 450 590 res - 4", "GA1 640 230 out - 3", "GA2 640 530 res - 4", "RED 800 380 ind 1 12 B3 I3 S1"}) m->systems.push_back(sys(l));
    m->lanes = lanes("ORI-AL1 ORI-AL2 AL1-BE1 AL1-BE2 AL2-BE2 AL2-BE3 BE1-GA1 BE2-GA1 BE2-GA2 BE3-GA2 GA1-RED GA2-RED");
    names(*m, {{"ORI", "Orion Gate"}, {"AL1", "Alnair"}, {"AL2", "Ankaa"}, {"BE1", "Bellatrix"}, {"BE2", "Betelgeuse"}, {"BE3", "Saiph"}, {"GA1", "Gienah"}, {"GA2", "Gacrux"}, {"RED", "Rasalas"}});
    m->goal.type = "elim";
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "bottleneck"; m->name = "Bottleneck"; m->song = "ops2";
    m->brief = "The Hegemony is massing its fleets. Everything they send must pass the Thuban Narrows.\nHold Thuban for four minutes. It already has a battle station; more stations and shields, bought with supply, make a system hard to crack.\nDo not lose your capital, Sirius.";
    m->hint = "Select Thuban and buy a station and a shield. Keep battle fleets in orbit.";
    m->players = 2;
    m->ai = {"normal"};
    m->bank = {12, 4}; m->bankArr = true; m->bankSet = true;
    for (const char* l : {"SIR 110 380 ind 0 12 B4 I2 S1 sh", "W1 250 220 res 0 8", "W2 250 540 res 0 8", "W3 400 380 rep 0 8", "THU 560 380 out 0 8 st B2", "E1 700 220 res 1 8", "E2 700 540 res 1 8", "E3 760 380 out 1 6 B1", "HEG 880 380 ind 1 12 B4 I2 S1", "N1 560 160 out - 5", "N2 560 600 out - 5"}) m->systems.push_back(sys(l));
    m->lanes = lanes("SIR-W1 SIR-W2 W1-W3 W2-W3 W3-THU THU-E3 E1-E3 E2-E3 E1-HEG E2-HEG E3-HEG W1-N1 N1-E1 W2-N2 N2-E2");
    names(*m, {{"SIR", "Sirius"}, {"W1", "Wega"}, {"W2", "Wasat"}, {"W3", "Wolf Dock"}, {"THU", "Thuban"}, {"E1", "Eltanin"}, {"E2", "Enif"}, {"E3", "Errai"}, {"HEG", "Hegemon"}, {"N1", "Nunki"}, {"N2", "Nashira"}});
    m->goal.type = "hold"; m->goal.sys = {"THU"}; m->goal.time = 240; m->goal.keep = "SIR";
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "scorched-earth"; m->name = "Scorched Earth"; m->song = "ops2";
    m->brief = "The Hegemony fleet is too strong to fight head on – but it runs on supply from three mining colonies.\nSiege fleets can raze a system: select a hostile system where your siege fleet sits, switch on Raze, and once its defences are down the world is destroyed for good.\nRaze Shaula, Sabik and Lesath.";
    m->hint = "Raze needs siege fleets in orbit and no working defences. Battle fleets keep them alive.";
    m->players = 2;
    m->ai = {"easy"};
    m->bank = {10, 10}; m->bankArr = true; m->bankSet = true;
    for (const char* l : {"HOM 120 600 ind 0 14 B5 S5 I2 sh", "P1 280 480 res 0 8", "P2 140 400 out 0 6", "R1 300 280 out - 4", "R2 460 560 out - 4", "R3 470 380 rep - 5", "SHA 420 140 res 1 8 st", "SAB 650 300 res 1 8", "LES 800 560 res 1 8 sh", "C1 640 460 out 1 6", "HQ 820 160 ind 1 14 B4 I2 S1 st", "C2 860 360 out 1 6"}) m->systems.push_back(sys(l));
    m->lanes = lanes("HOM-P1 HOM-P2 P1-P2 P2-R1 P1-R2 P1-R3 R1-R3 R1-SHA R3-SAB R2-C1 R3-C1 SHA-HQ SAB-HQ SAB-C1 C1-LES LES-C2 C2-HQ SAB-C2 R2-LES");
    names(*m, {{"HOM", "Homestead"}, {"P1", "Procyon"}, {"P2", "Phact"}, {"R1", "Regor"}, {"R2", "Rigel"}, {"R3", "Ruchbah Dock"}, {"SHA", "Shaula"}, {"SAB", "Sabik"}, {"LES", "Lesath"}, {"C1", "Chara"}, {"HQ", "Hegemony Prime"}, {"C2", "Cursa"}});
    m->goal.type = "raze"; m->goal.sys = {"SHA", "SAB", "LES"};
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "two-fronts"; m->name = "Two Fronts"; m->song = "ops1";
    m->brief = "You hold the centre of the Draco reach. The Hegemony attacks from the west, the Amber Syndicate from the east – and they are no friends of each other.\nLet them bleed, then strike. Defeat both.";
    m->hint = "Fortify the side you cannot attack yet. Enemy convoys passing your fleets are seized.";
    m->players = 3;
    m->ai = {"easy", "easy"};
    m->bank = {8, 6, 6}; m->bankArr = true; m->bankSet = true;
    for (const char* l : {"CEN 480 380 ind 0 14 B6 I3 S2 sh", "C1 480 200 res - 5", "C2 480 560 res - 5", "W1 320 280 out - 4", "W2 320 480 out - 4", "E1 640 280 out - 4", "E2 640 480 out - 4", "WR 170 200 res - 5", "WM 160 380 ind 1 12 B4 I3 S1", "WS 170 560 res - 5", "ER 790 200 res - 5", "EM 800 380 ind 2 12 B4 I3 S1", "ES 790 560 res - 5", "N 480 90 rep - 6", "S 480 660 rep - 6"}) m->systems.push_back(sys(l));
    m->lanes = lanes("CEN-C1 CEN-C2 CEN-W1 CEN-W2 CEN-E1 CEN-E2 C1-W1 C1-E1 C2-W2 C2-E2 W1-WR W1-WM W2-WM W2-WS E1-ER E1-EM E2-EM E2-ES WR-WM WS-WM ER-EM ES-EM C1-N C2-S N-WR N-ER S-WS S-ES");
    names(*m, {{"CEN", "Draco Core"}, {"C1", "Caph"}, {"C2", "Capella"}, {"W1", "Wezen"}, {"W2", "Wasat"}, {"E1", "Electra"}, {"E2", "Enif"}, {"WR", "Rigel"}, {"WM", "Hegemony Yard"}, {"WS", "Saiph"}, {"ER", "Arneb"}, {"EM", "Syndicate Yard"}, {"ES", "Avior"}, {"N", "North Dock"}, {"S", "South Dock"}});
    m->goal.type = "elim";
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "gauntlet"; m->name = "The Gauntlet"; m->song = "ops2";
    m->brief = "The Hegemony and the Violet Covenant are fighting over the far end of this sector. Their shipyards, Hadar and Merak, lie behind a long run of fortified systems.\nCapture both shipyards. Keep Altair, your capital.";
    m->hint = "Stations stop fleets passing through. Bring siege to break them.";
    m->players = 3;
    m->ai = {"normal", "easy"};
    m->bank = {12, 8, 8}; m->bankArr = true; m->bankSet = true;
    m->colors = {0, 1, 3};
    for (const char* l : {"ALT 100 380 ind 0 14 B5 I4 S2 sh", "A1 230 250 res 0 8", "A2 230 510 res 0 8", "B1 380 180 out - 6 st", "B2 380 380 rep - 6", "B3 380 580 out - 6 st", "C1 540 250 res - 6", "C2 540 510 res - 6", "D1 680 150 out 1 8 st", "D2 680 380 out - 7 st sh", "D3 680 610 out 2 8 st", "HAD 850 230 ind 1 14 B5 I3 S2 sh", "MER 850 530 ind 2 14 B5 I3 S2 sh", "E1 820 380 res - 6"}) m->systems.push_back(sys(l));
    m->lanes = lanes("ALT-A1 ALT-A2 A1-B1 A1-B2 A2-B2 A2-B3 B1-C1 B2-C1 B2-C2 B3-C2 C1-D1 C1-D2 C2-D2 C2-D3 D1-HAD D2-E1 E1-HAD E1-MER D3-MER");
    names(*m, {{"ALT", "Altair"}, {"A1", "Albireo"}, {"A2", "Algol"}, {"B1", "Bellatrix"}, {"B2", "Becrux Dock"}, {"B3", "Biham"}, {"C1", "Canopus"}, {"C2", "Cebalrai"}, {"D1", "Diphda"}, {"D2", "Dschubba"}, {"D3", "Dabih"}, {"HAD", "Hadar"}, {"MER", "Merak"}, {"E1", "Elnath"}});
    m->goal.type = "capture"; m->goal.sys = {"HAD", "MER"}; m->goal.keep = "ALT";
    MISSIONS.push_back(m);
  }
  {
    auto m = std::make_shared<MapDef>();
    m->id = "crown"; m->name = "Crown of Stars"; m->song = "ops4";
    m->brief = "Three powers stand between you and the Crown cluster. Each has a fleet as strong as yours.\nDefeat all of them.";
    m->hint = "Watch for enemies attacking each other – a weakened shipyard is an open door.";
    m->gen.on = true; m->gen.seed = 9119; m->gen.n = 30; m->gen.players = 4;
    m->gen.ai = {"normal", "easy", "easy"};
    m->gen.bank = {10, 8, 8, 8}; m->gen.bankArr = true; m->gen.bankSet = true;
    m->goal.type = "elim";
    MISSIONS.push_back(m);
  }
