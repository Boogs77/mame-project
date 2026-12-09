extends Node2D
## Il "cabinato": attract mode (titolo, classifica, demo), gettoni, partita, continue,
## iniziali e menu operatore.
##
## Menu operatore: F2, oppure tenere premuti insieme i pulsanti 1, 2 e 3 del giocatore 1
## per 3 secondi durante l'attract mode.
##
## Opzioni da riga di comando, dopo "--" (servono per i test):
##   --windowed            finestra invece di schermo intero
##   --state=title|scores|demo|play1|play2|entry|service
##   --stage=N             la partita parte dalla fase N (1 formazione, 2 ondate, 3 pioggia, 4 Gru)
##   --effects=0           versione A (senza luci ne' bagliore)
##   --autoplay            i giocatori si muovono da soli
##   --shot=file.png --frames=300   salva uno screenshot dopo N fotogrammi ed esce
##   --safe-area           disegna in rosso i margini sicuri del CRT
##   --input-log           scrive nel log ogni tasto/joystick ricevuto e l'azione collegata
##
## All'avvio scrive sempre nel log una riga di diagnostica (GPU, OpenGL, schermo, audio,
## joypad, impostazioni). Il log va su stdout e in user://logs/godot.log.

const WorldScript := preload("res://scripts/world.gd")
const HudScript := preload("res://scripts/hud.gd")

var alpha := "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!-"
var state := "title"
var st := 0
var world
var hud
var env: Environment
var entries: Array = []
var entry := {}
var last_rank := -1
var last_scores := [0, 0]
var show_safe := false
var cont_t := 0          # conto alla rovescia del continue, in fotogrammi
var svc := {}            # stato del menu operatore
var _svc_hold := 0
var _demo_n := 0
var _first_stage := 1

var _input_log := false
var _shot_path := ""
var _shot_frame := 0
var _shooting := false


func _ready() -> void:
	var args := _args()
	if args.has("effects"):
		Store.effects = args["effects"] != "0"
	if Store.fullscreen and not args.has("windowed"):
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
		Input.mouse_mode = Input.MOUSE_MODE_HIDDEN

	# Bagliore (glow) sullo strato di gioco; l'HUD sta su un altro strato e resta netto.
	env = Environment.new()
	env.background_mode = Environment.BG_CANVAS
	env.glow_strength = 1.0
	env.glow_bloom = 0.0
	env.glow_hdr_threshold = 0.7
	env.glow_blend_mode = Environment.GLOW_BLEND_MODE_ADDITIVE
	for i in 7:
		env.set_glow_level(i, 1.0 if i < 2 else 0.0)
	var we := WorldEnvironment.new()
	we.environment = env
	add_child(we)
	apply_video()

	world = WorldScript.new()
	add_child(world)
	world.autopilot = args.has("autoplay")
	_first_stage = maxi(1, int(args.get("stage", "1")))
	var cl := CanvasLayer.new()
	cl.layer = 1
	add_child(cl)
	hud = HudScript.new()
	hud.main = self
	cl.add_child(hud)

	_go("title")
	match str(args.get("state", "")):
		"scores": _go("scores")
		"demo": _go("demo")
		"play1": _start(1)
		"play2": _start(2)
		"entry":
			entries = [{"pid": 0, "score": 45678}]
			_next_entry()
		"service":
			_open_service()
		"continue":
			_start(1)
			world.pl[0]["out"] = true
			world.pl[0]["alive"] = false
	if args.has("shot"):
		_shot_path = args["shot"]
		_shot_frame = int(args.get("frames", "240"))
	show_safe = args.has("safe-area")
	_input_log = args.has("input-log")
	_diagnostics.call_deferred()


## Riga di diagnostica nel log: al cabinato non ci sono tastiera ne' schermo per leggerla,
## si guarda via SSH.
func _diagnostics() -> void:
	var v := Engine.get_version_info()
	print("[scrapstorm] Godot %s | %s | CPU %s x%d" % [v["string"], OS.get_name(),
		OS.get_processor_name(), OS.get_processor_count()])
	var method := str(ProjectSettings.get_setting("rendering/renderer/rendering_method"))
	var driver := "?"
	if RenderingServer.has_method("get_current_rendering_method"):
		method = str(RenderingServer.call("get_current_rendering_method"))
	if RenderingServer.has_method("get_current_rendering_driver_name"):
		driver = str(RenderingServer.call("get_current_rendering_driver_name"))
	print("[scrapstorm] GPU: %s (%s) | API %s | rendering %s / %s" % [
		RenderingServer.get_video_adapter_name(), RenderingServer.get_video_adapter_vendor(),
		RenderingServer.get_video_adapter_api_version(), method, driver])
	var scr := DisplayServer.window_get_current_screen()
	print("[scrapstorm] Schermo %s @ %.2f Hz | finestra %s | modo finestra %d | viewport %s" % [
		DisplayServer.screen_get_size(scr), DisplayServer.screen_get_refresh_rate(scr),
		DisplayServer.window_get_size(), DisplayServer.window_get_mode(),
		get_viewport().get_visible_rect().size])
	var adrv := "?"
	if AudioServer.has_method("get_driver_name"):
		adrv = str(AudioServer.call("get_driver_name"))
	print("[scrapstorm] Audio: driver %s | uscita %s | %d Hz" % [adrv, AudioServer.output_device,
		int(AudioServer.get_mix_rate())])
	var pads := PackedStringArray()
	for id in Input.get_connected_joypads():
		pads.append("%d=%s" % [id, Input.get_joy_name(id)])
	print("[scrapstorm] Joypad: %s" % (", ".join(pads) if pads.size() > 0 else "nessuno"))
	print("[scrapstorm] Impostazioni: effects=%s glow=%.2f lives=%d free_play=%s fullscreen=%s | dati in %s" % [
		Store.effects, Store.glow, Store.lives, Store.free_play, Store.fullscreen, OS.get_user_data_dir()])


func _input(event: InputEvent) -> void:
	if not _input_log:
		return
	var s := ""
	if event is InputEventKey:
		var k := event as InputEventKey
		if k.echo:
			return
		s = "tasto %s (fisico %s) %s" % [k.as_text_keycode(), OS.get_keycode_string(k.physical_keycode),
			"premuto" if k.pressed else "rilasciato"]
	elif event is InputEventJoypadButton:
		var b := event as InputEventJoypadButton
		s = "joy %d pulsante %d %s" % [b.device, b.button_index, "premuto" if b.pressed else "rilasciato"]
	elif event is InputEventJoypadMotion:
		var m := event as InputEventJoypadMotion
		if absf(m.axis_value) < 0.5:
			return
		s = "joy %d asse %d = %.2f" % [m.device, m.axis, m.axis_value]
	else:
		return
	var acts := PackedStringArray()
	for a in Store.KEYS:
		if event.is_action(a):
			acts.append(a)
	print("[input] %s -> %s" % [s, ", ".join(acts) if acts.size() > 0 else "nessuna azione"])


func _args() -> Dictionary:
	var d := {}
	for a in OS.get_cmdline_user_args():
		var kv := (a as String).trim_prefix("--").split("=", true, 1)
		d[kv[0]] = kv[1] if kv.size() > 1 else "1"
	return d


func _physics_process(_delta: float) -> void:
	st += 1
	if Input.is_action_just_pressed("quit") or _joy_quit():
		get_tree().quit()
		return
	if state != "service" and (Input.is_action_just_pressed("coin1") or Input.is_action_just_pressed("coin2")):
		Store.insert_coin()
		Sfx.play("coin")
	if state in ["title", "scores", "demo"]:
		_check_service()
	world.tick()
	match state:
		"title":
			if st > 480:
				_go("scores")
			_check_start()
		"scores":
			if st > 420:
				_go("demo")
			_check_start()
		"demo":
			if st > 1500:
				_go("title")
			_check_start()
		"play":
			last_scores = [world.pl[0]["score"], world.pl[1]["score"]]
			_check_join()
			_continue_tick()
		"over":
			if st > 200:
				_on_game_over()
		"entry":
			_entry_tick()
		"service":
			_service_tick()
	_music()
	hud.queue_redraw()


func apply_video() -> void:
	env.glow_enabled = Store.effects and Store.glow > 0.0
	env.glow_intensity = Store.glow


func _music() -> void:
	var m := ""
	match state:
		"title", "scores", "demo":
			m = "title" if Store.demo_sound else ""
		"play":
			if not world.all_out():
				m = "boss" if world.boss_active() else "game"
		"entry":
			m = "title"
	Music.play(m)


## Continue: quando nessun giocatore e' piu' in gioco parte il conto alla rovescia.
## Con gettone + START si rientra dalla stessa fase (lo gestisce _check_join).
## Il pulsante di fuoco fa avanzare il conto piu' in fretta.
func _continue_tick() -> void:
	if not world.all_out():
		cont_t = 0
		return
	cont_t += 1
	if Input.is_action_just_pressed("p1_fire") or Input.is_action_just_pressed("p2_fire"):
		cont_t = (int(cont_t / 60.0) + 1) * 60
	if cont_t >= 600:
		state = "over"
		st = 0
		Music.jingle("gameover")


## Uscita dal joypad: le due spalle premute insieme, come l'uscita di MAME sul cabinato
## (pulsanti 7 + 8 dell'encoder, mappati su spalla sinistra e destra da scrapstorm.sh).
func _joy_quit() -> bool:
	# un solo joystick (Whirlwind): la sua combinazione di uscita arriva come un solo pulsante, mappato su guide da scrapstorm-v.sh
	var pads := Input.get_connected_joypads()
	if pads.size() == 1 and Input.is_joy_button_pressed(pads[0], JOY_BUTTON_GUIDE):
		return true
	for dev in pads:
		if Input.is_joy_button_pressed(dev, JOY_BUTTON_LEFT_SHOULDER) \
				and Input.is_joy_button_pressed(dev, JOY_BUTTON_RIGHT_SHOULDER):
			return true
	return false


func _process(_delta: float) -> void:
	if _shot_path != "" and not _shooting and world.t >= _shot_frame:
		_shooting = true
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(_shot_path)
		get_tree().quit()


func _go(s: String) -> void:
	state = s
	st = 0
	match s:
		"title", "scores":
			world.background_only()
		"demo":
			# ogni demo mostra un tipo di fase diverso
			last_rank = -1
			world.start(1, 2, 1 + _demo_n % 4)
			_demo_n += 1


func _check_start() -> void:
	if Input.is_action_just_pressed("start2") and Store.can_pay(2):
		Store.pay(2)
		_start(2)
	elif Input.is_action_just_pressed("start1") and Store.can_pay(1):
		Store.pay(1)
		_start(1)


func _start(n: int) -> void:
	state = "play"
	st = 0
	last_rank = -1
	entries = []
	cont_t = 0
	world.start(2, n, _first_stage)
	Sfx.play("start")


## Un giocatore entra (o rientra) a partita in corso con START.
func _check_join() -> void:
	for id in 2:
		if Input.is_action_just_pressed("start%d" % (id + 1)) and not world.playing(id) and Store.can_pay(1):
			var old = world.pl[id]
			if old["joined"] and Store.qualifies(old["score"]):
				entries.append({"pid": id, "score": old["score"]})
			Store.pay(1)
			world.join(id)
			Sfx.play("start")


func _on_game_over() -> void:
	for p in world.pl:
		if p["joined"] and Store.qualifies(p["score"]):
			entries.append({"pid": p["id"], "score": p["score"]})
	entries.sort_custom(func(a, b): return a["score"] > b["score"])
	_next_entry()


func _next_entry() -> void:
	while not entries.is_empty() and not Store.qualifies(entries[0]["score"]):
		entries.pop_front()
	if entries.is_empty():
		_go("scores")
		return
	var e = entries.pop_front()
	entry = {"pid": e["pid"], "score": e["score"], "l": [0, 0, 0], "pos": 0, "timer": 1200, "rep": 0}
	state = "entry"
	st = 0
	world.background_only()


func _entry_tick() -> void:
	var pre: String = "p%d_" % (entry["pid"] + 1)
	entry["timer"] -= 1
	var d := 0
	if Input.is_action_just_pressed(pre + "up"):
		d = 1
		entry["rep"] = 18
	elif Input.is_action_just_pressed(pre + "down"):
		d = -1
		entry["rep"] = 18
	elif Input.is_action_pressed(pre + "up") or Input.is_action_pressed(pre + "down"):
		entry["rep"] -= 1
		if entry["rep"] <= 0:
			entry["rep"] = 5
			d = 1 if Input.is_action_pressed(pre + "up") else -1
	if d != 0:
		var l: Array = entry["l"]
		l[entry["pos"]] = posmod(l[entry["pos"]] + d, alpha.length())
		Sfx.play("tick")
	if Input.is_action_just_pressed(pre + "left") and entry["pos"] > 0:
		entry["pos"] -= 1
	if Input.is_action_just_pressed(pre + "fire") or Input.is_action_just_pressed(pre + "right"):
		Sfx.play("pick")
		entry["pos"] += 1
		if entry["pos"] > 2:
			_commit()
			return
	if entry["timer"] <= 0:
		_commit()


func _commit() -> void:
	var n := ""
	for i in 3:
		n += alpha[entry["l"][i]]
	last_rank = Store.add_score(n, entry["score"])
	_next_entry()


# ---------------------------------------------------------------- menu operatore

func _check_service() -> void:
	var combo := Input.is_action_pressed("p1_fire") and Input.is_action_pressed("p1_magnet") \
		and Input.is_action_pressed("p1_weld")
	_svc_hold = _svc_hold + 1 if combo else 0
	if Input.is_action_just_pressed("service") or _svc_hold > 180:
		_open_service()


func _open_service() -> void:
	state = "service"
	st = 0
	_svc_hold = 0
	world.background_only()
	svc = {"i": 0, "sub": "menu", "confirm": false, "hold": 0, "msg": ""}


func _yes(b: bool) -> String:
	return "SI" if b else "NO"


## Voci del menu operatore. Le voci con un valore si cambiano con sinistra/destra
## (o FUOCO); le ultime quattro sono azioni da confermare con FUOCO.
const SVC_LABELS := ["VITE", "GETTONI PER CREDITO", "FREE PLAY", "DIFFICOLTA", "EFFETTI GRAFICI",
	"BAGLIORE", "VOLUME MUSICA", "VOLUME EFFETTI", "SUONI IN ATTESA", "PROVA COMANDI",
	"AZZERA CLASSIFICA", "SALVA ED ESCI", "ESCI SENZA SALVARE"]
const SVC_FIRST_ACTION := 9


func svc_labels() -> Array:
	return SVC_LABELS


func svc_value(i: int) -> String:
	match i:
		0: return str(Store.lives)
		1: return str(Store.coins_per_credit)
		2: return _yes(Store.free_play)
		3: return Store.DIFF_NAMES[Store.difficulty]
		4: return _yes(Store.effects)
		5: return str(roundi(Store.glow * 10))
		6: return str(Store.music_vol)
		7: return str(Store.sfx_vol)
		8: return _yes(Store.demo_sound)
	return ""


func _svc_change(i: int, d: int) -> void:
	match i:
		0: Store.lives = clampi(Store.lives + d, 1, 9)
		1: Store.coins_per_credit = clampi(Store.coins_per_credit + d, 1, 5)
		2: Store.free_play = not Store.free_play
		3: Store.difficulty = clampi(Store.difficulty + d, 0, 2)
		4:
			Store.effects = not Store.effects
			apply_video()
		5:
			Store.glow = clampf(snappedf(Store.glow + d * 0.1, 0.1), 0.0, 1.0)
			apply_video()
		6:
			Store.music_vol = clampi(Store.music_vol + d, 0, 10)
			Music.apply_volume()
		7:
			Store.sfx_vol = clampi(Store.sfx_vol + d, 0, 10)
		8: Store.demo_sound = not Store.demo_sound


func _svc_action(i: int) -> void:
	match i:
		9:
			svc["sub"] = "test"
			svc["hold"] = 0
		10: _svc_reset_scores()
		11:
			Store.save_settings()
			_go("title")
		12: _svc_discard()


func _svc_reset_scores() -> void:
	if svc["confirm"]:
		Store.reset_scores()
		svc["confirm"] = false
		svc["msg"] = "CLASSIFICA AZZERATA"
	else:
		svc["confirm"] = true
		svc["msg"] = "PREMI ANCORA FUOCO"


func _svc_discard() -> void:
	Store.reload_settings()
	apply_video()
	Music.apply_volume()
	_go("title")


func _jp(dir: String) -> bool:
	return Input.is_action_just_pressed("p1_" + dir) or Input.is_action_just_pressed("p2_" + dir)


func _service_tick() -> void:
	if svc["sub"] == "test":
		# nella prova comandi ogni pulsante va provato: si esce tenendo START 1 per 2 secondi
		svc["hold"] = svc["hold"] + 1 if Input.is_action_pressed("start1") else 0
		if svc["hold"] > 120:
			svc["sub"] = "menu"
			svc["hold"] = 0
		return
	if st < 20:
		return   # evita che la combinazione d'ingresso attivi subito una voce
	var n := SVC_LABELS.size()
	if _jp("up") or _jp("down"):
		svc["i"] = posmod(svc["i"] + (1 if _jp("down") else -1), n)
		svc["confirm"] = false
		svc["msg"] = ""
		Sfx.play("tick")
	var i: int = svc["i"]
	if i < SVC_FIRST_ACTION and (_jp("left") or _jp("right")):
		_svc_change(i, 1 if _jp("right") else -1)
		Sfx.play("tick")
	if _jp("fire") or Input.is_action_just_pressed("start1"):
		if i >= SVC_FIRST_ACTION:
			_svc_action(i)
		else:
			_svc_change(i, 1)
		Sfx.play("pick")
