class_name Cabinet
# Settings, controls and diagnostics for the arcade cabinet.
# The controls are MAME's default keys, or two joysticks (device 0 = player 1, device 1 = player 2).

const SETTINGS := "user://settings.cfg"

enum { BTN_A = 1, BTN_B = 2, BTN_START = 4, BTN_LEFT = 8, BTN_RIGHT = 16, BTN_UP = 32, BTN_DOWN = 64, BTN_COIN = 128 }
const BITS := [BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_START, BTN_COIN]
const KEYS := [
	[KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_CTRL, KEY_ALT, KEY_1, KEY_5],
	[KEY_R, KEY_F, KEY_D, KEY_G, KEY_A, KEY_S, KEY_2, KEY_6],
]
const BUTTONS := [JOY_BUTTON_DPAD_UP, JOY_BUTTON_DPAD_DOWN, JOY_BUTTON_DPAD_LEFT, JOY_BUTTON_DPAD_RIGHT,
	JOY_BUTTON_A, JOY_BUTTON_B, JOY_BUTTON_START, JOY_BUTTON_BACK]

# One shared joystick (the Whirlwind board of the vertical cabinet): player 2 arrives as extra buttons of device 0.
# The launcher maps them onto buttons the game never uses: paddle1-4 = up/down/left/right, left/right stick = A/B,
# misc1 = Start, touchpad = coin. Used only when no second joystick is connected (the Mostro has two).
const BUTTONS_SHARED_P2 := [JOY_BUTTON_PADDLE1, JOY_BUTTON_PADDLE2, JOY_BUTTON_PADDLE3, JOY_BUTTON_PADDLE4,
	JOY_BUTTON_LEFT_STICK, JOY_BUTTON_RIGHT_STICK, JOY_BUTTON_MISC1, JOY_BUTTON_TOUCHPAD]

var free_play := false
var coins_per_credit := 1
var demo_sound := false
var fullscreen := true

# options given after "--"
var input_log := false
var safe_area := false

func setup() -> void:
	var file := ConfigFile.new()
	var found := file.load(SETTINGS) == OK
	free_play = file.get_value("game", "free_play", free_play)
	coins_per_credit = maxi(1, file.get_value("game", "coins_per_credit", coins_per_credit))
	demo_sound = file.get_value("game", "demo_sound", demo_sound)
	fullscreen = file.get_value("video", "fullscreen", fullscreen)
	if not found:
		file.set_value("game", "free_play", free_play)
		file.set_value("game", "coins_per_credit", coins_per_credit)
		file.set_value("game", "demo_sound", demo_sound)
		file.set_value("video", "fullscreen", fullscreen)
		file.save(SETTINGS)
	var args := OS.get_cmdline_user_args()
	input_log = "--input-log" in args
	safe_area = "--safe-area" in args
	if "--windowed" in args:
		fullscreen = false
	if fullscreen:
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
		Input.mouse_mode = Input.MOUSE_MODE_HIDDEN

func report() -> void:
	var pads := []
	for device in Input.get_connected_joypads():
		pads.append("%d %s %s" % [device, Input.get_joy_name(device), Input.get_joy_guid(device)])
	log_line("GPU: %s, %s, API %s" % [RenderingServer.get_video_adapter_vendor(), RenderingServer.get_video_adapter_name(),
		RenderingServer.get_video_adapter_api_version()])
	log_line("rendering %s / %s, screen %s at %.2f Hz, window mode %d" % [RenderingServer.get_current_rendering_method(),
		RenderingServer.get_current_rendering_driver_name(), DisplayServer.screen_get_size(),
		DisplayServer.screen_get_refresh_rate(), DisplayServer.window_get_mode()])
	log_line("audio driver %s" % AudioServer.get_driver_name())
	log_line("joypads: %s" % ("none" if pads.is_empty() else ", ".join(pads)))
	log_line("free_play %s, coins_per_credit %d, demo_sound %s" % [free_play, coins_per_credit, demo_sound])

static func log_line(text: String) -> void:
	print("[sundayelevens] " + text)

func read_pad(player: int) -> int:
	var joy := 0
	for k in BITS.size():
		if Input.is_physical_key_pressed(KEYS[player][k]) or Input.is_joy_button_pressed(player, BUTTONS[k]) \
				or (player == 1 and Input.get_connected_joypads().size() == 1 and Input.is_joy_button_pressed(0, BUTTONS_SHARED_P2[k])):
			joy |= BITS[k]
	var stick := Vector2(Input.get_joy_axis(player, JOY_AXIS_LEFT_X), Input.get_joy_axis(player, JOY_AXIS_LEFT_Y))
	if stick.x < -0.5: joy |= BTN_LEFT
	if stick.x > 0.5: joy |= BTN_RIGHT
	if stick.y < -0.5: joy |= BTN_UP
	if stick.y > 0.5: joy |= BTN_DOWN
	return joy

# Esc, or the cabinet's two exit buttons together
static func wants_quit() -> bool:
	if Input.is_physical_key_pressed(KEY_ESCAPE):
		return true
	var pads := Input.get_connected_joypads()
	# one shared joystick (Whirlwind): its exit combination arrives as a single button, mapped to guide by the launcher
	if pads.size() == 1 and Input.is_joy_button_pressed(pads[0], JOY_BUTTON_GUIDE):
		return true
	for device in pads:
		if Input.is_joy_button_pressed(device, JOY_BUTTON_LEFT_SHOULDER) and Input.is_joy_button_pressed(device, JOY_BUTTON_RIGHT_SHOULDER):
			return true
	return false
