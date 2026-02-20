/*
 * ESP32 Alexa → BLE Heater Bridge
 * Winterwarm WWFH20E (Glen Dimplex)
 * 
 * Controls a Winterwarm WWFH20E plinth heater via Alexa using an ESP32
 * as a WiFi-to-BLE bridge. The ESP32 emulates a Philips Hue device on
 * the local network so Alexa can discover and control it.
 * 
 * Protocol:
 *   Service UUID:   00000000-0000-1000-8000-00805F9B34FB
 *   Char UUID:      00001001-0000-1000-8000-00805F9B34FB (handle 0x0014)
 *   ON command:     02 00 00 00 00 00
 *   OFF command:    06 00 00 00 00 00
 * 
 * Setup:
 *   1. Install ESP32 Arduino Core 2.0.17 (NOT 3.x — NimBLE won't init)
 *   2. Install libraries: NimBLE-Arduino, Espalexa
 *   3. Fill in your WiFi, heater MAC, and passkey below
 *   4. Upload to ESP32
 *   5. Say "Alexa, discover devices"
 *   6. Say "Alexa, turn on Plinth Heater"
 * 
 * See README.md for full setup instructions.
 */

#include <WiFi.h>
#include <Espalexa.h>
#include <NimBLEDevice.h>

// =============================================================
// USER CONFIGURATION — EDIT THESE VALUES
// =============================================================

// Your 2.4GHz WiFi credentials (ESP32 does not support 5GHz)
static const char* WIFI_SSID = "YOUR_WIFI_SSID";
static const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// Your heater's BLE pairing passkey (6-digit number).
// 92199 has been confirmed on one WWFH20E unit and may be universal.
// If it doesn't work, see README.md for how to find your passkey.
static const uint32_t PASSKEY = 92199;

// Your heater's BLE MAC address.
// Find this using nRF Connect app while the heater is in pairing mode.
// The device name will be "AHxxxx<Dimplex>" where xxxx = last 4 MAC digits.
static const char* HEATER_MAC = "00:00:00:00:00:00";  // e.g. "00:a0:50:a0:87:10"

// The name Alexa will use for the device.
// Change this to whatever you want to say: "Alexa, turn on <name>"
static const char* ALEXA_DEVICE_NAME = "Plinth Heater";

// =============================================================
// HEATER PROTOCOL CONSTANTS (confirmed — don't change these)
// =============================================================

// The heater uses 0x0000 as the 16-bit service UUID slot (unusual but real)
static NimBLEUUID SERVICE_UUID("00000000-0000-1000-8000-00805f9b34fb");
static NimBLEUUID CHAR_UUID   ("00001001-0000-1000-8000-00805f9b34fb");

// ON = manual heating mode, OFF = comfort off (standby)
static const uint8_t CMD_ON[6]  = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00};
static const uint8_t CMD_OFF[6] = {0x06, 0x00, 0x00, 0x00, 0x00, 0x00};

// Heater advertises with this name format
static const char* HEATER_NAME_PREFIX = "<Dimplex>";

// =============================================================
// GLOBALS (no need to edit below this line)
// =============================================================

Espalexa espalexa;
static NimBLEClient* gClient = nullptr;

enum class PendingCmd { None, On, Off };
volatile PendingCmd pending = PendingCmd::None;

// =============================================================
// NimBLE Client Callbacks — handles pairing
// =============================================================
class MyClientCallbacks : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient* pClient) override {
    Serial.println("[BLE] onConnect callback fired");
  }

  void onDisconnect(NimBLEClient* pClient) override {
    Serial.println("[BLE] Disconnected");
  }

  // Called when the heater requests a passkey during SMP pairing
  uint32_t onPassKeyRequest() override {
    Serial.printf("[BLE] Passkey requested -> sending %lu\n", (unsigned long)PASSKEY);
    return PASSKEY;
  }

  bool onConfirmPIN(uint32_t pin) override {
    Serial.printf("[BLE] Confirm PIN %lu -> accepting\n", (unsigned long)pin);
    return true;
  }

  void onAuthenticationComplete(ble_gap_conn_desc* desc) override {
    if (desc->sec_state.encrypted) {
      Serial.println("[BLE] Encryption established OK");
    } else {
      Serial.println("[BLE] Encryption FAILED");
      Serial.println("[BLE] Check your PASSKEY value — it may be wrong for your heater");
    }
  }
};

static MyClientCallbacks gClientCallbacks;

// =============================================================
// BLE: Connect to heater
// =============================================================
bool connectToHeater() {
  if (gClient && gClient->isConnected()) {
    Serial.println("[BLE] Already connected");
    return true;
  }

  if (!gClient) {
    gClient = NimBLEDevice::createClient();
    gClient->setClientCallbacks(&gClientCallbacks);
    gClient->setConnectTimeout(10);
  }

  // --- Strategy 1: Direct connect by MAC ---
  Serial.println("[BLE] Attempting direct connect...");
  NimBLEAddress addr(HEATER_MAC, BLE_ADDR_PUBLIC);

  if (gClient->connect(addr)) {
    Serial.println("[BLE] Direct connect succeeded!");
    delay(500);
    return true;
  }
  Serial.println("[BLE] Direct connect failed, trying scan...");

  // --- Strategy 2: Scan then connect ---
  NimBLEScan* scan = NimBLEDevice::getScan();
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(99);
  scan->clearResults();

  NimBLEScanResults results = scan->start(8, false);
  int count = results.getCount();
  Serial.printf("[BLE] Scan found %d devices\n", count);

  for (int i = 0; i < count; i++) {
    NimBLEAdvertisedDevice dev = results.getDevice(i);
    String devAddr = String(dev.getAddress().toString().c_str());
    devAddr.toLowerCase();
    String targetAddr = String(HEATER_MAC);
    targetAddr.toLowerCase();

    // Match by MAC or by name containing "<Dimplex>"
    bool match = (devAddr == targetAddr) ||
                 (String(dev.getName().c_str()).indexOf(HEATER_NAME_PREFIX) >= 0);

    if (match) {
      Serial.printf("[BLE] Found heater: addr=%s rssi=%d name=%s\n",
        dev.getAddress().toString().c_str(),
        dev.getRSSI(),
        dev.getName().c_str());

      NimBLEAddress scanAddr(dev.getAddress());
      Serial.println("[BLE] Connecting via scan result...");
      if (gClient->connect(scanAddr)) {
        Serial.println("[BLE] Scan-based connect succeeded!");
        delay(500);
        return true;
      }

      // Try alternate address types
      NimBLEAddress pubAddr(HEATER_MAC, BLE_ADDR_PUBLIC);
      if (gClient->connect(pubAddr)) {
        Serial.println("[BLE] Public addr connect succeeded!");
        delay(500);
        return true;
      }

      NimBLEAddress randAddr(HEATER_MAC, BLE_ADDR_RANDOM);
      if (gClient->connect(randAddr)) {
        Serial.println("[BLE] Random addr connect succeeded!");
        delay(500);
        return true;
      }

      break;
    }
  }

  Serial.println("[BLE] All connection strategies failed");
  Serial.println("[BLE] -> Press the BT button on the heater and retry");
  Serial.println("[BLE] -> Make sure phone Bluetooth is OFF");
  return false;
}

// =============================================================
// BLE: Write command to heater
// =============================================================
bool writeHeaterCommand(const uint8_t* data, size_t len) {
  if (!connectToHeater()) return false;

  // Find service
  Serial.println("[BLE] Discovering service...");
  NimBLERemoteService* svc = gClient->getService(SERVICE_UUID);
  if (!svc) {
    Serial.println("[BLE] Primary service not found. Listing all services:");
    auto* svcs = gClient->getServices(true);
    if (svcs) {
      for (auto& s : *svcs) {
        Serial.printf("[BLE]   Service: %s\n", s->getUUID().toString().c_str());
      }
      svc = gClient->getService(SERVICE_UUID);
    }
    if (!svc) {
      Serial.println("[BLE] Service not found — is encryption working?");
      gClient->disconnect();
      return false;
    }
  }

  // Find characteristic
  NimBLERemoteCharacteristic* chr = svc->getCharacteristic(CHAR_UUID);
  if (!chr) {
    Serial.println("[BLE] Characteristic 0x1001 not found. Listing all:");
    auto* chars = svc->getCharacteristics(true);
    if (chars) {
      for (auto& c : *chars) {
        Serial.printf("[BLE]   Char: %s\n", c->getUUID().toString().c_str());
      }
    }
    gClient->disconnect();
    return false;
  }

  // Write
  Serial.printf("[BLE] Writing: ");
  for (size_t i = 0; i < len; i++) Serial.printf("%02X ", data[i]);
  Serial.println();

  bool ok = chr->writeValue(data, len, true);

  if (ok) {
    Serial.println("[BLE] Write OK");
  } else {
    Serial.println("[BLE] Write failed, retrying...");
    ok = chr->writeValue(data, len, true);
    Serial.printf("[BLE] Retry: %s\n", ok ? "OK" : "FAILED");
  }

  delay(200);
  gClient->disconnect();
  Serial.println("[BLE] Disconnected");
  return ok;
}

// =============================================================
// Heater control
// =============================================================
void heaterOn() {
  Serial.println("\n>>> HEATER ON");
  writeHeaterCommand(CMD_ON, sizeof(CMD_ON));
}

void heaterOff() {
  Serial.println("\n>>> HEATER OFF");
  writeHeaterCommand(CMD_OFF, sizeof(CMD_OFF));
}

// =============================================================
// Alexa callback
// =============================================================
void alexaCallback(uint8_t brightness) {
  Serial.printf("[Alexa] brightness=%u -> %s\n", brightness, brightness > 0 ? "ON" : "OFF");
  pending = (brightness > 0) ? PendingCmd::On : PendingCmd::Off;
}

// =============================================================
// Setup
// =============================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n========================================");
  Serial.println("  Winterwarm WWFH20E Alexa Bridge");
  Serial.println("========================================\n");

  // --- Validate configuration ---
  if (String(HEATER_MAC) == "00:00:00:00:00:00") {
    Serial.println("[ERROR] HEATER_MAC is not set! Edit heater_bridge.ino");
    Serial.println("[ERROR] Use nRF Connect to find your heater's MAC address");
    return;
  }

  // --- BLE init (must be before WiFi) ---
  Serial.println("[BLE] Initialising...");
  NimBLEDevice::init("HeaterBridge");

  if (!NimBLEDevice::getInitialized()) {
    Serial.println("[BLE] FATAL: NimBLE failed to start");
    Serial.println("[BLE] Fix: Downgrade 'esp32 by Espressif Systems' to 2.0.17");
    Serial.println("[BLE] Fix: Try Tools -> Erase All Flash Before Sketch Upload");
    return;
  }
  Serial.println("[BLE] NimBLE init OK");

  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  // LE Legacy pairing, MITM (passkey entry), bonding enabled
  // Matches the heater's capabilities (no Secure Connections)
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_DISPLAY);
  NimBLEDevice::setSecurityAuth(true, true, false);
  NimBLEDevice::setSecurityPasskey(PASSKEY);

  Serial.printf("[BLE] Security configured (passkey=%lu)\n", (unsigned long)PASSKEY);

  // --- WiFi ---
  Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 20000) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] FAILED — check credentials (must be 2.4GHz network)");
    return;
  }
  Serial.printf("[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());

  // --- Alexa ---
  espalexa.addDevice(ALEXA_DEVICE_NAME, alexaCallback);
  espalexa.begin();

  Serial.println();
  Serial.printf("[Ready] Say: 'Alexa, turn on %s'\n", ALEXA_DEVICE_NAME);
  Serial.printf("[Ready]      'Alexa, turn off %s'\n", ALEXA_DEVICE_NAME);
  Serial.println();
  Serial.println("[Tips]  Turn OFF phone Bluetooth before testing");
  Serial.println("[Tips]  Press BT button on heater for first-time pairing");
  Serial.println("[Tips]  Heater beeps when it accepts a command");
}

// =============================================================
// Loop
// =============================================================
void loop() {
  espalexa.loop();

  PendingCmd cmd = pending;
  if (cmd != PendingCmd::None) {
    pending = PendingCmd::None;
    if (cmd == PendingCmd::On) heaterOn();
    else                       heaterOff();
  }
}
