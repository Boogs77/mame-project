extends Node2D
## Scrapstorm V per il cabinato verticale (SCHEDA-VERTICALE.md, 3.1).
## Il gioco vero (main.tscn) disegna in una SubViewport 240x320 "in piedi"; qui viene mostrato
## ruotato di 90 gradi in un quadro logico 320x240. Il progetto stira poi quel quadro in modo
## non uniforme (stretch canvas_items, aspetto "ignore"): 1280x480 = 4 pixel in larghezza x
## 2 righe per ogni pixel logico, cioe' pixel quadrati sul tubo 4:3.
## I comandi non vengono ruotati: su e' su, la rotazione riguarda solo l'immagine.
##
## Opzioni dopo "--" (oltre a quelle di main.gd):
##   --rot=ccw|cw   verso della rotazione (predefinito ccw; da confermare sul cabinato)
##   --rotshot=file.png   salva il quadro ruotato (320x240 logico) dopo --frames=N ed esce

const GAME_SIZE := Vector2i(240, 320)

var _sv: SubViewport
var _rotshot := ""
var _rot_frames := 0
var _frame := 0
var _done := false


func _ready() -> void:
	var args := {}
	for a in OS.get_cmdline_user_args():
		var kv := (a as String).trim_prefix("--").split("=", true, 1)
		args[kv[0]] = kv[1] if kv.size() > 1 else "1"
	_sv = SubViewport.new()
	_sv.size = GAME_SIZE
	_sv.canvas_item_default_texture_filter = Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_NEAREST
	_sv.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	_sv.handle_input_locally = false
	add_child(_sv)
	_sv.add_child(load("res://main.tscn").instantiate())
	var spr := Sprite2D.new()
	spr.texture = _sv.get_texture()
	spr.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	spr.position = Vector2(160, 120)
	spr.rotation = PI / 2.0 if str(args.get("rot", "ccw")) == "cw" else -PI / 2.0
	add_child(spr)
	if args.has("rotshot"):
		_rotshot = args["rotshot"]
		_rot_frames = int(args.get("frames", "240"))


## Gli eventi arrivano alla finestra principale: li passo al gioco (serve al registro --input-log).
func _input(event: InputEvent) -> void:
	_sv.push_input(event, true)


func _process(_delta: float) -> void:
	_frame += 1
	if _rotshot != "" and not _done and _frame >= _rot_frames:
		_done = true
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(_rotshot)
		get_tree().quit()
