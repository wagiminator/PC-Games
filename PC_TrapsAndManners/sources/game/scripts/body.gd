class_name Body extends Actor
# somebody who walks through the house and can be caught by a trap
var party: Party
var who := ""
var room := 0
var p := Vector2.ZERO
var y := 0.0
var dir := 0.0                # looks along (sin, cos)
var vel := Vector2.ZERO
var rad := 0.30
var st := "free"              # free, stun, slide, up, fall, glue, zap, door, act, out
var st_t := 0.0
var st_clip := ""
var chain := 0
var lying := false
var shy := 0.0                # short safety after getting up
var slide_v := Vector2.ZERO
var after := 0.0              # stun after a flight or slide
var soot := 0.0
var custard := 0.0
var stink := 0.0
var sneeze := 0.0
var _sneeze_n := 0.0
var confuse := 0.0
var tipsy := 0.0
var door: House.Door
var door_half := false
var hitter = null
var stars: Node3D

func fwd() -> Vector2: return Vector2(sin(dir), cos(dir))
func face(v: Vector2, dt: float, k := 12.0) -> void:
	if v.length() > 0.01:
		dir = lerp_angle(dir, atan2(v.x, v.y), 1 - exp(-dt * k))
func busy() -> bool: return st != "free"
func helpless() -> bool: return st in ["stun", "slide", "up", "fall", "glue", "zap", "out"]
func is_thief() -> bool: return false
func go_door(d: House.Door) -> void:
	if st != "free": return
	st = "door"; st_t = 0.30; door = d; door_half = false; party.house.doors[d.id].t = 0.55; party.house.doors[d.other].t = 0.75; party.sound("door", room, -9.0, randf_range(0.95, 1.1))
func passage(s: House.Spot) -> void:
	var o: House.Spot = party.house.spots[s.passage]; s.wob = 0.5; o.wob = 0.6; party.sound("door", room, -6.0, 0.7); party.puff(room, s.p, 0.8); room = o.room; p = o.front; dir = o.turn; party.puff(room, o.p, 0.8); st = "stun"; st_t = 0.25; st_clip = "idle_a"; entered()
func entered() -> void: pass
func stun(t: float, clip_: String, lie := false) -> void: st = "stun"; st_t = t; st_clip = clip_; lying = lie; vel = Vector2.ZERO; play(clip_, 1.0, 0.08, true)
func slide(v: Vector2, t: float) -> void: st = "slide"; slide_v = v; after = t; st_t = 0.0; lying = true; play("hit_knockback" if v.length() > 6.5 else "slide", 1.2, 0.06, true)
func fly(t: float) -> void: st = "up"; st_t = 0.0; after = t; y = 0.02; play("freefall", 1.3, 0.08, true)
func lines(dt: float) -> void:      # things that run off
	soot = maxf(0, soot - dt); custard = maxf(0, custard - dt); stink = maxf(0, stink - dt); confuse = maxf(0, confuse - dt); tipsy = maxf(0, tipsy - dt); shy = maxf(0, shy - dt); sneeze = maxf(0, sneeze - dt)
	fx("soot", clampf(soot, 0, 1)); fx("custard", clampf(custard, 0, 1)); fx("stink", clampf(stink, 0, 1)); fx("zap", 1.0 if st == "zap" else 0.0)
# true while the body is not its own master
func tumble(dt: float) -> bool:
	lines(dt)
	match st:
		"free", "act": return false
		"door":
			st_t -= dt; var v := -door.inward(); var h: House = party.house
			if not door_half:
				p = p.move_toward(door.p + v * 0.45, dt * 4.2); face(v, dt, 20); step_anim(3.0)
				if st_t <= 0:
					door_half = true; st_t = 0.26; var o: House.Door = h.doors[door.other]; room = o.room; p = o.p - o.inward() * 0.45; dir = atan2(o.inward().x, o.inward().y); entered(); party.through(self, door, o)
			else:
				var o: House.Door = h.doors[door.other]; p = p.move_toward(o.p + o.inward() * 0.62, dt * 4.2); step_anim(3.0)
				if st_t <= 0: st = "free"
		"stun", "zap", "glue":
			st_t -= dt
			if lying and st_t < 0.75 and clip != "laytoidle" and has("laytoidle"): play("laytoidle", length("laytoidle") / 0.8, 0.15, true)
			if st_t <= 0: _up()
		"slide":
			var q := p + slide_v * dt; var c: Vector2 = party.house.push(room, q, rad); var hitw := c.distance_to(q) > 0.02 and slide_v.length() > 2.0
			if hitw: slide_v *= 0.25; party.sound("slap", room, -8, 0.6); party.quake(room, 0.25)
			p = c; slide_v = slide_v.move_toward(Vector2.ZERO, dt * 9.0)
			if slide_v.length() < 0.35: stun(after, "death_a", true); party.puff(room, p, 0.5)
		"up":
			st_t += dt; y += dt * (9.0 + st_t * 8.0)
			if y > 5.0:
				var ds: Array = party.house.rooms[room].doors; var d: House.Door = ds[party.rng.randi() % ds.size()]; room = party.house.doors[d.other].room; p = party.house.free_point(room, party.rng); st = "fall"; st_t = 0.0; y = 5.0; entered()
		"fall":
			st_t += dt; y -= dt * (3.0 + st_t * 16.0)
			if y <= 0: y = 0; stun(after, "death_a", true); party.puff(room, p, 1.1); party.quake(room, 0.6); party.sound("slap", room, 0, 0.5)
		"out": st_t -= dt; return true
	return st != "free"
func step_anim(_v: float) -> void: pass
func _up() -> void: st = "free"; lying = false; chain = 0; shy = 0.9; hitter = null
func show_at(dt: float) -> void:
	position = party.house.at(room, p, y); rotation.y = dir; adv(dt)
	if stars: stars.visible = (st == "stun" and lying) or confuse > 0; stars.rotation.y += dt * 5.0; stars.global_position = head.global_position + Vector3(0, 0.34, 0)
	if custard > 0 and st == "stun": pass
func add_stars() -> void:
	stars = Node3D.new(); add_child(stars); stars.top_level = true; var g: StandardMaterial3D = StandardMaterial3D.new(); g.albedo_color = Color(1, 0.85, 0.25); g.emission_enabled = true; g.emission = Color(1, 0.7, 0.1); g.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	for i in 5:
		var s := MeshInstance3D.new(); s.mesh = star_mesh(); s.material_override = g; var a := i * TAU / 5; s.position = Vector3(cos(a) * 0.34, 0.05 * sin(a * 2), sin(a) * 0.34); s.rotation.y = -a + PI / 2; stars.add_child(s)
	stars.visible = false
static var _star: ArrayMesh
static func star_mesh() -> ArrayMesh:
	if _star: return _star
	var st_ := SurfaceTool.new(); st_.begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in 10:
		var a := i * PI / 5; var b := (i + 1) * PI / 5; var ra := 0.07 if i % 2 == 0 else 0.03; var rb := 0.03 if i % 2 == 0 else 0.07; var A := Vector3(sin(a) * ra, cos(a) * ra, 0); var B := Vector3(sin(b) * rb, cos(b) * rb, 0)
		for v in [Vector3(0, 0, 0.02), A, B, Vector3(0, 0, -0.02), B, A]: st_.add_vertex(v)
	st_.generate_normals(); _star = st_.commit(); return _star
