// Trentadue quadranti a lancette, ognuno con un disegno suo
#include "quadro.h"
#define C 119.5f
static const lgfx::IFont *SER12 = &fonts::FreeSerifBold12pt7b, *SER18 = &fonts::FreeSerifBold18pt7b, *SER9 = &fonts::FreeSerifItalic9pt7b, *COR = &fonts::Satisfy_24;
static const char* ROM[] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
static void perno(uint16_t a, uint16_t b, float r = 5) { cerchio(C, C, r, a); cerchio(C, C, r * .4f, b); }
static void numeri(float r, Car f, uint16_t c, int passo = 1, int molt = 1) { for (int i = passo; i <= 12; i += passo) { P p = pos(i * 30, r); testo(String(i * molt), lroundf(p.x), lroundf(p.y), f, c); } }
static void raggi(uint16_t a, uint16_t b, int n = 2) {               // metallo spazzolato: la luce gira attorno al centro
  for (int y = 0; y < LATO; y++) for (int x = 0; x < LATO; x++) { float g = atan2f(x - C, C - y); punto(x, y, mischia(a, b, .5f + .5f * cosf(g * n + .7f))); }
}

void aBauhaus(bool) { Ora o = leggiOra(); uint16_t car = rgb(244, 242, 236), n = rgb(30, 30, 34);
  SE_NUOVO(o.t.tm_yday) { sfondo(car, car); tacche(60, 5, 108, 114, .5, n); tacche(12, 0, 98, 114, .8, n); numeri(84, F18, n); scheda(154, 109, 30, 22, BIANCO, 3); testo(String(o.t.tm_mday), 169, 120, F14, rgb(220, 60, 40)); testo(minusc(NOME), 120, 74, F18, n); }
  mano(BASTONE, o.h, 56, 1.6, n, n); mano(BASTONE, o.m, 94, 1.3, n, n); mano(AGO, o.s * 6, 104, 1.3, rgb(240, 170, 0), 0); perno(rgb(240, 170, 0), n, 4); }

void aSub(bool) { Ora o = leggiOra(); uint16_t lume = rgb(190, 255, 214), gh = rgb(14, 60, 66), arg = rgb(214, 220, 226);
  SE_NUOVO(0) { sfondo(NERO, NERO); anello(120, 120, 92, 119, 0, 360, gh, gh); anello(120, 120, 92, 119, 0, 120, rgb(180, 40, 44), rgb(180, 40, 44), false); anello(120, 120, 90, 92, 0, 360, arg, rgb(90, 96, 104));
    for (int i = 0; i < 60; i++) if (i % 10) asta(pos(i * 6, i % 5 ? 112 : 106), pos(i * 6, 116), i % 5 ? .6 : 1.4, BIANCO); for (int i = 1; i < 6; i++) { P p = pos(i * 60, 106); testo(String(i * 10), p.x, p.y, F14, BIANCO); }
    P t[] = {pos(-6, 115), pos(6, 115), pos(0, 99)}; pol(t, 3, lume);
    for (int i = 0; i < 12; i++) { P p = pos(i * 30, 76); if (i == 0) { P k[] = {{112, 34}, {127, 34}, {119.5, 54}}; pol(k, 3, lume); } else if (i % 3 == 0) asta(pos(i * 30, 68), pos(i * 30, 82), 3.4, lume); else cerchio(p.x, p.y, 6, lume); }
    testo("300 m", 120, 160, F12, GRIGIO); testo("AUTOMATICO", 120, 86, F12, arg); }
  mano(MERCEDES, o.h, 56, 3.4, arg, lume); mano(SPADA, o.m, 84, 5, arg, lume); mano(PALETTA, o.s * 6, 84, 1.8, rgb(255, 130, 30), 0); perno(arg, NERO); }

void aPilota(bool) { Ora o = leggiOra(); uint16_t l = rgb(226, 236, 204);
  SE_NUOVO(0) { sfondo(rgb(16, 17, 20), rgb(8, 8, 10)); tacche(60, 5, 104, 116, .7, l); tacche(12, 0, 100, 117, 2, l); for (int i = 1; i < 12; i++) { P p = pos(i * 30, 84); testo(String(i * 5), p.x, p.y, F24, l); } P t[] = {{106, 24}, {133, 24}, {119.5, 48}}; pol(t, 3, l); cerchio(102, 28, 3, l); cerchio(137, 28, 3, l);
    anello(120, 120, 53, 54.5, 0, 360, l, l); for (int i = 1; i <= 12; i++) { P p = pos(i * 30, 42); testo(String(i), p.x, p.y, F12, l); } }
  mano(SPADA, o.h, 52, 6, l, rgb(120, 255, 190)); mano(SPADA, o.m, 100, 6, l, rgb(120, 255, 190)); mano(AGO, o.s * 6, 108, 1.3, rgb(255, 120, 20), 0); perno(rgb(60, 62, 70), l); }

void aRomano(bool) { Ora o = leggiOra(); uint16_t cr = rgb(250, 246, 232), n = rgb(26, 24, 30), blu = rgb(24, 52, 150);
  SE_NUOVO(o.t.tm_yday) { sfondo(cr, cr); anello(120, 120, 114, 118, 0, 360, rgb(196, 160, 84), rgb(250, 226, 160)); anello(120, 120, 108, 109, 0, 360, n, n); anello(120, 120, 102, 103, 0, 360, n, n); tacche(60, 0, 103, 108, .5, n); tacche(12, 0, 103, 108, 1.4, n);
    for (int y = 60; y < 180; y++) for (int x = 60; x < 180; x++) { float dx = x - C, dy = y - C, r = sqrtf(dx * dx + dy * dy); if (r < 58) fondi(x, y, rgb(196, 186, 160), .5f * powf(.5f + .5f * sinf(r * .9f + sinf(atan2f(dy, dx) * 12) * 2), 3)); }
    for (int i = 0; i < 12; i++) { P p = pos(i * 30, 82); scritta(ROM[i], p.x, p.y, SER12, n); } scritta(COGNOME, 120, 88, SER9, n); }
  mano(BREGUET, o.h, 62, 3, blu, 0); mano(BREGUET, o.m, 98, 2.6, blu, 0); mano(AGO, o.s * 6, 102, .9, blu, 0); perno(blu, cr, 4); }

void aStazione(bool) { Ora o = leggiOra(); uint16_t n = rgb(16, 16, 18), r = rgb(226, 24, 32);
  SE_NUOVO(0) { sfondo(rgb(196, 200, 206), rgb(150, 156, 164)); cerchio(C, C, 118, BIANCO); tacche(60, 5, 107, 113, 1.4, n); tacche(12, 0, 88, 113, 3.6, n); }
  float s = min(360.0f, o.s * 360 / 58.5f);                            // come in stazione: il giro dura 58,5 s, poi aspetta il minuto
  mano(BASTONE, o.h, 70, 5, n, n); mano(BASTONE, o.t.tm_min * 6, 106, 4, n, n); mano(PALETTA, s, 88, 4, r, 0); perno(r, r, 4); }

void aCrono(bool) { Ora o = leggiOra(); uint16_t b = rgb(240, 240, 238), n = rgb(18, 20, 24), r = rgb(230, 40, 40);
  auto tondo = [&](float x, float y, float k, const String& v, uint16_t c) { anello(x, y, 25, 27, 0, 360, rgb(70, 74, 82), rgb(70, 74, 82)); mano(AGO, k * 360, 20, 1.3, c, 0, x, y, false); cerchio(x, y, 2.4, c); };
  SE_NUOVO(0) { sfondo(b, rgb(214, 216, 218)); anello(120, 120, 103, 119, 0, 360, n, n); const int V[] = {60, 65, 70, 80, 90, 100, 120, 140, 180, 240, 400}; for (int v : V) { P p = pos(21600.0f / v, 108); testo(String(v), p.x, p.y, F12, BIANCO); }
    tacche(60, 5, 96, 101, .6, n); tacche(12, 0, 88, 101, 1.8, n); for (int k = 0; k < 3; k++) { float x[] = {70, 170, 120}, y[] = {120, 120, 172}; cerchio(x[k], y[k], 27, n); tacche(12, 0, 21, 24, .5, BIANCO, x[k], y[k]); }
    testo("12", 120, 42, F24, n); testo("CRONO", 120, 72, F14, r); testo("passi", 70, 106, F12, GRIGIO); testo("batt", 170, 106, F12, GRIGIO); }
  tondo(70, 120, (passiOggi() % 10000) / 10000.0f, "", BIANCO); tondo(170, 120, energia.percento / 100.0f, "", VERDE); tondo(120, 172, o.s / 60, "", r);
  mano(BASTONE, o.h, 56, 3, n, b); mano(BASTONE, o.m, 88, 2.6, n, b); mano(PALETTA, (o.t.tm_min % 10 * 60 + o.s) * .6f, 92, 1.1, r, 0); perno(r, n); }

static void ing(float cx, float cy, float r, int n, float g, uint16_t c) { anello(cx + .5f, cy + .5f, r * .66f, r, 0, 360, c, mischia(c, NERO, .3)); for (int i = 0; i < n; i++) asta(pos(g + i * 360.0f / n, r, cx, cy), pos(g + i * 360.0f / n, r + 4, cx, cy), 1.7, c); for (int i = 0; i < 5; i++) asta(pos(g + i * 72, 3, cx, cy), pos(g + i * 72, r * .7f, cx, cy), 1.6, c); cerchio(cx, cy, 5, mischia(c, NERO, .4)); cerchio(cx, cy, 2.2, rgb(220, 20, 70)); }
void aScheletro(bool) { Ora o = leggiOra(); float g = o.s * 6; uint16_t oro = rgb(222, 178, 98), acc = rgb(150, 160, 176);
  SE_NUOVO(0) { sfondo(rgb(24, 26, 34), rgb(6, 6, 10)); for (int i = -240; i < 240; i += 9) asta({(float)i, 0}, {(float)i + 240, 240}, .5, rgb(34, 37, 48)); }
  ing(76, 92, 34, 28, g, mischia(oro, NERO, .25)); ing(148, 76, 26, 22, -g * 28 / 22 + 5, mischia(acc, NERO, .2)); ing(156, 142, 32, 26, g * 28 / 26, mischia(rgb(200, 116, 80), NERO, .2)); ing(88, 164, 26, 22, -g * 28 / 22, mischia(acc, NERO, .3)); ing(120, 120, 18, 16, o.m * 4, oro);
  anello(120, 120, 104, 118, 0, 360, rgb(12, 13, 18), rgb(12, 13, 18)); anello(120, 120, 103, 104.5, 0, 360, oro, mischia(oro, BIANCO, .5)); tacche(60, 5, 112, 117, .6, oro); tacche(12, 0, 106, 117, 1.8, oro);
  mano(SCHELETRO, o.h, 62, 5, BIANCO, 0); mano(SCHELETRO, o.m, 98, 4.4, BIANCO, 0); mano(AGO, g, 108, .9, ROSSO, 0); perno(oro, NERO); }

void aRegolatore(bool) { Ora o = leggiOra(); uint16_t n = rgb(18, 34, 62), a = rgb(226, 232, 240), r = rgb(255, 120, 60);
  SE_NUOVO(0) { raggi(rgb(28, 60, 112), rgb(10, 24, 52)); tacche(60, 5, 108, 115, .6, a); tacche(12, 0, 102, 115, 1.4, a); for (int i = 0; i < 12; i += 3) { P p = pos(i * 30, 92); if (i == 3 || i == 9) testo(String(i * 5), p.x, p.y, F18, a); }
    for (int k = 0; k < 2; k++) { float y = k ? 174 : 66; cerchio(C, y, 36, n); anello(120, y + .5f, 35, 37, 0, 360, a, mischia(a, NERO, .5)); tacche(k ? 60 : 12, 0, k ? 31 : 30, 34, k ? .3 : .7, a, C, y); }
    for (int i = 3; i <= 12; i += 3) { P p = pos(i * 30, 23, C, 66); testo(String(i), p.x, p.y, F12, a); } testo("ore", 120, 78, F12, GRIGIO); testo("secondi", 120, 190, F12, GRIGIO); }
  mano(FRECCIA, o.h, 27, 2, r, r, C, 66); mano(AGO, o.s * 6, 31, 1.2, a, 0, C, 174, false); cerchio(C, 174, 3, a); cerchio(C, 66, 3, r); mano(DAUPHINE, o.m, 106, 5, a, mischia(a, NERO, .3)); perno(a, n, 7); }

void aRetrogrado(bool) { Ora o = leggiOra(); uint16_t ro = rgb(232, 176, 146);
  SE_NUOVO(o.t.tm_hour) { sfondo(rgb(30, 14, 26), rgb(10, 5, 10)); anello(120, 150, 116, 119, -60, 60, ro, ro); for (int i = 0; i <= 60; i++) { float g = i * 2 - 60; asta(pos(g, i % 5 ? 109 : 103, C, 150), pos(g, 114, C, 150), i % 5 ? .5 : 1.2, ro); if (i % 10 == 0) { P p = pos(g, 90, C, 150); testo(String(i), p.x, p.y, F18, BIANCO); } }
    anello(120, 150, 34, 37, 0, 360, ro, mischia(ro, NERO, .5)); cerchio(C, 149.5, 33, NERO); testo(String(o.t.tm_hour), 120, 150, F34, BIANCO); }
  float k = constrain(o.s / .6f, 0.0f, 1.0f), m = o.t.tm_min + o.s / 60; if (o.t.tm_min == 0 && k < 1) m = 60 * (1 - k * k);    // a ogni ora torna indietro di scatto
  float g = m * 2 - 60; P a = pos(g - 3, 40, C, 150), b = pos(g + 3, 40, C, 150), c = pos(g, 107, C, 150); P t[] = {a, b, c}; pol(t, 3, ROSSO);
  for (int i = 0; i < 60; i++) { P p = {12 + i * 3.67f, 216}; asta(p, {p.x, 216.0f + (i % 5 ? 6 : 10)}, .7, i <= o.s ? ro : rgb(70, 44, 56)); } }

void aUna(bool) { Ora o = leggiOra(); uint16_t v = rgb(36, 60, 48), b = rgb(240, 240, 230);
  SE_NUOVO(0) { sfondo(b, b); for (int i = 0; i < 144; i++) asta(pos(i * 2.5f, i % 12 ? i % 6 ? 111 : 107 : 98), pos(i * 2.5f, 117), i % 12 ? .5 : 1.3, v); numeri(82, F24, v); testo("una lancetta,", 120, 152, F12, GRIGIO); testo("ogni tacca 5 minuti", 120, 166, F12, GRIGIO); }
  mano(AGO, (o.min % 720) * .5f + o.s / 120, 108, 4, v, 0); perno(v, b, 8); }

void aGiorno(bool) { Ora o = leggiOra(); auto g = [](float m) { return m / 4 + 180; };          // 24 ore: mezzogiorno in alto, mezzanotte in basso
  SE_NUOVO(casa.alba * 1440 + casa.tramonto) { sfondo(rgb(8, 12, 34), rgb(8, 12, 34)); float a = g(casa.alba), b = g(casa.tramonto); anello(120, 120, 0, 92, a, b, rgb(90, 180, 240), rgb(90, 180, 240), false); anello(120, 120, 0, 92, a - 10, a, rgb(60, 40, 90), rgb(250, 150, 90), false); anello(120, 120, 0, 92, b, b + 10, rgb(250, 130, 80), rgb(50, 34, 80), false);
    for (int i = 0; i < 40; i++) { P p = pos(b + 14 + caso(i) * (346 - b + a), 20 + caso(i + 99) * 68); cerchio(p.x, p.y, .5 + caso(i + 50) * .8, BIANCO); }
    for (int i = 0; i < 24; i++) { P p = pos(g(i * 60), 106); testo(String(i), p.x, p.y, i % 6 ? F12 : F18, i % 6 ? GRIGIO : BIANCO); } }
  float q = g(o.min + o.s / 60); P s = pos(q, 72); bool d = o.min > casa.alba && o.min < casa.tramonto; asta({C, C}, s, 1.4, BIANCO); cerchio(s.x, s.y, 13, d ? rgb(255, 210, 60) : rgb(226, 230, 246)); if (!d) cerchio(s.x + 5, s.y - 3, 10.5, rgb(8, 12, 34)); 
  cerchio(C, C, 27, rgb(8, 12, 34)); testo(due(o.t.tm_hour) + ":" + due(o.t.tm_min), 120, 120, F18, BIANCO); }

void aDischi(bool) { Ora o = leggiOra(); uint16_t c1 = rgb(255, 92, 70), c2 = rgb(255, 190, 70), c3 = rgb(80, 210, 200);
  sfondo(rgb(20, 22, 30), rgb(20, 22, 30));
  auto disco = [](float r0, float r1, float g, uint16_t c) { anello(120, 120, r0, r1, 0, 360, mischia(c, NERO, .78), mischia(c, NERO, .78)); anello(120, 120, r0, r1, 0, g, c, c, false); P p = pos(g, (r0 + r1) / 2); cerchio(p.x, p.y, (r1 - r0) / 2 + 2.5f, BIANCO); cerchio(p.x, p.y, (r1 - r0) / 2 - 2, c); };
  disco(88, 108, o.s * 6, c3); disco(60, 82, o.m, c2); disco(28, 54, o.h, c1); P p = pos(o.h, 41); testo(String((o.t.tm_hour + 11) % 12 + 1), p.x, p.y, F14, BIANCO); p = pos(o.m, 71); testo(String(o.t.tm_min), p.x, p.y, F12, NERO); }

void aLuna(bool) { Ora o = leggiOra(); uint16_t ar = rgb(208, 216, 232);
  SE_NUOVO(o.t.tm_yday * 24 + o.t.tm_hour) { sfondo(rgb(14, 22, 58), rgb(4, 6, 22)); for (int i = 0; i < 90; i++) cerchio(caso(i) * 240, caso(i + 200) * 240, .4 + caso(i + 400), mischia(NERO, BIANCO, .3 + caso(i + 600) * .7)); lunaDisegna(120, 164, 32, rgb(250, 244, 220), rgb(24, 32, 64)); anello(120, 164, 35, 36, 0, 360, ar, ar);
    for (int i = 0; i < 12; i++) if (i != 6) { P p = pos(i * 30, 96); i % 3 ? asta(pos(i * 30, 92), pos(i * 30, 108), 1, ar) : scritta(ROM[i], p.x, p.y, SER12, ar); } tacche(60, 5, 112, 114, .5, GRIGIO); testo(String(GSET3[o.t.tm_wday]) + " " + o.t.tm_mday, 120, 62, F14, ar); }
  mano(FOGLIA, o.h, 58, 4, ar, NERO); mano(FOGLIA, o.m, 92, 3.6, ar, NERO); mano(AGO, o.s * 6, 104, .8, rgb(255, 214, 120), 0); perno(ar, NERO, 4); }

void aGmt(bool) { Ora o = leggiOra(); time_t n = time(nullptr); tm u; gmtime_r(&n, &u); uint16_t ro = rgb(190, 30, 44), bl = rgb(26, 60, 150), ar = rgb(220, 224, 230);
  SE_NUOVO(o.t.tm_yday) { sfondo(NERO, NERO); anello(120, 120, 96, 119, 270, 450, ro, ro, false); anello(120, 120, 96, 119, 90, 270, bl, bl, false); anello(120, 120, 94, 96, 0, 360, ar, rgb(90, 96, 104)); for (int i = 0; i < 24; i++) { P p = pos(i * 15, 108); if (i % 2) cerchio(p.x, p.y, 1.8, BIANCO); else if (i) testo(String(i), p.x, p.y, F14, BIANCO); } P t[] = {pos(-6, 116), pos(6, 116), pos(0, 101)}; pol(t, 3, BIANCO);
    for (int i = 0; i < 12; i++) if (i != 3) { P p = pos(i * 30, 80); i % 3 ? cerchio(p.x, p.y, 5, BIANCO) : asta(pos(i * 30, 73), pos(i * 30, 87), 2.6, BIANCO); } scheda(184, 108, 26, 24, BIANCO, 4); testo(String(o.t.tm_mday), 197, 120, F18, NERO); testo("GMT", 120, 84, F14, ro); testo("ora di Londra", 120, 156, F12, GRIGIO); }
  float lon = (u.tm_hour + (o.t.tm_isdst > 0)) * 15 + u.tm_min * .25f; mano(FRECCIA, lon, 92, 2.6, ro, BIANCO); mano(MERCEDES, o.h, 54, 3, ar, BIANCO); mano(SPADA, o.m, 84, 4.4, ar, BIANCO); mano(AGO, o.s * 6, 88, .9, ar, 0); perno(ar, NERO); }

void aEsplora(bool) { Ora o = leggiOra(); uint16_t cr = rgb(238, 220, 176), v = rgb(30, 48, 38);
  SE_NUOVO(0) { sfondo(mischia(v, BIANCO, .06), mischia(v, NERO, .4)); tacche(60, 5, 111, 116, .6, cr); for (int i = 0; i < 12; i++) if (i % 3) asta(pos(i * 30, 92), pos(i * 30, 108), 2.4, cr); P t[] = {{106, 14}, {133, 14}, {119.5, 38}}; pol(t, 3, cr);
    grande("3", 206, 120, carattere(N54), .85, cr); grande("6", 120, 204, carattere(N54), .85, cr); grande("9", 34, 120, carattere(N54), .85, cr); testo("ESPLORATORE", 120, 72, F12, cr); }
  mano(SPADA, o.h, 58, 6, cr, BIANCO); mano(SPADA, o.m, 98, 5, cr, BIANCO); mano(PALETTA, o.s * 6, 98, 1.3, rgb(240, 100, 40), 0); perno(cr, v); }

void aCorsa(bool) { Ora o = leggiOra(); uint16_t r = rgb(255, 36, 40);
  SE_NUOVO(0) { for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) { bool a = (x / 6 + y / 6) & 1; int q = a ? x % 6 : y % 6; punto(x, y, rgb(18 + q * 4, 19 + q * 4, 22 + q * 4)); } anello(120, 120, 96, 118, 0, 360, rgb(8, 8, 10), rgb(8, 8, 10)); anello(120, 120, 112, 118, 270, 360, rgb(255, 170, 0), r, false);
    tacche(60, 5, 104, 111, .7, BIANCO); tacche(12, 0, 98, 118, 2, BIANCO); numeri(82, F24, BIANCO, 1); anello(120, 120, 95, 96, 0, 360, r, r); testo("x5 min", 120, 150, F12, GRIGIO); }
  P p = pos(o.s * 6, 108); cerchio(p.x, p.y, 5, r); mano(BASTONE, o.h, 56, 4.4, r, NERO); mano(AGO, o.m, 106, 4, BIANCO, 0); perno(rgb(40, 42, 48), r, 11); }

void aNeon(bool) { Ora o = leggiOra(); uint16_t f = rgb(255, 40, 170), c = rgb(30, 230, 255), g = rgb(250, 240, 60);
  auto tubo = [](P a, P b, uint16_t k) { asta(a, b, 9, k, .1); asta(a, b, 6, k, .2); asta(a, b, 3.4, k, .45); asta(a, b, 1.5, mischia(k, BIANCO, .75)); };
  SE_NUOVO(0) { sfondo(rgb(12, 8, 24), rgb(6, 4, 12)); for (int i = 0; i < 4; i++) anello(120, 120, 112 - i * 2.5f, 113 + i * 2.5f, 0, 360, mischia(NERO, c, .75f - i * .18f), mischia(NERO, f, .75f - i * .18f)); anello(120, 120, 111.5, 113.5, 0, 360, mischia(c, BIANCO, .7), mischia(f, BIANCO, .7)); for (int i = 0; i < 12; i++) tubo(pos(i * 30, i % 3 ? 96 : 86), pos(i * 30, 100), i % 3 ? c : f); }
  tubo({C, C}, pos(o.h, 52), f); tubo({C, C}, pos(o.m, 82), c); P p = pos(o.s * 6, 112.5); cerchio(p.x, p.y, 8, mischia(g, NERO, .5)); cerchio(p.x, p.y, 4, mischia(g, BIANCO, .5)); cerchio(C, C, 5, BIANCO); }

void aMemphis(bool) { Ora o = leggiOra(); uint16_t n = rgb(24, 24, 30), ro = rgb(255, 110, 150), gi = rgb(255, 212, 40), ve = rgb(30, 190, 170), bl = rgb(70, 90, 230);
  SE_NUOVO(0) { sfondo(rgb(250, 244, 232), rgb(250, 244, 232)); cerchio(38, 46, 52, ro); P t[] = {{240, 30}, {240, 168}, {150, 100}}; pol(t, 3, gi); P q[] = {{20, 176}, {92, 158}, {108, 226}, {36, 240}}; pol(q, 4, ve); for (int i = 0; i < 9; i++) asta({150.0f + i * 10, i % 2 ? 196.0f : 212.0f}, {160.0f + i * 10, i % 2 ? 212.0f : 196.0f}, 2.6, bl); for (int y = 0; y < 5; y++) for (int x = 0; x < 6; x++) cerchio(128 + x * 11, 16 + y * 11, 2, n); for (int i = 0; i < 6; i++) asta({6.0f + i * 9, 120}, {20.0f + i * 9, 146}, 1.4, n);
    cerchio(C, C, 74, BIANCO); anello(120, 120, 74, 77, 0, 360, n, n); for (int i = 0; i < 12; i++) { P p = pos(i * 30, 62); uint16_t c[] = {ro, bl, gi, ve}; cerchio(p.x, p.y, i % 3 ? 3.4 : 6, c[i % 4]); } }
  mano(BASTONE, o.h, 42, 5, n, n); mano(BASTONE, o.m, 64, 3.6, bl, bl); mano(PALETTA, o.s * 6, 60, 2, ro, 0); perno(gi, n, 8); }

void aMondrian(bool) { Ora o = leggiOra(); uint16_t n = rgb(16, 16, 18);
  SE_NUOVO(0) { sfondo(rgb(246, 244, 238), rgb(246, 244, 238)); tela.fillRect(0, 0, 78, 92, rgb(220, 36, 32)); tela.fillRect(166, 150, 74, 90, rgb(30, 70, 170)); tela.fillRect(166, 0, 74, 44, rgb(250, 208, 30)); tela.fillRect(0, 196, 78, 44, rgb(250, 208, 30)); tela.fillRect(78, 196, 88, 44, rgb(222, 224, 226)); for (int x : {78, 166}) tela.fillRect(x - 4, 0, 8, 240, n); for (int y : {92, 150, 196}) tela.fillRect(0, y - 4, 240, 8, n); tela.fillRect(166, 40, 74, 8, n); }
  mano(BASTONE, o.h, 60, 5.5, n, BIANCO); mano(BASTONE, o.m, 100, 5.5, n, rgb(250, 208, 30)); mano(BASTONE, o.s * 6, 104, 1.5, rgb(220, 36, 32), 0); perno(n, BIANCO, 9); }

void aZen(bool) { Ora o = leggiOra(); uint16_t ca = rgb(240, 234, 220), in = rgb(28, 26, 28);
  SE_NUOVO(0) { sfondo(ca, mischia(ca, rgb(190, 170, 140), .3)); for (int i = 0; i < 1050; i++) { float k = i / 1050.0f, g = 20 + k * 330; for (int j = 0; j < 5; j++) { float r = 92 + (j - 2) * 4.4f * (1 - k * .55f) + sinf(k * 5) * 3; if (caso(j * 17 + (int)(k * 40)) < k * .75f) continue; P p = pos(g, r); cerchio(p.x, p.y, 2.6f * (1 - k * .5f), in); } } tela.fillSmoothRoundRect(194, 196, 22, 22, 3, rgb(200, 40, 36)); testo(String(COGNOME).substring(0, 1), 205, 207, F14, ca); }
  mano(FOGLIA, o.h, 48, 4, in, in, C, C, false); mano(FOGLIA, o.m, 78, 3, in, in, C, C, false); cerchio(C, C, 4, rgb(200, 40, 36)); }

void aGirasole(bool) { Ora o = leggiOra(); float q = sinf(ora_ms * .0008f) * 3;
  sfondo(rgb(110, 190, 230), rgb(190, 226, 210)); for (int s = 0; s < 2; s++) for (int i = 0; i < 12; i++) { float g = i * 30 + (s ? 0 : 15) + q * (s ? 1 : -1); mano(FOGLIA, g, 116, 17, s ? rgb(255, 200, 30) : rgb(240, 150, 20), rgb(220, 120, 10), C, C, false); }
  cerchio(C, C, 56, rgb(84, 46, 22)); for (int i = 0; i < 130; i++) { P p = pos(i * 137.508f, 4.6f * sqrtf(i)); cerchio(p.x, p.y, 1.6, i % 3 ? rgb(130, 76, 34) : rgb(200, 140, 60)); }
  mano(FOGLIA, o.h, 54, 5, rgb(70, 150, 50), rgb(200, 240, 150)); mano(FOGLIA, o.m, 92, 5, rgb(40, 110, 40), rgb(180, 230, 130)); P b = pos(o.s * 6, 100); float al = fabsf(sinf(ora_ms * .03f)) * 5 + 2; tela.fillEllipse(b.x - 3, b.y - 5, 4, al, BIANCO); tela.fillEllipse(b.x + 3, b.y - 5, 4, al, BIANCO); cerchio(b.x, b.y, 5.5, AMBRA); asta({b.x, b.y - 4}, {b.x, b.y + 4}, 1.2, NERO); perno(rgb(255, 200, 30), rgb(84, 46, 22), 6); }

void aGatto(bool) { Ora o = leggiOra(); uint16_t pe = rgb(70, 74, 88), ch = rgb(108, 114, 132), ro = rgb(255, 150, 160); float q = sinf(ora_ms * PI / 1000) * 24;
  sfondo(rgb(255, 196, 120), rgb(255, 150, 110)); P a = {120, 196}; for (int i = 0; i < 9; i++) { P b = pos(180 + q * (i + 1) / 5, 7, a.x, a.y); asta(a, b, 6, pe); a = b; }                          // la coda è il pendolo dei secondi
  P t1[] = {{32, 14}, {96, 50}, {38, 100}}, t2[] = {{207, 14}, {143, 50}, {201, 100}}, t3[] = {{44, 34}, {80, 54}, {46, 82}}, t4[] = {{195, 34}, {159, 54}, {193, 82}}; pol(t1, 3, pe); pol(t2, 3, pe); pol(t3, 3, ro); pol(t4, 3, ro); cerchio(C, 118, 88, pe); cerchio(C, 118, 70, ch);
  bool ch2 = ora_ms % 4200 < 150; for (int l = -1; l < 2; l += 2) { float x = C + l * 34; if (ch2) asta({x - 14, 92}, {x + 14, 92}, 1.6, NERO); else { tela.fillEllipse(x, 92, 17, 14, rgb(190, 240, 110)); tela.fillEllipse(x + sinf(o.s * PI / 30) * 7, 92 - cosf(o.s * PI / 30) * 4, 4, 11, NERO); } for (int i = 0; i < 3; i++) asta({C + l * 30, 132.0f + i * 5}, {C + l * 96, 122.0f + i * 14}, .6, BIANCO); }
  P n[] = {{112, 126}, {127, 126}, {119.5, 134}}; pol(n, 3, ro); for (int i = 0; i < 12; i++) { P p = pos(i * 30, 79, C, 118); cerchio(p.x, p.y, i % 3 ? 2 : 4, BIANCO); }
  mano(BASTONE, o.h, 44, 4, BIANCO, pe, C, 118); mano(BASTONE, o.m, 70, 3, BIANCO, pe, C, 118); cerchio(C, 118, 5, ro); }

void aBussola(bool) { Ora o = leggiOra(); uint16_t n = rgb(38, 34, 30), ot = rgb(200, 160, 90), ca = rgb(236, 222, 190);
  SE_NUOVO(0) { sfondo(rgb(70, 46, 28), rgb(40, 24, 14)); cerchio(C, C, 118, ot); cerchio(C, C, 111, ca); tacche(72, 0, 104, 109, .4, n); tacche(36, 0, 101, 109, .7, n); for (int k = 0; k < 8; k++) { float g = k % 2 ? 45 + k / 2 * 90 : k / 2 * 90, l = k % 2 ? 46 : 70; P a = pos(g, l), b = pos(g - 45, 14), c = pos(g + 45, 14), z = {C, C}; P t[] = {a, b, z}, u[] = {a, c, z}; pol(t, 3, k % 2 ? rgb(170, 140, 90) : n); pol(u, 3, k % 2 ? rgb(214, 190, 140) : rgb(190, 80, 50)); }
    const char* L[] = {"N", "E", "S", "O"}; for (int i = 0; i < 4; i++) { P p = pos(i * 90, 87); scritta(L[i], p.x, p.y, SER18, i ? n : rgb(190, 40, 30)); } }
  mano(DAUPHINE, o.h, 60, 7, rgb(40, 60, 90), rgb(90, 120, 160)); mano(DAUPHINE, o.m, 100, 6, rgb(210, 40, 36), rgb(140, 20, 20)); mano(AGO, o.s * 6, 100, .8, n, 0); perno(ot, n, 7); }

void aPendolo(bool) { Ora o = leggiOra(); uint16_t le = rgb(108, 62, 34), oro = rgb(236, 190, 90), cr = rgb(250, 242, 220); float q = sinf(ora_ms * PI / 1000) * 20;
  SE_NUOVO(0) { sfondo(rgb(58, 82, 76), rgb(36, 54, 52)); P t[] = {{119.5, 0}, {206, 46}, {33, 46}}; pol(t, 3, mischia(le, NERO, .2)); tela.fillRect(48, 44, 144, 196, le); tela.fillRect(62, 154, 116, 86, rgb(26, 16, 12)); cerchio(C, 98, 60, oro); cerchio(C, 98, 55, cr); for (int i = 0; i < 12; i++) if (i % 3) asta(pos(i * 30, 44, C, 98), pos(i * 30, 50, C, 98), 1.1, rgb(50, 30, 20)); else { P p = pos(i * 30, 43, C, 98); scritta(ROM[i], p.x, p.y, &fonts::FreeSerifBold9pt7b, rgb(50, 30, 20)); } }
  P z = pos(180 + q, 118, C, 98); for (int y = 0; y < 1; y++) { asta(pos(180 + q, 62, C, 98), z, 1.6, oro); cerchio(z.x, z.y, 15, oro); cerchio(z.x - 4, z.y - 4, 5, mischia(oro, BIANCO, .7)); }
  mano(BREGUET, o.h, 30, 1.8, rgb(40, 24, 16), 0, C, 98); mano(BREGUET, o.m, 48, 1.6, rgb(40, 24, 16), 0, C, 98); cerchio(C, 98, 3.5, oro); }

void aSole(bool) { Ora o = leggiOra(); uint16_t ba = rgb(250, 226, 196);
  SE_NUOVO(o.t.tm_yday) { raggi(rgb(214, 122, 78), rgb(92, 38, 26)); for (int i = 0; i < 12; i++) asta(pos(i * 30, i % 3 ? 98 : 90), pos(i * 30, 114), i % 3 ? 1.6 : 2.8, ba); testo(maiusc(COGNOME), 120, 74, F14, ba); scritta("automatico", 120, 94, SER9, ba); testo(String(o.t.tm_mday) + " " + MESE3[o.t.tm_mon], 120, 160, F14, ba); }
  mano(DAUPHINE, o.h, 62, 6.5, BIANCO, rgb(214, 180, 160)); mano(DAUPHINE, o.m, 102, 5.5, BIANCO, rgb(214, 180, 160)); mano(AGO, o.s * 6, 108, .9, ba, 0); perno(ba, rgb(92, 38, 26), 6); }

void aDeco(bool) { Ora o = leggiOra(); uint16_t oro = rgb(226, 188, 104), ve = rgb(6, 60, 48);
  SE_NUOVO(0) { sfondo(NERO, NERO); for (int k = 0; k < 4; k++) { P p[8]; for (int i = 0; i < 8; i++) p[i] = pos(22.5f + i * 45, 128 - k * 7); pol(p, 8, k % 2 ? (k == 1 ? NERO : ve) : oro); if (k == 2) { for (int i = 0; i < 8; i++) p[i] = pos(22.5f + i * 45, 112); pol(p, 8, ve); } }
    for (int i = -8; i <= 8; i++) { asta({C, 226}, pos(i * 7.5f, 96, C, 226), .6, mischia(ve, oro, .35)); asta({C, 13}, pos(180 + i * 7.5f, 96, C, 13), .6, mischia(ve, oro, .35)); } cerchio(C, C, 60, ve); anello(120, 120, 59, 61, 0, 360, oro, oro); for (int i = 0; i < 12; i++) { P a = pos(i * 30, 86), b = pos(i * 30, 102), l = pos(i * 30 - 3, 94), r = pos(i * 30 + 3, 94); P q[] = {a, l, b, r}; pol(q, 4, oro); } }
  mano(SCHELETRO, o.h, 54, 5, oro, 0); mano(SCHELETRO, o.m, 90, 5, oro, 0); perno(oro, ve, 6); }

void aElica(bool) { Ora o = leggiOra(); float y0 = sinf(ora_ms * .001f) * 4;
  sfondo(rgb(60, 140, 220), rgb(190, 226, 246)); for (int i = 0; i < 5; i++) { float x = fmodf(caso(i) * 320 + ora_ms * (.008f + i * .004f), 320) - 40, y = 24 + i * 46; cerchio(x, y, 12, BIANCO); cerchio(x + 14, y - 5, 15, BIANCO); cerchio(x + 30, y, 11, BIANCO); }
  for (int i = 0; i < 12; i++) { P p = pos(i * 30, 104); cerchio(p.x, p.y, i % 3 ? 3 : 6, i % 3 ? BIANCO : ROSSO); } asta({30, 124 + y0}, {209, 124 + y0}, 8, rgb(190, 30, 34)); asta({30, 122 + y0}, {209, 122 + y0}, 2, rgb(250, 120, 110)); cerchio(C, 120 + y0 * 0, 38, rgb(216, 40, 42)); cerchio(C, C, 31, rgb(240, 196, 70));
  mano(FOGLIA, o.h, 60, 8, rgb(120, 70, 34), rgb(200, 150, 90)); mano(FOGLIA, o.m, 98, 7, rgb(90, 50, 24), rgb(200, 150, 90)); for (int i = 0; i < 4; i++) asta({C, C}, pos(ora_ms * .9f + i * 90, 26), 1.5, BIANCO, .35); perno(rgb(200, 206, 214), rgb(90, 96, 104), 11); }

void aEclissi(bool) { Ora o = leggiOra();
  sfondo(NERO, NERO); for (int i = 0; i < 60; i++) { float g = i * 6, v = .5f + .5f * sinf(ora_ms * .0011f + i * 1.7f) * caso(i); asta(pos(g, 60), pos(g, 72 + v * 24), 2.4, rgb(255, 170, 80), .16 + v * .12); } for (int k = 5; k >= 0; k--) anello(120, 120, 57, 60 + k * 4, 0, 360, mischia(rgb(255, 236, 200), NERO, k / 6.0f), mischia(rgb(255, 210, 150), NERO, k / 6.0f));
  cerchio(C, C, 58, NERO); P d = pos(o.m, 60); for (int k = 4; k > 0; k--) cerchio(d.x, d.y, 3 + k * 3.4f, mischia(BIANCO, NERO, k * .18f)); cerchio(d.x, d.y, 5, BIANCO); P h = pos(o.h, 40); cerchio(h.x, h.y, 6, rgb(255, 170, 80)); tacche(12, 0, 112, 116, 1, GRIGIO); P s = pos(o.s * 6, 114); cerchio(s.x, s.y, 2.6, BIANCO);
  testo(String(o.t.tm_mday), 120, 120, F24, rgb(255, 210, 160)); }

void aGemme(bool) { Ora o = leggiOra();
  SE_NUOVO(0) { sfondo(rgb(20, 20, 26), rgb(8, 8, 12)); for (int i = 0; i < 36; i++) { float g = i * 10; uint16_t c = arcobaleno(i / 36.0f, .85, 1); P a[] = {pos(g - 4.4f, 100), pos(g + 4.4f, 100), pos(g + 4.4f, 118), pos(g - 4.4f, 118)}; pol(a, 4, mischia(c, NERO, .35)); P b[] = {pos(g - 2.4f, 104), pos(g + 2.4f, 104), pos(g + 2.4f, 114), pos(g - 2.4f, 114)}; pol(b, 4, mischia(c, BIANCO, .3)); }
    for (int i = 0; i < 12; i++) { P p = pos(i * 30, 82); cerchio(p.x, p.y, 7, mischia(arcobaleno(i / 12.0f), NERO, .2)); cerchio(p.x - 2, p.y - 2, 2.6, BIANCO); } }
  float l = ora_ms % 3000 / 3000.0f; P b = pos(l * 360, 109); for (int i = -4; i < 5; i++) { fondi(b.x + i, b.y, BIANCO, 1 - abs(i) * .22f); fondi(b.x, b.y + i, BIANCO, 1 - abs(i) * .22f); }
  mano(BASTONE, o.h, 50, 3.4, BIANCO, rgb(20, 20, 26)); mano(BASTONE, o.m, 76, 3, BIANCO, rgb(20, 20, 26)); mano(AGO, o.s * 6, 94, .9, arcobaleno(o.s / 60), 0); perno(BIANCO, NERO); }

void aOrigami(bool) { Ora o = leggiOra();
  SE_NUOVO(0) { sfondo(rgb(236, 240, 244), rgb(236, 240, 244)); for (int i = 0; i < 12; i++) { float h = .5f + i * .035f; P a = pos(i * 30, 118), b = pos(i * 30 + 15, 64), c = pos(i * 30 - 15, 64), z = {C, C}; P q[] = {z, c, a}, r[] = {z, b, a}; pol(q, 3, arcobaleno(h, .45, .98)); pol(r, 3, arcobaleno(h, .6, .8)); } }
  auto carta = [](float g, float l, float w, uint16_t c) { P a = pos(g, l), b = pos(g + 90, w), d = pos(g - 90, w), z = pos(g + 180, w * 1.4f); P s[] = {{a.x + 3, a.y + 4}, {b.x + 3, b.y + 4}, {z.x + 3, z.y + 4}, {d.x + 3, d.y + 4}}; pol(s, 4, NERO, .25); P q[] = {a, b, z}, r[] = {a, d, z}; pol(q, 3, c); pol(r, 3, mischia(c, NERO, .22)); };
  carta(o.h, 58, 10, rgb(255, 120, 90)); carta(o.m, 94, 8, BIANCO); mano(AGO, o.s * 6, 100, 1, rgb(30, 40, 60), 0); }

void aTasca(bool) { Ora o = leggiOra(); uint16_t cr = rgb(238, 220, 180), n = rgb(60, 36, 20), oro = rgb(204, 160, 80);
  SE_NUOVO(0) { sfondo(rgb(74, 24, 28), rgb(40, 10, 14)); for (int i = 0; i < 9; i++) anello(148 + i * 12, 14 + (i % 2) * 5, 4, 7, 0, 360, oro, mischia(oro, BIANCO, .4)); asta({120, 6}, {120, 26}, 8, oro); cerchio(C, 130, 107, oro); cerchio(C, 130, 100, cr); for (int i = 0; i < 160; i++) cerchio(30 + caso(i) * 180, 40 + caso(i + 300) * 180, .8, mischia(cr, n, .16));
    for (int i = 0; i < 60; i++) asta(pos(i * 6, i % 5 ? 93 : 90, C, 130), pos(i * 6, 96, C, 130), .5, n); for (int i = 1; i <= 12; i++) if (i != 6) { P p = pos(i * 30, 76, C, 130); scritta(String(i), p.x, p.y, SER12, n); } anello(120, 186, 24, 25, 0, 360, n, n); tacche(12, 0, 19, 23, .4, n, C, 185.5); scritta(NOME, 120, 98, COR, n); }
  mano(AGO, o.s * 6, 20, .8, n, 0, C, 185.5, false); mano(BREGUET, o.h, 48, 2.4, n, 0, C, 130); mano(BREGUET, o.m, 82, 2.2, n, 0, C, 130); cerchio(C, 130, 4, oro); }

void aRotanti(bool) { Ora o = leggiOra();                                   // girano i numeri, non le lancette: si legge in alto
  sfondo(rgb(14, 16, 22), rgb(14, 16, 22)); float gs = o.s * 6; anello(120, 160, 126, 158, 0, 360, rgb(34, 40, 54), rgb(34, 40, 54)); anello(120, 160, 84, 124, 0, 360, rgb(46, 54, 74), rgb(46, 54, 74)); cerchio(C, 159.5, 82, rgb(60, 72, 100));
  for (int i = 0; i < 60; i++) { float g = i * 6 - o.m, d = fabsf(remainderf(g, 360)); if (d > 72) continue; if (i % 5) asta(pos(g, 132, C, 159.5), pos(g, 138, C, 159.5), .6, GRIGIO); else { P p = pos(g, 141, C, 159.5); testo(due(i), p.x, p.y, F18, d < 8 ? BIANCO : GRIGIO); } }
  for (int i = 1; i <= 12; i++) { float g = i * 30 - o.h, d = fabsf(remainderf(g, 360)); if (d > 110) continue; P p = pos(g, 104, C, 159.5); testo(String(i), p.x, p.y, F34, d < 15 ? accento : rgb(120, 130, 156)); }
  for (int i = 0; i < 12; i++) { P p = pos(i * 30 - gs, 70, C, 159.5); cerchio(p.x, p.y, i ? 2 : 5, i ? GRIGIO : ROSSO); } P t[] = {{110, 0}, {129, 0}, {119.5, 13}}; pol(t, 3, ROSSO); asta({C, 13}, {C, 78}, .6, ROSSO); testo(due(o.t.tm_hour) + ":" + due(o.t.tm_min), 120, 158, F34, BIANCO); testo(String(GSET[o.t.tm_wday]) + " " + o.t.tm_mday, 120, 190, F14, GRIGIO); }

void aCaleido(bool) { Ora o = leggiOra(); float q = ora_ms * .006f;
  sfondo(rgb(10, 6, 26), rgb(10, 6, 26)); for (int a = 0; a < 5; a++) for (int i = 0; i < 12; i++) { float g = i * 30 + (a % 2 ? q : -q) * (1 + a * .2f), r = 108 - a * 20, w = 13 - a * .8f; P p[] = {pos(g, r + 12), pos(g + w, r), pos(g, r - 14), pos(g - w, r)}; pol(p, 4, arcobaleno(a * .16f + q * .0012f + (i % 2) * .06f, .8, .95), .85); }
  mano(BASTONE, o.h, 56, 5, BIANCO, rgb(20, 10, 40)); mano(BASTONE, o.m, 92, 4, BIANCO, rgb(20, 10, 40)); perno(BIANCO, rgb(20, 10, 40), 7); }

void aDue(bool) { Ora o = leggiOra(); time_t n = time(nullptr); tm u; gmtime_r(&n, &u);
  // New York è 6 ore indietro (5 nelle settimane in cui le due ore legali non coincidono): regola americana, seconda domenica di marzo - prima di novembre
  int d = u.tm_yday, a = u.tm_year + 1900; tm m = {}; m.tm_year = a - 1900; m.tm_mon = 2; m.tm_mday = 1; m.tm_hour = 12; mktime(&m); int i0 = m.tm_yday + (7 - m.tm_wday) % 7 + 7; m = {}; m.tm_year = a - 1900; m.tm_mon = 10; m.tm_mday = 1; m.tm_hour = 12; mktime(&m); int i1 = m.tm_yday + (7 - m.tm_wday) % 7; int ny = (u.tm_hour + 24 - (d >= i0 && d < i1 ? 4 : 5)) % 24;
  struct Q { const char* n; float x, y, r; int h; uint16_t f, c; } q[] = {{"Casa", 84, 84, 80, o.t.tm_hour, rgb(246, 246, 242), rgb(20, 24, 32)}, {"New York", 178, 178, 58, ny, rgb(20, 30, 52), rgb(240, 240, 240)}};
  SE_NUOVO(0) { sfondo(rgb(150, 34, 40), rgb(90, 16, 24)); for (auto& z : q) { cerchio(z.x, z.y, z.r, rgb(200, 206, 214)); cerchio(z.x, z.y, z.r - 4, z.f); tacche(12, 0, z.r * .78f, z.r - 8, 1.3, z.c, z.x, z.y); testo(z.n, z.x, z.y + z.r * .4f, F12, z.c); } }
  for (auto& z : q) { mano(DAUPHINE, z.h % 12 * 30 + o.t.tm_min * .5f, z.r * .5f, 4, z.c, mischia(z.c, z.f, .35), z.x, z.y); mano(DAUPHINE, o.m, z.r * .82f, 3.4, z.c, mischia(z.c, z.f, .35), z.x, z.y); mano(AGO, o.s * 6, z.r * .85f, .8, ROSSO, 0, z.x, z.y, false); cerchio(z.x, z.y, 3.4, ROSSO); }
  testo(String(GSET3[o.t.tm_wday]) + " " + o.t.tm_mday, 200, 30, F18, BIANCO); testo(due(ny) + ":" + due(o.t.tm_min), 52, 214, F18, BIANCO); }
