extends Node3D
# loading, menu with a running party behind it, the evening, pause, newspaper
var party: Party
var hud: Hud
var menu: Menu
var eye: Eye                  # camera of the main window
var views: Array = []         # [{eye, rect, size, who}]
var split := false
var demo := true
var state := "menu"           # menu, load, play, pause, end
var halves: Array = []        # [container, viewport, eye] for two players
var pip_eye: Eye
var pip_vp: SubViewport
var pip_box: TextureRect
var pip_on := false
var pip_t := 0.0
var pip_rect := Rect2()
var env: Environment
var we: WorldEnvironment
var _cover: ColorRect
var shots: Array = []         # [points, image, caption]
var _snap: Array = []         # waiting: [time, victim, caption, points]
var lesson: Lesson
var dyn := 1.0
var _avg := 0.016
var _dy := 0.0
var _demo_t := 0.0
var slowmo := 0.0

func _ready() -> void:
	G.main = self; G.world = self; process_mode = Node.PROCESS_MODE_ALWAYS
	we = WorldEnvironment.new(); env = Environment.new(); env.background_mode = Environment.BG_COLOR; env.background_color = Color(0.030, 0.020, 0.034); env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR; env.ambient_light_color = Color(0.62, 0.55, 0.70); env.ambient_light_energy = 0.42; env.tonemap_mode = Environment.TONE_MAPPER_FILMIC; env.tonemap_exposure = 1.08; env.tonemap_white = 1.6; env.adjustment_enabled = true; env.adjustment_saturation = 1.08; env.adjustment_contrast = 1.04; we.environment = env; add_child(we)
	eye = Eye.new(); add_child(eye); eye.current = true; var L := CanvasLayer.new(); L.layer = 1; add_child(L)
	for i in 2: halves.append(_pane(L))
	var q := _pane(L); pip_box = q[0]; pip_vp = q[1]; pip_eye = q[2]; hud = Hud.new(); add_child(hud); hud.visible = false; menu = Menu.new(); add_child(menu)
	_cover = ColorRect.new(); _cover.color = Hud.DARK; _cover.set_anchors_preset(Control.PRESET_FULL_RECT); _cover.visible = false; menu.add_child(_cover)
	if G.quality < 0: G.quality = {RenderingDevice.DEVICE_TYPE_DISCRETE_GPU: 2, RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU: 1}.get(RenderingServer.get_video_adapter_type(), 1)
	apply_gfx()
	if G.args.has("shot") or G.args.has("test"): add_child((load("res://dev/bot.gd") as GDScript).new()); return
	start_demo(); menu.title_page(); G.music("m_title"); await G.first_window(); G.first_window(1)
func _pane(L: CanvasLayer) -> Array:
	var b := TextureRect.new(); b.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; b.stretch_mode = TextureRect.STRETCH_SCALE; b.visible = false; b.mouse_filter = Control.MOUSE_FILTER_IGNORE; L.add_child(b); var v := SubViewport.new(); v.render_target_update_mode = SubViewport.UPDATE_DISABLED; v.handle_input_locally = false; v.gui_disable_input = true; b.add_child(v); b.texture = v.get_texture(); v.world_3d = get_viewport().world_3d; var e := Eye.new(); v.add_child(e); e.current = true; return [b, v, e]
func slot(pid: int) -> int: return (pid if G.hero == 0 else 1 - pid) if G.players == 2 else 0     # which player (0, 1) steers this thief
func left_pid() -> int: return G.hero
func testing() -> bool: return G.args.has("shot") or G.args.has("test")

# ---------- flow
func _clear() -> void:
	if party: party.queue_free(); party = null
	hud.party = null; shots.clear(); _snap.clear(); pip_on = false; lesson = null; Engine.time_scale = 1.0; G.reset_world()
func start_demo() -> void:
	_clear(); demo = true; G.hush(); party = Party.new(); add_child(party); var pl: Dictionary = Data.PLACES[randi() % Data.PLACES.size()]; party.setup(pl, 5.0, 1, [["glove", "pudding", "marbles", "spring"], ["soot", "zap", "glue", "mallet"]], [2, 2]); party.ears = func(_r: int) -> float: return -99.0
	eye.party = party; eye.who = party.thieves[randi() % 2]; pip_eye.party = party; _layout(); party.house.set_shadows(G.quality > 0); _demo_t = 0
	for i in 60 * 25: party.tick(0.05) if i % 3 == 0 else null
func begin(teach := false) -> void:
	state = "load"; get_tree().paused = false; menu.close(); hud.visible = false; _cover.visible = true
	for k in _cover.get_children(): k.queue_free()
	var pl: Dictionary = Data.PLACES[0 if teach else G.place]
	for q in [[pl.name, 58, Hud.GOLD, Hud.F0, -40], [pl.text, 22, Hud.CREAM, Hud.F2, 24], [pl.special, 19, Color(Hud.CREAM, 0.7), Hud.F2, 60]]: var l := menu.label(q[0], q[1], q[2], q[3]); l.set_anchors_preset(Control.PRESET_FULL_RECT); l.offset_top = q[4] * 2; l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; _cover.add_child(l)
	G.hush(); G.music("" if teach else pl.music, 1.0); await get_tree().process_frame; await get_tree().process_frame
	_clear(); demo = false; await get_tree().process_frame; party = Party.new(); add_child(party); var h := G.hero; var kits := [[], []]; kits[h] = G.kits[0]; kits[1 - h] = G.kits[1] if G.players == 2 else ai_kit(); var ai := [-1, -1]
	if G.players == 1: ai[1 - h] = G.level
	party.setup(pl, 60.0 if teach else float(Data.MINUTES[G.minutes]), G.level, kits, ai); party.ears = _ears; party.snap.connect(_want_shot); party.ended.connect(func() -> void: G.music("", 3.0)); eye.party = party; eye.who = party.thieves[h]; pip_eye.party = party
	for i in 2: halves[i][2].party = party; halves[i][2].who = party.thieves[h if i == 0 else 1 - h]
	party.house.set_shadows(G.quality > 0); _layout(); hud.start(party, self)
	if teach: lesson = Lesson.new(self)
	else: G.speak("v_butler1", 1.0)
	_frame(0.016); await get_tree().create_timer(0.0 if testing() else 1.3).timeout
	_cover.visible = false; hud.visible = true; state = "play"
	if teach: G.music(pl.music, 1.0)
func ai_kit() -> Array:
	var k := Data.TRAP_ORDER.duplicate(); k.erase("whoopee"); k.shuffle(); var o := []
	for w in ["F", "D", "L"]:
		for q in k:
			if Data.TRAPS[q].where == w:
				o.append(q); k.erase(q); break
	o.append(k[0]); return o
func to_menu(page := "") -> void:
	state = "menu"; get_tree().paused = false; hud.visible = false; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; start_demo(); G.music("m_title")
	if page == "season": menu.season_page()
	elif page == "setup": menu.setup()
	else: menu.title_page()
func pause() -> void:
	if state == "play":
		state = "pause"; Engine.time_scale = 1.0; menu.pause_page()
func unpause() -> void:
	if state == "pause":
		menu.close(); state = "play"
func _unhandled_input(e: InputEvent) -> void:
	if e.is_action_pressed("pause") and state == "play":
		pause(); get_viewport().set_input_as_handled()
func _notification(w: int) -> void:
	if w == NOTIFICATION_APPLICATION_FOCUS_OUT and state == "play" and not testing():
		pause()
func _ears(room: int) -> float:       # how loud a room is for whoever listens
	var b := -99.0
	for v in views:
		if v.eye.room == room:
			b = maxf(b, 0.0 if not v.get("pip", false) else -7.0)
	if b < -50 and not demo:
		for v in views:
			if v.eye.room >= 0 and party.house.dist(v.eye.room, room) == 1:
				b = -17.0
	return b

# ---------- windows
func _layout() -> void:
	var S := menu_size(); split = false
	if demo or G.players == 1: views = [{"eye": eye, "rect": Rect2(Vector2.ZERO, S), "size": func() -> Vector2: return Vector2(S), "who": [G.hero] if not demo else []}]
	else:
		var a: Thief = party.thieves[G.hero]; var b: Thief = party.thieves[1 - G.hero]; split = a.room != b.room
		if split:
			views = []
			for i in 2: var r := Rect2(S.x / 2 * i, 0, S.x / 2, S.y); var v: SubViewport = halves[i][1]; views.append({"eye": halves[i][2], "rect": r, "size": func() -> Vector2: return Vector2(v.size), "who": [G.hero if i == 0 else 1 - G.hero]})
		else: views = [{"eye": eye, "rect": Rect2(Vector2.ZERO, S), "size": func() -> Vector2: return Vector2(S), "who": [0, 1]}]
	for i in 2:
		var b: TextureRect = halves[i][0]; b.visible = split; b.position = Vector2(S.x / 2 * i, 0); b.size = Vector2(S.x / 2, S.y); _fit(halves[i][1], b.size); halves[i][1].render_target_update_mode = SubViewport.UPDATE_ALWAYS if split else SubViewport.UPDATE_DISABLED
	get_viewport().disable_3d = split
	var m := 0xFFFFF & ~(1 << 10) & ~(1 << 11); eye.cull_mask = m | ((1 << (10 + G.hero)) if G.players == 1 and not demo else 0); halves[0][2].cull_mask = m | (1 << (10 + G.hero)); halves[1][2].cull_mask = m | (1 << (11 - G.hero)); pip_eye.cull_mask = m
	pip_rect = Rect2(S.x - 360, 84, 340, 212); pip_box.position = pip_rect.position; pip_box.size = pip_rect.size; _fit(pip_vp, pip_rect.size); pip_box.visible = pip_on; pip_vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS if pip_on else SubViewport.UPDATE_DISABLED
	if pip_on: views.append({"eye": pip_eye, "rect": pip_rect, "size": func() -> Vector2: return Vector2(pip_vp.size), "who": [], "pip": true})
func _fit(v: SubViewport, s: Vector2) -> void:      # as many pixels as the place on the screen has
	var q := Vector2i((s * float(get_window().size.y) / maxf(menu_size().y, 1.0)).ceil())
	if v.size != q: v.size = q
func menu_size() -> Vector2: return get_viewport().get_visible_rect().size
func _want_shot(b: Body, cap: String, pts: int) -> void:
	_snap.append([0.42, b, cap, pts])
	if G.players == 1 and b.room != eye.room and (b is Thief) and b.pid != G.hero and b.st != "out": pip_eye.who = b; pip_eye.room = -1; pip_on = true; pip_t = 3.4; _layout()
	if b is Thief and not (b.st == "out"):
		var i := slot(b.pid)
		if G.players == 2 or b.pid == G.hero:
			G.rumble(i, 0.8, 0.3)
	if b is Thief and b.room == eye.room and not split and not demo and b.st != "out": slowmo = 0.45
# the press has its own camera: close to the victim, without signs and panels
var photo_vp: SubViewport
var photo_cam: Camera3D
var photo_room := -1
func _take(q: Array) -> void:
	if photo_room >= 0 or party == null or (shots.size() >= 4 and q[3] < shots[-1][0]): return
	if photo_vp == null:
		photo_vp = SubViewport.new(); photo_vp.size = Vector2i(640, 450); photo_vp.render_target_update_mode = SubViewport.UPDATE_DISABLED; photo_vp.world_3d = get_viewport().world_3d; photo_vp.msaa_3d = Viewport.MSAA_4X; photo_vp.positional_shadow_atlas_size = 1024; add_child(photo_vp); photo_cam = Camera3D.new(); photo_cam.fov = 27; photo_cam.far = 26; photo_cam.cull_mask = 0xFFFFF & ~(1 << 10) & ~(1 << 11); photo_vp.add_child(photo_cam); photo_cam.current = true
	var b: Body = q[1]; var pa_ := party
	if not is_instance_valid(b) or b.st == "out" and b.y < -10 and not q[2].contains("door"): return
	photo_room = b.room; var w: float = party.house.rooms[b.room].w / 2 - 1.45; var c := party.house.at(b.room, Vector2(clampf(b.p.x, -w, w), b.p.y), clampf(0.95 + b.y * 0.5, 0.95, 1.9)); photo_cam.look_at_from_position(c + Vector3(0.9 * signf(-b.p.x + 0.01), 1.5, 6.4), c); party.house.rooms[b.room].node.visible = true
	photo_vp.render_target_update_mode = SubViewport.UPDATE_ONCE; await RenderingServer.frame_post_draw
	photo_room = -1
	if party != pa_: return
	var im := photo_vp.get_texture().get_image()
	if im == null or im.is_empty(): return
	shots.append([q[3] + randf() * 0.5, im, q[2]]); shots.sort_custom(func(x: Array, y: Array) -> bool: return x[0] > y[0])
	if shots.size() > 4: shots.pop_back()

# ---------- every picture
func _process(dt: float) -> void:
	if party and state in ["play", "menu", "end"]: _step(minf(dt, 0.1))
	_adapt(dt)
	_awake(not state in ["menu", "pause"])
# the screen saver stays away during the game and may come in the start menu and in the pause
var _kept := false
func _awake(on: bool) -> void:
	if on != _kept: _kept = on; DisplayServer.screen_set_keep_on(on)
func _step(dt: float) -> void:
	var g := dt
	if slowmo > 0: slowmo -= dt; g = dt * 0.45
	if state == "play" and not demo:
		for t in party.thieves:
			if t.brain == null and (G.players == 2 or t.pid == G.hero):      # in the rehearsal the rival has no head of his own and must not listen to the player's keys
				G.read(slot(t.pid), t.ctl)
				if party.state == "over":
					t.ctl.clear()
	var n := maxi(1, ceili(g / 0.0251))
	for i in n:
		party.tick(g / n)
		for t in party.thieves: t.ctl.use_p = false; t.ctl.trap = false; t.ctl.social = false; t.ctl.item = false; t.ctl.cyc = 0
	_frame(dt)
	if demo: _demo(dt); return
	if lesson and state == "play": lesson.tick(dt)
	if state == "play" and party.state == "over" and party.over_t > 5.0: finish()
	elif state == "play" and party.time > party.length * 0.75 and lesson == null and party.state == "play": G.music("m_final", 1.0)
func _frame(dt: float) -> void:
	if pip_on:
		pip_t -= dt
		if pip_t <= 0 or pip_eye.who.room == eye.room:
			pip_on = false
	_layout(); eye.lift = 0.0 if demo else 0.055; var seen := [] if photo_room < 0 else [photo_room]
	for v in views:
		v.eye.follow(dt, v.rect.size.x / v.rect.size.y, 1.28 if split and not v.get("pip", false) else 1.0)
		if not v.eye.room in seen:
			seen.append(v.eye.room)
	party.house.tick(dt, seen); env.ambient_light_energy = lerpf(env.ambient_light_energy, 0.42 - 0.24 * party.house.dark, 1 - exp(-dt * 4))
	if not demo: hud.update(dt); G.loop("party", -20.0 + 6.0 * minf(3, party.crowd(eye.room if eye.room >= 0 else 0)) / 3.0 if party.house.dark < 0.5 else -45.0, "SFX")
	for q in _snap.duplicate():
		q[0] -= dt
		if q[0] <= 0:
			_snap.erase(q)
			if not (G.args.has("test")):
				_take(q)
func _demo(dt: float) -> void:
	_demo_t += dt; G.loop("party", -30.0, "SFX")
	if _demo_t > 13.0 or eye.who.st == "out": _demo_t = 0; eye.who = party.thieves[1 - eye.who.pid]
	if party.state == "over" and party.over_t > 6: start_demo()
func finish() -> void:
	state = "end"; hud.visible = false; pip_on = false; _layout(); G.music("m_title", 2.0); G.sfx("flash", 0)
	if not G.season.is_empty() and G.season.get("on", false):
		var s: Dictionary = G.season; s.score[0] += party.thieves[G.hero].score; s.score[1] += party.thieves[1 - G.hero].score; s.won.append(0 if party.thieves[G.hero].score >= party.thieves[1 - G.hero].score else 1); s.i += 1; G.save_cfg()
	menu.paper_page(party, shots)

# ---------- picture quality
func apply_gfx() -> void:
	dyn = 1.0; var hi := G.quality; env.glow_enabled = hi >= 1; env.glow_intensity = 0.5; env.glow_bloom = 0.06; env.glow_hdr_threshold = 1.05; env.ssao_enabled = hi >= 2 and not G.is_gl(); env.ssao_radius = 0.7; env.ssao_intensity = 1.6; env.ssil_enabled = hi >= 3 and not G.is_gl()
	for v in [get_viewport(), halves[0][1], halves[1][1], pip_vp]: v.msaa_3d = [Viewport.MSAA_DISABLED, Viewport.MSAA_2X, Viewport.MSAA_4X, Viewport.MSAA_4X][hi]; v.positional_shadow_atlas_size = [1024, 2048, 4096, 4096][hi]
	if party: party.house.set_shadows(hi > 0)
	_scale()
func _scale() -> void:
	var s: float = G.res_scale if G.res_scale > 0 else dyn * [0.75, 1.0, 1.0, 1.0][G.quality]
	for v in [get_viewport(), halves[0][1], halves[1][1], pip_vp]: v.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR if G.is_gl() or s >= 0.99 else Viewport.SCALING_3D_MODE_FSR; v.scaling_3d_scale = s
func _adapt(dt: float) -> void:
	if G.res_scale > 0 or state != "play" or testing(): return
	_avg = lerpf(_avg, dt, 0.04); _dy += dt
	if _dy < 1.5: return
	var f := 1.0 / maxf(_avg, 0.001)
	if f < 48 and dyn > 0.55: dyn = maxf(0.55, dyn - 0.1); _dy = 0; _scale()
	elif f > 57.5 and dyn < 1.0 and _dy > 6.0: dyn = minf(1.0, dyn + 0.05); _dy = 0; _scale()
