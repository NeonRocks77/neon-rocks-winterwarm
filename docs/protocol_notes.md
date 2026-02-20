# Winterwarm WWFH20E — Protocol Notes

## Device Identity

- **Model:** Winterwarm WWFH20E (manufactured by Glen Dimplex)
- **Power:** 2kW plinth heater
- **BLE chip:** Cypress Semiconductor (OUI 00:A0:50)
- **Advertising name format:** `AHxxxx<Dimplex>` where `xxxx` = last 4 hex digits of MAC
- **Advertising data:** Manufacturer-specific field contains `H000BCW0` (ASCII)

## BLE Pairing

| Parameter | Value |
|---|---|
| Pairing type | LE Legacy (NOT Secure Connections) |
| Authentication | MITM via Passkey Entry |
| IO Capabilities | Heater: DisplayOnly (0x00), Remote: KeyboardDisplay (0x04) |
| Passkey | 6-digit number, hardcoded per unit in firmware |
| Bonding | Optional — original remote does NOT bond, phone apps DO bond |

### Original Remote Behaviour
- Address: public, Cypress Semiconductor OUI (`00:A0:50:xx:xx:xx`)
- Pairing Request: Bond=0, MITM=1, SC=0, KeyDist=0x00
- Fresh SMP pairing every connection (no stored keys)
- Short sessions: connect → pair → read status → write commands → disconnect

### Phone App Behaviour
- Pairing Request: Bond=1, MITM=1, SC=0, KeyDist=0x0B (LTK + IRK + SignKey)
- Full key distribution after pairing (LTK, EDIV, Rand, IRK, Identity Address)
- Subsequent connections re-encrypt using distributed LTK

## Heater Behaviour

- Only advertises name/connectable when BT button is pressed (2-minute window)
- Continues advertising at low rate even outside pairing window (for bonded devices)
- Only accepts ONE active BLE connection at a time
- Characteristics behind encryption — reads/writes fail without successful pairing
- Heater beeps on successful command write

## Connection Timing

From captured traffic, the typical session is:

1. **Advertising** — heater sends connectable ADV_IND packets
2. **CONNECT_IND** — initiator sends connection request
3. **SMP Pairing** — Pairing Request/Response, Confirm/Random exchange (~300ms)
4. **LL Encryption** — LL_ENC_REQ, LL_ENC_RSP, LL_START_ENC (~100ms)
5. **Key Distribution** (if bonding) — LTK, EDIV/Rand, IRK, Identity Address
6. **GATT Discovery** — ReadByType requests to enumerate characteristics
7. **Reads/Writes** — actual characteristic operations
8. **Disconnect** — either side terminates

Total session time for the original remote: ~2-5 seconds.

## UUID Structure

The heater uses custom 128-bit UUIDs based on the Bluetooth Base UUID with the service/characteristic ID in the first 32-bit field:

```
Base:    XXXXXXXX-YYYY-1000-8000-00805F9B34FB
         ^^^^^^^^ ^^^^
         Char ID  Service ID

Service 0: 00000000-0000-1000-8000-00805F9B34FB  (Main Control)
Service 1: 00000000-0001-1000-8000-00805F9B34FB  (Configuration)
Service 2: 00000000-0002-1000-8000-00805F9B34FB  (Timer/Schedule)
Service 3: 00000000-0003-1000-8000-00805F9B34FB  (Advanced)

Char examples:
  0x0006 in Service 0: 00000006-0000-1000-8000-00805F9B34FB
  0x1001 in Service 0: 00001001-0000-1000-8000-00805F9B34FB
  0x0001 in Service 1: 00000001-0001-1000-8000-00805F9B34FB
```

Note: The service UUID has `0x0000` in the 16-bit slot (positions 5-8), which is unusual. Standard Bluetooth SIG services use `0x1800`, `0x180A`, etc. The `0x0000` slot normally means "no service" but is used here as a valid custom service.

## QR Code

The heater has a QR code sticker on the chassis containing:

```
ABCDEFGHIJKL 1234 <- Actual values removed
```

- First 12 characters: BLE MAC address in little-endian byte order 
- Space
- Trailing digits (1234): purpose unknown (not the passkey on this unit)

## Encryption

The heater uses standard BLE LE Legacy encryption with AES-CCM. Communication is encrypted after the SMP pairing exchange completes. Characteristic reads and writes require a successfully encrypted connection — unauthenticated operations return "insufficient authentication" errors.
