class_name Actor extends Node3D
# the visible figure: skeleton, clips, what sticks to it
const LOOP := ["idle_a", "idle_subtle", "idle_foldarms", "idle_talking", "walk_formal", "walk_female", "walk_happy", "walk_relaxed", "walk_large", "jog", "run_female", "sprint", "walk_stealth", "crouch_idle", "crouch_walk", "fixing_kneeling", "dizzy", "shiver", "freefall", "tumbling", "tired_hunched", "sit_ground_crying", "dance_charleston", "dance_simple", "dance_body_roll", "dance_arm_pump", "clapping", "idle_hurt", "walk_carry", "confused", "angry", "slide", "cheer_two_arms", "walk_injured"]
# ground speed of the clips at normal size (m/s), measured
const PACE := {"walk_formal": 1.35, "walk_female": 1.45, "walk_happy": 1.35, "walk_relaxed": 1.3, "walk_large": 1.6, "jog": 3.4, "run_female": 4.0, "sprint": 5.6, "walk_stealth": 1.0, "crouch_walk": 1.3, "walk_carry": 1.3, "walk_injured": 0.9}
var id := ""
var tall := 1.7
var ap: AnimationPlayer
var sk: Skeleton3D
var mat: ShaderMaterial
var clip := ""
var head: BoneAttachment3D
var hand: BoneAttachment3D
static var _scn := {}
static var _ready_lib := {}

func setup(who: String, h: float, tint := Color.WHITE, rim := Color(0, 0, 0, 0)) -> void:
	id = who; tall = h
	if not _scn.has(who): _scn[who] = load("res://assets/char/%s.glb" % who)
	var m: Node3D = _scn[who].instantiate(); add_child(m); ap = m.find_children("*", "AnimationPlayer", true, false)[0]; sk = m.find_children("*", "Skeleton3D", true, false)[0]
	if not _ready_lib.has(who):
		_ready_lib[who] = 1
		for c in ap.get_animation_list(): ap.get_animation(c).loop_mode = Animation.LOOP_LINEAR if c in LOOP else Animation.LOOP_NONE
	mat = ShaderMaterial.new(); mat.shader = load("res://shaders/body.gdshader")
	for k in ["a", "n", "orm"]: mat.set_shader_parameter(k, load("res://assets/char/%s_%s.jpg" % [who, k]))
	mat.set_shader_parameter("tint", tint); mat.set_shader_parameter("rim", rim); mat.set_shader_parameter("head", tall)
	for q in m.find_children("*", "MeshInstance3D", true, false): q.material_override = mat; q.extra_cull_margin = 1.0
	head = BoneAttachment3D.new(); head.bone_name = "head"; sk.add_child(head); hand = BoneAttachment3D.new(); hand.bone_name = "hand_r"; sk.add_child(hand)
	ap.playback_default_blend_time = 0.18; ap.callback_mode_process = AnimationMixer.ANIMATION_CALLBACK_MODE_PROCESS_MANUAL; play("idle_subtle"); ap.advance(randf() * 2.0)
func has(c: String) -> bool: return ap.has_animation(c)
func play(c: String, spd := 1.0, blend := 0.18, again := false) -> void:
	if not ap.has_animation(c): c = "idle_a"
	if c != clip or again:
		clip = c
		if again: ap.stop()
		ap.play(c, blend, spd)
	else:
		ap.speed_scale = 1.0
		if ap.is_playing():
			ap.play(c, blend, spd)
func length(c: String) -> float: return ap.get_animation(c).length if ap.has_animation(c) else 1.0
func move(c: String, v: float) -> void: play(c, clampf(v / (float(PACE.get(c, 1.4)) * tall / 1.75), 0.5, 2.6))
func adv(dt: float) -> void: ap.advance(dt)
func fx(k: String, v: float) -> void: mat.set_shader_parameter(k, v)
