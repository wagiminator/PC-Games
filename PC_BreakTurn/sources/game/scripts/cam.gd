class_name Cam extends Camera3D
# reads the player's hands, steers his aircraft, shows it from behind or from the cockpit
var battle: Battle
var aim := Vector3.FORWARD
var up := Vector3.UP
var cf := Vector3.FORWARD         # smoothed direction of the chase camera
var md := Vector2()               # mouse movement since the last picture
var by_stick := false
var look := Vector2()             # looking around: yaw, pitch
var head := Vector2()             # cockpit: the head turns a little towards the aim
var pit: Cockpit
var cockpit := false
var zoom := 0.0
var _p: Plane3
var _dead := 0.0
var _orb := 0.0
var auto := false                 # test pilot steers

func _ready() -> void: fov = 60; far = 32000; near = 0.25; current = true
func attach(p: Plane3) -> void:
	if pit: pit.queue_free(); pit = null
	if is_instance_valid(_p): _p.body.visible = true; _p.mat.set_shader_parameter("ghost", 0.0); _p.glass.set_shader_parameter("ghost", 0.0); _p.inside(false)
	_p = p; aim = p.fwd(); cf = aim; up = Vector3.UP if absf(aim.y) < 0.9 else p.q.y; look = Vector2(); head = Vector2(); _dead = 0; pit = Cockpit.new(); p.vis.add_child(pit); pit.setup(p); set_view(G.view == 1)
func set_view(c: bool) -> void:
	ghost = 0; _p.mat.set_shader_parameter("ghost", 0.0); _p.glass.set_shader_parameter("ghost", 0.0); cockpit = c; pit.visible = c; near = 0.07 if c else 0.4; _p.inside(c)
	for m in _p.props: m.set_shader_parameter("see", 0.38 if c else 1.0)
	_p.snd.volume_db = -7.0 if c else -4.0
func _unhandled_input(e: InputEvent) -> void:
	if e is InputEventMouseMotion: md += e.relative; by_stick = false if e.relative.length() > 1.5 else by_stick

func control(dt: float) -> void:
	var p := battle.player
	if p != _p: attach(p)
	if not p.alive: p.trigger = false; md = Vector2(); return
	var st := Vector2(Input.get_axis("st_l", "st_r"), Input.get_axis("st_u", "st_d"))      # down = stick back = nose up
	if G.args.has("stick"): st = G.args.stick
	var l := st.length()
	if l > 0.12: by_stick = true; st = st / l * pow(clampf((l - 0.12) / 0.86, 0, 1), 1.5)
	else: st = Vector2.ZERO
	var inv := -1.0 if G.invert else 1.0; var f := p.fwd(); var rx := basis.x if cockpit else f.cross(up).normalized(); var uy := basis.y if cockpit else up
	if by_stick:
		var r := f.cross(up).normalized() if not cockpit else p.q.x; var u := r.cross(f).normalized(); var a := deg_to_rad(42.0) * clampf(G.sens, 0.6, 1.4)
		var want := (f * cos(minf(st.length() * a, 1.2)) + (r * st.x + u * st.y * inv) * (sin(minf(st.length() * a, 1.2)) / maxf(st.length(), 0.001))).normalized() if st.length() > 0.01 else f
		if not cockpit and G.level < 3:      # from outside there is no sight in front of the eye: a little help near the mark
			var e := battle.sel
			if e and e.alive and e.position.distance_to(p.position) < 850:
				var to := lead_dir(p, e); var an := f.angle_to(to); var hp_: float = [0.55, 0.42, 0.25][G.level] * (1.0 - smoothstep(deg_to_rad(5.0), deg_to_rad(11.0), an)) * (1.0 - smoothstep(0.35, 0.9, st.length()))
				if hp_ > 0.01: want = want.slerp(to, hp_).normalized()
		aim = aim.slerp(want, 1 - exp(-dt * 12)) if aim.angle_to(want) > 0.0005 else want
	else:
		var s := 0.00135 * G.sens; aim = aim.rotated(uy.normalized(), -md.x * s).rotated(rx.normalized(), -md.y * s * inv).normalized()
		var lim := deg_to_rad(68.0 if not cockpit else 48.0); var a := f.angle_to(aim)
		if a > lim: aim = f.slerp(aim, lim / a).normalized()
	md = Vector2()
	# the picture turns level again, but not in the middle of a loop
	up = (up - aim * up.dot(aim)).normalized(); var lv := Vector3.UP - aim * aim.y; var k := smoothstep(0.03, 0.35, lv.length()) * (1.0 - 0.85 * absf(st.y))
	if lv.length() > 0.02 and k > 0:
		lv = lv.normalized(); var an := up.signed_angle_to(lv, aim); up = up.rotated(aim, clampf(an, -1.8 * dt * k * 1.6, 1.8 * dt * k * 1.6))
	var lw := Vector3() if by_stick or auto else _a0.cross(aim) / maxf(dt, 0.001); p.lead_w = p.lead_w.lerp(lw.limit_length(1.2) if lw.length() < 6 else Vector3(), 1 - exp(-dt * 7)); _a0 = aim; p.aim = aim
	if auto: return
	p.thr = Input.get_action_strength("boost") - Input.get_action_strength("brake"); p.trigger = Input.is_action_pressed("fire") or G.args.get("fire", false)
	if Input.is_action_just_pressed("roll_l"): p.roll_away(-1.0)
	if Input.is_action_just_pressed("roll_r"): p.roll_away(1.0)
	if Input.is_action_pressed("rocket"): battle.rocket(p, _rocket_target())
	if Input.is_action_just_pressed("target"): battle.next_target(); G.sfx("lock", -10)
	if Input.is_action_just_pressed("cover"): battle.command("cover")
	if Input.is_action_just_pressed("attack"): battle.command("attack")
	if Input.is_action_just_pressed("view"): G.view = 1 - G.view; G.save_cfg(); set_view(G.view == 1)
static func lead_dir(p: Plane3, e: Plane3) -> Vector3: return (e.position + e.vel * (e.position.distance_to(p.position) / (Battle.BV + p.speed)) - p.position).normalized()
# the distance at which gun mark and lead mark are drawn: that of the target, so that both and the target itself lie in one line
func reach() -> float:
	var e := battle.sel; var p := battle.player
	return clampf(e.position.distance_to(p.position), 120.0, 900.0) if e and e.alive and p.fwd().angle_to(e.position - p.position) < 0.6 else 700.0
var _rch := 700.0
func scr(at: Vector3) -> Vector2:      # place in the picture, 1 = half the height; behind the camera: far outside
	var l := basis.transposed() * (at - position); var k := 1.0 / tan(deg_to_rad(fov) * 0.5)
	if l.z < -0.05 * l.length(): var q := Vector2(l.x, -l.y) / -l.z * k; return q if q.length() < 6 else q.normalized() * 6
	return Vector2(l.x, -l.y).normalized() * 6
func _rocket_target() -> Plane3:
	var p := battle.player; var best: Plane3 = null; var b := 0.30
	for e in battle.planes:
		if e.team == 0 or not e.alive: continue
		var d := e.position - p.position; var a := p.fwd().angle_to(d.normalized())
		if d.length() < 750 and a < b: b = a; best = e
	return best
# help near the ground: the same rule the computer pilots use
func assist() -> void:
	var p := battle.player
	if p.alive and G.assist: p.aim = _ground(p, p.aim)
	pull = p.alive and _danger(p)
var pull := false
var _a0 := Vector3.FORWARD
var ghost := 0.0
func _danger(p: Plane3) -> bool:
	for s in [0.7, 1.4, 2.1]:
		var c: Vector3 = p.position + p.vel * float(s)
		if c.y < battle.world.ground(c.x, c.z) + 12: return true
	return false
func _ground(p: Plane3, want: Vector3) -> Vector3:
	var need := 0.0
	for s in [0.6, 1.2, 2.0, 2.9]:
		var c: Vector3 = p.position + p.vel * s; var cl := c.y - battle.world.ground(c.x, c.z); var m: float = 14.0 + 13.0 * s
		if cl < m: need = maxf(need, clampf((m - cl) / m * (1.6 - s * 0.25), 0, 1.5))
	return want if need <= 0 else (want * (1 - minf(need, 0.8)) + (Vector3(want.x, 0, want.z).normalized() * 0.5 + Vector3.UP) * need * 1.4).normalized()

func follow(dt: float) -> void:
	var p := battle.player
	if p != _p: attach(p)
	if not p.alive:      # watch the wreck
		_dead += dt; _orb += dt * 0.35
		if cockpit: set_view(false)
		var c := p.position; var o := Vector3(cos(_orb), 0.35, sin(_orb)) * 48.0
		if _dead < dt * 1.5: _orb = atan2(position.z - c.z, position.x - c.x); o = Vector3(cos(_orb), 0.35, sin(_orb)) * 48.0
		var want := c + o; want.y = maxf(want.y, battle.world.ground(want.x, want.z) + 8); position = position.lerp(want, 1 - exp(-dt * 3)); look_at(c, Vector3.UP); return
	var lk := Vector2(Input.get_axis("lk_l", "lk_r"), Input.get_axis("lk_u", "lk_d")); lk = lk * lk.length() if lk.length() > 0.15 else Vector2.ZERO
	var tgt := Vector2(-lk.x * 2.6, -lk.y * 1.1)
	if Input.is_action_pressed("back"): tgt = Vector2(PI, 0.0)
	if G.args.has("look"): tgt = Vector2(float(String(G.args.look).get_slice(",", 0)), float(String(G.args.look).get_slice(",", 1)))
	look = look.lerp(tgt, 1 - exp(-dt * 9)); var sh := Vector3(randf_range(-1, 1), randf_range(-1, 1), 0) * battle.shake * battle.shake; battle.shake = maxf(0, battle.shake - dt * 1.8)
	if p.trigger and not p.hot: sh += Vector3(randf_range(-1, 1), randf_range(-1, 1), 0) * (0.10 if not cockpit else 0.05)
	var tr := Input.is_action_pressed("track") or G.args.has("track"); var v := p.speed / p.vmax; var lead := battle.sel if tr else null; var ff: float
	if cockpit:
		var a := p.q.transposed() * aim; var hw := Vector2(clampf(atan2(-a.x, -a.z), -1, 1) * 0.42, clampf(asin(clampf(a.y, -1, 1)), -0.7, 0.9) * 0.45)
		if lead: var b := p.q.transposed() * (lead.position - p.position).normalized(); hw = Vector2(clampf(atan2(-b.x, -b.z), -2.5, 2.5), clampf(asin(clampf(b.y, -1, 1)), -0.5, 1.3))
		head = head.lerp(hw, 1 - exp(-dt * 6)); var e := Data.v3(p.M.eye) * Data.SIZE; var y := head.x + look.x; var h := head.y + look.y
		e += Vector3(-sin(y) * 0.10, 0.02 * absf(sin(y)), 0) * Data.SIZE; e += Vector3(sh.x, sh.y, 0) * 0.05; e.y -= clampf(p.w.x, -0.3, 1.0) * 0.012
		basis = p.q * Basis(Vector3.UP, y) * Basis(Vector3.RIGHT, h - 0.150); position = p.position + p.q * e; ff = 62.0; pit.draw(dt)
	else:
		var off := aim.angle_to(p.fwd()); var want := p.fwd().slerp(aim, minf(0.28 if by_stick else 0.5, deg_to_rad(15.0) / maxf(off, 0.01))) if off > 0.001 else aim      # the picture stays with the guns, not with the hand
		if lead: want = (lead.position + p.q.y * 0 - p.position).normalized().slerp(aim, 0.12)
		cf = cf.slerp(want, 1 - exp(-dt * (9 if not lead else 5))).normalized() if cf.angle_to(want) > 0.0005 else want
		var u := (up - cf * up.dot(cf)).normalized(); var r := cf.cross(u); var d := cf
		if look.length() > 0.01: d = d.rotated(u, look.x); r = d.cross(u).normalized(); d = d.rotated(r, look.y)
		var dist: float = (9.0 + float(p.M.length) * 0.85) * Data.SIZE * 0.92 * (1.0 + 0.10 * (v - 0.75)); position = p.position - d * dist + u * dist * 0.29 + (r * sh.x + u * sh.y) * 0.7
		var g := battle.world.ground(position.x, position.z) + 3.0; position.y = maxf(position.y, g); look_at(position + d * 100.0 - u * 4.0, u); ff = 56.0
		_rch = lerpf(_rch, reach(), 1 - exp(-dt * 5)); var gh := 0.0; var se := battle.sel      # the own aircraft turns to glass where it hides the target
		if se and se.alive and se.position.distance_to(p.position) < 1200:
			var tm := scr(se.position); var own := scr(p.position); var sz := Data.SIZE / tan(deg_to_rad(fov) * 0.5) / dist
			if absf(tm.x - own.x) < p.M.span * 0.52 * sz and absf(tm.y - own.y) < 2.0 * sz: gh = 0.62
		ghost = lerpf(ghost, gh, 1 - exp(-dt * 9)); p.mat.set_shader_parameter("ghost", ghost); p.glass.set_shader_parameter("ghost", ghost)
	fov = lerpf(fov, ff + clampf((v - 0.75) * 22.0, -3, 12), 1 - exp(-dt * 4))
