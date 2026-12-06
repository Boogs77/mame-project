extends Node
## Grafica generata da codice: palette, sprite, font pixel, luce e pianeta.
## Ogni sprite e' una lista di righe; ogni carattere e' un colore della palette
## ('.' = trasparente). Per cambiare un disegno basta modificare le righe qui sotto.

const PAL := {
	"k": "0b0a1a", "w": "f4f1e8", "r": "e8423f", "o": "f7922f",
	"y": "ffd23f", "g": "5fd068", "c": "3fc9e0", "b": "2f5fd8",
	"p": "9b4fd6", "m": "e65fa8", "s": "8a8fa8", "d": "4a4e6a",
	"n": "8a5a3a", "l": "c9cde0", "t": "1d2a5a", "e": "2b1840",
}

const SHIP := ["......w......", ".....lcl.....", ".....lcl.....", "....llcll....",
	"..d.lsbsl.d..", "..dllbbblld..", ".dlsslllssld.", "dlsdllllldsld",
	"ls.dsdddsd.sl", "s...ddddd...s"]
const MINI := ["..c..", ".lcl.", "lsbsl", "d...d"]
const MOD := ["..w..", ".dsd.", "dlold", "dlold", ".dsd."]
const SCRAP := ["..n.s..", ".nsdsl.", "ndlsdsn", ".sdnds.", "..s.n.."]
const CLAW := [".od.ddd.do.", ".osdlyldso.", "..sllklls..", "..dslllsd..", "...d.o.d..."]
const CAN := ["..sllls..", ".dgggggd.", ".dgwgwgd.", ".dgkgkgd.", ".dgggggd."]
const PROP := ["...ddd...", "..dpppd..", ".dpmwmpd.", ".dppkppd.", "..dpppd..", "...d.d..."]
const CLAW_ROWS := ["....dsd....", "...dlsld...", "..ddsssdd..", ".dsd...dsd.", "ds.......sd",
	"s.........s", "so.......os"]

# Font 5x7: ogni numero e' una riga, bit 16 = pixel a sinistra.
const FONT := {
	"A": [14,17,17,31,17,17,17], "B": [30,17,17,30,17,17,30], "C": [14,17,16,16,16,17,14],
	"D": [30,17,17,17,17,17,30], "E": [31,16,16,30,16,16,31], "F": [31,16,16,30,16,16,16],
	"G": [14,17,16,23,17,17,15], "H": [17,17,17,31,17,17,17], "I": [14,4,4,4,4,4,14],
	"J": [7,2,2,2,2,18,12], "K": [17,18,20,24,20,18,17], "L": [16,16,16,16,16,16,31],
	"M": [17,27,21,21,17,17,17], "N": [17,17,25,21,19,17,17], "O": [14,17,17,17,17,17,14],
	"P": [30,17,17,30,16,16,16], "Q": [14,17,17,17,21,18,13], "R": [30,17,17,30,20,18,17],
	"S": [15,16,16,14,1,1,30], "T": [31,4,4,4,4,4,4], "U": [17,17,17,17,17,17,14],
	"V": [17,17,17,17,17,10,4], "W": [17,17,17,21,21,21,10], "X": [17,17,10,4,10,17,17],
	"Y": [17,17,10,4,4,4,4], "Z": [31,1,2,4,8,16,31],
	"0": [14,17,19,21,25,17,14], "1": [4,12,4,4,4,4,14], "2": [14,17,1,2,4,8,31],
	"3": [31,2,4,2,1,17,14], "4": [2,6,10,18,31,2,2], "5": [31,16,30,1,1,17,14],
	"6": [6,8,16,30,17,17,14], "7": [31,1,2,4,8,8,8], "8": [14,17,17,14,17,17,14],
	"9": [14,17,17,15,1,2,12],
	".": [0,0,0,0,0,12,12], ",": [0,0,0,0,12,4,8], ":": [0,12,12,0,12,12,0],
	"-": [0,0,0,31,0,0,0], "!": [4,4,4,4,4,0,4], "?": [14,17,1,2,4,0,4],
	"/": [0,1,2,4,8,16,0], "'": [4,4,8,0,0,0,0], "+": [0,4,4,31,4,4,0],
	"_": [0,0,0,0,0,0,31], "=": [0,0,31,0,31,0,0], "(": [2,4,8,8,8,4,2],
	")": [8,4,2,2,2,4,8], "<": [2,4,8,16,8,4,2], ">": [8,4,2,1,2,4,8],
}

var col := {}
var tex := {}
var foe := []      # foe[tipo][fotogramma]
var glyph := {}
var light: Texture2D
var logo: Texture2D


func _ready() -> void:
	for k in PAL:
		col[k] = Color("#" + PAL[k])
	tex["ship1"] = _mk(SHIP)
	tex["ship2"] = _mk(SHIP, {"c": "m", "b": "p"})
	tex["mini1"] = _mk(MINI)
	tex["mini2"] = _mk(MINI, {"c": "m", "b": "p"})
	tex["mod"] = _mk(MOD)
	tex["scrap0"] = _mk(SCRAP)
	var flipped := []
	for r in SCRAP:
		flipped.append((r as String).reverse())
	tex["scrap1"] = _mk(flipped)
	foe = [
		[_mk([".o.......o.", "oo.......oo"] + CLAW + [".....y....."]),
		 _mk(["..o.....o..", ".oo.....oo."] + CLAW + ["....yoy...."])],
		[_mk(CAN + ["b.dllld.b", "bb.dsd.bb", "b..sls..b", "...o.o..."]),
		 _mk(CAN + ["..dllld..", ".b.dsd.b.", "bb.sls.bb", "...y.y..."])],
		[_mk(["sll.d.lls"] + PROP), _mk(["..lsdsl.."] + PROP)],
	]
	# 3 = lattina corazzata (due colpi), 4 = elica kamikaze (punta il giocatore)
	var arm := {"g": "s", "w": "r", "b": "o"}
	foe.append([_mk(CAN + ["b.dllld.b", "bb.dsd.bb", "b..sls..b", "...o.o..."], arm),
		_mk(CAN + ["..dllld..", ".b.dsd.b.", "bb.sls.bb", "...y.y..."], arm)])
	var kam := {"p": "r", "m": "o"}
	foe.append([_mk(["sll.d.lls"] + PROP, kam), _mk(["..lsdsl.."] + PROP, kam)])
	tex["claw0"] = _mk(CLAW_ROWS)
	tex["claw1"] = _mk(CLAW_ROWS, {"o": "m"})
	for sz in [2, 1]:
		for f in 2:
			tex["rock%d_%d" % [sz, f]] = _make_rock(16 if sz == 2 else 10, 1.3 + sz, f == 1)
	_make_boss()
	_make_core()
	for ch in FONT:
		var img := Image.create_empty(5, 7, false, Image.FORMAT_RGBA8)
		var rows: Array = FONT[ch]
		for y in 7:
			for x in 5:
				if int(rows[y]) & (16 >> x):
					img.set_pixel(x, y, Color.WHITE)
		glyph[ch] = ImageTexture.create_from_image(img)
	_make_light()
	_make_planet()
	_make_logo()


func c(k: String) -> Color:
	return col[k]


func _mk(rows: Array, swap := {}) -> ImageTexture:
	var h := rows.size()
	var w := (rows[0] as String).length()
	var img := Image.create_empty(w, h, false, Image.FORMAT_RGBA8)
	for y in h:
		var r: String = rows[y]
		for x in w:
			var ch := r[x]
			if ch != ".":
				img.set_pixel(x, y, col[swap.get(ch, ch)])
	return ImageTexture.create_from_image(img)


## Larghezza in pixel di un testo (cella 6x8).
func text_width(s: String, sc := 1) -> int:
	return (s.length() * 6 - 1) * sc


## Disegna un testo col font pixel. align: 0 sinistra, 1 centro, 2 destra.
func text(ci: CanvasItem, s: String, x: float, y: float, color: Color, align := 0, sc := 1) -> void:
	var w := text_width(s, sc)
	var px := x
	if align == 1:
		px = x - w / 2.0
	elif align == 2:
		px = x - w
	px = roundf(px)
	for i in s.length():
		var g = glyph.get(s[i])
		if g:
			ci.draw_texture_rect(g, Rect2(px + i * 6 * sc, y, 5 * sc, 7 * sc), false, color)


func _make_light() -> void:
	var g := Gradient.new()
	g.set_color(0, Color(1, 1, 1, 1))
	g.set_color(1, Color(1, 1, 1, 0))
	var gt := GradientTexture2D.new()
	gt.gradient = g
	gt.fill = GradientTexture2D.FILL_RADIAL
	gt.fill_from = Vector2(0.5, 0.5)
	gt.fill_to = Vector2(1.0, 0.5)
	gt.width = 64
	gt.height = 64
	light = gt


func _make_planet() -> void:
	var img := Image.create_empty(96, 96, false, Image.FORMAT_RGBA8)
	var bayer := [[0, 2], [3, 1]]
	var cs := ["e", "t", "p", "m", "o"]
	var r := 44.0
	for y in 96:
		for x in 96:
			var dx := x - 48.0
			var dy := y - 48.0
			var d := dx * dx + dy * dy
			if d > r * r:
				continue
			var nz := sqrt(1.0 - d / (r * r))
			var v := nz * 0.55 + (-dx - dy) / r * 0.35 + sin(dy * 0.35 + dx * 0.08) * 0.12
			v = v * 4.0 + bayer[y & 1][x & 1] / 4.0 - 0.3
			img.set_pixel(x, y, col[cs[clampi(int(floor(v)), 0, 4)]])
	tex["planet"] = ImageTexture.create_from_image(img)


## Blocco di rottame: sagoma irregolare con ombreggiatura retinata e qualche rivetto.
func _make_rock(n: int, seed_v: float, flip: bool) -> ImageTexture:
	var img := Image.create_empty(n, n, false, Image.FORMAT_RGBA8)
	var r := n / 2.0 - 0.5
	var c := n / 2.0 - 0.5
	var bayer := [[0, 2], [3, 1]]
	var shades := ["d", "n", "s", "l"]
	for y in n:
		for x in n:
			var dx := x - c
			var dy := y - c
			var a := atan2(dy, dx)
			var rr := r * (0.8 + 0.12 * sin(3.0 * a + seed_v) + 0.08 * sin(7.0 * a + seed_v * 2.0))
			var d := sqrt(dx * dx + dy * dy)
			if d > rr:
				continue
			var k := "d"
			if d < rr - 1.2:
				var v: float = (-dx - dy) / (r * 2.0) + 0.5 + bayer[y & 1][x & 1] / 8.0
				k = shades[clampi(int(v * 4.0), 0, 3)]
			img.set_pixel(x, y, col[k])
	for p in [Vector2i(int(c) - 2, int(c) - 1), Vector2i(int(c) + 2, int(c) + 2)]:
		if img.get_pixel(p.x, p.y).a > 0:
			img.set_pixel(p.x, p.y, col["o"])
	if flip:
		img.flip_x()
		img.flip_y()
	return ImageTexture.create_from_image(img)


## La Gru: scafo 48x18 con cabina, finestrini, fascia a strisce di pericolo e vano del nucleo.
func _make_boss() -> void:
	var w := 48
	var hw := [7, 7, 8, 8, 14, 14, 24, 24, 24, 24, 24, 24, 21, 21, 21, 13, 13, 13]
	var img := Image.create_empty(w, hw.size(), false, Image.FORMAT_RGBA8)
	for y in hw.size():
		var half: int = hw[y]
		var x0 := 24 - half
		var x1 := 24 + half - 1
		for x in range(x0, x1 + 1):
			var k := "s"
			if x == x0 or x == x1:
				k = "d"
			elif y == 0 or int(hw[y - 1]) < half:
				k = "l"
			elif y == 12 or y == 13:
				k = "y" if (x + y) % 6 < 3 else "k"
			elif y == 2 and x % 3 == 0:
				k = "c"
			elif y == 15 or y == 16:
				k = "d"
			img.set_pixel(x, y, col[k])
	for x in [14, 15, 32, 33]:
		img.set_pixel(x, 17, col["o"])
	for y in range(3, 16):
		for x in range(17, 31):
			var dx := x - 23.5
			var dy := y - 9.0
			if dx * dx + dy * dy <= 34.0:
				img.set_pixel(x, y, col["k"])
	tex["boss"] = ImageTexture.create_from_image(img)


## Nucleo della Gru, due fotogrammi pulsanti.
func _make_core() -> void:
	for f in 2:
		var img := Image.create_empty(11, 11, false, Image.FORMAT_RGBA8)
		for y in 11:
			for x in 11:
				var d := Vector2(x - 5, y - 5).length()
				if d > 5.3:
					continue
				var k := "d"
				if d < 1.6:
					k = "w"
				elif d < 3.0:
					k = "m" if f == 0 else "o"
				elif d <= 4.3:
					k = "r" if f == 0 else "m"
				img.set_pixel(x, y, col[k])
		tex["core%d" % f] = ImageTexture.create_from_image(img)


## Logo: scritta nel font pixel con bande giallo/arancio/rosso e ombra marrone.
func _make_logo() -> void:
	var s := "SCRAPSTORM"
	var w := text_width(s) + 1
	var mask := {}
	for i in s.length():
		var rows: Array = FONT[s[i]]
		for y in 7:
			for x in 5:
				if int(rows[y]) & (16 >> x):
					mask[Vector2i(i * 6 + x, y)] = true
	var img := Image.create_empty(w, 8, false, Image.FORMAT_RGBA8)
	for y in 8:
		for x in w:
			if mask.has(Vector2i(x, y)):
				img.set_pixel(x, y, col["y"] if y < 2 else (col["o"] if y < 4 else col["r"]))
			elif mask.has(Vector2i(x - 1, y - 1)):
				img.set_pixel(x, y, col["n"])
	logo = ImageTexture.create_from_image(img)
