# Installing on the cabinet (not tested yet)

Target: GroovyArcade with GroovyMAME 0.289 and Attract-Mode Plus. No BIOS is needed.

## 1. Copy the ROM

The file is [tinsparrows.bin](../games/tin-sparrows/release/tinsparrows.bin). Keep it outside the MAME ROM folder, for example:

```
mkdir -p /home/arcade/shared/roms/homebrew
cp tinsparrows.bin /home/arcade/shared/roms/homebrew/
```

## 2. Try it from a terminal

```
groovymame genesis -cart /home/arcade/shared/roms/homebrew/tinsparrows.bin
```

Use the cabinet's own MAME command if it differs. Check:

- the game starts and the picture fits the monitor
- joystick, three buttons (A fire, B grenade, C hold aim) and start
- sound
- how to quit back to the front-end

## 3. Add it to Attract-Mode Plus (only if step 2 works)

Add a separate emulator, so the existing MAME list is not touched. Back up the Attract-Mode Plus configuration first. Copy an existing file in the Attract-Mode Plus `emulators` folder as a model and set:

```
args                 genesis -cart "[romfilename]"
rompath              /home/arcade/shared/roms/homebrew
romext               .bin
system               Sega Genesis
```

Then generate the romlist for it and add a display.
