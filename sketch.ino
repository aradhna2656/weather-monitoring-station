// Mini weather station demo: ESP32 + DHT22 + SSD1306 OLED + alert LED
// Runs in Wokwi (wokwi.com). Click the DHT22 while the sim runs to change temp/humidity.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define OLED_ADDR 0x3C

#define DHT_PIN 15
#define DHT_TYPE DHT22
#define LED_PIN 2

// Alert thresholds - change these to whatever you want
const float TEMP_ALERT_C = 35.0;
const float HUMIDITY_ALERT = 85.0;
const unsigned long SMS_COOLDOWN_MS = 60000;  // don't spam: max one SMS per minute

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastSmsAt = 0;
bool smsSentOnce = false;

// In the simulator this just prints the AT commands.
// On real hardware, replace Serial with Serial2 wired to the GSM module (A7670C / SIM7600).
void sendSms(const String &msg) {
  Serial.println("---- [GSM] sending SMS ----");
  Serial.println("AT+CMGF=1");                 // text mode
  Serial.println("AT+CMGS=\"+91XXXXXXXXXX\"");  // put the real number here
  Serial.println(msg);
  Serial.println("<Ctrl+Z>");                  // real code sends (char)26
  Serial.println("---------------------------");
}

void drawScreen(float t, float h, bool alert) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Weather Station");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 16);
  display.print(t, 1);
  display.print((char)247);  // degree symbol
  display.print("C");

  display.setCursor(0, 36);
  display.print(h, 0);
  display.print("% RH");

  display.setTextSize(1);
  display.setCursor(0, 56);
  if (alert) {
    display.fillRect(0, 54, 128, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(2, 55);
    display.print("! ALERT - SMS SENT !");
  } else {
    display.print("Status: normal");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found - check wiring");
    while (true) delay(1000);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 28);
  display.print("Starting up...");
  display.display();
  delay(1000);
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("Sensor read failed");
    delay(2000);
    return;
  }

  bool alert = (t >= TEMP_ALERT_C) || (h >= HUMIDITY_ALERT);
  digitalWrite(LED_PIN, alert ? HIGH : LOW);

  Serial.printf("Temp: %.1f C  Humidity: %.0f %%  %s\n", t, h, alert ? "ALERT" : "ok");

  if (alert && (!smsSentOnce || millis() - lastSmsAt > SMS_COOLDOWN_MS)) {
    String msg = "Weather alert! Temp " + String(t, 1) + "C, Humidity " + String(h, 0) + "%";
    sendSms(msg);
    lastSmsAt = millis();
    smsSentOnce = true;
  }

  drawScreen(t, h, alert);
  delay(2000);  // DHT22 can't be read faster than every 2s
}
