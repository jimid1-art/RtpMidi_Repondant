# Project Agent Instructions — RtpMidi_Repondant (ESP32-PoE-ISO)

## What this project does
Bridges **RTP MIDI** (AppleMIDI over Ethernet) to **5-pin DIN MIDI** (Serial2) on an **OLIMEX ESP32-PoE-ISO** board (ESP32 + onboard LAN8720 Ethernet PHY, PoE powered).

## Build command
```
platformio run
```
Uses the PlatformIO extension "Build" task or `$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe run`.

## Project structure
| Path | Role |
|------|------|
| [`src/main.cpp`](src/main.cpp) | Single entrypoint — all application logic |
| [`platformio.ini`](platformio.ini) | Board, platform version, lib_deps, build_flags |

## Critical constraints

### Platform version must stay pinned
```ini
platform = espressif32@6.7.0
```
**Do not upgrade.** Arduino-ESP32 core 3.x introduces `Network.h` as an internal dependency between `WiFi` and `Ethernet` libraries. PlatformIO's LDF cannot resolve it automatically; the build breaks with `fatal error: Network.h: No such file or directory` or `WiFi.h: No such file or directory`. The `build_flags` workaround also required:
```ini
build_flags =
    -I"$PROJECT_PACKAGES_DIR/framework-arduinoespressif32/libraries/Network/src"
    -I"$PROJECT_PACKAGES_DIR/framework-arduinoespressif32/libraries/WiFi/src"
```

### Entrypoint is `main.cpp`, not a `.ino`
Always `#include <Arduino.h>` at the top. Never create `.ino` files in `src/` — they will produce duplicate `setup()`/`loop()` link errors.

### No `DBG_SETUP` / `DBG` macros
`AppleMIDI_Debug.h` macros are not used. Logging is done via `Serial.print`/`Serial.println`.

## Hardware map
| Signal | Pin |
|--------|-----|
| LED Red | GPIO 2 |
| LED Green | GPIO 14 |
| LED Blue | GPIO 15 |
| MIDI Serial2 RX | GPIO 33 |
| MIDI Serial2 TX | GPIO 32 |
| MIDI baud rate | 31250 |
| Serial monitor | 115200 |

## Network configuration (static IP)
| Key | Value |
|-----|-------|
| IP | 192.168.1.51 |
| Gateway | 192.168.1.1 |
| Subnet | 255.255.255.0 |
| RTP MIDI port | 5004 |
| mDNS session name | `PedalBoard-rtp` |
| mDNS hostname | `BoxBoard` |

## MIDI routing
AppleMIDI (RTP, WiFiUDP) is bridged bidirectionally to Serial MIDI via Control Surface pipes:
```cpp
AppleMIDI_interface >> pipes >> MIDI_ser;
AppleMIDI_interface << pipes << MIDI_ser;
```
`FortySevenEffectsMIDI_Interface` wraps the AppleMIDI instance to make it compatible with Control Surface's pipe system.

## Libraries
| Library | Source |
|---------|--------|
| Control Surface | https://github.com/tttapa/Control-Surface |
| AppleMIDI | https://github.com/lathoub/Arduino-AppleMidi-Library |

Both are fetched directly from GitHub in `lib_deps` — do not replace with registry names (they resolve to wrong versions or fail).

## LED status convention
| Color | Meaning |
|-------|---------|
| Red | ETH started / disconnected |
| Green | ETH connected (no RTP session) |
| Purple | RTP MIDI session active |
| Off (Black) | — |

## Place in the global project
This firmware is one of four components in [`Projet_RtpMidi_MainBoard_GUI`](../../../../GitHub/Projet_RtpMidi_MainBoard_GUI):

| Component | Path | Nature | Role |
|-----------|------|--------|------|
| **RtpMidi_Repondant** ← *this* | `RtpMidi_Repondant/` | ESP32 C++ (PlatformIO) | Autonomous RTP MIDI ↔ DIN MIDI bridge, fixed IP, no UI |
| RTPMidi_MainBoard | `RTPMidi_MainBoard/` | ESP32 C++ (PlatformIO) | Main board — multi-session AppleMIDI initiator/respondent, USB-MIDI + Serial MIDI, 6×6 routing matrix, UART-configurable |
| RtpMidi_GUI_V1 | `RtpMidi_GUI_V1/` | ESP32 C++ (PlatformIO) | Embedded UI — display screen for session discovery, respondent management, menu; communicates with MainBoard over UART |
| JimiD_RtpMidi_interface_manager | `JimiD_RtpMidi_interface_manager/` | Python (PC) | PC GUI — configures MainBoard over USB CDC Serial (network, sessions, MIDI routing, live discovery) |

```
[DAW / AppleMIDI peers]
        ↕ RTP MIDI (UDP)
[RTPMidi_MainBoard] ←─UART─→ [RtpMidi_GUI_V1 (ESP32 screen)]
        ↕ USB CDC
[JimiD_RtpMidi_interface_manager (PC GUI)]

[RtpMidi_Repondant] ←→ RTP MIDI ↔ DIN MIDI  (independent satellite)
```

The Repondant is a **standalone satellite** — it joins sessions managed by the MainBoard but operates independently.
