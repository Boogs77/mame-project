#!/bin/sh
# Avvia Scrapstorm V sul cabinato VERTICALE a 15 kHz (GroovyArcade). NON PROVATO sul cabinato.
#
# Struttura attesa della cartella:
#   giochi-sala/
#     scrapstorm-v.sh        questo file
#     scrapstorm-v.x86_64  il gioco esportato (export Linux del progetto game/): non serve Godot
#     snap/                immagini di anteprima per Attract-Mode
#
# In alternativa all'eseguibile esportato, durante lo sviluppo:
#     scrapstorm-v/        il progetto Godot (la cartella "game" di scrapstorm-verticale)
#     godot                binario Godot 4.7 per Linux; se manca usa "godot" di sistema
#
# Il monitor del cabinato verticale e' un CRT a 15 kHz ruotato in senso orario; il modo video
# e' 1280x480 interlacciato (profilo arcade_15). Il gioco si disegna in piedi (240x320) e lo
# mostra ruotato in un quadro 320x240 stirato 4x2 (rotator.gd). Vedi SCHEDA-VERTICALE.md, 3.1.
# DA VERIFICARE: se X aggancia il modo 1280x480i (potrebbe servire una modeline o xrandr).
# Il cabinato ha solo ALSA (niente PulseAudio).
#
# Sul cabinato il front-end gira in KMS, cioe' senza X (ga.conf: video.backend=KMS), mentre Godot 4
# su Linux ha bisogno di X11. Se non c'e' un display, lo script avvia un server X solo per la durata
# del gioco e rientra in se stesso come suo client; all'uscita dal gioco X si chiude e il
# front-end riprende lo schermo. Sul "Mostro" X usava il solo 640x480 esposto dal VGA; qui il modo 1280x480i va verificato.
# Gli argomenti passano attraverso X in una variabile, perche' xinit usa "--" come separatore.

DIR="$(cd "$(dirname "$0")" && pwd)"

# Mappatura SDL della Whirlwind (un solo joystick USB, "Raspberry Pi Pico", per tutti e due i giocatori),
# presa dalla mappatura di MAME (cfg/default.cfg, JOYCODE_1_BUTTONn = b(n-1)); come per il "Mostro" ma per questa scheda.
#   P1: su b2, giu b3, sinistra b4, destra b5 | pulsanti 1,2,3 = b6,b7,b8 -> A,B,X | Start P1 b0 | gettone b22
#   uscita (Start P1 tenuto + Start P2, MAME UI_CANCEL) = b26 -> guide (il gioco esce con guide se c e un solo joystick)
# Il giocatore 2 NON e' mappabile qui: i giochi leggono P2 dal dispositivo 1, che non esiste (vedi nota nel report).
if [ -z "$SDL_GAMECONTROLLERCONFIG" ]; then
  SDL_GAMECONTROLLERCONFIG="0300421b8a2e00000f00000011010000,Whirlwind (Raspberry Pi Pico),a:b6,b:b7,x:b8,dpup:b2,dpdown:b3,dpleft:b4,dpright:b5,start:b0,back:b22,guide:b26,platform:Linux,"
  export SDL_GAMECONTROLLERCONFIG
fi

# Joystick: la Whirlwind e' UN SOLO joystick USB per tutti e due i giocatori; direzioni e pulsanti
# sono pulsanti, non assi (guida_cabinato_verticale.md, 6.3). La mappatura SDL dei Project Monster
# del "Mostro" qui NON vale e non e' stata scritta: serve il GUID della Whirlwind, da leggere sul
# cabinato (evtest/jstest), e un modo per far leggere al gioco i due giocatori sullo stesso
# dispositivo. Per vedere cosa arriva: scrapstorm-v.sh --input-log (le righe [input] nel log).
# SDL_GAMECONTROLLERCONFIG si puo' passare dall'esterno.

if [ -z "$DISPLAY" ] && [ -z "$WAYLAND_DISPLAY" ] && [ -z "$SCRAPSTORMV_IN_X" ] \
   && command -v xinit >/dev/null 2>&1; then
  SCRAPSTORMV_IN_X=1
  SCRAPSTORMV_ARGS="$*"
  export SCRAPSTORMV_IN_X SCRAPSTORMV_ARGS
  exec xinit "$DIR/scrapstorm-v.sh" -- /usr/bin/Xorg :0 -nolisten tcp -nocursor -keeptty \
       ${XDG_VTNR:+vt$XDG_VTNR}
fi

if [ -n "$SCRAPSTORMV_IN_X" ]; then
  # dentro X: ripristina gli argomenti originali
  # shellcheck disable=SC2086
  set -- $SCRAPSTORMV_ARGS
  xset -dpms s off 2>/dev/null
  # Senza window manager la richiesta di schermo intero di Godot non ha effetto e la finestra
  # resta 960x720 (si vede solo l'angolo in alto a sinistra): avvio openbox, lo stesso che
  # GroovyArcade usa nella sua modalita' X, e fisso comunque la finestra a 1280x480 in 0,0.
  command -v openbox >/dev/null 2>&1 && { openbox >/dev/null 2>&1 & sleep 1; }
  set -- --resolution 1280x480 --position 0,0 "$@"
fi

if [ -x "$DIR/scrapstorm-v.x86_64" ]; then
  exec "$DIR/scrapstorm-v.x86_64" --audio-driver ALSA "$@"
fi

if [ -x "$DIR/godot" ]; then
  GODOT="$DIR/godot"
else
  GODOT="godot"
fi
exec "$GODOT" --path "$DIR/scrapstorm-v" --audio-driver ALSA "$@"
