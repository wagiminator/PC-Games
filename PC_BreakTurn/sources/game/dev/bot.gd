extends Node
# test pilot and pictures. --shot=OUT --page=… / --at=…   --test=fight|texts|pad|all
var M: Node3D
func _ready() -> void: M = G.main; run()
func f(n := 1) -> void: for i in n: await get_tree().process_frame
func snap(o: String) -> void: await RenderingServer.frame_post_draw; get_viewport().get_texture().get_image().save_png(o)
func opt() -> void:
	for k in ["level", "enemies", "wings", "foe", "place", "hour", "view"]: if G.args.has(k): G.set(k, int(G.args[k]))
	if G.args.has("nation"): G.nation = G.args.nation
	if G.args.has("against"): G.against = G.args.against
	if G.against == G.nation: G.against = Data.nstep(G.nation, 1)
	if G.args.has("craft"): G.craft[G.nation] = int(G.args.craft)
func run() -> void:
	opt(); await f(3)
	if G.args.has("shot"): await shots(); get_tree().quit(); return
	await call(G.args.test); get_tree().quit()
func shots() -> void:
	var o: String = G.args.shot
	if G.args.has("page"):
		for p in String(G.args.page).split(","):
			if p in ["settings", "controls"]: M.menu.call(p, M.menu.title_page)
			else: M.menu.call(p)
			await f(4); await snap(o.replace(".png", "_%s.png" % p))
		return
	await M.start(); M.set_process(false); var B: Battle = M.battle; var pre := float(G.args.get("pre", "0.5")); M.cam.auto = true; var pi := Pilot.new(B.player, B, 0.9); var list := String(G.args.get("times", str(pre))).split(","); var t := 0.0; var i := 0
	for x in list:
		while t < float(x):
			pi.step(1 / 60.0); M.cam.aim = B.player.aim; M.cam.up = (M.cam.up - M.cam.aim * M.cam.up.dot(M.cam.aim)).normalized(); get_viewport().disable_3d = true; M.tick(1 / 60.0); t += 1 / 60.0
			if int(t * 60) % 20 == 0: await f(1)
		get_viewport().disable_3d = false; M.hud.fade = 0
		if G.args.has("cam"): var c := String(G.args.cam).split(","); M.cam.position = Vector3(float(c[0]), float(c[1]), float(c[2])); M.cam.look_at(Vector3(float(c[3]), float(c[4]), float(c[5]))); M.world.follow(M.cam.position, 0.1); get_viewport().disable_3d = true; for k in 60: M.world.follow(M.cam.position, 0.1); await f(1); OS.delay_msec(15); get_viewport().disable_3d = k < 59
		if G.args.has("side"): var p := B.player; var s := String(G.args.side).split(","); M.cam.position = p.position + p.q * Vector3(float(s[0]), float(s[1]), float(s[2])); M.cam.look_at(p.position)
		if G.args.has("nohud"): M.hud.visible = false
		await f(3); await snap(o.replace(".png", "%s.png" % ("" if list.size() == 1 else "_%d" % i))); i += 1
		print("draws ", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), " tris ", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME), " t ", snappedf(t, 0.1), " pos ", B.player.position.round(), " foes ", B.count(1), " own ", B.count(0), " hp ", roundi(B.player.hp))
# ---------- whole fights without a picture; --skill=0.5 is the test pilot
func fight() -> void:
	await M.start(); M.set_process(false); get_viewport().disable_3d = true; var B: Battle = M.battle; M.cam.auto = true; var pi := Pilot.new(B.player, B, float(G.args.get("skill", "0.5"))); var t := 0.0; var pl := B.player; var low := 0; var far := 0; var step := 1 / 60.0; var worst := 0
	while t < 420 and M.state == "fight":
		if B.player != pl: pl = B.player; pi = Pilot.new(pl, B, float(G.args.get("skill", "0.5"))); pi.pick()
		if pl.alive: pi.step(step); M.cam.aim = pl.aim; M.cam.up = (Vector3.UP - pl.aim * pl.aim.y).normalized()
		var a := Time.get_ticks_usec(); M.tick(step); worst = maxi(worst, Time.get_ticks_usec() - a); _us += Time.get_ticks_usec() - a; _n += 1; t += step
		for p in B.planes:
			if not p.position.is_finite(): print("NOT FINITE ", p.D.id); return
			if p.alive and p.pilot and p.trigger: _tr[p.team] += 1
			if p.alive and p.pilot: _watch(p)
			if p.alive and Vector2(p.position.x, p.position.z).length() > 9500: far += 1
		if int(t * 60) % 30 == 0: await f(1)
	if G.args.has("w"):
		var sum := 0
		for k in _w: sum += _w[k]
		for k in _w: print("   %5.1f%%  %s" % [100.0 * _w[k] / sum, k])
	var s := B.stats; print("RESULT level %d  %s %s vs %d, wings %d: %s after %.0f s, kills %d, wing kills %d, lost %d, crafts %d, hit %d%%, far %d, ms/step %.2f worst %.1f fire %.0f/%.0f s" % [G.level, G.nation, Data.P[G.nation][G.craft[G.nation]].id, G.enemies, G.wings, B.over, t, s.kills, G.enemies - B.count(1) - s.kills, s.lost, s.crafts, 100 * s.hits / maxi(1, s.shots), far, _us / 1000.0 / _n, worst / 1000.0, _tr[0] / 60.0, _tr[1] / 60.0])
var _us := 0
var _w := {}
func _watch(p: Plane3) -> void:
	var P2 := p.pilot; var k := P2.state
	if k == "attack" and P2.target and P2.target.alive:
		var l := p.position.distance_to(P2.target.position); var a := rad_to_deg(p.fwd().angle_to(P2.target.position - p.position)); k += " <300" if l < 300 else " <700" if l < 700 else " far"; k += " a<5" if a < 5 else " a<30" if a < 30 else " a<90" if a < 90 else " behind"
	_w[k] = _w.get(k, 0) + 1
var _tr := [0, 0]
var _n := 0
# turn times and top speeds: do the types really differ?
func perf() -> void:
	for n in ["de", "uk", "us", "jp", "ru"]: for i in 5:
		G.nation = n; G.against = Data.nstep(n, 1); G.craft[n] = i; G.enemies = 1; G.wings = 0; G.place = 0; await M.start(); M.set_process(false); var p: Plane3 = M.battle.player; p.pilot = null; p.position = Vector3(0, 2000, 3000); p.speed = p.vmax * 0.76; var t := 0.0; var a0 := atan2(p.fwd().x, -p.fwd().z); var tot := 0.0
		while tot < TAU and t < 60: var r := p.fwd().cross(Vector3.UP).normalized(); p.aim = (p.fwd() * 0.3 + r + Vector3.UP * -p.fwd().y).normalized(); p.thr = 0; p.step(1 / 60.0); var a1 := atan2(p.fwd().x, -p.fwd().z); tot += absf(angle_difference(a0, a1)); a0 = a1; t += 1 / 60.0
		var turn := t; var sp := p.speed; p.position = Vector3(0, 2000, 3000); p.speed = p.vmax * 0.6; p.boost = 1.0; t = 0; p.thr = 1.0
		while t < 8: p.aim = Vector3(p.fwd().x, 0, p.fwd().z).normalized(); p.step(1 / 60.0); t += 1 / 60.0
		var vm := p.speed / Data.KMH; p.position = Vector3(0, 1000, 3000); t = 0; var y := p.position.y; p.boost = 1.0
		while t < 8: p.aim = (Vector3(p.fwd().x, 0, p.fwd().z).normalized() + Vector3.UP).normalized(); p.step(1 / 60.0); t += 1 / 60.0
		print("%-10s full circle %.1f s at %d km/h, after 8 s boost %d km/h, climb in 8 s %d m" % [p.D.id, turn, sp / Data.KMH, vm, p.position.y - y])
func pits() -> void:
	for n in ["de", "uk", "us", "jp", "ru"]: for i in 5:
		G.nation = n; G.against = Data.nstep(n, 1); G.craft[n] = i; G.view = 1; G.place = [0, 2, 1][i % 3]; G.hour = 0; G.enemies = 3; G.wings = 2; await M.start(); M.set_process(false); M.cam.auto = true
		for k in 20: M.battle.player.aim = M.battle.player.fwd(); M.cam.aim = M.battle.player.aim; M.tick(1 / 60.0)
		M.hud.fade = 0; M.hud.hint_t = 0; await f(3); await snap("/tmp/a/P_%s%d.png" % [n, i])
func key(a: String, on: bool) -> void:
	for e in InputMap.action_get_events(a):
		if e is InputEventJoypadButton: var j := InputEventJoypadButton.new(); j.button_index = e.button_index; j.pressed = on; Input.parse_input_event(j); return
		if e is InputEventJoypadMotion: var j := InputEventJoypadMotion.new(); j.axis = e.axis; j.axis_value = e.axis_value if on else 0.0; Input.parse_input_event(j); return
func tap(a: String) -> void: key(a, true); await f(3); key(a, false); await f(3)
func pad() -> void:      # the whole way with a gamepad
	M.menu.title_page(); await f(5); await tap("ui_accept"); print("page ", M.menu.page); var c0: int = G.craft[G.nation]
	var d := InputEventJoypadButton.new(); d.button_index = JOY_BUTTON_DPAD_DOWN; d.pressed = true; Input.parse_input_event(d); await f(2); d = d.duplicate(); d.pressed = false; Input.parse_input_event(d); await f(2); print("focus ", get_viewport().gui_get_focus_owner().text)
	G.args.menustick = Vector2(1, 0); await f(20); G.args.erase("menustick"); await f(5); print("craft %d -> %d (one step)" % [c0, G.craft[G.nation]])
	for i in 8: d = InputEventJoypadButton.new(); d.button_index = JOY_BUTTON_DPAD_DOWN; d.pressed = true; Input.parse_input_event(d); await f(2); d = d.duplicate(); d.pressed = false; Input.parse_input_event(d); await f(2)
	print("focus ", get_viewport().gui_get_focus_owner().text); await tap("ui_accept"); await f(30); print("state ", M.state, " pad ", G.pad); var p: Plane3 = M.battle.player; await f(30)
	var f0 := p.fwd(); key("st_r", true); await f(60); key("st_r", false); print("stick right: turned %.0f deg, to the right %s" % [rad_to_deg(f0.angle_to(p.fwd())), f0.cross(p.fwd()).y < 0]); await f(60); f0 = p.fwd(); key("st_d", true); await f(40); key("st_d", false); print("stick back: climbs ", p.fwd().y - f0.y > 0.1); await f(50)
	key("fire", true); await f(40); print("fires ", p.trigger, " shots ", M.battle.stats.shots); key("fire", false); await f(3); await tap("roll_r"); print("roll ", p.dodge > 0); key("boost", true); await f(20); print("boost thr ", p.thr); key("boost", false); await f(3); key("brake", true); await f(10); print("brake thr ", p.thr); key("brake", false)
	await tap("view"); print("cockpit ", M.cam.cockpit); await tap("view"); print("cockpit ", M.cam.cockpit); await tap("cover"); print("order ", M.battle.order); await tap("attack"); print("order ", M.battle.order); var s0: Plane3 = M.battle.sel; await tap("target"); print("target changed ", s0 != M.battle.sel); key("track", true); await f(30); key("track", false); key("back", true); await f(20); key("back", false)
	await tap("pause"); print("state ", M.state, " page ", M.menu.page); await tap("pause"); print("state ", M.state); await f(5); await tap("pause"); await tap("ui_cancel"); print("state ", M.state)
	var pl: Plane3 = M.battle.player; pl.hit(9999, null, pl.position); await f(260); print("took over: ", M.battle.player != pl, " state ", M.state)
	for q in M.battle.planes: if q.team == 0 and q.alive: q.hit(9999, null, q.position)
	await f(300); print("state ", M.state, " page ", M.menu.page); await tap("ui_accept"); await f(20); print("again: ", M.state)
	for q in M.battle.planes: if q.team == 1 and q.alive: q.hit(9999, M.battle.player, q.position)
	await f(330); print("page ", M.menu.page, " over ", M.battle.over); await tap("ui_cancel"); await f(5); M.to_menu(true); await f(10); print("page ", M.menu.page); await tap("ui_cancel"); print("page ", M.menu.page)
func texts() -> void:      # does every text fit into its box and the picture?
	var bad := 0; var n := 0
	for pg in ["title", "setup", "settings", "controls", "pause", "end"]:
		for v in (range(25) if pg == "setup" else [0]):
			G.nation = Data.NATIONS[v % 5]; G.against = Data.NATIONS[(v + 1 + v / 5) % 5]; G.craft[G.nation] = v / 5; G.foe = v % 6 - 1; G.enemies = 12; G.wings = 11; G.place = v % 3; G.hour = v % 4
			match pg:
				"title": M.menu.title_page()
				"settings": M.menu.settings(M.menu.title_page)
				"controls": M.menu.controls(M.menu.title_page)
				"pause": M.menu.pause_page()
				"end": var b := Battle.new(); b.over = "lost"; b.stats.kills = 12; b.time = 1234; M.menu.end_page(b); b.free()
				_: M.menu.setup()
			await f(3); var R: Array = []
			for l in M.menu.root.find_children("*", "Label", true, false) + M.menu.root.find_children("*", "Button", true, false):
				n += 1; var r: Rect2 = l.get_global_rect(); var w: Vector2 = l.get_minimum_size() if not l is Label or l.autowrap_mode == TextServer.AUTOWRAP_OFF else Vector2(0, l.get_line_count() * l.get_line_height()); var big := w.x > r.size.x + 1 or w.y > r.size.y + 1; var out := r.end.x > 1281 or r.end.y > 721 or r.position.x < -1
				if big or out: bad += 1; print("BAD ", pg, " ", v, " ", l.text.left(40), " ", w, " ", r)
				if l is Button: for q in l.get_children(): if q is Label and l.get_theme_font("font").get_string_size(l.text, 0, -1, l.get_theme_font_size("font_size")).x + q.get_theme_font("font").get_string_size(q.text, 0, -1, q.get_theme_font_size("font_size")).x > r.size.x - 50: bad += 1; print("TIGHT ", pg, " ", l.text, " | ", q.text)
			var bt: Array = M.menu.root.find_children("*", "Button", true, false)
			for i in bt.size():
				for j in i:
					var x: Rect2 = (bt[i].get_global_rect() as Rect2).intersection(bt[j].get_global_rect())
					if x.size.x > 4 and x.size.y > 2: bad += 1; print("OVER ", pg, " ", bt[i].text, " | ", bt[j].text, " ", x)
	print("texts ", n, " problems ", bad)
# a simulated person: sees the picture 0.2 s late, steers by the distance between the marks on the screen.  --mode=stick|mouse --kp= --kd=
func human() -> void:
	var hid := 0.0; var wan := 0.0; var gsp := 0.0; var gn := 0; var pg := Vector2(); var tot := [0.0, 0.0, 0.0, 0, 0, 0.0]; var runs := int(G.args.get("runs", "4")); var kp := float(G.args.get("kp", "2.0")); var kd := float(G.args.get("kd", "0.35")); var mouse: bool = G.args.get("mode", "stick") == "mouse"; var h := 1 / 60.0; var LAG := 12; var swing := 0.0; var sn := 0
	for r in runs:
		seed(100 + r); await M.start(); M.set_process(false); get_viewport().disable_3d = true; var B: Battle = M.battle; var p := B.player; var c: Cam = M.cam; c.set_view(G.view == 1); var hist: Array = []; var t := 0.0; var pcf := c.basis; M.cam.auto = false
		while t < 90 and M.state == "fight" and B.count(1) > 0:
			p.hp = p.D.hp; var e := B.sel
			if e == null or not e.alive: B.next_target(); e = B.sel
			var s := Vector2.ZERO; var fire := false
			if e:
				var l := e.position.distance_to(p.position); var at := e.position + e.vel * (l / (Battle.BV + p.speed)); var dir := (at - p.position).normalized(); var gm := c.scr(p.position + p.fwd() * c._rch); var lm := c.scr(p.position + dir * (c._rch if l < 900 else l))
				if l < 900 and gm.length() < 3:
					var tm := c.scr(e.position); var own := c.scr(p.position); var sz := 1.0 / tan(deg_to_rad(c.fov) * 0.5) / maxf(c.position.distance_to(p.position), 1.0) * Data.SIZE
					if not c.cockpit and absf(tm.x - own.x) < p.M.span * 0.5 * sz and absf(tm.y - own.y) < 1.6 * sz: hid += 1
					wan += gm.length_squared(); gsp += (gm - pg).length() / h; gn += 1
				pg = gm
				if mouse: gm = c.scr(c.position + c.aim * 2000.0)
				hist.append([lm - gm, l]); if hist.size() > LAG + 6: hist.pop_front()
				if hist.size() > LAG + 5:
					var a: Vector2 = hist[5][0]; var d: Vector2 = (a - hist[0][0]) / (5 * h); s = a * kp + (d * kd if d.length() < 6 else Vector2.ZERO); l = hist[5][1]; fire = a.length() < 0.16 and l < 700
				var er := rad_to_deg(p.fwd().angle_to(dir)); tot[5] += h
				if l < 900: tot[0] += h
				if l < 900 and er < 3.0: tot[1] += h
				if l < 900 and er < 10.0: tot[2] += h
			if mouse: c.by_stick = false; c.md += s.limit_length(3.2) * h * tan(deg_to_rad(c.fov) * 0.5) / 0.00135
			else: G.args.stick = Vector2(s.x, -s.y).limit_length(1.0)
			G.args.fire = fire; M.tick(h); t += h; swing += rad_to_deg(Quaternion(pcf).angle_to(Quaternion(c.basis))) ; sn += 1; pcf = c.basis
			if int(t * 60) % 60 == 0: await f(1)
		tot[3] += B.stats.kills; tot[4] += B.stats.hits if B.stats.has("hits") else 0
	print("HUMAN %s %s kp %.1f kd %.2f: near %.0f%%  on target (3 deg) %.1f%%  within 10 deg %.1f%%  kills %.1f per minute  picture turns %.0f deg/s, target hidden %.0f%%, gun mark off centre %.2f, moves %.2f/s" % ["cockpit" if G.view == 1 else "chase", "mouse" if mouse else "stick", kp, kd, 100 * tot[0] / tot[5], 100 * tot[1] / tot[5], 100 * tot[2] / tot[5], tot[3] / tot[5] * 60, swing / sn * 60, 100 * hid / gn, sqrt(wan / gn), gsp / gn])
