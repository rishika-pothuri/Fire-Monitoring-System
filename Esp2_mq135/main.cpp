#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// WiFi credentials — fill these in
const char* ssid     = "Innomayi_2.4Ghz";
const char* password = "InnoM@yi#2025";

// MQTT broker
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;
const char* device_id   = "esp2_mq135";

// Topics
const char* topic_air    = "factory/esp2/airquality";
const char* topic_status = "factory/esp2/status";

// Pins
#define MQ135_AO 34
#define MQ135_DO 4

WiFiClient espClient;
PubSubClient client(espClient);

void setup_wifi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT broker...");

    if (client.connect(device_id, NULL, NULL,
                       topic_status, 0, true, "offline")) {
      Serial.println("connected");
      client.publish(topic_status, "online", true);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" — retrying in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(MQ135_DO, INPUT);

  Serial.println("MQ135 warming up — wait 30 seconds...");
  delay(30000);
  Serial.println("MQ135 ready");

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  int analogVal  = analogRead(MQ135_AO);
  int digitalVal = digitalRead(MQ135_DO);

  // Map raw analog to 0-100 air quality index
  int airQuality = map(analogVal, 0, 4095, 0, 100);

  Serial.print("Raw: ");
  Serial.print(analogVal);
  Serial.print("  Air Quality: ");
  Serial.print(airQuality);
  Serial.print("%  Status: ");
  Serial.println(digitalVal == HIGH ? "ALERT" : "clear");

  client.publish(topic_air, String(airQuality).c_str());
  client.publish(topic_status, digitalVal == HIGH ? "ALERT" : "clear", true);

  delay(2000);
}