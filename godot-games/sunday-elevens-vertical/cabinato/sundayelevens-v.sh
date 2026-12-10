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

# Mappatura SDL della Whirlwind (un solo joystick USB, "Raspberry Pi Pico", per tutti e due i giocatori),
# presa dalla mappatura di MAME (cfg/default.cfg, JOYCODE_1_BUTTONn = b(n-1)); come per il "Mostro" ma per questa scheda.
#   P1: su b2, giu b3, sinistra b4, destra b5 | pulsanti 1,2,3 = b6,b7,b8 -> A,B,X | Start P1 b0 | gettone b22
#   uscita (Start P1 tenuto + Start P2, MAME UI_CANCEL) = b26 -> guide (il gioco esce con guide se c e un solo joystick)
#   P2 (stesso dispositivo): su b12, giu b13, sinistra b14, destra b15, pulsanti b16,b17, Start b1, gettone b23 -> paddle1-4, leftstick, rightstick, misc1, touchpad (letti da cabinet.gd)
if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
  SDL_GAMECONTROLLERCONFIG="0300421b8a2e00000f00000011010000,Whirlwind (Raspberry Pi Pico),a:b6,b:b7,x:b8,dpup:b2,dpdown:b3,dpleft:b4,dpright:b5,start:b0,back:b22,paddle1:b12,paddle2:b13,paddle3:b14,paddle4:b15,leftstick:b16,rightstick:b17,misc1:b1,touchpad:b23,guide:b26,platform:Linux,"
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
