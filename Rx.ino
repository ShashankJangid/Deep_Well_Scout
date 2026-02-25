#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Existing Hardware Pins ---
#define IN1 26
#define IN2 27
#define BTN_LOWER 12  // Using your existing Pin 12
#define BTN_RAISE 14  // Using your existing Pin 14

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

typedef struct GasData {
  int gasLevel;
} GasData;

GasData incomingData;
volatile int latestGasLevel = 0;
volatile bool newDataAvailable = false;
const char* motorStatus = "IDLE";

void onDataReceived(const esp_now_recv_info_t *recvInfo, const uint8_t *data, int len) {
  if (len == sizeof(GasData)) {
    memcpy(&incomingData, data, sizeof(GasData));
    latestGasLevel = incomingData.gasLevel;
    newDataAvailable = true;
  }
}

void updateDisplay(int gas, const char* state) {
  display.clearDisplay();
  
  // Header
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(25, 0);
  display.print("DEEP WELL SCOUT");
  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  // Gas Level (Large font)
  display.setTextSize(2);
  display.setCursor(10, 22);
  display.print("Gas: ");
  display.println(gas);

  // Motor Status (Bottom)
  display.setTextSize(1);
  display.setCursor(0, 52);
  display.print("STATUS: ");
  display.print(state);
  
  // Visual Safety Bar
  int barWidth = map(gas, 0, 1023, 0, 128); // Standardizing range
  display.fillRect(0, 42, barWidth, 4, SSD1306_WHITE);

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_LOWER, INPUT_PULLUP);
  pinMode(BTN_RAISE, INPUT_PULLUP);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;);

  WiFi.mode(WIFI_STA);
  esp_now_init();
  esp_now_register_recv_cb(onDataReceived);

  updateDisplay(0, "SYSTEM READY");
}

void loop() {
  bool lower = (digitalRead(BTN_LOWER) == LOW);
  bool raise = (digitalRead(BTN_RAISE) == LOW);
  const char* lastStatus = motorStatus;

  // Motor Direction Logic
  if (lower && !raise) {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    motorStatus = "LOWERING...";
  } 
  else if (raise && !lower) {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    motorStatus = "RAISING...";
  } 
  else {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    motorStatus = "IDLE";
  }

  // Smart Refresh: Update display on sensor change OR motor movement
  if (newDataAvailable || (lastStatus != motorStatus)) {
    newDataAvailable = false;
    updateDisplay(latestGasLevel, motorStatus);
  }

  delay(30); // Faster polling for better responsiveness
}
