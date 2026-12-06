extends Node
## Effetti sonori sintetizzati all'avvio (onde quadre e rumore), nessun file audio.

const RATE := 22050

var streams := {}
var players: Array[AudioStreamPlayer] = []
var muted := false


func _ready() -> void:
	streams["shot"] = _tone(1200.0, 500.0, 0.07, "sq", 0.18)
	streams["boom"] = _noise(0.35, 0.45)
	streams["bigboom"] = _noise(0.9, 0.6)
	streams["pick"] = _arp([660.0, 880.0, 1320.0], 0.05, 0.25)
	streams["coin"] = _arp([988.0, 1319.0], 0.08, 0.3)
	streams["start"] = _arp([523.0, 659.0, 784.0, 1047.0], 0.08, 0.3)
	streams["hit"] = _tone(320.0, 80.0, 0.25, "sq", 0.35)
	streams["weld"] = _tone(160.0, 900.0, 0.8, "saw", 0.3)
	streams["tick"] = _tone(900.0, 900.0, 0.03, "sq", 0.2)
	streams["dive"] = _tone(1400.0, 500.0, 0.3, "sq", 0.08)
	streams["alarm"] = _arp([880.0, 660.0, 880.0, 660.0], 0.12, 0.22)
	streams["bossfire"] = _tone(500.0, 200.0, 0.15, "saw", 0.22)
	streams["steal"] = _arp([1320.0, 990.0, 660.0, 440.0], 0.05, 0.25)
	streams["ping"] = _tone(2200.0, 1800.0, 0.04, "sq", 0.12)
	for i in 10:
		var p := AudioStreamPlayer.new()
		add_child(p)
		players.append(p)


func play(n: String) -> void:
	if muted or not streams.has(n) or Store.sfx_vol <= 0:
		return
	var db := linear_to_db(Store.sfx_vol / 10.0)
	for p in players:
		if not p.playing:
			p.stream = streams[n]
			p.volume_db = db
			p.play()
			return
	players[0].stream = streams[n]
	players[0].volume_db = db
	players[0].play()


func _wav(s: PackedFloat32Array) -> AudioStreamWAV:
	var b := PackedByteArray()
	b.resize(s.size() * 2)
	for i in s.size():
		b.encode_s16(i * 2, int(clampf(s[i], -1.0, 1.0) * 32767.0))
	var w := AudioStreamWAV.new()
	w.format = AudioStreamWAV.FORMAT_16_BITS
	w.mix_rate = RATE
	w.stereo = false
	w.data = b
	return w


func _tone(f0: float, f1: float, dur: float, wave: String, vol: float) -> AudioStreamWAV:
	var n := int(RATE * dur)
	var out := PackedFloat32Array()
	out.resize(n)
	var ph := 0.0
	for i in n:
		var k := float(i) / n
		ph += lerpf(f0, f1, k) / RATE
		var v := 0.0
		if wave == "sq":
			v = 1.0 if fmod(ph, 1.0) < 0.5 else -1.0
		else:
			v = fmod(ph, 1.0) * 2.0 - 1.0
		out[i] = v * vol * (1.0 - k)
	return _wav(out)


func _noise(dur: float, vol: float) -> AudioStreamWAV:
	var n := int(RATE * dur)
	var out := PackedFloat32Array()
	out.resize(n)
	var v := 0.0
	var hold := 0
	for i in n:
		var k := float(i) / n
		if hold <= 0:
			v = randf() * 2.0 - 1.0
			hold = 1 + int(k * 12.0)
		hold -= 1
		out[i] = v * vol * pow(1.0 - k, 1.5)
	return _wav(out)


func _arp(notes: Array, step: float, vol: float) -> AudioStreamWAV:
	var out := PackedFloat32Array()
	var ph := 0.0
	for f in notes:
		var n := int(RATE * step)
		for i in n:
			ph += float(f) / RATE
			out.append((1.0 if fmod(ph, 1.0) < 0.5 else -1.0) * vol * (1.0 - float(i) / n * 0.5))
	return _wav(out)
