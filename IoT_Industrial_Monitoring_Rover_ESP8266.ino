/*
  IoT-Based Industrial Monitoring Rover
  Board: NodeMCU ESP8266
  Sensors:
    Soil Moisture DO -> D1
    DHT11 DATA       -> D2
    MQ135 DO         -> D3
    MQ9 DO           -> D4
    Flame DO         -> D5

  IMPORTANT:
  - Digital outputs provide threshold/status only, not PPM values.
  - D3/GPIO0 and D4/GPIO2 are boot-strap pins. Ensure modules do not
    hold them LOW during boot.
  - Use 3.3V-compatible logic on every ESP8266 GPIO.
  - Report uses browser Print -> Save as PDF and stores up to 10 minutes
    of readings in the open dashboard tab.
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define SOIL_PIN   D1
#define DHT_PIN    D2
#define MQ135_PIN  D3
#define MQ9_PIN    D4
#define FLAME_PIN  D5

#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);
ESP8266WebServer server(80);

// Most LM393-style modules are active LOW.
// Change these constants if your modules behave in the opposite way.
const uint8_t SENSOR_ACTIVE_LEVEL = LOW;
const uint8_t FLAME_ACTIVE_LEVEL  = LOW;

float temperatureC = NAN;
float humidity = NAN;
bool soilWet = false;
bool airAlert = false;
bool gasAlert = false;
bool flameDetected = false;

unsigned long lastDhtRead = 0;
const unsigned long DHT_INTERVAL = 2000;

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<meta name="theme-color" content="#101827">
<title>Industrial Monitoring Rover</title>
<style>
:root{--bg:#f3f6fb;--panel:#fff;--ink:#172338;--muted:#718096;--line:#e7edf5;--nav:#101827;--blue:#2563eb;--cyan:#0891b2;--green:#16a34a;--red:#dc2626;--amber:#d97706}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--ink);font-family:Inter,Segoe UI,Arial,sans-serif}
header{background:var(--nav);color:#fff;padding:18px 5%;display:flex;align-items:center;justify-content:space-between;gap:18px;flex-wrap:wrap}
.brand{display:flex;align-items:center;gap:12px}.brand-icon{width:43px;height:43px;border-radius:13px;background:#1d4ed8;display:grid;place-items:center;font-size:22px}
.brand h1{font-size:17px;margin:0}.brand small{color:#a9b8ce;font-size:11px;letter-spacing:1.2px}
nav{display:flex;gap:8px;flex-wrap:wrap}nav button{border:0;background:transparent;color:#cbd5e1;padding:10px 15px;border-radius:8px;cursor:pointer;font-weight:600}
nav button.active,nav button:hover{background:#26364e;color:white}
main{max-width:1240px;margin:0 auto;padding:30px 22px 50px}
.hero{background:linear-gradient(115deg,#14243b,#1d4ed8);color:white;border-radius:18px;padding:28px 30px;margin-bottom:24px;display:flex;justify-content:space-between;align-items:center;gap:20px;flex-wrap:wrap;box-shadow:0 12px 30px #1e3a8a20}
.eyebrow{font-size:11px;letter-spacing:2px;text-transform:uppercase;color:#bfdbfe;font-weight:700}
.hero h2{font-size:clamp(23px,3vw,32px);margin:9px 0}.hero p{margin:0;color:#dbeafe;max-width:650px;line-height:1.6}
.connection{display:flex;align-items:center;gap:9px;background:#ffffff18;padding:11px 15px;border:1px solid #ffffff30;border-radius:30px;font-size:13px}
.dot{width:9px;height:9px;border-radius:50%;background:#f59e0b}.dot.online{background:#4ade80;box-shadow:0 0 0 4px #4ade8030}
.section-head{display:flex;justify-content:space-between;align-items:end;gap:12px;flex-wrap:wrap;margin:26px 0 15px}
.section-head h3{margin:0;font-size:19px}.section-head p{margin:5px 0 0;color:var(--muted);font-size:13px}
.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:15px;padding:20px;box-shadow:0 4px 15px #17233808;min-width:0}
.card-top{display:flex;justify-content:space-between;align-items:center;gap:10px}
.sensor-icon{width:42px;height:42px;border-radius:12px;background:#eff6ff;display:grid;place-items:center;font-size:21px}
.pill{font-size:11px;font-weight:700;padding:6px 9px;border-radius:20px;background:#f1f5f9;color:#64748b}
.pill.good{background:#dcfce7;color:#166534}.pill.warn{background:#fee2e2;color:#991b1b}.pill.neutral{background:#e0f2fe;color:#075985}
.card h4{margin:17px 0 5px;font-size:14px;color:#526176}
.value{font-size:30px;font-weight:750;letter-spacing:-1px;margin:0}.unit{font-size:14px;color:var(--muted);font-weight:500;letter-spacing:0}
.sub{font-size:12px;color:var(--muted);margin:8px 0 0}
.metric-bar{height:5px;background:#edf1f7;border-radius:10px;margin-top:17px;overflow:hidden}.metric-bar span{display:block;height:100%;width:0;background:var(--blue);border-radius:10px;transition:width .3s}
.actions{display:flex;gap:10px;flex-wrap:wrap}
.btn{border:0;border-radius:9px;padding:11px 16px;font-weight:700;cursor:pointer;font-size:13px}
.btn-primary{background:var(--blue);color:white}.btn-light{background:white;color:#334155;border:1px solid var(--line)}
.table-wrap{overflow-x:auto;background:white;border:1px solid var(--line);border-radius:14px}
table{border-collapse:collapse;width:100%;min-width:700px;font-size:13px}
th,td{text-align:left;padding:13px 15px;border-bottom:1px solid var(--line)}
th{background:#f8fafc;color:#526176;font-size:11px;text-transform:uppercase;letter-spacing:.6px}
tr:last-child td{border-bottom:0}
.note{background:#eff6ff;border:1px solid #dbeafe;padding:14px 16px;border-radius:12px;color:#1e40af;font-size:13px;line-height:1.6;margin-top:18px}
.about-grid{display:grid;grid-template-columns:1.1fr .9fr;gap:18px}
.about-card h3{margin-top:0}.about-card p{color:#64748b;line-height:1.75;font-size:14px}
.person{padding:14px 0;border-bottom:1px solid var(--line)}.person:last-child{border:0}.person strong{display:block;font-size:14px}.person span{font-size:13px;color:var(--muted)}
footer{text-align:center;color:#8190a5;font-size:12px;padding:22px;border-top:1px solid var(--line);background:white}
.page{display:none}.page.active{display:block}
.report-head{display:none}
@media(max-width:850px){.grid{grid-template-columns:repeat(2,minmax(0,1fr))}.about-grid{grid-template-columns:1fr}}
@media(max-width:540px){header{padding:14px 17px}main{padding:20px 14px 35px}.grid{grid-template-columns:1fr 1fr;gap:10px}.card{padding:14px}.value{font-size:24px}.hero{padding:22px 19px}.brand h1{font-size:14px}.grid .card:last-child{grid-column:auto}}
@media(max-width:370px){.grid{grid-template-columns:1fr}}
@media print{
  body{background:white;color:#111}header,footer,.hero,.actions,.section-head .no-print,.note,.no-print{display:none!important}
  main{max-width:none;padding:0}.page{display:none!important}#dashboard{display:block!important}
  .report-head{display:block;margin-bottom:18px}.report-head h2{margin:0 0 5px}
  .grid{grid-template-columns:repeat(3,1fr);gap:8px}.card{box-shadow:none;border:1px solid #bbb;break-inside:avoid;padding:12px}
  .table-wrap{overflow:visible;border:1px solid #aaa}table{min-width:0;font-size:9px}th,td{padding:6px 5px}
  th{background:#eee!important;-webkit-print-color-adjust:exact;print-color-adjust:exact}
  .section-head{margin:16px 0 8px}.section-head h3{font-size:14px}
  .value{font-size:20px}.sensor-icon{display:none}
  @page{size:A4 landscape;margin:12mm}
}
</style>
</head>
<body>
<header>
 <div class="brand"><div class="brand-icon">⚙</div><div><h1>INDUSTRIAL MONITORING ROVER</h1><small>IoT-BASED ENVIRONMENTAL MONITORING</small></div></div>
 <nav><button class="active" onclick="showPage('dashboard',this)">Dashboard</button><button onclick="showPage('about',this)">About Us</button></nav>
</header>
<main>
<section id="dashboard" class="page active">
 <div class="hero">
  <div><div class="eyebrow">Smart Industry • Live Monitoring</div><h2>Industrial Environment Dashboard</h2><p>Monitor environmental conditions and sensor alerts from your IoT-based Industrial Monitoring Rover in real time.</p></div>
  <div class="connection"><span class="dot" id="connectionDot"></span><span id="connectionText">Connecting to rover...</span></div>
 </div>
 <div class="section-head"><div><h3>Live Sensor Overview</h3><p>Sensor values refresh automatically every 2 seconds.</p></div><div class="actions no-print"><button class="btn btn-light" onclick="refreshData()">↻ Refresh</button><button class="btn btn-primary" onclick="printReport()">▤ Print 10-Minute Report</button></div></div>
 <div class="grid">
  <div class="card"><div class="card-top"><div class="sensor-icon">🌡️</div><span class="pill neutral">DHT11</span></div><h4>Temperature</h4><p class="value"><span id="temperature">--</span> <span class="unit">°C</span></p><p class="sub">Ambient temperature</p><div class="metric-bar"><span id="tempBar"></span></div></div>
  <div class="card"><div class="card-top"><div class="sensor-icon">💧</div><span class="pill neutral">DHT11</span></div><h4>Humidity</h4><p class="value"><span id="humidity">--</span> <span class="unit">%</span></p><p class="sub">Relative humidity</p><div class="metric-bar"><span id="humidityBar"></span></div></div>
  <div class="card"><div class="card-top"><div class="sensor-icon">🌱</div><span class="pill neutral">SOIL • D1</span></div><h4>Soil Moisture</h4><p class="value" id="soilValue">--</p><p class="sub" id="soilSub">Waiting for sensor data</p></div>
  <div class="card"><div class="card-top"><div class="sensor-icon">🌫️</div><span class="pill neutral">MQ135 • D3</span></div><h4>Air Quality Alert</h4><p class="value" id="airValue">--</p><p class="sub" id="airSub">Digital threshold status</p></div>
  <div class="card"><div class="card-top"><div class="sensor-icon">🧪</div><span class="pill neutral">MQ9 • D4</span></div><h4>Gas Detection</h4><p class="value" id="gasValue">--</p><p class="sub" id="gasSub">Digital threshold status</p></div>
  <div class="card"><div class="card-top"><div class="sensor-icon">🔥</div><span class="pill neutral">FLAME • D5</span></div><h4>Flame Detection</h4><p class="value" id="flameValue">--</p><p class="sub" id="flameSub">Fire sensor status</p></div>
 </div>
 <div class="section-head"><div><h3>Recent Monitoring History</h3><p>Recent samples collected in this browser tab (maximum 10 minutes).</p></div></div>
 <div class="table-wrap"><table><thead><tr><th>Time</th><th>Temperature</th><th>Humidity</th><th>Soil</th><th>MQ135</th><th>MQ9</th><th>Flame</th></tr></thead><tbody id="historyBody"><tr><td colspan="7">Waiting for readings...</td></tr></tbody></table></div>
 <div class="note">Report information: The report includes readings collected by this dashboard tab during the latest 10 minutes. Keep this page open to continue collecting samples. Use the browser print dialog and select <b>Save as PDF</b>.</div>
</section>

<section id="about" class="page">
 <div class="hero"><div><div class="eyebrow">Our Project • Our Team</div><h2>About the Project</h2><p>Bringing IoT technology and intelligent monitoring together for safer and smarter industrial environments.</p></div></div>
 <div class="about-grid">
  <div class="card about-card"><h3>About the Industrial Monitoring Rover</h3><p>The IoT-Based Industrial Monitoring Rover is an academic project developed to demonstrate real-time environmental monitoring using embedded systems and Internet of Things technology. The system uses sensors to monitor temperature, humidity, soil moisture, air-quality indicators, gas detection and flame conditions.</p><p>Sensor information is collected by the ESP8266 microcontroller and displayed on a responsive web dashboard hosted directly on the device. This project demonstrates the practical application of IoT in industrial monitoring and safety awareness.</p></div>
  <div class="card about-card"><h3>Project Credits</h3>
   <div class="person"><strong>Third Year Students</strong><span>Department of Computer Science, DYPTC</span></div>
   <div class="person"><strong>Valuable Support</strong><span>Dr. Ravi Patki • Head of Department, Computer Science</span></div>
   <div class="person"><strong>Under the Guidance of</strong><span>Prof. L. A. Sonnur</span></div>
   <div class="person"><strong>Institution</strong><span>Dr. D. Y. Patil Technical Campus (DYPTC)</span></div>
  </div>
 </div>
</section>
<div class="report-head"><h2>IoT-Based Industrial Monitoring Rover</h2><p>Last 10 Minutes Sensor Monitoring Report</p><p id="reportMeta"></p></div>
</main>
<footer>IoT-Based Industrial Monitoring Rover • Third Year Computer Science • DYPTC</footer>
<script>
const samples=[];
let latest=null;
function showPage(id,btn){
 document.querySelectorAll('.page').forEach(p=>p.classList.remove('active'));
 document.getElementById(id).classList.add('active');
 document.querySelectorAll('nav button').forEach(b=>b.classList.remove('active'));
 btn.classList.add('active');
}
function setStatus(id,text,type){
 const el=document.getElementById(id);el.textContent=text;el.className='pill '+type;
}
function yesNo(v){return v?'Detected':'Normal'}
function updateUI(d){
 latest=d;
 document.getElementById('temperature').textContent=d.temperature===null?'--':Number(d.temperature).toFixed(1);
 document.getElementById('humidity').textContent=d.humidity===null?'--':Number(d.humidity).toFixed(1);
 document.getElementById('tempBar').style.width=Math.max(0,Math.min(100,(Number(d.temperature)||0)/60*100))+'%';
 document.getElementById('humidityBar').style.width=Math.max(0,Math.min(100,Number(d.humidity)||0))+'%';
 document.getElementById('soilValue').textContent=d.soilWet?'WET':'DRY';
 document.getElementById('soilSub').textContent='Digital soil moisture output';
 document.getElementById('airValue').textContent=yesNo(d.airAlert);
 document.getElementById('airSub').textContent=d.airAlert?'Air quality threshold alert':'No threshold alert';
 document.getElementById('gasValue').textContent=yesNo(d.gasAlert);
 document.getElementById('gasSub').textContent=d.gasAlert?'Gas threshold alert':'No threshold alert';
 document.getElementById('flameValue').textContent=d.flameDetected?'DETECTED':'CLEAR';
 document.getElementById('flameSub').textContent=d.flameDetected?'Flame alert active':'No flame detected';
 const dot=document.getElementById('connectionDot');dot.classList.add('online');
 document.getElementById('connectionText').textContent='Rover Connected';
 const now=new Date();
 samples.push({time:now.toLocaleString(),timestamp:Date.now(),...d});
 const cutoff=Date.now()-10*60*1000;
 while(samples.length && samples[0].timestamp<cutoff)samples.shift();
 renderHistory();
}
function renderHistory(){
 const body=document.getElementById('historyBody');
 if(!samples.length){body.innerHTML='<tr><td colspan="7">No readings collected yet.</td></tr>';return;}
 body.innerHTML=samples.slice().reverse().slice(0,30).map(s=>`<tr><td>${s.time}</td><td>${s.temperature===null?'--':Number(s.temperature).toFixed(1)+' °C'}</td><td>${s.humidity===null?'--':Number(s.humidity).toFixed(1)+' %'}</td><td>${s.soilWet?'Wet':'Dry'}</td><td>${s.airAlert?'Alert':'Normal'}</td><td>${s.gasAlert?'Alert':'Normal'}</td><td>${s.flameDetected?'Detected':'Clear'}</td></tr>`).join('');
}
async function refreshData(){
 try{
  const response=await fetch('/readings',{cache:'no-store'});
  if(!response.ok)throw new Error('HTTP '+response.status);
  const d=await response.json();updateUI(d);
 }catch(e){
  document.getElementById('connectionDot').classList.remove('online');
  document.getElementById('connectionText').textContent='Connection Lost';
 }
}
function printReport(){
 if(!samples.length){alert('No readings are available yet. Keep the dashboard open to collect readings.');return;}
 const cutoff=Date.now()-10*60*1000;
 const report=samples.filter(s=>s.timestamp>=cutoff);
 document.getElementById('reportMeta').textContent='Generated: '+new Date().toLocaleString()+' | Samples: '+report.length+' | Period: Last 10 minutes (or since dashboard opened)';
 // Temporarily render the filtered report rows before opening print dialog.
 const body=document.getElementById('historyBody');
 const old=body.innerHTML;
 body.innerHTML=report.slice().reverse().map(s=>`<tr><td>${s.time}</td><td>${s.temperature===null?'--':Number(s.temperature).toFixed(1)+' °C'}</td><td>${s.humidity===null?'--':Number(s.humidity).toFixed(1)+' %'}</td><td>${s.soilWet?'Wet':'Dry'}</td><td>${s.airAlert?'Alert':'Normal'}</td><td>${s.gasAlert?'Alert':'Normal'}</td><td>${s.flameDetected?'Detected':'Clear'}</td></tr>`).join('');
 window.print();
 body.innerHTML=old;
}
setInterval(refreshData,2000);
refreshData();
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleReadings() {
  String json = "{";
  json += "\"temperature\":";
  json += isnan(temperatureC) ? "null" : String(temperatureC, 1);
  json += ",\"humidity\":";
  json += isnan(humidity) ? "null" : String(humidity, 1);
  json += ",\"soilWet\":";
  json += soilWet ? "true" : "false";
  json += ",\"airAlert\":";
  json += airAlert ? "true" : "false";
  json += ",\"gasAlert\":";
  json += gasAlert ? "true" : "false";
  json += ",\"flameDetected\":";
  json += flameDetected ? "true" : "false";
  json += "}";
  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain", "404: Not Found");
}

void readSensors() {
  soilWet = (digitalRead(SOIL_PIN) == SENSOR_ACTIVE_LEVEL);
  airAlert = (digitalRead(MQ135_PIN) == SENSOR_ACTIVE_LEVEL);
  gasAlert = (digitalRead(MQ9_PIN) == SENSOR_ACTIVE_LEVEL);
  flameDetected = (digitalRead(FLAME_PIN) == FLAME_ACTIVE_LEVEL);

  if (millis() - lastDhtRead >= DHT_INTERVAL || lastDhtRead == 0) {
    lastDhtRead = millis();
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {
      humidity = h;
      temperatureC = t;
    } else {
      Serial.println(F("DHT11 read failed; retaining previous valid reading."));
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(SOIL_PIN, INPUT);
  pinMode(MQ135_PIN, INPUT);
  pinMode(MQ9_PIN, INPUT);
  pinMode(FLAME_PIN, INPUT);
  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print(F("Connecting to Wi-Fi"));
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 20000) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("Dashboard URL: http://"));
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(F("Wi-Fi connection failed. Check SSID/password and restart."));
  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/readings", HTTP_GET, handleReadings);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println(F("HTTP server started."));
}

void loop() {
  server.handleClient();
  readSensors();
  yield();
}
