// converted from the tables of the browser version
const std::vector<std::string> ECONOMY = {"Rich Industrial", "Average Industrial", "Poor Industrial", "Mainly Industrial", "Mainly Agricultural", "Rich Agricultural", "Average Agricultural", "Poor Agricultural"};
const std::vector<std::string> GOV = {"Anarchy", "Feudal", "Multi-Government", "Dictatorship", "Communist", "Confederacy", "Democracy", "Corporate State"};
const std::vector<std::string> GALAXY_NAMES = {"Cygnus Reach", "The Amber Drift", "Orion Shallows", "Veil of Kesh", "The Iron Spiral", "Lumen Expanse", "Thalassa Cluster", "The Far Rim"};
const std::vector<std::string> SYL = {"za", "ce", "bi", "so", "us", "es", "ar", "ma", "in", "di", "re", "a", "er", "at", "en", "be", "ra", "la", "ve", "ti", "ed", "or", "qu", "an", "te", "is", "ri", "on", "lo", "ka", "xe", "vy", "ny", "ur", "ol", "ix", "em", "tho", "ga", "dru", "sel", "op", "ny", "zu", "ha", "mir", "ok", "el"};
const std::vector<std::string> SPECIES_ADJ = {"Large", "Fierce", "Small", "Green", "Red", "Yellow", "Blue", "Black", "Harmless", "Slimy", "Bug-Eyed", "Horned", "Bony", "Fat", "Furry", "Feathered", "Six-Legged", "Crystalline"};
const std::vector<std::string> SPECIES_NOUN = {"Rodents", "Frogs", "Lizards", "Lobsters", "Birds", "Humanoids", "Felines", "Insects", "Molluscs", "Fungoids", "Otters", "Moths"};
const std::vector<std::string> FAMOUS = {"famous", "noted", "well known", "notorious", "celebrated", "infamous", "loved"};
const std::vector<std::string> FOR_THINGS = {"its ancient {X} forests", "its {X} tea ceremonies", "its vast oceans of {X}", "its mad {X} sport", "its exotic {X} cuisine", "its unusual {X} poetry", "its endless {X} festivals", "its deadly {X} storms", "its lethargic {X} zoos", "its fabulous {X} night markets", "its spectacular {X} geysers", "its hostile {X} jungles"};
const std::vector<std::string> X_WORDS = {"moss", "glass", "coral", "jelly", "lava", "crystal", "fungus", "orchid", "salt", "sand", "pepper", "ice"};
const std::vector<std::string> PLAGUE = {"a plague of {S}", "frequent outbreaks of {S}", "a deep fear of {S}", "the unpredictable {S}", "its vicious {S} wrestling", "its love of {S} racing"};
const std::vector<std::string> MISC = {"The locals are said to be extremely polite to visitors.", "Watch out for the customs officers – they are bored.", "Travellers praise the station's noodle bars.", "The planet has no moon and is a little sad about it.", "Pilots are advised to avoid the outer asteroid belt.", "Its orbital station is said to smell of cinnamon.", "Nobody remembers who built the old ruins here.", "Tourists come for the sunsets and leave for the taxes.", "The local bureaucracy is legendary throughout the sector."};
const std::vector<Good> GOODS = {
  {"food", "Food", "t", 19, -2, 7, 6, 15, 0},
  {"textiles", "Textiles", "t", 21, -1, 7, 10, 15, 0},
  {"radio", "Radioactives", "t", 64, -3, 15, 2, 7, 0},
  {"droids", "Service Droids", "t", 39, -5, 31, 0, 31, 1},
  {"spirits", "Spirits", "t", 82, -5, 15, 18, 15, 0},
  {"lux", "Luxuries", "t", 192, 8, 3, 16, 3, 0},
  {"narc", "Narcotics", "t", 230, 28, 120, 6, 120, 3},
  {"comp", "Computers", "t", 151, 14, 31, 54, 7, 0},
  {"mach", "Machinery", "t", 115, 6, 15, 40, 7, 0},
  {"alloys", "Alloys", "t", 77, 1, 31, 30, 31, 0},
  {"arms", "Firearms", "t", 121, 13, 7, 4, 7, 2},
  {"furs", "Furs", "t", 174, -9, 63, 2, 31, 0},
  {"minerals", "Minerals", "t", 31, -1, 3, 52, 7, 0},
  {"gold", "Gold", "kg", 95, -1, 7, 6, 31, 0},
  {"platinum", "Platinum", "kg", 168, -2, 31, 3, 15, 0},
  {"gems", "Gemstones", "g", 44, -1, 15, 2, 7, 0},
  {"alien", "Alien Artifacts", "t", 52, 15, 63, 0, 0, 0},
};
const std::map<std::string, PlanetType> PLANET_TYPES = {
  {"terran", {0.6, 0x6ab0ff, false}},
  {"ocean", {0.7, 0x7ac0ff, false}},
  {"desert", {0.15, 0xffc080, false}},
  {"ice", {0.3, 0xa0c8f0, false}},
  {"jungle", {0.75, 0x8fe0c4, false}},
  {"volcanic", {0.25, 0xff8040, true}},
  {"toxic", {0.8, 0xc8ff60, false}},
  {"barren", {0, 0xa0a0b0, false}},
};
const std::vector<StarClass> STAR_CLASSES = {{"M", 0xff8a5a, 0.7}, {"K", 0xffb870, 0.85}, {"G", 0xfff2c0, 1}, {"F", 0xfffaf0, 1.15}, {"A", 0xd0e0ff, 1.35}, {"B", 0xa8c0ff, 1.6}};
const std::vector<std::pair<int, std::string>> RANKS = {{0, "Harmless"}, {4, "Mostly Harmless"}, {10, "Poor"}, {20, "Average"}, {40, "Above Average"}, {80, "Competent"}, {180, "Dangerous"}, {400, "Deadly"}, {900, "LEGEND"}};
