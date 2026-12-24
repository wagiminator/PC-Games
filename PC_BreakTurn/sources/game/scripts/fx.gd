class_name Fx extends Node3D
# smoke, fire, explosions, tracers, splinters, parachutes, sounds in the air
var battle: Battle
var tr: MultiMeshInstance3D
var _boom: Array = []         # [node, age, length]
var _spark: Array = []
var _si := 0
var _dust: Array = []
var _di := 0
var _bits: Array = []         # [node, vel, spin, life, owner of smoke]
var _ch: Array = []           # parachutes
var _pl: Array[AudioStreamPlayer3D] = []
var _rad: AudioStreamPlayer
var _puff: Texture2D
static var _fm: ArrayMesh
static var _jm := {}
static var _rm: StandardMaterial3D
static var _bm: Shader

static func flash_mesh() -> Mesh:
	if _fm: return _fm
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for k in 3:      # three crossed tongues of flame
		var a := PI * k / 3.0; var r := Vector3(cos(a), sin(a), 0) * 0.13
		for t in [[-r, r, Vector3(0, 0, -1.25)], [r, -r, Vector3(0, 0, 0.12)]]:
			for i in 3: st.set_color(Color(1, 0.75, 0.35) if i < 2 else Color(0.25, 0.08, 0.0)); st.add_vertex(t[i])
	var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; m.vertex_color_use_as_albedo = true; m.cull_mode = BaseMaterial3D.CULL_DISABLED; m.albedo_color = Color(2.4, 2.4, 2.4); st.set_material(m); _fm = st.commit(); return _fm
static func jet_mesh(rocket: bool) -> Mesh:      # a flame behind the engine that fades out softly, length 1, radius 1; a glow in the nozzle
	if _jm.has(rocket): return _jm[rocket]
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES); var N := 16
	var prof: Array = [[0.0, 0.62, Color(1.0, 0.66, 0.34, 0.42)], [0.12, 0.70, Color(1.0, 0.58, 0.28, 0.30)], [0.45, 0.50, Color(0.95, 0.40, 0.20, 0.13)], [1.0, 0.10, Color(0.6, 0.2, 0.2, 0.0)]] if not rocket else [[0.0, 0.66, Color(1.0, 0.90, 0.80, 0.85)], [0.08, 0.84, Color(1.0, 0.80, 0.66, 0.70)], [0.22, 0.55, Color(1.0, 0.70, 0.60, 0.62)], [0.34, 0.70, Color(1.0, 0.60, 0.55, 0.40)], [0.6, 0.42, Color(0.95, 0.45, 0.50, 0.18)], [1.0, 0.12, Color(0.7, 0.3, 0.5, 0.0)]]
	for sh in [1.0, 0.55]:      # outer and inner skin
		for k in prof.size() - 1:
			for i in N:
				var a := TAU * i / N; var b := TAU * (i + 1) / N; var p0: Array = prof[k]; var p1: Array = prof[k + 1]; var A := Vector3(cos(a) * p0[1] * sh, sin(a) * p0[1] * sh, p0[0]); var B := Vector3(cos(b) * p0[1] * sh, sin(b) * p0[1] * sh, p0[0]); var C := Vector3(cos(b) * p1[1] * sh, sin(b) * p1[1] * sh, p1[0]); var D := Vector3(cos(a) * p1[1] * sh, sin(a) * p1[1] * sh, p1[0])
				for q in [[A, p0[2]], [B, p0[2]], [C, p1[2]], [A, p0[2]], [C, p1[2]], [D, p1[2]]]: st.set_color(q[1]); st.add_vertex(q[0])
	var g0: Color = Color(1.0, 0.62, 0.30, 0.75) if not rocket else Color(1.0, 0.95, 0.88, 1.0); var g1: Color = Color(0.85, 0.22, 0.06, 0.10) if not rocket else Color(1.0, 0.6, 0.45, 0.4)
	for i in N: var a := TAU * i / N; var b := TAU * (i + 1) / N; st.set_color(g0); st.add_vertex(Vector3.ZERO); st.set_color(g1); st.add_vertex(Vector3(cos(b), sin(b), 0) * 0.84); st.set_color(g1); st.add_vertex(Vector3(cos(a), sin(a), 0) * 0.84)
	var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; m.vertex_color_use_as_albedo = true; m.cull_mode = BaseMaterial3D.CULL_DISABLED; st.set_material(m); _jm[rocket] = st.commit(); return _jm[rocket]
static func ribbon_mat() -> StandardMaterial3D:
	if _rm: return _rm
	_rm = StandardMaterial3D.new(); _rm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; _rm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; _rm.vertex_color_use_as_albedo = true; _rm.cull_mode = BaseMaterial3D.CULL_DISABLED; _rm.disable_fog = true; _rm.distance_fade_mode = BaseMaterial3D.DISTANCE_FADE_PIXEL_ALPHA; _rm.distance_fade_min_distance = 4.0; _rm.distance_fade_max_distance = 32.0; return _rm

func _ready() -> void:
	_puff = load("res://assets/tex/puff.png")
	var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.use_custom_data = true; var q := QuadMesh.new(); q.size = Vector2.ONE; mm.mesh = q; mm.instance_count = 900; mm.visible_instance_count = 0; tr = MultiMeshInstance3D.new(); tr.multimesh = mm; var m := ShaderMaterial.new(); m.shader = load("res://shaders/tracer.gdshader"); tr.material_override = m; tr.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; tr.custom_aabb = AABB(Vector3(-1e5, -1e5, -1e5), Vector3(2e5, 2e5, 2e5)); add_child(tr)
	for i in 18: _pl.append(_player())
	_rad = AudioStreamPlayer.new(); _rad.bus = "SFX"; _rad.volume_db = 1.0; add_child(_rad)
	for i in 14: _spark.append(_burst(10, 0.45, 26.0, 0.5, Color(1.0, 0.75, 0.35), true))
	for i in 10: _dust.append(_burst(12, 1.2, 9.0, 3.5, Color(0.75, 0.72, 0.65, 0.8), false))
func _player() -> AudioStreamPlayer3D: var p := AudioStreamPlayer3D.new(); p.bus = "World"; p.max_distance = 3500.0; p.unit_size = 60.0; p.attenuation_filter_cutoff_hz = 7000; add_child(p); return p
func _mat(add: bool, bill := true) -> StandardMaterial3D:
	var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; m.albedo_texture = _puff; m.vertex_color_use_as_albedo = true; m.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES if bill else BaseMaterial3D.BILLBOARD_DISABLED; m.billboard_keep_scale = true
	if add: m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD
	return m
func _curve(a: Array) -> CurveTexture:
	var c := Curve.new(); c.max_value = 4.0
	for i in a.size(): c.add_point(Vector2(a[i][0], a[i][1]))
	var t := CurveTexture.new(); t.curve = c; return t
func _ramp(a: Array) -> GradientTexture1D:
	var g := Gradient.new(); g.offsets = PackedFloat32Array(a.map(func(x: Array) -> float: return x[0])); g.colors = PackedColorArray(a.map(func(x: Array) -> Color: return x[1])); var t := GradientTexture1D.new(); t.gradient = g; return t
func _burst(n: int, life: float, v: float, size: float, col: Color, add: bool) -> GPUParticles3D:
	var p := GPUParticles3D.new(); p.amount = n; p.lifetime = life; p.one_shot = true; p.explosiveness = 0.95; p.emitting = false; p.local_coords = false; var m := ParticleProcessMaterial.new(); m.direction = Vector3.UP; m.spread = 180.0 if add else 45.0; m.initial_velocity_min = v * 0.4; m.initial_velocity_max = v; m.gravity = Vector3(0, -9, 0) if add else Vector3(0, 1, 0); m.scale_min = 0.5; m.scale_max = 1.2; m.angle_max = 360.0; m.scale_curve = _curve([[0, 1.0], [1, 0.3]] if add else [[0, 0.5], [1, 2.2]]); m.color_ramp = _ramp([[0.0, col], [0.6, col], [1.0, Color(col, 0)]]); p.process_material = m; var q := QuadMesh.new(); q.size = Vector2.ONE * size; q.material = _mat(add); p.draw_pass_1 = q; p.visibility_aabb = AABB(Vector3(-80, -80, -80), Vector3(160, 160, 160)); p.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(p); return p
func sparks(at: Vector3, _v: Vector3) -> void: var p: GPUParticles3D = _spark[_si]; _si = (_si + 1) % _spark.size(); p.position = at; p.restart(); p.emitting = true
func dust(at: Vector3, water: bool) -> void:
	if at.distance_squared_to(cam()) > 1.2e6: return
	var p: GPUParticles3D = _dust[_di]; _di = (_di + 1) % _dust.size(); p.position = at; (p.process_material as ParticleProcessMaterial).color = Color(1.25, 1.3, 1.35) if water else Color(0.8, 0.75, 0.65); p.restart(); p.emitting = true
func cam() -> Vector3: var c := get_viewport().get_camera_3d(); return c.global_position if c else Vector3.ZERO
func trail_smoke(p: Plane3, fire: bool) -> GPUParticles3D:      # hangs on the aircraft, the puffs stay in the air
	var g := GPUParticles3D.new(); g.amount = 46 if not fire else 20; g.lifetime = 2.6 if not fire else 0.42; g.local_coords = false; g.interpolate = true; g.fixed_fps = 0; var m := ParticleProcessMaterial.new(); m.direction = Vector3(0, 1, 0); m.spread = 60; m.initial_velocity_min = 0.5; m.initial_velocity_max = 3.5; m.gravity = Vector3(0, 1.5, 0); m.scale_min = 0.7; m.scale_max = 1.3; m.angle_max = 360; m.emission_shape = ParticleProcessMaterial.EMISSION_SHAPE_SPHERE; m.emission_sphere_radius = 0.6
	if fire: m.scale_curve = _curve([[0, 1.0], [1, 0.35]]); m.color_ramp = _ramp([[0.0, Color(1.0, 0.85, 0.5, 0.95)], [0.35, Color(1.0, 0.45, 0.1, 0.8)], [1.0, Color(0.4, 0.06, 0.0, 0.0)]])
	else: m.scale_curve = _curve([[0, 0.5], [0.4, 1.7], [1, 3.4]]); m.color_ramp = _ramp([[0.0, Color(0.16, 0.15, 0.15, 0.0)], [0.06, Color(0.16, 0.15, 0.15, 0.85)], [0.5, Color(0.26, 0.26, 0.27, 0.45)], [1.0, Color(0.4, 0.4, 0.42, 0.0)]])
	g.process_material = m; var q := QuadMesh.new(); q.size = Vector2.ONE * (3.4 if not fire else 3.2); q.material = _mat(fire); g.draw_pass_1 = q; g.visibility_aabb = AABB(Vector3(-500, -500, -500), Vector3(1000, 1000, 1000)); g.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(g); g.position = p.position; g.set_meta("p", p); g.set_meta("o", Vector3(0, 0, 0.6 if not fire else -1.0)); return g
func release(n: Node3D) -> void:
	if n is GPUParticles3D: n.emitting = false; n.remove_meta("p"); get_tree().create_timer(3.5).timeout.connect(n.queue_free)
	else: n.queue_free()
func explode(at: Vector3, s: float) -> void:
	var m := MeshInstance3D.new(); var q := QuadMesh.new(); q.size = Vector2.ONE * 46.0 * s; m.mesh = q
	if _bm == null: _bm = load("res://shaders/boom.gdshader")
	var t := ShaderMaterial.new(); t.shader = _bm; t.set_shader_parameter("tex", load("res://assets/tex/boom.png")); t.set_shader_parameter("rot", randf() * TAU); m.material_override = t; m.position = at; m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; m.custom_aabb = AABB(Vector3(-60, -60, -60), Vector3(120, 120, 120)); add_child(m); _boom.append([m, 0.0, 1.5 + 0.5 * s]); sfx("boom", at, 6.0 if s > 0.8 else 0.0, randf_range(0.85, 1.15))
	var d := at.distance_to(battle.player.position)
	if d < 260: battle.shake = minf(1.0, battle.shake + (1 - d / 260) * s)
func debris(p: Plane3) -> void:
	for i in 7:
		var m := MeshInstance3D.new(); var b := BoxMesh.new(); b.size = Vector3(randf_range(0.6, 3.6), 0.12, randf_range(0.5, 1.8)) * Data.SIZE; m.mesh = b; var t := StandardMaterial3D.new(); t.albedo_color = [Color(0.25, 0.27, 0.24), Color(0.35, 0.38, 0.40), Color(0.12, 0.12, 0.12)][i % 3]; m.material_override = t; m.position = p.position + Vector3(randf_range(-3, 3), randf_range(-2, 2), randf_range(-3, 3)); add_child(m)
		_bits.append([m, p.vel * randf_range(0.4, 0.85) + Vector3(randf_range(-26, 26), randf_range(-8, 30), randf_range(-26, 26)), Vector3(randf(), randf(), randf()).normalized(), randf_range(4, 8), randf_range(4, 14)])
func parachute(at: Vector3, v: Vector3) -> void:
	var n := Node3D.new(); n.position = at + Vector3(0, 6, 0); add_child(n); var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 10:
		var a := TAU * i / 10.0; var b := TAU * (i + 1) / 10.0; var c := Color(0.95, 0.94, 0.90) if i % 2 == 0 else Color(0.84, 0.82, 0.76); var p := func(t: float, r: float, y: float) -> Vector3: return Vector3(cos(t) * r, y, sin(t) * r)
		for t in [[p.call(a, 4.4, 8.0), p.call(b, 4.4, 8.0), p.call(a, 3.4, 10.4)], [p.call(b, 4.4, 8.0), p.call(b, 3.4, 10.4), p.call(a, 3.4, 10.4)], [p.call(a, 3.4, 10.4), p.call(b, 3.4, 10.4), Vector3(0, 11.6, 0)]]: for x in t: st.set_color(c); st.add_vertex(x)
	var k := Color(0.25, 0.24, 0.2)
	for i in 5: var a := TAU * i / 5.0; var e := Vector3(cos(a) * 4.3, 8.0, sin(a) * 4.3); var s := Vector3(-sin(a), 0, cos(a)) * 0.05; for x in [e - s, e + s, Vector3(0, 1.6, 0)]: st.set_color(k); st.add_vertex(x)
	var v3 := PackedVector3Array(); var co := PackedColorArray(); World.box(v3, co, Vector3(-0.35, -0.6, -0.25), Vector3(0.35, 1.5, 0.25), Color(0.30, 0.25, 0.17)); World.box(v3, co, Vector3(-0.22, 1.5, -0.2), Vector3(0.22, 2.0, 0.2), Color(0.2, 0.16, 0.12))
	for i in v3.size(): st.set_color(co[i]); st.add_vertex(v3[i])
	st.generate_normals(); var m := StandardMaterial3D.new(); m.vertex_color_use_as_albedo = true; m.cull_mode = BaseMaterial3D.CULL_DISABLED; st.set_material(m); var mi := MeshInstance3D.new(); mi.mesh = st.commit(); mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; n.add_child(mi); n.scale = Vector3.ONE * 0.2; _ch.append([n, v * 0.35, 0.0])
func splash(at: Vector3) -> void: _column(at, Color(0.92, 0.96, 1.0, 0.9), 26.0, 3.0); sfx("boom", at, -6.0, 0.6)
func column(at: Vector3) -> void: _column(at, Color(0.10, 0.10, 0.10, 0.85), 9.0, 14.0)
func _column(at: Vector3, c: Color, v: float, life: float) -> void:
	var g := GPUParticles3D.new(); var smoke := life > 5; g.amount = 36; g.lifetime = life * (0.6 if smoke else 1.0); g.one_shot = not smoke; g.explosiveness = 0.0 if smoke else 0.85; var m := ParticleProcessMaterial.new(); m.direction = Vector3.UP; m.spread = 12 if smoke else 16; m.initial_velocity_min = v * 0.6; m.initial_velocity_max = v; m.gravity = Vector3(1.2, 0.3, 0.5) if smoke else Vector3(0, -17, 0); m.scale_min = 0.7; m.scale_max = 1.3; m.angle_max = 360; m.scale_curve = _curve([[0, 0.6], [1, 3.6 if smoke else 2.2]]); m.color_ramp = _ramp([[0.0, c], [0.4, Color(c, c.a * 0.7)], [1.0, Color(c.lerp(Color(0.5, 0.5, 0.5), 0.4), 0)]]); g.process_material = m; var q := QuadMesh.new(); q.size = Vector2.ONE * (11.0 if smoke else 8.0); q.material = _mat(false); g.draw_pass_1 = q; g.position = at; g.visibility_aabb = AABB(Vector3(-150, -20, -150), Vector3(300, 300, 300)); g.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(g); g.emitting = true
	get_tree().create_timer(45.0 if smoke else life + 0.5).timeout.connect(g.queue_free)
func rocket_node() -> Node3D:
	var n := Node3D.new(); add_child(n); var b := MeshInstance3D.new(); var c := CylinderMesh.new(); c.top_radius = 0.02; c.bottom_radius = 0.11; c.height = 2.0; c.radial_segments = 6; b.mesh = c; b.rotation.x = -PI / 2; n.add_child(b); var f := MeshInstance3D.new(); f.mesh = jet_mesh(true); f.position.z = 1.0; f.scale = Vector3(0.3, 0.3, 3.4); n.add_child(f); n.set_meta("tr", Plane3.Trail.new(self, Vector3(0, 0, 1.4), 0.5, 40, Color(0.92, 0.92, 0.92, 0.6))); return n

func draw(dt: float) -> void:
	var mm := tr.multimesh; var n := 0
	for b in battle.bullets:
		var off: Array = b[8]; var v: Vector3 = b[1]; var d := v.normalized(); var own: Plane3 = b[3]; var spread := maxf(0.0, 1.0 - b[9] * 2.6); var k: float = minf(b[9] / 0.05, 1.0); var ax := d * 15.0 * k
		for i in range(0, mini(off.size(), 4), 1 if off.size() < 3 else 2 if b[9] > 0.5 else 1):
			if n >= 900: break
			var p: Vector3 = b[0] + own.q * (Vector3(off[i].x, off[i].y, 0) * spread) if is_instance_valid(own) else b[0]; mm.set_instance_transform(n, Transform3D(Basis(Vector3(0.22, 0, 0), Vector3(0, 0.22, 0), ax), p)); mm.set_instance_custom_data(n, b[7]); n += 1
	mm.visible_instance_count = n
	for r in battle.rks: (r[5].get_meta("tr") as Plane3.Trail).step(dt, r[5].transform, 0.9)
	for g in get_children():
		if g is GPUParticles3D and g.has_meta("p"):
			var p: Plane3 = g.get_meta("p")
			if is_instance_valid(p) and not p.gone: g.position = p.position + p.q * (g.get_meta("o") as Vector3) * Data.SIZE
	var i := 0
	while i < _boom.size():
		var b: Array = _boom[i]; b[1] += dt; (b[0].material_override as ShaderMaterial).set_shader_parameter("t", b[1] / b[2])
		if b[1] > b[2]: b[0].queue_free(); _boom.remove_at(i)
		else: i += 1
	i = 0
	while i < _bits.size():
		var b: Array = _bits[i]; b[1] += Vector3.DOWN * 9.8 * dt; b[1] *= 1 - 0.35 * dt; b[0].position += b[1] * dt; b[0].rotate(b[2], b[4] * dt); b[3] -= dt
		if b[3] < 0 or b[0].position.y < battle.world.ground(b[0].position.x, b[0].position.z): b[0].queue_free(); _bits.remove_at(i)
		else: i += 1
	i = 0
	while i < _ch.size():
		var c: Array = _ch[i]; c[2] += dt; c[1] = (c[1] as Vector3).lerp(Vector3(2, -5.5, 1), 1 - exp(-dt * 1.4)); c[0].position += c[1] * dt; c[0].scale = Vector3.ONE * minf(1.5, 0.2 + c[2] * 0.9); c[0].rotation = Vector3(sin(c[2] * 1.1) * 0.12, c[2] * 0.1, cos(c[2] * 0.9) * 0.12)
		if c[0].position.y < battle.world.ground(c[0].position.x, c[0].position.z): c[0].queue_free(); _ch.remove_at(i)
		else: i += 1

# ---------- sound
func sfx(n: String, at: Vector3, vol := 0.0, pitch := 1.0) -> void:
	if n == "hit": n = "hit%d" % (randi() % 4 + 1)
	var s := G.stream(n); var d := at.distance_to(cam())
	if s == null or d > 3500: return
	for p in _pl:
		if p.playing: continue
		p.stream = s; p.volume_db = vol; p.pitch_scale = pitch; p.position = at
		if d > 340: get_tree().create_timer(minf(d / 500.0, 2.5)).timeout.connect(p.play)      # sound needs its time
		else: p.play()
		return
func sfx2(n: String, vol := 0.0) -> void: G.sfx(n if n != "hit" else "hit%d" % (randi() % 4 + 1), vol, randf_range(0.92, 1.08))
func sfx_scream(p: Plane3) -> void:
	if p.position.distance_to(cam()) > 900: return
	var a := _player(); a.stream = G.stream("fall"); a.reparent(p, false); a.volume_db = 2; a.play(); a.finished.connect(a.queue_free)
func tail_shot(p: Plane3) -> void: sfx("tail", p.position, -4.0)
func radio(n: String) -> void: _rad.stream = G.stream(n); _rad.play()
