# I nostri giochi per il cabinato

Otto giochi: Tin Sparrows, Dune Spikers, Noggin Volley, Rooftop Rivals, Midnight Moggy, Sigil Spire, Scarlet Scarf (prototipo), Sunday Sevens (prototipo di calcio). Facoltativi: si installano solo se si decide di metterli.

**Non ancora provato sul cabinato.** Lo script è stato provato solo sul PC, con cartelle finte.

## Cosa c'è

* `roms/` le sette ROM (Mega Drive, nessun BIOS)
* `snap/` le anteprime, `marquee/` le insegne col nome
* `Homebrew.txt` l'elenco per Attract-Mode Plus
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
