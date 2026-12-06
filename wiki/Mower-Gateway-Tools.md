# Mower-Gateway-Tools: tools/

Diagnostic firmware and scripts for the LilyGo T-SIM7600. All were run on the real board.

The full gateway's tools (`mqtt_cmd.ps1`, `mqtt_watch.ps1`, `provision_cert.ps1`, `cert_serial.py`, `release.ps1`, `sign_ota.py`) were removed in [rmx-mower-gateway#139](https://github.com/rmx-lt/rmx-mower-gateway/issues/139). The modem bridge has no MQTT, certificate or OTA. The tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/tree/gateway-full-final/tools) keeps them for the autopilot port.

| Tool | What it does |
|---|---|
| [`at_bridge/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/at_bridge) | ESP-IDF app: powers the modem with the board's pin sequence, then bridges USB console ⇄ modem UART (like LilyGo's ATdebug). |
| [`at_session.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/at_session.py) | Host script: resets the ESP, waits for `at_bridge`, sends AT commands, prints replies. |
| [`board_test/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/board_test) | ESP-IDF app: builds the components without `main/` and tests the drivers and the bridge link on the board (see "Board test"). |
| [`serial_log.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/serial_log.py) | Host script: resets the ESP and prints its log (`COM6 [seconds] [--until TEXT]`). It needs pyserial: PlatformIO's Python has it (`~\.platformio\penv\Scripts\python.exe -I -u tools\serial_log.py COM6 70`, verified 2026-12-07). |
| [`ppp_smoke/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/ppp_smoke) | ESP-IDF app: esp_modem PPP → HTTPS GET `app.rmx.lt/health` → MQTTS to `mqtt.rmx.lt:8883` with a fake login (expects CONNACK 5). The reference for the gateway firmware. |

## Build and flash (PowerShell)

```powershell
. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1
cd tools\at_bridge          # or tools\ppp_smoke
idf.py set-target esp32     # first time only
idf.py build
idf.py -p COM6 -b 921600 flash
```

Only one app is on the board at a time; flashing one replaces the other.

## AT sessions (with at_bridge flashed)

```powershell
$py = "C:\Espressif\tools\python\v6.1\venv\Scripts\python.exe"
& $py -I -u tools\at_session.py COM6 "AT+CSQ" "AT+CPSI?" "AT+COPS?"
& $py -I -u tools\at_session.py COM6 --file cmds.txt
& $py -I -u tools\at_session.py COM6 --listen 30
```

Command prefixes: `wait=<ms>:` (timeout), `expect=<text>|` (wait for a URC such as
`+CCHOPEN:` instead of `OK`), `raw:` (send bytes without CR; `\r\n` escapes),
`rawfile:<path>` (send a file, e.g. a PEM after `AT+CCERTDOWN`). Example file for a
verified TLS test: see [Mower-Gateway-SIM7600](Mower-Gateway-SIM7600).

Bridge commands (type a line starting with `~`): `~status` (STATUS/RING/FLIGHT/DTR levels),
`~pwr` (500 ms PWRKEY pulse — toggles power!), `~pwroff` (3 s), `~flight0`/`~flight1`, `~dtr0`/`~dtr1`
(DTR LOW/HIGH; with `AT+CSCLK=1`, HIGH lets the modem sleep — verified 2026-11-20), `~baud N`.

## Reading a core dump

Since [#110](https://github.com/rmx-lt/rmx-mower-gateway/issues/110), a panic saves an ELF core dump to the `coredump` partition (128 KB, at 0x410000 since #139; the full gateway had it at 0x820000), and the board restarts. The full gateway logged
`W gateway: core dump of an earlier crash in flash: <n> bytes at 0x820000` at boot while a dump was stored. The dump stays until the next crash overwrites it.
Read it over USB with the ELF of **the exact build that crashed** (keep `.pio/build/gateway/firmware.elf` of every image you flash):

```bash
IDF_PATH=C:/esp/v6.1/esp-idf C:/Espressif/tools/python/v6.1/venv/Scripts/python.exe -m esp_coredump   --chip esp32 --port COM6 info_corefile   --gdb C:/Espressif/tools/xtensa-esp-elf-gdb/17.1_20260402/xtensa-esp-elf-gdb/bin/xtensa-esp32-elf-gdb.exe   -s core.elf firmware.elf
```

- esp-coredump 1.17.2 (in the ESP-IDF 6.1 venv, not in PlatformIO's penv) refuses to run without `IDF_PATH` ("Please set up ESP-IDF").
- Verified 2026-11-20 on the full gateway, with a test build whose `ping` wrote to NULL. Serial: `Guru Meditation Error ... StoreProhibited`, then `esp_core_dump_flash: Core dump has been saved to flash` (22848 bytes). esp-coredump printed the crashed task with `#0 cmd_ping ... main/remote_cmd.c:241`, `#1 handle`, `#2 cmd_task`, plus all the other threads.

## Reading the ESP log without `idf.py monitor`

Opening COM6 with pyserial toggles DTR/RTS and **resets the ESP32** (auto-reset circuit).
The modem is not reset. Minimal reader:

```python
import serial, time
s = serial.Serial("COM6", 115200, timeout=0.2)
s.dtr = False; s.rts = True; time.sleep(0.1); s.rts = False   # clean reset
t = time.time()
while time.time() - t < 60:
    print(s.read(4096).decode("utf-8", "replace"), end="")
```

## PlatformIO build (the main tool)

PlatformIO is the main tool for building and flashing the gateway firmware (`main/` and the components; owner's decision 2026-11-14,
issue 53). `idf.py` is a fallback for the same firmware (it writes `sdkconfig`, PlatformIO writes `sdkconfig.gateway`: two separate configs)
and the only build for `tools/ppp_smoke` and `tools/at_bridge`. Both builds read `sdkconfig.defaults` and `partitions.csv`.
The CI workflow `build.yml` runs `pio run -e gateway` on every PR and on each push to `development` (since rmx-mower-gateway#138; it replaces the PC-only decision of 2026-11-14). It caches `~/.platformio`.

```powershell
~\.platformio\penv\Scripts\pio.exe run -e gateway            # build (first build ~13 min, downloads ~1.5-2 GB)
~\.platformio\penv\Scripts\pio.exe run -e gateway -t upload  # flash on COM6
~\.platformio\penv\Scripts\pio.exe run -e gateway -t menuconfig  # interactive
```

Verified on hardware 2026-11-08, with the full gateway:
- Platform `espressif32 @ 7.1.0` (pinned) bundles ESP-IDF v6.1.0; the `pioarduino` fork is still on IDF 5.5. Managed components resolve from `main/idf_component.yml`; no `lib_deps`.
- PlatformIO writes `sdkconfig.gateway` (gitignored, like `.pio/`).
- A changed `version.txt` is only picked up after a CMake reconfigure: delete `.pio/build/gateway/CMakeCache.txt`, then build.
- Flashing with `pio ... -t upload` keeps NVS; the CH9102 auto-reset works with the default settings (no `monitor_rts`/`monitor_dtr` override needed); `serial_log.py` also works as before.
- The full gateway's OTA, signing (`sign_ota.py`) and release (`release.ps1`) steps are at the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Tools.md).

## Host tests

Verified 2026-12-07 on Windows (MinGW gcc 15 on PATH) and in CI (`host-tests.yml`).
- `pio test -e native` builds the pure files of DEC-008 with a PC compiler and runs the Unity tests in `test/`. Each test file includes the `.c` file it tests by path, so the environment needs no source filter. The native platform needs a C compiler on PATH (`C:\mingw64\bin` here).
- The glue code (the files with ESP-IDF calls) is checked by the real firmware build in CI (`build.yml`). The stub check `test/check_glue.sh` was removed in rmx-mower-gateway#138.

## Board test

`tools/board_test` builds the repo's components with the esp-architecture glob and no `main/` (`idf.py` only: `cd toolsoard_test; idf.py set-target esp32; idf.py build; idf.py -p COM6 -b 921600 flash`). It prints `board_test: PASS (0 failed)` or `FAIL`, and never prints modem bytes (NF-REQ-004). Verified on the board 2026-12-07 (rmx-mower-gateway#137):

- Safe state at start: PWRKEY low, FLIGHT high, DTR low. STATUS (GPIO34) reads high while the modem is on, and the modem stays on across an ESP32 reset (the auto-reset of the serial port).
- If STATUS is low at start, the test pulses PWRKEY 500 ms once and waits for STATUS. The gateway firmware never does this.
- A write of 20 ms to PWRKEY, and short writes to FLIGHT and DTR, read back at the pad (the pins are `GPIO_MODE_INPUT_OUTPUT`) and leave STATUS high.
- UART2 (`framing`) runs in the UART's internal loopback (`uart_set_loop_back`), so the frames the gateway sends come back through its own RX task, without a second serial port. 600 bytes through `autopilot_link_data_out_send` come back in order, split in three frames. Modem bytes read from UART1 (`AT`) go out as modem frames and come back unchanged. Of 8 modem frames and then 1 control frame queued together, the control frame arrives second, not last.
- `framing_rx` and `framing_tx` (3072-byte stacks) use about 850 and 1200 bytes. Both are on the task watchdog.
- The modem needs 10 to 15 s after a power-on before it answers `AT`.
