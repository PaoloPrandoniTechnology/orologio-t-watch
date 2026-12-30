// Wi-Fi, casa (MQTT in casa, il telefono via Bluetooth fuori), striscia LED, aggiornamenti senza cavo
#pragma once
#include "segreti.h"
#include <Arduino.h>

struct Voce2 { char nome[16]; float v; };
struct Casa {
  bool valida = false; uint32_t quando = 0;                 // millis() dell'ultimo aggiornamento
  float watt = 0, kwh = 0, kwhMese = 0, press = 0; Voce2 circuiti[8]; int nCirc = 0;
  float fuoriT = NAN, fuoriU = NAN, pioggiaOra = 0, pioggiaOggi = 0;
  struct Stanza { char nome[12]; float t, u; } stanze[4]; int nStanze = 0;
  char meteo[20] = ""; struct Giorno { char nome[4]; char c[20]; int max, min, pioggia; } prev[5]; int nPrev = 0;
  int alba = 450, tramonto = 1010;                          // minuti dalla mezzanotte
  uint16_t luci = 0;                                        // un bit per ogni voce di LUCI in app_casa.cpp
  struct Elettro { char nome[16]; bool va; int perc, resta; } elettro[4]; int nElettro = 0;
  int golfPerc = -1, golfKm = 0; float golfTot = 0, golfL = 0, golfBatt = 0; bool golfViaggia = false; char golfTagliando[12] = "", golfUltimo[16] = "";
  struct { float kmL = 0, euro = 0; int minuti = 0; } viaggio; struct { float euro = 0, litri = 0, prezzo = 0; char data[8] = ""; } pieno; char scade[3][12] = {"", "", ""};   // bollo, assicurazione, revisione
  char botUmore[16] = "", botNome[24] = ""; bool botAcceso = false;
  bool cuoce = false; float cappaT = 0, cappaA = 0; bool cappaVent = false;
  char titolo[64] = "", artista[48] = "", suona[10] = ""; int vol = 0; char lettore[20] = "";
  float termT = NAN, termSet = NAN; char termModo[12] = "", termFa[12] = "";
  bool gente = true, internet = true; char rifiuti[40] = "", tg[48] = "";
  struct Volo { char nome[10], tipo[8], da[5], a[5]; int quota, vel, dist, rotta, dir; } voli[6]; int nVoli = 0;
};
extern Casa casa;
struct Storia { float watt[24], fuori[24]; int n = 0; uint32_t quando = 0; };      // medie di ogni ora, dalla più vecchia
extern Storia storia;

enum StatoRete { RETE_SPENTA, RETE_CERCA, RETE_WIFI, RETE_CASA, RETE_PONTE };
extern volatile StatoRete statoRete;
extern volatile bool reteOccupata;
extern String rispostaBot;                 // ultima risposta di "Chiedi"
extern volatile uint32_t rispostaQuando;

void reteInizia();
void reteVoglio(bool si);                  // accende o spegne la radio
bool reteCollegata();                      // con la casa, da dentro o da fuori
bool inCasa();                             // sulla rete di casa: solo qui funzionano LED diretti e aggiornamenti
bool comando(const String& cosa, const String& id = "", const String& valore = "");
void wifiServe();                          // da chiamare a ogni fotogramma da chi non può farne a meno (LED diretti, radar)
extern bool telefonoUso; void telefonoUsoScrivi(bool v); extern volatile uint32_t telefonoVisto;     // Bluetooth sì/no; ultima volta che il telefono ha risposto (time)
extern bool wifiMai, wifiSempre; void wifiSempreScrivi(bool v); void wifiMaiScrivi(bool v);   // di serie no: si passa dal telefono, il Wi-Fi solo se manca o se serve
bool reteServe();                          // c'è un comando da mandare, o un'app che vuole il Wi-Fi
void fischioSentito();                     // il telefono chiama: al prossimo collegamento si va diritti da lui
void fischioChiedi(); int fischioEsito();  // il telefono ha una notifica? 0 non so ancora, 1 no, 2 sì. Solo a rete spenta
void svegliaRete();                        // chiede subito i dati nuovi
void ledDiretti(const uint8_t* rgb, int quanti);   // colori in tempo reale sulla striscia della cucina; smettendo torna com'era
#ifndef LED_CUCINA
#define LED_CUCINA 379
#endif
extern bool ledVerso;                      // true: il LED 0 è a destra di chi guarda, quindi destra e sinistra si scambiano
void ledVersoScrivi(bool v);
void ledLascia(const uint8_t* rgb, int quanti, int peso);   // il disegno resta sulla striscia anche a orologio spento (peso = luce, 0..100)
void ledSpegni(); extern volatile bool ledMuta;
String reteDettagli();
bool cronoRete();                          // vero quando l'ora è stata presa da Internet
void provaCasa(const char* json);          // per le prove dal cavo
