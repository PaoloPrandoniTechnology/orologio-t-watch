// Timer, cronometro, sveglie, pomodoro, calendario, ore nel mondo
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
#include <Preferences.h>
static String due(int n) { char b[4]; snprintf(b, 4, "%02d", n % 100); return b; }
static String dur(int s) { return s >= 3600 ? String(s / 3600) + ":" + due(s / 60 % 60) + ":" + due(s % 60) : due(s / 60) + ":" + due(s % 60); }

// ---- stato, conservato anche se si riavvia
struct Timer { time_t fine; int32_t durata; int32_t fermo; };     // fine 0 = libero; fermo > 0 = in pausa con tot secondi
struct Sveglia { int8_t ora, min; uint8_t giorni; bool accesa; };  // giorni: un bit per giorno, bit 0 = domenica; 0 = una volta
static struct { int v = 1; Timer t[4] = {}; Sveglia s[4] = {{7, 0, 0b0111110, false}, {9, 0, 0b1000001, false}, {12, 30, 0, false}, {22, 45, 0, false}}; } D;
static bool letto = false; static int ultimoMin = -1;
static bool squilla = false; static String allarme; static uint32_t allarmeDa = 0; static int allarmeTimer = -1; static bool allarmeSv = false; static time_t rimanda = 0;
static struct { bool va = false, lavoro = true; time_t fine = 0; int fatti = 0; } pomo;
static void scrivi() { Preferences p; p.begin("tempo"); p.putBytes("d", &D, sizeof D); p.end(); }
static void leggi() { letto = true; Preferences p; p.begin("tempo", true); if (p.getBytesLength("d") == sizeof D) p.getBytes("d", &D, sizeof D); p.end(); }
void allarmeFerma() { allarmeDa = 0; resta(); }     // della telefonata tace solo l'orologio
bool allarmeAttivo() { return allarmeDa; }
static void suonaAllarme(const String& s, int timer, bool sv) { allarme = s; allarmeDa = millis(); allarmeTimer = timer; allarmeSv = sv; extern void chiamataDimentica(); chiamataDimentica(); }
static uint32_t cronoDa = 0, cronoSomma = 0;
void chiamataDimentica() { squilla = false; }
void chiamata(const String& chi) { if (chi.length()) { if (allarmeDa && !squilla) return; suonaAllarme(chi, -1, false); squilla = true; } else if (squilla) { squilla = false; allarmeDa = 0; } }     // vuoto = ha smesso; un allarme già in corso vince
bool tempoInCorso() { return allarmeDa || rimanda || pomo.va || cronoDa; }      // cose che un riavvio farebbe perdere: niente sonno profondo
void allarmeProva() { suonaAllarme("Prova", -1, true); }
void tempoPasso(bool) {
  if (!letto) leggi();
  time_t n = time(nullptr); if (n < 1780000000) return;
  for (int i = 0; i < 4; i++) if (D.t[i].fine && !D.t[i].fermo && n >= D.t[i].fine) { D.t[i].fine = 0; scrivi(); suonaAllarme("Timer da " + dur(D.t[i].durata), i, false); }
  tm t = adesso(); if (t.tm_min != ultimoMin) { ultimoMin = t.tm_min; for (auto& s : D.s) if (s.accesa && s.ora == t.tm_hour && s.min == t.tm_min && (!s.giorni || s.giorni >> t.tm_wday & 1)) { if (!s.giorni) { s.accesa = false; scrivi(); } suonaAllarme(due(s.ora) + ":" + due(s.min), -1, true); } }
  if (rimanda && n >= rimanda) { rimanda = 0; suonaAllarme("Sveglia rimandata", -1, true); }
  if (pomo.va && n >= pomo.fine) { if (pomo.lavoro) pomo.fatti++; pomo.lavoro = !pomo.lavoro; pomo.fine = n + (pomo.lavoro ? 25 : pomo.fatti % 4 ? 5 : 15) * 60; avviso("Pomodoro", pomo.lavoro ? "Si riparte: 25 minuti." : "Pausa. Alzati e guarda lontano.", pomo.lavoro ? ROSSO : VERDE); }
  static uint32_t passo = 0;
  if (allarmeDa && squilla) { if (millis() - allarmeDa > 45000) { allarmeDa = 0; squilla = false; return; }
    if (millis() - passo > 2400) { passo = millis(); vibraSchema("-- --"); for (int i = 0; i < 4; i++) suona(i % 2 ? 1175 : 988, 110, .45, TRIANGOLO, 0, i * 130); } return; }
  if (allarmeDa) { if (millis() - allarmeDa > 90000) { allarmeDa = 0; avviso("Non sentito", allarme, AMBRA, false); return; }
    if (millis() - passo > 1000) { passo = millis(); vibraSchema(allarmeSv ? "- -" : "..."); float k = allarmeSv ? min(.7f, (millis() - allarmeDa) / 30000.0f) : .6f; suona(784, 160, k, TRIANGOLO); suona(988, 160, k, TRIANGOLO, 0, 170); suona(1175, 300, k, TRIANGOLO, 0, 340); } }
}
uint32_t tempoProssimo() {                                 // secondi fino alla prossima cosa da fare: decide quanto può dormire
  time_t n = time(nullptr); uint32_t m = 3600; auto P = [&](time_t f) { if (f > n) m = min<uint32_t>(m, f - n); else m = 1; };
  for (auto& t : D.t) if (t.fine && !t.fermo) P(t.fine); if (pomo.va) P(pomo.fine); if (rimanda) P(rimanda);
  tm t = adesso(); int ora = t.tm_hour * 60 + t.tm_min;
  for (auto& s : D.s) if (s.accesa) { int d = (s.ora * 60 + s.min - ora + 1440) % 1440; if (d) m = min<uint32_t>(m, d * 60 - t.tm_sec); else if (ultimoMin != t.tm_min) m = 1; }
  return max<uint32_t>(1, m);
}
void allarmeDisegna() {
  float k = .5f + .5f * sinf(ora_ms * .008f); sfondo(mischia(NERO, allarmeSv ? AMBRA : accento, .15f + k * .3f), NERO);
  for (int i = 0; i < 3; i++) { float r = fmodf(ora_ms / 12.0f + i * 40, 120); anello(120, 92, r, r + 3, 0, 360, mischia(accento, NERO, r / 120), mischia(accento, NERO, r / 120)); }
  if (squilla) { icona(I_TEL, 120 + sinf(ora_ms * .06f) * 4, 76, BIANCO, 2.6); testo("Ti chiama", 120, 122, F14, GRIGIO); testoBox(allarme, 8, 146, 224, 2, largo(allarme, F24) < 224 ? F24 : F18, BIANCO, 1); if (bottone("Zittisci", 50, 194, 140, 42, accento, NERO)) allarmeDa = 0; if (!allarmeDa) resta(); return; }
  icona(allarmeSv ? I_SVEGLIA : I_TIMER, 120 + sinf(ora_ms * .06f) * 4, 92, BIANCO, 2.6); testo(allarme, 120, 158, F24, BIANCO);
  if (allarmeSv || allarmeTimer >= 0) { if (bottone(allarmeSv ? "+9 min" : "+1 min", 12, 184, 104, 46)) { if (allarmeSv) rimanda = time(nullptr) + 540; else { D.t[allarmeTimer].fine = time(nullptr) + 60; D.t[allarmeTimer].fermo = 0; scrivi(); } allarmeDa = 0; } }
  if (allarmeDa && (bottone("Ferma", 124, 184, 104, 46, accento, NERO))) { allarmeDa = 0; dito.tap = false; }
  if (!allarmeDa) resta();
  testo("o premi il tasto", 120, 14, F12, GRIGIO);
}

// ---------------------------------------------------------------- timer
void appTimer(bool pr) {
  static int scelto = 300; static bool nuovo = true; static float giro = 0; static int ultimo = 300;
  int attivi = 0, primo = -1; for (int i = 0; i < 4; i++) if (D.t[i].fine) { attivi++; if (primo < 0) primo = i; }
  if (pr) nuovo = !attivi; sfondo(NERO, NERO); fps = 30;
  if (nuovo) {
    if (dito.appena) giro = 0;
    if (dito.giu && dito.y0 < 196 && hypotf(dito.x - 120, dito.y - 104) > 40) {   // si gira la ghiera col dito
      float a = atan2f(dito.x - 120, -(dito.y - 104)), b = atan2f(dito.x - dito.dx - 120, -(dito.y - dito.dy - 104)), d = a - b; if (d > PI) d -= 2 * PI; if (d < -PI) d += 2 * PI; giro += d;
      int passo = scelto < 60 ? 5 : scelto < 600 ? 15 : 60; while (fabsf(giro) > .1f) { scelto = constrain(scelto + (giro > 0 ? passo : -passo), 5, 10800); scelto = scelto / passo * passo; if (!scelto) scelto = 5; giro -= giro > 0 ? .1f : -.1f; } }
    if (scelto != ultimo) { ultimo = scelto; vibra(6); }
    anello(120, 104, 88, 98, 0, 360, SCURO, SCURO); anello(120, 104, 88, 98, 0, min(359.0f, scelto / 3600.0f * 360), mischia(AMBRA, ROSSO, .4), AMBRA);
    testo(dur(scelto), 120, 92, scelto >= 3600 ? F34 : N54, BIANCO); testo("gira la ghiera", 120, 128, F14, GRIGIO);
    static const int V[] = {180, 480, 600, 1800}; for (int i = 0; i < 4; i++) if (bottone(String(V[i] / 60) + "'", 6 + i * 40, 202, 36, 34)) scelto = V[i];
    if (bottone("Via", 170, 198, 64, 40, AMBRA, NERO)) { for (auto& t : D.t) if (!t.fine) { t = {time(nullptr) + scelto, scelto, 0}; scrivi(); nuovo = false; suona(660, 80, .4); suona(990, 120, .4, SENO, 0, 90); break; } if (nuovo) brindisi("Quattro timer: basta così"); }
    return;
  }
  if (primo < 0) { nuovo = true; return; }
  int n = 0; for (int i = 0; i < 4; i++) { auto& t = D.t[i]; if (!t.fine) continue; float r = t.fermo ? t.fermo : max<float>(0, t.fine - time(nullptr)); 
    if (attivi == 1) { anello(120, 100, 84, 96, 0, 360, SCURO, SCURO); timeval v; gettimeofday(&v, nullptr); float f = t.fermo ? r : max(0.0, t.fine - v.tv_sec - v.tv_usec / 1e6); anello(120, 100, 84, 96, 0, 359.5f * f / t.durata, r < 10 ? ROSSO : AMBRA, r < 10 ? ROSSO : rgb(255, 220, 120)); testo(dur(ceilf(f)), 120, 94, f >= 3600 ? F34 : N54, t.fermo ? GRIGIO : BIANCO); testo("su " + dur(t.durata), 120, 128, F14, GRIGIO); if (toccato(40, 20, 160, 160)) { if (t.fermo) { t.fine = time(nullptr) + t.fermo; t.fermo = 0; } else t.fermo = max(1.0f, r); scrivi(); } }
    else { int y = 6 + n * 48; scheda(8, y, 224, 44); tela.fillSmoothRoundRect(8, y, max(28.0f, 224 * r / t.durata), 44, 14, mischia(CARTA, AMBRA, .35)); testo(dur(r), 22, y + 22, F24, t.fermo ? GRIGIO : BIANCO, 0); icona(t.fermo ? I_TIMER : I_CRONO, 160, y + 22, AMBRA, .8); testo("×", 212, y + 22, F24, GRIGIO); if (toccato(190, y, 44, 44)) { t.fine = 0; t.fermo = 0; scrivi(); } else if (toccato(8, y, 180, 44)) { if (t.fermo) { t.fine = time(nullptr) + t.fermo; t.fermo = 0; } else t.fermo = max(1.0f, r); scrivi(); } }
    n++; }
  if (bottone("+", 60, 200, 56, 38)) nuovo = true;
  if (attivi == 1 && bottone("Annulla", 124, 200, 84, 38, CARTA, ROSSO)) { D.t[primo] = {}; scrivi(); nuovo = true; }
}

// ---------------------------------------------------------------- cronometro: si ferma anche con un colpo sul tavolo
void appCrono(bool pr) {
  uint32_t &da = cronoDa, &somma = cronoSomma; static uint32_t giri[20]; static int n = 0; static bool colpo = false; static uint32_t botta = 0; static Scorri sc;
  uint32_t t = somma + (da ? millis() - da : 0); sfondo(NERO, NERO); fps = da ? 40 : 15; if (da) resta(); if (pr) sc.y = 0;
  auto via = [&] { if (da) { somma += millis() - da; da = 0; } else da = millis(); vibra(25); suona(1200, 30, .3); };
  if (colpo && fabsf(moto.forza - 1) > .55f && millis() - botta > 700) { botta = millis(); via(); }
  float s = fmodf(t / 1000.0f, 60); anello(120, 82, 70, 76, 0, 360, SCURO, SCURO); anello(120, 82, 70, 76, s * 6 - 60, s * 6 + .1f, NERO, CIANO, false); lancetta(s * 6, 60, 78, 2, BIANCO, 120, 82);
  uint32_t m = t / 60000; char b[12]; snprintf(b, sizeof b, "%u:%02u", m, t / 1000 % 60); testo(b, 120, 74, m > 9 ? F34 : N54, BIANCO); snprintf(b, sizeof b, ".%02u", t / 10 % 100); testo(b, 120, 110, F24, CIANO);
  if (bottone(da ? "Stop" : "Via", 128, 166, 104, 36, da ? ROSSO : VERDE, NERO)) via();
  if (bottone(da ? "Giro" : "Zero", 8, 166, 80, 36)) { if (da) { if (n < 20) giri[n++] = t; } else { somma = 0; n = 0; } }
  if (bottone("", 92, 166, 32, 36, colpo ? CIANO : CARTA)) { colpo = !colpo; brindisi(colpo ? "Ora parte e si ferma con un colpo" : "Colpo disattivato"); } icona(I_BERSAGLIO, 108, 184, colpo ? NERO : BIANCO, .7);
  for (int i = 0; i < 2 && i < n; i++) { int k = n - 1 - i; uint32_t g = giri[k] - (k ? giri[k - 1] : 0); snprintf(b, sizeof b, "%u:%05.2f", g / 60000, g % 60000 / 1000.0f); testo("Giro " + String(k + 1), 24 + i * 112, 214, F14, GRIGIO, 0); testo(b, 24 + i * 112, 230, F14, BIANCO, 0); }
}

// ---------------------------------------------------------------- sveglie
void appSveglie(bool pr) {
  static int sel = -1; if (pr) sel = -1; sfondo(NERO, NERO); fps = 20;
  if (sel < 0) { for (int i = 0; i < 4; i++) { auto& s = D.s[i]; int y = 6 + i * 58; scheda(8, y, 224, 54); testo(due(s.ora) + ":" + due(s.min), 20, y + 20, F24, s.accesa ? BIANCO : GRIGIO, 0);
      static const char* L = "DLMMGVS"; if (!s.giorni) testo("una volta", 20, y + 42, F14, GRIGIO, 0); else for (int g = 0; g < 7; g++) { int d = (g + 1) % 7; testo(String(L[d]), 26 + g * 16, y + 42, F14, s.giorni >> d & 1 ? accento : rgb(70, 76, 90)); }
      scheda(172, y + 13, 48, 28, s.accesa ? VERDE : rgb(70, 76, 90), 14); cerchio(s.accesa ? 206 : 186, y + 27, 11, BIANCO);
      if (toccato(160, y, 72, 54)) { s.accesa = !s.accesa; scrivi(); if (s.accesa) { uint32_t m = ((s.ora * 60 + s.min) - (adesso().tm_hour * 60 + adesso().tm_min) + 1440) % 1440; brindisi("Suona alle " + due(s.ora) + ":" + due(s.min) + (s.giorni ? "" : m > 0 ? ", fra " + String(m / 60) + " h " + String(m % 60) + "'" : "")); } }
      else if (toccato(8, y, 150, 54)) sel = i; } return; }
  auto& s = D.s[sel]; static float ao, am; auto rullo = [&](int x, int8_t& v, int mod, float& acc) { scheda(x, 14, 96, 116, SCURO, 18); if (dito.appena) acc = 0; if (dito.giu && dito.x0 >= x && dito.x0 < x + 96 && dito.y0 < 134) { acc += dito.dy; while (fabsf(acc) > 16) { v = (v + (acc < 0 ? 1 : mod - 1)) % mod; acc -= acc > 0 ? 16 : -16; vibra(6); } } testo(due(v + mod - 1 == mod - 1 ? mod - 1 : v - 1), x + 48, 32, F18, rgb(80, 86, 100)); testo(due(v), x + 48, 72, N54, BIANCO); testo(due((v + 1) % mod), x + 48, 114, F18, rgb(80, 86, 100)); };
  rullo(20, s.ora, 24, ao); rullo(124, s.min, 60, am); testo(":", 120, 70, F34, GRIGIO);
  static const char* L = "DLMMGVS"; for (int g = 0; g < 7; g++) { int d = (g + 1) % 7, x = 20 + g * 33; bool o = s.giorni >> d & 1; cerchio(x, 160, 15, o ? accento : CARTA); testo(String(L[d]), x, 160, F14, o ? NERO : BIANCO); if (toccato(x - 16, 142, 33, 36)) s.giorni ^= 1 << d; }
  if (bottone("Fatto", 60, 190, 120, 42, accento, NERO)) { s.accesa = true; scrivi(); sel = -1; }
}

// ---------------------------------------------------------------- pomodoro
void appPomodoro(bool) {
  sfondo(rgb(28, 6, 8), NERO); fps = 20; int r = pomo.va ? max<int>(0, pomo.fine - time(nullptr)) : 1500, tot = pomo.lavoro ? 1500 : pomo.fatti % 4 ? 300 : 900; uint16_t c = pomo.lavoro ? ROSSO : VERDE;
  anello(120, 104, 82, 92, 0, 360, SCURO, SCURO); anello(120, 104, 82, 92, 0, 359.5f * r / tot, c, mischia(c, AMBRA, .5));
  testo(dur(r), 120, 98, N54, BIANCO); testo(!pomo.va ? "concentrazione" : pomo.lavoro ? "al lavoro" : "pausa", 120, 134, F14, GRIGIO);
  for (int i = 0; i < 4; i++) cerchio(90 + i * 20, 64, 4, i < pomo.fatti % 4 || (pomo.fatti && pomo.fatti % 4 == 0 && !pomo.lavoro) ? ROSSO : CARTA);
  if (bottone(pomo.va ? "Ferma" : "Inizia", 60, 200, 120, 38, pomo.va ? CARTA : ROSSO)) { pomo.va = !pomo.va; pomo.lavoro = true; pomo.fine = time(nullptr) + 1500; if (!pomo.va) pomo.fatti = 0; }
}

// ---------------------------------------------------------------- calendario
static bool festa(int g, int m, int a) {                    // festività italiane, Pasqua compresa
  static const int F[][2] = {{1, 1}, {6, 1}, {25, 4}, {1, 5}, {2, 6}, {15, 8}, {1, 11}, {8, 12}, {25, 12}, {26, 12}}; for (auto& f : F) if (f[0] == g && f[1] == m) return true;
  int A = a % 19, b = a / 100, c = a % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, h = (19 * A + b - d - (b - f + 1) / 3 + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, mm = (A + 11 * h + 22 * l) / 451, me = (h + l - 7 * mm + 114) / 31, gi = (h + l - 7 * mm + 114) % 31 + 1;
  if (m == me && g == gi) return true; tm t = {}; t.tm_year = a - 1900; t.tm_mon = me - 1; t.tm_mday = gi + 1; t.tm_hour = 12; mktime(&t); return m == t.tm_mon + 1 && g == t.tm_mday;
}
void appCalendario(bool pr) {
  static int sp = 0; if (pr) sp = 0; if (dito.swipe == 4) sp++; if (dito.swipe == 3) sp--; if (dito.swipe == 2) sp++;
  static const char* M[] = {"Gennaio", "Febbraio", "Marzo", "Aprile", "Maggio", "Giugno", "Luglio", "Agosto", "Settembre", "Ottobre", "Novembre", "Dicembre"};
  tm o = adesso(), t = {}; t.tm_year = o.tm_year; t.tm_mon = o.tm_mon + sp; t.tm_mday = 1; t.tm_hour = 12; mktime(&t); sfondo(NERO, NERO); fps = 15;
  testo(M[t.tm_mon], 14, 18, F24, BIANCO, 0); testo(String(t.tm_year + 1900), 226, 18, F18, accento, 2);
  static const char* L = "LMMGVSD"; for (int i = 0; i < 7; i++) testo(String(L[i]), 21 + i * 33, 46, F14, i > 4 ? ROSSO : GRIGIO);
  int c = (t.tm_wday + 6) % 7, mese = t.tm_mon; for (int g = 1; g <= 31; g++) { tm x = t; x.tm_mday = g; mktime(&x); if (x.tm_mon != mese) break; int p = c + g - 1, X = 21 + p % 7 * 33, Y = 72 + p / 7 * 29; bool og = !sp && g == o.tm_mday; if (og) cerchio(X, Y, 14, accento); testo(String(g), X, Y, F14, og ? NERO : p % 7 == 6 || festa(g, mese + 1, t.tm_year + 1900) ? ROSSO : BIANCO); }
  if (casa.rifiuti[0]) testo(String("Rifiuti: ") + casa.rifiuti, 120, 230, F14, GRIGIO);
}

// ---------------------------------------------------------------- ore nel mondo
void appMondo(bool) {
  static const struct { const char* n; const char* tz; } C[] = {{"Londra", "GMT0BST,M3.5.0/1,M10.5.0"}, {"New York", "EST5EDT,M3.2.0,M11.1.0"}, {"Cupertino", "PST8PDT,M3.2.0,M11.1.0"}, {"Shenzhen", "CST-8"}, {"Tokyo", "JST-9"}};
  sfondo(rgb(6, 10, 22), NERO); fps = 4; time_t n = time(nullptr); int qui = adesso().tm_hour;
  for (int i = 0; i < 5; i++) { setenv("TZ", C[i].tz, 1); tzset(); tm t; localtime_r(&n, &t); int y = 4 + i * 47; bool g = t.tm_hour >= 7 && t.tm_hour < 19; scheda(8, y, 224, 43, g ? rgb(34, 70, 120) : rgb(16, 18, 40)); cerchio(28, y + 21, 7, g ? AMBRA : rgb(200, 206, 230)); if (!g) cerchio(31, y + 18, 6, rgb(16, 18, 40)); testo(C[i].n, 46, y + 15, F18, BIANCO, 0); int d = t.tm_hour - qui; if (d > 12) d -= 24; if (d < -12) d += 24; testo(String(d > 0 ? "+" : "") + d + " h", 46, y + 33, F14, GRIGIO, 0); testo(due(t.tm_hour) + ":" + due(t.tm_min), 222, y + 21, F24, BIANCO, 2); }
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
}
