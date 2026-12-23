// converted from the tables of the browser version
const std::vector<Laser> LASERS = {
  {"pulse", "Pulse Laser", 9, 0.24, 4.5, 0xff3030, "pulse", 400, 1, false},
  {"beam", "Beam Laser", 7, 0.11, 3, 0xffd040, "beam", 1000, 4, false},
  {"military", "Military Laser", 11, 0.1, 3.2, 0x40ff90, "military", 6000, 10, false},
  {"mining", "Mining Laser", 15, 0.45, 6.5, 0x40c8ff, "mining", 800, 4, true},
};
const std::vector<Equip> EQUIP = {
  {"fuel", "Fuel (refill)", -1, 1, "", "Fills the tanks. 2 Cr per light year."},
  {"missile", "Homing Missile", 30, 1, "", "Lock a target with T and launch with M."},
  {"laser_f", "Front Laser", -1, 1, "front", "Choose the type with left / right."},
  {"laser_r", "Rear Laser", -1, 3, "rear", "Fires when you look backwards (view 2)."},
  {"bay", "Large Cargo Bay", 400, 1, "", "Adds 50 % to the cargo capacity."},
  {"ecm", "E.C.M. System", 600, 2, "", "Destroys all missiles in range (key Z)."},
  {"scoop", "Fuel Scoops", 525, 5, "", "Scoop cargo canisters and skim fuel from stars."},
  {"pod", "Escape Pod", 1000, 6, "", "Saves your life and your credits (Delete key)."},
  {"bomb", "Energy Bomb", 900, 7, "", "Destroys every small ship nearby (key B)."},
  {"energy", "Extra Energy Unit", 1500, 8, "", "Recharges energy and shields twice as fast."},
  {"shield", "Shield Booster", 2500, 9, "", "Shields are 50 % stronger."},
  {"dock", "Docking Computer", 1500, 9, "", "Docks for you (key L)."},
  {"galactic", "Galactic Hyperdrive", 5000, 10, "", "One jump to the next galaxy (key G). Used up."},
};
const std::vector<ShipDef> SHIPS = {
  {"kestrel", "Kestrel Mk II", "trader", 45000, 20, 320, 2.4, 1.2, 60, 100, 4, 7, 42, 1, 0},
  {"wren", "Wren Courier", "trader", 28000, 10, 430, 3, 1.5, 45, 80, 2, 7, 30, 0.6, 0},
  {"mule", "Mule Hauler", "trader", 62000, 60, 230, 1.6, 0.9, 80, 120, 2, 7, 64, 1, 0},
  {"falcon", "Falcon Interceptor", "fighter", 96000, 12, 430, 3.2, 1.6, 110, 140, 4, 7, 38, 2, 0},
  {"atlas", "Atlas Freighter", "trader", 165000, 140, 200, 1.2, 0.7, 150, 200, 3, 8, 110, 2, 0},
  {"vanguard", "Vanguard Gunship", "fighter", 245000, 40, 340, 2.5, 1.3, 190, 230, 6, 7, 60, 3, 0},
  {"seraph", "Seraph Explorer", "fighter", 390000, 70, 390, 2.6, 1.35, 210, 260, 5, 10, 72, 3, 0},
  {"jackal", "Jackal Raider", "pirate", 0, 4, 400, 3, 1.6, 40, 70, 1, 0, 32, 1, 40},
  {"raptor", "Raptor Corsair", "pirate", 0, 10, 360, 2.4, 1.3, 90, 130, 2, 0, 48, 2, 120},
  {"warden", "Warden Patrol", "police", 0, 0, 450, 3, 1.6, 90, 120, 2, 0, 40, 2, 0},
  {"xyrrid", "Xyrrid Hive Ship", "alien", 0, 0, 260, 1.2, 0.8, 400, 500, 0, 0, 140, 8, 600},
  {"drone", "Xyrrid Drone", "alien", 0, 0, 460, 3.4, 1.8, 30, 50, 0, 0, 22, 1, 60},
  {"asteroid", "Asteroid", "rock", 0, 0, 20, 0.3, 0.3, 0, 120, 0, 0, 90, 0.1, 0},
  {"boulder", "Boulder", "rock", 0, 0, 40, 0.5, 0.5, 0, 30, 0, 0, 34, 0.05, 0},
  {"canister", "Cargo Canister", "cargo", 0, 0, 0, 1, 1, 0, 18, 0, 0, 12, 0, 0},
  {"pod", "Escape Pod", "cargo", 0, 0, 60, 1, 1, 0, 10, 0, 0, 10, 0, 0},
  {"missile", "Missile", "missile", 0, 0, 720, 3, 2.6, 0, 6, 0, 0, 9, 0.1, 0},
};
const std::vector<std::string> PLAYER_SHIPS = {"wren", "kestrel", "mule", "falcon", "atlas", "vanguard", "seraph"};
