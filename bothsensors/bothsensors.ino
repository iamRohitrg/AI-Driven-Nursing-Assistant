#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#include <Adafruit_MLX90614.h>

#define I2C_SDA 21
#define I2C_SCL 22
#define REPORTING_PERIOD_MS 1000

// I2C Addresses of the sensors
uint8_t max30100_address = 0x57;
uint8_t mlx90614_address = 0x5A;

uint32_t tsLastReport = 0;
Adafruit_MLX90614 mlx = Adafruit_MLX90614();
PulseOximeter pox;

// Callback function for beat detection
void onBeatDetected() {
  Serial.println("Beat detected!");
}

void setup() {
  Serial.begin(115200);

  // Initialize I2C
  Wire.begin(I2C_SDA, I2C_SCL);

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
  // Update MAX30100 readings
  pox.update();

  // Periodic reporting
  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    // Print heart rate and SpO2
    Serial.print("Heart rate: ");
    Serial.print(pox.getHeartRate());
    Serial.print(" bpm / SpO2: ");
    Serial.print(pox.getSpO2());
    Serial.println("%");

    // Print temperature readings
    Serial.print("Ambient Temp: ");
    Serial.print(mlx.readAmbientTempC());
    Serial.print(" *C, Object Temp: ");
    Serial.print(mlx.readObjectTempC());
    Serial.println(" *C");

    tsLastReport = millis();
  }
}