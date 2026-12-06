class_name Art
# Our own pixel art (drawn by tools/make_art.py), recoloured for each kit.

const PLAYERS := preload("res://art/players.png")
const BALL := preload("res://art/ball.png")
const MARKER := preload("res://art/marker.png")
const PITCH := preload("res://art/pitch.png")

# placeholder colours of the player sheet that every kit replaces
const SKIN := Color8(240, 188, 150)
const SKIN_DARK := Color8(186, 128, 92)
const HAIR := Color8(73, 36, 0)
# skin, shaded skin, hair
const LOOKS := [
	[Color8(240, 188, 150), Color8(186, 128, 92), Color8(60, 32, 8)],
	[Color8(244, 200, 164), Color8(196, 144, 106), Color8(214, 168, 70)],
	[Color8(150, 98, 66), Color8(108, 68, 46), Color8(22, 18, 16)],
]
const SHIRT := Color8(218, 36, 36)
const SHADE := Color8(146, 0, 0)
const SHORTS := Color8(255, 255, 255)
const SOCKS := Color8(218, 218, 218)
const STRIPE := Color8(255, 218, 218)

static func recolour(source: Texture2D, swap: Dictionary) -> ImageTexture:
	var image := source.get_image()
	image.convert(Image.FORMAT_RGBA8)
	for y in image.get_height():
		for x in image.get_width():
			var key := image.get_pixel(x, y).to_rgba32()
			if swap.has(key):
				image.set_pixel(x, y, swap[key])
	return ImageTexture.create_from_image(image)

static func player_sheets(kit: Dictionary) -> Array:
	return LOOKS.map(func(look): return recolour(PLAYERS, {
		SHIRT.to_rgba32(): kit.shirt,
		SHADE.to_rgba32(): kit.shade,
		SHORTS.to_rgba32(): kit.shorts,
		SOCKS.to_rgba32(): kit.socks,
		STRIPE.to_rgba32(): kit.stripe,
		SKIN.to_rgba32(): look[0],
		SKIN_DARK.to_rgba32(): look[1],
		HAIR.to_rgba32(): look[2],
	}))

# the pitch with some grain in the grass: no 16-colour limit here
static func pitch() -> ImageTexture:
	var image := PITCH.get_image()
	image.convert(Image.FORMAT_RGBA8)
	var grass := [Color8(58, 132, 44).to_rgba32(), Color8(50, 120, 38).to_rgba32()]
	var rng := RandomNumberGenerator.new()
	rng.seed = 7
	for y in image.get_height():
		for x in image.get_width():
			var colour := image.get_pixel(x, y)
			if colour.to_rgba32() in grass:
				var roll := rng.randf()
				if roll < 0.10:
					image.set_pixel(x, y, colour.lightened(0.05))
				elif roll < 0.20:
					image.set_pixel(x, y, colour.darkened(0.06))
	return ImageTexture.create_from_image(image)
