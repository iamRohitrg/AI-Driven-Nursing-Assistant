#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include "MAX30100_PulseOximeter.h"
#include <Adafruit_MLX90614.h>

#define I2C_SDA 21
#define I2C_SCL 22
#define REPORTING_PERIOD_MS 1000

// WiFi credentials
const char* ssid = "Rohit";  // Enter SSID here
const char* password = "8777298830";  // Enter Password here

// I2C Addresses of the sensors
uint8_t max30100_address = 0x57;
uint8_t mlx90614_address = 0x5A;

float BPM, SpO2;
uint32_t tsLastReport = 0;

Adafruit_MLX90614 mlx = Adafruit_MLX90614();
PulseOximeter pox;

WebServer server(80);

// Callback function for beat detection
void onBeatDetected() {
  Serial.println("Beat Detected!");
}

void setup() {
  Serial.begin(115200);
  pinMode(19, OUTPUT);

  // Initialize WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("WiFi connected..!");
  Serial.print("Got IP: "); Serial.println(WiFi.localIP());

  // Initialize Web Server
  server.on("/", handle_OnConnect);
  server.onNotFound(handle_NotFound);
  server.begin();
  Serial.println("HTTP server started");

  // Initialize MLX90614 sensor
  if (!mlx.begin()) {
    Serial.println("Failed to initialize MLX90614 sensor!");
    while (1);
  }
  Serial.println("MLX90614 initialized successfully.");

  // Initialize MAX30100 sensor
  if (!pox.begin()) {
    Serial.println("Failed to initialize MAX30100 sensor!");
    while (1);
  }
  Serial.println("MAX30100 initialized successfully.");
  pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);
}

void loop() {
  server.handleClient();
  pox.update();
  BPM = pox.getHeartRate();
  SpO2 = pox.getSpO2();

  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    // Periodic reporting of readings
    Serial.print("BPM: ");
    Serial.println(BPM);
    Serial.print("SpO2: ");
    Serial.print(SpO2);
    Serial.println("%");
    Serial.print("Body Temperature: ");
    Serial.print(mlx.readObjectTempC());
    Serial.println(" *C");

    tsLastReport = millis();
  }
}

void handle_OnConnect() {
  server.send(200, "text/html", SendHTML(BPM, SpO2));
}

void handle_NotFound() {
  server.send(404, "text/plain", "Not found");
}

String SendHTML(float BPM, float SpO2) {
  String ptr = "<!DOCTYPE html>";
  ptr += "<html>";
  ptr += "<head>";
  ptr += "<title>Pulse Oximeter ESP32 WebServer</title>";
  ptr += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  ptr += "<style>";
  ptr += "body { font-family: Arial, sans-serif; background-color: #f4f4f4; color: #333; }";
  ptr += "h1 { text-align: center; }";
  ptr += ".sensor { font-size: 2rem; margin: 20px; }";
  ptr += "</style>";
  ptr += "</head>";
  ptr += "<body>";
  ptr += "<h1>Sensor Readings</h1>";
  ptr += "<div class='sensor'>Heart Rate: " + String(BPM) + " BPM</div>";
  ptr += "<div class='sensor'>SpO2: " + String(SpO2) + "%</div>";
  ptr += "<div class='sensor'>Body Temperature: " + String(mlx.readObjectTempC()) + " °C</div>";
  ptr += "</body>";
  ptr += "</html>";
  return ptr;
}
