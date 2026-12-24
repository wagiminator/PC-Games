class_name Fx extends Node3D
# puffs, sparks, stars, stains, trap models
var party: Party
var list: Array = []          # [node, vel, life, max, spin, grow, fall]
var pool := {}
var stains: Array = []
var _puff: Mesh
var _pm := {}
func _ready() -> void:
	var s := SphereMesh.new(); s.radius = 0.16; s.height = 0.32; s.radial_segments = 8; s.rings = 5; _puff = s
func mat(c: Color, e := 0.0) -> StandardMaterial3D:
	var k := str(c) + str(e)
	if not _pm.has(k):
		var m := StandardMaterial3D.new(); m.albedo_color = c; m.roughness = 0.9; _pm[k] = m
		if e > 0:
			m.emission_enabled = true; m.emission = c; m.emission_energy_multiplier = e
	return _pm[k]
func bit(mesh: Mesh, m: Material, p: Vector3, v: Vector3, life: float, size := 1.0, grow := 0.0, fall := 0.0, spin := 0.0) -> void:
	if list.size() > 260: return
	var i := MeshInstance3D.new(); i.mesh = mesh; i.material_override = m; i.position = p; i.scale = Vector3.ONE * size; i.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; i.rotation = Vector3(randf(), randf(), randf()) * TAU; add_child(i); list.append([i, v, life, life, spin, grow, fall, size])
func r3() -> Vector3: return Vector3(randf_range(-1, 1), randf_range(-1, 1), randf_range(-1, 1))
func puff(room: int, p: Vector2, s := 1.0, h := 0.3, col := Color(0.93, 0.89, 0.82)) -> void:
	for i in int(9 * s + 3):
		var u := r3(); bit(_puff, mat(col), party.house.at(room, p, h) + u * 0.18 * s, Vector3(u.x, absf(u.y) * 0.8, u.z) * 1.5 * s, randf_range(0.35, 0.7), 0.7 * s, 1.2)
func sparkle(room: int, p: Vector2, h := 1.0, n := 14, col := Color(1, 0.82, 0.3)) -> void:
	for i in n:
		var u := r3(); bit(Body.star_mesh(), mat(col, 1.5), party.house.at(room, p, h), Vector3(u.x * 1.6, 1.5 + u.y * 1.2, u.z * 1.2), randf_range(0.6, 1.1), randf_range(0.5, 1.0), 0.0, 4.5, 9.0)
func pow_(room: int, p: Vector2, h: float) -> void:
	for i in 7:
		var a := i * TAU / 7; bit(Body.star_mesh(), mat(Color(1, 0.95, 0.7), 1.2), party.house.at(room, p, h), Vector3(cos(a), sin(a), 0.3) * 2.4, 0.32, 0.8, 0.5)
func stain(room: int, p: Vector2, col: Color, s: float) -> void:
	var m := MeshInstance3D.new(); var c := CylinderMesh.new(); c.top_radius = s; c.bottom_radius = s; c.height = 0.012; c.radial_segments = 9; m.mesh = c; m.material_override = mat(col); m.position = party.house.at(room, p, 0.022 + stains.size() * 0.0003); m.scale = Vector3(1, 1, randf_range(0.6, 1)); m.rotation.y = randf() * TAU; m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(m); stains.append(m)
	if stains.size() > 40: stains.pop_front().queue_free()
func tick(dt: float) -> void:
	for q in list.duplicate():
		q[2] -= dt; var n: MeshInstance3D = q[0]
		if q[2] <= 0: n.queue_free(); list.erase(q); continue
		q[1].y -= q[6] * dt; q[1] *= 1.0 - dt * (1.8 if q[6] == 0 else 0.3); n.position += q[1] * dt; var k: float = q[2] / q[3]; n.scale = Vector3.ONE * q[7] * (1 + q[5] * (1 - k)) * minf(1.0, k * 2.2); n.rotation.y += q[4] * dt; n.rotation.x += q[4] * dt * 0.7
		if q[6] > 0 and n.position.y < 0.05: n.position.y = 0.05; q[1] = Vector3(q[1].x * 0.5, absf(q[1].y) * 0.4, q[1].z * 0.5)
	for b in party.thieves + party.guests:      # what hangs in the air around somebody
		if b.stink > 0 and randf() < dt * 9: bit(_puff, mat(Color(0.55, 0.78, 0.18)), party.house.at(b.room, b.p, randf_range(0.6, 1.6)) + r3() * 0.25, Vector3(0, 0.6, 0), 0.8, 0.45, 0.8)
		if b.st == "zap" and randf() < dt * 30: bit(Body.star_mesh(), mat(Color(0.6, 0.85, 1.0), 3.0), party.house.at(b.room, b.p, randf_range(0.3, 1.7)), r3() * 2.5, 0.25, 0.7)
		if b.soot > 0 and b.vel.length() > 1.0 and randf() < dt * 3: stain(b.room, b.p, Color(0.08, 0.07, 0.07), 0.07)
		if b is Thief and b.gem and randf() < dt * 7: bit(Body.star_mesh(), mat(Color(1, 0.85, 0.35), 1.6), party.house.at(b.room, b.p, 1.0) + r3() * 0.4, Vector3(0, 0.5, 0), 0.6, 0.4, 0, 0, 6)
	for q in party.traps:
		if q.mark.visible: q.mark.rotation.y = sin(party.time * 2.0 + q.id) * 0.5 if q.where != "L" else 0.0
# what the trap does when it goes off
func trap_go(q: Party.Trap, b: Body) -> void:
	var r := b.room
	match q.key:
		"glove":
			var g := Node3D.new(); add_child(g); var s = q.spot; var f = (q.p - s.p).normalized(); g.position = party.house.at(r, s.p, 0.95); g.rotation.y = atan2(f.x, f.y); var m := House.model("glove"); g.add_child(m); m.rotation = Vector3(PI / 2, 0, 0); m.scale = Vector3.ONE * 1.5; var sp := MeshInstance3D.new(); var c := CylinderMesh.new(); c.top_radius = 0.08; c.bottom_radius = 0.08; c.height = 1.0; c.radial_segments = 8; sp.mesh = c; sp.material_override = mat(Color(0.75, 0.77, 0.8)); sp.rotation.x = PI / 2; g.add_child(sp)
			var tw := create_tween(); tw.tween_method(func(v: float) -> void: m.position.z = v; sp.scale.y = maxf(0.05, v); sp.position.z = v / 2, 0.1, 1.45, 0.07); tw.tween_interval(0.35); tw.tween_method(func(v: float) -> void: m.position.z = v; sp.scale.y = maxf(0.05, v); sp.position.z = v / 2, 1.45, 0.1, 0.3); tw.tween_callback(g.queue_free); pow_(r, b.p, 1.15); s.wob = 0.7
		"soot": puff(r, b.p, 2.0, 1.1, Color(0.12, 0.11, 0.12)); stain(r, b.p, Color(0.10, 0.09, 0.09), 0.55)
		"pepper": puff(r, b.p, 1.3, 1.2, Color(0.95, 0.9, 0.7))
		"whoopee": puff(r, b.p, 0.8, 0.5, Color(1.0, 0.75, 0.8))
		"pudding":
			for i in 22: var u := r3(); bit(_puff, mat(Color(1.0, 0.80, 0.25)), party.house.at(r, b.p, 1.6), Vector3(u.x * 2.4, 1.0 + u.y * 2, u.z * 2.4), randf_range(0.7, 1.2), randf_range(0.25, 0.6), 0, 11.0)
			stain(r, b.p, Color(1.0, 0.80, 0.28), 0.5); stain(r, b.p + Vector2(0.4, 0.2), Color(1.0, 0.80, 0.28), 0.22)
		"zap": pow_(r, b.p, 1.2)
		"marbles":
			for i in 16:
				var u := r3(); var s := SphereMesh.new(); s.radius = 0.055; s.height = 0.11; s.radial_segments = 8; s.rings = 5; bit(s, mat([Color(0.85, 0.2, 0.2), Color(0.2, 0.5, 0.85), Color(0.95, 0.75, 0.2), Color(0.3, 0.7, 0.35)][i % 4]), party.house.at(r, q.p, 0.1), Vector3(u.x * 3.2, 1.2, u.z * 3.2), 1.6, 1.0, 0, 9.0, 12)
		"glue": stain(r, q.p, Color(0.95, 0.78, 0.25), 0.42)
		"spring": puff(r, q.p, 1.0, 0.2); var pl := trap_model("spring"); add_child(pl); pl.position = party.house.at(r, q.p); var tw := create_tween(); tw.tween_property(pl, "scale:y", 5.0, 0.08); tw.tween_property(pl, "scale:y", 1.0, 0.5).set_trans(Tween.TRANS_ELASTIC); tw.tween_interval(0.6); tw.tween_callback(pl.queue_free)
		"perfume": puff(r, q.p, 2.2, 0.8, Color(0.55, 0.78, 0.18))
		"mallet":
			var g := Node3D.new(); add_child(g); g.position = party.house.at(r, q.p + Vector2(0.45, 0)); var st_ := MeshInstance3D.new(); var c := CylinderMesh.new(); c.top_radius = 0.035; c.bottom_radius = 0.035; c.height = 1.5; st_.mesh = c; st_.position.y = 0.75; st_.material_override = mat(Color(0.75, 0.5, 0.25)); g.add_child(st_); var hd := MeshInstance3D.new(); var c2 := CylinderMesh.new(); c2.top_radius = 0.17; c2.bottom_radius = 0.17; c2.height = 0.5; hd.mesh = c2; hd.rotation.x = PI / 2; hd.rotation.z = PI / 2; hd.position.y = 1.55; hd.material_override = mat(Color(0.75, 0.18, 0.14)); g.add_child(hd); g.rotation.z = -1.4
			var tw := create_tween(); tw.tween_property(g, "rotation:z", 0.30, 0.09); tw.tween_property(g, "rotation:z", -0.1, 0.12); tw.tween_interval(0.5); tw.tween_property(g, "scale", Vector3.ONE * 0.01, 0.2); tw.tween_callback(g.queue_free); pow_(r, b.p, 1.7)

func trap_model(k: String) -> Node3D:       # only floor traps can be seen lying there
	var n := Node3D.new()
	match k:
		"marbles":
			var rg := RandomNumberGenerator.new(); rg.seed = 3
			for i in 15: var s := MeshInstance3D.new(); var m := SphereMesh.new(); m.radius = 0.05; m.height = 0.10; m.radial_segments = 8; m.rings = 5; s.mesh = m; s.material_override = mat([Color(0.85, 0.2, 0.2), Color(0.2, 0.5, 0.85), Color(0.95, 0.75, 0.2), Color(0.3, 0.7, 0.35)][i % 4]); var a := rg.randf() * TAU; var q := sqrt(rg.randf()) * 0.42; s.position = Vector3(cos(a) * q, 0.05, sin(a) * q); n.add_child(s)
		"glue": var s := MeshInstance3D.new(); var m := BoxMesh.new(); m.size = Vector3(0.75, 0.015, 0.6); s.mesh = m; s.material_override = mat(Color(0.96, 0.78, 0.22)); s.position.y = 0.03; n.add_child(s)
		"spring", "mallet", "perfume":
			var s := MeshInstance3D.new(); var m := BoxMesh.new(); m.size = Vector3(0.62, 0.05, 0.42) if k == "spring" else Vector3(0.24, 0.05, 0.24); s.mesh = m; s.material_override = mat({"spring": Color(0.62, 0.36, 0.18), "mallet": Color(0.75, 0.18, 0.14), "perfume": Color(0.2, 0.55, 0.35)}[k]); s.position.y = 0.05; n.add_child(s)
			if k == "perfume": var b := MeshInstance3D.new(); var c := SphereMesh.new(); c.radius = 0.10; c.height = 0.2; b.mesh = c; b.material_override = mat(Color(0.2, 0.62, 0.4)); b.position.y = 0.15; n.add_child(b)
	return n
func trap_mark(k: String, owner: int) -> Node3D:
	var n := Node3D.new(); var col: Color = Data.THIEVES[owner].col; var s := Sprite3D.new(); s.texture = load("res://assets/ui/t_%s.png" % k); s.pixel_size = 0.0017; s.billboard = BaseMaterial3D.BILLBOARD_ENABLED; s.shaded = false; s.no_depth_test = true; s.render_priority = 5; s.modulate = Color(1, 1, 1, 0.95)
	if Data.TRAPS[k].where == "L":
		s.position.y = 0.42; var r := MeshInstance3D.new(); var t := TorusMesh.new(); t.inner_radius = 0.46; t.outer_radius = 0.50; t.rings = 26; t.ring_segments = 4; r.mesh = t; r.scale.y = 0.2; r.material_override = mat(col, 0.9); n.add_child(r)
	n.add_child(s); return n
func loot_model(k: String) -> Node3D:
	var n := Node3D.new(); var s := Sprite3D.new(); s.texture = load("res://assets/ui/l_%s.png" % k); s.pixel_size = 0.0024; s.billboard = BaseMaterial3D.BILLBOARD_FIXED_Y; s.shaded = false; n.add_child(s); return n
