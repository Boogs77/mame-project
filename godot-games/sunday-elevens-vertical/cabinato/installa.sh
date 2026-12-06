#!/bin/sh
# Copy Sunday Elevens V next to the other native games of the cabinet. Run on the cabinet, in this folder.
#   sh installa.sh [destination]        default: ~/giochi-sala
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
DEST="${1:-$HOME/giochi-sala}"

mkdir -p "$DEST/snap"
cp "$HERE/sundayelevens-v.x86_64" "$HERE/sundayelevens-v.sh" "$DEST/"
cp "$HERE/snap/sundayelevens-v.png" "$DEST/snap/"
chmod +x "$DEST/sundayelevens-v.x86_64" "$DEST/sundayelevens-v.sh"

echo "Copied to $DEST"
echo "Try it:      $DEST/sundayelevens-v.sh --print-fps -- --input-log --safe-area"
echo "Then in Attract-Mode: Configure > Emulators > Giochi-Sala > Generate Collection/Rom List"
