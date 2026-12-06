# I nostri giochi per il cabinato

Dieci giochi (otto orizzontali e due versioni verticali, vedi sotto): Tin Sparrows, Dune Spikers, Noggin Volley, Rooftop Rivals, Midnight Moggy, Sigil Spire, Scarlet Scarf (prototipo), Sunday Sevens (prototipo di calcio). Facoltativi: si installano solo se si decide di metterli.

**Non ancora provato sul cabinato.** Lo script è stato provato solo sul PC, con cartelle finte.

## Cosa c'è

* `roms/` le dieci ROM (Mega Drive, nessun BIOS)
* `snap/` le anteprime, `marquee/` le insegne col nome
* `Homebrew.txt` l'elenco per Attract-Mode Plus; `HomebrewVerticali.txt` quello delle versioni verticali
* `install.sh` lo script di installazione

## Installazione

1. Copiare tutta questa cartella su una chiavetta, poi sul cabinato.
2. Nel terminale del cabinato, dentro la cartella: `sh install.sh`
3. Provare un gioco col comando che lo script stampa. Se non parte, fermarsi qui e annotare l'errore.
4. In Attract-Mode aggiungere un display (per esempio **I NOSTRI GIOCHI**) con l'elenco `Homebrew`.

Lo script copia i file in `~/shared/homebrew` e aggiunge un emulatore e un elenco chiamati `Homebrew`. Non modifica le ROM di MAME, gli elenchi esistenti né `attract.cfg`. Prima di usare il menu di Attract-Mode conviene fare una copia della sua configurazione.

## Per togliere tutto

Eliminare il display dal menu, poi `~/shared/homebrew` e i file `emulators/Homebrew.cfg` e `romlists/Homebrew.txt` nella cartella di Attract-Mode.

## Comandi

Joystick, tre pulsanti (A, B, C) e Start. Un Mega Drive non ha l'ingresso gettoni: si parte con Start. Scarlet Scarf è per un giocatore (comandi: A salto, B passo cauto e appiglio in aria, giù accovaccia). Negli altri si può giocare in due, premendo Start sul secondo comando: sfida diretta in Tin Sparrows (duello), Dune Spikers, Noggin Volley e Rooftop Rivals; a turni in Midnight Moggy e Sigil Spire. Sunday Sevens: A passa, tenuto tira, senza palla scivolata; B palla alta.

## Versioni verticali (Tin Sparrows V, Sunday Sevens V)

Sono le stesse ROM Mega Drive con arte e testi ruotati: sullo schermo verticale (224x320) il gioco sta in piedi. Hanno un elenco e un emulatore a parte (`HomebrewVerticali`), perche' MAME deve ruotare l'immagine.

* **Su un monitor normale (PC, Mostro):** `-rol` le mette in piedi. E' l'opzione predefinita dello script.
* **Sul cabinato verticale:** le opzioni giuste vanno trovate sul posto, perche' il tubo e' gia' girato e `mame.ini` ha `rol 1`. Ipotesi da provare per prima: `groovymame genesis -norol -flipx -flipy -cart ...tinsparrowsv.bin` (equivale a mostrare l'immagine ruotata dall'altra parte). Se e' al contrario o di lato, provare `-rol` e le altre combinazioni. Quando si e' trovata quella giusta: `VERT_ARGS="..." sh install.sh` la scrive nell'emulatore.
* Non e' provato: sul PC sono stati verificati con `-rol` solo con screenshot.

Le versioni Godot (Sunday Elevens V, Scrapstorm V) non sono in questo pacchetto: sono programmi per Linux, pronti da avviare, nella cartella `giochi-verticali/godot/pronti` del disco WD.
