# Collegarlo a Home Assistant

## Passo per passo

### 1. Il broker MQTT

MQTT è la «bacheca» su cui l'orologio e Home Assistant si lasciano i messaggi.

1. In Home Assistant: **Impostazioni → App** (nelle versioni vecchie «Componenti aggiuntivi»), installa **Mosquitto broker** e avvialo.
2. In **Impostazioni → Dispositivi e servizi** compare MQTT da configurare: conferma.
3. In **Impostazioni → Persone → Utenti** crea un utente per l'orologio, per esempio `orologio`, **non amministratore**, con una password sua. Sono i valori di `MQTT_UTENTE` e `MQTT_CHIAVE` in `segreti.h`.

### 2. I pacchetti

1. Con un editor di file (per esempio *File editor*, che si installa dallo stesso posto) apri `configuration.yaml` e controlla che ci sia:
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
2. Crea accanto la cartella `packages` e copiaci [`orologio.yaml`](../home-assistant/orologio.yaml).
3. Facoltativi: [`orologio_storia.yaml`](../home-assistant/orologio_storia.yaml) per i grafici delle 24 ore, il mese e l'auto; [`orologio_pittura.yaml`](../home-assistant/orologio_pittura.yaml) per il tasto «Lascialo acceso» del Pittore LED.

### 3. Metti le tue entità

I nomi nei file sono d'esempio. I tuoi si trovano in **Impostazioni → Dispositivi e servizi → Entità**. Con «trova e sostituisci» cambia per esempio `light.sala` in quello vero.

- **Le luci sono nove e in ordine**: Sala, Cucina, Tavolo, Camera, Faro, Cappa, LED, Lampada, Albero. L'elenco compare **due volte** in `orologio.yaml`, e i nomi mostrati sono in `LUCI` dentro `src/app_casa.cpp`. L'ordine dev'essere lo stesso.
- **Quello che non hai si lascia**: il dato resta vuoto o a zero.
- **Le scene** chiamano script tuoi: `script.tenda_alza`, `script.annuncio`, `script.festa_inizia`… Se uno script non esiste, quel tasto non fa niente e Home Assistant lo segna nel registro. Al suo posto puoi mettere un'azione qualsiasi.
- **Aerei**: serve l'integrazione [Flightradar24](https://github.com/AlexandrErohin/home-assistant-flightradar24).

### 4. Prova

1. **Strumenti** (prima «Strumenti per sviluppatori») **→ Controlla configurazione**, poi riavvia Home Assistant.
2. Sull'orologio apri **Consumi** o **Luci**.
3. In Home Assistant compare da solo il dispositivo «Orologio di…» con batteria, passi e segnale.

Per mandare un avviso al polso da una tua automazione:

```yaml
- action: script.orologio_avvisa
  data:
    titolo: Lavatrice
    testo: Ha finito, si può stendere.
    colore: verde
```

L'orologio di solito dorme: l'avviso resta in coda e arriva al collegamento dopo, di serie entro un quarto d'ora.

## Il tasto «Cancello»

La prima voce dell'app Comandi manda `{"c": "cancello"}`, ma **nel pacchetto di esempio non c'è niente che lo ascolti**: è voluto. Chi trova l'orologio potrebbe aprirti casa.
Se lo aggiungi, metti almeno queste due protezioni:

- **Rifiuta le richieste vecchie**: un messaggio rimasto in coda non deve aprire un cancello mezz'ora dopo.
- **Rifiuta un secondo comando ravvicinato**: molti cancelli col secondo impulso si fermano o si richiudono.

Per togliere del tutto la voce, cancellala in `appComandi` di `src/app_casa.cpp` (e cambia 13 in 12 nel ciclo sotto).

## I messaggi

| Argomento | Direzione | Contenuto |
|---|---|---|
| `orologio/comando` | orologio → casa | `{"c": comando, "id": …, "v": …}` |
| `orologio/casa` | casa → orologio | lo stato, vedi sotto |
| `orologio/storia` | casa → orologio | ultime 24 ore, mese, auto |
| `orologio/avviso` | casa → orologio | `{"t": titolo, "x": testo, "k": ciano, verde, ambra, rosso o viola}` |
| `orologio/risposta` | casa → orologio | `{"x": risposta dell'assistente}` |
| `orologio/stato` | orologio → casa | batteria, passi, segnale, diagnosi |
| `orologio/diario` | orologio → casa | ultime pressioni del tasto |
| `orologio/prova`, `orologio/foto/0…3` | prove | comandi di prova e fotografia dello schermo |

Comandi: `aggiorna`, `storia`, `luce` (`id` 0–8, `v` on/off), `spegni_tutto`, `tenda` (alza, abbassa, stop), `scena` (relax, festa, fine_festa, segnale), `ventola`, `tg`, `annuncio` (tavola, arrivo, silenzio),
`musica` (play, prima, dopo, volume), `termostato` (`v` gradi), `telefono`, `chiedi` (`v` domanda), `pittura`, `cancello`.

**`orologio/casa`**, tutto facoltativo:

| Campo | Contenuto |
|---|---|
| `w`, `kwh`, `circ` | watt adesso, kWh di oggi, consumi `[[nome, watt], …]` (fino a 8) |
| `fuori`, `pioggia`, `stanze` | `[gradi, umidità]`, `[mm/h, mm oggi]`, `[[nome, gradi, umidità], …]` (fino a 4) |
| `meteo`, `prev`, `sole` | condizione di Home Assistant, `[[giorno, condizione, max, min, pioggia %], …]`, alba e tramonto in minuti da mezzanotte |
| `luci` | un numero: un bit per luce, nell'ordine dell'elenco |
| `elettro` | `[[nome, 1 se in funzione, percentuale, minuti che mancano], …]` |
| `voli` | `[[volo, aereo, da, a, metri, km/h, km, direzione, rotta], …]` |
| `golf` | l'auto: `[benzina %, km rimasti, km totali, litri, volt, 1 se in viaggio, tagliando, ultimo viaggio]` |
| `bot` | l'assistente: `[umore, 1 se acceso, nome]` |
| `cappa` | la cucina: `[1 se si cucina, gradi, vapore, 1 se la ventola va]` |
| `mus` | `[titolo, artista, stato, volume, lettore]` |
| `term` | termostato: `[gradi, richiesti, modo, che cosa fa]` |
| `gente`, `rif` | 1 se c'è qualcuno, rifiuti di stasera |

**`orologio/storia`**: `w` e `f` (24 medie orarie di watt e gradi fuori), `mese` (kWh), `press` (hPa), `auto` (`[km/l, minuti, euro del viaggio, euro, litri, prezzo e data dell'ultimo pieno, bollo, assicurazione, revisione]`).

Due esempi completi, con dati inventati: [`dati_finti.json`](../strumenti/dati_finti.json) e [`storia_finta.json`](../strumenti/storia_finta.json).
