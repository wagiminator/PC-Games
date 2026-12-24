class_name Pilot extends RefCounted
# computer pilot: picks a target, gets behind it, fires, breaks away when someone sits on his tail
var P: Plane3
var B: Battle
var target: Plane3
var state := "attack"         # attack, evade, extend, regroup
var t := 0.0                  # time left in this state
var think := 0.0
var skill := 0.5              # 0 to 1
var err := Vector3()          # aiming error, wanders
var _dir := Vector3()
var _burst := 0.0
var _pause := 0.0
var _threat: Plane3
var order := ""               # wingmen: "", "cover", "attack"
var react := 0.0
var stale := 0.0              # how long he has been turning in circles without a shot
func _init(p: Plane3, b: Battle, s: float) -> void: P = p; B = b; skill = s; think = randf() * 0.3
func on_hit(by: Plane3) -> void:
	if by and state != "evade" and randf() < 0.35 + skill * 0.5: _threat = by; _evade()
func _evade() -> void:
	state = "evade"; t = randf_range(1.6, 3.6); var f := P.fwd(); var from := (_threat.position - P.position).normalized() if _threat else -f; var r := f.cross(Vector3.UP).normalized(); var s := signf(from.dot(r)) if absf(from.dot(r)) > 0.08 else (1.0 if randf() < 0.5 else -1.0)
	match randi() % 5:
		0, 1: _dir = (r * s + Vector3.UP * randf_range(-0.25, 0.35) - f * 0.6).normalized()       # hard turn towards the attacker
		2: _dir = (r * -s + Vector3.UP * 0.3 - f * 0.2).normalized()
		3: _dir = (Vector3.DOWN * 0.9 + r * s * 0.6).normalized() if P.position.y - B.world.ground(P.position.x, P.position.z) > 700 else (Vector3.UP * 0.8 + r * s).normalized()
		4: _dir = (Vector3.UP + f * 0.25 + r * s * 0.3).normalized()
	if randf() < 0.2 + 0.45 * skill: P.roll_away(s)
func lead(e: Plane3, v: float) -> Vector3:      # where the target will be when the bullets arrive
	var d := e.position - P.position; var tm := d.length() / v
	for i in 2: tm = (d + (e.vel - P.vel * 0.0) * tm).length() / v
	return e.position + e.vel * tm
func pick() -> void:
	var best: Plane3 = null; var bs := 1e9
	for e in B.planes:
		if e.team == P.team or not e.alive: continue
		var d := e.position - P.position; var l := d.length(); var s := l * (1.35 - 0.55 * d.normalized().dot(P.fwd())) + B.chasers(e, P) * 420.0
		if e == target: s *= 0.7
		if e.human and P.team == 1 and B.attackers >= B.tokens and e != target: s += 5000
		if order == "cover" and B.player and e.pilot and e.pilot.target == B.player: s *= 0.25
		if order == "attack" and e == B.sel: s *= 0.2
		if s < bs: bs = s; best = e
	target = best
func step(h: float) -> void:
	P.trigger = false; P.stick_roll = 0; t -= h; think -= h
	if think <= 0:
		think = randf_range(0.18, 0.32); err = err.lerp(Vector3(randfn(0, 1), randfn(0, 1), randfn(0, 1)) * (1.15 - skill), 0.5)
		if target == null or not target.alive or randf() < 0.03: pick()
		_look()
	var f := P.fwd(); var want := f; P.thr = 0.0
	if target == null: state = "regroup"
	match state:
		"attack":
			var d := target.position - P.position; var l := d.length(); var bv := Battle.BV + P.speed * 0.5; var at := lead(target, bv); var to := (at - P.position).normalized(); var dot := f.dot(d / maxf(l, 1)); var behind := target.fwd().dot(d / maxf(l, 1))
			want = to if l < 900 else (target.position + target.vel * 1.2 - P.position).normalized()
			if l < 700: want = (want + (P.q.x * err.x + P.q.y * err.y) * 0.030 * (0.5 + minf(l, 500) / 500.0)).normalized()
			P.thr = 1.0 if l > 750 and P.boost > 0.25 else (-0.6 if l < 170 and behind > 0.4 and P.speed > target.speed * 1.05 else (0.6 if behind > 0.3 and l > 300 else 0.0))
			if l < 95.0 + P.speed * 0.32 and behind < -0.1: _dir = (f + P.q.y * 0.7 + P.q.x * (0.5 if randf() < 0.5 else -0.5)).normalized(); state = "extend"; t = randf_range(1.0, 1.8)        # head-on: get out of the way
			elif l < 60: _dir = (f + P.q.y).normalized(); state = "extend"; t = 0.9
			elif P.D.turn < 36 and dot < -0.1 and l < 700: _dir = (f + Vector3.UP * randf_range(-0.05, 0.35)).normalized(); state = "extend"; t = randf_range(2.8, 5.0)       # fast types run and come back
			if l > 260 and dot < 0.5 and behind < 0.3: P.thr = minf(P.thr, -0.35)      # brake to come round inside
			stale = stale + h if l < 420 and dot < 0.90 else maxf(0, stale - h * 1.5)
			if stale > 3.2 + skill * 2.0:       # way out of the circle: run straight, high or low, and come back
				stale = 0; state = "extend"; t = randf_range(1.8, 3.4); _dir = (f + Vector3.UP * [0.55, -0.35, 0.1][randi() % 3] + P.q.x * randf_range(-0.4, 0.4)).normalized()
			_burst -= h; _pause -= h; var ok := f.angle_to(to) < Battle.bend(P) * 1.05 and l < 560 + 160 * skill
			if ok and _pause <= 0 and B.may_fire(P, target):
				if _burst <= -0.4: _burst = randf_range(0.5, 0.9 + skill)
				if _burst > 0: P.trigger = true
				else: _pause = randf_range(0.35, 1.5 - skill)
			if P.rockets > 0 and P.rk_wait <= 0 and l > 200 and l < 560 and f.dot(to) > 0.985 and randf() < h * (0.25 + 0.5 * skill) and B.may_fire(P, target): B.rocket(P, target)
		"evade":
			want = _dir; P.thr = 1.0 if P.boost > 0.1 else 0.0
			if t <= 0: _next()
		"extend":
			want = _dir; P.thr = 1.0 if P.boost > 0.1 else 0.0
			if t <= 0: _next()
		"regroup":
			var c := Vector3(-P.position.x, 900.0 - P.position.y, -P.position.z); want = c.normalized() if c.length() > 800 else (f + P.q.x * 0.3).normalized()
			if t <= 0:
				pick()
				if target: state = "attack"
	P.aim = guard(P, want, B)
func _next() -> void: state = "attack"; pick()
func _look() -> void:      # is somebody behind me?
	if state == "evade": return
	for e in B.planes:
		if e.team == P.team or not e.alive: continue
		var d := P.position - e.position; var l := d.length()
		if l < 520 and e.fwd().dot(d / maxf(l, 1)) > 0.975 and P.fwd().dot(d / maxf(l, 1)) > 0.25:
			react += 0.25 * (0.35 + skill)
			if react > 0.55 + randf() * 0.7: react = 0; _threat = e; _evade()
			return
	react = maxf(0, react - 0.05)
# keeps away from the ground, from the border and from other aircraft
static func guard(p: Plane3, want: Vector3, b: Battle) -> Vector3:
	var o := want; var v := p.vel; var need := 0.0; var h0 := p.position.y - b.world.ground(p.position.x, p.position.z)
	for s in [0.8, 1.7, 2.8, 4.0]:
		var c: Vector3 = p.position + v * s; var g := b.world.ground(c.x, c.z); var cl := c.y - g; var m: float = 45.0 + 26.0 * s
		if cl < m: need = maxf(need, clampf((m - cl) / m * (1.7 - s * 0.24), 0, 1.6))
	if need > 0: o = (o * (1 - minf(need, 0.85)) + (Vector3(want.x, 0, want.z).normalized() * 0.55 + Vector3.UP) * need * 1.3).normalized()
	elif h0 < 130 and o.y < 0: o.y *= h0 / 130.0; o = o.normalized()
	if p.position.y > 3300 and o.y > 0: o.y *= 0.2; o = o.normalized()
	var r := Vector2(p.position.x, p.position.z).length()
	if r > 7600: o = (o + Vector3(-p.position.x, 0, -p.position.z).normalized() * clampf((r - 7600) / 900.0, 0, 3)).normalized()
	for e in b.planes:
		if e == p or not e.alive: continue
		var d := e.position - p.position
		if d.length_squared() < 4900: o = (o - d.normalized() * 0.55).normalized()
	return o
