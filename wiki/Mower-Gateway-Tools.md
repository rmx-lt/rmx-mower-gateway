# Mower-Gateway-Tools: tools/

Diagnostic firmware and scripts for the LilyGo T-SIM7600. All were run on the real board.

`mqtt_cmd.ps1`, `mqtt_watch.ps1`, `provision_cert.ps1`, `cert_serial.py` and `release.ps1` serve the full gateway that is still in `main/`. The modem bridge has no MQTT, certificate or OTA, so the rewrite ([rmx-mower-gateway#133](https://github.com/rmx-lt/rmx-mower-gateway/issues/133)) removes them. The tag `gateway-full-final` keeps them for the autopilot port.

| Tool | What it does |
|---|---|
| [`at_bridge/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/tools/at_bridge) | ESP-IDF app: powers the modem with the board's pin sequence, then bridges USB console ⇄ modem UART (like LilyGo's ATdebug). |
| [`at_session.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/at_session.py) | Host script: resets the ESP, waits for `at_bridge`, sends AT commands, prints replies. |
| [`serial_log.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/serial_log.py) | Host script: resets the ESP and prints its log (`COM6 [seconds] [--until TEXT]`). |
| [`mqtt_cmd.ps1`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/mqtt_cmd.ps1) | Host script: sends a command to the gateway firmware (`mower/<device>/gateway/cmd`, `-Device`, default `mower-01`; login `app`) and prints the first ack from `…/gateway/cmd/ack`. Commands `ping`, `restart`, `ota`, `monitor_start`, `monitor_stop`; `-Id` fixes the command id and `-Repeat n` sends the same command again (the gateway answers with the same ack). `monitor_start -Count n` starts n streams `<Session>-1` to `-n`. Verified 2026-11-15. |
| [`mqtt_watch.ps1`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/mqtt_watch.ps1) | Host script: prints what the gateway publishes (`status`, `state`, `telemetry`, `monitor`, `metrics/#`, `cmd/ack`, plus `mower/status/server`) for `-Seconds` seconds, as login `app`. Shares the client id `app` with `mqtt_cmd.ps1`, so the two disconnect each other. Verified 2026-11-15. |
| [`provision_cert.ps1`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/provision_cert.ps1) + [`cert_serial.py`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/tools/cert_serial.py) | Host script (`-Name <device name>` is required: it is the CN of the first CSR, sent as `RMX-CSR <name>`; the board keeps no name). Resets the board, reads the CSR, runs `device-ca.ps1 sign` (blade-of-grass repo, wiki Device-CA; asks for the issuing passphrase; `-PassFile` is passed through for non-interactive signing; `-CaDir`, `-CaTool`) and sends the chain over the serial port; the firmware stores it under NVS `chain` and restarts. It does not erase the key or other keys: a firmware serial command writes one NVS key, whereas an NVS partition image would have to contain the key, which cannot be read back. `-Clear` removes the certificate again (the board then stops connecting). This is the only provisioning path: `provision_nvs.ps1` and the password login were removed (issue 43), verified 2026-11-11 by an OTA to 0.3.3 that kept key and chain. Verified 2026-11-10 with a throwaway CA: CSR (`openssl req -verify`: CN mower-01, prime256v1), chain stored, boot log `login: client certificate` (8884 not reachable yet, errno 113), `-Clear`, then the password login on 8883 passes the self-test. |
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

Since [#110](https://github.com/rmx-lt/rmx-mower-gateway/issues/110), a panic saves an ELF core dump to the `coredump` partition (128 KB at 0x820000), and the board restarts. On every boot the firmware logs
`W gateway: core dump of an earlier crash in flash: <n> bytes at 0x820000` while a dump is stored. The dump stays until the next crash overwrites it.
Read it over USB with the ELF of **the exact build that crashed** (keep `.pio/build/gateway/firmware.elf` of every image you flash):

```bash
IDF_PATH=C:/esp/v6.1/esp-idf C:/Espressif/tools/python/v6.1/venv/Scripts/python.exe -m esp_coredump   --chip esp32 --port COM6 info_corefile   --gdb C:/Espressif/tools/xtensa-esp-elf-gdb/17.1_20260402/xtensa-esp-elf-gdb/bin/xtensa-esp32-elf-gdb.exe   -s core.elf firmware.elf
```

- esp-coredump 1.17.2 (in the ESP-IDF 6.1 venv, not in PlatformIO's penv) refuses to run without `IDF_PATH` ("Please set up ESP-IDF").
- Verified 2026-11-20 with a test build whose `ping` wrote to NULL. Serial: `Guru Meditation Error ... StoreProhibited`, then `esp_core_dump_flash: Core dump has been saved to flash` (22848 bytes). esp-coredump printed the crashed task with `#0 cmd_ping ... main/remote_cmd.c:241`, `#1 handle`, `#2 cmd_task`, plus all the other threads.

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

PlatformIO is the main tool for building, flashing and releasing the gateway firmware (`main/`; owner's decision 2026-11-14,
issue 53). `idf.py` is a fallback for the same firmware (it writes `sdkconfig`, PlatformIO writes `sdkconfig.gateway`: two separate configs)
and the only build for `tools/ppp_smoke` and `tools/at_bridge`. Both builds read `sdkconfig.defaults` and `partitions.csv`.
No CI build: firmware is built on the PC only (owner's decision 2026-11-14).

```powershell
~\.platformio\penv\Scripts\pio.exe run -e gateway            # build (first build ~13 min, downloads ~1.5-2 GB)
~\.platformio\penv\Scripts\pio.exe run -e gateway -t upload  # flash on COM6
~\.platformio\penv\Scripts\pio.exe run -e gateway -t menuconfig  # interactive
tools\release.ps1 -BuildOnly    # release build: fresh CMake configure, version and signature checked, no upload
```

Verified on hardware 2026-11-08:
- Platform `espressif32 @ 7.1.0` (pinned) bundles ESP-IDF v6.1.0; the `pioarduino` fork is still on IDF 5.5. Managed components (esp_modem, mqtt, cjson) resolve from `main/idf_component.yml`; no `lib_deps`.
- PlatformIO writes `sdkconfig.gateway` (gitignored, like `.pio/`).
- PlatformIO does **not** sign the image. `sign_ota.py` (post-build hook) signs `firmware.bin` with `keys/ota_signing_key.pem`; check with `espsecure.py verify_signature --version 2 --keyfile keys/ota_signing_key.pem .pio/build/gateway/firmware.bin`.
- A changed `version.txt` is only picked up after a CMake reconfigure: delete `.pio/build/gateway/CMakeCache.txt`, then build.
- Flashing with `pio ... -t upload` keeps NVS (credentials); the CH9102 auto-reset works with the default settings (no `monitor_rts`/`monitor_dtr` override needed); `serial_log.py` also works as before.
- The PlatformIO-built image passed the PPP/MQTT self-test. An HTTPS OTA to a PlatformIO-built, signed 0.2.4 image succeeded before firmware download moved to MQTT (`ota_0` to `ota_1`, confirmed).
- 2026-11-10: `pio run -e probe` (now `-e gateway`) signed `firmware.bin` (729088 bytes; RAM 20752/327680, flash 706493/4194304). USB flash of 0.3.0 on COM6 passed the self-test. `0.3.1.bin` (same tree, version string only) was copied to the server firmware dir and installed by `tools\mqtt_cmd.ps1 ota -Version 0.3.1 -Size 729088`. See [Mower-Gateway-Plan at the tag gateway-full-final](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Plan.md).
- `tools/release.ps1` builds with PlatformIO (since issue 53): it deletes `.pio/build/gateway/CMakeCache.txt` so `version.txt` is read, checks that the image's app description carries that version and that `espsecure verify_signature` accepts it, then uploads `firmware.bin` as `<version>.bin`. Use PowerShell's `ssh`/`scp` (Git Bash's has no key).
