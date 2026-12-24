class_name Guest extends Body
# party guests and the butler: wander, chat, watch. A guest who sees something raises suspicion
var butler := false
var walk := "walk_formal"
var mode := "idle"            # idle, walk, go, dance, listen, panic, hide, greet, clean
var t := 1.0
var goal_room := 0
var goal := Vector2.ZERO
var path := PackedVector2Array()
var pi_ := 0
var look := 0.0
var look_t := 0.0
var sees := 0.0               # 0..1 how alarming is what I see (colour of the cone)
var met := [0.0, 0.0]
var target = null
var cone: MeshInstance3D
var _cone_m: StandardMaterial3D
var spd := 1.05

func start(g: Dictionary, pa: Party, r: int) -> void:
	party = pa; who = g.name; walk = g.walk; var h: float = {"colonel": 1.62, "poet": 1.66, "dowager": 1.42, "butler": 1.74}[g.id]; setup(g.id, h, g.tint); add_stars(); rad = 0.28; room = r; p = pa.house.free_point(r, pa.rng); dir = pa.rng.randf() * TAU; look = dir; goal_room = r; t = pa.rng.randf_range(0.5, 3.0); spd = 1.05 * pa.rng.randf_range(0.9, 1.12)
	if butler: spd = 0.8
	else:
		cone = MeshInstance3D.new(); var st_ := SurfaceTool.new(); st_.begin(Mesh.PRIMITIVE_TRIANGLES); var n := 14
		for i in n:
			var a := lerpf(-COS, COS, float(i) / n); var b := lerpf(-COS, COS, float(i + 1) / n); st_.set_color(Color(1, 1, 1, 0.55)); st_.add_vertex(Vector3(0, 0, 0.2)); st_.set_color(Color(1, 1, 1, 0)); st_.add_vertex(Vector3(sin(a) * 2.7, 0, cos(a) * 2.7)); st_.set_color(Color(1, 1, 1, 0)); st_.add_vertex(Vector3(sin(b) * 2.7, 0, cos(b) * 2.7))
		cone.mesh = st_.commit(); _cone_m = StandardMaterial3D.new(); _cone_m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; _cone_m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; _cone_m.vertex_color_use_as_albedo = true; _cone_m.cull_mode = BaseMaterial3D.CULL_DISABLED; cone.material_override = _cone_m; cone.position.y = 0.045; cone.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(cone)
const COS := 1.05             # half of the field of view in radians
func can_see(q: Vector2, r: int) -> bool:
	if r != room or butler or party.house.dark > 0.5 or tipsy > 0 or helpless() or st == "door" or mode in ["listen", "dance", "panic"]: return false
	var v := q - p; return v.length() < 0.6 or fwd().angle_to(v) > -COS and fwd().angle_to(v) < COS
func goto(r: int, q: Vector2, m := "walk") -> void: goal_room = r; goal = q; mode = m; path = PackedVector2Array(); pi_ = 0; t = 14.0
func step_anim(_v: float) -> void: move("jog" if mode == "panic" else walk, 2.6 if mode == "panic" else 1.4)
func tick(dt: float) -> void:
	for i in 2: met[i] = maxf(0, met[i] - dt)
	sees = maxf(0, sees - dt * 1.4)
	if tumble(dt):
		if st == "stun" and not lying and clip != st_clip: play(st_clip)
		show_at(dt); _cone(); return
	t -= dt
	match mode:
		"idle":
			look_t -= dt
			if look_t <= 0:
				look_t = party.rng.randf_range(1.4, 3.4); look = dir + party.rng.randf_range(-1.5, 1.5)
				if absf(p.y) > 2.0:
					look = atan2(-p.x, -p.y) + party.rng.randf_range(-0.8, 0.8)
			dir = lerp_angle(dir, look, 1 - exp(-dt * 3.0))
			if tipsy > 0: play("dance_simple", 0.8)
			elif not clip in ["idle_a", "idle_subtle", "idle_foldarms", "idle_talking"]: play(["idle_a", "idle_subtle", "idle_foldarms"][party.rng.randi() % 3], 1.0, 0.3)
			if t <= 0: _next()
		"greet":
			if target: face(target.p - p, dt, 9)
			if t <= 0: mode = "idle"; t = 1.0
		"listen", "dance":
			if room != goal_room or p.distance_to(goal) > 0.25: _walk(dt, spd * 2.0)
			elif mode == "dance": dir = lerp_angle(dir, look, 1 - exp(-dt * 4)); play(["dance_charleston", "dance_simple", "dance_arm_pump", "dance_body_roll"][get_index() % 4], 1.0, 0.25); look += dt * 0.6
			else: face(Vector2(0, -0.9) - p, dt, 6); play("clapping" if party.ev_t < 3.0 else "idle_foldarms" if get_index() % 2 == 0 else "idle_subtle", 1.0, 0.3)
		"panic":
			if t <= 0 or (room == goal_room and p.distance_to(goal) < 0.4): _far()
			_walk(dt, 3.0)
		"clean":
			if target == null or not party.traps.has(target): target = null; mode = "idle"; t = 0.5
			elif p.distance_to(goal) > 0.7: _walk(dt, spd * 1.25)
			else:
				face(goal - p, dt); play("fixing_kneeling", 1.0, 0.25); target.clean += dt
				if target.clean > 1.7: party.swept(self, target); target = null; mode = "idle"; t = 1.2
		"hide":
			var s: House.Spot = target
			if p.distance_to(goal) > 0.3 or room != goal_room: _walk(dt, spd * 1.9)
			else:
				face(s.p - p, dt); play("chest_open", 1.0, 0.2); s.wob = 0.2; look_t += dt
				if look_t > 1.5:
					look_t = 0
					if s.trap:
						party.spring_furniture(self, s)
					if mode == "hide" and st == "free": party.hide_goal(self)
		_:
			if room == goal_room and p.distance_to(goal) < 0.22 or t <= 0: mode = "idle"; t = party.rng.randf_range(1.6, 5.0)
			else: _walk(dt, spd)
	show_at(dt); _cone()
func _cone() -> void:
	if cone == null: return
	cone.visible = party.house.dark < 0.5 and not helpless() and not mode in ["listen", "dance", "panic"] and tipsy <= 0; _cone_m.albedo_color = Color(1.0, 0.86, 0.55, 0.22).lerp(Color(1.0, 0.15, 0.10, 0.9), clampf(sees, 0, 1))
func _next() -> void:
	var r: int = room
	if butler:
		for q in party.traps:
			if q.room == room and q.where == "L":
				target = q; goto(room, q.p, "clean"); return
	if party.rng.randf() < (0.55 if butler else 0.34):
		var ds: Array = party.house.rooms[room].doors; r = party.house.doors[ds[party.rng.randi() % ds.size()].other].room
		if not butler and party.crowd(r) > 3:
			r = room
	# likes to stand with others
	var mates = party.guests.filter(func(g: Guest) -> bool: return g != self and g.room == r and g.mode == "idle" and not g.butler)
	if mates.size() > 0 and party.rng.randf() < 0.5 and not butler: var m: Guest = mates[party.rng.randi() % mates.size()]; var a = party.rng.randf() * TAU; goto(r, party.house.push(r, m.p + Vector2(sin(a), cos(a)) * 0.95, 0.4))
	else: goto(r, party.house.free_point(r, party.rng))
func _far() -> void:
	var r: int = room
	if party.rng.randf() < 0.6: var ds: Array = party.house.rooms[room].doors; r = party.house.doors[ds[party.rng.randi() % ds.size()].other].room
	goto(r, party.house.free_point(r, party.rng), "panic"); t = 5.0
func _walk(dt: float, v: float) -> void:
	var h: House = party.house; var g := goal; var d: House.Door = null
	if room != goal_room:
		d = h.next_door(room, goal_room)
		if d == null:
			goal_room = room; return
	if d: g = d.p + d.inward() * 0.25
	if path.is_empty() or path[path.size() - 1].distance_to(g) > 0.6: path = h.path(room, p, g); pi_ = 1
	while pi_ < path.size() and p.distance_to(path[pi_]) < 0.22: pi_ += 1
	var q := path[pi_] if pi_ < path.size() else g; var u := q - p
	for o in party.guests:
		if o != self and o.room == room and p.distance_to(o.p) < 0.5:
			u += (p - o.p).normalized() * 0.5
	if u.length() > 0.02: vel = u.normalized() * v
	face(vel, dt, 7); p = h.push(room, p + vel * dt, rad); move("jog" if v > 2.2 else walk, v)
	if d and p.distance_to(d.p) < 0.55: go_door(d); path = PackedVector2Array(); goal_room = goal_room
func entered() -> void: path = PackedVector2Array(); pi_ = 0
func greet(b: Body) -> void:
	if mode in ["idle", "walk", "greet"] and st == "free":
		target = b; mode = "greet"; t = 2.6; play("greeting", 1.0, 0.15, true)
