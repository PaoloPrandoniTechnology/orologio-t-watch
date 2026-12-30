// Quadranti con i dati della casa e dell'auto. La galleria li raggruppa con il campo "gruppo" di Quadrante.
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
static const char* GG[] = {"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"};
static const char* MM[] = {"gen", "feb", "mar", "apr", "mag", "giu", "lug", "ago", "set", "ott", "nov", "dic"};
static String due(int n) { char b[4]; snprintf(b, 4, "%02d", n % 100); return b; }
static String hm() { tm t = adesso(); return due(t.tm_hour) + ":" + due(t.tm_min); }
static String oraMin(int m) { return String(m / 60) + ":" + due(m % 60); }
static String data() { tm t = adesso(); return String(GG[t.tm_wday]) + " " + t.tm_mday; }
static String num(float v, int d = 0) { if (isnan(v)) return "--"; String s(v, (unsigned)d); s.replace('.', ','); return s; }
static String gradi(float v, int d = 0) { return num(v, d) + "°"; }
static uint16_t caldo(float t) { return isnan(t) ? GRIGIO : t < 10 ? mischia(rgb(90, 130, 255), CIANO, constrain(t / 10, 0.0f, 1.0f)) : t < 21 ? mischia(CIANO, VERDE, (t - 10) / 11) : mischia(VERDE, rgb(255, 90, 40), min(1.0f, (t - 21) / 7)); }
static uint16_t peso(float w) { return w < 1200 ? mischia(VERDE, AMBRA, w / 1200) : mischia(AMBRA, ROSSO, min(1.0f, (w - 1200) / 1600)); }
static bool buio() { tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min; return m < casa.alba || m > casa.tramonto; }
static int giorniA(const char* iso) {                    // giorni da oggi a una data AAAA-MM-GG
  int a, m, g; if (sscanf(iso, "%d-%d-%d", &a, &m, &g) != 3) return 99999;
  tm t = {}; t.tm_year = a - 1900; t.tm_mon = m - 1; t.tm_mday = g; t.tm_hour = 12; t.tm_isdst = -1; tm o = adesso(); o.tm_hour = 12; o.tm_min = o.tm_sec = 0; o.tm_isdst = -1;
  return lroundf(difftime(mktime(&t), mktime(&o)) / 86400);
}
static bool attesa() { if (casa.valida) return false; testo("aspetto i dati di casa", 120, 226, F12, GRIGIO); return true; }
// grafico delle ultime 24 ore: area piena, più chiara verso la linea
static void grafico(const float* v, int n, int x, int y, int w, int h, uint16_t c, float mn, float mx) {
  if (n < 2) return; if (mx - mn < 1) mx = mn + 1; float yp = -1;
  for (int i = 0; i < w; i++) { float f = i * (n - 1.0f) / (w - 1); int k = min(n - 2, (int)f); if (isnan(v[k]) || isnan(v[k + 1])) { yp = -1; continue; } float q = v[k] + (v[k + 1] - v[k]) * (f - k), Y = y + h - constrain((q - mn) / (mx - mn), 0.0f, 1.0f) * h;
    for (int j = Y; j < y + h; j++) punto(x + i, j, mischia(c, NERO, .45f + .55f * (j - Y) / h)); if (yp >= 0) tela.drawWideLine(x + i - 1, yp, x + i, Y, 1.2, c); yp = Y; }
}
static void estremi(const float* v, int n, float& a, float& b) { a = 1e9; b = -1e9; for (int i = 0; i < n; i++) if (!isnan(v[i])) { a = min(a, v[i]); b = max(b, v[i]); } }

// ================================================================ CASA
void qCentrale(bool pr) {
  static float w = 0; if (pr) w = 0; w += (casa.watt - w) * min(1.0f, dt * 5); sfondo(rgb(10, 14, 20), NERO);
  for (int i = 0; i <= 33; i++) lancetta(225 + i * 270 / 33.0f, i % 5 ? 108 : 102, 114, i % 5 ? .8 : 1.8, i * 100 <= w ? peso(i * 100) : rgb(60, 66, 80));
  anello(120, 120, 86, 97, 225, 495, SCURO, SCURO); anello(120, 120, 86, 97, 225, 225 + 270 * constrain(w / 3300, .01f, 1.0f), VERDE, peso(w));
  testo(hm(), 120, 70, F24, GRIGIO); testo(casa.valida ? String((int)w) : "--", 120, 118, N54, BIANCO); testo("watt adesso", 120, 150, F14, peso(w));
  if (casa.nCirc) testo(String(casa.circuiti[0].nome) + " " + (int)casa.circuiti[0].v, 120, 174, F14, GRIGIO);
  testo(num(casa.kwh, 1), 72, 214, F18, BIANCO); testo("kWh oggi", 72, 231, F12, GRIGIO); testo(num(casa.kwhMese), 168, 214, F18, BIANCO); testo("nel mese", 168, 231, F12, GRIGIO);
}
void qGrafico(bool) {
  sfondo(NERO, NERO); float a, b; estremi(storia.watt, storia.n, a, b); testo(hm(), 12, 38, N54, BIANCO, 0); testo(data(), 228, 24, F14, accento, 2); testo(String((int)casa.watt) + " W", 228, 48, F18, peso(casa.watt), 2);
  for (int i = 0; i < 4; i++) tela.drawFastHLine(8, 94 + i * 34, 224, rgb(22, 26, 34));
  grafico(storia.watt, storia.n, 8, 94, 224, 102, AMBRA, 0, max(500.0f, b)); if (storia.n < 2) testo("carico le ultime 24 ore", 120, 145, F14, GRIGIO); else testo("massimo " + String((int)b) + " W", 12, 82, F12, GRIGIO, 0);
  testo("24 ore fa", 10, 206, F12, GRIGIO, 0); testo("adesso", 230, 206, F12, GRIGIO, 2); testo(num(casa.kwh, 1) + " kWh oggi  ·  " + num(casa.kwhMese) + " nel mese", 120, 227, F12, BIANCO);
}
void qBolle(bool) {
  sfondo(rgb(6, 10, 26), NERO); static const int X[] = {120, 52, 188, 62, 180, 122}, Y[] = {122, 100, 108, 178, 182, 206}; static const uint16_t C[] = {AMBRA, CIANO, ROSA, VERDE, VIOLA, BLU};
  testo(hm(), 12, 26, F34, BIANCO, 0); testo(String((int)casa.watt) + " W", 228, 26, F24, peso(casa.watt), 2); if (attesa()) return; float tot = max(1.0f, casa.watt);
  for (int i = min(6, casa.nCirc) - 1; i >= 0; i--) { auto& v = casa.circuiti[i]; float r = constrain(15 + 62 * sqrtf(max(0.0f, v.v) / tot), 15.0f, i ? 38.0f : 52.0f), o = ora_ms / 1000.0f + i * 1.7f; int x = X[i] + sinf(o) * 4, y = Y[i] + cosf(o * .8f) * 4;
    cerchio(x, y, r + 2, mischia(C[i], BIANCO, .3)); cerchio(x, y, r, mischia(C[i], NERO, .55)); cerchio(x - r * .35f, y - r * .4f, r * .16f, mischia(C[i], BIANCO, .5)); if (r > 24) { String nm = v.nome; while (nm.length() > 3 && largo(nm, F12) > r * 1.8f) nm.remove(nm.length() - 1); testo(nm, x, y - 7, F12, BIANCO); testo(String((int)v.v), x, y + 9, F18, BIANCO); } else testo(String((int)v.v), x, y, F12, BIANCO); }
}
void qStanze(bool) {
  sfondo(NERO, NERO); auto Q = [](int n, const char* s, float t, float u) { int x = n % 2 * 121, y = n / 2 * 121; uint16_t c = caldo(t); for (int j = 0; j < 119; j++) tela.drawFastHLine(x, y + j, 119, mischia(c, NERO, n < 2 ? .5f + j / 300.0f : .9f - j / 300.0f)); int X = n % 2 ? 230 : 10, al = n % 2 ? 2 : 0; testo(s, X, y + (n < 2 ? 16 : 104), F14, BIANCO, al); testo(gradi(t, 1), X, y + (n < 2 ? 40 : 80), F24, BIANCO, al); testo(num(u) + "%", X, y + (n < 2 ? 62 : 58), F12, mischia(BIANCO, c, .3), al); };
  Q(0, "Fuori", casa.fuoriT, casa.fuoriU); for (int i = 0; i < 3; i++) if (i < casa.nStanze) Q(i + 1, casa.stanze[i].nome, casa.stanze[i].t, casa.stanze[i].u); else Q(i + 1, "--", NAN, NAN);
  cerchio(120, 120, 53, NERO); cerchio(120, 120, 49, SCURO); testo(hm(), 120, 114, F34, BIANCO); testo(data(), 120, 139, F12, accento);
}
void qTermostato(bool) {
  bool s = !strcmp(casa.termFa, "scalda"); float f = s ? .5f + .5f * sinf(ora_ms / 500.0f) : 0; sfondo(mischia(rgb(8, 10, 18), rgb(110, 34, 0), f * .5f + (s ? .3f : 0)), NERO);
  auto G = [](float t) { return 225 + 270 * constrain((t - 15) / 10, 0.0f, 1.0f); }; anello(120, 120, 96, 112, 225, 495, SCURO, SCURO); if (!isnan(casa.termT)) anello(120, 120, 96, 112, 225, G(casa.termT) + .1f, BLU, caldo(casa.termT)); if (!isnan(casa.termSet)) lancetta(G(casa.termSet), 90, 117, 3, BIANCO);
  testo(hm(), 120, 62, F24, GRIGIO); testo(gradi(casa.termT, 1), 120, 110, casa.valida ? N54 : F34, BIANCO); testo("richiesti " + gradi(casa.termSet, 1), 120, 148, F14, GRIGIO); icona(s ? I_FUOCO : I_TERMO, 120, 180, s ? AMBRA : GRIGIO, 1.1); testo(casa.termFa[0] ? casa.termFa : "--", 120, 212, F14, s ? AMBRA : GRIGIO);
}
void qBalcone(bool) {
  sfondo(rgb(6, 34, 66), rgb(2, 8, 18)); testo("Balcone", 12, 18, F14, CIANO, 0); testo(hm(), 228, 22, F24, BIANCO, 2); testo(gradi(casa.fuoriT, 1), 12, 68, N54, BIANCO, 0); if (casa.meteo[0]) iconaMeteo(casa.meteo, 198, 70, 1.3, buio());
  float a, b; estremi(storia.fuori, storia.n, a, b); if (storia.n > 1) { testo("min " + gradi(a, 1) + "   max " + gradi(b, 1) + " in 24 ore", 12, 106, F12, GRIGIO, 0); grafico(storia.fuori, storia.n, 8, 120, 224, 62, CIANO, a - .5f, b + .5f); } else testo("carico le ultime 24 ore", 120, 150, F14, GRIGIO);
  auto V = [](int x, const String& v, const char* n) { testo(v, x, 205, F18, BIANCO); testo(n, x, 225, F12, GRIGIO); }; V(42, num(casa.fuoriU) + "%", "umidità"); V(120, num(casa.pioggiaOggi, 1), "mm di pioggia"); V(202, num(casa.press), "hPa");
}
void qSettimana(bool) {
  sfondo(rgb(14, 40, 78), rgb(4, 10, 26)); testo(hm(), 12, 38, N54, BIANCO, 0); testo(gradi(casa.fuoriT, 1), 228, 26, F24, BIANCO, 2); testo("adesso fuori", 228, 50, F12, GRIGIO, 2); if (attesa()) return;
  int mn = 99, mx = -99; for (int i = 0; i < casa.nPrev; i++) { mn = min(mn, casa.prev[i].min); mx = max(mx, casa.prev[i].max); } float s = max(1, mx - mn);
  for (int i = 0; i < casa.nPrev; i++) { auto& g = casa.prev[i]; int y = 84 + i * 33; testo(i ? g.nome : "oggi", 12, y, F14, i ? BIANCO : accento, 0); iconaMeteo(g.c, 68, y, .62); if (g.pioggia >= 20) testo(String(g.pioggia) + "%", 88, y, F12, CIANO, 0); testo(gradi(g.min), 144, y, F14, GRIGIO, 2); int x0 = 150 + 48 * (g.min - mn) / s, x1 = 150 + 48 * (g.max - mn) / s; tela.fillSmoothRoundRect(150, y - 2, 52, 5, 2, SCURO); tela.fillSmoothRoundRect(x0, y - 2, max(5, x1 - x0 + 4), 5, 2, caldo((g.min + g.max) / 2)); testo(gradi(g.max), 234, y, F14, BIANCO, 2); }
}
void qSole(bool) {
  tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min, al = casa.alba, tr = casa.tramonto; bool g = m >= al && m <= tr; sfondo(g ? rgb(24, 84, 160) : rgb(8, 10, 40), g ? rgb(255, 170, 90) : rgb(30, 16, 60));
  if (!g) for (int i = 0; i < 40; i++) punto((i * 97) % 240, (i * 53) % 140, mischia(NERO, BIANCO, .4f + .6f * fabsf(sinf(ora_ms / 900.0f + i))));
  float k = g ? (m - al) / (float)max(1, tr - al) : fmodf(m - tr + 1440, 1440) / max(1, 1440 - tr + al); for (int i = 0; i <= 40; i++) { float q = i / 40.0f * PI; punto(120 - cosf(q) * 100, 158 - sinf(q) * 96, BIANCO); }
  float x = 120 - cosf(k * PI) * 100, y = 158 - sinf(k * PI) * 96; if (g) for (int i = 4; i > 0; i--) cerchio(x, y, 9 + i * 4, mischia(rgb(255, 210, 90), rgb(90, 130, 150), i * .2f)); cerchio(x, y, 11, g ? rgb(255, 226, 120) : rgb(222, 228, 250)); if (!g) cerchio(x + 5, y - 3, 9, rgb(16, 12, 48));
  tela.fillRect(0, 158, 240, 82, g ? rgb(14, 46, 40) : rgb(6, 8, 20)); testo(hm(), 120, 118, N54, BIANCO); testo("alba " + oraMin(al), 12, 176, F14, BIANCO, 0); testo("tramonto " + oraMin(tr), 228, 176, F14, BIANCO, 2); int r = g ? tr - m : (al - m + 1440) % 1440; testo((g ? "ancora luce per " : "fa giorno tra ") + String(r / 60) + " h " + (r % 60) + " min", 120, 208, F14, g ? AMBRA : CIANO);
}
void qElettro(bool) {
  sfondo(NERO, NERO); static const uint16_t C[] = {CIANO, ROSA, VERDE, AMBRA}; int va = 0;
  for (int i = 0; i < 3; i++) { int r = 112 - i * 17; anello(120, 120, r - 13, r, 0, 360, mischia(C[i], NERO, .8), mischia(C[i], NERO, .8)); if (i < casa.nElettro && casa.elettro[i].va) anello(120, 120, r - 13, r, 0, 3.599f * constrain(casa.elettro[i].perc, 2, 100), mischia(C[i], NERO, .3), C[i]); }
  testo(hm(), 120, 88, F34, BIANCO); for (int i = 0; i < 3 && i < casa.nElettro; i++) { auto& e = casa.elettro[i]; if (e.va) va++; int y = 116 + i * 17; testo(e.nome, 72, y, F12, e.va ? C[i] : GRIGIO, 0); testo(e.va ? String(e.resta) + "'" : "-", 168, y, F12, BIANCO, 2); } if (casa.valida && !va) testo("tutto fermo", 120, 172, F12, GRIGIO);
}
void qRadar(bool) {
  uint16_t v = rgb(60, 255, 130), s = rgb(12, 70, 36); sfondo(rgb(0, 16, 8), NERO); for (int r = 38; r <= 114; r += 38) anello(120, 120, r, r + 1, 0, 360, s, s); tela.drawFastVLine(120, 6, 228, s); tela.drawFastHLine(6, 120, 228, s);
  float a = fmodf(ora_ms * .09f, 360), R = 1; for (int i = 0; i < 24; i++) lancetta(a - i * 1.8f, 0, 113, 1.5, mischia(rgb(0, 12, 6), v, .5f - i / 48.0f)); for (int i = 0; i < casa.nVoli; i++) R = max(R, (float)casa.voli[i].dist);
  for (int i = 0; i < casa.nVoli; i++) { auto& f = casa.voli[i]; float g = f.dir * DEG_TO_RAD, d = 60 + 44 * f.dist / R, h = f.rotta * DEG_TO_RAD; int x = 120 + sinf(g) * d, y = 120 - cosf(g) * d; tela.fillTriangle(x + sinf(h) * 9, y - cosf(h) * 9, x + sinf(h + 2.5f) * 7, y - cosf(h + 2.5f) * 7, x + sinf(h - 2.5f) * 7, y - cosf(h - 2.5f) * 7, BIANCO); testo(f.nome, constrain(x, 32, 208), y + (y > 120 ? -14 : 14), F12, v); }
  scheda(66, 97, 108, 46, rgb(0, 24, 12), 12); testo(hm(), 120, 113, F34, BIANCO); testo(!casa.valida ? "--" : casa.nVoli ? String(casa.nVoli) + (casa.nVoli > 1 ? " aerei" : " aereo") : String("cielo libero"), 120, 134, F12, v);
}
void qVinile(bool) {
  static float g = 0; bool va = !strcmp(casa.suona, "playing"); if (va) g = fmodf(g + dt * 200, 360); sfondo(rgb(40, 18, 34), rgb(8, 4, 10)); int cx = 84, cy = 104; cerchio(cx, cy, 82, rgb(12, 12, 14)); for (int r = 38; r < 80; r += 5) anello(cx, cy, r, r + 1, 0, 360, rgb(32, 32, 38), rgb(32, 32, 38));
  for (int k = 0; k < 2; k++) anello(cx, cy, 36, 80, g + k * 180, g + k * 180 + 16, rgb(44, 44, 52), rgb(26, 26, 30), false); cerchio(cx, cy, 30, accento); testo("LP", cx + sinf(g * DEG_TO_RAD) * 15, cy - cosf(g * DEG_TO_RAD) * 15, F12, NERO); cerchio(cx, cy, 4, NERO);
  float b = va ? 16 : 0; b *= DEG_TO_RAD; tela.drawWideLine(196, 70, 196 - sinf(b) * 98, 70 + cosf(b) * 98, 2, rgb(200, 204, 214)); cerchio(196, 70, 8, rgb(150, 156, 170)); testo(hm(), 230, 24, F34, BIANCO, 2);
  scurisci(0, 188, 240, 52, 2); testoBox(casa.titolo[0] ? casa.titolo : "Niente in riproduzione", 6, 204, 228, 1, F18, BIANCO, 1); testoBox(casa.artista[0] ? casa.artista : casa.lettore, 6, 226, 228, 1, F14, GRIGIO, 1);
}
void qAgenda(bool) {
  tm t = adesso(); sfondo(rgb(16, 16, 22), NERO); scheda(10, 10, 74, 78, BIANCO, 12); tela.fillSmoothRoundRect(10, 10, 74, 24, 12, ROSSO); tela.fillRect(10, 24, 74, 10, ROSSO); testo(GG[t.tm_wday], 47, 23, F14, BIANCO); testo(String(t.tm_mday), 47, 60, F34, NERO); testo(hm(), 232, 40, N54, BIANCO, 2); testo(MM[t.tm_mon] + String(" ") + (t.tm_year + 1900), 232, 78, F14, GRIGIO, 2);
  int y = 114; auto R = [&](Icona i, uint16_t c, const String& a) { if (y > 230) return; icona(i, 24, y, c, .8); testoBox(a, 46, y, 186, 1, F14, BIANCO, 0); y += 29; };
  if (casa.nPrev) R(I_TERMO, CIANO, "Oggi da " + gradi(casa.prev[0].min) + " a " + gradi(casa.prev[0].max) + (casa.prev[0].pioggia >= 30 ? ", pioggia " + String(casa.prev[0].pioggia) + "%" : String(""))); if (casa.rifiuti[0]) R(I_CASA, VERDE, casa.rifiuti);
  int n = 0; for (int i = 0; i < casa.nElettro; i++) if (casa.elettro[i].va) { n++; R(I_TIMER, AMBRA, String(casa.elettro[i].nome) + ": " + casa.elettro[i].resta + " min"); } if (casa.golfPerc >= 0) R(I_AUTO, ROSSO, AUTO ": " + String(casa.golfKm) + " km rimasti"); if (nAvvisi) R(I_CAMPANA, AMBRA, avvisi[0].testo); else if (!n) R(I_STELLA, GRIGIO, "Nessun avviso"); attesa();
}
void qPianta(bool) {                                     // schizzo delle stanze: si accende quella con la luce accesa
  sfondo(rgb(8, 14, 30), rgb(2, 4, 10)); testo(hm(), 12, 24, F34, BIANCO, 0); testo(casa.valida ? String(__builtin_popcount(casa.luci)) + (__builtin_popcount(casa.luci) == 1 ? " luce accesa" : " luci accese") : "--", 230, 24, F14, casa.luci ? AMBRA : GRIGIO, 2);
  auto S = [](int x, int y, int w, int h, const char* n, bool on, float t) { uint16_t l = rgb(90, 150, 230); tela.fillRect(x, y, w, h, on ? rgb(120, 84, 20) : rgb(14, 24, 46)); if (on) for (int r = 5; r > 0; r--) cerchio(x + w / 2, y + h / 2, r * min(w, h) / 11, mischia(AMBRA, rgb(120, 84, 20), r / 6.0f)); tela.drawRect(x, y, w, h, l); tela.drawRect(x + 1, y + 1, w - 2, h - 2, l); testo(n, x + 8, y + 14, F12, BIANCO, 0); if (!isnan(t)) testo(gradi(t, 1), x + w - 8, y + h - 14, F14, on ? BIANCO : caldo(t), 2); };
  auto T = [](int i) { return i < casa.nStanze ? casa.stanze[i].t : NAN; }; S(8, 50, 98, 84, "Camera", casa.luci & (8 | 16 | 128), T(1)); S(104, 50, 56, 84, "Bagno", false, T(2)); S(158, 50, 74, 84, "Cucina", casa.luci & (2 | 32 | 64), NAN); S(8, 132, 160, 72, "Sala", casa.luci & (1 | 4), T(0)); S(166, 132, 66, 72, "Balcone", casa.luci & 256, casa.fuoriT); testo(casa.cuoce ? "si cucina" : casa.gente ? "casa abitata" : "casa vuota", 120, 223, F14, casa.cuoce ? AMBRA : GRIGIO);
}

// ================================================================ AUTO
static void barraBenzina(int x, int y, int w) { int n = 12, q = lroundf(casa.golfPerc * n / 100.0f); for (int i = 0; i < n; i++) tela.fillSmoothRoundRect(x + i * w / n, y, w / n - 3, 12, 2, i < q ? (q < 3 ? ROSSO : i < 3 ? AMBRA : BIANCO) : rgb(50, 52, 60)); }
void qGti(bool) {
  sfondo(rgb(18, 18, 22), NERO); for (int r = 0; r < 7; r++) for (int c = 0; c < 9; c++) { float x = c * 30 + (r % 2) * 15, y = r * 26 + 4; for (int k = 0; k < 6; k++) { float a = k * 60 * DEG_TO_RAD, b = a + 60 * DEG_TO_RAD; tela.drawLine(x + sinf(a) * 15, y + cosf(a) * 15, x + sinf(b) * 15, y + cosf(b) * 15, rgb(44, 46, 54)); } }
  tela.fillRect(0, 126, 240, 4, ROSSO); tela.fillRect(0, 130, 240, 110, rgb(10, 10, 13)); testo(hm(), 120, 72, N78, BIANCO); testo(maiusc(AUTO), 14, 148, F18, ROSSO, 0); testo(casa.golfViaggia ? "in viaggio" : "parcheggiata", 226, 148, F14, casa.golfViaggia ? VERDE : GRIGIO, 2); if (attesa()) return;
  testo(String(casa.golfKm), 14, 182, F34, BIANCO, 0); testo("km rimasti", 20 + largo(String(casa.golfKm), F34), 188, F14, GRIGIO, 0); testo(num(casa.golfL, 1) + " litri", 226, 188, F14, BIANCO, 2); barraBenzina(14, 212, 216);
}
void qCruscotto(bool) {
  tm t = adesso(); sfondo(rgb(12, 14, 20), NERO); auto D = [](int cx, int n, uint16_t c) { cerchio(cx, 84, 62, rgb(48, 52, 62)); cerchio(cx, 84, 58, rgb(8, 9, 13)); for (int i = 0; i <= n; i++) lancetta(225 + i * 270.0f / n, i % 2 ? 50 : 46, 55, i % 2 ? .8 : 1.6, c, cx, 84); };
  float s = t.tm_sec, m = t.tm_min; D(62, 12, BIANCO); D(178, 8, BIANCO); testo("min", 62, 116, F12, GRIGIO); testo(due(m), 62, 62, F18, BIANCO); lancetta(225 + (m + s / 60) * 4.5f, -8, 48, 2.2, ROSSO, 62, 84); cerchio(62, 84, 7, rgb(60, 64, 74));
  testo("E", 142, 116, F12, ROSSO); testo("F", 214, 116, F12, BIANCO); testo(casa.golfPerc < 0 ? "--" : String(casa.golfPerc) + "%", 178, 104, F14, BIANCO); lancetta(225 + max(0, casa.golfPerc) * 2.7f, -8, 48, 2.2, casa.golfPerc < 15 ? AMBRA : ROSSO, 178, 84); cerchio(178, 84, 7, rgb(60, 64, 74)); icona(I_GOCCIA, 178, 134, casa.golfPerc < 15 ? AMBRA : GRIGIO, .6);
  scheda(12, 156, 216, 76, rgb(20, 23, 31), 12); testo(hm(), 24, 182, F34, BIANCO, 0); testo(String(casa.golfKm) + " km", 216, 178, F24, BIANCO, 2); testo(data(), 24, 214, F14, GRIGIO, 0); testo(String((int)casa.golfTot) + " km totali", 216, 214, F14, GRIGIO, 2);
}
void qContakm(bool) {                                    // rulli meccanici: la cifra scivola mentre cambia
  tm t = adesso(); timeval tv; gettimeofday(&tv, nullptr); float f = t.tm_sec + tv.tv_usec / 1e6f; sfondo(rgb(34, 30, 26), rgb(10, 8, 7));
  auto R = [](int x, int y, int w, int h, Car c, int cifra, float giro, int mod, uint16_t fondo, uint16_t ink) { for (int j = 0; j < h; j++) { float q = fabsf(j - h / 2.0f) / (h / 2.0f); tela.drawFastHLine(x, y + j, w, mischia(fondo, NERO, q * q * .8f)); } tela.setClipRect(x, y, w, h); testo(String(cifra), x + w / 2, y + h / 2 - giro * h, c, ink); if (giro > 0) testo(String((cifra + 1) % mod), x + w / 2, y + h / 2 + h - giro * h, c, ink); tela.clearClipRect(); };
  int hh = t.tm_hour, mm = t.tm_min; float g = f > 59 ? f - 59 : 0; uint16_t n = rgb(28, 28, 30), av = rgb(240, 232, 210); R(14, 44, 48, 76, N54, hh / 10, 0, 10, n, av); R(65, 44, 48, 76, N54, hh % 10, 0, 10, n, av); R(127, 44, 48, 76, N54, mm / 10, mm % 10 == 9 ? g : 0, 6, n, av); R(178, 44, 48, 76, N54, mm % 10, g, 10, av, rgb(170, 20, 20)); cerchio(120, 70, 3, av); cerchio(120, 94, 3, av); testo(data(), 120, 24, F14, av);
  testo("chilometri percorsi", 120, 142, F12, GRIGIO); long k = casa.golfTot; for (int i = 5; i >= 0; i--) { R(27 + i * 31, 156, 28, 38, F24, k % 10, 0, 10, n, av); k /= 10; } testo(casa.valida ? "benzina per " + String(casa.golfKm) + " km" : "aspetto i dati di casa", 120, 216, F14, AMBRA);
}
void qViaggio(bool) {
  sfondo(rgb(4, 30, 26), NERO); auto& g = casa.viaggio; testo(hm(), 12, 26, F34, BIANCO, 0); testo("ultimo viaggio", 228, 26, F14, GRIGIO, 2); float k = constrain(g.kmL / 25, 0.01f, 1.0f); anello(120, 142, 72, 88, 240, 480, SCURO, SCURO); if (g.kmL > 0) anello(120, 142, 72, 88, 240, 240 + 240 * k, ROSSO, g.kmL < 12 ? AMBRA : VERDE);
  testo(g.kmL > 0 ? num(g.kmL, 1) : "--", 120, 128, F34, BIANCO); testo("km al litro", 120, 154, F14, GRIGIO); auto V = [](int x, const String& a, const char* b) { testo(a, x, 207, F18, BIANCO); testo(b, x, 227, F12, GRIGIO); }; V(42, casa.golfUltimo[0] ? String(casa.golfUltimo) : "--", "percorsi"); V(120, String(g.minuti) + "'", "al volante"); V(198, num(g.euro, 2) + " €", "di benzina");
}
void qScadenze(bool) {
  sfondo(rgb(20, 14, 30), NERO); testo(hm(), 12, 28, F34, BIANCO, 0); testo("scadenze " AUTO, 228, 28, F14, GRIGIO, 2); if (attesa()) return; const char* N[] = {"Bollo", "Assicurazione", "Revisione", "Tagliando"}; const char* D[] = {casa.scade[0], casa.scade[1], casa.scade[2], casa.golfTagliando};
  for (int i = 0; i < 4; i++) { int d = giorniA(D[i]), y = 60 + i * 45; if (d == 99999) { testo(N[i], 12, y + 8, F14, GRIGIO, 0); continue; } uint16_t c = d < 0 ? ROSSO : d < 30 ? AMBRA : VERDE; testo(N[i], 12, y + 8, F14, BIANCO, 0); testo(d < 0 ? "scaduto da " + String(-d) + " g" : d > 365 ? "tra " + num(d / 30.4f) + " mesi" : "tra " + String(d) + " giorni", 228, y + 8, F14, c, 2); barra(12, y + 23, 216, 7, d < 0 ? 1 : constrain(1 - d / 365.0f, .04f, 1.0f), c); }
}
void qPompa(bool) {                                      // il display del distributore con l'ultimo rifornimento
  sfondo(rgb(200, 30, 36), rgb(110, 10, 16)); auto& r = casa.pieno; testo(hm(), 12, 24, F34, BIANCO, 0); testo("ultimo pieno", 228, 16, F12, BIANCO, 2); testo(r.data, 228, 34, F14, BIANCO, 2);
  auto L = [](int y, const String& v, const char* u) { scheda(10, y, 220, 50, rgb(188, 204, 160), 6); testo(v, 146, y + 26, F34, rgb(22, 32, 20), 2); testo(u, 156, y + 28, F18, rgb(50, 66, 44), 0); }; L(50, num(r.euro, 2), "euro"); L(105, num(r.litri, 2), "litri"); L(160, num(r.prezzo, 3), "€/litro"); testo("nel serbatoio " + num(casa.golfL, 1) + " litri", 120, 225, F14, BIANCO);
}
