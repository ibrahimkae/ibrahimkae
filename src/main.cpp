/* =========================================================================
   HUD OS v20 ULTIMATE
   - Fixed: Non-blocking Async Logic
   - Features: BLE OBD, Web Mirroring (Bi-directional), OTA, Sine Wave Sim, Ring Buffer, Tools, DTC
   ========================================================================= */

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

#include "web_interface.h"

// -----------------------
// 1. DONANIM
// -----------------------
#define I2C_SDA 5
#define I2C_SCL 6
#define BUTTON_PIN 9

U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, I2C_SCL, I2C_SDA);
Preferences prefs;
WebServer server(80);
WebSocketsServer wsServer(81);

String targetMAC = "1c:a1:35:69:8d:c5";

// -----------------------
// 2. VERİ YAPILARI
// -----------------------
struct PIDDef { const char* name; const char* pid; uint8_t type; const char* unit; float minV; float maxV; };

const PIDDef DB[] = {
  {"RPM","010C",0,"",0,6000}, {"HIZ","010D",0,"kmh",0,240}, {"TURBO","010B",2,"bar",-1.0,2.5},
  {"HARARET","0105",0,"C",0,130}, {"AKU","ATRV",3,"V",11.0,15.0}, {"YUK","0104",0,"%",0,100},
  {"GAZ","0111",0,"%",0,100}, {"MAF","0110",1,"gs",0,200}, {"AVANS","010E",1,"deg",-20,50},
  {"EMME","010F",0,"C",0,80}, {"YAKIT","012F",0,"%",0,100}, {"AFR","0144",2,"r",10,20},
  {"YAG SIC.","015C",0,"C",0,150}, {"TORK","0163",0,"Nm",0,400}, {"RAIL P","0123",0,"kPa",0,20000},
  {"SIL1","CUST",0,"",0,100}, {"SIL2","CUST",0,"",0,100}, {"SIL3","CUST",0,"",0,100}, {"SIL4","CUST",0,"",0,100},
  // New PIDs
  {"FUEL P","010A",0,"kPa",0,765}, {"INTAKE P","010B",0,"kPa",0,255}, {"TIMING","010E",1,"deg",-64,63.5},
  {"EGR","012C",0,"%",0,100}, {"FUEL LEV","012F",0,"%",0,100}, {"BARO","0133",0,"kPa",0,255},
  {"CAT T11","013C",0,"C",-40,1000}, {"AMBIENT","0146",0,"C",-40,215}, {"OIL T","015C",0,"C",-40,210}
};
const int DB_LEN = sizeof(DB)/sizeof(DB[0]);

struct SlotCfg {
  int pidIdx; String label; int valFontPx; int lblFontPx; int graphType; int align; int xOff; int yOff;
  int lx; int ly; int lf; int gx; int gy; int gw; int gh; int unitPos;
};

struct Page {
    String name;
    int layoutType;
    bool hideSep;
    int sepOff;
    SlotCfg slots[4];
};

#define MAX_PAGES 5
Page pages[MAX_PAGES];
int pageCount = 3;
int activePage = 0;

bool showUnits = true;
int rotation = 0;
bool invertColor = false;

unsigned long btnPressTime = 0;
bool wifiMode = false;
bool deviceSimMode = false;
bool webMirrorMode = false;
unsigned long lastTelemetryPush = 0;
unsigned long lastStateChange = 0;

// BLE GLOBALS
#define SERVICE_UUID "0000fff0-0000-1000-8000-00805f9b34fb"
#define UUID_NOTIFY  "0000fff1-0000-1000-8000-00805f9b34fb"
#define UUID_WRITE   "0000fff2-0000-1000-8000-00805f9b34fb"

BLEAdvertisedDevice* myDevice = nullptr;
BLEClient* pClient = nullptr;
BLERemoteCharacteristic* pCharWrite = nullptr;
BLERemoteCharacteristic* pCharNotify = nullptr;

bool connected = false;
bool doConnect = false;
uint8_t stepOBD = 0;
unsigned long lastCmdTime = 0;
int curSlotIdx = 0;

// Ring Buffer
#define NOTIFY_RING_CAP 2048
static char notifyRing[NOTIFY_RING_CAP];
static volatile size_t notifyHead = 0;
static volatile size_t notifyTail = 0;

// DATA
String valStr[4] = {"0","0","0","0"};
float rawVals[4] = {0,0,0,0};
float smoothVals[4] = {0,0,0,0};
uint8_t chartBuf[4][40];
int chartHead = 0;
float turboLagWindow[8];
int turboLagIdx = 0;
int turboLagCount = 0;

// CUSTOM CMD
bool customCmdPending = false;
String customCmdStr = "";
bool dtcPending = false;
bool dtcClearPending = false;

// -----------------------
// FUNCTION PROTOTYPES
// -----------------------
size_t notifyReadLine(char *out, size_t outCap);
void drawScreen();
void drawWifiScreen();
void drawBootStatus(const char* msg);
void sendCmd(const char *cmd);
void wsBroadcastTelemetry();
void runInternalSimulation();
void parseHexFrame(String hex);
void processNotifyBuffer();
bool connectToDevice();
void handleRoot();
void handleSave();
void handleSync();
void handleCmd();
void logToWeb(String msg);
void sendDTCResult(String codes);

// -----------------------
// BLE CLASSES
// -----------------------
static inline void notifyPush(const char *data, size_t len) {
  for (size_t i = 0; i < len; ++i) {
    size_t next = (notifyHead + 1) % NOTIFY_RING_CAP;
    if (next != notifyTail) { notifyRing[notifyHead] = data[i]; notifyHead = next; }
  }
}

static void notifyCB(BLERemoteCharacteristic* p, uint8_t* data, size_t length, bool isNotify) {
  notifyPush((const char*)data, length);
}

class MyClientCB : public BLEClientCallbacks {
  void onConnect(BLEClient* p) { connected = true; }
  void onDisconnect(BLEClient* p) { connected = false; stepOBD = 0; }
};

class MyScanCB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice d) {
    if (String(d.getAddress().toString().c_str()) == targetMAC) {
      BLEDevice::getScan()->stop();
      myDevice = new BLEAdvertisedDevice(d);
      doConnect = true;
    }
  }
};

// -----------------------
// RING BUFFER READ
// -----------------------
size_t notifyReadLine(char *out, size_t outCap) {
  size_t written = 0;
  bool found = false;
  size_t tempTail = notifyTail;
  while (tempTail != notifyHead) {
      char c = notifyRing[tempTail];
      tempTail = (tempTail + 1) % NOTIFY_RING_CAP;
      if (c == '\r' || c == '>' || c == '\n') { found = true; break; }
  }
  if (!found) return 0;

  while (notifyTail != notifyHead) {
    char c = notifyRing[notifyTail];
    notifyTail = (notifyTail + 1) % NOTIFY_RING_CAP;
    if (c == '\r' || c == '\n' || c == '>') {
      if (written > 0) { found = true; break; } continue;
    }
    if (written < outCap - 1) out[written++] = c;
  }
  out[written] = '\0';
  return written;
}

// -----------------------
// GRAPHICS ENGINE
// -----------------------
const uint8_t* getFontByPx(int px) {
  if (px <= 6) return u8g2_font_profont10_tr;
  if (px <= 8) return u8g2_font_profont12_tr;
  if (px <= 10) return u8g2_font_profont15_tr;
  if (px <= 12) return u8g2_font_profont17_tr;
  if (px <= 14) return u8g2_font_profont22_tr;
  if (px <= 18) return u8g2_font_logisoso16_tn;
  if (px <= 24) return u8g2_font_logisoso24_tn;
  if (px <= 32) return u8g2_font_logisoso32_tn;
  return u8g2_font_logisoso32_tn;
}

void drawSlot(int x, int y, int w, int h, int slotId) {
  SlotCfg cfg = pages[activePage].slots[slotId];
  String val = valStr[slotId];
  if(val == "NaN" || val == "null" || val.length() == 0) val = "0";

  // GRAPH
  if(cfg.graphType > 0) {
    float minV = DB[cfg.pidIdx].minV; float maxV = DB[cfg.pidIdx].maxV;
    float curV = rawVals[slotId];
    int gX = x + cfg.gx; int gY = y + cfg.gy;
    int gW = (cfg.gw != 0) ? cfg.gw : w; int gH = (cfg.gh != 0) ? cfg.gh : h;

    if(cfg.graphType == 1 || cfg.graphType == 2) {
      chartBuf[slotId][chartHead] = map(constrain(curV, minV, maxV), minV, maxV, 0, gH);
      for(int i=0; i<gW-1; i++) {
        if(i >= 39) break;
        int idx = (chartHead + 1 + i) % 40;
        int next = (chartHead + 2 + i) % 40;
        int y1 = gY + gH - chartBuf[slotId][idx];
        int y2 = gY + gH - chartBuf[slotId][next];
        u8g2.drawLine(gX+i, y1, gX+i+1, y2);
        if(cfg.graphType == 2) u8g2.drawLine(gX+i, gY+gH, gX+i, y1);
      }
    } else if(cfg.graphType == 3) {
      int bw = map(constrain(curV, minV, maxV), minV, maxV, 0, gW);
      u8g2.drawBox(gX, gY+gH-4, bw, 4);
    } else if(cfg.graphType == 4) {
      int bw = map(constrain(curV, minV, maxV), minV, maxV, 0, gW);
      u8g2.drawFrame(gX, gY+gH-6, gW, 6); u8g2.drawBox(gX, gY+gH-6, bw, 6);
    }
  }

  // LABEL
  bool hasLabel = (cfg.label.length() > 0);
  int labelH = 0;
  if(hasLabel) {
    u8g2.setFont(getFontByPx(cfg.lblFontPx));
    int wL = u8g2.getStrWidth(cfg.label.c_str());
    labelH = cfg.lblFontPx;
    int xL = x + (w - wL) / 2;
    if(cfg.align == 1) xL = x + 1;
    if(cfg.align == 2) xL = x + w - wL - 1;
    u8g2.drawStr(xL + cfg.xOff + cfg.lx, y + 7 + cfg.yOff + cfg.ly, cfg.label.c_str());
  }

  // VALUE
  u8g2.setFont(getFontByPx(cfg.valFontPx));
  int wV = u8g2.getStrWidth(val.c_str());
  int hV = u8g2.getMaxCharHeight();

  String unit = "";
  if(showUnits) unit = DB[cfg.pidIdx].unit;
  bool drawUnit = (showUnits && cfg.unitPos != 2 && unit.length() > 0);

  u8g2.setFont(u8g2_font_profont10_tr);
  int wU = u8g2.getStrWidth(unit.c_str());
  u8g2.setFont(getFontByPx(cfg.valFontPx));

  int totalW = wV;
  if(drawUnit && cfg.unitPos == 0) totalW += wU + 2;

  int startX = x + (w - totalW) / 2;
  if(cfg.align == 1) startX = x + 1;
  if(cfg.align == 2) startX = x + w - totalW - 1;

  int availH = hasLabel ? (h - labelH) : h;
  int startY = hasLabel ? (y + labelH) : y;
  int drawY = startY + (availH / 2) + (hV / 3);
  if(drawUnit && cfg.unitPos == 1) drawY -= 4;

  if(cfg.graphType > 0) u8g2.setDrawColor(2);
  u8g2.drawStr(startX + cfg.xOff, drawY + cfg.yOff, val.c_str());

  if(drawUnit) {
    u8g2.setFont(u8g2_font_profont10_tr);
    if(cfg.unitPos == 0) {
       u8g2.drawStr(startX + wV + 2 + cfg.xOff, drawY + cfg.yOff, unit.c_str());
    } else {
       int uX = x + (w - wU) / 2;
       if(cfg.align == 1) uX = x + 1;
       if(cfg.align == 2) uX = x + w - wU - 1;
       u8g2.drawStr(uX + cfg.xOff, drawY + 8 + cfg.yOff, unit.c_str());
    }
  }
  u8g2.setDrawColor(1);
}

void drawScreen() {
  u8g2.clearBuffer();
  if(invertColor) u8g2.sendF("c", 0xa7); else u8g2.sendF("c", 0xa6);
  switch(rotation) {
    case 0: u8g2.setDisplayRotation(U8G2_R0); break;
    case 1: u8g2.setDisplayRotation(U8G2_R1); break;
    case 2: u8g2.setDisplayRotation(U8G2_R2); break;
    case 3: u8g2.setDisplayRotation(U8G2_R3); break;
    default: u8g2.setDisplayRotation(U8G2_R0); break;
  }
  int lt = pages[activePage].layoutType;
  bool hideSep = pages[activePage].hideSep;
  int sepOff = pages[activePage].sepOff;

  if(lt == 0) drawSlot(0, 0, 72, 40, 0);
  else if(lt == 1) { int mid=35+sepOff; drawSlot(0,0,mid,40,0); if(!hideSep) u8g2.drawLine(mid,0,mid,40); drawSlot(mid+2,0,72-mid-2,40,1); }
  else if(lt == 2) { int mid=19+sepOff; drawSlot(0,0,72,mid,0); if(!hideSep) u8g2.drawLine(0,mid,72,mid); drawSlot(0,mid+2,72,40-mid-2,1); }
  else if(lt == 3) { int sx=40+sepOff; drawSlot(0,0,sx,40,0); if(!hideSep) u8g2.drawLine(sx,0,sx,40); drawSlot(sx+2,0,72-sx-2,19,1); if(!hideSep) u8g2.drawLine(sx+2,19,72,19); drawSlot(sx+2,21,72-sx-2,19,2); }
  else if(lt == 4) { int sy=24+sepOff; drawSlot(0,0,72,sy,0); if(!hideSep) u8g2.drawLine(0,sy,72,sy); drawSlot(0,sy+2,35,40-sy-2,1); if(!hideSep) u8g2.drawLine(35,sy+2,35,40); drawSlot(37,sy+2,35,40-sy-2,2); }
  else if(lt == 5) { int mx=35+sepOff; int my=19; drawSlot(0,0,mx,my,0); drawSlot(mx+2,0,72-mx-2,my,1); if(!hideSep){u8g2.drawLine(0,my,72,my);u8g2.drawLine(mx,0,mx,40);} drawSlot(0,my+2,mx,40-my-2,2); drawSlot(mx+2,my+2,72-mx-2,40-my-2,3); }
  else if(lt == 6) { drawSlot(0, 0, 72, 40, 0); }
  u8g2.sendBuffer();
  chartHead++; if(chartHead>=40) chartHead=0;
}

void drawWifiScreen() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_profont10_tr);
    int w = u8g2.getStrWidth("HUD WEB MODE");
    u8g2.drawStr((72-w)/2, 8, "HUD WEB MODE");
    u8g2.drawLine(0,10,72,10);

    u8g2.setFont(u8g2_font_5x7_tr);
    u8g2.drawStr(2, 22, "HUD-PRO");
    const char* ipText = "192.168.4.1";
    int ipW = u8g2.getStrWidth(ipText);
    u8g2.drawStr((72-ipW)/2, 36, ipText);
    u8g2.sendBuffer();
}

void drawCountdown(int seconds) {
    u8g2.clearBuffer();
    u8g2.drawFrame(0,0,72,40);
    u8g2.setFont(u8g2_font_logisoso24_tn);
    int w = u8g2.getStrWidth(String(seconds).c_str());
    u8g2.setCursor((72 - w) / 2, 32);
    u8g2.print(seconds);
    u8g2.sendBuffer();
}

void drawBootStatus(const char* msg) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_profont10_tr);
    int w = u8g2.getStrWidth(msg);
    u8g2.drawStr((72-w)/2, 25, msg);
    u8g2.drawFrame(0,0,72,40);
    u8g2.sendBuffer();
}

void runInternalSimulation() {
  Page &p = pages[activePage];
  int slots = (p.layoutType==0)?1:(p.layoutType<3)?2:(p.layoutType<5)?3:4;
  unsigned long t = millis();
  for (int i=0; i<slots; i++) {
      int pidIdx = p.slots[i].pidIdx;
      float min = DB[pidIdx].minV; float max = DB[pidIdx].maxV;
      float range = max - min;
      float wave = sin(t * 0.002 + (i * 1.5));
      float norm = (wave + 1.0) / 2.0;
      rawVals[i] = min + (range * norm);
      if(DB[pidIdx].type == 1 || DB[pidIdx].type == 2 || DB[pidIdx].type == 3) {
         valStr[i] = String(rawVals[i], 1);
      } else {
         valStr[i] = String((int)rawVals[i]);
      }
      if (showUnits) valStr[i] += DB[pidIdx].unit;
  }
  drawScreen();
}

// -----------------------
// WEB HANDLERS
// -----------------------
void handleRoot() {
  String h = index_html;
  String dbJson = "[";
  for(int i=0; i<DB_LEN; i++) dbJson += "{n:'" + String(DB[i].name) + "',u:'" + String(DB[i].unit) + "',min:" + String(DB[i].minV) + ",max:" + String(DB[i].maxV) + ",type:" + String(DB[i].type) + "},";
  dbJson += "]";
  h.replace("[%DB_JSON%]", dbJson);

  DynamicJsonDocument doc(16384);
  JsonArray arr = doc.to<JsonArray>();
  for(int i=0; i<pageCount; i++) {
    JsonObject p = arr.createNestedObject();
    p["n"] = pages[i].name; p["l"] = pages[i].layoutType; p["hs"] = pages[i].hideSep; p["so"] = pages[i].sepOff;
    JsonArray s = p.createNestedArray("s");
    for(int j=0; j<4; j++) {
      JsonObject slot = s.createNestedObject();
      slot["p"] = pages[i].slots[j].pidIdx; slot["l"] = pages[i].slots[j].label;
      slot["f"] = pages[i].slots[j].valFontPx; slot["lf"] = pages[i].slots[j].lblFontPx;
      slot["g"] = pages[i].slots[j].graphType; slot["a"] = pages[i].slots[j].align;
      slot["x"] = pages[i].slots[j].xOff; slot["y"] = pages[i].slots[j].yOff;
      slot["lx"] = pages[i].slots[j].lx; slot["ly"] = pages[i].slots[j].ly;
      slot["gx"] = pages[i].slots[j].gx; slot["gy"] = pages[i].slots[j].gy; slot["gw"] = pages[i].slots[j].gw; slot["gh"] = pages[i].slots[j].gh;
      slot["up"] = pages[i].slots[j].unitPos;
    }
  }
  String pagesJson; serializeJson(doc, pagesJson);
  h.replace("[%PAGES_JSON%]", pagesJson);
  h.replace("%UNIT%", showUnits?"1":"0"); h.replace("%ROT%", String(rotation));
  server.send(200, "text/html", h);
}

void handleSync() {
  if(!webMirrorMode) return;
  if(server.hasArg("u")) showUnits = (server.arg("u") == "1");
  if(server.hasArg("r")) rotation = server.arg("r").toInt();
  if(server.hasArg("inv")) invertColor = (server.arg("inv") == "1");
  if(server.hasArg("pg")) activePage = server.arg("pg").toInt();
  if(server.hasArg("ly")) pages[activePage].layoutType = server.arg("ly").toInt();
  if(server.hasArg("hs")) pages[activePage].hideSep = (server.arg("hs")=="1");
  if(server.hasArg("so")) pages[activePage].sepOff = server.arg("so").toInt();

  for(int i=0; i<4; i++) {
    String s = String(i);
    if(server.hasArg("v"+s) && server.arg("v"+s) != "NaN") {
       valStr[i] = server.arg("v"+s);
       if(server.hasArg("r"+s)) rawVals[i] = server.arg("r"+s).toFloat();
    }
    if(server.hasArg("lbl"+s)) pages[activePage].slots[i].label = server.arg("lbl"+s);
    if(server.hasArg("pid"+s)) pages[activePage].slots[i].pidIdx = server.arg("pid"+s).toInt();
    if(server.hasArg("f"+s)) pages[activePage].slots[i].valFontPx = server.arg("f"+s).toInt();
    if(server.hasArg("lf"+s)) pages[activePage].slots[i].lblFontPx = server.arg("lf"+s).toInt();
    if(server.hasArg("g"+s)) pages[activePage].slots[i].graphType = server.arg("g"+s).toInt();
    if(server.hasArg("a"+s)) pages[activePage].slots[i].align = server.arg("a"+s).toInt();
    if(server.hasArg("x"+s)) pages[activePage].slots[i].xOff = server.arg("x"+s).toInt();
    if(server.hasArg("y"+s)) pages[activePage].slots[i].yOff = server.arg("y"+s).toInt();
    if(server.hasArg("lx"+s)) pages[activePage].slots[i].lx = server.arg("lx"+s).toInt();
    if(server.hasArg("ly"+s)) pages[activePage].slots[i].ly = server.arg("ly"+s).toInt();
    if(server.hasArg("gx"+s)) pages[activePage].slots[i].gx = server.arg("gx"+s).toInt();
    if(server.hasArg("gy"+s)) pages[activePage].slots[i].gy = server.arg("gy"+s).toInt();
    if(server.hasArg("gw"+s)) pages[activePage].slots[i].gw = server.arg("gw"+s).toInt();
    if(server.hasArg("gh"+s)) pages[activePage].slots[i].gh = server.arg("gh"+s).toInt();
    if(server.hasArg("up"+s)) pages[activePage].slots[i].unitPos = server.arg("up"+s).toInt();
  }
  server.send(200, "text/plain", "OK");
}

void handleSave() {
  if(server.hasArg("plain")) {
    DynamicJsonDocument doc(16384);
    deserializeJson(doc, server.arg("plain"));
    prefs.begin("hud_v10", false);
    prefs.putBool("u", doc["unit"]);
    prefs.putInt("r", doc["rot"]);
    prefs.putInt("pc", doc["pc"]);
    JsonArray pgs = doc["pages"];
    pageCount = doc["pc"];
    for(int i=0; i<pageCount; i++) {
      if(i >= MAX_PAGES) break;
      String k = String(i);
      prefs.putString(("n"+k).c_str(), pgs[i]["n"].as<String>());
      prefs.putInt(("ly"+k).c_str(), pgs[i]["l"]);
      prefs.putBool(("hs"+k).c_str(), pgs[i]["hs"]);
      prefs.putInt(("so"+k).c_str(), pgs[i]["so"]);
      JsonArray s = pgs[i]["s"];
      for(int j=0; j<4; j++) {
        String sk = k + String(j);
        prefs.putInt(("p"+sk).c_str(), s[j]["p"]);
        prefs.putString(("l"+sk).c_str(), s[j]["l"].as<String>());
        prefs.putInt(("f"+sk).c_str(), s[j]["f"]);
        prefs.putInt(("lf"+sk).c_str(), s[j]["lf"]);
        prefs.putInt(("g"+sk).c_str(), s[j]["g"]);
        prefs.putInt(("x"+sk).c_str(), s[j]["x"]);
        prefs.putInt(("y"+sk).c_str(), s[j]["y"]);
        prefs.putInt(("a"+sk).c_str(), s[j]["a"]);
        prefs.putInt(("lx"+sk).c_str(), s[j]["lx"]);
        prefs.putInt(("ly"+sk).c_str(), s[j]["ly"]);
        prefs.putInt(("gx"+sk).c_str(), s[j]["gx"]); prefs.putInt(("gy"+sk).c_str(), s[j]["gy"]);
        prefs.putInt(("gw"+sk).c_str(), s[j]["gw"]); prefs.putInt(("gh"+sk).c_str(), s[j]["gh"]);
        prefs.putInt(("up"+sk).c_str(), s[j]["up"]);
      }
    }
    prefs.end();
    server.send(200, "text/plain", "OK");
    delay(500); ESP.restart();
  }
}

void handleCmd() {
  if(server.hasArg("c")) {
    String c = server.arg("c");
    if(c == "READ_DTC") {
      dtcPending = true;
    } else if(c == "CLEAR_DTC") {
      dtcClearPending = true;
    } else {
      customCmdStr = c;
      customCmdPending = true;
    }
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Missing c");
  }
}

void logToWeb(String msg) {
    DynamicJsonDocument doc(1024);
    doc["type"] = "log";
    doc["msg"] = msg;
    String out; serializeJson(doc, out);
    wsServer.broadcastTXT(out);
}

void sendDTCResult(String codes) {
    DynamicJsonDocument doc(2048);
    doc["type"] = "dtc";
    // Parse codes if multiple, here we assume passed string is formatted or raw
    JsonArray arr = doc.createNestedArray("codes");
    // Simple split by newline
    int lastIndex = 0;
    while(lastIndex < codes.length()) {
       int nextIndex = codes.indexOf('\n', lastIndex);
       if(nextIndex == -1) nextIndex = codes.length();
       String line = codes.substring(lastIndex, nextIndex);
       line.trim();
       if(line.length() > 0) arr.add(line);
       lastIndex = nextIndex + 1;
    }
    String out; serializeJson(doc, out);
    wsServer.broadcastTXT(out);
}

void wsBroadcastTelemetry() {
  DynamicJsonDocument doc(1024);
  JsonArray arr = doc.createNestedArray("v");
  Page &p = pages[activePage];
  int slots = (p.layoutType==0)?1:(p.layoutType<3)?2:(p.layoutType<5)?3:4;
  for (int i=0;i<slots;i++){
    JsonObject item = arr.createNestedObject();
    item["l"] = p.slots[i].label;
    item["v"] = valStr[i];
  }
  String out; serializeJson(doc, out);
  wsServer.broadcastTXT(out);
}

void otaSetup() {
  ArduinoOTA.setHostname("hud-pro");
  ArduinoOTA.begin();
}

void parseHexFrame(String hex) {
  hex.replace(" ","");
  Page &p = pages[activePage];
  int count = (p.layoutType==0)?1:(p.layoutType<3)?2:(p.layoutType<5)?3:4;
  int pidIdx = p.slots[curSlotIdx].pidIdx;
  String pid = String(DB[pidIdx].pid);
  String head = "41" + pid.substring(2);

  if (hex.indexOf(head) != -1) {
    int idx = hex.indexOf(head);
    long A=0, B=0;
    if(hex.length() >= idx+6) A = strtol(hex.substring(idx+4,idx+6).c_str(), NULL, 16);
    if(hex.length() >= idx+8) B = strtol(hex.substring(idx+6,idx+8).c_str(), NULL, 16);
    float v = 0;
    if(pid == "010C") v = ((A*256)+B)/4.0;
    else if(DB[pidIdx].type == 2) v = (A<100)?0:(A-100)/100.0;
    else v = A;

    if(pid == "ATRV") { rawVals[curSlotIdx] = hex.toFloat(); valStr[curSlotIdx] = hex; }
    else {
       rawVals[curSlotIdx] = v;
       float alpha = (pid == "010C") ? 0.15 : 0.5;
       if(pid == "010B") {
          turboLagWindow[turboLagIdx] = v; turboLagIdx = (turboLagIdx+1)%8;
          if(turboLagCount<8) turboLagCount++;
          float sum=0; for(int i=0; i<turboLagCount; i++) sum+=turboLagWindow[i];
          v = sum/turboLagCount;
       }
       smoothVals[curSlotIdx] = (smoothVals[curSlotIdx] * (1.0 - alpha)) + (v * alpha);
       if(DB[pidIdx].type==1 || DB[pidIdx].type==2 || DB[pidIdx].type==3) {
          valStr[curSlotIdx] = String(smoothVals[curSlotIdx], 1);
       } else {
          valStr[curSlotIdx] = String((int)smoothVals[curSlotIdx]);
       }
    }
    if (showUnits) valStr[curSlotIdx] += DB[pidIdx].unit;
    curSlotIdx++; if(curSlotIdx >= count) curSlotIdx = 0;
  }
}

void processNotifyBuffer() {
  char line[64];

  // Non-blocking state machine for OBD Init
  unsigned long now = millis();

  if (stepOBD >= 1 && stepOBD < 5) {
      if (now - lastStateChange < 100) return; // Wait 100ms between init steps
  }

  // Handle Custom Commands first (High Priority)
  if (stepOBD == 5 && customCmdPending) {
      sendCmd(customCmdStr.c_str());
      customCmdPending = false;
      return;
  }

  if (stepOBD == 5 && dtcPending) {
      sendCmd("03"); // Request DTC
      dtcPending = false;
      return;
  }

  if (stepOBD == 5 && dtcClearPending) {
      sendCmd("04"); // Clear DTC
      dtcClearPending = false;
      return;
  }

  while (true) {
    size_t len = notifyReadLine(line, sizeof(line));
    if (len == 0) break;
    String s = String(line); s.trim();
    if(s.length() == 0) continue;

    // Log response if waiting for custom command response
    // But how do we know if it is a response to custom cmd?
    // We don't track request type easily here without more state.
    // For now, if we are in connected state, we log everything if in Tools mode (Web).
    if(wifiMode) logToWeb(s);

    if (stepOBD == 1) {
        if(s.indexOf("ELM") != -1 || s.indexOf("ok") != -1 || s.indexOf(">") != -1) {
            stepOBD=2; lastStateChange=now; sendCmd("AT E0");
        }
    }
    else if (stepOBD == 2) {
        if(s.indexOf("OK") != -1 || s.indexOf(">") != -1) {
            stepOBD=3; lastStateChange=now; sendCmd("AT SP 6");
        }
    }
    else if (stepOBD == 3) {
        if(s.indexOf("OK") != -1 || s.indexOf(">") != -1) {
            stepOBD=4; lastStateChange=now; sendCmd("0100");
        }
    }
    else if (stepOBD == 4) {
       if(s.indexOf("SEARCH")==-1) {
         stepOBD=5; drawBootStatus("HAZIR"); lastStateChange=now;
         sendCmd(DB[pages[activePage].slots[curSlotIdx].pidIdx].pid);
       } else {
         // Keep retrying 0100 if searching
         if(now - lastStateChange > 1000) {
             sendCmd("0100"); lastStateChange=now;
         }
       }
    }
    else if (stepOBD == 5) {
       if(s.startsWith("43")) { // DTC Response
           sendDTCResult(s);
       } else {
           parseHexFrame(s);
           if(!wifiMode && !deviceSimMode && !webMirrorMode) drawScreen();

           // Next PID
           if(now - lastStateChange > 20) { // Small throttle
               sendCmd(DB[pages[activePage].slots[curSlotIdx].pidIdx].pid);
               lastStateChange = now;
           }
       }
    }
  }

  // Timeout / Kickstart if stuck
  if(stepOBD == 5 && (now - lastCmdTime > 2000)) {
     sendCmd(DB[pages[activePage].slots[curSlotIdx].pidIdx].pid);
  }
}

void sendCmd(const char *cmd) {
  if (!connected || !pCharWrite) return;
  String s = String(cmd) + "\r";
  pCharWrite->writeValue((uint8_t*)s.c_str(), s.length(), false);
  lastCmdTime = millis();
}

bool connectToDevice() {
  if (!myDevice) return false;
  pClient = BLEDevice::createClient();
  pClient->setClientCallbacks(new MyClientCB());
  if (!pClient->connect(myDevice)) return false;
  BLERemoteService* s = pClient->getService(SERVICE_UUID); if (!s) return false;
  pCharWrite = s->getCharacteristic(UUID_WRITE); if(!pCharWrite) pCharWrite = s->getCharacteristic(UUID_NOTIFY);
  pCharNotify = s->getCharacteristic(UUID_NOTIFY); if(!pCharNotify) return false;
  if(pCharNotify->canNotify()){
    BLERemoteDescriptor* d = pCharNotify->getDescriptor(BLEUUID((uint16_t)0x2902));
    if(d){ uint8_t v[] = {1,0}; d->writeValue(v, 2, true); }
    pCharNotify->registerForNotify(notifyCB);
  }
  return true;
}

// -----------------------
// SETUP
// -----------------------
void setup() {
  Serial.begin(115200); pinMode(BUTTON_PIN, INPUT_PULLUP);
  u8g2.begin(); u8g2.setContrast(255);

  prefs.begin("hud_v10", false);
  bool wifiOnBoot = prefs.getBool("wifiBoot", false);
  if(wifiOnBoot) prefs.putBool("wifiBoot", false);
  showUnits = prefs.getBool("u", true);
  rotation = prefs.getInt("r", 0);
  pageCount = prefs.getInt("pc", 3);
  if(pageCount > MAX_PAGES) pageCount = MAX_PAGES;

  switch(rotation) {
    case 0: u8g2.setDisplayRotation(U8G2_R0); break;
    case 1: u8g2.setDisplayRotation(U8G2_R1); break;
    case 2: u8g2.setDisplayRotation(U8G2_R2); break;
    case 3: u8g2.setDisplayRotation(U8G2_R3); break;
    default: u8g2.setDisplayRotation(U8G2_R0); break;
  }

  for(int i=0; i<pageCount; i++) {
    String k = String(i);
    pages[i].name = prefs.getString(("n"+k).c_str(), "SAYFA " + String(i+1));
    pages[i].layoutType = prefs.getInt(("ly"+k).c_str(), 0);
    pages[i].hideSep = prefs.getBool(("hs"+k).c_str(), false);
    pages[i].sepOff = prefs.getInt(("so"+k).c_str(), 0);
    for(int j=0; j<4; j++) {
      String s = k+String(j);
      pages[i].slots[j].pidIdx = prefs.getInt(("p"+s).c_str(), j);
      pages[i].slots[j].label = prefs.getString(("l"+s).c_str(), DB[j].name);
      pages[i].slots[j].valFontPx = prefs.getInt(("f"+s).c_str(), 8);
      pages[i].slots[j].lblFontPx = prefs.getInt(("lf"+s).c_str(), 6);
      pages[i].slots[j].graphType = prefs.getInt(("g"+s).c_str(), 0);
      pages[i].slots[j].xOff = prefs.getInt(("x"+s).c_str(), 0);
      pages[i].slots[j].yOff = prefs.getInt(("y"+s).c_str(), 0);
      pages[i].slots[j].align = prefs.getInt(("a"+s).c_str(), 0);
      pages[i].slots[j].lx = prefs.getInt(("lx"+s).c_str(), 0);
      pages[i].slots[j].ly = prefs.getInt(("ly"+s).c_str(), 0);
      pages[i].slots[j].gx = prefs.getInt(("gx"+s).c_str(), 0);
      pages[i].slots[j].gy = prefs.getInt(("gy"+s).c_str(), 0);
      pages[i].slots[j].gw = prefs.getInt(("gw"+s).c_str(), 0);
      pages[i].slots[j].gh = prefs.getInt(("gh"+s).c_str(), 0);
      pages[i].slots[j].unitPos = prefs.getInt(("up"+s).c_str(), 0);
    }
  }
  webMirrorMode = false;
  prefs.end();

  if(wifiOnBoot) {
    wifiMode=true;
    WiFi.softAP("HUD-PRO", "12345678");
    server.on("/", handleRoot);
    server.on("/save", handleSave);
    server.on("/sync", handleSync);
    server.on("/cmd", handleCmd);
    server.on("/devsim", [](){
       // CİHAZ SİMÜLASYONU
       deviceSimMode = !deviceSimMode;
       if(deviceSimMode) webMirrorMode = false;
       if(!deviceSimMode) drawWifiScreen();
       server.send(200, "text/plain", deviceSimMode ? "SIM ON" : "SIM OFF");
    });
    server.begin();
    wsServer.begin();
    otaSetup();
    drawWifiScreen();
  } else {
    BLEDevice::init("");
    BLEScan* s=BLEDevice::getScan(); s->setAdvertisedDeviceCallbacks(new MyScanCB());
    s->setActiveScan(true); s->start(3, false);
    drawBootStatus("OBD ARANIYOR");
  }
}

// -----------------------
// LOOP
// -----------------------
void loop() {
  if(wifiMode) {
    server.handleClient();
    ArduinoOTA.handle();
    wsServer.loop();

    // DAHİLİ SİMÜLASYON (GECİKME OLMADAN)
    if(deviceSimMode) {
        runInternalSimulation();
        delay(50);
    }
    // MIRROR MODU (WEB'DEN GELEN VERİ)
    else if(webMirrorMode) {
        drawScreen();
        delay(10);
    }

    // Connected in background? (If hybrid mode ever supported)
    if(connected && !deviceSimMode && !webMirrorMode) {
        processNotifyBuffer();
    }

    if(digitalRead(BUTTON_PIN)==LOW) {
       if(btnPressTime==0) btnPressTime=millis();
       if(millis()-btnPressTime > 3000) { ESP.restart(); }
    } else btnPressTime = 0;
    return;
  }

  if(digitalRead(BUTTON_PIN)==LOW) {
    if(btnPressTime==0) btnPressTime=millis();
    unsigned long duration = millis() - btnPressTime;
    if(duration > 1000) {
      int remain = 5 - (duration / 1000);
      drawCountdown(remain);
      if(duration >= 5000) {
        drawBootStatus("WIFI ACILIYOR");
        BLEDevice::deinit(true); delay(500);
        WiFi.softAP("HUD-PRO", "12345678");
        server.on("/", handleRoot); server.on("/save", handleSave); server.on("/sync", handleSync); server.on("/cmd", handleCmd);
        server.on("/devsim", [](){
            deviceSimMode = !deviceSimMode;
            if(!deviceSimMode) drawWifiScreen();
            server.send(200, "text/plain", deviceSimMode ? "SIM ON" : "SIM OFF");
        });
        server.begin(); wsServer.begin(); otaSetup();
        drawWifiScreen(); wifiMode = true; btnPressTime = 0; return;
      }
    }
  } else {
    if(btnPressTime > 0 && (millis() - btnPressTime) < 1000) {
      activePage++; if(activePage >= pageCount) activePage=0;
      stepOBD=5; curSlotIdx=0;
      if(!connected && !deviceSimMode) {
         u8g2.clearBuffer(); u8g2.setFont(u8g2_font_logisoso24_tn);
         int w = u8g2.getStrWidth(pages[activePage].name.c_str());
         if(w > 72) { u8g2.setFont(u8g2_font_profont12_tr); w = u8g2.getStrWidth(pages[activePage].name.c_str()); }
         u8g2.drawStr((72-w)/2,25,pages[activePage].name.c_str()); u8g2.sendBuffer();
      }
    }
    btnPressTime = 0;
  }

  if(!deviceSimMode && !wifiMode && btnPressTime == 0) {
    if(doConnect){
        if(connectToDevice()){ stepOBD=1; delay(100); sendCmd("AT Z"); drawBootStatus("ECU BAGLANIYOR"); }
        doConnect=false;
    }
    if(!connected && !doConnect){ BLEDevice::getScan()->start(3,false); }
    if(connected) {
       processNotifyBuffer();
       if(millis() - lastTelemetryPush > 100) {
          wsBroadcastTelemetry();
          lastTelemetryPush = millis();
       }
    }
  }
}