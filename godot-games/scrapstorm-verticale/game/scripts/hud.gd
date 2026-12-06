extends Node2D
## Scritte a schermo: punteggi, crediti, titolo, classifica, iniziali.
## Sta su un CanvasLayer separato: non trema e non prende il bagliore.
##
## Margini di sicurezza del CRT del cabinato (vedi cabinato/SCHEDA-CABINATO.md):
## 16 px ai lati e 12 sopra e sotto (stime del "Mostro", da rimisurare sul verticale), a 240x320. Tutto il testo resta dentro.

const L := 16           # bordo sinistro sicuro
const R := 224          # bordo destro sicuro
const CX := 120         # centro orizzontale
const DY := 40          # spostamento verticale dei testi rispetto a 320x240
const TOP := 12         # prima riga di testo
const BOT := 301        # ultima riga di testo (7 px di altezza: finisce a 228)

var main


func _draw() -> void:
	var w = main.world
	var t: int = w.t
	var st: String = main.state
	if st == "service":
		_service(t)
		_safe()
		return
	_top(w, t, st)
	match st:
		"title":
			_title(w, t)
		"scores":
			_scores(t)
		"demo":
			_demo(t)
			_boss_bar(w)
		"play":
			_play(w, t)
		"over":
			Art.text(self, "GAME OVER", CX, 96 + DY, Art.c("r"), 1, 3)
		"entry":
			_entry(t)
	if st != "play":
		var s: String = "FREE PLAY" if Store.free_play else "CREDITI %02d" % Store.credits
		Art.text(self, s, CX, BOT, Art.c("c"), 1)
	_safe()


func _safe() -> void:
	if main.show_safe:
		draw_rect(Rect2(L - 0.5, TOP - 0.5, R - L + 1, BOT + 7 - TOP + 1), Color(1, 0.2, 0.2, 0.9), false, 1.0)


func _top(w, t: int, st: String) -> void:
	var a: int = main.last_scores[0]
	var b: int = main.last_scores[1]
	if st == "play" or st == "demo":
		a = w.pl[0]["score"]
		b = w.pl[1]["score"]
	var blink: bool = st == "play" and ((t >> 4) & 1) == 1
	if not (blink and w.playing(0)):
		Art.text(self, "1UP", L, TOP, Art.c("r"))
	Art.text(self, "%06d" % a, L, TOP + 9, Art.c("w"))
	Art.text(self, "HI-SCORE", CX, TOP, Art.c("r"), 1)
	Art.text(self, "%06d" % maxi(Store.hi(), maxi(a, b)), CX, TOP + 9, Art.c("w"), 1)
	if not (blink and w.playing(1)):
		Art.text(self, "2UP", R, TOP, Art.c("r"), 2)
	Art.text(self, "%06d" % b, R, TOP + 9, Art.c("w"), 2)


func _prompt(t: int, y: int, prefix := "") -> void:
	if ((t >> 5) & 1) == 0:
		return
	var s := "INSERISCI GETTONE"
	if Store.can_pay(2):
		s = "PREMI START  1 O 2 GIOCATORI"
	elif Store.can_pay(1):
		s = "PREMI START"
	Art.text(self, prefix + s, CX, y, Art.c("w"), 1)


func _title(w, t: int) -> void:
	var lw := Art.logo.get_width() * 4
	draw_texture_rect(Art.logo, Rect2(CX - lw / 2.0, 52, lw, Art.logo.get_height() * 4), false)
	Art.text(self, "ROTTAMI, MAGNETI E DUE PILOTI", CX, 100, Art.c("l"), 1)
	Art.text(self, "TABELLA PUNTI", CX, 136, Art.c("y"), 1)
	var f := (t >> 4) & 1
	var rows := [[Art.foe[2][f], "300 PUNTI", "p"], [Art.foe[0][f], "200 PUNTI", "o"],
		[Art.foe[1][f], "100 PUNTI", "g"], [Art.tex["scrap%d" % ((t >> 3) & 1)], "+50 E UN MODULO", "y"]]
	for i in rows.size():
		var y := 156 + i * 20
		var tx: Texture2D = rows[i][0]
		draw_texture(tx, Vector2(roundf(50 - tx.get_width() / 2.0), y))
		Art.text(self, rows[i][1], 70, y + 1, Art.c(rows[i][2]))
	_prompt(t, 262)
	w.draw_ship(self, 0, L + 10, 282, 0, t)
	w.draw_ship(self, 1, R - 23, 282, 0, t)


func _scores(t: int) -> void:
	Art.text(self, "MIGLIORI PUNTEGGI", CX, 50, Art.c("y"), 1)
	var cols := ["y", "o", "r", "m", "p", "b", "c", "g", "l", "s"]
	for i in Store.scores.size():
		var e: Dictionary = Store.scores[i]
		var y := 76 + i * 16
		var c := Art.c(cols[i])
		if i == main.last_rank:
			if ((t >> 3) & 1) == 0:
				continue
			c = Art.c("w")
		Art.text(self, "%2d." % (i + 1), 40, y, c)
		Art.text(self, "%06d" % int(e["s"]), 156, y, c, 2)
		Art.text(self, str(e["n"]), 170, y, c)
	_prompt(t, 252)


func _demo(t: int) -> void:
	_prompt(t, 180, "DEMO - ")


func _play(w, t: int) -> void:
	for id in 2:
		var p: Dictionary = w.pl[id]
		if w.playing(id):
			for i in maxi(0, int(p["lives"]) - 1):
				var ix := L + i * 7 if id == 0 else R - 5 - i * 7
				draw_texture(Art.tex["mini%d" % (id + 1)], Vector2(ix, BOT + 2))
		elif ((t >> 5) & 1) == 1:
			var msg := ("PREMI %d" % (id + 1)) if Store.can_pay(1) else "GETTONE"
			Art.text(self, msg, L if id == 0 else R, BOT, Art.c("w"), 0 if id == 0 else 2)
	if w.weld_ready():
		if ((t >> 4) & 1) == 1:
			Art.text(self, "SALDATURA PRONTA", CX, BOT, Art.c("y"), 1)
	else:
		Art.text(self, "FASE %02d" % w.stage, CX, BOT, Art.c("s"), 1)
	_boss_bar(w)
	if w.all_out():
		var left := clampi(9 - int(main.cont_t / 60.0), 0, 9)
		Art.text(self, "CONTINUA?", CX, 110, Art.c("y"), 1, 2)
		Art.text(self, str(left), CX, 132, Art.c("w"), 1, 6)
		if ((t >> 4) & 1) == 1:
			Art.text(self, "PREMI START" if Store.can_pay(1) else "INSERISCI GETTONE", CX, 190, Art.c("c"), 1)
		Art.text(self, "SI RIPARTE DALLA FASE %02d" % w.stage, CX, 204, Art.c("l"), 1)


## Energia della Gru, sotto i punteggi.
func _boss_bar(w) -> void:
	if w.boss == null or w.boss["dying"] > 0:
		return
	var b: Dictionary = w.boss
	Art.text(self, "GRU", L, 31, Art.c("m"))
	var x0 := L + 22
	var bw := R - x0
	draw_rect(Rect2(x0, 32, bw, 5), Art.c("d"))
	draw_rect(Rect2(x0 + 1, 33, roundf((bw - 2) * clampf(b["hp"] / b["hp_max"], 0.0, 1.0)), 3), Art.c("r"))


func _service(t: int) -> void:
	var s: Dictionary = main.svc
	if s["sub"] == "test":
		_input_test(t)
		return
	Art.text(self, "MENU OPERATORE", CX, 16, Art.c("y"), 1)
	var labels: Array = main.svc_labels()
	for i in labels.size():
		var y := 36 + i * 15
		var sel: bool = i == int(s["i"])
		var c := Art.c("y") if sel else Art.c("l")
		if sel:
			Art.text(self, ">", L + 2, y, c)
		Art.text(self, labels[i], L + 12, y, c)
		Art.text(self, main.svc_value(i), R - 4, y, c, 2)
	if s["msg"] != "":
		Art.text(self, s["msg"], CX, 246, Art.c("o"), 1)
	Art.text(self, "SU/GIU SCEGLI", CX, 266, Art.c("s"), 1)
	Art.text(self, "SX/DX CAMBIA  FUOCO OK", CX, 278, Art.c("s"), 1)


## Prova comandi: ogni riquadro si accende quando il comando arriva al gioco.
func _input_test(_t: int) -> void:
	Art.text(self, "PROVA COMANDI", CX, 16, Art.c("y"), 1)
	Art.text(self, "G1", 108, 32, Art.c("c"), 1)
	Art.text(self, "G2", 168, 32, Art.c("m"), 1)
	var rows := [["SU", "up"], ["GIU", "down"], ["SINISTRA", "left"], ["DESTRA", "right"],
		["1 FUOCO", "fire"], ["2 MAGNETE", "magnet"], ["3 SALDATURA", "weld"],
		["START", "start"], ["GETTONE", "coin"]]
	for i in rows.size():
		var y := 50 + i * 18
		Art.text(self, rows[i][0], L + 4, y, Art.c("l"))
		for p in 2:
			var a: String = rows[i][1]
			var action := ("%s%d" % [a, p + 1]) if a in ["start", "coin"] else ("p%d_%s" % [p + 1, a])
			var on := Input.is_action_pressed(action)
			var x := 100 + p * 60
			draw_rect(Rect2(x, y - 1, 16, 9), Art.c("y") if on else Art.c("d"), on)
	Art.text(self, "JOYPAD COLLEGATI: %d" % Input.get_connected_joypads().size(), CX, 232, Art.c("s"), 1)
	Art.text(self, "TIENI START 1 PER", CX, 258, Art.c("o"), 1)
	Art.text(self, "TORNARE AL MENU", CX, 270, Art.c("o"), 1)


func _entry(t: int) -> void:
	var e: Dictionary = main.entry
	var pid: int = e["pid"]
	Art.text(self, "NUOVO RECORD!", CX, 56, Art.c("y"), 1, 2)
	Art.text(self, "GIOCATORE %d" % (pid + 1), CX, 88, Art.c("c") if pid == 0 else Art.c("m"), 1)
	Art.text(self, "PUNTEGGIO %06d" % int(e["score"]), CX, 104, Art.c("w"), 1)
	for i in 3:
		var ch: String = main.alpha[e["l"][i]]
		var x := 74 + i * 36
		var cur: bool = i == int(e["pos"])
		var c := Art.c("y") if cur else Art.c("w")
		Art.text(self, ch, x, 140, c, 0, 4)
		draw_rect(Rect2(x - 2, 172, 24, 2), c if cur and ((t >> 3) & 1) == 1 else Art.c("d"))
	Art.text(self, "SU/GIU: SCEGLI LA LETTERA", CX, 196, Art.c("l"), 1)
	Art.text(self, "FUOCO: CONFERMA", CX, 210, Art.c("l"), 1)
	Art.text(self, "SINISTRA: INDIETRO", CX, 222, Art.c("l"), 1)
	Art.text(self, "TEMPO %02d" % ceili(int(e["timer"]) / 60.0), CX, 250, Art.c("y"), 1)
