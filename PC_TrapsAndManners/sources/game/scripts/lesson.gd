class_name Lesson
# the rehearsal: one thing after the other, checked by doing it
var M: Node3D
var i := -1
var t := 0.0
var me: Thief
var r: Thief
var P: Party
var base := 0
func _init(m: Node3D) -> void:
	M = m; P = m.party; me = P.thieves[G.hero]; r = me.rival(); r.brain = null; r.room = 0; r.p = Vector2(-1.6, 1.2); P.plan.clear(); P.special_t = 1e9; next()
func k(a: String) -> String: return G.key(a, 0)
func room() -> House.Room: return P.house.rooms[me.room]
func next() -> void:
	i += 1; t = 0; var n := ""
	match i:
		0:
			n = G.L("Search furniture by holding %s in front of it. Take three things worth stealing.") % k("use")
			for s in P.house.rooms[me.room].spots:
				if s.search:
					s.loot = ["pearls", "watch", "teapot", "egg"][s.id % 4]; s.empty_for = [false, false]
		1:
			n = G.L("Pockets full! Loot only counts once it is hidden in a laundry hamper. There is one in this room.")
			for g in P.guests:
				if not g.butler:
					g.goto(5, P.house.free_point(5, P.rng))
		2: n = G.L("Pick a trap with %s and set it with %s. Some need furniture, some a door, some just the floor.") % [k("cycle"), k("trap")]; base = P._tid
		3:
			n = G.L("Guests watch. Whatever you do in a yellow cone raises suspicion. Bow to a guest with %s to calm things down.") % k("social"); me.susp = 0.6
			var g: Guest = P.guests[0]; g.room = me.room; g.p = P.house.push(me.room, Vector2(0.4, 1.2), 0.4); g.mode = "idle"; g.t = 60.0; g.st = "free"
		4:
			n = G.L("Your rival left something. Hold %s to sneak: traps nearby become visible. Then pocket the trap with %s.") % [k("sneak"), k("use")]
			for q in P.traps.duplicate():
				if q.room == me.room:
					P.remove(q)
			P.add_trap("marbles", r.pid, me.room, P.house.push(me.room, Vector2(-0.6, 0.6), 0.5)); me.known.clear()
		5:
			n = G.L("Alone with the rival? Three slaps with %s and the best loot falls out. With guests around you can only trade compliments.") % k("social"); r.room = me.room; r.p = P.house.push(me.room, me.p + Vector2(1.6, 0.1), 0.4); r.st = "free"; r.loot = ["tiara"]
			for g in P.guests:
				if g.room == me.room:
					g.goto(4, P.house.free_point(4, P.rng), "panic"); g.t = 8
		6: n = G.L("That is all. At eleven the treasure of the house is unveiled: £1000. At midnight everything counts that is in a hamper. Good luck."); G.taught = true; G.save_cfg()
		7: M.to_menu(""); return
	M.hud.task_n = G.L("Rehearsal  %d of 7") % (i + 1); M.hud.task = n
func tick(dt: float) -> void:
	t += dt; var ok := false; P.time = 20.0
	match i:
		0: ok = me.loot.size() >= 3
		1: ok = me.score > 0 and me.loot.is_empty()
		2: ok = P.traps.any(func(q: Party.Trap) -> bool: return q.owner == me.pid and q.id > base) or P._tid > base
		3: ok = me.susp < 0.45 and t > 1.0
		4: ok = not P.traps.any(func(q: Party.Trap) -> bool: return q.owner == r.pid) and t > 1.0
		5: ok = me.loot.has("tiara") or (r.loot.is_empty() and t > 3 and P.drops.is_empty())
		6: ok = t > 11.0
	if i == 5 and r.st == "free" and r.room != me.room: r.room = me.room; r.p = P.house.push(me.room, me.p + Vector2(1.2, 0), 0.4)
	if ok: G.sfx("good", -2); next()
