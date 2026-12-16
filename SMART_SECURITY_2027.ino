/*
 * SMART SECURITY 2027 — Lifehackstogo
 * ESP32 + laser/LDR tripwire + 2 ultrasonic sensors + Wi-Fi dashboard
 *
 * Reconstructed release sketch based on the documented demonstration.
 * Target: classic ESP32 DevKit (ESP32-WROOM-32); Arduino ESP32 + ESP32Servo.
 * This is a demonstration, not a certified alarm or safety system.
 */
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// GPIO numbers, not physical header pin numbers.
constexpr uint8_t LDR_PIN = 34;
constexpr uint8_t GREEN_LED = 26;
constexpr uint8_t YELLOW_LED = 33;
constexpr uint8_t RED_LED = 25;
constexpr uint8_t BUZZER_PIN = 27;   // Active-high driver input, not a power output.
constexpr uint8_t SERVO_PIN = 13;
constexpr uint8_t TRIG_1 = 16;
constexpr uint8_t ECHO_1 = 35;       // 5 V ECHO MUST use a level divider.
constexpr uint8_t TRIG_2 = 17;
constexpr uint8_t ECHO_2 = 32;

constexpr uint16_t laserThreshold = 1500; // mV: beam interruption below 1.5 V
constexpr float warningDistance = 20.0f; // cm: either valid distance below 20 cm
constexpr float NO_ECHO = 999.0f;
constexpr uint32_t ULTRASONIC_INTERVAL = 70; // ms, alternate sensors
constexpr uint32_t ECHO_TIMEOUT = 25000;    // us
constexpr uint8_t SAFE_SERVO = 0;
constexpr uint8_t ALARM_SERVO = 90;

// Public demonstration credentials: change the password before deployment.
const char* AP_SSID = "Lifehackstogo-Security";
const char* AP_PASSWORD = "Security2027";

WebServer server(80);
Servo barrier;

enum class State { DISARMED, SAFE, WARNING, ALARM };
State currentState();
const char* stateText(State state);
bool armed = true;                  // original demo starts armed
bool alarmActive = false;
uint32_t alarmCounter = 0;
uint16_t laserMillivolts = 0;
float distance1 = NO_ECHO;
float distance2 = NO_ECHO;
uint32_t lastUltrasonic = 0;
bool nextIsSensor1 = true;
int lastServoAngle = -1;

bool beamClear() {
  return laserMillivolts >= laserThreshold;
}

bool nearObject(float distance) {
  return distance > 0.0f && distance < warningDistance;
}

State currentState() {
  if (!armed) return State::DISARMED;
  if (alarmActive) return State::ALARM;
  if (nearObject(distance1) || nearObject(distance2)) return State::WARNING;
  return State::SAFE;
}

const char* stateText(State state) {
  switch (state) {
    case State::DISARMED: return "DISARMED";
    case State::WARNING:  return "WARNING";
    case State::ALARM:    return "ALARM";
    default:              return "SAFE";
  }
}

float readDistance(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  const unsigned long duration = pulseIn(echo, HIGH, ECHO_TIMEOUT);
  if (duration == 0) return NO_ECHO;
  return duration * 0.0343f / 2.0f;
}

void readLaser() {
  laserMillivolts = static_cast<uint16_t>(analogReadMilliVolts(LDR_PIN));
}

void evaluateAlarm() {
  // Latch/count a new armed laser interruption only once.
  if (armed && !beamClear() && !alarmActive) {
    alarmActive = true;
    ++alarmCounter;
  }
}

void updateOutputs() {
  const State state = currentState();
  const bool alarm = state == State::ALARM;
  digitalWrite(GREEN_LED,  state == State::SAFE ? HIGH : LOW);
  digitalWrite(YELLOW_LED, state == State::WARNING ? HIGH : LOW);
  digitalWrite(RED_LED,    alarm ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, alarm ? HIGH : LOW);

  const int angle = alarm ? ALARM_SERVO : SAFE_SERVO;
  if (angle != lastServoAngle) {
    barrier.write(angle);
    lastServoAngle = angle;
  }
}

void armSystem() {
  armed = true;
  readLaser();
  evaluateAlarm();
  updateOutputs();
}

void disarmSystem() {
  armed = false;
  alarmActive = false;
  updateOutputs();
}

bool resetAlarm() {
  // Reset deliberately keeps the alarm counter. It resets on ESP32 reboot.
  readLaser();
  if (armed && !beamClear()) {
    evaluateAlarm();
    updateOutputs();
    return false;
  }
  alarmActive = false;
  updateOutputs();
  return true;
}

const char DASHBOARD[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>SMART LASER SECURITY 2027</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#111b38;color:#f5f7ff;
font-family:Arial,sans-serif;min-height:100vh;display:flex;justify-content:center;padding:18px}
main{width:100%;max-width:460px}header{font-weight:bold;font-size:13px;
color:#d7e2ff;display:flex;justify-content:space-between;margin-bottom:20px}
h1{text-align:center;font-size:22px;line-height:1.2;margin:0 0 16px}
.status{background:#1d2b52;border-radius:16px;text-align:center;padding:18px;margin-bottom:12px}
.lamps{display:flex;justify-content:center;gap:21px;margin:6px 0 15px}
.lamp{width:38px;height:38px;border-radius:50%;background:#3e4d6e}
.green.on{background:#6ee7a1;box-shadow:0 0 18px #65e49d55}
.yellow.on{background:#facc42;box-shadow:0 0 18px #facc4255}
.red.on{background:#ff564f;box-shadow:0 0 18px #ff564f55}
#status{font-size:25px;font-weight:800;letter-spacing:1px}
.metrics{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.metric{background:#24365f;border-radius:12px;padding:14px 8px;text-align:center}
small{display:block;color:#b9c9ed;font-size:11px;font-weight:700;letter-spacing:.5px}
strong{display:block;font-size:25px;margin-top:8px;font-variant-numeric:tabular-nums}
.controls{display:grid;grid-template-columns:repeat(3,1fr);gap:9px;margin-top:16px}
button{border:0;border-radius:9px;color:#0c1a34;font-weight:800;font-size:14px;
padding:14px 4px;cursor:pointer}button:disabled{opacity:.55}
.arm{background:#67dea2}.disarm{background:#ff827a}.reset{background:#85b5ff}
#message{font-size:13px;color:#d4e0ff;text-align:center;min-height:34px;margin:12px 0 0}
</style>
</head>
<body><main>
<header><span>Lifehackstogo</span><span>ESP32 · Wi-Fi</span></header>
<h1>SMART LASER<br>SECURITY 2027</h1>
<section class="status">
 <div class="lamps" aria-hidden="true">
  <span id="green" class="lamp green"></span>
  <span id="yellow" class="lamp yellow"></span>
  <span id="red" class="lamp red"></span>
 </div>
 <div id="status" role="status">CONNECTING</div>
</section>
<section class="metrics">
 <div class="metric"><small>ULTRASONIC 1</small><strong id="us1">—</strong></div>
 <div class="metric"><small>ULTRASONIC 2</small><strong id="us2">—</strong></div>
 <div class="metric"><small>LASER SENSOR</small><strong id="laser">—</strong></div>
 <div class="metric"><small>ALARM COUNTER</small><strong id="count">—</strong></div>
</section>
<div class="controls">
 <button class="arm" onclick="command('arm')">ARM</button>
 <button class="disarm" onclick="command('disarm')">DISARM</button>
 <button class="reset" onclick="command('reset')">RESET</button>
</div>
<p id="message" aria-live="polite"></p>
</main>
<script>
const el = id => document.getElementById(id);
let busy = false;
function distance(v){ return v === null ? 'NO ECHO' : v.toFixed(1)+' cm'; }
function render(s){
 el('status').textContent=s.state;
 el('green').classList.toggle('on',s.state==='SAFE');
 el('yellow').classList.toggle('on',s.state==='WARNING');
 el('red').classList.toggle('on',s.state==='ALARM');
 el('us1').textContent=distance(s.distance1);
 el('us2').textContent=distance(s.distance2);
 el('laser').textContent=(s.laser_mV/1000).toFixed(2)+' V';
 el('count').textContent=s.alarmCounter;
}
function disconnected(){
 el('status').textContent='OFFLINE';
 for(const id of ['green','yellow','red']) el(id).classList.remove('on');
}
async function refresh(){
 if(busy)return;
 try{const r=await fetch('/api/status',{cache:'no-store'});
 if(!r.ok)throw Error('Status unavailable');
 render(await r.json());}catch(e){disconnected();}
}
async function command(name){
 if(busy)return;
 busy=true;
 document.querySelectorAll('button').forEach(b=>b.disabled=true);
 try{
  const r=await fetch('/api/'+name,{method:'POST',cache:'no-store'});
  const data=await r.json();render(data);
  el('message').textContent=data.message || '';
 }catch(e){disconnected();el('message').textContent='Connection lost';}
 finally{busy=false;document.querySelectorAll('button').forEach(b=>b.disabled=false);}
}
refresh();
setInterval(refresh,500);
</script>
</body></html>
)HTML";

String distanceJson(float cm) {
  return cm == NO_ECHO ? String("null") : String(cm, 1);
}

void sendStatus(int code, const char* message) {
  String json = "{\"state\":\"";
  json += stateText(currentState());
  json += "\",\"armed\":";
  json += armed ? "true" : "false";
  json += ",\"distance1\":";
  json += distanceJson(distance1);
  json += ",\"distance2\":";
  json += distanceJson(distance2);
  json += ",\"laser_mV\":";
  json += String(laserMillivolts);
  json += ",\"alarmCounter\":";
  json += String(alarmCounter);
  json += ",\"message\":\"";
  json += message; // fixed messages only
  json += "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", json);
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", DASHBOARD);
  });
  server.on("/api/status", HTTP_GET, []() { sendStatus(200, ""); });
  server.on("/api/arm", HTTP_POST, []() {
    armSystem();
    sendStatus(200, "System armed");
  });
  server.on("/api/disarm", HTTP_POST, []() {
    disarmSystem();
    sendStatus(200, "System disarmed");
  });
  server.on("/api/reset", HTTP_POST, []() {
    if (resetAlarm()) sendStatus(200, "Alarm reset; counter retained");
    else sendStatus(409, "Reset refused: restore the laser beam first");
  });
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void setup() {
  Serial.begin(115200);
  pinMode(LDR_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(TRIG_1, OUTPUT);
  pinMode(TRIG_2, OUTPUT);
  pinMode(ECHO_1, INPUT);
  pinMode(ECHO_2, INPUT);
  digitalWrite(TRIG_1, LOW);
  digitalWrite(TRIG_2, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  barrier.setPeriodHertz(50);
  barrier.attach(SERVO_PIN, 500, 2400);
  readLaser();
  evaluateAlarm();
  updateOutputs();

  WiFi.mode(WIFI_AP);
  const IPAddress ip(192,168,4,1);
  const IPAddress mask(255,255,255,0);
  WiFi.softAPConfig(ip, ip, mask);
  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    setupWebServer();
    Serial.print("Dashboard: http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Wi-Fi AP failed; local alarm remains active.");
  }
}

void loop() {
  // The laser has priority over ultrasonic warning.
  readLaser();
  evaluateAlarm();
  updateOutputs();

  const uint32_t now = millis();
  if (now - lastUltrasonic >= ULTRASONIC_INTERVAL) {
    lastUltrasonic = now;
    if (nextIsSensor1) distance1 = readDistance(TRIG_1, ECHO_1);
    else distance2 = readDistance(TRIG_2, ECHO_2);
    nextIsSensor1 = !nextIsSensor1;
  }
  readLaser(); // Recheck immediately after any bounded ultrasonic measurement.
  evaluateAlarm();
  updateOutputs();
  server.handleClient();
  delay(2);
}
