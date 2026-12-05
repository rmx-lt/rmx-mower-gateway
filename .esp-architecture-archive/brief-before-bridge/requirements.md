# Requirements

This file lists what the rmx-mower-gateway firmware must do. An `F-REQ` is a function. An `NF-REQ` is a quality or a
limit. The requirements rely on one outside document, Mower-Protocol
(https://github.com/rmx-lt/blade-of-grass/wiki/Mower-Protocol), and name it like a standard. Some
numbers tune the behavior of the gateway itself, for example an interval, a timeout, a retry count or a limit. Each of
these numbers is the default of a tunable value. Numbers that an interface contract (Mower-Protocol, the
board link) or the hardware sets are not tunable.

## Modem and data connection

| ID | Title | Requirement |
|---|---|---|
| F-REQ-001 | Reach the server with MQTT over TLS only | The gateway reaches rmx-server through the data connection of the modem, or through a server relay while a phone gives one. It talks to the server only with MQTT over TLS, at the stored broker address. Firmware also arrives over MQTT. |
| F-REQ-002 | Set the clock before any TLS | When a connection is up (LTE or a server relay), the gateway sets its clock from network time. No TLS connection opens before the clock is set. If no time arrives, the gateway starts over and does not wait forever. |
| F-REQ-003 | Read the modem without stopping data | While the data connection runs, the gateway reads the signal from the modem at the period that the signal metric has in the catalogue. The read does not stop or pause data, and it does not end the data connection. |
| F-REQ-004 | Control the power and the radio of the modem | A pulse on PWRKEY toggles the power of the modem, so the gateway first finds out if the modem is already on. FLIGHT high turns on the radio. DTR low keeps the modem awake. STATUS shows the state of the modem. |
| F-REQ-005 | Show the data link on the LED | The blue user LED is on while the data connection is up. |

## Server link

| ID | Title | Requirement |
|---|---|---|
| F-REQ-006 | Speak the gateway side of Mower-Protocol 0.1 | The gateway uses the topics of Mower-Protocol §3 under `mower/<name>/gateway/…`. It connects with a clean session and a 15 s keep-alive. It keeps a retained `gateway/status`: `online` after each connect, and `offline` as the last will. |
| F-REQ-007 | Know when the server link is up | The server link is up when MQTT is connected and the retained `mower/status/server` says `online`. The link is lost after it is down for 10 s without a break. |
| F-REQ-008 | Republish the state when the server link comes up | Each time that the server link comes up, the first time after boot included, the gateway publishes its state again. |
| F-REQ-009 | Report the state of the gateway | The gateway keeps a retained `gateway/state` with `protocol`, `boot`, `firmware`, `previous`, `partition`, `autopilot_link`, `ntrip`, `operator`, `time` and the revision of the metric catalogue. It publishes the state when the server link comes up and when a field changes. |
| F-REQ-010 | Count boots across restarts | A boot counter in flash increases by one at each start. The state, the telemetry and the events contain it. |
| F-REQ-011 | Store the broker address that it gets | The gateway does not choose the broker address and port. A phone that starts a server relay gives them, after it gets them from the server. A PC on USB or the server over MQTT can also set them. The gateway stores them in flash and also uses them over LTE. |
| F-REQ-012 | Change to a new broker address safely | A new broker address takes effect when the gateway saves it. The gateway connects to it again at once, so the server must already run there. If the gateway cannot reach the server at the new address within a limited time, it goes back to the previous address and reports the failure. |
| F-REQ-013 | Replace the trusted roots safely | A PC on USB or the server over MQTT can replace the stored root certificates. The gateway keeps the new roots in flash and uses them from the next connection. If it cannot reach the server with them within a limited time, it goes back to the previous roots and reports the failure. |

## Board link to the autopilot

| ID | Title | Requirement |
|---|---|---|
| F-REQ-014 | Drop bad frames on the board link | The gateway drops and counts each bad or unknown frame from the autopilot. |
| F-REQ-015 | Relay the MQTT traffic of the autopilot without reading it | The gateway publishes and subscribes `mower/<name>/autopilot/…` for the autopilot. It adds the prefix when it publishes and removes it when it delivers. It never reads or changes autopilot payloads. |
| F-REQ-016 | Deliver reliable frames | QoS 1 messages and SUBSCRIBE get a number from 1 to 255, with one frame in flight in each direction. The receiver acknowledges each frame. The sender sends it again after 200 ms, up to 5 times, then drops and counts it. The receiver acknowledges a repeat again and does not pass it on. |
| F-REQ-017 | Keep the subscriptions of the autopilot | A SUBSCRIBE replaces the previous list. The gateway subscribes the list again after each MQTT reconnect. From its start, it asks the autopilot for the list until it has one. |
| F-REQ-018 | Hold reliable messages while MQTT is down | While MQTT is down, the gateway keeps reliable messages from the autopilot for up to 60 s and 64 KB. Past either limit, it drops and counts the oldest. It drops other messages from the autopilot at once. |
| F-REQ-019 | Drop messages for the autopilot while the board link is down | If a message for the autopilot arrives while the board link is down, the gateway drops and counts it. |
| F-REQ-020 | Know if the autopilot is alive | The gateway knows within 3 s when the autopilot stops responding, and reports `autopilot_link`. The autopilot knows if the gateway, MQTT, the server, the corrections and the clock work, and gets the time from the gateway. |
| F-REQ-021 | Refuse an unknown link version | If the autopilot uses a link version that the gateway does not know, the link stays down and the gateway reports `autopilot_link: "incompatible"`. |
| F-REQ-022 | Reset the autopilot on command | `autopilot_reset` sends a pulse on the reset line of the autopilot. The command fails if the line is not connected. |

## Local hosts: phone and USB

| ID | Title | Requirement |
|---|---|---|
| F-REQ-023 | Let a phone drive live over Wi-Fi | A phone on the Wi-Fi of the gateway can stay connected and ready. It uses the link only for live driving and live position, after the user starts live driving. It sends setpoints and gets the position directly from the autopilot, with the least delay and also without LTE. All other control and feedback go through the server. The transport and the protocol are not defined yet (not in Mower-Protocol 0.1). |
| F-REQ-024 | Use a phone as a server relay | A phone on the Wi-Fi of the gateway can carry the server connection of the gateway. The phone starts and ends the relay. While the relay runs, the server does through it all that it does over LTE: control, data, firmware and provisioning. The phone only carries the connection and does not read it. The server makes sure that the certificate of the board is valid, end to end. |
| F-REQ-025 | Give a PC on USB the most control | A PC on the USB console is a host that can do all that the server can do (commands, state, data, provisioning). It can also do all that the direct phone link can do (live driving, live position). |

## Identity and provisioning

| ID | Title | Requirement |
|---|---|---|
| F-REQ-026 | Identify by a client certificate only | The board makes its own key at first boot, and the key never leaves the board. The name of the board is the CN of its certificate and nothing else, so one image fits all boards. The board has no passwords. |
| F-REQ-027 | Get the first certificate over USB or a server relay | If the board has no valid certificate, it opens no server connection over LTE. It waits for a first certificate over USB or through a server relay. In the relay case, the signed-in user of the phone adds the mower and the server issues the certificate. |
| F-REQ-028 | Renew the certificate over any link | When the board has a certificate, the server can renew or replace it over any link (LTE, server relay, USB). |
| F-REQ-029 | Accept only a chain that matches the key | The board gives its certificate request. It accepts only a chain that matches its own key. A host can clear the chain. Nothing touches the key. |

## Commands

| ID | Title | Requirement |
|---|---|---|
| F-REQ-030 | Answer each command exactly once | Commands use the envelope of Mower-Protocol §5. Each command gets exactly one final ack, `done` or `failed`. A long command first gets `accepted`. The other answers are `expired` or `no_clock` for `expires_at`, `bad_request` and `unknown_cmd`. |
| F-REQ-031 | Never run a repeated command twice | The gateway keeps each command id and its last ack for at least 2 minutes. A repeat gets that ack again and does not run a second time. |
| F-REQ-032 | Offer the gateway commands | The commands are `ping`, `restart` (ack, then restart), `ota`, `ntrip_set`, `ntrip_clear`, `autopilot_reset`, `monitor_start`, `monitor_stop` and the command that asks for the metric catalogue. Each has the parameters, results and errors of the contract. |
| F-REQ-033 | Refuse other commands during an update | While a firmware update runs, the gateway answers `busy` to all commands except `monitor_start` and `monitor_stop`. |

## Control lock

| ID | Title | Requirement |
|---|---|---|
| F-REQ-034 | Lock control to the host that drives live | The hosts are the server (over LTE or a server relay), a phone that drives live, and a PC on USB. While no host drives live, the gateway carries out commands from all hosts. Live driving takes the control lock, and nothing else takes it. While a host drives live, the gateway refuses each command from another host as `locked`. The lock is released when the holder ends live driving or when the gateway can no longer reach it. Not in Mower-Protocol 0.1. |
| F-REQ-035 | Allow only the live-driving group during live driving | The host that drives live can use only the live-driving group: setpoints, blade on and off, stop, and end live driving. The group is one named list. New live-driving commands go into this list. |
| F-REQ-036 | Let any host stop the mower | The gateway carries out a stop from any host at any time, also while another host drives live. The stop ends live driving. |
| F-REQ-037 | Let USB take the lock from any host | A PC on USB can take the control lock from any host at any time. No host can take the lock from USB. |
| F-REQ-038 | Show which host holds the lock | Each host can see if the control lock is held and which host holds it. |

## Firmware update

| ID | Title | Requirement |
|---|---|---|
| F-REQ-039 | Download firmware as MQTT chunks | The gateway gets the image over `gateway/fw/req\|chunk\|res`, with one request open at a time. It waits 10 s for a chunk. It asks for the same chunk again with a new request id, up to 5 times, then reports `download_failed`. It drops chunks that do not match the open request. It does not touch the running firmware until the full image is valid. |
| F-REQ-040 | Install only a valid, signed image | Before it changes to the new image, the gateway makes sure that these are correct: the signature (the own key of the project), the project name, the version (`same_version`), the size when given (`bad_size`) and the SHA-256 of the full file (`bad_image`). |
| F-REQ-041 | Refuse an update on a weak signal | If the signal is too weak, the gateway does not start an update and answers `low_signal`. |
| F-REQ-042 | Keep a new image only when it reaches the server | A new image confirms itself only when it reaches the broker within a limited time. If it does not, the previous image boots again. The command id stays across the restart. The image that runs after the restart sends `done` with `{version, previous, partition}`, or `failed` with `rolled_back`. |

## NTRIP corrections

| ID | Title | Requirement |
|---|---|---|
| F-REQ-043 | Store the caster settings | The gateway stores the host, port, mount point, user and password in flash. `ntrip_set` sets them and the gateway connects again at once. `ntrip_clear` removes them. They stay across restarts and updates. |
| F-REQ-044 | Send the position to the caster | The gateway sends the latest GGA of the autopilot to the caster often enough that the caster continues to send corrections (by default each 10 s). It stays `waiting` until a GGA with a position arrives. |
| F-REQ-045 | Connect to the caster again without help | A silent caster, a closed socket or a lost data connection ends the session. The gateway then connects again without help. After repeated failures and after a refused login, it waits longer. |
| F-REQ-046 | Report the caster session | `gateway/state` contains the state of the session (`ntrip`). |
| F-REQ-047 | Pass corrections unchanged | The bytes from the caster reach the autopilot in order and unchanged. The gateway can split them at any point. |

## Metrics, telemetry, monitor

| ID | Title | Requirement |
|---|---|---|
| F-REQ-048 | Publish the metric catalogue on request | Each value that the gateway measures is a metric in its catalogue. The catalogue has a revision, which the state contains. The server decides when it needs the catalogue and asks for it with a command. The gateway publishes the catalogue only on this request. It publishes it retained, in parts of at most 4096 bytes, under `gateway/metrics/<part>`, with an `index` and a `revision`. Where the contract asks for a server key, a metric gives it (`signal.rssi` → `signal.strength`). The command and the revision in the state are not in Mower-Protocol 0.1. |
| F-REQ-049 | Send telemetry at the periods of the catalogue | `gateway/telemetry` carries `time`, `boot` and the metrics that are due, each at its catalogue period. The metrics are signal, processor and memory load, flash use, link counters and data usage. |
| F-REQ-050 | Count mobile data by use | The gateway counts the bytes since boot, up and down, in three ways. It counts the total on the network interface, which is what the SIM pays for. It counts the caster connection. It counts each MQTT topic as whole packets. It counts only sizes, never contents. |
| F-REQ-051 | Stream values on demand | Monitor sessions work as in Mower-Protocol §15. Several streams share a budget of 100 values per second. A stream ends `hold` seconds (at most 60) after its last `monitor_start`, on `monitor_stop`, or when the server link is lost. Each stream sends one message each 0.2 s on `gateway/monitor`. |

## Tunable values

| ID | Title | Requirement |
|---|---|---|
| F-REQ-052 | Let hosts tune the own values of the gateway | The tuning values of the gateway are not fixed in the image. These are intervals, timeouts, retries and backoff, recovery steps, queue limits and metric periods. A host can read and change them. A new board starts with the defaults. The gateway makes sure that a change is within its limits, stores it in flash and keeps it across restarts and updates. A host can set a value back to its default. A value that an interface contract sets changes only with that contract. Not in Mower-Protocol 0.1. |

## Reliability and recovery

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-001 | Restore the data connection without help | When the data connection drops, the gateway dials again. If dialing continues to fail, it turns the power of the modem off and on. No person is near the mower. |
| NF-REQ-002 | Escalate when the link is half dead | If the data connection is up but the gateway cannot reach the server, it gets back online without help. It tries the least disruptive step first and restarts the board only as a last step. It does not act on short outages that end without help. |
| NF-REQ-003 | Keep corrections independent of the server | Corrections never go through MQTT or the server, so positioning continues to work while the server is down. |
| NF-REQ-004 | Recover from a stuck task | If a task stops making progress, the gateway finds it and restarts the board, and logs the reason. A task that must wait long, for example a redial, does not count as stuck. |
| NF-REQ-005 | Never interrupt an image write | No automatic restart or recovery step runs while the gateway writes a firmware image. |
| NF-REQ-006 | Keep a crash for later | The core dump of the last crash stays in flash until the next crash. A PC can read it over USB. |
| NF-REQ-007 | Keep the settings and the identity across updates | USB flashing and OTA updates do not change the key, the certificate, the caster settings, the broker address, the trusted roots, the tuned values or the boot counter. |

## Time

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-008 | Keep the clock accurate | After the clock is set, it stays within 0.1 s of network time. |

## Security

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-009 | Never log or send secrets | The gateway never logs the caster password or the private key, and never puts them in an ack or a report. For a command that carries a secret, the log shows only its name and id, at all log levels. |
| NF-REQ-010 | Trust only the stored server roots | TLS trusts only the root certificates stored on the board, and makes sure that the certificate dates are valid. A new board trusts ISRG Root X1 and X2 by default. |
| NF-REQ-011 | Keep the public image free of secrets | The repository and the firmware image contain no passwords, tokens or modem identifiers. Secrets are only in the flash of the board. |

## Testability

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-012 | Test the pure logic on a PC | Logic that needs no hardware runs in host tests in CI. This logic is framing, CRC, the state of reliable frames, queues, chunk headers, the memory of command ids, NTRIP parsing and recovery decisions. |

## Platform and resources

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-013 | Run on the T-SIM7600 board | The firmware runs on the LilyGo T-SIM7600 with the hardware in `world.yaml`. |
| NF-REQ-014 | Fit the bandwidth of the modem | All traffic shares the serial link of the modem, about 11 KB/s. Corrections use about 1.1 KB/s. The budget limits the monitor streams. Only one download runs at a time. |
| NF-REQ-015 | Fit two image slots | The image fits a 4 MB app slot, with a second slot for the update. |
| NF-REQ-016 | Take the message sizes of the contract | The gateway takes JSON messages of up to 4096 bytes, and chunk messages of 4096 bytes plus a 64-byte header. |
| NF-REQ-017 | Use the board link format of Mower-Protocol | The board link follows Mower-Protocol §14: a UART at 921600 baud, 8N1, with RTS/CTS. A frame is a type, a body and a CRC-16 (CCITT-FALSE), COBS-encoded and ended by `0x00`. A frame is at most 4608 bytes before encoding. |
