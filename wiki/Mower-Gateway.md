# Mower-Gateway

The gateway is the modem bridge of the mower. It is the ESP32 on a LilyGo T-SIM7600 board, next to the SIM7600G-H LTE modem. The autopilot (ESP32-P4, [Mower-Autopilot](Mower-Autopilot)) runs all of the mower firmware, the communications included. It reaches the modem through the gateway.

The gateway does four jobs:

- It copies the bytes between the modem and the autopilot unchanged, in both directions. AT commands, CMUX and PPP pass through. The gateway does not read them.
- It sets the modem pins (PWRKEY, FLIGHT, DTR) and the blue LED when the autopilot asks, and it reports the modem's STATUS pin.
- It tells the autopilot the name, the version and the git commit of its firmware when the autopilot asks.
- It carries all of this on one UART with two channels: the bridge link, [Mower-Protocol §14](Mower-Protocol#14-bridge-link-uart).

The gateway holds no key, certificate or password, and has no MQTT, TLS, NTRIP, OTA, Wi-Fi or Bluetooth. The goal is a design that is as close as possible to one ESP board with the modem on its own UART.

## 1. Status

The firmware is built: all 12 components and `main/` have code on `development` ([rmx-mower-gateway#133](https://github.com/rmx-lt/rmx-mower-gateway/issues/133), under the epic [blade-of-grass#96](https://github.com/rmx-lt/blade-of-grass/issues/96)). CI runs the build, the host tests and the architecture check.

- **Design:** `.espstack/architecture/` in this repo. It holds the brief and requirements (`brief/`), the manifest (`manifest/`) and the generated diagrams. See [Mower-Gateway-Architecture](Mower-Gateway-Architecture).
- **Code:** `main/`, `components/features/` and `components/core/`. The host tests are in `test/`. The board tools are `tools/board_test`, `tools/bridge_mock` and `tools/wire_test` ([Mower-Gateway-Tools](Mower-Gateway-Tools)).
- **Verified on the board (COM6, with the real modem), 2026-12-07:**
  - The board test with UART2 in internal loopback: the drivers, the frames and the order of control frames (rmx-mower-gateway#137).
  - The firmware start: the safe pin state, STATUS 1 and the modem on across two ESP32 resets, and no task watchdog in 65 s (rmx-mower-gateway#138).
  - The board check with a mocked autopilot: everything above `framing` (rmx-mower-gateway#140). The mock replaces `framing`.
- **Verified on the real UART2 wire, 2026-12-15:** the wire to the ESP32-P4 board (GPIO23 and GPIO19 at 921600 baud), the data rate in both directions (NF-REQ-002) and the delay (NF-REQ-003), with `tools/wire_test` in the place of the autopilot firmware ([results](Mower-Gateway-Tools#wire-test), [rmx-mower-gateway#150](https://github.com/rmx-lt/rmx-mower-gateway/issues/150)).
- **Verified on the real UART2 wire, 2026-12-22:** the P4 board reads the name, the version and the commit of the gateway firmware ([results](Mower-Gateway-Tools#results-2026-12-22), [rmx-mower-gateway#191](https://github.com/rmx-lt/rmx-mower-gateway/issues/191)).
- **Not verified:** the gateway with the real autopilot firmware: [rmx-mower-autopilot#16](https://github.com/rmx-lt/rmx-mower-autopilot/issues/16).
- **Earlier code:** the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/tree/gateway-full-final) keeps the full gateway (LTE, MQTT, OTA) and its pages. The autopilot ports the communications code from it.

## 2. Hardware

| Link | Pins on the gateway | Settings |
|---|---|---|
| Modem data (UART1) | TX GPIO27, RX GPIO26 | 115200 baud, 8N1, no RTS/CTS |
| Modem pins | PWRKEY GPIO4, FLIGHT GPIO25, DTR GPIO32 (outputs), STATUS GPIO34 (input) | |
| User LED | GPIO12 (high = on) | A strapping pin: low at reset |
| Bridge link (UART2) | TX GPIO23 to P4 GPIO33, RX GPIO19 from P4 GPIO32 | 921600 baud, 8N1, no RTS/CTS |

The board facts are in [Mower-Gateway-Board-Hardware](Mower-Gateway-Board-Hardware). The wiring between the boards is in [Mower-Hardware](Mower-Hardware).

**Safe state at start:** PWRKEY low, FLIGHT high (radio on), DTR low (modem awake), LED off. The gateway never pulses PWRKEY by itself, so a gateway restart does not turn the modem off.

## 3. Requirements

What the firmware must do is in [`.espstack/architecture/brief/requirements.md`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/.espstack/architecture/brief/requirements.md): copy modem bytes unchanged (F-REQ-001), lose no byte (F-REQ-002), set the pins and the LED and report STATUS (F-REQ-003 to F-REQ-005), carry two channels in frames with a CRC (F-REQ-007, F-REQ-008), tell the autopilot after a start (F-REQ-010), leave the modem alone at start (F-REQ-011), and tell which firmware runs (F-REQ-012). The limits: the full modem rate in both directions, less than 5 ms of delay, no secrets, and host tests for the pure logic (NF-REQ-001 to NF-REQ-005).

## 4. Build and flash

PlatformIO is the main tool: `pio run -e gateway` builds, `pio run -e gateway -t upload` flashes, and `pio test -e native` runs the host tests. The commands are in [Mower-Gateway-Tools](Mower-Gateway-Tools) and the repo README.

## 5. More

- [Mower-Gateway-Knowledge](Mower-Gateway-Knowledge): the index of the gateway pages.
- [Mower-Gateway-Architecture](Mower-Gateway-Architecture): the firmware structure.
