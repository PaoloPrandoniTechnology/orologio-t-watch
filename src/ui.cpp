#include "ui.h"
#include "font_dati.h"

uint16_t accento = CIANO;
Dito dito;
static lgfx::VLWfont car[14];
static lgfx::PointerWrapper dati[14];
static const uint16_t *tabAng, *tabRag;                 // angolo e raggio di ogni punto dal centro: anelli grandi veloci

uint16_t mischia(uint16_t a, uint16_t b, float k) {
  int q = constrain((int)(k * 32), 0, 32);
  uint32_t x = (a | (a << 16)) & 0x07E0F81F, y = (b | (b << 16)) & 0x07E0F81F;
  x = ((x * (32 - q) + y * q) >> 5) & 0x07E0F81F;
  return x | (x >> 16);
}
uint16_t arcobaleno(float h, float s, float v) {
  h -= floorf(h); float f = h * 6; int i = f; f -= i;
  float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), r, g, b;
  switch (i % 6) { case 0: r = v; g = t; b = p; break; case 1: r = q; g = v; b = p; break; case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break; case 4: r = t; g = p; b = v; break; default: r = v; g = p; b = q; }
  return rgb(r * 255, g * 255, b * 255);
}

void uiInizia() {
  const uint8_t* d[] = {F14_dati, F18_dati, F24_dati, F34_dati, N54_dati, N78_dati, N110_dati, F12_dati, E28_dati, E40_dati, E72_dati, M54_dati, M80_dati, E130_dati};
  const size_t n[] = {sizeof F14_dati, sizeof F18_dati, sizeof F24_dati, sizeof F34_dati, sizeof N54_dati, sizeof N78_dati, sizeof N110_dati, sizeof F12_dati, sizeof E28_dati, sizeof E40_dati, sizeof E72_dati, sizeof M54_dati, sizeof M80_dati, sizeof E130_dati};
  for (int i = 0; i < 14; i++) { dati[i].set(d[i], n[i]); if (!car[i].loadFont(&dati[i])) Serial.printf("font %d non caricato\n", i); }
  extern const uint16_t cerchi[] asm("_binary_dati_cerchi_bin_start"); tabAng = cerchi; tabRag = cerchi + LATO * LATO;      // angolo e raggio di ogni punto, già calcolati (strumenti/cerchi.py): qui ci voleva più di un secondo
}

// ---------------------------------------------------------------- testo
const lgfx::IFont* carattere(Car f) { return &car[f]; }
int largo(const String& s, Car f) { tela.setFont(&car[f]); return tela.textWidth(s); }
int testo(const String& s, int x, int y, Car f, uint16_t c, int al) {
  static const int8_t alza[] = {5, 7, 9, 13, 20, 29, 40, 4, 10, 15, 26, 20, 29, 47};     // metà altezza delle maiuscole: y è il centro ottico
  tela.setFont(&car[f]); tela.setTextColor(c);
  tela.setTextDatum(al == 0 ? baseline_left : al == 1 ? baseline_center : baseline_right);
  return tela.drawString(s, x, y + alza[f]);
}
static int aCapo(const String& s, int w, Car f, void (*riga)(const String&, int, void*), void* p) {
  int n = 0; String r; int i = 0;
  while (i <= (int)s.length()) {
    int j = i; while (j < (int)s.length() && s[j] != ' ' && s[j] != '\n') j++;
    String parola = s.substring(i, j), prova = r.length() ? r + " " + parola : parola;
    if (r.length() && largo(prova, f) > w) { if (riga) riga(r, n, p); n++; r = parola; } else r = prova;
    if (j < (int)s.length() && s[j] == '\n') { if (riga) riga(r, n, p); n++; r = ""; }
    i = j + 1;
  }
  if (r.length()) { if (riga) riga(r, n, p); n++; }
  return n;
}
int righeTesto(const String& s, int w, Car f) { return aCapo(s, w, f, nullptr, nullptr); }
void testoBox(const String& s, int x, int y, int w, int righe, Car f, uint16_t c, int al, int passo) {
  static const int alt[] = {18, 23, 30, 42, 62, 88, 120, 16, 34, 46, 80, 62, 90, 140};
  struct P { int x, y, w, righe, passo, al; Car f; uint16_t c; } p = {x, y, w, righe, passo ? passo : alt[f], al, f, c};
  aCapo(s, w, f, [](const String& r, int n, void* v) { auto& p = *(P*)v; if (n >= p.righe) return; int yy = p.y + n * p.passo;
    if (yy < -20 || yy > 260) return;
    testo(r, p.al == 0 ? p.x : p.al == 1 ? p.x + p.w / 2 : p.x + p.w, yy, p.f, p.c, p.al); }, &p);
}

// ---------------------------------------------------------------- forme
void sfondo(uint16_t a, uint16_t b) {
  for (int y = 0; y < LATO; y++) { uint16_t c = swp(a == b ? a : mischia(a, b, y / 239.0f)); uint32_t cc = c | (c << 16); uint32_t* r = (uint32_t*)(px + y * LATO); for (int i = 0; i < LATO / 2; i++) r[i] = cc; }
}
void anello(int cx, int cy, float r0, float r1, float a0, float a1, uint16_t c0, uint16_t c1, bool tondo) {
  if (a1 <= a0) return;
  bool intero = a1 - a0 >= 359.9f, tab = cx == 120 && cy == 120;
  int R = ceilf(r1) + 1; float am = fmodf(a0, 360); if (am < 0) am += 360; float ap = a1 - a0;
  for (int y = max(0, cy - R); y < min(LATO, cy + R); y++) for (int x = max(0, cx - R); x < min(LATO, cx + R); x++) {
    float r, a;
    if (tab) { r = tabRag[y * LATO + x] / 64.0f; if (r < r0 - 1 || r > r1 + 1) continue; a = tabAng[y * LATO + x] * (360 / 65535.0f); }
    else { float dx = x - cx + 0.5f, dy = y - cy + 0.5f; r = dx * dx + dy * dy; if (r < (r0 - 1) * max(0.0f, r0 - 1) || r > (r1 + 1) * (r1 + 1)) continue; r = sqrtf(r); a = atan2f(dx, -dy) * 57.29578f; if (a < 0) a += 360; }
    float q = min(r - r0, r1 - r) + 0.5f; if (q <= 0) continue; if (q > 1) q = 1;
    float d = a - am; if (d < 0) d += 360;
    if (!intero && d > ap) continue;
    uint16_t c = c0 == c1 ? c0 : mischia(c0, c1, d / ap);
    uint16_t& p = px[y * LATO + x]; p = q >= 1 ? swp(c) : swp(mischia(swp(p), c, q));
  }
  if (tondo && !intero) {
    float m = (r0 + r1) / 2, s = (r1 - r0) / 2;
    for (int i = 0; i < 2; i++) { float g = (i ? a1 : a0) * DEG_TO_RAD; tela.fillSmoothCircle(cx + sinf(g) * m, cy - cosf(g) * m, s, i ? c1 : c0); }
  }
}
void scheda(int x, int y, int w, int h, uint16_t c, int r) { if (y > 240 || y + h < 0) return; tela.fillSmoothRoundRect(x, y, w, h, r, c); }
void barra(int x, int y, int w, int h, float k, uint16_t c, uint16_t f) {
  tela.fillSmoothRoundRect(x, y, w, h, h / 2, f);
  int q = constrain(k, 0.0f, 1.0f) * w; if (q >= h) tela.fillSmoothRoundRect(x, y, q, h, h / 2, c);
}
void lancetta(float g, float da, float a, float s, uint16_t c, int cx, int cy) {
  float r = g * DEG_TO_RAD, sx = sinf(r), sy = -cosf(r);
  tela.drawWideLine(cx + sx * da, cy + sy * da, cx + sx * a, cy + sy * a, s, c);
}
void scurisci(int x, int y, int w, int h, int n) {
  for (int j = max(0, y); j < min(LATO, y + h); j++) for (int i = max(0, x); i < min(LATO, x + w); i++) {
    uint16_t& p = px[j * LATO + i]; uint16_t c = swp(p); for (int k = 0; k < n; k++) c = (c >> 1) & 0x7BEF; p = swp(c); }
}

// ---------------------------------------------------------------- icone
void icona(Icona i, int x, int y, uint16_t c, float k) {
  auto L = [&](float a, float b, float d, float e, float s = 1.6f) { tela.drawWideLine(x + a * k, y + b * k, x + d * k, y + e * k, s * k / 1.6f * 0.8f + 0.3f, c); };
  auto C = [&](float a, float b, float r) { tela.fillSmoothCircle(x + a * k, y + b * k, r * k, c); };
  auto O = [&](float a, float b, float r, float s = 2.2f) { anello(x + a * k, y + b * k, (r - s) * k, r * k, 0, 360, c, c); };
  auto A = [&](float a, float b, float r, float g0, float g1, float s = 2.2f) { anello(x + a * k, y + b * k, (r - s) * k, r * k, g0, g1, c, c); };
  auto R = [&](float a, float b, float w, float h, float r = 2) { tela.fillSmoothRoundRect(x + a * k, y + b * k, w * k, h * k, r * k, c); };
  auto T = [&](float a, float b, float d, float e, float f, float g) { tela.fillTriangle(x + a * k, y + b * k, x + d * k, y + e * k, x + f * k, y + g * k, c); };
  switch (i) {
    case I_LUCE: A(0, -2, 8, -145, 145); L(-3, 5, -3, 7); L(3, 5, 3, 7); R(-4, 8, 8, 3, 1); break;
    case I_CASA: L(-10, 0, 0, -9); L(0, -9, 10, 0); L(-7, -1, -7, 9); L(7, -1, 7, 9); L(-7, 9, 7, 9); R(-2, 3, 5, 6, 1); break;
    case I_METEO: C(-3, 2, 5); C(4, 0, 6); R(-8, 2, 17, 6, 3); break;
    case I_MUSICA: case I_NOTA: C(-5, 7, 3.5); C(6, 5, 3.5); L(-2, 7, -2, -7); L(9, 5, 9, -9); L(-2, -7, 9, -9, 3); break;
    case I_TIMER: O(0, 2, 9); L(0, 2, 0, -3); L(-3, -10, 3, -10); break;
    case I_CRONO: O(0, 2, 9); L(0, 2, 4, -2); L(0, -8, 0, -11); L(8, -7, 10, -9); break;
    case I_SVEGLIA: O(0, 1, 8); L(0, 1, 0, -4); L(0, 1, 3, 3); L(-10, -6, -6, -10); L(10, -6, 6, -10); break;
    case I_CAL: R(-9, -8, 18, 17, 3); tela.fillRect(x - 7 * k, y - 2 * k, 14 * k, 9 * k, SCURO); C(-4, 2, 1.5); C(0, 2, 1.5); C(4, 2, 1.5); break;
    case I_PASSI: C(-4, -4, 4); C(-4, 4, 2.6); C(5, 0, 4); C(5, 8, 2.6); break;
    case I_BACCHETTA: L(-9, 9, 3, -3, 3); L(6, -10, 6, -4); L(3, -7, 9, -7); C(-3, -8, 1.3); C(9, 1, 1.3); break;
    case I_BOT: C(-5, 0, 4.5); C(5, 0, 4.5); tela.fillSmoothCircle(x - 4 * k, y - k, 1.6 * k, NERO); tela.fillSmoothCircle(x + 6 * k, y - k, 1.6 * k, NERO); A(0, 0, 11, -60, 60, 1.6); break;
    case I_AUTO: R(-11, -1, 22, 7, 3); R(-7, -7, 14, 8, 3); tela.fillSmoothCircle(x - 6 * k, y + 6 * k, 3.4 * k, SCURO); tela.fillSmoothCircle(x + 6 * k, y + 6 * k, 3.4 * k, SCURO); C(-6, 6, 2.2); C(6, 6, 2.2); break;
    case I_FULMINE: T(2, -11, -7, 2, 0, 2); T(-2, 11, 7, -2, 0, -2); break;
    case I_TV: R(-11, -8, 22, 14, 2); tela.fillRect(x - 9 * k, y - 6 * k, 18 * k, 10 * k, SCURO); L(-5, 9, 5, 9); break;
    case I_TORCIA: R(-3, 0, 6, 11, 2); T(-7, -7, 7, -7, 0, 4); L(-6, -10, 6, -10); break;
    case I_LIVELLA: R(-11, -4, 22, 8, 4); tela.fillSmoothCircle(x + 2 * k, y, 3 * k, SCURO); break;
    case I_WIFI: C(0, 7, 2); A(0, 7, 8, -45, 45); A(0, 7, 14, -45, 45); break;
    case I_CALC: for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) C(a * 7, b * 7, 2.2); break;
    case I_DADO: R(-9, -9, 18, 18, 4); for (int a = -1; a < 2; a++) tela.fillSmoothCircle(x + a * 5 * k, y + a * 5 * k, 1.8 * k, SCURO); break;
    case I_GIOCO: R(-11, -5, 22, 11, 5); tela.fillRect(x - 7 * k, y - 1, 5 * k, 2 * k, SCURO); tela.fillRect(x - 5.5 * k, y - 2 * k, 2 * k, 5 * k, SCURO); tela.fillSmoothCircle(x + 5 * k, y, 1.7 * k, SCURO); break;
    case I_CUBO: L(0, -10, 9, -5); L(9, -5, 9, 5); L(9, 5, 0, 10); L(0, 10, -9, 5); L(-9, 5, -9, -5); L(-9, -5, 0, -10); L(0, 0, 0, 10); L(0, 0, 9, -5); L(0, 0, -9, -5); break;
    case I_ONDA: for (int a = -10; a < 10; a += 2) L(a, sinf(a * 0.6f) * 7, a + 2, sinf((a + 2) * 0.6f) * 7); break;
    case I_SPADA: L(-9, 9, -4, 4, 4); L(-3, 3, 10, -10, 2.4); break;
    case I_CUORE: C(-4, -3, 5); C(4, -3, 5); T(-8.5, 0, 8.5, 0, 0, 10); break;
    case I_INGRANAGGIO: O(0, 0, 7, 3); for (int a = 0; a < 8; a++) { float g = a * PI / 4; L(sinf(g) * 7, cosf(g) * 7, sinf(g) * 10, cosf(g) * 10, 2.4); } break;
    case I_CAMPANA: C(0, -3, 6); R(-6, -3, 12, 8, 1); L(-9, 5, 9, 5); C(0, 9, 2); break;
    case I_BATTERIA: R(-10, -5, 18, 11, 2); R(9, -2, 3, 5, 1); break;
    case I_LUNA: C(0, 0, 9); tela.fillSmoothCircle(x + 4 * k, y - 3 * k, 8 * k, SCURO); break;
    case I_QR: R(-9, -9, 7, 7, 1); R(2, -9, 7, 7, 1); R(-9, 2, 7, 7, 1); R(2, 2, 3, 3, 0); R(6, 6, 3, 3, 0); break;
    case I_CHAT: R(-10, -8, 20, 13, 5); T(-5, 3, 1, 3, -6, 10); break;
    case I_FUOCO: C(0, 3, 6); T(-6, 2, 6, 2, 1, -11); break;
    case I_GOCCIA: C(0, 3, 6); T(-5.5, 1, 5.5, 1, 0, -10); break;
    case I_TENDA: L(-10, -8, 10, -8); for (int a = 0; a < 4; a++) L(-9, -4 + a * 4, 9, -4 + a * 4); break;
    case I_TEL: R(-6, -10, 12, 20, 3); tela.fillRect(x - 4 * k, y - 7 * k, 8 * k, 12 * k, SCURO); break;
    case I_BERSAGLIO: O(0, 0, 10, 2); O(0, 0, 5.5, 2); C(0, 0, 1.7); break;
    case I_PENNELLO: L(8, -9, 0, 0, 3); C(-4, 5, 4.5); break;
    case I_STELLA: for (int a = 0; a < 5; a++) { float g = a * 1.2566f, h = 0.6283f; T(sinf(g) * 11, -cosf(g) * 11, sinf(g + h) * 5, -cosf(g + h) * 5, 0, 0); T(sinf(g) * 11, -cosf(g) * 11, sinf(g - h) * 5, -cosf(g - h) * 5, 0, 0); } break;
    case I_SERPE: L(-9, 7, 2, 7, 3); L(2, 7, 2, -2, 3); L(2, -2, 9, -2, 3); L(9, -2, 9, -8, 3); C(-9, -6, 2.4); break;
    case I_BOMBA: C(-1, 3, 8); L(4, -4, 8, -8); C(9, -10, 2); break;
    case I_PULSE: L(-11, 0, -5, 0); L(-5, 0, -2, -8); L(-2, -8, 3, 8); L(3, 8, 6, 0); L(6, 0, 11, 0); break;
    case I_GLOBO: O(0, 0, 10, 1.8); L(-9, 0, 9, 0, 1.2); L(0, -9, 0, 9, 1.2); A(-6, 0, 11, 40, 140, 1.4); A(6, 0, 11, 220, 320, 1.4); break;
    case I_TERMO: C(0, 6, 5); R(-2.5, -11, 5, 16, 2.5); break;
    case I_AEREO: L(0, -10, 0, 8, 3.4); T(0, -4, -11, 4, 0, 2); T(0, -4, 11, 4, 0, 2); T(0, 5, -5, 10, 0, 9); T(0, 5, 5, 10, 0, 9); break;
    case I_POMODORO: C(-3, 2, 7); C(3, 2, 7); L(0, -5, 0, -10, 2); L(0, -6, 6, -9, 2); L(0, -6, -6, -9, 2); break;
    case I_UCCELLO: C(-1, 0, 7.5); T(5, -2, 12, 1, 5, 4); T(-6, -2, -12, -6, -9, 4); tela.fillSmoothCircle(x + 2 * k, y - 2 * k, 1.8 * k, SCURO); break;
    case I_MURO: for (int a = -1; a < 2; a++) { R(-10, a * 6 - 6, a ? 9 : 5, 4.5, 1); R(a ? 1 : -3, a * 6 - 6, 9, 4.5, 1); if (!a) R(8, -6, 3, 4.5, 1); } C(0, 10, 2); break;
    case I_BLOCCHI: R(-10, 1, 6, 6, 1); R(-3, 1, 6, 6, 1); R(4, 1, 6, 6, 1); R(-3, -6, 6, 6, 1); break;
    case I_QUATTRO: for (int a = 0; a < 4; a++) A(0, 0, 11, a * 90 + 6, a * 90 + 84, 6); break;
    case I_2048: tela.drawRoundRect(x - 11 * k, y - 9 * k, 22 * k, 18 * k, 4 * k, c); L(-6, -3, -2, -3); L(-2, -3, -2, 0); L(-2, 0, -6, 4); L(-6, 4, -2, 4); L(3, -4, 2, 1); L(2, 1, 7, 1); L(6, -2, 6, 5); break;
    case I_PONG: R(-11, -8, 3.5, 11, 1); R(8, -2, 3.5, 11, 1); C(1, -1, 2.6); break;
    case I_ZAMPA: C(0, 4, 5.5); C(-8, -1, 2.6); C(-3, -6, 2.8); C(3, -6, 2.8); C(8, -1, 2.6); break;
    case I_FIORE: for (int a = 0; a < 6; a++) O(sinf(a * PI / 3) * 5, cosf(a * PI / 3) * 5, 5.5, 1.5); break;
    case I_TAMBURO: R(-9, -1, 18, 10, 3); tela.fillRect(x - 7 * k, y + 2 * k, 14 * k, 3 * k, SCURO); L(-10, -10, -2, -3); L(10, -10, 2, -3); break;
    case I_LABIRINTO: L(-9, -9, 9, -9); L(9, -9, 9, 9); L(9, 9, -9, 9); L(-9, 9, -9, -4); L(-9, -4, 4, -4); L(4, -4, 4, 4); L(4, 4, -4, 4); C(-1, 0, 2); break;
    case I_PORTA: L(-11, -9, -4, -4); L(11, -9, 4, -4); L(-11, 9, -4, 4); L(11, 9, 4, 4); R(-4, -4, 8, 8, 0); break;
    case I_CELLE: R(-3, -10, 6, 6, 1); R(4, -3, 6, 6, 1); R(-10, 4, 6, 6, 1); R(-3, 4, 6, 6, 1); R(4, 4, 6, 6, 1); break;
    case I_ANTENNA: C(0, -3, 2.4); L(0, -2, 0, 10); A(0, -3, 7, 45, 135); A(0, -3, 11, 45, 135); A(0, -3, 7, 225, 315); A(0, -3, 11, 225, 315); break;
    case I_CLESSIDRA: L(-7, -10, 7, -10); L(-7, 10, 7, 10); T(-6, -9, 6, -9, 0, 0); T(-6, 9, 6, 9, 0, 0); break;
    case I_METRONOMO: L(-4, -9, -8, 9); L(4, -9, 8, 9); L(-4, -9, 4, -9); L(-8, 9, 8, 9); L(0, 6, 6, -7); break;
    case I_LISTA: for (int a = -1; a < 2; a++) { C(-8, a * 6, 1.6); L(-3, a * 6, 9, a * 6); } break;
  }
}
void iconaMeteo(const String& s, int x, int y, float k, bool notte) {
  auto nuvola = [&](int dx, int dy, float q, uint16_t c) { cerchio(x + dx - 7 * q, y + dy + 2 * q, 6 * q, c); cerchio(x + dx + 2 * q, y + dy - 3 * q, 9 * q, c); cerchio(x + dx + 11 * q, y + dy + 3 * q, 5.5 * q, c); tela.fillSmoothRoundRect(x + dx - 13 * q, y + dy, 29 * q, 9 * q, 4 * q, c); };
  uint16_t sole = rgb(255, 196, 40), luna = rgb(220, 226, 255), nub = rgb(196, 206, 222), nera = rgb(120, 130, 150);
  bool part = s == "partlycloudy", pio = s.indexOf("rain") >= 0 || s == "pouring", temp = s.indexOf("lightning") >= 0, neve = s.indexOf("snow") >= 0, nebbia = s == "fog", vento = s.startsWith("windy");
  if (s == "sunny" || s == "clear-night" || part) {
    int dx = part ? -6 * k : 0, dy = part ? -5 * k : 0;
    if (notte || s == "clear-night") { cerchio(x + dx, y + dy, 11 * k, luna); cerchio(x + dx + 5 * k, y + dy - 4 * k, 9.5 * k, NERO); }
    else { cerchio(x + dx, y + dy, 9 * k, sole); for (int i = 0; i < 8; i++) lancetta(i * 45 + millis() * 0.01f, 12 * k, 16 * k, 1.2 * k, sole, x + dx, y + dy); }
    if (part) nuvola(3 * k, 5 * k, 0.8 * k, nub);
    return;
  }
  if (nebbia || vento) { for (int i = 0; i < 4; i++) tela.fillSmoothRoundRect(x - 15 * k + (i % 2) * 5 * k, y - 10 * k + i * 7 * k, 25 * k, 3 * k, 1, nub); return; }
  nuvola(0, pio || neve || temp ? -5 * k : 0, k, pio || temp ? nera : nub);
  for (int i = 0; i < 3 && (pio || neve); i++) { float f = fmodf(millis() / 900.0f + i * 0.37f, 1); int gx = x - 8 * k + i * 8 * k, gy = y + 6 * k + f * 10 * k; if (neve) cerchio(gx, gy, 1.8 * k, BIANCO); else tela.drawWideLine(gx, gy, gx - 2 * k, gy + 4 * k, 1, rgb(80, 170, 255)); }
  if (temp) { tela.fillTriangle(x + 2 * k, y + 2 * k, x - 5 * k, y + 11 * k, x, y + 11 * k, sole); tela.fillTriangle(x - 1 * k, y + 18 * k, x + 5 * k, y + 8 * k, x, y + 8 * k, sole); }
}

// ---------------------------------------------------------------- tocco
// Il dito si legge in un compito a parte, 100 volte al secondo: disegnando si perdevano campioni e uno scorrimento veloce sembrava un tocco.
struct Evento { bool giu; int16_t x, y; };
static QueueHandle_t eventi; static volatile int16_t qx, qy; static volatile bool vigile = false, aspettaSu = false;
extern int dita;
static void lavoroTocco(void*) {
  bool giu = false; int x = 0, y = 0, buchi = 0;
  for (;;) {
    if (!vigile) { giu = false; delay(40); continue; }
    int a, b; bool g = leggiTocco(a, b);
    if (aspettaSu) { if (!g) aspettaSu = false; delay(10); continue; }                   // il tocco che ha acceso lo schermo non fa altro
    if (g && !giu && dita > 1) { aspettaSu = true; continue; }                           // palmo o manica: due punti insieme
    if (g) { buchi = 0; x = a; y = b; qx = x; qy = y; if (!giu) { giu = true; Evento e = {true, (int16_t)x, (int16_t)y}; xQueueSend(eventi, &e, 0); } }
    else if (giu && ++buchi > 1) { giu = false; Evento e = {false, (int16_t)x, (int16_t)y}; xQueueSend(eventi, &e, portMAX_DELAY); }
    delay(10);
  }
}
void toccoVigile(bool si) {
  if (!eventi) { eventi = xQueueCreate(8, sizeof(Evento)); xTaskCreatePinnedToCore(lavoroTocco, "tocco", 3072, nullptr, 3, nullptr, 0); }
  if (si == vigile) return; aspettaSu = si; vigile = si; xQueueReset(eventi); dito = Dito();
}
static bool finto; static int fx, fy; static bool fGiu;
void ditoFinto(bool giu, int x, int y) { finto = true; fGiu = giu; fx = x; fy = y; }
int ditoLargo = 14, ditoLungo = 650;
void leggiDito() {
  int x = dito.x, y = dito.y; bool g = dito.giu; Evento e;
  if (finto) { g = fGiu; x = fx; y = fy; if (!fGiu) finto = false; }
  else if (xQueueReceive(eventi, &e, 0) == pdTRUE) { g = e.giu; x = e.x; y = e.y; }
  else if (g) { x = qx; y = qy; }
  dito.appena = g && !dito.giu; dito.su = !g && dito.giu; dito.tap = false; dito.swipe = 0;
  if (dito.appena) { dito.x0 = x; dito.y0 = y; dito.da = millis(); dito.lungo = false; dito.dx = dito.dy = 0; }
  else if (g) { dito.dx = x - dito.x; dito.dy = y - dito.y; }
  if (g || dito.su) { dito.x = x; dito.y = y; resta(); }
  dito.giu = g;
  int tx = dito.x - dito.x0, ty = dito.y - dito.y0; uint32_t d = millis() - dito.da;
  if (g && !dito.lungo && d > ditoLungo && abs(tx) < ditoLargo && abs(ty) < ditoLargo) dito.lungo = true;
  if (dito.su) {
    if (abs(tx) < ditoLargo && abs(ty) < ditoLargo && d < ditoLungo) dito.tap = true;
    else if (d < 900 && max(abs(tx), abs(ty)) > max(26, ditoLargo)) dito.swipe = abs(tx) > abs(ty) ? (tx > 0 ? 1 : 2) : (ty > 0 ? 3 : 4);
  }
}
// per i comandi che si sentono in tutta la casa: vale solo tenendo premuto mezzo secondo, un tocco lo spiega e basta
bool tenuto(int x, int y, int w, int h, uint16_t c, int ms) {
  static bool fatto = false; if (!dito.giu) fatto = false;
  if (toccato(x, y, w, h)) { brindisi("Tieni premuto"); return false; }
  if (fatto || !dito.giu || dito.x0 < x || dito.x0 >= x + w || dito.y0 < y || dito.y0 >= y + h || abs(dito.x - dito.x0) > 16 || abs(dito.y - dito.y0) > 16) return false;
  float k = (millis() - dito.da) / (float)ms; fps = 40; if (k > .15f) tela.fillSmoothRoundRect(x + 6, y + h - 9, max(6, (int)((w - 12) * min(1.0f, k))), 5, 2, c);
  if (k < 1) return false; fatto = true; vibra(60); return true;
}
bool toccato(int x, int y, int w, int h) {
  if (!dito.tap || dito.x0 < x || dito.x0 >= x + w || dito.y0 < y || dito.y0 >= y + h) return false;
  dito.tap = false; vibra(18); suonoClic(); return true;
}
bool tieni(int x, int y, int w, int h) { return dito.giu && dito.x >= x && dito.x < x + w && dito.y >= y && dito.y < y + h; }
bool bottone(const String& s, int x, int y, int w, int h, uint16_t c, uint16_t ct) {
  bool p = tieni(x, y, w, h) && dito.x0 >= x && dito.x0 < x + w && dito.y0 >= y && dito.y0 < y + h;
  int m = p ? 2 : 0;
  scheda(x + m, y + m, w - 2 * m, h - 2 * m, p ? mischia(c, BIANCO, 0.25) : c, min(h / 2, 16));
  Car f = h >= 40 && largo(s, F18) < w - 12 ? F18 : F14;
  testo(s, x + w / 2, y + h / 2, f, ct);
  return toccato(x, y, w, h);
}
void Scorri::passo(int alt, int vis) {
  float m = max(0, alt - vis);
  if (dito.giu && !dito.appena) { y -= dito.dy * (y < 0 || y > m ? 0.4f : 1); v = -dito.dy / max(dt, 0.01f); }
  else { y += v * dt; v *= powf(0.02f, dt); if (y < 0) { y += (0 - y) * min(1.0f, dt * 12); v = 0; } else if (y > m) { y += (m - y) * min(1.0f, dt * 12); v = 0; } }
  if (fabsf(v) > 20) fps = 40;
  fondo = m;
  if (m > 0 && (dito.giu || fabsf(v) > 5)) { int h = max(20, vis * vis / alt), yy = 240 - vis + 4 + (vis - h - 8) * constrain(y / m, 0.0f, 1.0f); tela.fillSmoothRoundRect(235, yy, 3, h, 1, GRIGIO); }
}
