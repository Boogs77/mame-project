class_name Teams
# Italian cities in their traditional colours (no club names or badges), then four invented clubs.
# name, colours, shirt, shade, stripe, shorts, socks (hex RGB), family of look-alike kits

const LIST := [
	["BERGAMO", "BLACK AND BLUE", "1f49b0", "123070", "151515", "151515", "151515", "blueblack"],
	["BOLOGNA", "RED AND BLUE", "b3132b", "6e0a1a", "16285c", "f2f2f2", "16285c", "redblue"],
	["CAGLIARI", "RED AND BLUE", "b3132b", "6e0a1a", "16285c", "16285c", "f2f2f2", "redblue"],
	["COMO", "ROYAL BLUE", "2457c5", "163a8a", "2457c5", "f2f2f2", "f2f2f2", "blue"],
	["FIRENZE", "VIOLET", "6b2fa8", "441a70", "6b2fa8", "6b2fa8", "6b2fa8", "violet"],
	["FROSINONE", "YELLOW AND BLUE", "ffd200", "b8920a", "ffd200", "1f49b0", "ffd200", "yellow"],
	["GENOVA", "RED AND BLUE", "b3132b", "6e0a1a", "16285c", "16285c", "16285c", "redblue"],
	["LECCE", "YELLOW AND RED", "ffd200", "b8920a", "d8151f", "d8151f", "ffd200", "yellow"],
	["MILANO RN", "RED AND BLACK", "d8151f", "8c0d14", "151515", "f2f2f2", "151515", "redblack"],
	["MILANO NA", "BLACK AND BLUE", "1668d8", "0c4596", "151515", "151515", "151515", "blueblack"],
	["MONZA", "RED AND WHITE", "e3122f", "99081d", "e3122f", "f2f2f2", "e3122f", "red"],
	["NAPOLI", "SKY BLUE", "1fa7e8", "1274a8", "1fa7e8", "f2f2f2", "f2f2f2", "blue"],
	["PARMA", "WHITE AND BLACK", "f2f2f2", "b4b4b4", "f2f2f2", "151515", "f2f2f2", "white"],
	["ROMA GR", "YELLOW AND DARK RED", "8e1220", "5c0a14", "8e1220", "f2f2f2", "f0a000", "red"],
	["ROMA BC", "WHITE AND PALE BLUE", "93d3f5", "5fa0c4", "93d3f5", "f2f2f2", "f2f2f2", "blue"],
	["SASSUOLO", "GREEN AND BLACK", "119448", "096030", "151515", "151515", "151515", "green"],
	["TORINO BN", "WHITE AND BLACK", "f2f2f2", "b4b4b4", "151515", "f2f2f2", "f2f2f2", "white"],
	["TORINO GR", "MAROON", "7a1f2b", "4c1019", "7a1f2b", "f2f2f2", "151515", "red"],
	["UDINE", "WHITE AND BLACK", "f2f2f2", "b4b4b4", "151515", "151515", "f2f2f2", "white"],
	["VENEZIA", "BLACK ORANGE GREEN", "1c1c1c", "080808", "f26a10", "151515", "128a52", "dark"],
	["REDBRICK", "INVENTED CLUB", "d8151f", "8c0d14", "d8151f", "f2f2f2", "d8151f", "red"],
	["BLUEHERON", "INVENTED CLUB", "1f49d0", "143090", "1f49d0", "f2f2f2", "1f49d0", "blue"],
	["GREENGAGE", "INVENTED CLUB", "f2f2f2", "b4b4b4", "f2f2f2", "1c7a3a", "f2f2f2", "white"],
	["NIGHTOWLS", "INVENTED CLUB", "4a4a52", "2a2a30", "4a4a52", "26262c", "a840b0", "dark"],
]

static func make_kit(row: Array) -> Dictionary:
	return {"shirt": Color(row[2]), "shade": Color(row[3]), "stripe": Color(row[4]),
		"shorts": Color(row[5]), "socks": Color(row[6]), "family": row[7]}

# kits for the two sides and the goalkeepers
static func kits(a: int, b: int) -> Array:
	var home := make_kit(LIST[a])
	var away := make_kit(LIST[b])
	if home.family == away.family:
		if away.family == "white":
			away = make_kit(["", "", "1b2a66", "101a40", "1b2a66", "1b2a66", "1b2a66", "dark"])
		else:
			away = make_kit(["", "", "f2f2f2", "b4b4b4", "f2f2f2", "f2f2f2", "f2f2f2", "white"])
	var keeper := ["", "", "ffd200", "b8920a", "ffd200", "222222", "ffd200", "keeper"]
	if home.family == "yellow" or away.family == "yellow":
		keeper = ["", "", "5ee060", "2c9a34", "5ee060", "222222", "5ee060", "keeper"]
	return [home, away, make_kit(keeper)]
