#!/usr/bin/env sh
# Add our homebrew games to the cabinet. Run as the cabinet user, from this folder.
# It only adds new files: existing MAME ROMs, lists and attract.cfg are not touched.
set -e
here="$(cd "$(dirname "$0")" && pwd)"
dest="${DEST:-$HOME/shared/homebrew}"
mame="${MAME:-groovymame}"
# Rotation options for the vertical games (HomebrewVerticali). -rol puts them upright on a normal
# (horizontal) monitor: PC, Mostro. On the vertical cabinet the right options are still to be found: try
#   VERT_ARGS="-norol -flipx -flipy"   then   VERT_ARGS="-rol"   (see LEGGIMI.md)
vert_args="${VERT_ARGS:--rol}"

mkdir -p "$dest/roms" "$dest/snap" "$dest/marquee"
cp "$here"/roms/*.bin "$dest/roms/"
cp "$here"/snap/*.png "$dest/snap/"
cp "$here"/marquee/*.png "$dest/marquee/"
echo "Games copied to $dest"

# Find the Attract-Mode configuration folder (the one with emulators/ in it).
attract="$ATTRACT_DIR"
if [ -z "$attract" ]; then
    for d in "$HOME/.attract" "$HOME/shared/frontends/attract" "$HOME/shared/configs/attract" "$HOME/.attractplus"; do
        if [ -d "$d/emulators" ]; then attract="$d"; break; fi
    done
fi
if [ -z "$attract" ] || [ ! -d "$attract/emulators" ]; then
    echo "Attract-Mode folder not found. Run again as: ATTRACT_DIR=/path/to/it sh install.sh"
    exit 1
fi

emulator="$attract/emulators/Homebrew.cfg"
romlist="$attract/romlists/Homebrew.txt"
for f in "$emulator" "$romlist"; do
    if [ -e "$f" ]; then cp "$f" "$f.bak"; echo "Old $f saved as $f.bak"; fi
done
mkdir -p "$attract/romlists"
cat > "$emulator" <<EOF
executable           $mame
args                 genesis -cart "[romfilename]"
rompath              $dest/roms
romext               .bin
system               Sega Genesis
artwork    marquee         $dest/marquee
artwork    snap            $dest/snap
EOF
cp "$here/Homebrew.txt" "$romlist"
echo "Emulator and game list written in $attract"

# The vertical versions: their own emulator (rotation options) and list.
emulator_v="$attract/emulators/HomebrewVerticali.cfg"
romlist_v="$attract/romlists/HomebrewVerticali.txt"
for f in "$emulator_v" "$romlist_v"; do
    if [ -e "$f" ]; then cp "$f" "$f.bak"; echo "Old $f saved as $f.bak"; fi
done
cat > "$emulator_v" <<EOF
executable           $mame
args                 genesis $vert_args -cart "[romfilename]"
rompath              $dest/roms
romext               .bin
system               Sega Genesis
artwork    marquee         $dest/marquee
artwork    snap            $dest/snap
EOF
cp "$here/HomebrewVerticali.txt" "$romlist_v"
echo "Vertical games list written (MAME options: $vert_args)"
echo
echo "Test one game first:  $mame genesis -cart $dest/roms/tinsparrows.bin"
echo "A vertical one:  $mame genesis $vert_args -cart $dest/roms/tinsparrowsv.bin"
echo "Then in Attract-Mode: Configure > Displays > add a display named I NOSTRI GIOCHI"
echo "and choose the collection/rom list 'Homebrew' (and 'HomebrewVerticali') and a layout."
