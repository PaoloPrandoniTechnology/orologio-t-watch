# Il telefono, via Bluetooth

L'orologio può passare dal telefono per prendere i dati della casa, anche fuori, e per mostrare notifiche e chiamate. **Serve un'app sul telefono, che qui non è compresa.**
Questa pagina è per chi vuole scriverne una. Il codice dalla parte dell'orologio è in `src/ble.cpp` e in `conTelefono()` di `src/rete.cpp`.

Per accenderlo: in `segreti.h` metti `TELEFONO true` e 16 byte a caso in `BLE_CHIAVE`, gli stessi nell'app.

## Chi chiama chi

- **L'orologio ha una domanda**: si annuncia col servizio `7a1e0001-6f72-6f6c-6f67-696f64697061`. Il telefono si collega.
- **Il telefono ha una notifica**: si annuncia lui con `7a1e0004-…`. L'orologio dorme e ascolta per circa 0,13 secondi ogni 15; se lo sente si sveglia e fa la sua domanda.

## Lo scambio

Due caratteristiche: `…0002` per scrivere all'orologio, `…0003` per le sue notifiche. Ogni messaggio viaggia a pezzi, col primo byte che dice: `0` continua, `1` ultimo pezzo, `2` presentazione, `3` «ho qualcosa di nuovo».

1. Il telefono si presenta: byte `2` e 16 byte a caso (**T**).
2. L'orologio manda: 16 byte a caso (**O**), 12 di nonce, testo cifrato, 16 di firma.
3. Il telefono risponde: 12 di nonce, testo cifrato, 16 di firma.

La cifratura è AES-128-GCM. I dati aggiuntivi firmati sono 34 byte: la lettera `O` (domanda) o `T` (risposta), T, O e il numero della domanda, che parte da 0.
Così un messaggio vecchio non si può ripetere e nessuno può fingersi l'altro. L'annuncio del telefono invece non è firmato: chi lo imitasse farebbe solo consumare batteria.

## I messaggi

Domanda: `{"da": ultimo avviso visto, "io": {batteria, passi…}, "c": [comandi]}`. `"solo": 1` vuol dire «dammi solo le notifiche».

Risposta, tutto facoltativo tranne `t`:

| Campo | Contenuto |
|---|---|
| `t` | ora in millisecondi dal 1970 |
| `casa`, `storia` | gli stessi testi di `orologio/casa` e `orologio/storia` ([formato](home-assistant.md#i-messaggi)) |
| `avvisi`, `ultimo` | avvisi nuovi e numero dell'ultimo |
| `risposta` | testo dell'assistente |
| `n` | notifiche: `{"a": app, "t": titolo, "x": testo}`; per una chiamata `{"k": "chiamata", "t": nome}`, quando finisce `{"k": "fine"}` |
| `e` | errore: la casa non risponde. `404` = i comandi non sono stati eseguiti e l'orologio li riprova dal Wi-Fi |
| `solo` | è stata consegnata solo la parte delle notifiche |
