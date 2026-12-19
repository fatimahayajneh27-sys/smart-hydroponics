#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Hydroponic Smart"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include "DHT.h"
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BH1750.h>
#include <U8g2lib.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

#define VP_WATER_TEMP  V0
#define VP_AIR_TEMP    V1
#define VP_HUMIDITY    V2
#define VP_LIGHT       V3
#define VP_WATER_LEVEL V4
#define VP_DISTANCE    V5
#define VP_PH          V6

#define DHTPIN 15
#define DHTTYPE DHT22
#define ONE_WIRE_BUS 5
#define TRIG_PIN 6
#define ECHO_PIN 7
#define WATER_PIN 10
#define PH_PIN 4
#define BUZZER_PIN 14
#define LED_RED 12

#define OLED_SDA 8
#define OLED_SCL 9
#define BH_SDA 1
#define BH_SCL 2
#define OLED2_SCL 17
#define OLED2_SDA 16

#define WATER_LOW_PERCENT 69
#define SONAR_DIST_HIGH   25.0
#define WATER_TEMP_HIGH   25.0
#define WATER_TEMP_LOW    16.0
#define AIR_TEMP_HIGH     27.0
#define HUM_LOW           40.0
#define HUM_HIGH          80.0

const bool  PH_CALIBRATED    = false;
const bool  PH_APPROX_MODE   = true;
const float PH_NEUTRAL_VALUE = 6.8;
const float V_NEUTRAL        = 1735.0;
const float PH_ACID_VALUE    = 4.01;
const float V_ACID           = 3010.0;
const float MV_PER_PH        = 180.0;
#define PH_LOW_LIMIT   5.5
#define PH_HIGH_LIMIT  7.2
#define READ_INTERVAL 1000
#define PAGE_TIME 4000
#define BLYNK_SEND_INTERVAL 2000
#define RECONNECT_INTERVAL 10000
#define NOTIFY_INTERVAL 1800000

int waterRaw = 0;
int waterPercent = 0;
float distanceCm = 0;
float airT = 0, airH = 0, waterT = 0;
float lux = 0;
float phMv = 0;
float phValue = 0;
bool phValid = false;
bool phOut = false;
bool lowWater = false, sonarLowWater = false;
bool hotWater = false, coldWater = false;
bool hotAir = false, dryAir = false, humidAir = false;
bool alarmActive = false;
uint8_t lastMask = 0;
unsigned long lastNotify = 0;

DHT dht(DHTPIN, DHTTYPE);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature ds(&oneWire);
Adafruit_SSD1306 oled1(128, 64, &Wire, -1);
BH1750 lightMeter(0x23);

U8G2_SSD1306_128X64_NONAME_F_SW_I2C oled2(U8G2_R0, OLED2_SCL, OLED2_SDA, U8X8_PIN_NONE);

unsigned long lastRead = 0;
unsigned long lastAlertDraw = 0;
unsigned long lastPageChange = 0;
unsigned long lastBlynkSend = 0;
unsigned long lastReconnect = 0;
int page = 0;

void readDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) { airH = h; airT = t; }
}

void readDS() {
  ds.requestTemperatures();
  float t = ds.getTempCByIndex(0);
  if (t != DEVICE_DISCONNECTED_C) waterT = t;
}

void readUltrasonic() {
  float sum = 0;
  int count = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    if (duration > 0) {
      sum += duration * 0.0343 / 2;
      count++;
    }
    delay(60);
  }
  distanceCm = (count > 0) ? sum / count : -1;
}

void readWaterLevel() {
  long sum = 0;
  for (int i = 0; i < 10; i++) {
    sum += analogRead(WATER_PIN);
    delay(5);
  }
  waterRaw = sum / 10;

  const int pts = 5;
  int raws[pts] = {70, 200, 350, 480, 580};
  int pcts[pts] = {0,  25,  50,  75,  100};

  if (waterRaw <= raws[0]) {
    waterPercent = 0;
  } else if (waterRaw >= raws[pts - 1]) {
    waterPercent = 100;
  } else {
    for (int i = 0; i < pts - 1; i++) {
      if (waterRaw <= raws[i + 1]) {
        waterPercent = map(waterRaw, raws[i], raws[i + 1], pcts[i], pcts[i + 1]);
        break;
      }
    }
  }
}

void readLight() {
  float l = lightMeter.readLightLevel();
  if (l >= 0) lux = l;
}

void readPH() {
  const int N = 20;
  int s[N];
  for (int i = 0; i < N; i++) {
    s[i] = analogReadMilliVolts(PH_PIN);
    delay(5);
  }
  for (int i = 0; i < N - 1; i++) {
    for (int j = i + 1; j < N; j++) {
      if (s[j] < s[i]) { int t = s[i]; s[i] = s[j]; s[j] = t; }
    }
  }
  long sum = 0;
  for (int i = 5; i < N - 5; i++) sum += s[i];
  phMv = sum / (float)(N - 10);

  phValid = false;
  float p;

  if (PH_CALIBRATED) {
    float slope = (PH_NEUTRAL_VALUE - PH_ACID_VALUE) / (V_NEUTRAL - V_ACID);
    p = PH_NEUTRAL_VALUE + slope * (phMv - V_NEUTRAL);
  } else if (PH_APPROX_MODE) {
    p = PH_NEUTRAL_VALUE - (phMv - V_NEUTRAL) / MV_PER_PH;
  } else {
    return;
  }

  phValue = constrain(p, 0.0, 14.0);
  phValid = true;
}

void evaluateStatus() {
  if (waterPercent < WATER_LOW_PERCENT) lowWater = true;
  else if (waterPercent > WATER_LOW_PERCENT + 5) lowWater = false;

  sonarLowWater = (distanceCm > 0 && distanceCm > SONAR_DIST_HIGH);
  hotWater      = (waterT > WATER_TEMP_HIGH);
  coldWater     = (waterT < WATER_TEMP_LOW);
  hotAir        = (airT > AIR_TEMP_HIGH);
  dryAir        = (airH < HUM_LOW);
  humidAir      = (airH > HUM_HIGH);
  phOut         = (phValid && (phValue < PH_LOW_LIMIT || phValue > PH_HIGH_LIMIT));
  alarmActive   = lowWater || sonarLowWater || hotWater || coldWater || hotAir || dryAir || humidAir || phOut;
}

void updateOutputs() {
  bool beepPhase = (millis() / 500) % 2 == 0;
  digitalWrite(BUZZER_PIN, (alarmActive && beepPhase) ? HIGH : LOW);
  digitalWrite(LED_RED, alarmActive ? HIGH : LOW);
}

void showWaterPage() {
  char line[28];
  oled1.clearDisplay();
  oled1.setTextSize(1);
  oled1.setTextColor(SSD1306_WHITE);
  oled1.setCursor(46, 0);
  oled1.print("WATER");
  oled1.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  snprintf(line, sizeof(line), "Water Temp: %.1f C", waterT);
  oled1.setCursor(4, 18);  oled1.print(line);

  snprintf(line, sizeof(line), "Water Lvl : %d %%", waterPercent);
  oled1.setCursor(4, 32);  oled1.print(line);

  if (distanceCm < 0) snprintf(line, sizeof(line), "Distance  : --");
  else snprintf(line, sizeof(line), "Distance  : %.0f cm", distanceCm);
  oled1.setCursor(4, 46);  oled1.print(line);

  if (phValid) snprintf(line, sizeof(line), "pH        : %.1f", phValue);
  else snprintf(line, sizeof(line), "pH: %.0f mV", phMv);
  oled1.setCursor(4, 56);  oled1.print(line);

  oled1.display();
}

void showAirPage() {
  char line[28];
  oled1.clearDisplay();
  oled1.setTextSize(1);
  oled1.setTextColor(SSD1306_WHITE);
  oled1.setCursor(52, 0);
  oled1.print("AIR");
  oled1.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  snprintf(line, sizeof(line), "Air Temp: %.1f C", airT);
  oled1.setCursor(4, 18);  oled1.print(line);

  snprintf(line, sizeof(line), "Humidity: %.0f %%", airH);
  oled1.setCursor(4, 32);  oled1.print(line);

  snprintf(line, sizeof(line), "Light   : %.0f lx", lux);
  oled1.setCursor(4, 46);  oled1.print(line);

  oled1.display();
}

void showInfoScreen() {
  if (page == 0) showWaterPage();
  else showAirPage();
}

void centerU8(const char* text, int y) {
  int w = oled2.getStrWidth(text);
  oled2.drawStr((128 - w) / 2, y, text);
}

void showAlertScreen() {
  char buf[28];
  oled2.clearBuffer();
  oled2.setFont(u8g2_font_6x10_tf);
  centerU8("STATUS", 9);
  oled2.drawHLine(0, 12, 128);

  if (!alarmActive) {
    oled2.setFont(u8g2_font_ncenB14_tr);
    centerU8("NORMAL", 38);
    oled2.setFont(u8g2_font_6x10_tf);
    snprintf(buf, sizeof(buf), "Water Level: %d%%", waterPercent);
    centerU8(buf, 58);
  } else {
    if ((millis() / 500) % 2 == 0) {
      oled2.setFont(u8g2_font_ncenB14_tr);
      centerU8("WARNING!", 32);
    }
    oled2.setFont(u8g2_font_6x10_tf);
    int y = 44;
    int shown = 0;
    if (lowWater && shown < 3) {
      snprintf(buf, sizeof(buf), "LOW WATER %d%%<%d", waterPercent, WATER_LOW_PERCENT);
      centerU8(buf, y); y += 10; shown++;
    }
    if (sonarLowWater && shown < 3) {
      snprintf(buf, sizeof(buf), "SONAR LOW %.0f>%.0f", distanceCm, (float)SONAR_DIST_HIGH);
      centerU8(buf, y); y += 10; shown++;
    }
    if (phOut && shown < 3) {
      snprintf(buf, sizeof(buf), "PH %s %.1f", phValue < PH_LOW_LIMIT ? "LOW" : "HIGH", phValue);
      centerU8(buf, y); y += 10; shown++;
    }
    if (hotWater && shown < 3) {
      snprintf(buf, sizeof(buf), "HOT WATER %.1f>%.0f", waterT, (float)WATER_TEMP_HIGH);
      centerU8(buf, y); y += 10; shown++;
    }
    if (coldWater && shown < 3) {
      snprintf(buf, sizeof(buf), "COLD WATER %.1f<%.0f", waterT, (float)WATER_TEMP_LOW);
      centerU8(buf, y); y += 10; shown++;
    }
    if (hotAir && shown < 3) {
      snprintf(buf, sizeof(buf), "HOT AIR %.1f>%.0f", airT, (float)AIR_TEMP_HIGH);
      centerU8(buf, y); y += 10; shown++;
    }
    if (dryAir && shown < 3) {
      snprintf(buf, sizeof(buf), "DRY AIR %.0f<%.0f", airH, (float)HUM_LOW);
      centerU8(buf, y); y += 10; shown++;
    }
    if (humidAir && shown < 3) {
      snprintf(buf, sizeof(buf), "HUMID %.0f>%.0f", airH, (float)HUM_HIGH);
      centerU8(buf, y); y += 10; shown++;
    }
  }
  oled2.sendBuffer();
}

void maintainConnection() {
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED) {
    if (now - lastReconnect >= RECONNECT_INTERVAL) {
      lastReconnect = now;
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
    return;
  }

  if (!Blynk.connected()) {
    if (now - lastReconnect >= RECONNECT_INTERVAL) {
      lastReconnect = now;
      Blynk.connect(2000);
    }
  } else {
    Blynk.run();
  }
}

void sendToBlynk() {
  if (!Blynk.connected()) return;

  Blynk.virtualWrite(VP_WATER_TEMP, waterT);
  Blynk.virtualWrite(VP_AIR_TEMP, airT);
  Blynk.virtualWrite(VP_HUMIDITY, airH);
  Blynk.virtualWrite(VP_LIGHT, lux);
  Blynk.virtualWrite(VP_WATER_LEVEL, waterPercent);
  if (distanceCm >= 0) Blynk.virtualWrite(VP_DISTANCE, distanceCm);

  if (phValid) Blynk.virtualWrite(VP_PH, phValue);

  unsigned long now = millis();
  uint8_t mask = (lowWater << 0) | (coldWater << 1) | (hotWater << 2) |
                 (hotAir << 3) | (dryAir << 4) | (humidAir << 5) |
                 (sonarLowWater << 6) | (phOut << 7);
  bool newAlarm = (mask & ~lastMask) != 0;

  if (alarmActive && (newAlarm || now - lastNotify >= NOTIFY_INTERVAL)) {
    if (lowWater)      Blynk.logEvent("low_water", "Water level is low");
    if (sonarLowWater) Blynk.logEvent("sonar_low_water", "Sonar: water level is low");
    if (hotWater)      Blynk.logEvent("high_water_temp", "Water temperature is HIGH");
    if (phOut)         Blynk.logEvent("ph_alert", phValue < PH_LOW_LIMIT ? "pH is LOW" : "pH is HIGH");

    lastNotify = now;
    Serial.println("Notification sent");
  }
  lastMask = mask;
}

void setup() {
  Serial.begin(115200);

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire1.begin(BH_SDA, BH_SCL);
  Serial.println("Scanning Wire1...");
  byte foundCount = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire1.beginTransmission(addr);
    if (Wire1.endTransmission() == 0) {
      Serial.print("Found I2C device at 0x");
      Serial.println(addr, HEX);
      foundCount++;
    }
  }
  if (foundCount == 0) Serial.println("No I2C device found on Wire1!");

  dht.begin();
  ds.begin();

  analogSetPinAttenuation(PH_PIN, ADC_11db);

  if (!oled1.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED1 not found");
  }
  if (!lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire1)) {
    Serial.println("BH1750 not found");
  }
  oled2.begin();

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  pinMode(LED_RED, OUTPUT);
  digitalWrite(LED_RED, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void loop() {
  unsigned long now = millis();

  maintainConnection();

  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    readDHT();
    readDS();
    readUltrasonic();
    readWaterLevel();
    readLight();
    readPH();
    evaluateStatus();

    Serial.print("Water Temp: "); Serial.print(waterT);
    Serial.print(" C | Air Temp: "); Serial.print(airT);
    Serial.print(" C | Humidity: "); Serial.print(airH);
    Serial.print(" % | Distance: "); Serial.print(distanceCm);
    Serial.print(" cm | Water Raw: "); Serial.print(waterRaw);
    Serial.print(" | Water Level: "); Serial.print(waterPercent);
    Serial.print(" % | Light: "); Serial.print(lux);
    Serial.print(" lx | pH: ");
    if (phValid) { Serial.print(phValue, 2); Serial.print(" ("); Serial.print(phMv, 0); Serial.print("mV)"); }
    else { Serial.print("-- "); Serial.print(phMv, 0); Serial.print("mV"); }
    Serial.print(" | Blynk: "); Serial.print(Blynk.connected() ? "ON" : "OFF");
    Serial.print(" | Status: "); Serial.println(alarmActive ? "WARNING" : "NORMAL");

    showInfoScreen();
  }

  if (now - lastBlynkSend >= BLYNK_SEND_INTERVAL) {
    lastBlynkSend = now;
    sendToBlynk();
  }

  if (now - lastPageChange >= PAGE_TIME) {
    lastPageChange = now;
    page = (page + 1) % 2;
    showInfoScreen();
  }

  if (now - lastAlertDraw >= 500) {
    lastAlertDraw = now;
    showAlertScreen();
  }

  updateOutputs();
}
