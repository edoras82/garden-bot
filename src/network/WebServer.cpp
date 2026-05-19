#include "network/WebServer.h"
#include "RobotController.h"
#include "Config.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

// Istanze globali necessarie per i lambda di AsyncWebServer
static AsyncWebServer httpServer(wifi_cfg::HTTP_PORT);
static AsyncWebSocket  wsServer("/ws");

// ================================================================
// Dashboard HTML incorporata in flash (PROGMEM)
// ================================================================
static const char DASHBOARD_HTML[] PROGMEM = R"rawhtml(<!DOCTYPE html>
<html lang="it"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Garden-Bot</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'Courier New',monospace;background:#0a0a0a;color:#00ff41;min-height:100vh;padding:16px}
h1{text-align:center;font-size:22px;letter-spacing:4px;margin-bottom:16px}
.card{background:#111;border:1px solid #00ff41;border-radius:8px;padding:14px;margin-bottom:12px}
.label{font-size:10px;color:#888;text-transform:uppercase;letter-spacing:2px}
.value{font-size:22px;font-weight:bold;margin:4px 0}
.bar-bg{background:#222;height:18px;border-radius:4px;overflow:hidden;margin-top:6px}
.bar-fill{height:100%;border-radius:4px;transition:width .5s}
.bat{background:#00ff41}.bat.low{background:#ff4444}
.bag{background:#ffaa00}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
canvas{display:block;width:100%;background:#0a1a0a;border-radius:4px;margin-top:8px}
.btns{display:flex;gap:10px;flex-wrap:wrap}
button{flex:1;padding:13px;border:none;border-radius:6px;font-size:13px;font-weight:bold;cursor:pointer;letter-spacing:1px}
button:hover{opacity:.8}
#bStart{background:#00ff41;color:#000}
#bStop{background:#ff4444;color:#fff}
#bBase{background:#ffaa00;color:#000}
.dot{display:inline-block;width:10px;height:10px;border-radius:50%;margin-right:8px}
.on{background:#00ff41;animation:p 1s infinite}.off{background:#444}
@keyframes p{0%,100%{opacity:1}50%{opacity:.3}}
#alert{display:none;background:#ff4444;color:#fff;padding:10px;border-radius:6px;text-align:center;font-weight:bold;margin-bottom:12px}
</style></head><body>
<h1>&#129302; GARDEN-BOT</h1>
<div id="alert"></div>
<div class="card"><span class="dot" id="dot"></span><span id="conn">Connessione...</span></div>
<div class="grid">
<div class="card"><div class="label">Stato</div><div class="value" id="stato">--</div></div>
<div class="card"><div class="label">Sessione</div><div class="value" id="sess">00:00:00</div></div>
</div>
<div class="card">
<div class="label">Batteria</div><div class="value"><span id="batN">--</span>%</div>
<div class="bar-bg"><div class="bar-fill bat" id="batB" style="width:0%"></div></div>
</div>
<div class="card">
<div class="label">Sacca Raccoglitrice</div><div class="value"><span id="bagN">--</span>%</div>
<div class="bar-bg"><div class="bar-fill bag" id="bagB" style="width:0%"></div></div>
</div>
<div class="card">
<div class="label">Posizione stimata (area 10x10m)</div>
<canvas id="map" width="300" height="300"></canvas>
</div>
<div class="card"><div class="btns">
<button id="bStart" onclick="cmd('start')">&#9654; START</button>
<button id="bStop"  onclick="cmd('stop')">&#9632; STOP</button>
<button id="bBase"  onclick="cmd('return_base')">&#8962; BASE</button>
</div></div>
<script>
var C=document.getElementById('map').getContext('2d'),rx=0,ry=0,rh=0,ws;
function fmt(ms){var s=Math.floor(ms/1000),h=String(Math.floor(s/3600)).padStart(2,'0'),m=String(Math.floor(s%3600/60)).padStart(2,'0'),sec=String(s%60).padStart(2,'0');return h+':'+m+':'+sec}
function drawMap(){var W=300,H=300;C.fillStyle='#0a1a0a';C.fillRect(0,0,W,H);C.strokeStyle='#1a3a1a';C.lineWidth=1;for(var i=0;i<=10;i++){C.beginPath();C.moveTo(i*30,0);C.lineTo(i*30,H);C.stroke();C.beginPath();C.moveTo(0,i*30);C.lineTo(W,i*30);C.stroke()}C.fillStyle='#ffaa00';C.beginPath();C.arc(8,H-8,6,0,6.28);C.fill();var px=rx/10*W,py=(1-ry/10)*H;C.save();C.translate(px,py);C.rotate(rh*Math.PI/180);C.fillStyle='#00ff41';C.beginPath();C.arc(0,0,8,0,6.28);C.fill();C.fillStyle='#003300';C.beginPath();C.moveTo(0,-12);C.lineTo(5,4);C.lineTo(-5,4);C.closePath();C.fill();C.restore()}
function upd(d){document.getElementById('stato').textContent=d.state||'--';document.getElementById('batN').textContent=d.battery!=null?d.battery:'--';document.getElementById('bagN').textContent=d.bag!=null?d.bag:'--';var bb=document.getElementById('batB');bb.style.width=(d.battery||0)+'%';bb.className='bar-fill bat'+(d.battery<20?' low':'');document.getElementById('bagB').style.width=(d.bag||0)+'%';if(d.session_ms!=null)document.getElementById('sess').textContent=fmt(d.session_ms);rx=d.x||0;ry=d.y||0;rh=d.heading||0;drawMap()}
function showAlert(m){var e=document.getElementById('alert');e.textContent='⚠ '+m;e.style.display='block';setTimeout(function(){e.style.display='none'},10000)}
function cmd(c){fetch('/command',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({cmd:c})})}
function connect(){var dot=document.getElementById('dot');ws=new WebSocket('ws://'+location.hostname+'/ws');ws.onopen=function(){dot.className='dot on';document.getElementById('conn').textContent='Connesso'};ws.onclose=function(){dot.className='dot off';document.getElementById('conn').textContent='Disconnesso - riconnessione...';setTimeout(connect,3000)};ws.onmessage=function(e){var d=JSON.parse(e.data);if(d.type==='status')upd(d);if(d.type==='alert')showAlert(d.message)}}
connect();drawMap();
</script></body></html>)rawhtml";

// ================================================================

static WebServer* gInstance = nullptr;

static void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient*, AwsEventType type,
                      void*, uint8_t* data, size_t len) {
  (void)data; (void)len;
  if (type == WS_EVT_CONNECT) {
    Serial.println(F("[WS] Client connesso"));
  }
}

void WebServer::begin(RobotController* robot) {
  robot_ = robot;
  gInstance = this;
  connectWiFi();
  if (wifiOk_) setupRoutes();
}

void WebServer::connectWiFi() {
  Serial.printf("[WiFi] Connessione a %s", wifi_cfg::SSID);
  WiFi.begin(wifi_cfg::SSID, wifi_cfg::PASSWORD);
  WiFi.setHostname(wifi_cfg::HOSTNAME);

  for (int i = 0; i < 20 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print('.');
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiOk_ = true;
    Serial.printf("\n[WiFi] Connesso! IP: %s\n", WiFi.localIP().toString().c_str());
    if (MDNS.begin(wifi_cfg::HOSTNAME)) {
      Serial.printf("[mDNS] Raggiungibile su http://%s.local\n", wifi_cfg::HOSTNAME);
    }
    // LED blu WiFi connesso
    digitalWrite(led_pins::BLUE, HIGH);
  } else {
    Serial.println(F("\n[WiFi] Connessione fallita — modalità offline"));
  }
}

void WebServer::setupRoutes() {
  wsServer.onEvent(onWsEvent);
  httpServer.addHandler(&wsServer);

  // Dashboard HTML
  httpServer.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html", DASHBOARD_HTML);
  });

  // GET /status → JSON
  httpServer.on("/status", HTTP_GET, [this](AsyncWebServerRequest* req) {
    req->send(200, "application/json", buildStatusJson(false));
  });

  // POST /command → {"cmd":"start|stop|return_base"}
  httpServer.on("/command", HTTP_POST,
    [](AsyncWebServerRequest* req) {},
    nullptr,
    [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t, size_t) {
      JsonDocument doc;
      DeserializationError err = deserializeJson(doc, data, len);
      if (err) { req->send(400, "application/json", "{\"error\":\"JSON non valido\"}"); return; }
      const char* cmd = doc["cmd"];
      if (cmd) robot_->handleCommand(cmd);
      req->send(200, "application/json", "{\"ok\":true}");
    }
  );

  httpServer.onNotFound([](AsyncWebServerRequest* req) {
    req->send(404, "text/plain", "Non trovato");
  });

  httpServer.begin();
  Serial.printf("[HTTP] Server avviato sulla porta %d\n", wifi_cfg::HTTP_PORT);
}

void WebServer::update(unsigned long nowMs) {
  if (!wifiOk_) return;
  wsServer.cleanupClients();
  if (nowMs - lastPushMs_ >= timing::WS_PUSH_INTERVAL_MS) {
    lastPushMs_ = nowMs;
    pushStatus();
  }
}

void WebServer::pushStatus() {
  if (wsServer.count() == 0) return;
  String json = buildStatusJson(true);
  wsServer.textAll(json);
}

void WebServer::notifyAlert(const char* message) {
  if (!wifiOk_) return;
  JsonDocument doc;
  doc["type"]    = "alert";
  doc["message"] = message;
  String out;
  serializeJson(doc, out);
  wsServer.textAll(out);
}

String WebServer::buildStatusJson(bool forWs) {
  JsonDocument doc;
  if (forWs) doc["type"] = "status";

  const char* stateName = robot_->getStateName();
  Pose pose = robot_->getDrive().getPose();

  doc["state"]      = stateName;
  doc["battery"]    = (int)robot_->getBattery().getPercent();
  doc["bag"]        = robot_->getBag().getPercent();
  doc["x"]          = serialized(String(pose.x, 2));
  doc["y"]          = serialized(String(pose.y, 2));
  doc["heading"]    = (int)pose.heading;
  doc["session_ms"] = robot_->getSessionMs();

  String out;
  serializeJson(doc, out);
  return out;
}
