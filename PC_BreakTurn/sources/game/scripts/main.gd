extends Node3D
# loading, menu with the aircraft on show, fight, pause, result
var world: World
var battle: Battle
var cam: Cam
var hud: Hud
var menu: Menu
var stage: Node3D             # the aircraft in the menu
var state := "menu"           # menu, load, fight, pause, end
var _wkey := ""
var _cover: ColorRect
var _shown := ""
var _model: Node3D
var _scam: Camera3D
var dyn := 1.0
var _dt_avg := 0.016
var _dy := 0.0
var _bench := 0.0

func _ready() -> void:
	G.main = self; process_mode = Node.PROCESS_MODE_ALWAYS; menu = Menu.new(); add_child(menu); hud = Hud.new(); add_child(hud); hud.visible = false
	_cover = ColorRect.new(); _cover.color = Color(0.03, 0.05, 0.07); _cover.set_anchors_preset(Control.PRESET_FULL_RECT); _cover.visible = false; menu.add_child(_cover)
	if G.quality < 0: G.quality = {RenderingDevice.DEVICE_TYPE_DISCRETE_GPU: 2, RenderingDevice.DEVICE_TYPE_INTEGRATED_GPU: 1}.get(RenderingServer.get_video_adapter_type(), 1)
	_stage(); apply_gfx()
	if G.args.has("shot") or G.args.has("test"): add_child((load("res://dev/bot.gd") as GDScript).new()); return
	menu.title_page(); G.music("menu"); await G.first_window(); G.first_window(1)

# ---------- the aircraft on show
func _stage() -> void:
	stage = Node3D.new(); stage.position = Vector3(0, -5000, 0); add_child(stage); var we := WorldEnvironment.new(); var e := Environment.new(); e.background_mode = Environment.BG_SKY; var s := Sky.new(); var m := ShaderMaterial.new(); m.shader = load("res://shaders/sky.gdshader")
	for q in [["top", Color(0.03, 0.09, 0.20)], ["mid", Color(0.10, 0.24, 0.40)], ["hor", Color(0.24, 0.36, 0.46)], ["sun", Color(1.0, 0.8, 0.55)], ["sdir", Vector3(-0.6, 0.35, 0.7)], ["cirrus", 0.8], ["noise", load("res://assets/tex/detail.png")]]: m.set_shader_parameter(q[0], q[1])
	s.sky_material = m; s.radiance_size = Sky.RADIANCE_SIZE_64; e.sky = s; e.ambient_light_source = Environment.AMBIENT_SOURCE_SKY; e.ambient_light_energy = 1.5; e.tonemap_mode = Environment.TONE_MAPPER_FILMIC; we.environment = e; we.name = "Env"; stage.add_child(we)
	var k := DirectionalLight3D.new(); k.rotation_degrees = Vector3(-38, -40, 0); k.light_color = Color(1, 0.93, 0.82); k.light_energy = 1.25; k.shadow_enabled = true; k.directional_shadow_max_distance = 60; stage.add_child(k); var r := DirectionalLight3D.new(); r.rotation_degrees = Vector3(20, 150, 0); r.light_color = Color(0.6, 0.75, 1.0); r.light_energy = 0.5; stage.add_child(r)
	_model = Node3D.new(); stage.add_child(_model); _scam = Camera3D.new(); _scam.fov = 38; _scam.far = 500; stage.add_child(_scam); _scam.current = true
func show_craft() -> void:
	_stage_on(true); var d: Dictionary = Data.P[G.nation][G.craft[G.nation]]
	if _shown == d.id: return
	_shown = d.id
	for c in _model.get_children(): c.queue_free()
	var b := MeshInstance3D.new(); b.mesh = Plane3._mesh(d.id); b.rotation.y = PI; var m := ShaderMaterial.new(); m.shader = load("res://shaders/paint.gdshader"); m.set_shader_parameter("a", load("res://assets/models/%s_a.png" % d.id)); m.set_shader_parameter("orm", load("res://assets/models/%s_orm.png" % d.id)); b.material_override = m; _model.add_child(b); var M := Data.meta(d.id)
	for x in M.props: var q := MeshInstance3D.new(); var qm := QuadMesh.new(); qm.size = Vector2.ONE * float(x[3]) * 2; q.mesh = qm; q.position = Data.v3(x); var pm := ShaderMaterial.new(); pm.shader = load("res://shaders/prop.gdshader"); pm.set_shader_parameter("blades", float(x[4])); q.material_override = pm; q.set_meta("prop", pm); _model.add_child(q)
	var s := maxf(M.span, M.length * 1.15); _scam.position = Vector3(-s * 0.40, s * 0.34, s * 1.75); _scam.look_at_from_position(stage.position + _scam.position, stage.position + Vector3(-s * 0.40, s * 0.02, 0))
func _stage_on(on: bool) -> void:
	stage.visible = on
	if on: _scam.current = true
	for c in stage.get_children(): if c is DirectionalLight3D: c.visible = on

# ---------- flow
func start() -> void:
	state = "load"; menu.close(); hud.visible = false; get_tree().paused = false; _cover.visible = true
	for c in _cover.get_children(): c.queue_free()
	var l := menu.label(World.PLACES[G.place][1 if G.de else 2], 46, Hud.CREAM, Menu.FT); l.set_anchors_preset(Control.PRESET_FULL_RECT); l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; _cover.add_child(l); var t := menu.label(G.T("Motoren an …", "Engines on …"), 22, Hud.AMBER); t.set_anchors_preset(Control.PRESET_FULL_RECT); t.offset_top = 90; t.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; t.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; _cover.add_child(t)
	G.battle_music(); await get_tree().process_frame; await get_tree().process_frame
	if battle: battle.queue_free(); battle = null
	if cam: cam.queue_free(); cam = null
	var key := "%d %d %d" % [G.place, G.hour, G.quality]
	if key != _wkey:
		if world: world.queue_free(); await get_tree().process_frame
		_stage_env(false); world = World.new(); add_child(world); world.build(G.place, G.hour); world.quality(); G.world = world; _wkey = key
	else: _stage_env(false); world.visible = true
	_stage_on(false); battle = Battle.new(); world.add_child(battle); battle.setup(world); cam = Cam.new(); cam.battle = battle; world.add_child(cam); cam.current = true; cam.attach(battle.player); hud.start(battle, cam); world.follow(battle.player.position, 0.0); cam.follow(0.016)
	await get_tree().process_frame; _cover.visible = false; hud.visible = true; state = "fight"
	if not _testing(): Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
func _testing() -> bool: return G.args.has("shot") or G.args.has("test")
var _senv: Environment
func _stage_env(on: bool) -> void:      # only one environment may be active
	var w: WorldEnvironment = stage.get_node("Env")
	if _senv == null: _senv = w.environment
	w.environment = _senv if on else null
func to_menu(choose: bool) -> void:
	state = "menu"; get_tree().paused = false; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; hud.visible = false; hud.battle = null
	if battle: battle.queue_free(); battle = null
	if cam: cam.queue_free(); cam = null
	if world: world.queue_free(); world = null; _wkey = ""
	_stage_env(true); _stage_on(true); G.music("menu")
	if choose: menu.setup()
	else: menu.title_page()
func pause() -> void:
	if state != "fight": return
	state = "pause"; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; _quiet(true); menu.pause_page()
func unpause() -> void:
	if state != "pause": return
	menu.close(); state = "fight"; _quiet(false)
	if not _testing(): Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
func _quiet(q: bool) -> void: AudioServer.set_bus_mute(AudioServer.get_bus_index("World"), q)
func view_changed() -> void: if cam and cam.pit: cam.set_view(G.view == 1)
func _unhandled_input(e: InputEvent) -> void:
	if e.is_action_pressed("pause") and state == "fight": pause(); get_viewport().set_input_as_handled()
func _notification(w: int) -> void: if w == NOTIFICATION_APPLICATION_FOCUS_OUT and state == "fight" and not _testing(): pause()

func _process(dt: float) -> void:
	if state == "menu" and menu.page == "setup":
		_model.rotation.y += dt * 0.35; _model.rotation.z = sin(Time.get_ticks_msec() * 0.0006) * 0.10
		for c in _model.get_children(): if c.has_meta("prop"): c.get_meta("prop").set_shader_parameter("spin", Time.get_ticks_msec() * 0.031)
	if state == "fight" or state == "end": tick(dt)
	_adapt(dt)
func tick(dt: float) -> void:
	dt = minf(dt, 0.1); var n := maxi(1, ceili(dt / 0.0201)); var h := dt / n
	if state == "fight": cam.control(dt)
	elif battle.player.alive: battle.player.trigger = false; battle.player.thr = 0; battle.player.aim = Pilot.guard(battle.player, (Vector3(battle.player.fwd().x, 0.05, battle.player.fwd().z)).normalized(), battle)
	for i in n:
		if state == "fight": cam.assist()
		battle.step(h)
	cam.follow(dt); world.follow(cam.position, dt)
	for p in battle.planes: p.draw(dt)
	battle.fx.draw(dt); hud.update(dt); G.loop("wind", -16.0 + 14.0 * clampf(battle.player.speed / battle.player.vmax - 0.5, 0, 0.7) if battle.player.alive and cam.cockpit else -26.0)
	if battle.over != "" and state == "fight" and battle.over_t > (4.5 if battle.over == "won" else 3.5):
		state = "end"; Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; hud.visible = false; G.music("menu", 3.0); menu.end_page(battle)

# ---------- picture quality
func apply_gfx() -> void:
	dyn = 1.0; _scale(); get_viewport().msaa_3d = [Viewport.MSAA_DISABLED, Viewport.MSAA_2X, Viewport.MSAA_4X, Viewport.MSAA_4X][G.quality]
	if world: world.quality()
func _scale() -> void:
	var s: float = G.res_scale if G.res_scale > 0 else dyn * [0.77, 1.0, 1.0, 1.0][G.quality]; get_viewport().scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR if G.is_gl() or s >= 0.99 else Viewport.SCALING_3D_MODE_FSR; get_viewport().scaling_3d_scale = s
func _adapt(dt: float) -> void:      # automatic resolution: down below 48 pictures per second, up again above 57
	_awake(not state in ["menu", "pause"])
	if G.res_scale > 0 or state != "fight" or _testing(): return
	_dt_avg = lerpf(_dt_avg, dt, 0.04); _dy += dt
	if _dy < 1.5: return
	var f := 1.0 / maxf(_dt_avg, 0.001)
	if f < 48 and dyn > 0.55: dyn = maxf(0.55, dyn - 0.1); _dy = 0; _scale()
	elif f > 57.5 and dyn < 1.0 and _dy > 6.0: dyn = minf(1.0, dyn + 0.05); _dy = 0; _scale()
# the screen saver stays away during the flight and may come in the start menu and in the pause
var _kept := false
func _awake(on: bool) -> void:
	if on != _kept: _kept = on; DisplayServer.screen_set_keep_on(on)
