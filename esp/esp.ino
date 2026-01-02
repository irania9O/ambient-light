#include <WiFi.h>
#include <WebServer.h>
#include <FastLED.h>
#include <ArduinoJson.h>

// -------------------- WiFi -------------------- //
const char* ssid = "LED-CONTROL";
IPAddress apIP(192, 168, 4, 1);
WebServer server(80);

// -------------------- LED CONFIG -------------------- //
#define LED_BUILTIN 2
#define LED_PIN 18
#define NUM_LEDS 58
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];

// -------------------- STATE -------------------- //
uint8_t brightness = 20;
uint8_t currentRed = 139;
uint8_t currentGreen = 0;
uint8_t currentBlue = 0;

// -------------------- LED HELPERS -------------------- //
void applyColor(uint8_t r, uint8_t g, uint8_t b) {
  fill_solid(leds, NUM_LEDS, CRGB(r, g, b));
  FastLED.show();

  currentRed = r;
  currentGreen = g;
  currentBlue = b;

  Serial.printf("Color set to RGB(%d, %d, %d)\n", r, g, b);
}

void showSequence(JsonArray sequence) {
  int index = 0;

  for (JsonArray color : sequence) {
    if (index >= NUM_LEDS) break;
2
    leds[index].r = color[0];
    leds[index].g = color[1];
    leds[index].b = color[2];

    index++;
  }

  FastLED.show();
  Serial.println("Sequence applied successfully.");
}

// -------------------- JSON HELPER -------------------- //
bool parseJsonBody(JsonDocument& doc) {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"Missing JSON body\"}");
    return false;
  }

  DeserializationError error = deserializeJson(doc, server.arg("plain"));
  if (error) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return false;
  }
  return true;
}

// -------------------- ROUTES -------------------- //
void handleSetBrightness() {
  JsonDocument doc;
  if (!parseJsonBody(doc)) return;

  int new_brightness = doc["brightness"];
  if (new_brightness < 0 || new_brightness > 100) {
    server.send(400, "application/json", "{\"error\":\"Brightness should be between 0 and 100\"}");
    return;
  }

  brightness = map(new_brightness, 0, 100, 0, 255);
  FastLED.setBrightness(brightness);
  FastLED.show();

  JsonDocument res;
  res["status"] = "ok";
  res["brightness"] = new_brightness;

  String response;
  serializeJson(res, response);
  server.send(200, "application/json", response);
}

void handleReady() {
  JsonDocument doc;
  doc["status"] = "ready";
  doc["brightness"] = brightness;

  String response;
  serializeJson(doc, response);
  server.send(200, "application/json", response);
}

void handleSetColor() {
  JsonDocument doc;
  if (!parseJsonBody(doc)) return;

  uint8_t r = doc["red"]   | currentRed;
  uint8_t g = doc["green"] | currentGreen;
  uint8_t b = doc["blue"]  | currentBlue;

  applyColor(r, g, b);

  JsonDocument res;
  res["status"] = "ok";
  res["red"] = r;
  res["green"] = g;
  res["blue"] = b;

  String response;
  serializeJson(res, response);
  server.send(200, "application/json", response);
}

void handleSetSequence() {
  JsonDocument doc;
  if (!parseJsonBody(doc)) return;

  if (!doc.containsKey("sequence")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'sequence' key\"}");
    return;
  }

  JsonArray sequence = doc["sequence"].as<JsonArray>();
  showSequence(sequence);

  server.send(200, "application/json", "{\"status\":\"sequence played\"}");
}

// -------------------- SETUP -------------------- //
void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(LED_BUILTIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(300);
    digitalWrite(LED_BUILTIN, LOW);
    delay(300);
  }

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(brightness);
  applyColor(currentRed, currentGreen, currentBlue);

  Serial.println("\nStarting Access Point...");
  WiFi.softAP(ssid);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

  Serial.print("SSID: "); Serial.println(ssid);
  Serial.print("IP: "); Serial.println(apIP);

  server.on("/ready", HTTP_GET, handleReady);
  server.on("/setcolor", HTTP_POST, handleSetColor);
  server.on("/setbrightness", HTTP_POST, handleSetBrightness);
  server.on("/setsequence", HTTP_POST, handleSetSequence);

  server.begin();
  Serial.println("Web server started.");
}

// -------------------- LOOP -------------------- //
void loop() {
  server.handleClient();
}