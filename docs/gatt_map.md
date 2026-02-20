# Winterwarm WWFH20E — Complete GATT Characteristic Map

Discovered via BLE traffic and nRF Connect live exploration. All handle assignments confirmed from ReadByType responses.

## Service 1: Main Control & Status

**Service UUID:** `00000000-0000-1000-8000-00805F9B34FB`
**Handle range:** 0x000E – 0x0044

| Decl Handle | Value Handle | UUID   | Properties | Notes |
|-------------|-------------|--------|------------|-------|
| 0x000F | **0x0010** | 0x0006 | Read/Write | Operating mode |
| 0x0011 | **0x0012** | 0x0106 | Read/Write | Temperature setpoint (confirmed: remote writes here) |
| 0x0013 | **0x0014** | 0x1001 | Read/Write | **ON/OFF control** (confirmed: `02...`=ON, `06...`=OFF) |
| 0x0015 | **0x0016** | 0x1002 | Read/Write | Schedule data (7-day, 20-byte writes with day index) |
| 0x0017 | **0x0018** | 0x1003 | Read/Write | Status |
| 0x0019 | **0x001A** | 0x1004 | Read/Write | Status |
| 0x001B | **0x001C** | 0x1005 | Read/Write | Status |
| 0x001D | **0x001E** | 0x1006 | Read/Write | Status (read returned `07001e00`) |
| 0x001F | **0x0020** | 0x1007 | Read/Write | Status (read returned 9 bytes of zeros) |
| 0x0021 | **0x0022** | 0x1008 | Read/Write | Status |
| 0x0023 | **0x0024** | 0x100D | Read/Write | Status |
| 0x0025 | **0x0026** | 0x1011 | **Read-only** | Firmware version / device info |
| 0x0027 | **0x0028** | 0x1012 | Read/Write | Status |
| 0x0029 | **0x002A** | 0x1013 | Read/Write | Status |
| 0x002B | **0x002C** | 0x1014 | Read/Write | Status |
| 0x002D | **0x002E** | 0x1015 | Read/Write | Status |
| 0x002F | **0x0030** | 0x1016 | Read/Write | Status (read returned `0010`) |
| 0x0031 | **0x0032** | 0x1017 | Read/Write | Status (read returned `0003`) |
| 0x0033 | **0x0034** | 0x1023 | Read/Write | Unknown (read returned `0000`) |
| 0x0035 | **0x0036** | 0x1027 | Read/Write | Unknown (read returned `0000`) |
| 0x0037 | **0x0038** | 0x1028 | Read/Write | Unknown (read returned `1800`) |
| 0x0043 | **0x0044** | 0x4012 | Read/Write | Diagnostic/firmware (read returned `03`) |

## Service 2: Configuration

**Service UUID:** `00000000-0001-1000-8000-00805F9B34FB`
**Handle range:** 0x0045 – 0x0057

| Decl Handle | Value Handle | UUID   | Properties | Notes |
|-------------|-------------|--------|------------|-------|
| 0x0046 | **0x0047** | 0x0001 | Read/Write | Time/date configuration |
| 0x0048 | **0x0049** | 0x0002 | Read/Write | Config parameter |
| 0x004A | **0x004B** | 0x0003 | Read/Write | Config parameter |
| 0x004C | **0x004D** | 0x0004 | Read/Write | Config parameter |
| 0x004E | **0x004F** | 0x0007 | **Read-only** | Device information |
| 0x0050 | **0x0051** | 0x0008 | Read/Write | Config parameter |
| 0x0054 | **0x0055** | 0x1010 | Read/Write | Config parameter |
| 0x0056 | **0x0057** | 0x1020 | Read/Write | Config parameter |

## Service 3: Timer / Schedule

**Service UUID:** `00000000-0002-1000-8000-00805F9B34FB`
**Handle range:** 0x0066 – 0x0070

| Decl Handle | Value Handle | UUID   | Properties | Notes |
|-------------|-------------|--------|------------|-------|
| 0x0067 | **0x0068** | 0x1019 | Read/Write | Timer settings / adaptive start |
| 0x0069 | **0x006A** | 0x0005 | Read/Write | Timer program data |
| 0x006B | **0x006C** | 0x1030 | **Write-only** | Timer commit / apply trigger |
| 0x006F | **0x0070** | 0x1050 | **Read-only** | Timer status readback |

## Service 4: Advanced Settings

**Service UUID:** `00000000-0003-1000-8000-00805F9B34FB`
**Handle range:** 0x0073 – 0x0095

| Decl Handle | Value Handle | UUID   | Properties | Notes |
|-------------|-------------|--------|------------|-------|
| 0x0074 | **0x0075** | 0x000A | Read/Write | Runback / setback |
| 0x0076 | **0x0077** | 0x000B | Read/Write | PIN lock |
| 0x0078 | **0x0079** | 0x000C | Read/Write | Advanced setting |
| 0x007A | **0x007B** | 0x1050 | **Read-only** | Status readback (read returned `4000060000000000`) |
| 0x007C | **0x007D** | 0x2001 | Read/Write | Schedule slot 1 |
| 0x007E | **0x007F** | 0x2002 | Read/Write | Schedule slot 2 |
| 0x0080 | **0x0081** | 0x2003 | Read/Write | Schedule slot 3 |

**Note:** nRF Connect live discovery found additional characteristics in this service (0x2004, 0x2005, 0x2009–0x200D, 0x6002) that were not captured in the ReadByType responses due to a counter desync. These are likely schedule slots 4-5, active schedule readback mirrors, and a diagnostic register.

## Confirmed Protocol Data (from captures)

### Temperature Write

Handle **0x0012** (UUID 0x0106), observed value:
```
14 12 01 01 00 0d 01 22
```
Encoding not yet fully decoded. Likely contains setpoint, mode flags, and schedule reference.

### Schedule Programming

Handle **0x0016** (UUID 0x1002), 20-byte writes with incrementing day index:
```
00 03 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  (day 0 = Monday)
00 03 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  (day 1 = Tuesday)
00 03 02 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  (day 2 = Wednesday)
...
00 03 06 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00  (day 6 = Sunday)
```
Byte 2 = day index (0-6). Remaining bytes contain time/temperature schedule entries.

### Manufacturer Data

Handle **0x0091** (not in main service map — likely a standard GATT characteristic):
```
48 30 30 30 42 43 57 30  = "H000BCW0" (ASCII)
```
This matches the manufacturer data field in the advertising packet.

## Contributing

If you can identify additional characteristic encodings (temperature setpoint format, mode values, timer entry format), please open an issue or PR with your findings.
