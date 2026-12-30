// Quadranti da toccare: ognuno ha zone, tasti o oggetti che cambiano i dati mostrati. La pressione lunga resta alla galleria.
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
#include <Preferences.h>
static const char* GG[] = {"domenica", "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato"};
static const char* MM[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
static String due(int n) { char b[4]; snprintf(b, 4, "%02d", n % 100); return b; }
static String hm() { tm t = adesso(); return due(t.tm_hour) + ":" + due(t.tm_min); }
static String oraMin(int m) { return String(m / 60) + ":" + due(m % 60); }
static String num(float v, int d = 0) { if (isnan(v)) return "--"; String s(v, (unsigned)d); s.replace('.', ','); return s; }
static String gradi(float v, int d = 0) { return num(v, d) + "°"; }
static bool buio() { tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min; return m < casa.alba || m > casa.tramonto; }
static uint16_t caldo(float t) { return isnan(t) ? GRIGIO : t < 10 ? mischia(rgb(90, 130, 255), CIANO, constrain(t / 10, 0.0f, 1.0f)) : t < 21 ? mischia(CIANO, VERDE, (t - 10) / 11) : mischia(VERDE, rgb(255, 90, 40), min(1.0f, (t - 21) / 7)); }
static bool zona(int x, int y, int w, int h) { if (!toccato(x, y, w, h)) return false; vibra(14); return true; }
static void riga(int y, const char* a, const String& b, uint16_t c = BIANCO) { testo(a, 16, y, F14, GRIGIO, 0); testo(b, 224, y, F14, c, 2); }
static void puntini(int n, int i, int y) { for (int k = 0; k < n; k++) cerchio(120 + (k - (n - 1) / 2.0f) * 12, y, k == i ? 4 : 2.5, k == i ? accento : GRIGIO); }

// ---------------------------------------------------------------- Schede: quattro tasti in basso; toccando l'ora cambia cosa dice
void vSchede(bool pr) {
  static int s = 0, o = 0; static float entra = 0; if (pr) entra = 1; entra *= .72f; if (entra > .02f) fps = 40;
  static const Icona I[] = {I_CASA, I_METEO, I_AUTO, I_MUSICA}; static const uint16_t C[] = {CIANO, AMBRA, ROSSO, ROSA}; tm t = adesso();
  sfondo(mischia(C[s], NERO, .8), NERO);
  String a = o == 0 ? hm() : o == 1 ? String(t.tm_mday) + " " + MM[t.tm_mon] : o == 2 ? hm() + ":" + due(t.tm_sec) : String(energia.percento) + "% batteria";
  if (o) testo(a, 120, 36, largo(a, F34) < 225 ? F34 : F24, BIANCO); else testo(a, 120, 36, N54, BIANCO); testo(o == 1 ? GG[t.tm_wday] : o == 3 ? String(passiOggi()) + " passi" : String(GG[t.tm_wday]) + " " + t.tm_mday, 120, 68, F14, C[s]);
  if (zona(0, 0, 240, 80)) o = (o + 1) % 4; if (o == 2) fps = max(fps, 4);
  for (int i = 0; i < 4; i++) { int x = 6 + i * 58; scheda(x, 194, 54, 42, i == s ? C[i] : CARTA, 14); icona(I[i], x + 27, 215, i == s ? NERO : BIANCO, .85); if (zona(x, 190, 56, 50) && s != i) { s = i; entra = 1; } }
  int y = 100 + entra * 30; if (!casa.valida) { testo("aspetto i dati di casa", 120, 130, F14, GRIGIO); return; }
  if (s == 0) { riga(y, "Consumo adesso", String((int)casa.watt) + " W", VERDE); riga(y + 27, "Oggi", num(casa.kwh, 1) + " kWh"); if (casa.nStanze) riga(y + 54, casa.stanze[0].nome, gradi(casa.stanze[0].t, 1), caldo(casa.stanze[0].t)); int n = __builtin_popcount(casa.luci); riga(y + 81, "Luci accese", n ? String(n) : String("nessuna"), n ? AMBRA : BIANCO); }
  else if (s == 1) { iconaMeteo(casa.meteo, 50, y + 22, 1.3, buio()); testo(gradi(casa.fuoriT, 1), 224, y + 14, F34, BIANCO, 2); testo(num(casa.fuoriU) + "% umidità", 224, y + 42, F12, GRIGIO, 2); if (casa.nPrev > 1) { auto& g = casa.prev[1]; riga(y + 64, "Domani", gradi(g.min) + " / " + gradi(g.max)); riga(y + 85, "Pioggia domani", String(g.pioggia) + "%", g.pioggia > 40 ? CIANO : BIANCO); } }
  else if (s == 2) { riga(y, "Autonomia", String(casa.golfKm) + " km"); barra(16, y + 14, 208, 8, max(0, casa.golfPerc) / 100.0f, casa.golfPerc < 15 ? ROSSO : VERDE); riga(y + 38, "Nel serbatoio", num(casa.golfL, 1) + " litri"); riga(y + 62, "Ultimo viaggio", num(casa.viaggio.kmL, 1) + " km/l", VERDE); riga(y + 85, "Batteria", num(casa.golfBatt, 1) + " V"); }
  else { bool va = !strcmp(casa.suona, "playing"); testoBox(casa.titolo[0] ? casa.titolo : "Niente in riproduzione", 12, y, 216, 1, F18, BIANCO, 1); testoBox(casa.artista, 12, y + 22, 216, 1, F14, GRIGIO, 1); static const char* k[] = {"prima", "play", "dopo"}; for (int i = 0; i < 3; i++) { int x = 60 + i * 60; cerchio(x, 160, 23, i == 1 ? ROSA : CARTA);
      if (i == 1 && va) { tela.fillRect(x - 8, 151, 5, 18, NERO); tela.fillRect(x + 3, 151, 5, 18, NERO); } else { int d = i ? 1 : -1; tela.fillTriangle(x - 6 * d, 151, x - 6 * d, 169, x + 9 * d, 160, i == 1 ? NERO : BIANCO); if (i != 1) tela.fillRect(x + (d > 0 ? 8 : -10), 151, 3, 18, BIANCO); } if (zona(x - 28, 134, 56, 54)) comando("musica", k[i]); } }
}

// ---------------------------------------------------------------- Quattro zone: un quarto di schermo ciascuna, toccandola si apre a tutto schermo
void vZone(bool pr) {
  static int z = 0, aperta = -1; static float k = 0; if (pr) { aperta = -1; k = 0; } if (aperta >= 0) k += (1 - k) * .3f; else k *= .65f; if (k > .01f && k < .99f) fps = 40;
  static const uint16_t C[] = {rgb(0, 96, 110), rgb(112, 74, 0), rgb(126, 20, 30), rgb(62, 34, 118)}; static const Icona I[] = {I_FULMINE, I_METEO, I_AUTO, I_TERMO}; static const char* N[] = {"watt", "fuori", "km", "in casa"};
  tela.fillScreen(NERO); String v[] = {String((int)casa.watt), gradi(casa.fuoriT), String(casa.golfKm), casa.nStanze ? gradi(casa.stanze[0].t) : String("--")};
  for (int i = 0; i < 4; i++) { int x = i % 2 * 121, y = i / 2 * 121, cx = i % 2 ? 188 : 52, y0 = i / 2 ? 198 : 26; tela.fillRect(x, y, 119, 119, C[i]); icona(I[i], cx, y0, BIANCO, .9); testo(v[i], cx, i / 2 ? 166 : 58, F24, BIANCO); testo(N[i], cx, i / 2 ? 224 : 84, F12, BIANCO); }
  cerchio(120, 120, 47, NERO); testo(hm(), 120, 114, F24, BIANCO); testo(String(adesso().tm_mday) + " " + String(MM[adesso().tm_mon]).substring(0, 3), 120, 137, F12, accento);
  if (aperta < 0) { if (dito.tap && hypotf(dito.x - 120, dito.y - 120) < 44) { dito.tap = false; apri("Calendario"); return; } for (int i = 0; i < 4; i++) if (zona(i % 2 * 120, i / 2 * 120, 120, 120)) { z = aperta = i; fps = 40; } }
  else if (zona(0, 0, 240, 240)) { aperta = -1; fps = 40; } if (k < .02f) return;
  int cx = z % 2 ? 240 : 0, cy = z / 2 ? 240 : 0, w = 120 + 120 * k, x = cx ? 240 - w : 0, y = cy ? 240 - w : 0; tela.fillRect(x, y, w, w, C[z]); if (k < .85f) return;
  icona(I[z], 28, 26, BIANCO); testo(hm(), 226, 26, F24, BIANCO, 2); testo("tocca per chiudere", 120, 230, F12, mischia(BIANCO, C[z], .4)); auto R = [](int y, const String& a, const String& b) { testo(a, 16, y, F14, BIANCO, 0); testo(b, 224, y, F18, BIANCO, 2); };
  if (z == 0) { testo(String((int)casa.watt) + " W", 120, 68, F34, BIANCO); for (int i = 0; i < min(4, casa.nCirc); i++) R(108 + i * 28, casa.circuiti[i].nome, String((int)casa.circuiti[i].v) + " W"); }
  if (z == 1) { testo(gradi(casa.fuoriT, 1), 80, 72, F34, BIANCO); iconaMeteo(casa.meteo, 178, 72, 1.2, buio()); for (int i = 1; i < min(5, casa.nPrev); i++) { auto& g = casa.prev[i]; R(84 + i * 28, g.nome, gradi(g.min) + "  " + gradi(g.max)); iconaMeteo(g.c, 96, 84 + i * 28, .6); } }
  if (z == 2) { testo(String(casa.golfKm) + " km", 120, 68, F34, BIANCO); R(108, "Benzina", num(casa.golfL, 1) + " litri"); R(136, "Ultimo viaggio", casa.golfUltimo); R(164, "Consumo", num(casa.viaggio.kmL, 1) + " km/l"); R(192, "Totale", num(casa.golfTot) + " km"); }
  if (z == 3) { testo("Le stanze", 120, 66, F24, BIANCO); for (int i = 0; i < casa.nStanze; i++) R(104 + i * 30, casa.stanze[i].nome, gradi(casa.stanze[i].t, 1) + "  " + num(casa.stanze[i].u) + "%"); R(104 + casa.nStanze * 30, "Termostato", gradi(casa.termSet, 1)); }
}

// ---------------------------------------------------------------- Casa viva: si tocca una stanza, sotto compaiono i suoi dati e le sue luci
void vCasa(bool pr) {
  static int s = 3; static uint16_t finta = 0; static uint32_t finoA = 0; if (pr) finoA = 0; if ((int32_t)(ora_ms - finoA) > 0) finta = casa.luci;
  static const struct { const char* n; int x, y, w, h, st; int8_t l[3]; } S[] = {{"Camera", 8, 46, 92, 62, 1, {3, 4, 7}}, {"Bagno", 98, 46, 58, 62, 2, {-1, -1, -1}}, {"Cucina", 154, 46, 78, 62, -1, {1, 5, 6}}, {"Sala", 8, 106, 148, 56, 0, {0, 2, -1}}, {"Balcone", 154, 106, 78, 56, 3, {8, -1, -1}}};
  static const char* L[] = {"Sala", "Cucina", "Tavolo", "Camera", "Faro", "Cappa", "LED", "Lampada", "Albero"};
  sfondo(rgb(8, 14, 30), rgb(2, 4, 10)); testo(hm(), 12, 24, F34, BIANCO, 0); int n = __builtin_popcount(finta); testo(n ? String(n) + (n > 1 ? " luci" : " luce") : String("tutto spento"), 230, 24, F14, n ? AMBRA : GRIGIO, 2);
  for (int i = 0; i < 5; i++) { auto& q = S[i]; bool on = false; for (int l : q.l) on |= l >= 0 && (finta >> l & 1); float t = q.st == 3 ? casa.fuoriT : q.st >= 0 && q.st < casa.nStanze ? casa.stanze[q.st].t : NAN;
    tela.fillRect(q.x, q.y, q.w, q.h, on ? rgb(130, 90, 16) : i == s ? rgb(24, 44, 84) : rgb(14, 22, 42)); tela.drawRect(q.x, q.y, q.w, q.h, rgb(90, 150, 230)); testo(q.n, q.x + q.w / 2, q.y + (isnan(t) ? q.h / 2 : 20), F12, BIANCO); if (!isnan(t)) testo(gradi(t, 1), q.x + q.w / 2, q.y + 40, F14, on ? BIANCO : caldo(t)); if (zona(q.x, q.y, q.w, q.h)) s = i; }
  auto& q = S[s]; tela.drawRoundRect(q.x + 1, q.y + 1, q.w - 2, q.h - 2, 4, BIANCO); tela.drawRoundRect(q.x + 2, q.y + 2, q.w - 4, q.h - 4, 3, BIANCO);
  int c = 0; for (int l : q.l) c += l >= 0; float u = q.st == 3 ? casa.fuoriU : q.st >= 0 && q.st < casa.nStanze ? casa.stanze[q.st].u : NAN; testo(String(q.n) + (isnan(u) ? String("") : "  ·  umidità " + num(u) + "%"), 120, 177, F12, GRIGIO); if (!c) { testo("nessuna luce da comandare", 120, 212, F14, GRIGIO); return; }
  for (int i = 0; i < c; i++) { int l = q.l[i], w = (228 - (c - 1) * 6) / c, x = 6 + i * (w + 6); bool on = finta >> l & 1; scheda(x, 190, w, 44, on ? AMBRA : CARTA, 14); testo(L[l], x + w / 2, 212, F14, on ? NERO : BIANCO); if (zona(x, 188, w, 48)) { finta ^= 1 << l; finoA = ora_ms + 4000; comando("luce", String(l), finta >> l & 1 ? "on" : "off"); } }
}

// ---------------------------------------------------------------- Auto viva: ogni strumento, toccato, passa alla misura dopo; il pannello sotto gira pagina
void vGolf(bool) {
  static int a = 0, b = 0, p = 0; static float la = 0, lb = 0; tm t = adesso(); sfondo(rgb(14, 16, 22), NERO); float va, vb; String ta, tb; const char *na, *nb;
  if (a == 0) { va = casa.golfKm / 800.0f; ta = casa.golfKm; na = "km"; } else if (a == 1) { va = casa.viaggio.kmL / 25; ta = num(casa.viaggio.kmL, 1); na = "km al litro"; } else { va = (t.tm_min + t.tm_sec / 60.0f) / 60; ta = due(t.tm_min); na = "minuti"; }
  if (b == 0) { vb = casa.golfPerc / 100.0f; tb = String(casa.golfPerc) + "%"; nb = "benzina"; } else if (b == 1) { vb = casa.golfL / 50; tb = num(casa.golfL, 1); nb = "litri"; } else { vb = (casa.golfBatt - 10) / 5; tb = num(casa.golfBatt, 1); nb = "volt"; }
  la += (constrain(va, 0.0f, 1.0f) - la) * min(1.0f, dt * 7); lb += (constrain(vb, 0.0f, 1.0f) - lb) * min(1.0f, dt * 7);
  auto D = [](int cx, float k, const String& v, const char* n) { cerchio(cx, 72, 60, rgb(48, 52, 62)); cerchio(cx, 72, 57, rgb(8, 9, 13)); for (int i = 0; i <= 10; i++) lancetta(225 + i * 27, i % 5 ? 49 : 44, 54, i % 5 ? .8 : 1.7, i > 8 ? ROSSO : BIANCO, cx, 72); lancetta(225 + k * 270, 26, 47, 2.4, ROSSO, cx, 72); testo(v, cx, 70, F24, BIANCO); testo(n, cx, 104, F12, GRIGIO); };
  D(61, la, ta, na); D(179, lb, tb, nb); if (zona(0, 10, 120, 124)) a = (a + 1) % 3; if (zona(120, 10, 120, 124)) b = (b + 1) % 3;
  scheda(8, 138, 224, 98, rgb(20, 23, 31), 14); if (zona(8, 138, 224, 98)) p = (p + 1) % 4; puntini(4, p, 228);
  if (p == 0) { testo(hm(), 120, 172, N54, BIANCO); testo(casa.golfViaggia ? "in viaggio" : "parcheggiata", 120, 207, F14, casa.golfViaggia ? VERDE : GRIGIO); }
  if (p == 1) { testo("Ultimo viaggio", 120, 156, F14, ROSSO); riga(180, "Strada", casa.golfUltimo); riga(203, "Tempo e benzina", String(casa.viaggio.minuti) + "'   " + num(casa.viaggio.euro, 2) + " €"); }
  if (p == 2) { testo(String("Pieno del ") + casa.pieno.data, 120, 156, F14, ROSSO); riga(180, "Pagato", num(casa.pieno.euro, 2) + " €"); riga(203, "Litri e prezzo", num(casa.pieno.litri, 1) + " a " + num(casa.pieno.prezzo, 3)); }
  if (p == 3) { testo("Contachilometri", 120, 156, F14, ROSSO); testo(num(casa.golfTot), 120, 190, F34, BIANCO); }
}

// ---------------------------------------------------------------- Macchina del tempo: il dito scorre sulle ultime 24 ore; in alto si sceglie cosa guardare
void vTempo(bool) {
  static int s = 0; static float cur = 1; bool su = dito.giu && dito.y0 > 84 && dito.y0 < 180; const float* v = s ? storia.fuori : storia.watt; int n = storia.n; uint16_t c = s ? CIANO : AMBRA; sfondo(mischia(c, NERO, .86), NERO);
  if (su) { cur = constrain((dito.x - 10) / 220.0f, 0.0f, 1.0f); fps = 40; } else if (cur < .999f) { cur += (1 - cur) * min(1.0f, dt * 3); fps = 30; }
  for (int i = 0; i < 2; i++) { int x = 6 + i * 116; scheda(x, 200, 112, 36, i == s ? c : CARTA, 14); testo(i ? "Temperatura" : "Consumi", x + 56, 218, F14, i == s ? NERO : BIANCO); if (zona(x, 196, 114, 44)) s = i; }
  if (n < 2) { testo(hm(), 120, 44, N54, BIANCO); testo("carico le ultime 24 ore", 120, 135, F14, GRIGIO); return; }
  float a = 1e9, b = -1e9; for (int i = 0; i < n; i++) if (!isnan(v[i])) { a = min(a, v[i]); b = max(b, v[i]); } if (!s) a = 0; if (b - a < 1) b = a + 1;
  auto Q = [&](float k) { float f = k * (n - 1); int i = min(n - 2, (int)f); return isnan(v[i]) ? v[i + 1] : isnan(v[i + 1]) ? v[i] : v[i] + (v[i + 1] - v[i]) * (f - i); }; auto Y = [&](float q) { return 178 - 86 * (isnan(q) ? 0 : (q - a) / (b - a)); };
  float yp = Y(Q(0)); for (int i = 0; i < 220; i++) { float k = i / 219.0f, y = Y(Q(k)); uint16_t col = k <= cur ? c : mischia(c, NERO, .7); for (int j = y; j < 180; j++) punto(10 + i, j, mischia(col, NERO, .5f + .45f * (j - y) / 86)); if (i) tela.drawWideLine(9 + i, yp, 10 + i, y, 1.2, col); yp = y; }
  float q = cur > .995f ? (s ? casa.fuoriT : casa.watt) : Q(cur); tm t = adesso(); int m = t.tm_hour * 60 + t.tm_min - (1 - cur) * 1440; bool ieri = m < 0; if (ieri) m += 1440; bool ora = cur > .995f; int x = 10 + 220 * cur;
  tela.drawFastVLine(min(x, 229), 88, 92, BIANCO); cerchio(x, Y(Q(cur)), 6, BIANCO); cerchio(x, Y(Q(cur)), 3.5, c); testo(ora ? hm() : oraMin(m), 12, 38, N54, BIANCO, 0); testo(ora ? "adesso" : ieri ? "ieri" : "oggi", 228, 24, F14, GRIGIO, 2); testo(s ? gradi(q, 1) : String((int)q) + " W", 228, 50, F24, c, 2); if (ora) testo("fai scorrere il dito sul grafico", 120, 76, F12, GRIGIO);
}

// ---------------------------------------------------------------- Giradischi: centro = pausa, ai lati si cambia brano, col dito sull'anello si regola il volume
void vDischi(bool pr) {
  static float g = 0, vol = -1; static uint32_t finoA = 0, mandato = 0; static bool fermo = false, tiro = false; bool va = !strcmp(casa.suona, "playing"); if ((int32_t)(ora_ms - finoA) < 0) va = !fermo; if (pr) { vol = -1; tiro = false; } if (vol < 0 || (!tiro && ora_ms - mandato > 5000)) vol = casa.vol;
  sfondo(rgb(34, 10, 38), NERO); if (va) g = fmodf(g + dt * 180, 360); float r0 = hypotf(dito.x0 - 120, dito.y0 - 112);
  anello(120, 112, 98, 107, 225, 495, CARTA, CARTA); anello(120, 112, 98, 107, 225, 225.1f + 2.7f * constrain(vol, 0.0f, 100.0f), VIOLA, ROSA); cerchio(120, 112, 90, rgb(12, 12, 14)); for (int r = 48; r < 88; r += 6) anello(120, 112, r, r + 1, 0, 360, rgb(34, 34, 40), rgb(34, 34, 40)); for (int k = 0; k < 2; k++) anello(120, 112, 46, 88, g + k * 180, g + k * 180 + 18, rgb(52, 52, 60), rgb(24, 24, 28), false); cerchio(120, 112, 44, va ? accento : GRIGIO);
  testo(hm(), 120, 112, F24, NERO); testo("<", 52, 112, F24, GRIGIO); testo(">", 188, 112, F24, GRIGIO);
  if (dito.giu && r0 > 86 && r0 < 124 && dito.y0 < 180 && (tiro || abs(dito.x - dito.x0) + abs(dito.y - dito.y0) > 8)) { tiro = true; fps = 40; float a = atan2f(dito.x - 120, 112 - dito.y) * RAD_TO_DEG; vol = constrain((a + 135) / 2.7f, 0.0f, 100.0f); testo("volume " + String((int)vol), 120, 172, F14, BIANCO); }
  else if (tiro) { tiro = false; dito.swipe = 0; mandato = ora_ms; comando("musica", "volume", String((int)vol)); vibra(14); }
  if (zona(76, 68, 88, 88)) { fermo = va; finoA = ora_ms + 4000; comando("musica", "play"); } if (zona(22, 62, 54, 100)) { comando("musica", "prima"); brindisi("Brano di prima"); } if (zona(164, 62, 54, 100)) { comando("musica", "dopo"); brindisi("Prossimo brano"); }
  scurisci(0, 200, 240, 40, 2); testoBox(casa.titolo[0] ? casa.titolo : "Niente in riproduzione", 6, 210, 228, 1, F14, BIANCO, 1); testoBox(casa.artista[0] ? casa.artista : casa.lettore, 6, 228, 228, 1, F12, GRIGIO, 1);
}

// ---------------------------------------------------------------- Bolle vive: rotolano inclinando il polso; toccandone una dice chi è e quanto pesa
void vBolle(bool pr) {
  static struct { float x, y, vx, vy, r; } B[6]; static int s = -1; static const uint16_t C[] = {AMBRA, CIANO, ROSA, VERDE, VIOLA, BLU}; sfondo(rgb(6, 10, 26), NERO); int n = min(6, casa.nCirc); float tot = max(1.0f, casa.watt);
  if (pr) { s = -1; for (int i = 0; i < 6; i++) B[i] = {60.0f + i % 3 * 60, 100.0f + i / 3 * 60, 0, 0, 10}; }
  for (int i = 0; i < n; i++) { auto& b = B[i]; b.r += (constrain(14 + 46 * sqrtf(max(0.0f, casa.circuiti[i].v) / tot), 14.0f, 44.0f) - b.r) * .15f; b.vx = (b.vx + moto.x * 260 * dt) * .985f; b.vy = (b.vy - moto.y * 260 * dt) * .985f; b.x += b.vx * dt; b.y += b.vy * dt; }
  for (int giro = 0; giro < 3; giro++) for (int i = 0; i < n; i++) { auto& b = B[i]; for (int j = i + 1; j < n; j++) { auto& o = B[j]; float dx = o.x - b.x, dy = o.y - b.y, d = max(.1f, hypotf(dx, dy)), m = b.r + o.r + 2 - d; if (m > 0) { dx /= d; dy /= d; b.x -= dx * m / 2; b.y -= dy * m / 2; o.x += dx * m / 2; o.y += dy * m / 2; float p = (o.vx - b.vx) * dx + (o.vy - b.vy) * dy; if (p < 0) { b.vx += p * dx * .8f; b.vy += p * dy * .8f; o.vx -= p * dx * .8f; o.vy -= p * dy * .8f; } } }
      if (b.x < b.r) { b.x = b.r; b.vx = fabsf(b.vx) * .5f; } if (b.x > 240 - b.r) { b.x = 240 - b.r; b.vx = -fabsf(b.vx) * .5f; } if (b.y < 52 + b.r) { b.y = 52 + b.r; b.vy = fabsf(b.vy) * .5f; } if (b.y > 196 - b.r) { b.y = 196 - b.r; b.vy = -fabsf(b.vy) * .5f; } }
  if (dito.tap && dito.y > 50 && dito.y < 198) { int q = -1; for (int i = 0; i < n; i++) if (hypotf(dito.x - B[i].x, dito.y - B[i].y) < max(20.0f, B[i].r)) q = i; if (q >= 0) { s = q == s ? -1 : q; dito.tap = false; vibra(14); B[q].vy -= 90; } }
  for (int i = 0; i < n; i++) { auto& b = B[i]; if (i == s) cerchio(b.x, b.y, b.r + 1, BIANCO); cerchio(b.x, b.y, b.r - 1, mischia(C[i], NERO, i == s ? .2 : .5)); cerchio(b.x - b.r * .35f, b.y - b.r * .4f, b.r * .16f, mischia(C[i], BIANCO, .5)); testo(String((int)casa.circuiti[i].v), b.x, b.y, b.r > 24 ? F18 : F12, BIANCO); }
  testo(hm(), 12, 28, F34, BIANCO, 0); testo(String((int)casa.watt) + " W", 228, 28, F24, VERDE, 2); if (!n) testo("aspetto i dati di casa", 120, 120, F14, GRIGIO);
  if (s >= 0 && s < n) { scheda(6, 200, 228, 36, C[s], 14); testo(casa.circuiti[s].nome, 20, 218, F18, NERO, 0); testo(String((int)casa.circuiti[s].v) + " W   " + String((int)(casa.circuiti[s].v * 100 / tot)) + "%", 220, 218, F14, NERO, 2); } else testo("tocca una bolla, inclina il polso", 120, 218, F12, GRIGIO);
}

// ---------------------------------------------------------------- Meteo a tasti: cinque giorni in basso; toccando la temperatura si passa a umidità, pioggia, pressione
void vMeteo(bool) {
  static int g = 0, m = 0; bool n = !g && buio(); if (g >= casa.nPrev) g = 0; String c = g ? casa.prev[g].c : casa.meteo; bool acqua = c.indexOf("rain") >= 0 || c == "pouring"; sfondo(n ? rgb(10, 16, 48) : acqua ? rgb(40, 60, 86) : rgb(28, 96, 180), n ? NERO : rgb(8, 24, 60));
  if (acqua) for (int i = 0; i < 30; i++) { int x = i * 53 % 240, y = (i * 71 + ora_ms / 4) % 190; tela.drawFastVLine(x, y, 9, rgb(110, 160, 220)); } testo(hm(), 12, 26, F34, BIANCO, 0); testo(g ? casa.prev[g].nome : "adesso", 228, 26, F18, BIANCO, 2); if (!casa.valida) { testo("aspetto i dati di casa", 120, 120, F14, BIANCO); return; } iconaMeteo(c, 62, 104 + sinf(ora_ms / 700.0f) * 3, 1.9, n);
  if (!g) { String v = m == 0 ? gradi(casa.fuoriT, 1) : m == 1 ? num(casa.fuoriU) + "%" : m == 2 ? num(casa.pioggiaOggi, 1) : num(casa.press); static const char* N[] = {"temperatura fuori", "umidità", "mm di pioggia oggi", "hPa di pressione"}; testo(v, 172, 96, largo(v, N54) < 130 ? N54 : F34, BIANCO); testo(N[m], 172, 132, F12, BIANCO); puntini(4, m, 158); if (zona(112, 56, 128, 116)) m = (m + 1) % 4; if (zona(0, 56, 112, 116)) { apri("Meteo"); return; } }
  else { auto& p = casa.prev[g]; testo(gradi(p.max), 172, 82, F34, AMBRA); testo(gradi(p.min), 172, 116, F24, CIANO); testo("pioggia " + String(p.pioggia) + "%", 172, 146, F14, BIANCO); }
  for (int i = 0; i < casa.nPrev; i++) { int w = 236 / casa.nPrev, x = 2 + i * w; scheda(x + 1, 176, w - 3, 60, i == g ? BIANCO : rgb(16, 30, 62), 12); testo(i ? casa.prev[i].nome : "oggi", x + w / 2, 190, F12, i == g ? NERO : BIANCO); iconaMeteo(casa.prev[i].c, x + w / 2, 214, .7); if (zona(x, 172, w, 68)) g = i; }
}

// ---------------------------------------------------------------- Su misura: quattro angoli, ognuno mostra il dato scelto toccandolo; toccando il centro cambia l'orologio
void vMisura(bool) {
  static uint8_t d[5] = {255}; if (d[0] == 255) { static const uint8_t base[5] = {0, 3, 5, 8, 0}; memcpy(d, base, 5); Preferences p; p.begin("orologio", true); p.getBytes("misura", d, 5); p.end(); for (int i = 0; i < 5; i++) d[i] %= i == 4 ? 3 : 12; }
  tm t = adesso(); sfondo(rgb(16, 18, 26), NERO); bool cambia = false; static const int X[] = {38, 202, 38, 202}, Y[] = {38, 38, 202, 202}; int stanze = casa.nStanze, luci = __builtin_popcount(casa.luci);
  for (int i = 0; i < 4; i++) { String v; const char* n; float k = 0; uint16_t c = CIANO; switch (d[i]) {
      case 0: v = casa.watt >= 1000 ? num(casa.watt / 1000, 1) + "k" : String((int)casa.watt); n = "watt"; k = casa.watt / 3300; c = VERDE; break; case 1: v = num(casa.kwh, 1); n = "kWh"; k = casa.kwh / 12; c = VERDE; break;
      case 2: v = String(energia.percento); n = "batteria"; k = energia.percento / 100.0f; c = VERDE; break; case 3: v = gradi(casa.fuoriT); n = "fuori"; k = (casa.fuoriT + 5) / 40; c = caldo(casa.fuoriT); break;
      case 4: v = stanze ? gradi(casa.stanze[0].t) : String("--"); n = "sala"; k = stanze ? (casa.stanze[0].t - 10) / 20 : 0; c = AMBRA; break; case 5: v = casa.golfKm; n = "km " AUTO; k = casa.golfPerc / 100.0f; c = ROSSO; break;
      case 6: v = num(casa.viaggio.kmL, 1); n = "km/l"; k = casa.viaggio.kmL / 25; c = ROSSO; break; case 7: v = luci; n = "luci"; k = luci / 9.0f; c = AMBRA; break; case 8: { uint32_t p = passiOggi(); v = p > 9999 ? num(p / 1000.0f, 1) + "k" : String(p); n = "passi"; k = p / (float)max(1, imp.metaPassi); c = VIOLA; break; }
      case 9: v = casa.nPrev ? String(casa.prev[0].pioggia) + "%" : String("--"); n = "pioggia"; k = casa.nPrev ? casa.prev[0].pioggia / 100.0f : 0; c = BLU; break; case 10: { int m = t.tm_hour * 60 + t.tm_min; v = oraMin(casa.tramonto); n = "tramonto"; k = (m - casa.alba) / (float)max(1, casa.tramonto - casa.alba); c = AMBRA; break; } default: v = nAvvisi; n = "avvisi"; k = nAvvisi / 12.0f; c = ROSA; }
    if (isnan(k)) k = 0; anello(X[i], Y[i], 31, 36, 0, 360, CARTA, CARTA); anello(X[i], Y[i], 31, 36, 0, 360 * constrain(k, .01f, .999f), c, c); testo(v, X[i], Y[i] - 5, largo(v, F18) < 52 ? F18 : F14, BIANCO); testo(n, X[i], Y[i] + 13, F12, GRIGIO); if (zona(X[i] - 38, Y[i] - 38, 76, 76)) { d[i] = (d[i] + 1) % 12; cambia = true; } }
  if (d[4] == 0) { testo(hm(), 120, 114, N78, BIANCO); testo(String(GG[t.tm_wday]) + " " + t.tm_mday, 120, 160, F14, accento); }
  else if (d[4] == 1) { float s = t.tm_sec, m = t.tm_min + s / 60, h = t.tm_hour % 12 + m / 60; for (int i = 0; i < 60; i++) lancetta(i * 6, i % 5 ? 72 : 67, 75, i % 5 ? .6 : 1.6, i % 5 ? GRIGIO : BIANCO); lancetta(h * 30, 0, 42, 4, BIANCO); lancetta(m * 6, 0, 62, 3, BIANCO); lancetta(s * 6, -12, 68, 1.2, accento); cerchio(120, 120, 5, accento); }
  else { testo(due(t.tm_hour), 120, 92, N78, BIANCO); testo(due(t.tm_min), 120, 156, N78, accento); }
  if (zona(66, 66, 108, 108)) { d[4] = (d[4] + 1) % 3; cambia = true; } if (cambia) { Preferences p; p.begin("orologio"); p.putBytes("misura", d, 5); p.end(); }
}
