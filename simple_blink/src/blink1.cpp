/**
 * Blink
 *
 * Turns on an LED on for one second,
 * then off for one second, repeatedly.
*/

#include "Arduino.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

void setup()
{
  // initialize LED digital pin as an output.
  pinMode(LED_BUILTIN, OUTPUT);
 Serial.begin(9600);
}

void loop()
{
  Serial.println("Hello from ESP32!");  
  // turn the LED on (HIGH is the voltage level)
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("LED is on");  
  // wait for a second
  delay(2000);

  // turn the LED off by making the voltage LOW
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED is off");  

   // wait for a second
  delay(500);
}

