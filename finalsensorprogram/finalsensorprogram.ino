#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include "MAX30100_PulseOximeter.h"
#include <Adafruit_SSD1306.h>
#include <Adafruit_MLX90614.h>

#define I2C_SDA 21
#define I2C_SCL 22
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define REPORTING_PERIOD_MS 1000

// WiFi credentials
const char* ssid = "Rohit";  // Enter SSID here
const char* password = "8777298830";  // Enter Password here

// I2C Addresses of the sensors
uint8_t max30100_address = 0x57;
uint8_t mlx90614_address = 0x5A;

// Initialize sensors and display
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
PulseOximeter pox;
WebServer server(80);

// BPM and SpO2 variables
float BPM, SpO2;
uint32_t tsLastReport = 0;

// Callback function for beat detection
void onBeatDetected() {
  Serial.println("Beat Detected!");
}

void setup() {
  Serial.begin(115200);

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

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (1);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  server.handleClient();
  pox.update();
  BPM = pox.getHeartRate();
  SpO2 = pox.getSpO2();

  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    // Periodic reporting of readings
    float temp = mlx.readObjectTempC();

    // Display values on the OLED
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextSize(2);
    display.print("BPM: ");
    display.println(BPM);
    display.print("SpO2: ");
    display.print(SpO2);
    display.println("%");
    display.print("Temp: ");
    display.print(temp);
    display.println("C");
    display.display();

    // Log values to serial
    Serial.print("BPM: ");
    Serial.println(BPM);
    Serial.print("SpO2: ");
    Serial.print(SpO2);
    Serial.println("%");
    Serial.print("Temperature: ");
    Serial.print(temp);
    Serial.println(" *C");

    tsLastReport = millis();
  }
}

void handle_OnConnect() {
  float temp = mlx.readObjectTempC();
  String html = SendHTML(BPM, SpO2, temp);
  server.send(200, "text/html", html);
}

void handle_NotFound() {
  server.send(404, "text/plain", "Not found");
}

String SendHTML(float BPM, float SpO2, float temp) {
  String html = "<!DOCTYPE html>";
  html += "<html>";
  html += "<head>";
  html += "<title>Pulse Oximeter ESP32 WebServer</title>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f4f4f4; color: #333; }";
  html += "h1 { text-align: center; }";
  html += ".sensor { font-size: 2rem; margin: 20px; }";
  html += "</style>";
  html += "</head>";
  html += "<body>";
  html += "<h1>Sensor Readings</h1>";
  html += "<div class='sensor'>Heart Rate: " + String(BPM) + " BPM</div>";
  html += "<div class='sensor'>SpO2: " + String(SpO2) + "%</div>";
  html += "<div class='sensor'>Body Temperature: " + String(temp) + " °C</div>";
  html += "</body>";
  html += "</html>";
  return html;
}
