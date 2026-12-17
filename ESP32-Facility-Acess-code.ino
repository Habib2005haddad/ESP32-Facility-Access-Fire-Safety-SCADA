#include <WiFi.h>
#include <WebServer.h>

// ================= WIFI CREDENTIALS =================
const char* ssid = "Your-wifi-name";
const char* password = "Wifi-password";

// ================= PIN DEFINITIONS ==================
#define SERVO_PIN     13
#define TL1_RED       25
#define TL1_YELLOW    26
#define TL1_GREEN     27

#define PIR_PIN       19
#define FLAME_PIN     18
#define DHT_PIN       4
#define BUZZER_PIN    23

#define LED_BLUE      2
#define LED_GREEN     5
#define LED_YELLOW    16
#define LED_RED       17

// ================= SYSTEM STATES ====================
enum SystemState {
  STATE_CLOSED,
  STATE_OPEN_MOTION,
  STATE_OPEN_MANUAL,
  STATE_CLOSING_WARN,
  STATE_FIRE_ALARM
};

SystemState currentState = STATE_CLOSED;
bool manualGateOpen = false;
float currentTemp = 22.0;
float currentHum = 45.0;

// Smooth Servo Motion Variables
int currentServoAngle = 40;
int targetServoAngle = 40;
unsigned long lastServoStep = 0;

unsigned long stateTimer = 0;
unsigned long lastDhtRead = 0;
unsigned long lastBlink = 0;
bool blinkState = false;

WebServer server(80);

// ================= EMBEDDED HTML/CSS/JS =================
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF_8">
<meta name="viewport" content="width=device-width, initial_scale=1.0">
<title>ESP32 Facility SCADA</title>
<style>
  :root {
    --bg: #0b0f19;
    --card: #131a2a;
    --border: #1f2b44;
    --text: #e2e8f0;
    --muted: #8b9bb4;
    --green: #10b981;
    --yellow: #f59e0b;
    --red: #ef4444;
    --blue: #3b82f6;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; font-family: 'Segoe UI', system_ui, sans_serif; }
  body { background: var(--bg); color: var(--text); padding: 16px; display: flex; justify-content: center; }
  .container { width: 100%; max-width: 520px; }
  .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 16px; padding-bottom: 12px; border-bottom: 1px solid var(--border); }
  .header h1 { font-size: 1.15rem; letter-spacing: 0.5px; color: #fff; }
  .badge { padding: 4px 10px; border-radius: 999px; font-size: 0.75rem; font-weight: 700; background: rgba(16,185,129,0.15); color: var(--green); border: 1px solid var(--green); }
  .alert_banner { display: none; background: var(--red); color: #fff; padding: 14px; border-radius: 12px; font-weight: 800; text-align: center; margin-bottom: 16px; animation: pulse 0.8s infinite alternate; letter-spacing: 0.5px; }
  @keyframes pulse { from { opacity: 1; transform: scale(1); } to { opacity: 0.75; transform: scale(0.99); } }
  .card { background: var(--card); border: 1px solid var(--border); border-radius: 16px; padding: 18px; margin-bottom: 14px; box-shadow: 0 8px 24px rgba(0,0,0,0.3); }
  .card_title { font-size: 0.75rem; text-transform: uppercase; letter-spacing: 1px; color: var(--muted); margin-bottom: 12px; font-weight: 700; }
  .gate_visual { display: flex; align-items: center; justify-content: space-around; padding: 10px 0; }
  .traffic_box { background: #090d16; padding: 10px; border-radius: 12px; border: 1px solid var(--border); display: flex; flex-direction: column; gap: 8px; }
  .bulb { width: 22px; height: 22px; border-radius: 50%; background: #1e293b; transition: 0.2s; }
  .bulb.red.on { background: var(--red); box-shadow: 0 0 14px var(--red); }
  .bulb.yellow.on { background: var(--yellow); box-shadow: 0 0 14px var(--yellow); }
  .bulb.green.on { background: var(--green); box-shadow: 0 0 14px var(--green); }
  .status_text { font-size: 1.2rem; font-weight: 800; margin-top: 8px; text-align: center; }
  .grid_2 { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
  .metric { background: #0d1320; padding: 14px; border-radius: 12px; border: 1px solid var(--border); text-align: center; }
  .metric_val { font-size: 1.8rem; font-weight: 800; color: #fff; margin: 4px 0; }
  .metric_lbl { font-size: 0.78rem; color: var(--muted); }
  .btn_row { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; margin-top: 6px; }
  button { padding: 14px; border: none; border-radius: 12px; font-size: 0.95rem; font-weight: 700; cursor: pointer; transition: 0.15s; color: #fff; }
  button:active { transform: scale(0.97); }
  .btn_open { background: linear-gradient(135deg, #059669, #10b981); box-shadow: 0 4px 14px rgba(16,185,129,0.3); }
  .btn_close { background: linear-gradient(135deg, #dc2626, #ef4444); box-shadow: 0 4px 14px rgba(239,68,68,0.3); }
  .pills { display: flex; gap: 8px; flex-wrap: wrap; }
  .pill { flex: 1; text-align: center; padding: 8px; border-radius: 10px; font-size: 0.8rem; font-weight: 700; background: #0d1320; border: 1px solid var(--border); color: var(--muted); }
  .pill.active_pir { color: var(--blue); border-color: var(--blue); background: rgba(59,130,246,0.12); }
  .pill.active_fire { color: var(--red); border-color: var(--red); background: rgba(239,68,68,0.15); }
  .pill.active_temp { color: var(--yellow); border-color: var(--yellow); background: rgba(245,158,11,0.15); }
  .log_box { background: #080b12; border: 1px solid var(--border); border-radius: 10px; padding: 10px; height: 95px; overflow-y: auto; font-family: monospace; font-size: 0.78rem; color: #94a3b8; line-height: 1.45; }
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <div>
      <h1>FACILITY ACCESS & SAFETY</h1>
      <div style="font-size:0.75rem;color:var(--muted);">ESP32 Real_Time Industrial Controller</div>
    </div>
    <span class="badge" id="connBadge">ONLINE</span>
  </div>

  <div class="alert_banner" id="fireBanner">CRITICAL FIRE OVERRIDE _ EVACUATION GATE OPEN</div>

  <div class="card">
    <div class="card_title">Gate Actuator & Traffic Signal</div>
    <div class="gate_visual">
      <div class="traffic_box">
        <div class="bulb red" id="bRed"></div>
        <div class="bulb yellow" id="bYel"></div>
        <div class="bulb green" id="bGrn"></div>
      </div>
      <svg width="190" height="110" viewBox="0 0 190 110">
        <rect x="10" y="90" width="170" height="8" rx="4" fill="#1e293b"/>
        <rect x="22" y="45" width="22" height="48" rx="4" fill="#3b82f6"/>
        <g id="barrierArm" style="transform-origin: 33px 54px; transition: transform 0.5s ease;">
          <rect x="30" y="50" width="135" height="8" rx="4" fill="#f8fafc"/>
          <rect x="55" y="50" width="18" height="8" fill="#ef4444"/>
          <rect x="95" y="50" width="18" height="8" fill="#ef4444"/>
          <rect x="135" y="50" width="18" height="8" fill="#ef4444"/>
        </g>
        <circle cx="33" cy="54" r="6" fill="#0f172a" stroke="#fff" stroke-width="2"/>
      </svg>
    </div>
    <div class="status_text" id="stateLabel" style="color:var(--blue);">GATE CLOSED (SECURE)</div>
  </div>

  <div class="card">
    <div class="card_title">Environment Telemetry (DHT11)</div>
    <div class="grid_2">
      <div class="metric">
        <div class="metric_lbl">TEMPERATURE</div>
        <div class="metric_val" id="tempVal">__.__ &deg;C</div>
      </div>
      <div class="metric">
        <div class="metric_lbl">HUMIDITY</div>
        <div class="metric_val" id="humVal">__ %</div>
      </div>
    </div>
    <canvas id="envChart" width="460" height="120" style="width:100%;height:120px;margin-top:12px;background:#080b12;border:1px solid #1f2b44;border-radius:10px;"></canvas>
    <div style="display:flex;justify-content:space-between;font-size:0.72rem;color:#8b9bb4;margin-top:6px;">
      <span style="color:#3b82f6;">&#9632; Temp (0&ndash;50 &deg;C)</span>
      <span>Rolling 30 Samples</span>
      <span style="color:#10b981;">&#9632; Humidity (0&ndash;100 %)</span>
    </div>
  </div>

  <div class="card">
    <div class="card_title">Live Sensor Matrix</div>
    <div class="pills">
      <div class="pill" id="pirPill">PIR: CLEAR</div>
      <div class="pill" id="flamePill">FLAME: SAFE</div>
      <div class="pill" id="tempPill">THERMAL: OK</div>
    </div>
  </div>

  <div class="card">
    <div class="card_title">Remote Gate Override</div>
    <div class="btn_row">
      <button class="btn_open" onclick="sendCmd('/open')">OPEN GATE</button>
      <button class="btn_close" onclick="sendCmd('/close')">CLOSE GATE</button>
    </div>
  </div>

  <div class="card" style="margin-bottom:0;">
    <div class="card_title">System Event Log</div>
    <div class="log_box" id="logBox"></div>
  </div>
</div>

<script>
let lastState = "";
const tempHist = [];
const humHist = [];

function addLog(msg) {
  const box = document.getElementById('logBox');
  const time = new Date().toLocaleTimeString();
  box.innerHTML = '<div>[' + time + '] ' + msg + '</div>' + box.innerHTML;
}

function sendCmd(url) {
  fetch(url).then(function() { updateStatus(); });
}

function drawChart(t, h) {
  tempHist.push(t);
  humHist.push(h);
  if (tempHist.length > 30) {
    tempHist.shift();
    humHist.shift();
  }

  const c = document.getElementById('envChart');
  const ctx = c.getContext('2d');
  const w = c.width;
  const ht = c.height;

  ctx.clearRect(0, 0, w, ht);

  ctx.strokeStyle = '#1f2b44';
  ctx.lineWidth = 1;
  for (let i = 1; i <= 3; i++) {
    let y = (ht / 4) * i;
    ctx.beginPath();
    ctx.moveTo(0, y);
    ctx.lineTo(w, y);
    ctx.stroke();
  }

  function plotLine(arr, maxVal, color) {
    if (arr.length < 2) return;
    ctx.strokeStyle = color;
    ctx.lineWidth = 2.5;
    ctx.beginPath();
    for (let i = 0; i < arr.length; i++) {
      let x = (i / 29) * (w - 20) + 10;
      let clamped = Math.max(0, Math.min(maxVal, arr[i]));
      let y = ht - 10 - (clamped / maxVal) * (ht - 20);
      if (i === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    }
    ctx.stroke();
  }

  plotLine(tempHist, 50, '#3b82f6');
  plotLine(humHist, 100, '#10b981');
}

function updateStatus() {
  fetch('/api/status')
    .then(function(r) { return r.text(); })
    .then(function(txt) {
      const parts = txt.split(',');
      const st = parts[0];
      const temp = parseFloat(parts[1]);
      const hum = parseFloat(parts[2]);
      const pirActive = (parts[3] === '1');
      const fireActive = (parts[4] === '1');

      document.getElementById('connBadge').innerText = 'ONLINE';
      document.getElementById('connBadge').style.color = '#10b981';
      document.getElementById('tempVal').innerHTML = temp.toFixed(1) + ' &deg;C';
      document.getElementById('humVal').innerText = Math.round(hum) + ' %';
      drawChart(temp, hum);

      const arm = document.getElementById('barrierArm');
      const lbl = document.getElementById('stateLabel');
      const banner = document.getElementById('fireBanner');
      const bR = document.getElementById('bRed');
      const bY = document.getElementById('bYel');
      const bG = document.getElementById('bGrn');

      bR.className = 'bulb red';
      bY.className = 'bulb yellow';
      bG.className = 'bulb green';
      banner.style.display = 'none';

      if (st === 'FIRE') {
        arm.style.transform = 'rotate(-75deg)';
        lbl.innerText = 'FIRE ALARM _ EVACUATION OPEN';
        lbl.style.color = '#ef4444';
        banner.style.display = 'block';
        bR.classList.add('on');
      } else if (st === 'OPEN_MOTION' || st === 'OPEN_MANUAL') {
        arm.style.transform = 'rotate(-75deg)';
        lbl.innerText = (st === 'OPEN_MOTION') ? 'GATE OPEN (PIR MOTION)' : 'GATE OPEN (MANUAL)';
        lbl.style.color = '#10b981';
        bG.classList.add('on');
      } else if (st === 'WARN') {
        arm.style.transform = 'rotate(-75deg)';
        lbl.innerText = 'WARNING _ GATE CLOSING...';
        lbl.style.color = '#f59e0b';
        bY.classList.add('on');
      } else {
        arm.style.transform = 'rotate(0deg)';
        lbl.innerText = 'GATE CLOSED (SECURE)';
        lbl.style.color = '#3b82f6';
        bR.classList.add('on');
      }

      const pir = document.getElementById('pirPill');
      pir.innerText = pirActive ? 'PIR: MOTION' : 'PIR: CLEAR';
      pir.className = pirActive ? 'pill active_pir' : 'pill';

      const flm = document.getElementById('flamePill');
      flm.innerText = fireActive ? 'FLAME: ALERT!' : 'FLAME: SAFE';
      flm.className = fireActive ? 'pill active_fire' : 'pill';

      const tmp = document.getElementById('tempPill');
      tmp.innerText = (temp > 30) ? 'THERMAL: HIGH' : 'THERMAL: OK';
      tmp.className = (temp > 30) ? 'pill active_temp' : 'pill';

      if (st !== lastState) {
        addLog('State changed -> ' + st);
        lastState = st;
      }
    })
    .catch(function() {
      document.getElementById('connBadge').innerText = 'OFFLINE';
      document.getElementById('connBadge').style.color = '#ef4444';
    });
}

setInterval(updateStatus, 800);
updateStatus();
</script>
</body>
</html>
)rawliteral";

// ================= HARDWARE HELPERS =================
void writeServoRaw(int angle) {
  int pulseUs = map(angle, 0, 180, 500, 2400);
  uint32_t duty = (uint32_t)((pulseUs / 20000.0) * 65535);
  ledcWrite(SERVO_PIN, duty);
}

// Smooth non-blocking servo acceleration ramp
void updateServoSmooth() {
  if (currentServoAngle == targetServoAngle) return;
  if (millis() - lastServoStep >= 12) {
    lastServoStep = millis();
    if (currentServoAngle < targetServoAngle) {
      currentServoAngle += 2;
      if (currentServoAngle > targetServoAngle) currentServoAngle = targetServoAngle;
    } else {
      currentServoAngle -= 2;
      if (currentServoAngle < targetServoAngle) currentServoAngle = targetServoAngle;
    }
    writeServoRaw(currentServoAngle);
  }
}

void setTrafficLight1(bool r, bool y, bool g) {
  digitalWrite(TL1_RED, r);
  digitalWrite(TL1_YELLOW, y);
  digitalWrite(TL1_GREEN, g);
}

bool readDHT11(float &temperature, float &humidity) {
  uint8_t dhtData[5] = {0, 0, 0, 0, 0};

  pinMode(DHT_PIN, OUTPUT);
  digitalWrite(DHT_PIN, LOW);
  delay(20);
  digitalWrite(DHT_PIN, HIGH);
  delayMicroseconds(30);
  pinMode(DHT_PIN, INPUT_PULLUP);

  if (pulseIn(DHT_PIN, HIGH, 250) == 0) return false;

  for (int i = 0; i < 40; i++) {
    uint32_t pulseWidth = pulseIn(DHT_PIN, HIGH, 150);
    if (pulseWidth == 0) return false;
    if (pulseWidth > 40) {
      dhtData[i / 8] |= (1 << (7 - (i % 8)));
    }
  }

  uint8_t sum = dhtData[0] + dhtData[1] + dhtData[2] + dhtData[3];
  if (sum != dhtData[4]) return false;

  humidity = dhtData[0] + (dhtData[1] * 0.1);
  temperature = dhtData[2] + (dhtData[3] * 0.1);
  return true;
}

// ================= API & ROUTES =====================
void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  String st = "CLOSED";
  if (currentState == STATE_FIRE_ALARM) st = "FIRE";
  else if (currentState == STATE_OPEN_MOTION) st = "OPEN_MOTION";
  else if (currentState == STATE_OPEN_MANUAL) st = "OPEN_MANUAL";
  else if (currentState == STATE_CLOSING_WARN) st = "WARN";

  bool fire = (digitalRead(FLAME_PIN) == LOW);
  bool pir = (digitalRead(PIR_PIN) == HIGH);

  String payload = st + "," + String(currentTemp, 1) + "," + String(currentHum, 0) + "," + String(pir ? 1 : 0) + "," + String(fire ? 1 : 0);
  server.send(200, "text/plain", payload);
}

void handleOpen() {
  manualGateOpen = true;
  server.send(200, "text/plain", "OK");
}

void handleClose() {
  manualGateOpen = false;
  server.send(200, "text/plain", "OK");
}

// ================= SETUP & LOOP =====================
void setup() {
  Serial.begin(115200);

  pinMode(TL1_RED, OUTPUT);
  pinMode(TL1_YELLOW, OUTPUT);
  pinMode(TL1_GREEN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(FLAME_PIN, INPUT);

  ledcAttach(SERVO_PIN, 50, 16);
  writeServoRaw(40);
  setTrafficLight1(true, false, false);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi_Fi");
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 12) {
    delay(500);
    Serial.print(".");
    tries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(LED_BLUE, HIGH);
    Serial.println("\nDashboard Live! Open in browser:");
    Serial.println(WiFi.localIP());
    server.on("/", handleRoot);
    server.on("/api/status", handleStatus);
    server.on("/open", handleOpen);
    server.on("/close", handleClose);
    server.begin();
  } else {
    Serial.println("\nOffline Mode Active.");
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
    digitalWrite(LED_BLUE, HIGH);
  } else {
    digitalWrite(LED_BLUE, LOW);
  }

  if (millis() - lastDhtRead >= 2500) {
    lastDhtRead = millis();
    float t = 0, h = 0;
    if (readDHT11(t, h)) {
      currentTemp = t;
      currentHum = h;
      digitalWrite(LED_YELLOW, (currentTemp > 30.0) ? HIGH : LOW);
    }
  }

  bool fireDetected = (digitalRead(FLAME_PIN) == HIGH);
  bool motionDetected = (digitalRead(PIR_PIN) == HIGH);

  if (fireDetected) {
    currentState = STATE_FIRE_ALARM;
  } else {
    if (currentState == STATE_FIRE_ALARM) currentState = STATE_CLOSED;

    if (manualGateOpen) {
      currentState = STATE_OPEN_MANUAL;
    } else if (motionDetected) {
      currentState = STATE_OPEN_MOTION;
    } else if (currentState == STATE_OPEN_MOTION || currentState == STATE_OPEN_MANUAL) {
      currentState = STATE_CLOSING_WARN;
      stateTimer = millis();
    } else if (currentState == STATE_CLOSING_WARN) {
      if (millis() - stateTimer >= 1500) currentState = STATE_CLOSED;
    }
  }

  switch (currentState) {
    case STATE_FIRE_ALARM:
      targetServoAngle = 140;
      digitalWrite(LED_GREEN, LOW);
      digitalWrite(LED_RED, HIGH);
      if (millis() - lastBlink >= 250) {
        lastBlink = millis();
        blinkState = !blinkState;
        digitalWrite(BUZZER_PIN, blinkState);
        setTrafficLight1(blinkState, false, false);
      }
      break;

    case STATE_OPEN_MOTION:
    case STATE_OPEN_MANUAL:
      targetServoAngle = 130;
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, HIGH);
      setTrafficLight1(false, false, true);
      break;

    case STATE_CLOSING_WARN:
      targetServoAngle = 130;
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, HIGH);
      setTrafficLight1(false, true, false);
      break;

    case STATE_CLOSED:
      targetServoAngle = 40;
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_RED, LOW);
      digitalWrite(LED_GREEN, HIGH);
      setTrafficLight1(true, false, false);
      break;
  }

  updateServoSmooth();
}
