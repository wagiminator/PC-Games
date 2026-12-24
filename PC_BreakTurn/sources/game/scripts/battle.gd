class_name Battle extends Node3D
# one fight: aircraft, bullets, rockets, result, radio
const BV := 780.0
const TOK := [1, 2, 3, 5]                 # so many may attack the player at the same time
static func mag() -> float: return MAG[G.level] * (1.0 if G.view == 1 else 1.35)      # a little wider in the chase view
const MAG := [3.4, 2.3, 1.2, 0.4]         # degrees: bullets of the player bend towards the target
const BOX := [2.1, 1.7, 1.35, 1.1]        # size of the target for the player's bullets
const TO_ME := [0.24, 0.34, 0.50, 0.66]
const FOE_AI := [0.11, 0.12, 0.19, 0.24]
const WING_AI := [0.40, 0.34, 0.36, 0.40]
const SKILL := [0.12, 0.40, 0.70, 0.95]
const AGILE := [0.62, 0.72, 0.86, 0.96]
var world: World
var fx: Fx
var planes: Array[Plane3] = []
var player: Plane3
var sel: Plane3
var tokens := 1
var attackers := 0
var bullets: Array = []                   # [pos, vel, life, owner, candidates, damage, box, colour, gun offsets]
var rks: Array = []
var time := 0.0
var over := ""                            # won, lost
var over_t := 0.0
var stats := {"shots": 0, "hits": 0, "kills": 0, "lost": 0, "crafts": 1}
var feed: Array = []                      # [text, colour, time]
var dead_t := 0.0                         # time since the player was shot down
var order := ""
var _say := {}
var _said := -9.0
var _who := 0
var _last := false
var started := false
signal subtitle(a: String, b: String)
signal swapped

func setup(w: World) -> void:
	world = w; fx = Fx.new(); fx.battle = self; add_child(fx); tokens = TOK[G.level]; var me: String = G.nation; var them: String = G.against; var r := RandomNumberGenerator.new(); r.randomize()
	if G.args.has("seed"): r.seed = int(G.args.seed); seed(int(G.args.seed))
	var d := Vector3(0, 0, -1).rotated(Vector3.UP, r.randf() * TAU); var c := -d * 1500.0; var alt := maxf(1050.0, world.ground(c.x, c.z) + 650.0)
	if world.id == "fjord": alt = maxf(alt, 1300.0)
	var side := d.cross(Vector3.UP)
	player = _add(Data.P[me][G.craft[me]], 0, c + Vector3(0, alt, 0), d, 0.6)
	player.human = true; player.pilot = null; player.agile = 1.0
	for i in G.wings:
		var s := 1.0 if i % 2 == 0 else -1.0; var k := i / 2 + 1; _add(Data.P[me][G.craft[me]] if i < 3 or r.randf() < 0.4 else Data.P[me][r.randi() % 5], 0, player.position + side * s * k * 46.0 - d * k * 38.0 + Vector3(0, r.randf_range(-8, 12), 0), d, 0.5)
	var ec := d * 1500.0; var ea := maxf(alt + r.randf_range(-150, 250), world.ground(ec.x, ec.z) + 500)
	for i in G.enemies:
		var s := 1.0 if i % 2 == 0 else -1.0; var k := (i + 1) / 2; var t: int = G.foe if G.foe >= 0 else [0, 1, 0, 1, 2, 0, 3, 1, 4][r.randi() % 9]
		_add(Data.P[them][t], 1, ec + Vector3(0, ea, 0) + side * s * k * 55.0 + d * k * 45.0 + Vector3(0, r.randf_range(-30, 40), 0), -d, SKILL[G.level] * r.randf_range(0.8, 1.15))
	for p in planes: if p.pilot: p.pilot.pick()
	next_target()
func _add(d: Dictionary, t: int, p: Vector3, dir: Vector3, sk: float) -> Plane3:
	var a := Plane3.new(); add_child(a); a.setup(self, d, t, p, dir); a.pilot = Pilot.new(a, self, sk); a.agile = AGILE[G.level] if t == 1 else 0.92; planes.append(a); return a
func count(t: int) -> int:
	var n := 0
	for p in planes: if p.team == t and p.alive: n += 1
	return n
func chasers(e: Plane3, me: Plane3) -> int:
	var n := 0
	for p in planes: if p != me and p.alive and p.pilot and p.pilot.target == e: n += 1
	return n
func may_fire(p: Plane3, e: Plane3) -> bool: return not e.human or p.pilot == null or time > 5.0 and _tok.has(p)
var _tok := {}
func _tokens() -> void:       # the closest ones behind the player get the right to shoot
	attackers = 0; var L: Array = []
	for p in planes:
		if p.team == 1 and p.alive and p.pilot.target == player: attackers += 1; L.append([p.position.distance_squared_to(player.position) * (0.6 if _tok.has(p) else 1.0), p])
	L.sort_custom(func(a: Array, b: Array) -> bool: return a[0] < b[0]); _tok.clear()
	for i in mini(L.size(), tokens): _tok[L[i][1]] = true

func step(h: float) -> void:
	time += h; _tokens()
	for p in planes: if p.alive and p.pilot: p.pilot.step(h)
	for p in planes: if not p.gone: p.step(h)
	_bullets(h); _rockets(h); _touch(); _radio(h)
	for f in feed: f[2] -= h
	while not feed.is_empty() and feed[0][2] <= 0: feed.pop_front()
	if sel == null or not sel.alive: next_target()
	if over == "":
		if count(1) == 0: over = "won"; say("won", 0.8)
		elif count(0) == 0: over = "lost"
	else: over_t += h
	if not player.alive:
		dead_t += h
		if dead_t > 3.6 and over == "": swap()
func swap() -> void:        # carry on in the nearest wingman's aircraft
	var best: Plane3 = null; var bs := 1e18
	for p in planes: if p.team == 0 and p.alive and p.position.distance_squared_to(player.position) < bs: bs = p.position.distance_squared_to(player.position); best = p
	if best == null: return
	player.human = false; player = best; best.human = true; best.pilot = null; best.agile = 1.0; best.stick_roll = 0; best.hp = maxf(best.hp, best.D.hp * 0.6); dead_t = 0; stats.crafts += 1; say("lead", 0.4); swapped.emit()

# ---------- shooting
func fire(p: Plane3) -> void:
	var f := p.fwd(); var o := p.position; var dir := f; var boxk := 1.12; var c: Array = []; var cosr := 0.94
	if p.human:
		stats.shots += 1; boxk = BOX[G.level]; var ba := deg_to_rad(mag())
		for e in planes:
			if e.team == p.team or not e.alive: continue
			var l := (e.position - o).length()
			if l > 1000: continue
			var tm := l / (BV + p.speed); var at := e.position + (e.vel) * tm; var to := (at - o).normalized(); var a := f.angle_to(to)
			if a < ba: ba = a; dir = to
	else:
		var e := p.pilot.target if p.pilot else null
		if e and e.alive:
			var to := (e.position + e.vel * ((e.position - o).length() / (BV + p.speed)) - o).normalized()
			if f.angle_to(to) < bend(p) * 1.1: dir = to
		dir = (dir + (p.q.x * randfn(0, 1) + p.q.y * randfn(0, 1)) * (0.017 - 0.008 * (p.pilot.skill if p.pilot else 0.5))).normalized()
	dir = (dir + (p.q.x * randfn(0, 1) + p.q.y * randfn(0, 1)) * 0.0022).normalized()
	for e in planes:
		if e.team == p.team or not e.alive: continue
		var d := e.position - o; var l := d.length()
		if l < 1100 and d.dot(f) / maxf(l, 1) > cosr: c.append(e)
	var col := tracer(p.team)
	bullets.append([o + f * 4.0, dir * BV + p.vel, 1.15, p, c, p.D.dmg, boxk, col, _off(p), 0.0])
const TRACER := {"de": Color(0.72, 1.0, 0.50), "uk": Color(1.0, 0.62, 0.26), "us": Color(1.0, 0.50, 0.24), "jp": Color(1.0, 0.92, 0.55), "ru": Color(0.55, 1.0, 0.72)}
func tracer(t: int) -> Color:      # one colour per nation; two shades of green or red never meet
	var n: String = G.nation if t == 0 else G.against; var o: String = G.against if t == 0 else G.nation
	if t == 1 and (n in ["de", "ru"] and o in ["de", "ru"] or n in ["uk", "us"] and o in ["uk", "us"]): return Color(1.0, 0.62, 0.26) if n in ["de", "ru"] else Color(0.72, 1.0, 0.50)
	return TRACER[n]
var _offs := {}
func _off(p: Plane3) -> Array:      # muzzles; the tracks meet 330 m ahead
	if not _offs.has(p.D.id):
		var L: Array = []
		for g in p.M.guns: L.append(Data.v3(g) * Data.SIZE)
		_offs[p.D.id] = L
	return _offs[p.D.id]
func rear_fire(p: Plane3, e: Plane3) -> void:
	var o := p.position + p.q * (Data.v3(p.M.rear) * Data.SIZE); var l := (e.position - o).length(); var at := e.position + (e.vel - p.vel) * (l / BV); var dir := ((at - o).normalized() + Vector3(randfn(0, 1), randfn(0, 1), randfn(0, 1)) * 0.016).normalized()
	bullets.append([o, dir * BV + p.vel, 0.8, p, [e], 4.5 if p.human else 3.5, 1.2, Color(0.75, 1.0, 0.55), [Vector3.ZERO], 0.0, true]); fx.sfx("tick2", o, -8.0)
# how far (radians) the bullets of a computer pilot bend towards the target
static func bend(p: Plane3) -> float: return deg_to_rad(8.0 if p.team == 0 else [4.5, 5.2, 6.6, 7.2][G.level])
func scale_dmg(by: Plane3, e: Plane3) -> float:
	if by.human: return 1.0
	if e.human: return TO_ME[G.level]
	return (WING_AI if by.team == 0 else FOE_AI)[G.level]
func _bullets(h: float) -> void:
	var i := 0
	while i < bullets.size():
		var b: Array = bullets[i]; var a: Vector3 = b[0]; var v: Vector3 = b[1]; var n := a + v * h; var end: bool = false; b[2] -= h; b[9] += h
		for e in b[4]:
			if not e.alive: continue
			if (e.position - a).length_squared() > 1600.0: continue
			var qt: Basis = e.q.transposed(); var pa: Vector3 = qt * (a - e.position); var pb: Vector3 = qt * (n - e.vel * h - e.position); var k: float = b[6]; var s: Vector3 = Vector3(e.M.span * 0.46, 1.15, e.M.length * 0.5) * Data.SIZE; s.x *= lerpf(1.0, k, 0.4); s.y *= k; s.z *= lerpf(1.0, k, 0.3)
			var x: Variant = AABB(-s, s * 2).intersects_segment(pa, pb)
			if x != null and e.dodge <= 0.0 or x != null and randf() < 0.3:
				var by: Plane3 = b[3]; var dm: float = b[5] * scale_dmg(by, e) * randf_range(0.8, 1.2); var at: Vector3 = e.position + e.q * (x as Vector3) * 0.6; fx.sparks(at, e.vel)
				if by == player and b.size() == 10: stats.hits += 1; hit_mark = 0.18      # not the gunner's hits
				if e == player: fx.sfx2("hit", -4); shake = minf(1.0, shake + 0.35)
				elif randf() < 0.4: fx.sfx("hit", at, -6)
				e.hit(dm, by, at); end = true; break
		if not end and (n.y < 1200) and n.y < world.ground(n.x, n.z): fx.dust(n, world.height(n.x, n.z) < 0); end = true
		if end or b[2] <= 0: bullets[i] = bullets[-1]; bullets.pop_back()
		else: b[0] = n; i += 1
var hit_mark := 0.0
var shake := 0.0
func rocket(p: Plane3, e: Plane3) -> void:
	if p.rockets <= 0 or p.rk_wait > 0 or not p.alive: return
	var n := 2 if p.D.rk > 1 else 1; p.rockets -= n; p.rk_wait = 0.42
	for i in n:
		var s := 1.0 if i == 0 else -1.0; var o := p.position + p.q * Vector3(s * p.M.span * 0.26 * Data.SIZE, -1.0, -1.0); var d := p.fwd()
		if e and e.alive:
			var to := (e.position + e.vel * ((e.position - o).length() / 430.0) - o).normalized()
			if d.angle_to(to) < 0.30: d = d.slerp(to, 0.75)
		rks.append([o, d * (p.speed + 120.0), 2.6, p, e, fx.rocket_node(), 0.0])
	fx.sfx("rocket", p.position, 0.0)
func _rockets(h: float) -> void:
	var i := 0
	while i < rks.size():
		var r: Array = rks[i]; var v: Vector3 = r[1]; var e: Plane3 = r[4]; r[2] -= h; r[6] += h; var sp := minf(v.length() + 700 * h, 470.0); var d := v.normalized()
		if e and e.alive and r[6] > 0.1:
			var to: Vector3 = (e.position + e.vel * ((e.position - r[0]).length() / 470.0) - r[0]).normalized()
			if d.angle_to(to) < 0.6: d = d.slerp(to, clampf(h * 1.5 / maxf(d.angle_to(to), 0.01), 0, 1)).normalized()
		r[1] = d * sp; r[0] += r[1] * h; var end: bool = r[2] <= 0
		if r[6] > 0.15:
			for t in planes: if t.team != r[3].team and t.alive and t.position.distance_squared_to(r[0]) < 260.0: end = true
		if r[0].y < world.ground(r[0].x, r[0].z): end = true
		(r[5] as Node3D).look_at_from_position(r[0], r[0] + d, Vector3.UP if absf(d.y) < 0.98 else Vector3.RIGHT)
		if end:
			fx.explode(r[0], 0.7); fx.release(r[5]); rks[i] = rks[-1]; rks.pop_back()
			for t in planes:
				if t.team == r[3].team or not t.alive: continue
				var l: float = t.position.distance_to(r[0])
				if l < 34.0:
					t.hit(78.0 * (1.0 - l / 46.0) * (1.0 if r[3].human or not t.human else TO_ME[G.level]), r[3], r[0])
					if r[3] == player: hit_mark = 0.25
		else: i += 1
func _touch() -> void:      # collisions in the air
	for i in planes.size():
		var a := planes[i]
		if not a.alive: continue
		for j in range(i + 1, planes.size()):
			var b := planes[j]
			if b.alive and a.position.distance_squared_to(b.position) < 64.0 and a.team != b.team: a.hit(a.D.hp * (0.7 if a.human else 1.2), b, a.position); b.hit(b.D.hp * (0.7 if b.human else 1.2), a, b.position); fx.explode((a.position + b.position) / 2, 0.6)

# ---------- losses
func down(p: Plane3, by: Plane3) -> void:
	var boom := randf() < (0.30 if not p.human else 0.0); p.die(boom); fx.explode(p.position, 1.25 if boom else 0.7)
	if boom: fx.debris(p)
	if by: by.kills += 1
	_note(p, by)
	if by == player: stats.kills += 1; hit_mark = 0.4; say("praise", 0.9)
	elif by and by.team == 0: say("kill", 0.6)
	if p == player: fx.sfx2("boom", 0); shake = 1.0
	elif p.team == 0:
		stats.lost += 1; say("bail", 0.2)
		if count(0) == 2 and count(1) > 2: say("few", 2.8)
	if p.team == 1 and count(1) == 1 and not _last and G.enemies > 2: _last = true; say("last", 2.2)
func crash(p: Plane3) -> void:
	if p.human and G.level == 0 and p.hp > 30: p.hit(28, null, p.position); p.position.y = world.ground(p.position.x, p.position.z) + 9.0; p.q = Basis.looking_at((Vector3(p.fwd().x, 0.35, p.fwd().z)).normalized(), Vector3.UP); p.speed *= 0.8; shake = 1.0; return
	var by := p.last_foe if p.hurt_t < 6.0 else null; p.die(true); impact(p); _note(p, by)
	if by: by.kills += 1
	if by and by == player: stats.kills += 1; say("praise", 0.9)
	if p.team == 0 and p != player: stats.lost += 1
func impact(p: Plane3) -> void:
	if world.height(p.position.x, p.position.z) < 0: fx.splash(p.position)
	else: fx.explode(p.position + Vector3(0, 4, 0), 1.6); fx.column(p.position)
func _note(p: Plane3, by: Plane3) -> void:
	var a: String = (G.T("Du", "You") if by == player else by.D.short) if by else G.T("Boden", "Ground"); feed.append([a, p.D.short + (G.T("  (du)", "  (you)") if p == player else ""), 6.0, by.team if by else 1 - p.team, p.team])
	if feed.size() > 5: feed.pop_front()

func next_target() -> void:      # the one closest to the middle of the view
	var best: Plane3 = null; var bs := 1e9; var f := player.aim
	for e in planes:
		if e.team == 0 or not e.alive or (e == sel and count(1) > 1): continue
		var d := e.position - player.position; var l := d.length(); var s := l * (1.9 - 1.3 * d.normalized().dot(f)) * (0.75 if e.pilot and e.pilot.target == player and l < 700 else 1.0)
		if s < bs: bs = s; best = e
	sel = best

# ---------- radio: the pilots speak their own language, the subtitle follows the language of the game
const R := {
	"go": [[1, "Feind voraus! Alle Mann ran!", "Bandits dead ahead! Tally-ho!"]], "take": [[2, "Ich häng mich an den Linken!", "I'm going for the one on the left!"]],
	"kill": [[3, "Abschuss! Der brennt wie 'ne Fackel!", "Got him! He's going down in flames!"], [4, "Hab ihn erwischt, der geht runter!", "That's one for the log book!"]],
	"praise": [[5, "Sauberer Abschuss, weiter so!", "Splendid shooting, leader, keep it up!"], [6, "Volltreffer! Donnerwetter!", "Good Lord, what a shot!"]],
	"six": [[7, "Achtung, hinter dir, auf sechs Uhr!", "Behind you, behind you, six o'clock!"], [8, "Kurv weg, kurv weg, der sitzt dir im Nacken!", "Break, break! He's right on your tail!"]],
	"hit": [[9, "Verdammt, mich hat's erwischt!", "Blast it, I've been hit!"]], "bail": [[10, "Motor brennt, ich steig aus!", "Engine's on fire, I'm bailing out!"]],
	"cover": [[11, "Verstanden, ich deck dich!", "Roger, I've got you covered!"]], "attack": [[12, "Verstanden, den nehm ich mir vor!", "Roger, I'll take him on!"]],
	"last": [[13, "Nur noch einer, den holen wir uns!", "Only one left, let's finish him off!"]], "won": [[14, "Himmel ist frei! Ab nach Hause, gute Arbeit!", "Sky's clear! Home for tea, chaps, well done!"]],
	"lead": [[15, "Du führst jetzt! Zeig's ihnen!", "You've got the lead now! Give them hell!"]], "few": [[16, "Wir werden weniger, haltet zusammen!", "We're getting thin up here, stick together!"]]}
const SUB := {      # what the others say, in English
	"us": ["Bogeys dead ahead! Let's get 'em, boys!", "The one on the left is mine!", "Yeehaw! Scratch one!", "Got him, he's smoking all the way down!", "Nice shooting, boss, keep it coming!", "Holy smokes, did you see that?!", "Check your six! He's right behind you!", "Break right, break right! He's on your tail!", "Damn it, I'm hit!", "She's burning up, I'm bailing out!", "Roger that, I got your back!", "Copy, I'm going in on him!", "One bandit left, let's finish this!", "Skies are clear! Drinks are on me, fellas!", "You're lead now! Go give 'em hell!", "We're running low up here, stay close!"],
	"jp": ["Enemy ahead! Let's go!", "The one on the left is mine!", "Yes! One shot down!", "Hit him, he's going down!", "Splendid, leader! Keep it up!", "Incredible, a single burst!", "Behind you! He's right behind you!", "Get out of there! He's sitting on your tail!", "Damn, I'm hit!", "My engine's on fire, I'm getting out!", "Understood, I'll cover you!", "Understood, I'll take care of that one!", "Only one left, finish him!", "The sky is clear! Let's go home, well done, everyone!", "From now on you are the leader! I'm counting on you!", "There are fewer of us now, stay together!"],
	"ru": ["Enemy dead ahead! Attack, lads!", "The left one's mine, I'm taking him!", "Yes! Got him! He's burning like a torch!", "A hit, down you go, my dear!", "Great shooting, commander, keep it up!", "Now that was a shot! You're something!", "Behind you! Behind you, six o'clock!", "Get away, get away! He's on your tail!", "Damn, they winged me!", "Engine's on fire, I'm jumping!", "Got it, covering you!", "Got it, this one's mine!", "Only one left, finish him off!", "The sky is clear! Home, brothers, fine work!", "You're the leader now! Show them!", "There are fewer and fewer of us, stick together!"]}
const GAP := {"kill": 9.0, "praise": 5.0, "six": 11.0, "hit": 20.0, "bail": 8.0, "take": 60.0}
func say(k: String, delay := 0.0) -> void:
	if G.wings == 0 and k != "won" or (count(0) - (1 if player.alive else 0)) <= 0 and not k in ["bail", "lead"]: return
	if _say.has(k) and time - _say[k] < GAP.get(k, 3.0): return
	_say[k] = time; _qs.append([time + delay, k])
var _qs: Array = []
func _radio(_h: float) -> void:
	if time > 1.2 and not started: started = true; say("go"); say("take", 3.4)
	if player.alive and G.wings > 0:
		for e in _tok: if e.alive and e.trigger and e.position.distance_to(player.position) < 480: say("six")
	if _qs.is_empty() or time < _said: return
	_qs.sort_custom(func(a: Array, b: Array) -> bool: return a[0] < b[0])
	if _qs[0][0] > time: return
	var q: Array = _qs.pop_front()
	if time - q[0] > 4.0 and not q[1] in ["won", "lead"]: return
	var L: Array = R[q[1]]; _who += 1; var l: Array = L[_who % L.size()]; var n := "v_%s%d" % [G.nation, l[0]]; var s := G.stream(n); _said = time + (s.get_length() if s else 2.0) + 0.35
	if G.voices: fx.radio(n)
	subtitle.emit(SUB[G.nation][l[0] - 1] if SUB.has(G.nation) else l[1] if G.de else l[2], G.nation)
func command(o: String) -> void:
	if G.wings == 0 or not player.alive: return
	order = o; _say.erase(o); say(o, 0.1)
	for p in planes: if p.team == 0 and p.pilot and p.alive: p.pilot.order = o; p.pilot.pick()
