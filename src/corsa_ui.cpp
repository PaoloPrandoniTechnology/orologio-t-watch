// Le schermate di chi corre. Tre regole: bersagli grandi (il tocco è impreciso), una cosa per volta, e il tasto laterale fa sempre la cosa più utile.
// Le pagine si disegnano una volta sola e poi scorrono come immagini: per questo seguono il dito senza scatti.
#pragma GCC optimize("O3")      // qui si disegna punto per punto: la velocità conta più dello spazio
#include "ui.h"
#include "corsa.h"
#include <functional>
#include <WiFi.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_timer.h>
#include <esp_task_wdt.h>

// ---------------------------------------------------------------- colori e sfondi
struct Tinta { uint32_t a, b; };                         // 0xRRGGBB
static const Tinta TEMI[] = {{0xFF6B7A, 0xFFB48A}, {0xB57BFF, 0xFF8AC8}, {0x2FD3BE, 0xA6F0B8}}; static const char* const TEMA[] = {"Corallo", "Lilla", "Menta"};
static const Tinta FASI[] = {{0x4FD6BE, 0x9AF2D4}, {0xFF6660, 0xFFAE7C}, {0xFF2E93, 0xFF84CB}, {0xA78BFF, 0xDCBEFF}, {0xFFAE42, 0xFFDC8E}, {0x68B2FF, 0xB4DCFF}};
#define TEMA_ORA TEMI[ic.tema]
static constexpr uint16_t c565(uint32_t c) { return rgb(c >> 16, c >> 8 & 255, c & 255); }
static const uint16_t PRUNA = rgb(38, 12, 30), CIPRIA = rgb(214, 196, 210), VELO = rgb(120, 104, 122), OMBRA = rgb(44, 32, 46);
// il disegno lo fanno due processori, metà schermo ciascuno
static std::function<void(int, int)> meta2; static TaskHandle_t aiuto = nullptr, capo = nullptr;
static void dueMani(std::function<void(int, int)> f) {
  if (!aiuto) xTaskCreatePinnedToCore([](void*) { for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); meta2(0, LATO / 2); xTaskNotifyGive(capo); } }, "disegna", 3072, nullptr, 2, &aiuto, 0);
  if (!aiuto) { f(0, LATO); return; } capo = xTaskGetCurrentTaskHandle(); meta2 = f; xTaskNotifyGive(aiuto); f(LATO / 2, LATO); ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }
static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
struct Macchia { int x, y, r; uint32_t c; int k; };      // un alone di luce: centro, raggio, colore, forza 0..255
static uint16_t* tenuto1 = nullptr; static uint32_t tenutoChiave = 0;
static bool sfondoLuce(std::initializer_list<Macchia> l, bool soloSeNuovo = false) {      // vero se lo sfondo era già pronto e non è stato copiato

  uint32_t h = 5381; for (auto& m : l) for (int v : {m.x, m.y, m.r, (int)m.c, m.k}) h = h * 33 + v;
  if (!tenuto1) tenuto1 = (uint16_t*)ps_malloc(LATO * LATO * 2);
  if (tenuto1 && h == tenutoChiave) { if (soloSeNuovo) return true; dueMani([](int da, int a) { memcpy(px + da * LATO, tenuto1 + da * LATO, (a - da) * LATO * 2); }); return false; }
  // il disturbo ordinato (Bayer) nasconde i gradini dei 65 mila colori: senza, un alone così morbido si vede a strisce
  struct { int x, y, r2, rec, r, g, b; } m[4]; int n = 0;
  for (auto& q : l) if (n < 4) m[n++] = {q.x, q.y, q.r * q.r, (1 << 24) / (q.r * q.r), int(q.c >> 16) * q.k >> 8, int(q.c >> 8 & 255) * q.k >> 8, int(q.c & 255) * q.k >> 8};
  dueMani([&](int da, int a) { uint16_t due[2][LATO];     // l'alone cambia piano: basta calcolarlo un punto ogni quattro, il disturbo resta fine
  for (int y = da; y < a; y += 2) {
    for (int x = 0; x < LATO; x += 2) {
      int r = 9 << 8, g = 5 << 8, b = 12 << 8;
      for (int i = 0; i < n; i++) { int dx = x - m[i].x, dy = y - m[i].y, d = m[i].r2 - dx * dx - dy * dy; if (d <= 0) continue; int k = (uint32_t(d) * m[i].rec) >> 16; k = k * k >> 8; r += m[i].r * k; g += m[i].g * k; b += m[i].b * k; }
      for (int q = 0; q < 4; q++) { int X = x + (q & 1), Y = y + (q >> 1), t = BAYER[(Y & 3) << 2 | (X & 3)]; due[q >> 1][X] = swp(rgb(min(255, (r + (t << 7)) >> 8), min(255, (g + (t << 6)) >> 8), min(255, (b + (t << 7)) >> 8))); }
    }
    memcpy(px + y * LATO, due, sizeof due); if (tenuto1) memcpy(tenuto1 + y * LATO, due, sizeof due);
  } });
  if (tenuto1) tenutoChiave = h; return false;
}
static inline uint16_t misto(uint16_t a, uint16_t b, int q) { uint32_t x = (a | a << 16) & 0x07E0F81F, y = (b | b << 16) & 0x07E0F81F; x = ((x * (32 - q) + y * q) >> 5) & 0x07E0F81F; return x | x >> 16; }      // q 0..32
static inline void mesci(int x, int y, uint16_t c, float k) { if ((unsigned)x >= LATO || (unsigned)y >= LATO || k <= 0) return; uint16_t& p = px[y * LATO + x]; p = k >= 1 ? swp(c) : swp(mischia(swp(p), c, k)); }
// forma dai bordi morbidi con sfumatura in diagonale: tasti e medaglioni
static void sfumata(int x, int y, int w, int h, float r, uint16_t a, uint16_t b, float forza = 1) {
  r = min(r, min(w, h) / 2.0f); const int A[3] = {(a >> 11) << 3, (a >> 5 & 63) << 2, (a & 31) << 3}, D[3] = {((b >> 11) << 3) - A[0], ((b >> 5 & 63) << 2) - A[1], ((b & 31) << 3) - A[2]}; const int kx = 40 * 1024 / w, ky = 24 * 1024 / h, pieno = forza * 32;
  uint16_t riga[LATO]; const int x0 = max(0, x), x1 = min(LATO, x + w); if (x1 <= x0) return;
  for (int j = max(0, y); j < min(LATO, y + h); j++) { memcpy(riga + x0, px + j * LATO + x0, (x1 - x0) * 2); float dy = max(0.0f, max(y + r - j - .5f, j + .5f - (y + h - r)));
    for (int i = x0; i < x1; i++) { int k = pieno; if (dy > 0) { float dx = max(0.0f, max(x + r - i - .5f, i + .5f - (x + w - r))); if (dx > 0) { float q = r - sqrtf(dx * dx + dy * dy) + .5f; if (q <= 0) continue; if (q < 1) k = q * forza * 32; } }
      int d = (i - x) * kx + (j - y) * ky, t = BAYER[(j & 3) << 2 | (i & 3)] >> 1; uint16_t c = rgb(min(255, A[0] + (D[0] * d >> 16) + t), min(255, A[1] + (D[1] * d >> 16) + (t >> 1)), min(255, A[2] + (D[2] * d >> 16) + t)); riga[i] = k >= 32 ? swp(c) : swp(misto(swp(riga[i]), c, k)); }
    memcpy(px + j * LATO + x0, riga + x0, (x1 - x0) * 2); }
}
static bool premuto(int x, int y, int w, int h) { return dito.giu && dito.x0 >= x && dito.x0 < x + w && dito.y0 >= y && dito.y0 < y + h && abs(dito.x - dito.x0) <= ditoLargo && abs(dito.y - dito.y0) <= ditoLargo; }
static bool pillola(const String& s, int x, int y, int w, int h, Tinta t, bool piena = true) {
  bool p = premuto(x - 4, y - 4, w + 8, h + 8); int m = p ? 3 : 0; if (piena) sfumata(x + m, y + m, w - 2 * m, h - 2 * m, 99, c565(p ? t.b : t.a), c565(t.b)); else sfumata(x + m, y + m, w - 2 * m, h - 2 * m, 99, BIANCO, BIANCO, p ? .26f : .13f);
  testo(s, x + w / 2, y + h / 2, largo(s, F24) < w - 18 && h >= 44 ? F24 : F18, piena ? PRUNA : BIANCO); return toccato(x - 4, y - 4, w + 8, h + 8);
}
static void freccia(int x, int y, int v, uint16_t c = VELO, int k = 7) { tela.drawWideLine(x - v * k / 2, y - k, x + v * k / 2, y, 1.4f, c); tela.drawWideLine(x + v * k / 2, y, x - v * k / 2, y + k, 1.4f, c); }
enum Disegno { D_SCARPA, D_CUORE, D_STELLA, D_FULMINE, D_BERSAGLIO, D_METRONOMO, D_FIORE, D_ONDA, D_TELEFONO, D_LUCE, D_CURSORI, D_MATITA, D_CALENDARIO, D_CRONO };
extern const uint8_t disegni[] asm("_binary_dati_icone_bin_start");      // strumenti/corsa_disegni.py
static void simbolo(int i, int cx, int cy, bool grande, uint16_t c = BIANCO) { const int L = grande ? 56 : 26; const uint8_t* q = disegni + i * (56 * 56 + 26 * 26) + (grande ? 0 : 56 * 56); for (int y = 0; y < L; y++) for (int x = 0; x < L; x++) { int k = q[y * L + x] + 4 >> 3; if (!k) continue; int X = cx - L / 2 + x, Y = cy - L / 2 + y; if ((unsigned)X < LATO && (unsigned)Y < LATO) { uint16_t& p = px[Y * LATO + X]; p = swp(misto(swp(p), c, k)); } } }
static void medaglione(int x, int y, int r, Tinta t, int i, uint16_t c = BIANCO) { sfumata(x - r, y - r, 2 * r, 2 * r, r, c565(t.a), c565(t.b)); simbolo(i, x, y, r > 34, c); }

// ---- il fiore: un petalo per ogni corsa della settimana. "apri" 0..1 è lo sbocciare, "nuovo" il petalo appena guadagnato
extern const uint16_t tabelle[] asm("_binary_dati_cerchi_bin_start"); extern const uint16_t petali[] asm("_binary_dati_fiore_bin_start");
static void fiore(int n, int fatti, float apri, float raggio, float nuovo = 1, bool fondo = false) {      // fondo: mette anche lo sfondo tenuto da parte, in un giro solo
       // 24 petali; se ne accende una parte per ogni corsa fatta. raggio 0..1: un riflesso che gira; nuovo 0..1: quanto è sbocciata l'ultima
  auto q = [](uint32_t c, float k) { return rgb((c >> 16) * k, (c >> 8 & 255) * k, (c & 255) * k); }; const Tinta T = TEMA_ORA; uint16_t vivi[64], spenti[64];
  const uint16_t fondo_ = q(T.a, .38f), a = c565(T.a), b = c565(T.b), cima_ = mischia(b, BIANCO, .62f);
  for (int i = 0; i < 64; i++) { float v = i / 63.0f; vivi[i] = v < .45f ? mischia(fondo_, a, v / .45f) : v < .85f ? mischia(a, b, (v - .45f) / .4f) : mischia(b, cima_, (v - .85f) / .15f); spenti[i] = mischia(rgb(40, 22, 40), mischia(q(T.a, .62f), rgb(150, 120, 160), .22f), v); }
  const uint16_t* colori[24]; int forza[24], lustro[24]; static uint16_t mezzi[64]; const float ora_ = min(1.0f, (fatti - 1 + nuovo) / n);
  for (int i = 0; i < 64; i++) mezzi[i] = mischia(vivi[i], BIANCO, nuovo < 1 ? .5f : 0);
  for (int i = 0; i < 24; i++) { float dove = i < 12 ? i / 12.0f : (i - 11.5f) / 12; bool su = fatti > 0 && dove < ora_ - .001f; colori[i] = su ? nuovo < 1 && dove > ora_ - .09f ? mezzi : vivi : spenti; float k = constrain(apri * 2.2f - dove * 1.2f, 0.0f, 1.0f); forza[i] = 32 * k * (2 - k); float d = fabsf(dove - raggio); d = min(d, 1 - d); lustro[i] = raggio >= 0 && d < .16f ? (.16f - d) * 110 : 0; }
  // una riga alla volta nella memoria interna: la PSRAM, un punto per volta, è lenta
  dueMani([&](int da, int a) { uint16_t R[LATO], W[LATO]; for (int y = da; y < a; y++) { memcpy(R, (fondo ? tenuto1 : px) + y * LATO, sizeof R); memcpy(W, petali + y * LATO, sizeof W);
  for (int z = 0; z < LATO; z++) { const uint16_t w = W[z]; const int o = w & 31; if (!o) continue; const int i = w >> 11, k = (o + (o >> 4)) * forza[i] >> 5; const uint16_t c = colori[i][min(63, (w >> 5 & 63) + lustro[i])]; R[z] = k >= 32 ? swp(c) : swp(misto(swp(R[z]), c, k)); }
  memcpy(px + y * LATO, R, sizeof R); } });
}

// ---------------------------------------------------------------- navigazione
enum Pag : int8_t { P_CASA, P_MENU, P_MIE, P_PRONTI, P_DETT, P_VALORE, P_MODIFICA, P_FASE, P_DIARIO, P_DIARIO1, P_IMPOSTA, P_TEL, P_LUCE, P_CONTO, P_CORSA, P_PAUSA, P_FINE, P_SPEGNI };
struct Posto { Pag p; int i; }; static Posto pila[12] = {{P_CASA, 0}}; static int cima = 0;
static bool acceso_ = true, entra = true, salvaDopo = false; static uint32_t uso = 0, entrataDa = 0; static float luceOra = 0; static int muove = 0; static int fpsU = 30;
static String scritta; static uint32_t scrittaDa = 0;
static void nota(const String& s) { scritta = s; scrittaDa = millis(); }
static void va(Pag p, int i = 0, int verso = 1) { if (cima < 11) pila[++cima] = {p, i}; muove = verso; }
static void indietro() { if (cima) cima--; muove = -1; }
static void aCasa() { pila[0] = {P_CASA, 0}; cima = C.viva; if (cima) pila[1] = {C.completa ? P_FINE : C.pausa ? P_PAUSA : P_CORSA, 0}; muove = -1; }      // con una corsa aperta la casa è la corsa
static void al(Pag p, int i = 0) { cima = 0; pila[0] = {P_CASA, 0}; if (p != P_CASA) pila[++cima] = {p, i}; muove = 2; }
static bool testa(const String& t) {                     // titolo e ritorno: tutto l'angolo in alto a sinistra
  if (premuto(0, 0, 76, 52)) sfumata(4, 4, 36, 36, 18, BIANCO, BIANCO, .2f); freccia(22, 22, -1, BIANCO, 8); testo(t, 126, 22, largo(t, F18) < 170 ? F18 : F14, CIPRIA); if (toccato(0, 0, 76, 52)) { indietro(); return true; } return false; }
static void puntini(int n, int i) { if (n < 2) return; int p = min(14, 200 / n); for (int k = 0; k < n; k++) { int x = 120 + (2 * k - n + 1) * p / 2; if (k == i) cerchio(x, 229, 3.6f, c565(TEMA_ORA.b)); else cerchio(x, 229, 2, VELO); } }
static bool notteU() { struct tm t = adesso(); return oraValida && (t.tm_hour >= 22 || t.tm_hour < 6); }
static String virg(float v, int d = 1) { String s(v, (unsigned)d); s.replace('.', ','); return s; }
static String quando(uint32_t q, bool ora = false) { static const char *G[] = {"dom", "lun", "mar", "mer", "gio", "ven", "sab"}, *M[] = {"gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov", "dic"}; time_t t = q; struct tm m; localtime_r(&t, &m); char b[32]; if (ora) snprintf(b, sizeof b, "%s %d %s, %02d:%02d", G[m.tm_wday], m.tm_mday, M[m.tm_mon], m.tm_hour, m.tm_min); else snprintf(b, sizeof b, "%s %d %s", G[m.tm_wday], m.tm_mday, M[m.tm_mon]); return b; }
static String ritmo(float metri, uint32_t s) { if (metri < 100 || !s) return "--"; uint32_t r = s * 1000.0f / metri; return r > 1800 ? String("--") : durata(r); }

// ---- segnali: ogni tipo di fase ha il suo, si riconosce senza guardare
static void suoni(std::initializer_list<int> hz, int ms = 130) { int t = 0; for (int h : hz) { suona(h, ms * 2, .75f, TRIANGOLO, 0, t); t += ms; } }
static void segnale(uint8_t tipo) {
  static const char* V[] = {"-", "- -", "......", ". .", "-", "- ."}; if (ic.vibra) vibraSchema(V[tipo]);
  switch (tipo) { case CAMMINA: suoni({880, 659}); break; case CORRI: suoni({659, 880, 1047}); break; case VELOCE: suoni({1047, 1319, 1047, 1319, 1568}, 80); break; case DEFATICA: suoni({784, 659, 523}, 170); break; default: suoni({784, 784}, 160); } }

// ---------------------------------------------------------------- che cosa si sta scegliendo
static Sessione scelta; static int sceltaMia = -1; static Modo sceltaModo = M_SESSIONE; static bool sceltaPiano = false;
static int modSess = 0, modFase = 0;
struct Valore { const char* titolo; int v, min, max; uint8_t tipo; const char* sotto; const char* tasto; void (*fatto)(int); }; static Valore val;      // tipo: 0 numero, 1 durata, 2 km a decimi, 3 cm, 4 passi/min, 5 minuti, 6 luce, 7 volume, 8 uscita del piano
static void chiede(const Valore& v) { val = v; va(P_VALORE); }
static void mostra(const Sessione& s, int mia, bool piano = false, Modo m = M_SESSIONE) { scelta = s; sceltaMia = mia; sceltaPiano = piano; sceltaModo = m; va(P_DETT); }
static Modo parteModo; static uint32_t parteOb = 0, contoDa = 0;
static void parti(Modo m, uint32_t ob = 0) { parteModo = m; parteOb = ob; va(P_CONTO, 0, 2); contoDa = 0; }

// ---------------------------------------------------------------- casa
static const char* const DAI[] = {"Oggi è un bel giorno per correre", "Bastano venti minuti", "Un passo alla volta", "Il tuo momento, solo tuo", "Le scarpe sono pronte?", "Piano, ma tua"};
static void casa_(bool viva) {
  const int fatti = corseSettimana(), n = constrain((int)ic.meta, 2, 7); struct tm t = adesso(); Tinta q = TEMA_ORA; const bool sf = sfondoLuce({{40, 30, 190, q.a, 92}, {215, 225, 200, q.b, 70}}, true);
  uint32_t e = millis() - entrataDa; float apri = viva ? min(1.0f, e / 900.0f) : 1, giro = viva && e > 700 && e < 3400 ? (e - 700) / 2700.0f : -1; fiore(n, min(fatti, n), apri, giro, 1, sf); fpsU = viva && e < 3500 ? 40 : 2;
  char b[8]; strftime(b, sizeof b, "%H:%M", &t); testo(b, 120, 104, E72, BIANCO); testo(quando(time(nullptr)), 120, 62, F14, CIPRIA);
  String s = fatti >= n ? String("Obiettivo preso") : fatti ? String(fatti) + (fatti == 1 ? " corsa su " : " corse su ") + n : String("Pronta?"); testo(s, 120, 150, F14, c565(q.b));
  if (energia.usb) { simbolo(D_FULMINE, 102, 176, false, c565(q.b)); testo(String(energia.percento) + "%", 116, 176, F14, CIPRIA, 0); } else if (energia.percento < 25) testo("Batteria " + String(energia.percento) + "%", 120, 176, F14, energia.percento < 12 ? ROSSO : AMBRA); else simbolo(D_SCARPA, 120, 178, false, CIPRIA);
  if (dito.tap || dito.swipe) { if (dito.tap) { vibra(18); suonoClic(); } dito.tap = false; dito.swipe = 0; va(P_MENU); }
}

// ---------------------------------------------------------------- menu: una scheda per volta, segue il dito
struct Voce { const char* nome; const char* sotto; int icona; Tinta t; };
static const Voce MENU_[] = {
  {"Corsa libera", "Parti e basta", D_SCARPA, {0xFF6660, 0xFFAE7C}}, {"Le mie sessioni", "I tuoi minuti, a modo tuo", D_CUORE, {0xFF3F86, 0xFF9AC4}}, {"Da zero a 5 km", "", D_STELLA, {0xFF9A3C, 0xFFD27A}},
  {"Allenamenti", "Pronti da correre", D_FULMINE, {0xF0459A, 0xFFA08C}}, {"Obiettivo", "Un tempo o una distanza", D_BERSAGLIO, {0x9A78FF, 0xE3A8FF}}, {"Cadenza", "Passi leggeri, a ritmo", D_METRONOMO, {0x36C9D8, 0x9DF0DC}},
  {"Stretching", "Cinque minuti per te", D_FIORE, {0xB48CFF, 0xFFB3DD}}, {"Le mie corse", "", D_ONDA, {0x4FA8FF, 0xA9DCFF}}, {"Telefono", "Prepara tutto con comodo", D_TELEFONO, {0x3CCFA8, 0xB4F2B6}}, {"Luce", "Per farti vedere", D_LUCE, {0xFFB53C, 0xFFE59A}}, {"Impostazioni", "", D_CURSORI, {0x8E86A8, 0xCBBFDA}}};
static const int nMenu = sizeof MENU_ / sizeof *MENU_;
static void obiettivoKm(int v) { ic.obKm = v; icSalva(); parti(M_KM, v * 100); }
static void obiettivoMin(int v) { ic.obMin = v; icSalva(); parti(M_TEMPO, v * 60); }
static void cadenzaVia(int v) { ic.cad = v; icSalva(); parti(M_CADENZA, v); }
static void menuVai(int i) {
  switch (i) {
    case 0: parti(M_LIBERA); break; case 1: va(P_MIE); break; case 2: mostra(pianoUscita(ic.piano), -1, true); break; case 3: va(P_PRONTI); break; case 4: va(P_MODIFICA, 0); modSess = -2; break;
    case 5: chiede({"Cadenza", ic.cad, 120, 210, 4, "passi al minuto", "Via!", cadenzaVia}); break; case 6: mostra(stretching(), -1, false, M_STRETCHING); break; case 7: if (nCorse) va(P_DIARIO); else nota("Ancora nessuna corsa"); break; case 8: va(P_TEL); break; case 9: va(P_LUCE); break; case 10: va(P_IMPOSTA); }
}
static void aloni(int cy, uint16_t c) {                  // due cerchi sottilissimi attorno al medaglione, sfumati nello sfondo
  const uint16_t* R = tabelle + LATO * LATO; for (int y = max(0, cy - 74); y < cy + 74; y++) for (int x = 46; x < 194; x++) { int r = R[(y - cy + 120) * LATO + x]; if (r < 55 * 64 || r > 70 * 64) continue; int d = abs(r - 57 * 64), k = 9; if (d > 96) { d = abs(r - 67 * 64); k = 4; } if (d < 96) { uint16_t& p = px[y * LATO + x]; p = swp(misto(swp(p), c, k * (96 - d) / 64)); } } }
static bool schedaGrande(const char* nome, const String& sotto, int ic_, Tinta t) {
  sfondoLuce({{120, 86, 150, t.a, 120}, {120, 250, 170, t.b, 46}}); int p = premuto(48, 40, 144, 170) ? 3 : 0; aloni(92, c565(t.b)); medaglione(120, 92, 48 - p, t, ic_);
  testo(nome, 120, 174, largo(nome, E28) < 222 ? E28 : F24, BIANCO); testo(sotto, 120, 203, F14, CIPRIA); freccia(14, 92, -1); freccia(226, 92, 1); return toccato(44, 44, 152, 172); }
static void menu_(int i) {
  const Voce& v = MENU_[i]; String s = v.sotto; if (i == 2) s = pianoUscita(ic.piano).nome; if (i == 7) s = nCorse ? virg(ic.totMetri / 1000.0f) + " km in tutto" : String("Qui le ritrovi tutte"); if (i == 10) s = String("Orologio di ") + NOME2;
  if (schedaGrande(v.nome, s, v.icona, v.t)) menuVai(i); puntini(nMenu, i); fpsU = 4;
}

// ---------------------------------------------------------------- elenchi: tre righe alte per pagina
static bool riga(int k, const String& nome, const String& valore, Tinta t, int ic_ = -1) {      // k = 0..2
  int y = 45 + k * 58; bool p = premuto(6, y - 2, 228, 56); sfumata(6, y, 228, 53, 20, BIANCO, BIANCO, p ? .2f : .09f); int x = 22; if (ic_ >= 0) { medaglione(34, y + 26, 18, t, ic_); x = 62; } else { sfumata(14, y + 13, 5, 27, 3, c565(t.a), c565(t.b)); x = 28; }
  int w = 222 - x - (valore.length() ? largo(valore, F18) + 8 : 0); if (largo(nome, F18) <= w) testo(nome, x, y + 26, F18, BIANCO, 0); else if (largo(nome, F14) <= w) testo(nome, x, y + 26, F14, BIANCO, 0); else testoBox(nome, x, y + 18, w, 2, F14, BIANCO, 0); if (valore.length()) testo(valore, 224, y + 26, F18, c565(t.b), 2);
  return toccato(4, y - 3, 232, 58); }
static void descrive(const Sessione& s, char* b, size_t n) { String r = s.giri > 1 ? String(s.giri) + " volte: " : String(); for (int i = 0; i < s.n && r.length() < 70; i++) { if (i) r += ", "; r += minusc(faseNome(s.f[i].tipo)) + " " + durata(s.f[i].sec); } strlcpy(b, r.c_str(), n); }
static Tinta tintaDi(const Sessione& s) { bool v = false; for (int i = 0; i < s.n; i++) v |= s.f[i].tipo == VELOCE; return FASI[s.n ? v ? VELOCE : CORRI : FERMATI]; }
static void mie_(int pg) {
  sfondoLuce({{30, 20, 180, 0xFF3F86, 70}, {220, 240, 170, 0xFF9AC4, 40}}); if (testa("Le mie sessioni")) return; int tot = nSess + (nSess < MAX_SESSIONI);
  for (int k = 0; k < 3 && pg * 3 + k < tot; k++) { int i = pg * 3 + k; if (i < nSess) { if (riga(k, sess[i].nome, durata(durataTotale(sess[i])), tintaDi(sess[i]))) { mostra(sess[i], i); return; } }
    else if (riga(k, "Nuova sessione", "+", TEMA_ORA)) { Sessione s = {"", 5, 2, 300, 300, {{CORRI, 0, 120}, {CAMMINA, 0, 60}}}; snprintf(s.nome, sizeof s.nome, "Sessione %d", nSess + 1); sess[nSess++] = s; sessSalva(); modSess = nSess - 1; va(P_MODIFICA); return; } }
  puntini((tot + 2) / 3, pg); fpsU = 4;
}
static void pronti_(int pg) {
  sfondoLuce({{30, 20, 180, 0xF0459A, 70}, {220, 240, 170, 0xFFA08C, 40}}); if (testa("Allenamenti")) return;
  for (int k = 0; k < 3 && pg * 3 + k < nPronti; k++) { const Sessione& s = PRONTI[pg * 3 + k]; if (riga(k, s.nome, s.n ? durata(durataTotale(s)) : String("?"), tintaDi(s))) { mostra(s.n ? s : fartlek(), -1); return; } }
  puntini((nPronti + 2) / 3, pg); fpsU = 4;
}
static void nastro(const Sessione& s, int y, int h) {    // la sessione a colpo d'occhio: ogni fase col suo colore, larga quanto dura
  uint32_t tot = max<uint32_t>(1, durataTotale(s)); int n = fasiTotali(s); float x = 14; const float W = 212;
  for (int i = 0; i < n; i++) { Fase f = faseNumero(s, i); float w = W * f.sec / tot; int alto = f.tipo == VELOCE ? h : f.tipo == CORRI ? h * 3 / 4 : h / 2; int x0 = lroundf(x), x1 = max(x0 + 1, (int)lroundf(x + w) - (n < 40)); sfumata(x0, y + h - alto, x1 - x0, alto, min(4, (x1 - x0) / 2), c565(FASI[f.tipo].b), c565(FASI[f.tipo].a)); x += w; } }
static void sceltaPianoFatta(int v) { ic.piano = v - 1; icSalva(); scelta = pianoUscita(ic.piano); }
static void dettaglio_() {
  bool sorpresa = !strcmp(scelta.nome, "Sorpresa"), st = sceltaModo == M_STRETCHING; Tinta t = st ? FASI[FERMATI] : tintaDi(scelta); sfondoLuce({{120, 60, 190, t.a, 88}, {120, 260, 170, t.b, 50}}); if (testa(sceltaPiano ? "Da zero a 5 km" : st ? "Per finire bene" : scelta.nome)) return;
  uint32_t d = durataTotale(scelta); testo(durata(d), 120, 70, E40, BIANCO); if (!sorpresa && !st) nastro(scelta, 98, 30);
  char b[96]; descrive(scelta, b, sizeof b); String s = sorpresa ? String("Cambi di passo che non ti aspetti. Tu ascolta l'orologio.") : st ? String("Dieci posizioni da trenta secondi, guidate.") : sceltaPiano ? String(scelta.nome) : String(b); testoBox(s, 14, sorpresa || st ? 112 : 146, 212, sorpresa || st ? 3 : 2, F14, CIPRIA, 1, 19);
  bool matita = !sorpresa && !st; if (pillola("Via!", matita ? 14 : 30, 184, matita ? 146 : 180, 50, t)) { parti(sceltaModo); return; }
  if (matita) { bool p = premuto(166, 176, 74, 64); sfumata(174, 184, 50, 50, 25, BIANCO, BIANCO, p ? .28f : .13f); if (sceltaPiano) simbolo(D_CALENDARIO, 199, 209, false); else simbolo(D_MATITA, 199, 209, false);
    if (toccato(166, 176, 74, 64)) { if (sceltaPiano) chiede({"Da quale uscita?", ic.piano + 1, 1, 27, 8, "", "Fatto", sceltaPianoFatta}); else { if (sceltaMia < 0) { if (nSess == MAX_SESSIONI) { nota("Hai già 12 sessioni"); return; } sess[nSess] = scelta; sceltaMia = nSess++; sessSalva(); nota("Copiata fra le tue"); } modSess = sceltaMia; va(P_MODIFICA); } } }
  fpsU = 4;
}
// ---- un numero solo, con due tasti enormi
static String valoreTesto(int v) { switch (val.tipo) { case 1: return v ? durata(v) : String("No"); case 2: return virg(v / 10.0f); case 5: return v ? String(v) : String("No"); case 8: return "S" + String((v - 1) / 3 + 1) + " · " + String((v - 1) % 3 + 1); default: return String(v); } }
static int passoVal(int v, int verso) { int p = 1; if (val.tipo == 1) p = v + (verso < 0 ? -1 : 0) < 30 ? 5 : v + (verso < 0 ? -1 : 0) < 180 ? 15 : v + (verso < 0 ? -1 : 0) < 600 ? 30 : 60; else if (val.tipo == 2) p = v >= 100 + (verso < 0) ? 5 : 1; else if (val.tipo == 5) p = 5; return constrain(v + verso * p, val.min, val.max); }
static bool piuMeno(int& v, int cy, Tinta t) {           // tenendo premuto accelera
  static uint32_t poi = 0; static int colpiV = 0; int prima = v; for (int k = -1; k < 2; k += 2) { int x = 120 + k * 84; bool p = premuto(k < 0 ? 0 : 156, cy - 46, 84, 92); int r = p ? 28 : 31; sfumata(x - r, cy - r, 2 * r, 2 * r, r, c565(t.a), c565(t.b), k < 0 ? .55f : 1); tela.fillSmoothRoundRect(x - 11, cy - 2, 23, 5, 2, k < 0 ? BIANCO : PRUNA); if (k > 0) tela.fillSmoothRoundRect(x - 2, cy - 11, 5, 23, 2, PRUNA);
    if (p) { fpsU = 40; if (dito.appena) { v = passoVal(v, k); poi = millis() + 480; colpiV = 0; vibra(14); suonoClic(); } else if ((int32_t)(millis() - poi) > 0) { v = passoVal(v, k); if (++colpiV > 12) v = passoVal(v, k); poi = millis() + 110; vibra(8); } } }
  dito.lungo = false; if (dito.tap && dito.y0 > cy - 46 && dito.y0 < cy + 46) dito.tap = false; return v != prima; }
static void valore_() {
  Tinta t = TEMA_ORA; sfondoLuce({{120, 100, 180, t.a, 84}, {120, 260, 150, t.b, 44}}); if (testa(val.titolo)) return; fpsU = 4; bool c = piuMeno(val.v, 104, t); String s = valoreTesto(val.v); testo(s, 120, 104, largo(s, E40) < 98 ? E40 : largo(s, E28) < 100 ? E28 : F18, BIANCO);
  testo(val.tipo == 2 ? "chilometri" : val.tipo == 3 ? "centimetri" : val.tipo == 5 ? "minuti" : val.sotto, 120, 158, F14, CIPRIA); if (c && val.tipo == 6) ic.luce = val.v; if (c && val.tipo == 7) { ic.vol = volume = val.v; muto = !val.v; suona(880, 160, .7f, TRIANGOLO); }
  if (pillola(val.tasto, 40, 184, 160, 50, t)) { auto f = val.fatto; int v = val.v; cima--; muove = -1; f(v); }
}
// ---- modifica di una sessione. Con modSess = -2 è la scelta dell'obiettivo
static void sesRis(int v) { sess[modSess].riscalda = v; sessSalva(); } static void sesDef(int v) { sess[modSess].defatica = v; sessSalva(); } static void sesGiri(int v) { sess[modSess].giri = v; sessSalva(); }
static int pagineMod() { return modSess < 0 ? 1 : (sess[modSess].n + 5 + 2) / 3; }
static void modifica_(int pg) {
  if (modSess == -2) { sfondoLuce({{120, 40, 190, 0x9A78FF, 90}, {120, 250, 160, 0xE3A8FF, 46}}); if (testa("Obiettivo")) return; fpsU = 4; for (int k = 0; k < 2; k++) { int y = 52 + k * 92; bool p = premuto(8, y - 4, 224, 90); sfumata(8, y, 224, 82, 26, BIANCO, BIANCO, p ? .2f : .09f); medaglione(52, y + 41, 28, k ? Tinta{0x36C9D8, 0x9DF0DC} : Tinta{0x9A78FF, 0xE3A8FF}, k ? D_BERSAGLIO : D_CRONO); testo(k ? "Distanza" : "Tempo", 94, y + 30, F24, BIANCO, 0); testo(k ? virg(ic.obKm / 10.0f) + " km" : String(ic.obMin) + " minuti", 94, y + 56, F14, CIPRIA, 0);
      if (toccato(6, y - 4, 228, 90)) { if (k) chiede({"Distanza", ic.obKm, 5, 420, 2, "", "Via!", obiettivoKm}); else chiede({"Tempo", ic.obMin, 5, 300, 5, "", "Via!", obiettivoMin}); return; } } return; }
  Sessione& s = sess[modSess]; Tinta t = TEMA_ORA; sfondoLuce({{210, 20, 180, t.a, 66}, {20, 240, 170, t.b, 40}}); if (testa(s.nome)) return; fpsU = 4; const int tot = s.n + 5; static uint32_t sicura = 0;
  for (int k = 0; k < 3 && pg * 3 + k < tot; k++) { int i = pg * 3 + k;
    if (i == 0) { if (riga(k, "Riscaldamento", s.riscalda ? durata(s.riscalda) : String("No"), FASI[RISCALDA])) { chiede({"Riscaldamento", s.riscalda, 0, 3600, 1, "minuti e secondi", "Fatto", sesRis}); return; } }
    else if (i <= s.n) { Fase f = s.f[i - 1]; if (riga(k, String(i) + ". " + faseNome(f.tipo), durata(f.sec), FASI[f.tipo])) { modFase = i - 1; va(P_FASE); return; } }
    else if (i == s.n + 1) { if (riga(k, "Aggiungi fase", "+", t)) { if (s.n == MAX_FASI) { nota("Bastano 16 fasi"); return; } s.f[s.n] = {uint8_t(s.n && s.f[s.n - 1].tipo == CORRI ? CAMMINA : CORRI), 0, 60}; modFase = s.n++; sessSalva(); va(P_FASE); return; } }
    else if (i == s.n + 2) { if (riga(k, "Ripeti", String(s.giri) + (s.giri == 1 ? " volta" : " volte"), t)) { chiede({"Quante volte?", s.giri, 1, 30, 0, "", "Fatto", sesGiri}); return; } }
    else if (i == s.n + 3) { if (riga(k, "Defaticamento", s.defatica ? durata(s.defatica) : String("No"), FASI[DEFATICA])) { chiede({"Defaticamento", s.defatica, 0, 3600, 1, "minuti e secondi", "Fatto", sesDef}); return; } }
    else if (riga(k, sicura && millis() - sicura < 3000 ? "Tocca ancora per eliminare" : "Elimina sessione", "", {0xFF3B4E, 0xFF8A8A})) { if (sicura && millis() - sicura < 3000) { sicura = 0; for (int q = modSess; q + 1 < nSess; q++) sess[q] = sess[q + 1]; nSess--; sessSalva(); al(P_MENU, 1); nota("Eliminata"); return; } sicura = millis(); } }
  puntini(pagineMod(), pg);
}
static void fase_() {
  Sessione& s = sess[modSess]; Fase& f = s.f[modFase]; Tinta t = FASI[f.tipo]; sfondoLuce({{120, 90, 180, t.a, 96}, {120, 260, 150, t.b, 50}}); if (testa("Fase " + String(modFase + 1))) return; fpsU = 4;
  bool p = premuto(20, 44, 200, 50); sfumata(30, 46, 180, 44, 22, c565(t.a), c565(t.b), p ? .8f : 1); testo(faseNome(f.tipo), 120, 68, F24, PRUNA); freccia(48, 68, -1, PRUNA); freccia(192, 68, 1, PRUNA); if (toccato(16, 40, 208, 56)) { f.tipo = (f.tipo + (dito.x0 < 90 ? 3 : 1)) % 4; salvaDopo = true; }
  val.tipo = 1; val.min = 5; val.max = 7200; int v = f.sec; if (piuMeno(v, 132, t)) { f.sec = v; salvaDopo = true; } String d = durata(v); testo(d, 120, 132, largo(d, E40) < 98 ? E40 : E28, BIANCO);
  if (pillola("Togli", 12, 186, 100, 48, t, false)) { if (s.n < 2) { nota("Almeno una fase"); return; } for (int q = modFase; q + 1 < s.n; q++) s.f[q] = s.f[q + 1]; s.n--; salvaDopo = true; indietro(); return; } if (pillola("Fatto", 128, 186, 100, 48, t)) indietro();
}
// ---------------------------------------------------------------- diario
static int vista1 = 0;
static void numeretto(int x, int y, const String& v, const char* n, uint16_t c = BIANCO) { testo(v, x, y, largo(v, E28) < 104 ? E28 : F18, c); testo(n, x, y + 24, F12, CIPRIA); }
static void diario_(int pg) {
  sfondoLuce({{30, 20, 180, 0x4FA8FF, 70}, {220, 240, 170, 0xA9DCFF, 36}}); if (testa("Le mie corse")) return; fpsU = 4;
  for (int k = 0; k < 3 && pg * 3 + k < nCorse; k++) { int i = nCorse - 1 - pg * 3 - k; auto& c = corse[i]; if (riga(k, quando(c.quando), c.metri ? virg(c.metri / 1000.0f) + " km" : durata(c.sec), c.modo == M_STRETCHING ? FASI[FERMATI] : FASI[CORRI])) { vista1 = i; va(P_DIARIO1); return; } }
  puntini(min(20, (nCorse + 2) / 3), pg);
}
static void kmFatti(int v) { kmCorreggi(vista1, v / 10.0f); nota("Ora stimo meglio"); }
static void diario1_() {
  auto& c = corse[vista1]; sfondoLuce({{120, 40, 190, 0x4FA8FF, 84}, {120, 260, 160, 0xA9DCFF, 40}}); if (testa(quando(c.quando, true))) return; fpsU = 4; testo(c.nome, 120, 52, F14, CIPRIA); numeretto(66, 84, durata(c.sec), "tempo"); numeretto(174, 84, c.metri ? virg(c.metri / 1000.0f, 2) : String("--"), "km stimati"); numeretto(66, 140, String(c.cad), "passi al minuto"); numeretto(174, 140, ritmo(c.metri, c.sec), "minuti al km");
  if (c.metri >= 100 && pillola("Correggi i km", 34, 186, 172, 48, {0x4FA8FF, 0xA9DCFF})) chiede({"Quanti erano?", max(1, (int)lroundf(c.metri / 100.0f)), 1, 600, 2, "", "Salva", kmFatti});
}
// ---------------------------------------------------------------- impostazioni
static void impLuce(int v) { ic.luce = v; icSalva(); } static void impVol(int v) { ic.vol = v; icSalva(); } static void impMeta(int v) { ic.meta = v; icSalva(); } static void impAcqua(int v) { ic.acqua = v; icSalva(); } static void impAlt(int v) { if (v != ic.altezza) { ic.altezza = v; ic.passoCorsa = ic.passoCammino = 0; } icSalva(); }
#define N_IMP 12
static void imposta_(int pg) {
  Tinta t = TEMA_ORA; sfondoLuce({{210, 20, 180, t.a, 60}, {20, 240, 170, t.b, 40}}); if (testa("Impostazioni")) return; fpsU = 4;
  for (int k = 0; k < 3; k++) { bool q; switch (pg * 3 + k) {
    case 0: if (riga(k, "Colore", TEMA[ic.tema], t)) { ic.tema = (ic.tema + 1) % 3; icSalva(); } break;
    case 1: if (riga(k, "Luce", String(ic.luce) + " di 5", t)) { chiede({"Luce", ic.luce, 1, 5, 6, "da 1 a 5", "Fatto", impLuce}); return; } break;
    case 2: if (riga(k, "Volume", ic.vol ? String(ic.vol) : String("Muto"), t)) { chiede({"Volume", ic.vol, 0, 10, 7, "0 = silenzio", "Fatto", impVol}); return; } break;
    case 3: if (riga(k, "Vibrazione", ic.vibra ? "Sì" : "No", t)) { ic.vibra = !ic.vibra; icSalva(); if (ic.vibra) vibraSchema("- -"); } break;
    case 4: if (riga(k, "Corse a settimana", String(ic.meta), t)) { chiede({"A settimana", ic.meta, 2, 7, 0, "un petalo per ogni corsa", "Fatto", impMeta}); return; } break;
    case 5: if (riga(k, "Altezza", String(ic.altezza), t)) { chiede({"Altezza", ic.altezza, 120, 210, 3, "", "Fatto", impAlt}); return; } break;
    case 6: if (riga(k, "Schermo in corsa", ic.sempre ? "Acceso" : "Col polso", t)) { ic.sempre = !ic.sempre; icSalva(); } break;
    case 7: if (riga(k, "Ricorda di bere", ic.acqua ? String(ic.acqua) + " min" : String("No"), t)) { chiede({"Bere ogni", ic.acqua, 0, 60, 5, "", "Fatto", impAcqua}); return; } break;
    case 8: if (riga(k, "Pausa da sola", ic.autoPausa ? "Sì" : "No", t)) { ic.autoPausa = !ic.autoPausa; icSalva(); } break;
    case 9: q = corseDaInviare(); if (riga(k, "Invia a casa", invioStato == -1 ? "…" : q ? "Ora" : "Fatto", t)) invioParte(); if (invioStato == -1) fpsU = 8; break;
    case 10: if (riga(k, String("Passa a ") + NOME, "", t)) { icSalva(); utenteCambia(0); } break;
    case 11: if (riga(k, "Spegni", "", t)) { va(P_SPEGNI); return; } break; } }
  puntini(N_IMP / 3, pg);
}
// ---------------------------------------------------------------- telefono
static void qr(const String& s, int y, int l) { tela.fillSmoothRoundRect(120 - l / 2 - 8, y - 8, l + 16, l + 16, 12, BIANCO); tela.qrcode(s, 120 - l / 2, y, l, 1); }
static void telefono_() {
  static int visti = -1; if (entra) { telefonoApre(); visti = -1; } telefonoPasso(); fpsU = 30; uso = millis(); static uint32_t da = 0; if (entra) da = millis(); int n = telefoni(); if (n) da = millis(); if (millis() - da > 300000) { aCasa(); return; }
  if (n != visti || dito.giu || dito.su || entra) { if (n && visti == 0) { vibraSchema(". ."); suoni({784, 1047}); } visti = n; Tinta t = {0x3CCFA8, 0xB4F2B6}; sfondoLuce({{120, 120, 190, t.a, 80}, {120, 260, 150, t.b, 40}}); if (testa(n ? "2. Apri la pagina" : "1. Inquadra")) return;
    if (n) { qr("http://192.168.4.1", 52, 132); testo("Se non si apre da sola, inquadra", 120, 212, F14, CIPRIA); testo("192.168.4.1", 120, 230, F12, VELO); } else { qr("WIFI:T:WPA;S:" + telefonoRete + ";P:" + telefonoChiave + ";;", 52, 132); testo(telefonoRete, 120, 212, F14, BIANCO); testo("password " + telefonoChiave, 120, 230, F12, CIPRIA); } }
}
static bool lucePiena_ = false;
static void luce_() {                                     // rosso lampeggiante per farsi vedere, bianco per vedere: si cambia toccando ovunque
  static int m = 0; if (entra) m = 0; uso = millis(); lucePiena_ = true; fpsU = 20; uint32_t f = millis() % 900; bool on = m != 0 || f < 90 || (f > 180 && f < 270); tela.fillScreen(m == 1 ? BIANCO : on ? rgb(255, 0, 0) : rgb(40, 0, 0)); if (millis() - entrataDa < 2500) testo("Tocca per cambiare", 120, 214, F14, m == 1 ? PRUNA : BIANCO); if (toccato(0, 0, 240, 240)) m = (m + 1) % 3; }

// ---------------------------------------------------------------- in corsa
static uint32_t ondaDa = 0; static uint8_t ondaTipo = 0; static String ondaTesto, ondaSotto; static int facciaCorsa = 0; static bool mancaPoco = false;
static void onda(uint8_t tipo, const String& t, const String& s) { ondaTipo = tipo; ondaTesto = t; ondaSotto = s; ondaDa = millis(); }
static esp_timer_handle_t battito = nullptr;
static void metronomo(bool si) { if (!battito) { esp_timer_create_args_t a = {}; a.callback = [](void*) { static bool f = false; f = !f; suona(f ? 1320 : 990, 35, .8f, TRIANGOLO); }; a.name = "ritmo"; esp_timer_create(&a, &battito); } esp_timer_stop(battito); if (si && C.modo == M_CADENZA) esp_timer_start_periodic(battito, 60000000ULL / max<uint32_t>(60, C.obiettivo)); }
static String faseTitolo(int i) { return C.modo == M_STRETCHING ? String(ESERCIZI[min(i, 9)]) : String(faseNome(faseNumero(C.s, i).tipo)); }
static void conto_() {
  const int M = 800; if (entra || !contoDa) { contoDa = millis(); setCpuFrequencyMhz(240); } uint32_t e = millis() - contoDa; int n = 3 - e / M; fpsU = 60; uso = millis(); Tinta t = TEMA_ORA; static int detto = 9; if (entra) detto = 9;
  if (n <= 0) { corsaParte(parteModo, parteModo == M_SESSIONE || parteModo == M_STRETCHING ? &scelta : nullptr, parteOb, sceltaPiano && parteModo == M_SESSIONE); facciaCorsa = 0; cima = 0; pila[++cima] = {P_CORSA, 0}; muove = 0; entra = true; uint8_t tipo = parteModo == M_SESSIONE || parteModo == M_STRETCHING ? faseNumero(C.s, 0).tipo : (uint8_t)CORRI; segnale(tipo); onda(tipo, parteModo == M_SESSIONE || parteModo == M_STRETCHING ? faseTitolo(0) : String("Vai!"), ""); metronomo(true); return; }
  if (n != detto) { detto = n; suona(660, 120, .7f, TRIANGOLO); if (ic.vibra) vibra(50); } float k = (e % M) / (float)M, q = 1 - (1 - k) * (1 - k); sfondoLuce({{120, 120, 170, t.a, 110}, {120, 120, 60, t.b, 60}}); for (int i = 0; i < 2; i++) { float r = 62 + q * (44 + i * 14); anello(120, 120, r, r + 3 - i, 0, 360, mischia(c565(t.b), PRUNA, .25f + q * .75f), mischia(c565(t.a), PRUNA, .25f + q * .75f)); } testo(String(n), 120, 120, E130, mischia(BIANCO, c565(t.b), k * .5f)); if (dito.tap) { dito.tap = false; indietro(); } }
static void anelloCorsa(float k, Tinta t) { anello(120, 120, 108, 117, 0, 360, OMBRA, OMBRA); k = constrain(k, 0.0f, 1.0f); if (k > .003f) { anello(120, 120, 108, 117, 0, k * 359.8f, c565(t.a), c565(t.b)); float g = k * 6.2832f; cerchio(120 + sinf(g) * 112.5f, 120 - cosf(g) * 112.5f, 7.5f, BIANCO); } }
static void corsa_() {
  if (!C.viva) { aCasa(); return; }
  const uint32_t a = corsaAttiva(); const bool fasi = C.modo == M_SESSIONE || C.modo == M_STRETCHING; fpsU = 2; uint32_t on = ondaDa ? millis() - ondaDa : 99999; uint8_t tipo = fasi && C.fase < fasiTotali(C.s) ? faseNumero(C.s, C.fase).tipo : (uint8_t)CORRI; Tinta t = C.modo == M_CADENZA ? Tinta{0x36C9D8, 0x9DF0DC} : C.modo == M_LIBERA ? TEMA_ORA : fasi ? FASI[tipo] : Tinta{0x9A78FF, 0xE3A8FF};
  sfondoLuce({{120, 40, 170, t.a, 88}, {120, 230, 150, t.b, 40}}); String kmS = virg(C.metri / 1000, C.metri < 9995 ? 2 : 1);
  if (facciaCorsa == 1) { numeretto(66, 56, durata(a), "tempo"); numeretto(174, 56, kmS, "km stimati"); numeretto(66, 122, cadenza ? String(cadenza) : String("--"), "passi al minuto"); numeretto(174, 122, ritmo(C.metri, a), "minuti al km"); struct tm q = adesso(); char b[8]; strftime(b, sizeof b, "%H:%M", &q); numeretto(66, 188, b, "ora"); numeretto(174, 188, String(energia.percento) + "%", "batteria"); }
  else if (fasi && C.fase < fasiTotali(C.s)) { uint32_t r = faseResta(), d = faseNumero(C.s, C.fase).sec; anelloCorsa(1 - r / (float)max<uint32_t>(1, d), t); String n = faseTitolo(C.fase); if (largo(n, F24) < 172) testo(n, 120, 58, F24, c565(t.b)); else testoBox(n, 44, 48, 152, 2, F18, c565(t.b), 1, 22); String v = durata(r); testo(v, 120, 114, largo(v, M80) < 200 ? M80 : M54, BIANCO);
    testo(C.fase + 1 < fasiTotali(C.s) ? "poi " + (C.modo == M_STRETCHING ? minusc(faseTitolo(C.fase + 1)) : minusc(faseTitolo(C.fase + 1)) + " " + durata(faseNumero(C.s, C.fase + 1).sec)) : String("ultima fase"), 120, 166, largo("poi " + faseTitolo(C.fase + 1) + " 00:00", F18) < 172 ? F18 : F14, BIANCO); testo(String(C.fase + 1) + " di " + String(fasiTotali(C.s)) + "  ·  " + durata(a), 120, 192, F14, CIPRIA); }
  else if (C.modo == M_CADENZA) { int e = cadenza - (int)C.obiettivo; bool ok = cadenza && abs(e) <= 5; anello(120, 120, 108, 117, 220, 500, OMBRA, OMBRA); if (cadenza) { float g = constrain(e / 30.0f, -1.0f, 1.0f) * 140; anello(120, 120, 108, 117, 360 - 25, 360 + 25, c565(t.a), c565(t.b)); float q = g * DEG_TO_RAD; cerchio(120 + sinf(q) * 112.5f, 120 - cosf(q) * 112.5f, 9, ok ? BIANCO : AMBRA); } testo(!cadenza ? "Parti pure" : ok ? "Perfetta" : e < 0 ? "Passi più rapidi" : "Più tranquilla", 120, 60, F18, c565(t.b)); testo(cadenza ? String(cadenza) : String("--"), 120, 114, M80, BIANCO); testo("obiettivo " + String(C.obiettivo), 120, 162, F18, CIPRIA); testo(durata(a) + "  ·  " + kmS + " km", 120, 190, F14, CIPRIA); }
  else { float k = C.modo == M_TEMPO ? a / (float)C.obiettivo : C.modo == M_KM ? C.metri / C.obiettivo : fmodf(C.metri, 1000) / 1000; anelloCorsa(k, t); testo(C.modo == M_LIBERA ? "Corsa libera" : C.modo == M_TEMPO ? "Obiettivo " + durata(C.obiettivo) : "Obiettivo " + virg(C.obiettivo / 1000.0f) + " km", 120, 60, F18, c565(t.b)); String v = C.modo == M_KM ? kmS : durata(C.modo == M_TEMPO && a < C.obiettivo ? C.obiettivo - a : a); testo(v, 120, 114, largo(v, M80) < 200 ? M80 : M54, BIANCO); testo(C.modo == M_KM ? durata(a) : kmS + " km", 120, 162, F24, BIANCO); testo(cadenza ? String(cadenza) + " passi al minuto" : String("tasto = pausa"), 120, 190, F14, CIPRIA); }
  if (on < 2300) {                                       // il cambio di fase riempie lo schermo: si vede con la coda dell'occhio
    fpsU = 60; float k = min(1.0f, on / 420.0f), u = on > 1950 ? (on - 1950) / 350.0f : 0; k = 1 - (1 - k) * (1 - k) * (1 - k); Tinta q = FASI[ondaTipo]; float r = 172 * k * (1 - u * u); const uint16_t* R = tabelle + LATO * LATO; const int lim = r * 64;
    int A[3] = {int(q.b >> 16), int(q.b >> 8 & 255), int(q.b & 255)}, D[3] = {int(q.a >> 16) - A[0], int(q.a >> 8 & 255) - A[1], int(q.a & 255) - A[2]};
    dueMani([&](int da, int a) { uint16_t riga[LATO], rr[LATO]; for (int y = da; y < a; y++) { memcpy(riga, px + y * LATO, sizeof riga); memcpy(rr, R + y * LATO, sizeof rr); for (int x = 0; x < LATO; x++) if (rr[x] < lim) { int d = rr[x] >> 3, t = BAYER[(y & 3) << 2 | (x & 3)]; uint16_t c = rgb(min(255, A[0] + (D[0] * d >> 11) + (t >> 1)), min(255, A[1] + (D[1] * d >> 11) + (t >> 2)), min(255, A[2] + (D[2] * d >> 11) + (t >> 1))); int k = (lim - rr[x]) >> 1; riga[x] = swp(k >= 32 ? c : misto(swp(riga[x]), c, k)); } memcpy(px + y * LATO, riga, sizeof riga); } });
    if (r > 105) { if (largo(ondaTesto, E40) < 226) testo(ondaTesto, 120, ondaSotto.length() ? 106 : 120, E40, PRUNA); else testoBox(ondaTesto, 10, 100, 220, 2, E28, PRUNA, 1, 34); testo(ondaSotto, 120, 148, F24, PRUNA); } }
  if (dito.tap) { dito.tap = false; vibra(15); facciaCorsa ^= 1; } if (dito.swipe) { facciaCorsa ^= 1; dito.swipe = 0; }
}
static int petaloNuovo = -1; static bool salvata = false;
static void finisci() { metronomo(false); corsaPausa(true); cima = 1; pila[1] = {P_FINE, 0}; muove = 2; }
static void pausa_() {
  Tinta t = TEMA_ORA; sfondoLuce({{120, 60, 190, t.a, 84}, {120, 250, 170, t.b, 46}}); fpsU = 2; testo(C.daSola ? "Ti aspetto" : "In pausa", 120, 24, F18, CIPRIA); testo(durata(corsaAttiva()), 120, 62, E40, BIANCO); testo(virg(C.metri / 1000, 2) + " km", 120, 94, F18, CIPRIA);
  if (pillola("Riprendi", 14, 112, 212, 62, t)) { corsaPausa(false); metronomo(true); indietro(); return; } bool f = C.modo == M_SESSIONE || C.modo == M_STRETCHING; if (f && pillola("Salta", 14, 184, 100, 50, t, false)) { corsaSalta(); corsaPausa(false); indietro(); if (C.fase < fasiTotali(C.s)) { segnale(faseNumero(C.s, C.fase).tipo); onda(faseNumero(C.s, C.fase).tipo, faseTitolo(C.fase), ""); } return; }
  if (pillola("Fine", f ? 126 : 50, 184, f ? 100 : 140, 50, t, false)) finisci();
}
static const char* const BRAVA[] = {"Bravissima!", "Che forza!", "Fantastica!", "Splendida!", "Grande!"};
static void fine_() {
  static uint32_t da = 0; static int f0 = 0, lode = 0; if (entra) { da = millis(); f0 = corseSettimana(); lode = esp_random() % 5; if (corsaAttiva() >= 60) { suoni({523, 659, 784, 1047, 1319}, 120); if (ic.vibra) vibraSchema("- - -"); } }
  uint32_t e = millis() - da; Tinta t = TEMA_ORA; bool breve = corsaAttiva() < 60; sfondoLuce({{120, 70, 190, t.a, 100}, {120, 250, 170, t.b, 56}}); fpsU = e < 4500 ? 40 : 2;
  if (breve) { testo("Era solo un assaggio", 120, 70, F18, BIANCO); testo("Sotto il minuto non la salvo", 120, 100, F14, CIPRIA); }
  else if (e < 2600 && C.modo != M_STRETCHING) { int n = constrain((int)ic.meta, 2, 7); float k = constrain((e - 500.0f) / 900, 0.0f, 1.0f); k = k * k * (3 - 2 * k); fiore(n, min(f0 + 1, n), 1, e > 1400 ? (e - 1400) / 1200.0f : -1, f0 < n ? k : 1); testo(BRAVA[lode], 120, 112, F24, BIANCO); testo(f0 + 1 >= n ? "settimana completa" : String(f0 + 1) + " di " + n, 120, 140, F14, c565(t.b)); if (dito.tap) { da -= 2600; dito.tap = false; } return; }
  else { testo(BRAVA[lode], 120, 26, E28, BIANCO); numeretto(66, 72, durata(corsaAttiva()), "tempo"); numeretto(174, 72, C.modo == M_STRETCHING ? String("--") : virg(C.metri / 1000, 2), "km stimati"); numeretto(66, 130, String(C.passi * 60 / max<uint32_t>(1, corsaAttiva())), "passi al minuto"); numeretto(174, 130, ritmo(C.metri, corsaAttiva()), "minuti al km"); }
  if (!C.completa && pillola("Riprendi", 10, 182, 108, 50, t, false)) { corsaPausa(false); metronomo(true); cima = 1; pila[1] = {P_CORSA, 0}; muove = -1; return; }
  if (pillola(breve ? "Chiudi" : "Salva", C.completa ? 40 : 124, 182, C.completa ? 160 : 106, 50, t)) { salvata = corsaSalva(); aCasa(); if (salvata) { nota("Salvata"); } }
}
static void spegni_() {
  Tinta t = TEMA_ORA; sfondoLuce({{120, 60, 190, t.a, 80}, {120, 250, 160, t.b, 40}}); fpsU = 4; testo(String("Ciao, ") + NOME2, 120, 26, E28, BIANCO); if (pillola("Spegni", 20, 56, 200, 52, t)) { corsaSalva(); icSalva(); if (salvaDopo) sessSalva(); spegniTutto(); delay(1500); } if (pillola("Riavvia", 20, 118, 200, 52, t, false)) { luminosita(0); utenteChiedi(); } if (pillola("Annulla", 20, 180, 200, 52, t, false)) indietro(); }

// ---------------------------------------------------------------- motore delle pagine
static int pagine(Posto& q) { switch (q.p) { case P_MENU: return nMenu; case P_MIE: return (nSess + (nSess < MAX_SESSIONI) + 2) / 3; case P_PRONTI: return (nPronti + 2) / 3; case P_MODIFICA: return pagineMod(); case P_DIARIO: return max(1, (nCorse + 2) / 3); case P_IMPOSTA: return N_IMP / 3; default: return 1; } }
static void disegna(Posto q) {
  tela.clearClipRect(); lucePiena_ = false;
  switch (q.p) { case P_CASA: casa_(true); break; case P_MENU: menu_(q.i); break; case P_MIE: mie_(q.i); break; case P_PRONTI: pronti_(q.i); break; case P_DETT: dettaglio_(); break; case P_VALORE: valore_(); break; case P_MODIFICA: modifica_(q.i); break; case P_FASE: fase_(); break;
    case P_DIARIO: diario_(q.i); break; case P_DIARIO1: diario1_(); break; case P_IMPOSTA: imposta_(q.i); break; case P_TEL: telefono_(); break; case P_LUCE: luce_(); break; case P_CONTO: conto_(); break; case P_CORSA: corsa_(); break; case P_PAUSA: pausa_(); break; case P_FINE: fine_(); break; case P_SPEGNI: spegni_(); break; }
}
static bool conservata = false;
static void muta() { dito.tap = dito.appena = dito.su = dito.giu = false; dito.swipe = 0; }      // si disegna senza che la pagina senta il dito
static uint32_t disegnati = 0; static uint32_t scattiN = 0, scattiMs = 0, scattoMax = 0;      // quanto è fluido: lo dice "stato"
static void spinge(int d, int verso) { static uint32_t p = 0; schermo.startWrite(); vecchia.pushSprite(d, 0); tela.pushSprite(d + 240 * verso, 0); schermo.endWrite(); uint32_t n = millis(); if (n - p < 200) { scattiN++; scattiMs += n - p; scattoMax = max(scattoMax, n - p); } p = n; }
static void corre(float da, float a, int verso, int ms) { uint32_t t = millis(); for (float k = 0; k < 1;) { k = min(1.0f, (millis() - t) / (float)ms); float q = 1 - (1 - k) * (1 - k) * (1 - k); spinge(lroundf(da + (a - da) * q), verso); } }
struct Pronta { Posto q; uint16_t* b; uint32_t da; }; static Pronta pronte[2];      // le due pagine accanto, disegnate mentre nessuno tocca
static bool haPronta(Posto q) { for (auto& p : pronte) if (p.da && p.q.p == q.p && p.q.i == q.i && millis() - p.da < 20000) return true; return false; }
static void scordaPronte() { for (auto& p : pronte) p.da = 0; }
static void prende(Posto q) { for (auto& p : pronte) if (p.da && p.q.p == q.p && p.q.i == q.i && millis() - p.da < 20000) { memcpy(px, p.b, LATO * LATO * 2); return; } muta(); disegna(q); }
static bool prepara() {                                  // una per volta, per restare pronti al dito
  Posto q = pila[cima]; int n = pagine(q); if (n < 2) return false; for (int v = 0; v < 2; v++) { Posto a = {q.p, (q.i + (v ? n - 1 : 1)) % n}; if (haPronta(a)) continue; Pronta* p = &pronte[0]; Posto altro = {q.p, (q.i + (v ? 1 : n - 1)) % n}; if (p->da && p->q.p == altro.p && p->q.i == altro.i && n > 2) p = &pronte[1];
    if (!p->b) p->b = (uint16_t*)ps_malloc(LATO * LATO * 2); if (!p->b) return false; if (getCpuFrequencyMhz() != 240) setCpuFrequencyMhz(240); memcpy(vecchia.getBuffer(), px, LATO * LATO * 2); Dito d = dito; int f = fpsU; muta(); disegna(a); dito = d; fpsU = f; memcpy(p->b, px, LATO * LATO * 2); memcpy(px, vecchia.getBuffer(), LATO * LATO * 2); p->q = a; p->da = millis(); return true; } return false; }
static void cambiaPagina(int verso) { Posto& q = pila[cima]; int n = pagine(q); if (n < 2) return; memcpy(vecchia.getBuffer(), px, LATO * LATO * 2); q.i = (q.i + verso + n) % n; prende(q); corre(0, -240 * verso, verso, 260); }
static void trascina() {                                 // la pagina accanto si disegna una volta, poi le due immagini seguono il dito
  Posto& q = pila[cima]; const int n = pagine(q); int verso = dito.x < dito.x0 ? 1 : -1, x0 = dito.x0, x = dito.x; uint32_t da = dito.da; Posto altra = {q.p, (q.i + verso + n) % n}; memcpy(vecchia.getBuffer(), px, LATO * LATO * 2); Dito tieniD = dito; prende(altra); dito = tieniD; vibra(8); float d = 0;
  while (dito.giu) { leggiDito(); x = dito.x; float vuole = verso > 0 ? constrain(x - x0, -240, 0) : constrain(x - x0, 0, 240); d += (vuole - d) * .55f; spinge(lroundf(d), verso); esp_task_wdt_reset(); }
  int tot = x - x0; uint32_t ms = millis() - da; bool va_ = tot * verso < 0 && (abs(tot) > 70 || (ms < 450 && abs(tot) > 26)); corre(d, va_ ? -240 * verso : 0, verso, va_ ? 210 : 170); if (va_) q.i = altra.i; else memcpy(px, vecchia.getBuffer(), LATO * LATO * 2); muta(); uso = millis(); vibra(8); }
static void scritte() { if (!scrittaDa) return; uint32_t e = millis() - scrittaDa; if (e > 2000) { scrittaDa = 0; return; } fpsU = max(fpsU, 30); float k = min(1.0f, e / 200.0f); int w = min(228, largo(scritta, F18) + 36), y = 250 - 60 * (1 - (1 - k) * (1 - k)); sfumata(120 - w / 2, y, w, 40, 20, c565(TEMA_ORA.a), c565(TEMA_ORA.b)); testo(scritta, 120, y + 20, F18, PRUNA); }

// ---------------------------------------------------------------- luce, tasto, sonno
static void accendi_() { if (acceso_) return; setCpuFrequencyMhz(240); acceso_ = true; toccoVigile(true); schermo.wakeup(); entrataDa = uso = millis(); entra = true; muta(); leggiEnergia(); }
static void spegni__() { if (!acceso_) return; acceso_ = false; toccoVigile(false); luminosita(luceOra = 0); schermo.sleep(); icSalva(); if (salvaDopo) { sessSalva(); salvaDopo = false; } setCpuFrequencyMhz(80); }
static void lume(bool riposo) { static const int P[] = {500, 640, 780, 900, 1000}; float v = lucePiena_ ? 1 : luceDi(P[constrain((int)ic.luce, 1, 5) - 1]); if (!lucePiena_) { if (notteU()) v = min(v, .10f); if (riposo) v = energia.usb && !C.viva ? .02f : max(.03f, v * .4f); } if (!acceso_) v = 0; if (v != luceOra) { luceOra = fabsf(v - luceOra) < v * .04f ? v : luceOra + (v - luceOra) * .3f; luminosita(luceOra); } }
static bool versoDiMe() { float x = 0, y = 0, z = 0; for (int i = 0; i < 6; i++) { leggiMoto(); x += moto.x / 6; y += moto.y / 6; z += moto.z / 6; delay(22); } moto.x = x; moto.y = y; moto.z = z; moto.forza = sqrtf(x * x + y * y + z * z); return alzato(); }      // correndo il braccio balla: vale la media
static void eventi_(uint32_t ev) {
  if (!ev) return; auto sveglia = [] { accendi_(); uso = millis(); }; const bool inC = pila[cima].p == P_CORSA;
  if (ev & EV_FINE) { sveglia(); finisci(); return; }
  Serial.printf("evento %lu a %lu s, schermo %d\n", (unsigned long)ev, (unsigned long)corsaAttiva(), acceso_);
  if (ev & EV_FASE) { sveglia(); uint8_t t = faseNumero(C.s, C.fase).tipo; segnale(t); onda(t, faseTitolo(C.fase), durata(faseNumero(C.s, C.fase).sec)); facciaCorsa = 0; }
  else if (ev & EV_CONTO) { suona(880, 90, .7f, TRIANGOLO); if (ic.vibra) vibra(45); }
  else if (ev & EV_TRAGUARDO) { sveglia(); suoni({523, 659, 784, 1047}, 120); if (ic.vibra) vibraSchema("- - -"); onda(VELOCE, "Traguardo!", C.modo == M_KM ? virg(C.obiettivo / 1000.0f) + " km" : durata(C.obiettivo)); }
  else if (ev & EV_META) { sveglia(); suoni({784, 784, 1047}); if (ic.vibra) vibraSchema("-- --"); onda(FERMATI, "Sei a metà", "torna indietro"); }
  else if (ev & EV_KM) { sveglia(); suoni({1047, 1319}); if (ic.vibra) vibraSchema(".."); int k = C.metri / 1000; onda(CORRI, String(k) + " km", durata(corsaAttiva())); }
  else if (ev & EV_ACQUA) { sveglia(); suoni({988, 784, 988}, 90); if (ic.vibra) vibraSchema(". . ."); onda(DEFATICA, "Bevi", "un sorso"); }
  else if (ev & (EV_LENTA | EV_RAPIDA)) { if (ic.vibra) vibraSchema(ev & EV_LENTA ? "..." : "-"); }
  if (ev & EV_FERMA && inC) { sveglia(); va(P_PAUSA, 0, 2); } if (ev & EV_RIPARTE && pila[cima].p == P_PAUSA) { sveglia(); vibra(60); indietro(); }
}
static void tastoGiu() {
  uso = millis(); vibra(15); Pag p = pila[cima].p;
  if (p == P_CORSA) { corsaPausa(true); metronomo(false); va(P_PAUSA, 0, 2); } else if (p == P_PAUSA) { corsaPausa(false); metronomo(true); indietro(); } else if (p == P_FINE) { salvata = corsaSalva(); aCasa(); nota(salvata ? "Salvata" : "Non salvata"); } else if (p == P_CASA) va(P_MENU); else if (p == P_CONTO) indietro(); else aCasa(); }
RTC_DATA_ATTR static bool senzaCavo = false; RTC_DATA_ATTR static uint16_t attesa = 600;
static void cavoCorsa() {                                 // prove dal cavo: stessi nomi dei comandi dell'altro utente
  static String r; while (Serial.available()) { char c = Serial.read(); if (c != '\n') { if (r.length() < 200) r += c; continue; } int a, b, d, e; uso = millis(); extern void ditoFinto(bool, int, int);
    if (r == "foto") { Serial.printf("FOTO\n"); Serial.write((uint8_t*)px, LATO * LATO * 2); } else if (sscanf(r.c_str(), "tap %d %d", &a, &b) == 2) { accendi_(); ditoFinto(true, a, b); leggiDito(); ditoFinto(false, a, b); } else if (sscanf(r.c_str(), "premi %d %d", &a, &b) == 2) { accendi_(); ditoFinto(true, a, b); } else if (r == "lascia") ditoFinto(false, dito.x, dito.y);
    else if (sscanf(r.c_str(), "pagina %d %d", &a, &b) == 2) { accendi_(); cambiaPagina(b); } else if (sscanf(r.c_str(), "va %d %d", &a, &b) == 2) { accendi_(); al((Pag)constrain(a, 0, (int)P_SPEGNI), b); } else if (sscanf(r.c_str(), "menu %d", &a) == 1) { accendi_(); al(P_MENU, a); menuVai(a); }
    else if (r == "tasto") { if (!acceso_) accendi_(); else tastoGiu(); } else if (r == "tenuto") tastoTenuto = true; else if (sscanf(r.c_str(), "utente %d", &a) == 1) utenteCambia(a); else if (r == "scelta") utenteChiedi(); else if (sscanf(r.c_str(), "avanti %d", &a) == 1) salto += a; else if (sscanf(r.c_str(), "passi %d", &a) == 1) passiFinti += a; else if (r == "prova") corsaProva(); else if (r == "retecasa") { WiFi.mode(WIFI_AP_STA); WiFi.begin(WIFI_NOME, WIFI_CHIAVE); WiFi.setSleep(false); for (int i = 0; i < 80 && WiFi.status() != WL_CONNECTED; i++) delay(100); Serial.println("pagina: http://" + WiFi.localIP().toString()); }      // la pagina del telefono anche in casa, finché resta aperta: per provarla dal PC
    else if (sscanf(r.c_str(), "nocavo %d", &a) == 1) { senzaCavo = true; attesa = constrain(a, 10, 600); }      // si comporta come staccato dal cavo, fino al riavvio: per provare il sonno
    else if (r == "azzera") { Preferences p; p.begin("corsa"); p.clear(); p.end(); memset(&C, 0, sizeof C); ESP.restart(); } else if (sscanf(r.c_str(), "tema %d", &a) == 1) ic.tema = constrain(a, 0, 2); else if (r == "invia") invioParte();
    else if (r == "fps") { static uint32_t n = 0, t = 0; Serial.printf("%.1f disegni al secondo\n", (disegnati - n) * 1000.0f / max<uint32_t>(1, millis() - t)); n = disegnati; t = millis(); }
    else if (r == "tempi") { uint32_t t[6]; tenutoChiave = 0; auto S = [] { sfondoLuce({{40, 30, 190, 0xFF6B7A, 92}, {215, 225, 200, 0xFFB48A, 70}}); }; t[0] = micros(); S(); t[1] = micros(); S(); t[2] = micros(); fiore(4, 2, 1, .4f); t[3] = micros(); testo("12:34", 120, 104, E72, BIANCO); testo("mercoledì", 120, 60, F14, BIANCO); t[4] = micros(); pillola("Via!", 14, 184, 146, 50, TEMA_ORA); t[5] = micros(); Serial.printf("sfondo %lu, copia %lu, fiore %lu, testo %lu, pillola %lu us\n", t[1] - t[0], t[2] - t[1], t[3] - t[2], t[4] - t[3], t[5] - t[4]); }
    else if (sscanf(r.c_str(), "finte %d", &a) == 1) { nCorse = 0; for (int i = 0; i < a && i < MAX_CORSE; i++) { Registro& c = corse[nCorse++]; memset(&c, 0, sizeof c); strcpy(c.nome, i % 3 ? "La mia sessione" : "Corsa libera"); c.quando = time(nullptr) - (a - 1 - i) * 172800; c.sec = 1700 + i * 60 + i * 397 % 300; c.metri = c.sec * (2.32f + i * .02f); c.cad = 156 + i * 7 % 11; c.passi = c.sec * c.cad / 60; c.modo = i % 3 ? M_SESSIONE : M_LIBERA; c.secCorsa = c.sec * .7f; ic.totMetri = i ? ic.totMetri + c.metri : c.metri; ic.totCorse = i + 1; } }      // solo in memoria, per le schermate
    else if (r == "spento") spegni__();
    else if (r == "versione") Serial.printf("versione: %s %s, acceso da %lu s\n", __DATE__, __TIME__, millis() / 1000); else if (r == "mA") { float s = 0; int n = 0; for (uint32_t t = millis(); millis() - t < 1500; n++) { s += consumo(); delay(40); } Serial.printf("consumo %.1f mA\n", s / n); }
    else if (r == "fluido") { for (int i = 0; i < 6; i++) cambiaPagina(1); Serial.printf("scorrimento: %.1f immagini al secondo, la più lenta %u ms\n", scattiMs ? scattiN * 1000.0f / scattiMs : 0, scattoMax); scattiN = scattiMs = scattoMax = 0; uint32_t t = micros(); tenutoChiave = 0; disegna(pila[cima]); uint32_t u = micros(); disegna(pila[cima]); Serial.printf("pagina nuova %lu ms, ridisegno %lu ms\n", (u - t) / 1000, (micros() - u) / 1000); }
    else if (r == "stato") Serial.printf("%s | corsa | pagina %d.%d | batt %d%% %.3fV usb %d | RAM %u min %u blocco %u PSRAM %u pila %u | corsa viva %d pausa %d fase %d attiva %lu passi %lu metri %.0f cadenza %d | corse %d inviate %lu/%lu invio %d | schermo %d luce %u tocco %d\n", hwEsito.c_str(), pila[cima].p, pila[cima].i, energia.percento, energia.volt, energia.usb, ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap(), ESP.getFreePsram(), uxTaskGetStackHighWaterMark(nullptr), C.viva, C.pausa, C.fase, (unsigned long)corsaAttiva(), (unsigned long)C.passi, C.metri, cadenza, nCorse, (unsigned long)ic.inviate, (unsigned long)ic.totCorse, invioStato, acceso_, ledcRead(7), toccoVivo());
    r = ""; }
}
RTC_DATA_ATTR static uint8_t tentativi = 0;              // dopo una corsa: un tentativo di pochi secondi ogni 10 minuti, per 6 ore; poi aspetta il cavo
static void aNanna() { icSalva(); rtcDaOra(); bool da = corseDaInviare() && tentativi < 36; sonnoProfondo(da ? attesa : 43200, 0, !notteU(), false, time(nullptr)); }
void corsaInizia(int perche) {
  corsaCarica(); passiFermi = true; ditoLargo = 26; ditoLungo = 1100; volume = ic.vol; muto = !ic.vol; bool ripresa = corsaRiprendi(); Serial.printf("pronta in %lu ms, motivo %d%s\n", millis(), perche, ripresa ? ", corsa ripresa" : "");
  if (senzaCavo) energia.usb = false;
  if (perche == S_ORA || perche == S_FISCHIO) { acceso_ = false; schermo.sleep(); if (corseDaInviare() && tentativi < 36) { tentativi++; setCpuFrequencyMhz(160); invioCasa(5); } if (!energia.usb) aNanna(); }      // non torna
  if (ripresa) { pila[1] = {C.completa ? P_FINE : C.pausa ? P_PAUSA : P_CORSA, 0}; cima = 1; if (!C.pausa) metronomo(true); }
  if (acceso_) toccoVigile(true); entrataDa = uso = millis(); esp_task_wdt_init(20, true);
}
void corsaCiclo() {
  static uint32_t en = 0, prossimo = 0; cavoCorsa(); ora_ms = millis();
  if (ora_ms - en > (acceso_ ? 3000 : 15000)) { en = ora_ms; leggiEnergia(); if (!energia.usb && energia.c_e && energia.volt > 2.5f && energia.volt < 3.25f) { corsaSalva(); icSalva(); accendi_(); tela.fillScreen(0); testo("Batteria scarica", 120, 120, F24, BIANCO); tela.pushSprite(0, 0); luminosita(.2f); delay(1500); spegniTutto(); } }
  if (senzaCavo) energia.usb = false;
  { static bool usb = energia.usb, primo = true; if (usb != energia.usb || primo) { if (!primo) { accendi_(); uso = ora_ms; if (energia.usb) suoni({523, 784}); } usb = energia.usb; primo = false; if (usb && !C.viva) { tentativi = 0; invioParte(); } } }      // sul cavo si è a casa: manda le corse e rimette l'ora
  static int invioPrima = -2; if (invioStato != invioPrima) { if (invioPrima == -1 && invioStato == 2 && pila[cima].p == P_IMPOSTA) nota("Corse inviate"); else if (invioPrima == -1 && invioStato >= 0 && invioStato < 2 && pila[cima].p == P_IMPOSTA) nota("Casa non trovata"); invioPrima = invioStato; }
  eventi_(corsaPasso());
  if (salvata) { salvata = false; tentativi = 0; }
  bool tasto = tastoPremuto(); if (tastoTenuto) { tastoTenuto = false; if (pila[cima].p != P_SPEGNI) { accendi_(); vibra(60); va(P_SPEGNI, 0, 2); } tasto = false; }
  if (C.viva && C.pausa && (int32_t)(millis() - uso) > 1200000) { corsaSalva(); metronomo(false); al(P_CASA); }      // dimenticata in pausa da venti minuti
  if (!acceso_) {
    if (tasto) { accendi_(); return; } if (energia.usb) { delay(60); return; }
    if (!C.viva) { if (invioStato == -1) { delay(50); return; } if (millis() - uso > 1500) aNanna(); delay(30); return; }
    if (C.modo == M_CADENZA && !C.pausa) { delay(40); static uint32_t g = 0; if (ora_ms - g > 700) { g = ora_ms; if (versoDiMe()) accendi_(); } return; }      // il metronomo non può dormire
    const uint32_t q = corsaProssimo(); if (q == 1) { delay(20); return; }      // ultimi tre secondi: sveglio, per dirli tutti
    Risveglio r = dormiLeggero(q, false, true); if (r == R_TASTO || (r == R_POLSO && versoDiMe())) accendi_(); return; }
  if (tasto) tastoGiu();
  leggiDito(); if (dito.giu || dito.su) uso = ora_ms;
  Posto qui = pila[cima]; const uint32_t fermo = max<int32_t>(0, millis() - uso); bool riposo = false;
  if (C.viva) { if (fermo > 9000) { if (ic.sempre) riposo = true; else { spegni__(); return; } if (riposo) { static uint32_t g = 0; if (ora_ms - g > 400) { g = ora_ms; leggiMoto(); static float my = 0, mz = 1; my += (moto.y - my) * .5f; mz += (moto.z - mz) * .5f; static bool su = false; bool ora_ = mz > .55f && my < .35f; if (ora_ && !su) { uso = ora_ms; } su = ora_; } } } }
  else if (fermo > (qui.p == P_CASA ? 12000u : 25000u) && qui.p != P_TEL && qui.p != P_LUCE) { if (qui.p != P_CASA) { if (energia.usb) { aCasa(); muove = 0; } else { cima = 0; } } if (!energia.usb) { spegni__(); uso = millis(); return; } riposo = true; }
  lume(riposo);
  if (salvaDopo && fermo > 1500) { salvaDopo = false; sessSalva(); }
  static Pag prima_ = P_CASA; static int primaC = 0; if (prima_ == P_TEL && qui.p != P_TEL) telefonoChiude();
  if (muove && !entra) { int v = muove; muove = 0; prima_ = pila[cima].p; primaC = cima; if (!conservata) memcpy(vecchia.getBuffer(), px, LATO * LATO * 2); conservata = false; setCpuFrequencyMhz(240); muta(); entra = true; entrataDa = millis(); Posto q = pila[cima]; disegna(q); entra = false; if (v == 2) { for (uint32_t t = millis(); millis() - t < 240;) { float k = (millis() - t) / 240.0f; k = 1 - (1 - k) * (1 - k) * (1 - k); int m = 120 - 120 * k; schermo.startWrite(); schermo.setClipRect(m, m, 240 - 2 * m, 240 - 2 * m); tela.pushSprite(0, 0); schermo.clearClipRect(); schermo.endWrite(); } } else corre(0, -240 * v, v, 260); entrataDa = millis(); prossimo = 0; return; }
  if (qui.p == P_TEL) telefonoPasso();
  if (dito.tap || muove) scordaPronte();      // un tocco può cambiare quello che c'è scritto
  if (!dito.giu && !dito.su && !dito.swipe && !riposo && fermo > 90 && prepara()) return;
  if (dito.giu && abs(dito.x - dito.x0) > 16 && abs(dito.x - dito.x0) > abs(dito.y - dito.y0) && pagine(pila[cima]) > 1) { trascina(); prossimo = 0; return; }
  if (dito.tap && qui.p == P_MENU) { if (dito.x0 < 40) { dito.tap = false; vibra(12); cambiaPagina(-1); return; } if (dito.x0 > 200) { dito.tap = false; vibra(12); cambiaPagina(1); return; } }
  if (dito.swipe && pagine(pila[cima]) > 1 && dito.swipe < 3) { cambiaPagina(dito.swipe == 2 ? 1 : -1); return; }
  if ((int32_t)(ora_ms - prossimo) < 0 && !dito.appena && !dito.su && !entra) { if (fpsU <= 4 && getCpuFrequencyMhz() != 80 && !dito.giu && fermo > 600 && invioStato != -1 && qui.p != P_TEL) setCpuFrequencyMhz(80); delay(dito.giu ? 2 : 6); return; }
  static uint32_t scorso = 0; dt = min(.1f, (ora_ms - scorso) / 1000.0f); scorso = ora_ms;
  if (getCpuFrequencyMhz() != 240 && (fpsU > 4 || dito.giu || dito.su || entra)) setCpuFrequencyMhz(240);
  disegnati++; bool e = entra; conservata = dito.tap; if (conservata) memcpy(vecchia.getBuffer(), px, LATO * LATO * 2);      // un tocco può cambiare pagina a metà disegno: la vecchia va presa prima, intera
  disegna(pila[cima]); if (e) entra = pila[cima].p == P_CORSA && qui.p == P_CONTO; if (muove) { prossimo = 0; if (!e) return; muove = 0; } conservata = false; scritte(); if (riposo) fpsU = min(fpsU, 1); tela.pushSprite(0, 0); prossimo = ora_ms + 1000 / max(1, fpsU);
}

// ---------------------------------------------------------------- chi lo indossa oggi? Metà schermo per uno: si sceglie anche al volo
RTC_NOINIT_ATTR static uint32_t domanda; static const uint32_t CHIEDI = 0xC41ED1A5;
void utenteChiedi() { rtcDaOra(); domanda = CHIEDI; ESP.restart(); }
void utenteCambia(int u) { Preferences p; p.begin("orologio"); p.putInt("utente", constrain(u, 0, 1)); p.end(); rtcDaOra(); luminosita(0); delay(60); ESP.restart(); }
int utenteAvvio(bool nuovo) {
  if (!DUE_UTENTI) return 0; Preferences p; p.begin("orologio", true); int u = p.getInt("utente", 0); p.end(); if (!nuovo && domanda != CHIEDI) return u; domanda = 0; if (nuovo) C.firma = 0;
  corsaCarica(); toccoVigile(true); ditoLargo = 40; ditoLungo = 2000; uint32_t t0 = millis(); int s = -1; float d = 0; const int T = 15000;
  while (s < 0) {
    uint32_t e = millis() - t0; leggiDito(); while (Serial.available()) { int c = Serial.read(); if (c == 'f') { Serial.print("FOTO\n"); Serial.write((uint8_t*)px, LATO * LATO * 2); } else if (c == '0' || c == '1') s = c - '0'; } if (s >= 0) break; if (tastoPremuto() || e > T) s = u; else if (dito.appena) { s = dito.x0 >= 120; }
    float k = min(1.0f, e / 700.0f); k = 1 - (1 - k) * (1 - k) * (1 - k); sfondoLuce({{0, 110, 170, 0x0A5C86, 150}, {240, 110, 170, TEMA_ORA.a, 130}}); testo("Chi lo indossa?", 120, 28, F18, mischia(PRUNA, BIANCO, k));
    for (int i = 0; i < 2; i++) { int x = 60 + i * 120, y = 112 + (1 - k) * 30; Tinta t = i ? TEMA_ORA : Tinta{0x1E8FD0, 0x35E0FF}; if (i == u) anello(x, y, 49, 51.5f, 0, 360 * max(.003f, 1 - e / (float)T), c565(t.a), c565(t.b)); medaglione(x, y, 41, t, i ? D_SCARPA : D_CRONO); testo(i ? NOME2 : NOME, x, y + 76, largo(i ? NOME2 : NOME, E28) < 112 ? E28 : F18, BIANCO); }
    for (int y = 60; y < 210; y++) mesci(120, y, BIANCO, .12f * k); tela.pushSprite(0, 0); if (d < 1) { d = min(1.0f, d + .12f); luminosita(d * .25f); }
  }
  vibra(40); suona(s ? 1047 : 784, 200, .4f, TRIANGOLO); for (float k = 0; k < 1; k += .08f) { float r = 40 + 260 * k * k; tela.fillSmoothCircle(60 + s * 120, 112, r, s ? c565(TEMA_ORA.b) : rgb(10, 30, 44)); tela.pushSprite(0, 0); }
  if (s != u) { p.begin("orologio"); p.putInt("utente", s); p.end(); } toccoVigile(false); ditoLargo = 14; ditoLungo = 650; tenutoChiave = 0; return s;
}
