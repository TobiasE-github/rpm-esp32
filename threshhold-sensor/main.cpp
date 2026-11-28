#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "Arduino.h"


const char *ssid = "FRITZ!Box 7530 PU";
const char *password = "67973258067570660440";
//const int onboardLed = 13;

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif


WebServer server(80);


void handleRoot() {

  String index = "<html>\
  <head>\
    <meta http-equiv='refresh' content='5'/>\
    <title>ESP32 LED Controller</title>\
    <style>\
      body { background-color: #cccccc; font-family: Arial, Helvetica, Sans-Serif; Color: #000088; }\
    </style>\
  </head>\
  <body>\
    <h1>Hello from ESP32!</h1>\
    <p><a href='/on'>ON</a><br><br><br><a href='/off'>off</a>\
  </body>\
</html>";
  server.send(200, "text/html", index);
}

void handleNotFound() {
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";

  for (uint8_t i = 0; i < server.args(); i++) {
    message += " " + server.argName(i) + ": " + server.arg(i) + "\n";
  }

  server.send(404, "text/plain", message);
}

void setup(void) {
 // pinMode(onboardLed, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  //digitalWrite(onboardLed, 0);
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
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println("LED is on");
  delay(2000);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.println("LED is off");
  delay(500);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("");
  //pinMode(onboardLed,OUTPUT);

  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(ssid);
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("esp32")) {
    Serial.println("MDNS responder started");
  }

  server.on("/", handleRoot);
  server.on("/on", []() {
//    digitalWrite(onboardLed,HIGH);
    digitalWrite(LED_BUILTIN, HIGH);
    Serial.println("LED on");  
    server.send(200, "text/html", "led is ON. <br><a href='/'>Go Back</a>");
  });
  server.on("/off", []() {
    digitalWrite(LED_BUILTIN, LOW);
    Serial.println("LED off");  
    //digitalWrite(onboardLed,LOW);
    server.send(200, "text/html", "led is off. <br><a href='/'>Go Back</a>");
  });
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("HTTP server started");
}

void loop(void) {
  server.handleClient();
  delay(2);//allow the cpu to switch to other tasks
}
