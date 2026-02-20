# Winterwarm WWFH20E Alexa Control via ESP32

Control your **Winterwarm WWFH20E** (Glen Dimplex) plinth heater with Amazon Alexa using an ESP32 as a WiFi-to-BLE bridge.

> *"Alexa, turn on the plinth heater"*

> **Disclaimer:** This is an independent hobby project and is not affiliated with, endorsed by, or connected to Glen Dimplex, Dimplex, Winterwarm, Philips, or Amazon. All trademarks belong to their respective owners. Use of these names is purely descriptive and for interoperability purposes.

> **Safety Warning:** The Winterwarm WWFH20E is a mains-powered appliance. If you need to access the heater's chassis (e.g. to read a QR code or label), **disconnect the heater from mains power first**. Do not defeat or bypass any safety cutouts. This project may void your warranty. **Use entirely at your own risk.** The authors accept no liability for damage, injury, or any other consequence arising from the use of this project.

## What This Does

The Winterwarm WWFH20E is a 2kW plinth heater with Bluetooth Low Energy (BLE) control. It ships with a proprietary BLE remote and has no WiFi or smart home integration. This project bridges that gap:

```
Alexa → WiFi → ESP32 → BLE → Heater
```

The ESP32 emulates a smart device on your local network (using the Espalexa library), so Alexa discovers it as a switch. When you say "turn on" or "turn off", the ESP32 connects to the heater over BLE, authenticates with your pairing passkey, writes the appropriate command, then disconnects.

## Prerequisites

**You must have legitimate pairing credentials for your own heater.** This project does not help you obtain credentials for devices you do not own. You will need:

1. **Your heater's BLE pairing passkey** — a 6-digit number specific to your unit
2. **Your heater's BLE MAC address**

See [Finding Your Credentials](#finding-your-credentials) below.

## Hardware Required

| Item | Notes |
|------|-------|
| **ESP32 dev board** | Any ESP32-WROOM module (e.g. AZ-Delivery DevKitC, NodeMCU-32S). ~£5-10 |
| **Micro-USB cable** | For power and programming |
| **5V USB power supply** | To power the ESP32 permanently (any phone charger works) |
| **Winterwarm WWFH20E heater** | Your own mains-powered heater |
| **Amazon Echo** | Any Alexa device on the same 2.4GHz WiFi network |

No soldering, no extra components, no modifications to the heater.

## Setup

### 1. Set Up Arduino IDE

1. Install [Arduino IDE](https://www.arduino.cc/en/software)
2. Add ESP32 board support:
   - Go to **File → Preferences**
   - In "Additional Board Manager URLs", add: `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
   - Go to **Tools → Board → Board Manager**
   - Search "esp32", install **"esp32 by Espressif Systems" version 2.0.17**
   
   > ⚠️ **You must use version 2.0.17** (not 3.x). The newer ESP32 core has compatibility issues with NimBLE that prevent the Bluetooth stack from initialising.

3. Install required libraries via **Sketch → Include Library → Manage Libraries**:
   - **NimBLE-Arduino** by h2zero (v1.4.x — the version compatible with Core 2.0.17)
   - **Espalexa** by Xose Pérez

### 2. Finding Your Credentials

#### Pairing Passkey

Your heater's BLE passkey is a 6-digit number needed to authenticate over Bluetooth. To find it:

- **Try the known passkey first** — on the author's unit, the passkey is **092199**. This may be the same across all WWFH20E units (it appears to be hardcoded in firmware rather than derived from any label data), but this has only been confirmed on one unit so far. **If you have a WWFH20E, please open an issue to report whether this passkey works on your heater** — this will help everyone.
- **Check the heater's label or QR code** — with the heater **disconnected from mains**, remove the front cover and look for labels or QR codes. Note: on the author's unit, the QR code contained only the BLE MAC address and an unrelated number — not the passkey.
- **Contact Glen Dimplex support** — call their technical support line and ask for the BLE pairing passkey for your specific unit. You'll likely need your serial number (on the heater label).

#### BLE MAC Address

1. Install **nRF Connect** on your phone (free, available on iOS and Android)
2. Press the **Bluetooth button** on the heater to open the pairing window (approximately 2 minutes)
3. In nRF Connect, scan for devices — look for one named `AHxxxx<Dimplex>` where `xxxx` are the last 4 hex digits of the MAC address
4. Note the full MAC address (format: `XX:XX:XX:XX:XX:XX`)

#### Verify Commands (Recommended)

Before flashing the bridge firmware, verify the ON/OFF commands work on your specific heater:

1. In nRF Connect, connect to the heater and pair using your passkey
2. Find the service with UUID `00000000-0000-1000-8000-00805F9B34FB`
3. Find characteristic UUID `00001001-0000-1000-8000-00805F9B34FB`
4. Write `020000000000` — the heater should turn **ON** (you may hear a click or beep)
5. Write `060000000000` — the heater should turn **OFF**

If these commands don't work, the protocol may differ on your unit or firmware version.

### 3. Flash the ESP32

1. Open `heater_bridge.ino` in Arduino IDE
2. Edit the configuration section at the top:
   ```cpp
   static const char* WIFI_SSID = "YourWiFiName";      // Must be 2.4GHz
   static const char* WIFI_PASS = "YourWiFiPassword";
   static const uint32_t PASSKEY = 92199;               // Try this first — see README
   static const char* HEATER_MAC = "00:00:00:00:00:00"; // Your heater's MAC
   ```
3. Select your board: **Tools → Board → ESP32 Dev Module**
4. Select the correct COM port: **Tools → Port**
5. Upload (Ctrl+U)
6. Open Serial Monitor (115200 baud) to verify startup

### 4. Set Up Alexa

1. **Important:** Your Echo must be on the **same 2.4GHz WiFi network** as the ESP32
2. Say: *"Alexa, discover devices"*
3. Alexa should find **"Plinth Heater"** as a new smart device
4. Say: *"Alexa, turn on the plinth heater"*

## Usage

| Voice Command | Action |
|---|---|
| "Alexa, turn on the plinth heater" | Heater ON (manual mode) |
| "Alexa, turn off the plinth heater" | Heater OFF (comfort off / standby) |

The ESP32 connects to the heater on-demand (connect → write → disconnect), so the physical Dimplex remote continues to work normally.

## Troubleshooting

### "NimBLE init: FAILED"
- Downgrade ESP32 board package to **2.0.17** in Board Manager
- Try **Tools → Erase All Flash Before Sketch Upload → Enabled**, then re-upload

### Alexa can't discover the device
- Ensure Echo and ESP32 are on the **same 2.4GHz network** (not 5GHz)
- Open `http://<ESP32-IP>/` in a browser — you should see a response
- Restart the Echo and try discovery again

### BLE connect fails (heater found but can't connect)
- Press the **BT button on the heater** to open the pairing window
- Turn **Bluetooth OFF on your phone** — the heater only accepts one BLE connection
- Move the ESP32 closer to the heater for initial pairing
- Check Serial Monitor for detailed error messages

### Write fails / heater doesn't respond
- Verify the passkey is correct (wrong passkey = encryption fails = writes rejected)
- Confirm the ON/OFF commands work via nRF Connect first
- Check that the service UUID is correct (the firmware logs all discovered services on failure)

### ESP32 connects but encryption fails
- Double-check your passkey value
- Clear stored bonds: temporarily add `NimBLEDevice::deleteAllBonds();` after `NimBLEDevice::init()`, upload once, then remove it and re-upload

## BLE Protocol Summary

These values were determined through interoperability testing with the original BLE remote:

| Parameter | Value |
|---|---|
| **Pairing** | LE Legacy, Passkey Entry, MITM |
| **Service UUID** | `00000000-0000-1000-8000-00805F9B34FB` |
| **ON/OFF Characteristic** | UUID `0x1001` (handle `0x0014`) |
| **ON payload** | `02 00 00 00 00 00` |
| **OFF payload** | `06 00 00 00 00 00` |
| **Connection model** | Connect on demand, disconnect after write |

Additional characteristics exist for temperature setpoint, operating mode, timer programming, and advanced settings. See [docs/gatt_map.md](docs/gatt_map.md) for the observed characteristic map.

## Project Structure

```
├── heater_bridge.ino       # Main ESP32 firmware
├── README.md               # This file
├── LICENSE                  # MIT License
├── .gitignore
└── docs/
    ├── gatt_map.md          # GATT characteristic map
    └── protocol_notes.md    # BLE protocol observations
```

## Known Limitations

- **ON/OFF only** — temperature and timer control are not yet implemented
- **Single heater** — targets one heater by MAC address
- **No status feedback** — Alexa doesn't know the heater's actual state
- **First connection** — requires pressing the BT button on the heater to open the pairing window

## Contributing

If you have a WWFH20E (or similar Dimplex/Winterwarm BLE heater) and can help identify additional command encodings (temperature, mode, timers), please open an issue or PR with your findings.

## License

MIT License — see [LICENSE](LICENSE).

## Acknowledgements

- Alexa integration via [Espalexa](https://github.com/Aircoookie/Espalexa) library
- BLE stack via [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) library
