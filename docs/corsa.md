# 🏃 Un secondo utente che corre

L'orologio può essere di due persone. La prima ha tutto quello che c'è nel [README](../README.md). La seconda trova un orologio diverso, fatto solo per correre: **il telefono resta a casa**.

![La scelta, i tre colori, il menu](corsa.png)

## Accenderlo

In `src/segreti.h` scrivi il nome della seconda persona e ricarica il programma:

```cpp
#define NOME2 "Giulia"
```

Con `""` l'orologio resta di una persona sola e non chiede niente.

**Chi lo indossa?** Lo chiede quando si accende: si tocca una metà dello schermo. Se nessuno tocca, dopo 15 secondi sceglie l'ultima persona (l'anello attorno al tondo è il tempo che resta); il tasto conferma subito.
Si cambia anche dalle Impostazioni di tutti e due, con **Passa a…**: si riavvia in pochi secondi. Al risveglio dal sonno non lo richiede.

## La guida a figure

Per chi non è pratico di tecnologia c'è una guida fatta quasi solo di disegni: accenderlo, la prima corsa, i colori, il menu, collegare il telefono, che cosa fare se qualcosa non va.

- **Sul telefono**: nella pagina dell'orologio, scheda **Guida**. Funziona senza internet.
- **In PDF**, da mandare con un messaggio: [corsa-guida.pdf](corsa-guida.pdf), con pagine strette come un telefono. Col nome giusto si rifà così: `python strumenti/guida_pdf.py Giulia docs/corsa-guida.pdf` (serve Edge o Chrome).

## Come si usa

Tasti grandi, una cosa per volta. Il dito può sbavare: un tocco vale anche se scivola un po'.

- **Il fiore** è la settimana. Ogni corsa fa sbocciare una parte dei petali; quando è tutto acceso, l'obiettivo è preso. Quante corse servono lo decide chi corre (da 2 a 7).
- **Menu**: una scheda per volta. Si scorre col dito, oppure si toccano i lati.
- **Tasto di lato**: in corsa mette in pausa e riprende; altrove torna al fiore. Tenuto un secondo e mezzo: Spegni, Riavvia.
- **Mentre si corre** un tocco dovunque mostra tutti i numeri, un altro torna al conto.

![Un allenamento dall'inizio alla fine](corsa-allenamento.png)

| Scheda | Che cosa fa |
|---|---|
| **Corsa libera** | parti e basta. Avvisa a ogni chilometro |
| **Le mie sessioni** | fino a 12, tutte tue: corri, cammina, veloce o fermati, da 5 secondi a 2 ore ciascuno, fino a 16 fasi, ripetute fino a 30 volte, con riscaldamento e defaticamento |
| **Da zero a 5 km** | nove settimane, tre uscite l'una. A uscita completata passa alla successiva; dal calendario si torna indietro o si salta avanti |
| **Allenamenti** | otto già pronti: corsa e cammino, allunghi, ripetute brevi e lunghe, piramide, salite, finale veloce, e *Sorpresa*, che cambia ogni volta. Con la matita uno pronto si copia fra i tuoi e si modifica |
| **Obiettivo** | un tempo o una distanza. A metà dice «torna indietro» |
| **Cadenza** | un ticchettio al ritmo che vuoi; l'indicatore dice se i tuoi passi sono più lenti o più rapidi |
| **Stretching** | dieci posizioni da trenta secondi, guidate |
| **Le mie corse** | le ultime 60, con tempo, distanza, passi al minuto e ritmo |
| **Telefono** | per preparare tutto con comodo, vedi sotto |
| **Luce** | rosso lampeggiante per farsi vedere, bianco per vedere |

A ogni cambio lo schermo si riempie di colore, l'orologio vibra e suona, **in modo diverso per ogni fase**: si capisce senza guardare. Negli ultimi tre secondi fa il conto.

Nelle Impostazioni: tre colori, luce, volume, vibrazione, altezza, promemoria per bere, pausa da sola quando ti fermi, e **Schermo in corsa**. *Acceso* resta sempre visibile, più tenue; *Col polso* si spegne e si riaccende girando il braccio e ai cambi di fase: la batteria dura di più.

## Il telefono (solo per preparare)

![La pagina sul telefono](corsa-telefono.png)

Niente da installare. Dalla scheda **Telefono** si inquadra il primo codice: il telefono si collega all'orologio, che apre una rete tutta sua. Se la pagina non compare da sola, si inquadra il secondo.
Si scrivono le sessioni, si rivedono le corse, si scaricano in un file, si cambiano le impostazioni. La password è nuova ogni volta e la rete si chiude uscendo dalla scheda, o dopo 5 minuti senza telefoni.

## Le corse in Home Assistant 🏠

Fuori casa il Wi-Fi è spento. Le corse partono quando l'orologio **va in carica**; dopo una corsa ci prova anche da solo, qualche secondo ogni dieci minuti, per sei ore. Senza broker MQTT restano sull'orologio e non cambia niente.

Compaiono da sole, senza scrivere pacchetti (*MQTT discovery*), come un dispositivo «Corse di …»: chilometri e uscite totali, ultima corsa, la sua distanza, durata e cadenza. L'elenco completo è negli attributi di `sensor.corse_<nome>_ultima`, una riga per corsa:
`[quando, nome, secondi, metri, passi, passi al minuto, secondi di corsa vera, tipo]`.

## Che cosa sa e che cosa stima

- **Il tempo è esatto.** Le fasi restano giuste anche a schermo spento e se l'orologio si riavvia a metà corsa.
- **La distanza è una stima.** Non c'è GPS: conta i passi e li moltiplica per la lunghezza del passo, ricavata dall'altezza. Può sbagliare parecchio. Dopo una corsa su un percorso di cui sai la lunghezza tocca **Correggi i km**: da lì in poi usa il tuo passo vero.
- **Non misura il battito** e non stima calorie: non ha i sensori per farlo sul serio.
- Il contapassi correndo e la durata della batteria **non sono ancora stati misurati** con una corsa vera.

## Da dove vengono i programmi

| Cosa | Fonte |
|---|---|
| **Da zero a 5 km**: durate di tutte le 27 uscite, riscaldamento e defaticamento di cinque minuti | Il piano *Couch to 5K* del servizio sanitario inglese: [NHS, Couch to 5K running plan](https://www.nhs.uk/better-health/get-active/get-running-with-couch-to-5k/couch-to-5k-running-plan). L'orologio controlla da solo che le durate tornino (`prova` dal cavo) |
| **Cadenza** di partenza a 165 | In 316 corridori amatoriali la cadenza media era 161,5 ± 8,2 passi al minuto: [tesi, core.ac.uk](https://core.ac.uk/download/237101463.pdf). Vedi anche [PMC9760857](https://pmc.ncbi.nlm.nih.gov/articles/PMC9760857/). Non c'è un numero giusto per tutti: si cambia |
| Lunghezza del passo: 0,55 dell'altezza correndo, 0,41 camminando | **Nessuna fonte solida trovata**: è solo un punto di partenza, per questo si corregge |
| Soglia fra cammino e corsa: 135 passi al minuto | Scelta nostra, un po' sotto le cadenze di corsa misurate |
| Allunghi, ripetute, piramide, salite, finale veloce, *Sorpresa*, stretching | Schemi comuni, con durate scelte da noi: **non** sono un programma di un allenatore |

Chi ricomincia dopo molto tempo, o ha un problema di salute, chieda prima al medico.
