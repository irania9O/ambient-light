#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>

// WiFi credentials
const char* ssid = "LED-CONTROL";

IPAddress apIP(192, 168, 4, 1);
WebServer server(80);

// NeoPixel configuration
#define LED_BUILTIN 2
#define LED_PIN 18
#define NUM_LEDS 60

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Current color state
int currentRed = 139;
int currentGreen = 0;
int currentBlue = 0;
int brightness = 20;

// -------------------- Helper Functions -------------------- //
void applyColor(int r, int g, int b) {
  strip.fill(strip.Color(r, g, b));
  strip.show();
  currentRed = r;
  currentGreen = g;
  currentBlue = b;
  Serial.printf("Color set to RGB(%d, %d, %d)\n", r, g, b);
}

void showSequence(JsonArray sequence) {
  int index = 0;
  for (JsonArray color : sequence) {
    if (index >= NUM_LEDS) break;
    int r = color[0];
    int g = color[1];
    int b = color[2];
    strip.setPixelColor(index, strip.Color(r, g, b));
    strip.show();
    // delay(500); // delay for animation
    index++;
  }
  Serial.println("Sequence applied successfully.");
}

// -------------------- Common JSON Helper -------------------- //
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

// -------------------- Route Handlers -------------------- //

void handleSetBrightness() {
  JsonDocument doc;
  if (!parseJsonBody(doc)) return;

  int new_brightness = doc["brightness"];
  if (new_brightness < 0 || new_brightness > 100) {
    server.send(400, "application/json", "{\"error\":\"Brightness should be between 0 and 100\"}");
    return;
  }

  brightness = new_brightness;
  strip.setBrightness(brightness);
  strip.show();

  JsonDocument res;
  res["status"] = "ok";
  res["brightness"] = brightness;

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

  int r = doc["red"] | currentRed;
  int g = doc["green"] | currentGreen;
  int b = doc["blue"] | currentBlue;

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

// -------------------- Setup & Loop -------------------- //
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

  strip.begin();
  strip.setBrightness(brightness);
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

void loop() {
  server.handleClient();
}