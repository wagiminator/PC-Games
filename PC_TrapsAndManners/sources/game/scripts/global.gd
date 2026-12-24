extends Node
# settings, texts in two languages, sounds, input map
var CFG := _cfg_path()      # settings; portable version: next to the program
var quality := -1            # 0 low, 1 medium, 2 high, 3 ultra; -1 = not chosen yet
var res_scale := 0.0         # 0 = automatic
var vol_music := 0.7
var vol_sfx := 0.9
var vol_voice := 1.0
var fullscreen := true
var vsync := true
var show_fps := false
var renderer := ""           # chosen in the settings: "gl" = OpenGL, "vk" = Vulkan; empty = as in project.godot (Linux OpenGL, others Vulkan)
var players := 1
var hero := 0                 # who player one is
var level := 1
var place := 0
var minutes := 1              # index in Data.MINUTES
var kits := [["glove", "pudding", "marbles", "glue"], ["soot", "zap", "spring", "mallet"]]
var pads := 0                 # two players: 0 automatic, 1 player one has the first pad, 2 player two has it
var season := {}              # running season
var taught := false
var lang := "en"              # "en" or "de"; English unless chosen otherwise
var args := {}
var world: Node3D
var main: Node3D
var pad := false              # last input came from a gamepad
var _music := [null, null]
var _mi := 0
var _song := ""
var _pool3: Array[AudioStreamPlayer3D] = []
var _pool2: Array[AudioStreamPlayer] = []
var _snd := {}
var _loops := {}
var _list: Array = []        # battle music in random order


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for a in OS.get_cmdline_user_args():
		var kv := a.trim_prefix("--").split("=")
		args[kv[0]] = kv[1] if kv.size() > 1 else "1"
	load_cfg()
	if args.has("lang"): lang = args["lang"]
	if args.has("quality"): quality = int(args["quality"])
	if args.has("scale"): res_scale = float(args["scale"])
	_buses(); _inputs()
	if (renderer == "gl" and not is_gl() or renderer == "vk" and is_gl()) and not args.has("shot") and not args.has("test") and not args.has("again"): relaunch(renderer == "gl"); return
	for i in 2:
		var m := AudioStreamPlayer.new(); m.bus = "Music"; m.volume_db = -60; add_child(m); _music[i] = m
	for i in 22:
		var p := AudioStreamPlayer.new(); p.bus = "SFX"; add_child(p); _pool2.append(p)

func _buses() -> void:
	for n in ["Music", "SFX", "World", "Voice"]:
		var i := AudioServer.bus_count; AudioServer.add_bus(i); AudioServer.set_bus_name(i, n)
		AudioServer.set_bus_send(i, "Master" if n != "World" else "SFX")
	var lp := AudioEffectLowPassFilter.new(); lp.cutoff_hz = 600; lp.resonance = 0.6
	var wi := AudioServer.get_bus_index("World")
	AudioServer.add_bus_effect(wi, lp); AudioServer.set_bus_effect_enabled(wi, 0, false)
	var rv := AudioEffectReverb.new(); rv.room_size = 0.75; rv.wet = 0.25; rv.damping = 0.4
	AudioServer.add_bus_effect(wi, rv); AudioServer.set_bus_effect_enabled(wi, 1, false)
	volumes()

func volumes() -> void:
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("Music"), linear_to_db(max(vol_music * 0.7, 0.0001)))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("Voice"), linear_to_db(max(vol_voice, 0.0001)))
	AudioServer.set_bus_volume_db(AudioServer.get_bus_index("SFX"), linear_to_db(max(vol_sfx, 0.0001)))

func underwater(on: bool) -> void: AudioServer.set_bus_effect_enabled(AudioServer.get_bus_index("World"), 0, on)
func echo(on: bool) -> void: AudioServer.set_bus_effect_enabled(AudioServer.get_bus_index("World"), 1, on)

func _key(a: String, keys: Array, btns: Array = [], mouse: Array = []) -> void:
	if not InputMap.has_action(a): InputMap.add_action(a, 0.3)
	for k in keys:
		var e := InputEventKey.new(); e.physical_keycode = k; InputMap.action_add_event(a, e)
	for b in btns:
		var j := InputEventJoypadButton.new(); j.button_index = b; j.device = -1; InputMap.action_add_event(a, j)
	for m in mouse:
		var q := InputEventMouseButton.new(); q.button_index = m; InputMap.action_add_event(a, q)
func _axis(a: String, axis: int, v: float) -> void:
	if not InputMap.has_action(a): InputMap.add_action(a, 0.3)
	var e := InputEventJoypadMotion.new(); e.axis = axis; e.axis_value = v; e.device = -1; InputMap.action_add_event(a, e)

const ACT := ["use", "trap", "prev", "next", "social", "sneak", "item"]
const K1 := {"l": [KEY_A], "r": [KEY_D], "u": [KEY_W], "d": [KEY_S], "use": [KEY_E], "trap": [KEY_F], "prev": [KEY_Q], "next": [KEY_R], "social": [KEY_SPACE], "sneak": [KEY_SHIFT, KEY_CTRL], "item": [KEY_C]}
const K2 := {"l": [KEY_LEFT], "r": [KEY_RIGHT], "u": [KEY_UP], "d": [KEY_DOWN], "use": [KEY_ENTER, KEY_KP_ENTER], "trap": [KEY_PERIOD, KEY_KP_PERIOD], "prev": [KEY_M, KEY_KP_1], "next": [KEY_COMMA, KEY_KP_3], "social": [KEY_MINUS, KEY_KP_0, KEY_SLASH], "sneak": [KEY_SHIFT], "item": [KEY_L, KEY_KP_ADD]}
const PADB := {"use": JOY_BUTTON_A, "trap": JOY_BUTTON_X, "social": JOY_BUTTON_B, "item": JOY_BUTTON_Y, "prev": JOY_BUTTON_LEFT_SHOULDER, "next": JOY_BUTTON_RIGHT_SHOULDER}
func _inputs() -> void:
	_key("pause", [KEY_ESCAPE, KEY_P], [JOY_BUTTON_START]); _key("map", [KEY_TAB], [JOY_BUTTON_BACK])
	for q in [["ui_accept", JOY_BUTTON_A], ["ui_cancel", JOY_BUTTON_B]]:
		var has := InputMap.action_get_events(q[0]).any(func(e: InputEvent) -> bool: return e is InputEventJoypadButton and e.button_index == q[1])
		if not has: _key(q[0], [], [q[1]])
	_key("fps", [KEY_F3]); _key("full", [KEY_F11])
# which devices steer which player: keys 1 left half, 2 right half, 3 both; list of pads
var fake := {}                # test: pad id -> {"b": {button: true}, "a": {axis: value}}
func joypads() -> Array: return fake.keys() if not fake.is_empty() else Input.get_connected_joypads()
func devices(i: int) -> Array:
	var j := joypads()
	if players == 1: return [3, j]
	if j.size() >= 2: return [1 if i == 0 else 2, [j[i]]]
	if j.size() == 1: var owner := 1 if pads == 2 else (0 if pads == 1 else 1); return [3 if owner != i else 0, [j[0]] if owner == i else []]
	return [1 if i == 0 else 2, []]
func kd(map: Dictionary, a: String, half: int) -> bool:
	for k in map[a]:
		if k == KEY_SHIFT and players == 2 and half != 3:
			if (half == 1 and lshift) or (half == 2 and rshift): return true
		elif Input.is_physical_key_pressed(k): return true
	return false
func pb(d: int, b: int) -> bool: return fake[d].b.has(b) if fake.has(d) else Input.is_joy_button_pressed(d, b)
func pa(d: int, x: int) -> float: return fake[d].a.get(x, 0.0) if fake.has(d) else Input.get_joy_axis(d, x)
var lshift := false
var rshift := false
var _was := [{}, {}]
func read(i: int, c: Thief.Ctl) -> void:       # one player's buttons
	var dv := devices(i); var now := {}; var v := Vector2.ZERO
	for m in [[K1, 1], [K2, 2]]:
		if dv[0] & m[1]:
			v += Vector2(float(kd(m[0], "r", dv[0])) - float(kd(m[0], "l", dv[0])), float(kd(m[0], "d", dv[0])) - float(kd(m[0], "u", dv[0])))
			for a in ACT:
				if kd(m[0], a, dv[0]):
					now[a] = true
	if players == 1 and not pad:
		if Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT): now["use"] = true
		if Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT): now["trap"] = true
	for d in dv[1]:
		var s := Vector2(pa(d, JOY_AXIS_LEFT_X), pa(d, JOY_AXIS_LEFT_Y))
		if s.length() > 0.22:
			v += s
		if pb(d, JOY_BUTTON_DPAD_LEFT): v.x -= 1
		if pb(d, JOY_BUTTON_DPAD_RIGHT): v.x += 1
		if pb(d, JOY_BUTTON_DPAD_UP): v.y -= 1
		if pb(d, JOY_BUTTON_DPAD_DOWN): v.y += 1
		for a in PADB:
			if pb(d, PADB[a]):
				now[a] = true
		if pa(d, JOY_AXIS_TRIGGER_LEFT) > 0.35 or pa(d, JOY_AXIS_TRIGGER_RIGHT) > 0.35: now["sneak"] = true
	var w: Dictionary = _was[i]; c.mv = v.limit_length(1.0); c.sneak = now.has("sneak"); c.use = now.has("use"); c.use_p = c.use and not w.has("use"); c.trap = now.has("trap") and not w.has("trap"); c.social = now.has("social") and not w.has("social"); c.item = now.has("item") and not w.has("item"); c.cyc = int(now.has("next") and not w.has("next")) - int(now.has("prev") and not w.has("prev")) + wheel * int(players == 1); _was[i] = now
	if i == 0: wheel = 0
var wheel := 0
func rumble(i: int, a: float, t: float) -> void:
	for d in devices(i)[1]:
		if fake.is_empty():
			Input.start_joy_vibration(d, a * 0.5, a, t)
# name of a button for player i
func key(a: String, i := 0) -> String:
	var dv := devices(i); var usepad: bool = dv[1].size() > 0 and (pad or dv[0] == 0 or players == 2)
	if usepad: return {"use": "A", "trap": "X", "cycle": "LB/RB", "social": "B", "sneak": "LT", "item": "Y", "move": "Stick"}[a]
	if dv[0] == 2: return L({"use": "Enter", "trap": ".", "cycle": "M/,", "social": "-", "sneak": "R-Shift", "item": "L", "move": "Arrows"}[a]) if a in ["use", "sneak", "move"] else {"use": "Enter", "trap": ".", "cycle": "M/,", "social": "-", "sneak": "R-Shift", "item": "L", "move": "Arrows"}[a]
	return L({"use": "E", "trap": "F", "cycle": "Q/R", "social": "Space", "sneak": "Shift", "item": "C", "move": "WASD"}[a]) if a == "social" else {"use": "E", "trap": "F", "cycle": "Q/R", "social": "Space", "sneak": "Shift", "item": "C", "move": "WASD"}[a]
func _input(e: InputEvent) -> void:
	if e is InputEventJoypadButton or (e is InputEventJoypadMotion and absf(e.axis_value) > 0.4): pad = true
	elif e is InputEventKey or e is InputEventMouseButton: pad = false
	if e is InputEventKey and e.physical_keycode == KEY_SHIFT:
		if e.location == KEY_LOCATION_RIGHT: rshift = e.pressed
		else: lshift = e.pressed
	if e is InputEventMouseButton and e.pressed: wheel += int(e.button_index == MOUSE_BUTTON_WHEEL_DOWN) - int(e.button_index == MOUSE_BUTTON_WHEEL_UP)
	if e.is_action_pressed("fps"): show_fps = not show_fps
	if e.is_action_pressed("full"): fullscreen = not fullscreen; window(); save_cfg()

# ---------- words
var missed := {}
func L(s: String) -> String:
	if lang != "de" or s == "": return s
	if not De.T.has(s): missed[s] = true
	return De.T.get(s, s)
func room(n: String) -> String: return De.IN.get(n, n) if lang == "de" else n      # "in the Ballroom" needs its own form in German
func at_place(n: String) -> String: return De.AT.get(n, n) if lang == "de" else "at " + n
func low(s: String) -> String: return s.substr(0, 1).to_lower() + s.substr(1) if lang == "de" else s
func is_gl() -> bool: return RenderingServer.get_current_rendering_method() == "gl_compatibility"
func switch_renderer() -> void: renderer = "vk" if is_gl() else "gl"; save_cfg(); relaunch(not is_gl())
func relaunch(gl: bool) -> void:
	var a := PackedStringArray(["--rendering-method", "gl_compatibility" if gl else "forward_plus"])
	if not OS.has_feature("template"): a.append_array(["--path", ProjectSettings.globalize_path("res://")])
	a.append_array(["--", "--again"]); OS.create_process(OS.get_executable_path(), a)      # again: whatever comes up now is taken; get_tree().quit()

func window() -> void:
	if args.has("shot") or args.has("test"): return
	DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN if fullscreen else DisplayServer.WINDOW_MODE_WINDOWED)
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if vsync else DisplayServer.VSYNC_DISABLED)

# At the start: many window managers drop the request while the window is just being opened. So ask only when it is there, look whether it worked, ask again.
func first_window(tries := 2) -> void:
	if args.has("shot") or args.has("test"): return
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if vsync else DisplayServer.VSYNC_DISABLED)
	if not fullscreen: return
	for i in 6: await get_tree().process_frame
	for k in tries:
		if _is_full(): return
		if DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN: DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED); await get_tree().create_timer(0.1 + 0.1 * k).timeout
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
		for i in 8:
			await get_tree().create_timer(0.06).timeout
			if _is_full(): break
func _is_full() -> bool:
	var s := DisplayServer.screen_get_size(DisplayServer.window_get_current_screen()); var w := DisplayServer.window_get_size(); return DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN and w.x >= s.x - 2 and w.y >= s.y - 2
func _cfg_path() -> String:
	var d := OS.get_executable_path().get_base_dir()
	if OS.has_feature("template") and FileAccess.file_exists(d.path_join("portable.txt")):
		var p := d.path_join("TrapsAndManners-Data")
		if DirAccess.make_dir_recursive_absolute(p) == OK: return p.path_join("settings.cfg")
	return "user://settings.cfg"
func load_cfg() -> void:
	var c := ConfigFile.new()
	if c.load(CFG) != OK: return
	for k in ["quality", "res_scale", "vol_music", "vol_sfx", "vol_voice", "fullscreen", "vsync", "show_fps", "renderer", "players", "hero", "level", "place", "minutes", "kits", "pads", "season", "taught", "lang"]: set(k, c.get_value("s", k, get(k)))
func save_cfg() -> void:
	if args.has("test") or args.has("shot"): return
	var c := ConfigFile.new()
	for k in ["quality", "res_scale", "vol_music", "vol_sfx", "vol_voice", "fullscreen", "vsync", "show_fps", "renderer", "players", "hero", "level", "place", "minutes", "kits", "pads", "season", "taught", "lang"]: c.set_value("s", k, get(k))
	c.save(CFG)

# ---------- sound ----------
func stream(n: String) -> AudioStream:
	if lang == "de" and n.begins_with("v_") and ResourceLoader.exists("res://assets/audio/d%s.ogg" % n): n = "d" + n
	if not _snd.has(n):
		var p := "res://assets/audio/%s.ogg" % n
		_snd[n] = load(p) if ResourceLoader.exists(p) else null
	return _snd[n]
func sfx(n: String, vol := 0.0, pitch := 1.0) -> void:
	var s := stream(n)
	if s == null: return
	for p in _pool2:
		if not p.playing: p.stream = s; p.volume_db = vol; p.pitch_scale = pitch; p.play(); return
func sfx3(n: String, pos: Vector3, vol := 0.0, pitch := 1.0, dist := 40.0) -> void:
	var s := stream(n)
	if s == null or world == null: return
	var q: AudioStreamPlayer3D = null
	for p in _pool3:
		if is_instance_valid(p) and not p.playing:
			q = p; break
	if q == null:
		if _pool3.size() > 24: return
		q = AudioStreamPlayer3D.new(); q.bus = "World"; world.add_child(q); _pool3.append(q)
	q.stream = s; q.volume_db = vol; q.pitch_scale = pitch; q.max_distance = dist; q.unit_size = dist * 0.18; q.global_position = pos; q.play()
func reset_world() -> void: _pool3.clear(); _loops.clear()
func music(n: String, fade := 2.0) -> void:
	if n == _song: return
	_song = n; var old: AudioStreamPlayer = _music[_mi]; _mi = 1 - _mi; var nw: AudioStreamPlayer = _music[_mi]
	var s := stream(n) if n != "" else null
	if s is AudioStreamOggVorbis: s.loop = true
	var t := create_tween().set_parallel()
	t.tween_property(old, "volume_db", -60.0, fade).set_trans(Tween.TRANS_QUAD).set_ease(Tween.EASE_IN)
	if s: nw.stream = s; nw.volume_db = -40; nw.play(); t.tween_property(nw, "volume_db", 0.0, fade * 0.6)
	else: nw.stop()
func loop(n: String, vol: float, bus := "World") -> void:   # looping bed; vol in dB, below -50 is silent
	if not _loops.has(n):
		var s := stream(n)
		if s == null: return
		if s is AudioStreamOggVorbis: s.loop = true
		var p := AudioStreamPlayer.new(); p.stream = s; p.bus = bus; p.volume_db = -60; add_child(p); p.play(); _loops[n] = p
	if is_instance_valid(_loops[n]): _loops[n].volume_db = lerpf(_loops[n].volume_db, vol, 0.06)

# ---------- voices: one at a time, the butler goes first
var _vq: Array = []
var _vp: AudioStreamPlayer
var said := ""
signal spoke(n: String)
func speak(n: String, wait := 0.0, vol := 0.0) -> void:
	var b := n.begins_with("v_butler")
	if not b and (_vq.any(func(q: Array) -> bool: return q[0].begins_with("v_butler")) or (_vp and _vp.playing and said.begins_with("v_butler"))): vol -= 7.0; sfx(n, vol); return
	_vq = _vq.filter(func(q: Array) -> bool: return b == false or q[0].begins_with("v_butler")); _vq.append([n, wait, vol])
func hush() -> void:
	_vq.clear()
	if _vp:
		_vp.stop()
func _process(dt: float) -> void:
	if _vp == null: _vp = AudioStreamPlayer.new(); _vp.bus = "Voice"; add_child(_vp)
	var mi := AudioServer.get_bus_index("Music"); var duck := -5.0 if _vp.playing and said.begins_with("v_butler") else 0.0; AudioServer.set_bus_volume_db(mi, lerpf(AudioServer.get_bus_volume_db(mi), linear_to_db(max(vol_music * 0.7, 0.0001)) + duck, 1 - exp(-dt * 6)))
	if _vq.is_empty(): return
	_vq[0][1] -= dt
	if _vq[0][1] <= 0 and (not _vp.playing or not said.begins_with("v_butler")):
		var q: Array = _vq.pop_front(); var s := stream(q[0])
		if s:
			said = q[0]; _vp.stream = s; _vp.volume_db = q[2]; _vp.play(); spoke.emit(q[0])
