// Copia questo file, chiama la copia segreti.h e metti i tuoi dati. segreti.h resta sul tuo computer: git lo ignora.
#pragma once
// ---- chi sei: compare sui quadranti
#define NOME "Mario"
#define COGNOME "Rossi"
#define NOME2 ""                     // una seconda persona che usa lo stesso orologio per correre, per esempio "Giulia"; "" se lo usi solo tu
#define AUTO "Auto"                 // nome del gruppo di quadranti e dell'app dell'auto
#define BOT "Ambrogio"              // nome dell'assistente a cui fai le domande
// ---- il Wi-Fi di casa, solo a 2,4 GHz
#define WIFI_NOME "nome-del-wifi"
#define WIFI_CHIAVE "password-del-wifi"
// ---- il broker MQTT di Home Assistant (componente aggiuntivo Mosquitto)
#define MQTT_IP "192.168.1.10"
#define MQTT_UTENTE "utente-mqtt"
#define MQTT_CHIAVE "password-mqtt"
// ---- password degli aggiornamenti senza cavo: inventane una
#define OTA_CHIAVE "scegline-una-lunga"
// ---- striscia LED con WLED, per Pittore LED e Pong. Se non ce l'hai lascia com'è
#define LED_IP "192.168.1.20"
#define LED_CUCINA 379              // quanti LED ha
// ---- passaggio dal telefono via Bluetooth: serve un'app scritta apposta (vedi docs/telefono.md). Senza, lascia false
#define TELEFONO false
#define BLE_CHIAVE 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0      // 16 byte a caso, gli stessi nell'app
