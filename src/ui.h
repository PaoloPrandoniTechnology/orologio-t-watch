// Grafica, tocchi e struttura delle schermate
#pragma once
#include "segreti.h"
#include "hw.h"

// ---- colori
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t swp(uint16_t c) { return (c >> 8) | (c << 8); }
#define NERO   0
#define BIANCO 0xFFFF
#define GRIGIO rgb(130, 138, 152)
#define SCURO  rgb(24, 27, 34)
#define CARTA  rgb(38, 42, 52)
#define CIANO  rgb(0, 220, 255)
#define VERDE  rgb(48, 230, 120)
#define ROSSO  rgb(255, 62, 72)
#define AMBRA  rgb(255, 176, 32)
#define VIOLA  rgb(168, 96, 255)
#define BLU    rgb(48, 120, 255)
#define ROSA   rgb(255, 80, 170)
uint16_t mischia(uint16_t a, uint16_t b, float k);     // k = 0 dà a, 1 dà b
uint16_t arcobaleno(float h, float s = 1, float v = 1);
extern uint16_t accento;                               // colore scelto nelle impostazioni

// ---- caratteri (Inter)
enum Car { F14, F18, F24, F34, N54, N78, N110, F12, E28, E40, E72, M54, M80, E130 };
void uiInizia();
inline String maiusc(String s) { s.toUpperCase(); return s; }
inline String minusc(String s) { s.toLowerCase(); return s; }
int testo(const String& s, int x, int y, Car f, uint16_t c = BIANCO, int al = 1);  // al: 0 sinistra, 1 centro, 2 destra; y = centro della riga
int largo(const String& s, Car f);
void testoBox(const String& s, int x, int y, int w, int righe, Car f, uint16_t c, int al = 0, int passo = 0);
int righeTesto(const String& s, int w, Car f);

// ---- forme
void sfondo(uint16_t alto, uint16_t basso);
void anello(int cx, int cy, float r0, float r1, float a0, float a1, uint16_t c0, uint16_t c1, bool tondo = true);  // gradi, 0 = in alto, orario
void scheda(int x, int y, int w, int h, uint16_t c = CARTA, int r = 14);
void barra(int x, int y, int w, int h, float k, uint16_t c, uint16_t fondo = CARTA);
void lancetta(float gradi, float da, float a, float grosso, uint16_t c, int cx = 120, int cy = 120);
void scurisci(int x, int y, int w, int h, int parti = 1);   // dimezza la luce
inline void punto(int x, int y, uint16_t c) { if ((unsigned)x < LATO && (unsigned)y < LATO) px[y * LATO + x] = swp(c); }
inline void cerchio(float x, float y, float r, uint16_t c) { tela.fillSmoothCircle(x, y, r, c); }

// ---- icone disegnate, 24x24 circa attorno al centro
enum Icona { I_LUCE, I_CASA, I_METEO, I_MUSICA, I_TIMER, I_CRONO, I_SVEGLIA, I_CAL, I_PASSI, I_BACCHETTA, I_BOT, I_AUTO, I_FULMINE, I_TV, I_TORCIA, I_LIVELLA,
  I_WIFI, I_CALC, I_DADO, I_GIOCO, I_CUBO, I_ONDA, I_SPADA, I_CUORE, I_INGRANAGGIO, I_CAMPANA, I_BATTERIA, I_LUNA, I_QR, I_CHAT, I_FUOCO, I_GOCCIA, I_TENDA, I_TEL,
  I_BERSAGLIO, I_PENNELLO, I_STELLA, I_SERPE, I_BOMBA, I_PULSE, I_NOTA, I_GLOBO, I_TERMO, I_LISTA,
  I_AEREO, I_POMODORO, I_UCCELLO, I_MURO, I_BLOCCHI, I_QUATTRO, I_2048, I_PONG, I_ZAMPA, I_FIORE, I_TAMBURO, I_LABIRINTO, I_PORTA, I_CELLE, I_ANTENNA, I_CLESSIDRA, I_METRONOMO };
void icona(Icona i, int x, int y, uint16_t c, float k = 1);
void iconaMeteo(const String& cond, int x, int y, float k = 1, bool notte = false);

// ---- tocco del fotogramma
struct Dito { bool giu = false, appena = false, su = false; int x = 0, y = 0, x0 = 0, y0 = 0, dx = 0, dy = 0; uint32_t da = 0;
  bool tap = false; int swipe = 0; bool lungo = false; };      // swipe: 1 destra, 2 sinistra, 3 giù, 4 su
extern Dito dito;
extern int ditoLargo, ditoLungo;               // quanto può spostarsi e durare un tocco: di più per chi corre
void leggiDito();
bool toccato(int x, int y, int w, int h);                       // tap dentro il riquadro (lo consuma)
bool tenuto(int x, int y, int w, int h, uint16_t c = BIANCO, int ms = 550);    // comando che vale solo tenendo premuto
void toccoVigile(bool si);                                      // legge il dito solo a schermo acceso
bool tieni(int x, int y, int w, int h);                         // dito appoggiato dentro
bool bottone(const String& s, int x, int y, int w, int h, uint16_t c = CARTA, uint16_t ct = BIANCO);
struct Scorri { float y = 0, v = 0; int fondo = 0; void passo(int altezza, int visibile = 240); };  // elenco che scorre con inerzia

// ---- app e quadranti
struct App { const char* nome; Icona icona; uint16_t colore; void (*fai)(bool prima); };
extern const App app[]; extern const int nApp;
struct Quadrante { const char* nome; void (*fai)(bool prima); int ms; const char* gruppo; };                                  // ms = ogni quanto si ridisegna
extern const Quadrante quadranti[]; extern const int nQuadranti;

extern uint32_t ora_ms;        // millis() del fotogramma
extern float dt;               // secondi dal fotogramma di prima
void resta();                  // tiene acceso lo schermo
void chiudi();                 // torna al quadrante
void apri(const char* nome);
extern int fps;                // fotogrammi al secondo voluti dalla schermata
void avviso(const String& titolo, const String& testo, uint16_t c = 0xFFFF, bool suono = true);
struct Avviso { String titolo, testo; time_t quando; uint16_t colore; };
extern Avviso avvisi[12]; extern int nAvvisi;
void brindisi(const String& s);   // scritta breve in basso
