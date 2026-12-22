# rmx-mower-gateway — notes for agents

Project-wide agent rules live in the meta repo's [CLAUDE.md](https://github.com/rmx-lt/blade-of-grass/blob/development/CLAUDE.md); read it first. This file only adds what is specific to this repo.

Goal: ESP-IDF firmware on a LilyGo T-SIM7600 (ESP32 + SIM7600G-H) that is a thin modem bridge. It copies the
modem bytes unchanged between the SIM7600 and the autopilot (ESP32-P4), and sets the modem pins and the LED for the
autopilot, over one UART with two channels (wiki Mower-Protocol §14). It holds no secrets and has no LTE, MQTT, TLS,
NTRIP or OTA logic: the autopilot (`rmx-mower-autopilot`) runs all of that. The design is `.espstack/architecture/`
(brief, manifest). The firmware is built: 12 components (`components/features/`,
`components/core/`) and `main/`, with host tests in `test/` and board tools in `tools/` (`board_test`, `bridge_mock`, `wire_test`).
CI runs the build, the host tests and the architecture check. The real UART2 wire is verified with
`wire_test` on the ESP32-P4 board (2026-12-15), the real autopilot firmware not yet (rmx-mower-autopilot#16). The tag `gateway-full-final` keeps the earlier full gateway as an example only.

**Read `wiki/Mower-Gateway-Knowledge.md` first** (local, in this repo; online:
https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Gateway-Knowledge). It indexes
verified facts about the board, the modem, the ESP-IDF setup and esp_modem/PPP (pages `Mower-Gateway-*`). The
minimal modem reference is `tools/ppp_smoke/main/ppp_smoke.c`. Update the `wiki/` pages in the same PR when you learn something new or find a fact
wrong (mark what you verified on hardware and when), per
[Wiki-Policy](https://github.com/rmx-lt/blade-of-grass/blob/development/wiki/Wiki-Policy.md).

Work and open questions are GitHub issues in this repo, on the Blade of Grass project
(https://github.com/orgs/rmx-lt/projects/1), not notes in markdown files.

**Requirements come first.** `.espstack/architecture/brief/requirements.md` is the source of truth for what the firmware must do. A new
feature or behaviour change starts with its requirement there (`F-REQ-nnn` or `NF-REQ-nnn`). Its issue and
wiki pages cite the ID. Code never cites a requirement ID: the manifest traces each requirement to a feature, and
espstack's `check_records.py` checks it. Never make a requirement point at code or a wiki page. Read the existing requirements
before adding one: update a requirement that already covers the need rather than adding a near-duplicate.
Requirements may be reworded, merged, split, renumbered or removed; update everything that cites a changed ID in the
same change.

Board and chip facts live in the public hub `jRmx0/esp-knowledge` (local `C:\Repos\esp-knowledge`; read its
`INDEX.md` and `CLAUDE.md`). Put new board or chip facts there and link them, never copy them; keep what the gateway
chose and verified in the wiki (`Mower-Gateway-*` pages).

## Environment

- Windows, PowerShell primary.
- **PlatformIO is the main tool** for building and flashing (`~/.platformio/penv/Scripts/pio.exe run -e gateway`, `-t upload`; `platformio.ini`, pinned platform 7.1.0 = ESP-IDF 6.1.0). It writes `sdkconfig.gateway` (gitignored). Host tests: `pio test -e native` (tests in `test/`, it needs gcc on PATH). `idf.py` (ESP-IDF v6.1: `. C:\Espressif\tools\Microsoft.v6.1.PowerShell_profile.ps1`) is a fallback and the only build for `tools/ppp_smoke` and `tools/at_bridge`.
- Board on **COM6** (CH9102). Opening the port resets the ESP32 (not the modem).
- No interactive `idf.py monitor` for agents: read the serial log with a pyserial script (see the wiki page `Mower-Gateway-Tools`).
- Related repos: `C:\Repos\esp-knowledge`, `C:\Repos\LilyGo-Modem-Series`, `C:\Repos\esp-protocols`, `C:\esp\v6.1\esp-idf`,
  `C:\Projects\blade-of-grass\rmx-server\rmx-server-infra` (its `CLAUDE.md` has the VPS rules).

## Must-know pitfalls

- Modem UART: UART1, TX 27, RX 26, 115200 8N1, no RTS/CTS (esp_modem's default pins tx 25, rx 26, rts 27, cts 23 are wrong here).
- Bridge link: UART2, TX GPIO23 to P4 GPIO33, RX GPIO19 from P4 GPIO32, 921600 8N1, no RTS/CTS, no reset line.
- Safe state at start: FLIGHT (GPIO25) HIGH, DTR (GPIO32) LOW, PWRKEY (GPIO4) LOW, LED (GPIO12) LOW. PWRKEY HIGH 500 ms turns an off modem on, HIGH 3 s or more turns a running one off (500 ms on a running modem does nothing, verified 2026-12-07): the gateway never pulses it by itself.
- GPIO12 (LED) is a strapping pin: keep it low at reset.
- The gateway never reads, changes or logs the modem bytes.

## Rules

- This repo is public (Apache-2.0): never commit passwords, tokens, IMEI/ICCID/IMSI, or personal data.
  The gateway holds no key, certificate or password (NF-REQ-004). Server secrets stay on the VPS; never print them.
- VPS changes follow `rmx-server-infra/CLAUDE.md` and the agent access rules in the meta repo's CLAUDE.md.
- Flashing the board is fine (it's the dev board for this project); say what you flashed.
