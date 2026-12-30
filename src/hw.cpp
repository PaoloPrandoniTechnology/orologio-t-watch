#include "hw.h"
#include <Wire.h>
#include <SensorBMA423.hpp>
#include <SensorPCF8563.hpp>
#define XPOWERS_CHIP_AXP202
#include <XPowersLib.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <driver/i2s.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <driver/rtc_io.h>
#include <soc/rtc_cntl_reg.h>
#include <soc/rtc_io_reg.h>
#include <esp32/ulp.h>
#include <Preferences.h>
#include <sys/time.h>

#define P_SDA 21
#define P_SCL 22
#define P_TSDA 23
#define P_TSCL 32
#define P_TINT 38
#define P_AXP 35
#define P_BMA 39
#define P_MOTORE 4
#define P_IR 13

Schermo schermo;
LGFX_Sprite tela(&schermo), vecchia(&schermo);
uint16_t* px;
Moto moto;
Energia energia;
String hwEsito;
bool muto = false, oraValida = false;
int volume = 6;

static XPowersAXP202 axp;
static SensorBMA423 bma;
static SensorPCF8563 rtc;
static IRsend ir(P_IR);
static bool axpOk, bmaOk, rtcOk; bool toccoOk;

Schermo::Schermo() {
  { auto c = bus.config();
    c.spi_host = VSPI_HOST; c.spi_mode = 0; c.freq_write = 80000000; c.freq_read = 16000000;
    c.spi_3wire = true; c.use_lock = true; c.dma_channel = SPI_DMA_CH_AUTO;
    c.pin_sclk = 18; c.pin_mosi = 19; c.pin_miso = -1; c.pin_dc = 27;
    bus.config(c); pannello.setBus(&bus); }
  { auto c = pannello.config();
    c.pin_cs = 5; c.pin_rst = -1; c.pin_busy = -1;
    c.panel_width = 240; c.panel_height = 240; c.memory_width = 240; c.memory_height = 320;
    c.offset_rotation = 2; c.readable = false; c.invert = true; c.bus_shared = false;
    pannello.config(c); }
  setPanel(&pannello);
}

static uint8_t nera[2];                                // com'era l'orologio quando si è spento: amplificatore, app
static void scriviA(uint8_t r, uint8_t v) { Wire.beginTransmission(0x35); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
void segnaApp(int a) { scriviA(0x05, a + 1); }

// ---------------------------------------------------------------- tocco
static bool scriviT(uint8_t r, uint8_t v) { Wire1.beginTransmission(0x38); Wire1.write(r); Wire1.write(v); return Wire1.endTransmission() == 0; }
int dita;
bool toccoVivo() { for (int i = 0; i < 5; i++) { if (scriviT(0x00, 0)) return true; delay(10); } return false; }   // a riposo può saltare la prima chiamata
bool leggiTocco(int& x, int& y) {
  Wire1.beginTransmission(0x38); Wire1.write(0x02);
  if (Wire1.endTransmission(false) != 0 || Wire1.requestFrom(0x38, 5) != 5) return false;
  uint8_t n = Wire1.read() & 15, xh = Wire1.read(), xl = Wire1.read(), yh = Wire1.read(), yl = Wire1.read();
  dita = n; if (n == 0 || n > 2) return false;
  x = constrain(((xh & 15) << 8) | xl, 0, 239);
  y = constrain(((yh & 15) << 8) | yl, 0, 239);
  return true;
}

// ---------------------------------------------------------------- movimento
void leggiMoto() {
  int16_t r[3];
  if (!bmaOk || !bma.getAccelRaw(r)) return;
  // 12 bit allineati a sinistra, fondo scala 4 g: 8192 per g. Assi del chip (libreria LilyGO, V1): x a sinistra, y in alto, z verso il polso
  moto.x = r[0] / 8192.0f; moto.y = -r[1] / 8192.0f; moto.z = -r[2] / 8192.0f;
  moto.forza = sqrtf(moto.x * moto.x + moto.y * moto.y + moto.z * moto.z);
}
bool alzato() { return moto.z > .35f && moto.y < .25f && fabsf(moto.x) < .6f && moto.forza > .6f && moto.forza < 1.5f; }
static uint32_t passiBase = 0, passiPersi = 0; static int passiGiorno = -1;     // persi: contati dal sensore mentre il programma non c'era
RTC_DATA_ATTR static uint32_t passiSensore = 0;
volatile uint32_t passiVisti = 0; bool passiFermi = false;
uint32_t passiGrezzi() { return bmaOk ? bma.getPedometerCounter() : 0; }
uint32_t passiOggi() {
  if (!bmaOk || passiFermi) return passiVisti;
  static uint32_t letto = 0, quando = 0;
  if (!quando || millis() - quando > 1000) { letto = bma.getPedometerCounter(); quando = millis(); }
  struct tm t = adesso();
  if (oraValida && t.tm_yday != passiGiorno) {       // giorno nuovo: si riparte da zero
    Preferences p; p.begin("passi");
    if (p.getInt("giorno", -1) != t.tm_yday) { bma.resetPedometer(); letto = 0; passiBase = 0; p.putInt("giorno", t.tm_yday); p.putUInt("base", 0); }
    else if (passiGiorno == -1) { passiBase = p.getUInt("base", 0) + passiPersi; passiPersi = 0; }
    passiGiorno = t.tm_yday; p.end();
  }
  static uint32_t salvato = 0;                       // dopo un riavvio il contatore del sensore riparte
  if (letto + passiBase > salvato + 200) { salvato = letto + passiBase; Preferences p; p.begin("passi"); p.putUInt("base", salvato); p.end(); }
  return passiVisti = letto + passiBase;
}
void passiAzzera() { if (bmaOk) bma.resetPedometer(); passiBase = 0; Preferences p; p.begin("passi"); p.putUInt("base", 0); p.end(); }

// ---------------------------------------------------------------- energia
static int leggiA2(uint8_t r, int bassi) { Wire.beginTransmission(0x35); Wire.write(r); Wire.endTransmission(false); if (Wire.requestFrom(0x35, 2) != 2) return 0; int h = Wire.read(); return h << bassi | (Wire.read() & ((1 << bassi) - 1)); }
float consumoDormendo = 0;
float consumo() { return leggiA2(0x5C, 4) * .375f + leggiA2(0x7C, 5) * .5f; }
static bool caricaFerma = false;                     // fermata apposta per misurare i consumi
void caricaSi(bool si) { caricaFerma = !si; if (si) axp.enableCharge(); else axp.disableCharge(); }
void leggiEnergia() {
  if (!axpOk) return;
  energia.usb = axp.isVbusIn();
  energia.carica = axp.isCharging();
  energia.c_e = axp.isBatteryConnect();
  energia.volt = axp.getBattVoltage() / 1000.0f;
  energia.mA = energia.usb ? -leggiA2(0x7A, 4) * .5f     /* la libreria qui legge un bit di troppo e dà il doppio */ : axp.getBattDischargeCurrent();
  // curva tipica di una LiPo da 3,7 V: più onesta del contatore interno
  static const float V[] = {3.30, 3.50, 3.60, 3.68, 3.74, 3.78, 3.83, 3.90, 3.98, 4.07, 4.16};
  float v = energia.volt + energia.mA * 0.0003f, p = 0;      // in carica la corrente è negativa: la tensione vera è più bassa, a carica ferma no
  // finita la carica il chip riparte solo sotto 4,1 V: sul cavo si rabbocca prima, al massimo ogni 10 minuti
  static uint32_t rabbocco = 0;
  if (energia.usb && energia.c_e && !energia.carica && !caricaFerma && energia.volt > 3 && energia.volt < 4.13f && (!rabbocco || millis() - rabbocco > 600000)) { rabbocco = millis(); axp.disableCharge(); axp.enableCharge(); }
  if (v >= V[10]) p = 100; else for (int i = 0; i < 10; i++) if (v >= V[i] && v < V[i + 1]) p = i * 10 + 10 * (v - V[i]) / (V[i + 1] - V[i]);
  static float liscia = -1;
  liscia = liscia < 0 || fabsf(p - liscia) > 25 ? p : liscia * 0.9f + p * 0.1f;
  energia.percento = constrain((int)lroundf(liscia), 0, 100);
}
String tastoStoria; static uint32_t tastoGiu = 0; bool tastoTenuto = false;
bool tastoPremuto() {                                  // si guarda il chip 40 volte al secondo, senza fidarsi della linea P_AXP
  static uint32_t t = 0; if (!axpOk || millis() - t < 25) return false; t = millis();
  Wire.beginTransmission(0x35); Wire.write(0x4A); Wire.endTransmission(false); if (Wire.requestFrom(0x35, 3) != 3) return false;
  uint8_t r3 = Wire.read(); Wire.read(); uint8_t r5 = Wire.read(); if (!(r3 & 3) && !(r5 & 0x60)) return false;
  int linea = digitalRead(P_AXP); scriviA(0x4A, r3); scriviA(0x4C, r5);
  if (tastoStoria.length() > 300) tastoStoria.remove(0, 100); tastoStoria += String(t / 1000.0f, 2) + ":" + String(r3, HEX) + "/" + String(r5, HEX) + "/" + linea + " ";
  if (r3 & 1) tastoTenuto = true; bool si = (r5 & 0x20) || ((r3 & 2) && t - tastoGiu > 2500); if (si) tastoGiu = t; return si;    // 0x20 = premuto adesso; breve senza quello: vale lo stesso
}
void spegniTutto() { rtcDaOra(); luminosita(0); delay(50); axp.shutdown(); }

// ---------------------------------------------------------------- vibrazione
static esp_timer_handle_t tMotore;
static char schema[32]; static volatile int sPos = -1; static volatile bool sAcceso;
static void passoMotore(void*) {
  if (sPos < 0) { digitalWrite(P_MOTORE, LOW); return; }
  if (sAcceso) { digitalWrite(P_MOTORE, LOW); sAcceso = false; esp_timer_start_once(tMotore, 90000); return; }
  char c = schema[sPos];
  if (!c) { sPos = -1; return; }
  sPos = sPos + 1;
  if (c == ' ') { esp_timer_start_once(tMotore, 160000); return; }
  sAcceso = true; digitalWrite(P_MOTORE, HIGH);
  esp_timer_start_once(tMotore, c == '-' ? 320000 : 70000);
}
void vibra(int ms) { if (sPos >= 0) return; esp_timer_stop(tMotore); digitalWrite(P_MOTORE, HIGH); sAcceso = false; esp_timer_start_once(tMotore, ms * 1000); }
void vibraSchema(const char* s) { esp_timer_stop(tMotore); strlcpy(schema, s, sizeof schema); sAcceso = false; sPos = 0; passoMotore(nullptr); }

// ---------------------------------------------------------------- suono
#define HZ 22050
struct Voce { float f0, f1, vol, fase; int tot, fatti, attesa; Forma forma; bool viva; };
static Voce voci[8];
static volatile float cHz = 0, cVol = 0; static volatile Forma cForma = SENO;
static portMUX_TYPE lucchetto = portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t tSuono;
static volatile bool inSuono = false;
bool suonoAttivo() { return inSuono; }
static inline float onda(float f, Forma t) {
  switch (t) {
    case QUADRA: return f < 0.5f ? 0.6f : -0.6f;
    case DENTE: return 1.4f * f - 0.7f;
    case TRIANGOLO: return f < 0.5f ? 4 * f - 1 : 3 - 4 * f;
    case RUMORE: return (int32_t)esp_random() / 2147483648.0f * 0.7f;
    default: return sinf(f * 6.2831853f);
  }
}
// LDO3 acceso di colpo sovraccarica l'AXP202, che spegne tutto l'orologio senza avviso (stesso difetto e stesso rimedio
// di axp20x-regulator.c in Linux): si accende al minimo, 0,7 V, e si sale piano a 3,3 V. Poi resta acceso finché lo è lo schermo.
static volatile bool ampli = false;
static void accendiAmpli() {
  if (ampli) return;
  scriviA(0x04, 1);                                    // scatola nera: se si spegne qui, al riavvio si legge 1
  scriviA(0x29, 0); delay(5); axp.enableLDO3(); delay(5);
  for (int v = 4; v <= 104; v += 4) { scriviA(0x29, v); delay(2); }
  ampli = true; scriviA(0x04, 2);
}
static void spegniAmpli() { if (!ampli) return; axp.disableLDO3(); scriviA(0x29, 0); ampli = false; scriviA(0x04, 0); }
void provaAmpli(int n) { while (n-- > 0) { while (inSuono) delay(10); spegniAmpli(); delay(120); suona(700 + n * 20, 60, .5); delay(200); } }   // dal cavo: accensioni ripetute
static void lavoroSuono(void*) {
  static int16_t buf[256];
  float vC = 0, fC = 0, hC = 0;
  for (;;) {
    bool attivo = cVol > 0.001f;
    portENTER_CRITICAL(&lucchetto); for (auto& v : voci) attivo |= v.viva; portEXIT_CRITICAL(&lucchetto);
    if (!attivo) { inSuono = false; ulTaskNotifyTake(pdTRUE, portMAX_DELAY); continue; }
    inSuono = true;
    accendiAmpli();
    i2s_start(I2S_NUM_0);
    uint32_t silenzio = millis();
    while (millis() - silenzio < 250) {
      float g = muto ? 0 : volume / 10.0f; g = g * g * 26000;
      for (int i = 0; i < 128; i++) {
        float s = 0;
        for (auto& v : voci) {
          if (!v.viva) continue;
          if (v.attesa > 0) { v.attesa--; continue; }
          float k = (float)v.fatti / v.tot;
          v.fase += (v.f0 + (v.f1 - v.f0) * k) / HZ; if (v.fase >= 1) v.fase -= (int)v.fase;
          float inv = min(1.0f, v.fatti / 90.0f) * (1 - k) * (1 - k * 0.4f);   // attacco morbido e coda
          s += onda(v.fase, v.forma) * v.vol * inv;
          if (++v.fatti >= v.tot) v.viva = false;
        }
        vC += (cVol - vC) * 0.004f; hC += (cHz - hC) * 0.01f;
        if (vC > 0.0005f) { fC += hC / HZ; if (fC >= 1) fC -= (int)fC; s += onda(fC, cForma) * vC; }
        int16_t o = constrain(s, -1.0f, 1.0f) * g;
        buf[i * 2] = buf[i * 2 + 1] = o;
        if (s != 0) silenzio = millis();
      }
      size_t n; i2s_write(I2S_NUM_0, buf, sizeof buf, &n, portMAX_DELAY);
    }
    i2s_zero_dma_buffer(I2S_NUM_0); i2s_stop(I2S_NUM_0);
  }
}
void suona(float hz, int ms, float vol, Forma f, float fine, int ritardo) {
  if (muto || !volume) return;
  portENTER_CRITICAL(&lucchetto);
  for (auto& v : voci) if (!v.viva) { v = {hz, fine ? fine : hz, vol, 0, max(1, ms * HZ / 1000), 0, ritardo * HZ / 1000, f, true}; break; }
  portEXIT_CRITICAL(&lucchetto);
  xTaskNotifyGive(tSuono);
}
void suonaContinuo(float hz, float vol, Forma f) { cHz = hz; cForma = f; cVol = muto ? 0 : vol; if (vol > 0) xTaskNotifyGive(tSuono); }
void suonoClic() { suona(1800, 12, 0.18, SENO); }

// ---------------------------------------------------------------- ora
void oraDaRtc() {
  if (!rtcOk) return;
  RTC_DateTime d = rtc.getDateTime();
  if (d.year < 2026 || d.year > 2090 || d.month < 1 || d.month > 12) return;
  struct tm t = {}; t.tm_year = d.year - 1900; t.tm_mon = d.month - 1; t.tm_mday = d.day; t.tm_hour = d.hour; t.tm_min = d.minute; t.tm_sec = d.second;
  setenv("TZ", "UTC0", 1); tzset();                    // nel chip c'è l'ora UTC
  timeval v = {mktime(&t), 0}; settimeofday(&v, nullptr);
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
  oraValida = true;
}
void rtcDaOra() {
  time_t n = time(nullptr); if (!rtcOk || n < 1780000000) return;
  struct tm t; gmtime_r(&n, &t);
  rtc.setDateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  oraValida = true;
}
struct tm adesso() { time_t n = time(nullptr); struct tm t; localtime_r(&n, &t); return t; }

// ---------------------------------------------------------------- avvio
// 13 bit a 2 kHz al posto degli 8 bit della libreria: il minimo passa dallo 0,8 % allo 0,15 %
#define LUCE_MIN .0015f
void luminosita(float k) { static bool pronta = false; if (!pronta) { pronta = true; ledcSetup(7, 2000, 13); ledcAttachPin(12, 7); } ledcWrite(7, lroundf(constrain(k, 0.0f, 1.0f) * 8192)); }
float luceDi(int p) { return LUCE_MIN * powf(1 / LUCE_MIN, constrain(p, 0, 1000) / 1000.0f); }
static bool leggiB(uint8_t r, uint8_t* b, int n) { Wire.beginTransmission(BMA423_SLAVE_ADDRESS); Wire.write(r); if (Wire.endTransmission(false) || Wire.requestFrom((int)BMA423_SLAVE_ADDRESS, n) != n) return false; while (n--) *b++ = Wire.read(); return true; }
bool hwInizia() {
  luminosita(0); pinMode(P_MOTORE, OUTPUT); digitalWrite(P_MOTORE, LOW);
  pinMode(P_AXP, INPUT); pinMode(P_BMA, INPUT); pinMode(P_TINT, INPUT);
  esp_timer_create_args_t a = {}; a.callback = passoMotore; a.name = "motore"; esp_timer_create(&a, &tMotore);
  Wire.begin(P_SDA, P_SCL, 400000); Wire1.begin(P_TSDA, P_TSCL, 400000);
  axpOk = axp.begin(Wire, 0x35, P_SDA, P_SCL);
  if (axpOk) {
    axp.setLDO2Voltage(3300); axp.enableLDO2();        // schermo e retroilluminazione: sulla V1 resta sempre acceso
    axp.disableLDO3();                                 // amplificatore: solo quando suona
    scriviA(0x25, 0x0A); scriviA(0x29, 0);             // LDO3: rampa lenta e tensione al minimo, vedi accendiAmpli
    Wire.beginTransmission(0x35); Wire.write(0x04); Wire.endTransmission(false); Wire.requestFrom(0x35, 2);
    nera[0] = Wire.read(); nera[1] = Wire.read(); scriviA(0x04, 0);
    axp.disableLDO4(); axp.disableExternalPin(); axp.disableDC2();
    axp.setChargerConstantCurr(0);                    // 0 = 300 mA, il minimo: batteria piccola
    axp.enableBattDetection(); axp.enableBattVoltageMeasure(); axp.enableVbusVoltageMeasure(); scriviA(0x82, 0xCC);     // misure: tensione e corrente di batteria e di cavo
    axp.setChargingLedMode(XPOWERS_CHG_LED_OFF);
    axp.setPowerKeyPressOffTime(XPOWERS_POWEROFF_10S);
    axp.disableIRQ(XPOWERS_AXP202_ALL_IRQ);
    axp.enableIRQ(XPOWERS_AXP202_PKEY_SHORT_IRQ); axp.enableIRQ(XPOWERS_AXP202_PKEY_LONG_IRQ); axp.enableIRQ(XPOWERS_AXP202_PKEY_NEGATIVE_IRQ); axp.enableIRQ(XPOWERS_AXP202_VBUS_INSERT_IRQ);      // il cavo sveglia
    axp.clearIrqStatus();
  }
  rtcOk = rtc.begin(Wire, PCF8563_SLAVE_ADDRESS, P_SDA, P_SCL);
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); tzset();
  oraDaRtc();
  if (esp_sleep_get_wakeup_cause() != ESP_SLEEP_WAKEUP_UNDEFINED) {       // begin() azzera il sensore: prima si prendono i passi fatti nel sonno
    uint8_t b[4] = {}; leggiB(0x1E, b, 4); uint32_t n = b[0] | b[1] << 8 | b[2] << 16 | b[3] << 24; if (n >= passiSensore && n - passiSensore < 50000) passiPersi = n - passiSensore; }
  bmaOk = bma.begin(Wire, BMA423_SLAVE_ADDRESS, P_SDA, P_SCL);
  if (bmaOk) {
    bma.configAccelerometer(SensorBMA423::RANGE_4G, SensorBMA423::ODR_100HZ);
    bma.enableAccelerometer();
    bma.setRemapAxes(SensorBMA423::REMAP_TOP_LAYER_RIGHT_CORNER);
    bma.enablePedometer();
    bma.enableFeature(SensorBMA423::FEATURE_STEP_CNTR | SensorBMA423::FEATURE_TILT | SensorBMA423::FEATURE_WAKEUP, true);
    bma.configInterrupt();
    bma.disablePedometerIRQ(); bma.configFeatureInterrupt(0x05, false); bma.configFeatureInterrupt(0x08, true); bma.enableWakeupIRQ();      // polso alzato = bit 3: enableTiltIRQ() della libreria collega 0x05, che è l'attività, e il gesto non arrivava mai
  }
  toccoOk = toccoVivo();
  scriviT(0xA4, 0);                                    // linea bassa finché c'è il dito: serve per svegliarsi
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX); c.sample_rate = HZ; c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT; c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 4; c.dma_buf_len = 256; c.tx_desc_auto_clear = true;
  i2s_driver_install(I2S_NUM_0, &c, 0, nullptr);
  i2s_pin_config_t p = {}; p.mck_io_num = I2S_PIN_NO_CHANGE; p.bck_io_num = 26; p.ws_io_num = 25; p.data_out_num = 33; p.data_in_num = I2S_PIN_NO_CHANGE;
  i2s_set_pin(I2S_NUM_0, &p); i2s_stop(I2S_NUM_0);
  xTaskCreatePinnedToCore(lavoroSuono, "suono", 4096, nullptr, 5, &tSuono, 0);
  ir.begin();
  schermo.init(); schermo.setColorDepth(16); schermo.fillScreen(0);
  tela.setPsram(true); tela.setColorDepth(16); vecchia.setPsram(true); vecchia.setColorDepth(16);
  bool memoria = tela.createSprite(LATO, LATO) && vecchia.createSprite(LATO, LATO);
  px = (uint16_t*)tela.getBuffer();
  leggiEnergia();
  hwEsito = "prima: ampli " + String(nera[0]) + " app " + String(nera[1] - 1) + " riavvio " + String((int)esp_reset_reason()) + " | AXP202 " + (axpOk ? "ok" : "NO") + ", BMA423 " + (bmaOk ? "ok" : "NO") + ", PCF8563 " + (rtcOk ? "ok" : "NO") +
            ", tocco " + (toccoOk ? "ok" : "NO") + ", PSRAM " + String(ESP.getPsramSize() / 1024) + " KB, tela " + (memoria ? "ok" : "NO");
  return axpOk && bmaOk && rtcOk && toccoOk && memoria;
}

// ---------------------------------------------------------------- sonno
Risveglio dormiLeggero(uint32_t s, bool conTocco, bool conPolso) {
  while (inSuono) delay(10);
  while (sPos >= 0) delay(10);
  spegniAmpli();
  digitalWrite(P_MOTORE, LOW);
  luminosita(0); schermo.sleep();
  axp.clearIrqStatus(); bma.readIrqStatus();
  bma.configAccelerometer(SensorBMA423::RANGE_4G, SensorBMA423::ODR_50HZ);
  scriviT(0xA5, 1);                                    // a riposo. MAI 3 (spento): sulla V1 il tocco non si risveglia più finché non gli si toglie corrente
  gpio_wakeup_enable((gpio_num_t)P_AXP, GPIO_INTR_LOW_LEVEL);
  if (conPolso) gpio_wakeup_enable((gpio_num_t)P_BMA, GPIO_INTR_HIGH_LEVEL);
  if (conTocco) gpio_wakeup_enable((gpio_num_t)P_TINT, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup((uint64_t)max<uint32_t>(1, s) * 1000000ULL);
  Serial.flush();
  esp_light_sleep_start();
  consumoDormendo = consumo(); auto causa = esp_sleep_get_wakeup_cause();
  gpio_wakeup_disable((gpio_num_t)P_AXP); gpio_wakeup_disable((gpio_num_t)P_BMA); gpio_wakeup_disable((gpio_num_t)P_TINT);
  Risveglio r = R_TEMPO;
  if (causa == ESP_SLEEP_WAKEUP_GPIO) {
    if (digitalRead(P_AXP) == LOW) { r = R_TASTO; tastoGiu = millis(); }
    else if (conTocco && digitalRead(P_TINT) == LOW) r = R_TOCCO;
    else r = R_POLSO;
  }
  axp.clearIrqStatus(); bma.readIrqStatus();
  toccoOk = toccoVivo(); scriviT(0xA5, 0);
  oraDaRtc();
  return r;
}

// ---------------------------------------------------------------- sonno profondo
// Un ascolto del telefono da qui dura meno di 0,3 s, ripartenza compresa. Chi decide quando dormire così è sonno(), in main.cpp.
RTC_DATA_ATTR static struct { time_t impegno; uint32_t orecchio; bool polso, tocco; float x, y, z; time_t mosso; } prof;
RTC_DATA_ATTR uint32_t profAscolti = 0, profFalsi = 0, profMs = 0, profPolso = 0; RTC_DATA_ATTR float profNo[3];     // gesti sentiti, e la posizione dell'ultimo scartato
static void giu() {
  time_t n = time(nullptr); uint32_t s = prof.impegno > n ? prof.impegno - n : 1; if (prof.orecchio) s = min<uint32_t>(s, n - prof.mosso > 300 ? 60 : prof.orecchio);
  for (int p : {12, P_MOTORE}) { pinMode(p, OUTPUT); digitalWrite(p, LOW); gpio_hold_en((gpio_num_t)p); }     // luce e motore fermi a zero anche senza programma
  gpio_deep_sleep_hold_en();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (prof.tocco) {
    // il chip sa aspettare un solo piedino "basso", e qui sono due (tasto e tocco): li guarda il coprocessore, 25 volte al secondo, a processore spento
    for (int p : {P_AXP, P_TINT}) { rtc_gpio_init((gpio_num_t)p); rtc_gpio_set_direction((gpio_num_t)p, RTC_GPIO_MODE_INPUT_ONLY); }
    const ulp_insn_t giro[] = {I_RD_REG(RTC_GPIO_IN_REG, 16, 16), M_BL(1, 1), I_RD_REG(RTC_GPIO_IN_REG, 19, 19), M_BL(1, 1), I_HALT(), M_LABEL(1), I_WAKE(), I_HALT()};      // bit 14 + numero RTC: 38 è il 2, 35 è il 5
    size_t n = sizeof giro / sizeof *giro; ulp_process_macros_and_load(0, giro, &n); ulp_set_wakeup_period(0, 40000); esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    esp_sleep_enable_ulp_wakeup(); ulp_run(0);
  } else esp_sleep_enable_ext0_wakeup((gpio_num_t)P_AXP, 0);
  if (prof.polso) esp_sleep_enable_ext1_wakeup(1ULL << P_BMA, ESP_EXT1_WAKEUP_ANY_HIGH);
  esp_sleep_enable_timer_wakeup((uint64_t)s * 1000000ULL);
  profMs = millis(); esp_deep_sleep_start();
}
void sonnoProfondo(uint32_t s, uint32_t orecchio, bool conPolso, bool conTocco, time_t mosso) {
  leggiMoto();
  while (inSuono || sPos >= 0) delay(10);
  if (!passiFermi) { uint32_t tot = passiOggi(); Preferences p; p.begin("passi"); if (p.getUInt("base", 0) != tot) p.putUInt("base", tot); p.end(); passiSensore = bma.getPedometerCounter(); }
  spegniAmpli(); luminosita(0); schermo.sleep(); schermo.waitDisplay();
  bma.configAccelerometer(SensorBMA423::RANGE_4G, SensorBMA423::ODR_50HZ);
  scriviT(0xA5, 1); axp.clearIrqStatus(); bma.readIrqStatus();
  ledcDetachPin(12); prof = {time(nullptr) + (time_t)max<uint32_t>(1, s), orecchio, conPolso, conTocco, moto.x, moto.y, moto.z, mosso}; giu();
}
// il collaudo di 4 MB di memoria dura quasi mezzo secondo: solo all'accensione vera, non a ogni risveglio
extern "C" bool esp_spiram_test(void); extern "C" bool testSPIRAM(void) { return esp_reset_reason() != ESP_RST_POWERON || esp_spiram_test(); }
bool bleFischio(int ms);
static bool motoGrezzo() {                             // senza avviare il sensore: sta già misurando
  Wire.begin(P_SDA, P_SCL, 400000); uint8_t b[6] = {}; if (!leggiB(0x12, b, 6)) return false;
  moto.x = (int16_t)(b[1] << 8 | b[0]) / 8192.0f; moto.y = -(int16_t)(b[3] << 8 | b[2]) / 8192.0f; moto.z = -(int16_t)(b[5] << 8 | b[4]) / 8192.0f; moto.forza = sqrtf(moto.x * moto.x + moto.y * moto.y + moto.z * moto.z); return true;
}
time_t mossoNelSonno() { return prof.mosso; }
Sveglio risveglio() {
  auto c = esp_sleep_get_wakeup_cause();
  gpio_deep_sleep_hold_dis(); for (int p : {12, P_MOTORE}) { pinMode(p, OUTPUT); digitalWrite(p, LOW); gpio_hold_dis((gpio_num_t)p); }
  CLEAR_PERI_REG_MASK(RTC_CNTL_STATE0_REG, RTC_CNTL_ULP_CP_SLP_TIMER_EN);
  for (int p : {P_AXP, P_BMA, P_TINT}) { rtc_gpio_deinit((gpio_num_t)p); pinMode(p, INPUT); }
  if (c == ESP_SLEEP_WAKEUP_ULP) return digitalRead(P_AXP) == LOW ? S_TASTO : S_TOCCO;
  if (c == ESP_SLEEP_WAKEUP_EXT0) return S_TASTO;
  if (c == ESP_SLEEP_WAKEUP_EXT1) {                    // girato verso il viso, o solo mosso?
    delay(60); bool ok = motoGrezzo(); uint8_t b[2]; prof.mosso = time(nullptr);
    profPolso++; if (!ok || alzato()) return S_POLSO; profFalsi++; profNo[0] = moto.x; profNo[1] = moto.y; profNo[2] = moto.z; leggiB(0x1C, b, 2); Wire.end(); giu();      // 0x1C: leggerlo libera la linea
  }
  if (c != ESP_SLEEP_WAKEUP_TIMER) return S_ACCESO;
  if (time(nullptr) + 1 >= prof.impegno) return S_ORA;
  profAscolti++;                                       // a 240 MHz: a 80 la radio ci mette mezzo secondo in più a partire
  if (motoGrezzo()) { if (fabsf(moto.x - prof.x) + fabsf(moto.y - prof.y) + fabsf(moto.z - prof.z) > .12f) { prof.mosso = time(nullptr); prof.x = moto.x; prof.y = moto.y; prof.z = moto.z; } Wire.end(); }
  if (prof.orecchio && bleFischio(130)) return S_FISCHIO;
 giu(); return S_ORA;
}

// ---------------------------------------------------------------- infrarossi
struct Tv { const char* nome; int tipo; uint64_t codice; };
static const Tv tv[] = {{"Philips", 0, 0x0C}, {"Samsung", 1, 0xE0E040BF}, {"LG", 2, 0x20DF10EF}, {"Sony", 3, 0xA90}, {"Panasonic", 4, 0x400401007C7DULL}, {"Philips vecchie", 5, 0x0C}};
int irQuante() { return sizeof tv / sizeof *tv; }
const char* irNome(int i) { return tv[i].nome; }
void irPhilips(uint8_t c) { static bool t; t = !t; for (int i = 0; i < 2; i++) ir.sendRC6((t ? 0x10000ULL : 0) | c, 20, 0); }
void irSpegniTv(int q) {
  for (int i = 0; i < irQuante(); i++) {
    if (q >= 0 && q != i) continue;
    switch (tv[i].tipo) {
      case 0: irPhilips(tv[i].codice); break;
      case 1: ir.sendSAMSUNG(tv[i].codice, 32, 1); break;
      case 2: ir.sendNEC(tv[i].codice, 32, 1); break;
      case 3: ir.sendSony(tv[i].codice, 12, 2); break;
      case 4: ir.sendPanasonic64(tv[i].codice); break;
      case 5: ir.sendRC5(ir.encodeRC5(0, tv[i].codice)); break;
    }
    delay(60);
  }
}
