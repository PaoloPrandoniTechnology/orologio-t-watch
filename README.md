<div align="center">

# ⌚ Orologio

### Un LilyGO T-Watch da pochi soldi diventa l'orologio che comanda la casa, con 146 facce diverse

<img src="docs/copertina.gif" width="240" alt="L'orologio cambia quadrante: subacqueo, supercar, bolle, girasole, gatto, aurora">

![LilyGO T-Watch 2020 V1](https://img.shields.io/badge/LilyGO-T--Watch%202020%20V1-e4572e)
![ESP32](https://img.shields.io/badge/chip-ESP32-333333)
![PlatformIO](https://img.shields.io/badge/PlatformIO-pronto-f5822a?logo=platformio&logoColor=white)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-facoltativo-18BCF2?logo=homeassistant&logoColor=white)
![Licenza MIT](https://img.shields.io/badge/licenza-MIT-6cc04a)

**[Perché è speciale](#-perché-è-speciale)** · **[I quadranti](#-i-146-quadranti)** · **[Le app](#-le-52-app)** · **[Per chi corre](#-una-versione-per-chi-corre)** · **[Pittore LED](#-pittore-led)** · **[Come si usa](#-come-si-usa)** · **[Che cosa ti serve](#-che-cosa-ti-serve)** · **[Installalo](#-installalo-passo-passo)** · **[Home Assistant](#-collegarlo-a-home-assistant)** · **[Problemi](#-se-qualcosa-non-va)** · **[Privacy](#-privacy-e-sicurezza)** · **[Per gli smanettoni](#-per-gli-smanettoni)**

</div>

---

Il **T-Watch 2020** è un orologio con lo schermo a tocco che si può riprogrammare. Questo è un programma scritto da zero per lui, tutto in italiano:
lo carichi col cavo USB e hai quadranti, timer, giochi, strumenti e, se hai **[Home Assistant](https://www.home-assistant.io/)**, le luci e i dati di casa al polso.

> 🧩 **Senza Home Assistant** funzionano quadranti, sveglie, timer, giochi e strumenti: più di trenta app. Con Home Assistant si aggiungono luci, comandi, meteo, consumi e avvisi.

![Dodici quadranti](docs/copertina.png)

## 🤩 Perché è speciale

| | |
|---|---|
| 🎨 **146 quadranti** | Eleganti, digitali, animati, buffi. Si scelgono da una galleria con le miniature |
| 👆 **Quadranti che si toccano** | Tocchi una stanza e accendi la luce, scorri il dito sulle ultime 24 ore di consumi, giri il disco e cambia la musica |
| 🏠 **La casa al polso** | Luci, tenda, scene, termostato, musica, elettrodomestici, consumi, meteo del tuo balcone |
| 🪄 **Bacchetta magica** | Gli insegni un gesto del braccio e lui accende la luce, o fa partire la musica |
| 🖌 **Pittore LED** | Dipingi col dito e la striscia LED della cucina cambia mentre disegni |
| 🎮 **Sedici giochi e meraviglie** | Serpente, 2048, un labirinto 3D, la sabbia che cade inclinando il polso |
| 🔧 **Un cassetto di attrezzi** | Livella, misuratore di vibrazioni, radar del Wi-Fi, telecomando per la TV, metronomo |
| 🏃 **Due persone, due orologi** | Chi corre ha una versione tutta sua, senza telefono: [guardala](#-una-versione-per-chi-corre) |
| 🌙 **Pensato per il buio** | La luce scende sotto l'1 %, e di notte non si accende da solo |
| 🔋 **Dorme appena può** | Mezzo minuto dopo che lo schermo si è spento si addormenta. Si risveglia in un terzo di secondo |

Tutte le immagini di questa pagina sono fotografate dallo schermo vero. **Nomi e dati sono inventati.**

## 🎨 I 146 quadranti

Tieni il dito sul quadrante: si apre la galleria. Di lato si gira pagina, con le frecce in alto si cambia gruppo.

**Classici**

![Quadranti classici](docs/quadranti-classici.png)

**Lancette**

![Quadranti a lancette](docs/quadranti-lancette.png)

**Digitali**

![Quadranti digitali](docs/quadranti-digitali.png)

**Casa**: mostrano consumi, temperature, previsioni, elettrodomestici, musica 🏠

![Quadranti della casa](docs/quadranti-casa.png)

**Da toccare**: non si guardano soltanto 🏠

![Quadranti da toccare](docs/quadranti-da-toccare.png)

| Quadrante | Che cosa si tocca |
|---|---|
| **Schede** | quattro tasti in basso: casa, meteo, auto, musica |
| **Quattro zone** | ogni quarto di schermo si apre a tutto schermo |
| **Casa viva** | una stanza: compaiono umidità e tasti delle sue luci |
| **Auto viva** | ogni strumento passa alla misura dopo |
| **Macchina del tempo** | il dito scorre sulle ultime 24 ore |
| **Giradischi** | centro = pausa, lati = brano prima e dopo, anello = volume |
| **Bolle vive** | i consumi sono bolle che rotolano inclinando il polso |
| **Meteo a tasti** | i cinque giorni in basso |
| **Su misura** | quattro angoli, in ognuno il dato che vuoi tu |

**Auto**: benzina, chilometri, scadenze, se la tua auto è già in Home Assistant 🏠

![Quadranti dell'auto](docs/quadranti-auto.png)

🏠 = serve Home Assistant.

## 📱 Le 52 app

**Casa** 🏠

![App della casa](docs/app-casa.png)

| App | A che serve |
|---|---|
| **Luci** | nove luci e «Spegni tutto» |
| **Comandi** | tenda, scene, ventola, annunci. Quelli che si sentono in tutta la casa vanno **tenuti premuti** |
| **Musica** | brano, pausa, avanti, volume |
| **Meteo** · **Consumi** · **In casa** | previsioni, watt adesso, elettrodomestici e termostato |
| **Aerei** | un radar con gli aerei che ti passano sopra |
| **Ambrogio** | domande pronte all'assistente di Home Assistant, con la risposta scritta |
| **Bacchetta** | insegni fino a sei gesti e scegli che cosa fanno |
| **Telefono** | lo fa suonare quando non lo trovi |

**Tempo e strumenti**

![App di tempo e strumenti](docs/app-tempo-strumenti.png)

**Giochi e meraviglie**

![Giochi](docs/app-giochi.png)

Ci sono anche Torcia, Radar Wi-Fi, Pong sui LED, Energia, Fuori casa e Impostazioni.

## 🏃 Una versione per chi corre

All'accensione l'orologio può chiedere **chi lo indossa**. La seconda persona trova un orologio diverso, fatto per correre lasciando il telefono a casa.

![La scelta dell'utente, i tre colori e il menu](docs/corsa.png)

- **Sessioni su misura**: tot minuti di corsa, tot di cammino, tot veloce, ripetuti quanto vuoi. Vibra e suona in modo diverso a ogni cambio.
- **Programmi pronti**: da zero a 5 km in nove settimane, ripetute, piramide, cadenza, stretching guidato.
- **Un fiore che sboccia** a ogni corsa della settimana.
- **Dal telefono** si prepara tutto inquadrando un codice, senza installare niente. Dentro c'è anche una **guida a figure**, pure in [PDF](docs/corsa-guida.pdf).
- **In Home Assistant** le corse arrivano da sole al rientro 🏠

![Un allenamento dall'inizio alla fine](docs/corsa-allenamento.png)

Si accende scrivendo un nome in `NOME2`. Come funziona, che cosa misura davvero e da dove vengono i programmi: **[docs/corsa.md](docs/corsa.md)**.

## 🖌 Pittore LED

![Pittore LED](docs/pittore.png)

Serve una striscia LED con **[WLED](https://kno.wled.ge/)**. In alto c'è l'anteprima della striscia; più alzi il dito, più luce fa.

- **Dodici attrezzi**: pennello, spruzzo, sfuma, gomma, stelline, timbro, specchio, ingrandimento, dodici passi indietro.
- **Colori**: ruota completa e dodici tavolozze.
- **Movimento**: il disegno può scorrere, respirare, brillare, diventare fiamma o temporale.
- **Scene**: ventidue spettacoli pronti, da giocare muovendo il polso.
- **Lascialo acceso**: il disegno resta sulla striscia anche a orologio spento.

## 👆 Come si usa

L'orologio ha **un tasto solo**, di lato. Il resto si fa col dito.

![Gesti e schermate](docs/gesti.png)

| Gesto | Che cosa fa |
|---|---|
| **Tasto, 1 colpo** | accende lo schermo; dal quadrante apre le app; da un'app torna al quadrante |
| **Tasto, 2 colpi** | pannello con comandi rapidi, luce, volume e avvisi |
| **Tasto, 3 colpi** | torcia |
| **Tasto tenuto un secondo e mezzo** | Spegni, Riavvia, Annulla |
| **Tasto tenuto 10 secondi** | spegnimento forzato, se fosse bloccato |
| **Dito giù dal bordo alto** | la prima volta la barra di stato, la seconda il pannello |
| **Dito su dal bordo basso** | tre tasti: Indietro, Home, Recenti |
| **Dito tenuto sul quadrante** | galleria dei quadranti |
| **Due tocchi dove non ci sono tasti** | spegne lo schermo |
| **Alzare il polso** | accende lo schermo: braccio giù, poi su, fermo un secondo |

- **Lo schermo si spegne da solo dopo 12 secondi.** È normale, basta il tasto. Si cambia in Impostazioni.
- **In carica invece resta acceso, con la luce al minimo** (circa il 2 %, 1,5 % di notte): si vede il quadrante scelto, una linea sottile sul bordo che si allunga con la carica e in basso una piccola batteria con dentro il fulmine e la percentuale. Un tocco o il tasto riportano la luce normale; due tocchi di fila, a luce normale, spengono lo schermo.
- **Un avviso si butta via trascinandolo di lato.**
- **Le app preferite** (quattro al massimo) si scelgono con la stella nel menu.
- Il palmo della mano appoggiato sullo schermo viene ignorato.

![L'orologio in carica al 12, 47 e 100 %](docs/in-carica.png)

*In carica: rosso sotto il 20 %, ambra sotto il 50 %, poi verde. Qui la luce è alzata per farlo vedere.*

## 🧰 Che cosa ti serve

| | Obbligatorio? | Note |
|---|---|---|
| **LilyGO (TTGO) T-Watch 2020 V1** | sì | **Proprio la V1.** Sulla V2 e sulla V3 il programma non è stato provato, e sulla V3 lo schermo resta buio: la luce è su un altro piedino |
| **Un computer** con Windows, Mac o Linux | sì | |
| **Cavo micro-USB** | sì | **Che porti i dati**: molti cavi servono solo a caricare |
| **Wi-Fi a 2,4 GHz** | consigliato | per l'ora esatta e la casa. A 5 GHz l'orologio non arriva |
| **Home Assistant con un broker MQTT** | facoltativo | per tutto quello che ha il segno 🏠 |
| **Striscia LED con WLED** | facoltativo | per Pittore LED e Pong |

L'orologio **non ha** microfono, GPS né lettore del battito.

> **Come riconosco la V1?** È scritto sulla scatola o sulla pagina d'acquisto. In breve: la V1 non ha microfono (V3) né GPS (V2). Le schede ufficiali: [V1](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/blob/master/docs/watch_2020_v1.md), [V2](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/blob/master/docs/watch_2020_v2.md), [V3](https://github.com/Xinyuan-LilyGO/TTGO_TWatch_Library/blob/master/docs/watch_2020_v3.md).

## 🚀 Installalo passo passo

Non serve saper programmare: si tratta di riempire un file e premere una freccia. Conta mezz'ora, quasi tutta di attesa.

> ⚠️ **Il programma che c'è adesso sull'orologio viene cancellato.** Se vuoi poter tornare indietro, fanne prima una copia: [come si fa](docs/tecnica.md#copia-del-programma-di-prima).

### 1. Installa il programma che carica l'orologio

1. Scarica e installa **[Visual Studio Code](https://code.visualstudio.com/)**. È gratuito.
2. Aprilo. A sinistra tocca l'icona coi quattro quadratini (*Estensioni*), cerca **PlatformIO IDE** e premi **Installa**. Quando finisce, riavvia Visual Studio Code.

### 2. Scarica questo progetto

In alto in questa pagina: tasto verde **Code**, poi **Download ZIP**. Apri lo ZIP ed estrai la cartella, per esempio in Documenti.

In Visual Studio Code: **File → Apri cartella**, e scegli quella che contiene il file `platformio.ini`.

### 3. Scrivi i tuoi dati

1. Nell'elenco a sinistra apri la cartella `src`.
2. Fai una copia di `segreti.esempio.h` e chiamala **`segreti.h`**.
3. Aprila e cambia solo le parti tra virgolette:

```cpp
#define NOME "Mario"                       // compare sui quadranti
#define COGNOME "Rossi"
#define NOME2 ""                           // una seconda persona che corre, se c'è
#define WIFI_NOME "nome-del-wifi"
#define WIFI_CHIAVE "password-del-wifi"
#define MQTT_IP "192.168.1.10"             // l'indirizzo di Home Assistant
#define MQTT_UTENTE "utente-mqtt"
#define MQTT_CHIAVE "password-mqtt"
#define OTA_CHIAVE "scegline-una-lunga"    // inventala
```

Non hai Home Assistant? Metti solo nome e Wi-Fi e lascia il resto com'è.

> 🔒 `segreti.h` resta sul tuo computer. Non pubblicarlo e non mandarlo a nessuno: contiene le tue password.

### 4. Carica

1. Collega l'orologio al computer col cavo. Se è spento, tieni premuto il tasto due secondi.
2. In basso, nella barra blu di Visual Studio Code, premi la **freccia →** (*PlatformIO: Upload*).
3. La prima volta scarica da solo tutto quello che serve e può metterci più di cinque minuti. Quando compare **SUCCESS** l'orologio si riavvia col programma nuovo.

Il computer non lo vede? Installa il **[driver CP210x](https://www.silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers)** e prova un altro cavo.

### 5. Le prime cose da fare

- Aspetta che si colleghi al Wi-Fi: l'ora si mette a posto da sola (fuso italiano).
- Tieni il dito sul quadrante e scegli quello che ti piace.
- In **Impostazioni** scegli colore, durata dello schermo e notte tranquilla.

## 🏠 Collegarlo a Home Assistant

In breve:

1. Installa in Home Assistant **Mosquitto broker** e crea un utente per l'orologio.
2. Copia i file di [`home-assistant/`](home-assistant) nella cartella `packages` di Home Assistant.
3. **Cambia i nomi delle entità con i tuoi** (`light.sala`, `sensor.casa_potenza`…). Quello che non hai si lascia: sull'orologio resta vuoto.
4. Riavvia Home Assistant.

La guida completa, con ogni passaggio e l'elenco di quello che l'orologio si aspetta, è in **[docs/home-assistant.md](docs/home-assistant.md)**.

L'orologio può fare **solo** quello che è scritto in quei file: se un comando non c'è, non succede niente.

## 📞 Notifiche e chiamate del telefono

Il programma sa anche parlare col telefono via Bluetooth: riceve notifiche e chiamate, e prende da lì i dati della casa quando sei fuori.
**Serve però un'app scritta apposta, che qui non c'è**: l'autore usa una sua app privata. Chi sa programmare trova in [docs/telefono.md](docs/telefono.md) come si parlano i due. Di serie questa parte è spenta.

## 🛠 Se qualcosa non va

| Problema | Che cosa fare |
|---|---|
| Lo schermo è nero | Di solito dorme: premi il tasto. Se non basta, tienilo premuto 10 secondi, lascialo, poi premilo ancora 2 o 3 secondi |
| Non si accende più | Stacca il cavo, collegalo a un caricatore e premi il tasto |
| Il computer non vede l'orologio | Quasi sempre è il cavo: provane uno che porti i dati. Poi il [driver CP210x](https://www.silabs.com/software-and-tools/usb-to-uart-bridge-vcp-drivers) |
| Carica con SUCCESS ma lo schermo resta buio | Probabilmente non è una V1 |
| Errore su `segreti.h` | Manca il file: rifai il passo 3 e controlla che ogni riga abbia le sue virgolette |
| Il tasto va ma il tocco no | Stacca il cavo, tieni il tasto 10 secondi finché si spegne, poi riaccendilo. [Perché succede](docs/tecnica.md#il-tocco) |
| Ora sbagliata | Non è arrivato al Wi-Fi: controlla nome e password, e che la rete sia a 2,4 GHz |
| «Cerco la casa…» che non finisce | Apri l'app **Fuori casa**: dice a che punto si ferma. «La casa non risponde» vuol dire che il Wi-Fi c'è ma MQTT no: controlla indirizzo, utente e password |
| Le app della casa sono vuote | I nomi delle entità nel pacchetto non sono i tuoi: vedi [la guida](docs/home-assistant.md) |
| La carica sembra ferma vicino al 100 % | È normale: arrivato in cima il chip smette e riprende più tardi |
| I LED disegnano al contrario | Pittore LED → Altro → **Verso** |

## 🔒 Privacy e sicurezza

- **Niente cloud**: l'orologio parla solo col tuo Wi-Fi, col tuo Home Assistant e con un servizio per l'ora esatta.
- **Nome e password stanno nel programma caricato.** Non pubblicare mai una copia della memoria dell'orologio, e se lo vendi prima ricarica un altro programma.
- **Chi ha l'orologio in mano può usare i comandi**: non c'è un blocco. Per questo il pacchetto di esempio **non apre porte né cancelli**. Se vuoi aggiungerlo, leggi prima [i consigli](docs/home-assistant.md#il-tasto-cancello).
- Usalo dentro casa: il collegamento con MQTT non è cifrato, quindi non esporre il broker su Internet.

## 🔧 Per gli smanettoni

- [docs/tecnica.md](docs/tecnica.md): com'è fatto, i consumi misurati, i problemi di questo orologio e come sono stati risolti, prove dal cavo, aggiornamento senza fili.
- [docs/home-assistant.md](docs/home-assistant.md): messaggi MQTT, campo per campo.
- [docs/corsa.md](docs/corsa.md): la versione per chi corre, con le fonti dei programmi.
- [docs/telefono.md](docs/telefono.md): il collegamento Bluetooth cifrato.
- [docs/idee.md](docs/idee.md): le 120 idee da cui è nato, per chi vuole continuare.

**Che cosa non è ancora sicuro**: la durata vera della batteria non è stata misurata. Il telecomando a infrarossi e parte dei giochi sono stati visti sullo schermo, ma non provati a fondo.

## 🔗 Progetti collegati

- [`green-apple-bot`](https://github.com/PaoloPrandoniTechnology/green-apple-bot): un vecchio telefono che diventa un robot da mensola. È uno degli assistenti a cui l'orologio può fare domande.
- [`stazione-meteo-esp8266`](https://github.com/PaoloPrandoniTechnology/stazione-meteo-esp8266): la stazione meteo che riempie «Fuori».
- [`nodemcu-sht31-temperatura-umidita`](https://github.com/PaoloPrandoniTechnology/nodemcu-sht31-temperatura-umidita): i sensori delle stanze.
- [`auto-obd`](https://github.com/PaoloPrandoniTechnology/auto-obd): l'app Android che porta sull'orologio le notifiche, le chiamate e i dati della casa quando sei fuori.
- [`golf-autoradio`](https://github.com/PaoloPrandoniTechnology/golf-autoradio): l'app sorella per l'autoradio Android.

## 📄 Licenza

[MIT](LICENSE): puoi usarlo, modificarlo e condividerlo, lasciando la nota con il nome dell'autore. È un progetto fatto per divertimento, **senza garanzie**.
Il carattere [Inter](https://github.com/rsms/inter) ha la sua licenza, la [SIL Open Font License](strumenti/OFL.txt). Le librerie scaricate da PlatformIO hanno ciascuna la propria.
