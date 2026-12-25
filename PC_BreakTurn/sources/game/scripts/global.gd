extends Node
# settings, texts in two languages, sounds, input map
var CFG := _cfg_path()      # settings; portable version: next to the program
var de := false             # English only; the German texts stay in the code for later
var quality := -1            # 0 low, 1 medium, 2 high, 3 ultra; -1 = not chosen yet
var res_scale := 0.0         # 0 = automatic
var vol_music := 0.7
var vol_sfx := 0.9
var sens := 1.0
var invert := false
var fullscreen := true
var vsync := true
var show_fps := false
var level := 1              # 0 easy, 1 normal, 2 hard, 3 ace
var nation := "de"
var against := "uk"
var craft := {"de": 0, "uk": 0, "us": 0, "jp": 0, "ru": 0}
var foe := -1               # type of the enemies, -1 = mixed
var enemies := 5
var wings := 3
var place := 0              # landscape
var hour := 1               # 0 morning, 1 noon, 2 evening, 3 overcast
var view := 0               # 0 chase camera, 1 cockpit
var assist := true          # pulls up before the ground
var voices := true
var renderer := ""           # chosen in the settings: "gl" = OpenGL, "vk" = Vulkan; empty = as in project.godot (Linux OpenGL, others Vulkan)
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

func T(d: String, e: String) -> String: return d if de else e

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for a in OS.get_cmdline_user_args():
		var kv := a.trim_prefix("--").split("=")
		args[kv[0]] = kv[1] if kv.size() > 1 else "1"
	load_cfg(); _fix()
	if args.has("lang"): de = args["lang"] == "de"
	if args.has("quality"): quality = int(args["quality"])
	if args.has("scale"): res_scale = float(args["scale"])
	_buses(); _inputs()
	if (renderer == "gl" and not is_gl() or renderer == "vk" and is_gl()) and not args.has("shot") and not args.has("test") and not args.has("again"): relaunch(renderer == "gl"); return
	for i in 2:
		var m := AudioStreamPlayer.new(); m.bus = "Music"; m.volume_db = -60; add_child(m); _music[i] = m
	for i in 10:
		var p := AudioStreamPlayer.new(); p.bus = "SFX"; add_child(p); _pool2.append(p)

func _buses() -> void:
	for n in ["Music", "SFX", "World"]:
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

func _inputs() -> void:
	_axis("st_l", JOY_AXIS_LEFT_X, -1); _axis("st_r", JOY_AXIS_LEFT_X, 1); _axis("st_u", JOY_AXIS_LEFT_Y, -1); _axis("st_d", JOY_AXIS_LEFT_Y, 1)
	_key("st_l", [KEY_LEFT]); _key("st_r", [KEY_RIGHT]); _key("st_u", [KEY_UP]); _key("st_d", [KEY_DOWN])
	_axis("lk_l", JOY_AXIS_RIGHT_X, -1); _axis("lk_r", JOY_AXIS_RIGHT_X, 1); _axis("lk_u", JOY_AXIS_RIGHT_Y, -1); _axis("lk_d", JOY_AXIS_RIGHT_Y, 1)
	_key("boost", [KEY_W, KEY_SHIFT], [JOY_BUTTON_A])
	_key("brake", [KEY_S, KEY_CTRL], [JOY_BUTTON_B])
	_key("roll_l", [KEY_A], [JOY_BUTTON_LEFT_SHOULDER])
	_key("roll_r", [KEY_D], [JOY_BUTTON_RIGHT_SHOULDER])
	_key("fire", [KEY_SPACE], [], [MOUSE_BUTTON_LEFT]); _axis("fire", JOY_AXIS_TRIGGER_RIGHT, 1)
	_key("rocket", [KEY_F], [], [MOUSE_BUTTON_RIGHT]); _axis("rocket", JOY_AXIS_TRIGGER_LEFT, 1)
	_key("target", [KEY_T, KEY_TAB], [JOY_BUTTON_Y])
	_key("track", [KEY_E], [JOY_BUTTON_X], [MOUSE_BUTTON_MIDDLE])
	_key("view", [KEY_V, KEY_C], [JOY_BUTTON_RIGHT_STICK])
	_key("back", [KEY_R], [JOY_BUTTON_LEFT_STICK])
	_key("cover", [KEY_1, KEY_G], [JOY_BUTTON_DPAD_DOWN])
	_key("attack", [KEY_2, KEY_H], [JOY_BUTTON_DPAD_UP])
	_key("pause", [KEY_ESCAPE, KEY_P], [JOY_BUTTON_START])
	for q in [["ui_accept", JOY_BUTTON_A], ["ui_cancel", JOY_BUTTON_B]]:
		var has := InputMap.action_get_events(q[0]).any(func(e: InputEvent) -> bool: return e is InputEventJoypadButton and e.button_index == q[1])
		if not has: _key(q[0], [], [q[1]])
	_key("fps", [KEY_F3]); _key("full", [KEY_F11])

func _input(e: InputEvent) -> void:
	if e is InputEventJoypadButton or (e is InputEventJoypadMotion and absf(e.axis_value) > 0.4): pad = true
	elif e is InputEventKey or e is InputEventMouseButton: pad = false
	if e.is_action_pressed("fps"): show_fps = not show_fps
	if e.is_action_pressed("full"): fullscreen = not fullscreen; window(); save_cfg(); if main: main.menu.refresh()

func is_gl() -> bool: return RenderingServer.get_current_rendering_method() == "gl_compatibility"
func switch_renderer() -> void: renderer = "vk" if is_gl() else "gl"; save_cfg(); relaunch(not is_gl())
func relaunch(gl: bool) -> void:
	var a := PackedStringArray(["--rendering-method", "gl_compatibility" if gl else "forward_plus"])
	if not OS.has_feature("template"): a.append_array(["--path", ProjectSettings.globalize_path("res://")])
	a.append_array(["--", "--again"]); OS.create_process(OS.get_executable_path(), a)      # again: whatever comes up now is taken; get_tree().quit()

func key(a: String) -> String:
	var k := {"fire": ["Linke Maustaste", "RT"] if de else ["left mouse button", "RT"], "rocket": ["Rechte Maustaste", "LT"] if de else ["right mouse button", "LT"], "boost": ["W", "A"], "brake": ["S", "B"], "roll": ["A / D", "LB / RB"], "target": ["T", "Y"], "track": ["E", "X"], "view": ["V", "RS"], "cover": ["1", "D-Pad ↓"], "attack": ["2", "D-Pad ↑"], "pause": ["Esc", "Start"]}
	return k[a][1 if pad else 0]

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
		var p := d.path_join("BreakTurn-Data")
		if DirAccess.make_dir_recursive_absolute(p) == OK: return p.path_join("settings.cfg")
	return "user://settings.cfg"
func load_cfg() -> void:
	var c := ConfigFile.new()
	if c.load(CFG) != OK: return
	for k in ["quality", "res_scale", "vol_music", "vol_sfx", "sens", "invert", "fullscreen", "vsync", "renderer", "show_fps", "level", "nation", "against", "craft", "foe", "enemies", "wings", "place", "hour", "view", "assist", "voices"]: set(k, c.get_value("s", k, get(k)))
func _fix() -> void:      # settings of an older version know fewer nations
	for n: String in Data.NATIONS: if not craft.has(n): craft[n] = 0
	if against == nation or not against in Data.NATIONS: against = Data.nstep(nation, 1)
func save_cfg() -> void:
	if args.has("test") or args.has("shot"): return
	var c := ConfigFile.new()
	for k in ["quality", "res_scale", "vol_music", "vol_sfx", "sens", "invert", "fullscreen", "vsync", "renderer", "show_fps", "level", "nation", "against", "craft", "foe", "enemies", "wings", "place", "hour", "view", "assist", "voices"]: c.set_value("s", k, get(k))
	c.save(CFG)

# ---------- sound ----------
func stream(n: String) -> AudioStream:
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
	for p in _pool3: if is_instance_valid(p) and not p.playing: q = p; break
	if q == null:
		if _pool3.size() > 24: return
		q = AudioStreamPlayer3D.new(); q.bus = "World"; world.add_child(q); _pool3.append(q)
	q.stream = s; q.volume_db = vol; q.pitch_scale = pitch; q.max_distance = dist; q.unit_size = dist * 0.18; q.global_position = pos; q.play()
func reset_world() -> void: _pool3.clear(); _loops.clear()
func music(n: String, fade := 2.0) -> void:
	if n == _song: return
	_song = n; var old: AudioStreamPlayer = _music[_mi]; _mi = 1 - _mi; var nw: AudioStreamPlayer = _music[_mi]
	var s := stream(n) if n != "" else null
	if s is AudioStreamOggVorbis: s.loop = not n.begins_with("b")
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

# four battle pieces in random order, never the same twice in a row
func battle_music() -> void:
	if _list.is_empty():
		_list = ["b1", "b2", "b3", "b4"]; _list.shuffle()
		if _list[0] == _song: _list.reverse()
	music(_list.pop_front(), 1.0)
func _process(_dt: float) -> void:
	if _song.begins_with("b") and _music[_mi] and _music[_mi].stream and _music[_mi].get_playback_position() > _music[_mi].stream.get_length() - 2.5: battle_music()
