// IKKACHI - Step 2: adds real Wi-Fi (NetConfig: Status, Add Net via Phone,
// Add Net Manual, Auto-Connect). Builds on Step 1 (menu, ChronoCore,
// Display Config, Terminal Input, PANIC).
// Board: ESP32 DevKit V1 | OLED SSD1306 128x64 (I2C 0x3C)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <string.h>
#include <WiFi.h>
#include <Preferences.h>
#include <WebServer.h>
#include <DNSServer.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// ---- Boot splash: 32x32 skull bitmap ----
#define SKULL_W 32
#define SKULL_H 32
static const unsigned char PROGMEM skullBitmap[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0xF0, 0x00,
  0x00, 0x3F, 0xFC, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x01, 0xFF, 0xFF, 0x80,
  0x03, 0xFF, 0xFF, 0xC0, 0x07, 0xFF, 0xFF, 0xE0, 0x07, 0xCF, 0xF3, 0xE0,
  0x0F, 0x87, 0xE1, 0xF0, 0x0F, 0x03, 0xC0, 0xF0, 0x0F, 0x03, 0xC0, 0xF0,
  0x0F, 0x03, 0xC0, 0xF0, 0x0F, 0x87, 0xE1, 0xF0, 0x07, 0xCE, 0x33, 0xE0,
  0x07, 0xFE, 0x3F, 0xE0, 0x03, 0xFF, 0x7F, 0xC0, 0x01, 0xFF, 0x7F, 0x80,
  0x00, 0xFF, 0x7F, 0x00, 0x00, 0x7F, 0xFE, 0x00, 0x00, 0x7F, 0xFE, 0x00,
  0x00, 0x49, 0x26, 0x00, 0x00, 0x49, 0x26, 0x00, 0x00, 0x49, 0x26, 0x00,
  0x00, 0x49, 0x26, 0x00, 0x00, 0x49, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

// ---- Pin map ----
#define PIN_UP     13
#define PIN_DOWN   12
#define PIN_LEFT   14
#define PIN_RIGHT  27
#define PIN_OK     26
#define PIN_PANIC  25
#define PIN_BUZ    5

// ---- Active buzzer shim ----
#define ACTIVE_BUZZER 1
#if ACTIVE_BUZZER
void buzzActive(int ms) { digitalWrite(PIN_BUZ, HIGH); delay(ms); digitalWrite(PIN_BUZ, LOW); }
#define tone(pin, f, ms) buzzActive(ms)
#endif

enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_OK, B_COUNT };
struct Btn { uint8_t pin; bool stable; bool last; uint32_t t; };
Btn btns[B_COUNT] = {
  {PIN_UP, HIGH, HIGH, 0}, {PIN_DOWN, HIGH, HIGH, 0}, {PIN_LEFT, HIGH, HIGH, 0},
  {PIN_RIGHT, HIGH, HIGH, 0}, {PIN_OK, HIGH, HIGH, 0}
};
bool evt[B_COUNT];

void readButtons() {
  for (int i = 0; i < B_COUNT; i++) {
    evt[i] = false;
    bool r = digitalRead(btns[i].pin);
    if (r != btns[i].last) { btns[i].last = r; btns[i].t = millis(); }
    if (millis() - btns[i].t > 25 && r != btns[i].stable) {
      btns[i].stable = r;
      if (r == LOW) evt[i] = true;
    }
  }
}

// ---- Menu items ----
const char* items[] = {
  "ChronoCore", "Timer", "Display Config", "Battery Status", "Device Info",
  "IR Remote", "GateKey", "TagReader", "MyTag", "PayLink", "TraceRequest",
  "WiFi Status", "Add Net (Phone)", "Add Net (Manual)", "Auto-Connect",
  "SENTINEL", "GhostScan", "NetAudit", "LinkTrace", "EyeSpy",
  "GHOST", "BreachTest", "SkyLine"
};
const int ITEM_COUNT = sizeof(items) / sizeof(items[0]);

const char* categories[] = {
  "SYSTEM", "UTILITIES", "SIGNALJACK", "NFC & ID", "SAFETY",
  "NETCONFIG", "SENTINEL", "GHOST OPS", "EXTRAS"
};
const int CAT_COUNT = sizeof(categories) / sizeof(categories[0]);

const int cat_SYSTEM[]   = {2, 3, 4};
const int cat_UTIL[]     = {0, 1};
const int cat_SIGJACK[]  = {5, 6};
const int cat_NFC[]      = {7, 8, 9};
const int cat_SAFETY[]   = {10};
const int cat_NET[]      = {11, 12, 13, 14};
const int cat_SENTINEL[] = {15, 16, 17, 18, 19};
const int cat_GHOST[]    = {20, 21};
const int cat_EXTRAS[]   = {22};

const int* catItemLists[CAT_COUNT] = {
  cat_SYSTEM, cat_UTIL, cat_SIGJACK, cat_NFC, cat_SAFETY,
  cat_NET, cat_SENTINEL, cat_GHOST, cat_EXTRAS
};
const int catItemCounts[CAT_COUNT] = {3, 2, 2, 3, 1, 4, 5, 2, 1};

enum Screen { SPLASH, HOME, SUBMENU, CHRONO, KEYBOARD, STUB, DISPCFG,
              NET_STATUS, NET_PHONE, NET_AUTOCFG };
Screen screen = SPLASH;

// ---- Display Config settings ----
const int dimOptions[] = {5, 10, 30, 60};
const int offOptions[] = {30, 60, 120, 300};
const int DIM_OPT_COUNT = sizeof(dimOptions) / sizeof(dimOptions[0]);
const int OFF_OPT_COUNT = sizeof(offOptions) / sizeof(offOptions[0]);
int dimIdx = 1;
int offIdx = 1;
int dispRow = 0;
int sel = 0, topIdx = 0;
int curCat = 0;
int savedCatSel = 0, savedCatTop = 0;
int savedSubSel = 0, savedSubTop = 0;
const char* stubName = "";

#define IDLE_TIMEOUT_MS 20000UL
uint32_t lastActivity = 0;

uint32_t clockBase = 12UL * 3600;
uint32_t nowSecs() { return (clockBase + millis() / 1000) % 86400UL; }

// ---- Terminal Input state ----
const char CHARS[] = "abcdefghijklmnopqrstuvwxyz0123456789 .@_-<>";
String typed = "";
int kIdx = 0;
bool caps = false;
int kbMode = 0;           // 0 = unused, 1 = entering SSID, 2 = entering password
String kbTempSSID = "";

// ---- Wi-Fi state ----
Preferences prefs;
String netSSID = "";
String netPASS = "";
bool autoConnectOn = true;

WebServer server(80);
DNSServer dnsServer;
bool portalGotCreds = false;
String portalSSID, portalPASS;

void beep(int f, int ms) { tone(PIN_BUZ, f, ms); }

// ======================= Wi-Fi helpers =======================

void saveWifiCreds() {
  prefs.putString("ssid", netSSID);
  prefs.putString("pass", netPASS);
}

bool tryConnectWifi(uint32_t timeoutMs) {
  if (netSSID.length() == 0) return false;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 16); display.print("Connecting to:");
  display.setCursor(0, 28); display.print(netSSID);
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.begin(netSSID.c_str(), netPASS.c_str());
  uint32_t start = millis();
  int dots = 0;
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(300);
    display.fillRect(0, 42, 128, 10, SSD1306_BLACK);
    display.setCursor(0, 42);
    for (int i = 0; i <= dots % 6; i++) display.print(".");
    display.display();
    dots++;
  }
  bool ok = (WiFi.status() == WL_CONNECTED);
  display.clearDisplay();
  display.setCursor(0, 20);
  display.print(ok ? "Connected!" : "Connection failed");
  display.display();
  delay(900);
  return ok;
}

// ---- Captive portal (Add Net via Phone) ----
void handleRoot() {
  String html =
    "<html><body><h3>Ikkachi WiFi Setup</h3>"
    "<form action='/save' method='POST'>"
    "SSID:<br><input name='ssid'><br>"
    "Password:<br><input name='pass' type='password'><br><br>"
    "<input type='submit' value='Save'></form></body></html>";
  server.send(200, "text/html", html);
}

void handleSave() {
  if (server.hasArg("ssid")) portalSSID = server.arg("ssid");
  if (server.hasArg("pass")) portalPASS = server.arg("pass");
  portalGotCreds = true;
  server.send(200, "text/html", "<html><body><h3>Saved! You can close this page.</h3></body></html>");
}

void startSetupPortal() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("Ikkachi-Setup");
  dnsServer.start(53, "*", WiFi.softAPIP());
  server.onNotFound(handleRoot);
  server.on("/", handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.begin();
  portalGotCreds = false;
}

void stopSetupPortal() {
  server.stop();
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
}

// ======================= Drawing =======================

void statusBar() {
  uint32_t s = nowSecs();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.printf("%02lu:%02lu", s / 3600, (s / 60) % 60);
  display.setCursor(92, 0);
  display.print("BAT100%");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
}

void drawSplash() {
  display.clearDisplay();
  display.drawBitmap((128 - SKULL_W) / 2, 2, skullBitmap, SKULL_W, SKULL_H, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor((128 - 7 * 6) / 2, 44);
  display.print("IKKACHI");
  display.display();
}

void drawList(const char* title, const char* const* labels, int count) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print(title);
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  if (sel < topIdx) topIdx = sel;
  if (sel >= topIdx + 4) topIdx = sel - 3;
  for (int i = 0; i < 4; i++) {
    int idx = topIdx + i;
    if (idx >= count) break;
    int y = 12 + i * 13;
    if (idx == sel) {
      display.fillRect(0, y - 1, 128, 12, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else display.setTextColor(SSD1306_WHITE);
    display.setCursor(4, y);
    display.print(labels[idx]);
  }
  display.display();
}

void drawSubmenu();

const char* catShort[CAT_COUNT] = {
  "SYS", "UTIL", "SIG", "NFC", "SAFE", "NET", "SENT", "GHOST", "EXTR"
};

void drawHome() {
  display.clearDisplay();
  display.setTextSize(1);
  const int cols = 3, rows = 3;
  const int colW = 42, rowH = 18;

  for (int r = 0; r < rows; r++) {
    for (int c = 0; c < cols; c++) {
      int idx = r * cols + c;
      if (idx >= CAT_COUNT) continue;
      int x = c * colW, y = r * rowH;
      bool selected = (idx == sel);
      if (selected) {
        display.fillRect(x + 1, y + 1, colW - 2, rowH - 2, SSD1306_WHITE);
        display.setTextColor(SSD1306_BLACK);
      } else {
        display.drawRect(x + 1, y + 1, colW - 2, rowH - 2, SSD1306_WHITE);
        display.setTextColor(SSD1306_WHITE);
      }
      const char* label = catShort[idx];
      int len = strlen(label);
      int tx = x + 1 + (colW - 2 - len * 6) / 2;
      int ty = y + 1 + (rowH - 2 - 8) / 2;
      display.setCursor(tx, ty);
      display.print(label);
    }
  }

  display.drawLine(0, rows * rowH, 127, rows * rowH, SSD1306_WHITE);
  display.setTextColor(SSD1306_WHITE);
  const char* full = categories[sel];
  int flen = strlen(full);
  display.setCursor((128 - flen * 6) / 2, rows * rowH + 2);
  display.print(full);

  display.display();
}

void drawSubmenu() {
  const int* idxList = catItemLists[curCat];
  int n = catItemCounts[curCat];
  const char* labels[8];
  for (int i = 0; i < n; i++) labels[i] = items[idxList[i]];
  drawList(categories[curCat], labels, n);
}

void drawChrono() {
  display.clearDisplay();
  statusBar();
  uint32_t s = nowSecs();
  display.setTextSize(2);
  display.setCursor(10, 22);
  display.printf("%02lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print("< back");
  display.display();
}

void drawStub() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  if (strcmp(stubName, "Device Info") == 0) {
    display.setCursor(0, 0);  display.print("DEVICE INFO");
    display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
    display.setCursor(0, 14); display.print("Board: ESP32 DevKit V1");
    display.setCursor(0, 26); display.print("Firmware: Ikkachi v0.3");
    display.setCursor(0, 38); display.print("Menu items: 23");
    display.setCursor(0, 50); display.print("Display: SSD1306 128x64");
    display.setCursor(0, 60); display.print("< back");
    display.display();
    return;
  }

  statusBar();
  display.setCursor(0, 20); display.print(stubName);
  display.setCursor(0, 34); display.print("Coming soon...");
  display.setCursor(0, 54); display.print("< back");
  display.display();
}

void drawDispCfg() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.print("DISPLAY CONFIG");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);

  if (dispRow == 0) { display.fillRect(0, 16, 128, 12, SSD1306_WHITE); display.setTextColor(SSD1306_BLACK); }
  else display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 18);
  display.printf("Dim after:  %2ds", dimOptions[dimIdx]);

  if (dispRow == 1) { display.fillRect(0, 32, 128, 12, SSD1306_WHITE); display.setTextColor(SSD1306_BLACK); }
  else display.setTextColor(SSD1306_WHITE);
  display.setCursor(4, 34);
  display.printf("Off after:  %3ds", offOptions[offIdx]);

  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 50);
  display.print("UP/DN=row OK=change");
  display.setCursor(0, 60);
  display.print("< back");
  display.display();
}

void drawKeyboard() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  if (kbMode == 1) display.print("ENTER WIFI SSID");
  else if (kbMode == 2) display.print("ENTER WIFI PASS");
  else display.print("TEXT ENTRY");
  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);
  String shown = typed.length() > 20 ? typed.substring(typed.length() - 20) : typed;
  display.setCursor(0, 16); display.print(shown); display.print("_");
  int n = sizeof(CHARS) - 1;
  for (int k = -3; k <= 3; k++) {
    int i = ((kIdx + k) % n + n) % n;
    char c = CHARS[i];
    if (caps && c >= 'a' && c <= 'z') c -= 32;
    int x = 4 + (k + 3) * 18;
    if (k == 0) {
      display.fillRect(x - 3, 34, 16, 14, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(x, 34);
    display.print(c == ' ' ? '_' : c);
    display.setTextSize(1);
  }
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 56);
  display.print("<> pick OK add Up=Aa Dn=del");
  display.display();
}

void drawNetStatus() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.print("WIFI STATUS");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
  if (WiFi.status() == WL_CONNECTED) {
    display.setCursor(0, 14); display.print("Connected:");
    display.setCursor(0, 24); display.print(netSSID);
    display.setCursor(0, 34); display.print(WiFi.localIP());
    display.setCursor(0, 44); display.printf("RSSI: %d dBm", WiFi.RSSI());
  } else {
    display.setCursor(0, 14); display.print("Not connected");
    display.setCursor(0, 26);
    display.print(netSSID.length() ? ("Saved: " + netSSID) : "No saved network");
  }
  display.setCursor(0, 54); display.print("OK=reconnect <back");
  display.display();
}

void drawNetAutoCfg() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.print("AUTO-CONNECT");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
  display.setCursor(0, 24);
  display.print("Status: ");
  display.print(autoConnectOn ? "ON" : "OFF");
  display.setCursor(0, 40); display.print("OK = toggle");
  display.setCursor(0, 54); display.print("< back");
  display.display();
}

void drawNetPhoneInstructions() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0); display.print("ADD NETWORK (PHONE)");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
  display.setCursor(0, 14); display.print("1. Join WiFi:");
  display.setCursor(0, 24); display.print("   Ikkachi-Setup");
  display.setCursor(0, 36); display.print("2. Open any website");
  display.setCursor(0, 46); display.print("   or 192.168.4.1");
  display.setCursor(0, 58); display.print("LEFT = cancel");
  display.display();
}

void drawNetPhoneSaved() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20); display.print("Network Saved!");
  display.setCursor(10, 34); display.print(netSSID);
  display.display();
}

void panicCheck() {
  if (digitalRead(PIN_PANIC) != LOW) return;
  uint32_t start = millis();
  while (digitalRead(PIN_PANIC) == LOW) {
    uint32_t held = millis() - start;
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(30, 8);  display.print("PANIC - HOLD");
    display.drawRect(10, 30, 108, 12, SSD1306_WHITE);
    display.fillRect(12, 32, min(held, 3000UL) * 104 / 3000, 8, SSD1306_WHITE);
    display.display();
    if ((held / 500) % 2 == 0) tone(PIN_BUZ, 1500, 80);
    if (held >= 3000) {
      tone(PIN_BUZ, 2000, 800);
      display.clearDisplay();
      display.setCursor(18, 20); display.print("SOS TRIGGERED");
      display.setCursor(18, 34); display.print("(demo - no send)");
      display.display();
      while (digitalRead(PIN_PANIC) == LOW) delay(20);
      delay(1500);
      return;
    }
    delay(30);
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < B_COUNT; i++) pinMode(btns[i].pin, INPUT_PULLUP);
  pinMode(PIN_PANIC, INPUT_PULLUP);
  pinMode(PIN_BUZ, OUTPUT);
  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  prefs.begin("ikkachi", false);
  netSSID = prefs.getString("ssid", "");
  netPASS = prefs.getString("pass", "");
  autoConnectOn = prefs.getBool("autoconn", true);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(18, 14); display.print("IKKACHI");
  display.setTextSize(1);
  display.setCursor(30, 40); display.print("booting...");
  display.display();
  Serial.println("IKKACHI booting...");
  beep(1200, 120);
  delay(1200);

  drawSplash();
  lastActivity = millis();
  Serial.println("Ready. Press OK to enter main menu.");
}

void loop() {
  panicCheck();
  readButtons();

  bool anyPress = evt[B_UP] || evt[B_DOWN] || evt[B_LEFT] || evt[B_RIGHT] || evt[B_OK];
  if (anyPress) lastActivity = millis();

  if (screen != SPLASH && screen != NET_PHONE && millis() - lastActivity > IDLE_TIMEOUT_MS) {
    screen = SPLASH;
  }

  switch (screen) {
    case SPLASH:
      if (evt[B_OK]) {
        beep(1800, 60);
        if (autoConnectOn && netSSID.length() > 0 && WiFi.status() != WL_CONNECTED) {
          tryConnectWifi(8000);
        }
        sel = savedCatSel; topIdx = savedCatTop;
        screen = HOME;
      }
      drawSplash();
      break;

    case HOME: {
      int r = sel / 3, c = sel % 3;
      if (evt[B_UP])    r = (r + 2) % 3;
      if (evt[B_DOWN])  r = (r + 1) % 3;
      if (evt[B_LEFT])  c = (c + 2) % 3;
      if (evt[B_RIGHT]) c = (c + 1) % 3;
      sel = r * 3 + c;
      if (evt[B_OK]) {
        beep(1800, 40);
        savedCatSel = sel; savedCatTop = topIdx;
        curCat = sel;
        sel = 0; topIdx = 0;
        screen = SUBMENU;
      }
      drawHome();
      break;
    }

    case SUBMENU: {
      int n = catItemCounts[curCat];
      if (evt[B_UP])   sel = (sel + n - 1) % n;
      if (evt[B_DOWN]) sel = (sel + 1) % n;
      if (evt[B_LEFT]) {
        sel = savedCatSel; topIdx = savedCatTop;
        screen = HOME;
      } else if (evt[B_OK] || evt[B_RIGHT]) {
        beep(1800, 40);
        savedSubSel = sel; savedSubTop = topIdx;
        int itemIdx = catItemLists[curCat][sel];
        if (itemIdx == 0) screen = CHRONO;
        else if (itemIdx == 2) { dispRow = 0; screen = DISPCFG; }
        else if (itemIdx == 11) { screen = NET_STATUS; }
        else if (itemIdx == 12) { startSetupPortal(); drawNetPhoneInstructions(); screen = NET_PHONE; }
        else if (itemIdx == 13) { typed = ""; kIdx = 0; kbMode = 1; screen = KEYBOARD; }
        else if (itemIdx == 14) { screen = NET_AUTOCFG; }
        else { stubName = items[itemIdx]; screen = STUB; }
      }
      if (screen == SUBMENU) drawSubmenu();
      break;
    }

    case CHRONO:
      if (evt[B_LEFT]) { sel = savedSubSel; topIdx = savedSubTop; screen = SUBMENU; }
      drawChrono();
      break;

    case DISPCFG: {
      if (evt[B_UP])   dispRow = (dispRow + 1) % 2;
      if (evt[B_DOWN]) dispRow = (dispRow + 1) % 2;
      if (evt[B_OK]) {
        beep(2000, 30);
        if (dispRow == 0) dimIdx = (dimIdx + 1) % DIM_OPT_COUNT;
        else              offIdx = (offIdx + 1) % OFF_OPT_COUNT;
      }
      if (evt[B_LEFT]) { sel = savedSubSel; topIdx = savedSubTop; screen = SUBMENU; }
      drawDispCfg();
      break;
    }

    case NET_STATUS: {
      if (evt[B_OK]) { tryConnectWifi(8000); }
      if (evt[B_LEFT]) { sel = savedSubSel; topIdx = savedSubTop; screen = SUBMENU; }
      drawNetStatus();
      break;
    }

    case NET_AUTOCFG: {
      if (evt[B_OK]) {
        autoConnectOn = !autoConnectOn;
        prefs.putBool("autoconn", autoConnectOn);
        beep(2000, 30);
      }
      if (evt[B_LEFT]) { sel = savedSubSel; topIdx = savedSubTop; screen = SUBMENU; }
      drawNetAutoCfg();
      break;
    }

    case NET_PHONE: {
      dnsServer.processNextRequest();
      server.handleClient();
      if (evt[B_LEFT]) {
        stopSetupPortal();
        sel = savedSubSel; topIdx = savedSubTop;
        screen = SUBMENU;
        drawSubmenu();
      } else if (portalGotCreds) {
        netSSID = portalSSID; netPASS = portalPASS;
        saveWifiCreds();
        stopSetupPortal();
        drawNetPhoneSaved();
        delay(1200);
        tryConnectWifi(8000);
        sel = savedSubSel; topIdx = savedSubTop;
        screen = SUBMENU;
        drawSubmenu();
      }
      break;
    }

    case STUB:
      if (evt[B_LEFT]) { sel = savedSubSel; topIdx = savedSubTop; screen = SUBMENU; }
      drawStub();
      break;

    case KEYBOARD: {
      int n = sizeof(CHARS) - 1;
      if (evt[B_LEFT])  kIdx = (kIdx + n - 1) % n;
      if (evt[B_RIGHT]) kIdx = (kIdx + 1) % n;
      if (evt[B_UP])    caps = !caps;
      if (evt[B_DOWN] && typed.length()) typed.remove(typed.length() - 1);
      if (evt[B_OK]) {
        char c = CHARS[kIdx];
        if (c == '<') { if (typed.length()) typed.remove(typed.length() - 1); }
        else if (c == '>') {
          if (kbMode == 1) {
            kbTempSSID = typed;
            typed = ""; kIdx = 0;
            kbMode = 2;
          } else if (kbMode == 2) {
            netSSID = kbTempSSID;
            netPASS = typed;
            saveWifiCreds();
            kbMode = 0;
            Serial.println("Saved WiFi: " + netSSID);
            tryConnectWifi(8000);
            sel = savedSubSel; topIdx = savedSubTop;
            screen = SUBMENU;
          } else {
            sel = savedSubSel; topIdx = savedSubTop;
            screen = SUBMENU;
          }
        }
        else { if (caps && c >= 'a' && c <= 'z') c -= 32; typed += c; }
        beep(2200, 30);
      }
      if (screen == KEYBOARD) drawKeyboard();
      break;
    }
  }
  delay(20);
}