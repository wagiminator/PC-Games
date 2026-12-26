class_name Menu extends CanvasLayer
# title, choice of the fight, pause, settings, controls, result
const FT := preload("res://assets/ui/saira-stencil-one-latin-400-normal.woff2")
var root: Control
var page := ""
var back := Callable()
var _row := 0
var _sx := 0
var _sr := 0.0
func _ready() -> void: layer = 8; process_mode = Node.PROCESS_MODE_ALWAYS
func T(d: String, e: String) -> String: return G.T(d, e)
func close() -> void:
	if root: root.queue_free(); root = null
	page = ""; back = Callable()
func _new(n: String, dim: float) -> void:
	close(); page = n; root = Control.new(); root.set_anchors_preset(Control.PRESET_FULL_RECT); add_child(root)
	if dim > 0: var r := ColorRect.new(); r.color = Color(0.03, 0.05, 0.07, dim); r.set_anchors_preset(Control.PRESET_FULL_RECT); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(r)
func label(t: String, sz: int, col: Color, f: Font = Hud.F2) -> Label:
	var l := Label.new(); l.text = t; l.add_theme_font_override("font", f); l.add_theme_font_size_override("font_size", sz); l.add_theme_color_override("font_color", col); l.add_theme_color_override("font_shadow_color", Color(0, 0, 0, 0.55)); l.add_theme_constant_override("shadow_offset_x", 1); l.add_theme_constant_override("shadow_offset_y", 2); l.mouse_filter = Control.MOUSE_FILTER_IGNORE; return l
func put(c: Control, x: float, y: float) -> Control: c.position = Vector2(x, y); root.add_child(c); return c
func button(t: String, cb: Callable, sz := 27, big := false) -> Button:
	var b := Button.new(); b.text = t; b.alignment = HORIZONTAL_ALIGNMENT_LEFT if not big else HORIZONTAL_ALIGNMENT_CENTER; b.add_theme_font_override("font", Hud.F1); b.add_theme_font_size_override("font_size", sz)
	for q in [["font_color", Hud.CREAM], ["font_hover_color", Hud.CREAM], ["font_focus_color", Color.WHITE], ["font_pressed_color", Hud.AMBER], ["font_hover_pressed_color", Hud.AMBER]]: b.add_theme_color_override(q[0], q[1])
	var e := StyleBoxFlat.new(); e.bg_color = Color(0, 0, 0, 0.0 if not big else 0.0); e.content_margin_left = 16; e.content_margin_right = 16; e.content_margin_top = 4; e.content_margin_bottom = 4
	if big: e.bg_color = Color(0.72, 0.24, 0.14, 0.92)
	var h := e.duplicate() as StyleBoxFlat; h.bg_color = Color(0.95, 0.72, 0.32, 0.20) if not big else Color(0.88, 0.33, 0.18, 1.0); h.border_width_left = 4; h.border_color = Hud.AMBER
	b.add_theme_stylebox_override("normal", e); b.add_theme_stylebox_override("hover", e); b.add_theme_stylebox_override("focus", h); b.add_theme_stylebox_override("pressed", h)
	# One marked entry only, the one with the focus. A moving mouse takes it along; a resting one leaves it to keys and stick.
	b.focus_entered.connect(func() -> void: b.add_theme_color_override("font_hover_color", Color.WHITE)); b.focus_exited.connect(func() -> void: b.add_theme_color_override("font_hover_color", Hud.CREAM))
	b.gui_input.connect(func(e2: InputEvent) -> void: if e2 is InputEventMouseMotion and e2.relative != Vector2.ZERO and not b.has_focus(): b.grab_focus())
	b.pressed.connect(func() -> void: G.sfx("tick", -4); cb.call()); return b
func column(x: float, y: float, w: float, gap := 4) -> VBoxContainer: var v := VBoxContainer.new(); v.custom_minimum_size.x = w; v.add_theme_constant_override("separation", gap); put(v, x, y); return v
func shade(x0: float, x1: float, a: float) -> void:      # dark band for text on a picture
	var g := TextureRect.new(); var gr := Gradient.new(); gr.set_color(0, Color(0.02, 0.05, 0.08, a)); gr.set_color(1, Color(0.02, 0.05, 0.08, 0)); var gt := GradientTexture2D.new(); gt.gradient = gr; g.texture = gt; g.anchor_left = x0; g.anchor_right = x1; g.anchor_bottom = 1; g.stretch_mode = TextureRect.STRETCH_SCALE; g.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(g)
func picture() -> void:
	var t := TextureRect.new(); t.texture = load("res://assets/ui/title.jpg"); t.set_anchors_preset(Control.PRESET_FULL_RECT); t.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED; t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; t.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(t)

func title_page() -> void:
	_new("title", 0.0); picture(); shade(0.0, 0.62, 0.72); put(label("BREAK TURN", 88, Hud.CREAM, FT), 56, 40); put(label(T("Luftkämpfe des Zweiten Weltkriegs", "Air combat of the Second World War"), 25, Hud.AMBER), 62, 146)
	var v := column(46, 214, 380); var f := button(T("Gefecht", "Dogfight"), func() -> void: _row = 0; setup()); v.add_child(f); v.add_child(button(T("Einstellungen", "Settings"), func() -> void: _row = 0; settings(title_page))); v.add_child(button(T("Steuerung", "Controls"), func() -> void: controls(title_page))); v.add_child(button(T("Beenden", "Quit"), func() -> void: get_tree().quit())); f.grab_focus()
	var w := put(label("v" + ProjectSettings.get_setting("application/config/version") + "   ·   CC-BY-SA 3.0  wagiminator.github.io", 16, Color(Hud.CREAM, 0.75)), 62, 684)
	w.set_meta("free", true)

# rows with a value: [name, value, change, slider?]
func rows(list: Array, x: float, y: float, w: float, h: float, sz: int, again: Callable) -> VBoxContainer:
	var v := column(x, y, w, 3)
	for i in list.size():
		var r: Array = list[i]; var n := i; var ch := func(d: int) -> void: _row = n; r[2].call(d); G.save_cfg(); again.call()
		var b := button(r[0], func() -> void: ch.call(1), sz); b.custom_minimum_size = Vector2(w, h); var l := label(("‹  " + r[1] + "  ›") if not (r.size() > 3 and r[3] == "restart") else r[1], sz, Hud.AMBER, Hud.F1); l.set_anchors_preset(Control.PRESET_FULL_RECT); l.offset_right = -14; l.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; b.add_child(l); b.set_meta("lr", ch if not (r.size() > 3 and r[3] == "restart") else func(_d: int) -> void: pass)
		if r.size() > 3 and r[3] == "slide": b.set_meta("slide", true)
		b.gui_input.connect(func(e: InputEvent) -> void:
			if e is InputEventMouseButton and e.pressed and e.button_index == MOUSE_BUTTON_RIGHT: ch.call(-1))
		v.add_child(b)
		if i == _row: b.grab_focus.call_deferred()
	return v

func levels() -> Array: return [T("Leicht", "Easy"), T("Normal", "Normal"), T("Schwer", "Hard"), T("Ass", "Ace")]
func setup() -> void:
	_new("setup", 0.0); back = title_page; G.main.show_craft(); shade(0.0, 0.60, 0.80); put(label(T("Gefecht", "Dogfight"), 48, Hud.CREAM, FT), 44, 20)
	var L: Array = Data.P[G.nation]; var d: Dictionary = L[G.craft[G.nation]]; var foes: Array = Data.P[G.against]
	var list := [
		[T("Deine Nation", "Your nation"), Data.nation(G.nation), func(x: int) -> void: G.nation = Data.nstep(G.nation, x); G.against = Data.nstep(G.against, 1, G.nation) if G.against == G.nation else G.against; G.foe = -1 if G.against == G.nation else G.foe],
		[T("Dein Flugzeug", "Your aircraft"), d.short, func(x: int) -> void: G.craft[G.nation] = wrapi(G.craft[G.nation] + x, 0, L.size())],
		[T("Schwierigkeit", "Difficulty"), levels()[G.level], func(x: int) -> void: G.level = wrapi(G.level + x, 0, 4)],
		[T("Gegner", "Enemies"), str(G.enemies), func(x: int) -> void: G.enemies = clampi(G.enemies + x, 1, 12), "slide"],
		[T("Eigene Begleiter", "Your wingmen"), str(G.wings), func(x: int) -> void: G.wings = clampi(G.wings + x, 0, 11), "slide"],
		[T("Gegnerische Nation", "Enemy nation"), Data.nation(G.against), func(x: int) -> void: G.against = Data.nstep(G.against, x, G.nation); G.foe = -1],
		[T("Gegnerische Muster", "Enemy aircraft"), T("Gemischt", "Mixed") if G.foe < 0 else foes[G.foe].short, func(x: int) -> void: G.foe = wrapi(G.foe + 1 + x, 0, foes.size() + 1) - 1],
		[T("Landschaft", "Landscape"), World.PLACES[G.place][1 if G.de else 2], func(x: int) -> void: G.place = wrapi(G.place + x, 0, 3)],
		[T("Tageszeit", "Time of day"), World.HOURS[G.hour][0 if G.de else 1], func(x: int) -> void: G.hour = wrapi(G.hour + x, 0, 4)]]
	var fl := Flags.new(); fl.size = Vector2(560, 74); put(fl, 44, 88); rows(list, 44, 174, 560, 37, 21, setup)
	var v := column(44, 560, 560, 6); var go := button(T("Ins Gefecht!", "Into the fight!"), func() -> void: G.main.start(), 30, true); go.custom_minimum_size = Vector2(560, 58); v.add_child(go); v.add_child(button(T("Zurück", "Back"), title_page, 21))
	# ---- the chosen aircraft
	var r := Control.new(); r.anchor_left = 1; r.anchor_right = 1; r.offset_left = -600; r.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(r); var nm := label(d.name, 33, Hud.CREAM, Hud.F1); nm.position = Vector2(0, 28); nm.size = Vector2(556, 40); nm.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; r.add_child(nm)
	var t := label(d.de if G.de else d.en, 20, Color(Hud.CREAM, 0.92)); t.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; t.position = Vector2(56, 74); t.size = Vector2(500, 84); t.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT; r.add_child(t)
	var B := Bars.new(); B.list = Data.bars(d); var arms := PackedStringArray()
	if d.rk > 0: arms.append(T("%d Raketen", "%d rockets") % d.rk)
	if Data.meta(d.id).has("rear"): arms.append(T("Heckschütze", "rear gunner"))
	B.extra = T("Bewaffnung: ", "Weapons: ") + ", ".join(arms) if arms.size() > 0 else ""; B.position = Vector2(150, 548); B.size = Vector2(410, 160); r.add_child(B)

func pause_page() -> void:
	_new("pause", 0.62); put(label(T("Pause", "Paused"), 56, Hud.CREAM, FT), 62, 92); var v := column(48, 190, 440); var f := button(T("Weiter", "Resume"), func() -> void: G.main.unpause()); v.add_child(f); back = func() -> void: G.main.unpause()
	v.add_child(button(T("Neu beginnen", "Restart"), func() -> void: G.main.start())); v.add_child(button(T("Einstellungen", "Settings"), func() -> void: _row = 0; settings(pause_page))); v.add_child(button(T("Steuerung", "Controls"), func() -> void: controls(pause_page))); v.add_child(button(T("Gefecht abbrechen", "Leave the fight"), func() -> void: G.main.to_menu(true))); f.grab_focus()
const Q := [["Niedrig", "Low"], ["Mittel", "Medium"], ["Hoch", "High"], ["Ultra", "Ultra"]]
func settings(ret: Callable) -> void:
	_new("settings", 0.80 if ret != title_page else 0.0)
	if ret == title_page: picture(); var r := ColorRect.new(); r.color = Color(0.03, 0.05, 0.07, 0.84); r.set_anchors_preset(Control.PRESET_FULL_RECT); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(r)
	back = ret; put(label(T("Einstellungen", "Settings"), 46, Hud.CREAM, FT), 62, 20); var pc := func(x: float) -> String: return "%d %%" % roundi(x * 100)
	var yn := func(x: bool) -> String: return T("Ein", "On") if x else T("Aus", "Off")
	var list := [
		[T("Ansicht", "View"), T("Cockpit", "Cockpit") if G.view == 1 else T("Verfolger", "Chase"), func(_d: int) -> void: G.view = 1 - G.view; G.main.view_changed()],
		[T("Hilfe in Bodennähe", "Help near the ground"), yn.call(G.assist), func(_d: int) -> void: G.assist = not G.assist],
		[T("Empfindlichkeit von Maus und Stick", "Mouse and stick sensitivity"), pc.call(G.sens), func(d: int) -> void: G.sens = clampf(G.sens + d * 0.1, 0.3, 2.5), "slide"],
		[T("Hoch und runter vertauschen", "Swap up and down"), yn.call(G.invert), func(_d: int) -> void: G.invert = not G.invert],
		[T("Musik", "Music"), pc.call(G.vol_music), func(d: int) -> void: G.vol_music = clampf(G.vol_music + d * 0.1, 0, 1); G.volumes(), "slide"],
		[T("Geräusche", "Sound effects"), pc.call(G.vol_sfx), func(d: int) -> void: G.vol_sfx = clampf(G.vol_sfx + d * 0.1, 0, 1); G.volumes(), "slide"],
		[T("Funksprüche", "Radio voices"), yn.call(G.voices), func(_d: int) -> void: G.voices = not G.voices],
		[T("Grafikqualität", "Graphics quality"), Q[G.quality][0 if G.de else 1], func(d: int) -> void: G.quality = wrapi(G.quality + d, 0, 4); G.res_scale = 0.0; G.main.apply_gfx()],
		[T("Auflösung der 3D-Szene", "3D resolution"), T("Automatisch", "Automatic") if G.res_scale == 0.0 else pc.call(G.res_scale), func(d: int) -> void: var l := [0.0, 0.5, 0.6, 0.67, 0.77, 0.88, 1.0]; G.res_scale = l[wrapi(l.find(G.res_scale) + d, 0, l.size())]; G.main.apply_gfx()],
		[T("Grafikschnittstelle (startet neu)", "Graphics interface (restarts)"), "OpenGL" if G.is_gl() else "Vulkan", func(_d: int) -> void: G.switch_renderer(), "restart"],
		[T("Vollbild", "Fullscreen"), yn.call(G.fullscreen), func(_d: int) -> void: G.fullscreen = not G.fullscreen; G.window()],
		[T("Bildsynchronisation", "Vertical sync"), yn.call(G.vsync), func(_d: int) -> void: G.vsync = not G.vsync; G.window()],
		[T("Bildrate anzeigen", "Show frame rate"), yn.call(G.show_fps), func(_d: int) -> void: G.show_fps = not G.show_fps]]
	var v := rows(list, 48, 88, 780, 37, 21, func() -> void: settings(ret)); v.add_child(button(T("Zurück", "Back"), func() -> void: _row = 0; ret.call(), 22))
func controls(ret: Callable) -> void:
	_new("controls", 0.84 if ret != title_page else 0.0)
	if ret == title_page: picture(); var r := ColorRect.new(); r.color = Color(0.03, 0.05, 0.07, 0.86); r.set_anchors_preset(Control.PRESET_FULL_RECT); r.mouse_filter = Control.MOUSE_FILTER_IGNORE; root.add_child(r)
	back = ret; put(label(T("Steuerung", "Controls"), 46, Hud.CREAM, FT), 62, 22); var g := GridContainer.new(); g.columns = 3; g.add_theme_constant_override("h_separation", 50); g.add_theme_constant_override("v_separation", 5); put(g, 64, 96)
	for h in [T("Aktion", "Action"), T("Tastatur und Maus", "Keyboard and mouse"), "Gamepad"]: g.add_child(label(h, 20, Hud.AMBER, Hud.F1))
	for r in [
		[T("Lenken: das Flugzeug fliegt zum Kreis", "Steer: the aircraft follows the circle"), T("Maus oder Pfeiltasten", "Mouse or arrow keys"), T("Linker Stick", "Left stick")],
		[T("Bordwaffen", "Guns"), T("Linke Maustaste, Leertaste", "Left mouse button, Space"), "RT"],
		[T("Raketen (nur manche Muster)", "Rockets (some aircraft)"), T("Rechte Maustaste, F", "Right mouse button, F"), "LT"],
		["Boost", T("W, Umschalt", "W, Shift"), "A"], [T("Bremsen, enger kurven", "Brake, turn tighter"), T("S, Strg", "S, Ctrl"), "B"],
		[T("Ausweichrolle links / rechts", "Evasive roll left / right"), "A / D", "LB / RB"],
		[T("Cockpit / Verfolgeransicht", "Cockpit / chase view"), "V, C", T("Rechten Stick drücken", "Press right stick")],
		[T("Nächstes Ziel", "Next target"), T("T, Tabulator", "T, Tab"), "Y"], [T("Ziel im Blick behalten (halten)", "Keep eyes on target (hold)"), T("E, mittlere Maustaste", "E, middle mouse button"), "X"],
		[T("Umsehen", "Look around"), "–", T("Rechter Stick", "Right stick")], [T("Nach hinten sehen", "Look behind"), "R", T("Linken Stick drücken", "Press left stick")],
		[T("Begleiter: Deckt mich!", "Wingmen: cover me!"), "1, G", T("Steuerkreuz runter", "D-pad down")], [T("Begleiter: Mein Ziel angreifen!", "Wingmen: attack my target!"), "2, H", T("Steuerkreuz hoch", "D-pad up")],
		["Pause", "Esc, P", "Start"]]:
		for i in 3: g.add_child(label(r[i], 20, Hud.CREAM if i > 0 else Color(Hud.CREAM, 0.8), Hud.F2 if i == 0 else Hud.F1))
	var v := column(48, 648, 300); var b := button(T("Zurück", "Back"), ret, 22); v.add_child(b); b.grab_focus()
func end_page(b: Battle) -> void:
	var won := b.over == "won"; _new("end", 0.60); put(label(T("Sieg!", "Victory!") if won else T("Niederlage", "Defeat"), 80, Hud.AMBER if won else Hud.RED, FT), 60, 70)
	put(label(T("Der Himmel gehört euch.", "The sky is yours.") if won else T("Keiner aus deiner Staffel ist noch in der Luft.", "Nobody of your squadron is left in the air."), 25, Hud.CREAM), 64, 176)
	var g := GridContainer.new(); g.columns = 2; g.add_theme_constant_override("h_separation", 60); g.add_theme_constant_override("v_separation", 8); put(g, 64, 234); var s := b.stats; var tm := int(b.time)
	for r in [[T("Eigene Abschüsse", "Your kills"), str(s.kills)], [T("Trefferquote", "Accuracy"), "%d %%" % (100 * s.hits / maxi(1, s.shots))], [T("Verlorene Begleiter", "Wingmen lost"), str(s.lost)], [T("Geflogene Maschinen", "Aircraft flown"), str(s.crafts)], [T("Dauer", "Duration"), "%d:%02d" % [tm / 60, tm % 60]], [T("Schwierigkeit", "Difficulty"), levels()[G.level]]]: g.add_child(label(r[0], 25, Color(Hud.CREAM, 0.8))); g.add_child(label(r[1], 25, Hud.AMBER, Hud.F1))
	var v := column(48, 494, 440); var f := button(T("Noch einmal", "Again"), func() -> void: G.main.start()); v.add_child(f); v.add_child(button(T("Andere Auswahl", "Change the setup"), func() -> void: G.main.to_menu(true))); v.add_child(button(T("Hauptmenü", "Main menu"), func() -> void: G.main.to_menu(false))); f.grab_focus()

func refresh() -> void:      # something was switched from outside: write the page anew, the marked entry stays
	if root == null or not page in ["title", "settings"]: return
	var l := root.find_children("*", "Button", true, false); var n := l.find(get_viewport().gui_get_focus_owner())
	if page == "settings": _row = maxi(n, 0); settings(back)
	else: title_page()
	l = root.find_children("*", "Button", true, false)
	if n >= 0 and n < l.size(): l[n].grab_focus.call_deferred()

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
	if back.is_valid() and e.is_action_pressed("ui_cancel"): get_viewport().set_input_as_handled(); G.sfx("tick", -8, 0.8); _row = 0; back.call(); return
	if page == "pause" and e.is_action_pressed("pause"): get_viewport().set_input_as_handled(); G.main.unpause()
func _process(dt: float) -> void:
	if root == null or not page in ["settings", "setup"]: return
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

# the five nations: yours in blue, the enemy in red
class Flags extends Control:
	func _draw() -> void:
		var w := size.x / 5.0; var me: String = G.nation; var them: String = G.against
		for i in 5:
			var n: String = Data.NATIONS[i]; var r := Rect2(i * w + 2, 0, w - 4, size.y); draw_rect(r, Color(0, 0, 0, 0.35)); 
			if n == me: draw_rect(r, Color(0.35, 0.62, 0.85, 0.38)); draw_rect(r, Hud.BLUE, false, 2.0)
			elif n == them: draw_rect(r, Color(0.7, 0.2, 0.12, 0.30)); draw_rect(r, Color(Hud.RED, 0.75), false, 1.5)
			mark(n, r.position + Vector2(w * 0.5 - 2, 27), 17.0, 1.0); var t := Data.nation(n); var sz := 14; var tw := Hud.F1.get_string_size(t, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x; draw_string(Hud.F1, r.position + Vector2((w - 4 - tw) / 2, 64), t, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, Hud.CREAM)
	func mark(n: String, c: Vector2, r: float, a: float) -> void:
		match n:
			"de":
				for q in [[1.0, 0.46, Color(0.95, 0.95, 0.95, a)], [0.98, 0.26, Color(0.08, 0.08, 0.08, a)]]: draw_rect(Rect2(c - Vector2(r * q[0], r * q[1]), Vector2(r * q[0], r * q[1]) * 2), q[2]); draw_rect(Rect2(c - Vector2(r * q[1], r * q[0]), Vector2(r * q[1], r * q[0]) * 2), q[2])
			"uk":
				for q in [[1.0, Color(0.10, 0.18, 0.42, a)], [0.66, Color(0.95, 0.95, 0.95, a)], [0.34, Color(0.75, 0.14, 0.14, a)]]: draw_circle(c, r * q[0], q[1], true, -1, true)
			"us": draw_circle(c, r, Color(0.10, 0.18, 0.42, a), true, -1, true); star(c, r * 0.95, Color(0.95, 0.95, 0.95, a))
			"jp": draw_circle(c, r, Color(0.95, 0.95, 0.95, a), true, -1, true); draw_circle(c, r * 0.8, Color(0.78, 0.12, 0.14, a), true, -1, true)
			"ru": star(c, r * 1.12, Color(0.95, 0.95, 0.95, a)); star(c, r * 0.92, Color(0.80, 0.12, 0.10, a))
	func star(c: Vector2, r: float, col: Color) -> void:
		var p := PackedVector2Array()
		for i in 10: p.append(c + Vector2(sin(i * PI / 5), -cos(i * PI / 5)) * r * (1.0 if i % 2 == 0 else 0.40))
		draw_colored_polygon(p, col)
class Bars extends Control:
	var list: Array; var extra := ""
	func _draw() -> void:
		draw_rect(Rect2(-14, -14, size.x + 14, size.y), Color(0.02, 0.04, 0.06, 0.55)); var y := 6.0
		for q in list:
			draw_string(Hud.F2, Vector2(0, y + 5), q[0], HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Hud.CREAM)
			for i in 10: draw_rect(Rect2(170 + i * 22, y - 7, 18, 11), Hud.AMBER if i < roundi(clampf(q[1], 0.05, 1) * 10) else Color(1, 1, 1, 0.13))
			y += 21
		if extra != "": draw_string(Hud.F1, Vector2(0, y + 6), extra, HORIZONTAL_ALIGNMENT_LEFT, -1, 17, Hud.AMBER)
