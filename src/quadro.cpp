#include "quadro.h"
#include <sys/time.h>
const char* const GSET[7] = {"domenica", "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato"};
const char* const GSET3[7] = {"DOM", "LUN", "MAR", "MER", "GIO", "VEN", "SAB"};
const char* const MESE[12] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
const char* const MESE3[12] = {"GEN", "FEB", "MAR", "APR", "MAG", "GIU", "LUG", "AGO", "SET", "OTT", "NOV", "DIC"};

Ora leggiOra() {
  timeval v; gettimeofday(&v, nullptr); Ora o; localtime_r(&v.tv_sec, &o.t); o.s = o.t.tm_sec + v.tv_usec / 1e6f;
  o.min = o.t.tm_hour * 60 + o.t.tm_min; o.m = o.t.tm_min * 6 + o.s * .1f; o.h = (o.t.tm_hour % 12) * 30 + o.t.tm_min * .5f; return o;
}
void pol(const P* p, int n, uint16_t c, float a) {
  float x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, area = 0;
  struct L { float a, b, d; } l[16]; n = min(n, 16);
  for (int i = 0; i < n; i++) { P q = p[i], r = p[(i + 1) % n]; x0 = min(x0, q.x); x1 = max(x1, q.x); y0 = min(y0, q.y); y1 = max(y1, q.y); area += q.x * r.y - r.x * q.y; }
  float v = area > 0 ? 1 : -1; int m = 0;
  for (int i = 0; i < n; i++) { P q = p[i], r = p[(i + 1) % n]; float dx = r.x - q.x, dy = r.y - q.y, z = sqrtf(dx * dx + dy * dy); if (z < .01f) continue; l[m].a = -dy / z * v; l[m].b = dx / z * v; l[m].d = -(l[m].a * q.x + l[m].b * q.y) + .5f; m++; }
  for (int y = max(0, (int)y0 - 1); y <= min(LATO - 1.0f, y1 + 1); y++) for (int x = max(0, (int)x0 - 1); x <= min(LATO - 1.0f, x1 + 1); x++) {
    float d = 1; for (int i = 0; i < m && d > 0; i++) d = min(d, l[i].a * x + l[i].b * y + l[i].d);
    if (d > 0) fondi(x, y, c, d * a);
  }
}
void asta(P a, P b, float r, uint16_t c, float k) {
  float dx = b.x - a.x, dy = b.y - a.y, q = dx * dx + dy * dy; if (q < .0001f) q = .0001f; float f = r + .5f;
  for (int y = max(0, (int)(min(a.y, b.y) - f)); y <= min(LATO - 1.0f, max(a.y, b.y) + f + 1); y++) {
    int x0 = max(0, (int)(min(a.x, b.x) - f)), x1 = min(LATO - 1.0f, max(a.x, b.x) + f + 1);
    if (fabsf(dy) > 1) { float z = f * sqrtf(q) / fabsf(dy) + 1, xc = a.x + dx * (y - a.y) / dy; x0 = max((float)x0, xc - z - fabsf(dx / dy)); x1 = min((float)x1, xc + z + fabsf(dx / dy)); }
    for (int x = x0; x <= x1; x++) { float t = constrain(((x - a.x) * dx + (y - a.y) * dy) / q, 0.0f, 1.0f), ex = x - a.x - dx * t, ey = y - a.y - dy * t, d = ex * ex + ey * ey;
      if (d < f * f) fondi(x, y, c, min(1.0f, f - sqrtf(d)) * k); }
  }
}
void tacche(int n, int salta, float r0, float r1, float r, uint16_t c, float cx, float cy) { for (int i = 0; i < n; i++) if (!salta || i % salta) { float g = i * 360.0f / n; asta(pos(g, r0, cx, cy), pos(g, r1, cx, cy), r, c); } }
// punto della lancetta: u di lato, r lungo l'asse
static void lama(float g, std::initializer_list<P> f, uint16_t c, float cx, float cy, float a = 1) {
  float s = sinf(g * DEG_TO_RAD), k = cosf(g * DEG_TO_RAD); P p[16]; int n = 0; for (auto& q : f) p[n++] = {cx + s * q.y + k * q.x, cy - k * q.y + s * q.x}; pol(p, n, c, a);
}
static void sagoma(Mano q, float g, float l, float w, uint16_t c, uint16_t c2, float cx, float cy, float a) {
  auto P0 = [&](float r) { return pos(g, r, cx, cy); };
  bool o = a < 1; if (o) c2 = c;
  switch (q) {
    case BASTONE: lama(g, {{-w, -l * .16f}, {w, -l * .16f}, {w, l}, {-w, l}}, c, cx, cy, a); if (!o && w > 1.6f) lama(g, {{-w * .45f, l * .25f}, {w * .45f, l * .25f}, {w * .45f, l - 3}, {-w * .45f, l - 3}}, c2, cx, cy); break;
    case DAUPHINE: lama(g, {{-w, 0}, {0, -l * .2f}, {0, l}}, c, cx, cy, a); lama(g, {{w, 0}, {0, -l * .2f}, {0, l}}, c2, cx, cy, a); break;
    case SPADA: lama(g, {{-w * .4f, -l * .15f}, {w * .4f, -l * .15f}, {w, l * .74f}, {0, l}, {-w, l * .74f}}, c, cx, cy, a); if (!o) lama(g, {{-w * .2f, l * .2f}, {w * .2f, l * .2f}, {w * .62f, l * .73f}, {0, l * .92f}, {-w * .62f, l * .73f}}, c2, cx, cy); break;
    case BREGUET: asta(P0(-l * .15f), P0(l * .66f), w * .5f, c, a); { P z = P0(l * .72f); anello(z.x + .5f, z.y + .5f, w * 1.3f, w * 2.4f, 0, 360, c, c); } lama(g, {{-w * .7f, l * .78f}, {w * .7f, l * .78f}, {0, l}}, c, cx, cy, a); break;
    case SCHELETRO: for (int i = -1; i < 2; i += 2) { float s = sinf(g * DEG_TO_RAD) * l * .82f, k = cosf(g * DEG_TO_RAD) * l * .82f, e = cosf(g * DEG_TO_RAD) * w * i, f = sinf(g * DEG_TO_RAD) * w * i; P b = {cx + s + e, cy - k + f}; asta({cx + e * .5f, cy + f * .5f}, b, .9f, c, a); asta(b, P0(l), .9f, c, a); } asta(P0(-l * .15f), P0(0), w * .6f, c, a); break;
    case MERCEDES: asta(P0(-l * .15f), P0(l * .5f), w * .8f, c, a); { P z = P0(l * .62f); cerchio(z.x, z.y, w * 2.3f, c); if (!o) { cerchio(z.x, z.y, w * 1.75f, c2); for (int i = 0; i < 3; i++) asta(z, pos(g + 180 + i * 120, w * 2, z.x, z.y), .7f, c); } } lama(g, {{-w * 1.2f, l * .76f}, {w * 1.2f, l * .76f}, {0, l}}, c, cx, cy, a); break;
    case FOGLIA: lama(g, {{0, -l * .12f}, {w * .7f, l * .2f}, {w, l * .42f}, {w * .8f, l * .66f}, {w * .4f, l * .86f}, {0, l}, {-w * .4f, l * .86f}, {-w * .8f, l * .66f}, {-w, l * .42f}, {-w * .7f, l * .2f}}, c, cx, cy, a); if (!o) asta(P0(l * .1f), P0(l * .85f), .4f, c2); break;
    case AGO: lama(g, {{-w, -l * .22f}, {w, -l * .22f}, {w * .25f, l}, {-w * .25f, l}}, c, cx, cy, a); break;
    case FRECCIA: asta(P0(-l * .15f), P0(l * .72f), w * .45f, c, a); lama(g, {{-w * 2, l * .7f}, {w * 2, l * .7f}, {0, l}}, c, cx, cy, a); if (!o) lama(g, {{-w * 1.1f, l * .745f}, {w * 1.1f, l * .745f}, {0, l * .92f}}, c2, cx, cy); break;
    case PALETTA: asta(P0(-l * .3f), P0(l * .8f), w * .4f, c, a); { P z = P0(l * .8f); cerchio(z.x, z.y, w * 2, c); } break;
  }
}
void mano(Mano q, float g, float l, float w, uint16_t c, uint16_t c2, float cx, float cy, bool ombra) {
  if (ombra && q != MERCEDES && q != PALETTA && q != BREGUET) sagoma(q, g, l, w, NERO, NERO, cx + 1.5f, cy + 2.5f, .35f); else if (ombra) asta(pos(g, 0, cx + 1.5f, cy + 2.5f), pos(g, l * .9f, cx + 1.5f, cy + 2.5f), w * .6f, NERO, .3f);
  sagoma(q, g, l, w, c, c2, cx, cy, 1);
}
void scritta(const String& s, float x, float y, const lgfx::IFont* f, uint16_t c, int al) { tela.setFont(f); tela.setTextColor(c); tela.setTextDatum(al == 0 ? middle_left : al == 1 ? middle_center : middle_right); tela.drawString(s, x, y); }
void lunaDisegna(int cx, int cy, int r, uint16_t c, uint16_t buio) {
  float f = faseLuna(time(nullptr)), k = cosf(f * 2 * PI);              // il confine della luce è mezza ellisse
  for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { float d = sqrtf(x * x + y * y), q = r - d + .5f; if (q <= 0) continue; float w = sqrtf(max(0.0f, (float)r * r - y * y));
    float l = f < .5f ? x - k * w : -x - k * w; float m = constrain(l + .5f, 0.0f, 1.0f), mac = 1; static const float M[][3] = {{-.3, -.35, .3}, {.25, -.3, .24}, {-.45, .15, .26}, {.1, .1, .16}, {.35, .4, .2}, {-.1, .55, .14}}; for (auto& q : M) { float e = hypotf(x - q[0] * r, y - q[1] * r) / (q[2] * r); mac -= .13f * constrain((1 - e) * 4, 0.0f, 1.0f); } fondi(cx + x, cy + y, mischia(buio, mischia(NERO, c, mac * (1 - d / r * .18f)), m), min(1.0f, q)); }
}
void sette(float x, float y, float w, float h, float s, int n, uint16_t c, uint16_t off, float inc) {
  static const uint8_t S[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F}; int b = n == -2 ? 0x40 : n < 0 || n > 9 ? 0 : S[n]; float m = h / 2, t = s / 2, e = 1;
  struct { float x0, y0, x1, y1; } g[7] = {{t, t, w - t, t}, {w - t, t, w - t, m}, {w - t, m, w - t, h - t}, {t, h - t, w - t, h - t}, {t, m, t, h - t}, {t, t, t, m}, {t, m, w - t, m}};
  for (int i = 0; i < 7; i++) { bool on = b >> i & 1; if (!on && off == c) continue; auto& q = g[i]; bool o = q.y0 == q.y1; P p[6];
    if (o) { P k[] = {{q.x0 + e, q.y0}, {q.x0 + t + e, q.y0 - t}, {q.x1 - t - e, q.y0 - t}, {q.x1 - e, q.y0}, {q.x1 - t - e, q.y0 + t}, {q.x0 + t + e, q.y0 + t}}; memcpy(p, k, sizeof p); }
    else { P k[] = {{q.x0, q.y0 + e}, {q.x0 + t, q.y0 + t + e}, {q.x0 + t, q.y1 - t - e}, {q.x0, q.y1 - e}, {q.x0 - t, q.y1 - t - e}, {q.x0 - t, q.y0 + t + e}}; memcpy(p, k, sizeof p); }
    for (auto& z : p) { z.x += x + (h - z.y) * inc; z.y += y; } pol(p, 6, on ? c : off); }
}
static uint16_t* fondo; static uint32_t fId, fChiave;
bool ripresa(uint32_t id, uint32_t k) { if (!fondo) fondo = (uint16_t*)ps_malloc(LATO * LATO * 2); if (fondo && id == fId && k == fChiave) { memcpy(px, fondo, LATO * LATO * 2); return true; } fId = id; fChiave = k; return false; }
void conserva() { if (fondo) memcpy(fondo, px, LATO * LATO * 2); }
uint8_t* mk; int mx0, mx1, my0, my1;
void ammorbidisci() {
  uint8_t r[2][240] = {}; int y0 = max(1, my0 - 1), y1 = min(128, my1 + 1);
  for (int y = y0; y <= y1; y++) { uint8_t* q = mk + y * 240; memcpy(r[y & 1], q, 240); const uint8_t *su = y == y0 ? q - 240 : r[~y & 1], *me = r[y & 1], *giu = q + 240;
    for (int x = 1; x < 239; x++) q[x] = (su[x - 1] + 2 * su[x] + su[x + 1] + 2 * me[x - 1] + 4 * me[x] + 2 * me[x + 1] + giu[x - 1] + 2 * giu[x] + giu[x + 1]) >> 4; }
}
void maschera(const String& s, const lgfx::IFont* f) {
  static LGFX_Sprite m; if (!mk) { m.setPsram(true); m.setColorDepth(lgfx::grayscale_8bit); mk = (uint8_t*)m.createSprite(240, 130); }
  m.fillScreen(0); m.setFont(f); m.setTextDatum(top_left); m.setTextColor(0xFFFFFFu); m.drawString(s, 4, 2);
  mx0 = 239; my0 = 129; mx1 = my1 = 0; for (int y = 0; y < 129; y++) for (int x = 0; x < 239; x++) if (mk[y * 240 + x]) { mx0 = min(mx0, x); mx1 = max(mx1, x); my0 = min(my0, y); my1 = max(my1, y); }
  if (mx0 > mx1) mx0 = mx1 = my0 = my1 = 0;
}
