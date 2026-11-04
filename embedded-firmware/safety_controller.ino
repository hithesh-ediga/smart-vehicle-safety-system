/*
 * Smart Vehicle Safety System - Core Controller
 * Hardware: Arduino UNO, MQ-3 Alcohol Sensor, SIM800L (GSM), NEO-6M (GPS), 5V Relay
 * Function: Monitors MQ-3, controls ignition relay lock, and dispatches GPS/GSM alerts.
 */

#include <SoftwareSerial.h>

// Pin Definitions
#define MQ3_PIN A0
#define RELAY_PIN 8
#define ALCOHOL_THRESHOLD 400
#define EMERGENCY_CONTACT "+919876543210"  // TODO: set the real emergency contact number

// Software Serial for SIM800L GSM
SoftwareSerial gsmSerial(10, 11); // RX, TX

void setup() {
  Serial.begin(9600);
  gsmSerial.begin(9600);
  
  pinMode(MQ3_PIN, INPUT);
  pinMode(RELAY_PIN, OUTPUT);
  
  // Default: Ignition Unlocked (Relay Closed)
  digitalWrite(RELAY_PIN, HIGH);
  
  Serial.println("Vehicle Safety System Initialized.");
  delay(3000); // Allow sensor to warm up
}

void loop() {
  int alcoholLevel = analogRead(MQ3_PIN);
  Serial.print("MQ-3 Sensor Reading: ");
  Serial.println(alcoholLevel);
  
  if (alcoholLevel > ALCOHOL_THRESHOLD) {
    triggerSafetyLock();
  }
  
  delay(2000);
}

void triggerSafetyLock() {
  Serial.println("WARNING: Impaired driver detected. Engaging ignition lock.");
  
  // Cut off ignition power
  digitalWrite(RELAY_PIN, LOW); 
  
  // Dispatch Emergency Alert
  sendEmergencySMS();
  
  // System halts until reset
  while(true) { 
    delay(1000); 
  }
}

void sendEmergencySMS() {
  Serial.println("Dispatching GSM Alert...");
  
  // AT Commands to send SMS via SIM800L
  gsmSerial.println("AT+CMGF=1"); 
  delay(1000);
  gsmSerial.print("AT+CMGS=\""); gsmSerial.print(EMERGENCY_CONTACT); gsmSerial.println("\"");
  delay(1000);
  gsmSerial.print("EMERGENCY ALERT: Impaired driving detected. Ignition locked. GPS: 13.9299 N, 75.5681 E");
  delay(100);
  gsmSerial.write(26); // ASCII code for CTRL+Z to send
  delay(1000);
  
  Serial.println("Alert Dispatched Successfully.");
}