// Secondo utente: l'orologio per correre senza telefono. Motore e memoria in corsa.cpp, schermate in corsa_ui.cpp, telefono e invio a casa in corsa_rete.cpp
#pragma once
#include "segreti.h"
#include <Arduino.h>
#ifndef NOME2
#define NOME2 ""                                         // vuoto = un utente solo, nessuna domanda all'accensione
#endif
constexpr bool DUE_UTENTI = sizeof(NOME2) > 1;
extern int utente;                                       // 0 il primo, 1 chi corre
void utenteCambia(int u);                                // lo ricorda e riavvia
void utenteChiedi();                                     // riavvia facendo la domanda
int utenteAvvio(bool acceso);                            // da setup(): dice chi è, chiedendolo se serve

enum TipoFase : uint8_t { CAMMINA, CORRI, VELOCE, FERMATI, RISCALDA, DEFATICA };      // le prime quattro si scelgono, le altre due le mette la sessione
struct Fase { uint8_t tipo, riserva; uint16_t sec; };
#define MAX_FASI 16
#define MAX_SESSIONI 12
#define MAX_CORSE 60
struct Sessione { char nome[22]; uint8_t giri, n; uint16_t riscalda, defatica; Fase f[MAX_FASI]; };
int fasiTotali(const Sessione& s);
Fase faseNumero(const Sessione& s, int i);
uint32_t durataTotale(const Sessione& s);

enum Modo : uint8_t { M_SESSIONE, M_LIBERA, M_TEMPO, M_KM, M_CADENZA, M_STRETCHING };
enum { EV_FASE = 1, EV_CONTO = 2, EV_FINE = 4, EV_META = 8, EV_TRAGUARDO = 16, EV_KM = 32, EV_ACQUA = 64, EV_LENTA = 128, EV_RAPIDA = 256, EV_FERMA = 512, EV_RIPARTE = 1024 };
struct Corsa {                                           // sta nella memoria che sopravvive a un riavvio: una corsa non si perde
  uint32_t firma; Modo modo; bool viva, pausa, daSola, completa, delPiano; int16_t fase; uint32_t faseDa;      // faseDa: secondo di corsa in cui è iniziata la fase
  time_t inizio, da; uint32_t somma, obiettivo, grezzi, passi, secCorsa; float metri; uint32_t detti; time_t fermaDa; Sessione s; };
extern Corsa C;
extern int cadenza;                                      // passi al minuto, media degli ultimi 12 secondi
extern int32_t salto; extern uint32_t passiFinti;        // per le prove dal cavo: secondi avanti, passi inventati
void corsaParte(Modo m, const Sessione* s, uint32_t obiettivo, bool delPiano);
uint32_t corsaPasso();                                   // da chiamare spesso: conta e dice che cosa è successo (EV_…)
void corsaPausa(bool si, bool daSola = false);
void corsaSalta();
bool corsaSalva();                                       // falso se troppo breve
bool corsaRiprendi();                                    // dopo un riavvio
uint32_t corsaAttiva();                                  // secondi senza le pause
uint32_t faseResta(); uint32_t corsaProssimo();          // secondi che mancano alla fase dopo; al prossimo avviso

struct ImpCorsa { int versione = 1; uint8_t tema = 0, luce = 3, vol = 7, meta = 3, acqua = 0, piano = 0, altezza = 165, cad = 165; bool vibra = true, sempre = true, autoPausa = false; uint8_t obKm = 50 /* decimi */, obMin = 30;
  uint16_t passoCorsa = 0, passoCammino = 0;             // millimetri; 0 = dall'altezza
  uint32_t totMetri = 0, totCorse = 0, inviate = 0; };
struct Registro { uint32_t quando; uint16_t sec, secCorsa, metri, passi; uint8_t cad; Modo modo; char nome[18]; };
extern ImpCorsa ic; extern Sessione sess[MAX_SESSIONI]; extern int nSess; extern Registro corse[MAX_CORSE]; extern int nCorse;      // corse: dalla più vecchia
void corsaCarica(); void icSalva(); void sessSalva(); void corseSalva();
float passoMetri(bool corsa);
void kmCorreggi(int i, float km);                        // la distanza vera di una corsa: da lì in poi stima meglio
int corseSettimana();                                    // da lunedì
extern const Sessione PRONTI[]; extern const int nPronti;
Sessione pianoUscita(int i);                             // 0..26: tre uscite a settimana per nove settimane
Sessione fartlek(); Sessione stretching(); extern const char* const ESERCIZI[];
const char* faseNome(uint8_t t);
String durata(uint32_t s);
bool corsaProva();                                       // autocontrollo del motore, dal cavo: "prova"

// corsa_ui.cpp
void corsaInizia(int perche); void corsaCiclo();
// corsa_rete.cpp
class PubSubClient;
void corsePubblica(PubSubClient& m); void corseArrivate(uint32_t quante);       // "arrivate" quando il broker rimanda indietro la conferma
#define CORSE_OK "orologio/corse/ok"
bool corseDaInviare();
int invioCasa(int secondi);                              // accende il Wi-Fi, manda, prende l'ora, spegne. 0 niente rete, 1 rete ma casa muta, 2 fatto
void invioParte(); extern volatile int invioStato;       // lo stesso senza fermare lo schermo: -1 in corso, poi il risultato; -2 mai
void telefonoApre(); void telefonoPasso(); void telefonoChiude(); extern String telefonoRete, telefonoChiave; int telefoni();
