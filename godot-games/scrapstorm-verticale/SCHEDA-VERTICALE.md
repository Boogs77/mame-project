# Cabinato verticale: Scrapstorm e i giochi del Mame Project in verticale

**Per:** chi sviluppa i giochi (persona o sessione di Claude sul PC personale) · **Da:** Marco · **Scritta il:** 6 dicembre 2026

Questa scheda è da copiare nel progetto (per esempio in `godot-games/scrapstorm-verticale/` del repository `mame-project`, accanto a `SCHEDA-CABINATO.md` di Scrapstorm) e serve a far fare **una versione verticale** di Scrapstorm e, in seguito, di alcuni giochi del Mame Project, per il cabinato verticale a 15 kHz.

**Stato oggi:** Scrapstorm resta **com'è, in orizzontale** (decisione del 6/12). Questa versione è un'**eventuale prova**: si fa solo se c'è tempo, senza toccare la versione orizzontale né il "Mostro". Nulla di quanto scritto qui è stato provato sul cabinato verticale: dove un dato non è verificato, è scritto.

Copia dal repository Classic Arcade (`scheda_verticale_scrapstorm_e_giochi.md`), fatta il 6/12. Contesto del cabinato: guida del cabinato verticale (`guida_cabinato_verticale.md` nel repository Classic Arcade) · report del 5 dicembre (`report_20261205.md` nel repository Classic Arcade).

---

## 1. Cosa si vuole

1. **Scrapstorm V, il primo gioco da portare in verticale (scelta di Marco, 6/12):** la stessa partita di Scrapstorm di Stefano, rifatta per uno schermo **in piedi** (240×320 logico), per il cabinato verticale.
2. **Giochi del Mame Project:** in seguito, valutare quali dei nostri giochi Mega Drive ha senso adattare al verticale (capitolo 6). Non si comincia prima di avere Scrapstorm V provato.

Regole:

* **Il progetto di Stefano non si modifica.** La versione verticale è una copia di lavoro: ramo o cartella a parte. **Stefano ha confermato a voce a Marco (6/12)** che si può partire dalla sua base; resta da avere il suo ok per **pubblicare** la versione verticale, perché nel repository `stefanopattaro/scrapstorm-arcade` non c'è un file di licenza.
* La versione orizzontale deve continuare a funzionare sul "Mostro" come oggi.
* Niente build di Godot nel repository (regola di `godot-games/README.md`).

---

## 2. Il cabinato verticale

| Dato | Valore | Stato |
|---|---|---|
| PC | quello che era nel "Mostro": Celeron J1900, 8 GB, GroovyArcade, GroovyMAME 0.289, kernel `linux-15khz`, front-end Attract-Mode Plus in KMS | verificato il 5/12 |
| Monitor | Hantarex 20", tubo A51-427X, **15 kHz**, **ruotato in senso orario** (il bordo alto del tubo sta a destra) | verificato |
| Modo video | profilo `arcade_15`, **1280×480 interlacciato**, circa 15,7 kHz, 60 Hz. Il VGA Intel non fa 640×480i | verificato il 5/12 |
| Front-end | `screen_rotation left`, layout 480×640 | verificato, verso confermato |
| Giochi MAME | rotazione `rol 1` in `mame.ini` | applicato |
| Comandi | **un solo joystick USB** (scheda Whirlwind): direzioni e pulsanti sono **pulsanti**, non assi | verificato |
| Gettone / Start | gettone P1 e P2 = pulsanti 23 e 24; Start P1 = 1; Start P2 = 2 | da guida |
| Uscita | **Start P1 tenuto 3-4 s, poi Start P2** (con Start P1 tenuto oltre 2 s, Start P2 arriva come pulsante **27**) | provata il 5/12 |
| Audio | **da sistemare** | non provato |
| Geometria | immagine nitida ma un po' compatta; **da sistemare** | aperto |
| Disturbo | puntini azzurri sul fondo, causa aperta. Verifica delle masse **mercoledì 9/12** | aperto |
| Scrapstorm sul PC | dal backup del 5/12 (`home.tar.gz`, checksum verificato): `~/giochi-sala/` con il binario `godot` (146 MB, Godot 4.7.2), `scrapstorm.sh`, l'export `scrapstorm-v0.1.x86_64`, il progetto `scrapstorm/` e `snap/`. È la **versione 0.1**; il repository di Stefano è alla **0.2**, quindi si parte da GitHub | verificato nel backup, **non sulla macchina accesa** |
| Godot sul J1900 | OpenGL 4.2 Mesa su Intel HD Graphics (BYT), `gl_compatibility`, audio ALSA, 60 fps (log del 2/12 sul "Mostro") | verificato |

**Attenzione:** le mappature del joystick di Scrapstorm per il "Mostro" (`SDL_GAMECONTROLLERCONFIG` in `cabinato/scrapstorm.sh`) valgono per i due encoder "Project Monster Joystick" e **non valgono** per la Whirlwind. La mappatura va rifatta con `evtest`/`jstest` sul cabinato verticale (tabella dei pulsanti nella guida (`guida_cabinato_verticale.md` nel repository Classic Arcade), capitolo 6).

Non risulta una tastiera sul cabinato verticale (da verificare). Gli errori si leggono via SSH, nel log di Godot: servono le righe `[scrapstorm]` di diagnostica già presenti nel gioco.

---

## 3. Scrapstorm V: come impostarlo

**Schermo logico: 240×320 (largo × alto).** Oggi `world.gd` usa `W := 320`, `H := 240`: vanno ripensati i valori fissi e la disposizione di fasi, nemici, Gru e HUD. La partita nasce già con le navi in basso e i nemici dall'alto, quindi il verticale è naturale; ha più spazio in altezza e meno in larghezza.

### 3.1 Uscita video e rotazione (è il punto più incerto: provarlo per primo)

Il monitor è ruotato: l'immagine logica in piedi va **ruotata di 90° in senso antiorario** nel quadro orizzontale del CRT, come il front-end (`screen_rotation left`). Il verso va **confermato sul posto**.

Idea di partenza, da verificare:

* Il gioco disegna in una `SubViewport` 240×320 e la mostra ruotata in una finestra principale 320×240.
* Il quadro del CRT è 1280×480 interlacciato. Un pixel logico del quadro 320×240 occupa **4 pixel in larghezza × 2 righe** nel raster; con il rapporto 4:3 del tubo il pixel risulta quadrato. Ogni pixel logico copre due righe, cioè entrambi i semiquadri: in teoria **niente sfarfallio dell'interlacciato** sul disegno pieno.
* Serve una scala **non uniforme** (4×2): in Godot stretch `canvas_items` con aspetto `ignore`, filtro `nearest`. La scala intera uniforme del progetto di Stefano (`viewport` + `integer`) qui non basta.

Da verificare in ordine:

1. Godot 4 su Linux ha bisogno di X11, e il front-end è in KMS: come nel `scrapstorm.sh` del "Mostro", X va avviato solo per la durata del gioco. **Il modo 1280×480i sotto X non è mai stato provato** su questo cabinato: potrebbe servire una modeline o `xrandr`. Se X non aggancia il modo, il resto non serve.
2. Se non si riesce, valutare altre strade (per esempio un modo non interlacciato) **prima** di scrivere codice di gioco.
3. Margini sicuri e testo minimo: le stime del "Mostro" (circa 16 e 12 px a 320×240; testo non sotto i 7 px logici) **non valgono** qui, perché il monitor è un altro e la geometria è da sistemare. Rimisurare con il layout **Prova CRT** dopo la sistemazione della geometria.

### 3.2 Comandi

* Il giocatore guarda il gioco in piedi: **su è su**. La rotazione riguarda solo l'immagine; i comandi del gioco non vanno ruotati.
* Pulsanti usati da Scrapstorm: **1 fuoco, 2 magnete, 3 saldatura**, Start, gettone. Il cabinato ha 3 pulsanti per giocatore, quindi bastano.
* **Menu operatore:** oggi si apre con i pulsanti 1, 2 e 3 del giocatore 1 premuti insieme per 3 s. Sulla Whirlwind va provato che i tre arrivino insieme.
* **Uscita dal gioco:** il gioco deve ricevere **Start P1 tenuto 3-4 s + Start P2**, cioè il **pulsante 27** della Whirlwind, e chiudersi. Verificare la tabella in guida, 6.4 (`guida_cabinato_verticale.md` nel repository Classic Arcade).
* Al rilascio di Start P1 il firmware può rilasciare anche altri tasti ancora premuti: se la saldatura (pulsante 3 di due giocatori) si interrompe, è questo.

### 3.3 Avvio

* `scrapstorm.sh` per il verticale: stessa struttura, ma **senza** la mappatura SDL dei Project Monster e con la mappatura della Whirlwind; finestra 1280×480.
* Lista di Attract-Mode: l'emulatore `Giochi-Sala` dovrebbe essere quello del "Mostro" copiato con il backup (da verificare in `~/.attract/emulators/`). Il gioco verticale va come voce **separata** ("Scrapstorm V"), per non mescolare i due. Il front-end verticale è **480×640**: anteprima in piedi.
* **ALSA** soltanto, volume di sistema da controllare: l'audio è ancora da sistemare.

---

## 4. Prove, in ordine

| # | Prova | Dove | Esito richiesto |
|---|---|---|---|
| 1 | Il progetto parte in finestra 240×320 | PC personale | partita giocabile in piedi |
| 2 | Rotazione e scala 4×2 | PC personale (finestra 1280×480) | in piedi, pixel quadrati, nessun pixel stirato |
| 3 | X avvia il modo 1280×480i | cabinato verticale, via SSH | log con modo e frequenza (`[scrapstorm]`) |
| 4 | Immagine sul CRT | cabinato verticale, con Diego | verso giusto, nitida, margini rispettati |
| 5 | Comandi con la Whirlwind | cabinato verticale | direzioni, 3 pulsanti, Start, gettoni, menu operatore |
| 6 | Uscita con Start P1 + Start P2 | cabinato verticale | si torna al front-end |
| 7 | Mezz'ora di partita | cabinato verticale | 60 fps stabili, nessun rallentamento |

Le prove 3-7 si fanno **dopo la verifica delle masse di mercoledì 9/12**: finché il disturbo a puntini non è chiarito, il segnale non è giudicabile. Mostrare a Marco un fotogramma o una GIF dopo la prova 2, prima di continuare.

---

## 5. Cosa non fare

* Non modificare il "Mostro", la sua cartella `giochi-sala` o i file del front-end del verticale: ogni modifica va concordata con Marco.
* Non cambiare la risoluzione del front-end a 15 kHz.
* Niente file audio da cartelle esterne o copie di giochi esistenti: valgono le regole di `mame-project` (nessuna copia di giochi, nomi, personaggi, grafica o musica altrui).

---

## 6. I giochi del Mame Project in verticale

I giochi sono Mega Drive (SGDK), giocati in MAME, schermo **320×224 orizzontale**. Si vedono in verticale in due modi:

* **A. Così come sono, ruotati.** MAME li ruota (`rol 1`): il gioco appare **di lato** sul tubo in piedi. Non cambia nulla nel codice, ma il giocatore deve girare la testa: sconsigliato.
* **B. Adattati al verticale.** Il gioco si ridisegna per un campo **224 largo × 320 alto**: sulla macchina il quadro resta 320×224, ma **arte e controlli sono pre-ruotati** di 90°, e MAME li rimette in piedi. Le direzioni del pad si rileggono ruotate (su = sinistra, ecc.) e lo scorrimento verticale diventa orizzontale (utile, perché per l'hardware è il più economico). Da provare in MAME con `-rol`.

Prima valutazione, **solo dalle descrizioni** del [README del Mame Project](https://github.com/Boogs77/mame-project) e da rivedere con il codice in mano:

| Gioco | Impressione per il verticale |
|---|---|
| Tin Sparrows (sparatutto dall'alto) | adatto: lo schermo in piedi dà più spazio a nemici e fuoco dall'alto |
| Sunday Sevens (calcio visto dall'alto) | adatto: campo in piedi, porte in alto e in basso |
| Dune Spikers (pallavolo) | adatto: campo con la rete al centro, una squadra per metà schermo |
| Midnight Moggy (platform con stanze) | possibile: stanze alte, salti in verticale |
| Sigil Spire (avventura isometrica) | da valutare |
| Scarlet Scarf (platform, prototipo) | da valutare |
| Noggin Volley (testata in volo, di profilo) | poco adatto: l'azione è laterale |
| Rooftop Rivals (duello a turni sui tetti) | poco adatto: l'azione è laterale |

**Ordine deciso da Marco il 6/12:** prima **Scrapstorm V**; i giochi del Mame Project vengono dopo. Resta da decidere, a suo tempo, quale dei giochi Mega Drive fare per primo e se la versione verticale è una **cartella a parte** (`games/<gioco>-vertical/`) o un'opzione della stessa ROM. Il gioco di prova va provato prima in MAME 0.289 con `-rol`, poi sul cabinato con Diego.

---

## 7. Punti da sapere per partire

* **Base:** il repository di Stefano, versione 0.2 (non la 0.1 che è sul PC verticale). Il via è arrivato a voce a Marco il 6/12.
* **File sul PC verticale:** sono nel backup del 5/12 (capitolo 2). Sulla macchina accesa non è stato controllato: all'inizio si controlla via SSH che `~/giochi-sala/` ci sia ancora.
* **Primo passo concreto:** il capitolo 3.1, cioè il modo video sotto X, prima di scrivere codice.
* Per riferimento di stile: layout **Classic Arcade Verticale**, 480×640 (cartella `layouts/` del backup `BACKUP_VERTICALE_15KHZ_20261205`).
