# rmx-mower-gateway

Part of **Blade of Grass** (open-source robotic mower). Firmware for the modem bridge of the rmx-mower: the
ESP32 on a LilyGo T-SIM7600 board, next to the SIM7600G-H LTE modem. It copies the modem bytes unchanged in both
directions. The other end is the autopilot (ESP32-P4, [rmx-mower-autopilot](https://github.com/rmx-lt/rmx-mower-autopilot)). It
also sets the modem pins and the LED for the autopilot. The autopilot runs LTE, MQTT over TLS, NTRIP and OTA.
ESP-IDF v6.1.

The firmware is the built bridge: 12 components and `main/`, with host tests and board checks. It is verified
on the real wire to the autopilot board with a test program (2026-12-15), but not with the real autopilot firmware yet
([rmx-mower-autopilot#16](https://github.com/rmx-lt/rmx-mower-autopilot/issues/16)). The tag `gateway-full-final`
keeps the earlier full gateway (LTE, MQTT, OTA) as an example only.

- **Docs:** [Mower-Gateway](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Gateway) on the wiki and the
  [knowledge index](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Gateway-Knowledge) (board, modem,
  ESP-IDF, PPP). The bridge link is in
  [Mower-Protocol §14](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Protocol#14-bridge-link-uart).
  The design is in `.espstack/architecture/`. The pages live in this repo's `wiki/` folder. Rules:
  [Wiki-Policy](https://github.com/rmx-lt/blade-of-grass/blob/development/wiki/Wiki-Policy.md).
- **Work:** issues on the [Blade of Grass project](https://github.com/orgs/rmx-lt/projects/1).

## Build, test, flash (PowerShell)

PlatformIO is the main tool. `idf.py` is a fallback (wiki Mower-Gateway-Tools).

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio test -e native                  # host tests (test/)
& $pio run -e gateway -t upload        # build and flash on COM6
python -I -u tools\serial_log.py COM6 120
```

## Layout

```
.espstack/architecture/  brief (requirements), manifest, diagrams
main/               app_main: starts the controllers, then sends STARTED
components/
  features/         modem_bridge, modem_control, led (each: <feature>_api/ and impl/<component>/)
  core/             autopilot_link (framing, modem_channel, control_channel)
test/               host tests (Unity) of the pure logic: frame codec, control messages, flow thresholds
tools/              board_test (drivers and UART2 loopback on the board), bridge_mock (gateway with a fake
                    autopilot on the board), at_bridge (AT console firmware), at_session.py (AT script),
                    wire_test and wire_loopback (the real wire to the autopilot), ppp_smoke (PPP test), serial_log.py (read the log)
.github/workflows/  build (pio run -e gateway), host-tests (pio test -e native), espstack, wiki-check
```

## License

Code and documentation are licensed under [Apache-2.0](LICENSE).
