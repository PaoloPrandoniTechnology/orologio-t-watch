// Le app che parlano con la casa
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
#include <Preferences.h>
static String num(float v, int d = 1) { if (isnan(v)) return "--"; String s(v, (unsigned)d); s.replace('.', ','); return s; }
static String data(const char* s) { String a = s; return a.length() == 10 && a[4] == '-' ? a.substring(8) + "/" + a.substring(5, 7) + "/" + a.substring(0, 4) : a; }   // da 2028-09-15
static String virgole(String s) { s.replace('.', ','); return s; }
static bool aspetta() {                                    // dati non ancora arrivati
  if (casa.valida) return false;
  fps = 20; sfondo(NERO, NERO); float a = ora_ms * .3f; anello(120, 100, 26, 31, a, a + 270, NERO, accento); testo(reteCollegata() ? "Chiedo alla casa…" : "Cerco la casa…", 120, 160, F18, GRIGIO); return true;
}
static void testa(const String& s, uint16_t c = BIANCO) { sfondo(NERO, NERO); testo(s, 14, 18, F24, c, 0); struct tm t = adesso(); char b[8]; strftime(b, 8, "%H:%M", &t); testo(b, 226, 18, F14, GRIGIO, 2); }

// ---------------------------------------------------------------- luci. L'ordine è lo stesso in packages/orologio.yaml
static const char* LUCI[] = {"Sala", "Cucina", "Tavolo", "Camera", "Faro", "Cappa", "LED", "Lampada", "Albero"};
#define N_LUCI 9
void appLuci(bool pr) {
  static uint16_t finta = 0; static uint32_t finoA = 0; if (aspetta()) return;       // risponde subito al dito, poi vale lo stato vero
  if (pr) finoA = 0; if (ora_ms > finoA) finta = casa.luci; fps = 20; sfondo(NERO, NERO);
  for (int i = 0; i < N_LUCI; i++) { int x = 6 + i % 3 * 77, y = 6 + i / 3 * 62; bool on = finta >> i & 1; scheda(x, y, 73, 58, on ? AMBRA : CARTA, 16); icona(I_LUCE, x + 36, y + 21, on ? NERO : GRIGIO, .9); testo(LUCI[i], x + 36, y + 46, F14, on ? NERO : BIANCO);
    if (toccato(x, y, 75, 60)) { finta ^= 1 << i; finoA = ora_ms + 4000; vibra(20); comando("luce", String(i), finta >> i & 1 ? "on" : "off"); } }
  scheda(6, 196, 228, 38); testo("Spegni tutto", 120, 215, F14, BIANCO); if (tenuto(6, 196, 228, 38, AMBRA)) { finta = 0; finoA = ora_ms + 4000; comando("spegni_tutto"); }
}

// ---------------------------------------------------------------- comandi al volo
void appComandi(bool pr) {
  static const struct { const char* n; Icona i; uint16_t c; const char *cmd, *id; } K[] = {
    {"Cancello", I_CASA, AMBRA, "cancello", ""}, {"Alza tenda", I_TENDA, CIANO, "tenda", "alza"}, {"Ferma", I_TENDA, GRIGIO, "tenda", "stop"}, {"Abbassa", I_TENDA, BLU, "tenda", "abbassa"}, {"Relax", I_LUNA, VIOLA, "scena", "relax"}, {"Festa", I_STELLA, ROSA, "scena", "festa"}, {"Fine festa", I_STELLA, GRIGIO, "scena", "fine_festa"},
    {"TG in TV", I_TV, ROSSO, "tg", "tv"}, {"Ventola", I_ONDA, VERDE, "ventola", ""}, {"Segnale", I_FULMINE, AMBRA, "scena", "segnale"}, {"A tavola!", I_CAMPANA, AMBRA, "annuncio", "tavola"}, {"Arrivo!", I_PASSI, VERDE, "annuncio", "arrivo"}, {"Silenzio", I_CAMPANA, GRIGIO, "annuncio", "silenzio"}};
  static Scorri s; if (pr) s = Scorri(); sfondo(NERO, NERO); fps = 30; s.passo(5 * 78 + 10);
  for (int i = 0; i < 13; i++) { int x = 6 + i % 3 * 77, y = 6 + i / 3 * 78 - s.y; scheda(x, y, 73, 72, SCURO, 18); cerchio(x + 36, y + 27, 19, mischia(NERO, K[i].c, .35)); icona(K[i].i, x + 36, y + 27, K[i].c, .9); testo(K[i].n, x + 36, y + 58, largo(K[i].n, F14) > 67 ? F12 : F14, BIANCO); bool piano = i == 2 || i == 4 || i == 8 || i == 9; if (piano ? toccato(x, y, 75, 74) : tenuto(x, y, 73, 72, K[i].c, i ? 550 : 1200)) { vibra(30); if (comando(K[i].cmd, K[i].id, i ? "" : String((uint32_t)time(nullptr)))) brindisi(K[i].n); } }
}

// ---------------------------------------------------------------- consumi
void appConsumi(bool pr) {
  static float st[120]; static int n = 0; static uint32_t u = 0; static float mostra = 0; if (aspetta()) return; if (pr) mostra = 0; fps = 25; sfondo(rgb(10, 8, 4), NERO);
  mostra += (casa.watt - mostra) * min(1.0f, dt * 5); if (casa.quando != u) { u = casa.quando; if (n == 120) memmove(st, st + 1, sizeof st - 4), n--; st[n++] = casa.watt; }
  uint16_t c = casa.watt > 2900 ? ROSSO : casa.watt > 1500 ? AMBRA : VERDE;
  anello(66, 66, 48, 58, 220, 500, SCURO, SCURO); anello(66, 66, 48, 58, 220, 220 + 280 * constrain(mostra / 3300, .01f, 1.0f), VERDE, c); testo(String((int)mostra), 66, 62, F34, BIANCO); testo("watt", 66, 86, F14, GRIGIO);
  testo(num(casa.kwh) + " kWh", 228, 30, F24, BIANCO, 2); testo("oggi", 228, 52, F14, GRIGIO, 2); testo("liberi " + String(max(0, 3300 - (int)casa.watt)) + " W", 228, 78, F14, c, 2);
  for (int i = 1; i < n; i++) { int a = 118 - min(28.0f, st[i - 1] / 3300 * 28), b = 118 - min(28.0f, st[i] / 3300 * 28); tela.drawLine(128 + i - 1, a, 128 + i, b, c); }
  float mx = 1; for (int i = 0; i < casa.nCirc; i++) mx = max(mx, casa.circuiti[i].v);
  for (int i = 0; i < casa.nCirc && i < 5; i++) { int y = 140 + i * 21; testo(casa.circuiti[i].nome, 10, y, F14, BIANCO, 0); barra(112, y - 4, 74, 8, casa.circuiti[i].v / mx, arcobaleno(.14f + i * .1f)); testo(String((int)casa.circuiti[i].v), 232, y, F14, GRIGIO, 2); }
}

// ---------------------------------------------------------------- meteo
void appMeteo(bool pr) {
  static int pag = 0; if (aspetta()) return; if (pr) pag = 0; if (dito.swipe == 2 || dito.swipe == 1) pag ^= 1; fps = 15; sfondo(rgb(14, 40, 84), rgb(4, 8, 20));
  if (!pag) { iconaMeteo(casa.meteo, 56, 58, 2.1); testo(num(casa.fuoriT) + "°", 222, 46, N54, BIANCO, 2); testo(num(casa.fuoriU, 0) + "% umidità", 222, 82, F14, GRIGIO, 2); testo(casa.pioggiaOggi > 0 ? num(casa.pioggiaOggi) + " mm oggi" : "niente pioggia oggi", 120, 112, F14, CIANO);
    for (int i = 0; i < casa.nPrev; i++) { int x = 26 + i * 47; testo(casa.prev[i].nome, x, 138, F14, GRIGIO); iconaMeteo(casa.prev[i].c, x, 164, .8); testo(String(casa.prev[i].max) + "°", x, 192, F18, BIANCO); testo(String(casa.prev[i].min) + "°", x, 212, F14, GRIGIO); if (casa.prev[i].pioggia >= 20) testo(String(casa.prev[i].pioggia) + "%", x, 230, F14, CIANO); }
  } else { testo("In casa", 14, 20, F24, BIANCO, 0); for (int i = 0; i < casa.nStanze; i++) { auto& s = casa.stanze[i]; int y = 42 + i * 49; scheda(8, y, 224, 44); testo(s.nome, 20, y + 22, F18, BIANCO, 0); testo(num(s.t) + "°", 168, y + 22, F24, s.t < 18 ? CIANO : s.t > 26 ? ROSSO : VERDE, 2); testo(num(s.u, 0) + "%", 222, y + 22, F14, GRIGIO, 2); } }
}

// ---------------------------------------------------------------- musica: il volume si gira col polso tenendo premuto
void appMusica(bool) {
  if (aspetta()) return; bool va = !strcmp(casa.suona, "playing"); fps = 25; sfondo(rgb(40, 8, 40), NERO);
  for (int i = 0; i < 24; i++) { float h = va ? 8 + 34 * fabsf(sinf(ora_ms * .004f * (1 + i % 5 * .23f) + i)) : 4; tela.fillSmoothRoundRect(6 + i * 9.6f, 60 - h, 6, h * 1.0f, 3, arcobaleno(.75f + i * .012f)); }
  testo(casa.lettore, 120, 76, F14, GRIGIO); testoBox(casa.titolo[0] ? casa.titolo : "Niente in riproduzione", 12, 100, 216, 2, F18, BIANCO, 1); testo(casa.artista, 120, 142, F14, ROSA);
  cerchio(120, 182, 24, BIANCO); if (va) { tela.fillRect(111, 172, 6, 20, NERO); tela.fillRect(123, 172, 6, 20, NERO); } else tela.fillTriangle(113, 171, 113, 193, 131, 182, NERO);
  tela.fillTriangle(56, 182, 72, 172, 72, 192, BIANCO); tela.fillRect(52, 172, 4, 20, BIANCO); tela.fillTriangle(184, 182, 168, 172, 168, 192, BIANCO); tela.fillRect(184, 172, 4, 20, BIANCO);
  if (toccato(92, 154, 56, 56)) { vibra(20); comando("musica", "play"); strcpy(casa.suona, va ? "paused" : "playing"); } if (toccato(36, 154, 54, 56)) { vibra(20); comando("musica", "prima"); } if (toccato(150, 154, 54, 56)) { vibra(20); comando("musica", "dopo"); }
  static float vol = -1; static bool mosso = false; bool su = dito.giu && dito.y0 > 212; if (!mosso) vol = casa.vol;
  if (su) { vol = constrain((dito.x - 14) / 2.12f, 0.0f, 100.0f); mosso = true; } else if (mosso) { mosso = false; casa.vol = vol; comando("musica", "volume", String((int)vol)); } barra(14, 222, 212, 8, vol / 100, ROSA);
}

// ---------------------------------------------------------------- radar degli aerei sopra casa
void appAerei(bool pr) {
  static int sel = -1; if (pr) sel = -1; if (aspetta()) return; fps = 25; sfondo(rgb(0, 16, 8), NERO); uint16_t v = rgb(60, 255, 130), s = rgb(12, 70, 36);
  for (int r = 34; r <= 102; r += 34) anello(120, 106, r, r + 1, 0, 360, s, s); tela.drawFastVLine(120, 4, 204, s); tela.drawFastHLine(18, 106, 204, s);
  float a = fmodf(ora_ms * .12f, 360); for (int i = 0; i < 30; i++) lancetta(a - i * 1.5f, 0, 102, 1.4, mischia(v, rgb(0, 12, 6), .35f + i / 46.0f), 120, 106);
  testo("N", 120, 10, F14, v);
  float R = 1; for (int i = 0; i < casa.nVoli; i++) R = max(R, (float)casa.voli[i].dist); static int ultimo = -1;
  for (int i = 0; i < casa.nVoli; i++) { auto& f = casa.voli[i]; float g = f.dir * DEG_TO_RAD, d = 12 + 86 * f.dist / R; int x = 120 + sinf(g) * d, y = 106 - cosf(g) * d; float da = fmodf(a - f.dir + 720, 360); if (da < 4 && ultimo != i) { ultimo = i; if (!muto) suona(1500, 40, .12); }
    float h = f.rotta * DEG_TO_RAD; uint16_t c = i == sel ? BIANCO : mischia(v, s, da / 420); tela.fillTriangle(x + sinf(h) * 9, y - cosf(h) * 9, x + sinf(h + 2.5f) * 7, y - cosf(h + 2.5f) * 7, x + sinf(h - 2.5f) * 7, y - cosf(h - 2.5f) * 7, c); if (toccato(x - 18, y - 18, 36, 36)) { sel = i; vibra(15); } }
  if (!casa.nVoli) { testo("Cielo libero", 120, 226, F18, v); return; } if (sel < 0 || sel >= casa.nVoli) sel = 0; auto& f = casa.voli[sel];
  scurisci(0, 196, 240, 44, 2); testo(f.nome, 8, 208, F18, BIANCO, 0); testo(String(f.da) + " → " + f.a, 232, 208, F18, v, 2); testo(String(f.tipo) + "  " + f.quota + " m  " + f.vel + " km/h", 8, 229, F14, GRIGIO, 0); testo(String(f.dist) + " km", 232, 229, F14, GRIGIO, 2);
}

// ---------------------------------------------------------------- auto
void appGolf(bool) {
  if (aspetta()) return; testa(AUTO, ROSSO); fps = 15; anello(66, 98, 46, 56, 220, 500, SCURO, SCURO); anello(66, 98, 46, 56, 220, 220 + 280 * constrain(casa.golfPerc / 100.0f, .01f, 1.0f), ROSSO, casa.golfPerc < 15 ? ROSSO : VERDE); testo(String(max(0, casa.golfPerc)) + "%", 66, 94, F24, BIANCO); testo(num(casa.golfL, 0) + " litri", 66, 118, F14, GRIGIO);
  testo(String(casa.golfKm), 228, 72, F34, BIANCO, 2); testo("km rimasti", 228, 98, F14, GRIGIO, 2); testo(casa.golfViaggia ? "in viaggio" : "ferma", 228, 122, F14, casa.golfViaggia ? VERDE : GRIGIO, 2);
  const char* n[] = {"Contachilometri", "Batteria", "Tagliando", "Ultimo viaggio"}; String v[] = {String((int)casa.golfTot) + " km", num(casa.golfBatt) + " V", data(casa.golfTagliando), virgole(casa.golfUltimo)}; for (int i = 0; i < 4; i++) { testo(n[i], 12, 158 + i * 22, F14, GRIGIO, 0); testo(v[i], 228, 158 + i * 22, F14, i == 1 && casa.golfBatt < 12.1f ? AMBRA : BIANCO, 2); }
}

// ---------------------------------------------------------------- elettrodomestici, cucina, clima e laboratorio
void appStato(bool pr) {
  static Scorri s; if (pr) s = Scorri(); if (aspetta()) return; s.passo(130 + casa.nElettro * 50 + 160); testa("In casa ora"); fps = 25; int y = 40 - s.y;
  tela.setClipRect(0, 36, 240, 204);
  for (int i = 0; i < casa.nElettro; i++, y += 50) { auto& e = casa.elettro[i]; scheda(8, y, 224, 45); if (e.va) tela.fillSmoothRoundRect(8, y, max(28, 224 * e.perc / 100), 45, 14, mischia(CARTA, CIANO, .3)); testo(e.nome, 20, y + 22, F18, BIANCO, 0); testo(e.va ? String(e.resta) + " min" : "ferma", 222, y + 22, F14, e.va ? CIANO : GRIGIO, 2); }
  scheda(8, y, 224, 45, casa.cuoce ? mischia(CARTA, AMBRA, .35) : CARTA); icona(I_FUOCO, 28, y + 22, casa.cuoce ? AMBRA : GRIGIO); testo(casa.cuoce ? "Si cucina" : "Fornelli spenti", 48, y + 15, F14, BIANCO, 0); testo(num(casa.cappaT) + "°  ·  " + num(casa.cappaA) + " g/m³", 48, y + 33, F14, GRIGIO, 0); if (casa.cappaVent) { static float g = 0; g += dt * 700; for (int i = 0; i < 3; i++) lancetta(g + i * 120, 0, 10, 2.5, CIANO, 212, y + 16); } y += 50;
  scheda(8, y, 224, 84); testo("Termostato", 20, y + 18, F14, GRIGIO, 0); testo(casa.termFa, 222, y + 18, F14, AMBRA, 2); testo(num(casa.termT) + "°", 20, y + 52, F24, BIANCO, 0); static float set = NAN; static uint32_t cambia = 0; if (!cambia) set = casa.termSet;
  if (bottone("−", 92, y + 32, 40, 40)) { set -= .5f; cambia = ora_ms; } testo(num(set) + "°", 158, y + 52, F18, AMBRA); if (bottone("+", 186, y + 32, 40, 40)) { set += .5f; cambia = ora_ms; } if (cambia && ora_ms - cambia > 1200) { if (!isnan(set)) { set = constrain(set, 15.0f, 24.0f); comando("termostato", "", String(set, 1u)); casa.termSet = set; } cambia = 0; } y += 90;
  if (casa.rifiuti[0]) testo(String("Rifiuti: ") + casa.rifiuti, 120, y + 10, F14, VERDE); tela.clearClipRect();
}

// ---------------------------------------------------------------- domande ad Ambrogio, con risposta scritta
extern void occhi(float gx, float gy, float apre, uint16_t iride, float k, int cy);
void appChiedi(bool pr) {
  static const char* D[] = {"Che succede in casa?", "Fammi il punto della giornata", "Cosa mi sono perso?", "Devo prendere l'ombrello?", "Cosa consuma di più ora?", "Come sta l'auto?", "Raccontami una curiosità di fisica", "Notizie importanti di oggi", "Cosa cucino stasera?", "Dov'erano i gatti oggi?", "Dimmi una cosa bella"};
  static Scorri s; static uint32_t da = 0; static bool vede = false; if (pr) { s = Scorri(); vede = false; da = 0; } fps = 30; sfondo(NERO, NERO);
  if (da || vede) {
    if (da && rispostaQuando > da) { da = 0; vede = true; s = Scorri(); vibraSchema(".."); } if (da && ora_ms - da > 45000) { da = 0; vede = true; rispostaBot = "Non è arrivata risposta."; }
    if (da) { resta(); occhi(sinf(ora_ms * .002f), -.7f, 1, accento, .9, 96); int k = ora_ms / 300 % 4; testo(String("Ci penso") + String("...").substring(0, k), 120, 190, F18, GRIGIO); return; }
    int r = righeTesto(rispostaBot, 216, F18); s.passo(r * 23 + 90); testoBox(rispostaBot, 12, 24 - s.y, 216, 60, F18, BIANCO, 0); if (dito.giu) resta(); if (bottone("Un'altra", 70, 198, 100, 36, accento, NERO)) { vede = false; s = Scorri(); } return; }
  s.passo(11 * 48 + 10); for (int i = 0; i < 11; i++) { int y = 6 + i * 48 - s.y; if (y < -48 || y > 240) continue; scheda(6, y, 228, 43); testoBox(D[i], 16, y + (righeTesto(D[i], 208, F14) > 1 ? 13 : 22), 208, 2, F14, BIANCO, 0); if (toccato(6, y, 228, 44)) { vibra(20); da = millis(); comando("chiedi", "", D[i]); } }
}

// ---------------------------------------------------------------- trova il telefono
void appTelefono(bool) {
  static uint32_t da = 0; fps = 30; sfondo(rgb(8, 18, 40), NERO); if (da && ora_ms - da > 15000) da = 0;
  for (int i = 0; i < 3 && da; i++) { float r = fmodf((ora_ms - da) / 10.0f + i * 40, 120); anello(120, 104, r, r + 3, 0, 360, mischia(CIANO, NERO, r / 120), mischia(CIANO, NERO, r / 120)); }
  icona(I_TEL, 120, 104, BIANCO, 2.6); testo(da ? "Lo sto facendo suonare" : "Tieni premuto per farlo suonare", 120, 200, F14, GRIGIO); if (tenuto(30, 20, 180, 160, CIANO)) { da = ora_ms; vibra(40); comando("telefono"); }
}

#include <math.h>
// ---------------------------------------------------------------- bacchetta magica: gesti imparati, riconosciuti con la deformazione temporale (DTW)
#define G_N 32
struct Gesto { int8_t p[G_N][3]; uint8_t azione; bool c_e; };
static Gesto ges[6]; static bool gesLetti = false; static float reg[160][3]; static int nReg = 0;
static const struct { const char* n; const char *c, *id; } AZ[] = {{"Luce sala", "luce", "0"}, {"Luce cucina", "luce", "1"}, {"Luce camera", "luce", "3"}, {"Spegni tutto", "spegni_tutto", ""}, {"Alza tenda", "tenda", "alza"}, {"Abbassa tenda", "tenda", "abbassa"}, {"Musica", "musica", "play"}, {"Brano dopo", "musica", "dopo"}, {"Relax", "scena", "relax"}, {"Segnale LED", "scena", "segnale"}, {"TG in TV", "tg", "tv"}};
#define N_AZ 11
static void gesLeggi() { gesLetti = true; Preferences p; p.begin("gesti", true); if (p.getBytesLength("g") == sizeof ges) p.getBytes("g", ges, sizeof ges); p.end(); }
static void gesScrivi() { Preferences p; p.begin("gesti"); p.putBytes("g", ges, sizeof ges); p.end(); }
static void riduci(int8_t o[G_N][3]) { float m[3] = {0, 0, 0}, e = 0; for (int i = 0; i < nReg; i++) for (int k = 0; k < 3; k++) m[k] += reg[i][k] / nReg; for (int i = 0; i < nReg; i++) for (int k = 0; k < 3; k++) e += sq(reg[i][k] - m[k]) / nReg; e = sqrtf(e) + .05f;
  for (int i = 0; i < G_N; i++) { float q = (float)i * (nReg - 1) / (G_N - 1); int a = q, b = min(nReg - 1, a + 1); for (int k = 0; k < 3; k++) o[i][k] = constrain((reg[a][k] + (reg[b][k] - reg[a][k]) * (q - a) - m[k]) / e * 32, -127.0f, 127.0f); } }
static float distanza(const int8_t a[G_N][3], const int8_t b[G_N][3]) { static float d[G_N + 1][G_N + 1]; for (int i = 0; i <= G_N; i++) for (int j = 0; j <= G_N; j++) d[i][j] = 1e9; d[0][0] = 0;
  for (int i = 1; i <= G_N; i++) for (int j = max(1, i - 7); j <= min(G_N, i + 7); j++) { float s = 0; for (int k = 0; k < 3; k++) s += sq((float)a[i - 1][k] - b[j - 1][k]); d[i][j] = sqrtf(s) + min(d[i - 1][j - 1], min(d[i - 1][j], d[i][j - 1])); } return d[G_N][G_N] / G_N; }
static int riconosci(float* quanto = nullptr) { int8_t p[G_N][3]; if (nReg < 10) return -1; riduci(p); int m = -1; float dm = 26, sec = 1e9; for (int i = 0; i < 6; i++) if (ges[i].c_e) { float d = distanza(p, ges[i].p); if (d < dm) { sec = dm; dm = d; m = i; } else sec = min(sec, d); } if (quanto) *quanto = dm; return m >= 0 && dm < sec * .86f ? m : -1; }
static bool registra() {                                      // vero quando il gesto è finito
  static uint32_t u = 0; if (ora_ms - u < 18) return false; u = ora_ms; if (nReg < 160) { reg[nReg][0] = moto.x; reg[nReg][1] = moto.y; reg[nReg++][2] = moto.z; } return nReg >= 160; }
void appBacchetta(bool pr) {
  static int pagina = 0, sel = 0; static bool reg_ = false; static String esito; if (!gesLetti) gesLeggi(); if (pr) { pagina = 0; reg_ = false; nReg = 0; esito = "Tieni premuto e fai il gesto"; } fps = 50; resta(); sfondo(rgb(24, 8, 50), NERO);
  if (pagina == 0) {
    for (int i = 0; i < 40; i++) { float a = i * 2.4f + ora_ms * .0006f, r = 30 + i * 2.2f + sinf(ora_ms * .002f + i) * 6; cerchio(120 + cosf(a) * r, 96 + sinf(a) * r * .75f, 1 + (i % 3) * .5f, arcobaleno(.7f + i * .006f, .6f, reg_ ? 1 : .5f)); }
    lancetta(45 + (reg_ ? moto.x * 40 : 0), -34, 34, 4, rgb(190, 130, 70), 120, 96); if (reg_) for (int i = max(1, nReg - 60); i < nReg; i++) cerchio(120 + reg[i][0] * 46, 96 - reg[i][1] * 46, 2.2, arcobaleno(i * .02f));
    testoBox(esito, 12, 176, 216, 1, F14, BIANCO, 1); if (bottone("Gesti", 14, 198, 96, 36)) { pagina = 1; return; } if (bottone(imp.bacchetta ? "Sempre: sì" : "Sempre: no", 118, 198, 108, 36, imp.bacchetta ? VIOLA : CARTA)) { imp.bacchetta = !imp.bacchetta; brindisi(imp.bacchetta ? "Dal quadrante: tieni il dito" : "Solo da questa app"); }
    bool q = dito.giu && dito.y0 < 170; if (q && !reg_) { reg_ = true; nReg = 0; vibra(20); } if (reg_) { registra(); if (!q) { reg_ = false; float k; int g = riconosci(&k); if (g >= 0) { esito = AZ[ges[g].azione].n; vibraSchema(".-"); suona(880, 90, .4, TRIANGOLO, 1760); comando(AZ[ges[g].azione].c, AZ[ges[g].azione].id); } else { esito = nReg < 10 ? "Troppo breve" : "Non lo conosco"; vibra(60); } } } }
  else if (pagina == 1) { for (int i = 0; i < 6; i++) { int y = 4 + i * 33; scheda(6, y, 228, 30, SCURO, 10); if (ges[i].c_e) { for (int j = 1; j < G_N; j++) tela.drawLine(14 + (j - 1) * 2, y + 15 - ges[i].p[j - 1][0] / 10, 14 + j * 2, y + 15 - ges[i].p[j][0] / 10, VIOLA); testo(AZ[ges[i].azione].n, 88, y + 15, F14, BIANCO, 0); } else testo("Insegna un gesto", 88, y + 15, F14, GRIGIO, 0); if (toccato(6, y, 228, 32)) { sel = i; pagina = 2; } } if (bottone("Indietro", 60, 204, 120, 32)) pagina = 0; }
  else { Gesto& g = ges[sel]; testo("Gesto " + String(sel + 1), 120, 18, F18, VIOLA); if (bottone(AZ[g.azione].n, 14, 38, 212, 40)) g.azione = (g.azione + 1) % N_AZ; bool q = dito.giu && dito.y0 > 88 && dito.y0 < 192; scheda(14, 88, 212, 104, q ? mischia(CARTA, VIOLA, .5) : SCURO, 20); testo(q ? "Sto guardando…" : g.c_e ? "Tieni qui per rifarlo" : "Tieni qui e fai il gesto", 120, 140, F14, BIANCO);
    if (q && !reg_) { reg_ = true; nReg = 0; } if (reg_) { registra(); if (!q) { reg_ = false; if (nReg >= 10) { riduci(g.p); g.c_e = true; gesScrivi(); vibraSchema(".."); brindisi("Imparato"); } } } if (bottone("Fatto", 124, 200, 102, 34, VIOLA)) { gesScrivi(); pagina = 1; } if (g.c_e && bottone("Dimentica", 14, 200, 102, 34, CARTA, ROSSO)) { g.c_e = false; gesScrivi(); pagina = 1; } }
}
void bacchettaPasso() {                                       // dal quadrante: dito appoggiato e gesto
  if (!imp.bacchetta) return; if (!gesLetti) gesLeggi(); static bool r = false; bool q = dito.giu && dito.lungo && !dito.su;
  if (q && !r) { r = true; nReg = 0; vibra(25); } if (r) { fps = 50; registra(); if (!q) { r = false; int g = riconosci(); if (g >= 0) { vibraSchema(".-"); brindisi(AZ[ges[g].azione].n); comando(AZ[ges[g].azione].c, AZ[ges[g].azione].id); } else brindisi("Gesto non riconosciuto"); } }
}
