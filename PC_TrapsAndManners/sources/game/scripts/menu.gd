class_name Menu extends CanvasLayer
# title, setup of the evening, trap bag, season, rules, settings, pause, newspaper
var root: Control
var page := ""
var back := Callable()
var _row := 0
var _sx := 0
var _sr := 0.0
var _kp := 0                  # whose bag is open
func _ready() -> void: layer = 8; process_mode = Node.PROCESS_MODE_ALWAYS
func close() -> void:
	if root: root.queue_free(); root = null
	page = ""; back = Callable()
func _new(n: String, dim: float) -> void:
	close(); page = n; root = Control.new(); root.set_anchors_preset(Control.PRESET_FULL_RECT); add_child(root)
	if dim > 0: var r := ColorRect.new(); r.color = Color(Hud.DARK, dim); r.set_anchors_preset(Control.PRESET_FULL_RECT); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(r)
func label(t: String, sz: int, col: Color, f: Font = Hud.F2) -> Label:
	var l := Label.new(); l.text = G.L(t) if De.T.has(t) else t; l.add_theme_font_override("font", f); l.add_theme_font_size_override("font_size", sz); l.add_theme_color_override("font_color", col); l.add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.6)); l.add_theme_constant_override("shadow_offset_x", 1); l.add_theme_constant_override("shadow_offset_y", 2); l.mouse_filter = Control.MOUSE_FILTER_IGNORE; return l
func put(c: Control, x: float, y: float) -> Control: c.position = Vector2(x, y); root.add_child(c); return c
func para(t: String, sz: int, col: Color, x: float, y: float, w: float, f: Font = Hud.F2) -> Label: var l := label(t, sz, col, f); l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; l.size.x = w; l.custom_minimum_size.x = w; put(l, x, y); return l
func button(t: String, cb: Callable, sz := 27, big := false) -> Button:
	var b := Button.new(); b.text = G.L(t) if De.T.has(t) else t; b.alignment = HORIZONTAL_ALIGNMENT_LEFT if not big else HORIZONTAL_ALIGNMENT_CENTER; b.add_theme_font_override("font", Hud.F1); b.add_theme_font_size_override("font_size", sz)
	for q in [["font_color", Hud.CREAM], ["font_hover_color", Color.WHITE], ["font_focus_color", Color.WHITE], ["font_pressed_color", Hud.GOLD], ["font_hover_pressed_color", Hud.GOLD]]: b.add_theme_color_override(q[0], q[1])
	var e := StyleBoxFlat.new(); e.bg_color = Color(0, 0, 0, 0); e.content_margin_left = 16; e.content_margin_right = 16; e.content_margin_top = 7; e.content_margin_bottom = 3
	if big: e.bg_color = Color(0.55, 0.10, 0.16, 0.95); e.border_color = Hud.GOLD; e.set_border_width_all(1)
	var h := e.duplicate() as StyleBoxFlat; h.bg_color = Color(0.93, 0.73, 0.36, 0.20) if not big else Color(0.72, 0.15, 0.20, 1.0); h.border_width_left = 4; h.border_color = Hud.GOLD
	b.add_theme_stylebox_override("normal", e); b.add_theme_stylebox_override("hover", h); b.add_theme_stylebox_override("focus", h); b.add_theme_stylebox_override("pressed", h)
	b.pressed.connect(func() -> void: G.sfx("tick", -4); cb.call()); b.mouse_entered.connect(func() -> void: b.grab_focus()); return b
func column(x: float, y: float, w: float, gap := 4) -> VBoxContainer: var v := VBoxContainer.new(); v.custom_minimum_size.x = w; v.add_theme_constant_override("separation", gap); put(v, x, y); return v
func shade(x0: float, x1: float, a: float) -> void:
	var g := TextureRect.new(); var gr := Gradient.new(); gr.set_color(0, Color(Hud.DARK, a)); gr.set_color(1, Color(Hud.DARK, 0)); gr.add_point(0.55, Color(Hud.DARK, a * 0.86)); var gt := GradientTexture2D.new(); gt.gradient = gr; g.texture = gt; g.anchor_left = x0; g.anchor_right = x1; g.anchor_bottom = 1; g.stretch_mode = TextureRect.STRETCH_SCALE; g.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(g)
func rule(x: float, y: float, w: float) -> void:
	for k in [0, 4]:
		var r := ColorRect.new(); r.color = Hud.GOLD; r.size = Vector2(w, 1.5); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; put(r, x, y + k)

func title_page() -> void:
	_new("title", 0.0); shade(0.0, 0.66, 0.96); put(label("Traps", 92, Hud.GOLD, Hud.F0), 56, 18); put(label("& Manners", 74, Hud.CREAM, Hud.F0), 58, 112); rule(60, 206, 400); put(label("Two master thieves. One elegant party.", 22, Hud.CREAM), 60, 220)
	var v := column(44, 268, 400, 2); var f := button("A single evening", func() -> void: _row = 0; setup()); v.add_child(f); v.add_child(button("The season", func() -> void: season_page())); v.add_child(button("Rehearsal", func() -> void: G.players = 1; G.main.begin(true))); v.add_child(button("House rules", func() -> void: rules(0))); v.add_child(button("Settings", func() -> void: _row = 0; settings(title_page))); v.add_child(button("Controls", func() -> void: controls(title_page))); v.add_child(button("Quit", func() -> void: get_tree().quit()))
	(v.get_child(2) if not G.taught else f).grab_focus()
	put(label("An homage to the 8-bit classic Spy vs. Spy (1984)", 17, Color(Hud.CREAM, 0.9)), 62, 658)
	put(label("v" + ProjectSettings.get_setting("application/config/version") + "   ·   CC-BY-SA 3.0  wagiminator.github.io", 16, Color(Hud.CREAM, 0.8)), 62, 684)

# rows with a value: [name, value, change, slider?]
func rows(list: Array, x: float, y: float, w: float, h: float, sz: int, again: Callable) -> VBoxContainer:
	var v := column(x, y, w, 3)
	for i in list.size():
		var r: Array = list[i]; var n := i; var ch := func(d: int) -> void: _row = n; r[2].call(d); G.save_cfg(); again.call()
		var b := button(r[0], func() -> void: ch.call(1), sz); b.custom_minimum_size = Vector2(w, h); var l := label(("‹  " + G.L(r[1]) + "  ›") if not (r.size() > 3 and r[3] == "restart") else r[1], sz, Hud.AMBER, Hud.F1); l.set_anchors_preset(Control.PRESET_FULL_RECT); l.offset_right = -14; l.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; b.add_child(l); b.set_meta("lr", ch if not (r.size() > 3 and r[3] == "restart") else func(_d: int) -> void: pass)
		if r.size() > 3 and r[3] == "slide": b.set_meta("slide", true)
		b.gui_input.connect(func(e: InputEvent) -> void:
			if e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_RIGHT: ch.call(-1))
		v.add_child(b)
		if i == _row: b.grab_focus.call_deferred()
	return v

const WHO := ["Lord Barnaby Sett", "Madame Odette Vair"]
func _whoname(i: int) -> String: return Data.THIEVES[i].name
func setup() -> void:
	_new("setup", 0.0); back = title_page; G.season["on"] = false; shade(0.0, 0.80, 0.97); put(label("A single evening", 46, Hud.GOLD, Hud.F0), 56, 16); rule(60, 78, 640); var pl: Dictionary = Data.PLACES[G.place]
	var list := [
		["Players", "Alone against the rival" if G.players == 1 else "Two at one screen", func(_x: int) -> void: G.players = 3 - G.players],
		["You are" if G.players == 1 else "Player one is", _whoname(G.hero), func(_x: int) -> void: G.hero = 1 - G.hero],
		["Place", pl.name, func(x: int) -> void: G.place = wrapi(G.place + x, 0, Data.PLACES.size())],
		["Length", G.L("%d minutes") % Data.MINUTES[G.minutes], func(x: int) -> void: G.minutes = wrapi(G.minutes + x, 0, 3)]]
	if G.players == 1: list.append(["Rival", Data.LEVELS[G.level], func(x: int) -> void: G.level = wrapi(G.level + x, 0, 3)])
	elif G.joypads().size() == 1: list.append(["The gamepad belongs to", ["Player two", "Player one", "Player two"][G.pads], func(_x: int) -> void: G.pads = 1 if G.pads != 1 else 2])
	rows(list, 44, 94, 680, 42, 22, setup); var y := 94 + list.size() * 45 + 8; para(G.L(pl.text) + " " + G.L(pl.special), 18, Color(Hud.CREAM, 0.85), 62, y, 650)
	var v := column(44, y + 62, 680, 5)
	for i in G.players: v.add_child(_bag_button(i))
	var go := button("To the party!", func() -> void: G.main.begin(), 30, true); go.custom_minimum_size = Vector2(680, 54); v.add_child(go); v.add_child(button("Back", title_page, 21))
	if G.players == 1 and page == "setup": var r := label(Data.LEVEL_TEXT[G.level], 17, Color(Hud.CREAM, 0.7)); r.size = Vector2(500, 24); r.anchor_left = 1; r.anchor_right = 1; r.offset_left = -520; r.offset_top = 684; r.offset_right = -20; r.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; root.add_child(r)
func _bag_button(i: int) -> Button:
	var b := button("Bag of tricks" if G.players == 1 else G.L("Bag of player %s") % G.L(["one", "two"][i]), func() -> void: _kp = i; _row = 0; kit(), 22); b.custom_minimum_size = Vector2(680, 58); var h := HBoxContainer.new(); h.set_anchors_preset(Control.PRESET_FULL_RECT); h.offset_right = -14; h.alignment = BoxContainer.ALIGNMENT_END; h.mouse_filter = Control.MOUSE_FILTER_IGNORE; b.add_child(h)
	for k in G.kits[i]: h.add_child(_icon("t_" + k, 52))
	return b
func _icon(n: String, s: float) -> TextureRect: var t := TextureRect.new(); t.texture = load("res://assets/ui/%s.png" % n); t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; t.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED; t.custom_minimum_size = Vector2(s, s); t.mouse_filter = Control.MOUSE_FILTER_IGNORE; return t
func kit() -> void:
	_new("kit", 0.0); back = _from_kit; shade(0.0, 0.86, 0.97); var K: Array = G.kits[_kp]; put(label("Bag of tricks", 46, Hud.GOLD, Hud.F0), 56, 16); rule(60, 78, 720); put(label("Four kinds of trap come along. Used ones refill after a while.", 19, Color(Hud.CREAM, 0.85)), 62, 90); var list := []
	for i in 4:
		var n := i; list.append(["", Data.TRAPS[K[i]].name, func(x: int) -> void:
			var j: int = Data.TRAP_ORDER.find(K[n])
			for q in 12:
				j = wrapi(j + x, 0, Data.TRAP_ORDER.size())
				if not Data.TRAP_ORDER[j] in K:
					break
			K[n] = Data.TRAP_ORDER[j]])
	var v := rows(list, 44, 126, 760, 104, 25, kit)
	for i in 4:
		var b: Button = v.get_child(i); var t: Dictionary = Data.TRAPS[K[i]]; var ic := _icon("t_" + K[i], 92); ic.position = Vector2(14, 6); b.add_child(ic); var a := label({"F": "In furniture", "D": "At a door", "L": "On the floor"}[t.where], 17, Hud.GOLD, Hud.F1); a.position = Vector2(124, 16); b.add_child(a); var d := label(t.text, 18, Color(Hud.CREAM, 0.9)); d.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; d.position = Vector2(124, 44); d.size = Vector2(400, 50); b.add_child(d)
	v.add_child(button("Done", _from_kit, 23))
func _from_kit() -> void:
	G.save_cfg(); _row = 0
	if G.season.get("on", false):
		season_page()
	else: setup()

func season_page() -> void:
	_new("season", 0.0); back = title_page; shade(0.0, 0.86, 0.97); put(label("The season", 46, Hud.GOLD, Hud.F0), 56, 16); rule(60, 78, 720); var s: Dictionary = G.season
	if not s.has("i") or s.i >= 4 and s.get("seen", false): s = {"i": 0, "score": [0, 0], "won": [], "lvl": G.level}; G.season = s
	s["on"] = true; put(label("Four evenings, one tally. The rival grows sharper every time.", 19, Color(Hud.CREAM, 0.85)), 62, 90); G.players = 1
	for i in 4:
		var y := 128.0 + i * 66; var on: bool = i == s.i; var r := ColorRect.new(); r.color = Color(Hud.GOLD, 0.16 if on else 0.05); r.size = Vector2(740, 58); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; put(r, 56, y); put(label(str(i + 1), 34, Hud.GOLD if i <= s.i else Color(Hud.CREAM, 0.4), Hud.F0), 74, y + 8); put(label(Data.PLACES[i].name, 23, Hud.CREAM if i <= s.i else Color(Hud.CREAM, 0.5), Hud.F1), 116, y + 7); put(label(Data.PLACES[i].text, 15, Color(Hud.CREAM, 0.65)), 117, y + 35)
		if i < s.won.size(): var w := label("won" if s.won[i] == 0 else "lost", 21, Color(0.6, 0.95, 0.6) if s.won[i] == 0 else Hud.RED, Hud.F1); w.size.x = 100; w.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; put(w, 680, y + 17)
	put(label("%s   %s" % [Data.THIEVES[G.hero].short, Data.money(s.score[0])], 26, Data.THIEVES[G.hero].col, Hud.F1), 62, 400); put(label("%s   %s" % [Data.THIEVES[1 - G.hero].short, Data.money(s.score[1])], 26, Data.THIEVES[1 - G.hero].col, Hud.F1), 400, 400); var v := column(44, 444, 760, 5)
	if s.i < 4:
		var L: int = clampi(s.lvl + [-1, 0, 0, 1][s.i], 0, 2); var go := button(G.L("Evening %d:  %s   (%s)") % [s.i + 1, G.L(Data.PLACES[s.i].name), G.L(Data.LEVELS[L])], func() -> void: G.place = s.i; G.level = L; G.minutes = 1; G.main.begin(), 24, true); go.custom_minimum_size = Vector2(760, 52); v.add_child(go); v.add_child(_bag_button(0))
		if s.i == 0: v.add_child(button(G.L("You are:  %s") % _whoname(G.hero), func() -> void: G.hero = 1 - G.hero; season_page(), 21)); v.add_child(button(G.L("Rival:  %s") % G.L(Data.LEVELS[s.lvl]), func() -> void: s.lvl = (s.lvl + 1) % 3; G.level = s.lvl; season_page(), 21))
		else: v.add_child(button("Start the season again", func() -> void: G.season = {}; season_page(), 21))
		go.grab_focus()
	else:
		s["seen"] = true; var won: bool = s.score[0] >= s.score[1]; para(G.L("%s is the undisputed thief of the season.") % _whoname(G.hero if won else 1 - G.hero), 30, Hud.GOLD, 60, 446, 740, Hud.F0); v.position.y = 540; var n := button("A new season", func() -> void: G.season = {}; season_page(), 24, true); v.add_child(n); n.grab_focus()
	v.add_child(button("Back", title_page, 21)); G.save_cfg()

const RULES := [
	["The evening", [["l_pearls", "Search the furniture. You can carry three pieces of loot."], ["l_coins", "Hide the loot in a laundry hamper. Only hidden loot counts at midnight. The hampers are marked on the plan."], ["l_tiara", "At eleven the treasure of the house is unveiled. It is worth £1000, heavy, and hard to overlook."], ["t_letter", "The programme of the evening changes: power cut, dance, speech, mouse, hide and seek."]]],
	["Good manners", [["t_moustache", "Guests watch. Searching or setting traps inside a yellow cone makes them suspicious. A full bar gets you thrown out, without your loot."], ["t_champagne", "Bow to a guest to calm things down. The guest turns towards you, away from somebody else."], ["t_glove", "Alone with your rival you may slap. Three slaps and the best loot falls out."], ["t_whoopee", "With witnesses there are only poisonous compliments. Answer quickly with the same button and it hits the other one."]]],
	["The art of the trap", [["t_marbles", "Every hit on your rival is worth £40, and the best loot falls out. One trap that pushes into the next counts double, then triple."], ["t_pudding", "Guests walk into traps as well. Whoever stands closest gets the blame, no matter whose trap it was."], ["t_spring", "Sneak to see traps nearby. Then you can pocket them and use them yourself."], ["t_glue", "The butler tidies the floor. He is slow, but he is thorough."]]]]
func rules(n: int) -> void:
	_new("rules", 0.0); back = title_page; shade(0.0, 0.92, 0.98); put(label(RULES[n][0], 46, Hud.GOLD, Hud.F0), 56, 16); rule(60, 78, 760); put(label("%d / 3" % (n + 1), 20, Color(Hud.CREAM, 0.7)), 760, 46)
	for i in 4: put(_icon(RULES[n][1][i][0], 92), 60, 100 + i * 122); para(RULES[n][1][i][1], 23, Hud.CREAM, 178, 112 + i * 122, 640)
	var h := HBoxContainer.new(); h.add_theme_constant_override("separation", 20); put(h, 44, 612); var b := button("Next page" if n < 2 else "First page", func() -> void: rules((n + 1) % 3), 24, true); h.add_child(b); h.add_child(button("Back", title_page, 24)); b.grab_focus()

func pause_page() -> void:
	_new("pause", 0.70); put(label("A short breather", 56, Hud.GOLD, Hud.F0), 60, 84); rule(64, 160, 460); var v := column(48, 184, 480); var f := button("Resume", func() -> void: G.main.unpause()); v.add_child(f); back = func() -> void: G.main.unpause()
	v.add_child(button("Start this evening again", func() -> void: G.main.begin(G.main.lesson != null))); v.add_child(button("Settings", func() -> void: _row = 0; settings(pause_page))); v.add_child(button("Controls", func() -> void: controls(pause_page))); v.add_child(button("Leave the party", func() -> void: G.main.to_menu("season" if G.season.get("on", false) else ""))); f.grab_focus()
const Q := ["Low", "Medium", "High", "Ultra"]
func settings(ret: Callable) -> void:
	_new("settings", 0.80 if ret != title_page else 0.86); back = ret; put(label("Settings", 46, Hud.GOLD, Hud.F0), 60, 18); rule(64, 80, 780); var pc := func(x: float) -> String: return "%d %%" % roundi(x * 100)
	var yn := func(x: bool) -> String: return "On" if x else "Off"
	var list := [
		["Language / Sprache", "Deutsch" if G.lang == "de" else "English", func(_d: int) -> void: G.lang = "en" if G.lang == "de" else "de"],
		["Music", pc.call(G.vol_music), func(d: int) -> void: G.vol_music = clampf(G.vol_music + d * 0.1, 0, 1); G.volumes(), "slide"],
		["Sound effects", pc.call(G.vol_sfx), func(d: int) -> void: G.vol_sfx = clampf(G.vol_sfx + d * 0.1, 0, 1); G.volumes(), "slide"],
		["The butler's voice", pc.call(G.vol_voice), func(d: int) -> void: G.vol_voice = clampf(G.vol_voice + d * 0.1, 0, 1); G.volumes(), "slide"],
		["Graphics quality", Q[G.quality], func(d: int) -> void: G.quality = wrapi(G.quality + d, 0, 4); G.res_scale = 0.0; G.main.apply_gfx()],
		["3D resolution", "Automatic" if G.res_scale == 0.0 else pc.call(G.res_scale), func(d: int) -> void: var l := [0.0, 0.5, 0.6, 0.67, 0.77, 0.88, 1.0]; G.res_scale = l[wrapi(l.find(G.res_scale) + d, 0, l.size())]; G.main.apply_gfx()],
		["Graphics interface (restarts the game)", "OpenGL" if G.is_gl() else "Vulkan", func(_d: int) -> void: G.switch_renderer(), "restart"],
		["Fullscreen", yn.call(G.fullscreen), func(_d: int) -> void: G.fullscreen = not G.fullscreen; G.window()],
		["Vertical sync", yn.call(G.vsync), func(_d: int) -> void: G.vsync = not G.vsync; G.window()],
		["Show frame rate", yn.call(G.show_fps), func(_d: int) -> void: G.show_fps = not G.show_fps]]
	var v := rows(list, 48, 98, 800, 44, 23, func() -> void: settings(ret)); v.add_child(button("Back", func() -> void: _row = 0; ret.call(), 23))
func controls(ret: Callable) -> void:
	_new("controls", 0.86); back = ret; put(label("Controls", 46, Hud.GOLD, Hud.F0), 60, 18); rule(64, 80, 1130); var g := GridContainer.new(); g.columns = 4; g.add_theme_constant_override("h_separation", 34); g.add_theme_constant_override("v_separation", 9); put(g, 64, 98)
	for h in ["Action", "Keyboard left", "Keyboard right", "Gamepad"]: g.add_child(label(h, 20, Hud.GOLD, Hud.F1))
	for r in [["Walk; walk into doors to pass", "W A S D", "Arrow keys", "Left stick, D-pad"], ["Use: search, hide loot, take, disarm (hold)", "E", "Enter", "A"], ["Set the chosen trap", "F", ".", "X"], ["Choose a trap", "Q / R", "M / ,", "LB / RB"], ["Manners: bow, compliment or slap", "Space", "-", "B"], ["Sneak: silent, shows traps (hold)", "Left Shift, Ctrl", "Right Shift", "LT / RT"], ["Use your item", "C", "L", "Y"], ["Pause", "Esc, P", "Esc, P", "Start"]]:
		for i in 4: g.add_child(label(r[i], 20, Hud.CREAM if i > 0 else Color(Hud.CREAM, 0.85), Hud.F2 if i == 0 else Hud.F1))
	para("Alone: both halves of the keyboard work, and so does the mouse. Left button: use. Right button: set a trap. Wheel: choose a trap.\nTwo players: with two gamepads each has one. With one gamepad the other player gets the keyboard. Without any, you share it.", 19, Color(Hud.CREAM, 0.8), 64, 474, 1100)
	var v := column(48, 600, 300); var b := button("Back", ret, 24); v.add_child(b); b.grab_focus()
func _next() -> void:
	if G.season.get("on", false): G.main.to_menu("season")
	else: G.main.begin()
func paper_page(p: Party, shots: Array) -> void:
	_new("paper", 0.93); var n := Paper.new(); n.party = p; n.shots = shots; n.set_anchors_preset(Control.PRESET_FULL_RECT); root.add_child(n); n.compose(); var v := column(0, 0, 250, 4); v.anchor_left = 1; v.anchor_right = 1; v.offset_left = -282; v.offset_top = 470; var season: bool = G.season.get("on", false)
	var f := button("Continue" if season else "Once more", _next, 25, true); v.add_child(f)
	if not season: v.add_child(button("Another evening", func() -> void: G.main.to_menu("setup"), 22))
	v.add_child(button("Main menu", func() -> void: G.main.to_menu(""), 22)); f.grab_focus()

# ---------- moving through the rows with keys and stick
func _input(e: InputEvent) -> void:
	if root == null: return
	var foc := get_viewport().gui_get_focus_owner()
	if foc == null and (e is InputEventJoypadButton or e is InputEventKey) and e.is_pressed():
		for b in root.find_children("*", "Button", true, false): b.grab_focus(); break
	if foc and foc.has_meta("lr"):
		if e is InputEventJoypadMotion and (e.axis == JOY_AXIS_LEFT_X or e.axis == JOY_AXIS_RIGHT_X): get_viewport().set_input_as_handled(); return      # _process counts the stick as one step
		if e.is_action_pressed("ui_left"): get_viewport().set_input_as_handled(); foc.get_meta("lr").call(-1); return
		if e.is_action_pressed("ui_right"): get_viewport().set_input_as_handled(); foc.get_meta("lr").call(1); return
	if page == "paper" and e is InputEventMouseMotion: pass
	if back.is_valid() and e.is_action_pressed("ui_cancel"): get_viewport().set_input_as_handled(); G.sfx("tick", -8, 0.8); _row = 0; back.call(); return
	if page == "pause" and e.is_action_pressed("pause"): get_viewport().set_input_as_handled(); G.main.unpause()
func _process(dt: float) -> void:
	if root == null or not page in ["settings", "setup", "kit"]: return
	var v := Vector2.ZERO
	for d in Input.get_connected_joypads():
		var q := Vector2(Input.get_joy_axis(d, JOY_AXIS_LEFT_X), Input.get_joy_axis(d, JOY_AXIS_LEFT_Y))
		if q.length() > v.length(): v = q
	if G.args.has("menustick"): v = G.args.menustick
	var foc := get_viewport().gui_get_focus_owner()
	if _sx != 0 and v.x * _sx < 0.35: _sx = 0
	if _sx == 0:
		if absf(v.x) > 0.6 and absf(v.x) > absf(v.y) * 1.4:
			_sx = int(signf(v.x)); _sr = 0.5
			if foc and foc.has_meta("lr"): foc.get_meta("lr").call(_sx)
	elif foc and foc.has_meta("slide"):
		_sr -= dt
		if _sr <= 0: _sr = 0.14; foc.get_meta("lr").call(_sx)

