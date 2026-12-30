# Note tecniche

Misure e prove del 30/12/2026 su un T-Watch 2020 V1.

## L'orologio

| Parte | Dato |
|---|---|
| Processore | ESP32-D0WDQ6-V3, due core a 240 MHz, Wi-Fi e Bluetooth |
| Memoria | 16 MB flash; 8 MB PSRAM, 4 utilizzabili direttamente |
| USB | CP210x |
| Schermo | 240×240 a tocco (FT6336), retroilluminazione sul piedino 12 (sulla V3 è il 15) |
| Movimento | accelerometro BMA423 |
| Orologio | PCF8563, tiene l'ora anche da spento |
| Batteria | gestita da AXP202 |
| Audio | altoparlante con MAX98357A, niente microfono |
| Altro | vibrazione sul piedino 4, trasmettitore a infrarossi sul 13 |

## I file

| File in `src/` | Contenuto |
|---|---|
| `segreti.esempio.h` | da copiare in `segreti.h` e riempire |
| `main.cpp` | navigazione, menu, avvisi, sonno, comandi dal cavo |
| `hw.cpp`, `ui.cpp` | parti dell'orologio; disegno e tocco |
| `rete.cpp`, `ble.cpp` | Wi-Fi, MQTT, dati della casa, LED; Bluetooth col telefono |
| `quadranti.cpp`, `quadranti_dati.cpp`, `quadranti_vivi.cpp` | quadranti classici, coi dati, da toccare; elenco completo in fondo a `quadranti.cpp` |
| `quadro.cpp`, `quadranti_lancette.cpp`, `quadranti_digitali*.cpp` | forme comuni, quadranti a lancette e digitali |
| `pittore.cpp` | Pittore LED |
| `corsa.cpp`, `corsa_ui.cpp`, `corsa_rete.cpp` | la versione per chi corre: motore degli allenamenti, schermate, pagina per il telefono (`dati/corsa.html`) e invio delle corse |
| `app*.cpp` | le app; l'elenco è in `app.cpp` |

**Un quadrante nuovo**: scrivi una funzione `void mio(bool prima)` che disegna su `tela`, e aggiungi una riga in fondo a `quadranti.cpp`: nome, funzione, ogni quanti millisecondi si ridisegna, gruppo.

`strumenti/font.py` ricrea i caratteri (Inter, licenza OFL), `strumenti/cerchi.py` la tabella `dati/cerchi.bin` per i disegni circolari, `strumenti/corsa_disegni.py` il fiore e le icone di chi corre, `strumenti/guida_pdf.py` il PDF della guida (stessi disegni di `dati/corsa.html`: si cambia lì, poi si rifà il PDF). `strumenti/memoria.py` parte da solo a ogni compilazione: Wi-Fi e Bluetooth insieme
non stanno nella memoria veloce del chip, e sposta altrove le funzioni di calendario.

## Copia del programma di prima

Prima di caricare, dal terminale di PlatformIO, con la porta giusta al posto di `COM10`:

```
python -m esptool --port COM10 --baud 921600 read_flash 0 0x1000000 copia.bin
```

Per rimetterlo: `python -m esptool --port COM10 --baud 921600 write_flash 0 copia.bin`. Se `esptool` manca: `pip install esptool`.
**Quella copia contiene la password del Wi-Fi: non pubblicarla.**

## Aggiornarlo senza cavo

Con l'orologio in casa, a schermo acceso e il **Wi-Fi su «Sempre»** nel pannello (di serie si accende solo quando serve):

```
sh strumenti/carica.sh solo
sh strumenti/senzafili.sh indirizzo-dell-orologio
```

L'indirizzo è nell'app **Fuori casa**. Ci vuole circa un minuto. Su Windows i comandi `sh` vanno dati da Git Bash.

## Consumi

Misurati dal chip di alimentazione, sul cavo a carica ferma; precisione circa 5 mA.

| Stato | Consumo |
|---|---|
| Schermo acceso, luce minima, radio spente | circa 40 mA |
| Luce al 10 % / al 100 % | circa 10 / 95 mA in più |
| Radio accesa | 30–45 mA in più |

- La radio si accende per un comando, per le app della casa, o se i dati sono vecchi e lo schermo resta acceso più di due secondi e mezzo.
- Il sonno profondo arriva 30 secondi dopo lo spegnimento dello schermo, se non ci sono cronometro o pomodoro in corso. Al risveglio il programma riparte in 0,33 secondi.
- Da spento controlla la casa ogni 15 minuti (si cambia), ogni ora di notte e a orologio fermo.
- Senza cavo i quadranti si fermano a 20 immagini al secondo.
- **La durata vera della batteria non è stata misurata.** Resta un consumo che non si può togliere: il chip del tocco.

La carica: arrivato a 4,2 volt il chip la chiude e riparte da solo solo sotto circa 4,1. Fra il 94 e il 100 % può quindi stare fermo. Il programma prova a rabboccare sotto 4,13 volt, al massimo ogni 10 minuti.

In carica, passato il tempo di spegnimento, parte il salvaschermo (`inCarica()` in `main.cpp`): il quadrante si disegna come sempre, poi si rimpicciolisce appena, da 240 a 230 punti, per lasciare il filo alla linea della carica. Al massimo 10 immagini al secondo e processore rallentato, così scalda poco. Il primo tocco lo toglie e basta, senza premere i tasti del quadrante.

## Problemi di questo orologio, e come sono stati risolti

### L'audio lo spegneva

L'AXP202 alimenta l'amplificatore dall'uscita LDO3: accesa di colpo può sovraccaricarlo e fargli spegnere tutto senza avviso. È scritto nel driver di Linux per la stessa famiglia di chip
([`axp20x-regulator.c`](https://github.com/torvalds/linux/blob/master/drivers/regulator/axp20x-regulator.c)), con lo stesso rimedio usato qui: partire da 0,7 V e salire piano (`accendiAmpli` in `src/hw.cpp`).
Verifica: 20 accensioni di fila senza spegnersi, sul cavo.

### Il tocco

Mandando a dormire del tutto il chip del tocco (registro 0xA5 = 3), la V1 non ha il piedino per risvegliarlo: riparte solo togliendogli corrente, come avverte
[la libreria LilyGO](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/blob/master/src/TTGO.h). Qui viene solo messo a riposo (0xA5 = 1), che secondo LilyGO consuma circa 3 mA invece di 0,1.

### Alzare il polso

La libreria SensorLib collega il segnale sbagliato: `enableTiltIRQ()` usa 0x05, che è l'attività. Il gesto è il bit 3, 0x08 (manuale Bosch BMA423 rev. 1.1).

### Si riavviava aprendo certi quadranti

LovyanGFX, per disegnare una cifra da 110 punti, chiede fino a 9 KB di pila tutti insieme e quella di serie è di 8. Ora è di 20 (`SET_LOOP_TASK_STACK_SIZE` in `src/main.cpp`).

### Spento e non ripartiva

`strumenti/risveglia.py` aspetta che l'orologio riprenda corrente e ci carica subito il programma.

## Prove dal cavo

`python strumenti/ascolta.py 5 stato` manda un comando e legge per 5 secondi (serve `pip install pyserial pillow numpy`; la porta si cambia con la variabile `PORTA`).

| Comando | Che cosa fa |
|---|---|
| `stato`, `versione`, `tasti` | come sta; quale programma; ultime pressioni del tasto |
| `quad 12`, `app Timer`, `menu`, `galleria`, `casa` | apre quella schermata |
| `tap 120 120`, `trascina 200 120 40 120` | un dito finto |
| `json {…}` | dati della casa finti: così si prova tutto anche senza Home Assistant |
| `nota {"k":"chiamata","t":"Nome"}` | una chiamata finta |
| `foto` | manda l'immagine dello schermo |
| `radio 0`, `carica 0`, `mA` | modalità aereo; carica ferma; consumo medio |
| `dormi 3`, `profondo 60 5` | sonno leggero e profondo |
| `comodino`, `batt 47` | subito il salvaschermo in carica; carica inventata per le foto (`batt -1` torna a quella vera) |

**In modalità corsa** i comandi sono altri: `va 1 0` e `menu 1` aprono le pagine, `avanti 60` fa passare un minuto, `passi 27` aggiunge passi, `prova` controlla il motore degli allenamenti, `fluido` e `fps` misurano le immagini al secondo,
`finte 9` inventa nove corse (solo in memoria), `nocavo 600` fa credere di essere a batteria (il numero è ogni quanti secondi riprova a mandare le corse), `utente 0` torna alla prima persona, `azzera` **cancella** corse e sessioni. `strumenti/schermate_corsa.py` rifà le immagini della corsa.

Misurato il 30/12/2026: scorrimento fra le pagine 55-79 immagini al secondo, fiore che sboccia circa 20. Il disegno usa tutti e due i processori e le pagine accanto si preparano mentre nessuno tocca.

`strumenti/schermate.py` rifà tutte le immagini di questa cartella con dati inventati. Le stesse prove si fanno via MQTT con `strumenti/foto_rete.py`.
