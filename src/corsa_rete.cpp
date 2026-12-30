// Chi corre: pagina sul telefono (l'orologio apre una sua rete, con password nuova ogni volta) e invio delle corse a casa. Mentre si corre la radio è sempre spenta.
#include "corsa.h"
#include "hw.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <esp_sntp.h>
#include <Preferences.h>

// ---------------------------------------------------------------- telefono
static WebServer* web = nullptr; static DNSServer* dns = nullptr; String telefonoRete, telefonoChiave;
extern const char pagina[] asm("_binary_dati_corsa_html_start");
int telefoni() { return web ? WiFi.softAPgetStationNum() : 0; }
static void dati() {
  JsonDocument j; j["nome"] = NOME2; j["uscite"] = 27; j["max"] = MAX_SESSIONI; j["maxf"] = MAX_FASI;
  JsonObject i = j["imp"].to<JsonObject>(); i["tema"] = ic.tema; i["luce"] = ic.luce; i["vol"] = ic.vol; i["vibra"] = ic.vibra; i["sempre"] = ic.sempre; i["autoPausa"] = ic.autoPausa; i["meta"] = ic.meta; i["acqua"] = ic.acqua; i["altezza"] = ic.altezza; i["cad"] = ic.cad; i["piano"] = ic.piano;
  JsonArray s = j["sess"].to<JsonArray>(); for (int k = 0; k < nSess; k++) { JsonObject o = s.add<JsonObject>(); o["nome"] = sess[k].nome; o["giri"] = sess[k].giri; o["ris"] = sess[k].riscalda; o["def"] = sess[k].defatica; JsonArray f = o["fasi"].to<JsonArray>(); for (int q = 0; q < sess[k].n; q++) { JsonArray x = f.add<JsonArray>(); x.add(sess[k].f[q].tipo); x.add(sess[k].f[q].sec); } }
  JsonArray c = j["corse"].to<JsonArray>(); for (int k = nCorse - 1; k >= 0; k--) { JsonArray x = c.add<JsonArray>(); x.add(corse[k].quando); x.add(corse[k].nome); x.add(corse[k].sec); x.add(corse[k].metri); x.add(corse[k].passi); x.add(corse[k].cad); }
  String r; serializeJson(j, r); web->sendHeader("Cache-Control", "no-store"); web->send(200, "application/json", r);
}
static void salva() {                                    // tutto quello che arriva si ricontrolla: la pagina è sul telefono, i limiti sono qui
  JsonDocument j; if (deserializeJson(j, web->arg("plain")) || !j["sess"].is<JsonArray>() || !j["imp"].is<JsonObject>()) { web->send(400, "text/plain", "dati non validi"); return; }
  JsonVariantConst i = j["imp"]; ic.tema = constrain(i["tema"] | 0, 0, 2); ic.luce = constrain(i["luce"] | 3, 1, 5); ic.vol = constrain(i["vol"] | 7, 0, 10); ic.vibra = i["vibra"] | true; ic.sempre = i["sempre"] | true; ic.autoPausa = i["autoPausa"] | false; ic.meta = constrain(i["meta"] | 3, 2, 7); ic.acqua = constrain(i["acqua"] | 0, 0, 60); ic.cad = constrain(i["cad"] | 165, 120, 210); ic.piano = constrain(i["piano"] | 0, 0, 26);
  int h = constrain(i["altezza"] | 165, 120, 210); if (h != ic.altezza) { ic.altezza = h; ic.passoCorsa = ic.passoCammino = 0; }
  nSess = 0; for (JsonVariantConst o : j["sess"].as<JsonArrayConst>()) { if (nSess == MAX_SESSIONI) break; Sessione s = {}; const char* n = o["nome"] | "Sessione"; int k = min<int>(strlen(n), sizeof s.nome - 1); while (k > 0 && (n[k] & 0xC0) == 0x80) k--; memcpy(s.nome, n, k); for (char* q = s.nome; *q; q++) if (*q > 0 && *q < 32) *q = ' '; if (!s.nome[0]) strcpy(s.nome, "Sessione");
    s.giri = constrain(o["giri"] | 1, 1, 30); s.riscalda = constrain(o["ris"] | 0, 0, 3600); s.defatica = constrain(o["def"] | 0, 0, 3600);
    for (JsonVariantConst f : o["fasi"].as<JsonArrayConst>()) if (s.n < MAX_FASI) s.f[s.n++] = {uint8_t(constrain(f[0] | 0, 0, 3)), 0, uint16_t(constrain(f[1] | 60, 5, 7200))}; if (s.n) sess[nSess++] = s; }
  sessSalva(); icSalva(); dati();
}
void telefonoApre() {
  if (web) return; char p[9]; for (int i = 0; i < 8; i++) p[i] = "abcdefghkmnpqrstuvwxyz23456789"[esp_random() % 30]; p[8] = 0; telefonoChiave = p; telefonoRete = "Orologio di " NOME2;
  setCpuFrequencyMhz(240); WiFi.persistent(false); WiFi.mode(WIFI_AP); WiFi.softAP(telefonoRete.c_str(), p, 6, 0, 2); WiFi.setSleep(false); delay(100);
  dns = new DNSServer; dns->start(53, "*", WiFi.softAPIP()); web = new WebServer(80);
  web->on("/", [] { web->sendHeader("Cache-Control", "no-store"); web->send_P(200, "text/html; charset=utf-8", pagina); });
  web->on("/dati", HTTP_GET, dati); web->on("/dati", HTTP_POST, salva);
  web->on("/km", HTTP_POST, [] { uint32_t q = strtoul(web->arg("quando").c_str(), nullptr, 10); for (int i = 0; i < nCorse; i++) if (corse[i].quando == q) kmCorreggi(i, web->arg("km").toFloat()); dati(); });
  web->on("/corse.csv", [] { String s = "quando;allenamento;secondi;metri stimati;passi;passi al minuto\n"; for (int i = 0; i < nCorse; i++) { char b[120]; time_t t = corse[i].quando; struct tm m; localtime_r(&t, &m); strftime(b, 24, "%Y-%m-%d %H:%M", &m); s += String(b) + ";" + corse[i].nome + ";" + corse[i].sec + ";" + corse[i].metri + ";" + corse[i].passi + ";" + corse[i].cad + "\n"; } web->sendHeader("Content-Disposition", "attachment; filename=corse.csv"); web->send(200, "text/csv; charset=utf-8", s); });
  web->onNotFound([] { web->sendHeader("Location", "http://192.168.4.1/"); web->send(302, "text/plain", ""); });      // qualunque indirizzo porta qui: il telefono apre la pagina da solo
  web->begin();
}
void telefonoPasso() { if (web) { dns->processNextRequest(); web->handleClient(); } }
void telefonoChiude() { if (!web) return; web->stop(); dns->stop(); delete web; delete dns; web = nullptr; dns = nullptr; WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); }

// ---------------------------------------------------------------- casa
bool corseDaInviare() { corsaCarica(); return ic.inviate != ic.totCorse; }
void corseArrivate(uint32_t n) { corsaCarica(); if (n == ic.totCorse) { ic.inviate = n; icSalva(); } }
static void lungo(PubSubClient& m, const char* t, const String& s) { if (!m.beginPublish(t, s.length(), true)) return; for (size_t i = 0; i < s.length(); i += 512) m.write((const uint8_t*)s.c_str() + i, min<size_t>(512, s.length() - i)); m.endPublish(); }
void corsePubblica(PubSubClient& m) {                    // messaggi che restano sul broker: Home Assistant li ritrova anche dopo un riavvio
  corsaCarica(); String chi = NOME2; chi.toLowerCase(); const String base = "orologio/corse/" + chi;
  auto a = [&](const char* id, const char* nome, const char* extra) { char t[96]; snprintf(t, sizeof t, "homeassistant/sensor/corse_%s/%s/config", chi.c_str(), id);
    lungo(m, t, String("{\"name\":\"") + nome + "\",\"unique_id\":\"corse_" + chi + "_" + id + "\",\"default_entity_id\":\"sensor.corse_" + chi + "_" + id + "\",\"state_topic\":\"" + base + "\",\"value_template\":\"{{ value_json." + id + " }}\"," + extra + ",\"device\":{\"identifiers\":[\"corse_" + chi + "\"],\"name\":\"Corse di " NOME2 "\",\"manufacturer\":\"LilyGO, firmware di casa\",\"model\":\"T-Watch 2020 V1\"}}"); };
  a("km_totali", "Chilometri totali", "\"unit_of_measurement\":\"km\",\"device_class\":\"distance\",\"state_class\":\"total\",\"icon\":\"mdi:map-marker-distance\"");
  a("uscite_totali", "Uscite totali", "\"state_class\":\"total\",\"icon\":\"mdi:run-fast\"");
  a("ultima", "Ultima corsa", ("\"device_class\":\"timestamp\",\"icon\":\"mdi:run\",\"json_attributes_topic\":\"" + base + "/elenco\"").c_str());
  a("ultima_km", "Distanza ultima corsa", "\"unit_of_measurement\":\"km\",\"device_class\":\"distance\",\"state_class\":\"measurement\"");
  a("ultima_minuti", "Durata ultima corsa", "\"unit_of_measurement\":\"min\",\"device_class\":\"duration\",\"state_class\":\"measurement\"");
  a("ultima_cadenza", "Cadenza ultima corsa", "\"unit_of_measurement\":\"passi/min\",\"icon\":\"mdi:metronome\",\"state_class\":\"measurement\"");
  JsonDocument e; e["meta_settimana"] = ic.meta; e["piano"] = ic.piano; JsonArray l = e["corse"].to<JsonArray>(); for (int i = 0; i < nCorse; i++) { JsonArray x = l.add<JsonArray>(); auto& c = corse[i]; x.add(c.quando); x.add(c.nome); x.add(c.sec); x.add(c.metri); x.add(c.passi); x.add(c.cad); x.add(c.secCorsa); x.add((int)c.modo); }
  String s; serializeJson(e, s); lungo(m, (base + "/elenco").c_str(), s);
  if (nCorse) { auto& c = corse[nCorse - 1]; char b[40]; time_t t = c.quando; struct tm u; gmtime_r(&t, &u); strftime(b, sizeof b, "%Y-%m-%dT%H:%M:%S+00:00", &u);
    JsonDocument j; j["km_totali"] = roundf(ic.totMetri / 10.0f) / 100; j["uscite_totali"] = ic.totCorse; j["ultima"] = b; j["ultima_km"] = roundf(c.metri / 10.0f) / 100; j["ultima_minuti"] = roundf(c.sec / 6.0f) / 10; j["ultima_cadenza"] = c.cad; s = ""; serializeJson(j, s); lungo(m, base.c_str(), s); }
  m.publish(CORSE_OK, ("{\"n\":" + String(ic.totCorse) + "}").c_str());      // torna indietro dal broker solo se tutto il resto è passato
}
int invioCasa(int secondi) {
  if (web || C.viva) return 0; int esito = 0; static volatile bool preso; preso = false;
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setHostname("orologio"); WiFi.begin(WIFI_NOME, WIFI_CHIAVE); uint32_t t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < secondi * 1000UL && !C.viva) delay(50);
  if (WiFi.status() == WL_CONNECTED) {
    esito = 1; sntp_set_time_sync_notification_cb([](timeval*) { preso = true; }); configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");
    WiFiClient tcp; PubSubClient m(tcp); m.setServer(MQTT_IP, 1883); m.setBufferSize(1024); m.setSocketTimeout(4); m.setCallback([](char* a, byte* d, unsigned n) { if (!strcmp(a, CORSE_OK)) { JsonDocument j; if (!deserializeJson(j, d, n)) corseArrivate(j["n"] | 0); } });
    if (m.connect("orologio-corse", MQTT_UTENTE, MQTT_CHIAVE)) { m.subscribe(CORSE_OK); if (corseDaInviare()) corsePubblica(m); t = millis(); while ((corseDaInviare() || !preso) && millis() - t < 4000 && !C.viva) { m.loop(); delay(20); } if (!corseDaInviare()) esito = 2; m.disconnect(); }
    if (preso) rtcDaOra(); esp_sntp_stop();
  }
  WiFi.disconnect(true); WiFi.mode(WIFI_OFF); return esito;
}
volatile int invioStato = -2;
void invioParte() { if (invioStato == -1 || web) return; invioStato = -1; if (xTaskCreatePinnedToCore([](void*) { invioStato = invioCasa(8); vTaskDelete(nullptr); }, "invio", 8192, nullptr, 2, nullptr, 0) != pdPASS) invioStato = 0; }
