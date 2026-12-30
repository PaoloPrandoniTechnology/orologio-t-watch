// Orologio LilyGO T-Watch 2020 V1
#include <WiFi.h>
#include <Wire.h>
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
#include "corsa.h"
#include <Preferences.h>
#include <esp_task_wdt.h>
#include <esp_ota_ops.h>

uint32_t ora_ms; float dt; int fps = 30;
Impostazioni imp;
Avviso avvisi[12]; int nAvvisi = 0;
enum Vista { QUADRANTE, MENU, RAPIDO, IN_APP, GALLERIA, RECENTI, SPEGNERE };
static Vista vista = QUADRANTE;
static int appOra = -1, nuovi = 0;
static int aperto = -1;                                  // l'avviso che si sta leggendo per intero
static bool prima = true, acceso = true, comodino = false;     // comodino: il salvaschermo in carica
static uint32_t ultimoUso, transDa = 0; static int transDir = 0;      // 1 da destra, 2 da sinistra, 3 dal basso, 4 dall'alto, 5 zoom
static String brind; static uint32_t brindDa = 0;
extern bool prendiAvviso(String&, String&, uint16_t&);
extern void tempoPasso(bool schermoSpento); extern uint32_t tempoProssimo();   // sveglie e timer: app_tempo.cpp
extern bool allarmeAttivo(); extern void allarmeFerma(); extern void allarmeDisegna();
extern void bacchettaPasso();
extern void ditoFinto(bool, int, int);

void resta() { ultimoUso = millis(); }
void brindisi(const String& s) { brind = s; brindDa = millis(); resta(); }
static int barre = 0; static uint32_t barreDa = 0;        // 1 barra di stato in alto, 2 tasti in basso: vedi bordi()
static bool ridisegna = false;
static Vista dietro = QUADRANTE, origine = QUADRANTE;     // cosa c'è sotto al pannello; da dove si è aperta l'app
static int recenti[6] = {-1, -1, -1, -1, -1, -1};
static void passa(int dir) {
  barre = 0;
  tela.setFont(nullptr);
  memcpy(vecchia.getBuffer(), px, LATO * LATO * 2);
  transDa = millis(); transDir = dir; prima = true; fps = 30;
  dito.tap = false; dito.swipe = 0;
  suonaContinuo(0, 0);
}
void chiudi() { aperto = -1; if (vista == QUADRANTE) return; int d = vista == MENU ? 4 : vista == RAPIDO ? 3 : vista == GALLERIA ? 5 : 2; passa(d); vista = QUADRANTE; appOra = -1; salvaImp(); }
void apri(const char* n) { for (int i = 0; i < nApp; i++) if (!strcmp(app[i].nome, n)) {
    int k = 0; while (k < 5 && recenti[k] != i) k++; for (; k; k--) recenti[k] = recenti[k - 1]; recenti[0] = i;
    passa(5); origine = vista == MENU ? MENU : QUADRANTE; vista = IN_APP; appOra = i; return; } }
static void sopra(Vista v, int dir) { if (vista == v) return; if (vista != RAPIDO && vista != RECENTI && vista != SPEGNERE) dietro = vista; passa(dir); vista = v; }      // l'app sotto resta com'è
static void torna() { if (dietro == QUADRANTE) { chiudi(); return; } aperto = -1; passa(vista == RAPIDO ? 3 : 2); vista = dietro; prima = false; ridisegna = true; }

// ---------------------------------------------------------------- impostazioni
static String preferite;                                 // le app con la stella: ",Luci,Musica,"
void caricaImp() { Preferences p; p.begin("orologio", true); if (p.getBytesLength("imp") == sizeof imp) p.getBytes("imp", &imp, sizeof imp); preferite = p.getString("pref", ",Luci,Comandi,Musica,Timer,"); p.end();
  volume = imp.volume; muto = imp.muto; accento = imp.accento; imp.quadrante = constrain(imp.quadrante, 0, nQuadranti - 1);
  if (imp.versione < 2) { imp.versione = 2; int p = 0; while (p < 1000 && luceDi(p) * 100 < imp.luce) p += 5; imp.luce = p; } }     // prima era una percentuale: stessa luce, nuova scala
void salvaImp() { static Impostazioni s; imp.volume = volume; imp.muto = muto; imp.accento = accento; if (!memcmp(&s, &imp, sizeof imp)) return; s = imp;
  Preferences p; p.begin("orologio"); p.putBytes("imp", &imp, sizeof imp); p.end(); }

// ---------------------------------------------------------------- avvisi
static uint32_t bannerDa = 0;
static int preso = -1; static float spinta = 0; static bool via = false;     // avviso trascinato di lato nell'elenco: quale, di quanto, e se ormai se ne va
static void eliminaAvviso(int i) { for (; i + 1 < nAvvisi; i++) avvisi[i] = avvisi[i + 1]; if (nAvvisi) avvisi[--nAvvisi].testo = ""; }
static void leggiAvviso(int i) { aperto = i; }
static bool notte() { struct tm t = adesso(); return imp.notte && oraValida && (t.tm_hour >= 23 || t.tm_hour < 7); }
static void accendi();
void avviso(const String& t, const String& x, uint16_t c, bool suono) {
  for (int i = 11; i > 0; i--) avvisi[i] = avvisi[i - 1];
  avvisi[0] = {t, x, time(nullptr), c == 0xFFFF ? accento : c}; if (nAvvisi < 12) nAvvisi++; nuovi++; if (aperto >= 0) aperto++; if (preso >= 0) preso++;
  if (notte() && c != ROSSO) return;                      // di notte solo quelli gravi
  accendi(); bannerDa = millis(); resta();
  if (suono) { vibraSchema(c == ROSSO ? "--- ---" : c == AMBRA ? "-." : ".."); suona(988, 90, .35, TRIANGOLO); suona(1319, 160, .35, TRIANGOLO, 0, 110); }
}
static void banner() {
  uint32_t e = millis() - bannerDa; uint32_t dura = 5500 + min<uint32_t>(6000, avvisi[0].testo.length() * 45); if (!bannerDa || e > dura) { bannerDa = 0; return; }
  float k = min(1.0f, e / 260.0f); k = 1 - (1 - k) * (1 - k); if (e > dura - 300) k = (dura - e) / 300.0f; resta();
  int righe = constrain(righeTesto(avvisi[0].testo, 196, F14), 1, 5), h = 40 + righe * 18, y = -h + (h + 8) * k; fps = 40;
  scurisci(0, 0, 240, y + h + 8);
  scheda(6, y, 228, h, rgb(28, 32, 42), 18); tela.fillSmoothRoundRect(14, y + 12, 4, h - 24, 2, avvisi[0].colore);
  testo(avvisi[0].titolo, 28, y + 18, F18, avvisi[0].colore, 0);
  testoBox(avvisi[0].testo, 28, y + 40, 198, 5, F14, BIANCO, 0);
  if (dito.swipe == 4 && dito.y0 < y + h + 20) { bannerDa = 0; dito.swipe = 0; }
  if (toccato(0, 0, 240, y + h + 8)) { bannerDa = 0; nuovi = 0; sopra(RAPIDO, 4); leggiAvviso(0); prima = true; }
}

// ---------------------------------------------------------------- galleria dei quadranti: si cambia solo da qui
// Prima le miniature, nove per pagina: di lato si gira pagina, su e giù (o le frecce in alto) si cambia gruppo. Toccandone una si vede in grande e si sceglie.
static int scelto = 0; static bool griglia = true;
void apriGalleria() { passa(5); vista = GALLERIA; appOra = -1; scelto = imp.quadrante; griglia = true; }
static void confermaQuadrante() { if (!griglia) imp.quadrante = scelto; vibra(30); chiudi(); }
static bool stesso(int a, int b) { return !strcmp(quadranti[a].gruppo, quadranti[b].gruppo); }
static void scorri(int passo) { scelto = (scelto + passo + nQuadranti) % nQuadranti; }
static void altroGruppo(int v) { int g = scelto; while (stesso(scelto, g)) scorri(v); g = scelto; while (scelto && stesso(scelto - 1, g)) scelto--; vibra(20); }
static void miniature(int da, int n) {
  static uint16_t* mini; static int prima1 = -1, fatte = 0; static uint32_t quando = 0; const int L = 68;
  if (!mini) mini = (uint16_t*)ps_malloc(LATO * LATO * 2); if (!mini) { griglia = false; return; }
  int pag = (scelto - da) / 9, pagine = (n + 8) / 9, primo = da + pag * 9, quante = min(9, da + n - primo);
  if (dito.swipe == 1 || dito.swipe == 2) { bool av = dito.swipe == 2; if (av ? pag + 1 < pagine : pag > 0) scelto = primo + (av ? 9 : -9); else { altroGruppo(av ? 1 : -1); if (!av) while (scelto + 1 < nQuadranti && stesso(scelto, scelto + 1)) scelto++; } vibra(10); prima = true; }
  else if (dito.swipe) { altroGruppo(dito.swipe == 4 ? 1 : -1); prima = true; }
  if (toccato(0, 0, 80, 28)) { altroGruppo(-1); prima = true; } if (toccato(160, 0, 80, 28)) { altroGruppo(1); prima = true; }
  if (prima) return;
  if (primo != prima1 || ora_ms - quando > 60000) { prima1 = primo; fatte = 0; quando = ora_ms; memset(mini, 0, LATO * LATO * 2); }
  if (fatte < quante) {                                                    // una per fotogramma, così il dito risponde subito
    Dito d = dito; dito = Dito(); quadranti[primo + fatte].fai(true); dito = d; tela.clearClipRect(); int X = 8 + fatte % 3 * 78, Y = 30 + fatte / 3 * 70;
    for (int y = 0; y < L; y++) for (int x = 0; x < L; x++) { int ax = min(x, L - 1 - x), ay = min(y, L - 1 - y); if (ax < 10 && ay < 10 && (10 - ax) * (10 - ax) + (10 - ay) * (10 - ay) > 100) continue;
      int r = 0, g = 0, b = 0, sx = x * 237 / (L - 1), sy = y * 237 / (L - 1); for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) { uint16_t c = swp(px[(sy + j) * LATO + sx + i]); r += c >> 11; g += c >> 5 & 63; b += c & 31; } mini[(Y + y) * LATO + X + x] = swp((r / 9) << 11 | (g / 9) << 5 | b / 9); }
    fatte++; }
  memcpy(px, mini, LATO * LATO * 2); fps = fatte < quante ? 30 : 10; resta();
  testo("<", 16, 13, F18, accento); testo(">", 224, 13, F18, accento); testo(String(quadranti[scelto].gruppo) + (pagine > 1 ? "  " + String(pag + 1) + "/" + pagine : ""), 120, 13, F18, BIANCO);
  for (int i = 0; i < quante; i++) { int X = 8 + i % 3 * 78, Y = 30 + i / 3 * 70; if (primo + i == imp.quadrante) for (int k = 1; k < 3; k++) tela.drawRoundRect(X - k, Y - k, L + 2 * k, L + 2 * k, 10 + k, accento); if (i < fatte && toccato(X, Y, L, L)) { scelto = primo + i; griglia = false; prima = true; vibra(15); } }
}
static void galleria(bool pr) {
  int da = scelto, n = 0; while (da && stesso(da - 1, scelto)) da--; while (da + n < nQuadranti && stesso(da + n, scelto)) n++;
  if (griglia) { miniature(da, n); return; }
  if (dito.swipe > 2 || toccato(35, 0, 170, 168)) { griglia = true; prima = true; return; }
  int v = dito.swipe == 1 ? -1 : dito.swipe == 2 ? 1 : 0; if (toccato(4, 206, 56, 34)) v = -1; if (toccato(180, 206, 56, 34)) v = 1;
  if (v) { scorri(v); prima = true; vibra(10); return; }
  Dito d = dito; dito = Dito(); quadranti[scelto].fai(pr); dito = d;      // l'anteprima è viva ma non sente il dito
  tela.clearClipRect(); auto* q = (uint16_t*)vecchia.getBuffer(); memcpy(q, px, LATO * LATO * 2);
  tela.fillScreen(NERO); tela.fillSmoothRoundRect(35, 0, 170, 168, 12, accento); fps = 20;
  for (int y = 0; y < 160; y++) for (int x = 0; x < 160; x++) { int k = y * 3 / 2 * LATO + x * 3 / 2; punto(40 + x, 4 + y, mischia(swp(q[k]), swp(q[k + LATO + 1]), .5f)); }
  testo(quadranti[scelto].nome, 120, 179, F18, BIANCO); testo(String(quadranti[scelto].gruppo) + "  " + (scelto - da + 1) + " di " + n, 120, 196, F12, GRIGIO);
  bottone("<", 4, 206, 56, 34); bottone(">", 180, 206, 56, 34);
  if (bottone("Usa questo", 66, 206, 108, 34, accento, NERO)) confermaQuadrante();
}

// ---------------------------------------------------------------- menu: preferite, gruppi e nido d'ape
static const struct { const char* nome; Icona icona; uint16_t colore; const char* prima; } GRUPPI[] = {   // un gruppo va dalla sua prima app a quella del gruppo dopo
  {"Casa", I_CASA, CIANO, "Luci"}, {"Tempo", I_CRONO, AMBRA, "Timer"}, {"Strumenti", I_LIVELLA, VERDE, "Torcia"}, {"Giochi", I_GIOCO, VIOLA, "Flappy"}, {"Orologio", I_INGRANAGGIO, GRIGIO, "Energia"}, {"Tutte", I_LISTA, ROSA, nullptr}};
static int pagina = -1;                                  // -1 inizio, 0-4 gruppo, 5 nido d'ape
static int trovaApp(const char* n) { for (int i = 0; n && i < nApp; i++) if (!strcmp(app[i].nome, n)) return i; return nApp; }
static void preferita(const char* n) {
  String k = String(",") + n + ","; int quante = 0; for (char c : preferite) quante += c == ',';
  if (preferite.indexOf(k) >= 0) preferite.replace(k, ","); else if (quante > 4) { brindisi("Al massimo quattro"); return; } else preferite += k.substring(1);
  Preferences p; p.begin("orologio"); p.putString("pref", preferite); p.end(); vibra(18);
}
static void nomeApp(const char* n, int x, int y, uint16_t c) {                // nome sotto l'icona, su due righe se è lungo
  String s = n; int k = s.lastIndexOf(' '); if (largo(s, F12) < 76 || k < 0) testo(s, x, y, F12, c); else { testo(s.substring(0, k), x, y, F12, c); testo(s.substring(k + 1), x, y + 12, F12, c); }
}
static void menuInizio() {
  fps = 20; int n = 0;
  for (int i = 0; i < nApp; i++) if (preferite.indexOf(String(",") + app[i].nome + ",") >= 0) { int x = 33 + n++ * 58; cerchio(x, 26, 22, app[i].colore); icona(app[i].icona, x, 26, BIANCO, .95); { String nn = app[i].nome; if (largo(nn, F12) > 58 && nn.indexOf(' ') > 0) nn = nn.substring(0, nn.indexOf(' ')); nomeApp(nn.c_str(), x, 57, BIANCO); } if (toccato(x - 28, 0, 56, 68)) { apri(app[i].nome); return; } }
  if (!n) testo("Scegli le preferite con la stella", 120, 34, F14, GRIGIO);
  for (int i = 0; i < 6; i++) { int x = 6 + i % 2 * 116, y = 78 + i / 2 * 54; scheda(x, y, 112, 49); icona(GRUPPI[i].icona, x + 20, y + 25, GRUPPI[i].colore, .9); testo(GRUPPI[i].nome, x + 38, y + 25, F14, BIANCO, 0);
    if (toccato(x, y, 112, 51)) { passa(1); pagina = i; return; } }
}
static void menuGruppo(bool pr) {
  static Scorri sc; if (pr) sc = Scorri(); fps = 30; int da = trovaApp(GRUPPI[pagina].prima), a = trovaApp(GRUPPI[pagina + 1].prima); sc.passo((a - da) * 48 + 56);
  testo(GRUPPI[pagina].nome, 16, 22 - sc.y, F24, GRUPPI[pagina].colore, 0);
  for (int i = da; i < a; i++) { int y = 44 + (i - da) * 48 - sc.y; if (y < -48 || y > 240) continue; bool p = preferite.indexOf(String(",") + app[i].nome + ",") >= 0;
    cerchio(30, y + 22, 19, app[i].colore); icona(app[i].icona, 30, y + 22, BIANCO, .8); testo(app[i].nome, 60, y + 22, F18, BIANCO, 0); icona(I_STELLA, 212, y + 22, p ? AMBRA : CARTA, .9);
    if (toccato(188, y, 52, 46)) preferita(app[i].nome); else if (toccato(0, y, 188, 46)) { apri(app[i].nome); return; } }
}
static float mx = 0, my = 0, mvx = 0, mvy = 0;
static void posto(int i, float& x, float& y) {            // esagoni a spirale dal centro
  if (!i) { x = y = 0; return; }
  static const int8_t dq[] = {0, -1, -1, 0, 1, 1}, dr[] = {-1, 0, 1, 1, 0, -1};
  int giro = 1, n = i - 1; while (n >= giro * 6) { n -= giro * 6; giro++; }
  int q = giro, r = 0; for (int k = 0; k < n; k++) { int l = k / giro; q += dq[l]; r += dr[l]; }
  x = (q + r * 0.5f) * 78; y = r * 78;
}
static void menu(bool pr) {
  if (dito.swipe == 1 && dito.x0 < 30) { if (pagina < 0) chiudi(); else { passa(2); pagina = -1; } return; }
  sfondo(NERO, NERO);
  if (pagina < 0) { if (dito.swipe == 3) chiudi(); else menuInizio(); return; }
  if (pagina < 5) { menuGruppo(pr); return; }
  if (pr) mvx = mvy = 0;
    float lim = 0; { float a, b; posto(nApp - 1, a, b); lim = sqrtf(a * a + b * b) + 10; }
    if (dito.giu && !dito.appena) { mx += dito.dx; my += dito.dy; mvx = dito.dx / max(dt, .01f); mvy = dito.dy / max(dt, .01f); }
    else { mx += mvx * dt; my += mvy * dt; float f = powf(.03f, dt); mvx *= f; mvy *= f; }
    float m = sqrtf(mx * mx + my * my); if (m > lim) { mx *= lim / m; my *= lim / m; }
    fps = dito.giu || fabsf(mvx) + fabsf(mvy) > 12 ? 40 : 15;
    for (int i = 0; i < nApp; i++) {
      float x, y; posto(i, x, y); x += mx; y += my; float d = sqrtf(x * x + y * y);
      if (fabsf(x) > 160 || fabsf(y) > 165) continue; float k = constrain(1.12f - d / 420, .72f, 1.0f); int X = 120 + x, Y = 108 + y; float R = 27 * k;
      cerchio(X, Y, R, mischia(NERO, app[i].colore, min(1.0f, .3f + k * .75f))); icona(app[i].icona, X, Y, BIANCO, k * 1.1f); nomeApp(app[i].nome, X, Y + 34, mischia(GRIGIO, BIANCO, (k - .72f) * 3.5f));
      if (dito.tap && abs(dito.x0 - X) < 38 && dito.y0 > Y - 28 && dito.y0 < Y + 46) { dito.tap = false; vibra(18); suonoClic(); apri(app[i].nome); return; }
    }
}

// ---------------------------------------------------------------- comandi rapidi e avvisi
static void cursore(Icona ic, int y, int& v, int mn, int mx, uint16_t c) {
  scheda(12, y, 216, 40, CARTA, 20); float k = (float)(v - mn) / (mx - mn);
  tela.fillSmoothRoundRect(12, y, max(40, (int)(216 * k)), 40, 20, c); icona(ic, 32, y + 20, k > .05f ? NERO : BIANCO, .8);
  if (dito.giu && dito.y0 >= y && dito.y0 < y + 40 && abs(dito.x - dito.x0) >= abs(dito.y - dito.y0)) v = mn + constrain((dito.x - 12) / 216.0f, 0.0f, 1.0f) * (mx - mn) + .5f;
}
static void icBt(int x, int y, uint16_t c, float k) {     // la runa del Bluetooth
  auto l = [&](float a, float b, float d, float e) { tela.drawWideLine(x + a * k, y + b * k, x + d * k, y + e * k, max(.8f, 1.2f * k), c); };
  l(0, -11, 0, 11); l(0, -11, 6, -5); l(6, -5, -6, 5); l(0, 11, 6, 5); l(6, 5, -6, -5);
}
// colori delle radio, uguali nella barra e nel pannello: verde/azzurro in uso, bianco pronta, ambra sta cercando, grigio spenta
static uint16_t colBt() { return imp.aereo || !telefonoUso ? CARTA : statoRete == RETE_PONTE ? CIANO : telefonoVisto && time(nullptr) - telefonoVisto < 900 ? rgb(70, 130, 255) : GRIGIO; }
void wifiGira() { if (wifiMai) { wifiMaiScrivi(false); wifiSempreScrivi(true); } else if (wifiSempre) wifiSempreScrivi(false); else wifiMaiScrivi(true); }      // se serve, spento, sempre
static uint16_t colWifi() { return imp.aereo || wifiMai ? CARTA : statoRete == RETE_CASA ? VERDE : WiFi.getMode() == WIFI_STA ? AMBRA : wifiSempre ? GRIGIO : CARTA; }
static String statoRadio() {
  if (imp.aereo) return "Tutte le radio spente"; if (statoRete == RETE_CASA) return "Casa: dal Wi-Fi"; if (statoRete == RETE_PONTE) return "Casa: dal telefono";
  if (statoRete == RETE_WIFI) return "Collegato, la casa non risponde"; if (statoRete == RETE_CERCA) return WiFi.getMode() == WIFI_STA ? "Cerco il Wi-Fi…" : "Cerco il telefono…";
  return "A riposo: ascolto il telefono"; }
static void rapido(bool pr) {
  static Scorri sc; static float dove = 0; if (pr) { sc.y = aperto < 0 ? dove : 0; sc.v = 0; dove = 0; nuovi = 0; preso = -1; }
  if (aperto >= nAvvisi) aperto = -1;
  if (aperto >= 0) {                                     // uno solo, tutto intero
    auto& a = avvisi[aperto]; sfondo(NERO, NERO); fps = 30; sc.passo(righeTesto(a.testo, 216, F18) * 23 + 110); if (dito.giu) resta();
    testoBox(a.testo, 12, 58 - sc.y, 216, 60, F18, BIANCO, 0); tela.fillRect(0, 0, 240, 38, SCURO); testo(a.titolo, 12, 19, F18, a.colore, 0);
    char q[8]; struct tm t; localtime_r(&a.quando, &t); strftime(q, sizeof q, "%H:%M", &t); testo(q, 230, 19, F14, GRIGIO, 2);
    if (bottone(nAvvisi > 1 ? "Tutti gli avvisi" : "Indietro", 50, 200, 140, 34) || dito.swipe == 1) { aperto = -1; passa(2); } return;
  }
  sfondo(rgb(8, 10, 16), NERO); fps = 30;
  int alt = 310; for (int i = 0; i < nAvvisi; i++) alt += 48 + min(4, righeTesto(avvisi[i].testo, 196, F14)) * 18;
  bool suCursori = dito.giu && dito.y0 + sc.y > 196 && dito.y0 + sc.y < 292 && abs(dito.x - dito.x0) > abs(dito.y - dito.y0);
  if (preso >= nAvvisi) preso = -1;
  if (preso >= 0) {                                      // via col dito, o con un colpo secco; se no torna al suo posto
    fps = 40; resta();
    if (dito.giu && !via) spinta = dito.x - dito.x0;
    else if (via || fabsf(spinta) > 80 || (dito.su && dito.swipe && fabsf(spinta) > 40)) { if (!via) vibra(25); via = true; spinta += (spinta > 0 ? 1 : -1) * dt * 1100; if (fabsf(spinta) > 240) { eliminaAvviso(preso); preso = -1; } }
    else { spinta *= powf(.0005f, dt); if (fabsf(spinta) < 3) preso = -1; }
  } else if (!suCursori) sc.passo(alt + 50);
  int y = 8 - sc.y; struct tm t = adesso(); char b[32]; strftime(b, sizeof b, "%H:%M", &t);
  testo(b, 14, y + 10, F18, BIANCO, 0); snprintf(b, sizeof b, "%d%%%s", energia.percento, energia.usb ? " +" : ""); testo(b, 226, y + 10, F18, energia.percento < 20 ? ROSSO : VERDE, 2);
  const char* N[] = {"Telefono", wifiMai ? "Spento" : wifiSempre ? "Sempre" : "Wi-Fi", "Suoni", "Notte", "Torcia", "Aereo", "Polso", "Altro"};
  auto tasto = [&](int n, Icona i, bool on, uint16_t c) { int x = 12 + n * 55; int yy = y + 50 + n / 4 * 68; x = 12 + n % 4 * 55; cerchio(x + 24, yy, 21, on ? c : CARTA); if (i == I_PULSE) icBt(x + 24, yy, on ? NERO : BIANCO, 1); else icona(i, x + 24, yy, on ? NERO : BIANCO, .8); testo(N[n], x + 24, yy + 32, F12, on ? BIANCO : GRIGIO); return toccato(x - 2, yy - 24, 54, 64); };
  if (tasto(0, I_PULSE, !imp.aereo && telefonoUso, colBt())) { if (imp.aereo) imp.aereo = false; else telefonoUsoScrivi(!telefonoUso); brindisi(telefonoUso ? "Bluetooth acceso" : "Bluetooth spento, uso il Wi-Fi"); }
  if (tasto(1, I_WIFI, colWifi() != CARTA, colWifi())) { if (imp.aereo) imp.aereo = false; else { extern void wifiGira(); wifiGira(); } brindisi(wifiMai ? "Wi-Fi spento" : wifiSempre ? "Wi-Fi sempre acceso" : "Wi-Fi solo se serve"); }
  if (tasto(2, I_CAMPANA, !muto, CIANO)) { muto = !muto; brindisi(muto ? "Silenzioso" : "Suoni accesi"); }
  if (tasto(3, I_LUNA, imp.notte, VIOLA)) { imp.notte = !imp.notte; brindisi(imp.notte ? "Notte tranquilla: 23–7" : "Avvisi anche di notte"); }
  if (tasto(4, I_TORCIA, false, BIANCO)) { apri("Torcia"); return; }
  if (tasto(5, I_AEREO, imp.aereo, AMBRA)) { imp.aereo = !imp.aereo; brindisi(imp.aereo ? "Tutte le radio spente" : "Radio accese"); }
  if (tasto(6, I_CRONO, imp.polso, VERDE)) { imp.polso = !imp.polso; brindisi(imp.polso ? "Si accende alzando il polso" : "Si accende solo col tasto"); }
  if (tasto(7, I_INGRANAGGIO, false, BIANCO)) { apri("Impostazioni"); return; }
  testo(statoRadio(), 120, y + 176, F14, GRIGIO);
  cursore(I_LUCE, y + 190, imp.luce, 0, 1000, AMBRA); { float k = luceDi(imp.luce) * 100; String s(k, k < 10 ? 1u : 0u); s.replace('.', ','); testo(s + "%", 216, y + 210, F14, imp.luce > 900 ? NERO : BIANCO, 2); }     // la usa sfuma()
  int vo = volume; cursore(I_MUSICA, y + 238, vo, 0, 10, CIANO); if (vo != volume) { volume = vo; suona(660 + vo * 40, 50, .4); }
  int yy = y + 292; if (!nAvvisi) testo("Nessun avviso", 120, yy + 6, F14, GRIGIO);
  for (int i = 0; i < nAvvisi; i++) {
    int r = min(4, righeTesto(avvisi[i].testo, 196, F14)), h = 42 + r * 18;
    if (preso < 0 && dito.giu && dito.y0 >= max(yy, 24) && dito.y0 < yy + h && abs(dito.x - dito.x0) > 14 && abs(dito.x - dito.x0) > 2 * abs(dito.y - dito.y0)) { preso = i; via = false; spinta = dito.x - dito.x0; sc.v = 0; }
    int k = i == preso ? (int)spinta : 0;
    if (yy < 240 && yy + h > 0) { scheda(8 + k, yy, 224, h, fabsf(k) > 80 ? mischia(SCURO, ROSSO, .45) : SCURO, 16); tela.fillSmoothRoundRect(16 + k, yy + 12, 3, h - 24, 1, avvisi[i].colore);
      testo(avvisi[i].titolo, 28 + k, yy + 17, F14, avvisi[i].colore, 0); struct tm q; localtime_r(&avvisi[i].quando, &q); strftime(b, sizeof b, "%H:%M", &q); testo(b, 222 + k, yy + 17, F14, GRIGIO, 2);
      testoBox(avvisi[i].testo, 28 + k, yy + 37, 196, 4, F14, BIANCO, 0);
      if (toccato(8, yy, 224, h)) { dove = sc.y; leggiAvviso(i); passa(1); return; } }
    yy += h + 6;
  }
  if (nAvvisi) { if (bottone("Cancella tutti", 50, yy + 2, 140, 34)) { nAvvisi = 0; brindisi("Avvisi cancellati"); } }
}

// ---------------------------------------------------------------- bordi, come su Android a tutto schermo: dall'alto la barra di stato e poi il pannello, dal basso i tre tasti
static void appRecenti() {
  sfondo(NERO, NERO); fps = 20; testo("Recenti", 14, 20, F18, BIANCO, 0); if (recenti[0] < 0) testo("Ancora nessuna", 120, 120, F18, GRIGIO);
  for (int i = 0; i < 6 && recenti[i] >= 0; i++) { int x = 6 + i % 2 * 116, y = 40 + i / 2 * 64; auto& a = app[recenti[i]]; bool qui = dietro == IN_APP && recenti[i] == appOra;
    scheda(x, y, 112, 58, qui ? CARTA : SCURO); cerchio(x + 24, y + 29, 18, a.colore); icona(a.icona, x + 24, y + 29, BIANCO, .75); { String nn = a.nome; bool due = nn.indexOf(' ') > 0 && largo(nn, F14) > 62; testoBox(nn, x + 46, y + (due ? 21 : 29), 65, 2, largo(nn, F14) > 62 && !due ? F12 : F14, BIANCO, 0); }
    if (toccato(x, y, 112, 60)) { if (qui) torna(); else apri(a.nome); return; } }
}
static void indietro() {
  if (vista == RAPIDO && aperto >= 0) { aperto = -1; passa(2); } else if (vista == RAPIDO || vista == RECENTI || vista == SPEGNERE) torna();
  else if (vista == MENU && pagina >= 0) { passa(2); pagina = -1; } else if (vista == IN_APP && origine == MENU) { passa(2); vista = MENU; appOra = -1; salvaImp(); } else chiudi();
}
static void mostraBarre(int b) { barre |= b; barreDa = ora_ms; ridisegna = true; vibra(12); }
static void toccaBarre() {
  if (barre & 2 && dito.y0 > 184) { vibra(18); int i = dito.x0 / 80; bool q = vista == QUADRANTE;
    if (i == 2) sopra(RECENTI, 1); else if (i == 1) { if (q) { passa(3); vista = MENU; pagina = -1; } else chiudi(); } else if (q) apriGalleria(); else indietro(); }
  else if (barre & 1 && dito.y0 < 40) { vibra(18); sopra(RAPIDO, 4); }
  barre = 0; ridisegna = true;
}
static Dito intero; static bool coperto = false;          // mentre il gesto è in corso, la schermata sotto non deve sentire il dito
static void copri() { intero = dito; coperto = true; dito.giu = dito.appena = dito.su = dito.tap = dito.lungo = false; dito.swipe = dito.dx = dito.dy = 0; }
static void dita() {
  static bool forse = false, mio = false, fatto = false;
  if (coperto) { dito = intero; coperto = false; }
  leggiDito(); if (allarmeAttivo()) { barre = 0; forse = mio = false; return; }
  static bool sveglia = false; if (dito.appena && comodino) sveglia = true;      // il primo tocco toglie solo il salvaschermo: niente luci accese per sbaglio
  if (sveglia) { if (dito.su) sveglia = false; copri(); return; }
  if (barre && ora_ms - barreDa > 4000) { barre = 0; ridisegna = true; }
  if (dito.appena) { fatto = false; mio = barre; forse = dito.y0 < (vista == QUADRANTE ? 60 : 26) || dito.y0 > (vista == QUADRANTE ? 185 : 212); }
  if (!forse && !mio) return;
  int tx = dito.x - dito.x0, ty = dito.y - dito.y0; uint32_t d = millis() - dito.da; bool dritto = abs(ty) > 30 && abs(ty) > abs(tx) * 1.2f;
  if (dritto && !fatto) {
    if (ty > 0 && dito.y0 < (barre & 1 || vista == QUADRANTE ? 70 : 26) && vista != RAPIDO && !bannerDa) { fatto = mio = true; if (barre & 1) { vibra(12); sopra(RAPIDO, 4); } else mostraBarre(1); }
    else if (ty < 0 && dito.y0 > (vista == QUADRANTE ? 185 : 212)) { fatto = mio = true; if (vista == RAPIDO) indietro(); else mostraBarre(2); }
  }
  if (mio) { if (dito.su) { if (!fatto && dito.tap) toccaBarre(); mio = forse = false; } copri(); }
  else if (dito.su) forse = false;                         // era un tocco normale: passa
  else if (abs(tx) > 14 || d > 600 || (d > 220 && abs(ty) < 10)) { forse = false; dito.appena = true; dito.dx = dito.dy = 0; }      // non era un gesto: da qui in poi il dito è della schermata
  else copri();
}
static void barreDisegna() {
  if (!barre) return; float k = min(1.0f, (ora_ms - barreDa) / 160.0f); if (k < 1) fps = 60; else fps = max(fps, 5); k = 1 - (1 - k) * (1 - k);
  if (barre & 1) { int y = -34 + 34 * k; struct tm t = adesso(); char b[8]; strftime(b, sizeof b, "%H:%M", &t); tela.fillRect(0, y, 240, 34, SCURO); tela.fillSmoothRoundRect(104, y + 29, 32, 3, 1, GRIGIO);
    testo(b, 10, y + 15, F18, BIANCO, 0); if (imp.aereo) icona(I_AEREO, 84, y + 15, AMBRA, .6); else { icBt(74, y + 15, colBt(), .75); icona(I_WIFI, 96, y + 15, colWifi(), .6); }
    if (imp.notte) icona(I_LUNA, 120, y + 15, notte() ? VIOLA : GRIGIO, .55);
    icona(I_CAMPANA, 142, y + 15, muto ? CARTA : BIANCO, .6); if (muto) tela.drawWideLine(134, y + 7, 150, y + 23, 1.3f, ROSSO); if (nAvvisi) testo(String(nAvvisi), 153, y + 15, F14, BIANCO, 0); testo(String(energia.percento) + (energia.usb ? "% +" : "%"), 230, y + 15, F18, energia.percento < 20 ? ROSSO : VERDE, 2); }
  if (barre & 2) { int y = 240 - 54 * k; bool q = vista == QUADRANTE; tela.fillRect(0, y, 240, 54, SCURO); const char* N[] = {q ? "Quadranti" : "Indietro", q ? "App" : "Home", "Recenti"};
    for (int i = 0; i < 3; i++) testo(N[i], 40 + i * 80, y + 43, F12, GRIGIO);
    if (q) { tela.drawCircle(40, y + 18, 11, BIANCO); tela.drawCircle(40, y + 18, 10, BIANCO); tela.fillRect(39, y + 11, 2, 8, BIANCO); tela.fillRect(39, y + 17, 7, 2, BIANCO); for (int i = 0; i < 9; i++) cerchio(112 + i % 3 * 8, y + 10 + i / 3 * 8, 2.5f, BIANCO); }
    else { tela.fillTriangle(30, y + 18, 47, y + 8, 47, y + 28, BIANCO); icona(I_CASA, 120, y + 18, BIANCO, .8); }
    for (int i = 0; i < 2; i++) tela.drawRoundRect(191 + i, y + 9 + i, 18 - 2 * i, 18 - 2 * i, 3, BIANCO); }
}

// ---------------------------------------------------------------- accensione e sonno
uint32_t lucePiena = 0;                                 // la torcia la rinnova a ogni fotogramma
static float luceOra = 0;                               // la luce data davvero allo schermo: va azzerata quando si spegne, o al risveglio resta buio
static void sfuma() { static uint32_t passo = 0; if (ora_ms - passo < 15) return; passo = ora_ms;
  float v = !acceso ? 0 : lucePiena && ora_ms - lucePiena < 700 ? 1 : min(luceDi(imp.luce), comodino ? (notte() ? .015f : .02f) : notte() ? .12f : 1.0f); if (v != luceOra) { luceOra = fabsf(v - luceOra) < v * .03f ? v : luceOra + (v - luceOra) * .35f; luminosita(luceOra); } }
// ---- salvaschermo in carica: il quadrante quasi a tutto schermo, sul filo una linea sottile con la carica, in basso una piccola batteria. L'originale resta in "vecchia" e torna al suo posto prima del fotogramma dopo
static bool composto = false; static int battFinta = -1;
static void scomponi() { if (composto) memcpy(px, vecchia.getBuffer(), LATO * LATO * 2); composto = false; }
static void inCarica() {
  const int perc = battFinta >= 0 ? battFinta : energia.percento; const bool carica = battFinta >= 0 ? battFinta < 100 : energia.carica;
  auto* q = (uint16_t*)vecchia.getBuffer(); memcpy(q, px, LATO * LATO * 2); composto = true;
  constexpr int L = 230, X = 5, Y = 5, R = 14; tela.clearClipRect(); tela.fillScreen(NERO);
  auto apri565 = [](uint16_t c) { c = swp(c); return (c | (uint32_t)c << 16) & 0x07E0F81F; };
  auto fra = [](uint32_t a, uint32_t b, int k) { return ((a * (32 - k) + b * k) >> 5) & 0x07E0F81F; };
  for (int y = 0; y < L; y++) { int sy = (y * 2 + 1) * LATO * 16 / L - 16, y0 = sy >> 5, y1 = min(y0 + 1, LATO - 1); int ay = max(0, max(R - y, y - (L - 1 - R)));
    for (int x = 0; x < L; x++) { int ax = max(0, max(R - x, x - (L - 1 - R))); if (ax && ay && ax * ax + ay * ay > R * R) continue;
      int sx = (x * 2 + 1) * LATO * 16 / L - 16, x0 = sx >> 5, x1 = min(x0 + 1, LATO - 1);
      uint32_t c = fra(fra(apri565(q[y0 * LATO + x0]), apri565(q[y0 * LATO + x1]), sx & 31), fra(apri565(q[y1 * LATO + x0]), apri565(q[y1 * LATO + x1]), sx & 31), sy & 31);
      px[(y + Y) * LATO + x + X] = swp(c | c >> 16); } }
  uint16_t c = perc < 20 ? ROSSO : perc < 50 ? AMBRA : VERDE;
  // la linea parte dalla batteria, in basso al centro, e ci torna in senso orario: più accesa verso la punta, che respira finché carica
  constexpr float M = 118, G = 18, D = M - G, ARCO = G * PI / 2, Q = 2 * D + ARCO; const float fin = 4 * Q * perc / 100, respiro = .5f + .5f * sinf(ora_ms * .002f);
  for (int y = 0; y < LATO; y++) for (int x = 0; x < LATO; x++) {
    if (y > 9 && y < LATO - 10 && x == 10) x = LATO - 10;
    float ax = fabsf(x - 119.5f), ay = fabsf(y - 119.5f), d, t;
    if (ax > D && ay > D) { d = hypotf(ax - D, ay - D) - G; t = D + G * atan2f(ax - D, ay - D); } else if (ay > ax) { d = ay - M; t = ax; } else { d = ax - M; t = D + ARCO + D - ay; }
    float k = 1.5f - fabsf(d); if (k <= 0) continue;
    bool sotto = y >= 120, sinistra = x < 120; float s = sinistra ? (sotto ? t : 2 * Q - t) : sotto ? 4 * Q - t : 2 * Q + t;
    uint16_t l = s > fin ? rgb(22, 25, 31) : mischia(NERO, c, .3f + .7f * s / fin); if (carica && fabsf(s - fin) < 5) l = mischia(l, BIANCO, respiro);
    uint16_t& p = px[y * LATO + x]; p = swp(mischia(swp(p), l, min(1.0f, k))); }
  tela.fillSmoothRoundRect(92, 219, 56, 30, 10, NERO);
  tela.fillSmoothRoundRect(98, 222, 42, 15, 5, GRIGIO); tela.fillSmoothRoundRect(99, 223, 40, 13, 4, SCURO); tela.fillRect(141, 227, 2, 5, GRIGIO);
  tela.setClipRect(99, 223, max(1, 40 * perc / 100), 13); tela.fillSmoothRoundRect(99, 223, 40, 13, 4, mischia(NERO, c, .55f)); tela.clearClipRect();
  if (carica) icona(I_FULMINE, 108, 229, BIANCO, .45f); testo(String(perc), carica ? 124 : 119, 229, F12, BIANCO);
  if (carica) fps = max(fps, 4); fps = min(fps, 10);
}
static uint32_t accesoDa = 0; static time_t spentoAlle = 0;
static void accendi() {
  if (acceso) return;
  acceso = true; toccoVigile(true); schermo.wakeup(); prima = true; ultimoUso = millis(); transDa = 0;
  accesoDa = millis(); leggiEnergia();
}
static void spegniSchermo() {
  if (vista != IN_APP || !imp.resta) { vista = QUADRANTE; appOra = -1; }
  aperto = -1; acceso = false; spentoAlle = time(nullptr); reteVoglio(false); toccoVigile(false); prima = true; suonaContinuo(0, 0); salvaImp(); luminosita(luceOra = 0); schermo.sleep(); setCpuFrequencyMhz(80);
}
static uint32_t tastoAlle = 0; static int colpi = 0;
static bool svegliaTasto() { if (!tastoPremuto()) return false; setCpuFrequencyMhz(240); accendi(); colpi = 1; tastoAlle = millis(); return true; }   // il tasto vale anche mentre si collega
// ---- quello che deve sopravvivere al sonno profondo e ai riavvii: 8 KB di memoria che resta viva, senza consumare la memoria permanente
struct Ricordo { uint32_t firma; time_t casaAlle, collegatoAlle, mossoAlle; Casa casa; Storia storia; int n, nuovi; struct { char t[28], x[300]; time_t q; uint16_t c; } a[6]; };
RTC_NOINIT_ATTR static Ricordo ric; static const uint32_t FIRMA = 0x0F0A0001 ^ sizeof(Ricordo);
static time_t collegatoAlle = 0, mossoAlle = 0; static bool chiamaTelefono = false;
static void copiaTesto(char* d, int n, const String& s) { int k = min<int>(n - 1, s.length()); while (k > 0 && k < (int)s.length() && (s[k] & 0xC0) == 0x80) k--; memcpy(d, s.c_str(), k); d[k] = 0; }      // mai a metà di una lettera accentata
static void ricorda() {
  ric.casa = casa; ric.storia = storia; ric.casaAlle = time(nullptr) - (millis() - casa.quando) / 1000; ric.collegatoAlle = collegatoAlle; ric.mossoAlle = mossoAlle; ric.n = min(nAvvisi, 6); ric.nuovi = nuovi;
  for (int i = 0; i < ric.n; i++) { copiaTesto(ric.a[i].t, 28, avvisi[i].titolo); copiaTesto(ric.a[i].x, 300, avvisi[i].testo); ric.a[i].q = avvisi[i].quando; ric.a[i].c = avvisi[i].colore; }
  ric.firma = FIRMA;
}
static void rammenta() {
  if (ric.firma != FIRMA) return; ric.firma = 0; time_t n = time(nullptr); if (ric.casaAlle > n || n - ric.casaAlle > 86400) ric.casa.valida = false;
  casa = ric.casa; storia = ric.storia; casa.quando = millis() - (uint32_t)(n - ric.casaAlle) * 1000; storia.quando = casa.quando; collegatoAlle = ric.collegatoAlle; mossoAlle = ric.mossoAlle;
  nAvvisi = constrain(ric.n, 0, 6); nuovi = ric.nuovi; for (int i = 0; i < nAvvisi; i++) avvisi[i] = {ric.a[i].t, ric.a[i].x, ric.a[i].q, ric.a[i].c};
}
static void sonno() {
  // a schermo spento e senza cavo: sonno leggero, e ogni tanto un collegamento breve per prendere gli avvisi
  if (reteCollegata()) collegatoAlle = time(nullptr);      // si è appena parlato con la casa: inutile rifarlo subito
  uint32_t passata = (time(nullptr) - collegatoAlle), giro = imp.giro * 60;
  extern volatile bool aggiorna; extern QueueHandle_t prove; if (aggiorna || uxQueueMessagesWaiting(prove)) return;       // arriva un programma nuovo o una prova: niente sonno
  uint32_t spentoDa = millis() - ultimoUso;
  bool inAttesa = uint32_t(spentoDa) < 1500;
  if (inAttesa) return;
  if (statoRete != RETE_SPENTA) { reteVoglio(false); uint32_t t = millis(); while (statoRete != RETE_SPENTA && millis() - t < 1500) { delay(10); if (aggiorna || svegliaTasto()) return; } }
  if (imp.aereo) giro = 0;
  // il telefono ha una notifica? Un ascolto di pochi decimi ogni 10 secondi, più rado se l'orologio è fermo da un po' (sul comodino) e mai di notte
  static uint32_t ascoltoAlle = 0; static float ux = 0, uy = 0, uz = 0; bool fischia = chiamaTelefono; chiamaTelefono = false; uint32_t passo = 0, adessoS = time(nullptr);
  leggiMoto(); if (fabsf(moto.x - ux) + fabsf(moto.y - uy) + fabsf(moto.z - uz) > .12f) { if (ux || uy || uz || !mossoAlle) mossoAlle = adessoS; ux = moto.x; uy = moto.y; uz = moto.z; }
  bool fermo = adessoS - mossoAlle > 300; if (giro && (fermo || notte())) giro = max<uint32_t>(giro, 3600);
  if (!imp.aereo && telefonoUso && !notte() && !fischia) {
    passo = fermo ? 60 : 10;
    if (adessoS - ascoltoAlle >= passo) { ascoltoAlle = adessoS; fischioChiedi(); while (!fischioEsito()) { delay(5); if (svegliaTasto()) return; } fischia = fischioEsito() == 2; }
  }
  if ((giro && passata >= giro) || fischia) {
    if (!fischia) collegatoAlle = time(nullptr); setCpuFrequencyMhz(160); reteVoglio(true); uint32_t t = millis(), ok = 0; String a, b; uint16_t c;
    while (millis() - t < 9000 && !(ok && millis() - ok > 1200)) { delay(20); if (aggiorna || svegliaTasto()) return; if (!ok && reteCollegata()) ok = millis(); cronoRete(); if (prendiAvviso(a, b, c)) { avviso(a, b, c); if (acceso) return; } if (allarmeAttivo()) { setCpuFrequencyMhz(240); accendi(); return; } }
    reteVoglio(false); t = millis(); while (statoRete != RETE_SPENTA && millis() - t < 1500) { delay(10); if (svegliaTasto()) return; }
    setCpuFrequencyMhz(80); passata = time(nullptr) - collegatoAlle;
  }
  uint32_t s = giro ? giro - min(giro - 1, passata) : 3600; s = min(s, tempoProssimo()); if (passo) s = min(s, passo); s = constrain(s, 1u, 3600u);
  // senza niente in corso si passa al sonno profondo: ripartire costa un terzo di secondo
  extern bool tempoInCorso(); if (!energia.usb && adessoS - spentoAlle > (vista == IN_APP ? 600 : 30) && !tempoInCorso() && !fischia) {
    if (imp.notte) { struct tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min, a = m < 420 ? 420 - m : m < 1380 ? 1380 - m : 1860 - m; s = min<uint32_t>(s, a * 60 - t.tm_sec + 1); }     // alle 7 e alle 23 cambia tutto: ci si sveglia a rifare i conti
    delay(26); if (aggiorna || svegliaTasto()) return; rtcDaOra(); ricorda(); sonnoProfondo(s, passo ? 15 : 0, imp.polso && !notte(), imp.tocco, mossoAlle);
  }
  delay(26); if (aggiorna || svegliaTasto()) return;
  Risveglio r = dormiLeggero(s, imp.tocco, imp.polso && !notte());
  if (r == R_POLSO) { delay(120); leggiMoto(); if (!alzato()) { ultimoUso = millis() - 10000; return; } }
  tempoPasso(true);
  if (r != R_TEMPO) { setCpuFrequencyMhz(240); accendi(); if (r == R_TASTO) { colpi = 1; tastoAlle = millis(); } passa(0); transDa = 0; }
  else ultimoUso = millis() - 10000;
}

// ---------------------------------------------------------------- prove dal cavo
static bool comeBatteria = false, tastoFinto = false, motoFinto = false; static Moto mf;
static void cavo() {
  static String r; static float somma = 0, picco = 0; static int quanti = 0; static uint32_t letto = 0;
  if (energia.usb && millis() - letto > 40) { letto = millis(); float c = consumo(); somma += c; quanti++; picco = max(picco, c); }
  extern QueueHandle_t prove; extern uint16_t* fotoRete; extern volatile bool fotoPronta; char c; bool rete = false;
  while (Serial.available() || (rete = xQueueReceive(prove, &c, 0) == pdTRUE)) {
    if (!rete) c = Serial.read(); if (c != '\n') { if (r.length() < 3500) r += c; continue; }
    int a, b, d, e; float x, y, z; char n[40]; resta();
    if (r == "foto" && rete) { if (!fotoRete) fotoRete = (uint16_t*)ps_malloc(LATO * LATO * 2); if (fotoRete && !fotoPronta) { memcpy(fotoRete, px, LATO * LATO * 2); fotoPronta = true; } }
    else if (r == "foto") { Serial.printf("FOTO\n"); Serial.write((uint8_t*)px, LATO * LATO * 2); }
    else if (sscanf(r.c_str(), "tap %d %d", &a, &b) == 2) { accendi(); ditoFinto(true, a, b); dita(); ditoFinto(false, a, b); }
    else if (sscanf(r.c_str(), "trascina %d %d %d %d", &a, &b, &d, &e) == 4) { accendi(); ditoFinto(true, a, b); dita(); ditoFinto(true, d, e); dita(); ditoFinto(false, d, e); }
    else if (sscanf(r.c_str(), "premi %d %d", &a, &b) == 2) { accendi(); ditoFinto(true, a, b); } else if (r == "lascia") ditoFinto(false, dito.x, dito.y);
    else if (sscanf(r.c_str(), "quad %d", &a) == 1) { accendi(); vista = QUADRANTE; imp.quadrante = constrain(a, 0, nQuadranti - 1); prima = true; }
    else if (sscanf(r.c_str(), "app %39[^\n]", n) == 1) { accendi(); apri(n); if (appOra < 0) Serial.println("app sconosciuta"); }
    else if (r == "casa") { accendi(); chiudi(); } else if (r == "menu") { accendi(); passa(3); vista = MENU; pagina = -1; } else if (sscanf(r.c_str(), "gruppo %d", &a) == 1) { accendi(); passa(1); vista = MENU; pagina = constrain(a, 0, 5); }
    else if (sscanf(r.c_str(), "profondo %d %d", &a, &b) == 2) { spegniSchermo(); Serial.printf("sonno profondo %d s, ascolto ogni %d, tocco %d\n", a, b, imp.tocco); Serial.flush(); ricorda(); sonnoProfondo(a, b, false, imp.tocco, time(nullptr)); }
    else if (sscanf(r.c_str(), "parti %d", &a) == 1) {      // consumo di un pezzo alla volta: 1 schermo a dormire, 2 anche il tocco, 3 anche il processore fermo (attesa pura)
      float c = 0; int n = 0; if (a >= 1) schermo.sleep(); if (a >= 2) { Wire1.beginTransmission(0x38); Wire1.write(0xA5); Wire1.write(1); Wire1.endTransmission(); toccoVigile(false); } setCpuFrequencyMhz(a >= 3 ? 80 : 240);
      for (uint32_t t = millis(); millis() - t < 2500;) { delay(100); if (millis() - t > 500) { c += consumo(); n++; } } Serial.printf("parti %d: %.1f mA\n", a, c / n); schermo.wakeup(); toccoVigile(true); setCpuFrequencyMhz(240); }
    else if (sscanf(r.c_str(), "bma %x %x", &a, &b) == 2) { Wire.beginTransmission(0x19); Wire.write(a); Wire.write(b); Wire.endTransmission(); } else if (r == "bma") { for (int k : {0x1C, 0x2A, 0x40, 0x41, 0x53, 0x55, 0x56, 0x57, 0x58, 0x6D, 0x7C, 0x7D}) { Wire.beginTransmission(0x19); Wire.write(k); Wire.endTransmission(false); Wire.requestFrom(0x19, 1); Serial.printf("%02X=%02X ", k, Wire.read()); } Serial.printf("piedino %d\n", digitalRead(39)); }      // sensore di movimento
    else if (r == "chip") { for (int k : {0x00, 0x01, 0x12, 0x30, 0x31, 0x32, 0x33, 0x34, 0x39, 0x3C, 0x3D, 0x56, 0x57, 0x62, 0x63, 0x72, 0x73, 0x7A, 0x7B, 0x82, 0x84}) { Wire.beginTransmission(0x35); Wire.write(k); Wire.endTransmission(false); Wire.requestFrom(0x35, 1); Serial.printf("%02X=%02X ", k, Wire.read()); } Serial.println(); }      // registri di carica dell'AXP202
    else if (sscanf(r.c_str(), "axp %d %d", &a, &b) == 2) { Wire.beginTransmission(0x35); Wire.write(a); Wire.write(b); Wire.endTransmission(); }      // "axp 138 1" e "axp 68 160": fra un minuto si abbassa il filo del tasto
    else if (r == "tenuto") tastoTenuto = true;
    else if (r == "mA") { Serial.printf("consumo: media %.1f mA, picco %.0f, in %d letture; dormendo %.1f\n", quanti ? somma / quanti : 0, picco, quanti, consumoDormendo); somma = picco = quanti = 0; }
    else if (sscanf(r.c_str(), "carica %d", &a) == 1) { caricaSi(a); Serial.println(a ? "carica sì" : "carica ferma"); }
    else if (sscanf(r.c_str(), "lento %d", &a) == 1) comeBatteria = a;       // risparmio anche col cavo, per misurarlo
    else if (sscanf(r.c_str(), "radio %d", &a) == 1) { imp.aereo = !a; reteVoglio(a); }
    else if (sscanf(r.c_str(), "luce %d", &a) == 1) imp.luce = constrain(a, 0, 1000);
    else if (r == "comodino") { accendi(); ultimoUso = millis() - 3600000; }      // subito il salvaschermo in carica
    else if (sscanf(r.c_str(), "batt %d", &a) == 1) battFinta = a;       // carica inventata per le foto, -1 = quella vera
    else if (sscanf(r.c_str(), "utente %d", &a) == 1) utenteCambia(a);
    else if (r == "galleria") { accendi(); apriGalleria(); }
    else if (sscanf(r.c_str(), "ampli %d", &a) == 1) { extern void provaAmpli(int); provaAmpli(a); Serial.println("amplificatore: prova finita"); }
    else if (r == "rapido") { accendi(); sopra(RAPIDO, 4); } else if (r == "recenti") { accendi(); sopra(RECENTI, 1); } else if (r == "tasto") tastoFinto = true; else if (r == "tasti") { extern String tastoStoria; Serial.println("tasti: " + tastoStoria); } else if (r == "fuori" || r == "dentro") { extern volatile int provaFuori; provaFuori = r == "fuori" ? 2 : 0; } else if (r == "spegni") spegniSchermo(); else if (sscanf(r.c_str(), "dormi %d", &a) == 1) { spegniSchermo(); dormiLeggero(a, imp.tocco, false); setCpuFrequencyMhz(240); accendi(); }   // sonno vero anche col cavo
    else if (sscanf(r.c_str(), "moto %f %f %f", &x, &y, &z) == 3) { motoFinto = true; mf.x = x; mf.y = y; mf.z = z; mf.forza = sqrtf(x * x + y * y + z * z); } else if (r == "moto") motoFinto = false;
    else if (r.startsWith("json ")) provaCasa(r.c_str() + 5);
    else if (r.startsWith("avviso ")) avviso("Prova", r.substring(7), CIANO);
    else if (r == "suono") { suona(880, 300, .5); } else if (r == "app") for (int i = 0; i < nApp; i++) Serial.println(app[i].nome);
    else if (r.startsWith("nota ")) { extern void notaProva(const String&); notaProva(r.substring(5)); }        // nota {"k":"chiamata","t":"Nome"}
    else if (r == "fischio") {                             // dieci ascolti di fila, per misurarli
      reteVoglio(false); uint32_t t = millis(); while (statoRete != RETE_SPENTA && millis() - t < 8000) delay(20);
      for (int i = 0; i < 10; i++) { t = millis(); fischioChiedi(); while (!fischioEsito()) delay(2); Serial.printf("fischio %d: %s in %lu ms, RAM %u\n", i, fischioEsito() == 2 ? "SENTITO" : "no", millis() - t, ESP.getFreeHeap()); delay(300); } }
    else if (r == "allarme") { extern void allarmeProva(); accendi(); allarmeProva(); } else if (r == "versione") Serial.printf("versione: %s %s da %s, acceso da %lu s\n", __DATE__, __TIME__, esp_ota_get_running_partition()->label, millis() / 1000); else if (r == "stato") Serial.printf("%s | %s | batt %d%% %.3fV %.0fmA usb %d | moto %.2f %.2f %.2f | RAM %u min %u blocco %u PSRAM %u | rete %d %s | casa %d | vista %d app %d | schermo %d luce %u tocco %d\n", hwEsito.c_str(), __DATE__ " " __TIME__, energia.percento, energia.volt, energia.mA, energia.usb,
      moto.x, moto.y, moto.z, ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap(), ESP.getFreePsram(), statoRete, reteDettagli().substring(0, 60).c_str(), casa.valida, vista, appOra, acceso, ledcRead(7), toccoVivo());
    r = "";
  }
}

// ---------------------------------------------------------------- ciclo
SET_LOOP_TASK_STACK_SIZE(20 * 1024);                    // una cifra da 110 punti ne usa 9 KB in un colpo (alloca in LovyanGFX): con gli 8 KB di serie l'orologio si riavviava
TaskHandle_t cicloPrincipale;
void setup() {
  Sveglio perche = risveglio(); cicloPrincipale = xTaskGetCurrentTaskHandle();
  Serial.setRxBufferSize(4096); Serial.begin(921600);
  bool ok = hwInizia(); Serial.printf("\nHW %s: %s\n", ok ? "OK" : "KO", hwEsito.c_str());
  caricaImp(); uiInizia();
  utente = utenteAvvio(esp_reset_reason() == ESP_RST_POWERON); if (utente) { corsaInizia(perche); return; }
  rammenta();
  if (esp_reset_reason() == ESP_RST_POWERON) {           // presentazione solo quando lo si accende davvero, non a ogni risveglio: gli anelli si chiudono attorno al nome
  uint32_t t0 = millis(); luminosita(luceDi(imp.luce));
  for (float k = 0; k < 1; k = (millis() - t0) / 1700.0f) {
    sfondo(NERO, NERO); float q = k * k * (3 - 2 * k);
    for (int i = 0; i < 4; i++) anello(120, 120, 112 - i * 11, 119 - i * 11, i * 50 + q * 300, i * 50 + q * 300 + q * 359, arcobaleno(.5f + i * .09f), arcobaleno(.62f + i * .09f));
    if (k > .35f) { uint16_t c = mischia(NERO, BIANCO, min(1.0f, (k - .35f) * 3)); testo(NOME, 120, 108, F34, c); testo(maiusc(COGNOME), 120, 140, F14, mischia(NERO, accento, min(1.0f, (k - .45f) * 3))); }
    tela.pushSprite(0, 0);
  }
  }
  reteInizia(); if (perche != S_ACCESO) mossoAlle = mossoNelSonno(); spentoAlle = time(nullptr); ultimoUso = accesoDa = millis();
  if (perche == S_FISCHIO || perche == S_ORA) {          // nessuno guarda: si fa il lavoro a schermo spento e si torna a dormire
    acceso = false; spentoAlle -= 600; ultimoUso = millis() - 10000; schermo.sleep(); setCpuFrequencyMhz(80);
    if (perche == S_FISCHIO) { fischioSentito(); chiamaTelefono = true; }
  } else { toccoVigile(true); if (perche == S_TASTO) { colpi = 1; tastoAlle = millis(); } }
  extern uint32_t profAscolti, profFalsi, profPolso; extern float profNo[3]; Serial.printf("pronto in %lu ms, motivo %d, ascolti %u, polso %u, scartati %u, ultimo %.2f %.2f %.2f\n", millis(), perche, profAscolti, profPolso, profFalsi, profNo[0], profNo[1], profNo[2]);
}
// Radio a schermo acceso: spenta, salvo quando serve. Prima restava accesa a ogni sguardo: 30-45 mA su 80.
static void radio() {
  static uint32_t fino = 0, prova = 0, orecchio = 0; static bool chiesto = false, mai = true;
  if (imp.aereo) { reteVoglio(false); return; }
  static const int fineCasa = trovaApp("Timer"); const char* g = quadranti[imp.quadrante].gruppo; bool dati = !strcmp(g, "Casa") || !strcmp(g, AUTO) || !strcmp(g, "Da toccare");
  auto almeno = [&](uint32_t ms) { if (mai || (int32_t)(ora_ms + ms - fino) > 0) { fino = ora_ms + ms; mai = false; } };
  if (wifiSempre || reteServe() || (vista == IN_APP && (appOra < fineCasa || !strcmp(app[appOra].nome, "Fuori casa")))) almeno(6000);      // comandi, app della casa
  uint32_t eta = casa.valida ? ora_ms - casa.quando : 0xFFFFFFFF; static bool provato = false;
  if (eta > (energia.usb ? 300000u : dati ? 60000u : 900000u) && ora_ms - accesoDa > 2500 && (!provato || ora_ms - prova > 60000)) { provato = true; prova = ora_ms; svegliaRete(); almeno(14000); }      // dati vecchi, e non era solo un'occhiata
  else if (provato && ora_ms - prova < 14000 && eta < ora_ms - prova && !reteServe() && fino - prova == 14000) fino = min(fino, ora_ms + 700);      // arrivati: basta così
  bool su = !mai && (int32_t)(fino - ora_ms) > 0; reteVoglio(su);
  if (su || !telefonoUso || statoRete != RETE_SPENTA) { orecchio = ora_ms; chiesto = false; return; }
  if (chiesto && fischioEsito()) { chiesto = false; if (fischioEsito() == 2) almeno(8000); } else if (!chiesto && ora_ms - orecchio > 10000) { orecchio = ora_ms; fischioChiedi(); chiesto = true; }
}
// ---- menu del tasto tenuto premuto
static void spegnere() {
  sfondo(rgb(10, 12, 18), NERO); fps = 20; testo("Orologio di " NOME, 120, 24, F18, GRIGIO);
  auto voce = [&](int x, uint16_t c, const char* n, bool giro) { cerchio(x, 98, 38, c); if (giro) { tela.fillArc(120 + x - 120, 98, 17, 13, -60, 220, BIANCO); tela.fillTriangle(x + 4, 78, x + 4, 92, x + 14, 82, BIANCO); } else { tela.fillArc(x, 98, 17, 13, -50, 230, BIANCO); tela.fillRect(x - 2, 78, 4, 18, BIANCO); } testo(n, x, 152, F18, BIANCO); return toccato(x - 50, 54, 100, 112); };
  if (voce(66, ROSSO, "Spegni", false)) { salvaImp(); ricorda(); spegniTutto(); delay(1500); }
  if (voce(174, AMBRA, "Riavvia", true)) { salvaImp(); rtcDaOra(); ricorda(); luminosita(0); delay(60); if (DUE_UTENTI) utenteChiedi(); ESP.restart(); }
  if (bottone("Annulla", 50, 188, 140, 40)) torna();
}
void loop() {
  if (utente) { corsaCiclo(); return; }
  extern volatile bool aggiorna; if (aggiorna) { resta(); delay(50); return; }
  static uint32_t prossimo = 0, en = 0; ora_ms = millis();
  cavo(); if (cronoRete()) Serial.println("ora presa da Internet");
  if (ora_ms - en > (acceso ? 2000 : 10000)) { en = ora_ms; leggiEnergia(); passiOggi(); if (!energia.usb && energia.volt > 2.5f && energia.volt < 3.25f && energia.c_e) { avviso("Batteria", "Scarica: mi spengo", ROSSO); delay(1500); spegniTutto(); } }
  { static bool usb = energia.usb; if (usb != energia.usb) { usb = energia.usb; accendi(); resta(); if (usb) { suona(523, 120, .3); suona(784, 200, .3, SENO, 0, 120); brindisi("In carica"); } } }
  String a, b; uint16_t c; if (prendiAvviso(a, b, c)) avviso(a, b, c);
  tempoPasso(false); if (allarmeAttivo()) accendi();
  bool tasto = tastoPremuto() || tastoFinto; tastoFinto = false;
  static int segnata = -2; if (appOra != segnata) segnaApp(segnata = appOra);
  static uint32_t chiesto = 0; if (acceso && ora_ms - chiesto > (!comodino ? 5000 : statoRete == RETE_PONTE ? 120000 : 30000)) { chiesto = ora_ms; svegliaRete(); }
  if (acceso) radio();
  if (!acceso) {
    if (tasto) { setCpuFrequencyMhz(240); accendi(); colpi = 1; tastoAlle = ora_ms; return; }
    if (energia.usb) { int x, y; radio(); if (imp.tocco && leggiTocco(x, y)) { setCpuFrequencyMhz(240); accendi(); } delay(60); }
    else sonno();
    return;
  }
  // 240 MHz nelle app, 160 sui quadranti, 80 fra un'immagine e l'altra. Fra 160 e 80 il cambio è immediato, da 240 no
  const bool cavoSu = energia.usb && !comeBatteria && !comodino; const int veloce = vista == IN_APP || cavoSu ? 240 : 160; if (vista == IN_APP || cavoSu ? getCpuFrequencyMhz() != 240 : getCpuFrequencyMhz() == 240) setCpuFrequencyMhz(veloce);
  static Vista primaDi = QUADRANTE, primaDietro = QUADRANTE; static int primaApp = -1;
  if (tastoTenuto) { tastoTenuto = false; if (!allarmeAttivo() && vista != SPEGNERE) { vibra(60); resta(); vista = primaDi; appOra = primaApp; dietro = primaDietro; sopra(SPEGNERE, 5); colpi = 0; } }      // Annulla riporta a prima della pressione
  if (tasto && comodino && !allarmeAttivo()) { resta(); tasto = false; }      // il primo colpo toglie solo il salvaschermo
  if (tasto) { primaDi = vista; primaApp = appOra; primaDietro = dietro; }
  if (tasto) {                                           // 1 colpo: esce, o dal quadrante apre le app; 2: comandi rapidi; 3: torcia
    vibra(15); resta(); bool ancora = ora_ms - tastoAlle < 550; tastoAlle = ora_ms; colpi = ancora ? colpi + 1 : 1;
    if (allarmeAttivo()) { allarmeFerma(); colpi = 0; }
    else if (colpi == 2) sopra(RAPIDO, 4); else if (colpi == 3) apri("Torcia");
    else if (vista == GALLERIA) confermaQuadrante(); else if (vista == RAPIDO || vista == RECENTI || vista == SPEGNERE) torna(); else if (vista != QUADRANTE) chiudi(); else { passa(3); vista = MENU; pagina = -1; }
  }
  int32_t limite = vista == QUADRANTE ? imp.spegni * 1000 : max(imp.spegni * 1000, 25000);
  comodino = false;
  if ((int32_t)(ora_ms - ultimoUso) > limite && !allarmeAttivo()) {
    if (!energia.usb) { spegniSchermo(); return; }
    comodino = true; if (vista != QUADRANTE) { vista = QUADRANTE; appOra = -1; prima = true; salvaImp(); }
  }
  if (!comodino && composto) ridisegna = true;
  sfuma(); if (prima) prossimo = ora_ms;
  if ((int32_t)(ora_ms - prossimo) < 0) { dita(); if (!dito.appena && !dito.su && !ridisegna) { if (veloce == 160 && getCpuFrequencyMhz() != 80) setCpuFrequencyMhz(80); delay(dito.giu ? 3 : 8); return; } } else dita();
  ridisegna = false; if (veloce == 160) setCpuFrequencyMhz(160);
  static uint32_t scorso = 0; dt = min(.1f, (ora_ms - scorso) / 1000.0f); scorso = ora_ms;
  leggiMoto(); if (motoFinto) moto = mf;
  if (dito.giu && !allarmeAttivo()) prossimo = ora_ms;
  scomponi();
  if (allarmeAttivo()) { fps = 25; allarmeDisegna(); }
  else {
    // dalle app si esce solo col tasto; il quadrante non reagisce agli sfioramenti
    if (vista == QUADRANTE && !bannerDa) {
      if (dito.lungo && dito.giu && !imp.bacchetta) { vibra(30); apriGalleria(); }
    }
    if (vista == QUADRANTE) bacchettaPasso();
    bool p = prima; prima = false; Vista v = vista;
    tela.clearClipRect();
    if (v == QUADRANTE) { fps = max(1, 1000 / quadranti[imp.quadrante].ms); quadranti[imp.quadrante].fai(p); if (!cavoSu && !dito.giu) fps = min(fps, 20); if (nuovi) cerchio(120, 6, 4, ROSSO); }
    else if (v == MENU) menu(p); else if (v == RAPIDO) rapido(p); else if (v == GALLERIA) galleria(p); else if (v == RECENTI) appRecenti(); else if (v == SPEGNERE) spegnere(); else { if (p) fps = 30; app[appOra].fai(p); }
    // due tocchi dove il quadrante non ha tasti: spegne lo schermo
    if (v == QUADRANTE && vista == v && dito.tap && !bannerDa) { static uint32_t toccoAlle = 0; if (ora_ms - toccoAlle < 450) { toccoAlle = 0; spegniSchermo(); return; } toccoAlle = ora_ms; }
    if (vista != v || prima) return;       // si è passati altrove: si ridisegna subito
    banner(); if (vista != v) return; barreDisegna();
    if (brindDa) { uint32_t e = millis() - brindDa; if (e > 1800) brindDa = 0; else { fps = max(fps, 20); int w = min(228, largo(brind, F14) + 32); scheda(120 - w / 2, 196, w, 32, rgb(20, 24, 32), 16); testo(brind, 120, 212, F14, BIANCO); } }
  }
  if (comodino && !allarmeAttivo() && vista == QUADRANTE && !bannerDa && !barre && !brindDa) inCarica();
  float k = transDa ? (millis() - transDa) / 230.0f : 1;
  if (k < 1 && transDir) {
    k = 1 - (1 - k) * (1 - k) * (1 - k); fps = 60; int d = 240 * k;
    schermo.startWrite();
    if (transDir == 1) { vecchia.pushSprite(-d, 0); tela.pushSprite(240 - d, 0); } else if (transDir == 2) { vecchia.pushSprite(d, 0); tela.pushSprite(d - 240, 0); }
    else if (transDir == 3) { vecchia.pushSprite(0, -d); tela.pushSprite(0, 240 - d); } else if (transDir == 4) { vecchia.pushSprite(0, d); tela.pushSprite(0, d - 240); }
    else { int m = 120 - d / 2; schermo.setClipRect(m, m, d, d); tela.pushSprite(0, 0); schermo.clearClipRect(); }
    schermo.endWrite();
  } else { transDa = 0; tela.pushSprite(0, 0); }
  prossimo = ora_ms + 1000 / max(1, fps);
}
