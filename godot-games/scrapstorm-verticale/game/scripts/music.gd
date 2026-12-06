extends Node
## Musica chiptune sintetizzata dal codice, senza file audio.
## I brani sono scritti come in un tracker: ogni battuta ha 16 passi (sedicesimi).
##   "A4" = nota, "-" = continua la nota precedente, "." = pausa
##   batteria: "k" cassa, "s" rullante, "h" charleston, "." niente
## La sintesi gira in un thread all'avvio, per non rallentare la partenza sul cabinato.

const RATE := 22050

const SONGS := {
	"title": {
		"bpm": 110, "loop": true,
		"lead": [
			"C5 - - E5 G5 - - - A5 - G5 - E5 - - .",
			"A4 - - C5 E5 - - - D5 - C5 - A4 - - .",
			"F4 - A4 - C5 - F5 - E5 - D5 - C5 - A4 -",
			"B4 - - - D5 - - - G5 - - - - . . .",
		],
		"bass_roots": ["C3", "A2", "F2", "G2"],
		"bass_pat": "R - - . O - - . R - - . O - . .",
		"drums": ["k . . . h . . . s . . . h . . h"],
	},
	"game": {
		"bpm": 140, "loop": true,
		"lead": [
			"A4 - . C5 E5 - . A5 G5 - E5 - C5 - D5 E5",
			"F5 - - . E5 - C5 - A4 - . . C5 - . .",
			"E5 - . G5 C6 - . G5 E5 - . C5 D5 - E5 .",
			"D5 - - - B4 - G4 - B4 - D5 - G5 - - .",
			"A5 - . G5 E5 - . C5 A4 - . C5 E5 - G5 -",
			"F5 - E5 - C5 - A4 - F4 - A4 - C5 - - .",
			"B4 - D5 - G5 - - . F5 - E5 - D5 - B4 -",
			"E5 - - - G#4 - B4 - E5 - - . . . . .",
		],
		"bass_roots": ["A2", "F2", "C3", "G2", "A2", "F2", "G2", "E2"],
		"bass_pat": "R . O . R . O R . R O . R . O .",
		"drums": ["k . h . s . h . k k h . s . h h"],
	},
	"boss": {
		"bpm": 155, "loop": true,
		"lead": [
			"E5 - . E5 F5 - . E5 G5 - F5 - E5 - . .",
			"E5 - . E5 F5 - . G5 A5 - G5 - F5 - E5 -",
			"C5 - . C5 D5 - . E5 G5 - E5 - D5 - C5 -",
			"B4 - - - D#5 - - - F#5 - - - B5 - - -",
		],
		"bass_roots": ["E2", "E2", "C3", "B2"],
		"bass_pat": "R R O R R O R R O R R O R O R O",
		"drums": ["k . s . k k s . k . s . k k s s"],
	},
	"clear": {
		"bpm": 150, "loop": false,
		"lead": ["C5 E5 G5 C6 - . G5 C6 - - - - . . . .", ". . . . . . . . . . . . . . . ."],
		"bass": ["C3 - - - - - - - . . . . . . . .", ". . . . . . . . . . . . . . . ."],
		"drums": ["k . . . k . . . s . . . . . . .", ". . . . . . . . . . . . . . . ."],
	},
	"gameover": {
		"bpm": 90, "loop": false,
		"lead": ["A4 - - - G4 - - - F4 - - - E4 - - -", "D4 - - - - - - - . . . . . . . ."],
		"bass": ["A2 - - - G2 - - - F2 - - - E2 - - -", "D2 - - - - - - - . . . . . . . ."],
		"drums": [". . . . . . . . . . . . . . . .", ". . . . . . . . . . . . . . . ."],
	},
}

const SEMI := {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}

var tracks := {}
var want := ""
var cur := ""
var loop_p := AudioStreamPlayer.new()
var jing_p := AudioStreamPlayer.new()
var _thread := Thread.new()
var _t0 := 0


func _ready() -> void:
	_t0 = Time.get_ticks_msec()
	add_child(loop_p)
	add_child(jing_p)
	jing_p.finished.connect(_refresh)
	apply_volume()
	_thread.start(_generate)


func _exit_tree() -> void:
	if _thread.is_started():
		_thread.wait_to_finish()


## Brano in loop da suonare ("" = silenzio). Si puo' chiamare a ogni fotogramma.
func play(n: String) -> void:
	want = n
	_refresh()


func stop() -> void:
	play("")


## Jingle singolo: interrompe il loop e lo riprende alla fine.
func jingle(n: String) -> void:
	if not tracks.has(n):
		return
	loop_p.stop()
	cur = ""
	jing_p.stream = tracks[n]
	jing_p.play()


func apply_volume() -> void:
	var v := Store.music_vol / 10.0 * 0.8
	var db := linear_to_db(v) if v > 0.0 else -80.0
	loop_p.volume_db = db
	jing_p.volume_db = db


func _refresh() -> void:
	if jing_p.playing:
		return
	if want == "":
		loop_p.stop()
		cur = ""
		return
	if not tracks.has(want):
		return
	if cur == want and loop_p.playing:
		return
	cur = want
	loop_p.stream = tracks[want]
	loop_p.play()


# ---------------------------------------------------------------- sintesi

func _generate() -> void:
	var out := {}
	for n in SONGS:
		out[n] = _render(SONGS[n])
	_done.call_deferred(out)


func _done(out: Dictionary) -> void:
	tracks = out
	_thread.wait_to_finish()
	print("[scrapstorm] musica pronta in %d ms" % (Time.get_ticks_msec() - _t0))
	_refresh()


func _render(song: Dictionary) -> AudioStreamWAV:
	var spb := int(RATE * 60.0 / float(song["bpm"]) / 4.0)
	var lead := _parse(song["lead"])
	var bass: Array
	if song.has("bass"):
		bass = _parse(song["bass"])
	else:
		bass = _bass(song["bass_roots"], song["bass_pat"])
	var bars: int = song["lead"].size()
	var drum_bars: Array = []
	for i in bars:
		drum_bars.append(song["drums"][i % song["drums"].size()])
	var drums := _tokens(drum_bars)
	var steps := bars * 16
	var buf := PackedFloat32Array()
	buf.resize(steps * spb)
	_voice(buf, lead, spb, true, 0.15)
	_voice(buf, bass, spb, false, 0.24)
	_drums(buf, drums, spb)
	var b := PackedByteArray()
	b.resize(buf.size() * 2)
	for i in buf.size():
		b.encode_s16(i * 2, int(clampf(buf[i], -1.0, 1.0) * 32767.0))
	var w := AudioStreamWAV.new()
	w.format = AudioStreamWAV.FORMAT_16_BITS
	w.mix_rate = RATE
	w.stereo = false
	w.data = b
	if song["loop"]:
		w.loop_mode = AudioStreamWAV.LOOP_FORWARD
		w.loop_begin = 0
		w.loop_end = buf.size()
	return w


## Divide le battute in passi; ogni battuta deve averne 16.
func _tokens(bars: Array) -> Array:
	var out: Array = []
	for bar in bars:
		var tk := (bar as String).split(" ", false)
		if tk.size() != 16:
			push_warning("Musica: battuta con %d passi invece di 16: %s" % [tk.size(), bar])
		for i in 16:
			out.append(tk[i] if i < tk.size() else ".")
	return out


## Passi -> numeri MIDI; -1 = pausa, -2 = continua.
func _parse(bars: Array) -> Array:
	var out: Array = []
	for tk in _tokens(bars):
		out.append(_midi(tk))
	return out


func _midi(tk: String) -> int:
	if tk == ".":
		return -1
	if tk == "-":
		return -2
	var n: int = SEMI.get(tk[0], 0)
	var i := 1
	if tk.length() > 2 and tk[1] == "#":
		n += 1
		i = 2
	return 12 * (int(tk.substr(i)) + 1) + n


## Linea di basso da una radice per battuta: R = radice, O = ottava sopra.
func _bass(roots: Array, pat: String) -> Array:
	var out: Array = []
	var p := pat.split(" ", false)
	for r in roots:
		var root := _midi(r)
		for i in 16:
			var c: String = p[i] if i < p.size() else "."
			match c:
				"R":
					out.append(root)
				"O":
					out.append(root + 12)
				"-":
					out.append(-2)
				_:
					out.append(-1)
	return out


func _voice(buf: PackedFloat32Array, notes: Array, spb: int, square: bool, vol: float) -> void:
	var i := 0
	while i < notes.size():
		var n: int = notes[i]
		if n < 0:
			i += 1
			continue
		var length := 1
		while i + length < notes.size() and int(notes[i + length]) == -2:
			length += 1
		var inc := 440.0 * pow(2.0, (n - 69) / 12.0) / RATE
		var start := i * spb
		var ns := length * spb
		var rel := mini(300, ns / 3)
		var ph := 0.0
		for s in ns:
			var idx := start + s
			if idx >= buf.size():
				break
			ph += inc
			if ph >= 1.0:
				ph -= 1.0
			var v := 0.0
			if square:
				v = 0.6 if ph < 0.25 else -0.2
			else:
				v = 4.0 * absf(ph - 0.5) - 1.0
			var env := 1.0 - 0.4 * float(s) / ns
			if s > ns - rel:
				env *= float(ns - s) / rel
			buf[idx] += v * vol * env
		i += length


func _drums(buf: PackedFloat32Array, toks: Array, spb: int) -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 11
	for i in toks.size():
		var tk: String = toks[i]
		if tk == ".":
			continue
		var start := i * spb
		var dur := 0.12 if tk == "k" else (0.09 if tk == "s" else 0.025)
		var ns := int(RATE * dur)
		var ph := 0.0
		for s in ns:
			var idx := start + s
			if idx >= buf.size():
				break
			var k := float(s) / ns
			var v := 0.0
			if tk == "k":
				ph += lerpf(130.0, 40.0, k) / RATE
				v = sin(ph * TAU) * 0.5
			elif tk == "s":
				v = (rng.randf() * 2.0 - 1.0) * 0.22
			else:
				v = (rng.randf() * 2.0 - 1.0) * 0.1
			buf[idx] += v * (1.0 - k)
