// Tutto quello che tocca l'hardware del T-Watch 2020 V1
#pragma once
#include <Arduino.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <time.h>

#define LATO 240

class Schermo : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 pannello;
  lgfx::Bus_SPI bus;
public:
  Schermo();
};
extern Schermo schermo;
extern LGFX_Sprite tela;       // si disegna qui (PSRAM), poi si manda allo schermo
extern LGFX_Sprite vecchia;    // la schermata di prima, per le transizioni
extern uint16_t* px;           // i pixel della tela (RGB565 con i byte scambiati)

// ---- movimento, in g: x > 0 se il lato destro è in basso, y > 0 se il lato alto è in basso, z = 1 con lo schermo in su
struct Moto { float x = 0, y = 0, z = 1; float forza = 1; };
extern Moto moto;
void leggiMoto();
bool alzato();                    // girato verso il viso

// ---- energia
struct Energia { int percento = 0; float volt = 0; float mA = 0; bool usb = false; bool carica = false; bool c_e = true; float mAhUsati = 0; };
extern Energia energia;
void segnaApp(int a);          // scatola nera: ultima app aperta, resta nell'AXP202
void leggiEnergia();
// sonno profondo: resta acceso solo l'orologio interno; al risveglio il programma riparte da capo
enum Sveglio { S_ACCESO, S_TASTO, S_POLSO, S_FISCHIO, S_ORA, S_TOCCO };
Sveglio risveglio();              // da chiamare per prima cosa: se non c'è niente da fare si riaddormenta e non torna
void sonnoProfondo(uint32_t s, uint32_t orecchio, bool conPolso, bool conTocco, time_t mosso);     // s = secondi fino al prossimo impegno; orecchio = ogni quanto ascoltare il telefono (0 mai; se fermo da 5 minuti ogni 60); mosso = ultimo movimento
time_t mossoNelSonno();
extern bool tastoTenuto;          // il tasto è premuto da un secondo e mezzo
float consumo();                 // mA che l'orologio assorbe adesso, dal cavo o dalla batteria
void caricaSi(bool si);           // ferma la carica: solo così dal cavo si misura il consumo vero
extern float consumoDormendo;     // ultimo valore letto appena sveglio, prima che il chip faccia una nuova misura
bool toccoVivo();              // il chip del tocco risponde
bool tastoPremuto();           // pressione breve del pulsante laterale
void spegniTutto();

bool hwInizia();               // false se manca qualcosa: vedi hwEsito
extern String hwEsito;

// ---- tocco
bool leggiTocco(int& x, int& y);

// ---- vibrazione
void vibra(int ms);
void vibraSchema(const char* s);   // '.' breve, '-' lunga, ' ' pausa
void vibraPasso();

// ---- suono: tre voci sintetizzate, ognuna con forma, inizio e fine morbidi
enum Forma { SENO, QUADRA, DENTE, RUMORE, TRIANGOLO };
void suona(float hz, int ms, float vol = 0.5, Forma f = SENO, float hzFine = 0, int ritardo = 0);
void suonaContinuo(float hz, float vol, Forma f = SENO);   // vol 0 = ferma
void suonoClic();
bool suonoAttivo();
extern bool muto;
extern int volume;             // 0..10

// ---- ora
void oraDaRtc();
void rtcDaOra();
struct tm adesso();
extern bool oraValida;

// ---- luminosità e sonno
void luminosita(float k);       // 0..1, luce vera (8192 gradini)
float luceDi(int pos);          // posizione del cursore 0..1000 -> luce: ogni punto cambia la luce della stessa percentuale, così in basso è fine
enum Risveglio { R_TASTO, R_TOCCO, R_POLSO, R_TEMPO };
Risveglio dormiLeggero(uint32_t secondi, bool conTocco, bool conPolso);
uint32_t passiOggi(); extern volatile uint32_t passiVisti;   // solo dal ciclo principale; gli altri compiti leggono passiVisti
void passiAzzera();
uint32_t passiGrezzi(); extern bool passiFermi;     // il contatore del sensore; passiFermi: i passi di chi corre non finiscono nel conto del primo utente

// ---- infrarossi
void irSpegniTv(int quale);    // -1 = tutte le marche, una dopo l'altra
void irPhilips(uint8_t comando);
int irQuante();
const char* irNome(int i);
