#!/bin/sh
# Start Sunday Elevens on the cabinet (GroovyArcade).
# Same method as Stefano's scrapstorm.sh (https://github.com/stefanopattaro/scrapstorm-arcade),
# which was tried on the cabinet.
#
# Expected files, in the folder used for the other native games:
#   giochi-sala/
#     sundayelevens-v.sh        this file
#     sundayelevens-v.x86_64    the exported game: Godot is not needed
#     snap/sundayelevens-v.png  preview for Attract-Mode
#
# The monitor is a 31 kHz CRT fixed at 1280x480: the game (320x240, integer scale) is exactly
# doubled, with no change of video mode. The cabinet has ALSA only.

DIR="$(cd "$(dirname "$0")" && pwd)"

# SDL mapping of the cabinet joysticks (two identical units, one per player), raw numbering:
#   b0 button 1 -> A      b1 button 2 -> B      b4 button 3 -> X      b2 button 4 -> Y
#   b14 START -> Start    b15 COIN -> Back      b6 + b7 exit -> left + right shoulder
if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
  SDL_GAMECONTROLLERCONFIG="0300dffad80400005e00000011010000,Diego & Stefano Project Monster Joystick,a:b0,b:b1,x:b4,y:b2,back:b15,start:b14,leftshoulder:b6,rightshoulder:b7,leftx:a0,lefty:a1,platform:Linux,"
  export SDL_GAMECONTROLLERCONFIG
fi

# Without a display (front-end on KMS) start an X server only for the game and come back as its client.
# The arguments travel in a variable because xinit uses "--" as a separator.
if [ -z "$DISPLAY" ] && [ -z "$WAYLAND_DISPLAY" ] && [ -z "$SUNDAYELEVENS_IN_X" ] \
   && command -v xinit >/dev/null 2>&1; then
  SUNDAYELEVENS_IN_X=1
  SUNDAYELEVENS_ARGS="$*"
  export SUNDAYELEVENS_IN_X SUNDAYELEVENS_ARGS
  exec xinit "$DIR/sundayelevens-v.sh" -- /usr/bin/Xorg :0 -nolisten tcp -nocursor -keeptty \
       ${XDG_VTNR:+vt$XDG_VTNR}
fi

if [ -n "$SUNDAYELEVENS_IN_X" ]; then
  # inside X: restore the arguments
  # shellcheck disable=SC2086
  set -- $SUNDAYELEVENS_ARGS
  xset -dpms s off 2>/dev/null
  # without a window manager the full screen request has no effect
  command -v openbox >/dev/null 2>&1 && { openbox >/dev/null 2>&1 & sleep 1; }
  set -- --resolution 1280x480 --position 0,0 "$@"
fi

exec "$DIR/sundayelevens-v.x86_64" --audio-driver ALSA "$@"
