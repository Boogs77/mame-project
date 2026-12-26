extends Node2D
## Bomb Ballet: collect the bombs, dodge the enemies.
## Options after "--": --autotest=<dir> lets a bot play (screenshots saved there),
## --god makes the bot invulnerable, --players=2 starts it with two players,
## --stage=<n> starts from that stage.

const Levels = preload("res://levels.gd")
const Places = preload("res://places.gd")
const TUNES := ["Offenbach - Can-can", "Mozart - Rondo alla turca", "Rossini - William Tell",
	"Grieg - Hall of the Mountain King", "Mozart - Eine kleine Nachtmusik", "Beethoven - Ode to Joy"]

const W := 240.0
const H := 320.0
const TOP := 26.0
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
const POWER_FULL := 12       # normal bomb 1, lit bomb 2
const FROZEN_TIME := 6.0
const LIT_BONUS := {20: 10000, 21: 20000, 22: 30000, 23: 50000, 24: 50000}
enum {TITLE, READY, PLAY, DYING, CLEAR, OVER}
enum {WALKER, DRONE, SPINNER}

var state := TITLE
var clock := 0.0             # time in the current state
var time := 0.0
var score := 0
var best := 20000
var lives := 3
var stage := 1
var next_extra := 30000
var platforms: Array[Rect2] = []
var bombs: Array = []        # {pos, taken}
var lit := -1
var lit_count := 0
var enemies: Array = []      # {kind, pos, vel, age, ground}
var spawn_clock := 0.0
var power := 0
var orb := {}                # {pos, vel} while on screen
var frozen := 0.0
var chain := 0
var popups: Array = []       # {pos, text, age}
var bonus := 0
var players: Array = []      # saved state of each player; the one playing is in the variables above
var current := 0
var choice := 1              # players picked on the title screen
var _stick_was := false
var _bot_players := 1
var _bot_stage := 1

var pos := Vector2(120, FLOOR)   # feet
var vel := Vector2.ZERO
var facing := 1
var on_floor := true
var gliding := false
var safe := 0.0

var hero_sheet: Texture2D
var background: Texture2D
var things: Texture2D
var music: AudioStreamPlayer
var sounds := {}
var _was_jump := false
var _auto := ""
var _god := false
var _ticks := 0
var _shots := 0
var _bot_left := 0
var _bot_stuck := 0
var _bot_random := {}


func _ready() -> void:
	hero_sheet = load("res://art/hero.png")
	things = load("res://art/things.png")
	for n in ["jump", "flap", "bomb", "lit", "orb", "coin", "spawn", "extra", "hit", "start", "clear", "over"]:
		var p := AudioStreamPlayer.new()
		p.stream = load("res://audio/%s.wav" % n)
		add_child(p)
		p.volume_db = -8.0
		sounds[n] = p
	music = AudioStreamPlayer.new()
	music.volume_db = -18.0
	add_child(music)
	for a in OS.get_cmdline_user_args():
		if a.begins_with("--autotest="):
			_auto = a.trim_prefix("--autotest=")
		elif a == "--god":
			_god = true
		elif a.begins_with("--players="):
			_bot_players = clampi(int(a.trim_prefix("--players=")), 1, 2)
		elif a.begins_with("--stage="):
			_bot_stage = maxi(1, int(a.trim_prefix("--stage=")))
	_load_stage()


func _sfx(n: String) -> void:
	sounds[n].play()


func _set_state(s: int) -> void:
	state = s
	clock = 0.0


func _load_stage() -> void:
	var tune: AudioStreamWAV = load("res://audio/music%d.wav" % ((stage - 1) % TUNES.size() + 1))
	tune.loop_mode = AudioStreamWAV.LOOP_FORWARD
	tune.loop_end = int(tune.get_length() * tune.mix_rate)
	music.stream = tune
	var data: Dictionary = Levels.STAGES[(stage - 1) % Levels.STAGES.size()]
	platforms.clear()
	for p in data.platforms:
		platforms.append(Rect2(p[0], p[1], p[2], 6))
	bombs.clear()
	for r in data.rows:
		for i in r[4]:
			bombs.append({"pos": Vector2(r[0] + r[2] * i, r[1] + r[3] * i), "taken": false})
	lit = -1
	lit_count = 0
	power = 0
	background = load("res://art/bg/%02d.png" % ((stage - 1) % Places.NAMES.size() + 1))
	_reset_positions()


func _reset_positions() -> void:
	pos = Vector2(120, FLOOR)
	vel = Vector2.ZERO
	on_floor = true
	enemies.clear()
	popups.clear()
	orb = {}
	frozen = 0.0
	spawn_clock = 1.0


func _new_game(count: int) -> void:
	score = 0
	lives = 3
	stage = _bot_stage
	next_extra = 30000
	current = 0
	_load_stage()
	players.clear()
	for i in count:
		players.append(_save_player())
	_set_state(READY)
	_sfx("start")


func _save_player() -> Dictionary:
	return {"score": score, "lives": lives, "stage": stage, "next_extra": next_extra,
		"bombs": bombs.duplicate(true), "lit": lit, "lit_count": lit_count, "power": power}


## Brings back a player's game: same stage, same bombs still to take.
func _load_player(i: int) -> void:
	current = i
	var p: Dictionary = players[i]
	score = p.score
	lives = p.lives
	stage = p.stage
	next_extra = p.next_extra
	_load_stage()
	bombs = p.bombs.duplicate(true)
	lit = p.lit
	lit_count = p.lit_count
	power = p.power


## After a life is lost (or a game over): whose turn is it?
func _next_turn() -> void:
	players[current] = _save_player()
	var other := 1 - current
	if players.size() > 1 and players[other].lives > 0:
		_load_player(other)
	elif lives <= 0:
		_set_state(TITLE)
		return
	else:
		_reset_positions()
	_set_state(READY)


# ---------------------------------------------------------------- input

func _held(keys: Array, pad: int) -> bool:
	for k in keys:
		if Input.is_physical_key_pressed(k):
			return true
	# either pad, so that each player can have one
	return Input.is_joy_button_pressed(0, pad) or Input.is_joy_button_pressed(1, pad)


func _stick(axis: int) -> float:
	var a := Input.get_joy_axis(0, axis)
	var b := Input.get_joy_axis(1, axis)
	return a if absf(a) > absf(b) else b


func _read_input() -> Dictionary:
	if _auto != "":
		return _bot_input()
	var x := 0.0
	if _held([KEY_LEFT], JOY_BUTTON_DPAD_LEFT) or _stick(JOY_AXIS_LEFT_X) < -0.5:
		x -= 1.0
	if _held([KEY_RIGHT], JOY_BUTTON_DPAD_RIGHT) or _stick(JOY_AXIS_LEFT_X) > 0.5:
		x += 1.0
	return {
		"x": x,
		"up": _held([KEY_UP], JOY_BUTTON_DPAD_UP) or _stick(JOY_AXIS_LEFT_Y) < -0.5,
		"down": _held([KEY_DOWN], JOY_BUTTON_DPAD_DOWN) or _stick(JOY_AXIS_LEFT_Y) > 0.5,
		"jump": _held([KEY_CTRL, KEY_SPACE, KEY_Z], JOY_BUTTON_A),
	}


## Test bot: heads for the lit bomb, or for the first one left.
func _bot_input() -> Dictionary:
	var out := {"x": 0.0, "up": false, "down": false, "jump": false}
	if state == TITLE:
		out.jump = _ticks % 30 == 0
		return out
	var left := bombs.filter(func(b): return not b.taken).size()
	_bot_stuck = 0 if left != _bot_left else _bot_stuck + 1
	_bot_left = left
	# nothing taken for 8 s: press random things for a while
	if _bot_stuck % 720 > 480:
		if _ticks % 20 == 0 or _bot_random.is_empty():
			_bot_random = {"x": float(randi_range(-1, 1)), "up": randf() < 0.5, "down": false, "jump": false}
		_bot_random.jump = randf() < 0.2 or (_bot_random.jump and randf() < 0.9)
		return _bot_random
	var goal := Vector2(120, 100)
	for i in bombs.size():
		if not bombs[i].taken:
			goal = bombs[i].pos
			break
	if lit >= 0:
		goal = bombs[lit].pos
	var d := goal - (pos - Vector2(0, TALL / 2))
	# wander a little so that a platform in the way is eventually passed
	if (_ticks / 240) % 3 == 2:
		d.x += 60.0 if (_ticks / 720) % 2 == 0 else -60.0
	out.x = signf(d.x) if absf(d.x) > 3.0 else 0.0
	if on_floor:
		out.up = d.y < -80.0
		out.jump = d.y < -6.0 and _ticks % 4 < 2
	elif vel.y < 0.0:
		out.jump = d.y > 4.0 and _ticks % 4 < 2
	else:
		out.jump = d.y < 8.0
	return out


# ---------------------------------------------------------------- update

func _physics_process(delta: float) -> void:
	_ticks += 1
	time += delta
	clock += delta
	var inp := _read_input()
	var jump: bool = inp.jump
	var pressed := jump and not _was_jump
	_was_jump = jump

	match state:
		TITLE:
			var stick: bool = inp.up or inp.down
			if stick and not _stick_was:
				choice = 1 if inp.up else 2
			_stick_was = stick
			if _auto != "":
				if pressed:
					_new_game(_bot_players)
			elif Input.is_physical_key_pressed(KEY_2):
				_new_game(2)
			elif Input.is_physical_key_pressed(KEY_1):
				_new_game(1)
			elif clock > 0.5 and (pressed or _held([KEY_ENTER], JOY_BUTTON_START)):
				_new_game(choice)
		READY:
			if clock > 1.8:
				_set_state(PLAY)
				music.play()
		PLAY:
			_move_hero(inp, pressed, delta)
			_update_bombs()
			_update_enemies(delta)
			_update_orb(delta)
		DYING:
			vel.y += GRAVITY * delta
			pos.y = minf(pos.y + vel.y * delta, FLOOR)
			if clock > 1.8:
				if lives > 0:
					_next_turn()
				else:
					best = maxi(best, score)
					_set_state(OVER)
					_sfx("over")
		CLEAR:
			if clock > 3.0:
				stage += 1
				_load_stage()
				_set_state(READY)
				_sfx("start")
		OVER:
			if clock > 4.0 or (clock > 1.0 and pressed):
				_next_turn()

	for p in popups:
		p.age += delta
	popups = popups.filter(func(p): return p.age < 0.8)
	queue_redraw()
	if _auto != "":
		_autotest()


func _move_hero(inp: Dictionary, pressed: bool, delta: float) -> void:
	safe = maxf(0.0, safe - delta)
	vel.x = inp.x * RUN
	if inp.x != 0.0:
		facing = int(inp.x)
	if on_floor and pressed:
		vel.y = -(SUPER_JUMP if inp.up else HOP if inp.down else JUMP)
		on_floor = false
		_sfx("jump")
	elif not on_floor and pressed:
		vel.y = FLAP   # stops the rise, or slows the fall for a moment
		_sfx("flap")
	gliding = not on_floor and inp.jump and vel.y > 0.0
	vel.y = minf(vel.y + GRAVITY * delta, GLIDE_FALL if gliding else MAX_FALL)

	var old := pos
	pos.x = clampf(pos.x + vel.x * delta, HALF, W - HALF)
	for p in platforms:
		if _body().intersects(p):
			pos.x = p.position.x - HALF if old.x < p.position.x else p.end.x + HALF
	pos.y += vel.y * delta
	on_floor = false
	for p in platforms:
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


func _add_score(n: int, at: Vector2) -> void:
	score += n
	popups.append({"pos": at, "text": str(n), "age": 0.0})
	if score >= next_extra:
		next_extra = 100000 if next_extra < 100000 else next_extra + 100000
		lives += 1
		_sfx("extra")


func _update_bombs() -> void:
	var reach := _body().grow(5.0)
	for i in bombs.size():
		var b: Dictionary = bombs[i]
		if b.taken or not reach.has_point(b.pos):
			continue
		b.taken = true
		var was_lit := i == lit
		_add_score(200 if was_lit else 100, b.pos)
		_sfx("lit" if was_lit else "bomb")
		if was_lit:
			lit_count += 1
		if orb.is_empty() and frozen <= 0.0:
			power += 2 if was_lit else 1
		# the first bomb taken lights the next one; after that the fuse moves on when taken
		if was_lit or lit < 0:
			lit = _next_bomb(i)
	if power >= POWER_FULL and orb.is_empty():
		power = 0
		orb = {"pos": Vector2(120, TOP + 12), "vel": Vector2(48 if randf() < 0.5 else -48, 40)}
		_sfx("spawn")
	if bombs.all(func(b): return b.taken):
		bonus = LIT_BONUS.get(lit_count, 0)
		if bonus > 0:
			_add_score(bonus, Vector2(120, 140))
		enemies.clear()
		orb = {}
		music.stop()
		_set_state(CLEAR)
		_sfx("clear")


func _next_bomb(from: int) -> int:
	for k in range(1, bombs.size() + 1):
		var j := (from + k) % bombs.size()
		if not bombs[j].taken:
			return j
	return -1


func _speed() -> float:
	return minf(1.1 + 0.04 * (stage - 1), 1.9)


func _spawn_enemy() -> void:
	var x := 24.0 if pos.x > 120.0 else 216.0
	var kind := WALKER
	var flyers := enemies.filter(func(e): return e.kind != WALKER).size()
	if enemies.size() >= 2 and flyers < mini((stage + 1) / 2, 4):
		kind = SPINNER if (stage >= 2 and randf() < 0.45) else DRONE
	var v := Vector2(30 if x < 120.0 else -30, 0)
	if kind == SPINNER:
		v = Vector2(44 if x < 120.0 else -44, 36)
	enemies.append({"kind": kind, "pos": Vector2(x, TOP + 10), "vel": v, "age": 0.0, "ground": 0.0})
	_sfx("spawn")


func _update_enemies(delta: float) -> void:
	if frozen > 0.0:
		frozen -= delta
	else:
		spawn_clock -= delta
		if spawn_clock <= 0.0 and enemies.size() < mini(3 + stage / 3, 8):
			_spawn_enemy()
			spawn_clock = maxf(2.0, 4.0 - 0.15 * stage)
	var gone: Array = []
	for e in enemies:
		if frozen <= 0.0:
			_move_enemy(e, delta)
		# a new enemy flickers for a second and cannot hurt yet
		if e.age < 1.0 or not _body().grow(-1.0).intersects(Rect2(e.pos - Vector2(5, 5), Vector2(10, 10))):
			continue
		if frozen > 0.0:
			var value: int = 100 * (1 << mini(chain, 4))
			chain += 1
			_add_score(value, e.pos)
			_sfx("coin")
			gone.append(e)
		elif safe <= 0.0 and not _god:
			_die()
			return
	for e in gone:
		enemies.erase(e)


func _move_enemy(e: Dictionary, delta: float) -> void:
	e.age += delta
	if e.age < 1.0:
		return
	var s := _speed()
	match e.kind:
		WALKER:
			var p: Vector2 = e.pos
			var feet := p.y + 7.0
			var next := feet + 90.0 * s * delta
			var landed := false
			for r in platforms:
				if p.x > r.position.x and p.x < r.end.x and feet <= r.position.y + 0.1 and next >= r.position.y:
					next = r.position.y
					landed = true
			if next >= FLOOR:
				next = FLOOR
				landed = true
				e.ground += delta
			e.pos.y = next - 7.0
			if landed:
				e.pos.x += signf(e.vel.x) * 32.0 * s * delta
				if e.pos.x < 8.0 or e.pos.x > W - 8.0:
					e.vel.x = -e.vel.x
			# after a while on the ground it takes off as a drone
			if e.ground > 3.0:
				e.kind = DRONE
				e.age = 0.4
		DRONE:
			var aim: Vector2 = (pos - Vector2(0, TALL / 2) - e.pos).normalized() * 34.0 * s
			e.vel = e.vel.move_toward(aim, 38.0 * delta)
			e.pos += e.vel * delta
		SPINNER:
			e.pos += e.vel * s * delta
			if e.pos.x < 8.0 or e.pos.x > W - 8.0:
				e.vel.x = -e.vel.x
			if e.pos.y < TOP + 8.0 or e.pos.y > FLOOR - 8.0:
				e.vel.y = -e.vel.y
	e.pos = e.pos.clamp(Vector2(8, TOP + 8), Vector2(W - 8, FLOOR - 7))


func _update_orb(delta: float) -> void:
	if orb.is_empty():
		return
	orb.pos += orb.vel * delta
	if orb.pos.x < 8.0 or orb.pos.x > W - 8.0:
		orb.vel.x = -orb.vel.x
	if orb.pos.y < TOP + 8.0 or orb.pos.y > FLOOR - 8.0:
		orb.vel.y = -orb.vel.y
	orb.pos = orb.pos.clamp(Vector2(8, TOP + 8), Vector2(W - 8, FLOOR - 8))
	if _body().grow(4.0).has_point(orb.pos):
		_add_score(1000, orb.pos)
		orb = {}
		frozen = FROZEN_TIME
		chain = 0
		_sfx("orb")


func _die() -> void:
	lives -= 1
	vel = Vector2(0, -120)
	safe = 0.0
	music.stop()
	_set_state(DYING)
	_sfx("hit")


# ---------------------------------------------------------------- draw

func _text(y: float, text: String, color := Color.WHITE, size := 10) -> void:
	draw_string(ThemeDB.fallback_font, Vector2(0, y), text, HORIZONTAL_ALIGNMENT_CENTER, W, size, color)


func _thing(index: int, at: Vector2, frame: int, tint := Color.WHITE) -> void:
	draw_texture_rect_region(things, Rect2(at.round() - Vector2(8, 8), Vector2(16, 16)),
		Rect2(index * 32 + frame * 16, 0, 16, 16), tint)


func _hero_frame() -> int:
	if not on_floor:
		if gliding:
			return 8 + int(time * 8.0) % 2
		return 6 if vel.y < 0.0 else 7
	if vel.x != 0.0 and state == PLAY:
		return 2 + int(time * 12.0) % 4
	return int(time * 2.0) % 2


func _draw() -> void:
	draw_texture(background, Vector2.ZERO)
	draw_rect(Rect2(0, 0, W, TOP), Color.BLACK)
	if state == TITLE:
		_text(110, "BOMB BALLET", Color(1, 0.8, 0.25), 28)
		_text(150, "Collect the bombs.")
		_text(164, "Take the lit ones for a bonus.", Color(1, 0.6, 0.5))
		var blink := Color.WHITE if int(time * 2.0) % 2 == 0 else Color(1, 1, 1, 0.35)
		_text(200, "1 PLAYER", blink if choice == 1 else Color(0.5, 0.5, 0.65), 14)
		_text(218, "2 PLAYERS", blink if choice == 2 else Color(0.5, 0.5, 0.65), 14)
		_text(236, "UP / DOWN, THEN JUMP", Color(0.75, 0.75, 0.9), 8)
		_text(250, "Music: public domain classics", Color(0.6, 0.6, 0.75), 8)
		_text(16, "HI %d" % best, Color(1, 0.8, 0.25))
		return

	for p in platforms:
		draw_rect(p, Color(0.55, 0.60, 0.75))
		draw_rect(Rect2(p.position, Vector2(p.size.x, 2)), Color(0.90, 0.95, 1.0))
	var anim := int(time * 8.0) % 2
	for i in bombs.size():
		if not bombs[i].taken:
			_thing(4 if i == lit else 3, bombs[i].pos, anim)
	if not orb.is_empty():
		_thing(5, orb.pos, anim)
	for e in enemies:
		if e.age < 1.0 and int(time * 16.0) % 2 == 0:
			continue
		if frozen > 0.0:
			if frozen > 1.5 or int(time * 10.0) % 2 == 0:
				_thing(6, e.pos, anim)
		else:
			_thing(e.kind, e.pos, int(time * 6.0) % 2)
	if safe <= 0.0 or int(time * 12.0) % 2 == 0:
		var turn := Vector2(facing, 1)
		if state == DYING:
			turn = Vector2(facing, -1 if int(clock * 8.0) % 2 == 0 else 1)
		draw_set_transform(pos.round() - Vector2(0, 11), 0.0, turn)
		draw_texture_rect_region(hero_sheet, Rect2(-12, -12, 24, 24), Rect2(_hero_frame() * 24, 0, 24, 24))
		draw_set_transform(Vector2.ZERO)
	for p in popups:
		draw_string(ThemeDB.fallback_font, p.pos + Vector2(-20, -8 - p.age * 14.0), p.text,
			HORIZONTAL_ALIGNMENT_CENTER, 40, 8, Color(1, 0.95, 0.5))

	draw_string(ThemeDB.fallback_font, Vector2(4, 11), "%dP %06d" % [current + 1, score], HORIZONTAL_ALIGNMENT_LEFT, -1, 10)
	_text(11, "STAGE %d" % stage, Color(0.6, 0.9, 1.0))
	draw_string(ThemeDB.fallback_font, Vector2(0, 11), "HI %06d" % maxi(best, score),
		HORIZONTAL_ALIGNMENT_RIGHT, W - 4, 10, Color(1, 0.8, 0.25))
	for i in mini(lives, 8):
		draw_rect(Rect2(4 + i * 8, 16, 5, 6), Color(0.88, 0.17, 0.27))
	draw_rect(Rect2(150, 17, 86, 5), Color(0.2, 0.2, 0.3))
	var meter := frozen / FROZEN_TIME if frozen > 0.0 else float(power) / POWER_FULL
	draw_rect(Rect2(150, 17, 86 * clampf(meter, 0.0, 1.0), 5), Color(0.25, 0.75, 1.0))

	match state:
		READY:
			_text(150, "STAGE %d - READY" % stage, Color(1, 0.8, 0.25), 14)
			_text(168, Places.NAMES[(stage - 1) % Places.NAMES.size()])
			_text(184, TUNES[(stage - 1) % TUNES.size()], Color(0.75, 0.75, 0.9), 8)
			if players.size() > 1:
				_text(128, "PLAYER %d" % (current + 1), Color.WHITE, 16)
		CLEAR:
			_text(150, "STAGE CLEAR", Color(1, 0.8, 0.25), 16)
			_text(168, "LIT BOMBS %d  BONUS %d" % [lit_count, bonus])
		OVER:
			_text(150, "GAME OVER", Color(1, 0.4, 0.4), 20)
			if players.size() > 1:
				_text(128, "PLAYER %d" % (current + 1), Color.WHITE, 16)


# ---------------------------------------------------------------- test

func _autotest() -> void:
	if _ticks % 600 == 90 or (state == CLEAR and _ticks % 60 == 0):
		_shots += 1
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png("%s/s%03d.png" % [_auto, _shots])
	if _ticks % 600 == 0:
		print("t=%ds player=%d stage=%d lives=%d score=%d left=%d lit=%d enemies=%d state=%d" % [_ticks / 60, current + 1, stage,
			lives, score, bombs.filter(func(b): return not b.taken).size(), lit_count, enemies.size(), state])
	if _ticks >= 60 * 300 or stage > _bot_stage + 5 or (state == OVER and players.all(func(p): return p.lives <= 0)):
		print("END stage=%d score=%d ticks=%d state=%d" % [stage, score, _ticks, state])
		get_tree().quit()
