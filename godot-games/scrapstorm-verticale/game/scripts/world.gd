extends Node2D
## Il campo di gioco: sfondo, navi, nemici, colpi, rottami, boss, esplosioni e luci.
## mode 0 = solo sfondo, 1 = demo con giocatori automatici, 2 = partita vera.
##
## Le fasi seguono un ciclo di 4 che si ripete, ogni volta piu' difficile:
##   0 FORMAZIONE   droni schierati che scendono in picchiata
##   1 ONDATE       gruppi di droni che entrano lungo traiettorie curve
##   2 PIOGGIA      blocchi di rottame che si spezzano, piu' una fila di droni
##   3 LA GRU       boss con nucleo, braccio magnetico che ruba i moduli e colpi a ventaglio

const W := 240
const H := 320
const CX := 120          # centro orizzontale
const DY := 40           # spostamento verticale dei testi centrali rispetto a 320x240
# Tipi di nemico: 0 pinza, 1 lattina, 2 elica, 3 lattina corazzata, 4 elica kamikaze
const PTS := [200, 100, 300, 250, 150]
const HP := [1, 1, 1, 2, 1]
const STAR_SPEED := [0.15, 0.35, 0.7]
const STAGE_NAMES := ["FORMAZIONE", "ONDATE", "PIOGGIA DI ROTTAMI", "LA GRU"]
# Area delle navi dentro i margini sicuri del CRT (16 px ai lati, 12 sopra e sotto),
# lasciando libera la riga dell'HUD in basso. XMIN/XMAX tengono dentro anche i moduli laterali.
const YMIN := 226.0
const YMAX := 288.0
const XMIN := 29.0
const XMAX := 211.0
const FORM_Y := 46.0     # prima riga della formazione, sotto i punteggi
const BOSS_Y := 62.0
const SKY_TOP := Color("#170b2c")
const SKY_BOTTOM := Color("#0c1838")

var mode := 0
var autopilot := false   # solo per i test: i giocatori si muovono da soli anche in partita
var t := 0
var stage := 1
var kind := 0            # tipo della fase attuale (0-3)
var cycle := 0           # quante volte e' gia' stato completato il ciclo di 4 fasi
var df := 1.0            # fattore di difficolta' dalle impostazioni
var pl: Array = []
var foes: Array = []
var shots: Array = []
var bombs: Array = []
var scraps: Array = []
var rocks: Array = []
var flyers: Array = []   # moduli rubati dalla Gru, in volo verso il braccio
var booms: Array = []
var parts: Array = []
var stars: Array = []
var debris: Array = []
var lights: Array = []
var msgs: Array = []
var boss = null
var waves: Array = []
var wave_i := 0
var wave_total := 0
var wave_gap := 0
var rain_t := 0
var shake := 0.0
var banner := 0
var clear_t := 0
var weld_t := 0
var weld_cd := 0
var weld_x := 0.0
var rng := RandomNumberGenerator.new()
var glow_layer := Node2D.new()


func _ready() -> void:
	rng.seed = 7
	for i in 90:
		stars.append({"x": rng.randf() * W, "y": rng.randf() * H, "z": i % 3})
	for i in 6:
		debris.append({"x": rng.randf() * W, "y": rng.randf() * H, "v": 0.15 + rng.randf() * 0.2, "f": i % 2})
	var m := CanvasItemMaterial.new()
	m.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	glow_layer.material = m
	glow_layer.draw.connect(_draw_lights)
	add_child(glow_layer)
	pl = [_new_player(0), _new_player(1)]
	for p in pl:
		p["joined"] = false
		p["out"] = true
		p["alive"] = false


func _new_player(id: int) -> Dictionary:
	return {"id": id, "x": 80.0 + id * 80.0, "y": YMAX, "mods": 0, "cd": 0, "score": 0,
		"lives": Store.lives, "alive": true, "dead_t": 0, "inv": 120, "joined": true,
		"out": false, "weld_p": 0, "mag": false, "steal": 0}


func background_only() -> void:
	mode = 0
	_clear_field()
	parts.clear()


func _clear_field() -> void:
	foes.clear(); shots.clear(); bombs.clear(); scraps.clear(); rocks.clear(); flyers.clear()
	booms.clear(); msgs.clear(); waves.clear()
	boss = null
	weld_t = 0


func start(m: int, nplayers: int, first_stage := 1) -> void:
	mode = m
	pl = [_new_player(0), _new_player(1)]
	if nplayers < 2:
		pl[1]["joined"] = false
		pl[1]["out"] = true
		pl[1]["alive"] = false
	if mode == 1:
		for p in pl:
			p["mods"] = 1
	df = [0.8, 1.0, 1.25][clampi(Store.difficulty, 0, 2)]
	_clear_field()
	parts.clear()
	weld_cd = 0
	stage = maxi(1, first_stage)
	_begin_stage()


func playing(id: int) -> bool:
	return pl[id]["joined"] and not pl[id]["out"]


## Vero quando in partita nessun giocatore e' piu' in gioco: il campo si ferma e
## main.gd mostra "CONTINUA?".
func all_out() -> bool:
	if mode != 2:
		return false
	for p in pl:
		if p["joined"] and not p["out"]:
			return false
	return true


func boss_active() -> bool:
	return kind == 3 and boss != null


func stage_name() -> String:
	return STAGE_NAMES[kind]


func join(id: int) -> void:
	var p := _new_player(id)
	p["x"] = 50.0 if id == 0 else 190.0
	pl[id] = p
	msgs.append({"text": "GIOCATORE %d PRONTO!" % (id + 1), "y": 140 + DY, "t": 120, "c": "c" if id == 0 else "m"})


func _sfx(n: String) -> void:
	if mode == 2 or Store.demo_sound:
		Sfx.play(n)


func _jingle(n: String) -> void:
	if mode == 2 or Store.demo_sound:
		Music.jingle(n)


# ---------------------------------------------------------------- fasi

func _begin_stage() -> void:
	kind = (stage - 1) % 4
	cycle = int((stage - 1) / 4.0)
	foes.clear(); rocks.clear(); bombs.clear(); waves.clear(); flyers.clear()
	boss = null
	wave_i = 0
	clear_t = 0
	banner = 150
	if mode == 2:
		print("[scrapstorm] fase %d: %s (ciclo %d) | punti %d / %d" % [stage, STAGE_NAMES[kind], cycle + 1,
			pl[0]["score"], pl[1]["score"]])
	match kind:
		0:
			_formation(4)
		1:
			wave_total = mini(5 + cycle, 8)
			wave_gap = 30
		2:
			rain_t = 1500 + cycle * 300
			_formation(1)
		3:
			_spawn_boss()
			_sfx("alarm")


func _foe(k: int, extra: Dictionary) -> Dictionary:
	var f := {"k": k, "on": true, "hp": HP[k], "hit": 0, "dv": 0, "dir": 1.0, "mode": "form",
		"r": 0, "c": 0, "x": 0.0, "y": 0.0, "pt": 0, "path": 0, "side": 1.0, "x0": 0.0,
		"y0": 0.0, "wave": -1, "spd": 1.6}
	f.merge(extra, true)
	return f


func _formation(rows: int) -> void:
	for r in rows:
		for c in 8:
			var k := 0
			if rows == 1:
				k = 3 if cycle >= 1 and c % 2 == 0 else 0
			elif r == 0:
				k = 4 if cycle >= 1 and c % 2 == 1 else 2
			elif r == 1:
				k = 0
			elif r == 2:
				k = 3 if cycle >= 2 else 1
			else:
				k = 3 if cycle >= 1 else 1
			foes.append(_foe(k, {"r": r, "c": c, "x": 36.0 + c * 24, "y": -20.0 - r * 12 - c * 3}))


func _spawn_wave(i: int) -> void:
	var typ := i % 3
	var k: int = [1, 0, 2, 4, 3][(i + cycle) % 5]
	var side := 1.0 if i % 2 == 0 else -1.0
	var n := 6
	waves.append({"n": n, "killed": 0, "left": n})
	var x0 := rng.randf_range(60.0, 180.0)
	if typ == 2:
		x0 = rng.randf_range(45.0, 130.0) if side > 0 else rng.randf_range(110.0, 195.0)
	var y0 := rng.randf_range(64.0, 110.0)
	for j in n:
		foes.append(_foe(k, {"mode": "path", "path": typ, "pt": -j * 12, "side": side, "x0": x0,
			"y0": y0, "wave": waves.size() - 1, "spd": (1.5 + cycle * 0.2) * df, "x": -50.0, "y": -50.0}))


## Posizione lungo la traiettoria di un'ondata, in funzione del tempo pt.
func _path_pos(f: Dictionary) -> Vector2:
	var pt: float = f["pt"]
	var s: float = f["side"]
	var sp: float = f["spd"]
	var x0: float = f["x0"]
	match int(f["path"]):
		0:
			return Vector2((-12.0 if s > 0 else W + 12.0) + s * pt * sp, float(f["y0"]) + sin(pt * 0.05) * 22.0)
		1:
			return Vector2(x0 + sin(pt * 0.035 + s) * 60.0, -12.0 + pt * sp * 0.75)
	var tdesc := 112.0 / sp
	if pt < tdesc:
		return Vector2(x0, -12.0 + pt * sp)
	var tl := pt - tdesc
	var loop_len := TAU * 34.0 / sp
	if tl < loop_len:
		var a := tl / loop_len * TAU
		return Vector2(x0 + s * 34.0 * (1.0 - cos(a)), 100.0 + 34.0 * sin(a))
	var te := tl - loop_len
	return Vector2(x0 + s * te * sp * 1.2, 100.0 + te * sp * 0.8)


func _spawn_rock(sz: int, x: float, y: float, vx: float) -> void:
	rocks.append({"x": x, "y": y, "vx": vx, "vy": (0.5 + rng.randf() * 0.4 + cycle * 0.1) * df,
		"sz": sz, "hp": 3 if sz == 2 else 2, "r": 7.0 if sz == 2 else 4.0, "f": rng.randi() % 2,
		"hit": 0, "dead": false})


func _spawn_boss() -> void:
	var hp := 60.0 + cycle * 25.0
	boss = {"x": 120.0, "y": -40.0, "hp": hp, "hp_max": hp, "claw_hp": 24.0 + cycle * 10.0,
		"claw_on": true, "cable": 0.0, "mag": 0, "fire_t": 150, "aim_t": 200, "hit": 0,
		"claw_hit": 0, "dying": 0}


# ---------------------------------------------------------------- aggiornamento

func tick() -> void:
	t += 1
	for s in stars:
		s["y"] += STAR_SPEED[s["z"]]
		if s["y"] > H:
			s["y"] = 0.0
			s["x"] = rng.randf() * W
	for d in debris:
		d["y"] += d["v"]
		if d["y"] > H + 10:
			d["y"] = -10.0
			d["x"] = rng.randf() * W
	for p in parts:
		p["x"] += p["vx"]; p["y"] += p["vy"]; p["vy"] += 0.04; p["l"] -= 1
	parts = parts.filter(func(p): return p["l"] > 0)
	for m in msgs:
		m["t"] -= 1
	msgs = msgs.filter(func(m): return m["t"] > 0)
	for e in booms:
		e["a"] += 1
	booms = booms.filter(func(e): return e["a"] < 24)
	shake *= 0.85
	if mode > 0 and not all_out():
		_game()
	if Store.effects and shake > 0.3:
		position = Vector2(roundf((rng.randf() - 0.5) * shake), roundf((rng.randf() - 0.5) * shake))
	else:
		position = Vector2.ZERO
	queue_redraw()
	glow_layer.queue_redraw()


func _game() -> void:
	if banner > 0:
		banner -= 1
	if weld_cd > 0:
		weld_cd -= 1
	_update_foes()
	match kind:
		1:
			_update_waves()
		2:
			_update_rain()
		3:
			if boss != null:
				_update_boss()
	_update_players()
	_weld()
	_update_scraps()
	_update_rocks()
	_update_shots()
	_update_bombs()
	_update_flyers()
	_check_clear()


func _update_foes() -> void:
	var sw := sin(t * 0.025) * 18.0
	var speed := (1.15 + cycle * 0.25 + stage * 0.03) * df
	for f in foes:
		if not f["on"]:
			continue
		if f["hit"] > 0:
			f["hit"] -= 1
		if f["mode"] == "path":
			f["pt"] += 1
			if f["pt"] < 0:
				continue
			var pos := _path_pos(f)
			f["x"] = pos.x
			f["y"] = pos.y
			if _visible(f) and f["y"] < 160 + 2 * DY and rng.randf() < (0.004 + cycle * 0.001) * df:
				_bomb(f["x"], f["y"] + 5, 0.0, (1.6 + cycle * 0.2) * df)
			if f["pt"] > 30 and (pos.x < -30 or pos.x > W + 30 or pos.y > H + 16):
				f["on"] = false
				if f["wave"] >= 0:
					waves[f["wave"]]["left"] -= 1
			continue
		if f["dv"] > 0:
			f["dv"] += 1
			var tp = _nearest(f["x"])
			if f["k"] == 4:
				# kamikaze: punta dritto alla nave piu' vicina
				if tp != null:
					f["x"] += clampf(tp["x"] - f["x"], -1.5, 1.5)
				f["y"] += speed * 1.6
			else:
				f["x"] += sin(f["dv"] * 0.06) * 1.6 * f["dir"]
				if tp != null:
					f["x"] += signf(tp["x"] - f["x"]) * 0.35
				f["y"] += speed
				if f["dv"] % 40 == 20 and f["y"] < 180 + 2 * DY:
					_bomb(f["x"], f["y"] + 5, 0.0, (1.6 + cycle * 0.25 + stage * 0.03) * df)
			if f["y"] > H + 10:
				f["dv"] = 0
				f["y"] = -12.0
		else:
			f["x"] += (36.0 + f["c"] * 24 + sw - f["x"]) * 0.08
			f["y"] += (FORM_Y + f["r"] * 18 - f["y"]) * 0.08
	var every: int = maxi(20, int((72 - stage * 3 - cycle * 6) / df))
	if banner == 0 and t % every == 0:
		var cand := foes.filter(func(f): return f["on"] and f["mode"] == "form" and f["dv"] == 0 and f["y"] > 20)
		if cand.size() > 0:
			var f = cand[rng.randi() % cand.size()]
			f["dv"] = 1
			f["dir"] = 1.0 if f["x"] < CX else -1.0
			_sfx("dive")
	# collisione dei nemici in picchiata o in volo con le navi
	for f in foes:
		if f["on"] and (f["dv"] > 0 or (f["mode"] == "path" and f["pt"] >= 0)):
			for p in pl:
				if p["joined"] and p["alive"] and p["inv"] == 0 and absf(p["x"] - f["x"]) < 9 and absf(p["y"] - f["y"]) < 8:
					_kill_foe(f, p["id"])
					_hit(p)
					break


func _update_waves() -> void:
	if banner > 0 or wave_i >= wave_total:
		return
	if waves.is_empty() or waves[-1]["left"] <= 0:
		wave_gap -= 1
		if wave_gap <= 0:
			_spawn_wave(wave_i)
			wave_i += 1
			wave_gap = 50


func _update_rain() -> void:
	if banner > 0 or rain_t <= 0:
		return
	rain_t -= 1
	if t % maxi(22, int((56 - cycle * 8) / df)) == 0:
		_spawn_rock(2, rng.randf_range(30.0, W - 30.0), -14.0, rng.randf_range(-0.35, 0.35))


func _update_rocks() -> void:
	for r in rocks:
		r["x"] += r["vx"]
		r["y"] += r["vy"]
		if r["hit"] > 0:
			r["hit"] -= 1
		if r["x"] < 18 or r["x"] > W - 18:
			r["vx"] = -r["vx"]
		if r["y"] > H + 16:
			r["dead"] = true
			continue
		for p in pl:
			if p["joined"] and p["alive"] and p["inv"] == 0 and absf(p["x"] - r["x"]) < r["r"] + 5 and absf(p["y"] - r["y"]) < r["r"] + 4:
				r["dead"] = true
				_rock_dust(r)
				_hit(p)
				break
	rocks = rocks.filter(func(r): return not r["dead"])


func _update_players() -> void:
	for p in pl:
		if not p["joined"] or p["out"]:
			continue
		if not p["alive"]:
			p["dead_t"] -= 1
			if p["dead_t"] <= 0:
				p["alive"] = true
				p["x"] = CX + (p["id"] * 2 - 1) * 40.0
				p["y"] = YMAX
				p["inv"] = 150
				p["mods"] = 0
			continue
		var c: Dictionary = _ai(p) if mode == 1 or autopilot else _read_input(p)
		p["x"] = clampf(p["x"] + c["dx"] * 1.7, XMIN, XMAX)
		p["y"] = clampf(p["y"] + c["dy"] * 1.2, YMIN, YMAX)
		if p["inv"] > 0:
			p["inv"] -= 1
		p["cd"] -= 1
		if c["fire"] and p["cd"] <= 0:
			p["cd"] = 11
			shots.append({"x": p["x"], "y": p["y"] - 10, "p": p["id"], "dead": false})
			if p["mods"] > 0:
				shots.append({"x": p["x"] - 10, "y": p["y"] - 4, "p": p["id"], "dead": false})
			if p["mods"] > 1:
				shots.append({"x": p["x"] + 10, "y": p["y"] - 4, "p": p["id"], "dead": false})
			_sfx("shot")
		p["mag"] = c["magnet"]
		if c["weld"]:
			p["weld_p"] = 10
		elif p["weld_p"] > 0:
			p["weld_p"] -= 1
	if mode == 1:
		var dx: float = pl[1]["x"] - pl[0]["x"]
		if absf(dx) < 22:
			var k := (22 - absf(dx)) / 2.0 * (-1.0 if dx < 0 else 1.0)
			pl[0]["x"] -= k
			pl[1]["x"] += k


func _update_scraps() -> void:
	for q in scraps:
		q["y"] += 0.7
		q["rt"] += 1
		q["mag"] = -1
		for p in pl:
			if not (p["joined"] and p["alive"]):
				continue
			var d: float = p["x"] - q["x"]
			if p["mag"] and absf(d) < 60 and q["y"] > 100 + 2 * DY and q["y"] < p["y"] + 4:
				q["x"] += signf(d) * 1.1
				q["y"] += 0.5
				q["mag"] = p["id"]
			if absf(d) < 9 and absf(p["y"] - q["y"]) < 9 and not q["dead"]:
				q["dead"] = true
				p["mods"] = mini(2, p["mods"] + 1)
				p["score"] += 50
				_pop(q["x"], q["y"], "y", 8)
				_sfx("pick")
		if q["y"] > H + 8:
			q["dead"] = true
	scraps = scraps.filter(func(q): return not q["dead"])


func _update_shots() -> void:
	for s in shots:
		s["y"] -= 4.5
		if s["y"] < -6:
			s["dead"] = true
			continue
		for f in foes:
			if f["on"] and _visible(f) and absf(f["x"] - s["x"]) < 6 and absf(f["y"] - s["y"]) < 5:
				s["dead"] = true
				_damage_foe(f, s["p"])
				break
		if s["dead"]:
			continue
		for r in rocks:
			if not r["dead"] and absf(r["x"] - s["x"]) < r["r"] + 1 and absf(r["y"] - s["y"]) < r["r"] + 2:
				s["dead"] = true
				r["hp"] -= 1
				r["hit"] = 4
				if r["hp"] <= 0:
					_break_rock(r, s["p"])
				else:
					_pop(s["x"], s["y"], "s", 2)
				break
		if not s["dead"] and boss != null and _shot_boss(s):
			s["dead"] = true
	shots = shots.filter(func(s): return not s["dead"])


func _update_bombs() -> void:
	for b in bombs:
		b["x"] += b["vx"]
		b["y"] += b["vy"]
		for p in pl:
			if not b["dead"] and p["joined"] and p["alive"] and absf(p["x"] - b["x"]) < 6 and absf(p["y"] - b["y"]) < 6:
				b["dead"] = true
				_hit(p)
		if b["y"] > H + 4 or b["x"] < -6 or b["x"] > W + 6:
			b["dead"] = true
	bombs = bombs.filter(func(b): return not b["dead"])


func _bomb(x: float, y: float, vx: float, vy: float, big := false) -> void:
	bombs.append({"x": x, "y": y, "vx": vx, "vy": vy, "big": big, "dead": false})


func _check_clear() -> void:
	var done := false
	match kind:
		0:
			done = not _any_foes()
		1:
			done = wave_i >= wave_total and not _any_foes()
		2:
			done = rain_t <= 0 and rocks.is_empty() and not _any_foes()
		3:
			done = boss == null
	if not done or banner > 0:
		return
	clear_t += 1
	if clear_t == 1:
		msgs.append({"text": "FASE COMPLETATA", "y": 110 + DY, "t": 120, "c": "y"})
		_jingle("clear")
	if clear_t > 150:
		stage += 1
		_begin_stage()


func _any_foes() -> bool:
	for f in foes:
		if f["on"]:
			return true
	return false


func _visible(f: Dictionary) -> bool:
	if f["mode"] != "path":
		return true
	return f["pt"] >= 0 and f["x"] > -6 and f["x"] < W + 6 and f["y"] > -6


# ---------------------------------------------------------------- la Gru

func _update_boss() -> void:
	var b: Dictionary = boss
	if b["hit"] > 0:
		b["hit"] -= 1
	if b["claw_hit"] > 0:
		b["claw_hit"] -= 1
	if b["dying"] > 0:
		b["dying"] += 1
		if b["dying"] % 8 == 0:
			_boom(b["x"] + rng.randf_range(-22.0, 22.0), b["y"] + rng.randf_range(-8.0, 8.0), false)
		if b["dying"] >= 120:
			_boom(b["x"], b["y"], true)
			_boom(b["x"] - 16, b["y"] + 4, true)
			_boom(b["x"] + 16, b["y"] - 2, true)
			var bonus := 5000 * (cycle + 1)
			for p in pl:
				if p["joined"] and not p["out"]:
					p["score"] += bonus
			msgs.append({"text": "GRU ABBATTUTA! +%d" % bonus, "y": 96 + DY, "t": 150, "c": "y"})
			boss = null
		return
	b["y"] = lerpf(b["y"], BOSS_Y, 0.03)
	b["x"] = CX + sin(t * 0.012) * 70.0
	if banner > 0:
		return
	b["fire_t"] -= 1
	if b["fire_t"] <= 0:
		b["fire_t"] = int(maxf(50.0, (115.0 - cycle * 12.0) / df))
		var n := 5 if cycle == 0 else 7
		for i in n:
			var a := PI / 2.0 + (i - (n - 1) / 2.0) * 0.22
			_bomb(b["x"], b["y"] + 8, cos(a) * 1.5 * df, sin(a) * 1.5 * df, true)
		_sfx("bossfire")
	if not b["claw_on"]:
		# senza braccio la Gru si arrabbia: colpi mirati
		b["aim_t"] -= 1
		if b["aim_t"] <= 0:
			b["aim_t"] = 45
			var tp = _nearest(b["x"])
			if tp != null:
				var d := Vector2(tp["x"] - b["x"], tp["y"] - b["y"]).normalized() * 2.0 * df
				_bomb(b["x"], b["y"] + 6, d.x, d.y, true)
		return
	# braccio magnetico: attesa, discesa, attrazione, risalita
	b["mag"] += 1
	var m: int = b["mag"]
	if m < 240:
		b["cable"] = 0.0
	elif m < 300:
		b["cable"] = (m - 240) / 60.0 * 70.0
		if m == 241:
			_sfx("alarm")
	elif m < 450:
		b["cable"] = 70.0
		_boss_pull(b)
	elif m < 510:
		b["cable"] = (510 - m) / 60.0 * 70.0
	else:
		b["mag"] = 0
		for p in pl:
			p["steal"] = 0


func boss_pulling() -> bool:
	return boss != null and boss["claw_on"] and boss["dying"] == 0 and boss["mag"] >= 300 and boss["mag"] < 450


func claw_pos() -> Vector2:
	return Vector2(boss["x"], boss["y"] + 12 + boss["cable"])


## Il magnete della Gru attira le navi sotto di se' e, se le tiene abbastanza, stacca un modulo.
func _boss_pull(b: Dictionary) -> void:
	var cp := claw_pos()
	for p in pl:
		if not (p["joined"] and p["alive"]):
			continue
		if absf(p["x"] - cp.x) < 18:
			p["x"] += signf(cp.x - p["x"]) * 0.45
			if p["mods"] > 0:
				p["steal"] += 1
				if p["steal"] >= 50:
					p["steal"] = 0
					p["mods"] -= 1
					flyers.append({"x": p["x"], "y": p["y"], "t": 0})
					_sfx("steal")
		else:
			p["steal"] = 0


func _update_flyers() -> void:
	for f in flyers:
		f["t"] += 1
		if boss == null:
			f["t"] = 99
			continue
		var cp := claw_pos()
		f["x"] = lerpf(f["x"], cp.x, 0.08)
		f["y"] = lerpf(f["y"], cp.y + 4, 0.08)
		if f["t"] >= 40:
			boss["hp"] = minf(boss["hp_max"], boss["hp"] + 4.0)
			_pop(cp.x, cp.y + 4, "m", 6)
	flyers = flyers.filter(func(f): return f["t"] < 40)


func _shot_boss(s: Dictionary) -> bool:
	var b: Dictionary = boss
	if b["dying"] > 0:
		return false
	var bx: float = b["x"]
	var by: float = b["y"]
	if b["claw_on"]:
		var cp := claw_pos()
		if absf(s["x"] - cp.x) < 6 and absf(s["y"] - (cp.y + 4)) < 5:
			b["claw_hp"] -= 1
			b["claw_hit"] = 4
			_pop(s["x"], s["y"], "o", 2)
			if b["claw_hp"] <= 0:
				_claw_down(s["p"])
			return true
	if absf(s["x"] - bx) < 6 and absf(s["y"] - by) < 6:
		_boss_damage(1.0, s["p"])
		return true
	if absf(s["x"] - bx) < 24 and absf(s["y"] - by) < 9:
		_pop(s["x"], s["y"], "s", 2)
		_sfx("ping")
		return true
	return false


func _boss_damage(amount: float, who: int) -> void:
	var b: Dictionary = boss
	b["hp"] -= amount
	b["hit"] = 4
	_pts(who, 10)
	if b["hp"] <= 0 and b["dying"] == 0:
		b["dying"] = 1
		b["claw_on"] = false
		_sfx("bigboom")
		shake = 6.0


func _claw_down(who: int) -> void:
	var cp := claw_pos()
	boss["claw_on"] = false
	_boom(cp.x, cp.y + 4, true)
	_pts(who, 1000)
	msgs.append({"text": "BRACCIO DISTRUTTO +1000", "y": 140 + DY, "t": 120, "c": "o"})
	for p in pl:
		p["steal"] = 0


# ---------------------------------------------------------------- saldatura

func weld_ready() -> bool:
	var a = pl[0]
	var b = pl[1]
	return weld_cd == 0 and weld_t == 0 and a["joined"] and b["joined"] and a["alive"] and b["alive"]


func _weld() -> void:
	var a = pl[0]
	var b = pl[1]
	if weld_t > 0:
		weld_t -= 1
		if a["alive"] and b["alive"]:
			weld_x = (a["x"] + b["x"]) / 2.0
		var top := minf(a["y"], b["y"]) - 8
		for f in foes:
			if f["on"] and _visible(f) and absf(f["x"] - weld_x) < 10 and f["y"] < top:
				_kill_foe(f, -1)
		for r in rocks:
			if not r["dead"] and absf(r["x"] - weld_x) < 10 + r["r"] and r["y"] < top:
				_break_rock(r, -1)
		for bb in bombs:
			if absf(bb["x"] - weld_x) < 10:
				bb["dead"] = true
		if boss != null and boss["dying"] == 0:
			if boss["claw_on"] and absf(claw_pos().x - weld_x) < 12:
				boss["claw_hp"] -= 0.5
				boss["claw_hit"] = 2
				if boss["claw_hp"] <= 0:
					_claw_down(-1)
			if absf(boss["x"] - weld_x) < 12:
				_boss_damage(0.5, -1)
		if t % 3 == 0:
			_pop(weld_x, top, "w", 2)
	elif weld_ready() and absf(a["x"] - b["x"]) < 36 and a["weld_p"] > 0 and b["weld_p"] > 0:
		weld_t = 70
		weld_cd = 720
		weld_x = (a["x"] + b["x"]) / 2.0
		shake += 3.0
		_sfx("weld")


# ---------------------------------------------------------------- colpi e danni

func _nearest(x: float):
	var best = null
	for p in pl:
		if p["joined"] and p["alive"] and (best == null or absf(p["x"] - x) < absf(best["x"] - x)):
			best = p
	return best


func _pts(who: int, n: int) -> void:
	if who >= 0:
		pl[who]["score"] += n
	else:
		for p in pl:
			if p["joined"] and p["alive"]:
				p["score"] += n / 2


func _damage_foe(f: Dictionary, who: int) -> void:
	f["hp"] -= 1
	if f["hp"] > 0:
		f["hit"] = 8
		_pop(f["x"], f["y"], "s", 4)
		_sfx("ping")
		return
	_kill_foe(f, who)


func _kill_foe(f: Dictionary, who: int) -> void:
	f["on"] = false
	_pts(who, PTS[f["k"]])
	_boom(f["x"], f["y"], false)
	var chance := 0.35 if f["mode"] == "form" else 0.25
	if rng.randf() < chance:
		scraps.append({"x": f["x"], "y": f["y"], "rt": 0, "mag": -1, "dead": false})
	if f["wave"] >= 0:
		var w: Dictionary = waves[f["wave"]]
		w["killed"] += 1
		w["left"] -= 1
		if w["killed"] == w["n"]:
			_pts(who, 1000)
			msgs.append({"text": "ONDATA COMPLETA +1000", "y": 130 + DY, "t": 90, "c": "c"})
			_sfx("pick")


func _break_rock(r: Dictionary, who: int) -> void:
	r["dead"] = true
	_rock_dust(r)
	if r["sz"] == 2:
		_pts(who, 50)
		_spawn_rock(1, r["x"] - 3, r["y"], -0.6)
		_spawn_rock(1, r["x"] + 3, r["y"], 0.6)
	else:
		_pts(who, 100)
		if rng.randf() < 0.7:
			scraps.append({"x": r["x"], "y": r["y"], "rt": 0, "mag": -1, "dead": false})
	_sfx("boom")


func _rock_dust(r: Dictionary) -> void:
	var cols := ["d", "n", "s", "l"]
	var n: int = 10 if r["sz"] == 2 else 6
	for i in n:
		var a := rng.randf() * TAU
		parts.append({"x": r["x"], "y": r["y"], "vx": cos(a) * 1.1, "vy": sin(a) * 1.1 - 0.3, "l": 30, "c": cols[i % 4]})
	shake = minf(6.0, shake + 1.5)


func _hit(p: Dictionary) -> void:
	if p["inv"] > 0:
		return
	if p["mods"] > 0:
		p["mods"] -= 1
		p["inv"] = 60
		_pop(p["x"], p["y"], "s", 12)
		shake += 2.0
		_sfx("hit")
		return
	if mode == 1:
		p["inv"] = 60
		return
	_boom(p["x"], p["y"], true)
	p["alive"] = false
	p["lives"] -= 1
	p["dead_t"] = 150
	if p["lives"] <= 0:
		p["out"] = true
		msgs.append({"text": "GIOCATORE %d  GAME OVER" % (p["id"] + 1), "y": 150 + DY, "t": 150, "c": "r"})


func _boom(x: float, y: float, big: bool) -> void:
	booms.append({"x": x, "y": y, "a": 0, "big": big})
	var cols := ["y", "o", "r", "w"]
	for i in (30 if big else 14):
		var a := rng.randf() * TAU
		var v := 0.6 + rng.randf() * (2.4 if big else 1.6)
		parts.append({"x": x, "y": y, "vx": cos(a) * v, "vy": sin(a) * v - 0.6, "l": 24 + rng.randi() % 20, "c": cols[i % 4]})
	for i in 4:
		parts.append({"x": x, "y": y, "vx": (rng.randf() - 0.5) * 1.4, "vy": -rng.randf() * 1.2, "l": 50, "c": "s"})
	shake = minf(6.0, shake + (4.0 if big else 2.5))
	_sfx("bigboom" if big else "boom")


func _pop(x: float, y: float, c: String, n: int) -> void:
	for i in n:
		var a := rng.randf() * TAU
		parts.append({"x": x, "y": y, "vx": cos(a) * 1.2, "vy": sin(a) * 1.2, "l": 18, "c": c})


# ---------------------------------------------------------------- comandi

func _read_input(p: Dictionary) -> Dictionary:
	var pre: String = "p%d_" % (p["id"] + 1)
	var dx := 0
	var dy := 0
	if Input.is_action_pressed(pre + "left"):
		dx -= 1
	if Input.is_action_pressed(pre + "right"):
		dx += 1
	if Input.is_action_pressed(pre + "up"):
		dy -= 1
	if Input.is_action_pressed(pre + "down"):
		dy += 1
	return {"dx": dx, "dy": dy, "fire": Input.is_action_pressed(pre + "fire"),
		"magnet": Input.is_action_pressed(pre + "magnet"), "weld": Input.is_action_pressed(pre + "weld")}


func _targets() -> Array:
	var res: Array = []
	for f in foes:
		if f["on"] and _visible(f):
			res.append(Vector2(f["x"], f["y"]))
	for r in rocks:
		res.append(Vector2(r["x"], r["y"]))
	if boss != null and boss["dying"] == 0:
		res.append(Vector2(boss["x"], boss["y"]))
		if boss["claw_on"]:
			res.append(claw_pos() + Vector2(0, 4))
	return res


## Giocatore automatico per la demo.
func _ai(p: Dictionary) -> Dictionary:
	var live := _targets()
	var tx: float = CX + (p["id"] * 2 - 1) * 40.0
	var tg = null
	if live.size() > 0:
		tg = live[(p["id"] * 7 + int(t / 90.0)) % live.size()]
		tx = tg.x
	var mag := false
	for q in scraps:
		if absf(q["x"] - p["x"]) < 70 and q["y"] > 110 + 2 * DY:
			tx = q["x"]
			mag = true
			break
	for b in bombs:
		if absf(b["x"] - p["x"]) < 9 and b["y"] > p["y"] - 50 and b["y"] < p["y"]:
			tx = p["x"] + (20.0 if b["x"] < p["x"] else -20.0)
	var dx := 0
	if tx > p["x"] + 2:
		dx = 1
	elif tx < p["x"] - 2:
		dx = -1
	var fire: bool = tg != null and absf(tg.x - p["x"]) < 26
	return {"dx": dx, "dy": 0, "fire": fire, "magnet": mag, "weld": t % 900 > 860}


# ---------------------------------------------------------------- disegno

func _draw() -> void:
	var fx: bool = Store.effects
	lights.clear()
	if fx:
		draw_polygon(PackedVector2Array([Vector2(-8, -8), Vector2(W + 8, -8), Vector2(W + 8, H + 8), Vector2(-8, H + 8)]),
			PackedColorArray([SKY_TOP, SKY_TOP, SKY_BOTTOM, SKY_BOTTOM]))
	else:
		draw_rect(Rect2(-8, -8, W + 16, H + 16), Art.c("k"))
	for s in stars:
		var z: int = s["z"]
		if not fx and z == 0:
			continue
		var col: Color = Art.c("t") if z == 0 else (Art.c("d") if z == 1 else (Art.c("w") if (t + int(s["x"])) % 40 < 3 else Art.c("l")))
		draw_rect(Rect2(int(s["x"]), int(s["y"]), 1, 2 if fx and z == 2 else 1), col)
	if fx:
		draw_texture(Art.tex["planet"], Vector2(150, 220), Color(1, 1, 1, 0.85))
		for d in debris:
			draw_texture(Art.tex["scrap%d" % d["f"]], Vector2(int(d["x"]), int(d["y"])), Color(1, 1, 1, 0.45))
	if mode == 0:
		_draw_parts(fx)
		return

	if boss != null:
		_draw_boss(fx)
	for q in scraps:
		if q["mag"] >= 0:
			var p = pl[q["mag"]]
			for k in 12:
				if (k + (t >> 2)) % 2:
					continue
				draw_rect(Rect2(roundf(lerpf(p["x"], q["x"], k / 12.0)), roundf(lerpf(p["y"] - 6, q["y"], k / 12.0)), 1, 1), Art.c("y"))
	for f in foes:
		if f["on"] and _visible(f):
			if f["hit"] > 0 and (t >> 1) & 1:
				continue
			var tx: Texture2D = Art.foe[f["k"]][(t >> 4) & 1]
			draw_texture(tx, Vector2(roundf(f["x"] - tx.get_width() / 2.0), roundf(f["y"] - tx.get_height() / 2.0)))
	for r in rocks:
		if r["hit"] > 0 and (t >> 1) & 1:
			continue
		var rt: Texture2D = Art.tex["rock%d_%d" % [r["sz"], (int(r["f"]) + (t >> 4)) % 2]]
		draw_texture(rt, Vector2(roundf(r["x"] - rt.get_width() / 2.0), roundf(r["y"] - rt.get_height() / 2.0)))
	for q in scraps:
		draw_texture(Art.tex["scrap%d" % ((q["rt"] >> 3) & 1)], Vector2(roundf(q["x"] - 3), roundf(q["y"] - 2)))
		if fx:
			_light(q["x"], q["y"], 12 + ((t >> 3) & 1) * 3, Color(1, 0.82, 0.25, 0.32))
		elif (t >> 3) & 1:
			draw_rect(Rect2(roundf(q["x"]), roundf(q["y"] - 5), 1, 1), Art.c("y"))
	for f in flyers:
		draw_texture(Art.tex["mod"], Vector2(roundf(f["x"] - 2), roundf(f["y"] - 2)))
	for s in shots:
		var x := roundf(s["x"])
		var y := roundf(s["y"])
		draw_rect(Rect2(x, y, 1, 7 if fx else 4), Art.c("m") if s["p"] else Art.c("c"))
		if fx:
			draw_rect(Rect2(x, y, 1, 2), Art.c("w"))
			_light(x, y, 9, Color(0.9, 0.37, 0.66, 0.45) if s["p"] else Color(0.25, 0.79, 0.88, 0.45))
	for b in bombs:
		if b["big"]:
			draw_rect(Rect2(roundf(b["x"]) - 1, roundf(b["y"]) - 1, 3, 3), Art.c("m") if (t >> 2) & 1 else Art.c("w"))
			if fx:
				_light(b["x"], b["y"], 9, Color(0.9, 0.37, 0.66, 0.5))
		else:
			draw_rect(Rect2(roundf(b["x"]) - 1, roundf(b["y"]), 2, 2), Art.c("y") if (t >> 2) & 1 else Art.c("r"))
			if fx:
				_light(b["x"], b["y"], 8, Color(0.91, 0.26, 0.25, 0.5))
	if weld_t > 0:
		var top := minf(pl[0]["y"], pl[1]["y"]) - 8
		var wx := roundf(weld_x)
		var wob := (t >> 1) & 1
		draw_rect(Rect2(wx - 5 - wob, 0, 11 + wob * 2, top), Art.c("m"))
		draw_rect(Rect2(wx - 3, 0, 7, top), Art.c("c"))
		draw_rect(Rect2(wx - 1, 0, 3, top), Art.c("w"))
		if fx:
			for yy in range(0, int(top), 24):
				_light(wx, yy, 26, Color(0.6, 0.5, 1.0, 0.35))
	for p in pl:
		if not (p["joined"] and p["alive"]):
			continue
		if p["inv"] > 0 and (t >> 1) & 1:
			continue
		draw_ship(self, p["id"], roundf(p["x"] - 6), roundf(p["y"] - 5), p["mods"], t)
		if fx:
			_light(p["x"], p["y"] + 7, 10, Color(0.97, 0.57, 0.18, 0.35))
	for e in booms:
		var a: int = e["a"]
		var r := (1.0 + a * 0.55) * (1.6 if e["big"] else 1.0)
		var cs := ["w", "y"] if a < 5 else (["y", "o", "r"] if a < 12 else ["r", "d"])
		var z := 2 if a < 8 else 1
		for k in 16:
			var an := k / 16.0 * TAU + a * 0.1
			var rr := r * (1.0 if k % 2 else 0.65)
			draw_rect(Rect2(roundf(e["x"] + cos(an) * rr), roundf(e["y"] + sin(an) * rr), z, z), Art.c(cs[k % cs.size()]))
		if fx:
			_light(e["x"], e["y"], (30 - a) * (1.5 if e["big"] else 1.0), Color(1, 0.67, 0.24, 0.6 - a / 40.0))
	_draw_parts(fx)
	if banner > 0 and (banner >> 3) & 1:
		Art.text(self, "FASE %02d" % stage, CX, 96 + DY, Art.c("y"), 1, 2)
		Art.text(self, STAGE_NAMES[kind], CX, 116 + DY, Art.c("c"), 1)
	for m in msgs:
		Art.text(self, m["text"], CX, m["y"], Art.c(m["c"]), 1)


func _draw_boss(fx: bool) -> void:
	var b: Dictionary = boss
	if b["dying"] > 0 and (t >> 1) & 1:
		return
	var bx := roundf(b["x"])
	var by := roundf(b["y"])
	if b["claw_on"]:
		var cp := claw_pos()
		var cy := roundf(cp.y)
		draw_rect(Rect2(bx, by + 9, 1, cy - by - 8), Art.c("d"))
		for yy in range(int(by) + 11, int(cy), 4):
			draw_rect(Rect2(bx, yy, 1, 1), Art.c("s"))
		var pulling := boss_pulling()
		if pulling:
			for k in 14:
				if (k + (t >> 1)) % 3 == 0:
					continue
				var f := k / 14.0
				var yy := lerpf(cy + 8, YMAX + 4, f)
				draw_rect(Rect2(roundf(bx - 4 - f * 12), roundf(yy), 1, 1), Art.c("m"))
				draw_rect(Rect2(roundf(bx + 4 + f * 12), roundf(yy), 1, 1), Art.c("m"))
			if fx:
				_light(bx, cy + 30, 30, Color(0.9, 0.37, 0.66, 0.25))
		if not (b["claw_hit"] > 0 and (t >> 1) & 1):
			draw_texture(Art.tex["claw1" if pulling else "claw0"], Vector2(bx - 5, cy))
	draw_texture(Art.tex["boss"], Vector2(bx - 24, by - 9))
	if not (b["hit"] > 0 and (t >> 1) & 1):
		draw_texture(Art.tex["core%d" % ((t >> 3) & 1)], Vector2(bx - 5, by - 5))
	if fx:
		_light(bx, by, 16 + ((t >> 3) & 1) * 4, Color(0.9, 0.3, 0.5, 0.45))
		_light(bx - 10, by + 9, 8, Color(0.97, 0.57, 0.18, 0.4))
		_light(bx + 9, by + 9, 8, Color(0.97, 0.57, 0.18, 0.4))


func _draw_parts(fx: bool) -> void:
	if not fx:
		return
	for p in parts:
		draw_rect(Rect2(roundf(p["x"]), roundf(p["y"]), 1, 1), Art.c(p["c"]))


## Nave con moduli e fiamme dei motori (usata anche dalla schermata titolo).
static func draw_ship(ci: CanvasItem, id: int, x: float, y: float, mods: int, tt: int) -> void:
	ci.draw_texture(Art.tex["ship%d" % (id + 1)], Vector2(x, y))
	if mods > 0:
		ci.draw_texture(Art.tex["mod"], Vector2(x - 6, y + 3))
	if mods > 1:
		ci.draw_texture(Art.tex["mod"], Vector2(x + 14, y + 3))
	var f := (tt >> 1) & 1
	var c := Art.c("y") if f else Art.c("o")
	ci.draw_rect(Rect2(x + 4, y + 10, 1, 1 + f), c)
	ci.draw_rect(Rect2(x + 8, y + 10, 1, 1 + f), c)


func _light(x: float, y: float, r: float, c: Color) -> void:
	if r > 0:
		lights.append([x, y, r, c])


func _draw_lights() -> void:
	if not Store.effects:
		return
	for l in lights:
		var r: float = l[2]
		glow_layer.draw_texture_rect(Art.light, Rect2(l[0] - r, l[1] - r, r * 2, r * 2), false, l[3])
