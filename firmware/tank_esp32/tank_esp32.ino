#define BLYNK_TEMPLATE_ID   "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Hydroponic Smart"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

#define VP_TANK_LEVEL    V8
#define VP_TANK_DISTANCE V9
#define VP_PUMP_CMD      V10
#define VP_PUMP_STATE    V11

#define TRIG_PIN        6
#define ECHO_PIN        7
#define RELAY_PUMP_PIN  14
#define LED_PUMP_PIN    12

#define RELAY_ACTIVE_LOW true
#define TANK_MIN_LEVEL_PCT 15
#define TANK_FULL_LEVEL_PCT 90
#define TANK_EMPTY_CM 45.0
#define TANK_FULL_CM  10.0

#define READ_INTERVAL 2000
#define BLYNK_SEND_INTERVAL 2500
#define RECONNECT_INTERVAL 10000

int tankLevelPct = 0;
float tankDistanceCm = -1.0;
bool manualPumpRequest = false;
bool pumpRunning = false;
bool lowTankLockout = false;
bool lastLowTankEvent = false;

unsigned long lastRead = 0;
unsigned long lastBlynkSend = 0;
unsigned long lastReconnect = 0;

void writePumpHardware(bool turnOn) {
  pumpRunning = turnOn;
  uint8_t level = turnOn ? (RELAY_ACTIVE_LOW ? LOW : HIGH)
                         : (RELAY_ACTIVE_LOW ? HIGH : LOW);
  digitalWrite(RELAY_PUMP_PIN, level);
  digitalWrite(LED_PUMP_PIN, turnOn ? HIGH : LOW);
}

float readUltrasonicCm() {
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
      sum += (duration * 0.0343f) / 2.0f;
      count++;
    }
    delay(50);
  }
  return (count > 0) ? (sum / count) : -1.0f;
}

void updateTankMetrics() {
  tankDistanceCm = readUltrasonicCm();
  if (tankDistanceCm < 0) {
    tankLevelPct = 0;
    return;
  }
  float pct = ((TANK_EMPTY_CM - tankDistanceCm) / (TANK_EMPTY_CM - TANK_FULL_CM)) * 100.0f;
  tankLevelPct = (int)constrain(pct, 0.0f, 100.0f);
}

void evaluatePumpSafety() {
  lowTankLockout = (tankDistanceCm < 0) || (tankLevelPct <= TANK_MIN_LEVEL_PCT);

  if (lowTankLockout) {
    writePumpHardware(false);
    manualPumpRequest = false;
  } else {
    writePumpHardware(manualPumpRequest);
  }
}

BLYNK_WRITE(VP_PUMP_CMD) {
  int cmd = param.asInt();
  manualPumpRequest = (cmd == 1);
  evaluatePumpSafety();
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

  Blynk.virtualWrite(VP_TANK_LEVEL, tankLevelPct);
  if (tankDistanceCm >= 0) {
    Blynk.virtualWrite(VP_TANK_DISTANCE, tankDistanceCm);
  }
  Blynk.virtualWrite(VP_PUMP_STATE, pumpRunning ? 1 : 0);

  if (lowTankLockout && !lastLowTankEvent) {
    Blynk.logEvent("tank_low_water", "Tank level too low; pump locked");
    lastLowTankEvent = true;
  } else if (!lowTankLockout) {
    lastLowTankEvent = false;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RELAY_PUMP_PIN, OUTPUT);
  pinMode(LED_PUMP_PIN, OUTPUT);

  writePumpHardware(false);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void loop() {
  unsigned long now = millis();

  maintainConnection();

  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    updateTankMetrics();
    evaluatePumpSafety();

    Serial.print("Tank Dist: ");
    Serial.print(tankDistanceCm);
    Serial.print(" cm | Level: ");
    Serial.print(tankLevelPct);
    Serial.print("% | Lockout: ");
    Serial.print(lowTankLockout ? "YES" : "NO");
    Serial.print(" | Pump: ");
    Serial.println(pumpRunning ? "ON" : "OFF");
  }

  if (now - lastBlynkSend >= BLYNK_SEND_INTERVAL) {
    lastBlynkSend = now;
    sendToBlynk();
  }
}
