# Mower-Gateway-SIM7600: SIM7600G-H modem

SIMCom LTE Cat-4 module (150/50 Mbit/s), 3G/2G fallback, GNSS. Local manuals
(PDF): `C:\Repos\LilyGo-Modem-Series\datasheet\SIM7600X\` — AT Command Manual V3.00,
UART, Sleep, GPIO, MQTT(S), HTTP(S), FTP(S), GNSS, FOTA application notes.
SIMCom site: <https://www.simcom.com/product/SIM7600X.html>.

## Our unit (verified 2026-10-19)

| | |
|---|---|
| Model | `SIMCOM_SIM7600G-H` (`ATI`), P/N S2-1097D-Z31E3 |
| Firmware | `LE20B04SIM7600G22` (`AT+SIMCOMATI`). Newer for this P/N: B05, B06 (LilyGo `docs/en/esp32/sim7600-esp32/upgrade/sim7600_upgrade.md`). **Only flash firmware for P/N S2-1097D**, or it bricks. Decision (2026-12-07, [issue 20](https://github.com/rmx-lt/rmx-mower-gateway/issues/20)): stay on B04. Everything verified so far works on B04 (modem TLS and MQTT, PPP, the bridge check of rmx-mower-gateway#140). LilyGo publishes no release notes for B05 or B06. An update is a manual flash with the QDL tool, and a wrong image bricks the modem. Look again only when a modem bug (for example in the CMUX or PPP work of rmx-mower-autopilot#16) needs a newer image. LilyGo also offers B04, so a later update can be rolled back. |
| UART | 115200 8N1 (`AT+IPR?` = 115200), no flow control (`AT+IFC?` = 0,0) |
| USB PID mode | 9001 (`AT+CUSBPIDSWITCH?`) — only matters in USB modem mode |
| SIM | Tele2 Lithuania prepaid "PILDYK" (MCC/MNC 246-03), `+CPIN: READY`, no PIN |
| APN | `internet` (PDP context 1 is already `"IP","internet"`) |
| Network | LTE, EUTRAN band 1, `+CSQ: 20,99`, `+COPS: 0,0,"Tele2 LT PILDYK",7` |
| IP | private CGNAT address (10.x.x.x). The device can only make **outbound** connections. |
| Clock | NITZ works (`AT+CTZU=1`), `AT+CCLK?` gave correct local time (+12 quarter-hours = UTC+3) after registration. Before registration it shows `80/01/06`. |
| Radio mode | `AT+CNMP=2` (automatic) |

Do not commit IMEI, ICCID or IMSI anywhere (public repos).

## Power and control (board-specific, see 01)

- **On**: if `AT` gets no answer → PWRKEY (GPIO4) HIGH 500 ms → modem boots in ~10–15 s
  (LilyGo waits up to 15 s; `MODEM_START_WAIT_MS`). It prints `RDY`, `+CPIN: READY`,
  `SMS DONE`, `PB DONE` URCs while booting.
- **Off**: `AT+CPOF` (esp_modem `power_down()`), or PWRKEY HIGH ≥ 3 s.
- A 500 ms PWRKEY pulse on a running modem does nothing; only a pulse of 3 s or more turns it off. Verified on hardware 2026-12-07 ([rmx-mower-gateway#140](https://github.com/rmx-lt/rmx-mower-gateway/issues/140)): STATUS stayed high 15 to 30 s after a 500 ms pulse (three runs). After a 3000 ms pulse, STATUS went low about 20 s later. After a 500 ms pulse on an off modem, STATUS went high about 70 ms after the key press, and `AT` answered about 19 s later. The older note that any pulse turns a running modem off was wrong.
- Back-to-back AT lines with no wait for the answer are lost: the modem answered 97 of 400 lines sent at the full 115200 baud (verified 2026-12-07). Send the next command after the answer. Raw data such as `AT+CFTRANRX` (a file to the modem's flash) takes 12400 bytes at the full rate without loss.
- FLIGHT (GPIO25) HIGH is required; `AT+CFUN=1` = full function, `AT+CFUN=4` = RF off.
- DTR (GPIO32) LOW = awake. Sleep: `AT+CSCLK=1`, then DTR HIGH lets the modem sleep;
  DTR LOW wakes it. RI (GPIO33) pulses on URCs/SMS/calls.
- The ESP32 resetting does **not** reset the modem. The modem may still be in PPP
  data mode from the previous boot → firmware must detect this
  (`esp_modem_set_mode(ESP_MODEM_MODE_DETECT)`) or send `+++` and wait.

## Power saving (verified 2026-11-20 unless marked)

| What | Result |
|---|---|
| UART sleep: `AT+CSCLK=1`, DTR (GPIO32) HIGH | `AT` still answered 2 s later; after ~14 s idle no answer to `AT` (UART asleep) |
| Wake: DTR LOW | `AT` → OK at once, `+CSQ: 27,99`: still registered. `AT+CSCLK=0` restores the default (`+CSCLK: 0`) |
| RI (GPIO33) | `AT+CFGRI?` → `+CFGRI: 0,60,120` (default: RI pulses for SMS and URCs); stays HIGH when idle |
| PSM | `AT+CPSMS?` → `+CPSMS:0,,,"01100000","00000000"` (off); settable (`AT+CPSMS=?` lists the timers) |
| eDRX | `AT+CEDRXS?` → empty (off); `AT+CEDRXRDP` → `CEDRXRDP: 0`: the network gave no eDRX parameters |
| Cell (2026-11-20) | LTE EUTRAN band 28 at this bench (band 1 on 2026-10-19), `+CSQ` 27–28 |

From the Sleep Mode application note (not measured): the module sleeps only when its UART may sleep (DTR HIGH after `CSCLK=1`)
and no other activity is pending; it wakes itself for incoming calls, SMS and URCs and signals the host on RI.
Not tested: whether PPP data survives a UART sleep (downlink data while asleep), current draw in each state.

**Recommendation.** While the mower works, keep the modem awake (DTR LOW, PPP up): the link must answer within seconds and
the gateway's draw is small next to the drive motors (not measured yet: [rmx-mower-gateway#99](https://github.com/rmx-lt/rmx-mower-gateway/issues/99)).
For a parked mode, the simple levers are modem off (`AT+CPOF` / PWRKEY) or RF off (`AT+CFUN=0`/`4`) with a wake timer, not CSCLK
sleep with PPP. PSM/eDRX need network support and do not fit an always-on MQTT link.

ESP32 side (ESP-IDF docs, not measured): automatic light sleep does not fit while PPP runs, because UART1 cannot receive in
light sleep and a UART wakeup loses the first bytes (ESP FAQ). Dynamic frequency scaling (`CONFIG_PM_ENABLE`, e.g. 80–240 MHz,
no light sleep) is the only ESP-side saving compatible with PPP; deep sleep fits only a parked mode, where the modem is off too.

## Registration checklist

```
AT                → OK
AT+CPIN?          → +CPIN: READY          (SIM inserted before power-up!)
AT+CSQ            → +CSQ: <rssi>,<ber>    99 = no signal (antenna on MAIN?)
AT+CEREG?         → +CEREG: 0,1 (home) / 0,5 (roaming); 0,2 searching; 0,4 unknown
AT+CPSI?          → LTE,Online,246-03,…,EUTRAN-BAND1,…
AT+COPS?          → +COPS: 0,0,"Tele2 LT PILDYK",7     (7 = LTE)
AT+CGDCONT?       → 1,"IP","internet"
```

RSSI map: `CSQ` 0 = −113 dBm, 2..30 = −109..−53 dBm (2 dB steps), 31 = ≥ −51 dBm, 99 = unknown.
Without the antenna: `CSQ 99`, `CPSI: NO SERVICE`, a full scan (`AT+COPS=?`, ~1–3 min)
found only one weak foreign GSM cell.

## Two ways to get data through the modem

This comparison was made for the earlier full gateway. In the bridge, the autopilot is the host that runs option A.

| | A. PPP (ESP32 does TCP/IP + TLS) | B. Modem-internal stack (AT commands) |
|---|---|---|
| How | `ATD*99#` → PPP; lwIP on the ESP32; esp_modem component | `AT+NETOPEN`, `AT+CCHOPEN` (TLS sockets), `AT+CMQTT*`, `AT+HTTP*` |
| TLS | mbedTLS on the ESP32: TLS 1.2/1.3, full control, cert bundle | modem's TLS: **max TLS 1.2**, SNI **off by default**, CA file must be uploaded |
| MQTT lib | esp-mqtt (`espressif/mqtt`), as the earlier full gateway did (the bridge has no HTTP client and no MQTT) | parse AT URCs yourself (TinyGSM does this in Arduino) |
| AT while online | needs CMUX (`AT+CMUX=0`, works, see 04) or pausing PPP (chosen) | always available |
| Client identity | board-made P-256 key in ESP NVS, never leaves the ESP | key and certificate would have to sit in the modem file system: a second identity |
| Status | **chosen path** (see 04) | TLS and MQTT verified working (below); **not used as a fallback** (see "Recommendation") |

### B. Modem TLS — verified commands (2026-10-19, firmware B04)

Socket service, CA upload, verified TLS 1.2 to the HTTPS host (port 443) and `mqtt.rmx.lt:8883`. The run on 2026-10-19
used `api.rmx.lt` and `GET /probe/health` (67 bytes), both removed since. The commands below
name today's host, `app.rmx.lt`; the request `GET /health HTTP/1.1`, `Host: app.rmx.lt`,
`Connection: close` is 61 bytes. Not re-run with the new name:

```
AT+NETOPEN                                  → OK, +NETOPEN: 0   (PDP up; AT+IPADDR shows IP)
AT+CDNSGIP="app.rmx.lt"                     → +CDNSGIP: 1,"app.rmx.lt","45.81.252.43"
AT+CCERTDOWN="isrgx1.pem",1935              → >   then send the PEM bytes (exact length) → OK
AT+CCERTLIST                                → +CCERTLIST: "isrgx1.pem"
AT+CCHSTART                                 → +CCHSTART: 0
AT+CSSLCFG="sslversion",0,3                 (3 = TLS 1.2; 4 = all)
AT+CSSLCFG="authmode",0,1                   (1 = verify server with CA)
AT+CSSLCFG="ignorelocaltime",0,1            (1 = don't check validity dates)
AT+CSSLCFG="enableSNI",0,1                  (REQUIRED for Caddy virtual hosts; default 0)
AT+CSSLCFG="cacert",0,"isrgx1.pem"
AT+CCHSSLCFG=0,0                            (session 0 uses SSL context 0)
AT+CCHOPEN=0,"app.rmx.lt",443,2             → OK, +CCHOPEN: 0,0    (2 = TLS)
AT+CCHSEND=0,61                             → >   then exactly 61 bytes of HTTP request
                                            → +CCHRECV: DATA,0,198 … HTTP/1.1 200 OK … {"status":"ok",…}
                                            → +CCH_PEER_CLOSED: 0
AT+CCHCLOSE=0 / AT+CCHSTOP
```

- Negative test: with a wrong CA (`DigiCert Global Root G2`) `+CCHOPEN: 0,15` = handshake
  failed → the modem really verifies the chain.
- The modem handles the ECDSA P-256 leaf + P-384 intermediates of Let's Encrypt's
  Gen-Y chain fine (cipher was ECDHE-ECDSA-AES256-GCM-SHA384 in a PC test at TLS 1.2).
- `AT+CCHSET=1,0` returned ERROR after `CCHSTART` (set it before `CCHSTART` if needed).
  Without it, received data arrives as `+CCHRECV: DATA,<id>,<len>` URCs.
- `isrgx1.pem` is now stored in the modem's file system (survives power cycles).
- The CCHSEND length must be exact; a short length silently truncates the request.

MQTT over the modem (from the MQTT(S) app note + LilyGo TinyGSM `TinyGsmMqttA76xx.h`;
connect verified on our unit 2026-11-20, see below):

```
AT+CMQTTSTART                                 → +CMQTTSTART: 0
AT+CMQTTACCQ=0,"<clientid>",1                 (1 = SSL client)
AT+CMQTTSSLCFG=0,0                            (SSL context 0, configured as above)
AT+CMQTTWILLTOPIC=0,<len> / AT+CMQTTWILLMSG=0,<len>,1
AT+CMQTTCONNECT=0,"tcp://mqtt.rmx.lt:8883",60,1,"<user>","<pass>"  → +CMQTTCONNECT: 0,0
AT+CMQTTSUBTOPIC=0,<len>,1 + AT+CMQTTSUB=0     → +CMQTTSUB: 0,0
AT+CMQTTTOPIC=0,<len> + AT+CMQTTPAYLOAD=0,<len> + AT+CMQTTPUB=0,1,60 → +CMQTTPUB: 0,0
RX: +CMQTTRXSTART / +CMQTTRXTOPIC / +CMQTTRXPAYLOAD / +CMQTTRXEND
AT+CMQTTDISC=0,120 / AT+CMQTTREL=0 / AT+CMQTTSTOP
```

Note: the URL is always `tcp://` even for TLS; TLS is selected by ACCQ's 3rd arg + SSLCFG.

### B. Modem MQTT — verified 2026-11-20 (fw B04, `tools/at_bridge`)

With SSL context 0 set as above (`sslversion` 4 = all, `authmode` 1, `enableSNI` 1, `cacert` `isrgx1.pem`,
still in the modem file system from 2026-10-19) and a deliberately invalid login on the password listener:

```
AT+CMQTTSTART                                → OK, +CMQTTSTART: 0
AT+CMQTTACCQ=0,"kb-smoke-test",1             → OK
AT+CMQTTSSLCFG=0,0                           → OK
AT+CMQTTCONNECT=0,"tcp://mqtt.rmx.lt:8883",60,1,"kb-smoke-test","not-a-real-password"
                                             → OK, +CMQTTCONNECT: 0,31   (31 = "connection refused: not authorized" = CONNACK 5)
AT+CMQTTDISC=0,60                            → +CMQTTDISC: 0,11, ERROR   (11 = no connection: expected after a refused CONNECT)
AT+CMQTTREL=0 / AT+CMQTTSTOP                 → OK, +CMQTTSTOP: 0
```

This proves modem TLS 1.2 with SNI and the MQTT handshake reach Mosquitto, the same proof as `ppp_smoke`'s CONNACK 5.
Not tested: SUB/PUB, the client-certificate listener 8884 (`AT+CSSLCFG="clientcert"`/`"clientkey"`), 4 KB firmware chunks
(the URC path splits payloads into `+CMQTTRXPAYLOAD` parts; the AT manual limits a payload to 10240 bytes).
`AT+CMQTTSTART=?` returns ERROR (no test form).

### Recommendation: no modem-MQTT fallback

Do not build the AT MQTT path as a fallback to PPP:

- **Identity.** Login is by client certificate; the board's key is made in and never leaves the ESP's NVS (Mower-Gateway "Identity").
  The modem's TLS needs its own key file in the modem file system, readable by anyone with the UART: a second, weaker identity.
- **Same failure domain.** Both paths use the same modem, SIM, radio and PDP context. What breaks PPP (no coverage, modem hung) breaks
  AT MQTT too; the existing recovery (redial, PWRKEY power cycle) covers both.
- **Cost.** A second MQTT client (URC parser, chunk reassembly, topic routing) with TLS 1.2 only and no host tests,
  for a path that would almost never run.

Keep the verified AT sequences here for diagnostics (e.g. testing the broker from the board without the ESP stack).

## Useful AT commands (tested on our unit unless marked)

| Command | Purpose / our result |
|---|---|
| `ATI`, `AT+SIMCOMATI`, `AT+CGMR` | model / firmware |
| `AT+CBC` | battery voltage: `+CBC: 3.838V` (esp_modem parses this format for SIM7xxx) |
| `AT+CPMUTEMP` | module temperature: 22 °C |
| `AT+CNMP?` / `=2` auto, `=38` LTE only, `=13` GSM only | network mode |
| `AT+CNBP?` | band masks |
| `AT+CMUX=?` | `(0),(0),(1-8),(1-1500),…` — basic mode CMUX supported |
| `AT+CSSLCFG=?` | lists TLS options (sslversion 0-4, authmode 0-3, SNI, ciphersuites 0x002F/0xFFFF) |
| `AT+CGPS=1` / `AT+CGPSINFO` | GNSS on / fix (needs active GPS antenna); `+CGPS: 0,1` = off. See "GNSS" below |
| `AT+CTZU=1`, `AT+CCLK?` | network time |
| `AT+CNTP="pool.ntp.org",0` + `AT+CNTP` | NTP sync in the modem (not tested) |
| `AT&W` | save settings |
| `AT+CRESET` | reboot the modem (not tested) |

## GNSS (probe firmware `main/gnss.c`, verified 2026-10-20)

Read while PPP is paused for ~2 s (see 04, "AT commands while online"). Sequence:

```
AT+CGPS?            → +CGPS: 0,1   (off after a modem power-up; 1,1 = on)
AT+CVAUXV=2800      → OK           active-antenna supply (LilyGo: SIM7600 boards feed the
AT+CVAUXS=1         → OK           GPS antenna from VDD_AUX, "GPIO 127" in TinyGSM)
AT+CGPS=1           → OK           (ERROR if it is already on: check CGPS? first)
AT+CGNSSINFO        → +CGNSSINFO: ,,,,,,,,,,,,,,,      no fix (all fields empty)
                    → +CGNSSINFO: <mode 2|3>,<GPS-SVs>,<GLONASS-SVs>,<BEIDOU-SVs>,<lat ddmm.mmmmmm>,<N/S>,
                      <lon dddmm.mmmmmm>,<E/W>,<ddmmyy>,<hhmmss.s UTC>,<alt m>,<speed>,<course>,<PDOP>,<HDOP>,<VDOP>
```

- Verified: GNSS off at boot → `AT+CGPS=1` OK; `AT+CGNSSINFO` answered in ~30 ms with the
  empty no-fix line; the GNSS stays on in the modem across ESP resets (the modem keeps running).
- **Fix verified 2026-10-20**: GPS antenna connected. Indoors (away from windows): no fix after
  18 min (1100 s). Moved to a window / outside: fix right away (GNSS had been on ~25 min),
  `+CGNSSINFO` parsed into lat/lon/alt/UTC, **12 sats, HDOP 1.0**, UTC matched the clock. The modem
  reported mode `2` (2D) even with 12 sats and an altitude, so don't treat "2D" as poor.
- The parser (field layout above, from the SIMCom AT manual / TinyGSM) finds the latitude by its `N`/`S` neighbour, so an extra SV-count field is tolerated.
  Host-tested (gcc, stubbed `cell_at`) with the SIMCom manual's example line
  `2,09,05,00,3113.330650,N,12121.262554,E,131117,091918.0,32.9,…` → lat 31.222177, lon 121.354376,
  2D, 14 sats, `2017-11-13T09:19:18Z`, and with S/W hemispheres + an extra SV field.
- No AT command reports a missing antenna: "no fix" is all you get.
- Cold start outdoors with a clear sky: typically 30–60 s (SIMCom); indoors often never.

## Known quirks

- `+CSQ: 99,99` + `NO SERVICE` = antenna not on MAIN or no coverage.
- SIM hot-plug not detected → power-cycle the modem.
- Some SIMCom firmware versions have MQTT/TLS bugs (LilyGo `docs/simcom_firmware_bug.md`
  lists A7670/SIM7670 ones; none listed for SIM7600G-H).
- LilyGo marks `SecureClient` (TinyGSM SSL client), `HttpsBuiltlnPut`, `ModemGpsStream` etc. as
  skipped for T-SIM7600X (`examples/*/.skip.T-SIM7600X`). The built-in MQTTS and HTTPS GET/POST examples do support it.
