#include <ESP8266WiFi.h>
#include <PubSubClient.h>

// Konstanta pin
#define RELAY_PIN D1
#define LDR_PIN D2

// Data Wi-Fi
const char* ssid = "Queen Bee";
const char* password = "mikroiot";

// Data MQTT
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;
const char* mqtt_topic = "TUBES_IOT";
const char* mqtt_username = "mikroiot";
const char* mqtt_password = "anakpintar";

// Objek Wi-Fi dan MQTT
WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Mode kontrol
bool isManualMode = false;
bool lastRelayState = false;
int lastLdrStatus = -1;

void setupWiFi() {
  Serial.print("Menghubungkan ke Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Terhubung");
  Serial.print("Alamat IP: ");
  Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);
    Serial.print("Menghubungkan ke MQTT... ");
    if (mqttClient.connect(clientId.c_str(), mqtt_username, mqtt_password)) {
      Serial.println("Terhubung!");
      mqttClient.subscribe(mqtt_topic);
      mqttClient.publish(mqtt_topic, "ESP8266 Online (Mode: AUTO)");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(mqttClient.state());
      Serial.println(". Coba lagi dalam 5 detik.");
      delay(5000);
    }
  }
}

void kirimStatus(const char* pesan) {
  mqttClient.publish(mqtt_topic, pesan);
  Serial.println(pesan);
}

void kontrolRelay(bool nyala) {
  digitalWrite(RELAY_PIN, nyala ? LOW : HIGH);
  lastRelayState = nyala;
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();

  Serial.print("MQTT -> ");
  Serial.println(msg);

  if (msg == "MANUAL") {
    isManualMode = true;
    kirimStatus("Mode Manual Aktif");
  } else if (msg == "AUTO") {
    isManualMode = false;
    kirimStatus("Mode Otomatis Aktif");
  } else if (isManualMode) {
    if (msg == "OFF") {
      kontrolRelay(true);
      kirimStatus("Relay OFF (Manual)");
    } else if (msg == "ON") {
      kontrolRelay(false);
      kirimStatus("Relay ON (Manual)");
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  kontrolRelay(false);  // nyalakan relay saat awal

  setupWiFi();

  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (!isManualMode) {
    int ldrStatus = digitalRead(LDR_PIN);
    if (ldrStatus != lastLdrStatus) {
      lastLdrStatus = ldrStatus;
      if (ldrStatus == LOW) {
        kontrolRelay(true);
        kirimStatus("AUTO: Terang - Lampu OFF");
      } else {
        kontrolRelay(false);
        kirimStatus("AUTO: Gelap - Lampu ON");
      }
    }
  }

  delay(300);
}
