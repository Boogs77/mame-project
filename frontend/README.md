# Installing on the cabinet (not tested yet)

The quickest way is the package in [cabinet/](../cabinet/LEGGIMI.md). The steps below do the same by hand.

Target: GroovyArcade with GroovyMAME 0.289 and Attract-Mode Plus. No BIOS is needed.

## 1. Copy the ROMs

| Game | File | Name on the cabinet |
|---|---|---|
| Tin Sparrows | [tinsparrows.bin](../games/tin-sparrows/release/tinsparrows.bin) | `tinsparrows.bin` |
| Dune Spikers | [dunespikers.bin](../games/dune-spikers/release/dunespikers.bin) | `dunespikers.bin` |
| Noggin Volley | [nogginvolley.bin](../games/noggin-volley/release/nogginvolley.bin) | `nogginvolley.bin` |
| Rooftop Rivals | [rooftoprivals.bin](../games/rooftop-rivals/release/rooftoprivals.bin) | `rooftoprivals.bin` |

Keep them outside the MAME ROM folder:

```
mkdir -p /home/arcade/shared/roms/homebrew
cp *.bin /home/arcade/shared/roms/homebrew/
```

## 2. Try each one from a terminal

```
groovymame genesis -cart /home/arcade/shared/roms/homebrew/tinsparrows.bin
```

Use the cabinet's own MAME command if it differs. Check:

- the game starts and the picture fits the monitor
- joystick, buttons A, B, C and start (and the second player's controls)
- sound
- how to quit back to the front-end

## 3. Add it to Attract-Mode Plus (only for the games that passed step 2)

Add a separate emulator, so the existing MAME list is not touched. Back up the Attract-Mode Plus configuration first. Copy an existing file in the Attract-Mode Plus `emulators` folder as a model and set:

```
args                 genesis -cart "[romfilename]"
rompath              /home/arcade/shared/roms/homebrew
romext               .bin
system               Sega Genesis
```

Then generate the romlist for it and add a display.

## Previews and marquees

`artwork/snap/<romname>.png` are in-game screenshots and `artwork/marquee/<romname>.png` are the name banners (`python make_marquees.py` redraws them). The file names match the ROM names, so in Attract-Mode Plus point the new emulator's artwork entries to these two folders:

```
artwork    snap       <path>/artwork/snap
artwork    marquee    <path>/artwork/marquee
```
