
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include <PubSubClient.h>

#define LED_BUILTIN 2
#define LED_PIN 18
#define NUM_LEDS 60

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

int currentRed = 0;
int currentGreen = 130;
int currentBlue = 0;
int brightness = 20;

// ---------- MQTT ---------- //
const char* mqtt_server = "broker.mqtt.cool";
const int   mqtt_port   = 1883;

WiFiClient espClient;
PubSubClient mqtt(espClient);

// ---------- LED Helper ---------- //
void applyColor(int r, int g, int b) {
  strip.fill(strip.Color(r, g, b));
  strip.show();
  currentRed = r;
  currentGreen = g;
  currentBlue = b;
  Serial.printf("Color set to RGB(%d,%d,%d)\n", r, g, b);
}

void showSequence(JsonArray sequence) {
  int index = 0;
  float brightness = 0.8; // 80% brightness

  for (JsonArray color : sequence) {
    if (index >= NUM_LEDS) break;

    int r = (int)(color[0].as<int>() * brightness);
    int g = (int)(color[1].as<int>() * brightness);
    int b = (int)(color[2].as<int>() * brightness);

    strip.setPixelColor(index, strip.Color(r, g, b));
    index++;
  }
  strip.show();
}

// ---------- MQTT Callback ---------- //

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("MQTT <- ");
  Serial.println(topic);

  String body;
  for (int i = 0; i < length; i++) body += (char)payload[i];

  // Serial.println(body);

  // JSON parse
  StaticJsonDocument<1024> doc;
  DeserializationError err = deserializeJson(doc, body);

  if (err) {
    Serial.print("JSON parse failed: ");
    Serial.println(err.c_str());
    return;
  }

  JsonArray sequence = doc.as<JsonArray>();

  showSequence(sequence);
}

// ---------- MQTT Connect ---------- //
void connectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT... ");

    pinMode(LED_BUILTIN, OUTPUT);
    for (int i = 0; i < 3; i++) {
      digitalWrite(LED_BUILTIN, HIGH); delay(300);
      digitalWrite(LED_BUILTIN, LOW);  delay(300);
    }

    String clientId = "esp32-" + String(random(0xFFFF), HEX);

    if (mqtt.connect(clientId.c_str())) {
      Serial.println("connected ✔");

      // اعلام آنلاین شدن
      mqtt.publish("esp32/status", "online");

      // دریافت فرمان رنگ
      mqtt.subscribe("esp32/color", 0);
    } else {
      Serial.print("failed rc=");
      Serial.print(mqtt.state());
      Serial.println(" retrying in 3s...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  

  pinMode(LED_BUILTIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_BUILTIN, HIGH); delay(300);
    digitalWrite(LED_BUILTIN, LOW);  delay(300);
  }

  // -------- WiFi via WiFiManager --------
  WiFiManager wm;
  // wm.resetSettings();

  bool res = wm.autoConnect("ESP32_Config");

  if (!res) {
    Serial.println("❌ اتصال برقرار نشد");
  } else {
    Serial.println("✅ WiFi OK");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  }

  // -------- LEDs --------
  strip.begin();
  strip.setBrightness(brightness);
  applyColor(currentRed, currentGreen, currentBlue);
  Serial.print("def buffer size: ");
  Serial.println(mqtt.getBufferSize());

  // -------- MQTT --------
  mqtt.setServer(mqtt_server, mqtt_port);
  mqtt.setBufferSize(1024);
  mqtt.setCallback(mqttCallback);

  connectMQTT();
}

void loop() {
  if (!mqtt.connected())
    connectMQTT();

  mqtt.loop();
}
