extends SceneTree
# Saves screenshots of the title and of a match played by the computer, then quits.
# godot --path godot-games/sunday-elevens -s res://tools/shots.gd -- <output folder> --windowed

var main: Node
var tick := 0

func _initialize() -> void:
	main = load("res://main.tscn").instantiate()
	root.add_child(main)
	physics_frame.connect(_on_tick)

func _on_tick() -> void:
	tick += 1
	if tick == 60: _save("title")
	if tick == 65: main.insert_coin()
	if tick == 70: main.start_match(1 if "--human" in OS.get_cmdline_user_args() else 0)
	if tick in [110, 500, 1100, 1700]: _save("play%d" % tick)
	if tick == 3000:
		print("state %d half %d score %s" % [main.state, main.half, main.score])
		quit()

func _save(file: String) -> void:
	await RenderingServer.frame_post_draw
	root.get_texture().get_image().save_png(OS.get_cmdline_user_args()[0].path_join(file + ".png"))
