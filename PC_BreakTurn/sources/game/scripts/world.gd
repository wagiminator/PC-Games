class_name World extends Node3D
# landscape, sea, sky, clouds, trees, houses, light
const S := 24000.0
const N := 2048
const PLACES := [["kanal", "Kanalküste", "Channel Coast"], ["fjord", "Norwegische Fjorde", "Norwegian Fjords"], ["winter", "Ardennen im Winter", "Ardennes in Winter"]]
const HOURS := [["Morgen", "Morning"], ["Mittag", "Midday"], ["Abend", "Evening"], ["Bedeckt", "Overcast"]]
# sun direction, sun colour, energy, sky top, mid, horizon, ambient, cloud light, cloud shade, cirrus
const LIGHT := [
	[Vector3(-0.72, 0.34, -0.45), Color(1.0, 0.83, 0.62), 1.35, Color(0.13, 0.29, 0.55), Color(0.42, 0.60, 0.80), Color(0.86, 0.79, 0.72), 0.95, Color(1.0, 0.93, 0.84), Color(0.55, 0.60, 0.72), 0.7],
	[Vector3(0.38, 0.80, 0.42), Color(1.0, 0.96, 0.88), 1.55, Color(0.07, 0.24, 0.56), Color(0.27, 0.51, 0.80), Color(0.68, 0.80, 0.90), 1.0, Color(1.0, 1.0, 1.0), Color(0.62, 0.70, 0.80), 0.45],
	[Vector3(0.80, 0.20, 0.38), Color(1.0, 0.62, 0.34), 1.45, Color(0.10, 0.19, 0.42), Color(0.45, 0.45, 0.60), Color(0.88, 0.70, 0.58), 0.9, Color(1.0, 0.84, 0.68), Color(0.48, 0.44, 0.56), 0.9],
	[Vector3(-0.35, 0.72, 0.40), Color(0.86, 0.90, 0.96), 0.85, Color(0.42, 0.50, 0.59), Color(0.56, 0.63, 0.70), Color(0.72, 0.77, 0.81), 1.25, Color(0.93, 0.95, 0.98), Color(0.55, 0.60, 0.67), 1.0]]
var id := "kanal"
var info := {}
var _h: PackedByteArray
var env: Environment
var sun: DirectionalLight3D
var mats: Array[ShaderMaterial] = []
var rings: Array[MeshInstance3D] = []
var sea: MeshInstance3D
var clouds: MultiMeshInstance3D
var _cl: Array = []              # [position, size, tile, flip, bright]
var _ct := 0.0
var cells := {}                  # trees that are shown: cell -> node
var _ctl: Image                 # r forest, g distance to the next road, b village
var _cd: PackedByteArray
var _hd: PackedByteArray         # hedges of the field tile, 512²
var _jobs := {}
var _tree: Array[ArrayMesh] = []
var _tq: Array = []
var tree_r := 1700.0
var hor := Color.WHITE
var hmat: ShaderMaterial
var sky_mat: ShaderMaterial

func height(x: float, z: float) -> float:
	var u := (1.0 - absf(fposmod(x / S + 0.5, 2.0) - 1.0)) * N - 0.5; var v := (1.0 - absf(fposmod(z / S + 0.5, 2.0) - 1.0)) * N - 0.5
	var i := clampi(int(u), 0, N - 2); var j := clampi(int(v), 0, N - 2); var a := clampf(u - i, 0, 1); var b := clampf(v - j, 0, 1); var k := (j * N + i) * 2; var m := k + N * 2
	return lerpf(lerpf(_h.decode_half(k), _h.decode_half(k + 2), a), lerpf(_h.decode_half(m), _h.decode_half(m + 2), a), b)
func ground(x: float, z: float) -> float: return maxf(height(x, z), 0.0)

func build(place: int, hour: int) -> void:
	id = PLACES[place][0]; info = JSON.parse_string(FileAccess.get_file_as_string("res://assets/world/%s.json" % id)); var img := Image.create_from_data(N / 2, N / 2, false, Image.FORMAT_RH, FileAccess.get_file_as_bytes("res://assets/world/%s_h.bin" % id)); img.resize(N, N, Image.INTERPOLATE_CUBIC); _h = img.get_data()
	_ctl = Image.new(); _ctl.load_webp_from_buffer(FileAccess.get_file_as_bytes("res://assets/world/%s_c.bin" % id)); _cd = _ctl.get_data(); var hi := Image.new(); hi.load_webp_from_buffer(FileAccess.get_file_as_bytes("res://assets/world/hedge.bin")); hi.convert(Image.FORMAT_L8); _hd = hi.get_data()
	var ht := ImageTexture.create_from_image(img)
	var L: Array = LIGHT[hour]; hor = L[5]
	# ---- sky and light
	env = Environment.new(); env.background_mode = Environment.BG_SKY; var sk := Sky.new(); sky_mat = ShaderMaterial.new(); sky_mat.shader = load("res://shaders/sky.gdshader")
	for q in [["top", L[3]], ["mid", L[4]], ["hor", L[5]], ["sun", L[1]], ["sdir", L[0]], ["cirrus", L[9]], ["noise", load("res://assets/tex/detail.png")]]: sky_mat.set_shader_parameter(q[0], q[1])
	sk.sky_material = sky_mat; sk.radiance_size = Sky.RADIANCE_SIZE_64; sk.process_mode = Sky.PROCESS_MODE_QUALITY; env.sky = sk
	env.ambient_light_source = Environment.AMBIENT_SOURCE_SKY; env.ambient_light_energy = L[6] * (1.0 if not G.is_gl() else 1.05); env.tonemap_mode = Environment.TONE_MAPPER_FILMIC; env.tonemap_white = 1.6; env.tonemap_exposure = 1.0
	env.fog_enabled = true; env.fog_mode = Environment.FOG_MODE_DEPTH; env.fog_light_color = L[5]; env.fog_light_energy = 1.0; env.fog_depth_begin = 600.0; env.fog_depth_end = 26000.0 if hour != 3 else 17000.0; env.fog_depth_curve = 1.1; env.fog_density = 1.0; env.fog_sky_affect = 0.0; env.fog_sun_scatter = 0.12
	var we := WorldEnvironment.new(); we.environment = env; add_child(we)
	sun = DirectionalLight3D.new(); sun.light_color = L[1]; sun.light_energy = L[2]; add_child(sun); sun.look_at_from_position(Vector3.ZERO, -(L[0] as Vector3)); sun.directional_shadow_mode = DirectionalLight3D.SHADOW_ORTHOGONAL; sun.directional_shadow_max_distance = 90.0; sun.shadow_bias = 0.04; sun.shadow_normal_bias = 1.0; sun.directional_shadow_pancake_size = 0.0
	# ---- ground: six nested grids
	var gm: Image = _ctl.duplicate(); gm.generate_mipmaps(); var gc := ImageTexture.create_from_image(gm); var ga: Texture2D = load("res://assets/tex/fields%s.png" % ("_w" if id == "winter" else "")); var dt: Texture2D = load("res://assets/tex/detail.png")
	var n := 48 if G.quality == 0 else 72 if G.quality == 1 else 96; var full := _grid(n, false); var ring := _grid(n, true)
	for l in 7:
		var c := 1536.0 / n * pow(2, l) * 0.75; var m := ShaderMaterial.new(); m.shader = load("res://shaders/terrain.gdshader")
		for q in [["hmap", ht], ["fields", ga], ["kind", place], ["ctl", gc], ["detail", dt], ["cell", c], ["ext", c * n * 0.5], ["sea", 1.0 if info.water else 0.0], ["snow", 1.0 if id == "winter" else 0.0]]: m.set_shader_parameter(q[0], q[1])
		var mi := MeshInstance3D.new(); mi.mesh = full if l == 0 else ring; mi.material_override = m; mi.scale = Vector3(c, 1, c); mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; mi.custom_aabb = AABB(Vector3(-n, -900, -n), Vector3(2 * n, 3600, 2 * n)); add_child(mi); mats.append(m); rings.append(mi)
	if info.water:
		var pm := PlaneMesh.new(); pm.size = Vector2(80000, 80000); pm.subdivide_width = 40; pm.subdivide_depth = 40; sea = MeshInstance3D.new(); sea.mesh = pm; sea.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; hmat = ShaderMaterial.new(); hmat.shader = load("res://shaders/water.gdshader")
		var deep := Color(0.035, 0.12, 0.18) if id == "kanal" else Color(0.02, 0.09, 0.13)
		for q in [["hmap", ht], ["wave", load("res://assets/tex/water_n.png")], ["beach", Color(0.74, 0.70, 0.56) if id == "kanal" else Color(0.33, 0.36, 0.25)], ["deep", deep.lerp(L[5] * 0.3, 0.2)], ["shal", Color(0.12, 0.36, 0.36) if id == "kanal" else Color(0.08, 0.26, 0.26)], ["skyc", (L[4] as Color).lerp(L[5], 0.5)]]: hmat.set_shader_parameter(q[0], q[1])
		sea.material_override = hmat; add_child(sea); _ships()
	_clouds(L, hour); _houses(); _trees_init()

func _grid(n: int, hole: bool) -> ArrayMesh:
	var v := PackedVector3Array(); var ix := PackedInt32Array(); var h := n / 2; var q := n / 4 - 1     # the hole is a little smaller than the finer grid
	for j in n + 1: for i in n + 1: v.append(Vector3(i - h, 0, j - h))
	for j in n: for i in n:
		if hole and absi(2 * (i - h) + 1) < 2 * q and absi(2 * (j - h) + 1) < 2 * q: continue
		var a := j * (n + 1) + i; ix.append_array([a, a + 1, a + n + 2, a, a + n + 2, a + n + 1])
	var A := []; A.resize(Mesh.ARRAY_MAX); A[Mesh.ARRAY_VERTEX] = v; A[Mesh.ARRAY_INDEX] = ix; var nn := PackedVector3Array(); nn.resize(v.size()); nn.fill(Vector3.UP); A[Mesh.ARRAY_NORMAL] = nn; var m := ArrayMesh.new(); m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, A); return m

static func mesh_of(v: PackedVector3Array, c: PackedColorArray, smooth := false) -> ArrayMesh:      # loose triangles with colours
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES)
	if smooth: st.set_smooth_group(0)
	else: st.set_smooth_group(-1)
	for i in v.size(): st.set_color(c[i]); st.add_vertex(v[i])
	st.generate_normals(); var mt := StandardMaterial3D.new(); mt.vertex_color_use_as_albedo = true; mt.roughness = 0.9; st.set_material(mt); return st.commit()
static func box(v: PackedVector3Array, c: PackedColorArray, a: Vector3, b: Vector3, col: Color, top := Color(0, 0, 0, 0)) -> void:
	var p := [Vector3(a.x, a.y, a.z), Vector3(b.x, a.y, a.z), Vector3(b.x, a.y, b.z), Vector3(a.x, a.y, b.z), Vector3(a.x, b.y, a.z), Vector3(b.x, b.y, a.z), Vector3(b.x, b.y, b.z), Vector3(a.x, b.y, b.z)]
	for f in [[0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7], [4, 5, 6, 7]]:
		for k in [0, 1, 2, 0, 2, 3]: v.append(p[f[k]]); c.append(top if f[0] == 4 and top.a > 0 else col)

func _houses() -> void:
	var raw := FileAccess.get_file_as_bytes("res://assets/world/%s_b.bin" % id).to_float32_array(); var n := raw.size() / 5; var white := id == "winter"
	var kinds: Array = []
	var roofs := [Color(0.52, 0.27, 0.19), Color(0.42, 0.25, 0.19), Color(0.33, 0.33, 0.36), Color(0.45, 0.35, 0.25)] if id != "fjord" else [Color(0.28, 0.27, 0.27), Color(0.35, 0.22, 0.18), Color(0.25, 0.32, 0.26), Color(0.3, 0.3, 0.33)]
	var walls := [Color(0.82, 0.78, 0.68), Color(0.70, 0.55, 0.45), Color(0.78, 0.76, 0.72), Color(0.66, 0.62, 0.54)] if id != "fjord" else [Color(0.62, 0.20, 0.15), Color(0.80, 0.68, 0.38), Color(0.86, 0.85, 0.81), Color(0.55, 0.18, 0.14)]
	for k in 5:
		var v := PackedVector3Array(); var c := PackedColorArray(); var w: float = [5.0, 4.4, 6.0, 5.0, 7.0][k]; var l: float = [8.0, 7.0, 12.0, 10.0, 16.0][k]; var h: float = [5.5, 4.0, 5.0, 6.0, 9.0][k]; var r: Color = roofs[k % 4] if not white else Color(0.88, 0.90, 0.94); var g: Color = walls[k % 4]
		box(v, c, Vector3(-w, -6, -l), Vector3(w, h, l), g); var y := h + w * 0.85; var e := 0.6
		var A := Vector3(-w - e, h - 0.4, -l - e); var B := Vector3(w + e, h - 0.4, -l - e); var C := Vector3(w + e, h - 0.4, l + e); var D := Vector3(-w - e, h - 0.4, l + e); var E := Vector3(0, y, -l - e); var F := Vector3(0, y, l + e)
		for q in [A, E, F, A, F, D, B, C, F, B, F, E]: v.append(q); c.append(r)
		for q in [A, B, E, C, D, F]: v.append(q); c.append(g)
		if k == 4: box(v, c, Vector3(-3.4, -6, -l - 7), Vector3(3.4, 20, -l), g.darkened(0.1))
		if k == 4:      # spire
			var q := [Vector3(-3.6, 20, -l - 7.2), Vector3(3.6, 20, -l - 7.2), Vector3(3.6, 20, -l + 0.2), Vector3(-3.6, 20, -l + 0.2)]
			for i in 4: v.append_array([q[i], q[(i + 1) % 4], Vector3(0, 36, -l - 3.5)]); c.append_array([Color(0.3, 0.32, 0.36), Color(0.3, 0.32, 0.36), Color(0.3, 0.32, 0.36)])
		kinds.append(mesh_of(v, c))
	var L: Array = [[], [], [], [], []]
	for i in n:
		var x := raw[i * 5]; var z := raw[i * 5 + 1]; var s := raw[i * 5 + 4]; L[int(raw[i * 5 + 3])].append(Transform3D(Basis(Vector3.UP, raw[i * 5 + 2]).scaled(Vector3(s, s, s)), Vector3(x, height(x, z), z)))
	for k in 5:
		if L[k].is_empty(): continue
		var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.mesh = kinds[k]; mm.instance_count = L[k].size()
		for i in L[k].size(): mm.set_instance_transform(i, L[k][i])
		var mi := MultiMeshInstance3D.new(); mi.multimesh = mm; mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(mi)

func _ships() -> void:
	var v := PackedVector3Array(); var c := PackedColorArray(); var hull := Color(0.28, 0.30, 0.32); var deck := Color(0.42, 0.36, 0.28)
	var p := [Vector3(-7, 0, 55), Vector3(7, 0, 55), Vector3(8, 0, -30), Vector3(0, 0, -62), Vector3(-8, 0, -30)]
	for i in 5:
		var a: Vector3 = p[i]; var b: Vector3 = p[(i + 1) % 5]; var a1 := a + Vector3(0, 8, 0); var b1 := b + Vector3(0, 8, 0)
		if i in [2, 3]: a1.y += 2; b1.y += 2
		for q in [a, b1, b, a, a1, b1]: v.append(q); c.append(hull)
	for t in [[0, 1, 2], [0, 2, 4], [2, 3, 4]]: for i in [t[0], t[1], t[2]]: v.append(p[i] + Vector3(0, 7.2, 0)); c.append(deck)
	box(v, c, Vector3(-5, 7, 8), Vector3(5, 17, 30), Color(0.72, 0.72, 0.70)); box(v, c, Vector3(-4, 17, 8), Vector3(4, 21, 16), Color(0.72, 0.72, 0.70)); box(v, c, Vector3(-2, 17, 20), Vector3(2, 29, 25), Color(0.2, 0.2, 0.22)); box(v, c, Vector3(-0.4, 8, -26), Vector3(0.4, 30, -25), Color(0.3, 0.25, 0.2)); box(v, c, Vector3(-0.4, 8, 42), Vector3(0.4, 28, 43), Color(0.3, 0.25, 0.2))
	var m := mesh_of(v, c); (m.surface_get_material(0) as StandardMaterial3D).cull_mode = BaseMaterial3D.CULL_DISABLED; var spots := [[-2500, 3600, 0.6], [900, 4600, 0.75], [4200, 3900, 0.5], [2000, 6900, 2.2], [-5600, 5600, 2.5]] if id == "kanal" else [[-2600, 2500, 1.2], [2900, 4700, 0.5], [-4300, -3500, 0.2]]
	for q in spots:
		var s := MeshInstance3D.new(); s.mesh = m; s.position = Vector3(q[0], -0.5, q[1]); s.rotation.y = q[2] * PI; add_child(s)
		var w := MeshInstance3D.new(); var pm := PlaneMesh.new(); pm.size = Vector2(46, 330); w.mesh = pm; var mt := StandardMaterial3D.new(); mt.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; mt.albedo_color = Color(0.9, 0.95, 1.0, 0.55); mt.albedo_texture = _wake(); mt.roughness = 1.0; w.material_override = mt; w.position = Vector3(0, 1.4, 105); s.add_child(w)
func _wake() -> ImageTexture:
	var im := Image.create_empty(32, 128, false, Image.FORMAT_RGBA8)
	for y in 128: for x in 32:
		var f := y / 128.0; var d := absf(x - 15.5) / 15.5; var e := 0.25 + 0.7 * f; im.set_pixel(x, y, Color(1, 1, 1, clampf((exp(-pow((d - e) * 9, 2)) * 0.9 + 0.35 * float(d < e) * (1 - f)) * (1 - f), 0, 1)))
	return ImageTexture.create_from_image(im)

func _clouds(L: Array, hour: int) -> void:
	var r := RandomNumberGenerator.new(); r.seed = 77 + hour * 5 + id.length(); var n: int = [46, 40, 48, 74][hour]; var base: float = {"kanal": 1150.0, "fjord": 1750.0, "winter": 1250.0}[id]
	for i in n:
		var a := r.randf() * TAU; var d := sqrt(r.randf()) * 12500.0; var c := Vector3(cos(a) * d, base + r.randf_range(-120, 260), sin(a) * d); var big := r.randf_range(0.7, 1.7); var k := r.randi_range(4, 8) if G.quality > 0 else 3
		for j in k:
			var s := r.randf_range(420, 760) * big * (1.0 if j > 0 else 1.3); var o := Vector3(r.randfn(0, 260), r.randfn(0, 40), r.randfn(0, 260)) * big if j > 0 else Vector3.ZERO; _cl.append([c + o + Vector3(0, s * 0.18, 0), s, r.randi_range(0, 5), r.randf(), r.randf_range(0.88, 1.08)])
	var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.use_custom_data = true; var q := QuadMesh.new(); q.size = Vector2.ONE; mm.mesh = q; mm.instance_count = _cl.size(); clouds = MultiMeshInstance3D.new(); clouds.multimesh = mm; clouds.custom_aabb = AABB(Vector3(-20000, 0, -20000), Vector3(40000, 5000, 40000))
	var m := ShaderMaterial.new(); m.shader = load("res://shaders/cloud.gdshader"); m.set_shader_parameter("tex", load("res://assets/tex/clouds.png")); m.set_shader_parameter("lit", L[7]); m.set_shader_parameter("shade", L[8]); m.set_shader_parameter("hor", L[5]); m.set_shader_parameter("thick", 0.95); m.render_priority = -1; clouds.material_override = m; clouds.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(clouds); _sort(Vector3.ZERO)
func _sort(e: Vector3) -> void:      # far ones first: distance in the high part of the key, number in the low part
	var k := PackedInt64Array(); k.resize(_cl.size())
	for i in _cl.size(): k[i] = (1000000000 - int((_cl[i][0] as Vector3).distance_squared_to(e))) * 4096 + i
	k.sort(); var mm := clouds.multimesh
	for j in k.size():
		var c: Array = _cl[int(posmod(k[j], 4096))]
		mm.set_instance_transform(j, Transform3D(Basis.from_scale(Vector3(c[1], c[1] * 0.86, 1)), c[0])); mm.set_instance_custom_data(j, Color((c[2] + 0.5) / 6.0, c[3], c[4], 1))
func in_cloud(p: Vector3) -> float:
	var f := 0.0
	for c in _cl:
		var d: Vector3 = p - c[0]; d.y *= 1.9; var r: float = c[1] * 0.30; var l := d.length_squared()
		if l < r * r: f += 1.0 - sqrt(l) / r
	return clampf(f * 1.3, 0, 1)

func _trees_init() -> void:
	tree_r = [0.0, 1100.0, 1700.0, 2300.0][G.quality]; var w := id == "winter"
	for k in 2:
		var v := PackedVector3Array(); var c := PackedColorArray()
		if k == 1:      # conifer: two cones
			for q in [[0.5, 9.0, 4.0], [6.0, 16.5, 2.7]]:
				for i in 6:
					var a := TAU * i / 6.0; var b := TAU * (i + 1) / 6.0; var col := Color(0.10, 0.17, 0.09) if not w else Color(0.17, 0.22, 0.19); var tip := Color(0.17, 0.26, 0.13) if not w else Color(0.72, 0.77, 0.80)
					v.append_array([Vector3(cos(a) * q[2], q[0], sin(a) * q[2]), Vector3(0, q[1], 0), Vector3(cos(b) * q[2], q[0], sin(b) * q[2])]); c.append_array([col, tip, col])
		else:
			var top := Vector3(0, 13, 0); var bot := Vector3(0, 1.0, 0); var c0 := Color(0.13, 0.20, 0.08) if not w else Color(0.24, 0.21, 0.19); var c1 := Color(0.24, 0.34, 0.13) if not w else Color(0.62, 0.63, 0.64)
			for i in 6:
				var a := TAU * i / 6.0; var b := TAU * (i + 1) / 6.0; var p := func(t: float, y: float, r: float) -> Vector3: return Vector3(cos(t) * r, y, sin(t) * r)
				var L0: Vector3 = p.call(a, 4.5, 5.0); var L1: Vector3 = p.call(b, 4.5, 5.0); var U0: Vector3 = p.call(a + 0.4, 9.8, 4.2); var U1: Vector3 = p.call(b + 0.4, 9.8, 4.2)
				v.append_array([bot, L0, L1, L0, U0, L1, L1, U0, U1, U0, top, U1]); c.append_array([c0, c0, c0, c0, c1, c0, c0, c1, c1, c1, c1, c1])
		var m := mesh_of(v, c, true); var mt := ShaderMaterial.new(); mt.shader = load("res://shaders/foliage.gdshader"); mt.set_shader_parameter("fade0", tree_r * 0.72); mt.set_shader_parameter("fade1", tree_r); m.surface_set_material(0, mt); _tree.append(m)
func _trees(e: Vector3) -> void:
	if tree_r <= 0: return
	if e.y - ground(e.x, e.z) > tree_r:
		for k in cells: for n in cells[k]: n.queue_free()
		cells.clear(); _tq.clear(); return
	var want := {}; var a := int(floorf((e.x - tree_r + S / 2) / 1000)); var b := int(floorf((e.x + tree_r + S / 2) / 1000)); var c := int(floorf((e.z - tree_r + S / 2) / 1000)); var d := int(floorf((e.z + tree_r + S / 2) / 1000))
	for j in range(maxi(c, 0), mini(d, 23) + 1): for i in range(maxi(a, 0), mini(b, 23) + 1): want[j * 24 + i] = true
	for k in cells.keys(): if not want.has(k): for n in cells[k]: n.queue_free()
	for k in cells.keys(): if not want.has(k): cells.erase(k)
	for k in want: if not cells.has(k) and not _jobs.has(k) and _jobs.size() < 3: _jobs[k] = WorkerThreadPool.add_task(_plant.bind(k))      # planted beside the game
# the trees of one square kilometre: always the same, from the control map and the hedges
func _plant(k: int) -> void:
	var r := RandomNumberGenerator.new(); r.seed = 9001 + k * 131; var fj := id == "fjord"; var con: float = 0.9 if fj else 0.8 if id == "winter" else 0.12; var st := 1 if G.quality >= 2 else 2; var B: Array = [PackedFloat32Array(), PackedFloat32Array()]
	var x0 := (k % 24) * 1000.0 - S / 2; var z0 := (k / 24) * 1000.0 - S / 2; var n := 48 if fj else 53; var d := 1000.0 / n; var W := 2048; var i := 0
	for a in n: for b in n:
		var x := x0 + (a + r.randf()) * d; var z := z0 + (b + r.randf()) * d; var c := (clampi(int((z / S + 0.5) * W), 0, W - 1) * W + clampi(int((x / S + 0.5) * W), 0, W - 1)) * 4; var die := r.randf(); var con_ := r.randf(); var s := r.randf_range(0.75, 1.35)
		var f := _cd[c] / 255.0; var vl := _cd[c + 2] / 255.0; f = smoothstep(0.30, 0.62, f) * 0.95
		if not fj: f = maxf(f, _hd[(int(fposmod(z, 6000.0) * 0.0853333) & 511) * 512 + (int(fposmod(x, 6000.0) * 0.0853333) & 511)] / 255.0 * 0.55 * (1.0 - vl) * (smoothstep(0.55, 0.9, _cd[c + 3] / 255.0) if id == "kanal" else 1.0))
		f = maxf(f, vl * 0.16)
		if die > f or _cd[c + 1] < 44: continue
		i += 1
		if i % st: continue
		var y := height(x, z)
		if y < 3.0: continue
		if st == 2: s *= 1.3
		var an := s * 77.0; var co := cos(an) * s; var si := sin(an) * s; B[1 if con_ < con else 0].append_array(PackedFloat32Array([co, 0, si, x, 0, s, 0, y - 0.8, -si, 0, co, z]))
	_planted.call_deferred(k, B)
func _planted(k: int, B: Array) -> void:
	if not _jobs.has(k): return
	WorkerThreadPool.wait_for_task_completion(_jobs[k]); _jobs.erase(k); var L: Array = []
	for ty in 2:
		if B[ty].is_empty(): continue
		var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.mesh = _tree[ty]; mm.instance_count = B[ty].size() / 12; mm.buffer = B[ty]; var mi := MultiMeshInstance3D.new(); mi.multimesh = mm; mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(mi); L.append(mi)
	cells[k] = L
func _exit_tree() -> void:
	for k in _jobs: WorkerThreadPool.wait_for_task_completion(_jobs[k])
	_jobs.clear()

func follow(e: Vector3, dt: float) -> void:
	for l in rings.size():
		var c: float = rings[l].scale.x; var g := c * 2.0; rings[l].position = Vector3(roundf(e.x / g) * g, 0, roundf(e.z / g) * g); mats[l].set_shader_parameter("eye", e)
	if sea: sea.position = Vector3(roundf(e.x / 2000) * 2000, 0, roundf(e.z / 2000) * 2000); hmat.set_shader_parameter("eye", e)
	_ct -= dt
	if _ct <= 0: _ct = 0.6; _sort(e)
	_trees(e)
func quality() -> void:
	sun.shadow_enabled = G.quality >= 1; env.glow_enabled = G.quality >= 2; env.glow_intensity = 0.5; env.glow_bloom = 0.0; env.glow_hdr_threshold = 1.1; env.glow_blend_mode = Environment.GLOW_BLEND_MODE_ADDITIVE
