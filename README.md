# MAME Project

Original arcade-style homebrew games that run in [MAME](https://www.mamedev.org/), to be played on an arcade cabinet next to the other MAME games.

## Games

| Game | Platform | Status |
|---|---|---|
| [Tin Sparrows](games/tin-sparrows/) - top-down squad shooter, 3 missions | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Dune Spikers](games/dune-spikers/) - two-a-side beach volleyball | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Noggin Volley](games/noggin-volley/) - one-against-one head volley in CGA colours | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Rooftop Rivals](games/rooftop-rivals/) - turn-based flower pot duel across the roofs | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Midnight Moggy](games/midnight-moggy/) - alley platformer with rooms to win | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Sigil Spire](games/sigil-spire/) - isometric adventure, 5 worlds of 10 connected rooms | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Scarlet Scarf](games/scarlet-scarf/) - adventure platformer, work in progress (13 screens) | Sega Mega Drive / Genesis | Prototype, tested in MAME 0.289 on Windows |
| [Sunday Sevens](games/sunday-sevens/) - seven-a-side football seen from above, work in progress | Sega Mega Drive / Genesis | Prototype, tested in MAME 0.289 on Windows |

Every game except Scarlet Scarf can be played by two: press Start on pad 2.

## Screenshots

| | | |
|:--:|:--:|:--:|
| [![Tin Sparrows](frontend/artwork/snap/tinsparrows.png)](games/tin-sparrows/)<br>Tin Sparrows | [![Dune Spikers](frontend/artwork/snap/dunespikers.png)](games/dune-spikers/)<br>Dune Spikers | [![Noggin Volley](frontend/artwork/snap/nogginvolley.png)](games/noggin-volley/)<br>Noggin Volley |
| [![Rooftop Rivals](frontend/artwork/snap/rooftoprivals.png)](games/rooftop-rivals/)<br>Rooftop Rivals | [![Midnight Moggy](frontend/artwork/snap/midnightmoggy.png)](games/midnight-moggy/)<br>Midnight Moggy | [![Sigil Spire](frontend/artwork/snap/sigilspire.png)](games/sigil-spire/)<br>Sigil Spire |
| [![Scarlet Scarf](frontend/artwork/snap/scarletscarf.png)](games/scarlet-scarf/)<br>Scarlet Scarf | [![Sunday Sevens](frontend/artwork/snap/sundaysevens.png)](games/sunday-sevens/)<br>Sunday Sevens |  |

Godot games (outside MAME, see [godot-games](godot-games/README.md)):

| | | |
|:--:|:--:|:--:|
| [![Sunday Elevens](frontend/artwork/snap/sundayelevens.png)](godot-games/sunday-elevens/)<br>Sunday Elevens | [![Sunday Elevens V](frontend/artwork/snap/sundayelevensv.png)](godot-games/sunday-elevens-vertical/)<br>Sunday Elevens V | [![Scrapstorm V](frontend/artwork/snap/scrapstormv.png)](godot-games/scrapstorm-verticale/)<br>Scrapstorm V |

The images are in-game captures kept in `frontend/artwork/snap/`; the menu and the cabinet use the same files.

## Game menu (Windows)

Double-click `menu.pyw`: pick a game by its marquee and preview, Enter starts it in MAME, Esc quits. It needs Python with Pillow. Like every `play.cmd`, it uses only the MAME installed in `mame/` by `setup-mame.ps1`. It is driven by mouse and keyboard only.

## Platform

MAME emulates existing hardware, so games are written for a machine it emulates: Mega Drive, built with [SGDK](https://github.com/Stephane-D/SGDK) and run as the `genesis` system (60 Hz, no BIOS needed). The earlier plan to use Godot was dropped because MAME cannot run Godot games.

## Target

- MAME 0.289 on the PC; GroovyMAME 0.289 on the cabinet (GroovyArcade, Attract-Mode Plus)
- Joystick, three buttons and start. A Mega Drive has no coin input.

**Not tested yet:** the cabinet. See [how to install on the cabinet](frontend/README.md).

## Layout

- `games/` - one folder per game
- `godot-games/` - [games made with Godot](godot-games/README.md), outside MAME
- `docs/` - [how we make games for MAME](docs/making-games.md)
- `frontend/` - how to install the games on the cabinet, previews and marquees
- `menu.pyw` - the Windows game menu
- `sync/` - session start sync between the two PCs
- `cabinet/` - ready-to-copy package with install script (rebuild it with `python frontend/make_cabinet.py`)
- `games/<game>/release/` - ready-made ROMs
- `tools/` - local SGDK, Java and Godot (not in the repository)

## Two PCs

Run `allinea-pc.cmd` once on each PC. Besides getting the missing tools, it installs a Claude Code session start hook (`sync/`): at every start it pulls this repository and the cabinet notes next to it, then reports missing tools and work that is not committed or pushed. It never commits or pushes. The hook runs an installed copy of `sync/session-sync.ps1`; after that script changes, run `sync/install-session-sync.ps1` again.

## Setup (Windows)

To play, get MAME 0.289 into `mame/` (not in the repository):

    powershell -ExecutionPolicy Bypass -File setup-mame.ps1

To build the games, run `powershell -ExecutionPolicy Bypass -File setup-sgdk.ps1` (steps 1 and 2 below) and install Python:

1. Extract [SGDK 2.11](https://github.com/Stephane-D/SGDK/releases/tag/v2.11) into `tools/sgdk/`.
2. Extract a Java 21 runtime (for example Eclipse Temurin JRE) into `tools/jre/`.
3. Install Python 3 with Pillow (Scarlet Scarf also needs NumPy).

## License

The code, graphics and documentation of this repository are under the [MIT License](LICENSE), except where noted:

- The ROMs are built with [SGDK](https://github.com/Stephane-D/SGDK) (MIT License).
- [Scarlet Scarf](games/scarlet-scarf/) uses motion capture data from the [CMU Graphics Lab Motion Capture Database](http://mocap.cs.cmu.edu/) (free for all uses, not to be resold directly; see its [README](games/scarlet-scarf/mocap/README.md)).
- [Scrapstorm V](godot-games/scrapstorm-verticale/) is a working copy of [Scrapstorm](https://github.com/stefanopattaro/scrapstorm-arcade) by Stefano (`stefanopattaro`), used with his consent; its license is the one of that repository.
