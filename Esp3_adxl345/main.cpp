#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_ADXL345_U.h>

// WiFi credentials — fill these in
const char* ssid     = "Innomayi_2.4Ghz";
const char* password = "InnoM@yi#2025";

// MQTT broker
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;
const char* device_id   = "esp3_adxl345";

// Topics
const char* topic_x      = "factory/esp3/x";
const char* topic_y      = "factory/esp3/y";
const char* topic_z      = "factory/esp3/z";
const char* topic_status = "factory/esp3/status";

WiFiClient espClient;
PubSubClient client(espClient);
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

// Connect to WiFi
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

// Connect to MQTT broker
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

  // Init ADXL345
  if (!accel.begin()) {
    Serial.println("No ADXL345 detected — check wiring");
    while (1);
  }
  accel.setRange(ADXL345_RANGE_16_G);
  Serial.println("ADXL345 ready");

  setup_wifi();

  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  // Maintain MQTT connection
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Read ADXL345
  sensors_event_t event;
  accel.getEvent(&event);

  float x = event.acceleration.x;
  float y = event.acceleration.y;
  float z = event.acceleration.z;

  // Print to serial
  Serial.print("X: "); Serial.print(x);
  Serial.print("  Y: "); Serial.print(y);
  Serial.print("  Z: "); Serial.print(z);
  Serial.println(" m/s²");

  // Publish to MQTT
  client.publish(topic_x, String(x, 2).c_str());
  client.publish(topic_y, String(y, 2).c_str());
  client.publish(topic_z, String(z, 2).c_str());

  delay(2000);
}