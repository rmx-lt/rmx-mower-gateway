# Mower-Gateway-Knowledge: Knowledge index — LilyGo T-SIM7600 + ESP-IDF

Start here. Facts marked "verified" were measured on the real board on the date given. Without a date, the date is 2026-10-19. Pages about the modem bridge firmware (Architecture, Tools, Board-Hardware) are current. The pages SIM7600, PPP and Sources keep modem and board facts that were measured with the earlier full gateway (tag `gateway-full-final`). They stay true for the modem and the board.

Hardware facts true in any project (the T-SIM7600 board, the SIM7600 modem) live in the public ESP knowledge hub [esp-knowledge](https://github.com/jRmx0/esp-knowledge) (local `C:\Repos\esp-knowledge`, read its `INDEX.md`). Put new board or chip facts there and link them in the form `https://github.com/jRmx0/esp-knowledge/blob/main/<file>.md#<section-anchor>`; never copy them. These `Mower-Gateway-*` pages keep what the gateway chose and verified.

The gateway is the modem bridge ([Mower-Gateway](Mower-Gateway)), built and tested on the board. The earlier full gateway (LTE, MQTT, OTA, identity on this ESP32) and its pages `Mower-Gateway-Plan` and `Mower-Gateway-Server-Contract` are at the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/tree/gateway-full-final/wiki).

**What the firmware must do** is in [`.espstack/architecture/brief/requirements.md`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/.espstack/architecture/brief/requirements.md) (`F-REQ-nnn` functional, `NF-REQ-nnn` non-functional). It is the source of truth: these pages describe how the requirements are met and cite their IDs; a new feature starts with its requirement there.

| # | Page | Read it when you need… |
|---|---|---|
| 01 | [Mower-Gateway-Board-Hardware](Mower-Gateway-Board-Hardware) | links to the hub board facts, our DIP setting, the bridge link to the autopilot |
| 02 | [Mower-Gateway-SIM7600](Mower-Gateway-SIM7600) | modem firmware, power sequence, registration, AT commands, modem-internal TLS/MQTT (verified; no fallback), modem sleep and power saving |
| 03 | [Mower-Gateway-ESP-IDF-Environment](Mower-Gateway-ESP-IDF-Environment) | toolchain paths, build/flash commands, `sdkconfig.defaults` and partitions of the bridge |
| 04 | [Mower-Gateway-PPP](Mower-Gateway-PPP) | esp_modem + PPP (now on the autopilot): correct DTE config, startup sequence, pause-PPP vs CMUX (bench), robustness |
| 05 | [Mower-Gateway-Architecture](Mower-Gateway-Architecture) | the firmware structure: a guide to `.espstack/architecture/` |
| — | [Mower-Gateway-Sources](Mower-Gateway-Sources) | where every fact came from (local repos, PDFs, web) |
| — | [Mower-Gateway-Tools](Mower-Gateway-Tools) | build, flash and host tests of the bridge; board test, bridge mock, AT bridge, AT script, PPP smoke test |

## Quick facts (cheat sheet)

```
Board      LilyGo T-SIM7600 (ESP32), ESP32-WROVER-E N16R8: 16 MB flash, 8 MB PSRAM (4 MB mapped)
Modem      SIM7600G-H, fw LE20B04SIM7600G22, 115200 8N1, no RTS/CTS
UART1      modem: ESP TX = GPIO27, ESP RX = GPIO26
UART2      bridge link: TX GPIO23 -> P4 GPIO33, RX GPIO19 <- P4 GPIO32, 921600 8N1, no RTS/CTS (Mower-Protocol §14)
Control    PWRKEY GPIO4 (HIGH 500 ms = on, HIGH >= 3 s = off), FLIGHT GPIO25 = HIGH, DTR GPIO32 = LOW,
           RI GPIO33 (in), STATUS GPIO34 (in, 1 = on), LED GPIO12
Safe state PWRKEY low, FLIGHT high, DTR low, LED off; the gateway never pulses PWRKEY by itself
PC         COM6 (CH9102); ESP-IDF v6.1: . C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1
SIM/APN    Tele2 LT "PILDYK", APN "internet", LTE band 1, CGNAT IP
Data path  esp_modem PPP (ESP_MODEM_DCE_SIM7600) on the autopilot, through the bridge
Secrets    none on the gateway (NF-REQ-004)
Firmware   the modem bridge: 12 components + main/, host tests, board_test and bridge_mock (verified 2026-12-07), wire_test on the real UART2 wire (verified 2026-12-15, the version answer 2026-12-22); real autopilot firmware not yet (rmx-mower-autopilot#16); tag gateway-full-final keeps the earlier full gateway
Options    issue 19 (2026-11-20, measured on the full gateway): pause-PPP vs CMUX, no modem-MQTT fallback, modem awake while working
```

## Local reference material

| Path | Content |
|---|---|
| `C:\Repos\LilyGo-Modem-Series` | vendor repo: docs, schematic `schematic/esp32/T-SIM7600X-V1.3.pdf`, SIMCom PDFs in `datasheet/SIM7600X/`, Arduino examples (`examples/*/utilities.h` has pin maps), TinyGSM fork (`lib/TinyGSM/src/TinyGsmClientSIM7600.h`, `TinyGsmMqttA76xx.h`, `TinyGsmHttpsComm.h` = proven AT sequences) |
| `C:\Repos\esp-protocols\components\esp_modem` | esp_modem source, docs (`docs/`), examples `pppos_client`, `simple_cmux_client`, `modem_console`, `modem_tcp_client` |
| `C:\esp\v6.1\esp-idf` | ESP-IDF; cert bundle `components/mbedtls/esp_crt_bundle/cacrt_all.pem` |
| `C:\Projects\blade-of-grass\rmx-server` | `CLAUDE.md`, `rmx-server-app` (server code + protocol), `rmx-server-infra` (Caddy, Mosquitto config) |
