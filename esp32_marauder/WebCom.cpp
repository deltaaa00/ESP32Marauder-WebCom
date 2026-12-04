#include "configs.h"
#ifdef WEB_COM
#include "WebCom.h"
#include "WiFiScan.h"

WebCom webCom;
WebComSerial webComSerial;

static const char page[] PROGMEM = R"WEB(<!doctype html><html lang="en"><meta name="viewport" content="width=device-width,initial-scale=1"><meta charset="utf-8"><title>Marauder WebCom</title><style>body{margin:0;background:#15191c;color:#e7eded;font:16px system-ui}main{max-width:900px;margin:auto;padding:20px}h1{font-size:22px}#out{box-sizing:border-box;height:65vh;overflow:auto;white-space:pre-wrap;overflow-wrap:anywhere;background:#090d0f;padding:14px;border:1px solid #4d626b;border-radius:6px;font:13px/1.45 monospace}form{display:flex;gap:8px;margin-top:12px;flex-wrap:wrap;align-items:center}label{font-size:14px}#seconds{flex:0 0 65px;width:65px}input{flex:1;min-width:0;padding:12px;background:#fff;border:0;border-radius:5px;font:16px monospace}button{padding:12px 18px;border:0;border-radius:5px;background:#5ec3ad;color:#06120e;font-weight:700}small{color:#a9b7bc}</style><main><h1>Marauder WebCom</h1><p><small>Set a duration of 1–120 seconds for long-running actions. The access point will return when the action stops; reconnect to continue.</small></p><div id="out" role="log" aria-live="polite"></div><form id="form"><input id="cmd" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="help"><label for="seconds">Seconds</label><input id="seconds" type="number" min="1" max="120" value="10" required><button>Send</button></form><p id="status"><small>Connecting…</small></p></main><script>let pos=0;const out=document.querySelector('#out'),status=document.querySelector('#status'),cmd=document.querySelector('#cmd');async function poll(){try{const r=await fetch('/api/output?since='+pos,{cache:'no-store'});if(!r.ok)throw Error(r.status);const d=await r.json();pos=d.next;if(d.text){out.textContent+=d.text;if(out.textContent.length>30000)out.textContent=out.textContent.slice(-25000);out.scrollTop=out.scrollHeight}status.textContent='Connected'}catch(e){status.textContent='Connection lost. Retrying…'}setTimeout(poll,700)}document.querySelector('#form').onsubmit=async e=>{e.preventDefault();const value=cmd.value.trim();if(!value)return;try{const r=await fetch('/api/command',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams({command:value,seconds:document.querySelector('#seconds').value})});if(!r.ok)throw Error(await r.text());cmd.value=''}catch(e){status.textContent='Command not sent: '+e.message}};poll();</script></html>)WEB";

void WebCom::append(uint8_t byte) {
  portENTER_CRITICAL(&lock);
  log[nextByte % logSize] = static_cast<char>(byte);
  ++nextByte;
  portEXIT_CRITICAL(&lock);
}

bool WebCom::takeCommand(String& command, uint16_t& seconds) {
  char copy[sizeof(pending)];
  portENTER_CRITICAL(&lock);
  bool found = hasPending;
  if (found) {
    memcpy(copy, pending, sizeof(copy));
    seconds = pendingSeconds;
    hasPending = false;
  }
  portEXIT_CRITICAL(&lock);
  if (found) command = copy;
  return found;
}

bool WebCom::takeRepeatRequest() {
  portENTER_CRITICAL(&lock);
  bool requested = repeatRequested;
  repeatRequested = false;
  portEXIT_CRITICAL(&lock);
  return requested;
}

void WebCom::armTimedAction(uint16_t seconds) {
  actionStartedAt = millis();
  actionDurationMs = static_cast<uint32_t>(seconds) * 1000;
  actionTimerActive = true;
}

void WebCom::poll(WiFiScan& scanner) {
  const bool buttonDown = digitalRead(WEBCOM_REPEAT_BUTTON_PIN) == LOW;
  if (buttonDown != repeatButtonWasDown && millis() - repeatButtonChangedAt >= 35) {
    repeatButtonChangedAt = millis();
    repeatButtonWasDown = buttonDown;
    if (buttonDown) {
      portENTER_CRITICAL(&lock);
      repeatRequested = true;
      portEXIT_CRITICAL(&lock);
    }
  }

  if (actionTimerActive) {
    if (scanner.currentScanMode == WIFI_SCAN_OFF) {
      actionTimerActive = false;
    } else if (millis() - actionStartedAt >= actionDurationMs) {
      actionTimerActive = false;
      scanner.StartScan(WIFI_SCAN_OFF);
      webComSerial.println("WebCom: timed action stopped; access point restored");
    }
  }
  // Scans may switch Wi-Fi off or into station mode. Restore the AP when idle.
  static uint32_t lastAttempt = 0;
  if (scanner.currentScanMode != WIFI_SCAN_OFF || (WiFi.getMode() & WIFI_AP)) return;
  if (millis() - lastAttempt < 2000) return;
  lastAttempt = millis();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Marauder-WebCom", "marauder32");
}

void WebCom::begin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Marauder-WebCom", "marauder32");
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    request->send_P(200, "text/html; charset=utf-8", page);
  });
  server.on("/api/command", HTTP_POST, [this](AsyncWebServerRequest* request) {
    if (!request->hasParam("command", true)) {
      request->send(400, "text/plain", "Missing command");
      return;
    }
    String command = request->getParam("command", true)->value();
    command.trim();
    if (!command.length() || command.length() >= sizeof(pending) || command.indexOf('\n') >= 0 || command.indexOf('\r') >= 0) {
      request->send(400, "text/plain", "Invalid command");
      return;
    }
    if (!request->hasParam("seconds", true)) {
      request->send(400, "text/plain", "Missing duration");
      return;
    }
    String duration = request->getParam("seconds", true)->value();
    for (size_t i = 0; i < duration.length(); ++i) {
      if (duration[i] < '0' || duration[i] > '9') {
        request->send(400, "text/plain", "Invalid duration");
        return;
      }
    }
    int seconds = duration.toInt();
    if (seconds < 1 || seconds > 120) {
      request->send(400, "text/plain", "Duration must be 1-120 seconds");
      return;
    }
    portENTER_CRITICAL(&lock);
    bool busy = hasPending;
    if (!busy) {
      memcpy(pending, command.c_str(), command.length() + 1);
      pendingSeconds = static_cast<uint16_t>(seconds);
      hasPending = true;
    }
    portEXIT_CRITICAL(&lock);
    request->send(busy ? 409 : 200, "text/plain", busy ? "Command queue busy" : "OK");
  });
  server.on("/api/output", HTTP_GET, [this](AsyncWebServerRequest* request) {
    uint32_t since = request->hasParam("since") ? strtoul(request->getParam("since")->value().c_str(), nullptr, 10) : 0;
    String output;
    uint32_t end;
    portENTER_CRITICAL(&lock);
    end = nextByte;
    uint32_t first = end > logSize ? end - logSize : 0;
    if (since < first || since > end) since = first;
    portEXIT_CRITICAL(&lock);
    output.reserve(end - since);
    for (uint32_t i = since; i < end; ++i) {
      portENTER_CRITICAL(&lock);
      char byte = log[i % logSize];
      portEXIT_CRITICAL(&lock);
      output += byte;
    }
    String json = "{\"next\":" + String(end) + ",\"text\":\"";
    for (size_t i = 0; i < output.length(); ++i) {
      char c = output[i];
      if (c == '"' || c == '\\') json += '\\';
      if (c == '\n') json += "\\n";
      else if (c == '\r') json += "\\r";
      else if (static_cast<uint8_t>(c) < 32) { /* ignore control bytes */ }
      else json += c;
    }
    json += "\"}";
    request->send(200, "application/json", json);
  });
  server.begin();
}
#endif
