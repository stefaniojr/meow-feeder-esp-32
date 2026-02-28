/*
 * ============================================================================
 *  ESP32 — GATEWAY MQTT (Wi-Fi + MQTT + Serial)
 * ============================================================================
 *
 *  Recebe JSON do Arduino via Serial2 (4800 baud, GPIO16)
 *  e publica no broker MQTT para o Node-RED.
 *
 *  Pinos:
 *    GPIO16 (RX2) — Recebe dados do Arduino (via divisor de tensão)
 *    GPIO17 (TX2) — Não utilizado
 * ============================================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>

// --- Configurações Wi-Fi ---
const char* ssid     = "LAPTOP-JR";
const char* password = "corna431";

// --- Configurações MQTT ---
const char* mqtt_server      = "test.mosquitto.org";
const int   mqtt_port        = 1883;
const char* topico_publicacao = "projeto/faculdade/dosador/dados";

WiFiClient espClient;
PubSubClient client(espClient);

// --- Pinos Serial2 ---
#define RXD2 16
#define TXD2 17

// =============================================
// Conexão Wi-Fi com reconexão automática
// =============================================
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando-se ao Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi conectado com Sucesso!");
  Serial.print("Endereço IP do ESP32: ");
  Serial.println(WiFi.localIP());
}

// =============================================
// Reconexão MQTT
// =============================================
void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conectar ao MQTT...");

    String clientId = "ESP32_Faculdade_";
    clientId += String(random(0, 0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println(" CONECTADO!");
    } else {
      Serial.print(" FALHOU, erro: ");
      Serial.print(client.state());
      Serial.println(" -> Tentando em 5s...");
      delay(5000);
    }
  }
}

// =============================================
// Setup
// =============================================
void setup() {
  Serial.begin(115200);
  Serial2.begin(4800, SERIAL_8N1, RXD2, TXD2);
  Serial2.setTimeout(200);

  Serial.println("======================================");
  Serial.println("  ESP32 GATEWAY MQTT — BARE METAL");
  Serial.println("======================================");

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

// =============================================
// Loop principal
// =============================================
void loop() {
  // Reconecta Wi-Fi se caiu
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi desconectou! Reconectando...");
    WiFi.disconnect();
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println(" Reconectado!");
  }

  // Reconecta MQTT se caiu
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Recebe JSON do Arduino via Serial2
  if (Serial2.available()) {
    String jsonRecebido = Serial2.readStringUntil('\n');
    Serial.println(jsonRecebido);
    jsonRecebido.trim();

    // Só publica se for JSON válido
    if (jsonRecebido.length() > 5 &&
        jsonRecebido.startsWith("{") &&
        jsonRecebido.endsWith("}")) {

      Serial.println("DADO: " + jsonRecebido);

      if (client.publish(topico_publicacao, jsonRecebido.c_str())) {
        Serial.println("MQTT: [OK]");
      } else {
        Serial.println("MQTT: [ERRO]");
      }
    } else {
      Serial.println("DESCARTADO: " + jsonRecebido);
    }
  }
}
