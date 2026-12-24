class_name Cockpit extends Node3D
# inside of the canopy with moving instruments; sits in the aircraft, same scale
var p: Plane3
var needles: Array = []
var hz: ShaderMaterial
var stick: Node3D
var card: MeshInstance3D
var lamp: StandardMaterial3D
var nat := "de"
func setup(pl: Plane3) -> void:
	p = pl; nat = Data.nat_of(p.D.id); var de := nat != "uk"; var s: PackedScene = load("res://assets/models/%s_c.glb" % p.D.id); var n := s.instantiate(); var src: MeshInstance3D = n if n is MeshInstance3D else n.find_children("*", "MeshInstance3D", true, false)[0]; var m := MeshInstance3D.new(); m.mesh = src.mesh; n.free(); m.rotation.y = PI; var mt := StandardMaterial3D.new(); mt.vertex_color_use_as_albedo = true; mt.vertex_color_is_srgb = true; mt.roughness = 0.62; mt.metallic_specular = 0.3; mt.cull_mode = BaseMaterial3D.CULL_DISABLED; m.set_surface_override_material(0, mt); m.set_surface_override_material(1, _tex("panel_" + p.D.id, 0.42)); m.set_surface_override_material(2, _tex("wall_" + nat, 0.22)); add_child(m)
	var tx: Texture2D = load("res://assets/tex/dials_%s.png" % nat); var lean: float = p.M.lean
	for i in 6:
		var x: Array = p.M.dials[i]; var h := Node3D.new(); h.position = Data.v3(x); h.rotation.x = -lean; add_child(h); var d := MeshInstance3D.new(); var q := QuadMesh.new(); q.size = Vector2.ONE * float(x[3]) * 2.0; d.mesh = _disc(); d.scale = Vector3.ONE * float(x[3]); d.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
		var t := StandardMaterial3D.new(); t.albedo_texture = tx; t.uv1_scale = Vector3(1.0 / 3.0, 0.5, 1); t.uv1_offset = Vector3((i % 3) / 3.0, (i / 3) * 0.5, 0); t.roughness = 0.4; t.emission_enabled = true; t.emission_texture = tx; t.emission_energy_multiplier = 0.30; t.emission_operator = BaseMaterial3D.EMISSION_OP_MULTIPLY; t.emission = Color.WHITE; d.material_override = t; h.add_child(d)
		if i == 1:
			var z := MeshInstance3D.new(); z.mesh = q; z.position.z = 0.002; hz = ShaderMaterial.new(); hz.shader = load("res://shaders/horizon.gdshader"); z.material_override = hz; z.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; h.add_child(z); needles.append(null)
		elif i == 3: card = d; d.position.z = 0.001; needles.append(_needle(h, float(x[3]) * 0.8, 0.0025, Color(0.95, 0.35, 0.2)))
		else: needles.append(_needle(h, float(x[3]) * 0.8, 0.004, Color(0.95, 0.95, 0.88)))
	needles.append(_needle(needles[2].get_parent(), float(p.M.dials[2][3]) * 0.5, 0.006, Color(0.95, 0.95, 0.88)))      # short hand of the altimeter
	stick = Node3D.new(); stick.position = Data.v3(p.M.stick); add_child(stick); var c := MeshInstance3D.new(); var cy := CylinderMesh.new(); cy.top_radius = 0.013; cy.bottom_radius = 0.018; cy.height = 0.30; cy.radial_segments = 7; c.mesh = cy; c.position.y = 0.15; c.material_override = _flat(Color(0.12, 0.12, 0.12)); stick.add_child(c)
	if de: var g := MeshInstance3D.new(); var cg := CylinderMesh.new(); cg.top_radius = 0.02; cg.bottom_radius = 0.017; cg.height = 0.13; cg.radial_segments = 8; g.mesh = cg; g.position.y = 0.34; g.rotation.x = -0.25; g.material_override = _flat(Color(0.05, 0.05, 0.05)); stick.add_child(g)
	else: var g := MeshInstance3D.new(); var to := TorusMesh.new(); to.inner_radius = 0.045; to.outer_radius = 0.066; to.rings = 14; to.ring_segments = 6; g.mesh = to; g.position.y = 0.36; g.rotation.x = PI / 2; g.material_override = _flat(Color(0.06, 0.06, 0.06)); stick.add_child(g)
	var L := MeshInstance3D.new(); var sp := SphereMesh.new(); sp.radius = 0.011; sp.height = 0.022; sp.radial_segments = 8; sp.rings = 4; L.mesh = sp; L.position = Data.v3(p.M.dials[1]) + Vector3(0, -0.075, 0.012); lamp = _flat(Color(0.25, 0.03, 0.02)); lamp.emission_enabled = true; lamp.emission = Color(1, 0.1, 0.05); L.material_override = lamp; add_child(L)
static var _dm: ArrayMesh
static func _disc() -> ArrayMesh:      # round dial, radius 1
	if _dm: return _dm
	var st := SurfaceTool.new(); st.begin(Mesh.PRIMITIVE_TRIANGLES); st.set_normal(Vector3.BACK)
	for i in 28:
		var tri := [Vector3.ZERO, Vector3(cos(TAU * (i + 1) / 28.0), sin(TAU * (i + 1) / 28.0), 0), Vector3(cos(TAU * i / 28.0), sin(TAU * i / 28.0), 0)]
		for p: Vector3 in tri: st.set_uv(Vector2(p.x, -p.y) * 0.452 + Vector2(0.5, 0.5)); st.add_vertex(p)
	_dm = st.commit(); return _dm
func _tex(n: String, glow: float) -> StandardMaterial3D:      # painted boards; a little light of their own, or they drown in the shade
	var m := StandardMaterial3D.new(); m.albedo_texture = load("res://assets/tex/%s.jpg" % n); m.albedo_color = Color(0.72, 0.72, 0.72); m.roughness = 0.6; m.metallic_specular = 0.35; m.cull_mode = BaseMaterial3D.CULL_DISABLED; m.emission_enabled = true; m.emission_texture = m.albedo_texture; m.emission_operator = BaseMaterial3D.EMISSION_OP_MULTIPLY; m.emission = Color.WHITE; m.emission_energy_multiplier = glow; return m
func _flat(c: Color) -> StandardMaterial3D: var m := StandardMaterial3D.new(); m.albedo_color = c; m.roughness = 0.7; return m
func _needle(h: Node3D, l: float, w: float, c: Color) -> Node3D:
	var n := Node3D.new(); n.position.z = 0.004; h.add_child(n); var m := MeshInstance3D.new(); var b := BoxMesh.new(); b.size = Vector3(w, l * 1.18, 0.001); m.mesh = b; m.position.y = l * 0.41; var t := _flat(c); t.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.material_override = t; m.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; n.add_child(m); return n
func draw(dt: float) -> void:
	var de := nat in ["de", "jp", "ru"]; var kmh := p.speed / Data.KMH; var f := p.fwd(); var agl := p.position.y; var k := 1 - exp(-dt * 9)
	_turn(0, deg_to_rad(-150 + 300 * (kmh / 1000.0 if de else kmh * 0.6214 / 600.0)), k); var al := agl if de else agl * 3.281; _turn(2, fmod(al, 1000.0) / 1000.0 * TAU, 1.0); needles[6].rotation.z = -al / 10000.0 * TAU
	card.rotation.z = lerp_angle(card.rotation.z, atan2(f.x, -f.z), k); _turn(4, deg_to_rad(-130 + 260 * (2.1 + 0.8 * p.speed / p.vmax * (1.0 + 0.1 * p.thr)) / 3.0), k); _turn(5, deg_to_rad(-120 + 240 * p.heat), k)
	hz.set_shader_parameter("roll", atan2(-p.q.x.y, p.q.y.y)); hz.set_shader_parameter("pitch", asin(clampf(f.y, -1, 1)) * 0.75); stick.rotation = stick.rotation.lerp(Vector3(clampf(p.w.x, -0.4, 1.0) * 0.32 - 0.05, 0, clampf(p.w.z, -2, 2) * 0.12), k); lamp.emission_energy_multiplier = 3.0 if p.hot or p.hp < p.D.hp * 0.3 and fmod(Time.get_ticks_msec() * 0.001, 0.5) < 0.25 else 0.0
func _turn(i: int, a: float, k: float) -> void: needles[i].rotation.z = lerp_angle(needles[i].rotation.z, -a, k)
