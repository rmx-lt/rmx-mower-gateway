# rmx-mower-gateway

Part of **Blade of Grass** (open-source robotic mower). Firmware for the modem bridge of the rmx-mower: the
ESP32 on a LilyGo T-SIM7600 board, next to the SIM7600G-H LTE modem. It copies the modem bytes unchanged in both
directions. The other end is the autopilot (ESP32-P4, [rmx-mower-autopilot](https://github.com/rmx-lt/rmx-mower-autopilot)). It
also sets the modem pins and the LED for the autopilot. The autopilot runs LTE, MQTT over TLS, NTRIP and OTA.
ESP-IDF v6.1.

The firmware in `main/` is still the full gateway (LTE, MQTT, OTA). The rewrite is
[rmx-mower-gateway#133](https://github.com/rmx-lt/rmx-mower-gateway/issues/133). The tag `gateway-full-final`
keeps the full gateway for reference.

- **Docs:** [Mower-Gateway](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Gateway) on the wiki and the
  [knowledge index](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Gateway-Knowledge) (board, modem,
  ESP-IDF, PPP). The bridge link is in
  [Mower-Protocol §14](https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Protocol#14-bridge-link-uart).
  The design is in `.esp-architecture/`. The pages live in this repo's `wiki/` folder. Rules:
  [Wiki-Policy](https://github.com/rmx-lt/blade-of-grass/blob/development/wiki/Wiki-Policy.md).
- **Work:** issues on the [Blade of Grass project](https://github.com/orgs/rmx-lt/projects/1).

## Build, test, flash (PowerShell)

PlatformIO is the main tool. `idf.py` is a fallback (wiki Mower-Gateway-Tools).

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio test -e native                  # host tests of components/rmx_codec
& $pio run -e gateway -t upload        # build and flash on COM6
python -I -u tools\serial_log.py COM6 120 --until STARTUP
```

## Layout

```
.esp-architecture/  brief (requirements), manifest, diagrams, design decisions
main/               the firmware (full gateway until #133)
components/         rmx_codec: pure C codecs with host tests in test/
tools/              at_bridge (AT console firmware), at_session.py (AT script), ppp_smoke (PPP test),
                    serial_log.py (read the log)
```

## License

Code and documentation are licensed under [Apache-2.0](LICENSE).
