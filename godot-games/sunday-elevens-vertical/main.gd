extends Node2D
# Sunday Elevens V for the vertical arcade cabinet: eleven a side, one button, 240x320 upright.
# rotator.gd shows this scene rotated for the 15 kHz CRT standing on its side.
# Speeds are in pitch units per tick, 60 ticks a second.

const SIDE := 11
const PLAYERS := 22
const LEFT := 70.0
const RIGHT := 580.0
const TOP := 80.0
const BOTTOM := 780.0
const MID_X := 325.0
const MID_Y := 430.0
const GOAL_HALF := 36.0
const PITCH_SIZE := Vector2(650, 860)
const RUN := 1.7
const RUN_BALL := 1.55
const SLIDE := 2.8
const HALF_SECONDS := 120
const UNIT := 1.0 / 256.0
const VIEW := Vector2(240, 320)
const YELLOW := Color("ffd028")
const SOFT := Color("bfcce6")

enum { ST_TITLE, ST_SET, ST_PLAY, ST_PAUSE, ST_GOAL, ST_HALF, ST_FULL }
enum { P_RUN, P_KICK, P_SLIDE, P_DOWN, P_HEAD, P_DIVE, P_THROW }
const BTN_A := Cabinet.BTN_A
const BTN_START := Cabinet.BTN_START
const BTN_LEFT := Cabinet.BTN_LEFT
const BTN_RIGHT := Cabinet.BTN_RIGHT
const BTN_UP := Cabinet.BTN_UP
const BTN_DOWN := Cabinet.BTN_DOWN
const BTN_COIN := Cabinet.BTN_COIN

# 4-4-2: offsets from the centre for a team that attacks upwards
const HOME := [Vector2(0, 330),
	Vector2(-175, 215), Vector2(-62, 245), Vector2(62, 245), Vector2(175, 215),
	Vector2(-185, 80), Vector2(-62, 115), Vector2(62, 115), Vector2(185, 80),
	Vector2(55, -45), Vector2(-45, -20)]

class Man:
	var pos := Vector2.ZERO
	var old := Vector2.ZERO
	var vel := Vector2.ZERO
	var team := 0
	var role := 0
	var dir := 0
	var anim := 0
	var pose := 0
	var timer := 0
	var touch := 0
	var think := 0

var men: Array[Man] = []
var ball := Vector2.ZERO
var ball_vel := Vector2.ZERO
var bz := 0.0
var bvz := 0.0
var spin := 0

var state := ST_TITLE
var state_time := 0
var pad := [0, 0]
var pressed := [0, 0]
var humans := 0
var pick := [8, 11]
var kits: Array = []
var score := [0, 0]
var half := 0
var clock_sec := 0
var clock_frames := 0
var controlled := [-1, -1]
var charge := [0, 0]
var last_touch := 0
var holder := -1
var thrower := -1 # player holding the ball for a throw-in, or -1
var throw_wait := 0
var hold_time := 0
var dribbler := -1
var dribble_dir := 0
var set_piece := 0
var restart_team := 0
var bend_owner := 0
var bend_time := 0
var banner_text := ""
var aim := Vector2.ZERO
var cam := Vector2.ZERO

var cabinet := Cabinet.new()
var sfx := Sfx.new()
var coins := 0
var credits := 0
var pitch_art: ImageTexture
var ball_art: Texture2D
var marker_art: Texture2D
var sheets: Array = [] # [team or keepers][look]
var world := Node2D.new()
var hud := Node2D.new()

func _ready() -> void:
	cabinet.setup()
	add_child(sfx)
	pitch_art = Art.pitch()
	ball_art = Art.BALL
	marker_art = Art.MARKER
	world.draw.connect(_draw_world)
	hud.draw.connect(_draw_hud)
	add_child(world)
	add_child(hud)
	for i in PLAYERS:
		var p := Man.new()
		p.team = i / SIDE
		p.role = i % SIDE
		men.append(p)
	cam = Vector2(MID_X, MID_Y) - VIEW / 2
	aim = cam
	title()
	cabinet.report.call_deferred()

func _input(event: InputEvent) -> void:
	if not cabinet.input_log or event.is_echo(): return
	if event is InputEventKey:
		Cabinet.log_line("key %s %s" % [OS.get_keycode_string(event.physical_keycode), "down" if event.pressed else "up"])
	elif event is InputEventJoypadButton:
		Cabinet.log_line("joy %d button %d %s" % [event.device, event.button_index, "down" if event.pressed else "up"])
	elif event is InputEventJoypadMotion and absf(event.axis_value) > 0.5:
		Cabinet.log_line("joy %d axis %d %.1f" % [event.device, event.axis, event.axis_value])

# ------------------------------------------------------------------ helpers
static func vec(d: int) -> Vector2:
	return Vector2.UP.rotated(d * PI / 4)

static func facing(d: Vector2) -> int:
	var a := absf(d.x)
	var b := absf(d.y)
	if a > b * 2: return 2 if d.x > 0 else 6
	if b > a * 2: return 4 if d.y > 0 else 0
	if d.x > 0: return 3 if d.y > 0 else 1
	return 5 if d.y > 0 else 7

static func pad_dir(joy: int) -> int:
	var d := Vector2.ZERO
	d.x = 1 if joy & BTN_RIGHT else (-1 if joy & BTN_LEFT else 0)
	d.y = 1 if joy & BTN_DOWN else (-1 if joy & BTN_UP else 0)
	return -1 if d == Vector2.ZERO else facing(d)

func attack(team: int) -> float:
	return -1.0 if (team ^ half) & 1 else 1.0

func ball_dist(p: Man) -> float:
	return p.pos.distance_to(ball)

# ------------------------------------------------------------------ ball
func kick_ball(d: Vector2, speed: float, lift: float, team: int) -> void:
	if d == Vector2.ZERO:
		d = Vector2.UP
	ball_vel = d.normalized() * speed
	bvz = lift
	last_touch = team
	holder = -1
	dribbler = -1
	sfx.play("kick")
	bend_owner = team
	bend_time = 30
	set_piece = 0

func pass_ball(p: Man, lift: float) -> void:
	var best := 32000.0
	var target := vec(p.dir)
	for m in men:
		if m == p or m.team != p.team: continue
		var d := m.pos - p.pos
		var dist := d.length()
		if dist < 24 or dist > 290: continue
		var ahead := d.dot(vec(p.dir)) / dist
		if ahead < 0.7: continue
		var value := dist + (1.0 - ahead) * 256
		if value < best:
			best = value
			target = d + m.vel * 16
	var reach := target.length() if best < 32000 else 110.0
	kick_ball(target, minf(1900, 500 + reach * 6.4) * UNIT, lift, p.team)
	p.pose = P_KICK
	p.timer = 12
	p.touch = 20

func shoot(p: Man, d: Vector2, power: int) -> void:
	kick_ball(d, (900 + power * 28) * UNIT, (120 + power * 12) * UNIT, p.team)
	p.pose = P_KICK
	p.timer = 14
	p.touch = 20

# just after a kick the stick still steers the ball: sideways curls it,
# pulled back lifts it, pushed on keeps it low and driving
func after_touch(d: int) -> void:
	if d < 0 or ball_vel == Vector2.ZERO: return
	var stick := vec(d)
	var way := ball_vel.normalized()
	var side := way.cross(stick)
	var along := way.dot(stick)
	if absf(side) > 0.3:
		ball_vel = ball_vel.rotated(side / 55.0)
	if along < -0.5 and bend_time > 12:
		bvz += 0.15
		ball_vel *= 0.992
	elif along > 0.8 and bz > 0:
		bvz -= 0.05

func ball_physics() -> void:
	if thrower >= 0:
		ball = men[thrower].pos + Vector2(0, 1)
		bz = 13
		ball_vel = Vector2.ZERO
		bvz = 0
		return
	if holder >= 0:
		ball = men[holder].pos + Vector2(0, 2)
		bz = 6
		ball_vel = Vector2.ZERO
		bvz = 0
		return
	if bend_time > 0:
		bend_time -= 1
		if bend_owner < humans:
			after_touch(pad_dir(pad[bend_owner]))
	ball += ball_vel
	bz += bvz
	bvz -= 22 * UNIT
	if bz <= 0:
		bz = 0
		bvz = -bvz * 0.5 if bvz < -120 * UNIT else 0.0
		ball_vel -= ball_vel / 40.0
		if absf(ball_vel.x) < 40 * UNIT: ball_vel.x = 0
		if absf(ball_vel.y) < 40 * UNIT: ball_vel.y = 0
	else:
		ball_vel -= ball_vel / 160.0
	if ball_vel != Vector2.ZERO: spin += 1

# ------------------------------------------------------------------ players
func run(p: Man, d: int, speed: float) -> void:
	if d < 0:
		p.vel = Vector2.ZERO
		return
	p.dir = d
	p.vel = vec(d) * speed

func run_to(p: Man, at: Vector2, speed: float) -> void:
	run(p, -1 if p.pos.distance_to(at) < 5 else facing(at - p.pos), speed)

func slide(p: Man) -> void:
	p.pose = P_SLIDE
	p.timer = 20
	p.vel = vec(p.dir) * SLIDE

# jump for a high ball and head it on
func head_ball(p: Man, d: int) -> void:
	if d >= 0: p.dir = d
	p.pose = P_HEAD
	p.timer = 20
	p.vel = vec(p.dir) * 1.4
	if ball_dist(p) < 15:
		kick_ball(vec(p.dir), 1050 * UNIT, 70 * UNIT, p.team)
		p.touch = 24

func human(p: Man, side: int) -> void:
	var near := ball_dist(p)
	var close := near < 14 and bz < 12
	var stick := pad_dir(pad[side])
	run(p, stick, RUN_BALL if close else RUN)
	if pressed[side] & BTN_A:
		if near < 22 and bz >= 10 and bz < 32: head_ball(p, stick)
		elif near < 22: charge[side] = 1
		else: slide(p)
	elif charge[side]:
		if pad[side] & BTN_A and charge[side] < 24:
			charge[side] += 1
		else:
			if close:
				if charge[side] < 10: pass_ball(p, 0)
				else: shoot(p, vec(p.dir), charge[side])
			charge[side] = 0
		if near > 30: charge[side] = 0

# the team mate best placed for a throw towards `way`
func throw_target(p: Man, way: Vector2) -> Man:
	var best := 32000.0
	var found: Man = null
	for m in men:
		if m == p or m.team != p.team or m.role == 0: continue
		var d := m.pos - p.pos
		var dist := d.length()
		if dist < 22 or dist > 135 or d.dot(way) / dist < 0.6: continue
		var value := dist + (1.0 - d.dot(way) / dist) * 200
		for other in men:
			if other.team != p.team and other.pos.distance_to(m.pos) < 24: value += 60
		if value < best:
			best = value
			found = m
	return found

func release_throw(p: Man, way: Vector2, reach: float) -> void:
	var mate := throw_target(p, way)
	var d: Vector2 = mate.pos + mate.vel * 14 - p.pos if mate else way * reach
	var inward := 1.0 if p.pos.x < MID_X else -1.0
	if d.x * inward < 6: d.x = 6 * inward # a throw always goes into the pitch
	thrower = -1
	ball = Vector2(clampf(p.pos.x, LEFT + 2, RIGHT - 2), p.pos.y)
	kick_ball(d, clampf(d.length() / 28.0, 1.2, 4.8), 0.9, p.team)
	bz = 13
	bend_time = 0 # no after touch on a ball thrown by hand
	p.pose = P_THROW
	p.timer = 16
	p.touch = 40

func take_throw(p: Man) -> void:
	var inward := 1.0 if p.pos.x < MID_X else -1.0
	p.vel = Vector2.ZERO
	throw_wait += 1
	if p.team < humans:
		var side := p.team
		var d := pad_dir(pad[side])
		if d >= 0 and vec(d).x * inward > -0.1: p.dir = d
		if pressed[side] & BTN_A: charge[side] = 1
		elif charge[side]:
			if pad[side] & BTN_A and charge[side] < 24:
				charge[side] += 1
			else:
				release_throw(p, vec(p.dir), 40.0 + charge[side] * 4)
				charge[side] = 0
		if thrower >= 0 and throw_wait > 600: release_throw(p, vec(p.dir), 70)
	elif throw_wait > 45:
		var forward := Vector2(inward, attack(p.team) * -0.8).normalized()
		var mate := throw_target(p, forward)
		if mate == null: forward = Vector2(inward, 0)
		release_throw(p, forward, 80)

func nearest(team: int) -> int:
	var best := 32000.0
	var found := -1
	for i in range(team * SIDE + 1, (team + 1) * SIDE):
		var d := ball_dist(men[i])
		if men[i].pose == P_DOWN: d += 80
		if d < best:
			best = d
			found = i
	return found

func keeper(p: Man, index: int) -> void:
	var line := BOTTOM - 8 if attack(p.team) > 0 else TOP + 8
	var far := absf(ball.y - line)
	if holder == index:
		run(p, -1, 0)
		p.dir = 0 if attack(p.team) > 0 else 4
		hold_time += 1
		if hold_time > 50:
			pass_ball(p, 560 * UNIT)
			if absf(ball_vel.y) < 300 * UNIT: ball_vel.y = -attack(p.team) * 700 * UNIT
			bz = 12
		return
	# throw himself at a shot that is about to cross the line out of reach of his feet
	if holder < 0 and far < 130 and absf(ball_vel.y) > 2.0 and ball_vel.y * (line - ball.y) > 0:
		var time := (line - ball.y) / ball_vel.y
		var cross := ball.x + ball_vel.x * time
		var gap := cross - p.pos.x
		if time < 20 and absf(gap) > 9 and absf(cross - MID_X) < GOAL_HALF + 8:
			p.pose = P_DIVE
			p.timer = 26
			p.dir = 2 if gap > 0 else 6
			p.vel = Vector2(signf(gap) * minf(2.7, absf(gap) / maxf(time, 8.0) * 1.15), 0)
			return
	if far < 90 and absf(ball.x - MID_X) < 130 and absf(ball_vel.x) + absf(ball_vel.y) < 300 * UNIT:
		run_to(p, ball, RUN)
	else:
		var x := ball.x
		var speed := 320 * UNIT
		if far < 180 and absf(ball_vel.y) > 300 * UNIT and ball_vel.y * (line - ball.y) > 0:
			x = ball.x + ball_vel.x * (line - ball.y) / ball_vel.y
			speed = 500 * UNIT
		run_to(p, Vector2(clampf(x, MID_X - GOAL_HALF + 6, MID_X + GOAL_HALF - 6), line), speed)
	save_ball(p, index, 15, 20)

func save_ball(p: Man, index: int, reach: float, height: float) -> void:
	if holder >= 0 or p.touch > 0 or ball_dist(p) >= reach or bz >= height: return
	var pace := (absf(ball_vel.x) + absf(ball_vel.y)) * 256
	# the harder the shot, the more often it gets through
	if pace < 900 or randi() % 2048 > pace - 1000:
		holder = index
		sfx.play("kick")
		hold_time = 0
		last_touch = p.team
	else:
		p.touch = 30

func computer(p: Man, chaser: bool) -> void:
	var way := attack(p.team)
	if p.think > 0: p.think -= 1
	if chaser:
		var near := ball_dist(p)
		var goal := Vector2(MID_X, TOP if way > 0 else BOTTOM)
		if near < 15 and bz >= 10 and bz < 30 and holder < 0 and p.touch == 0:
			head_ball(p, facing(goal - p.pos))
		elif near <= 9 and bz < 12 and holder < 0:
			run(p, facing(goal - p.pos), RUN_BALL - 0.08)
			if p.think > 0: return
			var marked := false
			for m in men:
				if m.team != p.team and m.pos.distance_to(p.pos) < 38: marked = true
			if p.pos.distance_to(goal) < 170:
				shoot(p, goal + Vector2(randf_range(-38, 38), 0) - p.pos, 8 + randi() % 16)
				p.think = 30
			elif marked and randi() % 3:
				p.dir = facing(goal - p.pos)
				pass_ball(p, 0.0 if randi() % 4 else 520 * UNIT)
				p.think = 30
			elif randi() % 5 == 0:
				pass_ball(p, 0.0)
				p.think = 30
			else:
				p.think = 14
		else:
			var at := ball if near < 24 else ball + ball_vel * 10
			run(p, facing(at - p.pos), RUN - 0.14)
			if near > 18 and near < 36 and last_touch != p.team and p.think == 0 and randi() % 28 == 0:
				p.dir = facing(ball - p.pos)
				slide(p)
				p.think = 90
	else:
		# the whole shape follows the ball, pushes up with it and drops back without it
		var h: Vector2 = HOME[p.role] * way + Vector2(MID_X + (ball.x - MID_X) * 0.35, MID_Y + (ball.y - MID_Y) * 0.62)
		h.y -= way * (55.0 if last_touch == p.team else -12.0)
		h = Vector2(clampf(h.x, LEFT + 10, RIGHT - 10), clampf(h.y, TOP + 34, BOTTOM - 34))
		var gap := p.pos.distance_to(h)
		run_to(p, h, RUN - (0.15 if gap > 60 else 0.55))
		if p.vel == Vector2.ZERO: p.dir = facing(ball - p.pos)

# the ball is nudged ahead of a runner: it never sticks to the feet
func touch_ball(p: Man, i: int) -> void:
	if holder < 0 and dribbler == i and p.dir != dribble_dir and p.pose == P_RUN \
			and p.vel != Vector2.ZERO and bz < 10 and ball_dist(p) < 16:
		dribble_dir = p.dir
		ball_vel = p.vel + (p.pos + vec(p.dir) * 6 - ball) / 7.0
		p.touch = 4
		return
	if p.pose == P_DIVE:
		save_ball(p, i, 15, 30)
		return
	if holder >= 0 or p.touch > 0 or bz > 10 or ball_dist(p) > 9 or p.pose == P_HEAD: return
	if p.role == 0 and p.pose != P_SLIDE: return
	var d := ball - p.pos
	last_touch = p.team
	if p.pose == P_SLIDE:
		kick_ball(vec(p.dir), 800 * UNIT, 90 * UNIT, p.team)
		p.touch = 30
	elif p.vel != Vector2.ZERO:
		if (absf(ball_vel.x) + absf(ball_vel.y)) > 1000 * UNIT:
			ball_vel = -ball_vel / 4 + p.vel
			p.touch = 16
		else:
			# each touch aims the ball just ahead of the front foot
			ball_vel = p.vel + (vec(p.dir) * 6.5 - d) / 9.0
			p.touch = 4
			dribbler = i
			dribble_dir = p.dir
	else:
		ball_vel /= 4

func move_player(p: Man) -> void:
	p.pos = (p.pos + p.vel).clamp(Vector2(40, 50), PITCH_SIZE - Vector2(40, 50))
	if p.touch > 0: p.touch -= 1
	if p.pose == P_SLIDE:
		p.vel -= p.vel / 16
		for m in men:
			if m.team != p.team and m.role > 0 and m.pose <= P_KICK and (thrower < 0 or m != men[thrower]) and m.pos.distance_to(p.pos) < 9:
				m.pose = P_DOWN
				m.timer = 50
				m.vel = Vector2.ZERO
		p.timer -= 1
		if p.timer == 0:
			p.pose = P_DOWN
			p.timer = 22
			p.vel = Vector2.ZERO
	elif p.pose == P_DIVE:
		p.vel *= 0.95
		p.timer -= 1
		if p.timer == 0:
			p.pose = P_DOWN
			p.timer = 16
			p.vel = Vector2.ZERO
	elif p.pose != P_RUN:
		if p.pose == P_KICK: p.vel /= 2
		p.timer -= 1
		if p.timer == 0: p.pose = P_RUN
	p.anim = p.anim + 1 if p.vel != Vector2.ZERO else 0

# ------------------------------------------------------------------ match
func kick_off(team: int) -> void:
	for p in men:
		var way := attack(p.team)
		var h: Vector2 = HOME[p.role]
		if p.role > 0 and h.y < 78: h.y = 78 # own half, outside the circle
		p.pos = Vector2(MID_X, MID_Y) + h * way
		if p.team == team and p.role == SIDE - 1:
			p.pos = Vector2(MID_X, MID_Y + 12 * way)
		p.vel = Vector2.ZERO
		p.pose = P_RUN
		p.touch = 0
		p.think = 0
		p.timer = 0
		p.dir = 0 if way > 0 else 4
	ball = Vector2(MID_X, MID_Y)
	ball_vel = Vector2.ZERO
	bz = 0
	bvz = 0
	holder = -1
	dribbler = -1
	last_touch = team
	bend_time = 0
	set_piece = 180
	charge = [0, 0]
	controlled = [-1, -1]
	thrower = -1

func set_state(next: int) -> void:
	state = next
	state_time = 0

func start_match(count: int) -> void:
	humans = count
	score = [0, 0]
	half = 0
	clock_sec = 0
	clock_frames = 0
	dress()
	sfx.muted = count == 0 and not cabinet.demo_sound
	kick_off(0)
	banner_text = "KICK OFF"
	sfx.play("whistle")
	set_state(ST_SET)

func title() -> void:
	half = 0
	humans = 0
	dress()
	kick_off(0)
	set_state(ST_TITLE)

func dress() -> void:
	kits = Teams.kits(pick[0], pick[1])
	sheets = kits.map(Art.player_sheets)

# the ball has left the pitch: hand it to the other side
func restart(what: String, team: int, at: Vector2) -> void:
	restart_team = team
	banner_text = what
	ball = at
	ball_vel = Vector2.ZERO
	bvz = 0
	bz = 0
	holder = -1
	thrower = -1
	last_touch = team
	bend_time = 0
	set_piece = 180
	sfx.play("whistle")
	var taker := nearest(team)
	var way := attack(team)
	for i in PLAYERS:
		var p := men[i]
		p.vel = Vector2.ZERO
		p.pose = P_RUN
		p.touch = 0
		p.timer = 0
		p.think = 30
		if i == taker:
			p.dir = facing(Vector2(MID_X, MID_Y - way * 80) - at)
			p.pos = at - vec(p.dir) * 10
		elif p.team != team and ball_dist(p) < 70:
			p.pos.y += 78 if p.pos.y < MID_Y else -78
	if team < humans: controlled[team] = taker
	if what == "THROW IN":
		# on the line, ball in both hands above the head
		var p := men[taker]
		var left := at.x < MID_X
		p.pos = Vector2(LEFT - 1 if left else RIGHT + 1, at.y)
		p.dir = 2 if left else 6
		thrower = taker
		throw_wait = 0
		holder = taker
		charge = [0, 0]
		ball_physics()
	set_state(ST_SET)

func rules() -> void:
	if holder >= 0: return
	var x := ball.x
	var y := ball.y
	if y < TOP or y > BOTTOM:
		var top_end := y < TOP
		var attacker := 0 if (attack(0) > 0) == top_end else 1
		if absf(x - MID_X) < GOAL_HALF and bz < 24:
			score[attacker] += 1
			restart_team = attacker ^ 1
			sfx.play("goal")
			set_state(ST_GOAL)
		elif last_touch == attacker:
			restart("GOAL KICK", attacker ^ 1, Vector2(MID_X + (-55 if x < MID_X else 55), TOP + 36 if top_end else BOTTOM - 36))
		else:
			restart("CORNER", attacker, Vector2(LEFT + 3 if x < MID_X else RIGHT - 3, TOP + 3 if top_end else BOTTOM - 3))
	elif x < LEFT or x > RIGHT:
		restart("THROW IN", last_touch ^ 1, Vector2(LEFT + 3 if x < LEFT else RIGHT - 3, clampf(y, TOP + 8, BOTTOM - 8)))

func play() -> void:
	var chaser := [-1, -1]
	for t in 2:
		var best := nearest(t)
		chaser[t] = best
		if t < humans:
			var now: int = controlled[t]
			# change player only when another is clearly better placed
			if now < 0 or (men[now].pose == P_RUN and charge[t] == 0 and ball_dist(men[now]) > ball_dist(men[best]) + 24):
				controlled[t] = best
		else:
			controlled[t] = -1
		if thrower >= 0 and t < humans and men[thrower].team == t:
			controlled[t] = thrower
	for i in PLAYERS:
		var p := men[i]
		if i == thrower:
			take_throw(p)
			continue
		if p.pose == P_RUN:
			if p.role == 0: keeper(p, i)
			elif controlled[p.team] == i: human(p, p.team)
			else: computer(p, chaser[p.team] == i and p.team >= humans and holder < 0 and (set_piece == 0 or p.team == last_touch))
		move_player(p)
		touch_ball(p, i)
	ball_physics()
	if set_piece > 0: set_piece -= 1
	rules()
	if state != ST_PLAY: return
	clock_frames += 1
	if clock_frames >= 60:
		clock_frames = 0
		clock_sec += 1
		if clock_sec >= HALF_SECONDS:
			sfx.play("whistle")
			if half == 0:
				banner_text = "HALF TIME"
				set_state(ST_HALF)
			else:
				banner_text = "FULL TIME - A DRAW" if score[0] == score[1] else "FULL TIME"
				set_state(ST_FULL)

# ------------------------------------------------------------------ coins, input and loop
func insert_coin() -> void:
	coins += 1
	if coins >= cabinet.coins_per_credit:
		coins = 0
		credits = mini(credits + 1, 99)
	sfx.play("coin")
	if humans == 0 and state != ST_TITLE: title() # leave the demonstration

# one credit for each player
func try_start(count: int) -> bool:
	if not cabinet.free_play:
		if credits < count: return false
		credits -= count
	start_match(count)
	return true

func _physics_process(_delta: float) -> void:
	if Cabinet.wants_quit():
		get_tree().quit()
		return
	for i in 2:
		var now := cabinet.read_pad(i)
		pressed[i] = now & ~pad[i]
		pad[i] = now
		if pressed[i] & BTN_COIN: insert_coin()
	var either: int = pressed[0] | pressed[1]
	state_time += 1
	match state:
		ST_TITLE:
			for s in 2:
				if pressed[s] & (BTN_LEFT | BTN_RIGHT):
					var step: int = 1 if pressed[s] & BTN_RIGHT else Teams.LIST.size() - 1
					pick[s] = (pick[s] + step) % Teams.LIST.size()
					if pick[s] == pick[s ^ 1]: pick[s] = (pick[s] + step) % Teams.LIST.size()
					dress()
					state_time = 0
			if pressed[0] & BTN_START and try_start(1): pass
			elif pressed[1] & BTN_START and try_start(2): pass
			elif state_time > 900 and credits == 0: start_match(0) # demonstration
		ST_SET:
			if state_time > 60: set_state(ST_PLAY)
		ST_PLAY:
			if humans > 0 and either & BTN_START:
				banner_text = "PAUSE"
				set_state(ST_PAUSE)
			elif humans == 0 and either & BTN_START: title()
			else: play()
		ST_PAUSE:
			if either & BTN_START: set_state(ST_PLAY)
		ST_GOAL:
			ball_physics()
			# the net stops the ball
			ball = ball.clamp(Vector2(MID_X - GOAL_HALF + 3, TOP - 16), Vector2(MID_X + GOAL_HALF - 3, BOTTOM + 16))
			for p in men:
				p.vel = Vector2.ZERO
				p.anim = 0
			if state_time > 150:
				kick_off(restart_team)
				banner_text = "KICK OFF"
				sfx.play("whistle")
				set_state(ST_SET)
		ST_HALF:
			if state_time > 200:
				half = 1
				clock_sec = 0
				clock_frames = 0
				kick_off(1)
				banner_text = "SECOND HALF"
				sfx.play("whistle")
				set_state(ST_SET)
		ST_FULL:
			if state_time > 400 or (state_time > 90 and either & BTN_START): title()
	# camera: two soft steps, as on the Mega Drive but without whole pixels
	var target := (ball + ball_vel * 18 - VIEW / 2).clamp(Vector2.ZERO, PITCH_SIZE - VIEW)
	aim += (target - aim) / 8.0
	cam += ((aim - cam) / 8.0).clamp(Vector2(-8, -8), Vector2(8, 8))
	world.position = -cam.round()
	world.queue_redraw()
	hud.queue_redraw()

# ------------------------------------------------------------------ drawing
func frame_of(p: Man, i: int) -> Vector2i: # column, row in the player sheet
	if p.pose == P_SLIDE: return Vector2i(p.dir, 8)
	if p.pose == P_DIVE: return Vector2i(p.dir, 10)
	if i == thrower or p.pose == P_THROW: return Vector2i(7, p.dir)
	if p.pose == P_DOWN: return Vector2i(0, 9)
	if state == ST_GOAL and p.team != restart_team: return Vector2i(1 + ((state_time >> 3) & 1), 9)
	if p.pose == P_KICK: return Vector2i(5, p.dir)
	if p.pose == P_HEAD: return Vector2i(6, p.dir)
	if holder != i and p.vel != Vector2.ZERO and state == ST_PLAY: return Vector2i((p.anim >> 2) & 3, p.dir)
	return Vector2i(4, p.dir)

func _draw_world() -> void:
	world.draw_texture(pitch_art, Vector2.ZERO)
	var order := [[ball.y + 4, -1]]
	for i in PLAYERS:
		order.append([men[i].pos.y, i])
	order.sort_custom(func(a, b): return a[0] < b[0])
	var at := ball.round()
	# shadows under everyone
	for p in men:
		world.draw_rect(Rect2(p.pos.round() + Vector2(-2, 0), Vector2(7, 2)), Color(0, 0, 0, 0.28))
	world.draw_texture_rect_region(ball_art, Rect2(at + Vector2(-2, -3), Vector2(8, 8)), Rect2(16, 0, 8, 8))
	for entry in order:
		var i: int = entry[1]
		if i < 0:
			world.draw_texture_rect_region(ball_art, Rect2(at + Vector2(-4, -5 - roundf(bz)), Vector2(8, 8)),
				Rect2(((spin >> 2) & 1) * 8, 0, 8, 8))
			continue
		var p := men[i]
		var cell := frame_of(p, i) * 16
		var sheet: Texture2D = sheets[p.team if p.role > 0 else 2][(i * 7) % 3]
		world.draw_texture_rect_region(sheet, Rect2(p.pos.round() + Vector2(-8, -13), Vector2(16, 16)), Rect2(cell, Vector2i(16, 16)))
	if state != ST_TITLE:
		for t in 2:
			if controlled[t] >= 0:
				world.draw_texture_rect_region(marker_art, Rect2(men[controlled[t]].pos.round() + Vector2(-4, -20), Vector2(8, 8)),
					Rect2(t * 8, 0, 8, 8))

func credit_text() -> String:
	return "FREE PLAY" if cabinet.free_play else "CREDITS %d" % credits

func swatch(x: int, y: int, kit: Dictionary) -> void:
	hud.draw_rect(Rect2(x, y, 7, 7), kit.shirt)
	hud.draw_rect(Rect2(x + 3, y, 2, 7), kit.stripe)

func _draw_title() -> void:
	hud.draw_rect(Rect2(0, 0, 240, 320), Color(0.02, 0.03, 0.08, 0.82))
	PixelFont.draw(hud, "SUNDAY", 120, 22, YELLOW, 4)
	PixelFont.draw(hud, "ELEVENS", 120, 54, YELLOW, 4)
	PixelFont.draw(hud, "ELEVEN A SIDE", 120, 92)
	for s in 2:
		var cx := 60 + s * 120
		PixelFont.draw(hud, "PLAYER %d" % (s + 1), cx, 118, YELLOW)
		var cell := Rect2(((state_time >> 3) & 3) * 16, (3 if s == 0 else 5) * 16, 16, 16)
		hud.draw_texture_rect_region(sheets[s][0], Rect2(cx - 40, 130, 80, 80), cell)
		PixelFont.draw(hud, "< %s >" % Teams.LIST[pick[s]][0], cx, 212)
		PixelFont.draw(hud, Teams.LIST[pick[s]][1], cx, 224, SOFT)
	PixelFont.draw(hud, "VS", 120, 164, YELLOW, 2)
	var ready := cabinet.free_play or credits > 0
	if (state_time >> 5) % 2 == 0:
		PixelFont.draw(hud, "PRESS START" if ready else "INSERT COIN", 120, 250, Color.WHITE, 2)
	PixelFont.draw(hud, "START 1: ONE PLAYER", 120, 274, SOFT)
	PixelFont.draw(hud, "START 2: TWO PLAYERS", 120, 286, SOFT)
	PixelFont.draw(hud, "TAP: PASS  HOLD: SHOOT", 120, 298, SOFT)
	PixelFont.draw(hud, credit_text(), 120, 309, YELLOW)

func _draw_hud() -> void:
	if state == ST_TITLE:
		_draw_title()
	else:
		hud.draw_rect(Rect2(16, 12, 208, 13), Color(0.03, 0.04, 0.1, 0.8))
		swatch(19, 15, kits[0])
		swatch(214, 15, kits[1])
		PixelFont.draw(hud, Teams.LIST[pick[0]][0], 62, 15)
		PixelFont.draw(hud, Teams.LIST[pick[1]][0], 178, 15)
		PixelFont.draw(hud, "%d - %d" % [score[0], score[1]], 120, 15, YELLOW)
		var left := HALF_SECONDS - clock_sec
		PixelFont.draw(hud, "%d:%02d  H%d" % [left / 60, left % 60, half + 1], 120, 28)
		if state == ST_GOAL:
			PixelFont.draw(hud, "GOAL!", 120, 100, YELLOW, 5)
		elif state != ST_PLAY:
			PixelFont.draw(hud, banner_text, 120, 60, YELLOW, 2)
		if humans == 0:
			if (state_time >> 5) % 2 == 0:
				PixelFont.draw(hud, "DEMO - INSERT COIN" if not cabinet.free_play else "DEMO - PRESS START", 120, 295)
		PixelFont.draw(hud, credit_text(), 224 - PixelFont.width(credit_text()), 309, SOFT, 1, false)
	if cabinet.safe_area:
		hud.draw_rect(Rect2(16.5, 12.5, 207, 295), Color.RED, false, 1.0)
