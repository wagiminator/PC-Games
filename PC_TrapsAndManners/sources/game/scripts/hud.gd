class_name Hud extends CanvasLayer
const F0 := preload("res://assets/ui/limelight-latin-400-normal.woff2")
const F1 := preload("res://assets/ui/josefin-sans-latin-700-normal.woff2")
const F2 := preload("res://assets/ui/josefin-sans-latin-600-normal.woff2")
const CREAM := Color(0.98, 0.94, 0.84)
const GOLD := Color(0.93, 0.73, 0.36)
const DARK := Color(0.085, 0.055, 0.085)
const AMBER := Color(1.0, 0.72, 0.28)
const RED := Color(1.0, 0.36, 0.27)
var party: Party
var M: Node3D
var c: Control
var pops: Array = []          # [room, p, text, icon, colour, pid, age, lift]
var news: Array = []          # [text, sub, colour, age]
var sub := ""
var sub_t := 0.0
var show_map := false
var task := ""                # rehearsal
var task_n := ""
var flash := 0.0
var tx := {}
var boxes: Array = []         # test: [text, width, room for it]
func _ready() -> void:
	layer = 3; c = Control.new(); c.set_anchors_preset(Control.PRESET_FULL_RECT); c.mouse_filter = Control.MOUSE_FILTER_IGNORE; c.draw.connect(_draw); add_child(c)
	for k in Data.TRAP_ORDER + Data.ITEMS.keys(): tx["t_" + k] = load("res://assets/ui/t_%s.png" % k)
	for k in Data.LOOT: tx["l_" + k] = load("res://assets/ui/l_%s.png" % k)
	G.spoke.connect(_spoke)
const SAY := {"v_butler1": "Good evening. Do try not to steal anything.", "v_butler2": "The lights appear to have gone out. How novel.", "v_butler3": "Dancing, in the main room. I shall be elsewhere.", "v_butler4": "Pray silence for a speech. A long one.", "v_butler5": "There is a mouse. Please do not all scream at once.", "v_butler6": "Ladies and gentlemen, the pride of the collection.", "v_butler7": "One minute to midnight.", "v_butler8": "Midnight. Coats, please.", "v_butler9": "This way out.", "v_butler10": "I think you were just leaving.", "v_butler11": "And who, pray, is to clean this up?", "v_butler12": "Pudding. On the ceiling.", "v_butler13": "Someone has taken it. I shall need to sit down.", "v_butler14": "A game of hide and seek. At your age."}
func _spoke(n: String) -> void:
	if SAY.has(n):
		sub = G.L(SAY[n]); sub_t = 1.6 + sub.length() * 0.055
func start(q: Party, m: Node3D) -> void:
	party = q; M = m; pops.clear(); news.clear(); sub = ""; task = ""
	q.popup.connect(func(r: int, p: Vector2, t: String, i: String, col: Color, pid: int) -> void:
		var up := 0.0
		for o in pops:
			if o[0] == r and o[1].distance_to(p) < 1.2 and o[6] < 0.7:
				up += 0.34
		pops.append([r, p, G.L(t), i, col, pid, 0.0, up]))
	q.news.connect(func(t: String, s: String, col: Color) -> void: news.append([G.L(t), G.L(s), col, 0.0]); if news.size() > 2: news.pop_front())
func update(dt: float) -> void:
	for o in pops: o[6] += dt
	pops = pops.filter(func(o: Array) -> bool: return o[6] < 1.9)
	if news.size() > 0:
		news[0][3] += dt
		if news[0][3] > 3.6 or (news.size() > 1 and news[0][3] > 1.8):
			news.pop_front()
	sub_t -= dt; flash = maxf(0, flash - dt * 4); c.queue_redraw()

# ---------- drawing tools
func wid(s: String, sz: int, f: Font = F1) -> float: return f.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x
func txt(p: Vector2, s: String, sz: int, col: Color, al := 0, f: Font = F1, room := 0.0) -> void:
	var w := wid(s, sz, f)
	if room > 0: boxes.append([s, w, room])
	while room > 0 and w > room and sz > 11: sz -= 1; w = wid(s, sz, f)
	var q := p - Vector2(w * al * 0.5, 0); c.draw_string_outline(f, q, s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, maxi(3, sz / 6), Color(0.05, 0.02, 0.04, 0.75 * col.a)); c.draw_string(f, q, s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, col)
func panel(r: Rect2, a := 0.80, line := GOLD) -> void:       # stepped corners, thin gold line
	var k := 9.0; var p := PackedVector2Array()
	for q in [Vector2(r.position.x + k, r.position.y), Vector2(r.end.x - k, r.position.y), Vector2(r.end.x - k, r.position.y + k), Vector2(r.end.x, r.position.y + k), Vector2(r.end.x, r.end.y - k), Vector2(r.end.x - k, r.end.y - k), Vector2(r.end.x - k, r.end.y), Vector2(r.position.x + k, r.end.y), Vector2(r.position.x + k, r.end.y - k), Vector2(r.position.x, r.end.y - k), Vector2(r.position.x, r.position.y + k), Vector2(r.position.x + k, r.position.y + k)]: p.append(q)
	c.draw_colored_polygon(p, Color(DARK, a)); p.append(p[0]); c.draw_polyline(p, Color(line, 0.85), 1.6, true)
func pic(n: String, r: Rect2, col := Color.WHITE) -> void:
	if tx.has(n):
		c.draw_texture_rect(tx[n], r, false, col)
func chip(p: Vector2, k: String, sz := 15) -> float:            # a key cap
	var w := maxf(wid(k, sz) + 12, sz + 9); c.draw_rect(Rect2(p.x, p.y - sz, w, sz + 8), CREAM); c.draw_rect(Rect2(p.x, p.y + 5, w, 3), GOLD); c.draw_string(F1, Vector2(p.x + (w - wid(k, sz)) / 2, p.y + 2), k, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, DARK); return w

# ---------- the whole picture
func _draw() -> void:
	if party == null or not is_instance_valid(party): return
	boxes.clear(); var S := c.size
	for v in M.views:
		var r: Rect2 = v.rect
		if v.eye.fade > 0 and not v.get("pip", false): c.draw_rect(r, Color(DARK, minf(1, v.eye.fade)))
		_pops(v)
	if M.pip_on: var r: Rect2 = M.pip_rect; c.draw_rect(r.grow(5), DARK, false, 6); c.draw_rect(r.grow(3), GOLD, false, 2.5); c.draw_rect(r.grow(8), GOLD, false, 1.2); c.draw_rect(Rect2(r.position.x, r.end.y - 24, r.size.x, 24), Color(DARK, 0.72)); txt(Vector2(r.get_center().x, r.end.y - 7), G.L("Meanwhile, in the %s") % G.room(party.house.rooms[M.pip_eye.room].name), 15, CREAM, 1, F2, r.size.x - 14)
	if M.split:
		c.draw_rect(Rect2(S.x / 2 - 4, 0, 8, S.y), DARK); c.draw_line(Vector2(S.x / 2 - 3, 0), Vector2(S.x / 2 - 3, S.y), GOLD, 1.5); c.draw_line(Vector2(S.x / 2 + 3, 0), Vector2(S.x / 2 + 3, S.y), GOLD, 1.5)
	var outs: bool = not M.demo and party.state != "over"
	if outs: _outs(S, true)
	if G.players == 2 and not M.demo:
		_card(party.thieves[M.left_pid()], Rect2(10, S.y - 128, S.x / 2 - 20, 118), M.left_pid()); _card(party.thieves[1 - M.left_pid()], Rect2(S.x / 2 + 10, S.y - 128, S.x / 2 - 20, 118), 1 - M.left_pid())
		for i in 2: var t: Thief = party.thieves[M.left_pid() if i == 0 else 1 - M.left_pid()]; _custard(t, Rect2(S.x / 2 * i, 0, S.x / 2, S.y) if M.split else Rect2())
	elif not M.demo:
		var t: Thief = party.thieves[G.hero]; _custard(t, Rect2(Vector2.ZERO, S)); _card(t, Rect2(14, S.y - 128, 640, 118), 0); _plan(Rect2(S.x - 262, S.y - 172, 248, 158), t); _rival(t.rival(), Vector2(S.x - 14, 14))
	if outs: _outs(S, false)
	_clock(Vector2(S.x / 2, 0))
	if news.size() > 0: _news(S)
	if sub_t > 0 and sub != "": var w := wid(sub, 21, F2) + 40; var y := S.y - 158.0; c.draw_rect(Rect2(S.x / 2 - w / 2, y - 24, w, 34), Color(DARK, 0.78)); txt(Vector2(S.x / 2, y), sub, 21, CREAM, 1, F2, S.x - 80)
	if task != "" and not M.demo: _task(S)
	if flash > 0: c.draw_rect(Rect2(Vector2.ZERO, S), Color(1, 1, 0.95, flash * 0.55))
	if G.show_fps: txt(Vector2(14, 24), G.L("%d fps") % Engine.get_frames_per_second(), 16, CREAM)
func at(v: Dictionary, room: int, p: Vector2, h: float) -> Vector2:
	var q: Vector2 = v.eye.unproject_position(party.house.at(room, p, h)); return v.rect.position + q * (v.rect.size / Vector2(v.size.call()))
func _pops(v: Dictionary) -> void:
	var room: int = v.eye.room; var small: bool = v.get("pip", false); var mine: Array = v.who
	if room < 0: return
	for t in party.thieves:                     # progress, prompt, names
		if t.room != room or t.st in ["out", "up", "fall"]: continue
		var q := at(v, room, t.p, t.tall + 0.36)
		if t.act != "" and not small:
			var a: float = t.progress(); var col := RED if t.watched_act > 0 else CREAM; c.draw_arc(q + Vector2(0, -8), 17, 0, TAU, 32, Color(DARK, 0.8), 8, true); c.draw_arc(q + Vector2(0, -8), 17, -PI / 2, -PI / 2 + TAU * a, 32, col, 5, true)
			if t.watched_act > 0: _eye(q + Vector2(0, -8), 9, RED)
		elif t.seen > 0 and not small and not M.demo and party.house.dark < 0.5: _eye(q + Vector2(0, -6), 8, Color(1, 0.86, 0.5, 0.85) if t.disguise <= 0 else Color(0.6, 0.9, 0.7, 0.8))
		if t.act == "" and t.pid in mine and not M.demo and not small: _prompt(v, t)
	for o in pops:
		if o[0] != room or (o[5] >= 0 and not o[5] in mine): continue
		var a := clampf((1.9 - o[6]) * 2.5, 0, 1); var q := at(v, room, o[1], 2.05 + o[7]) - Vector2(0, 26 * minf(1, o[6] * 3) + o[6] * 8); var sz := 15 if small else 21; var w := wid(o[2], sz) + (34 if o[3] != "" else 0); q.x = clampf(q.x, v.rect.position.x + w / 2 + 6, maxf(v.rect.position.x + w / 2 + 6, v.rect.end.x - w / 2 - 6)); q.y = maxf(q.y, v.rect.position.y + 24)
		if o[3] != "": pic(o[3], Rect2(q.x - w / 2 - 4, q.y - sz - 6, 34, 34), Color(1, 1, 1, a)); q.x += 17
		txt(q, o[2], sz, Color(o[4], a), 1)
func _eye(p: Vector2, r: float, col: Color) -> void:
	var a := PackedVector2Array()
	for i in 13:
		var t := i / 12.0; a.append(p + Vector2(lerpf(-r * 1.5, r * 1.5, t), -sin(t * PI) * r * 0.9))
	for i in 13: var t := 1 - i / 12.0; a.append(p + Vector2(lerpf(-r * 1.5, r * 1.5, t), sin(t * PI) * r * 0.9))
	c.draw_colored_polygon(a, col); c.draw_circle(p, r * 0.55, DARK, true, -1, true)
func _prompt(v: Dictionary, t: Thief) -> void:
	var u: String = G.L(party.use_text(t))
	if u == "": return
	var i := t.pid if G.players == 2 else 0; i = M.slot(t.pid); var q := at(v, t.room, t.p, 0.0) + Vector2(0, 32); var k := G.key("use", i); var w := wid(u, 18, F2) + maxf(wid(k, 15) + 12, 24) + 10; q.x = clampf(q.x, v.rect.position.x + w / 2 + 6, v.rect.end.x - w / 2 - 6); q.y = minf(q.y, v.rect.end.y - 150)
	var x := q.x - w / 2; c.draw_rect(Rect2(x - 7, q.y - 21, w + 14, 30), Color(DARK, 0.72)); x += chip(Vector2(x, q.y), k) + 8; txt(Vector2(x, q.y), u, 18, CREAM, 0, F2)
func _custard(t: Thief, r: Rect2) -> void:
	if t.custard <= 0 or r.size.x < 1: return
	var a := clampf(t.custard, 0, 1); var g := RandomNumberGenerator.new(); g.seed = 5
	for i in 13:
		var p := r.position + Vector2(g.randf() * r.size.x, g.randf() * r.size.y * 0.80); var s := g.randf_range(26, 78) * (r.size.x / 1280.0 * 0.5 + 0.5); var d := (5.5 - t.custard) * g.randf_range(4, 14); var pts := PackedVector2Array(); var hi := PackedVector2Array(); var ph := g.randf() * TAU
		for k in 40:
			var an := TAU * k / 40.0; var q := s * (0.80 + 0.13 * sin(an * 5 + ph) + 0.10 * sin(an * 9 + ph * 2.3) + 0.06 * sin(an * 13 - ph)); pts.append(p + Vector2(cos(an), sin(an) * 0.9) * q + Vector2(0, d * 0.4)); hi.append(p + Vector2(cos(an), sin(an) * 0.9) * q * 0.80 + Vector2(-s * 0.05, d * 0.4 - s * 0.07))
		c.draw_colored_polygon(pts, Color(0.93, 0.66, 0.16, 0.95 * a)); c.draw_colored_polygon(hi, Color(1.0, 0.82, 0.32, a))
		for k in 3:      # runs down
			var x := p.x + s * (-0.45 + 0.45 * k + g.randf_range(-0.1, 0.1)); var l := s * g.randf_range(0.5, 1.0) + d * g.randf_range(1.0, 3.2); var w := s * g.randf_range(0.10, 0.17); c.draw_line(Vector2(x, p.y + s * 0.3), Vector2(x, p.y + l), Color(0.93, 0.66, 0.16, 0.95 * a), w * 1.5, true); c.draw_circle(Vector2(x, p.y + l), w, Color(0.97, 0.74, 0.24, a), true, -1, true)
		for k in 4: var an := g.randf() * TAU; c.draw_circle(p + Vector2(cos(an), sin(an)) * s * g.randf_range(1.05, 1.5), s * g.randf_range(0.05, 0.13), Color(0.97, 0.74, 0.24, 0.95 * a), true, -1, true)
		c.draw_circle(p + Vector2(-s * 0.32, d * 0.4 - s * 0.34), s * 0.13, Color(1, 0.96, 0.78, 0.75 * a), true, -1, true)
# one player's card: name, money, suspicion, pockets, traps
func _card(t: Thief, r: Rect2, _i: int) -> void:
	var col: Color = t.info.col; panel(r, 0.84, col.lerp(GOLD, 0.5)); var x := r.position.x + 16; var y := r.position.y; var slot: int = M.slot(t.pid); var wl := 196.0
	txt(Vector2(x, y + 27), t.who, 24, col.lerp(CREAM, 0.25), 0, F0); txt(Vector2(x + wl, y + 27), Data.money(t.score), 23, GOLD, 2, F1)
	txt(Vector2(x, y + 48), G.L("Suspicion"), 14, Color(CREAM, 0.75), 0, F2); c.draw_rect(Rect2(x, y + 54, wl, 11), Color(0, 0, 0, 0.6)); var s := t.susp; var sc := Color(0.55, 0.85, 0.5).lerp(Color(1, 0.75, 0.25), clampf(s * 2, 0, 1)).lerp(RED, clampf(s * 2 - 1, 0, 1)); c.draw_rect(Rect2(x + 1, y + 55, (wl - 2) * s, 9), sc if s < 0.75 or fmod(party.time, 0.4) < 0.2 else CREAM); c.draw_rect(Rect2(x, y + 54, wl, 11), Color(GOLD, 0.6), false, 1)
	var st_ := ""
	if t.disguise > 0: st_ = G.L("In disguise  %d") % ceili(t.disguise)
	elif t.st == "out": st_ = G.L("Shown out. Back in %d") % ceili(maxf(0, t.st_t))
	elif t.confuse > 0: st_ = "Dizzy: directions reversed"
	elif t.sneeze > 0: st_ = "Sneezing"
	elif t.stink > 0: st_ = "Smells terrible"
	elif t.soot > 0: st_ = "Filthy"
	if st_ != "": txt(Vector2(x + wl, y + 48), G.L(st_) if not "%" in st_ and De.T.has(st_) else st_, 14, Color(1, 0.85, 0.6), 2, F2, wl - 66)
	for i in 3:                                 # pockets
		var b := Rect2(x + i * 44, y + 73, 40, 36); c.draw_rect(b, Color(1, 1, 1, 0.07)); c.draw_rect(b, Color(GOLD, 0.45), false, 1)
		if i < t.loot.size(): pic("l_" + t.loot[i], b.grow(-2) if true else b)
	if t.gem: txt(Vector2(x + 66, y + 97), "£1000!", 20, GOLD, 1, F1)
	var ib := Rect2(x + 146, y + 73, 50, 36); c.draw_rect(ib, Color(0.5, 0.8, 1, 0.10)); c.draw_rect(ib, Color(0.7, 0.9, 1, 0.5), false, 1)
	if t.item != "": pic("t_" + t.item, Rect2(ib.position.x + 7, ib.position.y, 36, 36)); chip(ib.position + Vector2(-9, 8), G.key("item", slot), 11)
	# traps
	var x2 := x + wl + 22; var bw := minf(84.0, (r.end.x - x2 - 14) / 4.0); var can = party.can_place(t)
	for i in t.kit.size():
		var k: Dictionary = t.kit[i]; var b := Rect2(x2 + i * bw, y + 12, bw - 7, 74); var on := i == t.sel; c.draw_rect(b, Color(col, 0.30) if on else Color(1, 1, 1, 0.05)); c.draw_rect(b, CREAM if on else Color(GOLD, 0.35), false, 2.2 if on else 1.0); var sz := minf(b.size.x, 58.0); pic("t_" + k.key, Rect2(b.get_center().x - sz / 2, b.position.y + 2, sz, sz), Color(1, 1, 1, 1.0 if k.n > 0 else 0.30))
		for j in maxi(Data.CHARGES, k.n):
			var p := Vector2(b.get_center().x + (j - (maxi(Data.CHARGES, k.n) - 1) / 2.0) * 13, b.end.y - 8); c.draw_circle(p, 4.4, Color(0, 0, 0, 0.6), true, -1, true)
			if j < k.n:
				c.draw_circle(p, 3.6, GOLD, true, -1, true)
			elif j == k.n: c.draw_arc(p, 2.6, -PI / 2, -PI / 2 + TAU * k.t / Data.REFILL, 12, Color(GOLD, 0.8), 2.2, true)
	var ky := y + 107; var K: Dictionary = t.kit[t.sel]; var nm: String = G.L(Data.TRAPS[K.key].name)
	if t.st == "free" or t.st == "act": var a := x2 + chip(Vector2(x2, ky), G.key("trap", slot), 13) + 7; txt(Vector2(a, ky), nm + ("" if can[0] else "  –  " + G.L(can[1])), 15, CREAM if can[0] else Color(1, 0.72, 0.6), 0, F2, r.end.x - a - 96); var kc := G.key("cycle", slot); chip(Vector2(r.end.x - 14 - wid(kc, 12) - 12, ky), kc, 12)
# shown the door: big and in the way, because there is nothing else to do for five seconds
func _outs(S: Vector2, dim: bool) -> void:
	for t in party.thieves:
		if t.st != "out" or (G.players == 1 and t.pid != G.hero): continue
		var a := clampf((Party.OUT_TIME - t.st_t) * 4.0, 0, 1)
		if G.players == 2 and not M.split:            # the other one plays on in the same picture: keep to the side
			var w := minf(S.x / 2 - 60, 470)
			if not dim: _out(t, Rect2(20.0 if t.pid == M.left_pid() else S.x - 20 - w, S.y - 138 - 176, w, 166), a, false)
			continue
		var r := Rect2(Vector2.ZERO, S)
		if G.players == 2: r = Rect2(0.0 if t.pid == M.left_pid() else S.x / 2, 0, S.x / 2, S.y)
		if dim: c.draw_rect(r, Color(DARK, 0.80 * a)); continue
		var w := minf(r.size.x - 40, 760); _out(t, Rect2(r.get_center().x - w / 2, 150 if G.players == 1 else 204, w, 310), a, w > 700)
func _out(t: Thief, r: Rect2, a: float, door: bool) -> void:
	var big := r.size.y > 200; panel(r, 0.96 * a, RED); var x := r.position.x + 26; var y := r.position.y; var e: float = Party.OUT_TIME - t.st_t
	if door:                                       # the light in the doorway goes out as the door falls shut
		var d := Rect2(x + 6, y + 36, 132, 226); var k := clampf(e * 2.2, 0, 1); k = k * k; var gap := (1.0 - k) * d.size.x
		c.draw_rect(d.grow(9), Color(GOLD, a)); c.draw_rect(d.grow(5), Color(0.28, 0.13, 0.10, a)); c.draw_rect(d, Color(1.0, 0.86, 0.52, a)); var l := Rect2(d.position.x + gap, d.position.y, d.size.x - gap, d.size.y); c.draw_rect(l, Color(0.55, 0.20, 0.15, a))
		if l.size.x > 40:
			for q in [Rect2(0.14, 0.07, 0.72, 0.36), Rect2(0.14, 0.52, 0.72, 0.40)]: c.draw_rect(Rect2(l.position + q.position * l.size, q.size * l.size), Color(0.80, 0.45, 0.28, a), false, 2.5)
			c.draw_circle(Vector2(l.position.x + 13, l.position.y + l.size.y * 0.475), 6, Color(GOLD, a), true, -1, true)
		x += 180
	var m := r.end.x - 24 - x; var ring := 40.0 if big else 27.0
	txt(Vector2(x, y + (74 if big else 46)), G.L("Thrown out!"), 52 if big else 32, Color(RED, a), 0, F0, m - (0.0 if big else ring * 2 + 14))
	var body: Array = lines(G.L("Too many guests saw what you were up to. The butler has shown you the door."), 21 if big else 16, m if big else m - ring * 2 - 14); var lh := 27 if big else 20; var yy := y + (112 if big else 70)
	for q in body: txt(Vector2(x, yy), q, 21 if big else 16, Color(CREAM, a), 0, F2, m); yy += lh
	if big: yy += 8
	for q in lines(G.L("Your loot is gone. What you have hidden stays yours." if t.out_took else "Your pockets were empty. What you have hidden stays yours."), 21 if big else 16, m if big else m - ring * 2 - 14): txt(Vector2(x, yy), q, 21 if big else 16, Color(GOLD, a), 0, F2, m); yy += lh
	var cn := Vector2(x + ring, r.end.y - ring - 16) if big else Vector2(r.end.x - ring - 18, r.get_center().y); c.draw_circle(cn, ring, Color(0, 0, 0, 0.5 * a), true, -1, true); c.draw_arc(cn, ring - 4, -PI / 2, -PI / 2 + TAU * clampf(t.st_t / Party.OUT_TIME, 0, 1), 48, Color(GOLD, a), 6, true)
	txt(cn + Vector2(0, ring * 0.32), str(ceili(maxf(0, t.st_t))), int(ring * 0.95), Color(CREAM, a), 1, F1)
	if big: txt(Vector2(cn.x + ring + 16, cn.y + 8), G.L("seconds, then you slip back in"), 21, Color(CREAM, a), 0, F2, r.end.x - 24 - cn.x - ring - 16)
func _rival(t: Thief, p: Vector2) -> void:
	var w := 236.0; panel(Rect2(p.x - w, p.y, w, 50), 0.80, (t.info.col as Color).lerp(GOLD, 0.5)); txt(Vector2(p.x - w + 14, p.y + 32), t.who, 21, (t.info.col as Color).lerp(CREAM, 0.25), 0, F0); txt(Vector2(p.x - 14, p.y + 24), Data.money(t.score), 20, GOLD, 2, F1)
	var s := t.susp; c.draw_rect(Rect2(p.x - 100, p.y + 33, 86, 6), Color(0, 0, 0, 0.6)); c.draw_rect(Rect2(p.x - 100, p.y + 33, 86 * s, 6), Color(1, 0.75, 0.25).lerp(RED, s))
func _clock(p: Vector2) -> void:
	var r := Rect2(p.x - 62, 8, 124, 50); panel(r, 0.86); var hot = party.left() < 60 and party.state == "play"; txt(Vector2(p.x, 42), party.clock_text(), 30, RED if hot and fmod(party.time, 1.0) < 0.5 else CREAM, 1, F0); c.draw_rect(Rect2(p.x - 50, 49, 100, 3), Color(1, 1, 1, 0.15)); c.draw_rect(Rect2(p.x - 50, 49, 100 * clampf(party.time / party.length, 0, 1), 3), GOLD); c.draw_rect(Rect2(p.x - 50 + 75, 46, 2, 9), Color(1, 0.9, 0.5))
	if party.ev != "": var n: String = G.L(Data.EVENTS[party.ev].name); var w := wid(n, 16, F2) + 60; c.draw_rect(Rect2(p.x - w / 2, 62, w, 24), Color(DARK, 0.75)); txt(Vector2(p.x - 14, 80), n, 16, GOLD, 1, F2); c.draw_arc(Vector2(p.x + w / 2 - 15, 74), 7, -PI / 2, -PI / 2 + TAU * party.ev_t / Data.EVENTS[party.ev].t, 20, CREAM, 3, true)
func _news(S: Vector2) -> void:
	var n: Array = news[0]; var a := clampf(n[3] * 5, 0, 1) * clampf((3.6 - n[3]) * 3, 0, 1); var w := maxf(wid(n[0], 36, F0), wid(n[1], 19, F2)) + 76; w = minf(w, S.x - 30); var y := 104.0 - 16 * (1 - a); var r := Rect2(S.x / 2 - w / 2, y, w, 82 if n[1] != "" else 58)
	c.draw_rect(r, Color(DARK, 0.86 * a))
	for k in [0.0, 4.0]:
		c.draw_line(Vector2(r.position.x, y + k), Vector2(r.end.x, y + k), Color(GOLD, a), 1.5); c.draw_line(Vector2(r.position.x, r.end.y - k), Vector2(r.end.x, r.end.y - k), Color(GOLD, a), 1.5)
	txt(Vector2(S.x / 2, y + 42), n[0], 36, Color(n[2], a), 1, F0, S.x - 90)
	if n[1] != "": txt(Vector2(S.x / 2, y + 67), n[1], 19, Color(CREAM, a), 1, F2, S.x - 90)
func _task(S: Vector2) -> void:
	var w = 560.0; var ls = lines(task, 19, w - 40); var h: float = 44.0 + ls.size() * 24; panel(Rect2(14, 14, w, h), 0.90); txt(Vector2(34, 40), task_n, 18, GOLD, 0, F1)
	for i in ls.size(): txt(Vector2(34, 64 + i * 24), ls[i], 19, CREAM, 0, F2)
func lines(s: String, sz: int, w: float, f: Font = F2) -> Array:
	var o := [""]
	for q in s.split(" "):
		var n: String = (o[-1] + " " + q).strip_edges()
		if wid(n, sz, f) > w:
			o.append(q)
		else: o[-1] = n
	return o
# floor plan
func _plan(r: Rect2, t: Thief) -> void:
	panel(r, 0.82); var h = party.house; var cm := Vector2i.ZERO
	for q in h.rooms: cm = Vector2i(maxi(cm.x, q.cell.x + 1), maxi(cm.y, q.cell.y + 1))
	var g := Vector2((r.size.x - 24) / cm.x, minf((r.size.y - 46) / cm.y, 44)); var o := r.position + Vector2(12, 12 + (r.size.y - 46 - g.y * cm.y) / 2); var mine := false
	for d in h.doors:
		if d.id > d.other: continue
		var a: House.Room = h.rooms[d.room]; var b: House.Room = h.rooms[h.doors[d.other].room]; c.draw_line(o + (Vector2(a.cell) + Vector2(0.5, 0.5)) * g, o + (Vector2(b.cell) + Vector2(0.5, 0.5)) * g, Color(GOLD, 0.7), 5)
	for q in h.rooms:
		var b := Rect2(o + Vector2(q.cell) * g + Vector2(4, 4), g - Vector2(8, 8)); var here: bool = q.id == t.room; c.draw_rect(b, Color(0.42, 0.30, 0.34) if here else Color(0.20, 0.14, 0.18)); c.draw_rect(b, CREAM if here else Color(GOLD, 0.5), false, 2.0 if here else 1.0); var cn := b.get_center(); var n = party.crowd(q.id)
		for i in mini(n, 6): c.draw_circle(Vector2(b.position.x + 6 + (i % 3) * 6, b.end.y - 6 - (i / 3) * 6), 2.2, Color(1, 0.86, 0.6, 0.9), true, -1, true)
		if q.spots.any(func(s: House.Spot) -> bool: return s.bank): var e := Vector2(b.end.x - 9, b.end.y - 8); c.draw_rect(Rect2(e - Vector2(5, 4), Vector2(10, 8)), GOLD); c.draw_rect(Rect2(e - Vector2(6, 6), Vector2(12, 3)), CREAM)
		if q.id == h.gala and party.gem_state in ["covered", "shown"]: c.draw_circle(Vector2(b.end.x - 8, b.position.y + 8), 4, GOLD if party.gem_state == "shown" else Color(GOLD, 0.45), true, -1, true)
		if t.glasses > 0:
			var k := 0
			for s in q.spots:
				if s.loot != "":
					c.draw_circle(Vector2(b.position.x + 7 + k * 8, b.position.y + 7), 3, Color(0.6, 1, 0.7), true, -1, true); k += 1
		var tr := 0
		for z in party.traps:
			if z.room == q.id and z.owner == t.pid:
				c.draw_rect(Rect2(cn.x - 6 + tr * 7, b.position.y + 5, 5, 5), t.info.col); tr += 1
		if here: c.draw_circle(cn + Vector2(0, 1), 6, t.info.col, true, -1, true); mine = true
	var R := t.rival()
	if R.st != "out" and (R.room == t.room or t.glasses > 0 or R.gem or G.level == 0 and not M.demo): var q: House.Room = h.rooms[R.room]; var cn := o + (Vector2(q.cell) + Vector2(0.5, 0.5)) * g + Vector2(12 if R.room == t.room else 0, 1); c.draw_circle(cn, 6, R.info.col, true, -1, true); c.draw_arc(cn, 6, 0, TAU, 20, DARK, 1.5, true)
	txt(Vector2(r.get_center().x, r.end.y - 12), G.L(h.rooms[t.room].name), 17, CREAM, 1, F2, r.size.x - 20)
