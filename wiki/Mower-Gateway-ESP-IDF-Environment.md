# Mower-Gateway-ESP-IDF-Environment: ESP-IDF environment on the dev PC

## Installed toolchain (verified 2026-10-19)

| | |
|---|---|
| ESP-IDF | **v6.1** at `C:\esp\v6.1\esp-idf` (installed with EIM, `eim_idf.json` in `C:\Espressif\tools`) |
| Tools | `C:\Espressif\tools` (xtensa-esp-elf, cmake 4.0.3, ninja, ccache, openocd) |
| Python venv | `C:\Espressif\tools\python\v6.1\venv\Scripts\python.exe` (has esptool 5.5.0, pyserial) |
| Activation (PowerShell) | `. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1` |
| Serial port | **COM6** = CH9102 (ESP32 console/flash) |
| Other repos | `C:\Repos\esp-protocols` (esp_modem source + examples), `C:\Repos\LilyGo-Modem-Series` |

The activation script sets `IDF_COMPONENT_LOCAL_STORAGE_URL=file://C:\Espressif\tools`
(a local mirror under `C:\Espressif\tools\components`, which has `espressif/mqtt 1.1.0`
and `espressif/cjson 1.7.19~2` but **not** `esp_modem`). The component manager still
falls back to the online registry: `espressif/esp_modem 2.1.0` downloaded fine.
Offline alternative: `override_path: "C:/Repos/esp-protocols/components/esp_modem"`.

### Build / flash with idf.py (PowerShell, fallback)

PlatformIO is the main tool for the gateway firmware (`pio run -e gateway`, see [Mower-Gateway-Tools](Mower-Gateway-Tools#platformio-build-the-main-tool)). `idf.py` builds the tools `board_test`, `bridge_mock`, `wire_test`, `wire_loopback`, `at_bridge` and `ppp_smoke`, and is a fallback for the gateway.

```powershell
. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1
cd <project>
idf.py set-target esp32        # once (creates sdkconfig from sdkconfig.defaults)
idf.py build
idf.py -p COM6 -b 921600 flash
idf.py -p COM6 monitor         # interactive; agents: use a pyserial script instead
```

Agents can't use the interactive monitor. Read the log with pyserial (opening the port
resets the ESP32 — see [Mower-Gateway-Tools](Mower-Gateway-Tools)). Pipe `idf.py` output to a file and read it;
`| Select-Object -Last N` buffers until the command ends.

Read-only chip check: `python -m esptool --port COM6 flash-id`.

## ESP-IDF v6 changes that matter here

- Drivers are split (`esp_driver_uart`, `esp_driver_gpio`, ...): list them in `PRIV_REQUIRES` of the component.
- **MQTT and cJSON are no longer in IDF.** The bridge needs neither. The tools `ppp_smoke` and the earlier full gateway add `espressif/mqtt` and `espressif/cjson` as managed components.
- Source: IDF v6.0 migration guide, protocols section
  (<https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32/migration-guides/release-6.x/6.0/protocols.html>).

## sdkconfig.defaults for the bridge

The gateway's `sdkconfig.defaults` (both PlatformIO and `idf.py` read it):

```
CONFIG_IDF_TARGET="esp32"
CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y
CONFIG_ESPTOOLPY_FLASHMODE_QIO=y        # verified: bootloader enables QIO, 80 MHz
CONFIG_ESPTOOLPY_FLASHFREQ_80M=y
CONFIG_SPIRAM=y                          # 8 MB found, 4 MB mapped into the heap
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=y
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
CONFIG_PARTITION_TABLE_CUSTOM=y          # partitions.csv
CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH=y    # a crash leaves an ELF core dump (see Mower-Gateway-Tools)
CONFIG_ESP_TASK_WDT_PANIC=y              # a stopped task restarts the gateway (NF-REQ-001)
CONFIG_FREERTOS_HZ=1000                  # 1 ms ticks: short timeouts are not rounded to none (NF-REQ-003)
```

Notes:
- [`partitions.csv`](https://github.com/rmx-lt/rmx-mower-gateway/blob/development/partitions.csv): NVS 24 KB, phy_init, one 4 MB factory app (no OTA slots) and a 128 KB `coredump` partition at 0x410000. The gateway holds no credential, so NVS holds only what ESP-IDF itself keeps. A partition table change needs a USB flash (`pio run -e gateway -t upload`).
- The earlier full gateway had two 4 MB OTA slots, and its table is at the tag `gateway-full-final`.
- PSRAM: "Virtual address not enough for PSRAM, map as much as we can. 4MB is mapped" is
  normal on ESP32.
- UART0 (GPIO1/3) is the console. UART1 is the modem. UART2 is the bridge link.

### Settings of the tools only

The tool `tools/ppp_smoke` has its own `sdkconfig.defaults` with PPP, C++ exceptions and the full TLS certificate bundle. Its image is 808 KB (`idf.py size`), and it had about 4.4 MB free heap after PPP, HTTPS and MQTTS. The bridge has none of these settings. The earlier full gateway turned on `CONFIG_MBEDTLS_HAVE_TIME_DATE` (issue 18, 2026-11-19; see [Mower-Gateway-Plan at the tag gateway-full-final](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Plan.md), "Certificate dates").
