#include "rete.h"
#include "ui.h"
#include "impostazioni.h"
#include "corsa.h"
#include "segreti.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include "ble.h"
#include <vector>
#include <sys/time.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <Preferences.h>
#include <esp_sntp.h>
#define BASE "orologio"

Casa casa; Storia storia;
volatile StatoRete statoRete = RETE_SPENTA;
volatile bool reteOccupata = false, aggiorna = false;          // aggiorna: arriva un programma nuovo, il resto si ferma
String rispostaBot;
volatile uint32_t rispostaQuando = 0;
static WiFiClient tcp; static PubSubClient mqtt(tcp); static WiFiUDP udp;
static volatile bool voglio = false, oraPresa = false, subito = false;
static QueueHandle_t coda; static SemaphoreHandle_t chiuso;
struct Comando { String s; uint32_t t; };
bool wifiMai = false, wifiSempre = false, telefonoUso = true; volatile uint32_t telefonoVisto = 0; static volatile uint32_t wifiFino = 0, mutoFino = 0; static volatile int fischio = 0; static volatile bool chiamato = false;   // mutoFino: il telefono c'è ma la casa da lì non risponde

static void copia(char* d, size_t n, JsonVariantConst v) { strlcpy(d, v | "", n); }
static void leggiStoria(JsonDocument& j) {
  Storia s; s.quando = millis(); s.n = min<int>(24, j["w"].size()); for (int i = 0; i < s.n; i++) { s.watt[i] = j["w"][i] | NAN; s.fuori[i] = j["f"][i] | NAN; }
  Casa c = casa; c.kwhMese = j["mese"] | 0.0f; c.press = j["press"] | 0.0f;
  JsonVariantConst a = j["auto"]; c.viaggio.kmL = a[0] | 0.0f; c.viaggio.minuti = a[1] | 0; c.viaggio.euro = a[2] | 0.0f; c.pieno.euro = a[3] | 0.0f; c.pieno.litri = a[4] | 0.0f; c.pieno.prezzo = a[5] | 0.0f; copia(c.pieno.data, 8, a[6]); for (int i = 0; i < 3; i++) copia(c.scade[i], 12, a[7 + i]);
  xSemaphoreTake(chiuso, portMAX_DELAY); storia = s; casa = c; xSemaphoreGive(chiuso);
}
static void leggiCasa(JsonDocument& j) {
  Casa c; c.valida = true; c.quando = millis(); c.kwhMese = casa.kwhMese; c.press = casa.press; c.viaggio = casa.viaggio; c.pieno = casa.pieno; memcpy(c.scade, casa.scade, sizeof c.scade);   // questi arrivano con la storia
  c.watt = j["w"] | 0.0f; c.kwh = j["kwh"] | 0.0f;
  for (JsonArrayConst v : j["circ"].as<JsonArrayConst>()) if (c.nCirc < 8) { copia(c.circuiti[c.nCirc].nome, 16, v[0]); c.circuiti[c.nCirc++].v = v[1] | 0.0f; }
  c.fuoriT = j["fuori"][0] | NAN; c.fuoriU = j["fuori"][1] | NAN; c.pioggiaOra = j["pioggia"][0] | 0.0f; c.pioggiaOggi = j["pioggia"][1] | 0.0f;
  for (JsonArrayConst v : j["stanze"].as<JsonArrayConst>()) if (c.nStanze < 4) { auto& s = c.stanze[c.nStanze++]; copia(s.nome, 12, v[0]); s.t = v[1] | NAN; s.u = v[2] | NAN; }
  copia(c.meteo, 20, j["meteo"]); c.alba = j["sole"][0] | 450; c.tramonto = j["sole"][1] | 1010;
  for (JsonArrayConst v : j["prev"].as<JsonArrayConst>()) if (c.nPrev < 5) { auto& g = c.prev[c.nPrev++]; copia(g.nome, 4, v[0]); copia(g.c, 20, v[1]); g.max = v[2] | 0; g.min = v[3] | 0; g.pioggia = v[4] | 0; }
  c.luci = j["luci"] | 0;
  for (JsonArrayConst v : j["elettro"].as<JsonArrayConst>()) if (c.nElettro < 4) { auto& e = c.elettro[c.nElettro++]; copia(e.nome, 16, v[0]); e.va = (v[1] | 0) != 0; e.perc = v[2] | 0; e.resta = v[3] | 0; }
  JsonVariantConst g = j["golf"]; c.golfPerc = g[0] | -1; c.golfKm = g[1] | 0; c.golfTot = g[2] | 0.0f; c.golfL = g[3] | 0.0f; c.golfBatt = g[4] | 0.0f; c.golfViaggia = (g[5] | 0) != 0; copia(c.golfTagliando, 12, g[6]); copia(c.golfUltimo, 16, g[7]);
  copia(c.botUmore, 16, j["bot"][0]); c.botAcceso = (j["bot"][1] | 0) != 0; copia(c.botNome, 24, j["bot"][2]);
  c.cuoce = (j["cappa"][0] | 0) != 0; c.cappaT = j["cappa"][1] | 0.0f; c.cappaA = j["cappa"][2] | 0.0f; c.cappaVent = (j["cappa"][3] | 0) != 0;
  copia(c.titolo, 64, j["mus"][0]); copia(c.artista, 48, j["mus"][1]); copia(c.suona, 10, j["mus"][2]); c.vol = j["mus"][3] | 0; copia(c.lettore, 20, j["mus"][4]);
  c.termT = j["term"][0] | NAN; c.termSet = j["term"][1] | NAN; copia(c.termModo, 12, j["term"][2]); copia(c.termFa, 12, j["term"][3]);
  c.gente = (j["gente"] | 1) != 0; copia(c.rifiuti, 40, j["rif"]); copia(c.tg, 48, j["tg"]);
  for (JsonArrayConst v : j["voli"].as<JsonArrayConst>()) if (c.nVoli < 6) { auto& a = c.voli[c.nVoli++]; copia(a.nome, 10, v[0]); copia(a.tipo, 8, v[1]); copia(a.da, 5, v[2]); copia(a.a, 5, v[3]); a.quota = v[4] | 0; a.vel = v[5] | 0; a.dist = v[6] | 0; a.dir = v[7] | 0; a.rotta = v[8] | 0; }
  xSemaphoreTake(chiuso, portMAX_DELAY); casa = c; xSemaphoreGive(chiuso);
}
void provaCasa(const char* s) { JsonDocument j; auto e = deserializeJson(j, s); if (!e) j["mese"].is<float>() ? leggiStoria(j) : leggiCasa(j); else Serial.printf("json: %s\n", e.c_str()); }

// gli avvisi arrivano qui dal compito di rete e li mostra il ciclo principale
struct InArrivo { String t, x; uint16_t c; int chiama; };   // chiama: 1 squilla il telefono, 2 ha smesso
extern void chiamata(const String& chi);
static QueueHandle_t arrivi;
bool prendiAvviso(String& t, String& x, uint16_t& c) { InArrivo* a; if (xQueueReceive(arrivi, &a, 0) != pdTRUE) return false; if (a->chiama) { chiamata(a->chiama == 1 ? a->x : String()); delete a; return false; } t = a->t; x = a->x; c = a->c; delete a; return true; }
static void riceviAvviso(JsonVariantConst j, bool daFuori = false) {
  // dal telefono possono tornare avvisi già ricevuti col Wi-Fi: uguali nelle ultime 6 ore, si saltano
  static struct { uint32_t h; time_t t; } visti[12]; static int vi = 0; uint32_t h = 5381; for (const char* q = j["x"] | ""; *q; q++) h = h * 33 + *q; time_t ora = time(nullptr);
  if (daFuori) for (auto& v : visti) if (v.h == h && ora - v.t < 21600) return; visti[vi++ % 12] = {h, ora};
  const char* k = j["k"] | "";
  uint16_t c = !strcmp(k, "rosso") ? ROSSO : !strcmp(k, "ambra") ? AMBRA : !strcmp(k, "verde") ? VERDE : !strcmp(k, "viola") ? VIOLA : CIANO;
  auto* a = new InArrivo{j["t"] | "Casa", j["x"] | "", c, 0};
  if (xQueueSend(arrivi, &a, 0) != pdTRUE) delete a;
}
static void riceviNota(JsonVariantConst n) {                 // notifica del telefono: restano fra telefono e orologio, il server di casa non le vede
  const char* k = n["k"] | ""; bool su = !strcmp(k, "chiamata"), giu = !strcmp(k, "fine");
  if (!su && !giu) { JsonDocument j; j["t"] = n["a"]; String x = n["t"] | ""; const char* c = n["x"] | ""; if (*c) { if (x.length()) x += "\n"; x += c; } j["x"] = x; j["k"] = "viola"; riceviAvviso(j.as<JsonVariantConst>(), true); return; }
  auto* a = new InArrivo{"", n["t"] | "Sconosciuto", 0, su ? 1 : 2}; if (xQueueSend(arrivi, &a, 0) != pdTRUE) delete a;
}
// un comando rimasto in attesa di rete più di un minuto non si esegue più: una luce che si accende un'ora dopo è peggio
static bool prossimoComando(String& s) {
  Comando* c; while (xQueueReceive(coda, &c, 0) == pdTRUE) { bool buono = millis() - c->t < 60000; if (buono) s = c->s; delete c; if (buono) return true;
    JsonDocument k; k["t"] = "Comando scaduto"; k["x"] = "Non c'era rete: non l'ho eseguito."; k["k"] = "ambra"; riceviAvviso(k.as<JsonVariantConst>()); } return false; }
void notaProva(const String& s) { JsonDocument j; if (!deserializeJson(j, s)) riceviNota(j.as<JsonVariantConst>()); }
// prove senza cavo: gli stessi comandi arrivano da orologio/prova e la foto torna su orologio/foto
QueueHandle_t prove; uint16_t* fotoRete; volatile bool fotoPronta = false;
static void ricevi(char* argomento, byte* dati, unsigned n) {
  if (!strcmp(argomento, BASE "/prova")) { for (unsigned i = 0; i < n && i < 120; i++) xQueueSend(prove, dati + i, 0); char f = '\n'; xQueueSend(prove, &f, 0); return; }
  JsonDocument j; if (deserializeJson(j, dati, n)) return;
  if (!strcmp(argomento, CORSE_OK)) { corseArrivate(j["n"] | 0); return; }
  if (!strcmp(argomento, BASE "/casa")) leggiCasa(j);
  else if (!strcmp(argomento, BASE "/storia")) leggiStoria(j);
  else if (!strcmp(argomento, BASE "/avviso")) riceviAvviso(j);
  else if (!strcmp(argomento, BASE "/risposta")) { xSemaphoreTake(chiuso, portMAX_DELAY); rispostaBot = j["x"] | ""; xSemaphoreGive(chiuso); rispostaQuando = millis(); }
}

// ---------------------------------------------------------------- collegamenti
bool inCasa() { return WiFi.status() == WL_CONNECTED && WiFi.SSID() == WIFI_NOME; }
bool reteCollegata() { return statoRete == RETE_CASA || statoRete == RETE_PONTE; }
static void annuncia() {
  auto a = [](const char* tipo, const char* id, const char* nome, const char* extra) {
    char t[96], s[640];
    snprintf(t, sizeof t, "homeassistant/%s/orologio/%s/config", tipo, id);
    snprintf(s, sizeof s, "{\"name\":\"%s\",\"unique_id\":\"orologio_%s\",\"default_entity_id\":\"%s.orologio_%s\",\"state_topic\":\"" BASE "/stato\",\"value_template\":\"{{ value_json.%s }}\",%s,"
      "\"device\":{\"identifiers\":[\"orologio_twatch\"],\"name\":\"Orologio di " NOME "\",\"manufacturer\":\"LilyGO, firmware di casa\",\"model\":\"T-Watch 2020 V1\"}}", nome, id, tipo, id, id, extra);
    mqtt.publish(t, s, true);
  };
  a("sensor", "batteria", "Batteria", "\"unit_of_measurement\":\"%\",\"device_class\":\"battery\",\"state_class\":\"measurement\"");
  a("sensor", "passi", "Passi di oggi", "\"unit_of_measurement\":\"passi\",\"icon\":\"mdi:walk\",\"state_class\":\"total_increasing\"");
  a("sensor", "segnale", "Segnale Wi-Fi", "\"unit_of_measurement\":\"dBm\",\"device_class\":\"signal_strength\",\"entity_category\":\"diagnostic\"");
}
extern bool toccoOk;
extern TaskHandle_t cicloPrincipale;
static String statoMio() { char s[200]; snprintf(s, sizeof s, "{\"batteria\":%d,\"passi\":%u,\"segnale\":%d,\"usb\":%d,\"tocco\":%d,\"acceso\":%lu,\"riavvio\":%d,\"quadrante\":%d,\"ram\":%u,\"pila\":%u}", energia.percento, passiVisti, WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : bleSegnale(), energia.usb, toccoOk, millis() / 1000, (int)esp_reset_reason(), imp.quadrante, ESP.getMinFreeHeap(), uxTaskGetStackHighWaterMark(cicloPrincipale)); return s; }
static void conMqtt() {
  static uint32_t prova = 0, invio = 0;
  if (!mqtt.connected()) {
    if (prova && millis() - prova < 4000) return;
    prova = millis();
    // sessione che resta: gli avvisi arrivati mentre dormiva li consegna il broker al risveglio
    if (!mqtt.connect(minusc("orologio-" NOME).c_str(), MQTT_UTENTE, MQTT_CHIAVE, nullptr, 0, false, nullptr, false)) { Serial.printf("MQTT errore %d\n", mqtt.state()); return; }
    mqtt.subscribe(BASE "/avviso", 1); mqtt.subscribe(BASE "/casa"); mqtt.subscribe(BASE "/storia"); mqtt.subscribe(BASE "/risposta"); mqtt.subscribe(BASE "/prova");
    if (DUE_UTENTI && corseDaInviare()) { mqtt.subscribe(CORSE_OK); corsePubblica(mqtt); }      // corse di chi ha usato l'orologio prima
    static bool detto = false; if (!detto) { annuncia(); detto = true; }
    invio = 0; statoRete = RETE_CASA; subito = true;
  }
  mqtt.loop();
  // foto in quattro pezzi: PubSubClient conta fino a 65535
  if (fotoPronta) { const size_t N = LATO * LATO / 2; for (int k = 0; k < 4; k++) if (mqtt.beginPublish(("" BASE "/foto/" + String(k)).c_str(), N, false)) { for (size_t i = 0; i < N; i += 960) mqtt.write((uint8_t*)fotoRete + k * N + i, 960); mqtt.endPublish(); } fotoPronta = false; }
  if (!invio || millis() - invio > 60000) { invio = millis(); mqtt.publish(BASE "/stato", statoMio().c_str(), true); }
  extern String tastoStoria; static size_t detti = 0; if (tastoStoria.length() != detti) { detti = tastoStoria.length(); mqtt.publish(BASE "/diario", tastoStoria.c_str(), true); }   // le pressioni del tasto, per controllarle senza cavo
  if (subito) { subito = false; mqtt.publish(BASE "/comando", "{\"c\":\"aggiorna\"}");
    static uint32_t chiesta = 0; if (!chiesta || millis() - chiesta > (storia.n ? 900000 : 30000)) { chiesta = millis(); mqtt.publish(BASE "/comando", "{\"c\":\"storia\"}"); } }
  String s; while (prossimoComando(s)) mqtt.publish(BASE "/comando", s.c_str());
}
// ---------------------------------------------------------------- fuori casa: tramite il telefono, via Bluetooth
static uint32_t bleDa = 0;
static bool conTelefono() {                                  // falso se il telefono non c'è
  static uint32_t giro = 0, storiaAlle = 0, ultimoAvviso = 0; static bool letto = false, eraPronto = false;
  if (!letto) { Preferences p; p.begin("rete", true); ultimoAvviso = p.getUInt("avviso", 0); p.end(); letto = true; }
  bool pronto = blePronto(), lavoro = uxQueueMessagesWaiting(coda) > 0, serve = lavoro || !giro || bleSquillo() || (subito && millis() - giro > 20000);
  if (pronto && !eraPronto && statoRete == RETE_CERCA) serve = true; eraPronto = pronto;
  if (!serve) { if (pronto) subito = false; return statoRete != RETE_CERCA; }
  if (!pronto) { bleChiama(); return statoRete != RETE_CERCA && millis() - giro < 40000; }
  subito = false; giro = millis(); reteOccupata = true;
  bool vuoleStoria = !storia.n || millis() - storiaAlle > 900000; String domanda, risposta; std::vector<String> mandati;
  { JsonDocument j; j["da"] = ultimoAvviso; j["io"] = serialized(statoMio()); if (chiamato && !lavoro) j["solo"] = 1; chiamato = false; JsonArray c = j["c"].to<JsonArray>(); if (vuoleStoria) { c.add(serialized("{\"c\":\"storia\"}")); storiaAlle = giro; }
    String s; while (mandati.size() < 8 && prossimoComando(s)) mandati.push_back(s); for (auto& m : mandati) c.add(serialized(m)); serializeJson(j, domanda); }
  JsonDocument r; bool ok = bleScambia(domanda, risposta) && !deserializeJson(r, risposta);
  if (ok) {
    int64_t t = r["t"] | (int64_t)0; timeval qui; gettimeofday(&qui, nullptr); if (t > 1700000000000LL && llabs(t - (qui.tv_sec * 1000LL + qui.tv_usec / 1000)) > 1500) { timeval v = {(time_t)(t / 1000), (suseconds_t)(t % 1000 * 1000)}; settimeofday(&v, nullptr); oraPresa = true; }
    if (r["casa"].is<JsonObject>()) { JsonDocument k; k.set(r["casa"]); leggiCasa(k); } if (r["storia"].is<JsonObject>()) { JsonDocument k; k.set(r["storia"]); leggiStoria(k); }
    for (JsonVariantConst n : r["n"].as<JsonArrayConst>()) riceviNota(n);
    for (JsonVariantConst a : r["avvisi"].as<JsonArrayConst>()) riceviAvviso(a, true);
    uint32_t u = r["ultimo"] | ultimoAvviso; if (u != ultimoAvviso) { ultimoAvviso = u; Preferences p; p.begin("rete"); p.putUInt("avviso", u); p.end(); }
    const char* x = r["risposta"] | ""; if (*x) { xSemaphoreTake(chiuso, portMAX_DELAY); rispostaBot = x; xSemaphoreGive(chiuso); rispostaQuando = millis(); }
  }
  if (ok) telefonoVisto = time(nullptr); bool casaOk = ok && !r["e"].is<int>(); const int errore = r["e"] | -1;
  if (errore == 404) { for (auto& m : mandati) { auto* c = new Comando{m, millis()}; if (xQueueSend(coda, &c, 0) != pdTRUE) delete c; } mandati.clear(); }     // il ricevitore di casa non conosce ancora l'orologio: non ha eseguito niente, si riprova col Wi-Fi
  if (ok && !casaOk) mutoFino = millis() + 1800000;
  if (!casaOk) { Serial.printf("telefono: %s\n", !ok ? "nessuna risposta" : errore >= 0 ? ("la casa non risponde, errore " + String(errore)).c_str() : "solo notifiche"); storiaAlle = 0; storiaAlle -= 860000;
    if (mandati.size()) { JsonDocument k; k["t"] = "Comando non arrivato"; k["x"] = domanda.indexOf("cancello") > 0 ? "La casa non ha risposto: guarda se il cancello si muove, prima di riprovare." : "La casa non ha risposto: riprova."; k["k"] = "ambra"; riceviAvviso(k.as<JsonVariantConst>()); } }
  if (statoRete == RETE_CERCA) Serial.printf("telefono: %u ms dall'accensione, %u la domanda\n", unsigned(millis() - bleDa), unsigned(millis() - giro));
  statoRete = casaOk ? RETE_PONTE : RETE_WIFI; reteOccupata = false; return casaOk || r["solo"].is<int>();
}
volatile int provaFuori = 0;                                 // dal cavo: 1 finge di essere fuori casa, 2 rifà il collegamento da capo
static void ledLavoro(); static volatile int lascia = 0;     // 1 disegno pronto, 2 spegni
static bool conWifi() { return (!wifiMai && (wifiSempre || !telefonoUso)) || (wifiFino && (int32_t)(wifiFino - millis()) > 0); }
static void lavoro(void*) {
  uint32_t tentativo = 0; bool telefono = true, ota = false;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(15));
    if (!voglio) {
      if (statoRete != RETE_SPENTA) { if (mqtt.connected()) { mqtt.publish(BASE "/stato", statoMio().c_str(), true); mqtt.disconnect(); } if (ota) { ArduinoOTA.end(); ota = false; }
        if (telefono) bleSpegni(); else { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); } statoRete = RETE_SPENTA; }
      if (fischio == 1) { chiamato = bleFischio(130); fischio = chiamato ? 3 : 2; }
      telefono = telefonoUso && (chiamato || (!conWifi() && (wifiMai || !mutoFino || (int32_t)(millis() - mutoFino) > 0)));      // prima il telefono, il Wi-Fi se manca
      tentativo = 0; continue;
    }
    if (telefono && conWifi() && !provaFuori && !chiamato) { bleSpegni(); telefono = false; tentativo = 0; statoRete = RETE_CERCA; continue; }
    if (telefono) {
      if (provaFuori == 2) { provaFuori = 1; bleSpegni(); tentativo = 0; }
      if (!tentativo) { tentativo = millis(); statoRete = RETE_CERCA; bleDa = tentativo; bleAccendi(); }
      if (conTelefono()) tentativo = millis(); else if (statoRete == RETE_WIFI || millis() - tentativo > 7000) { chiamato = false; bleSpegni(); if (wifiMai && !conWifi()) { voglio = false; continue; } telefono = false; tentativo = 0; statoRete = RETE_CERCA; }
      continue;
    }
    if (provaFuori) { if (mqtt.connected()) mqtt.disconnect(); if (ota) { ArduinoOTA.end(); ota = false; } WiFi.disconnect(true); WiFi.mode(WIFI_OFF); telefono = true; tentativo = 0; continue; }
    if (WiFi.status() != WL_CONNECTED) {
      if (statoRete == RETE_CASA) tcp.stop();
      statoRete = RETE_CERCA;
      if (tentativo && millis() - tentativo < 6000) continue;
      if (ota) { ArduinoOTA.end(); ota = false; }
      if (tentativo) { WiFi.disconnect(true); WiFi.mode(WIFI_OFF); telefono = true; tentativo = 0; continue; }   // una volta casa, una volta il telefono
      tentativo = millis(); WiFi.mode(WIFI_STA); WiFi.setHostname("orologio"); WiFi.setSleep(true); WiFi.begin(WIFI_NOME, WIFI_CHIAVE);
      continue;
    }
    if (statoRete == RETE_CERCA || statoRete == RETE_SPENTA) {
      statoRete = RETE_WIFI; tentativo = 0; Serial.printf("Wi-Fi di casa, %s, %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
      configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");
    }
    if (inCasa()) {
      if (!ota) { ArduinoOTA.setHostname("orologio"); ArduinoOTA.setPassword(OTA_CHIAVE); ArduinoOTA.begin(); ota = true; }
      ArduinoOTA.handle(); conMqtt(); if (lascia) ledLavoro();
      if (!mqtt.connected() && statoRete == RETE_CASA) statoRete = RETE_WIFI;
    }
  }
}
void reteInizia() {
  { Preferences p; p.begin("led", true); ledVerso = p.getBool("verso", true); p.end(); p.begin("rete", true); wifiSempre = p.getBool("wifi", false); wifiMai = p.getBool("mai", false); telefonoUso = p.getBool("tel", TELEFONO); p.end(); }
  prove = xQueueCreate(512, 1); coda = xQueueCreate(12, sizeof(Comando*)); arrivi = xQueueCreate(12, sizeof(InArrivo*)); chiuso = xSemaphoreCreateMutex();
  WiFi.persistent(false);
  mqtt.setServer(MQTT_IP, 1883); mqtt.setBufferSize(4096); mqtt.setCallback(ricevi); mqtt.setKeepAlive(60); mqtt.setSocketTimeout(4);
  sntp_set_time_sync_notification_cb([](timeval*) { oraPresa = true; });
  ArduinoOTA.onStart([] { aggiorna = true; delay(150); WiFi.setSleep(false); mqtt.disconnect(); schermo.fillScreen(0); luminosita(.5f); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("aggiornamento interrotto: errore %d, %s\n", e, Update.errorString()); WiFi.setSleep(true); aggiorna = false; });
  ArduinoOTA.onProgress([](unsigned a, unsigned b) { static int u = -1; int q = a * 100ULL / b; if (q != u) { u = q; schermo.fillRect(20, 116, q * 2, 8, 0x07FF); } resta(); });
  xTaskCreatePinnedToCore(lavoro, "rete", 12288, nullptr, 2, nullptr, 0);
}
bool cronoRete() { if (!oraPresa) return false; oraPresa = false; rtcDaOra(); return true; }
void reteVoglio(bool s) { voglio = s; }
void svegliaRete() { subito = true; }
void wifiServe() { wifiFino = millis() + 4000; }
void wifiSempreScrivi(bool v) { wifiSempre = v; Preferences p; p.begin("rete"); p.putBool("wifi", v); p.end(); }
void telefonoUsoScrivi(bool v) { telefonoUso = v; mutoFino = 0; Preferences p; p.begin("rete"); p.putBool("tel", v); p.end(); }
void wifiMaiScrivi(bool v) { wifiMai = v; Preferences p; p.begin("rete"); p.putBool("mai", v); p.end(); }
bool reteServe() { return uxQueueMessagesWaiting(coda) || (wifiFino && (int32_t)(wifiFino - millis()) > 0) || lascia; }
void fischioSentito() { chiamato = true; fischio = 3; }
void fischioChiedi() { if (fischio != 1) fischio = 1; }
int fischioEsito() { return fischio == 1 ? 0 : fischio - 1; }
bool comando(const String& c, const String& id, const String& v) {
  JsonDocument j; j["c"] = c; if (id.length()) j["id"] = id; if (v.length()) j["v"] = v;
  auto* s = new Comando{"", millis()}; serializeJson(j, s->s);
  if (xQueueSend(coda, &s, 0) != pdTRUE) { delete s; return false; }
  if (!reteCollegata()) brindisi("Lo mando appena c'è rete");
  return true;
}
// ---- striscia della cucina: chi disegna ragiona da sinistra a destra, qui si passa al verso dei LED
bool ledVerso = true; static uint8_t* daLasciare = nullptr; volatile bool ledMuta = false;   // la striscia non ha risposto
void ledVersoScrivi(bool v) { ledVerso = v; Preferences p; p.begin("led"); p.putBool("verso", v); p.end(); }
static inline int ledIndice(int i, int n) { return ledVerso ? n - 1 - i : i; }
void ledLascia(const uint8_t* d, int n, int peso) {
  if (lascia || !inCasa()) return; if (!daLasciare) daLasciare = (uint8_t*)malloc(LED_CUCINA * 3); if (!daLasciare) return;
  for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) daLasciare[ledIndice(i, n) * 3 + k] = d[i * 3 + k] * peso / 100; lascia = 1;
}
void ledSpegni() { if (inCasa()) lascia = 2; }
static bool ledChiedi(const String& j) { HTTPClient h; h.setConnectTimeout(2500); h.setTimeout(6000); if (!h.begin("http://" LED_IP "/json/state")) return false; h.addHeader("Content-Type", "application/json"); int r = h.POST(j); h.end(); return r == 200; }
static void ledLavoro() {                                     // nel compito della rete: a pezzi di 60, la scheda della striscia ha poca memoria
  bool ok = true; if (lascia == 2) ok = ledChiedi("{\"on\":false}");
  else for (int a = 0; a < LED_CUCINA && ok; a += 60) { String j; j.reserve(640); j = "{\"on\":true,\"bri\":255,\"tt\":0,\"live\":false,\"seg\":{\"id\":0,\"i\":[" + String(a); char c[10]; for (int i = a; i < min(a + 60, LED_CUCINA); i++) { snprintf(c, sizeof c, ",\"%02X%02X%02X\"", daLasciare[i * 3], daLasciare[i * 3 + 1], daLasciare[i * 3 + 2]); j += c; } j += "]}}"; ok = ledChiedi(j) || ledChiedi(j); }
  if (ok && lascia == 1) comando("pittura"); if (!ok) ledMuta = true; lascia = 0;
}
void ledDiretti(const uint8_t* d, int n) {
  if (!inCasa()) return;
  static uint8_t b[2 + LED_CUCINA * 3]; b[0] = 2; b[1] = 2;       // WLED "DRGB": dopo 2 secondi senza dati torna com'era
  n = min(n, LED_CUCINA); for (int i = 0; i < n; i++) memcpy(b + 2 + ledIndice(i, n) * 3, d + i * 3, 3);
  udp.beginPacket(LED_IP, 21324); udp.write(b, 2 + n * 3); udp.endPacket();
}
String reteDettagli() {
  static const char* n[] = {"Spenta", "Cerco…", "La casa non risponde", "Collegato a casa", "Collegato dal telefono"};
  String s = n[statoRete]; if (WiFi.status() == WL_CONNECTED) s += "\n" + WiFi.SSID() + "\n" + WiFi.localIP().toString() + "\n" + String(WiFi.RSSI()) + " dBm"; else if (statoRete == RETE_PONTE) s += "\nBluetooth " + String(bleSegnale()) + " dBm"; return s;
}
