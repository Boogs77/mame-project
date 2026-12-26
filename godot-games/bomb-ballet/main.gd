extends Node2D
## Movement test room: run, three jump heights, air brake and glide.
## Option after "--": --demo=<dir> plays a scripted input and saves frames there.

const W := 240.0
const H := 320.0
const TOP := 16.0
const FLOOR := 312.0
const RUN := 92.0            # px/s
const GRAVITY := 520.0       # px/s^2
const JUMP := 335.0          # about 108 px high
const SUPER_JUMP := 505.0    # up held: about 245 px, nearly the whole screen
const HOP := 220.0           # down held: about 46 px
const MAX_FALL := 190.0
const GLIDE_FALL := 34.0     # button held while falling
const FLAP := -28.0          # every new press in the air
const HALF := 5.0            # half body width
const TALL := 20.0

const PLATFORMS: Array[Rect2] = [
	Rect2(24, 250, 64, 6), Rect2(152, 214, 64, 6), Rect2(48, 158, 56, 6),
	Rect2(136, 104, 64, 6), Rect2(20, 62, 48, 6),
]

var pos := Vector2(120, FLOOR)   # feet
var vel := Vector2.ZERO
var facing := 1
var on_floor := true
var gliding := false
var time := 0.0
var sheet: Texture2D

var _demo := ""
var _tick := 0
var _was_jump := false


func _ready() -> void:
	sheet = load("res://art/hero.png")
	for a in OS.get_cmdline_user_args():
		if a.begins_with("--demo="):
			_demo = a.trim_prefix("--demo=")


func _held(keys: Array, pad: int) -> bool:
	for k in keys:
		if Input.is_physical_key_pressed(k):
			return true
	return pad >= 0 and Input.is_joy_button_pressed(0, pad)


func _read_input() -> Dictionary:
	if _demo != "":
		return _demo_input()
	var x := 0.0
	if _held([KEY_LEFT], JOY_BUTTON_DPAD_LEFT) or Input.get_joy_axis(0, JOY_AXIS_LEFT_X) < -0.5:
		x -= 1.0
	if _held([KEY_RIGHT], JOY_BUTTON_DPAD_RIGHT) or Input.get_joy_axis(0, JOY_AXIS_LEFT_X) > 0.5:
		x += 1.0
	return {
		"x": x,
		"up": _held([KEY_UP], JOY_BUTTON_DPAD_UP) or Input.get_joy_axis(0, JOY_AXIS_LEFT_Y) < -0.5,
		"down": _held([KEY_DOWN], JOY_BUTTON_DPAD_DOWN) or Input.get_joy_axis(0, JOY_AXIS_LEFT_Y) > 0.5,
		"jump": _held([KEY_CTRL, KEY_SPACE, KEY_Z], JOY_BUTTON_A),
	}


## Scripted tour: [until tick, x, up, down, jump].
func _demo_input() -> Dictionary:
	var script := [
		[20, 0, false, false, false], [55, -1, false, false, false],
		[57, 0, false, false, true], [100, 1, false, false, false],
		[140, 0, false, false, false], [142, 0, true, false, true],
		[185, 1, false, false, false], [330, -1, false, false, true],
		[360, 1, false, false, false], [362, 0, false, true, true],
		[420, 0, false, false, false],
	]
	for s in script:
		if _tick < s[0]:
			return {"x": float(s[1]), "up": s[2], "down": s[3], "jump": s[4]}
	return {"x": 0.0, "up": false, "down": false, "jump": false}


func _physics_process(delta: float) -> void:
	_tick += 1
	time += delta
	var inp := _read_input()
	var jump: bool = inp.jump
	var pressed := jump and not _was_jump
	_was_jump = jump

	vel.x = inp.x * RUN
	if inp.x != 0.0:
		facing = int(inp.x)

	if on_floor and pressed:
		vel.y = -(SUPER_JUMP if inp.up else HOP if inp.down else JUMP)
		on_floor = false
	elif not on_floor and pressed:
		vel.y = FLAP   # stops the rise, or slows the fall for a moment
	gliding = not on_floor and jump and vel.y > 0.0
	vel.y = minf(vel.y + GRAVITY * delta, GLIDE_FALL if gliding else MAX_FALL)

	_move(delta)
	queue_redraw()
	if _demo != "":
		_capture()


func _move(delta: float) -> void:
	var old := pos
	pos.x = clampf(pos.x + vel.x * delta, HALF, W - HALF)
	for p in PLATFORMS:
		if _body().intersects(p):
			pos.x = p.position.x - HALF if old.x < p.position.x else p.end.x + HALF
	pos.y += vel.y * delta
	on_floor = false
	for p in PLATFORMS:
		if _body().intersects(p):
			if vel.y > 0.0:
				pos.y = p.position.y
				on_floor = true
			else:
				pos.y = p.end.y + TALL
			vel.y = 0.0
	if pos.y >= FLOOR:
		pos.y = FLOOR
		vel.y = 0.0
		on_floor = true
	if pos.y - TALL < TOP:
		pos.y = TOP + TALL
		vel.y = 0.0


func _body() -> Rect2:
	return Rect2(pos.x - HALF, pos.y - TALL, HALF * 2.0, TALL)


func _frame_index() -> int:
	if not on_floor:
		if gliding:
			return 8 + int(time * 8.0) % 2
		return 6 if vel.y < 0.0 else 7
	if vel.x != 0.0:
		return 2 + int(time * 12.0) % 4
	return int(time * 2.0) % 2


func _draw() -> void:
	# placeholder night sky and skyline; final backgrounds come with the levels
	for i in 16:
		draw_rect(Rect2(0, i * 20, W, 20), Color(0.04, 0.03, 0.12).lerp(Color(0.22, 0.10, 0.30), i / 15.0))
	for i in 34:
		draw_rect(Rect2((i * 97) % 240, 18 + (i * 53) % 190, 1, 1), Color(0.8, 0.8, 1.0, 0.7))
	for i in 9:
		var h := 36 + (i * 37) % 60
		draw_rect(Rect2(i * 28 - 4, FLOOR - h, 24, h), Color(0.07, 0.05, 0.16))
		for j in range(6, h - 6, 10):
			draw_rect(Rect2(i * 28 + 2 + (j % 20) / 2.0, FLOOR - h + j, 2, 3), Color(0.95, 0.75, 0.3, 0.55))
	for p in PLATFORMS:
		draw_rect(p, Color(0.55, 0.60, 0.75))
		draw_rect(Rect2(p.position, Vector2(p.size.x, 2)), Color(0.90, 0.95, 1.0))
	draw_rect(Rect2(0, FLOOR, W, H - FLOOR), Color(0.35, 0.30, 0.45))
	draw_rect(Rect2(0, 0, W, TOP), Color.BLACK)
	draw_string(ThemeDB.fallback_font, Vector2(4, 12), "BOMB BALLET - MOVEMENT TEST", HORIZONTAL_ALIGNMENT_LEFT, -1, 10)
	# hero: feet at pos, mirrored when facing left
	draw_set_transform(pos.round(), 0.0, Vector2(facing, 1))
	draw_texture_rect_region(sheet, Rect2(-12, -23, 24, 24), Rect2(_frame_index() * 24, 0, 24, 24))
	draw_set_transform(Vector2.ZERO)


func _capture() -> void:
	if _tick % 3 == 0:
		var n := _tick / 3
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png("%s/f%04d.png" % [_demo, n])
	if _tick >= 420:
		get_tree().quit()
