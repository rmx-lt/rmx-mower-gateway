# Mower-Gateway-Tools: tools/

Firmware checks and scripts for the LilyGo T-SIM7600 modem bridge. All were run on the real board. `at_bridge`, `at_session.py` and `ppp_smoke` are older diagnostic tools: they do not test the bridge firmware.

The full gateway's tools (`mqtt_cmd.ps1`, `mqtt_watch.ps1`, `provision_cert.ps1`, `cert_serial.py`, `release.ps1`, `sign_ota.py`) were removed in [rmx-mower-gateway#139](https://github.com/rmx-lt/rmx-mower-gateway/issues/139). The modem bridge has no MQTT, certificate or OTA. The tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/tree/gateway-full-final/tools) keeps them for the autopilot port.

| Tool | What it does |
|---|---|
| [`at_bridge/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/at_bridge) | ESP-IDF app: powers the modem with the board's pin sequence, then bridges USB console ⇄ modem UART (like LilyGo's ATdebug). |
| [`at_session.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/at_session.py) | Host script: resets the ESP, waits for `at_bridge`, sends AT commands, prints replies. |
| [`board_test/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/board_test) | ESP-IDF app: builds the components without `main/` and tests the drivers and the bridge link on the board (see "Board test"). |
| [`bridge_mock/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/bridge_mock) | ESP-IDF app: the real gateway firmware with a fake `framing` and a task that plays the autopilot (see "Board check with a mocked autopilot"). |
| [`wire_test/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/wire_test) | ESP-IDF app for the ESP32-P4: plays the autopilot on the real wire to the gateway (see "Wire test"). |
| [`wire_loopback/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/wire_loopback) | ESP-IDF app: the real gateway firmware with the modem UART in loopback, for the rate and delay checks of `wire_test`. |
| [`serial_log.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/serial_log.py) | Host script: resets the ESP and prints its log (`COM6 [seconds] [--until TEXT]`). It needs pyserial: PlatformIO's Python has it (`~\.platformio\penv\Scripts\python.exe -I -u tools\serial_log.py COM6 70`, verified 2026-12-07). |
| [`ppp_smoke/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/ppp_smoke) | ESP-IDF app: esp_modem PPP → HTTPS GET `app.rmx.lt/health` → MQTTS to `mqtt.rmx.lt:8883` with a fake login (expects CONNACK 5). The reference for the PPP code that now runs on the autopilot, not part of the bridge. |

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
`~pwr` (500 ms PWRKEY pulse: turns an off modem on, does nothing to a running one, verified 2026-12-07), `~pwroff` (3 s: turns it off), `~flight0`/`~flight1`, `~dtr0`/`~dtr1`
(DTR LOW/HIGH; with `AT+CSCLK=1`, HIGH lets the modem sleep — verified 2026-11-20), `~baud N`.

## Reading a core dump

`sdkconfig.defaults` turns on `CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH` ([#110](https://github.com/rmx-lt/rmx-mower-gateway/issues/110)): a panic saves an ELF core dump to the `coredump` partition (128 KB, at 0x410000), and the board restarts. The bridge firmware prints no log line about a stored dump. The dump stays until the next crash overwrites it. The reading steps below were verified with the earlier full gateway (partition at 0x820000 then), not with the bridge firmware.
Read it over USB with the ELF of **the exact build that crashed** (keep `.pio/build/gateway/firmware.elf` of every image you flash):

```bash
IDF_PATH=C:/esp/v6.1/esp-idf C:/Espressif/tools/python/v6.1/venv/Scripts/python.exe -m esp_coredump   --chip esp32 --port COM6 info_corefile   --gdb C:/Espressif/tools/xtensa-esp-elf-gdb/17.1_20260402/xtensa-esp-elf-gdb/bin/xtensa-esp32-elf-gdb.exe   -s core.elf firmware.elf
```

- esp-coredump 1.17.2 (in the ESP-IDF 6.1 venv, not in PlatformIO's penv) refuses to run without `IDF_PATH` ("Please set up ESP-IDF").
- Verified 2026-11-20 on the earlier full gateway (tag `gateway-full-final`), with a test build whose `ping` wrote to NULL. Serial: `Guru Meditation Error ... StoreProhibited`, then `esp_core_dump_flash: Core dump has been saved to flash` (22848 bytes). esp-coredump printed the crashed task with `#0 cmd_ping ... main/remote_cmd.c:241`, `#1 handle`, `#2 cmd_task`, plus all the other threads.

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

PlatformIO is the main tool for building and flashing the gateway firmware (`main/` and the components; owner's decision 2026-11-14). `idf.py` is a fallback for the same firmware (it writes `sdkconfig`, PlatformIO writes `sdkconfig.gateway`: two separate configs)
and the only build for `tools/ppp_smoke` and `tools/at_bridge`. Both builds read `sdkconfig.defaults` and `partitions.csv`.
The CI workflow `build.yml` runs `pio run -e gateway` on every PR and on each push to `development` (since rmx-mower-gateway#138). It caches `~/.platformio`. The other CI jobs: `host-tests` (`pio test -e native`), `espstack` (brief, manifest, records, diagrams, hub links and `check_architecture.py`) and `wiki-check`. The jobs `build`, `host-tests` and `espstack` do not run `tools/board_test`, `tools/bridge_mock` or `tools/wire_test`: they need the board.

```powershell
~\.platformio\penv\Scripts\pio.exe run -e gateway            # build (first build ~13 min, downloads ~1.5-2 GB)
~\.platformio\penv\Scripts\pio.exe run -e gateway -t upload  # flash on COM6
~\.platformio\penv\Scripts\pio.exe run -e gateway -t menuconfig  # interactive
```

Verified on hardware 2026-11-08, with the earlier full gateway (the PlatformIO setup is the same for the bridge):
- Platform `espressif32 @ 7.1.0` (pinned) bundles ESP-IDF v6.1.0; the `pioarduino` fork is still on IDF 5.5. Managed components resolve from `main/idf_component.yml`; no `lib_deps`.
- PlatformIO writes `sdkconfig.gateway` (gitignored, like `.pio/`).
- ESP-IDF's own app version (`esp_app_desc`, in the boot log) picks up a changed `version.txt` only after a CMake reconfigure: delete `.pio/build/gateway/CMakeCache.txt`, then build. The VERSION message is not affected (see "Firmware version").
- Flashing with `pio ... -t upload` keeps NVS; the CH9102 auto-reset works with the default settings (no `monitor_rts`/`monitor_dtr` override needed); `serial_log.py` also works as before.
- The full gateway's OTA, signing (`sign_ota.py`) and release (`release.ps1`) steps are at the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Tools.md).

## Firmware version

`tools/firmware_version.py` writes the text of the VERSION message ([Mower-Protocol §14.3](Mower-Protocol#143-control-channel)), for example `rmx-mower-gateway,1.0.0,14d02ee`, into `<build folder>/firmware_version/firmware_version.h`. `control_channel` includes that header.

- The version comes from `version.txt`. The commit comes from `git describe --always --dirty`. A build without git sends `unknown`. A file that git does not track does not make a build `-dirty`.
- The script runs on every build and writes the header only when the text changes. CMake's configure step is not enough: a new commit does not start it again.
- PlatformIO does not run the custom targets of CMake. So `platformio.ini` runs the script as `extra_scripts`, and `idf.py` runs it as a target in the `CMakeLists.txt` of `control_channel`. The board tools get it the same way.
- The build stops if the text breaks the rules of §14.3, for example a comma in `version.txt`.

## Host tests

Verified 2026-12-07 on Windows (MinGW gcc 15 on PATH) and in CI (`host-tests.yml`).
- `pio test -e native` builds the pure files (no ESP-IDF header) with a PC compiler and runs the Unity tests in `test/`. Each test file includes the `.c` file it tests by path, so the environment needs no source filter. The native platform needs a C compiler on PATH (`C:\mingw64\bin` here).
- The glue code (the files with ESP-IDF calls) is checked by the real firmware build in CI (`build.yml`). The stub check `test/check_glue.sh` was removed in rmx-mower-gateway#138.

## Board test

`tools/board_test` builds the repo's components with the espstack glob and no `main/` (`idf.py` only: `cd tools\board_test; idf.py set-target esp32; idf.py build; idf.py -p COM6 -b 921600 flash`). It prints `board_test: PASS (0 failed)` or `FAIL`, and never prints modem bytes (NF-REQ-004). Verified on the board 2026-12-07 (rmx-mower-gateway#137):

- Safe state at start: PWRKEY low, FLIGHT high, DTR low. STATUS (GPIO34) reads high while the modem is on, and the modem stays on across an ESP32 reset (the auto-reset of the serial port).
- If STATUS is low at start, the test pulses PWRKEY 500 ms once and waits for STATUS. The gateway firmware never does this.
- A write of 20 ms to PWRKEY, and short writes to FLIGHT and DTR, read back at the pad (the pins are `GPIO_MODE_INPUT_OUTPUT`) and leave STATUS high.
- UART2 (`framing`) runs in the UART's internal loopback (`uart_set_loop_back`), so the frames the gateway sends come back through its own RX task, without a second serial port. 600 bytes through `autopilot_link_data_out_send` come back in order, split in three frames. Modem bytes read from UART1 (`AT`) go out as modem frames and come back unchanged. Of 8 modem frames and then 1 control frame queued together, the control frame arrives second, not last.
- `framing_rx` and `framing_tx` (3072-byte stacks) use about 850 and 1200 bytes. Both are on the task watchdog.
- Before the modem UART checks, the test sends `AT` until the modem answers `OK`, 30 s at most. STATUS high does not mean that the modem answers ([power on and off](https://github.com/jRmx0/esp-knowledge/blob/main/chips/sim7600.md#power-on-and-off-verified-on-hardware-2026-12-07)). Verified on the board 2026-12-15 with the modem on, off, and still booting at the reset ([rmx-mower-gateway#178](https://github.com/rmx-lt/rmx-mower-gateway/issues/178)).

### Double-call checks

Each `init` and `open` of the firmware is called twice by a board tool, and the second call must return `ESP_OK` and change nothing (RULE-022 and RULE-012 of espstack). No host test can cover them, because they need ESP-IDF. CI does not run them. Run both tools after a change to an `init` or `open`. Verified on the board 2026-12-15 ([rmx-mower-gateway#179](https://github.com/rmx-lt/rmx-mower-gateway/issues/179)): all pass, and each check failed when its function was broken on purpose.

| Tool | Functions | What the second call must not change |
|---|---|---|
| `board_test` | `modem_operation_driver_open`, `led_driver_open` | DTR high and the LED on, read at the pads |
| `board_test` | `autopilot_link_init`, `modem_data_driver_open`, `autopilot_link_data_out_init` | the UART works afterwards |
| `board_test` | `autopilot_link_data_in_init` | the receiver |
| `board_test` | `autopilot_link_flow_init`, `autopilot_link_led_init`, `autopilot_link_modem_init`, `autopilot_link_status_init` | the handlers and the STATUS levels |
| `board_test` | `flow_control_init` | the pause: one PAUSE, then RESUME |
| `board_test` | `to_autopilot_buffer_start` | the number of tasks |
| `bridge_mock` | `modem_control_init`, `modem_bridge_init`, `led_init` | the number of tasks, and the pins with DTR high and the LED on |

Not covered: a second `autopilot_link_*_init` of `control_channel` while another task holds its lock. The test passes without the `s.lock == NULL` guard, because no task holds the lock at that moment.

## Board check with a mocked autopilot

`tools/bridge_mock` checks the gateway above `framing` on the board, without a second chip or a USB-UART adapter ([rmx-mower-gateway#140](https://github.com/rmx-lt/rmx-mower-gateway/issues/140)). It builds the real components and the real `main/main.c`, whose `app_main` is renamed `gateway_app_main` by a compile definition. Only the component `framing` is a fake: `tools/bridge_mock/components/framing` has the real header `framing.h` and puts each frame in a queue (8 frames per channel), with no UART. The real `framing` is left out of the component search. The task `autopilot_mock` (priority 12, as `framing_rx`) plays the autopilot: it hands control and modem payloads to the receivers the components registered, and reads every frame they pass to `framing_write`. The modem on UART1 is real.

Build and run it with `idf.py` (PowerShell, ESP-IDF v6.1 profile loaded):

```powershell
cd tools\bridge_mock
idf.py set-target esp32   # first time only
idf.py build
idf.py -p COM6 -b 921600 flash
cd ..\..
~\.platformio\penv\Scripts\python.exe -I -u tools\serial_log.py COM6 240 --until "failed)"
```

It prints `bridge_mock: PASS (0 failed)` or `FAIL`, in about 75 s. The modem must be on at the start, or the first STATUS check fails. The check turns the modem on, so a second run passes. It logs no modem byte except the `Model:` and `Revision:` lines of `ATI` (NF-REQ-004). It powers the modem off and on again. Afterwards, flash the gateway firmware again (`pio run -e gateway -t upload`).

Verified on hardware 2026-12-07 (PASS, 0 failed), and again 2026-12-22 with the VERSION_GET check (rmx-mower-gateway#191):

- STARTED is the first control frame after the start.
- STATUS_GET is answered by STATUS `0x05`: the modem is on (bit 0), FLIGHT high, the rest low.
- PIN_SET of FLIGHT and DTR, and LED_SET, are each answered by STATUS with the new level, and the pads read the same level. FLIGHT and DTR end in the safe state.
- PWRKEY_PULSE 500 ms: PWRKEY is high for 499 to 500 ms at the pad (polled every 1 ms). STATUS comes 0 ms after the fall. A PIN_SET PWRKEY low and a second PWRKEY_PULSE sent 100 ms into the pulse are dropped: the pad stays high for the full time, and no second pulse follows. During a pulse, the only control frame is a STATUS for a change of the STATUS input.
- The 500 ms pulse does not turn a running modem off (see [Mower-Gateway-SIM7600](Mower-Gateway-SIM7600)). The check then sends a PWRKEY_PULSE of 3000 ms (high for 3000 ms): STATUS bit 0 goes low about 20 s later. A PWRKEY_PULSE of 500 ms turns the modem on again: STATUS bit 0 goes high 70 ms after PWRKEY rose, and the modem answers `AT` 19 s later.
- `AT` sent as a modem frame comes back as `AT\r\r\nOK\r\n` exactly. `ATI` comes back with echo, `Model: SIMCOM_SIM7600G-H`, `Revision: SIM7600G_V2.0.2`, and `OK`.
- Flow control: the mock writes a file of 12400 bytes to the modem with `AT+CFTRANRX`, one frame of 251 bytes every 3 ms (about 84 KB/s, near the link's 92 KB/s). PAUSE comes after 9287 to 9538 bytes. The mock then sends 1024 more bytes, the most §14.4 allows, and stops. RESUME follows, and all 12400 bytes go through in 1.1 s. The modem answers `OK`, and the file read back with `AT+CFTRANTX` is the same 12400 bytes. `to_modem` logs no lost byte. The check deletes the file.
- Bad control messages are dropped, with no STATUS and no pin change: unknown types (`0x00`, `0x09`, which is VERSION_GET since rmx-mower-gateway#191, and `0xff`), wrong lengths (STATUS_GET, PIN_SET, PWRKEY_PULSE, LED_SET), values out of range (PIN_SET pin 0 and 4, level 2, PWRKEY_PULSE 0 and 5001 ms, LED_SET 2), and the messages of the other direction (STARTED, STATUS, PAUSE, RESUME). STATUS_GET and LED_SET work afterwards.

Back-to-back `AT` lines do not work for a flow test: at the full rate the modem answered only 97 of 400 lines, because it drops a line that arrives while it still runs the line before. The gateway lost no byte in that run either. So the check uses a raw transfer.

What the mock does not cover:

- The real `framing` and UART2: the wire (GPIO23 and GPIO19 at 921600 baud), COBS, the CRC and the drop of damaged frames on the board, and control frames ahead of modem frames. The board test (`tools/board_test`, UART2 in its internal loopback) and the host tests of `frame_codec` cover these in part. The real wire is checked by `tools/wire_test` (see "Wire test").
- The rate in both directions (NF-REQ-002) and the delay (NF-REQ-003). The mock's queue has no wire time, and the mock reads the modem frames only between its own steps.
- PAUSE that travels on a wire: the mock sees PAUSE as soon as `framing_write` returns, and then sends 1024 bytes to stand for the delay.
- The task watchdog of `framing_rx` and `framing_tx`: the fake has no tasks.

## Wire test

Verified on hardware 2026-12-15 ([rmx-mower-gateway#150](https://github.com/rmx-lt/rmx-mower-gateway/issues/150)). The results are at the end of this section. The test stands in for the autopilot: the real autopilot firmware is not checked yet ([rmx-mower-autopilot#16](https://github.com/rmx-lt/rmx-mower-autopilot/issues/16)).

`tools/wire_test` runs on the autopilot board (ESP32-P4, chip revision v1.3) and plays the autopilot over the real wire: P4 GPIO32 to gateway GPIO19, gateway GPIO23 to P4 GPIO33, and a common ground. It compiles the gateway's own `frame_codec.c`. It finds out by itself which image the gateway runs, prints it as `mode:`, and runs the checks of that mode:

| Gateway image | Mode | Checks |
|---|---|---|
| The gateway firmware | `modem` | STARTED, STATUS_GET, VERSION_GET, PIN_SET, LED_SET, damaged frames, PWRKEY_PULSE if the modem is off, flow control with a file of 12400 bytes |
| `tools/wire_loopback` | `loopback` | STARTED, STATUS_GET, VERSION_GET, rate (NF-REQ-002), delay (NF-REQ-003) |

`tools/wire_loopback` is the real components and the real `main/main.c`. After the start it detaches GPIO27 from the modem and puts the modem UART in its internal loopback. It never pulses PWRKEY.

Build and flash (PowerShell, ESP-IDF v6.1 profile loaded):

```powershell
cd tools\wire_test
idf.py set-target esp32p4   # first time only
idf.py build
idf.py -p COM8 flash
cd ..\wire_loopback
idf.py set-target esp32     # first time only
idf.py build
cd ..\..
```

Run it once for each gateway image:

1. Flash the gateway with `~\.platformio\penv\Scripts\pio.exe run -e gateway -t upload` (modem mode), or with `idf.py -p COM6 -b 921600 flash` in `tools\wire_loopback` (loopback mode).
2. Start the test in a first terminal. It resets the P4:
   `~\.platformio\penv\Scripts\python.exe -I -u tools\serial_log.py COM8 300 --until "failed)"`
3. When it prints `RESET THE GATEWAY NOW`, run this in a second terminal within 60 s. It resets the gateway and shows its log:
   `~\.platformio\penv\Scripts\python.exe -I -u tools\serial_log.py COM6 240`

The test prints on both USB ports of the P4 board: the CH340 port (UART0) and the USB port of the chip itself. Use the COM port that is plugged in.

The P4 normally runs the autopilot firmware. Before you flash `wire_test`, save its whole flash with `esptool read-flash 0 0x1000000 <file>`, and write it back afterwards. The file holds the Wi-Fi password and a private key: keep it outside every repo and delete it after use.

The test prints `wire_test: PASS (0 failed)` or `FAIL`, and never prints modem bytes (NF-REQ-004). After the loopback mode, flash the gateway firmware again.

How it measures:

- Rate: for 33 s the P4 sends a frame of 64 known bytes every 5560 us, which is 11510 bytes/s or 99.9 % of 115200 baud. The same bytes come back at the same time, with a STATUS_GET after every 16th frame. Every byte is compared with the byte sent. The rate of each direction must be at least 99 %. The test stays just below 100 % because the crystals of the two boards differ: above the gateway's own rate, bytes would pile up in it.
- Delay: for each byte, the time at which it arrives at the P4, minus the calculated time at which a gateway without delay would have had it off the modem UART, minus the wire time of the frame that brings it back. The calculated time is the end of the frame on the link (10.85 us per byte), then 86.8 us for each byte on the modem UART. The test prints minimum, average, p99 and maximum, for 500 single bytes at idle and for every byte of the rate check.
- The delay covers both directions together, because the loopback cannot separate them. It also holds the P4's own time to send and to read. So a maximum below 5 ms proves NF-REQ-003, and a maximum of 10 ms or more shows that it fails. A maximum between the two does not decide it.

### Results, 2026-12-15

Loopback mode, delay of both directions together in us. In every run, 384000 bytes went out and came back at 11510 bytes/s each way, with no byte lost or changed, 375 of 375 STATUS_GET answered and no damaged frame.

| Gateway | Idle average / max | Load average / p99 / max | Result |
|---|---|---|---|
| Before the fix (`13ddea6`) | 1228 / 1283 | 5742 / 10860 / 11067 | FAIL |
| After the fix (`14d02ee`), run 1 | 1221 / 1274 | 1180 / 1900 / 1971 | PASS |
| After the fix, run 2 | 1224 / 1277 | 1179 / 1900 / 1961 | PASS |
| After the fix, run 3 | 1222 / 1273 | 1181 / 1900 / 1973 | PASS |

The cause was the receive threshold of the modem UART. With ESP-IDF's default of 120 bytes, the first byte of a batch waited 10.3 ms for the last in a steady stream. `modem_data_driver` now sets it to 16 bytes, which is 1.4 ms. So NF-REQ-002 and NF-REQ-003 hold.

Modem mode: PASS, once before and twice after the fix.

- STARTED arrives after a gateway reset. STATUS_GET, PIN_SET of FLIGHT and DTR, and LED_SET are each answered by the right STATUS.
- The six bad frames get no answer and move no pin, and a STATUS_GET right after each one works. The gateway log counts five dropped frames. The sixth has an unknown message type in a good frame, so the control channel drops it without a log line.
- PWRKEY_PULSE of 500 ms turns the modem on, and it answers `AT` 20 s later. Only the run before the fix did this: in the runs after it, the modem was already on.
- Flow control at the full link speed: PAUSE comes after 9287 to 9538 bytes. The P4 sends 1024 bytes more and stops, and RESUME follows. The file of 12400 bytes reads back unchanged.

### Results, 2026-12-22

Modem mode, gateway firmware `46c716c` ([rmx-mower-gateway#191](https://github.com/rmx-lt/rmx-mower-gateway/issues/191)): PASS (0 failed). The P4 asked VERSION_GET and read `rmx-mower-gateway,1.0.0,46c716c`, the commit of the flashed build. One question gave one answer. The unknown type of the bad frames is now `0x7f`. The other checks gave the same results as on 2026-12-15. The loopback mode did not run again.
