class_name Sfx
extends Node
# All sounds are synthesised at start: no audio files.

const RATE := 22050

var sounds := {}
var muted := false

func _ready() -> void:
	var rng := RandomNumberGenerator.new()
	rng.seed = 3
	sounds.kick = _make(0.13, func(t: float): return rng.randf_range(-1, 1) * exp(-t * 34) * 0.7)
	sounds.whistle = _make(0.4, func(t: float): return _square(t, 2300 if int(t * 30) % 2 else 2000) * 0.16)
	sounds.goal = _make(1.5, func(t: float): return _square(t, 330 + int(t * 4) * 110) * 0.2 * (1.0 - t / 1.5) + rng.randf_range(-1, 1) * 0.18 * sin(PI * t / 1.5))
	sounds.coin = _make(0.25, func(t: float): return _square(t, 990 if t < 0.08 else 1320) * 0.2)

static func _square(t: float, frequency: float) -> float:
	return 1.0 if fmod(t * frequency, 1.0) < 0.5 else -1.0

func _make(seconds: float, wave: Callable) -> AudioStreamPlayer:
	var data := PackedByteArray()
	data.resize(int(seconds * RATE) * 2)
	for i in data.size() / 2:
		data.encode_s16(i * 2, int(clampf(wave.call(float(i) / RATE), -1, 1) * 32000))
	var stream := AudioStreamWAV.new()
	stream.format = AudioStreamWAV.FORMAT_16_BITS
	stream.mix_rate = RATE
	stream.data = data
	var player := AudioStreamPlayer.new()
	player.stream = stream
	add_child(player)
	return player

func play(sound: String) -> void:
	if not muted or sound == "coin":
		sounds[sound].play()
