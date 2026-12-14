# Mower-Gateway-Board-Hardware: Board hardware: LilyGo T-SIM7600 (ESP32)

The board facts live in the ESP knowledge hub, [boards/t-sim7600.md](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#lilygo-t-sim7600-esp32--sim7600g-h). This page keeps only what the gateway chose and verified.

## Our board

- The unit, its flash and PSRAM sizes: [hub, what is on our board](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#what-is-on-our-board-verified-on-the-real-device-2026-10-19). The modem firmware decision is on [Mower-Gateway-SIM7600](Mower-Gateway-SIM7600).
- Modem pins: [hub, ESP32 to modem wiring](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#esp32--modem-wiring-gpio-map).
- DIP switch: ESP control mode, switches 1 and 2 ON, 4 OFF ([hub, DIP switch](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#dip-switch-back-of-the-board)).
- Power, antennas and flashing: [hub, power](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#power), [antennas](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#antennas-sim-leds), [flashing](https://github.com/jRmx0/esp-knowledge/blob/main/boards/t-sim7600.md#flashing--console). On the dev PC the CH9102 is COM6.

## Bridge link to the autopilot (UART2)

Decided 2026-12-06. Protocol: [Mower-Protocol §14](Mower-Protocol#14-bridge-link-uart). The wire itself is not verified on hardware yet: it needs the autopilot board ([rmx-mower-autopilot#16](https://github.com/rmx-lt/rmx-mower-autopilot/issues/16)).

Verified on hardware 2026-12-07 with a mocked autopilot ([rmx-mower-gateway#140](https://github.com/rmx-lt/rmx-mower-gateway/issues/140), `tools/bridge_mock`): everything above `framing` works on this board with the real modem. That covers STARTED, STATUS, PIN_SET, LED_SET, PWRKEY_PULSE (500 ms and 3000 ms, measured at the pad to 1 ms), `AT` and `ATI` unchanged, flow control with 12400 bytes and no byte lost, and the drop of bad control messages. The results, and what the mock does not cover, are in [Mower-Gateway-Tools](Mower-Gateway-Tools#board-check-with-a-mocked-autopilot). PWRKEY pulse lengths: [hub, power on and off](https://github.com/jRmx0/esp-knowledge/blob/main/chips/sim7600.md#power-on-and-off-verified-on-hardware-2026-12-07).

The pins are in [Mower-Hardware](Mower-Hardware#the-bridge-link). GPIO 18, 21 and 22 stay free. There is no reset line between the boards.
