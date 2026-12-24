class_name Eye extends Camera3D
# looks into one doll's house room and follows somebody a little
var party: Party
var who: Body
var room := -1
var fade := 0.0
var pos := Vector2.ZERO
var snap_t := 0.0
var lift := 0.0               # room higher in the picture, above the panels
func _init() -> void: fov = 30.0; far = 34.0; near = 0.5
func follow(dt: float, aspect: float, zoom := 1.0) -> void:
	if who == null or not is_instance_valid(who): return
	fade = maxf(0, fade - dt * 4.5)
	if who.room != room: room = who.room; fade = 1.0; pos = who.p
	pos = pos.lerp(who.p, 1 - exp(-dt * 4.0)); var r: House.Room = party.house.rooms[room]
	var tv := tan(deg_to_rad(fov) / 2); var need_h := 4.75 / zoom; var need_w := (r.w + 0.9) / zoom; var dist := maxf(need_h / 2 / tv, need_w / 2 / (tv * aspect)); var wide := tv * dist * aspect * 2.0; var play := maxf(0.0, (r.w + 1.2 - wide) / 2); var x := clampf(pos.x * 0.55, -play, play) if play > 0 else pos.x * 0.06
	var z := House.D / 2 + dist * 0.955; var at := Vector3(room * House.GAP + x, 1.32 + 0.06 * -pos.y, 0.0); var from := Vector3(room * House.GAP + x + pos.x * 0.05, 1.32 + dist * 0.30, z)
	if party.cam_shake > 0 and party.shake_room == room: var k = party.cam_shake * party.cam_shake * 0.16; from += Vector3(randf_range(-k, k), randf_range(-k, k), 0); at += Vector3(randf_range(-k, k), randf_range(-k, k), 0)
	position = from; look_at_from_position(from, at); v_offset = -need_h * lift; rotate_object_local(Vector3.FORWARD, party.house.sway * 0.55)
	far = dist + 12.0
