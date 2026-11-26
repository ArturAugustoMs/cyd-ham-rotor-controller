#include "web_server.h"

#include <ArduinoJson.h>
#include <WiFi.h>
#include "app_config.h"
#include "rotor_calibration.h"

namespace {
const char* motionText(MotionRequest m) {
  switch (m) {
    case MotionRequest::CW: return "CW";
    case MotionRequest::CCW: return "CCW";
    case MotionRequest::STOP: return "STOP";
    default: return "NONE";
  }
}
const char* relayOutText(RelayOutputState s) { return s == RelayOutputState::OUTPUT_ENABLED ? "OUTPUT_ENABLED" : "OUTPUT_DISABLED"; }
const char* relayDirText(RelayDirection d) {
  switch (d) { case RelayDirection::CW: return "CW"; case RelayDirection::CCW: return "CCW"; default: return "NONE"; }
}
const char* faultText(RotorFault f) {
  switch (f) {
    case RotorFault::ADC_NOT_INITIALIZED: return "ADC_INIT";
    case RotorFault::ADC_OUT_OF_RANGE: return "ADC_RANGE";
    case RotorFault::ADC_STALE: return "ADC_STALE";
    case RotorFault::ADC_OVER_VOLTAGE: return "ADC_OV";
    case RotorFault::CALIBRATION_MISSING: return "CAL_MISS";
    case RotorFault::CALIBRATION_INVALID: return "CAL_BAD";
    case RotorFault::LIMIT_VIOLATION: return "LIMIT";
    case RotorFault::HARDWARE_VALIDATION_PENDING: return "HW_PENDING";
    case RotorFault::SAFETY_INTERLOCK: return "INTERLOCK";
    default: return "NONE";
  }
}

const char kIndexHtml[] PROGMEM = R"HTML(<!doctype html><html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>CYD HAM Rotor - PU5ASM</title>
<style>
:root{--bg:#0b1220;--panel:#151f33;--panel2:#0f1728;--text:#eaf0fb;--muted:#9fb0c9;--accent:#3dd6b0;--warn:#ffb020;--danger:#ff5d6c;--ok:#46d38a;--border:#263554}
*{box-sizing:border-box} body{margin:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,Arial,sans-serif;background:linear-gradient(180deg,#08101d,#111b2e);color:var(--text);min-height:100vh}
.wrap{max-width:1040px;margin:0 auto;padding:16px 14px 24px}
.card{background:rgba(21,31,51,.96);border:1px solid var(--border);border-radius:14px;padding:16px;margin-bottom:14px;box-shadow:0 4px 18px rgba(0,0,0,.15)}
h1{margin:0;font-size:1.4rem;letter-spacing:.2px} h3{margin:0 0 12px;font-size:1rem;color:#dce7f7}
.muted{color:var(--muted);font-size:.9rem;line-height:1.45}.small{font-size:.82rem;color:var(--muted);line-height:1.4}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:12px}
.kv{background:var(--panel2);border:1px solid #22314e;border-radius:10px;padding:12px}.k{font-size:.75rem;color:var(--muted);text-transform:uppercase;letter-spacing:.04em}.v{font-size:1.05rem;font-weight:700;margin-top:4px;word-break:break-word}
.az{font-size:clamp(2.8rem,8vw,4rem);font-weight:800;text-align:center;color:var(--accent);line-height:1;margin:4px 0}.center{text-align:center}
.row{display:flex;gap:10px;flex-wrap:wrap}.row>*{flex:1 1 140px}
button{padding:12px 14px;border:1px solid transparent;border-radius:10px;font-weight:700;font-size:.95rem;cursor:pointer;color:#fff;background:#2a3957;transition:filter .15s,transform .02s}
button:hover{filter:brightness(1.08)}button:active{transform:translateY(1px)}
.cw{background:#1f6feb}.ccw{background:#7b57e5}.stop{background:var(--danger)}.act{background:#30435f;border-color:#3b5276}
input[type=text],input[type=password],input[type=number]{width:100%;padding:10px 12px;border-radius:8px;border:1px solid #344a6d;background:#0d1627;color:var(--text);margin-top:6px;font-size:.95rem}
input:focus{outline:2px solid #3f88ff;outline-offset:1px;border-color:#3f88ff}
label{font-size:.8rem;color:var(--muted);display:block;margin-bottom:2px}.field{margin-bottom:2px}
.checkrow{display:flex;gap:16px;flex-wrap:wrap;margin-top:10px}.checkrow label{display:flex;align-items:center;gap:8px;margin:0;font-size:.9rem;color:#d7e3f5}
.checkrow input[type=checkbox]{width:18px;height:18px;margin:0}
.good{color:var(--ok)}.bad{color:var(--danger)}.warn{color:var(--warn)}
.badge{display:inline-block;padding:3px 8px;border-radius:999px;font-size:.72rem;font-weight:700;background:#24324d;color:#dbe7ff;margin-left:8px;vertical-align:middle}
#setupBanner{display:none;margin-top:10px;padding:10px 12px;border-radius:10px;background:rgba(255,176,32,.12);border:1px solid rgba(255,176,32,.35);color:#ffd48a}
.footer{margin-top:18px;padding:16px 4px 6px;border-top:1px solid #24314d;color:var(--muted);font-size:.85rem;display:flex;flex-wrap:wrap;gap:8px 16px;justify-content:space-between;align-items:center}
.footer strong{color:#dce7f7}
.debug{margin-top:10px;padding:10px 12px;background:#0a1220;border:1px solid #1f2b42;border-radius:8px;color:#8fa3bf;font-size:.76rem;white-space:pre-wrap;word-break:break-all;max-height:120px;overflow:auto}
@media (max-width:640px){.wrap{padding:12px 10px 20px}.card{padding:14px}.row>*{flex:1 1 100%}}
</style></head><body><div class="wrap">
<div class="card">
  <h1>CYD HAM Rotor Controller <span class="badge">PU5ASM</span></h1>
  <div class="muted" style="margin-top:6px">Estado compartilhado por WebSocket. <b class="warn">Potência desabilitada / validação física pendente.</b></div>
  <div id="setupBanner">Setup inicial: conecte no AP <b>CYD-ROTOR-SETUP</b>, configure Wi-Fi/callsign/antena, salve e reinicie. A senha não é exibida nem registrada em log.</div>
</div>

<div class="card">
  <div class="az" id="az">---°</div>
  <div class="muted center" id="pos">POSITION_INVALID</div>
</div>

<div class="grid">
  <div class="kv"><div class="k">Motion Requested</div><div class="v" id="mr">NONE</div></div>
  <div class="kv"><div class="k">Relay Output</div><div class="v" id="re">DISABLED</div></div>
  <div class="kv"><div class="k">Fault / Gates</div><div class="v" id="fg">-</div></div>
  <div class="kv"><div class="k">Network</div><div class="v" id="net">-</div></div>
</div>

<div class="card" style="margin-top:14px">
  <h3>Controle</h3>
  <div class="row">
    <button class="ccw" id="btnCcw">CCW (segurar)</button>
    <button class="stop" id="btnStop">STOP</button>
    <button class="cw" id="btnCw">CW (segurar)</button>
  </div>
  <div class="small" style="margin-top:10px">Deadman: soltou, saiu do botão, perdeu foco ou desconectou WS => STOP. Comando é intenção; saída física bloqueada pelos gates de segurança.</div>
</div>

<div class="card">
  <h3>Calibração ADC <span class="small">(GPIO35 candidato)</span></h3>
  <div class="row">
    <button class="act" onclick="post('/api/calibration/capture_north')">Capturar Norte</button>
    <button class="act" onclick="post('/api/calibration/capture_end')">Capturar Fim</button>
    <button class="act" onclick="post('/api/calibration/save')">Salvar Calibração</button>
    <button class="stop" onclick="post('/api/calibration/clear')">Limpar</button>
  </div>
  <div class="grid" style="margin-top:12px">
    <div class="field"><label for="off">Offset (deg)</label><input id="off" type="number" step="0.1" value="0"></div>
    <div class="field"><label for="minL">Limite mínimo</label><input id="minL" type="number" step="1" value="0"></div>
    <div class="field"><label for="maxL">Limite máximo</label><input id="maxL" type="number" step="1" value="359"></div>
    <div class="field"><label>Opções</label><div class="checkrow"><label><input id="wrap" type="checkbox"> Wrap 359/0</label><label><input id="inv" type="checkbox"> Inverter</label></div></div>
  </div>
  <div class="row" style="margin-top:12px">
    <button class="act" onclick="saveCal()">Aplicar limites/offset</button>
    <button class="act" onclick="post('/api/touch/calibrate')">Calibrar Touch</button>
  </div>
  <div class="small" id="cal" style="margin-top:10px">-</div>
</div>

<div class="card">
  <h3>Configuração</h3>
  <div class="grid">
    <div class="field"><label for="callsign">Callsign</label><input id="callsign" type="text" autocomplete="off"></div>
    <div class="field"><label for="antenna">Antena</label><input id="antenna" type="text" autocomplete="off"></div>
    <div class="field"><label for="ssid">Wi-Fi SSID</label><input id="ssid" type="text" autocomplete="off"></div>
    <div class="field"><label for="password">Wi-Fi Senha</label><input id="password" type="password" placeholder="não exibida/logada" autocomplete="new-password"></div>
  </div>
  <div class="row" style="margin-top:12px">
    <button class="act" onclick="saveCfg()">Salvar config</button>
    <button class="act" onclick="loadCfg()">Recarregar</button>
    <button class="stop" onclick="post('/api/reboot')">Reboot</button>
  </div>
  <div class="small" style="margin-top:10px">A senha não é retornada por GET /api/config e não deve aparecer em logs.</div>
</div>

<div class="card">
  <h3>Status técnico</h3>
  <div class="debug" id="raw">aguardando...</div>
</div>

<div class="footer">
  <div><strong>PU5ASM</strong> &middot; Artur MS</div>
  <div>CYD HAM Rotor Controller &middot; segurança antes de potência</div>
</div>
</div>
<script>
let ws,hb,hold=null;
async function post(url,body){try{const r=await fetch(url,{method:'POST',headers:body?{'Content-Type':'application/json'}:{},body:body?JSON.stringify(body):undefined});const t=await r.text();document.getElementById('raw').textContent=url+' -> '+t;loadCfg();return t;}catch(e){document.getElementById('raw').textContent=url+' -> erro';}}
async function loadCfg(){try{const r=await fetch('/api/config');const c=await r.json();document.getElementById('callsign').value=c.callsign||'';document.getElementById('antenna').value=c.antenna||'';document.getElementById('ssid').value=c.ssid||'';document.getElementById('password').value='';const cal=c.calibration||{};if(document.getElementById('off')){document.getElementById('off').value=cal.offsetDeg??0;document.getElementById('minL').value=cal.minLimitDeg??0;document.getElementById('maxL').value=cal.maxLimitDeg??359;document.getElementById('wrap').checked=!!cal.wrapEnabled;document.getElementById('inv').checked=!!cal.invertDirection;}document.getElementById('cal').textContent=`calibrado=${cal.calibrated?'sim':'não'} | rawN=${cal.rawNorth??'-'} rawE=${cal.rawEnd??'-'} | off=${cal.offsetDeg??0} | lim=${cal.minLimitDeg??0}..${cal.maxLimitDeg??359} | wrap=${cal.wrapEnabled?'sim':'não'} | inv=${cal.invertDirection?'sim':'não'}`;document.getElementById('setupBanner').style.display=(c.wifiConfigured?'none':'block');}catch(e){}}
async function saveCfg(){await post('/api/config',{callsign:document.getElementById('callsign').value,antenna:document.getElementById('antenna').value,ssid:document.getElementById('ssid').value,password:document.getElementById('password').value,wifiConfigured:document.getElementById('ssid').value.length>0});}
async function saveCal(){await post('/api/calibration/set',{offsetDeg:parseFloat(document.getElementById('off').value||'0'),minLimitDeg:parseFloat(document.getElementById('minL').value||'0'),maxLimitDeg:parseFloat(document.getElementById('maxL').value||'359'),wrapEnabled:document.getElementById('wrap').checked,invertDirection:document.getElementById('inv').checked});}
function conn(){const proto=location.protocol==='https:'?'wss':'ws';ws=new WebSocket(proto+'://'+location.host+'/ws');ws.onopen=()=>{clearInterval(hb);hb=setInterval(()=>send({cmd:'HEARTBEAT'}),400);};ws.onclose=()=>{clearInterval(hb);setTimeout(conn,1000);};ws.onmessage=(e)=>{try{const m=JSON.parse(e.data);if(m.type==='state')render(m,e.data);}catch(err){}}}
function send(o){if(ws&&ws.readyState===1)ws.send(JSON.stringify(o));}
function render(s,raw){document.getElementById('az').textContent=(s.azimuthKnown?Number(s.azimuthDeg).toFixed(1):'---')+'°';document.getElementById('pos').textContent=s.positionValid?'POSITION_VALID':'POSITION_INVALID';document.getElementById('mr').textContent=s.motionRequested||'-';const re=document.getElementById('re');re.textContent=s.relayOutputEnabled||'-';re.className='v '+(s.relayOutputEnabled==='OUTPUT_ENABLED'?'bad':'good');document.getElementById('fg').textContent=(s.fault||'-')+' | hw='+(s.hardwareValidated?'1':'0')+' pwr='+(s.powerControlEnabled?'1':'0')+' cal='+(s.calibrated?'1':'0');const net=s.network||{};document.getElementById('net').textContent=(net.status||'-')+' '+(net.ip||'');document.getElementById('raw').textContent=raw;}
function holdStart(dir){if(hold)return;hold=dir;send({cmd:'MOVE',dir});}
function holdStop(){if(!hold)return;hold=null;send({cmd:'STOP'});}
['pointerup','pointercancel','pointerleave','blur'].forEach(ev=>window.addEventListener(ev,holdStop));
document.addEventListener('visibilitychange',()=>{if(document.hidden)holdStop();});
document.getElementById('btnCw').addEventListener('pointerdown',e=>{e.preventDefault();holdStart('CW');});
document.getElementById('btnCcw').addEventListener('pointerdown',e=>{e.preventDefault();holdStart('CCW');});
document.getElementById('btnStop').addEventListener('click',()=>{hold=null;send({cmd:'STOP'});});
loadCfg();conn();
</script></body></html>)HTML";
}  // namespace

bool RotorWebServer::begin(RotorController* rotor, NetworkManager* net, config_store::StoredConfig* cfg, CalibrationManager* cal) {
  rotor_ = rotor;
  net_ = net;
  cfg_ = cfg;
  cal_ = cal;
  ws_.onEvent([this](AsyncWebSocket* s, AsyncWebSocketClient* c, AwsEventType t, void* a, uint8_t* d, size_t l) {
    handleWsEvent(s, c, t, a, d, l);
  });
  server_.addHandler(&ws_);
  setupRoutes();
  server_.begin();
  Serial.println(F("[WEB] HTTP+WS started on :80 (/ws)"));
  return true;
}

void RotorWebServer::setupRoutes() {
  server_.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "text/html; charset=utf-8", kIndexHtml);
  });
  server_.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* req) {
    JsonDocument doc;
    doc["type"] = "state";
    doc["schemaVersion"] = config_store::kConfigSchemaVersion;
    const auto& s = rotor_->state();
    doc["positionValid"] = s.positionValid == PositionValidity::VALID;
    doc["azimuthKnown"] = s.azimuthKnown;
    doc["azimuthDeg"] = s.azimuthDeg;
    doc["motionRequested"] = motionText(s.motionRequest);
    doc["relayOutputEnabled"] = relayOutText(s.relayOutputEnabled);
    doc["relayDirection"] = relayDirText(s.relayDirection);
    doc["fault"] = faultText(s.fault);
    doc["hardwareValidated"] = s.hardwareValidated;
    doc["powerControlEnabled"] = s.powerControlEnabled;
    doc["calibrated"] = s.calibration.calibrated;
    JsonObject net = doc["network"].to<JsonObject>();
    net["status"] = net_ ? net_->statusString() : "UNKNOWN";
    net["ip"] = net_ ? net_->ipString() : "";
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });
  server_.on("/api/stop", HTTP_POST, [this](AsyncWebServerRequest* req) {
    if (rotor_) rotor_->requestStop();
    req->send(200, "application/json", "{\"ok\":true,\"cmd\":\"STOP\"}");
  });
  server_.on("/api/config", HTTP_GET, [this](AsyncWebServerRequest* req) {
    JsonDocument doc;
    doc["schemaVersion"] = config_store::kConfigSchemaVersion;
    if (cfg_) {
      doc["wifiConfigured"] = cfg_->wifiConfigured;
      doc["ssid"] = cfg_->wifiSsid; // no password
      doc["callsign"] = cfg_->callsign;
      doc["antenna"] = cfg_->antennaName;
      doc["apSsid"] = cfg_->apSsid;
      doc["hardwareValidated"] = cfg_->hardwareValidated;
      doc["reversalDelayMs"] = cfg_->reversalDelayMs;
      doc["motionTimeoutMs"] = cfg_->motionTimeoutMs;
      JsonObject cal = doc["calibration"].to<JsonObject>();
      cal["calibrated"] = cfg_->calibration.calibrated;
      cal["rawNorth"] = cfg_->calibration.rawNorth;
      cal["rawEnd"] = cfg_->calibration.rawEnd;
      cal["offsetDeg"] = cfg_->calibration.offsetDeg;
      cal["minLimitDeg"] = cfg_->calibration.minLimitDeg;
      cal["maxLimitDeg"] = cfg_->calibration.maxLimitDeg;
      cal["wrapEnabled"] = cfg_->calibration.wrapEnabled;
      cal["invertDirection"] = cfg_->calibration.invertDirection;
    }
    String out; serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  server_.on("/api/config", HTTP_POST, [](AsyncWebServerRequest* req){}, NULL,
    [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      (void)index; (void)total;
      if (!cfg_) { req->send(500, "application/json", "{\"ok\":false}"); return; }
      JsonDocument doc;
      if (deserializeJson(doc, data, len)) { req->send(400, "application/json", "{\"ok\":false,\"err\":\"bad_json\"}"); return; }
      auto sanitize = [](char* dst, size_t n, const char* src) {
        strlcpy(dst, src ? src : "", n);
        for (size_t i = 0; dst[i]; ++i) { if ((unsigned char)dst[i] < 32 || (unsigned char)dst[i] > 126) dst[i] = ' '; }
      };
      if (doc["ssid"].is<const char*>()) sanitize(cfg_->wifiSsid, sizeof(cfg_->wifiSsid), doc["ssid"] | "");
      if (doc["password"].is<const char*>()) strlcpy(cfg_->wifiPass, doc["password"] | "", sizeof(cfg_->wifiPass)); // never log
      if (doc["callsign"].is<const char*>()) sanitize(cfg_->callsign, sizeof(cfg_->callsign), doc["callsign"] | "");
      if (doc["antenna"].is<const char*>()) sanitize(cfg_->antennaName, sizeof(cfg_->antennaName), doc["antenna"] | "");
      if (doc["wifiConfigured"].is<bool>()) cfg_->wifiConfigured = doc["wifiConfigured"].as<bool>();
      if (doc["reversalDelayMs"].is<uint32_t>()) cfg_->reversalDelayMs = constrain(doc["reversalDelayMs"].as<uint32_t>(), 250u, 10000u);
      if (doc["motionTimeoutMs"].is<uint32_t>()) cfg_->motionTimeoutMs = constrain(doc["motionTimeoutMs"].as<uint32_t>(), 250u, 10000u);
      if (doc["hardwareValidated"].is<bool>() && doc["hardwareValidated"].as<bool>() == false) cfg_->hardwareValidated = false;
      bool ok = config_store::save(*cfg_);
      Serial.printf("[CFG] updated: %s\n", config_store::safeSummary(*cfg_).c_str());
      req->send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true,\"rebootRecommended\":true}" : "{\"ok\":false}");
    });

  server_.on("/api/calibration/capture_north", HTTP_POST, [this](AsyncWebServerRequest* req) {
    bool ok = cal_ && cal_->captureNorth();
    req->send(ok?200:400, "application/json", ok?"{\"ok\":true}":"{\"ok\":false}");
  });
  server_.on("/api/calibration/capture_end", HTTP_POST, [this](AsyncWebServerRequest* req) {
    bool ok = cal_ && cal_->captureEnd();
    req->send(ok?200:400, "application/json", ok?"{\"ok\":true}":"{\"ok\":false}");
  });
  server_.on("/api/calibration/save", HTTP_POST, [this](AsyncWebServerRequest* req) {
    bool ok = cal_ && cal_->save();
    req->send(ok?200:400, "application/json", ok?"{\"ok\":true}":"{\"ok\":false,\"err\":\"capture_north_end_first\"}");
  });
  server_.on("/api/calibration/clear", HTTP_POST, [this](AsyncWebServerRequest* req) {
    bool ok = cal_ && cal_->clearCalibration(true);
    req->send(ok?200:400, "application/json", ok?"{\"ok\":true}":"{\"ok\":false}");
  });

  server_.on("/api/calibration/set", HTTP_POST, [](AsyncWebServerRequest* req){}, NULL,
    [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      (void)index; (void)total;
      if (!cfg_ || !rotor_) { req->send(500,"application/json","{\"ok\":false}"); return; }
      JsonDocument doc;
      if (deserializeJson(doc, data, len)) { req->send(400,"application/json","{\"ok\":false,\"err\":\"bad_json\"}"); return; }
      RotorCalibration c = cfg_->calibration;
      if (doc["offsetDeg"].is<float>()) c.offsetDeg = doc["offsetDeg"].as<float>();
      if (doc["minLimitDeg"].is<float>()) c.minLimitDeg = doc["minLimitDeg"].as<float>();
      if (doc["maxLimitDeg"].is<float>()) c.maxLimitDeg = doc["maxLimitDeg"].as<float>();
      if (doc["wrapEnabled"].is<bool>()) c.wrapEnabled = doc["wrapEnabled"].as<bool>();
      if (doc["invertDirection"].is<bool>()) c.invertDirection = doc["invertDirection"].as<bool>();
      c.version = rotor_logic::kCalibrationVersion;
      bool ok = rotor_->setCalibration(c, true);
      req->send(ok?200:400,"application/json", ok?"{\"ok\":true}":"{\"ok\":false,\"err\":\"invalid_calibration\"}");
    });

  server_.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest* req){
    req->send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
    delay(200);
    ESP.restart();
  });

  server_.on("/api/touch/calibrate", HTTP_POST, [this](AsyncWebServerRequest* req){
    touchCalRequest_ = true;
    req->send(200, "application/json", "{\"ok\":true,\"msg\":\"touch_calibration_requested\"}");
  });

  // Explicit physical validation workflow. Does NOT enable power output by itself.
  // ROTOR_POWER_CONTROL_ENABLED compile flag still gates relay energization.
  server_.on("/api/hardware/validate", HTTP_POST, [](AsyncWebServerRequest* req){}, NULL,
    [this](AsyncWebServerRequest* req, uint8_t* data, size_t len, size_t index, size_t total) {
      (void)index; (void)total;
      if (!rotor_ || !cfg_) { req->send(500,"application/json","{\"ok\":false}"); return; }
      JsonDocument doc;
      if (deserializeJson(doc, data, len)) { req->send(400,"application/json","{\"ok\":false,\"err\":\"bad_json\"}"); return; }
      bool confirm = doc["confirmPhysicalValidation"] | false;
      if (!confirm) { req->send(400,"application/json","{\"ok\":false,\"err\":\"confirmation_required\"}"); return; }
      bool ok = rotor_->setHardwareValidated(true, true);
      Serial.printf("[HW] hardwareValidated set true by explicit workflow (powerControlEnabled=%d)\n", ROTOR_POWER_CONTROL_ENABLED ? 1 : 0);
      req->send(ok?200:500,"application/json", ok?"{\"ok\":true,\"hardwareValidated\":true,\"powerControlEnabledCompileFlag\":false}":"{\"ok\":false}");
    });
}

void RotorWebServer::handleWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client, AwsEventType type, void* arg,
                                   uint8_t* data, size_t len) {
  (void)server; (void)arg;
  if (type == WS_EVT_CONNECT) {
    Serial.printf("[WS] client #%lu connected\n", (unsigned long)client->id());
    sendStateToClient(client);
  } else if (type == WS_EVT_DISCONNECT) {
    Serial.printf("[WS] client #%lu disconnected - forcing STOP\n", (unsigned long)client->id());
    clearMotionClient(client->id());
    if (rotor_) rotor_->requestStop();
  } else if (type == WS_EVT_DATA) {
    handleWsMessage(client, data, len);
  }
}

void RotorWebServer::handleWsMessage(AsyncWebSocketClient* client, uint8_t* data, size_t len) {
  if (len == 0 || len > 512) { sendAck(client, "?", false, "bad_size"); return; }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, data, len);
  if (err) { sendAck(client, "?", false, "bad_json"); return; }
  const char* cmd = doc["cmd"] | "";
  const uint32_t nowMs = millis();

  // Simple per-client rate limit for motion-affecting commands
  for (auto& s : sessions_) {
    if (s.active && s.clientId == client->id()) {
      if ((nowMs - s.lastCmdMs) < kMinCmdIntervalMs && strcmp(cmd, "HEARTBEAT") != 0) {
        sendAck(client, cmd, false, "rate_limited");
        return;
      }
      s.lastCmdMs = nowMs;
      break;
    }
  }

  if (strcmp(cmd, "HEARTBEAT") == 0) { markMotionClient(client->id(), nowMs); sendAck(client, "HEARTBEAT", true); return; }
  if (strcmp(cmd, "STOP") == 0) { clearMotionClient(client->id()); if (rotor_) rotor_->requestStop(); sendAck(client, "STOP", true); return; }
  if (strcmp(cmd, "MOVE") == 0) {
    const char* dir = doc["dir"] | "";
    String reason;
    if (!canAcceptMotionCommand(client->id(), reason)) { sendAck(client, "MOVE", false, reason.c_str()); return; }
    MotionRequest req = MotionRequest::NONE;
    if (strcmp(dir, "CW") == 0) req = MotionRequest::CW;
    else if (strcmp(dir, "CCW") == 0) req = MotionRequest::CCW;
    else { sendAck(client, "MOVE", false, "bad_dir"); return; }
    markMotionClient(client->id(), nowMs);
    if (rotor_) rotor_->requestMotion(req); // intent only
    sendAck(client, "MOVE", true);
    return;
  }
  if (strcmp(cmd, "GET_STATE") == 0) { sendStateToClient(client); return; }
  sendAck(client, cmd, false, "unknown_cmd");
}

bool RotorWebServer::canAcceptMotionCommand(uint32_t clientId, String& reason) {
  for (auto& s : sessions_) { if (s.active && s.clientId != clientId) { reason = "another_session_active"; return false; } }
  reason = ""; return true;
}

void RotorWebServer::markMotionClient(uint32_t clientId, uint32_t nowMs) {
  for (auto& s : sessions_) { if (s.active && s.clientId == clientId) { s.lastHeartbeatMs = nowMs; return; } }
  for (auto& s : sessions_) { if (!s.active) { s.active = true; s.clientId = clientId; s.lastHeartbeatMs = nowMs; s.lastCmdMs = nowMs; return; } }
  sessions_[0].clientId = clientId; sessions_[0].lastHeartbeatMs = nowMs; sessions_[0].lastCmdMs = nowMs; sessions_[0].active = true;
}

void RotorWebServer::clearMotionClient(uint32_t clientId) {
  for (auto& s : sessions_) { if (s.active && s.clientId == clientId) s = MotionSession{}; }
}

void RotorWebServer::checkSessionTimeouts(uint32_t nowMs) {
  const uint32_t timeoutMs = cfg_ ? cfg_->motionTimeoutMs : 1000;
  for (auto& s : sessions_) {
    if (!s.active) continue;
    if ((nowMs - s.lastHeartbeatMs) > timeoutMs) {
      Serial.printf("[WS] session #%lu timeout - forcing STOP\n", (unsigned long)s.clientId);
      s = MotionSession{};
      if (rotor_) rotor_->requestStop();
    }
  }
}

void RotorWebServer::sendAck(AsyncWebSocketClient* client, const char* cmd, bool ok, const char* err) {
  JsonDocument doc;
  doc["type"] = "ack"; doc["cmd"] = cmd; doc["ok"] = ok; if (err && err[0]) doc["error"] = err;
  String out; serializeJson(doc, out); client->text(out);
}

void RotorWebServer::sendStateToClient(AsyncWebSocketClient* client) {
  if (!rotor_) return;
  const auto& s = rotor_->state();
  JsonDocument doc;
  doc["type"] = "state";
  doc["schemaVersion"] = config_store::kConfigSchemaVersion;
  doc["positionValid"] = s.positionValid == PositionValidity::VALID;
  doc["azimuthKnown"] = s.azimuthKnown;
  doc["azimuthDeg"] = s.azimuthDeg;
  doc["adcRaw"] = s.adcRaw;
  doc["adcMv"] = s.adcMillivolts;
  doc["motionRequested"] = motionText(s.motionRequest);
  doc["relayOutputEnabled"] = relayOutText(s.relayOutputEnabled);
  doc["relayDirection"] = relayDirText(s.relayDirection);
  doc["fault"] = faultText(s.fault);
  doc["hardwareValidated"] = s.hardwareValidated;
  doc["powerControlEnabled"] = s.powerControlEnabled;
  doc["calibrated"] = s.calibration.calibrated;
  JsonObject net = doc["network"].to<JsonObject>();
  net["status"] = net_ ? net_->statusString() : "UNKNOWN";
  net["ip"] = net_ ? net_->ipString() : "";
  net["ap"] = net_ ? net_->isApMode() : false;
  String out; serializeJson(doc, out); client->text(out);
}

void RotorWebServer::broadcastState(uint32_t nowMs) {
  if (nowMs - lastBroadcastMs_ < 500) return;
  lastBroadcastMs_ = nowMs;
  if (!rotor_) return;
  const auto& s = rotor_->state();
  JsonDocument doc;
  doc["type"] = "state";
  doc["schemaVersion"] = config_store::kConfigSchemaVersion;
  doc["positionValid"] = s.positionValid == PositionValidity::VALID;
  doc["azimuthKnown"] = s.azimuthKnown;
  doc["azimuthDeg"] = s.azimuthDeg;
  doc["motionRequested"] = motionText(s.motionRequest);
  doc["relayOutputEnabled"] = relayOutText(s.relayOutputEnabled);
  doc["relayDirection"] = relayDirText(s.relayDirection);
  doc["fault"] = faultText(s.fault);
  doc["hardwareValidated"] = s.hardwareValidated;
  doc["powerControlEnabled"] = s.powerControlEnabled;
  doc["calibrated"] = s.calibration.calibrated;
  JsonObject net = doc["network"].to<JsonObject>();
  net["status"] = net_ ? net_->statusString() : "UNKNOWN";
  net["ip"] = net_ ? net_->ipString() : "";
  net["ap"] = net_ ? net_->isApMode() : false;
  String out; serializeJson(doc, out); ws_.textAll(out);
}

bool RotorWebServer::consumeTouchCalibrationRequest() {
  bool v = touchCalRequest_;
  touchCalRequest_ = false;
  return v;
}

void RotorWebServer::update(uint32_t nowMs) {
  ws_.cleanupClients();
  checkSessionTimeouts(nowMs);
  broadcastState(nowMs);
}
