class_name Party extends Node3D
# one evening: clock, rules, traps, loot, suspicion, programme
signal news(text: String, sub: String, col: Color)
signal popup(room: int, p: Vector2, text: String, icon: String, col: Color, pid: int)
signal snap(victim: Body, caption: String, points: int)
signal ended
class Trap:
	var id: int; var key: String; var where: String; var room: int; var p: Vector2; var owner: int; var node: Node3D; var mark: Node3D; var spot: House.Spot; var door: House.Door; var clean := 0.0; var age := 0.0; var spared := {}
class Drop:
	var key: String; var room: int; var p: Vector2; var y := 0.0; var vy := 0.0; var node: Node3D; var by := -1; var t := 0.0; var gem := false
var house: House
var rng := RandomNumberGenerator.new()
var thieves: Array = []
const OUT_TIME := 5.0         # seconds in front of the door
var guests: Array = []        # butler is the last one
var butler: Guest
var traps: Array = []
var drops: Array = []
var fx: Fx
var time := 0.0
var length := 300.0
var state := "play"           # play, over
var over_t := 0.0
var level := 1
var gem_state := "covered"    # covered, shown, carried, dropped, safe
var gem_by := -1
var ev := ""
var ev_t := 0.0
var ev_room := 0
var plan: Array = []          # [time, event]
var special_t := 0.0
var warned := false
var lurch := 0.0
var _tid := 0
var _late := 0.0
var log: Array = []           # what happened, for the newspaper
var guest_hits := 0
var cam_shake := 0.0
var shake_room := -1
var alarm_t := 0.0
var voices := true

func setup(place: Dictionary, minutes: float, lvl: int, kits: Array, ai: Array, seed_ := 0) -> void:
	rng.seed = seed_ if seed_ != 0 else randi(); length = minutes * 60.0; level = lvl; house = House.new(); add_child(house); house.build(place); fx = Fx.new(); add_child(fx); fx.party = self
	for i in 2:
		var t := Thief.new(); add_child(t); t.start(i, self, house.start_room, kits[i]); thieves.append(t)
		if ai[i] >= 0: t.brain = Brain.new(t, ai[i])
	var gs: Array = Data.GUESTS.slice(0, place.guests)
	for i in gs.size():
		var g := Guest.new(); add_child(g); var r := rng.randi() % house.rooms.size()
		while r == house.start_room:
			r = rng.randi() % house.rooms.size()
		g.start(gs[i], self, r); guests.append(g)
	butler = Guest.new(); butler.butler = true; add_child(butler); butler.start({"id": "butler", "name": "Mr Slowcombe", "tint": Color.WHITE, "walk": "walk_formal"}, self, house.gala); guests.append(butler)
	_hide_loot()
	var e := ["dark", "dance", "speech", "mouse", "hide"]
	for i in range(4, 0, -1): var j := rng.randi() % (i + 1); var s = e[i]; e[i] = e[j]; e[j] = s
	var n := 2 if minutes < 4 else (4 if minutes < 7 else 5)
	for i in n: plan.append([length * (0.13 + 0.60 * i / n), e[i]])
	special_t = 26.0
func _hide_loot() -> void:
	var s: Array = house.spots.filter(func(q: House.Spot) -> bool: return q.search and q.room != house.start_room); _mix(s); var keys: Array = Data.LOOT.keys(); _mix(keys); var n := mini(11, s.size() - 6); var k := 0
	for i in n: s[k].loot = keys[i % keys.size()]; k += 1
	for it in ["moustache", "champagne", "glasses", "letter", "moustache", "champagne"]:
		if k < s.size():
			s[k].item = it; k += 1
func _mix(a: Array) -> void:
	for i in range(a.size() - 1, 0, -1):
		var j := rng.randi() % (i + 1); var t = a[i]; a[i] = a[j]; a[j] = t

# ---------- clock
func hour() -> float: return 20.0 + 4.0 * clampf(time / length, 0, 1)
func clock_text() -> String: var h := hour(); return "%d:%02d" % [int(h) if h < 24 else 0, int(fposmod(h, 1.0) * 60)]
func left() -> float: return maxf(0, length - time)
func tick(dt: float) -> void:
	if state == "over": over_t += dt
	else: time += dt
	_programme(dt); _special(dt)
	for t in thieves:
		if t.brain: t.brain.think(dt)
		t.tick(dt)
		if t.st == "out" and t.st_t <= 0 and state != "over": _back_in(t)     # through the door again
	for g in guests: g.tick(dt)
	_bodies(dt); _floor(); _drops(dt); _suspicion(dt)
	for t in traps: t.age += dt
	cam_shake = maxf(0, cam_shake - dt * 1.8); alarm_t = maxf(0, alarm_t - dt); fx.tick(dt)
	_late += dt
	if _late > 42.0 and time < length * 0.92:                   # somebody mislays something now and then
		_late = 0; var e: Array = house.spots.filter(func(s: House.Spot) -> bool: return s.search and s.loot == "" and s.item == "" and s.open)
		if e.size() > 2:
			var s: House.Spot = e[rng.randi() % e.size()]; s.open = false; s.empty_for = [false, false]
			if rng.randf() < 0.6:
				s.loot = Data.LOOT.keys()[rng.randi() % 12]
			else: s.item = Data.ITEMS.keys()[rng.randi() % 4]
func _programme(dt: float) -> void:
	if ev != "":
		ev_t -= dt
		if ev_t <= 0: _end_event()
	if state == "over": return
	if ev == "" and not plan.is_empty() and time >= plan[0][0]: _event(plan.pop_front()[1])
	if gem_state == "covered" and time >= length * 0.75: _unveil()
	if not warned and left() < 60.0 * minf(1.0, length / 300.0): warned = true; news.emit("One minute to midnight", "Only what is in a hamper counts.", Color(1, 0.55, 0.4)); say_butler(7)
	if time >= length: state = "over"; sound2("chime", null, 0); say_butler(8, 1.2); news.emit("Midnight", "Coats, please.", Color(1, 0.85, 0.5)); ended.emit()
func _event(k: String) -> void:
	ev = k; ev_t = Data.EVENTS[k].t; var E: Dictionary = Data.EVENTS[k]; ev_room = house.floor_room if k == "dance" else house.gala; var tx: String = E.text; news.emit(E.name, G.L(tx) % G.room(house.rooms[ev_room].name) if "%s" in tx else tx, Color(1, 0.82, 0.45)); say_butler(E.voice)
	match k:
		"dark": house.dark = 1.0; sound2("fuse", null, 0)
		"dance", "speech":
			var i := 0; var n := guests.size() - 1
			for g in guests:
				if g.butler: continue
				var a := lerpf(-1.25, 1.25, float(i) / maxf(1, n - 1)); var q := Vector2(sin(a) * (2.2 if k == "dance" else 2.7), (0.4 if k == "dance" else -0.6) + cos(a) * 1.9); g.goto(ev_room, house.push(ev_room, q, 0.4), "dance" if k == "dance" else "listen"); g.look = rng.randf() * TAU; i += 1
		"mouse":
			sound2("gasp", null, 0)
			for g in guests:
				if not g.butler:
					g._far()
		"hide":
			for g in guests:
				if not g.butler:
					hide_goal(g)
func hide_goal(g: Guest) -> void:
	var s: Array = house.spots.filter(func(q: House.Spot) -> bool: return q.search and house.dist(g.room, q.room) <= 1 and q != g.target)
	if s.is_empty():
		return
	var q: House.Spot = s[rng.randi() % s.size()]; g.goto(q.room, q.front, "hide"); g.target = q; g.look_t = 0
func _end_event() -> void:
	if ev == "dark": house.dark = 0.0
	for g in guests:
		if g.mode in ["dance", "listen", "panic", "hide"]:
			g.mode = "idle"; g.t = rng.randf_range(0.3, 2.5); g.target = null
	if ev == "speech": sound2("applause", null, -4)
	ev = ""
func _unveil() -> void:
	gem_state = "shown"; house.cover.visible = false; house.treasure.visible = true; news.emit(house.place.treasure[1], G.L("Worth £1000. It stands in the %s.") % G.room(house.rooms[house.gala].name), Color(1, 0.86, 0.4)); say_butler(6); sound2("applause", null, -2); fx.sparkle(house.gala, Vector2(0, -0.9), 1.3, 26)
func _special(dt: float) -> void:
	special_t -= dt; lurch = 0.0
	match house.place.id:
		"liner":
			if special_t < 0: special_t = 30.0
			var k := 30.0 - special_t                       # rolls for six seconds
			if k < 6.0 and time > 5: lurch = sin(k / 6.0 * TAU) * sin(k / 6.0 * PI)
			if special_t < 1.2 and special_t + dt >= 1.2: sound2("whoosh", null, -4, 0.45)
			house.sway = lerpf(house.sway, lurch * 0.10, 1 - exp(-dt * 6))
			if absf(lurch) > 0.05:
				var v := Vector2(lurch * 2.7, 0)
				for b in thieves + guests:
					if b.y <= 0 and not b.st in ["door", "glue", "out"]:
						b.p = house.push(b.room, b.p + v * dt, b.rad)
				for t in traps:
					if t.key == "marbles":
						t.p = house.push(t.room, t.p + v * dt * 1.4, 0.35); _trap_at(t)
				for d in drops: d.p = house.push(d.room, d.p + v * dt * 1.2, 0.2)
		"train":
			if special_t < 0: special_t = 46.0; sound2("whoosh", null, 0, 0.5)
			if ev != "dark": house.dark = 1.0 if special_t > 39.0 and time > 5 else 0.0

# ---------- bodies against each other
func _bodies(_dt: float) -> void:
	var a: Thief = thieves[0]; var b: Thief = thieves[1]
	for t in thieves:
		for g in guests:
			if g.room == t.room and g.p.distance_to(t.p) < 0.52 and not t.st in ["door", "up", "fall", "out"] and not g.helpless(): var u = t.p - g.p; t.p = house.push(t.room, g.p + (u.normalized() if u.length() > 0.02 else Vector2.RIGHT) * 0.52, t.rad)
	if a.room == b.room and a.p.distance_to(b.p) < 0.55 and not a.st in ["door", "up", "out"] and not b.st in ["door", "up", "out"]:
		var u := (b.p - a.p).normalized() if a.p.distance_to(b.p) > 0.02 else Vector2.RIGHT; var m := (a.p + b.p) / 2; a.p = house.push(a.room, m - u * 0.275, a.rad); b.p = house.push(b.room, m + u * 0.275, b.rad)
func crowd(r: int) -> int:
	var n := 0
	for g in guests:
		if g.room == r and not g.butler:
			n += 1
	return n
func watchers(t: Body) -> Array: return guests.filter(func(g: Guest) -> bool: return g.can_see(t.p, t.room))
func _suspicion(dt: float) -> void:
	for t in thieves:
		if t.st == "out": continue
		var w := watchers(t); t.seen = w.size(); var bad := 0.0
		match t.act:
			"search": bad = 0.24
			"set": bad = 0.55
			"disarm": bad = 0.10
			"take": bad = 0.16
			"bank": bad = 0.20
		if t.soot > 0: bad += 0.05
		if t.stink > 0: bad += 0.07
		if t.gem: bad += 0.06
		if alarm_t > 0 and t.act == "": bad += 0.0
		if t.disguise > 0: bad = 0.0
		if t.seen > 0 and bad > 0:
			raise(t, bad * dt * (1.0 + 0.35 * (mini(t.seen, 3) - 1)))
			if bad > 0.09: t.watched_act = 0.3
			for g in w: g.sees = 1.0 if bad > 0.12 else maxf(g.sees, 0.6)
		elif t.seen == 0: t.susp = maxf(0, t.susp - dt * 0.022)
func raise(t: Thief, v: float) -> void:
	if t.st == "out" or state == "over": return
	t.susp = clampf(t.susp + v, 0, 1)
	if t.susp >= 1.0: escort(t)
func escort(t: Thief) -> void:
	t.stats.out += 1; t.out_took = t.gem or not t.loot.is_empty()
	if G.players == 2 or t.pid != G.hero or G.main.demo: news.emit(G.L("%s is shown the door") % t.who, "Everything carried is lost.", t.info.col)      # the player gets the big notice of the Hud
	else: sound2("door", t, 2, 0.7); sound2("wah", t, -3)
	if not G.main.demo and (G.players == 2 or t.pid == G.hero): G.rumble(G.main.slot(t.pid), 1.0, 0.5)
	popup.emit(t.room, t.p, "Out!", "", Color(1, 0.4, 0.3), -1); snap.emit(t, G.L("%s shown the door") % t.info.name, 3); log.append(["out", t.pid]); say_butler(9 if rng.randf() < 0.5 else 10, 0.3); fx.puff(t.room, t.p, 1.4)
	_return_loot(t)
	if t.gem: _drop_gem(t)
	t.cancel(); t.st = "out"; t.st_t = OUT_TIME; t.y = -50; t.susp = 0.0
func _return_loot(t: Thief) -> void:
	for k in t.loot:
		var s: Array = house.spots.filter(func(q: House.Spot) -> bool: return q.search and q.loot == "" and q.item == "" and q.trap == null)
		if s.size() > 0:
			var q: House.Spot = s[rng.randi() % s.size()]; q.loot = k; q.empty_for = [false, false]; q.open = false
	t.loot.clear()
func _back_in(t: Thief) -> void: t.st = "free"; t.y = 0; t.susp = 0.25; t.room = house.start_room; t.p = house.push(t.room, Vector2(-0.8 + 1.6 * t.pid, 1.4), 0.4); t.dir = 0; t.shy = 2.0; t.soot = 0; t.stink = 0; t.custard = 0; t.sneeze = 0; fx.puff(t.room, t.p, 1.0); sound("door", t.room, -4); popup.emit(t.room, t.p, "Back again!", "", Color(0.75, 1, 0.75), t.pid)

# ---------- traps
func trap_near(t: Thief) -> Trap:         # enemy trap that is known and within reach
	for q in traps:
		if q.room == t.room and q.owner != t.pid and t.known.has(q.id) and q.p.distance_to(t.p) < (1.0 if q.where != "L" else 1.15):
			return q
	return null
func spot_near(t: Body) -> House.Spot:
	var b: House.Spot = null; var bd := 0.85
	for s in house.rooms[t.room].spots:
		var d: float = minf(t.p.distance_to(s.front), _edge(s, t.p) + 0.12)
		if d < bd: bd = d; b = s
	return b
func _edge(s: House.Spot, q: Vector2) -> float: var u := ((q - s.p).rotated(s.turn)).abs() - s.half; return Vector2(maxf(u.x, 0), maxf(u.y, 0)).length()
func door_near(t: Body, r := 1.35) -> House.Door:
	for d in house.rooms[t.room].doors:
		if d.p.distance_to(t.p) < r:
			return d
	return null
func gem_near(t: Thief) -> bool: return gem_state == "shown" and t.room == house.gala and t.p.distance_to(Vector2(0, -0.9)) < 1.35
# what would the trap button do here? -> [ok, text]
func can_place(t: Thief) -> Array:
	if t.gem: return [false, "Hands full"]
	var k: Dictionary = t.kit[t.sel]; var w: String = Data.TRAPS[k.key].where
	if k.n <= 0: return [false, "Refilling"]
	if w == "F":
		var s := spot_near(t)
		if s == null or s.passage >= 0: return [false, "Needs furniture"]
		if s.trap and s.trap.owner == t.pid: return [false, "Trap is set"]
		return [true, "", s]
	if w == "D":
		var d := door_near(t)
		if d == null: return [false, "Needs a door"]
		if d.trap and d.trap.owner == t.pid: return [false, "Trap is set"]
		return [true, "", d]
	if door_near(t, 0.75): return [false, "Too close to a door"]
	for q in traps:
		if q.where == "L" and q.room == t.room and q.p.distance_to(t.p) < 0.85 and q.owner == t.pid:
			return [false, "Too close to a trap"]
	return [true, "", t.p]
func place(t: Thief) -> void:
	var c := can_place(t)
	if not c[0]: popup.emit(t.room, t.p, c[1], "", Color(1, 0.7, 0.55), t.pid); sound2("tick", t, -4, 0.6); return
	var r = c[2]; t.begin("set", 0.75, r, "farm_plantseed" if Data.TRAPS[t.kit[t.sel].key].where == "L" else "interact"); t.act_ref = r
	if r is House.Spot: t.dir = atan2(r.p.x - t.p.x, r.p.y - t.p.y)
	elif r is House.Door: t.dir = atan2(r.p.x - t.p.x, r.p.y - t.p.y)
func add_trap(key: String, owner: int, room: int, where_ref) -> Trap:
	var q := Trap.new(); _tid += 1; q.id = _tid; q.key = key; q.where = Data.TRAPS[key].where; q.owner = owner; q.room = room
	if q.where == "F":
		q.spot = where_ref; q.p = q.spot.front
		if q.spot.trap:
			remove(q.spot.trap)
	elif q.where == "D":
		q.door = where_ref; q.p = q.door.p + q.door.inward() * 0.45
		if q.door.trap:
			remove(q.door.trap)
	else: q.p = where_ref
	if q.spot: q.spot.trap = q
	if q.door: q.door.trap = q; house.doors[q.door.other].trap = q
	q.node = fx.trap_model(key); q.mark = fx.trap_mark(key, owner); add_child(q.node); add_child(q.mark); _trap_at(q); traps.append(q)
	for i in 2:
		if i != owner and thieves[i].room == room and thieves[i].st != "out":
			thieves[i].known[q.id] = true       # was watching
	thieves[owner].known[q.id] = true; _marks(q); return q
func _trap_at(q: Trap) -> void:
	var g := house.at(q.room, q.p); q.node.position = g; q.mark.position = g + Vector3(0, 0.02, 0)
	if q.where == "F": q.mark.position = house.at(q.room, q.spot.p, Data.PROPS[q.spot.type][2] + 0.35)
	if q.where == "D": q.mark.position = house.at(q.room, q.door.p + q.door.inward() * 0.25, 2.55 if q.door.side != "S" else 1.45)
func _marks(q: Trap) -> void:            # who may see it: render layers 11 and 12
	var l := 0
	for i in 2:
		if thieves[i].known.has(q.id):
			l |= 1 << (10 + i)
	for n in q.mark.find_children("*", "VisualInstance3D", true, false) + ([q.mark] if q.mark is VisualInstance3D else []): n.layers = l
	for n in q.node.find_children("*", "VisualInstance3D", true, false): n.layers = l
func found(t: Thief, q: Trap) -> void: _marks(q); popup.emit(q.room, q.p, "Aha!", "t_" + q.key, Color(1, 0.9, 0.5), t.pid); sound2("good", t, -8)
func remove(q: Trap) -> void:
	traps.erase(q); q.node.queue_free(); q.mark.queue_free()
	if q.spot and q.spot.trap == q: q.spot.trap = null
	if q.door:
		if q.door.trap == q: q.door.trap = null
		var o: House.Door = house.doors[q.door.other]
		if o.trap == q:
			o.trap = null
func swept(_g: Guest, q: Trap) -> void: popup.emit(q.room, q.p, "Tidied up", "t_" + q.key, Color(0.85, 0.85, 0.8), -1); say_butler(11, 0.0, q.room); remove(q)
func _floor() -> void:
	for q in traps.duplicate():
		if q.where != "L" or not traps.has(q) or q.age < 0.5: continue
		for b in thieves + guests:
			if b.room != q.room or b.y > 0.05 or b.shy > 0 or b.st in ["door", "up", "fall", "glue", "zap", "out"] or (b is Guest and b.butler): continue
			if b is Thief and b.pid == q.owner and b.st != "slide": continue
			if b.st == "stun": continue
			if b is Thief and b.sneaking and b.known.has(q.id) and b.st == "free": continue     # steps over it on tiptoe
			if b.p.distance_to(q.p) < (0.58 if q.key == "marbles" else 0.46) and not _lucky(b, q): hit(b, q); break
func through(b: Body, d: House.Door, _o: House.Door) -> void:
	var q = d.trap
	if q == null or q.age < 0.5 or (b is Thief and b.pid == q.owner): return
	if _lucky(b, q): return
	if b is Guest and b.butler: remove(q); say_butler(12, 0.0, b.room); return
	b.st = "free"; b.p = house.push(b.room, _o.p + _o.inward() * 1.05, b.rad)      # out of the frame, where everybody can enjoy it
	hit(b, q)
func _lucky(b: Body, q: Trap) -> bool:      # guests stroll past most traps without noticing how close it was; decided once per trap
	if b is Thief or b.st == "slide": return false
	if not q.spared.has(b): q.spared[b] = rng.randf() < 0.62
	return q.spared[b]
func spring_furniture(b: Body, s: House.Spot) -> bool:
	if s.trap == null or (b is Thief and b.pid == s.trap.owner): return false
	hit(b, s.trap); return true
func hit(b: Body, q: Trap) -> void:
	var T: Dictionary = Data.TRAPS[q.key]; b.chain = b.chain + 1 if b.st in ["slide", "stun", "fall"] else 1; var own: Thief = thieves[q.owner]; var room := b.room; var at_ := b.p; b.hitter = q.owner
	if b is Thief: b.cancel()
	var away := (b.p - q.spot.p).normalized() if q.spot else Vector2.ZERO; var mv: Vector2 = b.slide_v.normalized() if b.st == "slide" else (b.vel.normalized() if b.vel.length() > 0.3 else b.fwd())
	fx.trap_go(q, b); var pitch := rng.randf_range(0.95, 1.06)
	match q.key:
		"glove": sound("glove", room, 0, pitch); b.dir = atan2(-away.x, -away.y); b.slide(away * 7.6, T.stun); quake(room, 0.5)
		"soot": sound("soot", room, 0, pitch); b.soot = 14.0; b.stun(T.stun, "dizzy"); quake(room, 0.4)
		"pepper": sound("perfume", room, -2, 0.8); b.sneeze = 10.0; b._sneeze_n = 0.3; b.stun(T.stun, "hit_head")
		"whoopee": sound("whoopee", room, 2, pitch); b.stun(T.stun, "confused"); noise(b, 0.34 if b is Thief else 0.0)
		"pudding": sound("pudding", room, 0, pitch); b.custard = 5.5; b.stun(T.stun, "dizzy"); quake(room, 0.3)
		"zap": sound("zap", room, 0, pitch); b.st = "zap"; b.st_t = T.stun; b.play("shiver", 3.0, 0.05, true)
		"marbles": sound("marbles", room, 0, pitch); b.slide(mv * 6.3, T.stun)
		"glue": sound("glue", room, 0, pitch); b.st = "glue"; b.st_t = T.stun if b is Thief else 2.5; b.p = q.p; b.play("confused")
		"spring": sound("spring", room, 0, pitch); b.fly(T.stun); quake(room, 0.4)
		"perfume": sound("perfume", room, 0, pitch); b.stink = 11.0; b.stun(T.stun, "confused"); _flee(room)
		"mallet": sound("mallet", room, 2, pitch); b.confuse = 6.0; b.stun(T.stun, "dizzy"); quake(room, 0.3)
	remove(q)
	if b is Thief:
		var pts := 40 * b.chain; b.stats.got += 1
		if b.pid != q.owner:
			own.score += pts; own.stats.hits += 1; own.stats.style += pts; own.stats.best = maxi(own.stats.best, b.chain); popup.emit(room, at_, ("+£%d" % pts) if b.chain < 2 else "%s  +£%d" % [G.L(["", "", "Double!", "Triple!", "Quadruple!"][mini(b.chain, 4)]), pts], "t_" + q.key, own.info.col, -1)
			if own.stats.hits % 3 == 1 or b.chain > 1: voice(own, 5, -4, 0.9)
		else: popup.emit(room, at_, "Own goal", "t_" + q.key, Color(1, 0.6, 0.5), -1)
		drop_from(b); b.say({"pudding": 8, "zap": 12, "spring": 7, "marbles": 7, "glove": 6, "mallet": 6, "soot": 9}.get(q.key, 9)); snap.emit(b, _caption(b, q), 2 + b.chain * 2 + (1 if q.key in ["spring", "pudding", "zap", "glove"] else 0)); log.append(["trap", b.pid, q.key, q.owner, b.chain])
	else:
		guest_hits += 1; log.append(["guest", b.who, q.key]); snap.emit(b, G.L("%s meets %s") % [G.L(b.who), G.L({"glove": "a boxing glove", "soot": "a soot bomb", "pepper": "sneezing powder", "whoopee": "a whoopee cushion", "pudding": "a bucket of pudding", "zap": "an electric doorknob", "marbles": "some marbles", "glue": "flypaper", "spring": "a spring board", "perfume": "a terrible smell", "mallet": "a croquet mallet"}[q.key])], 3); blame(b, q)
func _caption(b: Thief, q: Trap) -> String: return "%s %s" % [b.info.name, G.L({"glove": "takes one on the chin", "soot": "in a new shade", "pepper": "is allergic to manners", "whoopee": "makes a remark", "pudding": "has dessert early", "zap": "is thrilled to be here", "marbles": "takes up skating", "glue": "decides to stay", "spring": "leaves by the ceiling", "perfume": "wears something bold", "mallet": "sees the joke"}[q.key])]
func blame(g: Body, _q: Trap) -> void:      # whoever stands closest gets the blame
	var b: Thief = null; var bd := 99.0
	for t in thieves:
		if t.room == g.room and t.st != "out" and t.p.distance_to(g.p) < bd and t.disguise <= 0:
			bd = t.p.distance_to(g.p); b = t
	sound("gasp", g.room, -2)
	if b == null: return
	popup.emit(b.room, b.p, "It was you!", "", Color(1, 0.4, 0.3), -1); raise(b, 0.34)
	if _q.owner != b.pid: thieves[_q.owner].stats.framed += 1; news.emit(G.L("%s gets the blame") % b.who, G.L("%s is most displeased.") % G.L(g.who), b.info.col)
	for w in guests:
		if w.room == g.room:
			w.sees = 1.0; w.look = atan2(b.p.x - w.p.x, b.p.y - w.p.y); w.look_t = 2.0
func noise(b: Body, v: float) -> void:
	for g in guests:
		if not g.butler and house.dist(g.room, b.room) <= (1 if v > 0.1 else 0) and g.mode in ["idle", "walk"]:
			if g.room == b.room: g.mode = "idle"; g.t = 2.5; g.look = atan2(b.p.x - g.p.x, b.p.y - g.p.y); g.look_t = 2.5; g.sees = 0.8
			elif v > 0.3: g.goto(b.room, house.push(b.room, b.p + Vector2(rng.randf_range(-1, 1), 1.0), 0.4))
	if b is Thief and v > 0 and b.disguise <= 0 and crowd(b.room) > 0: raise(b, v)
func _flee(room: int) -> void:
	for g in guests:
		if g.room == room and not g.butler and g.st == "free":
			g._far(); g.t = 3.5
func quake(room: int, v: float) -> void: cam_shake = maxf(cam_shake, v); shake_room = room

# ---------- loot on the floor
func drop_from(t: Thief) -> void:
	if t.gem: _drop_gem(t); return
	var i := t.top_loot()
	if i < 0: return
	var k: String = t.loot[i]; t.loot.remove_at(i); _drop(k, t.room, t.p, t.pid)
func _drop(k: String, room: int, p: Vector2, by: int) -> void:
	var d := Drop.new(); d.key = k; d.room = room; d.p = house.push(room, p + Vector2(rng.randf_range(-0.7, 0.7), rng.randf_range(0.1, 0.7)), 0.3); d.by = by; d.y = 1.0; d.vy = 3.4; d.node = fx.loot_model(k); add_child(d.node); drops.append(d)
func _drop_gem(t: Thief) -> void: t.gem = false; gem_state = "dropped"; gem_by = -1; var d := Drop.new(); d.key = "gem"; d.gem = true; d.room = t.room; d.p = t.p; d.by = t.pid; d.y = 1.2; d.vy = 3.0; d.node = Node3D.new(); add_child(d.node); house.treasure.reparent(d.node); house.treasure.position = Vector3.ZERO; house.treasure.visible = true; house.treasure.scale = Vector3.ONE; drops.append(d)
func _drops(dt: float) -> void:
	for d in drops.duplicate():
		d.t += dt; d.vy -= dt * 14.0; d.y += d.vy * dt
		if d.y < 0: d.y = 0; d.vy = -d.vy * 0.35 if d.vy < -1.5 else 0.0
		d.node.position = house.at(d.room, d.p, d.y + (0.30 if not d.gem else 0.0) + 0.04 * sin(time * 4)); d.node.rotation.y += dt * 1.8
		for t in thieves:
			if t.room == d.room and t.st == "free" and t.p.distance_to(d.p) < 0.62 and not (d.by == t.pid and d.t < 1.6) and d.t > 0.35:
				if d.gem: _take_gem(t); drops.erase(d); d.node.queue_free(); break
				if t.has_room(): t.loot.append(d.key); sound2("loot", t, -4); popup.emit(t.room, t.p, Data.LOOT[d.key][0], "l_" + d.key, t.info.col, -1); d.node.queue_free(); drops.erase(d); break
func _take_gem(t: Thief) -> void: t.gem = true; gem_state = "carried"; gem_by = t.pid; house.treasure.reparent(t); house.treasure.position = Vector3(0, t.tall * 0.52, 0.42); house.treasure.rotation = Vector3.ZERO; house.treasure.visible = true; house.treasure.scale = Vector3.ONE * 0.85; sound2("loot", null, 0); news.emit(G.L("%s has it!") % t.who, G.L("%s is on the move.") % G.L(house.place.treasure[1]), t.info.col); say_butler(13, 0.4)

# ---------- actions
func use_text(t: Thief) -> String:
	if t.st == "glue": return "Pull free!"
	if t.st != "free": return ""
	if trap_near(t): return "Pocket the trap"
	if gem_near(t) and not t.gem: return G.L("Take %s") % G.L(house.place.treasure[1])
	var s := spot_near(t)
	if s:
		if s.passage >= 0: return "Secret passage"
		if s.bank: return ("Hide the loot" if t.loot.size() > 0 or t.gem else "")
		if s.search and not t.gem: return G.L("Search the %s") % G.L(Data.PROPS[s.type][4]) if not s.empty_for[t.pid] else "Already searched"
	return ""
func use(t: Thief) -> void:
	var q := trap_near(t)
	if q: t.begin("disarm", 0.95, q.p, "fixing_kneeling" if q.where == "L" else "interact"); t.act_ref = q; return
	if gem_near(t) and not t.gem: t.begin("take", 1.9, null, "interact"); return
	var s := spot_near(t)
	if s == null: return
	if s.passage >= 0:
		if t.ctl.use_p:
			t.passage(s)
		return
	if s.trap and s.trap.owner != t.pid and not t.known.has(s.trap.id): spring_furniture(t, s); return
	if s.bank:
		if t.loot.size() > 0 or t.gem: t.begin("bank", 0.8, s, "interact")
		return
	if not s.search or t.gem or s.empty_for[t.pid]: return
	if house.place.id == "museum" and s.type == "vitrine" and not t.sneaking: alarm_t = 3.0; sound("alert", t.room, 2, 1.2); popup.emit(t.room, t.p, "Alarm!", "", Color(1, 0.4, 0.3), -1); noise(t, 0.12)
	t.begin("search", 1.15, s, "fixing_kneeling" if Data.PROPS[s.type][2] < 0.9 else "chest_open"); sound("rummage", t.room, -6, rng.randf_range(0.9, 1.1))
func done(t: Thief, a: String, r) -> void:
	match a:
		"set":
			var k: Dictionary = t.kit[t.sel]
			if k.n > 0:
				k.n -= 1; add_trap(k.key, t.pid, t.room, r); sound("set", t.room, -4)
		"disarm":
			if traps.has(r):
				var got: String = r.key; remove(r); sound("disarm", t.room, -4); var mine: Array = t.kit.filter(func(k: Dictionary) -> bool: return k.key == got); var k: Dictionary = mine[0] if mine.size() > 0 else t.kit[t.sel]; k.n = mini(k.n + 1, 3); popup.emit(t.room, t.p, "Yours now", "t_" + got, t.info.col, -1)
		"take":
			if gem_state == "shown":
				_take_gem(t)
		"bank":
			var v := t.worth(); t.stats.loot += t.loot.size()
			if t.gem: v += 1000; t.gem = false; gem_state = "safe"; gem_by = t.pid; house.treasure.visible = false; news.emit(G.L("%s hides %s") % [t.who, G.low(G.L(house.place.treasure[1]))], "+£1000", t.info.col); log.append(["gem", t.pid]); fx.sparkle(t.room, r.p, 1.0, 30)
			t.loot.clear(); t.score += v; popup.emit(t.room, t.p, "+£%d" % v, "", t.info.col, -1); sound("loot", t.room, 0); fx.sparkle(t.room, r.p, 1.0, 14)
			if rng.randf() < 0.5: t.say(4, -5)
		"search":
			var s: House.Spot = r; s.open = true
			if s.loot != "":
				if t.has_room(): t.loot.append(s.loot); popup.emit(t.room, t.p, "%s  £%d" % [G.L(Data.LOOT[s.loot][0]), Data.LOOT[s.loot][1]], "l_" + s.loot, t.info.col, -1); sound("loot", t.room, -2); s.loot = ""; s.empty_for = [true, s.empty_for[1]] if t.pid == 0 else [s.empty_for[0], true]
				else: popup.emit(t.room, t.p, "Pockets full. Find a hamper.", "l_" + s.loot, Color(1, 0.8, 0.6), t.pid)
			elif s.item != "" and s.item == t.item: s.empty_for[t.pid] = true; popup.emit(t.room, t.p, "One is plenty", "t_" + t.item, Color(0.8, 0.95, 1), t.pid)
			elif s.item != "":
				var old := t.item; t.item = s.item; s.item = old; popup.emit(t.room, t.p, Data.ITEMS[t.item][0], "t_" + t.item, Color(0.8, 0.95, 1), -1); sound("good", t.room, -4)
				s.empty_for[t.pid] = true
			else: s.empty_for[t.pid] = true; popup.emit(t.room, t.p, Data.NOTHING[rng.randi() % Data.NOTHING.size()], "", Color(0.9, 0.87, 0.78), t.pid)
func use_item(t: Thief) -> void:
	var r := t.rival()
	match t.item:
		"moustache": t.disguise = 18.0; fx.puff(t.room, t.p, 0.7); sound("good", t.room, -3)
		"champagne":
			sound("cork", t.room, 2); t.st = "act"; t.st_t = 0.5; t.play("cheer_two_arms", 1.4); fx.sparkle(t.room, t.p, 1.2, 24)
			for g in guests:
				if g.room == t.room and not g.butler:
					g.tipsy = 13.0
		"glasses":
			t.glasses = 14.0; sound2("good", t, -3)
			for q in traps:
				if not t.known.has(q.id):
					t.known[q.id] = true; _marks(q)
		"letter": raise(r, 0.40); popup.emit(r.room, r.p, "A word, please", "t_letter", Color(1, 0.6, 0.5), -1); news.emit(G.L("The butler has a word with %s") % r.who, "A letter has turned up.", r.info.col); sound2("alert", null, -4)
	t.item = ""

# ---------- manners
func social(t: Thief) -> void:
	if t.soc_t > 0: return
	var r := t.rival(); var close := r.room == t.room and r.p.distance_to(t.p) < 1.55 and not r.st in ["out", "up", "fall", "door"]
	if close:
		t.dir = atan2(r.p.x - t.p.x, r.p.y - t.p.y)
		if watchers(t).size() + watchers(r).size() > 0 and house.dark < 0.5: _barb(t, r); return
		_slap(t, r); return
	var b: Guest = null; var bd := 1.7
	for g in guests:
		if g.room == t.room and g.p.distance_to(t.p) < bd and g.st == "free":
			bd = g.p.distance_to(t.p); b = g
	t.soc_t = 0.8; t.st = "act"; t.st_t = 0.85; t.vel = Vector2.ZERO; t.play("greeting", 1.6, 0.1, true)
	if b == null: return
	t.dir = atan2(b.p.x - t.p.x, b.p.y - t.p.y)
	if b.met[t.pid] > 0: popup.emit(b.room, b.p, "Yes, quite.", "", Color(0.9, 0.87, 0.8), t.pid); return
	b.greet(t); b.met[t.pid] = 9.0; var v := 0.22 if t.soot <= 0 and t.stink <= 0 else 0.0; t.susp = maxf(0, t.susp - v); popup.emit(t.room, t.p, "Charmed" if v > 0 else "Good heavens!", "", Color(0.75, 1, 0.75) if v > 0 else Color(1, 0.7, 0.6), t.pid); sound2("good", t, -10)
	if rng.randf() < 0.35: t.say(10, -6)
var barb_t := 0.0
var barb_by := -1
func _barb(t: Thief, r: Thief) -> void:       # with witnesses only words are allowed; who answers in time wins
	var now := time + over_t
	if barb_by == r.pid and now - barb_t < 1.5:
		barb_by = -1; t.soc_t = 3.5; r.soc_t = 3.5; raise(r, 0.24); t.stats.barbs += 1; popup.emit(t.room, t.p, "Touché!", "", t.info.col, -1); t.st = "act"; t.st_t = 0.9; t.play("greeting", 1.5, 0.1, true); r.stun(0.9, "reject"); t.say(1, -2); sound("applause", t.room, -8); return
	if barb_by == r.pid and now - barb_t < 3.0: return
	barb_by = t.pid; barb_t = now; t.soc_t = 3.5; t.st = "act"; t.st_t = 1.0; t.play("greeting", 1.4, 0.1, true); r.dir = atan2(t.p.x - r.p.x, t.p.y - r.p.y)
	if r.st == "free": r.cancel(); r.vel = Vector2.ZERO; r.st = "act"; r.st_t = 0.25; r.play("greeting", 1.4, 0.1, true)
	r.soc_t = minf(r.soc_t, 0.15); raise(r, 0.10); t.say(2 + rng.randi() % 2, -2); popup.emit(t.room, t.p, "What a brave outfit", "", t.info.col, -1); popup.emit(r.room, r.p, "Answer back!", "", Color(1, 0.9, 0.5), r.pid)
func _slap(t: Thief, r: Thief) -> void:
	t.soc_t = 0.42; t.st = "act"; t.st_t = 0.30; t.play("punch_cross", 1.9, 0.05, true); t.stats.slaps += 1
	if r.shy > 0 or r.helpless(): return
	sound("slap", t.room, 2, rng.randf_range(0.9, 1.15)); r.cancel(); r.poise -= 1; r.poise_t = 6.0; var u := (r.p - t.p).normalized(); fx.pow_(r.room, r.p + Vector2(0, 0.1), 1.25)
	if r.poise <= 0: r.poise = 3; r.dir = atan2(-u.x, -u.y); r.hitter = t.pid; r.slide(u * 5.5, 1.5); drop_from(r); r.say(9); popup.emit(r.room, r.p, "Knocked down", "", t.info.col, -1); snap.emit(r, G.L("%s loses an argument") % r.info.name, 3); log.append(["ko", r.pid]); quake(t.room, 0.4)
	else: r.p = house.push(r.room, r.p + u * 0.35, r.rad); r.st = "act"; r.st_t = 0.34; r.play("hit_chest", 1.7, 0.05, true)

# ---------- sound; only what a listener can hear
var ears: Callable
func _vol(room: int) -> float: return ears.call(room) if ears.is_valid() else 0.0
func sound(n: String, room: int, vol := 0.0, pitch := 1.0) -> void:
	var v := _vol(room)
	if v > -40: G.sfx(n, vol + v, pitch)
func sound2(n: String, _who, vol := 0.0, pitch := 1.0) -> void:
	if _who is Thief and _who.brain: return
	G.sfx(n, vol, pitch)
func say_butler(n: int, wait := 0.35, room := -1) -> void:
	if room >= 0 and _vol(room) < -20: return
	G.speak("v_butler%d" % n, wait, 0.0)
func voice(t: Thief, n: int, vol := -3.0, wait := 0.0) -> void:
	if t.st != "out" and _vol(t.room) > -20:
		G.speak("v_%s%d" % [t.info.id, n], wait, vol)
func puff(room: int, p: Vector2, s: float, h := 0.3) -> void: fx.puff(room, p, s, h)
