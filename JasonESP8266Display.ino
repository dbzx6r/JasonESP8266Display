/*
 * JasonESP8266Display
 * ESP8266 + MAX7219 LED Matrix Display
 *
 * Features:
 *   - On first boot (or no saved WiFi), launches a captive-portal hotspot
 *     named "ESP8266-Setup" so you can pick your network from any phone/laptop.
 *   - Double-press the RESET button within 10 seconds to force the portal back
 *     open and switch to a different WiFi network.
 *   - Status animations on the MAX7219 matrix during connect / AP mode.
 *
 * Required Libraries (install via Arduino Library Manager):
 *   - WiFiManager        by tzapu          (v0.16.0+)
 *   - ESP_DoubleResetDetector by Khoi Hoang (v1.3.2+)
 *   - LedControl         by wayoda         (v1.0.6+)
 *
 * Board:
 *   - Arduino IDE: "LOLIN(WEMOS) D1 R2 & mini" or your specific ESP8266 board
 *   - Board Manager URL: https://arduino.esp8266.com/stable/package_esp8266com_index.json
 *
 * MAX7219 Wiring:
 *   MAX7219 Pin  ->  ESP8266 Pin
 *   DIN          ->  D7  (GPIO13 / MOSI)
 *   CLK          ->  D5  (GPIO14 / SCK)
 *   CS / LOAD    ->  D8  (GPIO15)
 *   VCC          ->  5V  (or 3.3V if your module supports it)
 *   GND          ->  GND
 *
 * For multiple daisy-chained MAX7219 modules, increase NUM_DEVICES below
 * and connect DIN of the next module to DOUT of the previous one.
 */

#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <ESP_DoubleResetDetector.h>
#include <LedControl.h>

// ─── Display Configuration ────────────────────────────────────────────────────
#define DIN_PIN      D7   // MAX7219 Data In
#define CLK_PIN      D5   // MAX7219 Clock
#define CS_PIN       D8   // MAX7219 Chip Select (LOAD)
#define NUM_DEVICES  1    // Number of daisy-chained MAX7219 modules
#define BRIGHTNESS   8    // 0 (dim) to 15 (bright)

// ─── Double Reset Detector ────────────────────────────────────────────────────
#define DRD_TIMEOUT  10   // Seconds in which a second reset counts as "double"
#define DRD_ADDRESS  0    // RTC memory address used internally by the library

// ─── WiFi / Captive Portal ───────────────────────────────────────────────────
#define PORTAL_SSID      "ESP8266-Setup"   // Hotspot name
#define PORTAL_PASSWORD  ""                // Leave empty for open network
#define PORTAL_TIMEOUT   180               // Seconds before portal auto-closes (0 = never)

// ─── Globals ─────────────────────────────────────────────────────────────────
DoubleResetDetector drd(DRD_TIMEOUT, DRD_ADDRESS);
LedControl lc(DIN_PIN, CLK_PIN, CS_PIN, NUM_DEVICES);

// ─── Minimal 5-column font (printable ASCII 32–90) ───────────────────────────
// Each entry is 5 bytes representing columns, LSB = top row.
// Extend this table for full ASCII coverage as needed.
static const byte ASCII_FONT[][5] PROGMEM = {
  {0x00,0x00,0x00,0x00,0x00}, //   (space, 32)
  {0x00,0x00,0x5F,0x00,0x00}, // !
  {0x00,0x07,0x00,0x07,0x00}, // "
  {0x14,0x7F,0x14,0x7F,0x14}, // #
  {0x24,0x2A,0x7F,0x2A,0x12}, // $
  {0x23,0x13,0x08,0x64,0x62}, // %
  {0x36,0x49,0x55,0x22,0x50}, // &
  {0x00,0x05,0x03,0x00,0x00}, // '
  {0x00,0x1C,0x22,0x41,0x00}, // (
  {0x00,0x41,0x22,0x1C,0x00}, // )
  {0x08,0x2A,0x1C,0x2A,0x08}, // *
  {0x08,0x08,0x3E,0x08,0x08}, // +
  {0x00,0x50,0x30,0x00,0x00}, // ,
  {0x08,0x08,0x08,0x08,0x08}, // -
  {0x00,0x60,0x60,0x00,0x00}, // .
  {0x20,0x10,0x08,0x04,0x02}, // /
  {0x3E,0x51,0x49,0x45,0x3E}, // 0
  {0x00,0x42,0x7F,0x40,0x00}, // 1
  {0x42,0x61,0x51,0x49,0x46}, // 2
  {0x21,0x41,0x45,0x4B,0x31}, // 3
  {0x18,0x14,0x12,0x7F,0x10}, // 4
  {0x27,0x45,0x45,0x45,0x39}, // 5
  {0x3C,0x4A,0x49,0x49,0x30}, // 6
  {0x01,0x71,0x09,0x05,0x03}, // 7
  {0x36,0x49,0x49,0x49,0x36}, // 8
  {0x06,0x49,0x49,0x29,0x1E}, // 9
  {0x00,0x36,0x36,0x00,0x00}, // :
  {0x00,0x56,0x36,0x00,0x00}, // ;
  {0x08,0x14,0x22,0x41,0x00}, // <
  {0x14,0x14,0x14,0x14,0x14}, // =
  {0x00,0x41,0x22,0x14,0x08}, // >
  {0x02,0x01,0x51,0x09,0x06}, // ?
  {0x32,0x49,0x79,0x41,0x3E}, // @
  {0x7E,0x11,0x11,0x11,0x7E}, // A
  {0x7F,0x49,0x49,0x49,0x36}, // B
  {0x3E,0x41,0x41,0x41,0x22}, // C
  {0x7F,0x41,0x41,0x22,0x1C}, // D
  {0x7F,0x49,0x49,0x49,0x41}, // E
  {0x7F,0x09,0x09,0x09,0x01}, // F
  {0x3E,0x41,0x49,0x49,0x7A}, // G
  {0x7F,0x08,0x08,0x08,0x7F}, // H
  {0x00,0x41,0x7F,0x41,0x00}, // I
  {0x20,0x40,0x41,0x3F,0x01}, // J
  {0x7F,0x08,0x14,0x22,0x41}, // K
  {0x7F,0x40,0x40,0x40,0x40}, // L
  {0x7F,0x02,0x04,0x02,0x7F}, // M
  {0x7F,0x04,0x08,0x10,0x7F}, // N
  {0x3E,0x41,0x41,0x41,0x3E}, // O
  {0x7F,0x09,0x09,0x09,0x06}, // P
  {0x3E,0x41,0x51,0x21,0x5E}, // Q
  {0x7F,0x09,0x19,0x29,0x46}, // R
  {0x46,0x49,0x49,0x49,0x31}, // S
  {0x01,0x01,0x7F,0x01,0x01}, // T
  {0x3F,0x40,0x40,0x40,0x3F}, // U
  {0x1F,0x20,0x40,0x20,0x1F}, // V
  {0x3F,0x40,0x38,0x40,0x3F}, // W
  {0x63,0x14,0x08,0x14,0x63}, // X
  {0x07,0x08,0x70,0x08,0x07}, // Y
  {0x61,0x51,0x49,0x45,0x43}, // Z
};

// ─── Forward Declarations ─────────────────────────────────────────────────────
void initDisplay();
void clearDisplay();
void scrollText(const char* msg, int delayMs = 55);
void animConnecting();
void animConnected();
void animAPMode();
void launchPortal(bool forced);

// ─────────────────────────────────────────────────────────────────────────────
//  SETUP
// ─────────────────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial.println(F("\n\n=== JasonESP8266Display booting ==="));

  initDisplay();

  bool doubleReset = drd.detectDoubleReset();

  if (doubleReset) {
    // ── Double-reset: user wants to change WiFi network ──────────────────────
    Serial.println(F("[DRD] Double reset — forcing captive portal"));
    WiFiManager wm;
    wm.resetSettings(); // Clear saved credentials so portal always appears
    launchPortal(true);

  } else {
    // ── Normal boot: try to auto-connect to saved network ────────────────────
    animConnecting();

    WiFiManager wm;
    wm.setConfigPortalTimeout(PORTAL_TIMEOUT);
    wm.setSaveConnectTimeout(30);

    bool connected;
    if (strlen(PORTAL_PASSWORD) > 0) {
      connected = wm.autoConnect(PORTAL_SSID, PORTAL_PASSWORD);
    } else {
      connected = wm.autoConnect(PORTAL_SSID);
    }

    if (connected) {
      String ip = WiFi.localIP().toString();
      Serial.print(F("[WiFi] Connected! IP: "));
      Serial.println(ip);
      animConnected();
      scrollText(ip.c_str()); // Scroll IP address on display
    } else {
      Serial.println(F("[WiFi] No connection — launching portal"));
      launchPortal(false);
    }
  }

  drd.loop();
}

// ─────────────────────────────────────────────────────────────────────────────
//  LOOP  — put your application logic here
// ─────────────────────────────────────────────────────────────────────────────
void loop() {
  drd.loop(); // Must be called every loop for double-reset detection

  // ── Example: scroll the IP address every 30 seconds ──────────────────────
  static unsigned long lastScroll = 0;
  if (WiFi.status() == WL_CONNECTED && millis() - lastScroll > 30000UL) {
    lastScroll = millis();
    scrollText(WiFi.localIP().toString().c_str());
  }

  // ── ADD YOUR APPLICATION CODE BELOW ──────────────────────────────────────

  // ─────────────────────────────────────────────────────────────────────────
}

// ─────────────────────────────────────────────────────────────────────────────
//  PORTAL
// ─────────────────────────────────────────────────────────────────────────────
void launchPortal(bool forced) {
  animAPMode();
  Serial.printf("[Portal] Hotspot: \"%s\" — connect and open 192.168.4.1\n", PORTAL_SSID);

  WiFiManager wm;
  if (forced) {
    // Block here until user configures and saves a network (or times out)
    wm.startConfigPortal(PORTAL_SSID);
  } else {
    wm.autoConnect(PORTAL_SSID);
  }

  Serial.println(F("[Portal] Done — restarting in 1s"));
  scrollText("DONE");
  delay(1000);
  ESP.restart();
}

// ─────────────────────────────────────────────────────────────────────────────
//  DISPLAY HELPERS
// ─────────────────────────────────────────────────────────────────────────────
void initDisplay() {
  for (int i = 0; i < NUM_DEVICES; i++) {
    lc.shutdown(i, false);
    lc.setIntensity(i, BRIGHTNESS);
    lc.clearDisplay(i);
  }
}

void clearDisplay() {
  for (int i = 0; i < NUM_DEVICES; i++) lc.clearDisplay(i);
}

// Scroll a string across the chained display panels.
// Supports printable ASCII 32–90 (space through Z).
void scrollText(const char* msg, int delayMs) {
  int msgLen = strlen(msg);
  int totalWidth = NUM_DEVICES * 8;
  int bufLen = totalWidth + msgLen * 6 + totalWidth; // lead-in + chars + lead-out
  byte* buf = (byte*)calloc(bufLen, sizeof(byte));
  if (!buf) return;

  // Fill character columns starting after the lead-in blank
  for (int c = 0; c < msgLen; c++) {
    int ascii = (byte)msg[c];
    if (ascii >= 32 && ascii <= 90) {
      int idx = ascii - 32;
      int destCol = totalWidth + c * 6;
      for (int col = 0; col < 5; col++) {
        buf[destCol + col] = pgm_read_byte(&ASCII_FONT[idx][col]);
      }
      // Column 5 stays 0 (character spacing gap)
    }
  }

  // Shift the buffer across the physical display, column by column
  int scrollCols = bufLen - totalWidth;
  for (int offset = 0; offset < scrollCols; offset++) {
    for (int dev = 0; dev < NUM_DEVICES; dev++) {
      for (int col = 0; col < 8; col++) {
        lc.setColumn(dev, 7 - col, buf[offset + dev * 8 + col]);
      }
    }
    delay(delayMs);
  }

  free(buf);
  clearDisplay();
}

// Pulse two center dots — "searching for network"
void animConnecting() {
  for (int i = 0; i < 5; i++) {
    lc.setLed(0, 3, 3, true);
    lc.setLed(0, 3, 4, true);
    lc.setLed(0, 4, 3, true);
    lc.setLed(0, 4, 4, true);
    delay(350);
    clearDisplay();
    delay(150);
  }
}

// Full-matrix flash — "connected!"
void animConnected() {
  for (int flash = 0; flash < 2; flash++) {
    for (int r = 0; r < 8; r++) lc.setRow(0, r, 0xFF);
    delay(250);
    clearDisplay();
    delay(100);
  }
}

// Checkerboard alternating — "AP / hotspot mode"
void animAPMode() {
  for (int i = 0; i < 5; i++) {
    for (int r = 0; r < 8; r++)
      lc.setRow(0, r, (r % 2 == 0) ? 0xAA : 0x55);
    delay(250);
    for (int r = 0; r < 8; r++)
      lc.setRow(0, r, (r % 2 == 0) ? 0x55 : 0xAA);
    delay(250);
  }
  clearDisplay();
}
