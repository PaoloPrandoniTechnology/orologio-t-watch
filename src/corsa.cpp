// Allenamenti: conta tempo e passi, dice quando si cambia. Niente schermo qui dentro.
// Il tempo viene dall'orologio interno, in secondi: così resta giusto anche dormendo fra un avviso e l'altro.
#include "corsa.h"
#include "hw.h"
#include <Preferences.h>

int utente = 0;
RTC_NOINIT_ATTR Corsa C; static const uint32_t FIRMA_C = 0xC0254A01 ^ sizeof(Corsa);
int cadenza = 0; int32_t salto = 0; uint32_t passiFinti = 0;
ImpCorsa ic; Sessione sess[MAX_SESSIONI]; int nSess = 0; Registro corse[MAX_CORSE]; int nCorse = 0;
static time_t ora() { return time(nullptr) + salto; }
const char* faseNome(uint8_t t) { static const char* N[] = {"Cammina", "Corri", "Veloce", "Fermati", "Riscaldati", "Rallenta"}; return N[t < 6 ? t : 0]; }
String durata(uint32_t s) { char b[16]; if (s >= 3600) snprintf(b, sizeof b, "%lu:%02lu:%02lu", s / 3600UL, s / 60UL % 60, s % 60UL); else snprintf(b, sizeof b, "%lu:%02lu", s / 60UL, s % 60UL); return b; }

// ---------------------------------------------------------------- sessioni
int fasiTotali(const Sessione& s) { return (s.riscalda > 0) + s.giri * s.n + (s.defatica > 0); }
Fase faseNumero(const Sessione& s, int i) {
  if (s.riscalda) { if (!i) return {RISCALDA, 0, s.riscalda}; i--; }
  if (i < s.giri * s.n) return s.f[i % s.n];
  return {DEFATICA, 0, s.defatica};
}
uint32_t durataTotale(const Sessione& s) { uint32_t t = 0; for (int i = 0; i < s.n; i++) t += s.f[i].sec; return t * s.giri + s.riscalda + s.defatica; }
#define F(t, s) {t, 0, s}
const Sessione PRONTI[] = {
  {"Corsa e cammino", 6, 2, 300, 300, {F(CORRI, 180), F(CAMMINA, 60)}},
  {"Allunghi", 6, 2, 600, 300, {F(VELOCE, 20), F(CAMMINA, 70)}},
  {"Ripetute brevi", 8, 2, 600, 300, {F(VELOCE, 60), F(CORRI, 120)}},
  {"Ripetute lunghe", 5, 2, 600, 300, {F(VELOCE, 180), F(CAMMINA, 120)}},
  {"Piramide", 1, 9, 600, 300, {F(VELOCE, 60), F(CORRI, 90), F(VELOCE, 120), F(CORRI, 90), F(VELOCE, 180), F(CORRI, 90), F(VELOCE, 120), F(CORRI, 90), F(VELOCE, 60)}},
  {"Salite", 8, 2, 600, 300, {F(VELOCE, 45), F(CAMMINA, 90)}},
  {"Finale veloce", 1, 3, 300, 300, {F(CORRI, 1200), F(VELOCE, 300), F(CORRI, 120)}},
  {"Sorpresa", 0, 0, 0, 0, {}},                            // si inventa alla partenza: fartlek()
};
const int nPronti = sizeof PRONTI / sizeof *PRONTI;
Sessione fartlek() {                                     // cambi di passo a caso: veloce 20-60 secondi, corsa 60-150
  Sessione s = {"Sorpresa", 1, MAX_FASI, 300, 300, {}};
  for (int i = 0; i < MAX_FASI; i++) s.f[i] = i % 2 ? Fase{VELOCE, 0, uint16_t(20 + esp_random() % 9 * 5)} : Fase{CORRI, 0, uint16_t(60 + esp_random() % 7 * 15)};
  return s;
}
const char* const ESERCIZI[] = {"Polpaccio destro", "Polpaccio sinistro", "Coscia destra", "Coscia sinistra", "Dietro la coscia destra", "Dietro la coscia sinistra", "Gluteo destro", "Gluteo sinistro", "Anca destra", "Anca sinistra"};
Sessione stretching() { Sessione s = {"Stretching", 1, 10, 0, 0, {}}; for (int i = 0; i < 10; i++) s.f[i] = {FERMATI, 0, 30}; return s; }
// Da zero a 5 km: il piano "Couch to 5K" del servizio sanitario inglese, controllato settimana per settimana (docs/corsa.md)
Sessione pianoUscita(int i) {
  i = constrain(i, 0, 26); const int w = i / 3 + 1, r = i % 3; Sessione s = {"", 1, 0, 300, 300, {}}; snprintf(s.nome, sizeof s.nome, "Settimana %d, uscita %d", w, r + 1);
  auto m = [&](std::initializer_list<uint16_t> l) { bool c = true; for (auto x : l) { s.f[s.n++] = {uint8_t(c ? CORRI : CAMMINA), 0, x}; c = !c; } };      // corsa e cammino alternati, si parte di corsa
  switch (w) {
    case 1: m({60, 90, 60, 90, 60, 90, 60, 90, 60, 90, 60, 90, 60, 90, 60}); break;
    case 2: m({90, 120, 90, 120, 90, 120, 90, 120, 90, 120, 90}); break;
    case 3: m({90, 90, 180, 180, 90, 90, 180}); break;
    case 4: m({180, 90, 300, 150, 180, 90, 300}); break;
    case 5: if (r == 0) m({300, 180, 300, 180, 300}); else if (r == 1) m({480, 300, 480}); else m({1200}); break;
    case 6: if (r == 0) m({300, 180, 480, 180, 300}); else if (r == 1) m({600, 180, 600}); else m({1500}); break;
    case 7: m({1500}); break; case 8: m({1680}); break; default: m({1800});
  }
  return s;
}

// ---------------------------------------------------------------- memoria
template <class T> static int leggiElenco(Preferences& p, const char* k, T* v, int max) { size_t n = p.getBytesLength(k); if (n % sizeof(T) || n / sizeof(T) > (size_t)max) return 0; p.getBytes(k, v, n); return n / sizeof(T); }
void corsaCarica() {
  static bool fatto = false; if (fatto) return; fatto = true;
  Preferences p; p.begin("corsa", true); if (p.getBytesLength("imp") == sizeof ic) p.getBytes("imp", &ic, sizeof ic);
  bool prima = !p.isKey("sess"); nSess = leggiElenco(p, "sess", sess, MAX_SESSIONI); nCorse = leggiElenco(p, "corse", corse, MAX_CORSE); p.end();
  if (prima) { static const Sessione ES = {"La mia sessione", 5, 3, 300, 300, {F(CORRI, 180), F(CAMMINA, 60), F(VELOCE, 60)}}; sess[0] = ES; nSess = 1; }      // un esempio già pronto da cambiare
}
static void scrivi(const char* k, const void* d, size_t n) { Preferences p; p.begin("corsa"); if (n) p.putBytes(k, d, n); else p.remove(k); p.end(); }
void icSalva() { static ImpCorsa s; static bool letto = false; if (letto && !memcmp(&s, &ic, sizeof ic)) return; letto = true; s = ic; scrivi("imp", &ic, sizeof ic); }
void sessSalva() { scrivi("sess", sess, nSess * sizeof *sess); if (!nSess) { Preferences p; p.begin("corsa"); p.putBytes("sess", "", 1); p.end(); } }      // tolte tutte: l'esempio non deve tornare
void corseSalva() { scrivi("corse", corse, nCorse * sizeof *corse); }
// Senza GPS la distanza si stima dai passi. Punto di partenza: 0,41 dell'altezza camminando, 0,55 correndo piano; poi corregge chi corre
float passoMetri(bool c) { uint16_t v = c ? ic.passoCorsa : ic.passoCammino; return v ? v / 1000.0f : ic.altezza / 100.0f * (c ? .55f : .41f); }
void kmCorreggi(int i, float km) {
  if (i < 0 || i >= nCorse || km < .1f || km > 60 || !corse[i].metri) return; float k = km * 1000 / corse[i].metri;
  float a = constrain(passoMetri(true) * k, .3f, 2.0f), b = constrain(passoMetri(false) * sqrtf(k), .3f, 1.2f);      // il passo di corsa pesa di più: lì sta l'errore grosso
  ic.passoCorsa = a * 1000; ic.passoCammino = b * 1000; ic.totMetri += (int32_t)lroundf(km * 1000) - corse[i].metri; corse[i].metri = lroundf(km * 1000); ic.inviate = min(ic.inviate, ic.totCorse ? ic.totCorse - 1 : 0); corseSalva(); icSalva();
}
int corseSettimana() { struct tm t = adesso(); t.tm_mday -= (t.tm_wday + 6) % 7; t.tm_hour = t.tm_min = t.tm_sec = 0; t.tm_isdst = -1; time_t lun = mktime(&t); int n = 0; for (int i = 0; i < nCorse; i++) n += (time_t)corse[i].quando >= lun && corse[i].modo != M_STRETCHING; return n; }

// ---------------------------------------------------------------- corsa
#define SOGLIA 135                                       // passi al minuto: da qui in su è corsa
struct Lettura { time_t t; uint32_t p; }; static Lettura giro[14]; static int nGiro = 0; static time_t letto = 0; static uint32_t contati = 0, contoDetto = 0; static time_t fuoriDa = 0;
static uint32_t grezzi() { return passiGrezzi() + passiFinti; }
static void azzeraLetture() { nGiro = 0; letto = 0; contati = 0; cadenza = 0; contoDetto = 0; fuoriDa = 0; C.grezzi = grezzi(); }
void corsaParte(Modo m, const Sessione* s, uint32_t ob, bool piano) {
  memset(&C, 0, sizeof C); C.modo = m; if (s) C.s = *s; C.obiettivo = ob; C.delPiano = piano; C.inizio = C.da = ora(); C.viva = true; azzeraLetture(); C.firma = FIRMA_C;
}
bool corsaRiprendi() { if (C.firma != FIRMA_C || !C.viva || ora() < C.da || ora() - C.da > 86400) { memset(&C, 0, sizeof C); return false; } azzeraLetture(); return true; }
uint32_t corsaAttiva() { return C.somma + (C.pausa || ora() < C.da ? 0 : ora() - C.da); }
void corsaPausa(bool si, bool sola) { if (!C.viva || si == C.pausa) return; if (si) { C.somma = corsaAttiva(); C.fermaDa = ora(); } else C.da = ora(); C.pausa = si; C.daSola = si && sola; nGiro = 0; contati = 0; }
static bool aFasi() { return C.modo == M_SESSIONE || C.modo == M_STRETCHING; }
uint32_t faseResta() { if (!aFasi() || C.fase >= fasiTotali(C.s)) return 0; uint32_t d = faseNumero(C.s, C.fase).sec, f = corsaAttiva() - C.faseDa; return f < d ? d - f : 0; }
void corsaSalta() { if (aFasi() && C.fase < fasiTotali(C.s)) { C.faseDa = corsaAttiva(); C.fase++; } }
uint32_t corsaProssimo() { if (C.pausa || !aFasi()) return 4; uint32_t r = faseResta(); return r > 7 ? 4 : r > 3 ? r - 3 : 1; }
uint32_t corsaPasso() {
  if (!C.viva) return 0; uint32_t ev = 0; time_t t = ora();
  if (t != letto) {
    uint32_t g = grezzi(), d = g >= C.grezzi ? g - C.grezzi : 0; C.grezzi = g; int dt = letto ? constrain(int(t - letto), 0, 15) : 0; letto = t; if (d > 100) d = 0; contati += d;      // un salto così è il sensore ripartito, non lei
    if (nGiro == 14) { memmove(giro, giro + 1, sizeof giro - sizeof *giro); nGiro--; } giro[nGiro++] = {t, contati};
    int k = 0; while (k < nGiro - 1 && t - giro[k].t > 12) k++; int s = t - giro[k].t; cadenza = s >= 4 ? min(240, int((contati - giro[k].p) * 60 / s)) : 0;
    if (!C.pausa) { bool c = cadenza >= SOGLIA; C.passi += d; C.metri += d * passoMetri(c); if (c) C.secCorsa += dt; }
    if (ic.autoPausa && !aFasi()) {
      if (!C.pausa && corsaAttiva() > 25 && nGiro > 2 && s >= 11 && contati == giro[k].p) { corsaPausa(true, true); C.somma -= 11; ev |= EV_FERMA; }
      else if (C.pausa && C.daSola && contati >= 6) { corsaPausa(false); ev |= EV_RIPARTE; }
    }
  }
  if (C.pausa) return ev;
  const uint32_t a = corsaAttiva();
  if (aFasi()) {
    const int tot = fasiTotali(C.s); while (C.fase < tot && a - C.faseDa >= faseNumero(C.s, C.fase).sec) { C.faseDa += faseNumero(C.s, C.fase).sec; C.fase++; ev |= EV_FASE; }
    if (C.fase >= tot) { C.completa = true; C.somma = a; C.pausa = true; C.fermaDa = t; return (ev & ~EV_FASE) | EV_FINE; }
    uint32_t r = faseResta(); if (r && r <= 3 && r != contoDetto) { contoDetto = r; ev |= EV_CONTO; } if (r > 3) contoDetto = 0;
  }
  auto unaVolta = [&](int bit, uint32_t e) { if (!(C.detti >> bit & 1)) { C.detti |= 1UL << bit; ev |= e; } };
  if (C.obiettivo && (C.modo == M_TEMPO || C.modo == M_KM)) { uint32_t f = C.modo == M_TEMPO ? a : (uint32_t)C.metri; if (f >= C.obiettivo) unaVolta(1, EV_TRAGUARDO); else if (f * 2 >= C.obiettivo) unaVolta(0, EV_META); }
  if (C.modo != M_STRETCHING) {
    uint32_t km = C.metri / 1000; if (km > (C.detti >> 8 & 0xFF)) { C.detti = (C.detti & ~0xFF00UL) | min<uint32_t>(km, 255) << 8; ev |= EV_KM; }
    if (ic.acqua) { uint32_t q = a / (ic.acqua * 60); if (q > (C.detti >> 16 & 0xFF)) { C.detti = (C.detti & ~0xFF0000UL) | min<uint32_t>(q, 255) << 16; ev |= EV_ACQUA; } }
  }
  if (C.modo == M_CADENZA && cadenza >= SOGLIA - 15) {     // fuori ritmo da 10 secondi: lo dice, e poi non insiste per altri 20
    int e = cadenza - (int)C.obiettivo; if (abs(e) <= 5) fuoriDa = 0; else if (!fuoriDa) fuoriDa = t; else if (t - fuoriDa >= 10) { ev |= e < 0 ? EV_LENTA : EV_RAPIDA; fuoriDa = t + 20; } }
  return ev;
}
bool corsaSalva() {
  if (!C.viva) return false; corsaPausa(true); C.viva = false; if (C.somma < 60) return false;
  Registro r = {}; r.quando = C.inizio; r.sec = min<uint32_t>(C.somma, 65535); r.secCorsa = min<uint32_t>(C.secCorsa, r.sec); r.metri = C.modo == M_STRETCHING ? 0 : min(C.metri, 65000.0f); r.passi = min<uint32_t>(C.passi, 65535); r.cad = min<uint32_t>(240, C.passi * 60 / C.somma); r.modo = C.modo;
  static const char* N[] = {"", "Corsa libera", "A tempo", "A distanza", "Cadenza", "Stretching"}; const char* n = C.modo == M_SESSIONE ? C.s.nome : N[C.modo]; int k = min<int>(strlen(n), sizeof r.nome - 1); while (k > 0 && (n[k] & 0xC0) == 0x80) k--; memcpy(r.nome, n, k);
  if (nCorse == MAX_CORSE) { memmove(corse, corse + 1, sizeof corse - sizeof *corse); nCorse--; } corse[nCorse++] = r;
  ic.totMetri += r.metri; ic.totCorse++; if (C.delPiano && C.completa && ic.piano < 26) ic.piano++; corseSalva(); icSalva(); return true;
}

// ---------------------------------------------------------------- autocontrollo: una corsa finta di mezz'ora in un attimo
bool corsaProva() {
  bool ok = true; auto deve = [&](bool x, const char* c) { if (!x) { ok = false; Serial.printf("prova: NO %s\n", c); } }; if (C.viva) { Serial.println("prova: c'è una corsa in corso"); return false; }
  const int32_t s0 = salto; const uint32_t p0 = passiFinti; const ImpCorsa i0 = ic; ic.autoPausa = false; ic.acqua = 0; ic.passoCorsa = 1000; ic.passoCammino = 700;
  static const int TOT[] = {1710, 1740, 1500, 1890}; for (int w = 0; w < 4; w++) deve(durataTotale(pianoUscita(w * 3)) == (uint32_t)TOT[w], "durata del piano");
  deve(durataTotale(pianoUscita(12)) == 1860 && durataTotale(pianoUscita(14)) == 1800 && durataTotale(pianoUscita(15)) == 2040 && durataTotale(pianoUscita(16)) == 1980 && durataTotale(pianoUscita(26)) == 2400, "piano, settimane 5-9");
  Sessione s = {"x", 2, 2, 10, 5, {F(CORRI, 20), F(CAMMINA, 10)}}; deve(fasiTotali(s) == 6 && durataTotale(s) == 75 && faseNumero(s, 0).tipo == RISCALDA && faseNumero(s, 3).tipo == CORRI && faseNumero(s, 5).tipo == DEFATICA, "fasi");
  auto vai = [&](int sec, int ogni, int passi) { uint32_t e = 0, n = 0; for (int i = 0; i < sec; i += ogni) { salto += ogni; passiFinti += passi * ogni / 60; uint32_t x = corsaPasso(); e |= x; if (x & EV_FASE) n++; } return e | n << 16; };
  corsaParte(M_SESSIONE, &s, 0, false); uint32_t e = vai(72, 1, 180); deve(e >> 16 == 5 && C.fase == 5 && !(e & EV_FINE) && e & EV_CONTO, "cambi di fase"); deve(cadenza > 170 && cadenza < 190, "cadenza"); deve(fabsf(C.metri - 72 * 3) < 40, "metri");
  corsaPausa(true); uint32_t a = corsaAttiva(); vai(30, 1, 0); deve(corsaAttiva() == a, "pausa"); corsaPausa(false); e = vai(6, 1, 180); deve(e & EV_FINE && C.completa && C.pausa, "fine"); C.viva = false;
  corsaParte(M_SESSIONE, &s, 0, false); salto += 45; corsaPasso(); deve(C.fase == 3 && faseResta() == 15, "tre fasi dormendo"); C.viva = false;      // 10+20+10, poi 5 dei 20
  corsaParte(M_KM, nullptr, 1000, false); e = vai(400, 4, 180); deve(e & EV_META && e & EV_TRAGUARDO && e & EV_KM, "metà, traguardo, chilometro"); C.viva = false;
  ic.autoPausa = true; corsaParte(M_LIBERA, nullptr, 0, false); vai(60, 1, 180); e = vai(20, 1, 0); deve(e & EV_FERMA && C.pausa, "pausa da sola"); e = vai(10, 1, 180); deve(e & EV_RIPARTE && !C.pausa, "riparte da sola"); C.viva = false;
  salto = s0; passiFinti = p0; ic = i0; cadenza = 0; Serial.printf("prova: %s\n", ok ? "tutto a posto" : "NON va"); return ok;
}
