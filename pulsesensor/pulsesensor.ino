#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"  // Include SpO2 calculation library

MAX30105 particleSensor;

// WiFi credentials
const char* ssid = "Rohit";
const char* password = "8777298830";

// Web server on port 80
WebServer server(80);

// Variables for sensor readings
#define RATE_SIZE 4 // Increase this for more averaging. 4 is good.
byte rates[RATE_SIZE]; // Array of heart rates
byte rateSpot = 0;
long lastBeat = 0; // Time at which the last beat occurred

float beatsPerMinute;
int beatAvg;

uint32_t irBuffer[100]; // IR LED sensor data
uint32_t redBuffer[100]; // Red LED sensor data
int32_t bufferLength = 100; // Data length
int32_t spo2; // SpO2 value
int8_t validSPO2; // Indicator to show if the SpO2 calculation is valid
int32_t heartRate; // Heart rate value
int8_t validHeartRate; // Indicator to show if the heart rate calculation is valid

// Define the handleRoot function here
void handleRoot() {
  String html = "<!DOCTYPE html><html>";
  html += "<head><title>ESP32 MAX30105 Sensor</title>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<style>body { font-family: Arial; text-align: center; margin: 20px; }";
  html += "h1 { color: #333; } .data { font-size: 2em; }</style></head>";
  html += "<body><h1>ESP32 MAX30105 Sensor</h1>";

  // Heart Rate Display
  html += "<p class='data'>Heart Rate: ";
  html += (beatsPerMinute > 0) ? String(beatsPerMinute) + " BPM" : "Invalid";
  html += "</p>";

  // Average Heart Rate Display
  html += "<p class='data'>Avg Heart Rate: ";
  html += (beatAvg > 0) ? String(beatAvg) + " BPM" : "Invalid";
  html += "</p>";

  // SpO2 Display
  html += "<p class='data'>SpO2: ";
  html += (validSPO2 == 1) ? String(spo2) + " %" : "Invalid";
  html += "</p>";

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.begin();

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30105 not found. Please check wiring/power.");
    while (1);
  }

  // Sensor configuration
  particleSensor.setup(); // Configure sensor with default settings
  particleSensor.setPulseAmplitudeRed(0x0A); // Turn Red LED to low to indicate sensor is running
  particleSensor.setPulseAmplitudeGreen(0);  // Turn off Green LED

  // Buffer setup
  bufferLength = 100; // Buffer length for 4 seconds of data at 25 Hz
}

void loop() {
  server.handleClient();

  long irValue = particleSensor.getIR();

  // Calculate heart rate using checkForBeat
  if (checkForBeat(irValue) == true) {
    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0); // Calculate beats per minute
    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute; // Store this reading in the array
      rateSpot %= RATE_SIZE; // Wrap around if necessary

      // Take average of readings
      beatAvg = 0;
      for (byte x = 0; x < RATE_SIZE; x++)
        beatAvg += rates[x];
      beatAvg /= RATE_SIZE;
    }
  }

  // Collect the next 100 samples (4 seconds at 25 Hz)
  for (byte i = 0; i < bufferLength; i++) {
    while (particleSensor.available() == false) { // Do we have new data?
      particleSensor.check(); // Check the sensor for new data
    }

    redBuffer[i] = particleSensor.getRed();
    irBuffer[i] = particleSensor.getIR();
    particleSensor.nextSample(); // Move to the next sample
  }

  // Calculate SpO2 and heart rate
  maxim_heart_rate_and_oxygen_saturation(irBuffer, bufferLength, redBuffer, &spo2, &validSPO2, &heartRate, &validHeartRate);

  // Check if SpO2 and Heart Rate values are valid and print to serial monitor
  if (validSPO2 && validHeartRate) {
    Serial.print("Heart Rate: ");
    Serial.print(heartRate);
    Serial.print(" BPM, SpO2: ");
    Serial.print(spo2);
    Serial.println(" %");
  } else {
    Serial.println("Invalid sensor readings.");
  }

  // Debugging and displaying the values
  Serial.print("IR=");
  Serial.print(irValue);
  Serial.print(", BPM=");
  Serial.print(beatsPerMinute);
  Serial.print(", Avg BPM=");
  Serial.print(beatAvg);

  if (irValue < 50000)
    Serial.print(" No finger?");

  Serial.print(", SpO2=");
  Serial.print(spo2);
  Serial.print(", SpO2 Valid=");
  Serial.println(validSPO2);

  Serial.println();
}
