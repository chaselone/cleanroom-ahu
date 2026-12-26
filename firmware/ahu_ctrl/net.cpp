/* net.cpp —— WiFi(AP+STA) + HTTP（内嵌 HMI）+ Modbus TCP 从站 */
#include "net.h"
#include "io.h"
#include "sim.h"
#include "mb.h"
#include <WiFi.h>
#include <WebServer.h>
#include "web_assets.h"      /* 由 tools/embed_hmi.py 从 hmi/ 生成 */

static WebServer web(80);
static WiFiServer mbTcp(MB_TCP_PORT);
static WiFiClient mbClient;

static bool     staTried = false;
static uint32_t staMs = 0;

/* ---------- 静态页 ---------- */
struct Asset { const char* path; const char* mime; const char* data; uint32_t len; };

static const Asset ASSETS[] = {
  { "/",                "text/html; charset=utf-8",        HMI_INDEX_HTML, HMI_INDEX_HTML_LEN },
  { "/index.html",      "text/html; charset=utf-8",        HMI_INDEX_HTML, HMI_INDEX_HTML_LEN },
  { "/css/style.css",   "text/css; charset=utf-8",          HMI_STYLE_CSS,  HMI_STYLE_CSS_LEN  },
  { "/js/data.js",      "application/javascript; charset=utf-8", HMI_DATA_JS, HMI_DATA_JS_LEN   },
  { "/js/config.js",    "application/javascript; charset=utf-8", HMI_CONFIG_JS, HMI_CONFIG_JS_LEN },
  { "/js/components.js","application/javascript; charset=utf-8", HMI_COMP_JS, HMI_COMP_JS_LEN   },
  { "/js/views.js",     "application/javascript; charset=utf-8", HMI_VIEWS_JS, HMI_VIEWS_JS_LEN },
  { "/js/net.js",       "application/javascript; charset=utf-8", HMI_NET_JS,  HMI_NET_JS_LEN    },
  { "/js/app.js",       "application/javascript; charset=utf-8", HMI_APP_JS,  HMI_APP_JS_LEN    },
};
static const uint8_t ASSET_N = sizeof(ASSETS) / sizeof(ASSETS[0]);

static void sendAsset(const Asset& a) {
  web.sendHeader("Cache-Control", "no-store");
  web.send_P(200, a.mime, a.data, a.len);
}

/* ---------- /api/state：给 HMI 的原始点值 ---------- */
static void apiState() {
  String j;
  j.reserve(1400);
  char buf[24];

  j += F("{\"t\":"); j += millis();
  j += F(",\"mode\":"); j += mbHr(MB_HR_BASE + 0);
  j += F(",\"season\":"); j += mbHr(MB_HR_BASE + 1);
  j += F(",\"sim\":{\"mode\":"); j += simModeOn() ? 1 : 0;
  j += F(",\"force\":"); j += simForceOn() ? 1 : 0; j += '}';
  j += F(",\"unacked\":"); j += mbHr(MB_HR_BASE + 4);

  j += F(",\"ai\":[");
  for (uint8_t i = 0; i < AI_COUNT; i++) {
    float v = AI(i);
    if (i) j += ',';
    if (isnan(v)) j += F("null");
    else { snprintf(buf, sizeof(buf), "%.2f", v); j += buf; }
  }
  j += F("],\"di\":[");
  for (uint8_t i = 0; i < DI_COUNT; i++) { if (i) j += ','; j += DI(i) ? '1' : '0'; }
  j += F("],\"do\":[");
  for (uint8_t i = 0; i < DO_COUNT; i++) { if (i) j += ','; j += DOState(i) ? '1' : '0'; }
  j += F("],\"ao\":[");
  for (uint8_t i = 0; i < AO_COUNT; i++) {
    if (i) j += ',';
    snprintf(buf, sizeof(buf), "%.1f", AOState(i));
    j += buf;
  }
  j += F("],\"alarm\":[");
  j += mbHr(MB_HR_BASE + 2); j += ','; j += mbHr(MB_HR_BASE + 3);
  j += F("]}");

  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

/* ---------- /api/cmd?c=run|stop|standby|sanitize|reset ---------- */
static void apiCmd() {
  String c = web.arg("c");
  uint8_t v = 0;
  if      (c == "run")      v = 1;
  else if (c == "stop")     v = 2;
  else if (c == "standby")  v = 3;
  else if (c == "sanitize") v = 4;
  else if (c == "reset")    v = 5;
  if (v) mbSetHr(MB_HR_BASE + 5, v);        /* 状态机下一拍取走 */
  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.send(200, "application/json", String(F("{\"ok\":")) + (v ? 1 : 0) + "}");
}

/* ---------- /api/sim?k=mode|force|clear&v=0|1 ---------- */
static void apiSim() {
  String k = web.arg("k");
  int v = web.arg("v").toInt();
  if (k == "mode")       simSetMode(v != 0);
  else if (k == "force") simSetForce(v != 0);
  else if (k == "clear") simClearAll();
  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.send(200, "application/json", String(F("{\"ok\":1,\"mode\":")) + (simModeOn() ? 1 : 0)
            + F(",\"force\":") + (simForceOn() ? 1 : 0) + "}");
}

/* ---------- /api/force?k=ai|di&i=序号&v=值 ---------- */
static void apiForce() {
  String k = web.arg("k");
  int i = web.arg("i").toInt();
  float v = web.arg("v").toFloat();
  if (k == "ai" && i >= 0 && i < AI_COUNT) {
    long x = lround(v * 10.0f);
    if (x < -32768) x = -32768;
    if (x > 32767) x = 32767;
    simPutAiRaw(i, (uint16_t)(int16_t)x);
  } else if (k == "di" && i >= 0 && i < DI_COUNT) {
    simPutDiRaw(i, v > 0.5f ? 1 : 0);
  }
  web.sendHeader("Access-Control-Allow-Origin", "*");
  web.send(200, "application/json", F("{\"ok\":1}"));
}

void netBegin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("AHU-01", "cleanroom");        /* 无路由器也能在现场用 */
  delay(120);

  web.on("/api/state", HTTP_GET, apiState);
  web.on("/api/cmd",   HTTP_GET, apiCmd);
  web.on("/api/sim",   HTTP_GET, apiSim);
  web.on("/api/force", HTTP_GET, apiForce);

  /* 必须按值捕获：按引用捕获循环变量会让所有 handler 都指向最后一个资源 */
  for (uint8_t i = 0; i < ASSET_N; i++) {
    Asset a = ASSETS[i];
    web.on(a.path, HTTP_GET, [a]() { sendAsset(a); });
  }
  web.onNotFound([]() { web.send(404, "text/plain", "not found"); });

  web.begin();
  mbTcp.begin();

  Serial.printf("AP: AHU-01 / cleanroom  →  http://%s/\n", WiFi.softAPIP().toString().c_str());
  Serial.printf("Modbus TCP: %s:%d  单元号 %d\n", WiFi.softAPIP().toString().c_str(), MB_TCP_PORT, MB_SLAVE_ID);
}

bool netOnline() { return WiFi.status() == WL_CONNECTED || WiFi.softAPgetStationNum() > 0; }

/* ---------- Modbus TCP 一帧 ---------- */
static void pumpModbusTcp() {
  if (!mbClient || !mbClient.connected()) {
    WiFiClient c = mbTcp.available();
    if (c) { mbClient = c; }
    return;
  }
  if (mbClient.available() < 8) return;

  uint8_t mbap[7];
  mbClient.read(mbap, 7);
  uint16_t txId  = (mbap[0] << 8) | mbap[1];
  uint16_t proto = (mbap[2] << 8) | mbap[3];
  uint16_t plen  = (mbap[5] << 8) | mbap[6];
  if (proto != 0 || plen < 2 || plen > 260) { mbClient.stop(); return; }

  uint8_t pdu[256];
  uint16_t n = 0;
  uint32_t t0 = millis();
  while (n < plen - 1 && millis() - t0 < 100) {
    if (mbClient.available()) pdu[n++] = mbClient.read();
  }
  if (n < 2) return;

  uint8_t unit = mbap[4];
  uint8_t resp[300];
  uint8_t rlen = mbHandlePdu(pdu, n, resp);
  if (!rlen) return;

  uint16_t rplen = rlen + 1;
  uint8_t hdr[7] = { (uint8_t)(txId >> 8), (uint8_t)txId, 0, 0,
                     (uint8_t)(rplen >> 8), (uint8_t)rplen, unit };
  mbClient.write(hdr, 7);
  mbClient.write(resp, rlen);
}

void netPoll() {
  web.handleClient();
  pumpModbusTcp();

#if MB_RTU_SLAVE
  static uint8_t rt[256]; static uint8_t rtLen = 0;
  while (Serial1.available()) {
    if (rtLen < sizeof(rt)) rt[rtLen++] = Serial1.read();
    if (rtLen >= 256) rtLen = 0;
  }
  if (rtLen >= 8) { mbRtuFeed(rt, rtLen); rtLen = 0; }
#endif
}
