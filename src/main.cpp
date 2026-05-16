#include <Arduino.h>
#include <DHT.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ================= Wi-Fi & MQTT =================
const char* ssid        = "Wokwi-GUEST";
const char* password    = "";
const char* mqtt_server = "broker.hivemq.com";

const char* topic_people  = "iot/room1/sahasakorn/people";   // จำนวนคน raw
const char* topic_density = "iot/room1/sahasakorn/density";  // % ของ 50 คน
const char* topic_temp    = "iot/room1/sahasakorn/temp";
const char* topic_hum     = "iot/room1/sahasakorn/hum";
const char* topic_fan     = "iot/room1/sahasakorn/fan_control";

// ================= Pins =================
#define TRIG_PIN    5
#define ECHO_PIN    18
#define DHT_PIN     4
#define DHT_TYPE    DHT22
#define FAN_LED_PIN 2

// ================= Config =================
const float          DETECT_DISTANCE  = 150.0;  // cm — ขยายเป็น 150cm
const unsigned long  PRESENCE_MS      = 1500;   // อยู่นาน >= 1.5s = 1 คนเข้า
const unsigned long  COOLDOWN_MS      = 2000;   // หลังนับแล้ว รอ 2s ก่อนนับอีก
const unsigned long  PUBLISH_INTERVAL = 5000;   // ส่ง MQTT ทุก 5s
const int            MAX_PEOPLE       = 50;     // ห้องจุได้สูงสุด 50 คน

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient client(espClient);

// ---- State ----
int           peopleCount    = 0;
bool          personInZone   = false;
unsigned long zoneEnterTime  = 0;
unsigned long lastCountedAt  = 0;   // cooldown timer
unsigned long previousPublish = 0;

// ================= Helpers =================

float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long dur = pulseIn(ECHO_PIN, HIGH, 30000);
  return (dur == 0) ? 999.0f : dur * 0.034f / 2.0f;
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  if (String(topic) == topic_fan)
    digitalWrite(FAN_LED_PIN, msg == "ON" ? HIGH : LOW);
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("[MQTT] Connecting...");
    String id = "ESP32-" + String(random(0xffff), HEX);
    if (client.connect(id.c_str())) {
      Serial.println(" Connected!");
      client.subscribe(topic_fan);
    } else {
      Serial.printf(" Failed rc=%d, retry 3s\n", client.state());
      delay(3000);
    }
  }
}

// ================= Setup =================
void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN,    OUTPUT);
  pinMode(ECHO_PIN,    INPUT);
  pinMode(FAN_LED_PIN, OUTPUT);
  dht.begin();

  Serial.print("[WiFi] Connecting");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println(" Connected!");

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

// ================= Loop =================
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now  = millis();
  float         dist = getDistance();

  // ---- People counting logic ----
  bool objectDetected = (dist < DETECT_DISTANCE);
  bool cooledDown     = (now - lastCountedAt >= COOLDOWN_MS);

  if (objectDetected) {
    if (!personInZone) {
      // วัตถุเพิ่งเข้าโซน
      personInZone  = true;
      zoneEnterTime = now;
    } else {
      // วัตถุอยู่ในโซนต่อเนื่อง
      unsigned long stayed = now - zoneEnterTime;
      if (stayed >= PRESENCE_MS && cooledDown) {
        // อยู่นานพอ + ผ่าน cooldown → นับ 1 คน
        peopleCount  = min(peopleCount + 1, MAX_PEOPLE);
        lastCountedAt = now;
        // Reset เพื่อรอให้ออกก่อน แล้วค่อยนับใหม่
        personInZone  = false;
        Serial.printf("\r\n[+] People: %2d/50\r\n", peopleCount);
      }
    }
  } else {
    // ไม่มีวัตถุ → reset zone flag
    personInZone = false;
  }

  // ---- Publish every PUBLISH_INTERVAL ----
  if (now - previousPublish >= PUBLISH_INTERVAL) {
    previousPublish = now;

    float temp = dht.readTemperature();
    float hum  = dht.readHumidity();

    if (!isnan(temp) && !isnan(hum)) {
      // density = % ของ MAX_PEOPLE (50 คน)
      float density = ((float)peopleCount / MAX_PEOPLE) * 100.0f;

      client.publish(topic_people,  String(peopleCount).c_str());
      client.publish(topic_density, String((int)density).c_str());
      client.publish(topic_temp,    String(temp, 1).c_str());
      client.publish(topic_hum,     String(hum,  1).c_str());

      // Serial output เป็นบรรทัดเดียวเรียบร้อย
      Serial.printf("[LOG] %5.1fcm|%2dp|%3d%%|%.1fC|%.1f%%\r\n",
                    dist, peopleCount, (int)density, temp, hum);
    } else {
      Serial.println("[WARN] DHT22 read failed");
    }
  }

  delay(100);
}