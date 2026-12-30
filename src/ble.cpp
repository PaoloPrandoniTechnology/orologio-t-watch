// Messaggi cifrati con AES-128-GCM e una chiave che hanno solo l'orologio e la sua app: chi non ce l'ha non legge, non comanda e non può ripetere un messaggio vecchio.
// Un messaggio viaggia a pezzi: primo byte 0 = continua, 1 = ultimo, 2 = presentazione del telefono (16 byte a caso).
#include "ble.h"
#include "segreti.h"
#include <NimBLEDevice.h>
#include <mbedtls/gcm.h>
#include <esp_bt.h>
#define SERVIZIO "7a1e0001-6f72-6f6c-6f67-696f64697061"
#define SCRIVI   "7a1e0002-6f72-6f6c-6f67-696f64697061"
#define LEGGI    "7a1e0003-6f72-6f6c-6f67-696f64697061"
static const uint8_t chiave[16] = {BLE_CHIAVE};
static bool acceso = false; static volatile bool pronto = false, arrivato = false; static volatile uint16_t filo = 0xFFFF;
static uint8_t np[16], giro; static std::string raccolta; static NimBLECharacteristic* leggi; static volatile bool squillo = false;

struct Porta : NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s, ble_gap_conn_desc* d) override { filo = d->conn_handle; pronto = false; }
  void onDisconnect(NimBLEServer*) override { filo = 0xFFFF; pronto = false; }
};
struct Scritto : NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c) override {
    std::string v = c->getValue(); if (v.empty()) return;
    if (v[0] == 2) { if (v.size() == 17) { memcpy(np, v.data() + 1, 16); giro = 0; raccolta.clear(); arrivato = false; pronto = true; } return; }
    if (v[0] == 3) { squillo = true; return; }            // non è firmato: fa solo partire una domanda, che lo è
    if (arrivato || raccolta.size() + v.size() > 9000) return;
    raccolta.append(v, 1, std::string::npos); if (v[0] == 1) arrivato = true;
  }
};
static Porta porta; static Scritto scritto;
void bleAccendi() {
  if (acceso) return;
  NimBLEDevice::init("Orologio"); NimBLEDevice::setPower(ESP_PWR_LVL_P3); NimBLEDevice::setMTU(517);
  auto* s = NimBLEDevice::createServer(); s->setCallbacks(&porta, false); s->advertiseOnDisconnect(false);
  auto* v = s->createService(SERVIZIO); v->createCharacteristic(SCRIVI, NIMBLE_PROPERTY::WRITE, 512)->setCallbacks(&scritto); leggi = v->createCharacteristic(LEGGI, NIMBLE_PROPERTY::NOTIFY, 512); v->start();
  auto* a = NimBLEDevice::getAdvertising(); a->addServiceUUID(SERVIZIO); a->setScanResponse(false); a->setMinInterval(32); a->setMaxInterval(48);
  acceso = true; filo = 0xFFFF; pronto = false; a->start();
}
void bleChiama() { if (acceso && filo == 0xFFFF && !NimBLEDevice::getAdvertising()->isAdvertising()) NimBLEDevice::getAdvertising()->start(); }
void bleSpegni() { if (!acceso) return; acceso = false; pronto = false; leggi = nullptr; NimBLEDevice::deinit(true); filo = 0xFFFF; }
bool blePronto() { return acceso && pronto && filo != 0xFFFF; }
int bleSegnale() { int8_t r = 0; if (filo != 0xFFFF) ble_gap_conn_rssi(filo, &r); return r; }

bool bleScambia(const String& domanda, String& risposta, uint32_t attesa) {
  if (!blePronto()) return false;
  uint8_t lega[34]; memcpy(lega + 1, np, 16); lega[33] = giro++;
  std::string m(28 + domanda.length() + 16, 0); auto* b = (uint8_t*)&m[0]; esp_fill_random(b, 28); memcpy(lega + 17, b, 16);       // 16 a caso, 12 di nonce, cifrato, 16 di firma
  mbedtls_gcm_context g; mbedtls_gcm_init(&g); mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, chiave, 128);
  lega[0] = 'O'; raccolta.clear(); arrivato = false; bool ok = !mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, domanda.length(), b + 16, 12, lega, 34, (const uint8_t*)domanda.c_str(), b + 28, 16, b + 28 + domanda.length());
  size_t pezzo = constrain(NimBLEDevice::getServer()->getPeerMTU(filo) - 4, 19, 500);
  for (size_t i = 0; ok && i < m.size() && blePronto(); i += pezzo) { std::string p(1, i + pezzo >= m.size() ? 1 : 0); p.append(m, i, pezzo); leggi->setValue(p); leggi->notify(); delay(25); }
  uint32_t t = millis(); while (ok && !arrivato && blePronto() && millis() - t < attesa) delay(10);
  ok = ok && arrivato && raccolta.size() > 28;
  if (ok) { auto* r = (const uint8_t*)raccolta.data(); size_t n = raccolta.size() - 28; std::string c(n, 0); lega[0] = 'T'; ok = !mbedtls_gcm_auth_decrypt(&g, n, r, 12, lega, 34, r + 12 + n, 16, r + 12, (uint8_t*)&c[0]); if (ok) risposta = c.c_str(); }
  mbedtls_gcm_free(&g); raccolta.clear(); arrivato = false; return ok;
}
bool bleSquillo() { bool s = squillo; squillo = false; return s; }

// ---------------------------------------------------------------- fischio: il telefono si annuncia solo quando ha una notifica da dare
// Si parla direttamente col chip radio, senza NimBLE: accendere, ascoltare e spegnere deve durare pochi decimi di secondo, migliaia di volte al giorno.
// shortcut: l'annuncio non è firmato, chi lo imitasse farebbe solo consumare batteria; se succede, metterci dentro un codice che cambia col tempo.
static const uint8_t FISCHIO[16] = {0x61, 0x70, 0x69, 0x64, 0x6f, 0x69, 0x67, 0x6f, 0x6c, 0x6f, 0x72, 0x6f, 0x04, 0x00, 0x1e, 0x7a};     // 7a1e0004-…, dal fondo
static volatile bool sentito = false;
static int hciArriva(uint8_t* d, uint16_t n) { if (n > 20 && d[0] == 4 && d[1] == 0x3E) for (int i = 3; i + 16 <= n; i++) if (!memcmp(d + i, FISCHIO, 16)) sentito = true; return 0; }
static void hciLibero() {}
static void hci(std::initializer_list<uint8_t> c) { uint8_t b[20]; int n = 0; for (uint8_t x : c) b[n++] = x; for (int i = 0; i < 20 && !esp_vhci_host_check_send_available(); i++) delay(1); esp_vhci_host_send_packet(b, n); delay(3); }
bool bleFischio(int ms) {
  if (acceso) return false;
  static const esp_vhci_host_callback_t cb = {hciLibero, hciArriva}; static bool liberata = false;
  if (!liberata) { liberata = true; esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT); }
  esp_bt_controller_config_t k = BT_CONTROLLER_INIT_CONFIG_DEFAULT(); k.mode = ESP_BT_MODE_BLE; k.ble_max_conn = 1;
  if (esp_bt_controller_init(&k) != ESP_OK) return false;
  sentito = false;
  if (esp_bt_controller_enable(ESP_BT_MODE_BLE) == ESP_OK) {
    esp_vhci_host_register_callback(&cb);
    hci({1, 0x03, 0x0C, 0}); delay(5);                                            // da capo
    hci({1, 0x01, 0x0C, 8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3F});      // anche gli eventi BLE
    hci({1, 0x0B, 0x20, 7, 0, 0x60, 0, 0x60, 0, 0, 0});                           // ascolta e basta, sempre aperto, 60 ms per canale
    hci({1, 0x0C, 0x20, 2, 1, 0});
    for (uint32_t t = millis(); !sentito && millis() - t < (uint32_t)ms;) delay(5);
    hci({1, 0x0C, 0x20, 2, 0, 0});
    esp_bt_controller_disable();
  }
  esp_bt_controller_deinit(); return sentito;
}
