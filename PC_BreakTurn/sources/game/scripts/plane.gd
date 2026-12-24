class_name Plane3 extends Node3D
# one aircraft: arcade flight model, guns, damage, picture
var D: Dictionary
var M: Dictionary
var battle: Battle
var team := 0                 # 0 = the player's side
var human := false
var pilot: Pilot
var q := Basis()              # attitude, -z is forward
var vel := Vector3()
var speed := 0.0
var vmax := 0.0
var aim := Vector3.FORWARD    # where the pilot wants to go
var thr := 0.0                # -1 brake, 0 cruise, 1 full power
var stick_roll := 0.0         # rolling by hand
var trigger := false
var hp := 100.0
var heat := 0.0
var hot := false
var boost := 1.0
var rockets := 0
var rk_wait := 0.0
var alive := true
var gone := false             # wreck removed
var w := Vector3()            # angular speeds: pitch, yaw, roll
var load_g := 0.0             # how hard it turns, 0 to 1
var dodge := 0.0
var dodge_dir := 1.0
var dodge_cd := 0.0
var hurt_t := 99.0            # time since the last hit
var last_foe: Plane3
var lead_w := Vector3()       # mouse: how fast the aim itself moves, so that the guns do not trail behind it
var agile := 1.0              # computer pilots do not use the full turn rate on the lower levels
var kills := 0
var _shot := 0.0
var _die := 0.0
var _spin := Vector3()
var _chute := false
var vis: Node3D
var body: MeshInstance3D
var mat: ShaderMaterial
var glass: ShaderMaterial          # canopy, not drawn from the cockpit
var props: Array = []
var prop_a := 0.0
var flash: Array = []
var _fl := 0.0
var _pw := 0.0
var jets: Array = []
var smoke: GPUParticles3D
var fire: GPUParticles3D
var trails: Array = []
var snd: AudioStreamPlayer3D
var gun_snd: AudioStreamPlayer3D
var _burst := 0.0
var _scream := false
var rear_t := 0.0

static var _blade := {}
func setup(b: Battle, d: Dictionary, t: int, p: Vector3, dir: Vector3) -> void:
	battle = b; D = d; M = Data.meta(d.id); team = t; position = p; q = Basis.looking_at(dir, Vector3.UP); aim = dir; vmax = d.v * Data.KMH; speed = vmax * 0.8; vel = dir * speed; hp = d.hp; rockets = d.rk
	vis = Node3D.new(); vis.scale = Vector3.ONE * Data.SIZE; add_child(vis); body = MeshInstance3D.new(); body.mesh = _mesh(d.id); body.rotation.y = PI; vis.add_child(body); mat = ShaderMaterial.new(); mat.shader = load("res://shaders/paint.gdshader"); mat.set_shader_parameter("a", load("res://assets/models/%s_a.png" % d.id)); mat.set_shader_parameter("orm", load("res://assets/models/%s_orm.png" % d.id)); body.set_surface_override_material(0, mat); glass = mat.duplicate(); body.set_surface_override_material(1, glass)
	var oa := PackedVector4Array(); var ob := PackedVector2Array()
	for x in M.open: oa.append(Vector4(x[0], x[1], x[2], x[3])); ob.append(Vector2(x[4], x[5]))
	mat.set_shader_parameter("oa", oa); mat.set_shader_parameter("ob", ob)
	for x in M.props:
		var h := Node3D.new(); h.position = Data.v3(x); vis.add_child(h); var disc := MeshInstance3D.new(); var qm := QuadMesh.new(); qm.size = Vector2.ONE * float(x[3]) * 2.0; disc.mesh = qm; var pm := ShaderMaterial.new(); pm.shader = load("res://shaders/prop.gdshader"); pm.set_shader_parameter("blades", float(x[4])); disc.material_override = pm; disc.position.z = -0.02; disc.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; h.add_child(disc); props.append(pm)
	for x in M.guns:
		var m := MeshInstance3D.new(); m.mesh = Fx.flash_mesh(); m.position = Data.v3(x) + Vector3(0, 0, -0.35); m.visible = false; m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; vis.add_child(m); flash.append(m)
	for x in M.jets:
		var m := MeshInstance3D.new(); m.mesh = Fx.jet_mesh(d.snd == "rocket"); m.position = Data.v3(x); m.scale = Vector3(x[3], x[3], x[3] * (9.0 if d.snd == "rocket" else 4.0)); m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; vis.add_child(m); jets.append(m)
	for x in M.tips: trails.append(Trail.new(battle.fx, Data.v3(x) * Data.SIZE, 0.10, 26, Color(1, 1, 1, 0.42)))
	if d.snd == "rocket": trails.append(Trail.new(battle.fx, Data.v3(M.jets[0]) * Data.SIZE, 0.9, 60, Color(1, 1, 1, 0.6)))
	snd = AudioStreamPlayer3D.new(); snd.stream = _loop(d.snd); snd.bus = "World"; snd.unit_size = 26.0; snd.max_distance = 1400.0; snd.volume_db = -3.0; snd.attenuation_filter_cutoff_hz = 9000; snd.doppler_tracking = AudioStreamPlayer3D.DOPPLER_TRACKING_IDLE_STEP; add_child(snd); snd.play(randf() * 3.0)
	gun_snd = AudioStreamPlayer3D.new(); gun_snd.stream = _loop("mgloop" if d.gun == "mg" else "canloop"); gun_snd.bus = "World"; gun_snd.unit_size = 34.0; gun_snd.max_distance = 1600.0; add_child(gun_snd)
	if D.has("rear") or M.has("rear"): rear_t = 1.0
	basis = q
func inside(on: bool) -> void: mat.set_shader_parameter("inside", 1.0 if on else 0.0); glass.set_shader_parameter("inside", 2.0 if on else 0.0)
static func _mesh(id: String) -> Mesh:
	var s: PackedScene = load("res://assets/models/%s.glb" % id); var n := s.instantiate(); var m: Mesh = n.find_children("*", "MeshInstance3D", true, false)[0].mesh if not n is MeshInstance3D else n.mesh; n.free(); return m
static func _loop(n: String) -> AudioStream:
	var s := G.stream(n)
	if s is AudioStreamOggVorbis: s.loop = true
	return s

func fwd() -> Vector3: return -q.z
func gun_pos() -> Vector3: return position + q * (Vector3(0, 0, -3.0) * Data.SIZE)

func step(h: float) -> void:
	hurt_t += h; dodge_cd = maxf(0, dodge_cd - h)
	if not alive: _fall(h); return
	# ---- steering towards the aim: bank into the turn, then pull
	var a := q.transposed() * aim; var ang := acos(clampf(-a.z, -1, 1)); var vr := speed / vmax
	var eff := smoothstep(0.22, 0.52, vr) * lerpf(1.0, 0.72, smoothstep(0.75, 1.25, vr)); var tr: float = deg_to_rad(D.turn) * eff * agile
	var up := atan2(a.y, maxf(-a.z, 0.001)) if a.z < 0 else signf(a.y if absf(a.y) > 0.02 else 1.0) * PI * 0.5; var side := atan2(a.x, maxf(-a.z, 0.001)) if a.z < 0 else signf(a.x) * PI * 0.5
	var inf := smoothstep(0.05, 0.30, ang); var level := clampf(q.x.y * 1.3, -1, 1)              # right wing up -> roll right
	if q.y.y < 0 and absf(q.x.y) < 0.25: level = 1.0 if q.x.y >= 0 else -1.0
	var bank := clampf(a.x * 3.2, -1, 1) if a.z < 0 else (signf(a.x) if absf(a.x) > 0.02 else 1.0)
	if a.y > 0.25 and absf(a.x) < 0.12: bank *= 0.4
	var ro := lerpf(level * (1.0 - 0.75 * smoothstep(0.80, 0.98, absf(q.z.y))), bank, inf); var rr: float = deg_to_rad(D.roll) * lerpf(0.55, 1.0, smoothstep(0.3, 0.6, vr))
	if absf(stick_roll) > 0.05: ro = stick_roll
	var tx := clampf(up * 4.5, -0.55, 1.0) * tr; var ty := clampf(-side * 3.0, -1, 1) * tr * 0.38; var tz := -ro * rr
	if human and ang < 0.6: var fw := q.transposed() * lead_w; var nr := 1.0 - smoothstep(0.35, 0.6, ang); tx = clampf(tx + fw.x * nr, -0.55 * tr, tr); ty = clampf(ty + fw.y * nr, -0.38 * tr, 0.38 * tr)
	if dodge > 0:
		dodge -= h; tz = -dodge_dir * deg_to_rad(430.0); tx *= 0.6; position += _dside * 62.0 * sin(clampf(dodge / 0.85, 0, 1) * PI) * h
	w.x = lerpf(w.x, tx, 1 - exp(-h * 5.5)); w.y = lerpf(w.y, ty, 1 - exp(-h * 4.0)); w.z = lerpf(w.z, tz, 1 - exp(-h * (7.0 if dodge <= 0 else 14.0)))
	q = (q * Basis(Vector3.RIGHT, w.x * h) * Basis(Vector3.UP, w.y * h) * Basis(Vector3.BACK, w.z * h)).orthonormalized(); load_g = lerpf(load_g, absf(w.x) / deg_to_rad(D.turn), 1 - exp(-h * 6))
	# ---- speed: engine, gravity, loss in turns
	var want := vmax * (0.76 if thr >= 0 else lerpf(0.76, 0.46, -thr))
	if thr > 0.05:
		if boost > 0.0: want = vmax * lerpf(0.76, 1.12, thr); boost = maxf(0, boost - h * thr / 9.0)
		else: want = vmax * lerpf(0.76, 0.95, thr)
	else: boost = minf(1.0, boost + h / 14.0)
	speed += (want - speed) * 0.42 * D.acc * h; var f := fwd(); speed -= f.y * 13.5 * h * lerpf(1.0, 0.62, clampf((D.acc - 0.8) / 0.9, 0, 1)); speed -= speed * load_g * load_g * 0.085 * h
	if position.y > 3600: speed -= (position.y - 3600) * 0.03 * h; aim = (aim + Vector3.DOWN * 0.6).normalized() if position.y > 4200 else aim
	speed = clampf(speed, vmax * 0.24, vmax * 1.45); vel = f * speed + Vector3.DOWN * maxf(0, 0.42 - vr) * 60.0; position += vel * h; basis = q
	# ---- guns
	if hot and heat < 0.35: hot = false
	if trigger and not hot:
		heat += h / D.cool
		if heat >= 1.0: hot = true; heat = 1.0
		_shot += h * D.rof; _burst = 0.13
		while _shot >= 1.0: _shot -= 1.0; battle.fire(self); _fl = 0.045
	else: heat = maxf(0, heat - h / 3.4)
	rk_wait = maxf(0, rk_wait - h)
	if rockets < D.rk:
		_reload += h
		if _reload > 26.0: _reload = 0; rockets = D.rk
	if human and G.level < 2 and hurt_t > 9.0 and hp < D.hp * 0.65: hp += h * D.hp * 0.025
	if M.has("rear"): _rear(h)
	if position.y < battle.world.ground(position.x, position.z) + 4.0: battle.crash(self)
var _dside := Vector3()
var _reload := 0.0
func roll_away(dir: float) -> void:
	if dodge_cd > 0 or not alive: return
	dodge = 0.85; dodge_dir = dir; dodge_cd = 3.2; var r := aim.cross(Vector3.UP); _dside = (r.normalized() if r.length() > 0.1 else q.x) * dir
	if human: G.sfx("whoosh", -6, randf_range(0.9, 1.1))
func _rear(h: float) -> void:      # the gunner looks after himself
	rear_t -= h
	if rear_t > 0: return
	rear_t = 0.3
	for e in battle.planes:
		if e.team == team or not e.alive: continue
		var d := e.position - position
		if d.length_squared() < 230400 and d.normalized().dot(q.z) > 0.72 and d.normalized().dot(q.y) > -0.15:
			if randf() < 0.8: battle.rear_fire(self, e)
			rear_t = 0.13 if randf() < 0.85 else 1.6
			return

func hit(dm: float, by: Plane3, at: Vector3) -> void:
	if not alive: return
	hp -= dm; hurt_t = 0; last_foe = by
	if pilot: pilot.on_hit(by)
	if hp <= 0: battle.down(self, by)
	elif hp < D.hp * 0.55 and smoke == null: smoke = battle.fx.trail_smoke(self, false)
	if alive and hp < D.hp * 0.25 and fire == null: fire = battle.fx.trail_smoke(self, true)
func die(boom: bool) -> void:
	alive = false; trigger = false; _die = 0; hp = 0
	if boom: gone = true; _clear(); return
	if smoke == null: smoke = battle.fx.trail_smoke(self, false)
	if fire == null: fire = battle.fx.trail_smoke(self, true)
	_spin = Vector3(randf_range(-0.5, 0.1), randf_range(-0.4, 0.4), randf_range(1.6, 4.2) * (1 if randf() < 0.5 else -1)); mat.set_shader_parameter("burn", 0.55); glass.set_shader_parameter("burn", 0.55); battle.fx.sfx_scream(self)
func _fall(h: float) -> void:
	if gone: return
	_die += h; w = w.lerp(_spin, 1 - exp(-h * 1.5)); q = (q * Basis(Vector3.RIGHT, w.x * h) * Basis(Vector3.BACK, w.z * h)).orthonormalized()
	var f := fwd(); var d := f.lerp(Vector3.DOWN, clampf(_die * 0.35, 0, 0.9)).normalized(); speed = minf(speed + 14 * h, vmax * 1.3); vel = vel.lerp(d * speed, 1 - exp(-h * 1.3)); position += vel * h
	if _die > 0.6 and f.y > -0.85: q = q.rotated(f.cross(Vector3.DOWN).normalized(), 0.55 * h).orthonormalized()      # the nose drops
	basis = q
	if not _chute and _die > 1.0:
		_chute = true
		if randf() < 0.65: battle.fx.parachute(position, vel)
	if position.y < battle.world.ground(position.x, position.z) + 3.0: battle.impact(self); gone = true; _clear()
	elif _die > 14.0: battle.fx.explode(position, 1.0); gone = true; _clear()
func _clear() -> void:
	visible = false; snd.stop(); gun_snd.stop()
	for s in [smoke, fire]: if s: battle.fx.release(s)
	smoke = null; fire = null

func draw(dt: float) -> void:      # once per picture
	if gone:
		for t in trails: t.step(dt, transform, 0.0)
		return
	prop_a += dt * (31.0 if alive else 9.0)
	for p in props: p.set_shader_parameter("spin", prop_a)
	_fl -= dt; var on := _fl > 0
	for i in flash.size(): flash[i].visible = on and (i + Engine.get_process_frames()) % 2 == 0; flash[i].rotation.z = prop_a * 7.0 + i
	var pw := maxf(thr, 0) if boost > 0 else 0.0; _pw = lerpf(_pw, pw, 1 - exp(-dt * 6))
	for j in jets: j.visible = alive; j.scale.z = j.scale.x * ((1.1 + 5.0 * _pw) if D.snd == "jet" else (6.5 + 4.5 * _pw)) * randf_range(0.9, 1.08)
	var g := smoothstep(0.62, 0.95, load_g) * smoothstep(0.4, 0.7, speed / vmax)
	for i in trails.size(): trails[i].step(dt, transform, (g if i < 2 else 0.8) if alive else 0.0)
	_burst -= dt; var sh := _burst > 0
	if sh != gun_snd.playing:
		if sh: gun_snd.play(randf() * 0.5)
		else: gun_snd.stop(); battle.fx.tail_shot(self)
	snd.pitch_scale = clampf(0.78 + 0.34 * speed / vmax + 0.10 * maxf(thr, 0), 0.6, 1.5)

# one ribbon behind a wing tip or a rocket engine
class Trail:
	var n: MeshInstance3D; var im := ImmediateMesh.new(); var o: Vector3; var wid: float; var cnt: int; var col: Color; var pts: Array = []; var t := 0.0; var idle := true
	func _init(fx: Node3D, off: Vector3, w_: float, c: int, k: Color) -> void: o = off; wid = w_; cnt = c; col = k; n = MeshInstance3D.new(); n.mesh = im; n.material_override = Fx.ribbon_mat(); n.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; n.custom_aabb = AABB(Vector3(-1e5, -1e5, -1e5), Vector3(2e5, 2e5, 2e5)); fx.add_child(n)
	func step(dt: float, tr: Transform3D, s: float) -> void:
		t -= dt; var p := tr * o
		for q_ in pts: q_[1] -= dt * (0.62 if cnt < 40 else 0.25)
		while not pts.is_empty() and pts[0][1] <= 0: pts.pop_front()
		if s > 0.02:
			if t <= 0: t = 0.05; pts.append([p, s, tr.basis.x])
			elif not pts.is_empty(): pts[-1][0] = p
		elif pts.is_empty():
			if not idle: im.clear_surfaces(); idle = true
			return
		while pts.size() > cnt: pts.pop_front()
		im.clear_surfaces(); idle = false
		if pts.size() < 2: return
		var cam := n.get_viewport().get_camera_3d()
		if cam == null: return
		var e := cam.global_position; im.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
		for i in pts.size():
			var a: Vector3 = pts[i][0]; var b: Vector3 = pts[mini(i + 1, pts.size() - 1)][0] if i < pts.size() - 1 else a + (a - (pts[i - 1][0] as Vector3)); var s_ := (b - a).cross(e - a).normalized() * wid * (0.4 + 1.3 * (1.0 - float(i) / pts.size())) * maxf(1.0, (e - a).length() * 0.010); var k := Color(col.r, col.g, col.b, col.a * clampf(pts[i][1], 0, 1) * (0.0 if i == 0 else 1.0))
			im.surface_set_color(k); im.surface_add_vertex(a - s_); im.surface_set_color(k); im.surface_add_vertex(a + s_)
		im.surface_end()
