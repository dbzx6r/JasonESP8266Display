# JasonESP8266Display

ESP8266 + MAX7219 LED matrix display with captive-portal WiFi setup and double-reset detection.

## Features

- **Auto-connect** — on boot, tries to connect to the last saved WiFi network
- **Captive portal** — if no network is saved (or connection fails), creates an open hotspot named `ESP8266-Setup`; connect from any device and visit `192.168.4.1` to pick your network
- **Double-reset to reconfigure** — press RESET twice within 10 seconds at any time to wipe saved credentials and re-open the portal (useful for switching networks)
- **Display animations** — connecting pulse, connected flash, AP checkerboard, and IP-address scroll on the MAX7219 matrix

## Hardware

| Component | Notes |
|-----------|-------|
| ESP8266 | Tested on Wemos D1 Mini; any ESP8266 board works |
| MAX7219 | 8×8 LED matrix module (single or daisy-chained) |

### Wiring

| MAX7219 Pin | ESP8266 Pin |
|-------------|-------------|
| DIN         | D7 (GPIO13) |
| CLK         | D5 (GPIO14) |
| CS / LOAD   | D8 (GPIO15) |
| VCC         | 5 V (or 3.3 V — check your module) |
| GND         | GND         |

For multiple daisy-chained modules, set `NUM_DEVICES` at the top of the sketch and connect DOUT → DIN of the next module.

## Required Libraries

Install all three via **Arduino IDE → Sketch → Include Library → Manage Libraries**:

| Library | Author | Version |
|---------|--------|---------|
| WiFiManager | tzapu | 0.16.0+ |
| ESP_DoubleResetDetector | Khoi Hoang | 1.3.2+ |
| LedControl | wayoda | 1.0.6+ |

## Board Setup

1. Add the ESP8266 board package URL in **File → Preferences → Additional Boards Manager URLs**:
   ```
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
2. Install via **Tools → Board → Boards Manager** — search "esp8266" and install.
3. Select your board under **Tools → Board** (e.g. *LOLIN(WEMOS) D1 R2 & mini*).

## Configuration

All user-facing constants are at the top of `JasonESP8266Display.ino`:

| Constant | Default | Description |
|----------|---------|-------------|
| `DIN_PIN` | D7 | MAX7219 data pin |
| `CLK_PIN` | D5 | MAX7219 clock pin |
| `CS_PIN` | D8 | MAX7219 chip-select pin |
| `NUM_DEVICES` | 1 | Number of chained MAX7219 modules |
| `BRIGHTNESS` | 8 | Display brightness (0–15) |
| `DRD_TIMEOUT` | 10 | Double-reset detection window (seconds) |
| `PORTAL_SSID` | `"ESP8266-Setup"` | Hotspot name |
| `PORTAL_PASSWORD` | `""` | Hotspot password (empty = open) |
| `PORTAL_TIMEOUT` | 180 | Seconds before portal auto-closes (0 = never) |

## Usage

1. Flash the sketch to your ESP8266.
2. **First boot** — the hotspot `ESP8266-Setup` appears. Connect from your phone/laptop and a captive portal opens automatically (or navigate to `192.168.4.1`). Pick your WiFi and save.
3. **Subsequent boots** — the device connects automatically. The IP address scrolls on the display.
4. **Change network** — press RESET twice quickly. The hotspot reappears.

## Extending the Sketch

Put your application code inside `loop()` after the `drd.loop()` call. The `scrollText()` function accepts any printable ASCII string (A–Z, 0–9, common symbols). A full lower-case font can be added to the `ASCII_FONT` table.
