class_name PixelFont
# A 5x7 pixel font of our own. Each glyph is 7 rows of 5 bits, as two hexadecimal digits a row.

const GLYPHS := {
	"A": "0E11111F111111", "B": "1E11111E11111E", "C": "0E11101010110E", "D": "1E11111111111E",
	"E": "1F10101E10101F", "F": "1F10101E101010", "G": "0E11101713110F", "H": "1111111F111111",
	"I": "0E04040404040E", "J": "0702020202120C", "K": "11121418141211", "L": "1010101010101F",
	"M": "111B1515111111", "N": "11111915131111", "O": "0E11111111110E", "P": "1E11111E101010",
	"Q": "0E11111115120D", "R": "1E11111E141211", "S": "0F10100E01011E", "T": "1F040404040404",
	"U": "1111111111110E", "V": "11111111110A04", "W": "1111111515150A", "X": "11110A040A1111",
	"Y": "11110A04040404", "Z": "1F01020408101F",
	"0": "0E11131519110E", "1": "040C040404040E", "2": "0E11010204081F", "3": "1F02040201110E",
	"4": "02060A121F0202", "5": "1F101E0101110E", "6": "0608101E11110E", "7": "1F010204080808",
	"8": "0E11110E11110E", "9": "0E11110F01020C",
	"-": "0000001F000000", ":": "000C0C000C0C00", ".": "00000000000C0C", ",": "000000000C0408",
	"!": "04040404040004", "<": "02040810080402", ">": "08040201020408", "/": "00010204081000",
}

static func width(text: String, scale := 1) -> int:
	return (text.length() * 6 - 1) * scale

static func _glyphs(c: CanvasItem, text: String, at: Vector2i, colour: Color, scale: int) -> void:
	for i in text.length():
		var rows: String = GLYPHS.get(text[i], "")
		if rows.is_empty():
			continue
		for row in 7:
			var bits := rows.substr(row * 2, 2).hex_to_int()
			for column in 5:
				if bits & (16 >> column):
					c.draw_rect(Rect2(at.x + (i * 6 + column) * scale, at.y + row * scale, scale, scale), colour)

# text with a dark drop shadow; `x` is the centre when `centred`
static func draw(c: CanvasItem, text: String, x: int, y: int, colour := Color.WHITE, scale := 1, centred := true) -> void:
	var at := Vector2i(x - width(text, scale) / 2 if centred else x, y)
	_glyphs(c, text, at + Vector2i(1, 1), Color(0, 0, 0, 0.9), scale)
	_glyphs(c, text, at, colour, scale)
