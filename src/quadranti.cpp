// I quadranti. Ognuno disegna un fotogramma intero sulla tela.
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
#include <esp_wifi.h>
int WiFi_dBm();
static const char* GIORNI[] = {"domenica", "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato"};
static const char* GG[] = {"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"};
static const char* MESI[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
static String due(int n) { char b[4]; snprintf(b, 4, "%02d", n % 100); return b; }
static String hm(const tm& t) { return due(t.tm_hour) + ":" + due(t.tm_min); }
static float secFini() { timeval v; gettimeofday(&v, nullptr); return v.tv_usec / 1e6f; }
static String gradi(float v) { return isnan(v) ? String("--°") : String((int)lroundf(v)) + "°"; }

// ---------------------------------------------------------------- 1. Orbita: tutto a colpo d'occhio
static void orbita(bool) {
  tm t = adesso(); float s = t.tm_sec + secFini();
  sfondo(NERO, NERO);
  auto angolo = [&](int x, int y, float a0, float k, uint16_t c, const String& v, Icona ic, bool meteo = false) {
    anello(x, y, 21, 25, a0, a0 + 270, SCURO, SCURO); anello(x, y, 21, 25, a0, a0 + 270 * constrain(k, .01f, 1.0f), mischia(c, NERO, .45), c);
    if (meteo && casa.meteo[0]) iconaMeteo(casa.meteo, x, y - 7, .5, t.tm_hour < 7 || t.tm_hour > 19); else icona(ic, x, y - 7, c, .55);
    testo(v, x, y + 8, F14, BIANCO); };
  angolo(29, 29, 225, isnan(casa.fuoriT) ? 0 : (casa.fuoriT + 10) / 50, CIANO, gradi(casa.fuoriT), I_TERMO, true);
  angolo(211, 29, 225, energia.percento / 100.0f, energia.percento < 20 ? ROSSO : VERDE, String(energia.percento), energia.usb ? I_FULMINE : I_BATTERIA);
  uint32_t p = passiOggi(); angolo(29, 211, 225, (float)p / imp.metaPassi, ROSA, p > 9999 ? String(p / 1000) + "k" : String(p), I_PASSI);
  angolo(211, 211, 225, casa.watt / 3300, casa.watt > 2800 ? ROSSO : AMBRA, casa.valida ? (casa.watt >= 1000 ? String(casa.watt / 1000, 1) + "k" : String((int)casa.watt)) : "--", I_FULMINE);
  anello(120, 120, 88, 91, 0, 360, SCURO, SCURO);
  float a = s * 6; anello(120, 120, 86, 93, a - 150, a, NERO, accento, false);
  { float g = a * DEG_TO_RAD; cerchio(119.5 + sinf(g) * 89.5, 119.5 - cosf(g) * 89.5, 5.5, BIANCO); }
  for (int i = 0; i < 12; i++) lancetta(i * 30, 79, i % 3 ? 81 : 84, i % 3 ? .8 : 1.6, i % 3 ? GRIGIO : BIANCO);
  testo(String(GG[t.tm_wday]) + " " + t.tm_mday, 120, 72, F18, accento);
  testo(hm(t), 120, 118, N54, BIANCO);
  if (casa.cuoce) testo("si cucina", 120, 162, F14, AMBRA);
  else if (casa.nElettro && [] { for (int i = 0; i < casa.nElettro; i++) if (casa.elettro[i].va) return true; return false; }()) {
    for (int i = 0; i < casa.nElettro; i++) if (casa.elettro[i].va) { testo(String(casa.elettro[i].nome) + " " + casa.elettro[i].resta + "'", 120, 162, F14, CIANO); break; } }
  else testo(due(t.tm_sec), 120, 162, F18, GRIGIO);
}

// ---------------------------------------------------------------- 2. Titanio: analogico
static void titanio(bool) {
  tm t = adesso(); float s = t.tm_sec + secFini();
  sfondo(rgb(26, 30, 40), rgb(6, 7, 11));
  for (int i = 0; i < 60; i++) lancetta(i * 6, i % 5 ? 112 : 101, 117, i % 5 ? .7 : 2.2, i % 5 ? rgb(96, 104, 120) : BIANCO);
  const char* n[] = {"12", "3", "6", "9"}; testo(n[0], 120, 32, F24, BIANCO); testo(n[2], 120, 206, F24, BIANCO); testo(n[3], 30, 120, F24, BIANCO);
  scheda(184, 107, 34, 26, BIANCO, 5); testo(String(t.tm_mday), 201, 120, F18, NERO);
  anello(120, 166, 21, 23, 0, 360, rgb(60, 66, 80), rgb(60, 66, 80)); anello(120, 166, 19, 24, 0, energia.percento * 3.6f, VERDE, VERDE); testo(String(energia.percento), 120, 166, F14, GRIGIO);
  testo(maiusc(COGNOME), 120, 68, F14, GRIGIO); testo(gradi(casa.fuoriT), 120, 86, F14, accento);
  float h = (t.tm_hour % 12) * 30 + t.tm_min * .5f, m = t.tm_min * 6 + t.tm_sec * .1f;
  auto lama = [](float g, float l, float w) { lancetta(g, -14, l, w + 2.2, rgb(4, 5, 8)); lancetta(g, 0, 18, 2, BIANCO); lancetta(g, 18, l, w, BIANCO); lancetta(g, 24, l - 6, w * .45f, rgb(40, 44, 54)); };
  lama(h, 60, 5); lama(m, 92, 4);
  lancetta(s * 6, -24, 106, 1.3, accento); cerchio(119.5, 119.5, 6, accento); cerchio(119.5, 119.5, 2.5, NERO);
}

// ---------------------------------------------------------------- 3. Tourbillon: ingranaggi che girano davvero con il rapporto giusto
static void ruota(float cx, float cy, float r, int denti, float g, uint16_t c, uint16_t ombra, int razze = 5) {
  anello(cx, cy, r - 6, r, 0, 360, c, c);
  for (int i = 0; i < denti; i++) lancetta(g + i * 360.0f / denti, r - 1, r + 4.5f, 1.7, c, cx, cy);
  for (int i = 0; i < razze; i++) lancetta(g + i * 360.0f / razze, 5, r - 4, 2, mischia(c, NERO, .25), cx, cy);
  cerchio(cx, cy, 6, ombra); cerchio(cx, cy, 2.6, ROSSO);
}
static void tourbillon(bool) {
  tm t = adesso(); float s = t.tm_sec + secFini(), g = s * 6;
  sfondo(rgb(20, 16, 14), rgb(4, 4, 6));
  uint16_t oro = rgb(214, 164, 84), acc = rgb(150, 158, 172), ram = rgb(196, 112, 78);
  ruota(66, 80, 46, 36, g * 20 / 36, mischia(oro, NERO, .35), NERO); ruota(168, 58, 32, 24, -g * 30 / 24, mischia(acc, NERO, .4), NERO);
  ruota(182, 128, 30, 24, g * 30 / 24, mischia(ram, NERO, .3), NERO, 4); ruota(52, 172, 30, 24, -g * 30 / 24, mischia(acc, NERO, .3), NERO, 3);
  // gabbia: un giro al minuto; il bilanciere oscilla a 2,5 Hz
  cerchio(120, 182, 46, rgb(10, 10, 14)); anello(120, 182, 42, 46, 0, 360, oro, mischia(oro, BIANCO, .5));
  float b = sinf(ora_ms / 1000.0f * 2 * PI * 2.5f) * 130;
  anello(120, 182, 27, 30, 0, 360, BIANCO, oro); for (int i = 0; i < 3; i++) lancetta(b + i * 120, 0, 28, 1.6, BIANCO, 120, 182);
  for (int i = 0; i < 26; i++) { float q = i * 28, r = 3 + i * .75f * (1 + b * .0009f); float a = (q + b * .5f) * DEG_TO_RAD; cerchio(120 + sinf(a) * r, 182 - cosf(a) * r, .8, BLU); }
  for (int i = 0; i < 3; i++) lancetta(g + i * 120, 0, 42, 2.4, acc, 120, 182); cerchio(120, 182, 4, ROSSO);
  for (int i = 0; i < 12; i++) lancetta(i * 30, 108, 118, i % 3 ? 1.2 : 2.6, oro);
  float h = (t.tm_hour % 12) * 30 + t.tm_min * .5f, m = t.tm_min * 6 + s * .1f;
  lancetta(h, 0, 56, 6, NERO); lancetta(h, 4, 54, 3.6, BIANCO); lancetta(m, 0, 92, 5, NERO); lancetta(m, 4, 90, 2.8, BIANCO);
  cerchio(119.5, 119.5, 6, oro); testo("TOURBILLON", 120, 22, F14, oro);
}

// ---------------------------------------------------------------- 4. Ingegnere: numeri veri, dal vivo
static void ingegnere(bool pr) {
  static float tr[3][240]; static int q = 0; if (pr) memset(tr, 0, sizeof tr);
  tm t = adesso(); time_t n = time(nullptr); uint16_t fos = rgb(60, 255, 160), sc = rgb(14, 60, 42);
  sfondo(rgb(2, 10, 8), rgb(2, 10, 8));
  for (int i = 0; i < 240; i += 20) { tela.drawFastVLine(i, 118, 74, rgb(8, 34, 26)); if (i <= 74) tela.drawFastHLine(0, 118 + i, 240, rgb(8, 34, 26)); }
  tr[0][q] = moto.x; tr[1][q] = moto.y; tr[2][q] = moto.z; q = (q + 1) % 240;
  uint16_t col[] = {ROSSO, fos, CIANO};
  for (int k = 0; k < 3; k++) for (int i = 1; i < 240; i++) { int a = 155 - constrain(tr[k][(q + i - 1) % 240], -2.0f, 2.0f) * 17, b = 155 - constrain(tr[k][(q + i) % 240], -2.0f, 2.0f) * 17; tela.drawLine(i - 1, a, i, b, col[k]); }
  // ora in binario: sei colonne di bit
  int cif[] = {t.tm_hour / 10, t.tm_hour % 10, t.tm_min / 10, t.tm_min % 10, t.tm_sec / 10, t.tm_sec % 10};
  for (int c = 0; c < 6; c++) for (int b = 0; b < 4; b++) { bool on = cif[c] >> b & 1; int x = 14 + c * 17 + c / 2 * 7, y = 74 - b * 17; cerchio(x, y, 5.5, on ? (c > 3 ? CIANO : fos) : sc); }
  testo(hm(t), 232, 30, F34, BIANCO, 2); testo(":" + due(t.tm_sec), 232, 58, F18, fos, 2);
  char b[48]; snprintf(b, sizeof b, "0x%08X", (unsigned)n); testo(b, 232, 80, F14, GRIGIO, 2);
  testo("a = " + String(moto.forza * 9.80665f, 2) + " m/s²", 8, 104, F14, fos, 0); testo(String(temperatureRead(), 0) + "°C", 232, 104, F14, AMBRA, 2);
  snprintf(b, sizeof b, "%.3f V  %.0f mA  %u kB", energia.volt, fabsf(energia.mA), ESP.getFreeHeap() / 1024); testo(b, 8, 206, F14, fos, 0);
  snprintf(b, sizeof b, "%d dBm   P = %.0f W   ψ %d", WiFi_dBm(), casa.watt, t.tm_yday + 1); testo(b, 8, 226, F14, GRIGIO, 0);
}
int WiFi_dBm() { wifi_ap_record_t a; return esp_wifi_sta_get_ap_info(&a) == ESP_OK ? a.rssi : 0; }

// ---------------------------------------------------------------- 5. Equazioni: al posto dei numeri, chi li sa leggere
static void equazioni(bool) {
  tm t = adesso(); float s = t.tm_sec + secFini();
  sfondo(rgb(10, 34, 28), rgb(6, 20, 18));
  uint16_t ges = rgb(232, 238, 226);
  anello(120, 120, 115, 117, 0, 360, mischia(ges, NERO, .5), mischia(ges, NERO, .5));
  static const char* f[] = {"√144", "sin²+cos²", "10²/50", "log10³", "2²", "Σ1..5 /3", "3!", "0b111", "2³", "√81", "0xA", "0xB"};
  for (int i = 0; i < 12; i++) { float g = i * PI / 6; int x = 120 + sinf(g) * 92, y = 120 - cosf(g) * 94; testo(f[i], constrain(x, 34, 206), y, F14, i % 3 ? mischia(ges, NERO, .2) : AMBRA); }
  testo("x² + y² = r²", 120, 158, F14, mischia(ges, NERO, .55));
  float h = (t.tm_hour % 12) * 30 + t.tm_min * .5f, m = t.tm_min * 6 + s * .1f;
  lancetta(h, -10, 48, 3.6, ges); lancetta(m, -12, 72, 2.4, ges); lancetta(s * 6, -16, 76, 1, ROSSO); cerchio(119.5, 119.5, 4, ROSSO);
}

// ---------------------------------------------------------------- 6. Liquido: l'acqua è la batteria e sta dritta quando inclini il polso
static void liquido(bool pr) {
  static float h[120], v[120], inc = 0; if (pr) { memset(h, 0, sizeof h); memset(v, 0, sizeof v); }
  float g = constrain(-moto.x, -1.0f, 1.0f); static float gp = 0; float urto = g - gp; gp = g; inc += (g - inc) * .12f;
  for (int i = 0; i < 120; i++) v[i] += urto * (i - 60) * .16f;
  for (int k = 0; k < 2; k++) { for (int i = 0; i < 120; i++) { float s = h[max(0, i - 1)] + h[min(119, i + 1)] - 2 * h[i]; v[i] = (v[i] + s * .22f - h[i] * .006f) * .985f; } for (int i = 0; i < 120; i++) h[i] += v[i]; }
  if (dito.giu) { int i = constrain(dito.x / 2, 2, 117); v[i] -= 2.5f; }
  tm t = adesso(); float liv = 226 - energia.percento * 1.95f;
  uint16_t c1 = energia.percento < 20 ? ROSSO : accento, c2 = mischia(c1, rgb(20, 0, 90), .65);
  sfondo(rgb(4, 6, 12), rgb(8, 10, 20));
  testo(due(t.tm_hour), 120, 78, N110, BIANCO); testo(due(t.tm_min), 120, 166, N110, BIANCO);
  for (int x = 0; x < 240; x++) {
    int y0 = liv + h[x / 2] + inc * (x - 120) * .75f + sinf(x * .05f + ora_ms * .0022f) * 2.2f; y0 = constrain(y0, 0, 240);
    for (int y = y0; y < 240; y++) { uint16_t& p = px[y * 240 + x]; uint16_t o = swp(p), a = mischia(c1, c2, (float)(y - y0) / 170); int l = (o >> 5 & 63); p = swp(l > 34 ? mischia(a, NERO, .82f) : (l > 8 ? mischia(a, NERO, .3f) : a)); }
    if (y0 < 239) { punto(x, y0, mischia(c1, BIANCO, .7)); punto(x, y0 + 1, mischia(c1, BIANCO, .35)); }
  }
  for (int i = 0; i < 9; i++) { float f = fmodf(ora_ms / (2600.0f + i * 310) + i * .37f, 1); int x = 24 + i * 24 + sinf(f * 9 + i) * 5, y = 240 - f * (240 - liv); if (y > liv + 8) cerchio(x, y, 1.5 + (i % 3) * .8f, mischia(c1, BIANCO, .5)); }
  testo(String(energia.percento) + "%", 226, 14, F14, GRIGIO, 2); testo(String(GG[t.tm_wday]) + " " + t.tm_mday, 14, 14, F14, GRIGIO, 0);
}

// ---------------------------------------------------------------- 7. Supercar
static void supercar(bool) {
  tm t = adesso(); sfondo(NERO, rgb(14, 2, 2));
  float p = fabsf(fmodf(ora_ms / 900.0f, 2) - 1) * 15;
  for (int i = 0; i < 16; i++) { float d = fabsf(i - p), k = max(0.0f, 1 - d / 4.2f); tela.fillSmoothRoundRect(4 + i * 14.6f, 10, 12, 16, 2, mischia(rgb(44, 2, 2), rgb(255, 30, 20), k * k)); }
  static const uint8_t seg[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
  auto cifra = [&](int n, int x, int y, int w, int h, uint16_t c) { uint16_t sp = mischia(NERO, c, .1); auto O = [&](int b, int xx, int yy) { tela.fillSmoothRoundRect(xx + 3, yy, w - 6, 6, 3, seg[n] >> b & 1 ? c : sp); }; auto V = [&](int b, int xx, int yy) { tela.fillSmoothRoundRect(xx, yy + 3, 6, h / 2 - 6, 3, seg[n] >> b & 1 ? c : sp); };
    O(0, x, y); O(6, x, y + h / 2 - 3); O(3, x, y + h - 6); V(5, x, y + 2); V(1, x + w - 6, y + 2); V(4, x, y + h / 2 + 1); V(2, x + w - 6, y + h / 2 + 1); };
  uint16_t r = rgb(255, 40, 24);
  cifra(t.tm_hour / 10, 14, 42, 42, 76, r); cifra(t.tm_hour % 10, 64, 42, 42, 76, r); cifra(t.tm_min / 10, 134, 42, 42, 76, r); cifra(t.tm_min % 10, 184, 42, 42, 76, r);
  if (secFini() < .5f) { cerchio(120, 66, 4, r); cerchio(120, 94, 4, r); }
  auto riga = [&](int y, const char* n, float k, const String& v, uint16_t c) { testo(n, 8, y, F14, c, 0); int a = constrain(k, 0.0f, 1.0f) * 18; for (int i = 0; i < 18; i++) tela.fillRect(66 + i * 6, y - 5, 4, 10, i < a ? (i > 14 ? ROSSO : c) : mischia(NERO, c, .14)); testo(v, 234, y, F14, BIANCO, 2); };
  riga(138, "POWER", casa.watt / 3300, String((int)casa.watt) + " W", AMBRA); riga(160, "FUEL", casa.golfPerc / 100.0f, casa.golfPerc < 0 ? "--" : String(casa.golfKm) + " km", VERDE);
  riga(182, "TURBO", passiOggi() / (float)imp.metaPassi, String(passiOggi()), CIANO); riga(204, "CELL", energia.percento / 100.0f, String(energia.percento) + "%", ROSA);
  testo(casa.cuoce ? "AUTO COOK" : casa.gente ? "NORMAL CRUISE" : "SURVEILLANCE", 120, 227, F14, mischia(NERO, AMBRA, .6f + .4f * sinf(ora_ms * .005f)));
}

// ---------------------------------------------------------------- 8. Codice: pioggia di caratteri
static void codice(bool pr) {
  static float y[24], v[24]; static uint8_t c[24][20];
  if (pr) for (int i = 0; i < 24; i++) { y[i] = random(-240, 240); v[i] = random(60, 190); for (auto& k : c[i]) k = random(33, 126); }
  sfondo(NERO, NERO); tela.setFont(&fonts::Font0); tela.setTextDatum(top_left); tela.setTextSize(1);
  static const char num[] = "0123456789ABCDEF";
  for (int i = 0; i < 24; i++) {
    y[i] += v[i] * dt; if (y[i] > 240 + 200) { y[i] = random(-80, 0); v[i] = random(60, 190); }
    if (!random(4)) c[i][random(20)] = random(33, 126);
    for (int k = 0; k < 20; k++) { int yy = (int)(y[i] / 11) * 11 - k * 11; if (yy < -10 || yy > 240) continue; float q = 1 - k / 20.0f; tela.setTextColor(k ? rgb(0, 255 * q * q, 70 * q * q) : rgb(210, 255, 220)); char s[2] = {(char)(i % 3 ? c[i][k] : num[c[i][k] & 15]), 0}; tela.drawString(s, i * 10 + 1, yy); }
  }
  tm t = adesso(); scurisci(8, 72, 224, 96, 2); testo(hm(t), 121, 112, N78, rgb(170, 255, 190)); testo(String(GIORNI[t.tm_wday]) + " " + t.tm_mday + " " + MESI[t.tm_mon], 120, 154, F14, rgb(60, 220, 110));
}

// ---------------------------------------------------------------- 9. Valvole nixie
static void nixie(bool) {
  tm t = adesso(); sfondo(rgb(28, 18, 14), rgb(6, 4, 4));
  int n[] = {t.tm_hour / 10, t.tm_hour % 10, t.tm_min / 10, t.tm_min % 10};
  float tr = .9f + .1f * sinf(ora_ms * .05f) * sinf(ora_ms * .013f);
  for (int i = 0; i < 4; i++) {
    int x = 5 + i * 58 + (i > 1 ? 2 : 0), w = 54, y = 44, h = 118;
    for (int k = 0; k < 9; k++) tela.fillSmoothRoundRect(x + k, y + k, w - 2 * k, h - 2 * k, 24 - k, mischia(rgb(20, 12, 10), rgb(120, 42, 8), k / 8.0f * tr));
    for (int a = 0; a < 6; a++) tela.drawFastVLine(x + 9 + a * 7, y + 14, h - 32, rgb(84, 40, 18));
    testo(String((n[i] + 5) % 10), x + w / 2, y + 60, N54, rgb(120, 50, 16));                                    // il catodo spento dietro
    uint16_t c = rgb(255, 120, 24);
    for (int d = 0; d < 8; d++) testo(String(n[i]), x + w / 2 + (d % 3 - 1) * 2, y + 58 + (d / 3 - 1) * 2, N54, mischia(rgb(150, 44, 6), c, .4 * tr));
    testo(String(n[i]), x + w / 2, y + 58, N54, rgb(255, 214, 140));
    tela.drawFastVLine(x + 7, y + 22, 60, rgb(150, 110, 90)); tela.fillSmoothRoundRect(x + 4, y + h - 10, w - 8, 16, 4, rgb(40, 34, 32));
  }
  if (secFini() < .5f) { cerchio(120, 88, 3, rgb(255, 170, 70)); cerchio(120, 116, 3, rgb(255, 170, 70)); }
  testo(String(GIORNI[t.tm_wday]) + " " + t.tm_mday, 120, 22, F14, rgb(220, 150, 90));
  for (int i = 0; i < 60; i++) { float a = i < t.tm_sec ? 1 : .12f; tela.fillRect(1 + i * 4, 200, 3, 8, mischia(NERO, rgb(255, 130, 30), a)); }
  testo(gradi(casa.fuoriT) + "  ·  " + String((int)casa.watt) + " W", 120, 226, F14, rgb(220, 150, 90));
}

// ---------------------------------------------------------------- 10. Cielo: il tempo che fa davvero, con sole, luna, stelle e pioggia
float faseLuna(time_t n) { return fmodf((n - 947182440) / 86400.0, 29.530588853f) / 29.530588853f; }
static void cielo(bool pr) {
  static struct { float x, y, v; } go[60]; static float gocce[14][3];
  if (pr) { for (auto& g : go) g = {(float)random(240), (float)random(240), (float)random(200, 420)}; for (auto& g : gocce) { g[0] = random(240); g[1] = random(240); g[2] = random(2, 6); } }
  tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min; float al = casa.alba, tr = casa.tramonto; String c = casa.meteo;
  bool piove = casa.pioggiaOra > 0 || c.indexOf("rain") >= 0 || c == "pouring", neve = c.indexOf("snow") >= 0, grigio = piove || neve || c == "cloudy" || c == "fog";
  float gi = constrain(min(m - al + 40, tr + 40 - m) / 80, 0.0f, 1.0f), cre = max(0.0f, 1 - min(fabsf(m - al), fabsf(m - tr)) / 55);
  uint16_t su = mischia(rgb(4, 6, 24), grigio ? rgb(84, 98, 120) : rgb(24, 104, 220), gi), giu = mischia(rgb(14, 18, 52), grigio ? rgb(150, 160, 176) : rgb(140, 206, 250), gi);
  su = mischia(su, rgb(70, 40, 110), cre * .6f); giu = mischia(giu, rgb(255, 128, 60), cre * (grigio ? .4f : .9f));
  sfondo(su, giu);
  if (gi < .4f && !grigio) for (int i = 0; i < 46; i++) { int x = (i * 73 + 11) % 240, y = (i * 37 + 5) % 150; float b = .5f + .5f * sinf(ora_ms * .002f + i * 1.7f); punto(x, y, mischia(su, BIANCO, b)); if (i % 9 == 0) cerchio(x, y, 1.4, mischia(su, BIANCO, b)); }
  bool giorno = m > al && m < tr; float k = giorno ? (m - al) / (tr - al) : fmodf(m - tr + 1440, 1440) / (al + 1440 - tr);
  int ax = 20 + k * 200, ay = 150 - sinf(k * PI) * 118;
  if (giorno) { if (!grigio) { for (int i = 5; i > 0; i--) cerchio(ax, ay, 14 + i * 5, mischia(mischia(su, giu, ay / 240.0f), rgb(255, 230, 140), .13f * (6 - i))); } cerchio(ax, ay, 14, grigio ? rgb(214, 220, 226) : rgb(255, 236, 150)); }
  else { float f = faseLuna(time(nullptr)); cerchio(ax, ay, 14, rgb(236, 238, 250)); float d = f < .5f ? -f * 56 : (1 - f) * 56; if (f < .47f || f > .53f) cerchio(ax + d, ay, 14.5, mischia(su, giu, ay / 240.0f)); }
  if (grigio || c == "partlycloudy") for (int i = 0; i < 5; i++) { float x = fmodf(ora_ms * .006f * (1 + i * .3f) + i * 71, 320) - 40; int y = 34 + i * 17; uint16_t n = mischia(grigio ? rgb(120, 130, 148) : BIANCO, su, .25f + (1 - gi) * .5f); cerchio(x - 16, y + 4, 12, n); cerchio(x, y - 4, 17, n); cerchio(x + 18, y + 4, 12, n); tela.fillSmoothRoundRect(x - 27, y + 1, 56, 15, 7, n); }
  // colline
  for (int x = 0; x < 240; x++) { int a = 196 + sinf(x * .028f) * 12 + sinf(x * .061f + 1) * 6, b = 212 + sinf(x * .02f + 2) * 9; tela.drawFastVLine(x, a, 240 - a, mischia(rgb(8, 22, 20), rgb(46, 120, 84), gi * .8f)); tela.drawFastVLine(x, b, 240 - b, mischia(rgb(4, 12, 14), rgb(24, 84, 60), gi * .8f)); }
  if (piove || neve) for (auto& g : go) { g.y += (neve ? 38 : g.v) * dt; g.x += (neve ? sinf(ora_ms * .001f + g.v) * 12 : -40) * dt + moto.x * 60 * dt; if (g.y > 240) { g.y = -8; g.x = random(-10, 250); } if (neve) cerchio(g.x, g.y, 1.6, BIANCO); else tela.drawLine(g.x, g.y, g.x + 1, g.y - 9, rgb(170, 205, 240)); }
  testo(hm(t), 121, 122, N78, mischia(NERO, su, .4)); testo(hm(t), 120, 120, N78, BIANCO);
  testo(String(GIORNI[t.tm_wday]) + " " + t.tm_mday + " " + MESI[t.tm_mon], 120, 166, F14, BIANCO);
  if (casa.valida) { testo(isnan(casa.fuoriT) ? "--" : String(casa.fuoriT, 1) + "°", 14, 218, F24, BIANCO, 0); if (casa.nPrev) testo(String(casa.prev[0].min) + "° / " + casa.prev[0].max + "°", 228, 212, F14, BIANCO, 2); testo(piove ? String(casa.pioggiaOggi, 1) + " mm" : String((int)casa.fuoriU) + "% umidità", 228, 229, F14, mischia(BIANCO, GRIGIO, .3), 2); }
  if (piove) for (auto& g : gocce) { cerchio(g[0], g[1], g[2], mischia(giu, BIANCO, .4)); cerchio(g[0] - g[2] * .3f, g[1] - g[2] * .3f, g[2] * .35f, BIANCO); g[1] += dt * g[2] * 2; g[0] += moto.x * dt * g[2] * 4; if (g[1] > 246) { g[1] = random(120); g[0] = random(240); g[2] = random(2, 6); } }   // gocce sul vetro
}

// ---------------------------------------------------------------- 11. Pianeti nella posizione di oggi
static void pianeti(bool) {
  static const struct { float l0, moto, r; uint16_t c; float d; } P[] = {{252.25f, 4.092334f, 26, rgb(190, 170, 150), 2.4}, {181.98f, 1.602130f, 38, rgb(255, 214, 150), 3.4}, {100.46f, .985609f, 51, rgb(70, 150, 255), 3.7}, {355.45f, .524033f, 63, rgb(255, 96, 60), 2.9},
    {34.40f, .083086f, 78, rgb(230, 184, 140), 6.2}, {49.94f, .033460f, 92, rgb(236, 212, 150), 5.4}, {313.23f, .011732f, 104, rgb(150, 230, 236), 4.2}, {304.88f, .005981f, 114, rgb(80, 110, 255), 4.2}};
  tm t = adesso(); float g = (time(nullptr) - 946728000) / 86400.0f; sfondo(rgb(2, 2, 10), NERO);
  for (int i = 0; i < 60; i++) punto((i * 97 + 13) % 240, (i * 53 + 31) % 240, mischia(NERO, BIANCO, .25f + .3f * sinf(ora_ms * .001f + i)));
  for (int i = 5; i > 0; i--) cerchio(120, 120, 9 + i * 2.2f, mischia(NERO, rgb(255, 150, 30), .1f * (6 - i))); cerchio(120, 120, 10, rgb(255, 214, 90));
  for (auto& p : P) { anello(120, 120, p.r - .3f, p.r + .3f, 0, 360, rgb(34, 38, 60), rgb(34, 38, 60)); float a = -(p.l0 + p.moto * g) * DEG_TO_RAD; float x = 120 + cosf(a) * p.r, y = 120 + sinf(a) * p.r;
    if (&p == &P[5]) tela.drawEllipse(x, y, 9, 3, rgb(200, 180, 130)); cerchio(x, y, p.d, p.c); if (&p == &P[2]) { float f = a - faseLuna(time(nullptr)) * 2 * PI + PI; cerchio(x + cosf(f) * 7, y + sinf(f) * 7, 1.3, BIANCO); } }
  scurisci(62, 186, 116, 44, 1); testo(hm(t), 120, 200, F34, BIANCO); testo(String(t.tm_mday) + " " + MESI[t.tm_mon], 120, 222, F14, accento);
}

// ---------------------------------------------------------------- 12. A parole
static void parole(bool) {
  static const char* N[] = {"dodici", "una", "due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove", "dieci", "undici"};
  static const char* M[] = {"in punto", "e cinque", "e dieci", "e un quarto", "e venti", "e venticinque", "e mezza", "e trentacinque", "meno venti", "meno un quarto", "meno dieci", "meno cinque"};
  tm t = adesso(); int m = (t.tm_min + 2) / 5; int h = t.tm_hour + (m >= 8 ? 1 : 0); m %= 12; int hh = h % 12; int sc = t.tm_min - ((t.tm_min + 2) / 5) * 5;
  sfondo(rgb(10, 10, 14), NERO);
  bool nott = h % 24 == 0, mezz = h % 24 == 12, una = hh == 1;
  testo(sc < 0 ? "Sono quasi" : sc > 0 ? "Sono da poco" : una || nott || mezz ? "È" : "Sono", 16, 40, F24, GRIGIO, 0);
  testo(nott ? "mezzanotte" : mezz ? "mezzogiorno" : una ? "l'una" : (String("le ") + N[hh]), 16, 88, F34, BIANCO, 0);
  testo(M[m], 16, 132, largo(M[m], F34) > 212 ? F24 : F34, accento, 0);
  testo(String(GIORNI[t.tm_wday]) + " " + t.tm_mday, 16, 180, F18, GRIGIO, 0);
  const char* p = t.tm_hour < 6 ? "Dormi, ingegnere." : t.tm_hour < 12 ? "Buongiorno, ingegnere." : t.tm_hour < 18 ? "Buon pomeriggio, ingegnere." : "Buona serata, ingegnere."; testo(p, 16, 208, F14, mischia(GRIGIO, NERO, .3), 0);
  barra(16, 228, 208, 4, (t.tm_sec + secFini()) / 60, accento, SCURO);
}

// ---------------------------------------------------------------- 13. Casa in 24 ore
static void ventiquattro(bool) {
  tm t = adesso(); float h = t.tm_hour + t.tm_min / 60.0f; sfondo(rgb(6, 8, 14), NERO);
  auto G = [](float o) { return (o - 12) * 15; };                                   // mezzogiorno in alto
  float a = casa.alba / 60.0f, b = casa.tramonto / 60.0f; anello(120, 120, 92, 112, 0, 360, rgb(18, 24, 58), rgb(18, 24, 58)); anello(120, 120, 92, 112, G(a) + 360, G(b) + 360, rgb(255, 150, 60), rgb(255, 206, 90), false);
  for (int i = 0; i < 24; i++) lancetta(G(i), 88, i % 6 ? 90 : 84, i % 6 ? .7 : 1.6, GRIGIO);
  testo("12", 120, 26 + 0, F14, NERO); testo("0", 120, 222, F14, BIANCO);
  { float g = G(h) * DEG_TO_RAD; lancetta(G(h), 78, 116, 2.4, BIANCO); cerchio(120 + sinf(g) * 102, 120 - cosf(g) * 102, 7, BIANCO); cerchio(120 + sinf(g) * 102, 120 - cosf(g) * 102, 4, ROSSO); }
  testo(hm(t), 120, 88, N54, BIANCO);
  anello(120, 120, 76, 80, 220, 220 + 280 * constrain(casa.watt / 3300, 0.01f, 1.0f), VERDE, casa.watt > 2600 ? ROSSO : AMBRA);
  testo(casa.valida ? String((int)casa.watt) + " W" : "-- W", 120, 126, F24, AMBRA); testo(String(casa.kwh, 1) + " kWh oggi", 120, 148, F14, GRIGIO);
  String s = casa.gente ? "Casa abitata" : "Casa vuota"; for (int i = 0; i < casa.nElettro; i++) if (casa.elettro[i].va) s = String(casa.elettro[i].nome) + " " + casa.elettro[i].perc + "%"; if (casa.cuoce) s = "Si cucina"; testo(s, 120, 170, F14, CIANO);
}

// ---------------------------------------------------------------- 14. Terminale: verde fosforo
static void terminale(bool) {
  tm t = adesso(); uint16_t v = rgb(70, 255, 120), s = rgb(20, 96, 48); sfondo(rgb(4, 22, 12), rgb(2, 12, 6));
  static const char* V[] = {"STATO", "CASA", "AUTO"}; static int pag = 0; for (int i = 0; i < 3; i++) { int x = 42 + i * 78; testo(V[i], x, 16, F14, i == pag ? v : s); if (i == pag) tela.drawRoundRect(x - 32, 5, 64, 22, 4, v); if (toccato(x - 36, 0, 72, 30)) pag = i; }
  tela.drawFastHLine(8, 34, 224, s); testo(hm(t), 120, 74, N78, v);
  auto R = [&](int n, const char* a, const String& b, float k) { int y = 128 + n * 24; testo(a, 10, y, F14, v, 0); testo(b, 230, y, F14, v, 2); if (k >= 0) { tela.drawRect(92, y - 5, 72, 10, s); tela.fillRect(94, y - 3, 68 * constrain(k, 0.0f, 1.0f), 6, v); } };
  if (pag == 0) { R(0, "HP", String(energia.percento), energia.percento / 100.0f); R(1, "PASSI", String(passiOggi()), passiOggi() / (float)imp.metaPassi); R(2, "FORZA", String(moto.forza, 2) + " g", moto.forza / 2); R(3, "RETE", reteCollegata() ? "OK" : "--", -1); }
  else if (pag == 1) { R(0, "WATT", String((int)casa.watt), casa.watt / 3300); for (int i = 0; i < 3 && i < casa.nStanze; i++) R(i + 1, casa.stanze[i].nome, String(casa.stanze[i].t, 1) + "°", casa.stanze[i].t / 40); }
  else { R(0, "BENZINA", String(casa.golfPerc) + "%", casa.golfPerc / 100.0f); R(1, "KM", String(casa.golfKm), -1); R(2, "BATT", String(casa.golfBatt, 1) + " V", (casa.golfBatt - 11) / 3); R(3, "TOTALE", String((int)casa.golfTot), -1); }
  testo(maiusc(COGNOME) + " INDUSTRIES UNIFIED OS", 120, 228, F14, s);
  int l = ora_ms / 14 % 260; for (int y = 0; y < 240; y += 3) for (int x = 0; x < 240; x++) { uint16_t& p = px[y * 240 + x]; p = swp((swp(p) >> 1) & 0x7BEF); }
  if (l < 238) for (int x = 0; x < 240; x++) { uint16_t& p = px[l * 240 + x]; p = swp(mischia(swp(p), v, .25)); }
}

// ---------------------------------------------------------------- 15. Ambrogio: gli occhi del bot
void occhi(float gx, float gy, float apre, uint16_t iride, float k, int cy) {
  for (int l = -1; l <= 1; l += 2) {
    float x = 120 + l * 56 * k, y = cy; float rx = 40 * k, ry = 50 * k * apre;
    if (apre < .12f) { tela.fillSmoothRoundRect(x - rx, y - 3, rx * 2, 6, 3, BIANCO); continue; }
    tela.fillEllipse(x, y, rx, ry, rgb(240, 246, 252));
    float ix = x + gx * 13 * k, iy = y + gy * 14 * k; float ri = 27 * k;
    for (int r = 6; r >= 0; r--) cerchio(ix, iy, ri * (1 - r * 0) - (6 - r) * 2.1f * k, mischia(mischia(iride, NERO, .7), iride, (6 - r) / 6.0f));
    cerchio(ix, iy, 13 * k, rgb(6, 8, 14)); cerchio(ix - 8 * k, iy - 10 * k, 6.5 * k, BIANCO); cerchio(ix + 8 * k, iy + 9 * k, 3 * k, mischia(iride, BIANCO, .7));
    // palpebra e ciglio in stile manga
    int t = y - ry; for (int xx = x - rx - 3; xx <= x + rx + 3; xx++) { float q = (xx - x) / (rx + 3); float yy = y - (ry + 2) * sqrtf(max(0.0f, 1 - q * q)); tela.drawFastVLine(xx, 0 + max(0.0f, yy - 60), 60 - 0, NERO); tela.drawFastVLine(xx, yy - 1, 3 + 5 * k * (l * q > 0 ? 1 : .5f), rgb(150, 160, 180)); } (void)t;
  }
}
static void ambrogio(bool pr) {
  static float gx = 0, gy = 0, ap = 1; static uint32_t bat = 0, mira = 0; static float mxg = 0, myg = 0; if (pr) ap = 0;
  if (dito.giu) { mxg = (dito.x - 120) / 120.0f; myg = (dito.y - 100) / 120.0f; mira = ora_ms + 1500; }
  else if (ora_ms > mira) { mira = ora_ms + random(700, 2600); mxg = random(-100, 100) / 110.0f; myg = random(-60, 70) / 120.0f; }
  float bx = constrain(mxg + moto.x * .9f, -1.0f, 1.0f), by = constrain(myg, -1.0f, 1.0f); gx += (bx - gx) * min(1.0f, dt * 11); gy += (by - gy) * min(1.0f, dt * 11);
  if (ora_ms > bat) bat = ora_ms + random(1800, 5200); uint32_t f = bat - ora_ms; float m = f < 150 ? fabsf(f / 75.0f - 1) : 1; String u = casa.botUmore; if (!casa.botAcceso && casa.valida) m *= .35f;
  if (moto.forza > 1.9f || moto.forza < .4f) m = 1.12f; ap += (m - ap) * min(1.0f, dt * 26);
  tm t = adesso(); sfondo(NERO, NERO); occhi(gx, gy, ap, accento, 1, 98);
  testo(hm(t), 120, 194, N54, BIANCO); if (casa.botNome[0]) testo(casa.botNome, 120, 229, F14, GRIGIO);
}

void qCentrale(bool), qGrafico(bool), qBolle(bool), qStanze(bool), qTermostato(bool), qBalcone(bool), qSettimana(bool), qSole(bool), qElettro(bool), qRadar(bool), qVinile(bool), qAgenda(bool), qPianta(bool), qGti(bool), qCruscotto(bool), qContakm(bool), qViaggio(bool), qScadenze(bool), qPompa(bool);   // quadranti_dati.cpp
void vSchede(bool), vZone(bool), vCasa(bool), vGolf(bool), vTempo(bool), vDischi(bool), vBolle(bool), vMeteo(bool), vMisura(bool);
void aBauhaus(bool), aSub(bool), aPilota(bool), aRomano(bool), aStazione(bool), aCrono(bool), aScheletro(bool), aRegolatore(bool), aRetrogrado(bool), aUna(bool), aGiorno(bool), aDischi(bool), aLuna(bool), aGmt(bool), aEsplora(bool), aCorsa(bool), aNeon(bool), aMemphis(bool), aMondrian(bool), aZen(bool), aGirasole(bool), aGatto(bool), aBussola(bool), aPendolo(bool), aSole(bool), aDeco(bool), aElica(bool), aEclissi(bool), aGemme(bool), aOrigami(bool), aTasca(bool), aRotanti(bool), aCaleido(bool), aDue(bool), dLcd(bool), dLed(bool), dMatrice(bool), dPalette(bool), dGigante(bool), dContorno(bool), dSerif(bool), dCorsivo(bool), dMacchina(bool), dInsegna(bool), dInvasori(bool), dSynth(bool), dAurora(bool), dRiempi(bool), dTaglio(bool), dRulli(bool), dBinario(bool), dBarre(bool), dAnelli(bool), dBarcode(bool), dMattoni(bool), dDadi(bool), dAbaco(bool), dMetro(bool), dCinema(bool), dStadio(bool), dElementi(bool), dEsadecimale(bool), dStrappo(bool), dPunto(bool), dPercento(bool), dOceano(bool);
void eTerminale(bool); void eSlot(bool); void eContakm(bool); void eDomino(bool); void eCarte(bool); void eStelle(bool); void eNeve(bool); void eFuoco(bool); void ePioggia(bool); void eLavagna(bool); void eAutostrada(bool); void eTarga(bool); void eScontrino(bool); void eImbarco(bool); void eTelefonino(bool); void ePortatile(bool); void eMorse(bool); void eCircuito(bool); void eVinile(bool); void eCassetta(bool); void eRadio(bool); void eMicroonde(bool); void eAscensore(bool); void eParole(bool); void eMarmo(bool); void eOlogramma(bool); void eGlitch(bool); void eBandiera(bool); void eTunnel(bool); void eBolle(bool); void eLava(bool); void eFumetto(bool); void ePolaroid(bool); void eFrancobollo(bool); void eInsegna2(bool); void eParticelle(bool); void eSudoku(bool);
const Quadrante quadranti[] = {{"Orbita", orbita, 40, "Classici"}, {"Titanio", titanio, 40, "Classici"}, {"Tourbillon", tourbillon, 40, "Classici"}, {"Ingegnere", ingegnere, 40, "Classici"}, {"Equazioni", equazioni, 50, "Classici"}, {"Liquido", liquido, 33, "Classici"}, {"Supercar", supercar, 40, "Classici"}, {"Codice", codice, 45, "Classici"},
  {"Valvole", nixie, 60, "Classici"}, {"Cielo", cielo, 40, "Classici"}, {"Pianeti", pianeti, 100, "Classici"}, {"A parole", parole, 100, "Classici"}, {"Casa 24 ore", ventiquattro, 200, "Classici"}, {"Terminale", terminale, 60, "Classici"}, {BOT, ambrogio, 33, "Classici"},
  {"Centrale", qCentrale, 60, "Casa"},
  {"Ultime 24 ore", qGrafico, 500, "Casa"},
  {"Bolle", qBolle, 50, "Casa"},
  {"Stanze", qStanze, 1000, "Casa"},
  {"Termostato", qTermostato, 80, "Casa"},
  {"Balcone", qBalcone, 500, "Casa"},
  {"Previsioni", qSettimana, 500, "Casa"},
  {"Sole", qSole, 100, "Casa"},
  {"Elettrodomestici", qElettro, 500, "Casa"},
  {"Radar", qRadar, 60, "Casa"},
  {"Vinile", qVinile, 45, "Casa"},
  {"Agenda", qAgenda, 500, "Casa"},
  {"Pianta", qPianta, 500, "Casa"},
  {"Sportiva", qGti, 500, AUTO},
  {"Cruscotto", qCruscotto, 200, AUTO},
  {"Contachilometri", qContakm, 60, AUTO},
  {"Ultimo viaggio", qViaggio, 500, AUTO},
  {"Scadenze", qScadenze, 1000, AUTO},
  {"Distributore", qPompa, 500, AUTO},
  {"Schede", vSchede, 250, "Da toccare"},
  {"Quattro zone", vZone, 250, "Da toccare"},
  {"Casa viva", vCasa, 200, "Da toccare"},
  {AUTO " viva", vGolf, 60, "Da toccare"},
  {"Macchina del tempo", vTempo, 250, "Da toccare"},
  {"Giradischi", vDischi, 45, "Da toccare"},
  {"Bolle vive", vBolle, 33, "Da toccare"},
  {"Meteo a tasti", vMeteo, 60, "Da toccare"},
  {"Su misura", vMisura, 200, "Da toccare"},
  {"Bauhaus", aBauhaus, 40, "Lancette"},
  {"Subacqueo", aSub, 40, "Lancette"},
  {"Pilota", aPilota, 40, "Lancette"},
  {"Romano", aRomano, 40, "Lancette"},
  {"Stazione", aStazione, 60, "Lancette"},
  {"Cronografo", aCrono, 40, "Lancette"},
  {"Scheletro", aScheletro, 40, "Lancette"},
  {"Regolatore", aRegolatore, 40, "Lancette"},
  {"Retrogrado", aRetrogrado, 40, "Lancette"},
  {"Una lancetta", aUna, 1000, "Lancette"},
  {"Giorno e notte", aGiorno, 1000, "Lancette"},
  {"Dischi", aDischi, 40, "Lancette"},
  {"Luna", aLuna, 40, "Lancette"},
  {"Londra", aGmt, 40, "Lancette"},
  {"Esploratore", aEsplora, 40, "Lancette"},
  {"Corsa", aCorsa, 40, "Lancette"},
  {"Neon", aNeon, 40, "Lancette"},
  {"Memphis", aMemphis, 40, "Lancette"},
  {"Quadro", aMondrian, 40, "Lancette"},
  {"Zen", aZen, 40, "Lancette"},
  {"Girasole", aGirasole, 60, "Lancette"},
  {"Gatto", aGatto, 40, "Lancette"},
  {"Bussola", aBussola, 40, "Lancette"},
  {"Pendolo", aPendolo, 40, "Lancette"},
  {"Rame", aSole, 40, "Lancette"},
  {"Déco", aDeco, 40, "Lancette"},
  {"Aeroplano", aElica, 60, "Lancette"},
  {"Eclissi", aEclissi, 60, "Lancette"},
  {"Gemme", aGemme, 40, "Lancette"},
  {"Origami", aOrigami, 40, "Lancette"},
  {"Da tasca", aTasca, 40, "Lancette"},
  {"Numeri che girano", aRotanti, 50, "Lancette"},
  {"Caleidoscopio", aCaleido, 60, "Lancette"},
  {"Casa e New York", aDue, 40, "Lancette"},
  {"Cristalli liquidi", dLcd, 250, "Digitali"},
  {"Led rosso", dLed, 200, "Digitali"},
  {"Tabellone", dMatrice, 40, "Digitali"},
  {"Palette", dPalette, 40, "Digitali"},
  {"Gigante", dGigante, 200, "Digitali"},
  {"Contorni", dContorno, 50, "Digitali"},
  {"Rivista", dSerif, 200, "Digitali"},
  {"Corsivo", dCorsivo, 40, "Digitali"},
  {"Quaderno", dMacchina, 150, "Digitali"},
  {"Insegna", dInsegna, 40, "Digitali"},
  {"Invasori", dInvasori, 40, "Digitali"},
  {"Anni Ottanta", dSynth, 60, "Digitali"},
  {"Aurora", dAurora, 50, "Digitali"},
  {"Si riempie", dRiempi, 60, "Digitali"},
  {"Taglio", dTaglio, 500, "Digitali"},
  {"Rulli", dRulli, 40, "Digitali"},
  {"Binario", dBinario, 40, "Digitali"},
  {"Barre", dBarre, 100, "Digitali"},
  {"Anelli", dAnelli, 40, "Digitali"},
  {"Codice a barre", dBarcode, 40, "Digitali"},
  {"Mattoncini", dMattoni, 40, "Digitali"},
  {"Dadi", dDadi, 200, "Digitali"},
  {"Abaco", dAbaco, 40, "Digitali"},
  {"Metropolitana", dMetro, 200, "Digitali"},
  {"Cinema", dCinema, 40, "Digitali"},
  {"Stadio", dStadio, 250, "Digitali"},
  {"Elementi", dElementi, 60, "Digitali"},
  {"Colore del secondo", dEsadecimale, 500, "Digitali"},
  {"Calendario", dStrappo, 1000, "Digitali"},
  {"Punto", dPunto, 40, "Digitali"},
  {"Percentuali", dPercento, 200, "Digitali"},
  {"Acquario", dOceano, 50, "Digitali"},
  {"Terminale", eTerminale, 100, "Digitali"},
  {"Slot machine", eSlot, 40, "Digitali"},
  {"Contachilometri", eContakm, 40, "Digitali"},
  {"Domino", eDomino, 200, "Digitali"},
  {"Carte", eCarte, 200, "Digitali"},
  {"Costellazioni", eStelle, 50, "Digitali"},
  {"Neve", eNeve, 40, "Digitali"},
  {"Fuoco", eFuoco, 50, "Digitali"},
  {"Finestra", ePioggia, 50, "Digitali"},
  {"Lavagna", eLavagna, 200, "Digitali"},
  {"Autostrada", eAutostrada, 40, "Digitali"},
  {"Targa", eTarga, 200, "Digitali"},
  {"Scontrino", eScontrino, 1000, "Digitali"},
  {"Imbarco", eImbarco, 200, "Digitali"},
  {"Telefonino", eTelefonino, 250, "Digitali"},
  {"Portatile", ePortatile, 40, "Digitali"},
  {"Morse", eMorse, 70, "Digitali"},
  {"Circuito", eCircuito, 40, "Digitali"},
  {"Vinile", eVinile, 40, "Digitali"},
  {"Cassetta", eCassetta, 50, "Digitali"},
  {"Radio", eRadio, 200, "Digitali"},
  {"Microonde", eMicroonde, 40, "Digitali"},
  {"Ascensore", eAscensore, 50, "Digitali"},
  {"Parole", eParole, 500, "Digitali"},
  {"Marmo", eMarmo, 200, "Digitali"},
  {"Ologramma", eOlogramma, 40, "Digitali"},
  {"Disturbo", eGlitch, 60, "Digitali"},
  {"Bandiera", eBandiera, 50, "Digitali"},
  {"Tunnel", eTunnel, 40, "Digitali"},
  {"Bolle", eBolle, 60, "Digitali"},
  {"Lampada lava", eLava, 50, "Digitali"},
  {"Fumetto", eFumetto, 200, "Digitali"},
  {"Istantanea", ePolaroid, 500, "Digitali"},
  {"Francobollo", eFrancobollo, 200, "Digitali"},
  {"Varietà", eInsegna2, 80, "Digitali"},
  {"Particelle", eParticelle, 40, "Digitali"},
  {"Sudoku", eSudoku, 500, "Digitali"}};
const int nQuadranti = sizeof quadranti / sizeof *quadranti;
