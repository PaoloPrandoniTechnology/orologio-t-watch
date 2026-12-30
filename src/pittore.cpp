// Pittore LED: si dipingono, si animano e si conservano i 379 LED della cucina. Tutto è nel verso di chi guarda: la sinistra
// dell'orologio è la sinistra della striscia, il cambio di verso sta in un posto solo (ledIndice in rete.cpp).
#include "quadro.h"
#include <esp_partition.h>
#include <esp_random.h>
#define N LED_CUCINA
#define FILM_MAX 500                                          // 25 secondi a 20 fotogrammi
#define ANNULLA 12
struct C3 { uint8_t r, g, b; };
static C3 *q, *u, *s, *ann, *film, *mand;                     // quadro dipinto, uscita, scena, passi da annullare, film, ultimi mandati
static C3 c1 = {255, 0, 90}, c2 = {0, 90, 255};               // colore in uso e colore di prima (l'altro capo della sfumatura)
static int nAnn = 0, iAnn = 0, tavolozza = -1, att = 0, largh = 1, simm = 0, zoom = 1, z0 = 0, moto_ = 0, scena = -1, pag = 0, prossima = 0, nFilm = 0, reg = 0;   // reg: 1 registra, 2 rivede
static float fase = 0, velo = .45f, corsa = 0, tinta = .93f, sat = 1; static uint32_t filmDa = 0, usato = 0, messo = 0;

static inline float caso01() { return (esp_random() & 0xFFFF) / 65535.0f; }
static C3 hsv(float h, float s, float v) { h = (h - floorf(h)) * 6; auto k = [&](float n) { float a = fmodf(n + h, 6); return uint8_t(255 * v * (1 - s * constrain(min(a, 4 - a), 0.0f, 1.0f))); }; return {k(5), k(3), k(1)}; }
static inline C3 mix(C3 a, C3 b, float k) { k = constrain(k, 0.0f, 1.0f); return {uint8_t(a.r + (b.r - a.r) * k), uint8_t(a.g + (b.g - a.g) * k), uint8_t(a.b + (b.b - a.b) * k)}; }
static inline C3 per(C3 a, float k) { return {(uint8_t)min(255.0f, a.r * k), (uint8_t)min(255.0f, a.g * k), (uint8_t)min(255.0f, a.b * k)}; }
static inline uint16_t col(C3 c) { return rgb(c.r, c.g, c.b); }
static inline void piu(C3* d, int i, C3 c, float k) { if ((unsigned)i >= N || k <= 0) return; C3& p = d[i]; p = {(uint8_t)min(255.0f, p.r + c.r * k), (uint8_t)min(255.0f, p.g + c.g * k), (uint8_t)min(255.0f, p.b + c.b * k)}; }
static C3 leggi(const C3* b, float x) { x = fmodf(x, N); if (x < 0) x += N; int i = min((int)x, N - 1); return mix(b[i], b[(i + 1) % N], x - i); }

// ---- tavolozze: cinque tappe che girano in tondo
static const struct { const char* n; uint32_t c[5]; } T[] = {
  {"Arcobaleno", {0xFF0000, 0xFFD000, 0x00FF40, 0x0080FF, 0xC000FF}}, {"Tramonto", {0xFF3000, 0xFF8000, 0xFF2060, 0x8010A0, 0x300060}}, {"Oceano", {0x001060, 0x0050FF, 0x00D0FF, 0x40FFD0, 0x0080A0}},
  {"Foresta", {0x003000, 0x20A000, 0xA0E000, 0x008040, 0x305000}}, {"Fuoco", {0x500000, 0xFF2000, 0xFF8000, 0xFFD040, 0xFF4000}}, {"Aurora", {0x00FF80, 0x00C0C0, 0x4040FF, 0xA000E0, 0x00A060}},
  {"Caramella", {0xFF2080, 0xFF80C0, 0x40E0FF, 0xFFE060, 0xC040FF}}, {"Italia", {0x00B030, 0x00B030, 0xFFFFFF, 0xFF1010, 0xFF1010}}, {"Neon", {0xFF00A0, 0x00FFE0, 0x8000FF, 0xC0FF00, 0x0060FF}},
  {"Ghiaccio", {0xFFFFFF, 0x80D0FF, 0x2070FF, 0xA0F0FF, 0xE0F8FF}}, {"Natale", {0xFF0000, 0xFFB000, 0x00A020, 0xFFFFFF, 0x00A020}}, {"Candela", {0xFF6010, 0xFF9030, 0xFFC070, 0xFF8020, 0xE04000}}};
#define N_TAV 12
static C3 tav(int p, float t) { t = (t - floorf(t)) * 5; int i = t; auto k = [&](int j) { uint32_t c = T[p].c[j % 5]; return C3{uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)}; }; return mix(k(i), k(i + 1), t - i); }
static C3 tono(float t) { return tavolozza < 0 ? c1 : tav(tavolozza, t); }              // colore del pennello: fisso, o dalla tavolozza
static C3 tonoVivo(float t) { return tavolozza < 0 ? hsv(tinta + t * .35f, sat, 1) : tav(tavolozza, t); }   // per le scene: anche da un colore solo nascono sfumature

// ---- annulla e quadri conservati (un settore di memoria per ciascuno, nella zona libera)
static void segna() { memcpy(ann + iAnn * N, q, N * 3); iAnn = (iAnn + 1) % ANNULLA; nAnn = min(nAnn + 1, ANNULLA); }
static C3* ultimo() { return ann + (iAnn + ANNULLA - 1) % ANNULLA * N; }
static void annulla() { if (!nAnn) { brindisi("Niente da annullare"); return; } memcpy(q, ultimo(), N * 3); iAnn = (iAnn + ANNULLA - 1) % ANNULLA; nAnn--; }
struct Quadro { uint32_t segno; uint8_t moto, v; uint16_t libero; C3 c[N]; };
#define SEGNO 0x54544950
static const esp_partition_t* zona() { static const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr); return p; }
static bool quadroLeggi(int i, Quadro& k) { return zona() && esp_partition_read(zona(), i * 4096, &k, sizeof k) == ESP_OK && k.segno == SEGNO; }
static bool quadroScrivi(int i) { static Quadro k; k = {SEGNO, (uint8_t)moto_, (uint8_t)(velo * 100), 0, {}}; memcpy(k.c, q, sizeof k.c); bool nero = true; for (auto& c : k.c) nero &= !(c.r | c.g | c.b); if (!zona() || esp_partition_erase_range(zona(), i * 4096, 4096) != ESP_OK) return false; return nero ||   // un quadro tutto nero libera il posto
  esp_partition_write(zona(), i * 4096, &k, sizeof k) == ESP_OK; }

// ---- attrezzi
enum { PENNELLO, SPRUZZO, SFUMA, GOMMA, SBAVA, STELLE, TRATTI, TIMBRO, RIEMPI, PRENDI, SPOSTA, POLSO };
static const char* AT[] = {"Pennello", "Spruzzo", "Sfuma", "Gomma", "Sbava", "Stelline", "Tratti", "Timbro", "Riempi", "Prendi", "Sposta", "Polso"};
static const uint16_t AC[] = {ROSA, CIANO, VIOLA, GRIGIO, AMBRA, BIANCO, VERDE, ROSSO, BLU, AMBRA, VERDE, VIOLA};
static const char* SI[] = {"Una", "Specchio", "Doppia", "Per 4"};
static const int LA[] = {1, 4, 10, 24};
static void metti(int i, C3 c, float k, bool somma = false) {                          // un LED, più i suoi gemelli
  auto uno = [&](int j) { if ((unsigned)j >= N) return; if (somma) piu(q, j, c, k); else q[j] = mix(q[j], c, k); };
  if ((unsigned)i >= N) return; uno(i); if (simm == 1) uno(N - 1 - i); else if (simm > 1) { int n = simm == 2 ? 2 : 4; for (int j = 1; j < n; j++) uno((i + j * N / n) % N); } }
static void passata(float a, float b, float v, bool tratti) { int w = LA[largh]; if (a > b) { float t = a; a = b; b = t; } for (int i = floorf(a) - w; i <= ceilf(b) + w; i++) { if (tratti && (i / (w + 2)) & 1) continue; float d = i < a ? a - i : i > b ? i - b : 0; metti(i, per(tono(corsa + i * .0045f), v), constrain((w + 1 - d) / (w * .5f + 1), 0.0f, 1.0f)); } }
static void dipingi() {
  int n = N / zoom; bool polso = att == POLSO; if (!dito.giu || dito.y0 < 50 || dito.y0 > 152) return;
  auto dove = [&](int x) { return z0 + (x + .5f) * n / 240; }; float x = dove(dito.x), xp = dove(dito.x - dito.dx), v = constrain((152 - dito.y) / 96.0f, .12f, 1.0f); v *= v;
  if (dito.appena) { if (att != PRENDI) segna(); xp = x; if (reg == 2) { reg = 0; } } corsa += fabsf(x - xp) * .002f;
  static float px_ = 0; if (polso) { x = constrain(N / 2 + moto.x * N * .8f, 0.0f, N - 1.0f); xp = dito.appena ? x : px_; px_ = x; v = 1; corsa += dt * .12f; }
  int w = LA[largh];
  switch (att) {
    case PENNELLO: case POLSO: passata(xp, x, v, false); break;
    case TRATTI: passata(xp, x, v, true); break;
    case SPRUZZO: for (int i = 0; i < 5 + w; i++) metti(x + (caso01() + caso01() + caso01() - 1.5f) * (w * 2 + 6), tono(corsa + caso01() * .15f), v * .45f, true); break;
    case GOMMA: { C3 t = c1; int tt = tavolozza; c1 = {0, 0, 0}; tavolozza = -1; passata(xp, x, 1, false); c1 = t; tavolozza = tt; } break;
    case STELLE: if (dito.appena || abs(dito.dx) > 1) for (int i = 0; i < 2; i++) metti(x + (caso01() - .5f) * (w * 4 + 8), i ? C3{255, 255, 255} : tono(caso01()), v); break;
    case SBAVA: { int d = x > xp ? 1 : -1; if (fabsf(x - xp) > .3f) for (int k = 0; k < w + 6; k++) { int i = x - d * k, j = i - d * 3; if ((unsigned)i < N && (unsigned)j < N) metti(i, q[j], .55f); } } break;
    case SFUMA: { memcpy(q, ultimo(), N * 3); float a = dove(dito.x0); int i0 = min(a, x), i1 = max(a, x); for (int i = i0; i <= i1; i++) { float k = (i - a) / (fabsf(x - a) < 1 ? 1 : x - a); metti(i, tavolozza < 0 ? mix(c2, c1, k) : tav(tavolozza, k * .8f), 1); } } break;
    case TIMBRO: { memcpy(q, ultimo(), N * 3); int r = w * 2 + 8; for (int i = -r; i <= r; i++) { float k = .5f + .5f * cosf(i * PI / r); metti(x + i, per(tonoVivo(i * .5f / r), v), k); } } break;
    case RIEMPI: for (int i = 0; i < n; i++) q[z0 + i] = per(tavolozza < 0 ? c1 : tav(tavolozza, (float)i / n), v); break;
    case PRENDI: { C3 c = q[constrain((int)x, 0, N - 1)]; int m = max(c.r, max(c.g, c.b)); if (m > 8) { if (dito.appena) c2 = c1; c1 = per(c, 255.0f / m); tavolozza = -1; } if (m > 8) prossima = 1; } break;
    case SPOSTA: { C3* o = ultimo(); int d = x - dove(dito.x0); for (int i = 0; i < N; i++) q[i] = o[((i - d) % N + N) % N]; } break;
  }
}

// ---- movimenti: fanno vivere il quadro senza cambiarlo
static const char* MO[] = {"Fermo", "Scorre", "Rimbalza", "Respira", "Brilla", "Onda", "Cangiante", "Comete", "Fiamma", "Temporale", "Faro", "Col polso"};
static void muovi(const C3* b) {
  fase += dt * velo * velo * 4; static float pol_ = 0, lampo = 0; pol_ += (moto.x * N * .5f - pol_) * min(1.0f, dt * 6); if (moto_ == 9) { lampo *= .8f; if (caso01() < dt * velo * 3) lampo = .5f + caso01() * .5f; }
  float rc = cosf(fase), rs = sinf(fase);
  for (int i = 0; i < N; i++) switch (moto_) {
    case 1: u[i] = leggi(b, i - fase * 60); break;
    case 2: u[i] = leggi(b, i - sinf(fase) * 90); break;
    case 3: u[i] = per(b[i], .12f + .88f * (.5f - .5f * cosf(fase * 2))); break;
    case 4: { float f = sinf(fase * (2 + caso(i) * 5) + caso(i + 400) * 6.3f); u[i] = f > .93f ? mix(b[i], {255, 255, 255}, (f - .93f) * 14) : per(b[i], .45f + .4f * f * f); } break;
    case 5: u[i] = leggi(b, i + sinf(i * .045f + fase * 3) * 16); break;
    case 6: { float r = b[i].r, g = b[i].g, l = b[i].b, y = .299f * r + .587f * g + .114f * l, a = .596f * r - .274f * g - .322f * l, c = .211f * r - .523f * g + .312f * l, A = a * rc - c * rs, C = a * rs + c * rc; auto k = [](float v) { return (uint8_t)constrain(v, 0.0f, 255.0f); }; u[i] = {k(y + .956f * A + .621f * C), k(y - .272f * A - .647f * C), k(y - 1.106f * A + 1.703f * C)}; } break;
    case 7: { float m = 0; for (int k = 0; k < 3; k++) { float d = fmodf(fase * 70 + k * N / 3.0f - i + N * 8, N); m = max(m, 1 - d / 80); } u[i] = per(b[i], .06f + .94f * max(0.0f, m) * m); } break;
    case 8: { float f = sinf(i * .13f + fase * 9) * sinf(i * .071f - fase * 13) + sinf(i * .31f + fase * 21) * .5f; u[i] = per(b[i], constrain(.62f + f * .4f, .1f, 1.0f)); } break;
    case 9: u[i] = mix(per(b[i], .3f), {225, 235, 255}, lampo * (caso(i / 40 + (int)(fase * 3) * 11) > .4f)); break;
    case 10: { float d = fabsf(i - (N / 2 + sinf(fase) * N * .48f)); u[i] = per(b[i], .05f + .95f * constrain(1.3f - d / 38, 0.0f, 1.0f)); } break;
    case 11: u[i] = leggi(b, i - pol_); break;
    default: u[i] = b[i]; }
}

// ---- scene: la striscia vive da sola, e il dito ci mette del suo
static const char* SC[] = {"Cometa", "Liquido", "Battito", "Spada", "Fuoco", "Aurora", "Pioggia", "Fuochi", "Palline", "Supercar", "Mare",
  "Lava", "Stelle", "Arcobaleno", "Plasma", "Serpente", "Traffico", "Lampi", "Pac-Man", "Orologio", "Consumi", "Gradi"};
#define N_SC 22
static void cala(float k) { for (int i = 0; i < N * 3; i++) ((uint8_t*)s)[i] *= k; }
static void scenaFai(bool pr) {
  static float a[24], b[24], c[24]; static uint8_t k[24]; float t = ora_ms * .001f * (.4f + velo * 1.4f); bool tocca = dito.giu && dito.y0 > 48 && dito.y0 < 200; float xd = dito.x * N / 240.0f;
  if (pr) { memset(s, 0, N * 3); for (int i = 0; i < 24; i++) { a[i] = caso01() * N; b[i] = (caso01() - .5f) * 160; c[i] = 0; k[i] = 0; } }
  auto palla = [&](float x, float r, C3 cc, float f = 1) { for (int i = x - r; i <= x + r + 1; i++) piu(s, i, cc, f * max(0.0f, 1 - fabsf(i - x) / r)); };
  switch (scena) {
    case 0: cala(.9f); b[0] = (b[0] + moto.x * 900 * dt) * .985f; a[0] += b[0] * dt; if (tocca) a[0] += (xd - a[0]) * .3f; if (a[0] < 0 || a[0] > N - 1) { a[0] = constrain(a[0], 0.0f, N - 1.0f); b[0] *= -.8f; if (fabsf(b[0]) > 20) vibra(12); } palla(a[0], 6, tonoVivo(t * .1f)); break;
    case 1: cala(0); a[1] += ((tocca ? xd : N / 2 + moto.x * N * .5f) - a[1]) * min(1.0f, dt * 4); for (int i = 0; i < N; i++) { float d = fabsf(i - a[1] + sinf(i * .09f + t * 4) * 14); if (d < 90) s[i] = mix(tonoVivo(d * .004f), {255, 255, 255}, (d / 90 - .75f) * 2); } break;
    case 2: { cala(.86f); float urto = max(fabsf(moto.forza - 1) * 2, tocca ? .8f : 0.0f); a[0] = max(a[0] > 1 ? 0 : a[0] * .9f, urto); float f = fmodf(t * 1.2f, 1); a[0] = max(a[0], max(expf(-f * 9), .7f * expf(-fabsf(f - .28f) * 12))* .75f); int l = min(1.0f, a[0]) * N / 2; for (int i = 0; i < l; i++) { C3 z = tonoVivo(i * .002f); piu(s, N / 2 - i, z, .4f); piu(s, N / 2 + 1 + i, z, .4f); } } break;
    case 3: { cala(0); a[0] = pr ? 0 : min(1.0f, a[0] + dt * 1.6f); float f = .75f + .15f * sinf(ora_ms * .05f) + min(.6f, fabsf(moto.forza - 1)); for (int i = 0; i < a[0] * N; i++) s[i] = mix(per(tonoVivo(0), f), {255, 255, 255}, fabsf(moto.forza - 1) * .7f); suonaContinuo(70 + fabsf(moto.forza - 1) * 160 + moto.y * 20, .3, DENTE); } break;
    case 4: { static uint8_t cal[N]; if (pr) memset(cal, 0, N); for (int i = 0; i < N; i++) { int v = (cal[max(0, i - 1)] + cal[i] * 2 + cal[min(N - 1, i + 1)]) / 4 - 3 - caso01() * 9; cal[i] = max(0, v); } for (int i = 0; i < 12; i++) { int p = tocca && i < 5 ? xd + (caso01() - .5f) * 24 : caso01() * N; if (p >= 0 && p < N) cal[p] = min(255, cal[p] + 90 + (int)(caso01() * 130)); }
      for (int i = 0; i < N; i++) { float h = cal[i] / 255.0f; s[i] = tavolozza < 0 ? C3{(uint8_t)min(255.0f, h * 620), (uint8_t)constrain(h * 420 - 60, 0.0f, 255.0f), (uint8_t)constrain(h * 500 - 380, 0.0f, 255.0f)} : per(tav(tavolozza, h * .7f), min(1.0f, h * 1.8f)); } } break;
    case 5: for (int i = 0; i < N; i++) { float v = sinf(i * .021f + t * .5f) + sinf(i * .037f - t * .7f) + sinf(i * .011f + t * .3f); s[i] = per(tavolozza < 0 ? tav(5, i * .0012f + t * .03f) : tav(tavolozza, i * .0012f + t * .03f), constrain(.35f + v * .3f, .03f, 1.0f)); } if (tocca) palla(xd, 40, {255, 255, 255}, .7f); break;
    case 6: cala(.88f); for (int i = 0; i < 24; i++) { c[i] -= dt * (1 + velo * 3); if (c[i] < 0) { c[i] = .4f + caso01() * 2; a[i] = tocca && i < 10 ? xd + (caso01() - .5f) * 20 : caso01() * N; b[i] = 1; } if (b[i] > 0) { float r = (1 - b[i]) * 9; piu(s, a[i] - r, tonoVivo(caso(i) * .5f), b[i] * .7f); piu(s, a[i] + r, tonoVivo(caso(i) * .5f), b[i] * .7f); b[i] -= dt * 2.6f; } } break;
    case 7: { cala(.93f); static float vita = 0; static int chi = 0; vita -= dt; if (vita < 0 || dito.appena) { vita = .9f - velo * .5f + caso01(); float x = tocca ? xd : 30 + caso01() * (N - 60); chi++; vibra(tocca ? 20 : 0); for (int i = 0; i < 24; i++) { a[i] = x; b[i] = (caso01() - .5f) * 320; c[i] = 1; } } for (int i = 0; i < 24; i++) if (c[i] > 0) { a[i] += b[i] * dt; b[i] *= .95f; c[i] -= dt * .9f; piu(s, a[i], mix(tavolozza < 0 ? hsv(chi * .23f + i * .006f, .9f, 1) : tav(tavolozza, chi * .23f), {255, 255, 255}, c[i] - .75f), c[i]); piu(s, a[i] + 1, tonoVivo(0), c[i] * .3f); } } break;
    case 8: cala(.72f); for (int i = 0; i < 7; i++) { b[i] += (moto.x * 700 + (tocca ? (xd - a[i]) * 3 : 0)) * dt; b[i] *= .996f; a[i] += b[i] * dt; if (a[i] < 3 || a[i] > N - 4) { a[i] = constrain(a[i], 3.0f, N - 4.0f); b[i] *= -.85f; if (fabsf(b[i]) > 40) vibra(10); } for (int j = 0; j < i; j++) if (fabsf(a[i] - a[j]) < 7 && (b[i] - b[j]) * (a[i] - a[j]) < 0) { float z = b[i]; b[i] = b[j]; b[j] = z; } palla(a[i], 5, tavolozza < 0 ? hsv(i / 7.0f, 1, 1) : tav(tavolozza, i / 7.0f), .7f); } break;
    case 9: { cala(.9f); float p = fmodf(t * .55f, 2); p = p > 1 ? 2 - p : p; palla(tocca ? xd : 12 + p * (N - 24), 12, tavolozza < 0 && sat < .1f ? C3{255, 0, 0} : tonoVivo(0)); } break;
    case 10: for (int i = 0; i < N; i++) { float v = sinf(i * .05f + t * 1.3f) * .5f + sinf(i * .023f - t * .8f) * .5f, w = sinf(i * .09f + t * 2.1f + v * 2); s[i] = mix(tavolozza < 0 ? tav(2, .15f + v * .25f) : tav(tavolozza, .3f + v * .3f), {255, 255, 255}, (w - .86f) * 6); if (tocca) { float d = fabsf(i - xd); if (d < 60) s[i] = mix(s[i], {255, 255, 255}, sinf(d * .4f - t * 9) * (1 - d / 60)); } } break;
    case 11: for (int i = 0; i < 6; i++) { a[i] += sinf(t * .3f + i * 2) * dt * 26; if (tocca && i < 3) a[i] += (xd - a[i]) * dt * 2; if (a[i] < 0) a[i] += N; if (a[i] >= N) a[i] -= N; } for (int i = 0; i < N; i++) { float v = 0; for (int j = 0; j < 6; j++) { float d = fabsf(i - a[j]); d = min(d, N - d); float r = 22 + 9 * sinf(t + j); v += r * r / (d * d + 60); } v = min(1.6f, v); s[i] = per(tavolozza < 0 ? tav(4, .15f + v * .3f) : tav(tavolozza, v * .5f), constrain(v * .75f, .05f, 1.0f)); } break;
    case 12: { cala(.94f); for (int i = 0; i < 8; i++) piu(s, caso(i * 7 + (int)(t * 2 + i * .3f)) * N, {190, 200, 255}, .06f); for (int i = 0; i < 3; i++) { if (c[i] <= 0) { if (caso01() < dt * velo * 1.4f || (tocca && dito.appena && !i)) { c[i] = 1; a[i] = tocca ? xd : caso01() * N; b[i] = caso01() < .5f ? -330 : 330; } continue; } a[i] += b[i] * dt; c[i] -= dt * .8f; palla(a[i], 5, mix(tonoVivo(i * .2f), {255, 255, 255}, .5f), c[i]); } } break;
    case 13: for (int i = 0; i < N; i++) s[i] = tav(max(0, tavolozza), i * (tocca ? 1 + (200 - dito.y) * .02f : 1.0f) / N - t * .2f); break;
    case 14: for (int i = 0; i < N; i++) { float v = sinf(i * .03f + t) + sinf(i * .017f - t * 1.7f) + sinf((i - (tocca ? xd : N / 2)) * .05f * sinf(t * .4f)); s[i] = tavolozza < 0 ? hsv(tinta + v * .17f, 1, .55f + .4f * sinf(v * 3 + t)) : per(tav(tavolozza, v * .2f + t * .05f), .55f + .4f * sinf(v * 3 + t)); } break;
    case 15: { cala(0); static int lung = 20, mela = 90; if (pr) { lung = 20; a[0] = 180; b[0] = 1; } if (tocca) b[0] = xd > a[0] ? 1 : -1; else if (fabsf(mela - a[0]) > 2) b[0] = mela > a[0] ? 1 : -1; a[0] += b[0] * dt * (30 + velo * 160); a[0] = constrain(a[0], 0.0f, N - 1.0f); if (fabsf(a[0] - mela) < 4) { mela = 10 + caso01() * (N - 20); lung = lung > 150 ? 20 : lung + 9; vibra(20); } for (int i = 0; i < lung; i++) { int x = a[0] - b[0] * i; if ((unsigned)x < N) s[x] = per(i < 4 ? C3{255, 255, 255} : tonoVivo(i * .006f), i % 6 == 5 ? .15f : 1); } palla(mela, 3 + sinf(t * 8), {255, 20, 0}); } break;
    case 16: cala(.6f); for (int i = 0; i < 14; i++) { bool su = i & 1; float v = (50 + caso(i) * 90) * (.5f + velo) * (tocca && fabsf(a[i] - xd) < 40 ? .1f : 1); a[i] += (su ? v : -v) * dt; if (a[i] > N) a[i] = 0; if (a[i] < 0) a[i] = N; int d = su ? 1 : -1; for (int j = 0; j < 4; j++) { piu(s, a[i] + j * d, {255, 240, 200}, .8f - j * .1f); piu(s, a[i] - (6 + j) * d, {255, 0, 0}, .6f); } } break;
    case 17: cala(.75f); if (caso01() < dt * velo * 5 || dito.appena) { float x = tocca ? xd : caso01() * N; int l = 20 + caso01() * 110; for (int i = -l; i < l; i++) if (caso01() > .25f) piu(s, x + i, mix(tonoVivo(0), {255, 255, 255}, .7f), 1 - fabsf(i) / l); if (tocca) vibra(30); } break;
    case 18: { cala(0); float p = fmodf(t * 45, N + 90); for (int i = 6; i < N; i += 12) if (i > p) piu(s, i, {255, 200, 150}, .5f); static const C3 F[] = {{255, 0, 0}, {255, 130, 200}, {0, 230, 230}, {255, 140, 30}}; int bo = 2 + fabsf(sinf(t * 9)) * 5; for (int i = -7; i < 8; i++) if (i < bo) piu(s, p + i, {255, 220, 0}, 1); for (int f = 0; f < 4; f++) for (int i = 0; i < 11; i++) piu(s, p - 26 - f * 17 - i, i == 3 || i == 6 ? C3{255, 255, 255} : F[f], 1); } break;
    case 19: { cala(0); Ora o = leggiOra(); float h = (o.h / 360) * N, m = (o.m / 360) * N; for (int i = 0; i < 12; i++) piu(s, i * N / 12 + (i ? 0 : 1), {70, 70, 90}, 1); for (int i = 0; i < m; i++) piu(s, i, tonoVivo(i * .001f), .18f); palla(m, 5, {255, 255, 255}); for (int i = -8; i < 9; i++) if ((unsigned)(int)(h + i) < N) s[(int)h + i] = tonoVivo(0); palla(o.s / 60 * N, 3, {255, 60, 40}); } break;
    case 20: { cala(0); float w = casa.valida ? casa.watt : 0; a[0] += (w - (a[0] > 6000 ? 0 : a[0])) * min(1.0f, dt * 2); float l = min(1.0f, a[0] / 3300) * N; for (int i = 0; i < l; i++) s[i] = per(hsv(.34f - .34f * i / N, 1, 1), .6f + .4f * sinf(i * .12f - t * (2 + a[0] * .004f))); for (int i = 1; i < 4; i++) piu(s, i * N * 1000 / 3300, {120, 120, 140}, 1); } break;
    case 21: { auto dove = [](float g) { return (g + 10) / 50 * N; }; for (int i = 0; i < N; i++) { float g = i * 50.0f / N - 10; s[i] = per(hsv(constrain(.68f - (g + 5) / 40 * .68f, 0.0f, .7f), 1, 1), .3f); } if (!isnan(casa.fuoriT)) palla(dove(casa.fuoriT), 6 + 2 * sinf(t * 4), {255, 255, 255}); for (int i = 0; i < casa.nStanze; i++) if (!isnan(casa.stanze[i].t)) palla(dove(casa.stanze[i].t), 3, {255, 200, 120}); } break;
  }
  if (tocca && (scena == 9 || scena == 13)) palla(xd, 8, {255, 255, 255}, .5f); memcpy(u, s, N * 3);
}
static String scenaNota() { if (scena == 20) return casa.valida ? String((int)casa.watt) + " W, tacche ogni 1.000" : ""; if (scena == 21) return isnan(casa.fuoriT) ? "" : "bianco: fuori " + String((int)lroundf(casa.fuoriT)) + "°, ambra: le stanze"; if (scena == 19) return "bianco: minuti, colore: ore"; return scena == 0 || scena == 1 || scena == 8 ? "inclina il polso o tocca" : scena < 4 ? "muovi il polso o tocca" : "tocca per giocare"; }

// ---- disegno
static void striscia(const C3* d, int y, int h, int da = 0, int n = N, bool alone = true) {   // la striscia com'è: una riga di luce col suo alone
  int m = y + h / 2; for (int x = 0; x < 240; x++) { uint16_t c = col(d[da + x * n / 240]); if (!c) continue; if (alone) for (int j = 0; j < h; j++) { float k = 1 - fabsf(y + j - m) * 2.0f / h; k *= k; if (k > .02f) punto(x, y + j, mischia(NERO, c, k * .7f)); } for (int j = -1; j < 2; j++) punto(x, m + j, mischia(c, BIANCO, j ? 0 : .35f)); } }
static bool chip(const char* t, int x, int y, int w, int h, bool on, uint16_t c) { bool p = tieni(x, y, w, h) && dito.y0 >= y && dito.y0 < y + h; scheda(x, y, w, h, on ? c : p ? mischia(CARTA, BIANCO, .25f) : CARTA, 10); testo(t, x + w / 2, y + h / 2, largo(t, F14) < w - 6 ? F14 : F12, on ? (c == BIANCO || c == AMBRA || c == VERDE || c == CIANO ? NERO : BIANCO) : BIANCO); return toccato(x, y, w, h); }
static bool cursore(float& v, int x, int y, int w, uint16_t c, float mi = 0) { barra(x, y + 8, w, 8, (v - mi) / (1 - mi), c, SCURO); cerchio(x + (v - mi) / (1 - mi) * w, y + 12, 9, BIANCO); if (dito.giu && dito.y0 >= y - 6 && dito.y0 < y + 28 && dito.x0 >= x - 12 && dito.x0 <= x + w + 12) { v = mi + (1 - mi) * constrain((dito.x - x) / (float)w, 0.0f, 1.0f); return true; } return false; }
static void attrezzoIcona(int a, int x, int y, uint16_t c) {
  switch (a) {
    case PENNELLO: icona(I_PENNELLO, x, y, c, .9f); break; case GOMMA: { P p[] = {{x - 10.0f, y + 3.0f}, {x + 1.0f, y - 8.0f}, {x + 9.0f, y}, {x - 2.0f, y + 11.0f}}; pol(p, 4, c); asta({x - 5.0f, y - 2.0f}, {x + 3.0f, y + 6.0f}, 1, NERO); } break;
    case SPRUZZO: for (int i = 0; i < 16; i++) { P p = pos(i * 137, 2 + i * .7f, x, y); cerchio(p.x, p.y, 1.3f, c); } break; case STELLE: icona(I_STELLA, x, y, c, .85f); break; case POLSO: icona(I_BACCHETTA, x, y, c, .85f); break;
    case SFUMA: for (int i = 0; i < 22; i++) tela.drawFastVLine(x - 11 + i, y - 7, 14, mischia(NERO, c, i / 21.0f)); break; case SBAVA: for (int i = 0; i < 3; i++) asta({x - 10.0f + i * 3, y - 6.0f + i * 6}, {x + 4.0f + i * 3, y - 6.0f + i * 6}, 2.4f - i * .6f, c, 1 - i * .25f); break;
    case TRATTI: for (int i = 0; i < 3; i++) tela.fillRect(x - 11 + i * 8, y - 6, 5, 12, c); break; case TIMBRO: for (int i = -11; i < 12; i++) { int h = 9 * (.5f + .5f * cosf(i * PI / 11)); tela.drawFastVLine(x + i, y + 7 - h * 1.7f, h * 1.7f + 1, c); } break;
    case RIEMPI: tela.fillRect(x - 11, y - 7, 22, 14, c); break; case PRENDI: icona(I_GOCCIA, x, y, c, .85f); break;
    case SPOSTA: asta({x - 10.0f, (float)y}, {x + 10.0f, (float)y}, 1.2f, c); for (int d = -1; d < 2; d += 2) { asta({x + d * 10.0f, (float)y}, {x + d * 5.0f, y - 5.0f}, 1.2f, c); asta({x + d * 10.0f, (float)y}, {x + d * 5.0f, y + 5.0f}, 1.2f, c); } break; } }
static bool tasto(int x, int y, int w, int h, uint16_t c = CARTA) { bool p = tieni(x, y, w, h) && dito.y0 >= y && dito.y0 < y + h; scheda(x, y, w, h, p ? mischia(c, BIANCO, .25f) : c, 11); return toccato(x, y, w, h); }

static void pagDipingi() {
  if (zoom > 1 && dito.giu && dito.y0 < 48) z0 = constrain((int)(dito.x * N / 240.0f - N / zoom / 2), 0, N - N / zoom);
  dipingi(); int n = N / zoom; const C3* b = reg == 2 && nFilm ? film + (ora_ms - filmDa) / 50 % nFilm * N : q;
  for (int y = 74; y < 152; y += 26) tela.drawFastHLine(0, y, 240, rgb(20, 22, 30));
  for (int x = 0; x < 240; x++) { C3 c = b[z0 + x * n / 240]; int m = max(c.r, max(c.g, c.b)); if (m < 2) { punto(x, 151, rgb(50, 54, 66)); continue; } int h = 6 + 92 * sqrtf(m / 255.0f); uint16_t f = col(per(c, 255.0f / m)), g = mischia(NERO, f, .28f); for (int j = 0; j < h; j++) punto(x, 152 - h + j, j < 3 ? BIANCO : mischia(f, g, (float)j / h)); }
  if (dito.giu && dito.y0 >= 50 && dito.y0 <= 152) { int x = att == POLSO ? 120 + moto.x * 192 : dito.x; tela.drawFastVLine(constrain(x, 0, 239), 50, 102, GRIGIO); }
  if (tasto(2, 157, 45, 40, mischia(NERO, AC[att], .45f))) pag = 5; attrezzoIcona(att, 24, 177, BIANCO);
  if (tasto(50, 157, 45, 40)) largh = (largh + 1) % 4; cerchio(72.5, 177, 3 + largh * 3.6f, tavolozza < 0 ? col(c1) : col(tav(tavolozza, ora_ms * .0003f)));
  if (tasto(98, 157, 45, 40)) { simm = (simm + 1) % 4; brindisi(simm == 0 ? "Una mano sola" : simm == 1 ? "A specchio" : simm == 2 ? "Ripetuto due volte" : "Ripetuto quattro volte"); } { uint16_t c = simm ? VERDE : GRIGIO; int k = simm < 2 ? 1 : simm == 2 ? 2 : 4; if (simm == 1) { P a[] = {{118, 169}, {118, 185}, {106, 185}}, d[] = {{123, 169}, {123, 185}, {135, 185}}; pol(a, 3, c); pol(d, 3, c); } else for (int i = 0; i < k; i++) { float w = 26.0f / k, x = 107.5f + i * w; P a[] = {{x, 185}, {x + w - 2, 185}, {x + w - 2, 169}}; pol(a, 3, c); } }
  if (tasto(146, 157, 45, 40)) { zoom = zoom == 4 ? 1 : zoom * 2; z0 = constrain(z0, 0, N - N / zoom); if (zoom > 1) brindisi("In alto scegli il punto"); } testo(String(zoom) + "x", 168, 177, F18, zoom > 1 ? AMBRA : GRIGIO);
  if (tasto(194, 157, 44, 40)) annulla(); asta({208, 173}, {221, 173}, 1.3f, nAnn ? BIANCO : GRIGIO); anello(221, 178, 4, 6.4f, 0, 180, nAnn ? BIANCO : GRIGIO, nAnn ? BIANCO : GRIGIO); asta({212, 183}, {221, 183}, 1.3f, nAnn ? BIANCO : GRIGIO); asta({208, 173}, {213, 168}, 1.3f, nAnn ? BIANCO : GRIGIO); asta({208, 173}, {213, 178}, 1.3f, nAnn ? BIANCO : GRIGIO);
}
static void pagAttrezzi() { for (int i = 0; i < 12; i++) { int x = 3 + i % 4 * 59, y = 50 + i / 4 * 50; if (tasto(x, y, 57, 47, att == i ? mischia(NERO, AC[i], .6f) : CARTA)) { att = i; pag = 0; if (i == SFUMA && tavolozza < 0) brindisi("Dal colore di prima al nuovo"); if (i == RIEMPI) brindisi("Più in alto, più luce"); if (i == POLSO) brindisi("Tieni il dito e inclina"); } attrezzoIcona(i, x + 28, y + 17, AC[i]); testo(AT[i], x + 28, y + 38, F12, BIANCO); } }
static void pagColori() {
  static uint16_t* ruota = nullptr; const int R = 68, X = 74, Y = 124; if (!ruota) { ruota = (uint16_t*)ps_malloc((2 * R + 1) * (2 * R + 1) * 2); if (ruota) for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) ruota[(y + R) * (2 * R + 1) + x + R] = arcobaleno(atan2f(x, -y) / 2 / PI + 1, min(1.0f, hypotf(x, y) / (R - 6)), 1); }
  for (int y = -R; y <= R && ruota; y++) for (int x = -R; x <= R; x++) { float d = hypotf(x, y); if (d < R + .5f) fondi(X + x, Y + y, ruota[(y + R) * (2 * R + 1) + x + R], min(1.0f, R + .5f - d)); }
  int dx = dito.x0 - X, dy = dito.y0 - Y; if (dito.giu && dx * dx + dy * dy < (R + 4) * (R + 4)) { if (dito.appena) c2 = c1; int x = dito.x - X, y = dito.y - Y; tinta = atan2f(x, -y) / 2 / PI + 1; tinta -= floorf(tinta); sat = min(1.0f, hypotf(x, y) / (R - 6)); if (sat < .12f) sat = 0; c1 = hsv(tinta, sat, 1); tavolozza = -1; }
  if (tavolozza < 0) { P p = pos(tinta * 360, sat * (R - 6), X, Y); cerchio(p.x, p.y, 10, NERO); cerchio(p.x, p.y, 8.5f, BIANCO); cerchio(p.x, p.y, 6.5f, col(c1)); }
  for (int i = 0; i < N_TAV; i++) { int x = 150 + i % 2 * 45, y = 50 + i / 2 * 25; bool on = tavolozza == i; if (on) scheda(x - 2, y - 1, 45, 24, BIANCO, 7); for (int k = 0; k < 41; k++) tela.drawFastVLine(x + k, y + 1, 20, col(tav(i, k / 41.0f))); if (toccato(x - 2, y - 1, 45, 25)) { tavolozza = i; brindisi(T[i].n); } }
  cerchio(16, 62, 9, col(c2)); if (toccato(0, 48, 32, 30)) { C3 t = c1; c1 = c2; c2 = t; tavolozza = -1; brindisi("Scambiati"); }
}
static void pagMovimento() { for (int i = 0; i < 12; i++) if (chip(MO[i], 3 + i % 3 * 79, 50 + i / 3 * 30, 76, 27, moto_ == i, VIOLA)) { moto_ = i; fase = 0; } testo("piano", 6, 185, F12, GRIGIO, 0); testo("veloce", 236, 185, F12, GRIGIO, 2); cursore(velo, 50, 173, 136, VIOLA, .1f); }
static void pagScene(bool& nuova) { static int f = 0; for (int i = 0; i < 12; i++) { int x = 3 + i % 3 * 79, y = 50 + i / 3 * 37, k = f * 11 + i; if (i == 11) { if (chip(f ? "Le prime" : "Altre", x, y, 76, 34, false, CIANO)) f = 1 - f; } else if (chip(SC[k], x, y, 76, 34, scena == k, CIANO)) { scena = k; nuova = true; pag = 6; } } }
static void pagScenaViva(bool& nuova) {
  for (int x = 0; x < 240; x++) { uint16_t c = col(u[x * N / 240]); for (int y = 50; y < 158; y++) punto(x, y, mischia(c, NERO, fabsf(y - 104) / 56.0f)); }
  int d = 0; if (tasto(3, 162, 44, 36)) d = -1; if (tasto(193, 162, 44, 36)) d = 1; testo("<", 25, 180, F24, BIANCO); testo(">", 215, 180, F24, BIANCO); testo(SC[scena], 120, 172, F18, BIANCO); testo(scenaNota(), 120, 191, F12, GRIGIO); if (d) { scena = (scena + d + N_SC) % N_SC; nuova = true; } }
static void pagAltro() {
  if (chip(messo ? "Aggiorna la striscia" : "Lascialo acceso", 3, 50, 150, 38, true, VERDE)) { if (!inCasa()) brindisi("Solo sulla rete di casa"); else { ledLascia((uint8_t*)u, N, imp.pesoLed); messo = ora_ms; brindisi("Resta finché spegni la luce"); } }
  if (chip("Spegni", 156, 50, 81, 38, false, ROSSO)) { ledSpegni(); messo = 0; scena = -1; brindisi("Striscia spenta"); }
  if (chip("I miei quadri", 3, 91, 115, 34, false, AMBRA)) pag = 7;
  if (chip(reg ? "Ferma il film" : nFilm ? "Film: nuovo" : "Registra film", 121, 91, 116, 34, reg, ROSSO)) { if (reg) { reg = reg == 1 && nFilm > 5 ? 2 : 0; filmDa = ora_ms; } else { if (!film) film = (C3*)ps_malloc(FILM_MAX * N * 3); if (film) { reg = 1; nFilm = 0; filmDa = ora_ms; scena = -1; pag = 0; brindisi("Dipingi: tocca in alto per finire"); } else brindisi("Memoria piena"); } }
  if (chip(ledVerso ? "Verso: girato" : "Verso: diritto", 3, 128, 115, 34, false, CIANO)) { ledVersoScrivi(!ledVerso); brindisi("Destra e sinistra scambiate"); }
  if (chip("Tutto nero", 121, 128, 116, 34, false, GRIGIO)) { segna(); memset(q, 0, N * 3); scena = -1; reg = 0; moto_ = 0; }
  float l = imp.pesoLed / 100.0f; icona(I_LUCE, 16, 181, AMBRA, .7f); if (cursore(l, 40, 169, 150, AMBRA, .05f)) imp.pesoLed = lroundf(l * 100); testo(String(imp.pesoLed) + "%", 236, 181, F14, BIANCO, 2);
}
static void pagQuadri() {
  static Quadro* v = nullptr; static bool c_e[8], letti = false; static int conferma = -1; if (!v) v = (Quadro*)ps_malloc(8 * sizeof(Quadro)); if (!v) return; if (!letti) { for (int i = 0; i < 8; i++) c_e[i] = quadroLeggi(i, v[i]); letti = true; }
  for (int i = 0; i < 8; i++) { int x = 3 + i % 2 * 119, y = 50 + i / 2 * 37; bool salva = false; scheda(x, y, 116, 34, conferma == i ? mischia(NERO, ROSSO, .5f) : SCURO, 9);
    if (c_e[i]) { for (int k = 0; k < 104; k++) tela.drawFastVLine(x + 6 + k, y + 5, 14, col(v[i].c[k * N / 104])); testo(conferma == i ? "Tocca: cambia" : v[i].moto < 12 ? MO[v[i].moto] : "", x + 58, y + 26, F12, BIANCO); } else testo("Salva qui", x + 58, y + 17, F14, GRIGIO);
    bool tieni_ = dito.giu && dito.lungo && dito.x0 >= x && dito.x0 < x + 116 && dito.y0 >= y && dito.y0 < y + 34; if (tieni_ && c_e[i] && conferma != i) { conferma = i; vibra(40); }
    if (toccato(x, y, 116, 34)) { if (!c_e[i] || conferma == i) salva = true; else { segna(); memcpy(q, v[i].c, N * 3); moto_ = v[i].moto % 12; velo = constrain(v[i].v / 100.0f, .1f, 1.0f); scena = -1; reg = 0; pag = 0; } }
    if (salva) { bool ok = quadroScrivi(i); letti = false; conferma = -1; brindisi(ok ? "Salvato" : "Non riesco a salvarlo"); } }
  if (!dito.giu && dito.y0 > 200) conferma = -1; if (pag != 7) conferma = -1;
}
static void primoQuadro() { for (int i = 0; i < N; i++) { float x = i / (float)N, v = .25f + .75f * powf(.5f + .5f * sinf(x * 2 * PI * 5 - 1.2f), 1.5f); q[i] = per(hsv(x * .9f + .55f, 1, 1), v * v); } }

void appLed(bool pr) {
  wifiServe();
  if (!q) { q = (C3*)ps_calloc(N * (4 + ANNULLA), 3); if (!q) { sfondo(NERO, NERO); testo("Memoria piena", 120, 120, F18); return; } u = q + N; s = u + N; mand = s + N; ann = mand + N; primoQuadro(); }
  static bool nuova = false; static uint32_t inv = 0; static int prima_ = 0;
  if (pr) { usato = ora_ms; nuova = true; messo = 0; if (pag > 4) pag = pag == 6 ? 3 : pag == 7 ? 4 : 0; } if (dito.giu) usato = ora_ms; if (ora_ms - usato < 300000) resta();   // dopo cinque minuti senza dito lo schermo può spegnersi
  if (reg == 1 && (dito.appena || dito.tap) && dito.y0 < 48) { reg = nFilm > 5 ? 2 : 0; filmDa = ora_ms; dito.tap = false; brindisi(reg ? "Eccolo, in tondo" : "Troppo corto"); }
  fps = 30; sfondo(NERO, NERO); bool n = nuova; nuova = false;
  if (scena >= 0 && pag != 0) scenaFai(n); else { if (pag == 0) scena = -1; if (reg == 1 && ora_ms - filmDa >= (uint32_t)nFilm * 50) { if (nFilm < FILM_MAX) memcpy(film + nFilm++ * N, q, N * 3); else { reg = 2; filmDa = ora_ms; } } muovi(reg == 2 && nFilm ? film + (ora_ms - filmDa) / 50 % nFilm * N : q); }
  if (scena != 3 || pag == 0) suonaContinuo(0, 0);
  striscia(u, 0, 44); if (zoom > 1 && pag == 0) { int w = 240 / zoom, x = z0 * 240 / N; tela.drawRoundRect(x, 6, w, 32, 5, AMBRA); }
  if (reg) { if (reg == 1) { if (ora_ms / 400 % 2) cerchio(16, 10, 6, ROSSO); testo(String(nFilm / 20) + " s", 28, 10, F12, BIANCO, 0); } else { P p[] = {{11, 4}, {21, 10}, {11, 16}}; pol(p, 3, ROSSO); } } if (!inCasa()) testo("solo sulla rete di casa", 234, 10, F12, GRIGIO, 2);
  prima_ = pag; switch (pag) { case 0: pagDipingi(); break; case 1: pagColori(); break; case 2: pagMovimento(); break; case 3: pagScene(nuova); break; case 4: pagAltro(); break; case 5: pagAttrezzi(); break; case 6: pagScenaViva(nuova); break; case 7: pagQuadri(); }
  if (prossima && !dito.giu) { prossima = 0; att = PENNELLO; brindisi("Colore preso"); }
  static const Icona I[] = {I_PENNELLO, I_GOCCIA, I_ONDA, I_STELLA, I_LISTA}; static const uint8_t DI[] = {0, 1, 2, 3, 4, 0, 3, 4}; if (prima_ == pag) for (int i = 0; i < 5; i++) { int x = i * 48; bool on = DI[pag] == i; if (on) scheda(x + 4, 202, 40, 36, CARTA, 12); if (i == 1) { if (tavolozza < 0) cerchio(x + 24, 220, 10, col(c1)); else for (int k = 0; k < 24; k++) tela.drawFastVLine(x + 12 + k, 211, 18, col(tav(tavolozza, k / 24.0f))); } else icona(I[i], x + 24, 220, on ? BIANCO : GRIGIO, .85f); if (toccato(x, 201, 48, 39)) { if (i == 2) scena = -1; pag = i; } }
  if (ledMuta) { ledMuta = false; messo = 0; brindisi("La striscia non risponde"); }
  if (messo && ora_ms - messo < 6000) return;                  // la striscia sta ricevendo il disegno da tenere
  if (messo && (dito.giu || ora_ms - usato < 200)) messo = 0; if (messo) return;
  if (ora_ms - inv > 33 && (memcmp(u, mand, N * 3) || ora_ms - inv > 800)) { inv = ora_ms; memcpy(mand, u, N * 3); static uint8_t b[N * 3]; for (int i = 0; i < N * 3; i++) b[i] = ((uint8_t*)u)[i] * imp.pesoLed / 100; ledDiretti(b, N); }
}
