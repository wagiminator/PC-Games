extends Node
# tests and pictures. --shot=OUT --page=…|--at=SEC --place=N --two   --test=eve|texts|pad|teach
var M: Node3D
func _ready() -> void: M = G.main; run()
func f(n := 1) -> void:
	for i in n:
		await get_tree().process_frame
func arg(k: String, d := "") -> String: return G.args.get(k, d)
func save(n: String) -> void: await f(3); await RenderingServer.frame_post_draw; get_viewport().get_texture().get_image().save_png(n)
func run() -> void:
	await f(2)
	if G.args.has("shot"): await shot()
	else: await call("t_" + arg("test"))
	get_tree().quit()
func setup_game() -> void:
	G.place = int(arg("place", "0")); G.level = int(arg("level", "1")); G.hero = int(arg("hero", "0")); G.players = 2 if G.args.has("two") else 1; G.minutes = int(arg("min", "1")); await M.begin(G.args.has("teach"))
	if not G.args.has("teach"):
		for t in M.party.thieves:
			if t.brain == null:
				t.brain = Brain.new(t, int(arg("me", "1")))
func shot() -> void:
	var o := arg("shot")
	if G.args.has("poses"): await poses(o); return
	if G.args.has("page"):
		M.start_demo(); await f(4)
		match arg("page"):
			"title": M.menu.title_page()
			"setup": G.players = 2 if G.args.has("two") else 1; M.menu.setup()
			"kit": M.menu.kit()
			"season": M.menu.season_page()
			"rules": M.menu.rules(int(arg("n", "0")))
			"settings": M.menu.settings(M.menu.title_page)
			"controls": M.menu.controls(M.menu.title_page)
			"pause": M.menu.pause_page()
		for i in 40: M._process(0.03)
		await save(o); return
	await setup_game(); var P: Party = M.party; var at := float(arg("at", "10"))
	if G.args.has("room"): await room_shot(o); return
	M.set_process(false); var tm := 0.0
	while tm < at:
		P.tick(0.0333); tm += 0.0333
		if tm > at - 4.0 and not G.args.has("paper"): M._frame(0.0333)
		for q in M._snap.duplicate():
			q[0] -= 0.0333
			if q[0] <= 0:
				M._snap.erase(q)
				if G.args.has("paper"):
					for k in 5: M._frame(0.12)
					await M._take(q)
	if G.args.has("paper"):
		if G.args.has("photos"):
			var W := Image.create_empty(1280, 900, false, M.shots[0][1].get_format())
			for i in M.shots.size(): W.blit_rect(M.shots[i][1], Rect2i(0, 0, 640, 450), Vector2i(i % 2 * 640, i / 2 * 450))
			W.save_png(o); return
		M.finish(); await save(o); return
	if G.args.has("wait"):       # until something funny happens in sight
		for i in 6000:
			P.tick(0.0333); M._frame(0.0333)
			if (P.thieves[G.hero].st == arg("wait") or P.thieves[G.hero].act == arg("wait")):
				break
		for i in int(arg("more", "6")): P.tick(0.0333); M._frame(0.0333)
	for i in 8: M._frame(0.05)
	await save(o)
func room_shot(o: String) -> void:
	M.set_process(false); var P: Party = M.party; var ims := []
	for r in P.house.rooms.size():
		var t: Thief = P.thieves[G.hero]; t.room = r; t.p = P.house.push(r, Vector2(0.3, 1.2), 0.4); t.st = "free"
		for i in 4:
			P.guests[i].room = r; P.guests[i].p = P.house.push(r, Vector2(-2.4 + i * 1.5, 0.4 + 0.5 * (i % 2)), 0.4); P.guests[i].mode = "idle"; P.guests[i].t = 9
		for i in 3: P.tick(0.03)
		for i in 10: M._frame(0.2)
		M.hud.visible = false; await f(2); await RenderingServer.frame_post_draw; var im := get_viewport().get_texture().get_image(); im.resize(960, 540); ims.append(im)
	var w := 2 if ims.size() < 7 else 3; var big := Image.create_empty(960 * w, 540 * ceili(ims.size() / float(w)), false, ims[0].get_format())
	for i in ims.size():
		big.blit_rect(ims[i], Rect2i(0, 0, 960, 540), Vector2i(i % w * 960, i / w * 540))
	big.save_jpg(o, 0.85)
func poses(o: String) -> void:
	M.start_demo(); M.set_process(false); await f(2); M.menu.close(); var P: Party = M.party; var L := arg("poses").split(","); var who := arg("who", "badger"); var x := 0
	for c in M.party.thieves + M.party.guests: c.visible = false
	var h: House = P.house
	for r in h.rooms:
		r.node.visible = false
	var li := DirectionalLight3D.new(); li.rotation_degrees = Vector3(-40, 30, 0); M.add_child(li); var cam := Camera3D.new(); M.add_child(cam); cam.current = true; cam.fov = 30; cam.position = Vector3((L.size() - 1) * 0.85, -48.6, 6.5 + L.size() * 0.9); cam.far = 60
	for k in L: var a := Actor.new(); M.add_child(a); a.setup(who, {"badger": 1.62, "stoat": 1.78, "butler": 1.74, "colonel": 1.62, "poet": 1.66, "dowager": 1.42}[who]); a.position = Vector3(x * 1.7, -50, 0); a.rotation_degrees.y = float(arg("yaw", "25")); a.play(k, 1.0, 0.0); a.adv(float(arg("frac", "0.45")) * a.length(k)); x += 1
	await save(o)
# ---------- whole evenings without a picture
func t_eve() -> void:
	seed(int(arg("seed", "1"))); await setup_game(); M.set_process(false); var P: Party = M.party
	if G.args.has("lv2"): P.thieves[1].brain.lv = int(arg("lv2"))
	var tm := 0.0; var slow := 0; var t0 := Time.get_ticks_usec(); var sts := {}; var still := [0.0, 0.0]; var lp := [Vector2.ZERO, Vector2.ZERO]
	while P.state == "play" and tm < 700:
		P.tick(1.0 / 30); tm += 1.0 / 30
		for i in 2:
			var t: Thief = P.thieves[i]; sts[t.st] = sts.get(t.st, 0) + 1
			if not is_finite(t.p.x) or not is_finite(t.p.y): print("BAD position"); return
			if t.p.distance_to(lp[i]) < 0.01 and t.st == "free" and t.act == "": still[i] += 1.0 / 30
			else: still[i] = 0
			if still[i] > 14: print("STILL ", t.who, " ", P.house.rooms[t.room].name, " ", t.p, " job ", t.brain.job, " goal ", t.brain.goal, " seen ", t.seen, " susp ", t.susp); still[i] = 0
			lp[i] = t.p
	var a: Thief = P.thieves[0]; var b: Thief = P.thieves[1]
	print("%s lv %d/%d  £%d : £%d  loot %d:%d hits %d:%d best %d:%d out %d:%d slaps %d:%d barbs %d:%d guests %d gem %s by %d traps %d  %.2f ms" % [P.house.place.id, a.brain.lv, b.brain.lv, a.score, b.score, a.stats.loot, b.stats.loot, a.stats.hits, b.stats.hits, a.stats.best, b.stats.best, a.stats.out, b.stats.out, a.stats.slaps, b.stats.slaps, a.stats.barbs, b.stats.barbs, P.guest_hits, P.gem_state, P.gem_by, P.traps.size(), (Time.get_ticks_usec() - t0) / 1000.0 / (tm * 30)])
func t_check() -> void:      # furniture against walls, doors and each other
	for pl in Data.PLACES:
		var h := House.new(); M.add_child(h); h.build(pl)
		for r in h.rooms:
			for s in r.spots:
				if h.solid(r, s.front, 0.25): print(pl.id, " ", r.name, " front blocked: ", s.type, " ", s.p)
				var sw: bool = absf(sin(s.turn)) > 0.7; var hx: float = s.half.y if sw else s.half.x; var hz: float = s.half.x if sw else s.half.y
				if absf(s.p.x) + hx > r.w / 2 + 0.03 or s.p.y - hz < -House.D / 2 - 0.03 or s.p.y + hz > House.D / 2: print(pl.id, " ", r.name, " outside: ", s.type)
				for q in r.spots:
					if q.id > s.id and absf(q.p.x - s.p.x) < hx + (q.half.y if absf(sin(q.turn)) > 0.7 else q.half.x) - 0.05 and absf(q.p.y - s.p.y) < hz + (q.half.x if absf(sin(q.turn)) > 0.7 else q.half.y) - 0.05:
						print(pl.id, " ", r.name, " overlap: ", s.type, " ", q.type)
				for d in r.doors:
					var v: Vector2 = (d.p - s.p).abs() - Vector2(hx, hz)
					if maxf(v.x, v.y) < 0.62 and Vector2(maxf(v.x, 0), maxf(v.y, 0)).length() < 0.62:
						print(pl.id, " ", r.name, " door ", d.side, " blocked by ", s.type, " ", s.p)
			for d in r.doors:
				for e in r.doors + r.spots:
					var g: Vector2 = e.p + e.inward() * 0.5 if e is House.Door else e.front; var pt := h.path(r.id, d.p + d.inward() * 0.5, g)
					if pt.is_empty() or pt[-1].distance_to(g) > 0.5:
						print(pl.id, " ", r.name, " no way ", d.side, " -> ", g)
		print(pl.id, " rooms ", h.rooms.size(), " spots ", h.spots.size(), " hampers ", h.spots.filter(func(s: House.Spot) -> bool: return s.bank).size(), " start ", h.rooms[h.start_room].name, " gala ", h.rooms[h.gala].name); h.queue_free()

# ---------- does every text fit into its box and the picture?
func t_texts() -> void:
	M.start_demo(); await f(3); var bad := 0; var n := 0; var pages := [["title", M.menu.title_page], ["season", M.menu.season_page], ["settings", func() -> void: M.menu.settings(M.menu.title_page)], ["controls", func() -> void: M.menu.controls(M.menu.title_page)], ["pause", M.menu.pause_page]]
	for i in 3: pages.append(["rules%d" % i, func() -> void: M.menu.rules(i)])
	for i in 16: pages.append(["setup%d" % i, func() -> void: G.players = 1 + i % 2; G.hero = i / 2 % 2; G.place = i % 4; G.level = i % 3; G.minutes = i % Data.MINUTES.size(); M.menu.setup()])
	for i in 11: pages.append(["kit%d" % i, func() -> void:
		for k in 4: G.kits[0][k] = Data.TRAP_ORDER[(i + k * 3) % 11]
		M.menu.kit()])
	for q in pages:
		q[1].call(); await f(3)
		for l in M.menu.root.find_children("*", "Label", true, false) + M.menu.root.find_children("*", "Button", true, false):
			n += 1; var r: Rect2 = l.get_global_rect(); var w: Vector2 = l.get_minimum_size() if not l is Label or l.autowrap_mode == TextServer.AUTOWRAP_OFF else Vector2(0, l.get_line_count() * l.get_line_height())
			if w.x > r.size.x + 1 or w.y > r.size.y + 1 or r.end.x > 1281 or r.end.y > 721 or r.position.x < -1 or r.position.y < -1: bad += 1; print("BAD ", q[0], " ", l.text.left(40), " ", w, " ", r)
		var ls: Array = M.menu.root.find_children("*", "Label", true, false).filter(func(l: Label) -> bool: return l.is_visible_in_tree() and l.text != "")
		for a in ls.size(): for b in range(a + 1, ls.size()):
			var ra: Rect2 = ls[a].get_global_rect().grow(-3); var rb: Rect2 = ls[b].get_global_rect().grow(-3); ra.size.x = minf(ra.size.x, _tw(ls[a])); rb.size.x = minf(rb.size.x, _tw(ls[b])) 
			if ls[a].horizontal_alignment == 0 and ls[b].horizontal_alignment == 0 and ra.intersects(rb): bad += 1; print("OVER ", q[0], " ", ls[a].text.left(30), " | ", ls[b].text.left(30))
	print("texts ", n, " problems ", bad, "  without translation: ", G.missed.keys())
func _tw(l: Label) -> float: return l.get_theme_font("font").get_multiline_string_size(l.text, HORIZONTAL_ALIGNMENT_LEFT, l.size.x if l.autowrap_mode != TextServer.AUTOWRAP_OFF else -1.0, l.get_theme_font_size("font_size")).x
# ---------- the rehearsal, played with buttons
func t_teach() -> void:
	G.players = 1; G.hero = int(arg("hero", "0")); G.fake = {0: {"a": {}, "b": []}}; await M.begin(true); M.set_process(false); var L: Lesson = M.lesson; var P: Party = M.party; var t := 0.0; var last := -1; var me: Thief = L.me
	while M.state == "play" and t < 400:
		var F: Dictionary = G.fake[0]; F.b = []; F.a = {}
		if L.i != last: print("step ", L.i, " at ", snappedf(t, 0.1), "  ", M.hud.task.left(70)); last = L.i
		if L.i in [0, 1, 2]:
			if me.brain == null: me.brain = Brain.new(me, 1); me.brain.trap_t = 99.0 if L.i < 2 else 0.0
			if L.i == 0 and me.brain.job != "search":
				for q in P.house.rooms[me.room].spots:
					if q.loot != "": me.brain._to("search", q); me.brain.job_t = 0; me.brain.path = PackedVector2Array(); break
			if L.i == 2: me.brain.trap_t = 0.0; me.brain.job = "" if me.brain.job in ["wait", "search", "bank"] else me.brain.job
		else:
			me.brain = null; var blink := int(t * 6) % 2 == 0
			match L.i:
				3:
					if me.st == "free": me.p = P.house.push(me.room, P.guests[0].p + Vector2(0.9, 0), 0.4)
					if blink: F.b = [JOY_BUTTON_B]
				4:
					var q: Array = P.traps.filter(func(x: Party.Trap) -> bool: return x.owner == L.r.pid)
					if q.size() > 0:
						if me.act == "" and me.st == "free" and me.p.distance_to(q[0].p) > 1.05: me.p = P.house.push(me.room, q[0].p + Vector2(0.95, 0), 0.4)
						F.a = {JOY_AXIS_TRIGGER_LEFT: 1.0}
						if me.known.has(q[0].id) and (blink or me.act != ""): F.b = [JOY_BUTTON_A]
				5:
					if P.drops.size() > 0: me.p = P.drops[0].p
					elif L.r.st == "free" and me.st == "free": me.p = P.house.push(me.room, L.r.p + Vector2(1.0, 0), 0.4)
					if blink: F.b = [JOY_BUTTON_B]
		M._step(1 / 30.0); t += 1 / 30.0
		if int(t * 30) % 60 == 0: await f(1)
	print("rehearsal over after %.0f s, state %s, page %s" % [t, M.state, M.menu.root != null])
# ---------- a gamepad through the menus into the party, pause, two players
func key(b: int, on: bool) -> void: var j := InputEventJoypadButton.new(); j.button_index = b; j.pressed = on; Input.parse_input_event(j)
func tap(b: int) -> void: key(b, true); await f(3); key(b, false); await f(3)
func foc() -> String: var o := get_viewport().gui_get_focus_owner(); return "-" if o == null else (o.text if o is Button and o.text != "" else str(o.get_children().filter(func(c: Node) -> bool: return c is Label).map(func(c: Label) -> String: return c.text)))
func t_pad() -> void:
	M.start_demo(); G.taught = true; M.menu.title_page(); await f(4); print("focus ", foc()); await tap(JOY_BUTTON_DPAD_DOWN); print("focus ", foc()); await tap(JOY_BUTTON_DPAD_UP); await tap(JOY_BUTTON_A); print("setup: ", foc()); var p0: int = G.players; await tap(JOY_BUTTON_DPAD_RIGHT); print("players ", p0, " -> ", G.players); await tap(JOY_BUTTON_DPAD_LEFT)
	for i in 6: await tap(JOY_BUTTON_DPAD_DOWN); print("  ", foc())
	await tap(JOY_BUTTON_A); await f(90); print("state ", M.state); G.fake = {0: {"a": {JOY_AXIS_LEFT_X: 1.0}, "b": []}}; var t: Thief = M.party.thieves[G.hero]; var x := t.p.x; var rm := t.room; await f(30); print("moved ", t.p.x - x > 0.4 or t.room != rm); G.fake[0].a = {}
	G.fake[0].b = [JOY_BUTTON_RIGHT_SHOULDER]; await f(3); G.fake[0].b = []; print("trap chosen ", t.sel); await f(3); await tap(JOY_BUTTON_START); print("state ", M.state, " focus ", foc()); await tap(JOY_BUTTON_A); print("state ", M.state); await tap(JOY_BUTTON_START); await tap(JOY_BUTTON_B); print("state ", M.state)
	M.party.time = M.party.length - 0.5; await f(420); print("state ", M.state, " focus ", foc()); await tap(JOY_BUTTON_A); await f(90); print("again: ", M.state)
	G.players = 2; G.fake = {0: {"a": {JOY_AXIS_LEFT_X: 1.0}, "b": []}, 1: {"a": {JOY_AXIS_LEFT_X: -1.0}, "b": []}}; await M.begin(); var a: Thief = M.party.thieves[0]; var b: Thief = M.party.thieves[1]; var pa_ := a.p; var pb_ := b.p; await f(20); print("two pads: ", a.p.x > pa_.x, " ", b.p.x < pb_.x or b.room != a.room, " split ", M.split)
func t_none() -> void: pass
func t_out() -> void:
	await setup_game(); M.set_process(false); var P: Party = M.party; var bad := 0
	for who in 2:
		var t: Thief = P.thieves[who]; t.loot = ["pearls"]; t.gem = false; P.raise(t, 1.0); var tm := 0.0
		print("thief %d: %s, loot %d" % [who, t.st, t.loot.size()])
		while t.st == "out" and tm < 40: P.tick(0.0333); tm += 0.0333
		print("  after %.1f s: %s, room %d, y %.1f, suspicion %.2f" % [tm, t.st, t.room, t.y, t.susp])
		if t.st == "out": bad += 1
		var q := t.p; var r := t.room; for i in 600: P.tick(0.0333)
		print("  20 s later moved: ", t.p.distance_to(q) > 0.3 or t.room != r, "  state ", t.st)
	print("RESULT ", "stuck" if bad else "ok")
func t_outpic() -> void:
	await setup_game(); M.set_process(false); var P: Party = M.party
	for i in 200: P.tick(0.0333); M._frame(0.0333)
	for q in [[G.hero, true, "a"], [G.hero, false, "b"], [1 - G.hero, true, "c"]]:
		var t: Thief = P.thieves[q[0]]; if arg("same") != "": P.thieves[1].room = P.thieves[0].room; P.thieves[1].p = P.thieves[0].p + Vector2(1.5, 0.3)
		t.st = "free"; t.loot.assign(["pearls", "watch"] if q[1] else []); P.raise(t, 1.0)
		for i in (6 if q[2] == "b" else 60): P.tick(0.0333); M._frame(0.0333)
		await save("%s_%s.png" % [arg("o"), q[2]])
		for i in 110: P.tick(0.0333); M._frame(0.0333)
		if q[2] == "a": await save("%s_back.png" % arg("o"))
		for i in 60: P.tick(0.0333); M._frame(0.0333)

# ---------- many evenings: how often does a player win?  --test=odds --n=20 --level=0 --me=1 --pause=1.5 --pace=0.85 --gemlag=6   --old: the rival of version 1.0.0
func t_odds() -> void:
	seed(int(arg("seed", "1"))); var won := 0; var tie := 0; var sc := [0, 0]; var gems := [0, 0]; var n := int(arg("n", "20")); var hits := [0, 0]; var out := [0, 0]; var lv := int(arg("level", "1"))
	for e in n:
		G.args.place = str(e % 4); await setup_game(); M.set_process(false); var P: Party = M.party; var T: Array = [P.thieves[G.hero], P.thieves[1 - G.hero]]; var a: Brain = T[0].brain; var b: Brain = T[1].brain; var tm := 0.0
		_was(a, a.lv); a.pause = float(arg("pause", "0")); a.pace = float(arg("pace", "1")); a.gem_lag = float(arg("gemlag", "0"))
		if G.args.has("old"): _was(b, lv)
		while P.state == "play" and tm < 700: P.tick(1.0 / 30); tm += 1.0 / 30
		won += 1 if T[0].score > T[1].score else 0; tie += 1 if T[0].score == T[1].score else 0
		for i in 2: sc[i] += T[i].score; hits[i] += T[i].stats.hits; out[i] += T[i].stats.out
		if P.gem_state == "safe": gems[0 if P.gem_by == T[0].pid else 1] += 1
	print("RESULT%s level %d, me %s pause %s: won %d of %d (tie %d)  £%d : £%d  treasure %d:%d  hits %.1f:%.1f  out %.1f:%.1f" % [" OLD" if G.args.has("old") else "", lv, arg("me", "1"), arg("pause", "0"), won, n, tie, sc[0] / n, sc[1] / n, gems[0], gems[1], hits[0] / float(n), hits[1] / float(n), out[0] / float(n), out[1] / float(n)])
func _was(b: Brain, lv: int) -> void: b.pause = 0; b.pace = 1; b.gem_lag = 0; b.gem_wish = [0.45, 0.8, 1.0][lv]; b.chase = [0.5, 0.85, 1.0][lv]; b.trap_gap = [22.0, 11.0, 7.0][lv]; b.trap_t = [12.0, 6.0, 4.0][lv]
