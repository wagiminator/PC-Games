class_name Hud extends CanvasLayer
const F1 := preload("res://assets/ui/barlow-semi-condensed-latin-600-normal.woff2")
const F2 := preload("res://assets/ui/barlow-semi-condensed-latin-500-normal.woff2")
const CREAM := Color(0.96, 0.93, 0.84)
const AMBER := Color(1.0, 0.78, 0.36)
const RED := Color(1.0, 0.36, 0.26)
const BLUE := Color(0.55, 0.82, 1.0)
var battle: Battle
var cam: Cam
var c: Control
var fade := 0.0
var sub := ""
var sub_t := 0.0
var white := 0.0
var hint_t := 14.0
func _ready() -> void: layer = 3; c = Control.new(); c.set_anchors_preset(Control.PRESET_FULL_RECT); c.mouse_filter = Control.MOUSE_FILTER_IGNORE; c.draw.connect(_draw); add_child(c)
func start(b: Battle, k: Cam) -> void: battle = b; cam = k; hint_t = 14.0; sub_t = 0; fade = 1.0; b.subtitle.connect(func(t: String, _n: String) -> void: sub = t; sub_t = 2.2 + t.length() * 0.045); b.swapped.connect(func() -> void: fade = 1.0)
func update(dt: float) -> void: fade = maxf(0, fade - dt * 1.6); sub_t -= dt; hint_t -= dt; white = lerpf(white, battle.world.in_cloud(cam.position), 1 - exp(-dt * 6)); battle.hit_mark = maxf(0, battle.hit_mark - dt); c.queue_redraw()
func txt(p: Vector2, s: String, sz: int, col: Color, al := 0, f: Font = F1) -> void:      # al 0 left, 1 centre, 2 right
	var w := f.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x; var q := p - Vector2(w * al * 0.5, 0); c.draw_string(f, q + Vector2(1.5, 1.5), s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, Color(0, 0, 0, 0.6 * col.a)); c.draw_string(f, q, s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, col)
func _pt(w: Vector3) -> Vector2: return cam.unproject_position(w)
func bar(p: Vector2, w: float, h: float, v: float, col: Color, name: String) -> void:
	txt(p + Vector2(0, -5), name, 15, Color(CREAM, 0.8)); c.draw_rect(Rect2(p, Vector2(w, h)), Color(0, 0, 0, 0.45)); c.draw_rect(Rect2(p + Vector2(1, 1), Vector2((w - 2) * clampf(v, 0, 1), h - 2)), col); c.draw_rect(Rect2(p, Vector2(w, h)), Color(CREAM, 0.35), false, 1.0)
func _draw() -> void:
	if battle == null or not is_instance_valid(battle): return
	var S := c.size; var p := battle.player
	if white > 0.01: c.draw_rect(Rect2(Vector2.ZERO, S), Color(battle.world.hor.lerp(Color.WHITE, 0.5), minf(0.93, white * 1.1)))
	if p.alive: _marks(S, p); _panel(S, p)
	else: txt(Vector2(S.x / 2, S.y * 0.24), G.T("Abgeschossen!", "Shot down!"), 46, RED, 1); txt(Vector2(S.x / 2, S.y * 0.24 + 34), G.T("Du übernimmst gleich einen Begleiter", "You are about to take over a wingman") if battle.count(0) > 0 else "", 21, CREAM, 1, F2)
	_top(S)
	if p.alive and p.hurt_t < 0.5: var a := (0.5 - p.hurt_t) * 0.55; for i in 5: c.draw_rect(Rect2(Vector2(i * 7, i * 7), S - Vector2(i * 14, i * 14)), Color(0.9, 0.1, 0.05, a * (1 - i * 0.18)), false, 8.0)
	if sub_t > 0: _sub(S)
	if hint_t > 0 and p.alive: _hint(S)
	if fade > 0: c.draw_rect(Rect2(Vector2.ZERO, S), Color(0.02, 0.03, 0.04, fade))
	if G.show_fps: txt(Vector2(14, S.y - 12), "%d fps" % Engine.get_frames_per_second(), 16, Color(1, 1, 1, 0.8))
func _marks(S: Vector2, p: Plane3) -> void:
	var back := Input.is_action_pressed("back"); var cf := -cam.global_basis.z; var ck := cam.cockpit
	# aircraft
	for e in battle.planes:
		if not e.alive or e == p: continue
		var d := e.position - cam.position; var l := d.length()
		if l > 4500 or d.normalized().dot(cf) < 0.2: continue
		var q := _pt(e.position); var foe := e.team == 1; var col := RED if foe else BLUE
		if e == battle.sel: continue
		if foe: c.draw_polyline(PackedVector2Array([q + Vector2(-7, -20), q + Vector2(0, -13), q + Vector2(7, -20)]), Color(col, clampf(1.2 - l / 4000.0, 0.35, 0.95)), 2.0, true)
		else: c.draw_circle(q + Vector2(0, -17), 3.0, Color(col, 0.75), true, -1, true)
	var e := battle.sel
	if e and e.alive:
		var d := e.position - cam.position; var l := (e.position - p.position).length(); var on := d.normalized().dot(cf) > 0.15; var q := _pt(e.position) if on else Vector2.ZERO
		if on and Rect2(Vector2(24, 24), S - Vector2(48, 48)).has_point(q):
			var r := clampf(6200.0 / maxf(l, 40), 15, 46); var k := r * 0.42
			for s in [Vector2(-1, -1), Vector2(1, -1), Vector2(1, 1), Vector2(-1, 1)]: c.draw_polyline(PackedVector2Array([q + Vector2(s.x * (r - k), s.y * r), q + s * r, q + Vector2(s.x * r, s.y * (r - k))]), RED, 2.0, true)
			txt(q + Vector2(0, r + 18), "%s  %d m" % [e.D.short, roundi(l / 10) * 10], 16, Color(1, 0.75, 0.68), 1); c.draw_rect(Rect2(q + Vector2(-r, -r - 8), Vector2(r * 2 * clampf(e.hp / e.D.hp, 0, 1), 3)), RED)
			if l < 900:      # where to aim
				var at := e.position + e.vel * (l / (Battle.BV + p.speed)); var h := _pt(p.position + (at - p.position).normalized() * (2000.0 if ck else cam._rch)); var hot := p.fwd().angle_to((at - p.position).normalized()) < deg_to_rad(Battle.mag() + 0.4); var kc := AMBER if hot else Color(1, 0.55, 0.45); c.draw_line(q, h, Color(kc, 0.35), 1.0, true); c.draw_arc(h, 10, 0, TAU, 24, kc, 2.5 if hot else 1.6, true); c.draw_circle(h, 2.0, kc, true, -1, true)
		else: _arrow(S, d, RED, "%d m" % (roundi(l / 10) * 10), 15.0)
	for a in battle._tok:      # who is behind me?
		if not is_instance_valid(a) or not a.alive or a == battle.sel: continue
		var d: Vector3 = a.position - cam.position
		if d.length() < 800 and d.normalized().dot(cf) < 0.45: _arrow(S, d, Color(1, 0.6, 0.2), "", 10.0)
	# gun line and aim
	if not back:
		var g := _pt(p.position + p.fwd() * (cam._rch if not ck else 2000.0))
		if (p.fwd()).dot(cf) > 0.1:
			if ck:      # reflector sight, seen through the glass
				var o := Color(1.0, 0.72, 0.25, 0.95); c.draw_arc(g, 34, 0, TAU, 48, o, 1.8, true); c.draw_circle(g, 2.4, o, true, -1, true)
				for s in [Vector2(1, 0), Vector2(-1, 0), Vector2(0, 1)]: c.draw_line(g + s * 34, g + s * 50, o, 1.8, true)
			else: 
				var o := Color(1.0, 0.78, 0.35, 0.95); c.draw_arc(g, 27, 0, TAU, 44, Color(0, 0, 0, 0.35), 4.0, true); c.draw_arc(g, 27, 0, TAU, 44, o, 2.0, true); c.draw_circle(g, 2.4, o, true, -1, true)
				for s in [Vector2(1, 0), Vector2(-1, 0), Vector2(0, 1), Vector2(0, -1)]: c.draw_line(g + s * 27, g + s * 38, o, 2.0, true)
			if battle.hit_mark > 0: for s in [Vector2(1, 1), Vector2(-1, 1), Vector2(1, -1), Vector2(-1, -1)]: c.draw_line(g + s * 9, g + s * 17, Color(1, 1, 1, clampf(battle.hit_mark * 6, 0, 1)), 2.5, true)
		if not cam.by_stick and cam.aim.dot(cf) > 0.1: var a := _pt(cam.position + cam.aim * 2000.0); c.draw_arc(a, 15, 0, TAU, 32, Color(CREAM, 0.75), 1.5, true)
	if cam.pull and fmod(battle.time, 0.4) < 0.26:
		txt(Vector2(S.x / 2, S.y * 0.70), G.T("HOCHZIEHEN!", "PULL UP!"), 34, RED, 1)
	elif Vector2(p.position.x, p.position.z).length() > 8200: txt(Vector2(S.x / 2, S.y * 0.70), G.T("Umkehren! Das Gefecht ist hinter dir.", "Turn back! The fight is behind you."), 25, AMBER, 1)
	if p.dodge <= 0 and p.dodge_cd <= 0 and battle._tok.keys().any(func(a: Plane3) -> bool: return is_instance_valid(a) and a.alive and a.trigger and a.position.distance_to(p.position) < 550): txt(Vector2(S.x / 2, S.y * 0.76), G.T("Beschuss!  %s: Ausweichrolle", "Under fire!  %s: evasive roll") % G.key("roll"), 21, AMBER, 1)
func _arrow(S: Vector2, d: Vector3, col: Color, t: String, r: float) -> void:
	var l := cam.global_basis.transposed() * d; var v := Vector2(l.x, -l.y)
	if v.length() < 0.001: v = Vector2(0, 1)
	v = v.normalized(); var R := Vector2(S.x * 0.36, S.y * 0.34); var q := S / 2 + v * R; var n := Vector2(-v.y, v.x); c.draw_colored_polygon(PackedVector2Array([q + v * r, q - v * r * 0.5 + n * r * 0.75, q - v * r * 0.5 - n * r * 0.75]), Color(col, 0.9))
	if t != "": txt(q - v * (r + 14) + Vector2(0, 5), t, 15, Color(1, 0.75, 0.68), 1)
func _panel(S: Vector2, p: Plane3) -> void:
	if cam.cockpit:      # the board has gauges for the rest
		bar(Vector2(22, S.y - 78), 120, 11, p.hp / p.D.hp, Color(0.55, 0.85, 0.45) if p.hp > p.D.hp * 0.55 else AMBER if p.hp > p.D.hp * 0.28 else RED, G.T("Zustand", "Condition")); bar(Vector2(22, S.y - 40), 120, 11, p.boost, BLUE, "Boost")
		if p.D.rk > 0:
			for i in p.D.rk: c.draw_rect(Rect2(22 + i * 10, S.y - 20, 6, 11), AMBER if i < p.rockets else Color(0, 0, 0, 0.45))
		_radar(Vector2(S.x - 92, 104), 66, p); return
	var y := S.y - 42; bar(Vector2(28, y), 190, 13, p.hp / p.D.hp, Color(0.55, 0.85, 0.45) if p.hp > p.D.hp * 0.55 else AMBER if p.hp > p.D.hp * 0.28 else RED, G.T("Zustand", "Condition")); bar(Vector2(238, y), 130, 13, p.boost, BLUE, "Boost"); bar(Vector2(388, y), 130, 13, p.heat, RED if p.hot else AMBER.lerp(RED, p.heat), G.T("Waffen heiß", "Guns too hot") if p.hot else G.T("Waffenhitze", "Gun heat"))
	if p.D.rk > 0:
		txt(Vector2(540, y - 5), G.T("Raketen", "Rockets"), 15, Color(CREAM, 0.8))
		for i in p.D.rk: c.draw_rect(Rect2(540 + i * 10, y, 6, 13), AMBER if i < p.rockets else Color(0, 0, 0, 0.45))
	if not cam.cockpit:
		txt(Vector2(S.x - 28, S.y - 58), "%d km/h" % roundi(p.speed / Data.KMH), 30, CREAM, 2); txt(Vector2(S.x - 28, S.y - 30), G.T("Höhe %d m", "Altitude %d m") % (roundi(p.position.y / 10) * 10), 19, Color(CREAM, 0.85), 2)
	_radar(Vector2(S.x - 92, 104), 66, p)
func _radar(m: Vector2, r: float, p: Plane3) -> void:
	c.draw_circle(m, r, Color(0.03, 0.05, 0.06, 0.42), true, -1, true); c.draw_arc(m, r, 0, TAU, 48, Color(CREAM, 0.35), 1.2, true); c.draw_arc(m, r * 0.5, 0, TAU, 32, Color(CREAM, 0.14), 1.0, true); var f := -cam.global_basis.z; var a := atan2(f.x, -f.z)
	for e in battle.planes:
		if not e.alive: continue
		var d := Vector2(e.position.x - p.position.x, e.position.z - p.position.z).rotated(-a) / 2200.0
		if d.length() > 1: d = d.normalized()
		var q := m + d * (r - 5); var h := e.position.y - p.position.y; var col := CREAM if e == p else RED if e.team == 1 else BLUE; var v := Vector2(e.fwd().x, e.fwd().z).rotated(-a).normalized(); var n := Vector2(-v.y, v.x)
		c.draw_colored_polygon(PackedVector2Array([q + v * 5, q - v * 3.5 + n * 3.4, q - v * 3.5 - n * 3.4]), col)
		if e == battle.sel: c.draw_arc(q, 8, 0, TAU, 16, AMBER, 1.3, true)
		if e != p and absf(h) > 150: c.draw_line(q + Vector2(6, 2 if h > 0 else -2), q + Vector2(6, -4 if h > 0 else 4), Color(col, 0.8), 1.5)
func _top(S: Vector2) -> void:
	var a := battle.count(0); var b := battle.count(1); var m := S.x / 2; txt(Vector2(m - 26, 40), str(a), 36, BLUE, 2); txt(Vector2(m + 26, 40), str(b), 36, RED, 0); txt(Vector2(m, 37), ":", 30, CREAM, 1); txt(Vector2(m - 70, 36), Data.nation(G.nation), 17, Color(BLUE, 0.9), 2); txt(Vector2(m + 70, 36), Data.nation(G.against), 17, Color(RED, 0.95), 0); txt(Vector2(m, 60), G.T("Abschüsse: %d", "Kills: %d") % battle.stats.kills, 16, Color(CREAM, 0.85), 1)
	var y := 34.0
	for f in battle.feed:
		var k := clampf(f[2], 0, 1); var w := F1.get_string_size(f[0], HORIZONTAL_ALIGNMENT_LEFT, -1, 16).x; txt(Vector2(28, y), f[0], 16, Color(BLUE if f[3] == 0 else RED, k)); txt(Vector2(28 + w + 9, y), "›", 16, Color(CREAM, k)); txt(Vector2(28 + w + 25, y), f[1], 16, Color(BLUE if f[4] == 0 else RED, k * 0.9)); y += 22
func _sub(S: Vector2) -> void:
	var w := F2.get_string_size(sub, HORIZONTAL_ALIGNMENT_LEFT, -1, 22).x; var y := S.y - 92 if not cam.cockpit else S.y * 0.635; c.draw_rect(Rect2(S.x / 2 - w / 2 - 14, y - 24, w + 28, 34), Color(0, 0, 0, 0.42 * clampf(sub_t * 3, 0, 1))); txt(Vector2(S.x / 2, y), sub, 22, Color(CREAM, clampf(sub_t * 3, 0, 1)), 1, F2)
func hints() -> Array:
	var st := G.T("Maus: lenken", "Mouse: steer") if not G.pad else G.T("Linker Stick: lenken", "Left stick: steer")
	return [st + "   ·   " + "%s: %s" % [G.key("fire"), G.T("schießen", "fire")] + ("   ·   %s: %s" % [G.key("rocket"), G.T("Raketen", "rockets")] if battle.player.D.rk > 0 else ""), "%s: Boost   ·   %s: %s   ·   %s: %s   ·   %s: %s" % [G.key("boost"), G.key("brake"), G.T("bremsen", "brake"), G.key("roll"), G.T("Ausweichrolle", "evasive roll"), G.key("view"), G.T("Cockpit", "cockpit")]]
func _hint(S: Vector2) -> void:
	var y := S.y * 0.17; var k := clampf(hint_t, 0, 1)
	for h in hints(): txt(Vector2(S.x / 2, y), h, 18, Color(CREAM, 0.9 * k), 1, F2); y += 25
