// Pezzi comuni ai quadranti a lancette e digitali: forme precise al decimo di punto, lancette, scritte ingrandite, fondo ricordato
#pragma once
#include "ui.h"
#include "rete.h"
#include "impostazioni.h"
struct P { float x, y; };
struct Ora { tm t; float s, h, m; int min; };                     // secondi coi decimali, gradi delle due lancette, minuti dalla mezzanotte
Ora leggiOra();
inline P pos(float g, float r, float cx = 119.5f, float cy = 119.5f) { g *= DEG_TO_RAD; return {cx + sinf(g) * r, cy - cosf(g) * r}; }
inline void fondi(int x, int y, uint16_t c, float a) { if ((unsigned)x >= LATO || (unsigned)y >= LATO || a <= 0) return; uint16_t& p = px[y * LATO + x]; p = a >= 1 ? swp(c) : swp(mischia(swp(p), c, a)); }
void pol(const P* p, int n, uint16_t c, float a = 1);             // poligono convesso
void asta(P a, P b, float r, uint16_t c, float k = 1);            // linea con le punte tonde, r = mezzo spessore
void tacche(int n, int salta, float r0, float r1, float r, uint16_t c, float cx = 119.5f, float cy = 119.5f);
enum Mano { BASTONE, DAUPHINE, SPADA, BREGUET, SCHELETRO, MERCEDES, FOGLIA, AGO, FRECCIA, PALETTA };
void mano(Mano q, float g, float l, float w, uint16_t c, uint16_t c2, float cx = 119.5f, float cy = 119.5f, bool ombra = true);
void scritta(const String& s, float x, float y, const lgfx::IFont* f, uint16_t c, int al = 1);
void lunaDisegna(int cx, int cy, int r, uint16_t c, uint16_t buio);
void sette(float x, float y, float w, float h, float s, int cifra, uint16_t c, uint16_t spento, float inclina = 0);   // cifra a sette segmenti; -1 = vuota, -2 = trattino
// il fondo che non cambia si disegna una volta sola: SE_NUOVO(chiave) { ... }
bool ripresa(uint32_t id, uint32_t chiave); void conserva();
#define SE_NUOVO(k) if (ripresa((uint32_t)__func__, k)) ; else for (bool _q = true; _q; _q = false, conserva())
// scritta di qualunque grandezza: si prepara una maschera e la si ingrandisce coi bordi morbidi; il colore può dipendere dal punto
extern uint8_t* mk; extern int mx0, mx1, my0, my1;                // maschera 240x130 e riquadro occupato
void maschera(const String& s, const lgfx::IFont* f); void ammorbidisci();   // toglie gli scalini ai caratteri senza sfumature prima di ingrandirli
template <class F> void grande(const String& s, float cx, float cy, const lgfx::IFont* f, float k, F col) {
  maschera(s, f); bool pixel = f == &fonts::Font0; if (k > 1.05f && !pixel && f->getType() == lgfx::IFont::ft_gfx) ammorbidisci(); float w = (mx1 - mx0 + 1) * k, h = (my1 - my0 + 1) * k, X = cx - w / 2, Y = cy - h / 2;
  for (int y = max(0, (int)Y - 1); y < min((float)LATO, Y + h + 1); y++) { float v = my0 + (y + .5f - Y) / k - .5f; int iv = floorf(v); v -= iv; if (iv < 0 || iv > 128) continue;
    for (int x = max(0, (int)X - 1); x < min((float)LATO, X + w + 1); x++) { float u = mx0 + (x + .5f - X) / k - .5f; int iu = floorf(u); u -= iu; if (iu < 0 || iu > 238) continue; if (pixel) { if (mk[(int)(iv + v + .5f) * 240 + (int)(iu + u + .5f)]) fondi(x, y, col(x, y), 1); continue; }
      const uint8_t* q = mk + iv * 240 + iu; if (!(q[0] | q[1] | q[240] | q[241])) continue;
      float a = ((q[0] * (1 - u) + q[1] * u) * (1 - v) + (q[240] * (1 - u) + q[241] * u) * v) / 255; if (k > 1.05f) a = constrain((a - .5f) * k * .9f + .5f, 0.0f, 1.0f);
      if (a > 0) fondi(x, y, col(x, y), a); } }
}
inline void grande(const String& s, float cx, float cy, const lgfx::IFont* f, float k, uint16_t c) { grande(s, cx, cy, f, k, [c](int, int) { return c; }); }
inline void grande(const String& s, float cx, float cy, const lgfx::IFont* f, float k, int c) { grande(s, cx, cy, f, k, (uint16_t)c); }
const lgfx::IFont* carattere(Car f);
inline String due(int n) { char b[12]; snprintf(b, 12, "%02d", n); return b; }
inline float caso(int n) { uint32_t x = n * 374761393u; x = (x ^ (x >> 13)) * 1274126177u; return ((x ^ (x >> 16)) & 0xFFFF) / 65535.0f; }   // sempre lo stesso per lo stesso n
extern const char* const GSET[7]; extern const char* const GSET3[7]; extern const char* const MESE[12]; extern const char* const MESE3[12];
float faseLuna(time_t n);
