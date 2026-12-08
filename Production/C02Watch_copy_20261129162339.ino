
// This ESP32 code is insired by esp32io.com

#include <Arduino.h>
#include <Wire.h>
#include <SensirionI2cScd4x.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define I2C_SDA 6
#define I2C_SCL 7

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
SensirionI2cScd4x scd4x;

char errorMessage[64];
int16_t error;

void showStatus(const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(line1);
  display.setCursor(0, 26);
  display.println(line2);
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(I2C_SCL, I2C_SDA); 

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("Display not found!");
    for (;;);
  }

  scd4x.begin(Wire, SCD40_I2C_ADDR_62);

  scd4x.wakeUp();
  scd4x.stopPeriodicMeasurement();
  scd4x.reinit();

  error = scd4x.startPeriodicMeasurement();
  if (error != 0) {
    errorToString(error, errorMessage, sizeof errorMessage);
    Serial.print("Cannot start measurement: ");
    Serial.println(errorMessage);
    showStatus("SCD40 Error!", errorMessage);
    for (;;);
  }

  Serial.println("SCD40 started. First reading...");
  showStatus("SCD40 starting", "Reading..");
}

void loop() {
  delay(5000);

  bool dataReady = false;
  error = scd4x.getDataReadyStatus(dataReady);
  if (error != 0) {
    errorToString(error, errorMessage, sizeof errorMessage);
    Serial.print("Data ready error: ");
    Serial.println(errorMessage);
    return;
  }
  if (!dataReady) {
    return;
  }

  uint16_t co2 = 0;
  float temperature = 0.0f;
  float humidity = 0.0f;
  error = scd4x.readMeasurement(co2, temperature, humidity);
  if (error != 0) {
    errorToString(error, errorMessage, sizeof errorMessage);
    Serial.print("Read error: ");
    Serial.println(errorMessage);
    return;
  }

  String statusTitel;
  String aktion;
  if (co2 < 800) {
    statusTitel = "Good";
    aktion = "Feeling Fresh?";
  } else if (co2 < 1000) {
    statusTitel = "Okay";
    aktion = "All good";
  } else if (co2 < 1400) {
    statusTitel = "Okay";
    aktion = "Ventilate soon";
  } else if (co2 < 2000) {
    statusTitel = "Bad";
    aktion = "Open The Window";
  } else {
    statusTitel = "How are you alive";
    aktion = "OPEN THE WINDOW!!";
  }

  Serial.print("CO2: ");
  Serial.print(co2);
  Serial.print(" ppm | ");
  Serial.print(temperature, 1);
  Serial.print(" C | ");
  Serial.print(humidity, 0);
  Serial.print("% -> ");
  Serial.print(statusTitel);
  Serial.print(" (");
  Serial.print(aktion);
  Serial.println(")");

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(co2);
  display.setTextSize(1);
  display.setCursor(65, 7);
  display.print("ppm");

  display.setCursor(0, 20);
  display.print("Temp: ");
  display.print(temperature, 1);
  display.print("C : ");
  display.print(humidity, 0);
  display.print("%");

  display.drawLine(0, 31, 128, 31, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 35);
  display.print(statusTitel);

  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print(aktion);

  display.display();
}