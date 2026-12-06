extends Node
## Impostazioni operatore, comandi, crediti e classifica.
## settings.cfg e hiscores.json stanno in user:// (su Linux: ~/.local/share/scrapstorm/).

const CFG_PATH := "user://settings.cfg"
const HS_PATH := "user://hiscores.json"

# Tasti predefiniti uguali a quelli di MAME, cosi' l'interfaccia JAMMA/J-PAC
# funziona senza riconfigurare nulla.
const KEYS := {
	"p1_left": KEY_LEFT, "p1_right": KEY_RIGHT, "p1_up": KEY_UP, "p1_down": KEY_DOWN,
	"p1_fire": KEY_CTRL, "p1_magnet": KEY_ALT, "p1_weld": KEY_SPACE,
	"p2_left": KEY_D, "p2_right": KEY_G, "p2_up": KEY_R, "p2_down": KEY_F,
	"p2_fire": KEY_A, "p2_magnet": KEY_S, "p2_weld": KEY_Q,
	"coin1": KEY_5, "coin2": KEY_6, "start1": KEY_1, "start2": KEY_2,
	"quit": KEY_ESCAPE, "service": KEY_F2,
}

const DIFF_NAMES := ["FACILE", "NORMALE", "DIFFICILE"]

const DEFAULT_SCORES := [["ACE", 50000], ["ROB", 40000], ["LUX", 30000], ["GIO", 25000],
	["DAN", 20000], ["FED", 15000], ["MAX", 10000], ["SAM", 7500], ["VAL", 5000], ["ZED", 2500]]

var lives := 3
var free_play := false
var coins_per_credit := 1
var demo_sound := false
var fullscreen := true
var effects := true
var glow := 0.6
var difficulty := 1      # 0 facile, 1 normale, 2 difficile
var music_vol := 7       # 0-10
var sfx_vol := 8         # 0-10

var credits := 0
var coins := 0
var scores: Array = []


func _ready() -> void:
	_load_settings()
	_setup_controls()
	_load_scores()


func _load_settings() -> void:
	var c := ConfigFile.new()
	var ok := c.load(CFG_PATH) == OK
	lives = int(c.get_value("game", "lives", lives))
	free_play = bool(c.get_value("game", "free_play", free_play))
	coins_per_credit = maxi(1, int(c.get_value("game", "coins_per_credit", coins_per_credit)))
	demo_sound = bool(c.get_value("game", "demo_sound", demo_sound))
	fullscreen = bool(c.get_value("video", "fullscreen", fullscreen))
	effects = bool(c.get_value("video", "effects", effects))
	glow = float(c.get_value("video", "glow", glow))
	difficulty = clampi(int(c.get_value("game", "difficulty", difficulty)), 0, 2)
	music_vol = clampi(int(c.get_value("audio", "music_volume", music_vol)), 0, 10)
	sfx_vol = clampi(int(c.get_value("audio", "sfx_volume", sfx_vol)), 0, 10)
	if not ok:
		# Primo avvio: scrive il file con i valori predefiniti, da modificare a mano
		# o dal menu operatore.
		c.set_value("keys", "p1_fire", "Ctrl")
		_write(c)
	_key_overrides = {}
	if c.has_section("keys"):
		for k in c.get_section_keys("keys"):
			_key_overrides[k] = str(c.get_value("keys", k))


var _key_overrides := {}


func _write(c: ConfigFile) -> void:
	c.set_value("game", "lives", lives)
	c.set_value("game", "free_play", free_play)
	c.set_value("game", "coins_per_credit", coins_per_credit)
	c.set_value("game", "difficulty", difficulty)
	c.set_value("game", "demo_sound", demo_sound)
	c.set_value("video", "fullscreen", fullscreen)
	c.set_value("video", "effects", effects)
	c.set_value("video", "glow", snappedf(glow, 0.1))
	c.set_value("audio", "music_volume", music_vol)
	c.set_value("audio", "sfx_volume", sfx_vol)
	c.save(CFG_PATH)


## Salva le impostazioni dal menu operatore, conservando la sezione [keys] del file.
func save_settings() -> void:
	var c := ConfigFile.new()
	c.load(CFG_PATH)
	_write(c)


## Rilegge le impostazioni dal file (annulla le modifiche non salvate).
func reload_settings() -> void:
	_load_settings()


func reset_scores() -> void:
	scores = []
	for e in DEFAULT_SCORES:
		scores.append({"n": e[0], "s": e[1]})
	save_scores()


func _setup_controls() -> void:
	for a in KEYS:
		if InputMap.has_action(a):
			InputMap.action_erase_events(a)
		else:
			InputMap.add_action(a)
		var code: int = KEYS[a]
		if _key_overrides.has(a):
			var o := OS.find_keycode_from_string(_key_overrides[a])
			if o != KEY_NONE:
				code = o
		var e := InputEventKey.new()
		e.physical_keycode = code
		InputMap.action_add_event(a, e)
	# Anche joypad/encoder USB: dispositivo 0 = giocatore 1, dispositivo 1 = giocatore 2.
	for p in 2:
		var pre := "p%d_" % (p + 1)
		var dirs := {"left": JOY_BUTTON_DPAD_LEFT, "right": JOY_BUTTON_DPAD_RIGHT,
			"up": JOY_BUTTON_DPAD_UP, "down": JOY_BUTTON_DPAD_DOWN,
			"fire": JOY_BUTTON_A, "magnet": JOY_BUTTON_B, "weld": JOY_BUTTON_X}
		for d in dirs:
			var jb := InputEventJoypadButton.new()
			jb.device = p
			jb.button_index = dirs[d]
			InputMap.action_add_event(pre + d, jb)
		var axes := {"left": [JOY_AXIS_LEFT_X, -1.0], "right": [JOY_AXIS_LEFT_X, 1.0],
			"up": [JOY_AXIS_LEFT_Y, -1.0], "down": [JOY_AXIS_LEFT_Y, 1.0]}
		for d in axes:
			var jm := InputEventJoypadMotion.new()
			jm.device = p
			jm.axis = axes[d][0]
			jm.axis_value = axes[d][1]
			InputMap.action_add_event(pre + d, jm)
		# START e GETTONE dal joypad: Start e Back della mappatura standard. Sul cabinato
		# scrapstorm.sh passa a Godot una mappatura SDL su misura per il joystick dell'encoder.
		var extra := {"start%d" % (p + 1): JOY_BUTTON_START, "coin%d" % (p + 1): JOY_BUTTON_BACK}
		for a in extra:
			var jx := InputEventJoypadButton.new()
			jx.device = p
			jx.button_index = extra[a]
			InputMap.action_add_event(a, jx)


func insert_coin() -> void:
	coins += 1
	if coins >= coins_per_credit:
		coins = 0
		credits = mini(credits + 1, 99)


func can_pay(n: int) -> bool:
	return free_play or credits >= n


func pay(n: int) -> void:
	if not free_play:
		credits -= n


func _load_scores() -> void:
	scores = []
	if FileAccess.file_exists(HS_PATH):
		var data = JSON.parse_string(FileAccess.get_file_as_string(HS_PATH))
		if data is Array:
			for e in data:
				if e is Dictionary and e.has("n") and e.has("s"):
					scores.append({"n": str(e["n"]).substr(0, 3), "s": int(e["s"])})
	if scores.is_empty():
		for e in DEFAULT_SCORES:
			scores.append({"n": e[0], "s": e[1]})
	scores.sort_custom(func(a, b): return a["s"] > b["s"])
	scores.resize(mini(scores.size(), 10))


func save_scores() -> void:
	var f := FileAccess.open(HS_PATH, FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(scores))


func hi() -> int:
	return scores[0]["s"] if scores.size() > 0 else 0


func qualifies(s: int) -> bool:
	return s > 0 and (scores.size() < 10 or s > int(scores[-1]["s"]))


## Inserisce un punteggio e restituisce la posizione (0 = primo).
func add_score(n: String, s: int) -> int:
	var i := 0
	while i < scores.size() and int(scores[i]["s"]) >= s:
		i += 1
	scores.insert(i, {"n": n, "s": s})
	if scores.size() > 10:
		scores.resize(10)
	save_scores()
	return i
