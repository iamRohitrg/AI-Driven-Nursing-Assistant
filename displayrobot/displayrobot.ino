#include <TFT_eSPI.h>  // Include the TFT_eSPI library
#include <math.h>       // Include math library for arc calculations

// Pin Definitions for ESP32
#define TFT_CS   5   // Chip Select
#define TFT_DC   22  // Data/Command
#define TFT_RST  23  // Reset pin

TFT_eSPI tft = TFT_eSPI();  // Create TFT object

// Variables to control the blinking and movement of the smiley face
bool eyesOpen = true;  // Flag to control eye state
int eyeMovementDirection = 1; // 1 for right, -1 for left
int eyeXOffset = 0;  // Horizontal offset for eye movement

void setup() {
  Serial.begin(115200);       // Start serial for debugging

  // Initialize TFT screen
  tft.init();
  tft.setRotation(1);           // Set screen rotation to landscape
  tft.fillScreen(TFT_BLACK);    // Fill the screen with black
}

void loop() {
  // Display Smiley face and initial text first
  drawSmileyAndText();
  delay(5000);  // Wait for 5 seconds

  // Display the first alternating message
  displayMessage("You can ask any", "question through the AI");
  delay(5000);  // Wait for 5 seconds

  // Display the second alternating message
  displayMessage("You can check your", "BPM, SPO2, and Temp");
  delay(5000);  // Wait for 5 seconds
}

// Function to draw a Smiley face with blinking eyes and display the initial text
void drawSmileyAndText() {
  // Clear the screen for new drawing
  tft.fillScreen(TFT_BLACK);

  // Calculate center coordinates
  int centerX = tft.width() / 2;
  int centerY = tft.height() / 2;

  // Draw Smiley Face
  // Face (yellow circle)
  tft.fillCircle(centerX, centerY, 50, TFT_YELLOW); // Main face
  
  // Eyes (black circles) - Toggle between open and closed
  int eyeYOffset = -20;  // Offset from the center for eyes
  int eyeXOffset = 20;   // Horizontal distance of eyes from the center
  if (eyesOpen) {
    tft.fillCircle(centerX - eyeXOffset, centerY + eyeYOffset, 8, TFT_BLACK);  // Left eye
    tft.fillCircle(centerX + eyeXOffset, centerY + eyeYOffset, 8, TFT_BLACK);  // Right eye
  } else {
    tft.fillCircle(centerX - eyeXOffset, centerY + eyeYOffset, 8, TFT_YELLOW);  // Left eye closed
    tft.fillCircle(centerX + eyeXOffset, centerY + eyeYOffset, 8, TFT_YELLOW);  // Right eye closed
  }

  // Smile (approximated using a partial arc)
  drawSmile(centerX, centerY + 10, 25); // Center below eyes

  // Draw Text Below Smiley
  tft.setTextColor(TFT_WHITE);  // Set text color to white
  tft.setTextSize(2);           // Text size
  tft.setTextDatum(MC_DATUM);   // Center alignment
  tft.drawString("Hey, I am the", tft.width() / 2, centerY + 70);  // First line
  tft.drawString("AI Nursing Assistant", tft.width() / 2, centerY + 100);  // Second line
}

// Function to draw a smiley arc (smile)
void drawSmile(int x, int y, int radius) {
  int startAngle = 30;  // Start angle of the arc
  int endAngle = 150;   // End angle of the arc

  for (int angle = startAngle; angle <= endAngle; angle++) {
    int x1 = x + radius * cos(radians(angle));
    int y1 = y + radius * sin(radians(angle));
    int x2 = x + radius * cos(radians(angle + 1));
    int y2 = y + radius * sin(radians(angle + 1));
    tft.drawLine(x1, y1, x2, y2, TFT_BLACK);
  }
}

// Function to display a message on the TFT
void displayMessage(String line1, String line2) {
  tft.fillScreen(TFT_BLACK); // Clear the screen for text display

  tft.setTextColor(TFT_WHITE);  // Set text color to white
  tft.setTextSize(2);           // Text size
  tft.setTextDatum(MC_DATUM);   // Center alignment

  tft.drawString(line1, tft.width() / 2, tft.height() / 3);      // First line
  tft.drawString(line2, tft.width() / 2, 2 * tft.height() / 3);  // Second line
}
