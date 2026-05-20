#!/usr/bin/env python3
"""
Garden-Bot Monitor
Legge il Serial del simulatore Wokwi (RFC2217 su porta 4000)
e serve una dashboard a http://localhost:8000

Avvio:
    pip install pyserial
    python tools/monitor.py
"""

import serial
import json
import threading
import time
from http.server import HTTPServer, BaseHTTPRequestHandler

# ----------------------------------------------------------------
# Stato globale condiviso tra il thread serial e il web server
# ----------------------------------------------------------------
state = {
    "status": {
        "state": "...",
        "battery": 100,
        "bag": 0,
        "x": 0.0,
        "y": 0.0,
        "heading": 0,
        "session_ms": 0
    },
    "logs": []
}
state_lock = threading.Lock()
serial_conn = None  # connessione RFC2217 globale

def add_log(line):
    with state_lock:
        state["logs"].append(line)
        if len(state["logs"]) > 200:
            state["logs"].pop(0)

def read_serial():
    global serial_conn
    while True:
        try:
            print("⏳ Connessione a Wokwi serial (RFC2217 localhost:4000)...")
            serial_conn = serial.serial_for_url(
                'rfc2217://localhost:4000',
                baudrate=115200,
                timeout=1
            )
            print("✅ Connesso! Leggo output del robot...")
            while True:
                raw = serial_conn.readline()
                if not raw:
                    continue
                line = raw.decode('utf-8', errors='ignore').strip()
                if not line:
                    continue

                add_log(line)

                # Aggiorna stato se la riga è JSON
                if line.startswith('{'):
                    try:
                        data = json.loads(line)
                        with state_lock:
                            state["status"].update(data)
                    except json.JSONDecodeError:
                        pass

        except Exception as e:
            serial_conn = None
            print(f"⚠️  Serial disconnesso: {e} — riprovo tra 2s")
            time.sleep(2)

# ----------------------------------------------------------------
# Dashboard HTML
# ----------------------------------------------------------------
DASHBOARD = r"""<!DOCTYPE html>
<html lang="it"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Garden-Bot Monitor</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:'Courier New',monospace;background:#0a0a0a;color:#00ff41;display:grid;grid-template-columns:1fr 1fr;gap:16px;padding:16px;min-height:100vh}
h1{grid-column:1/-1;text-align:center;font-size:20px;letter-spacing:4px;padding-bottom:8px;border-bottom:1px solid #00ff41}
.card{background:#111;border:1px solid #333;border-radius:8px;padding:14px}
.card h2{font-size:11px;color:#888;letter-spacing:2px;text-transform:uppercase;margin-bottom:10px}
.value{font-size:28px;font-weight:bold;color:#00ff41}
.bar-bg{background:#222;height:16px;border-radius:4px;overflow:hidden;margin-top:6px}
.bar{height:100%;border-radius:4px;transition:width .4s}
.bat{background:#00ff41}.bat.low{background:#ff4444}
.bag{background:#ffaa00}
canvas{width:100%;background:#0a1a0a;border-radius:4px;display:block;margin-top:8px}
.btns{display:flex;gap:8px;margin-top:10px}
button{flex:1;padding:10px;border:none;border-radius:6px;font-size:12px;font-weight:bold;cursor:pointer;font-family:inherit}
button:hover{opacity:.8}
#bStart{background:#00ff41;color:#000}
#bStop{background:#ff4444;color:#fff}
#bBase{background:#ffaa00;color:#000}
#logs{grid-column:1/-1;font-size:12px;height:220px;overflow-y:auto;background:#050505;padding:10px;border-radius:6px;border:1px solid #333}
.log-state{color:#00ff41;font-weight:bold}
.log-warn{color:#ffaa00}
.log-json{color:#444}
.log-default{color:#888}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:6px}
.on{background:#00ff41;animation:p 1s infinite}.off{background:#555}
@keyframes p{0%,100%{opacity:1}50%{opacity:.2}}
</style></head>
<body>
<h1>&#129302; GARDEN-BOT MONITOR</h1>

<div class="card">
  <h2>Stato Robot</h2>
  <div><span class="dot" id="dot"></span><span id="conn">Connessione...</span></div>
  <div class="value" id="stato" style="margin-top:8px">--</div>
  <div style="font-size:13px;color:#888;margin-top:4px">Sessione: <span id="sess">--</span></div>
  <div class="btns">
    <button id="bStart" onclick="cmd('start')">&#9654; START</button>
    <button id="bStop"  onclick="cmd('stop')">&#9632; STOP</button>
    <button id="bBase"  onclick="cmd('return_base')">&#8962; BASE</button>
  </div>
</div>

<div class="card">
  <h2>Posizione (area 10×10 m)</h2>
  <canvas id="map" width="260" height="200"></canvas>
  <div style="font-size:11px;color:#555;margin-top:4px">
    X: <span id="px">0.00</span>m &nbsp; Y: <span id="py">0.00</span>m &nbsp; H: <span id="ph">0</span>°
  </div>
</div>

<div class="card">
  <h2>Batteria</h2>
  <div class="value"><span id="batN">--</span>%</div>
  <div class="bar-bg"><div class="bar bat" id="batB" style="width:0%"></div></div>
</div>

<div class="card">
  <h2>Sacca Raccoglitrice</h2>
  <div class="value"><span id="bagN">--</span>%</div>
  <div class="bar-bg"><div class="bar bag" id="bagB" style="width:0%"></div></div>
</div>

<div class="card" id="logs" style="font-family:monospace"></div>

<script>
var C=document.getElementById('map').getContext('2d'),rx=0,ry=0,rh=0;
function fmt(ms){if(!ms)return'00:00:00';var s=Math.floor(ms/1000),h=String(Math.floor(s/3600)).padStart(2,'0'),m=String(Math.floor(s%3600/60)).padStart(2,'0'),sc=String(s%60).padStart(2,'0');return h+':'+m+':'+sc}
function drawMap(){var W=260,H=200;C.fillStyle='#0a1a0a';C.fillRect(0,0,W,H);C.strokeStyle='#1a3a1a';C.lineWidth=1;for(var i=0;i<=10;i++){C.beginPath();C.moveTo(i*W/10,0);C.lineTo(i*W/10,H);C.stroke();C.beginPath();C.moveTo(0,i*H/10);C.lineTo(W,i*H/10);C.stroke()}C.fillStyle='#ffaa00';C.beginPath();C.arc(6,H-6,5,0,6.28);C.fill();var px=rx/10*W,py=(1-ry/10)*H;C.save();C.translate(px,py);C.rotate(rh*Math.PI/180);C.fillStyle='#00ff41';C.beginPath();C.arc(0,0,7,0,6.28);C.fill();C.fillStyle='#002200';C.beginPath();C.moveTo(0,-10);C.lineTo(4,4);C.lineTo(-4,4);C.closePath();C.fill();C.restore()}
function classForLog(l){if(l.startsWith('{'))return'log-json';if(l.includes('[state]'))return'log-state';if(l.includes('WARN')||l.includes('ERR'))return'log-warn';return'log-default'}
var lastLogCount=0;
function poll(){
  fetch('/api/status').then(r=>r.json()).then(d=>{
    var s=d.status,ok=d.connected;
    document.getElementById('dot').className='dot '+(ok?'on':'off');
    document.getElementById('conn').textContent=ok?'Serial connesso':'In attesa simulazione Wokwi...';
    document.getElementById('stato').textContent=s.state||'--';
    document.getElementById('sess').textContent=fmt(s.session_ms);
    document.getElementById('batN').textContent=s.battery!=null?s.battery:'--';
    document.getElementById('bagN').textContent=s.bag!=null?s.bag:'--';
    var bb=document.getElementById('batB');
    bb.style.width=(s.battery||0)+'%';
    bb.className='bar bat'+(s.battery<20?' low':'');
    document.getElementById('bagB').style.width=(s.bag||0)+'%';
    document.getElementById('px').textContent=(s.x||0).toFixed(2);
    document.getElementById('py').textContent=(s.y||0).toFixed(2);
    document.getElementById('ph').textContent=s.heading||0;
    rx=s.x||0;ry=s.y||0;rh=s.heading||0;drawMap();
    // Aggiorna log solo se ci sono nuove righe
    if(d.logs.length!==lastLogCount){
      lastLogCount=d.logs.length;
      var el=document.getElementById('logs');
      el.innerHTML=d.logs.slice(-60).map(function(l){
        return '<div class="'+classForLog(l)+'">'+l.replace(/</g,'&lt;')+'</div>';
      }).join('');
      el.scrollTop=el.scrollHeight;
    }
  }).catch(function(){});
}
function cmd(c){
  fetch('/api/command',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({cmd:c})});
}
setInterval(poll,500);poll();drawMap();
</script></body></html>"""

# ----------------------------------------------------------------
# HTTP Handler
# ----------------------------------------------------------------
class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == '/':
            self._respond(200, 'text/html', DASHBOARD.encode())
        elif self.path == '/api/status':
            with state_lock:
                payload = json.dumps({
                    "connected": serial_conn is not None and serial_conn.isOpen(),
                    "status": state["status"],
                    "logs": state["logs"]
                })
            self._respond(200, 'application/json', payload.encode())
        else:
            self._respond(404, 'text/plain', b'Not found')

    def do_POST(self):
        if self.path == '/api/command':
            length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(length)
            try:
                data = json.loads(body)
                cmd = data.get('cmd', '')
                if cmd and serial_conn and serial_conn.isOpen():
                    serial_conn.write((cmd + '\n').encode())
                    print(f"→ Inviato comando: {cmd}")
                self._respond(200, 'application/json', b'{"ok":true}')
            except Exception as e:
                self._respond(400, 'application/json', b'{"error":"invalid"}')
        else:
            self._respond(404, 'text/plain', b'Not found')

    def _respond(self, code, content_type, body):
        self.send_response(code)
        self.send_header('Content-Type', content_type)
        self.send_header('Access-Control-Allow-Origin', '*')
        self.send_header('Content-Length', len(body))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *args):
        pass  # silenzia i log HTTP nel terminale

# ----------------------------------------------------------------
# Avvio
# ----------------------------------------------------------------
if __name__ == '__main__':
    threading.Thread(target=read_serial, daemon=True).start()
    print("🌿 Garden-Bot Monitor avviato")
    print("   Dashboard → http://localhost:8000")
    print("   Avvia la simulazione Wokwi in VS Code, poi ricarica la pagina")
    print("   Ctrl+C per uscire\n")
    try:
        HTTPServer(('localhost', 8000), Handler).serve_forever()
    except KeyboardInterrupt:
        print("\nMonitor fermato.")
