/*
  YBS ESP32 Environmental Monitoring Dashboard
  Board: ESP32 Dev Module (ESP32 DevKit V1)

  Sensors:
    Flame sensor DO  -> GPIO 26
    MQ-135 AO        -> GPIO 35 (ADC1, input only)
    Soil sensor AO   -> GPIO 32
    MQ-9 AO          -> GPIO 34 (optional; set USE_MQ9 to false if unused)
    DHT11 DATA       -> GPIO 4

  IMPORTANT:
    - All sensor grounds must connect to ESP32 GND.
    - ESP32 GPIO inputs must never receive more than 3.3 V.
    - MQ sensors often need 5 V for their heater, but their AO must be
      verified/limited to <= 3.3 V before connecting to ESP32.
    - Raw MQ ADC values are NOT ppm and are not certified gas measurements.
    - Flame sensors are indicators, not certified fire alarms.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <math.h>

// =============== CONFIGURATION ===============
const char* WIFI_NAME = "YBS";
const char* WIFI_PASSWORD = "7666421674";

#define FLAME_PIN   26
#define MQ135_PIN   35
#define SOIL_PIN    32
#define MQ9_PIN     34
#define DHT_PIN     4
#define DHT_TYPE    DHT11

const bool USE_MQ9 = true;

// Many LM393 flame modules output LOW when flame is detected.
// If your module behaves oppositely, change LOW to HIGH.
const int FLAME_ACTIVE_LEVEL = LOW;

// Replace these after measuring your own soil sensor's dry and wet values.
const int SOIL_DRY = 3000;
const int SOIL_WET = 1400;

const unsigned long SENSOR_INTERVAL_MS = 2000;
const unsigned long WIFI_RETRY_MS = 10000;

// =============== OBJECTS / STATE ===============
DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

float temperatureC = NAN;
float humidityPct = NAN;
int mq9Raw = 0;
int mq135Raw = 0;
int soilRaw = 0;
int soilPercent = 0;
bool flameDetected = false;
bool sensorReadComplete = false;

unsigned long lastSensorRead = 0;
unsigned long lastWiFiRetry = 0;

// =============== HELPERS ===============
int readAnalogAverage(uint8_t pin, uint8_t samples = 12) {
  uint32_t total = 0;
  for (uint8_t i = 0; i < samples; i++) {
    total += analogRead(pin);
    delay(2);
  }
  return total / samples;
}

int calculateSoilPercent(int raw) {
  if (SOIL_DRY == SOIL_WET) return 0;
  // Assumes ADC value falls as soil gets wetter.
  long pct = (long)(SOIL_DRY - raw) * 100L / (SOIL_DRY - SOIL_WET);
  return (int)constrain(pct, 0L, 100L);
}

void readSensors() {
  mq135Raw = readAnalogAverage(MQ135_PIN);
  soilRaw = readAnalogAverage(SOIL_PIN);

  if (USE_MQ9) {
    mq9Raw = readAnalogAverage(MQ9_PIN);
  }

  flameDetected = (digitalRead(FLAME_PIN) == FLAME_ACTIVE_LEVEL);

  // DHT11 should not be queried too frequently.
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) temperatureC = t;
  if (!isnan(h)) humidityPct = h;

  soilPercent = calculateSoilPercent(soilRaw);
  sensorReadComplete = true;
  lastSensorRead = millis();

  Serial.printf("Flame DO=%d | Flame=%s | MQ135=%d | Soil raw=%d | Soil=%d%%",
                digitalRead(FLAME_PIN),
                flameDetected ? "DETECTED" : "clear",
                mq135Raw, soilRaw, soilPercent);
  if (USE_MQ9) Serial.printf(" | MQ9=%d", mq9Raw);
  if (!isnan(temperatureC)) Serial.printf(" | Temp=%.1f C", temperatureC);
  if (!isnan(humidityPct)) Serial.printf(" | Humidity=%.1f%%", humidityPct);
  Serial.println();
}

String jsonFloatOrNull(float value, uint8_t decimals = 1) {
  if (isnan(value)) return "null";
  return String(value, decimals);
}

void handleReadings() {
  // Return last sampled values; sensor reads happen on a fixed interval.
  String json = "{";
  json += "\"temperature\":" + jsonFloatOrNull(temperatureC) + ",";
  json += "\"humidity\":" + jsonFloatOrNull(humidityPct) + ",";
  json += "\"mq9\":" + String(mq9Raw) + ",";
  json += "\"mq9Enabled\":" + String(USE_MQ9 ? "true" : "false") + ",";
  json += "\"mq135\":" + String(mq135Raw) + ",";
  json += "\"soilRaw\":" + String(soilRaw) + ",";
  json += "\"soilPercent\":" + String(soilPercent) + ",";
  json += "\"flame\":" + String(flameDetected ? "true" : "false") + ",";
  json += "\"flameRaw\":" + String(digitalRead(FLAME_PIN)) + ",";
  json += "\"wifiConnected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"uptimeSeconds\":" + String(millis() / 1000) + ",";
  json += "\"sampled\":" + String(sensorReadComplete ? "true" : "false");
  json += "}";

  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.send(200, "application/json", json);
}

void handleDiagnostics() {
  String json = "{";
  json += "\"flamePin\":26,";
  json += "\"flameDigital\":" + String(digitalRead(FLAME_PIN)) + ",";
  json += "\"mq135Pin\":35,";
  json += "\"mq135Raw\":" + String(analogRead(MQ135_PIN)) + ",";
  json += "\"soilPin\":32,";
  json += "\"soilRaw\":" + String(analogRead(SOIL_PIN)) + ",";
  json += "\"mq9Pin\":34,";
  json += "\"mq9Raw\":" + String(USE_MQ9 ? analogRead(MQ9_PIN) : -1) + ",";
  json += "\"wifiStatus\":" + String((int)WiFi.status()) + ",";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\"";
  json += "}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>YBS | ESP32 Sensor Hub</title>
<style>
:root{color-scheme:dark;--bg:#080d19;--panel:#111a2b;--line:#263650;--text:#edf4ff;--muted:#91a4c0;--cyan:#48d9ff;--green:#42e6a4;--red:#ff5576;--amber:#ffbd66}
*{box-sizing:border-box}
body{margin:0;background:radial-gradient(ellipse at top,#142442 0%,var(--bg) 65%);color:var(--text);font-family:Inter,Segoe UI,Arial,sans-serif;min-height:100vh}
header{padding:22px 5%;border-bottom:1px solid var(--line);display:flex;align-items:center;justify-content:space-between;gap:14px;flex-wrap:wrap;background:#0b1323cc}
.brand{display:flex;align-items:center;gap:12px}.logo{width:45px;height:45px;border-radius:14px;display:grid;place-items:center;color:#07111f;font-weight:900;font-size:20px;background:linear-gradient(135deg,var(--cyan),#9b8cff)}
h1{font-size:20px;margin:0 0 5px}.sub,.muted{color:var(--muted);font-size:12px}
.pill{display:flex;align-items:center;gap:9px;border:1px solid var(--line);padding:10px 14px;border-radius:25px;font-size:12px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--amber)}main{max-width:1250px;margin:auto;padding:30px 5% 44px}
.eyebrow{color:var(--cyan);font-size:11px;letter-spacing:2px;text-transform:uppercase;font-weight:700}h2{font-size:clamp(26px,4vw,36px);margin:10px 0}
.intro{color:var(--muted);line-height:1.7;font-size:14px}.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px;margin-top:26px}
.card{background:linear-gradient(145deg,#141f33,#0e1728);border:1px solid var(--line);border-radius:19px;padding:21px;min-width:0;box-shadow:0 12px 35px #0002}
.head{display:flex;justify-content:space-between;align-items:center;gap:8px}.ico{width:42px;height:42px;border-radius:13px;background:#48d9ff15;display:grid;place-items:center;font-size:21px}
.tag{font-size:10px;color:var(--muted);border:1px solid var(--line);border-radius:20px;padding:6px 8px}.name{font-size:14px;font-weight:650;margin-top:17px}
.valrow{display:flex;align-items:baseline;gap:7px;margin:9px 0}.value{font-size:36px;font-weight:750;letter-spacing:-1px;overflow-wrap:anywhere}.unit{font-size:13px;color:var(--muted)}
.desc{font-size:12px;color:var(--muted);margin-top:9px}.bar{height:5px;border-radius:5px;background:#26334a;margin-top:15px;overflow:hidden}.fill{height:100%;width:0;background:linear-gradient(90deg,var(--cyan),var(--green));transition:width .3s}
.status{display:inline-flex;border-radius:20px;background:#42e6a415;color:var(--green);padding:8px 10px;font-size:12px;margin-top:13px}.alert{background:#ff55761c;color:var(--red)}.warn{background:#ffbd6618;color:var(--amber)}
.notice{margin-top:22px;padding:16px 18px;border-radius:15px;border:1px solid var(--line);background:#101a2b;color:var(--muted);font-size:12px;line-height:1.8}.notice strong{color:var(--text)}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:16px}button{background:#16243a;color:var(--text);border:1px solid var(--line);border-radius:10px;padding:10px 13px;cursor:pointer}button:hover{border-color:var(--cyan)}
pre{white-space:pre-wrap;word-break:break-word;color:#c6d6ef;font-size:12px}.footer{border-top:1px solid var(--line);padding-top:18px;margin-top:28px;display:flex;justify-content:space-between;gap:10px;flex-wrap:wrap;color:var(--muted);font-size:11px}
@media(max-width:850px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}}@media(max-width:540px){header{padding:18px 5%}.grid{grid-template-columns:1fr}.value{font-size:33px}}
</style>
</head>
<body>
<header>
 <div class="brand"><div class="logo">Y</div><div><h1>YBS Sensor Hub</h1><div class="sub">ESP32 Environmental Monitoring</div></div></div>
 <div class="pill"><span class="dot" id="dot"></span><span id="conn">Connecting to ESP32…</span></div>
</header>
<main>
 <div class="eyebrow">Live monitoring system</div><h2>Environment Overview</h2>
 <p class="intro">Live sensor readings refresh every 2 seconds. ADC values are raw readings, not calibrated gas concentrations.</p>
 <section class="grid">
  <article class="card"><div class="head"><div class="ico">🌡️</div><span class="tag">DHT11 · GPIO 4</span></div><div class="name">Temperature</div><div class="valrow"><span class="value" id="temp">--</span><span class="unit">°C</span></div><div class="desc">Ambient temperature</div><div class="status" id="dhtStatus">Waiting for data</div></article>
  <article class="card"><div class="head"><div class="ico">💧</div><span class="tag">DHT11 · GPIO 4</span></div><div class="name">Air Humidity</div><div class="valrow"><span class="value" id="hum">--</span><span class="unit">%</span></div><div class="bar"><div class="fill" id="humBar"></div></div><div class="desc">Relative humidity</div></article>
  <article class="card" id="mq9Card"><div class="head"><div class="ico">🫧</div><span class="tag">MQ-9 · GPIO 34</span></div><div class="name">MQ-9 Sensor</div><div class="valrow"><span class="value" id="mq9">--</span><span class="unit">ADC</span></div><div class="bar"><div class="fill" id="mq9Bar"></div></div><div class="desc">Raw analog reading (0–4095)</div></article>
  <article class="card"><div class="head"><div class="ico">🌫️</div><span class="tag">MQ-135 · GPIO 35</span></div><div class="name">Air Quality Sensor</div><div class="valrow"><span class="value" id="mq135">--</span><span class="unit">ADC</span></div><div class="bar"><div class="fill" id="mq135Bar"></div></div><div class="desc">Raw analog reading (0–4095)</div><div class="status" id="mq135Status">Waiting for data</div></article>
  <article class="card"><div class="head"><div class="ico">🌱</div><span class="tag">SOIL · GPIO 32</span></div><div class="name">Soil Wetness</div><div class="valrow"><span class="value" id="soilPct">--</span><span class="unit">%</span></div><div class="bar"><div class="fill" id="soilBar"></div></div><div class="status" id="soilStatus">Waiting for data</div><div class="desc">Estimated wetness; calibrate dry/wet endpoints</div><div class="desc">Raw ADC: <b id="soilRaw">--</b></div></article>
  <article class="card"><div class="head"><div class="ico">🔥</div><span class="tag">FLAME · GPIO 26</span></div><div class="name">Flame Sensor</div><div class="valrow"><span class="value" id="flameIcon">◉</span></div><div class="status" id="flameStatus">Waiting for data</div><div class="desc">Digital output: <b id="flameRaw">--</b></div></article>
 </section>
 <div class="notice"><strong>Diagnostics & safety</strong><br>MQ-9/MQ-135 show raw ADC only, not ppm. Soil percentage depends on calibration. Never feed more than 3.3 V into ESP32 GPIO/ADC pins. MQ modules may need 5 V heater power; verify AO voltage before connecting. This flame sensor is not a certified fire alarm.</div>
 <div class="actions"><button onclick="refreshNow()">Refresh readings</button><button onclick="loadDiagnostics()">Show diagnostics</button><button onclick="copyIP()">Show dashboard URL</button></div>
 <pre id="diag" hidden></pre>
 <div class="footer"><span>YBS • ESP32 Sensor Hub</span><span>Last update: <span id="last">Waiting…</span></span><span>IP: <span id="ip">--</span></span></div>
</main>
<script>
const $=id=>document.getElementById(id);
function bar(id,n){$(id).style.width=Math.max(0,Math.min(100,Number(n)||0))+'%'}
function status(id,text,kind=''){ $(id).textContent=text; $(id).className='status '+kind; }
async function refreshNow(){
 try{
  const r=await fetch('/readings?ts='+Date.now(),{cache:'no-store'}); if(!r.ok) throw Error('HTTP '+r.status);
  const d=await r.json();
  $('conn').textContent=d.wifiConnected?'Connected · Live':'ESP32 server reachable'; $('dot').style.background=d.wifiConnected?'#42e6a4':'#ffbd66';
  $('temp').textContent=d.temperature===null?'--':Number(d.temperature).toFixed(1);
  $('hum').textContent=d.humidity===null?'--':Number(d.humidity).toFixed(1);
  $('dhtStatus').textContent=(d.temperature===null||d.humidity===null)?'DHT11 read failed':'Sensor online';
  $('mq9').textContent=d.mq9Enabled?d.mq9:'Disabled'; $('mq9Card').style.opacity=d.mq9Enabled?'1':'.55';
  $('mq135').textContent=d.mq135; $('soilRaw').textContent=d.soilRaw; $('soilPct').textContent=d.soilPercent;
  $('flameRaw').textContent=d.flameRaw; $('ip').textContent=d.ip||'--';
  bar('humBar',d.humidity); bar('mq9Bar',d.mq9/4095*100); bar('mq135Bar',d.mq135/4095*100); bar('soilBar',d.soilPercent);
  status('mq135Status',d.mq135===0?'Check AO wiring / power':d.mq135>=4090?'Near ADC maximum; check voltage':'Raw ADC reading available',d.mq135===0||d.mq135>=4090?'warn':'');
  let soilLabel=d.soilPercent<30?'DRY':d.soilPercent>=70?'WET':'MODERATE';
  status('soilStatus',soilLabel+' · '+d.soilPercent+'%');
  if(d.flame){$('flameIcon').textContent='🔥';status('flameStatus','Flame detected','alert')}
  else{$('flameIcon').textContent='◉';status('flameStatus','No flame detected')}
  $('last').textContent=new Date().toLocaleTimeString();
 }catch(e){$('conn').textContent='Connection lost';$('dot').style.background='#ff5576';$('last').textContent='Request failed — check ESP32 IP and Wi-Fi';}
}
async function loadDiagnostics(){
 try{const r=await fetch('/diagnostics?ts='+Date.now(),{cache:'no-store'});const d=await r.json();$('diag').hidden=false;$('diag').textContent=JSON.stringify(d,null,2)}
 catch(e){$('diag').hidden=false;$('diag').textContent='Could not load diagnostics. Check the dashboard connection.'}
}
function copyIP(){const u='http://'+location.host;alert('Dashboard URL: '+u)}
refreshNow();setInterval(refreshNow,2000);
</script>
</body>
</html>
)HTML";

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\nYBS ESP32 Sensor Hub booting...");

  pinMode(FLAME_PIN, INPUT);
  analogReadResolution(12);

  // ESP32 ADC1 pins. GPIO 35 and 34 are input-only, suitable for analog input.
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);
  if (USE_MQ9) analogSetPinAttenuation(MQ9_PIN, ADC_11db);

  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("Wi-Fi connected.");
    Serial.print("Network: "); Serial.println(WIFI_NAME);
    Serial.print("Dashboard: http://"); Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi not connected yet; will retry. Check SSID/password and use a 2.4 GHz network.");
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/readings", HTTP_GET, handleReadings);
  server.on("/diagnostics", HTTP_GET, handleDiagnostics);
  server.begin();
  Serial.println("HTTP server started.");

  readSensors();
}

void loop() {
  server.handleClient();

  if (millis() - lastSensorRead >= SENSOR_INTERVAL_MS) {
    readSensors();
  }

  if (WiFi.status() != WL_CONNECTED && millis() - lastWiFiRetry >= WIFI_RETRY_MS) {
    lastWiFiRetry = millis();
    Serial.println("Wi-Fi reconnect attempt...");
    WiFi.disconnect();
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  }

  delay(2);
}
