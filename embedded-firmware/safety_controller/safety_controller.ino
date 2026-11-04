/*
 * Smart Vehicle Safety System - Core Controller
 * Hardware: Arduino UNO, MQ-3 Alcohol Sensor, SIM800L (GSM), NEO-6M (GPS), 5V Relay
 * Function: Monitors MQ-3, controls ignition relay lock, and sends an SMS alert
 *           with the vehicle's live GPS location.
 *
 * Libraries: "TinyGPSPlus" by Mikal Hart (Library Manager)
 */

#include <SoftwareSerial.h>
#include <TinyGPSPlus.h>

// ---------------- Configuration ----------------
#define EMERGENCY_CONTACT "+919876543210"  // TODO: set the real emergency contact number

#define MQ3_PIN A0
#define ALCOHOL_THRESHOLD 400              // raw ADC value (0-1023); calibrate for your sensor
#define CONSECUTIVE_READINGS_TO_TRIGGER 3  // debounce: readings in a row above threshold
#define READ_INTERVAL_MS 2000
#define WARMUP_TIME_MS 20000UL             // MQ-3 heater warm-up (longer = more stable)

#define RELAY_PIN 8
// Most 5V relay modules are active-LOW (IN = LOW energises the relay).
// Set to HIGH if your module switches on a HIGH signal.
#define RELAY_ACTIVE LOW
#define RELAY_INACTIVE (RELAY_ACTIVE == LOW ? HIGH : LOW)
// Ignition is wired through the relay's normally-closed contact,
// so energising the relay CUTS the ignition.
#define IGNITION_UNLOCKED RELAY_INACTIVE
#define IGNITION_LOCKED   RELAY_ACTIVE

#define GPS_FIX_TIMEOUT_MS 10000UL         // how long to wait for a fix before alerting
// ------------------------------------------------

SoftwareSerial gsmSerial(10, 11);  // RX, TX  -> SIM800L TXD, RXD
SoftwareSerial gpsSerial(4, 3);    // RX, TX  -> NEO-6M TX, RX
TinyGPSPlus gps;

int consecutiveHighReadings = 0;

void setup() {
  Serial.begin(9600);
  gsmSerial.begin(9600);
  gpsSerial.begin(9600);
  gpsSerial.listen();  // only one SoftwareSerial can receive at a time; GSM only transmits

  pinMode(MQ3_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, IGNITION_UNLOCKED);

  Serial.println(F("Vehicle Safety System Initialized."));
  Serial.println(F("Warming up MQ-3 sensor..."));
  waitWhileReadingGps(WARMUP_TIME_MS);
  Serial.println(F("Monitoring started."));
}

void loop() {
  int alcoholLevel = analogRead(MQ3_PIN);
  Serial.print(F("MQ-3 Sensor Reading: "));
  Serial.println(alcoholLevel);

  if (alcoholLevel > ALCOHOL_THRESHOLD) {
    consecutiveHighReadings++;
    if (consecutiveHighReadings >= CONSECUTIVE_READINGS_TO_TRIGGER) {
      triggerSafetyLock();
    }
  } else {
    consecutiveHighReadings = 0;
  }

  // Keep feeding the GPS parser between readings so a fix is ready when needed
  waitWhileReadingGps(READ_INTERVAL_MS);
}

// Delay while continuously parsing incoming GPS sentences
void waitWhileReadingGps(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    while (gpsSerial.available()) {
      gps.encode(gpsSerial.read());
    }
  }
}

void triggerSafetyLock() {
  Serial.println(F("WARNING: Impaired driver detected. Engaging ignition lock."));
  digitalWrite(RELAY_PIN, IGNITION_LOCKED);

  if (!gps.location.isValid()) {
    Serial.println(F("Waiting for GPS fix..."));
    waitWhileReadingGps(GPS_FIX_TIMEOUT_MS);
  }

  sendEmergencySMS();

  // Ignition stays locked until the system is reset (power cycle / reset button)
  Serial.println(F("System locked. Reset the controller to unlock."));
  while (true) {
    delay(1000);
  }
}

void sendEmergencySMS() {
  Serial.println(F("Dispatching GSM Alert..."));

  gsmSerial.println(F("AT+CMGF=1"));  // SMS text mode
  delay(1000);
  gsmSerial.print(F("AT+CMGS=\""));
  gsmSerial.print(EMERGENCY_CONTACT);
  gsmSerial.println(F("\""));
  delay(1000);

  gsmSerial.print(F("EMERGENCY ALERT: Impaired driving detected. Ignition locked. "));
  if (gps.location.isValid()) {
    gsmSerial.print(F("Location: https://maps.google.com/?q="));
    gsmSerial.print(gps.location.lat(), 6);
    gsmSerial.print(F(","));
    gsmSerial.print(gps.location.lng(), 6);

    Serial.print(F("GPS: "));
    Serial.print(gps.location.lat(), 6);
    Serial.print(F(", "));
    Serial.println(gps.location.lng(), 6);
  } else {
    gsmSerial.print(F("Location unavailable (no GPS fix)."));
    Serial.println(F("GPS: no fix"));
  }
  delay(100);
  gsmSerial.write(26);  // Ctrl+Z sends the SMS
  delay(3000);

  Serial.println(F("Alert sent to GSM module."));
}
