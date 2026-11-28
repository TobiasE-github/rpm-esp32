#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Arduino.h>

#define AO_PIN 1  // Connect KY-024 AO to GPIO 1
#define DO_PIN 2  // Connect KY-024 DO to GPIO 2

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif


void setup() {
  pinMode(DO_PIN, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(9600);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("LED is on");
  delay(2000);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED is off");
  delay(500);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("LED is on");
  delay(2000);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED is off");
  delay(500);

}

void loop() {
  // Read analog value (0 to 4095 on ESP32-S3)
  int analogValue = analogRead(AO_PIN);
  
  // Read digital value (HIGH or LOW)
  int digitalValue = digitalRead(DO_PIN);

  Serial.print("Magnetic Field Strength (Analog): ");
  Serial.print(analogValue);
  Serial.print("\t Digital Threshold Met: ");
  Serial.println(digitalValue);

  delay(100);
}

