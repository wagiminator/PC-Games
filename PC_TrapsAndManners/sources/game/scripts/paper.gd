class_name Paper extends Control
# the morning after: a front page made of what really happened
const N1 := preload("res://assets/ui/old-standard-tt-latin-700-normal.woff2")
const N2 := preload("res://assets/ui/old-standard-tt-latin-400-normal.woff2")
const N3 := preload("res://assets/ui/unifrakturcook-latin-700-normal.woff2")
const INK := Color(0.12, 0.10, 0.09)
var party: Party
var shots: Array
var head := ""
var deck := ""
var body := []
var photos: Array = []
var small := []
var stats := []
var ads := [["LOST", "One set of teeth, slightly used. Reward."], ["WANTED", "Butler. Must be fast. Tortoises welcome again."], ["LESSONS", "Learn to bow in ten easy evenings."], ["FOR SALE", "Large quantity of custard. Buyer collects."], ["FOUND", "Moustache. Owner may describe it."]]
var over: Array = []
func compose() -> void:
	mouse_filter = MOUSE_FILTER_IGNORE; var a: Thief = party.thieves[0]; var b: Thief = party.thieves[1]; var w: Thief = a if a.score >= b.score else b; var l := w.rival(); var P = party.house.place; var gap := w.score - l.score; var g = party.gem_state == "safe"; var gt: Thief = party.thieves[party.gem_by] if g else null
	if a.score == b.score: head = (G.L("Dead Heat at %s") % (G.at_place(P.name) if G.lang == "de" else P.name))
	elif g and gt == w: head = G.L("%s Vanishes!") % G.L(P.treasure[1])
	elif g: head = G.L("%s Gone, Thief Outdone!") % G.L(P.treasure[1]).trim_prefix("The ")
	elif party.guest_hits >= 5: head = G.L("Guests Flattened at Gala")
	elif w.stats.best >= 3: head = G.L("Triple Tumble Stuns Society")
	elif gap > 700: head = G.L("%s Cleans Up") % w.info.name
	elif w.stats.got > 5: head = G.L("Bruised but Rich")
	else: head = G.L("%s Robbed Politely") % G.L(P.name)
	deck = G.L("%s leaves with %s. %s manages %s.") % [w.info.name, Data.money(w.score), l.info.short, Data.money(l.score)]
	var T := []
	T.append(G.L("What was meant to be a dignified evening %s ended with %s missing and %s.") % [G.at_place(P.name), G.low(G.L(P.treasure[1])).replace("The ", "the ") if g else G.L("most of the silver"), G.L("custard on the ceiling") if party.log.any(func(q: Array) -> bool: return q[0] in ["trap", "guest"] and "pudding" in q) else G.L("a strong smell of trouble")])
	var hits: int = a.stats.hits + b.stats.hits
	if hits > 0:
		T.append(G.L("Our reporter counted %s mishaps between two guests nobody remembers inviting.") % _num(hits) if hits > 1 else G.L("Our reporter counted one mishap between two guests nobody remembers inviting."))
	if party.guest_hits > 0: var v: Array = party.log.filter(func(q: Array) -> bool: return q[0] == "guest"); T.append(G.L("%s, who met %s, wishes to state that dancing had not been intended.") % [G.L(v[0][1]), G.L(_thing(v[0][2]))])
	if a.stats.out + b.stats.out > 0: var o: Thief = a if a.stats.out >= b.stats.out else b; T.append(G.L("%s was shown the door %s and came back through it each time.") % [o.info.name, G.L(["", "once", "twice", "three times"][mini(3, o.stats.out)] if o.stats.out < 4 else "repeatedly")])
	if a.stats.framed + b.stats.framed > 0: T.append(G.L("At least one person was blamed for something somebody else did. Both deny being that person."))
	T.append(G.L("The butler, Mr Slowcombe, had no comment. It took him eleven minutes to say so.")); body = T
	for r in [["Hidden loot", "loot"], ["Traps that worked", "hits"], ["Traps walked into", "got"], ["Longest chain", "best"], ["Compliments won", "barbs"], ["Shown the door", "out"]]: stats.append([G.L(r[0]), str(a.stats[r[1]]), str(b.stats[r[1]])])
	stats.append([G.L("Total"), Data.money(a.score), Data.money(b.score)]); ads.shuffle()
	for s in shots.slice(0, 2):
		var t := TextureRect.new(); t.texture = ImageTexture.create_from_image(s[1]); t.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; t.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED; t.mouse_filter = MOUSE_FILTER_IGNORE; var m := ShaderMaterial.new(); m.shader = load("res://shaders/print.gdshader"); t.material = m; add_child(t); photos.append([t, s[2]])
	resized.connect(_place); _place()
func _num(n: int) -> String: return G.L(["no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"][n]) if n < 13 else str(n)
func _thing(k: String) -> String: return {"glove": "a boxing glove", "soot": "a soot bomb", "pepper": "some powder", "whoopee": "a loud cushion", "pudding": "a bucket of pudding", "zap": "an electric doorknob", "marbles": "forty marbles", "glue": "a sheet of flypaper", "spring": "a spring board", "perfume": "a bold perfume", "mallet": "a croquet mallet"}[k]
func sheet() -> Rect2: return Rect2(24, 14, minf(size.x - 340, 960), size.y - 28)
func _place() -> void:
	var r := sheet(); var x := r.position.x + 30; var w := r.size.x - 60; var pw := w * 0.47
	if photos.size() > 0: photos[0][0].position = Vector2(x, r.position.y + 212); photos[0][0].size = Vector2(pw, pw * 0.66)
	if photos.size() > 1: var sw := w * 0.225; photos[1][0].position = Vector2(x + w * 0.755 + (w * 0.245 - sw), r.position.y + 212); photos[1][0].size = Vector2(sw, sw * 0.80)
	queue_redraw()
func t(p: Vector2, s: String, f: Font, sz: int, al := 0, col := INK, room := 0.0) -> void:
	var w := f.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x
	while room > 0 and w > room and sz > 8: sz -= 1; w = f.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x
	draw_string(f, p - Vector2(w * al / 2.0, 0), s, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, col)
func flow(p: Vector2, s: String, f: Font, sz: int, w: float, lh: float, maxy: float) -> float:
	var y := p.y; var ln := ""
	for q in s.split(" ") + PackedStringArray(["\n"]):
		var n := (ln + " " + q).strip_edges() if q != "\n" else ln
		if q == "\n" or f.get_string_size(n, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x > w:
			if y > maxy: over.append(s); return y
			var ws := ln.split(" "); var tw := 0.0
			for k in ws:
				tw += f.get_string_size(k, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x
			var gp := (w - tw) / maxf(1, ws.size() - 1) if q != "\n" and ws.size() > 2 else f.get_string_size(" ", HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x; var x := p.x
			for k in ws: draw_string(f, Vector2(x, y), k, HORIZONTAL_ALIGNMENT_LEFT, -1, sz, INK); x += f.get_string_size(k, HORIZONTAL_ALIGNMENT_LEFT, -1, sz).x + gp
			y += lh; ln = q
		else: ln = n
	return y
func _draw() -> void:
	if party == null or not is_instance_valid(party): return
	over.clear(); var r := sheet(); draw_rect(Rect2(r.position + Vector2(7, 8), r.size), Color(0, 0, 0, 0.5)); draw_rect(r, Color(0.93, 0.89, 0.79)); var g := RandomNumberGenerator.new(); g.seed = 2
	for i in 260: draw_circle(r.position + Vector2(g.randf() * r.size.x, g.randf() * r.size.y), g.randf_range(0.5, 1.6), Color(0.55, 0.45, 0.3, 0.16))
	var x := r.position.x + 30; var w := r.size.x - 60; var y := r.position.y; var cx := x + w / 2
	t(Vector2(cx, y + 56), G.L("The Evening Trifle"), N3, 56, 1); draw_line(Vector2(x, y + 72), Vector2(x + w, y + 72), INK, 2.5); draw_line(Vector2(x, y + 92), Vector2(x + w, y + 92), INK, 1)
	t(Vector2(x, y + 87), G.L("No. 1927"), N2, 13); t(Vector2(cx, y + 87), G.L("Morning edition, with yesterday's gossip"), N2, 13, 1); t(Vector2(x + w, y + 87), G.L("Price: twopence"), N2, 13, 2); t(Vector2(cx, y + 146), head, N1, 50, 1, INK, w); t(Vector2(cx, y + 178), deck, N2, 21, 1, INK, w); draw_line(Vector2(x, y + 194), Vector2(x + w, y + 194), INK, 1)
	var pw := w * 0.47; var top := y + 212; var yb := top
	if photos.size() > 0: var R: Rect2 = Rect2(photos[0][0].position, photos[0][0].size); draw_rect(R.grow(3), INK, false, 1.5); t(Vector2(R.get_center().x, R.end.y + 20), photos[0][1] + ".", N2, 15, 1, INK, pw); yb = R.end.y + 34
	# table below the photo
	var a: Dictionary = party.thieves[0].info; var b: Dictionary = party.thieves[1].info; draw_line(Vector2(x, yb), Vector2(x + pw, yb), INK, 1); yb += 21; t(Vector2(x, yb), G.L("The final account"), N1, 17); t(Vector2(x + pw * 0.74, yb), a.short, N1, 17, 2); t(Vector2(x + pw, yb), b.short, N1, 17, 2); var lh := minf(20.0, (r.end.y - 16 - yb) / 7.4)
	for q in stats: yb += lh; var f: Font = N1 if q == stats[-1] else N2; t(Vector2(x, yb), q[0], f, 16); t(Vector2(x + pw * 0.74, yb), q[1], f, 16, 2); t(Vector2(x + pw, yb), q[2], f, 16, 2)
	# text column
	var x2 := x + w * 0.495; var w2 := w * 0.245; draw_line(Vector2(x2 - 8, top), Vector2(x2 - 8, r.end.y - 20), INK, 1); var yy := top + 12
	for s in body: yy = flow(Vector2(x2, yy), s, N2, 16, w2, 18.5, r.end.y - 22) + 5
	var x3 := x + w * 0.755; var w3 := w * 0.245; draw_line(Vector2(x3 - 6, top), Vector2(x3 - 6, r.end.y - 20), INK, 1); yy = top + 12; x3 += w * 0.02; w3 -= w * 0.02
	if photos.size() > 1: var R: Rect2 = Rect2(photos[1][0].position, photos[1][0].size); draw_rect(R.grow(3), INK, false, 1.2); yy = flow(Vector2(x3, R.end.y + 19), photos[1][1] + ".", N2, 14, w3, 16, r.end.y - 20) + 8
	for q in ads:
		if yy > r.end.y - 76: break
		draw_line(Vector2(x3, yy - 8), Vector2(x3 + w3, yy - 8), INK, 1); t(Vector2(x3 + w3 / 2, yy + 9), G.L(q[0]), N1, 15, 1); yy = flow(Vector2(x3, yy + 27), G.L(q[1]), N2, 14, w3, 16, r.end.y - 16) + 10
