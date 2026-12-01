# MAME Project

Original arcade-style games made with [Godot](https://godotengine.org/), to be played on an arcade cabinet next to MAME games.

**Note:** MAME emulates existing hardware and cannot run Godot games. The games here are native Linux programs, meant to be started from the same front-end that starts MAME.

## Target (planned)

- Cabinet running GroovyArcade (Linux) with the Attract-Mode Plus front-end
- Joystick, buttons, coin and start controls
- Low resolution (320x240 to start with) for a CRT monitor

**Status:** just created, no games yet. Godot export, video modes and graphics card support still have to be tested on the cabinet.

## Layout

- `games/` - one Godot project per game
- `frontend/` - files to add the games to Attract-Mode Plus
