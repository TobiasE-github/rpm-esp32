#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// ---------- WLAN ----------
const char* WIFI_SSID = "FRITZ!Box 7530 PU";
const char* WIFI_PASS = "67973258067570660440";
const char* HOSTNAME  = "drehzahl";          // erreichbar als drehzahl.local

// ---------- Messung ----------
constexpr uint8_t  HALL_DO_PIN      = 2;      // DO des HW484 (digital, Impulse)
constexpr uint8_t  HALL_AO_PIN      = 1;      // AO des HW484 (analog, ADC1_CH0)
constexpr uint8_t  PULSES_PER_REV   = 1;      // Anzahl Magnete auf dem Rotor
constexpr uint32_t REPORT_INTERVAL  = 500;    // ms
constexpr uint32_t MIN_PULSE_GAP_US = 1500;   // Entprellung
constexpr uint32_t TIMEOUT_US       = 1000000;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t pulseCount  = 0;
volatile uint32_t lastPulseUs = 0;
volatile float    currentRpm  = 0.0f;
volatile int      analogValue = 0;

WebServer server(80);

void IRAM_ATTR hallISR() {
  uint32_t now = micros();
  portENTER_CRITICAL_ISR(&mux);
  if (now - lastPulseUs >= MIN_PULSE_GAP_US) {
    pulseCount++;
    lastPulseUs = now;
  }
  portEXIT_CRITICAL_ISR(&mux);
}

// ---------- Webseite ----------
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Drehzahl</title>
<style>
  body{font-family:system-ui,sans-serif;background:#111;color:#eee;text-align:center;margin:0;padding:24px}
  #rpm{font-size:min(22vw,120px);font-weight:700;color:#4fd1c5}
  #unit{font-size:24px;color:#888}
  canvas{width:100%;max-width:600px;height:200px;margin-top:24px;background:#1b1b1b;border-radius:8px}
  #an,#st{color:#888;font-size:14px;margin-top:8px}
</style></head><body>
<div id="rpm">–</div><div id="unit">U/min</div>
<canvas id="c" width="600" height="200"></canvas>
<div id="an">Analogwert (AO): –</div>
<div id="st">verbinde…</div>
<script>
const hist=[], MAX=120, cv=document.getElementById('c'), ctx=cv.getContext('2d');
function draw(){
  ctx.clearRect(0,0,cv.width,cv.height);
  if(hist.length<2) return;
  const max=Math.max(10000,...hist);
  ctx.strokeStyle='#4fd1c5'; ctx.lineWidth=2; ctx.beginPath();
  hist.forEach((v,i)=>{
    const x=i*cv.width/(MAX-1), y=cv.height-(v/max)*(cv.height-10)-5;
    i?ctx.lineTo(x,y):ctx.moveTo(x,y);
  });
  ctx.stroke();
}
async function tick(){
  try{
    const r=await fetch('/rpm'); const j=await r.json();
    document.getElementById('rpm').textContent=Math.round(j.rpm);
    document.getElementById('an').textContent='Analogwert (AO): '+j.analog;
    document.getElementById('st').textContent='verbunden';
    hist.push(j.rpm); if(hist.length>MAX) hist.shift(); draw();
  }catch(e){ document.getElementById('st').textContent='keine Verbindung'; }
}
setInterval(tick,500); tick();
</script></body></html>
)rawliteral";

void handleRoot() { server.send_P(200, "text/html", PAGE); }

void handleRpm() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json",
              "{\"rpm\":" + String(currentRpm, 0) +
              ",\"analog\":" + String(analogValue) + "}");
}

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Verbinde mit WLAN");
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nVerbunden, IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWLAN-Verbindung fehlgeschlagen (Messung läuft trotzdem)");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(HALL_DO_PIN, INPUT_PULLUP);
  pinMode(HALL_AO_PIN, INPUT);
  analogReadResolution(12);                       // 0..4095
  attachInterrupt(digitalPinToInterrupt(HALL_DO_PIN), hallISR, FALLING);

  connectWifi();

  if (WiFi.status() == WL_CONNECTED) {
    if (MDNS.begin(HOSTNAME)) Serial.printf("mDNS: http://%s.local/\n", HOSTNAME);
    server.on("/", handleRoot);
    server.on("/rpm", handleRpm);
    server.begin();
  }
}

void updateRpm() {
  static uint32_t prevCount  = 0;
  static uint32_t prevTimeUs = 0;
  static uint32_t lastReport = 0;

  if (millis() - lastReport < REPORT_INTERVAL) return;
  lastReport = millis();

  uint32_t count, timeUs;
  portENTER_CRITICAL(&mux);
  count  = pulseCount;
  timeUs = lastPulseUs;
  portEXIT_CRITICAL(&mux);

  float rpm = 0.0f;
  uint32_t dCount = count - prevCount;

  if (micros() - timeUs > TIMEOUT_US) {
    rpm = 0.0f;
  } else if (dCount > 0 && prevTimeUs != 0) {
    float dt = (timeUs - prevTimeUs) / 1e6f;
    rpm = (dCount / (float)PULSES_PER_REV) / dt * 60.0f;
  } else {
    rpm = currentRpm;
  }

  if (dCount > 0) {
    prevCount  = count;
    prevTimeUs = timeUs;
  }

  currentRpm  = rpm;
  analogValue = analogRead(HALL_AO_PIN);
  Serial.printf("Drehzahl: %.0f U/min | AO: %d\n", rpm, analogValue);
}

void loop() {
  updateRpm();
  server.handleClient();
}
