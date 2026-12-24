class_name Data
# everything that is content: thieves, guests, traps, loot, items, evenings, places

const THIEVES := [
	{"id": "badger", "name": "Lord Barnaby Sett", "short": "Barnaby", "col": Color(0.93, 0.36, 0.30), "h": 1.62, "walk": "walk_formal", "run": "jog", "line": "Collector of other people's collections."},
	{"id": "stoat", "name": "Madame Odette Vair", "short": "Odette", "col": Color(0.24, 0.80, 0.70), "h": 1.78, "walk": "walk_female", "run": "run_female", "line": "Has never once been invited twice."}]
const GUESTS := [
	{"id": "colonel", "name": "Colonel Croakley", "tint": Color.WHITE, "walk": "walk_formal"},
	{"id": "dowager", "name": "Lady Pugsworth", "tint": Color.WHITE, "walk": "walk_female"},
	{"id": "poet", "name": "Woolston Fleece", "tint": Color.WHITE, "walk": "walk_relaxed"},
	{"id": "colonel", "name": "Major Puddle", "tint": Color(0.70, 0.82, 1.15), "walk": "walk_happy"},
	{"id": "dowager", "name": "Aunt Prudence", "tint": Color(1.05, 0.78, 0.92), "walk": "walk_large"},
	{"id": "poet", "name": "Barnabas Lamb", "tint": Color(0.75, 0.95, 0.80), "walk": "walk_happy"},
	{"id": "colonel", "name": "Captain Bog", "tint": Color(1.15, 0.80, 0.72), "walk": "walk_large"}]

# where: F furniture, D door, L floor. stun = seconds on the floor or helpless
const TRAPS := {
	"glove": {"name": "Boxing glove", "where": "F", "stun": 2.3, "text": "Springs out of furniture and sends the searcher flying."},
	"soot": {"name": "Soot bomb", "where": "F", "stun": 1.6, "text": "Goes off in the face. Being filthy looks very suspicious."},
	"pepper": {"name": "Sneezing powder", "where": "F", "stun": 0.9, "text": "Ten seconds of sneezing. Every sneeze interrupts everything."},
	"whoopee": {"name": "Whoopee cushion", "where": "F", "stun": 0.8, "text": "Harmless, loud, and socially fatal. Everybody looks."},
	"pudding": {"name": "Bucket of pudding", "where": "D", "stun": 2.2, "text": "Waits above a door. Custard on the head, custard in the eyes."},
	"zap": {"name": "Electric doorknob", "where": "D", "stun": 2.5, "text": "A shocking welcome. The victim glows a little."},
	"marbles": {"name": "Marbles", "where": "L", "stun": 1.9, "text": "The victim slides on, straight into whatever comes next."},
	"glue": {"name": "Flypaper", "where": "L", "stun": 4.2, "text": "Holds the feet. Hammer the USE button to pull free."},
	"spring": {"name": "Spring board", "where": "L", "stun": 1.5, "text": "Launches the victim through the ceiling into another room."},
	"perfume": {"name": "Stink perfume", "where": "L", "stun": 0.7, "text": "Guests flee the smell and everyone knows who it is."},
	"mallet": {"name": "Croquet mallet", "where": "L", "stun": 1.3, "text": "Bonk. For a while left is right and up is down."}}
const TRAP_ORDER := ["glove", "soot", "pepper", "whoopee", "pudding", "zap", "marbles", "glue", "spring", "perfume", "mallet"]
const CHARGES := 2
const REFILL := 20.0

const LOOT := {
	"candlestick": ["Silver candlestick", 80], "coins": ["Stack of ducats", 90], "stamps": ["Stamp album", 100], "teapot": ["Georgian teapot", 110], "cat": ["Porcelain cat", 120], "watch": ["Gold pocket watch", 140],
	"painting": ["Portrait of a pear", 160], "pearls": ["Pearl necklace", 180], "beetle": ["Emerald beetle", 200], "ring": ["Ruby ring", 220], "egg": ["Jewelled egg", 260], "tiara": ["Diamond tiara", 300]}
const ITEMS := {
	"moustache": ["False moustache", "Nobody recognises you for 18 seconds."],
	"champagne": ["Champagne", "Every guest in the room is merry and sees nothing."],
	"glasses": ["Opera glasses", "Shows all loot and all enemy traps on the plan."],
	"letter": ["Forged letter", "The butler has a serious word with your rival."]}
const NOTHING := ["A single sock.", "Somebody's teeth.", "Half a sandwich.", "A stern letter.", "Moths.", "An older sandwich.", "A spare moustache comb.", "Tax papers. Best left alone.", "Dust, but expensive dust.", "A sleeping mouse.", "Nothing at all.", "A map to this very drawer."]

const EVENTS := {
	"dark": {"name": "Power cut", "text": "Nobody can see a thing.", "t": 15.0, "voice": 2, "sub": "The lights appear to have gone out. How novel."},
	"dance": {"name": "The Charleston", "text": "All guests dance in the %s.", "t": 19.0, "voice": 3, "sub": "Dancing, in the main room. I shall be elsewhere."},
	"speech": {"name": "A speech", "text": "All guests listen in the %s.", "t": 18.0, "voice": 4, "sub": "Pray silence for a speech. A long one."},
	"mouse": {"name": "A mouse!", "text": "Guests run about in panic, into every trap.", "t": 13.0, "voice": 5, "sub": "There is a mouse. Please do not all scream at once."},
	"hide": {"name": "Hide and seek", "text": "Guests search the furniture. Your traps await them.", "t": 17.0, "voice": 14, "sub": "A game of hide and seek. At your age."}}

const LEVELS := ["Novice", "Rogue", "Mastermind"]
const LEVEL_TEXT := ["Forgetful, polite and easily distracted.", "Knows the trade.", "Sees traps, keeps grudges, never wastes a second."]
const MINUTES := [3, 5, 8]

# rooms: name, column, row, width, wall, floor, tint, props [type, x, z, turn] ; turn 0 = front faces the viewer
# a room is 6.4 deep: back wall at z -3.2, open front at z 3.2
# doors: [room a, room b, x of the door for doors in the back wall]
const PLACES := [
	{"id": "manor", "name": "Plumley Manor", "text": "Nine rooms, seven guests and a clock with a secret.", "music": "m_manor", "guests": 7, "treasure": ["goose", "The Golden Goose", "gold"], "special": "Secret passage behind the clock and the bookcase.", "window": 0,
		"rooms":
			[
			{"n": "Bedroom", "c": 0, "r": 0, "w": 9.2, "wall": "w_peony", "floor": "f_parquet", "tint": Color(1, 0.95, 0.9), "p": [["bed", -2.9, -1.9, 0], ["wardrobe", 0.1, -2.75, 0], ["drawers", 2.2, -2.8, 0], ["armchair", 2.9, 1.0, -40]], "carpet": [0.2, 0.6, 3.4]},
			{"n": "Bathroom", "c": 1, "r": 0, "w": 8.6, "wall": "w_tiles", "floor": "f_marble", "tint": Color(0.92, 1, 1), "p": [["bathtub", -2.2, -2.2, 0], ["drawers", 2.4, -2.8, 0], ["hamper", 0.55, -2.7, 0], ["palm", 3.4, 1.2, 0]]},
			{"n": "Study", "c": 2, "r": 0, "w": 9.2, "wall": "w_green", "floor": "f_parquet", "tint": Color(1, 0.92, 0.82), "p": [["bookcase", -2.7, -2.8, 0], ["desk", 0.3, -1.0, 0], ["globe", 3.2, 0.9, 0], ["bookcase", 2.6, -2.8, 0], ["trunk", -3.1, 1.3, 40]], "pass": 3},
			{"n": "Gallery", "c": 0, "r": 1, "w": 9.8, "wall": "w_burg", "floor": "f_marble", "tint": Color(1, 0.94, 0.9), "p": [["bust", -3.6, -2.4, 0], ["vase", 3.6, -2.3, 0], ["armour", 1.8, -2.6, 0], ["trunk", -1.8, -2.6, 0]], "carpet": [0, 0.9, 4.0], "art": true},
			{"n": "Great Hall", "c": 1, "r": 1, "w": 11.0, "wall": "w_green", "floor": "f_marble", "tint": Color(1, 0.96, 0.88), "p": [["clock", -3.9, -2.8, 0], ["armour", 4.4, -2.5, 0], ["drawers", -2.2, -2.8, 0], ["palm", -4.6, 1.6, 0], ["vase", 2.4, -2.4, 0]], "carpet": [0, 0.6, 4.6], "gala": true, "pass": 0},
			{"n": "Library", "c": 2, "r": 1, "w": 9.4, "wall": "w_night", "floor": "f_parquet", "tint": Color(0.98, 0.92, 0.84), "p": [["bookcase", -3.1, -2.8, 0], ["bookcase", 3.0, -2.8, 0], ["armchair", -2.6, 0.7, 40], ["table", -1.2, 1.1, 0], ["gramophone", 1.35, -2.7, 0]]},
			{"n": "Kitchen", "c": 0, "r": 2, "w": 9.0, "wall": "w_tiles", "floor": "f_marble", "tint": Color(1, 0.98, 0.92), "p": [["stove", -2.9, -2.5, 0], ["crates", 2.9, -2.5, 0], ["cake", 0.4, 0.7, 20], ["drawers", -1.1, -2.8, 0]]},
			{"n": "Ballroom", "c": 1, "r": 2, "w": 11.6, "wall": "w_burg", "floor": "f_parquet", "tint": Color(1, 0.95, 0.86), "p": [["piano", -4.3, -1.6, 20], ["buffet", 3.4, -2.4, 0], ["gramophone", -2.3, -2.7, 0], ["palm", 5.0, 1.5, 0]], "carpet": [0, 0.8, 4.0], "floor_event": true},
			{"n": "Cloakroom", "c": 2, "r": 2, "w": 8.8, "wall": "w_peony", "floor": "f_deck", "tint": Color(0.96, 0.92, 0.9), "p": [["wardrobe", -2.6, -2.75, 0], ["hamper", 2.6, -2.7, 0], ["trunk", 0.75, -2.7, 0], ["bust", 3.6, 0.8, -90]], "start": true}],
		"doors": [[0, 1], [1, 2], [3, 4], [4, 5], [6, 7], [7, 8], [0, 3, 0.2], [2, 5, 0.0], [1, 4, 0.0], [4, 7, 0.4], [5, 8, -1.0], [3, 6, 0.6]]},
	{"id": "liner", "name": "S.S. Marmalade", "text": "Eight cabins at sea. The floor does as it pleases.", "music": "m_liner", "guests": 6, "treasure": ["gherkin", "The Imperial Gherkin", "green"], "special": "The ship rolls. Everybody slides, and so do the marbles.", "window": 1,
		"rooms":
			[
			{"n": "Bridge", "c": 0, "r": 0, "w": 9.4, "wall": "w_ship", "floor": "f_deck", "tint": Color(1, 1, 1), "p": [["console", 0.0, -2.0, 0], ["globe", 3.3, -2.0, 0], ["trunk", -3.0, -2.6, 0], ["drawers", -3.7, 0.4, 90]]},
			{"n": "Captain's Cabin", "c": 1, "r": 0, "w": 9.0, "wall": "w_night", "floor": "f_deck", "tint": Color(1, 0.94, 0.86), "p": [["bed", -2.8, -1.9, 0], ["desk", 0.6, -2.3, 0], ["bust", 3.5, -2.3, 0], ["armchair", 3.0, 1.1, -45]]},
			{"n": "Spa", "c": 2, "r": 0, "w": 8.6, "wall": "w_tiles", "floor": "f_marble", "tint": Color(0.92, 1, 1), "p": [["bathtub", -2.0, -2.2, 0], ["palm", -3.6, 1.7, 0], ["hamper", 1.05, -2.7, 0], ["wardrobe", 2.6, -2.75, 0]]},
			{"n": "Sun Deck", "c": 3, "r": 0, "w": 9.8, "wall": "w_ship", "floor": "f_deck", "tint": Color(1, 0.98, 0.92), "p": [["crates", -3.2, -2.4, 0], ["bar", 0.8, -1.9, 0], ["palm", 4.1, -2.2, 0], ["armchair", -2.6, 1.2, 35]]},
			{"n": "Engine Room", "c": 0, "r": 1, "w": 9.2, "wall": "w_ship", "floor": "f_deck", "tint": Color(1, 0.86, 0.72), "p": [["stove", -3.0, -2.5, 0], ["crates", 2.9, -2.4, 0], ["trunk", -0.05, -2.6, 0], ["console", -3.7, 1.0, 90]], "start": true},
			{"n": "Grand Saloon", "c": 1, "r": 1, "w": 11.6, "wall": "w_green", "floor": "f_parquet", "tint": Color(1, 0.95, 0.86), "p": [["piano", -4.2, -1.6, 20], ["buffet", 3.6, -2.4, 0], ["vase", -2.0, -2.4, 0], ["gramophone", -0.55, -2.7, 0]], "carpet": [0, 0.8, 4.4], "gala": true, "floor_event": true},
			{"n": "Casino", "c": 2, "r": 1, "w": 9.8, "wall": "w_burg", "floor": "f_parquet", "tint": Color(1, 0.92, 0.84), "p": [["bar", -2.6, -1.9, 0], ["table", 2.0, 0.6, 0], ["table", 0.3, 1.6, 15], ["drawers", 3.9, -2.7, 0], ["armour", 2.4, -2.6, 0]]},
			{"n": "Cargo Hold", "c": 3, "r": 1, "w": 9.2, "wall": "w_ship", "floor": "f_deck", "tint": Color(0.94, 0.90, 0.84), "p": [["crates", -2.9, -2.4, 0], ["trunk", 2.6, -2.6, 0], ["hamper", 0.9, -2.7, 0], ["mummy", 3.9, 0.4, -90], ["crates", -3.4, 1.2, 60]]}],
		"doors": [[0, 1], [1, 2], [2, 3], [4, 5], [5, 6], [6, 7], [0, 4, -1.6], [1, 5, 0.8], [2, 6, 0.2], [3, 7, -1.1]]},
	{"id": "museum", "name": "Museum of Dubious Antiquities", "text": "Gala night among the forgeries. Mind the glass.", "music": "m_museum", "guests": 6, "treasure": ["sandal", "Sandal of the Winged Nephew", "gold"], "special": "Two mummy cases are connected. Glass cases ring an alarm unless you sneak.", "window": 0,
		"rooms":
			[
			{"n": "Hall of Bones", "c": 0, "r": 0, "w": 9.4, "wall": "w_museum", "floor": "f_marble", "tint": Color(1, 0.95, 0.85), "p": [["vitrine", -2.8, -2.6, 0], ["vitrine", 2.8, -2.6, 0], ["crates", -3.4, 1.0, 50], ["bust", 0.9, -2.6, 0]]},
			{"n": "Egyptian Wing", "c": 1, "r": 0, "w": 10.0, "wall": "w_museum", "floor": "f_marble", "tint": Color(1, 0.92, 0.78), "p": [["mummy", -2.7, -2.85, 0], ["vitrine", 3.1, -2.6, 0], ["vase", -4.2, -2.3, 0], ["trunk", 1.2, -2.6, 0]], "pass": 0, "carpet": [0, 0.8, 3.6]},
			{"n": "Restoration", "c": 2, "r": 0, "w": 9.0, "wall": "w_tiles", "floor": "f_deck", "tint": Color(1, 0.98, 0.94), "p": [["desk", -2.4, -2.3, 0], ["hamper", 0.0, -2.7, 0], ["crates", 3.0, -2.4, 0], ["drawers", 3.8, 0.8, -90]]},
			{"n": "Portraits", "c": 0, "r": 1, "w": 9.8, "wall": "w_burg", "floor": "f_parquet", "tint": Color(1, 0.95, 0.9), "p": [["armchair", -2.8, -1.9, 0], ["bust", 2.3, -2.5, 0], ["vase", 3.9, -2.2, 0], ["trunk", -3.6, 1.3, 90]], "art": true, "carpet": [0, 0.8, 4.0]},
			{"n": "Rotunda", "c": 1, "r": 1, "w": 11.6, "wall": "w_night", "floor": "f_marble", "tint": Color(1, 0.96, 0.88), "p": [["armour", -4.6, -2.4, 0], ["armour", 4.6, -2.4, 0], ["buffet", -2.7, -2.4, 0], ["vitrine", 2.9, -2.6, 0]], "carpet": [0, 0.7, 4.8], "gala": true, "floor_event": true},
			{"n": "Map Room", "c": 2, "r": 1, "w": 9.2, "wall": "w_green", "floor": "f_parquet", "tint": Color(1, 0.93, 0.84), "p": [["globe", -3.2, -2.0, 0], ["bookcase", -0.3, -2.8, 0], ["desk", 2.9, -2.2, 0], ["globe", 3.2, 1.0, 0]]},
			{"n": "Gift Shop", "c": 0, "r": 2, "w": 9.0, "wall": "w_peony", "floor": "f_deck", "tint": Color(1, 0.97, 0.92), "p": [["bookcase", -2.8, -2.8, 0], ["cake", 0.5, 0.7, -15], ["drawers", 2.6, -2.8, 0], ["wardrobe", -3.85, 0.6, 90]], "start": true},
			{"n": "Tea Room", "c": 1, "r": 2, "w": 10.4, "wall": "w_peony", "floor": "f_marble", "tint": Color(1, 0.96, 0.9), "p": [["table", -3.0, 0.4, 0], ["table", 3.0, 1.2, 0], ["bar", 2.6, -1.9, 0], ["gramophone", -3.8, -2.7, 0], ["palm", -4.6, 1.6, 0]]},
			{"n": "Archive", "c": 2, "r": 2, "w": 9.2, "wall": "w_green", "floor": "f_deck", "tint": Color(0.92, 0.88, 0.82), "p": [["bookcase", -3.0, -2.8, 0], ["mummy", 3.2, -2.85, 0], ["hamper", -0.9, -2.7, 0], ["crates", 3.4, 1.0, -30]], "pass": 1}],
		"doors": [[0, 1], [1, 2], [3, 4], [4, 5], [6, 7], [7, 8], [0, 3, 0.0], [1, 4, 0.0], [2, 5, 1.4], [3, 6, 0.3], [4, 7, 0.2], [5, 8, 1.7]]},
	{"id": "train", "name": "The Truffle Express", "text": "Seven carriages, one corridor, no way around each other.", "music": "m_train", "guests": 6, "treasure": ["truffle", "The Great Black Truffle", "dark"], "special": "Every tunnel turns the lights out for a few seconds.", "window": 2,
		"rooms":
			[
			{"n": "Locomotive", "c": 0, "r": 0, "w": 9.0, "wall": "w_ship", "floor": "f_deck", "tint": Color(1, 0.84, 0.68), "p": [["stove", -2.8, -2.5, 0], ["console", 0.3, -2.5, 0], ["crates", 2.9, -2.4, 0], ["hamper", 0.0, 1.7, 180]], "start": true},
			{"n": "Kitchen Car", "c": 1, "r": 0, "w": 9.4, "wall": "w_tiles", "floor": "f_marble", "tint": Color(1, 0.98, 0.92), "p": [["stove", -3.2, -2.5, 0], ["buffet", 0.2, -2.4, 0], ["crates", 3.3, -2.4, 0], ["cake", 0.2, 1.3, 90]]},
			{"n": "Dining Car", "c": 2, "r": 0, "w": 11.0, "wall": "w_train", "floor": "f_parquet", "tint": Color(1, 0.94, 0.84), "p": [["table", -3.6, -2.2, 0], ["table", 0.0, -2.2, 0], ["table", 3.6, -2.2, 0], ["drawers", 1.8, -2.8, 0], ["wardrobe", -1.8, -2.75, 0]], "carpet": [0, 0.7, 3.6], "floor_event": true},
			{"n": "Lounge Car", "c": 3, "r": 0, "w": 11.2, "wall": "w_train", "floor": "f_parquet", "tint": Color(1, 0.93, 0.85), "p": [["bar", -3.4, -1.9, 0], ["gramophone", 0.0, -2.7, 0], ["armchair", 2.2, -2.2, 0], ["armchair", 4.2, -2.2, 0], ["vase", -1.6, -2.4, 0]], "carpet": [0, 0.8, 4.2], "gala": true},
			{"n": "Sleeping Car", "c": 4, "r": 0, "w": 9.8, "wall": "w_night", "floor": "f_parquet", "tint": Color(1, 0.92, 0.88), "p": [["bed", -3.0, -1.9, 0], ["bed", 3.2, -1.9, 0], ["wardrobe", 0.1, -2.75, 0], ["trunk", 0.1, 1.6, 180]]},
			{"n": "Baggage Car", "c": 5, "r": 0, "w": 9.4, "wall": "w_train", "floor": "f_deck", "tint": Color(0.94, 0.88, 0.8), "p": [["trunk", -3.0, -2.6, 0], ["crates", 0.0, -2.4, 0], ["hamper", 2.0, -2.7, 0], ["mummy", 3.7, -2.85, 0], ["trunk", 2.6, 1.6, 200]]},
			{"n": "Caboose", "c": 6, "r": 0, "w": 9.0, "wall": "w_burg", "floor": "f_deck", "tint": Color(1, 0.93, 0.86), "p": [["armchair", -2.6, -2.0, 0], ["desk", 0.4, -2.3, 0], ["drawers", 2.8, -2.8, 0], ["globe", 3.2, 0.9, 0]]}],
		"doors": [[0, 1], [1, 2], [2, 3], [3, 4], [4, 5], [5, 6]]}]

# size on the floor (w, d), height, can be searched?, word for it
const PROPS := {
	"armchair": [1.1, 0.95, 1.15, true, "armchair"], "armour": [0.95, 0.65, 1.74, true, "suit of armour"], "bar": [2.4, 1.4, 1.9, true, "bar"], "bathtub": [1.9, 1.0, 1.0, true, "bathtub"], "bed": [2.1, 1.7, 2.2, true, "bed"],
	"bookcase": [1.58, 0.6, 2.25, true, "bookcase"], "buffet": [2.6, 1.15, 1.05, true, "buffet"], "bust": [0.7, 0.65, 2.05, true, "vain bust"], "cake": [1.25, 0.75, 1.4, true, "cake trolley"], "clock": [0.85, 0.55, 2.3, true, "clock"],
	"console": [1.45, 0.9, 1.39, true, "controls"], "crates": [1.6, 1.0, 1.17, true, "crates"], "desk": [1.8, 0.95, 1.36, true, "desk"], "drawers": [1.0, 0.62, 1.15, true, "chest of drawers"], "globe": [0.95, 0.95, 1.26, true, "globe"],
	"gramophone": [0.8, 0.75, 1.75, true, "gramophone"], "hamper": [1.0, 0.8, 1.35, false, "laundry hamper"], "mummy": [1.05, 0.45, 2.15, true, "mummy case"], "palm": [0.8, 0.8, 1.75, true, "potted palm"], "piano": [1.3, 2.1, 1.09, true, "piano"],
	"stove": [1.26, 1.07, 1.75, true, "stove"], "table": [1.15, 0.9, 1.15, true, "table"], "trunk": [1.2, 0.85, 0.64, true, "steamer trunk"], "vase": [1.0, 1.0, 1.47, true, "vase"], "vitrine": [1.28, 0.92, 1.9, true, "glass case"], "wardrobe": [1.45, 0.78, 2.2, true, "wardrobe"]}

static func money(v: int) -> String: return "£%d" % v
