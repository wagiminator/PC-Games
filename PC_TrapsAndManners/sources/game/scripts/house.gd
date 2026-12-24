class_name House extends Node3D
# builds the rooms of a place as open doll's house boxes, knows furniture, doors, ways
const D := 6.4
const H := 3.3
const GAP := 40.0
const DZ := 0.4               # where side doors sit in the wall
class Spot:                   # a piece of furniture
	var id: int; var room: int; var type: String; var p: Vector2; var turn: float; var half: Vector2; var front: Vector2; var node: Node3D
	var loot := ""; var item := ""; var trap = null; var empty_for := [false, false]; var passage := -1; var bank := false; var wob := 0.0; var search := false; var open := false
class Door:
	var id: int; var room: int; var side: String; var p: Vector2; var other: int; var trap = null; var panel: Node3D; var t := 0.0
	func inward() -> Vector2: return {"E": Vector2(-1, 0), "W": Vector2(1, 0), "N": Vector2(0, 1), "S": Vector2(0, -1)}[side]
class Room:
	var id: int; var name: String; var w: float; var node: Node3D; var spots: Array = []; var doors: Array = []; var lights: Array = []; var glow: Array = []; var nav: AStarGrid2D; var cell: Vector2i; var gala := false; var start := false; var floor_event := false; var lit := 1.0; var chand: Node3D
var place: Dictionary
var rooms: Array = []
var spots: Array = []
var doors: Array = []
var gala := 0
var floor_room := 0
var start_room := 0
var plinth: Node3D
var cover: Node3D
var treasure: Node3D
var dark := 0.0               # 1 = lights out
var _mats := {}
var _win: Array = []
static var _scn := {}

func build(pl: Dictionary) -> void:
	place = pl
	for i in pl.rooms.size(): _room(i, pl.rooms[i])
	for q in pl.doors: _link(q)
	for r in rooms: _shell(r); _nav(r)
	var ps := spots.filter(func(s: Spot) -> bool: return s.passage == -2)
	if ps.size() == 2: ps[0].passage = ps[1].id; ps[1].passage = ps[0].id
	_gala()
func ox(room: int) -> float: return room * GAP
func at(room: int, p: Vector2, y := 0.0) -> Vector3: return Vector3(room * GAP + p.x, y, p.y)

# ---------- materials
func tex(n: String) -> Texture2D: return load("res://assets/tex/%s.jpg" % n)
func mat(k: String, col := Color.WHITE, t := "", rough := 0.8, metal := 0.0) -> StandardMaterial3D:
	var key := k + str(col) + t
	if _mats.has(key): return _mats[key]
	var m := StandardMaterial3D.new(); m.albedo_color = col; m.roughness = rough; m.metallic = metal
	if t != "": m.albedo_texture = tex(t)
	_mats[key] = m; return m
func glow_mat(col: Color, e: float) -> StandardMaterial3D: var m := StandardMaterial3D.new(); m.albedo_color = col; m.emission_enabled = true; m.emission = col; m.emission_energy_multiplier = e; return m
func _mesh(par: Node3D, me: Mesh, m: Material, p: Vector3, rot := Vector3.ZERO) -> MeshInstance3D: var i := MeshInstance3D.new(); i.mesh = me; i.material_override = m; i.position = p; i.rotation = rot; par.add_child(i); return i
func box(par: Node3D, s: Vector3, p: Vector3, m: Material, rot := Vector3.ZERO) -> MeshInstance3D: var b := BoxMesh.new(); b.size = s; return _mesh(par, b, m, p, rot)
func cyl(par: Node3D, r0: float, r1: float, h: float, p: Vector3, m: Material, n := 16) -> MeshInstance3D: var c := CylinderMesh.new(); c.bottom_radius = r0; c.top_radius = r1; c.height = h; c.radial_segments = n; c.rings = 1; return _mesh(par, c, m, p)
func ball(par: Node3D, r: float, p: Vector3, m: Material) -> MeshInstance3D: var s := SphereMesh.new(); s.radius = r; s.height = r * 2; s.radial_segments = 12; s.rings = 7; return _mesh(par, s, m, p)
# flat piece with texture coordinates in metres: corner, right, up
func plane(par: Node3D, o: Vector3, r: Vector3, u: Vector3, m: Material, uvm: float, uvo := Vector2.ZERO) -> MeshInstance3D:
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES); var n := r.cross(u).normalized(); var w := r.length(); var h := u.length(); var v := [o, o + r, o + r + u, o + u]; var t := [Vector2(0, h), Vector2(w, h), Vector2(w, 0), Vector2(0, 0)]
	for i in [0, 2, 1, 0, 3, 2]: st.set_normal(n); st.set_uv((t[i] + uvo) / uvm); st.add_vertex(v[i])
	st.generate_tangents(); var q := MeshInstance3D.new(); q.mesh = st.commit(); q.material_override = m; par.add_child(q); return q
static func model(n: String) -> Node3D:
	if not _scn.has(n): _scn[n] = load("res://assets/props/%s.glb" % n)
	return _scn[n].instantiate()

# ---------- rooms
func _room(i: int, q: Dictionary) -> void:
	var r := Room.new(); r.id = i; r.name = q.n; r.w = q.w; r.cell = Vector2i(q.c, q.r); r.gala = q.get("gala", false); r.start = q.get("start", false); r.floor_event = q.get("floor_event", false)
	r.node = Node3D.new(); r.node.position.x = i * GAP; add_child(r.node); rooms.append(r)
	if r.gala: gala = i
	if r.floor_event: floor_room = i
	if r.start: start_room = i
	var k := 0
	for a in q.p:
		var s := Spot.new(); var P: Array = Data.PROPS[a[0]]; s.id = spots.size(); s.room = i; s.type = a[0]; s.p = Vector2(a[1], a[2]); s.turn = deg_to_rad(a[3]); s.half = Vector2(P[0], P[1]) * 0.5; s.search = P[3]; s.bank = a[0] == "hamper"
		var f := Vector2(sin(s.turn), cos(s.turn)); s.front = s.p + f * (s.half.y + 0.48); s.node = model(a[0]); s.node.position = Vector3(s.p.x, 0, s.p.y); s.node.rotation.y = s.turn; r.node.add_child(s.node); _tune(s.node)
		if q.get("pass", -1) == k: s.passage = -2; s.search = false
		if s.bank: _bow(s)
		if s.type == "vitrine":      # something precious behind the glass
			var qm := QuadMesh.new(); qm.size = Vector2(0.92, 1.04); var cm := mat("case%d" % (s.id % 4), Color(1, 1, 1), "case", 0.12); cm.uv1_scale = Vector3(0.25, 1, 1); cm.uv1_offset = Vector3(0.25 * (s.id % 4), 0, 0); _mesh(s.node, qm, cm, Vector3(0, 1.17, 0.352))
		spots.append(s); r.spots.append(s); k += 1
func _tune(n: Node) -> void:       # the painted textures are a little dark
	if n is MeshInstance3D:
		for i in n.mesh.get_surface_count():
			var m: Material = n.mesh.surface_get_material(i)
			if m is BaseMaterial3D and not m.has_meta("t"):
				m.set_meta("t", 1)
				if m.albedo_texture: m.albedo_color = Color(1.38, 1.34, 1.30); m.roughness = 0.62; m.metallic = 0.0
	for c in n.get_children(): _tune(c)
func _bow(s: Spot) -> void:         # the hampers are where loot is safe: a banner makes them easy to find
	var g := mat("gold", Color(0.95, 0.76, 0.32), "", 0.3, 0.6); var b := Node3D.new(); b.position = Vector3(0, 0, 0.42); s.node.add_child(b)
	for x in [-0.13, 0.13]: var t := TorusMesh.new(); t.inner_radius = 0.05; t.outer_radius = 0.12; t.rings = 14; t.ring_segments = 8; var e := _mesh(b, t, g, Vector3(x, 0.55, 0), Vector3(PI / 2, 0, 0)); e.scale = Vector3(1.1, 1, 0.8)
	ball(b, 0.055, Vector3(0, 0.55, 0.02), g)
func _link(q: Array) -> void:
	var a: Room = rooms[q[0]]; var b: Room = rooms[q[1]]; var da := Door.new(); var db := Door.new(); da.room = a.id; db.room = b.id; da.id = doors.size(); db.id = da.id + 1; da.other = db.id; db.other = da.id
	if q.size() == 2: da.side = "E"; da.p = Vector2(a.w / 2, DZ); db.side = "W"; db.p = Vector2(-b.w / 2, DZ)
	else: da.side = "S"; da.p = Vector2(q[2], D / 2); db.side = "N"; db.p = Vector2(q[2], -D / 2)
	doors.append(da); doors.append(db); a.doors.append(da); b.doors.append(db)

func _shell(r: Room) -> void:
	var q: Dictionary = place.rooms[r.id]; var n := r.node; var w := r.w / 2; var z0 := -D / 2; var z1 := D / 2; var wk := 0.66 if q.wall in ["w_ship", "w_tiles"] else 0.82 if q.wall in ["w_peony", "w_museum"] else 0.98; var wall := mat("wall", Color(wk, wk, wk), q.wall, 0.85); var side := mat("wall", Color(wk * 0.82, wk * 0.82, wk * 0.86), q.wall, 0.85); var fl := mat("floor", Color(0.95, 0.95, 0.95), q.floor, 0.42)
	var wood := mat("wood", Color(0.36, 0.19, 0.11), "", 0.5) if not q.wall in ["w_ship", "w_tiles", "w_museum"] else (mat("white", Color(0.58, 0.58, 0.57), "", 0.5) if q.wall != "w_museum" else mat("sand", Color(0.66, 0.50, 0.32), "", 0.8)); var brass := mat("brass", Color(0.90, 0.70, 0.32), "", 0.28, 0.7); var cut := mat("cut", Color(0.13, 0.085, 0.10), "", 0.9); var uw := 3.3 if q.wall != "w_ship" else 4.4
	plane(n, Vector3(-w, 0, z1), Vector3(r.w, 0, 0), Vector3(0, 0, -D), fl, 2.6 if q.floor != "f_marble" else 3.2); box(n, Vector3(r.w + 0.5, 0.3, D + 0.25), Vector3(0, -0.155, 0.12), cut); box(n, Vector3(r.w + 0.5, 0.07, 0.06), Vector3(0, -0.03, z1 + 0.25), brass)
	# back wall with openings for the doors
	var holes := []
	for d in r.doors:
		if d.side == "N":
			holes.append(d.p.x)
	holes.sort(); var x := -w
	for h in holes: _wall_piece(n, x, h - 0.68, z0, wall, wood, uw); plane(n, Vector3(h - 0.68, 2.35, z0), Vector3(1.36, 0, 0), Vector3(0, H - 2.35, 0), wall, uw, Vector2(h - 0.68 + w, 0)); x = h + 0.68
	_wall_piece(n, x, w, z0, wall, wood, uw)
	box(n, Vector3(r.w, 0.12, 0.14), Vector3(0, H - 0.06, z0 + 0.06), wood); box(n, Vector3(r.w + 0.5, 0.16, 0.26), Vector3(0, H + 0.08, z0 - 0.11), cut); box(n, Vector3(r.w + 0.5, H + 0.2, 0.06), Vector3(0, H / 2, z0 - 1.25), cut)
	# side walls, cut open at the front
	for s in [-1.0, 1.0]:
		var has: bool = r.doors.any(func(d: Door) -> bool: return d.side == ("E" if s > 0 else "W")); var o := Vector3(s * w, 0, 0)
		var pieces := [[z0, z1]] if not has else [[z0, DZ - 0.72], [DZ + 0.72, z1]]
		for c in pieces:
			var l: float = c[1] - c[0]
			if s < 0: plane(n, Vector3(-w, 0, c[1]), Vector3(0, 0, -l), Vector3(0, H, 0), side, uw, Vector2(-c[1], 0))
			else: plane(n, Vector3(w, 0, c[0]), Vector3(0, 0, l), Vector3(0, H, 0), side, uw, Vector2(c[0], 0))
			box(n, Vector3(0.05, 0.86, l), o + Vector3(-s * 0.02, 0.43, (c[0] + c[1]) / 2), wood); box(n, Vector3(0.09, 0.07, l), o + Vector3(-s * 0.03, 0.89, (c[0] + c[1]) / 2), brass)
		if has:
			if s < 0: plane(n, Vector3(-w, 2.35, DZ + 0.72), Vector3(0, 0, -1.44), Vector3(0, H - 2.35, 0), side, uw)
			else: plane(n, Vector3(w, 2.35, DZ - 0.72), Vector3(0, 0, 1.44), Vector3(0, H - 2.35, 0), side, uw)
		box(n, Vector3(0.12, 0.12, D), o + Vector3(-s * 0.05, H - 0.06, 0), wood); box(n, Vector3(0.25, H + 0.16, D + 0.25), o + Vector3(s * 0.70, H / 2, 0.12), cut) if has else box(n, Vector3(0.25, H + 0.16, D + 0.25), o + Vector3(s * 0.13, H / 2, 0.12), cut)
		if has: box(n, Vector3(0.6, 0.16, D + 0.25), o + Vector3(s * 0.3, H + 0.08, 0.12), cut); box(n, Vector3(0.6, H, 0.2), o + Vector3(s * 0.3, H / 2, z1 + 0.14), cut)
		box(n, Vector3(0.3, H + 0.16, 0.07), o + Vector3(s * 0.13, H / 2, z1 + 0.25), brass)
	if q.has("carpet"): var c: Array = q.carpet; var m := plane(n, Vector3(c[0] - c[2] * 0.72, 0.012, c[1] + c[2] * 0.42), Vector3(c[2] * 1.44, 0, 0), Vector3(0, 0, -c[2] * 0.84), mat("carpet", Color.WHITE, "f_carpet", 0.95), 1.0); (m.mesh as ArrayMesh).surface_get_format(0); _uv1(m, c[2] * 1.44, c[2] * 0.84)
	for d in r.doors: _door(r, d, wood, brass)
	_walls_deco(r, q, brass, wood); _light(r, q, brass)
func _uv1(m: MeshInstance3D, w: float, h: float) -> void: var k: StandardMaterial3D = m.material_override.duplicate(); k.uv1_scale = Vector3(1.0 / w, 1.0 / h, 1); m.material_override = k
func _wall_piece(n: Node3D, x0: float, x1: float, z: float, wall: Material, wood: Material, uw: float) -> void:
	if x1 - x0 < 0.05: return
	plane(n, Vector3(x0, 0, z), Vector3(x1 - x0, 0, 0), Vector3(0, H, 0), wall, uw, Vector2(x0, 0)); var c := (x0 + x1) / 2; var l := x1 - x0
	box(n, Vector3(l, 0.86, 0.05), Vector3(c, 0.43, z + 0.02), wood); box(n, Vector3(l, 0.07, 0.09), Vector3(c, 0.89, z + 0.03), mat("brass", Color(0.90, 0.70, 0.32), "", 0.28, 0.7)); box(n, Vector3(l, 0.13, 0.08), Vector3(c, 0.065, z + 0.04), wood)
func _door(r: Room, d: Door, wood: Material, brass: Material) -> void:
	var g := Node3D.new(); r.node.add_child(g); g.position = Vector3(d.p.x, 0, d.p.y); var leaf := mat("leaf", Color(0.52, 0.27, 0.15), "", 0.45); var inlay := mat("inlay", Color(0.78, 0.60, 0.30), "", 0.35, 0.4)
	if d.side == "S":                                       # the open front: a small gate of brass posts and a runner
		plane(g, Vector3(-0.62, 0.02, 0.24), Vector3(1.24, 0, 0), Vector3(0, 0, -1.1), mat("runner", Color(0.62, 0.10, 0.13), "", 0.95), 1.0)
		for x in [-0.72, 0.72]: cyl(g, 0.05, 0.035, 0.95, Vector3(x, 0.47, 0.05), brass, 10); cyl(g, 0.13, 0.13, 0.05, Vector3(x, 0.03, 0.05), brass, 14); ball(g, 0.075, Vector3(x, 1.0, 0.05), brass)
		for y in [-0.35]:
			for i in 3: var a := box(g, Vector3(0.30 - i * 0.07, 0.012, 0.05), Vector3(0, 0.03, -0.15 + i * 0.13), brass)
		return
	g.rotation.y = {"N": 0.0, "E": -PI / 2, "W": PI / 2}[d.side]; var hw := 0.68 if d.side == "N" else 0.72
	box(g, Vector3(0.12, 2.42, 0.18), Vector3(-hw, 1.21, 0.02), wood); box(g, Vector3(0.12, 2.42, 0.18), Vector3(hw, 1.21, 0.02), wood); box(g, Vector3(hw * 2 + 0.3, 0.16, 0.22), Vector3(0, 2.42, 0.03), wood); box(g, Vector3(0.5, 0.10, 0.23), Vector3(0, 2.54, 0.03), brass)
	box(g, Vector3(hw * 2, 2.36, 0.02), Vector3(0, 1.18, -0.55), mat("void", Color(0.05, 0.035, 0.05), "", 1.0)); plane(g, Vector3(-hw, 0.004, 0), Vector3(hw * 2, 0, 0), Vector3(0, 0, -0.55), mat("sill", Color(0.25, 0.14, 0.09), "", 0.7), 1.0)
	d.panel = Node3D.new(); d.panel.position = Vector3(-hw + 0.06, 0, -0.06); g.add_child(d.panel); var w := hw * 2 - 0.12
	box(d.panel, Vector3(w, 2.32, 0.06), Vector3(w / 2, 1.17, 0), leaf)
	for y in [0.62, 1.68]: box(d.panel, Vector3(w - 0.32, 0.78, 0.02), Vector3(w / 2, y, 0.034), inlay); box(d.panel, Vector3(w - 0.38, 0.72, 0.02), Vector3(w / 2, y, 0.038), leaf)
	for z in [0.07, -0.07]: ball(d.panel, 0.05, Vector3(w - 0.12, 1.08, z), brass)
func _walls_deco(r: Room, q: Dictionary, brass: Material, wood: Material) -> void:
	var rng := RandomNumberGenerator.new(); rng.seed = hash(place.id + q.n); var used := []
	for s in r.spots:
		if Data.PROPS[s.type][2] > 1.25 and s.p.y < -1.2:
			used.append([s.p.x - s.half.x - 0.1, s.p.x + s.half.x + 0.1])
	for d in r.doors:
		if d.side == "N":
			used.append([d.p.x - 1.0, d.p.x + 1.0])
	var x := -r.w / 2 + 0.75; var k := rng.randi() % 8; var first := true
	while x < r.w / 2 - 0.7:
		var pic: bool = q.get("art", false) or not first; var w := 0.72 if pic else 1.05; first = not first
		if used.any(func(u: Array) -> bool: return x + w > u[0] and x - w < u[1]): x += 0.2; first = not first; continue
		if pic: _picture(r, Vector3(x, 2.02, -D / 2 + 0.05), k, 0.62 if q.get("art", false) else 0.52); k = (k + 3) % 8; x += 1.65
		else: _window(r, Vector3(x, 1.98, -D / 2 + 0.02), brass, wood); x += 2.3
func _picture(r: Room, p: Vector3, k: int, h: float) -> void:
	var c := k % 4; var v := k / 4; var st := QuadMesh.new(); st.size = Vector2(h * 1.5, h * 1.75); var m := StandardMaterial3D.new(); m.albedo_texture = tex("paint"); m.uv1_scale = Vector3(0.25, 0.5, 1); m.uv1_offset = Vector3(c * 0.25, v * 0.5, 0); m.roughness = 0.5; m.albedo_color = Color(1.25, 1.2, 1.15); _mesh(r.node, st, m, p + Vector3(0, 0, 0.03)); box(r.node, Vector3(h * 1.5, h * 1.75, 0.05), p, mat("gold2", Color(0.6, 0.42, 0.18), "", 0.4, 0.5))
func _window(r: Room, p: Vector3, brass: Material, wood: Material) -> void:
	var kind: int = place.window; var q := QuadMesh.new(); q.size = Vector2(1.25, 1.55) if kind != 1 else Vector2(1.15, 1.15); var m := ShaderMaterial.new(); m.shader = load("res://shaders/window.gdshader"); m.set_shader_parameter("kind", kind); _mesh(r.node, q, m, p); _win.append(m)
	if kind == 1:
		var t := TorusMesh.new(); t.inner_radius = 0.50; t.outer_radius = 0.64; t.rings = 26; t.ring_segments = 8; _mesh(r.node, t, brass, p + Vector3(0, 0, 0.03), Vector3(PI / 2, 0, 0)); return
	for s in [-1, 1]: box(r.node, Vector3(0.08, 1.66, 0.09), p + Vector3(s * 0.64, 0, 0.03), wood); box(r.node, Vector3(1.36, 0.08, 0.09), p + Vector3(0, s * 0.80, 0.03), wood)
	box(r.node, Vector3(0.04, 1.55, 0.05), p + Vector3(0, 0, 0.03), wood); box(r.node, Vector3(1.25, 0.04, 0.05), p + Vector3(0, 0.25, 0.03), wood)
	var cur := mat("curtain" + place.id, {"manor": Color(0.50, 0.08, 0.12), "museum": Color(0.16, 0.28, 0.42), "train": Color(0.14, 0.32, 0.24)}.get(place.id, Color(0.5, 0.1, 0.1)), "", 0.95)
	for s in [-1, 1]:
		for i in 3: cyl(r.node, 0.07, 0.055, 1.75, p + Vector3(s * (0.74 + i * 0.075), -0.03, 0.08 + 0.02 * (i % 2)), cur, 8)
	box(r.node, Vector3(1.95, 0.16, 0.16), p + Vector3(0, 0.90, 0.09), cur); box(r.node, Vector3(2.0, 0.04, 0.18), p + Vector3(0, 0.99, 0.09), brass)
func _light(r: Room, q: Dictionary, brass: Material) -> void:
	var warm := Color(1.0, 0.83, 0.60) * (q.tint as Color); warm.a = 1
	var o := OmniLight3D.new(); o.position = Vector3(0, 2.65, 0.9); o.light_color = warm; o.light_energy = 3.0; o.omni_range = 10.5; o.omni_attenuation = 0.9; o.shadow_enabled = true; o.shadow_bias = 0.06; o.shadow_blur = 1.4; r.node.add_child(o); r.lights.append(o)
	var f := OmniLight3D.new(); f.position = Vector3(0, 2.2, 5.4); f.light_color = Color(0.92, 0.88, 1.0); f.light_energy = 1.5; f.omni_range = 11.0; f.omni_attenuation = 0.8; f.light_specular = 0.2; r.node.add_child(f); r.lights.append(f)
	for l in r.lights: l.set_meta("e", l.light_energy)
	# chandelier
	var c := Node3D.new(); c.position = Vector3(0, 2.78, -0.7); r.node.add_child(c); r.chand = c; cyl(c, 0.015, 0.015, 0.7, Vector3(0, 0.5, 0), brass, 6); var g := glow_mat(Color(1, 0.86, 0.60), 2.6); r.glow.append(g); var t := TorusMesh.new(); t.inner_radius = 0.42; t.outer_radius = 0.47; t.rings = 22; t.ring_segments = 6; _mesh(c, t, brass, Vector3.ZERO); ball(c, 0.10, Vector3(0, 0.02, 0), brass)
	for i in 7: var a := i * TAU / 7; ball(c, 0.062, Vector3(cos(a) * 0.45, 0.09, sin(a) * 0.45), g)
	for k in c.get_children(): k.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	for x in [-r.w / 2 + 0.10, r.w / 2 - 0.10]:              # wall lamps
		var s := signf(-x); var b := Node3D.new(); b.position = Vector3(x, 2.05, -1.5); r.node.add_child(b); cyl(b, 0.03, 0.05, 0.16, Vector3(s * 0.05, -0.08, 0), brass, 8); var sh := cyl(b, 0.05, 0.13, 0.20, Vector3(s * 0.07, 0.09, 0), g, 12); sh.name = "Shade"
	if r.spots.any(func(s: Spot) -> bool: return s.type == "stove") or false:
		for s in r.spots:
			if s.type == "stove":
				var e := OmniLight3D.new(); e.position = Vector3(s.p.x, 0.7, s.p.y + 1.0); e.light_color = Color(1, 0.45, 0.15); e.light_energy = 0.8; e.omni_range = 2.6; r.node.add_child(e); e.set_meta("fire", 1); r.lights.append(e); e.set_meta("e", 0.8)

# ---------- the treasure of the evening
func _gala() -> void:
	var r: Room = rooms[gala]; plinth = Node3D.new(); plinth.position = Vector3(0, 0, -0.9); r.node.add_child(plinth); var ma := mat("marble", Color(0.94, 0.91, 0.86), "", 0.35); var g := mat("brass", Color(0.90, 0.70, 0.32), "", 0.28, 0.7)
	cyl(plinth, 0.62, 0.60, 0.12, Vector3(0, 0.06, 0), ma, 8); cyl(plinth, 0.50, 0.48, 0.12, Vector3(0, 0.18, 0), ma, 8); cyl(plinth, 0.34, 0.32, 0.62, Vector3(0, 0.55, 0), ma, 8); cyl(plinth, 0.44, 0.44, 0.07, Vector3(0, 0.89, 0), g, 8)
	treasure = model(place.treasure[0]); treasure.position.y = 0.93; plinth.add_child(treasure); _tune(treasure); _shine(treasure)
	cover = Node3D.new(); cover.position.y = 0.93; plinth.add_child(cover); var v := mat("velvet", Color(0.42, 0.07, 0.30), "", 0.95); var k := cyl(cover, 0.50, 0.22, 0.75, Vector3(0, 0.36, 0), v, 14); ball(cover, 0.225, Vector3(0, 0.72, 0), v); k.name = "Cloth"
	treasure.visible = false
func _shine(n: Node) -> void:
	if n is MeshInstance3D:
		for i in n.mesh.get_surface_count():
			var m: Material = n.mesh.surface_get_material(i)
			if m is BaseMaterial3D: m = m.duplicate(); m.metallic = 0.45 if place.treasure[2] == "gold" else 0.1; m.roughness = 0.3; m.emission_enabled = true; m.emission_texture = m.albedo_texture; m.emission = m.albedo_color if m.albedo_texture == null else Color.BLACK; m.emission_operator = BaseMaterial3D.EMISSION_OP_ADD; m.emission_energy_multiplier = 0.25; n.set_surface_override_material(i, m)
	for c in n.get_children(): _shine(c)

# ---------- ways
const CELL := 0.25
func _nav(r: Room) -> void:
	var a := AStarGrid2D.new(); a.region = Rect2i(0, 0, int(r.w / CELL) + 1, int(D / CELL) + 1); a.cell_size = Vector2(CELL, CELL); a.offset = Vector2(-r.w / 2, -D / 2); a.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_ONLY_IF_NO_OBSTACLES; a.default_compute_heuristic = AStarGrid2D.HEURISTIC_OCTILE; a.default_estimate_heuristic = AStarGrid2D.HEURISTIC_OCTILE; a.update(); r.nav = a
	for y in a.region.size.y:
		for x in a.region.size.x:
			if solid(r, a.get_point_position(Vector2i(x, y)), 0.31):
				a.set_point_solid(Vector2i(x, y))
func solid(r: Room, p: Vector2, m: float) -> bool:
	if absf(p.x) > r.w / 2 - m or absf(p.y) > D / 2 - m: 
		for d in r.doors:
			if p.distance_to(d.p) < 0.5:
				return false
		return true
	for s in r.spots:
		if _in(s, p, m):
			return true
	return r.id == gala and p.distance_to(Vector2(0, -0.9)) < 0.58 + m * 0.7
func _in(s: Spot, p: Vector2, m: float) -> bool: var q := (p - s.p).rotated(s.turn); return absf(q.x) < s.half.x + m - 0.05 and absf(q.y) < s.half.y + m - 0.05
func cell(r: Room, p: Vector2) -> Vector2i:
	var c := Vector2i(((p - r.nav.offset) / CELL).round()); c = c.clamp(Vector2i.ZERO, r.nav.region.size - Vector2i.ONE)
	if not r.nav.is_point_solid(c): return c
	var best := c; var bd := 1e9
	for y in range(-5, 6):
		for x in range(-5, 6):
			var q := c + Vector2i(x, y)
			if r.nav.is_in_boundsv(q) and not r.nav.is_point_solid(q):
				var d := r.nav.get_point_position(q).distance_to(p)
				if d < bd:
					bd = d; best = q
	return best
func path(room: int, a: Vector2, b: Vector2) -> PackedVector2Array: var r: Room = rooms[room]; var p := r.nav.get_point_path(cell(r, a), cell(r, b)); return p
# keeps a body out of walls and furniture
func push(room: int, p: Vector2, rad: float) -> Vector2:
	var r: Room = rooms[room]
	for s in r.spots:
		var q = (p - s.p).rotated(s.turn); var h: Vector2 = s.half + Vector2(rad, rad) - Vector2(0.05, 0.05)
		if absf(q.x) < h.x and absf(q.y) < h.y:
			if h.x - absf(q.x) < h.y - absf(q.y): q.x = h.x * (1.0 if q.x >= 0 else -1.0)
			else: q.y = h.y * (1.0 if q.y >= 0 else -1.0)
			p = s.p + q.rotated(-s.turn)
	if room == gala:
		var c := Vector2(0, -0.9); var d := p - c
		if d.length() < 0.62 + rad * 0.6:
			p = c + (d.normalized() if d.length() > 0.01 else Vector2.DOWN) * (0.62 + rad * 0.6)
	var x := r.w / 2 - rad; var z := D / 2 - rad; return Vector2(clampf(p.x, -x, x), clampf(p.y, -z, z))
func free_point(room: int, rng: RandomNumberGenerator) -> Vector2:
	var r: Room = rooms[room]
	for i in 40:
		var p := Vector2(rng.randf_range(-r.w / 2 + 0.7, r.w / 2 - 0.7), rng.randf_range(-D / 2 + 0.9, D / 2 - 0.6))
		if not solid(r, p, 0.42):
			return p
	return Vector2.ZERO
# next door on the way from room a to room b
var _way := {}
func next_door(a: int, b: int) -> Door:
	var k := a * 100 + b
	if _way.has(k): return doors[_way[k]] if _way[k] >= 0 else null
	var from := {b: -1}; var q := [b]
	while not q.is_empty():
		var c: int = q.pop_front()
		for d in rooms[c].doors:
			var o: Door = doors[d.other]
			if not from.has(o.room):
				from[o.room] = o.id; q.append(o.room)
	_way[k] = from.get(a, -1); return doors[_way[k]] if _way[k] >= 0 else null
func dist(a: int, b: int) -> int:
	var n := 0
	while a != b and n < 20: var d := next_door(a, b); a = doors[d.other].room; n += 1
	return n

# ---------- every picture
var sway := 0.0
var clock := 0.0
func tick(dt: float, seen: Array) -> void:
	clock += dt
	for r in rooms:
		var on: bool = r.id in seen
		r.node.visible = on
		if not on: continue
		r.lit = move_toward(r.lit, 1.0 - dark * 0.93, dt * 3.0); var fl := 1.0 + 0.02 * sin(clock * 11.0 + r.id)
		for l in r.lights: l.light_energy = l.get_meta("e") * (r.lit if not l.has_meta("fire") else 1.0 + 0.3 * sin(clock * 9.0)) * fl
		for g in r.glow: g.emission_energy_multiplier = 2.6 * maxf(0.02, r.lit - 0.07)
		r.chand.rotation.z = sin(clock * 1.1 + r.id) * 0.02 + sway * 0.5
	for d in doors:
		d.t = maxf(0, d.t - dt)
		if d.panel: d.panel.rotation.y = lerp_angle(d.panel.rotation.y, 1.75 if d.t > 0 else 0.0, 1 - exp(-dt * 12))
	for s in spots:
		if s.wob > 0: s.wob = maxf(0, s.wob - dt); s.node.rotation.z = sin(clock * 38.0) * 0.035 * minf(1, s.wob * 4); s.node.scale = Vector3.ONE * (1 + 0.02 * sin(clock * 30.0) * minf(1, s.wob * 4))
	for m in _win: m.set_shader_parameter("tm", clock)
	if treasure.visible and treasure.get_parent() == plinth: treasure.rotation.y += dt * 0.6
func set_shadows(on: bool) -> void:
	for r in rooms:
		r.lights[0].shadow_enabled = on
