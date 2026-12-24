class_name Thief extends Body
# one of the two rivals; driven by Ctl, which comes from a person or from Brain
class Ctl:
	var mv := Vector2.ZERO; var sneak := false; var use := false; var use_p := false; var trap := false; var social := false; var item := false; var cyc := 0
	func clear() -> void: mv = Vector2.ZERO; sneak = false; use = false; use_p = false; trap = false; social = false; item = false; cyc = 0
var pid := 0
var info: Dictionary
var ctl := Ctl.new()
var brain: Brain
var loot: Array = []          # keys, at most 3
var item := ""
var gem := false
var score := 0
var susp := 0.0
var seen := 0                 # guests looking at me right now
var watched_act := 0.0
var disguise := 0.0
var glasses := 0.0
var kit: Array = []           # [{key, n, t}]
var sel := 0
var act := ""                 # search, set, disarm, bank, take
var act_t := 0.0
var act_len := 1.0
var act_ref = null
var poise := 3
var poise_t := 0.0
var soc_t := 0.0
var step_t := 0.0
var sneaking := false
var out_took := false         # thrown out with something in the pockets
var stats := {"hits": 0, "got": 0, "best": 0, "loot": 0, "out": 0, "barbs": 0, "style": 0, "framed": 0, "slaps": 0}
var tache: Sprite3D
var bucket: Node3D
var known := {}               # trap id -> true
var ring: MeshInstance3D
const RUN := 3.35
const SNEAK := 1.45

func start(i: int, pa: Party, r: int, traps: Array) -> void:
	party = pa; pid = i; info = Data.THIEVES[i]; who = info.short; var c: Color = info.col; setup(info.id, info.h, Color.WHITE, Color(c.r, c.g, c.b, 0.55)); add_stars(); room = r; p = Vector2(-0.9 + 1.8 * i, 1.0); p = pa.house.push(r, p, 0.4); dir = 0.0
	for k in traps: kit.append({"key": k, "n": Data.CHARGES, "t": 0.0})
	tache = Sprite3D.new(); tache.texture = load("res://assets/ui/t_moustache.png"); tache.pixel_size = 0.0016; tache.no_depth_test = false; tache.shaded = false; tache.alpha_cut = SpriteBase3D.ALPHA_CUT_DISCARD; add_child(tache); tache.top_level = true; tache.visible = false
	bucket = House.model("bucket"); add_child(bucket); bucket.top_level = true; bucket.visible = false
	ring = MeshInstance3D.new(); var t := TorusMesh.new(); t.inner_radius = 0.36; t.outer_radius = 0.41; t.rings = 28; t.ring_segments = 4; ring.mesh = t; var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.albedo_color = Color(c.r, c.g, c.b, 0.8); m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; ring.material_override = m; ring.scale.y = 0.15; ring.position.y = 0.03; ring.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; add_child(ring)
func is_thief() -> bool: return true
func rival() -> Thief: return party.thieves[1 - pid]
func has_room() -> bool: return loot.size() < 3
func step_anim(_v: float) -> void: move(info.run, 3.4)
func say(n: int, vol := -3.0) -> void: party.voice(self, n, vol)
func cancel() -> void: act = ""; act_t = 0; act_ref = null
func progress() -> float: return clampf(act_t / act_len, 0, 1) if act != "" else 0.0

func tick(dt: float) -> void:
	disguise = maxf(0, disguise - dt); glasses = maxf(0, glasses - dt); soc_t = maxf(0, soc_t - dt); poise_t = maxf(0, poise_t - dt); watched_act = maxf(0, watched_act - dt)
	if poise_t <= 0: poise = 3
	for k in kit:
		if k.n < Data.CHARGES:
			k.t += dt
			if k.t >= Data.REFILL:
				k.t = 0; k.n += 1
		else: k.t = 0
	if ctl.cyc != 0: sel = wrapi(sel + ctl.cyc, 0, kit.size()); party.sound2("tick", self, -8)
	bucket.visible = custard > 3.2; tache.visible = disguise > 0
	if tumble(dt):
		cancel(); _states(dt); show_at(dt); _bits(); return
	if sneeze > 0:
		_sneeze_n -= dt
		if _sneeze_n <= 0: _sneeze_n = 2.1; cancel(); st = "act"; st_t = 0.7; play("hit_head", 1.1, 0.06, true); say(11); party.puff(room, p + fwd() * 0.4, 0.4, 1.3); party.noise(self, 0.05)
	if st == "act":                                    # short gesture without control
		st_t -= dt
		if st_t <= 0:
			st = "free"
		show_at(dt); _bits(); return
	_free(dt); show_at(dt); _bits()
func _states(_dt: float) -> void:
	match st:
		"stun":
			if not lying and clip != st_clip:
				play(st_clip)
		"zap": play("shiver", 3.0, 0.05)
		"glue":
			play("confused" if clip != "idle_shakeoff" else "idle_shakeoff", 1.3)
			if ctl.use_p: st_t -= 0.28; play("idle_shakeoff", 2.2, 0.05, true); party.sound("glue", room, -10, 1.3)
func _bits() -> void:
	if tache.visible: tache.global_position = head.global_position + Vector3(sin(dir), 0, cos(dir)) * (0.30 if pid == 0 else 0.27) + Vector3(0, 0.075 if pid == 0 else 0.10, 0); tache.global_rotation = Vector3(0, dir, 0)
	if bucket.visible: bucket.global_position = head.global_position + Vector3(0, 0.50, 0); bucket.global_rotation = Vector3(PI, dir, 0)
	ring.visible = y < 0.3
func _free(dt: float) -> void:
	var h: House = party.house; var mv := ctl.mv.limit_length(1.0)
	if confuse > 0: mv = -mv
	sneaking = ctl.sneak and not gem; var top := (2.35 if gem else (SNEAK if sneaking else RUN)) * (0.72 if custard > 0 else 1.0)
	if act != "": _acting(dt, mv); return
	vel = vel.move_toward(mv * top, dt * 22.0)
	if mv.length() > 0.15: face(mv, dt, 14)
	var q := h.push(room, p + vel * dt, rad); p = q
	# through a door by walking into it
	if mv.length() > 0.3:
		for d in h.rooms[room].doors:
			if p.distance_to(d.p) < (0.62 if d.side in ["E", "W"] else 0.66) and mv.normalized().dot(-d.inward()) > 0.55: go_door(d); return
	var v := vel.length()
	if v > 0.25:
		if gem: move("walk_carry", v)
		elif sneaking: move("walk_stealth", v)
		else: move(info.run if v > 2.0 else info.walk, v)
		step_t -= dt * v
		if step_t < 0 and not sneaking: step_t = 1.15; party.sound("step%d" % (party.rng.randi() % 4), room, -14)
	else: play("crouch_idle" if sneaking else "idle_subtle", 1.0, 0.2)
	if sneaking: _peek()
	if ctl.social: party.social(self)
	elif ctl.item and item != "": party.use_item(self)
	elif ctl.trap: party.place(self)
	elif ctl.use_p or (ctl.use and v < 0.4 and brain == null): party.use(self)
func _peek() -> void:         # sneaking reveals traps nearby
	for t in party.traps:
		if t.room == room and not known.has(t.id) and t.owner != pid and t.p.distance_to(p) < 1.9: known[t.id] = true; party.found(self, t)
func begin(a: String, len_: float, ref, clip_: String) -> void: act = a; act_t = 0; act_len = len_; act_ref = ref; vel = Vector2.ZERO; play(clip_, 1.0, 0.15)
func _acting(dt: float, mv: Vector2) -> void:
	if mv.length() > 0.55 or (not ctl.use and act in ["search", "take", "bank", "disarm"]):
		cancel(); return
	act_t += dt
	match act:
		"search", "bank": face(act_ref.p - p, dt); act_ref.wob = maxf(act_ref.wob, 0.15)
		"take": face(Vector2(0, -0.9) - p, dt)
		_:
			if act_ref is Vector2:
				face(act_ref - p, dt)
	if act_t >= act_len: var a := act; var r = act_ref; cancel(); party.done(self, a, r)
func top_loot() -> int:
	var b := -1
	for i in loot.size():
		if b < 0 or Data.LOOT[loot[i]][1] > Data.LOOT[loot[b]][1]:
			b = i
	return b
func worth() -> int:
	var n := 0
	for k in loot: n += Data.LOOT[k][1]
	return n
