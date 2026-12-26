class_name Brain
# the rival's head: chooses an errand, walks there, presses the same buttons as a person
var t: Thief
var lv := 1                   # 0 novice, 1 rogue, 2 mastermind
var job := ""                 # search, bank, gem, trap, fight, drop, chat, steal, wait
var ref = null
var room := 0
var goal := Vector2.ZERO
var path := PackedVector2Array()
var pi_ := 0
var wait := 0.0
var job_t := 0.0
var trap_t := 9.0
var react := 0.0
var _last := Vector2.ZERO
var _stuck := 0.0
var done_n := 0
var mash := 0.0
# how much slower than a perfect thief: thought between two errands, stroll, seconds before going for the unveiled treasure, eagerness for treasure and thief in flight
var pause := 0.0
var pace := 1.0
var gem_lag := 0.0
var gem_wish := 1.0
var chase := 1.0
var trap_gap := 7.0
var _mused := false
func _init(th: Thief, level: int) -> void:
	t = th; lv = level; pause = [4.2, 0.9, 0.0][lv]; pace = [0.70, 0.90, 1.0][lv]; gem_lag = [20.0, 5.0, 0.0][lv]; gem_wish = [0.22, 0.65, 1.0][lv]; chase = [0.15, 0.60, 1.0][lv]; trap_gap = [32.0, 14.0, 7.0][lv]; trap_t = [25.0, 9.0, 4.0][lv]
func rnd() -> float: return t.party.rng.randf()
func think(dt: float) -> void:
	var c := t.ctl; c.clear(); var P: Party = t.party
	if P.state == "over": return
	trap_t -= dt; job_t += dt; react -= dt
	if t.st == "glue":
		mash -= dt
		if mash <= 0:
			mash = [0.30, 0.20, 0.13][lv]; c.use_p = true
		return
	if t.st != "free": return
	if t.confuse > 0 and lv == 0 and rnd() < 0.3: return
	if t.act != "":
		c.use = true
		if t.act in ["search", "take", "bank"] and t.seen > 0 and t.susp > [0.95, 0.72, 0.60][lv] and rnd() < dt * 5: c.use = false; wait = 1.5; job = ""
		return
	_manners(P, c, dt)
	if c.social or c.item: return
	if wait > 0: wait -= dt; return
	if job == "" or job_t > 22.0 or _stale(P):
		if pause > 0 and not _mused: _mused = true; job = ""; wait = pause * (0.5 + rnd()); return      # stands there and wonders what to do next
		_mused = false; _choose(P)
	_go(P, c, dt)
func _manners(P: Party, c: Thief.Ctl, dt: float) -> void:
	var r := t.rival(); var near := r.room == t.room and r.p.distance_to(t.p) < 1.4 and not r.st in ["out", "up", "fall", "door"]
	if near and t.soc_t <= 0:
		if P.barb_by == r.pid and P.time - P.barb_t < 1.45 and P.time - P.barb_t > [1.0, 0.7, 0.45][lv]:
			if rnd() < [0.25, 0.6, 0.9][lv] * dt * 12:
				c.social = true; return
		elif rnd() < dt * ([0.3, 0.7, 1.3][lv] if r.worth() < 150 and not r.gem and r.poise == 3 else [0.8, 2.0, 3.4][lv]) and not r.helpless(): c.social = true; return
	if t.soc_t <= 0 and t.susp > [0.75, 0.5, 0.35][lv] and rnd() < dt * 2.5:
		for g in P.guests:
			if g.room == t.room and g.p.distance_to(t.p) < 1.6 and g.met[t.pid] <= 0 and g.st == "free":
				c.social = true; return
	if t.item != "" and react <= 0:
		react = 1.0; var use_ := false
		match t.item:
			"champagne": use_ = P.crowd(t.room) >= 2 and (job in ["search", "gem"])
			"moustache": use_ = P.crowd(t.room) >= 1 and (job in ["search", "gem"] or t.susp > 0.6)
			"glasses": use_ = true
			"letter": use_ = r.susp > 0.35 or r.loot.size() >= 2 or r.gem
		if use_ and rnd() < [0.25, 0.6, 0.9][lv]: c.item = true
func _stale(P: Party) -> bool:
	match job:
		"search": return ref.empty_for[t.pid] or not t.has_room()
		"bank": return t.loot.is_empty() and not t.gem
		"gem": return P.gem_state != "shown"
		"drop": return not P.drops.has(ref) or (not t.has_room() and not ref.gem)
		"steal": var r := t.rival(); return r.st == "out" or (r.loot.is_empty() and not r.gem) or job_t > 9
	return false
func _choose(P: Party) -> void:
	job_t = 0; path = PackedVector2Array(); var h = P.house; var r := t.rival(); var left = P.left(); var v := t.worth()
	if t.gem or (v > 0 and (not t.has_room() or v >= [420, 330, 300][lv] or left < 34.0 or (rnd() < 0.12 and v > 150))): _to("bank", _nearest(func(s: House.Spot) -> bool: return s.bank)); return
	for d in P.drops:
		if (d.gem or t.has_room()) and h.dist(t.room, d.room) <= (6 if d.gem else 1) and rnd() < (gem_wish if d.gem else [0.4, 0.8, 1.0][lv]):
			job = "drop"; ref = d; room = d.room; goal = d.p; return
	if P.gem_state == "shown" and P.time > P.length * 0.75 + gem_lag and rnd() < gem_wish: job = "gem"; room = h.gala; goal = Vector2(0.0, 0.25); return
	if r.gem and rnd() < chase: job = "steal"; room = r.room; goal = r.p; return
	if r.room == t.room and r.worth() >= 200 and P.crowd(t.room) == 0 and rnd() < [0.15, 0.4, 0.7][lv]: job = "steal"; room = r.room; goal = r.p; return
	if trap_t <= 0 and _trap_job(P): return
	var best: House.Spot = null; var bs := -1e9
	for s in h.spots:
		if not s.search or s.empty_for[t.pid] or (lv == 2 and s.open and s.loot == "" and s.item == ""): continue
		if s.trap and (s.trap.owner == t.pid): continue
		if s.trap and t.known.has(s.trap.id) and lv == 0: continue
		var q = -float(h.dist(t.room, s.room)) * 2.6 - (s.front.distance_to(t.p) * 0.25 if s.room == t.room else 0.8) + rnd() * [4.0, 2.4, 1.6][lv] - P.crowd(s.room) * [0.3, 0.8, 1.2][lv]
		if (t.glasses > 0 or (lv == 2 and rnd() < 0.10)) and s.loot != "": q += 5.0
		if s.room == r.room and r.st == "free": q -= 0.8
		if q > bs: bs = q; best = s
	if best: _to("search", best)
	elif v > 0: _to("bank", _nearest(func(s: House.Spot) -> bool: return s.bank))
	else: job = "wait"; room = P.rng.randi() % h.rooms.size(); goal = h.free_point(room, P.rng)
func _to(j: String, s: House.Spot) -> void: job = j; ref = s; room = s.room; goal = s.front
func _nearest(f: Callable) -> House.Spot:
	var b: House.Spot = null; var bd := 1e9
	for s in t.party.house.spots:
		if f.call(s):
			var d = t.party.house.dist(t.room, s.room) * 10.0 + s.front.distance_to(t.p)
			if d < bd:
				bd = d; b = s
	return b
func _trap_job(P: Party) -> bool:
	if P.watchers(t).size() > 0 and lv > 0: return false
	var o := []
	for i in t.kit.size():
		if t.kit[i].n > 0:
			o.append(i)
	if o.is_empty(): return false
	var i: int = o[P.rng.randi() % o.size()]; t.sel = i; var w: String = Data.TRAPS[t.kit[i].key].where; var h = P.house; var r: House.Room = h.rooms[t.room]
	if w == "F":
		var c: Array = r.spots.filter(func(s: House.Spot) -> bool: return (s.search or s.bank) and s.trap == null and (not s.empty_for[1 - t.pid] or s.bank) and (s.loot == "" or lv < 2))
		if c.is_empty(): return false
		var s: House.Spot = c[P.rng.randi() % c.size()]; goal = s.front
	elif w == "D":
		var c: Array = r.doors.filter(func(d: House.Door) -> bool: return d.trap == null)
		if c.is_empty(): return false
		var d: House.Door = c[P.rng.randi() % c.size()]; goal = d.p + d.inward() * 0.95
	else:
		var c: Array = r.doors; var d: House.Door = c[P.rng.randi() % c.size()]; goal = h.push(t.room, d.p + d.inward() * P.rng.randf_range(1.3, 2.0) + Vector2(P.rng.randf_range(-0.4, 0.4), 0), 0.4)
	job = "trap"; ref = null; room = t.room; return true
func _go(P: Party, c: Thief.Ctl, dt: float) -> void:
	var h = P.house
	if job in ["steal"]: var r := t.rival(); room = r.room; goal = r.p
	if job == "drop" and P.drops.has(ref): goal = ref.p; room = ref.room
	# leave known traps alone, or take them along
	var q = P.trap_near(t)
	if q and lv > 0 and rnd() < 0.5: c.sneak = true; c.use_p = true; c.use = true; return
	var g := goal; var d: House.Door = null
	if room != t.room:
		d = h.next_door(t.room, room)
		if d == null:
			job = ""; return
	if d: g = d.p + d.inward() * 0.30
	if path.is_empty() or path[path.size() - 1].distance_to(g) > 0.55 or pi_ >= path.size() + 3: path = h.path(t.room, t.p, g); pi_ = 1; _avoid(P)
	while pi_ < path.size() and t.p.distance_to(path[pi_]) < 0.26: pi_ += 1
	var u := (path[pi_] if pi_ < path.size() else g) - t.p; var near := t.p.distance_to(g)
	if d and near < 0.45: u = -d.inward()
	elif not d and near < (0.40 if job != "steal" else 1.1): _arrive(P, c); return
	c.mv = u.normalized() * pace if u.length() > 0.03 else Vector2.ZERO
	if t.confuse > 0 and lv > 0: c.mv = -c.mv if rnd() < [0.0, 0.7, 0.93][lv] else c.mv
	c.sneak = _wary > 0; _wary -= dt
	if near < 1.6 and _wary <= -4.0 and rnd() < [0.0, 0.35, 0.75][lv] * dt * 1.5: _wary = 1.3
	# caught on a corner?
	if t.p.distance_to(_last) < 0.02 * dt * 60 * 0.5: _stuck += dt
	else: _stuck = 0
	_last = t.p
	if _stuck > 0.7: _stuck = 0; path = PackedVector2Array(); job = "" if rnd() < 0.4 else job; wait = 0.0; t.p = h.push(t.room, t.p + Vector2(rnd() - 0.5, rnd() - 0.5) * 0.3, t.rad)
var _wary := 0.0
func _avoid(P: Party) -> void:       # bend the way around known traps
	for q in P.traps:
		if q.room == t.room and q.where == "L" and q.owner != t.pid and t.known.has(q.id):
			for i in range(1, path.size() - 1):
				if path[i].distance_to(q.p) < 0.75:
					path[i] = P.house.push(t.room, q.p + (path[i] - q.p).normalized() * 0.9 if path[i].distance_to(q.p) > 0.05 else q.p + Vector2(0.9, 0), 0.3)
func _arrive(P: Party, c: Thief.Ctl) -> void:
	match job:
		"search":
			var s: House.Spot = ref
			if s.trap and t.known.has(s.trap.id): c.use_p = true; c.use = true; return
			if P.watchers(t).size() > 0 and t.disguise <= 0 and t.susp > [0.8, 0.35, 0.15][lv]:       # wait until nobody looks, or go elsewhere
				if job_t > 9.0 or rnd() < 0.004: job = ""
				return
			t.dir = atan2(s.p.x - t.p.x, s.p.y - t.p.y); c.use_p = true; c.use = true
			if s.type == "vitrine" and lv > 0: c.sneak = true; t.sneaking = true
		"bank", "gem": c.use_p = true; c.use = true
		"trap": c.trap = true; trap_t = trap_gap * (0.7 + rnd() * 0.6); job = ""
		"steal":
			if t.soc_t <= 0 and (P.crowd(t.room) == 0 or P.house.dark > 0.5 or rnd() < 0.02):
				c.social = true
		_: job = ""; wait = 0.3 + rnd()
