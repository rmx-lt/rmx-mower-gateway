# Requirements

This file lists what the rmx-mower-gateway firmware must do. An `F-REQ` is a function. An `NF-REQ` is a quality or a
limit. The gateway is the modem bridge between the SIM7600 modem and the autopilot. The bridge link between the
gateway and the autopilot is not defined yet. Its definition will be shared with the autopilot repository.

## Modem channel

| ID | Title | Requirement |
|---|---|---|
| F-REQ-001 | Copy modem bytes unchanged | The gateway copies each byte from the autopilot on the modem channel to the modem, and each byte from the modem to the autopilot on the modem channel. It does not read, change, add or remove bytes, so AT commands, CMUX and PPP pass through unchanged. |
| F-REQ-002 | Lose no modem byte | When a buffer in the gateway fills, the gateway asks the sender on the bridge link to pause, and to continue when there is space again. The modem side has no flow control, so the gateway stores what the modem sends until the link can carry it. |

## Control channel

| ID | Title | Requirement |
|---|---|---|
| F-REQ-003 | Set the modem pins on command | On a command from the autopilot, the gateway sets PWRKEY, FLIGHT or DTR to the requested level, or pulses PWRKEY for the requested time. |
| F-REQ-004 | Report the modem status | The gateway reports the level of STATUS when the autopilot asks, and each time the level changes. |
| F-REQ-005 | Set the LED on command | On a command from the autopilot, the gateway turns the blue user LED on or off. |
| F-REQ-006 | Report the counters | When the autopilot asks, the gateway reports its counters: bad frames, dropped bytes, dropped log lines and pauses, counted from the last start. |

## Log channel

| ID | Title | Requirement |
|---|---|---|
| F-REQ-012 | Send logs to the autopilot | The gateway sends its log lines to the autopilot on the log channel, and also to the USB console. Log frames have the lowest priority on the bridge link. If the log buffer fills, the gateway drops log lines and counts them. |

## Bridge link

| ID | Title | Requirement |
|---|---|---|
| F-REQ-007 | Carry three channels on one UART | The bridge link uses only TX and RX on the side of the autopilot. Each frame names its channel and has a CRC. |
| F-REQ-008 | Drop bad frames on the bridge link | The gateway drops and counts each frame from the autopilot that is damaged or that has an unknown channel or command. |
| F-REQ-009 | Refuse an unknown link version | When the link starts, the gateway and the autopilot tell each other their link version. If the versions do not match, the gateway copies no modem bytes and carries out no pin command. |
| F-REQ-010 | Show a restart to the autopilot | After each start, the gateway tells the autopilot that it started, so that the autopilot can read the modem status again. |

## Start and recovery

| ID | Title | Requirement |
|---|---|---|
| F-REQ-011 | Leave the modem alone at start | At start, the gateway puts the modem pins in the safe state and never pulses PWRKEY by itself, so a restart of the gateway does not turn the modem off. |
| NF-REQ-001 | Recover from a stuck task | If a task stops making progress, the gateway restarts and logs the reason. |

## Performance

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-002 | Keep up with the modem | The gateway carries the full rate of the modem UART (115200 baud) in both directions at the same time, together with the control channel. |
| NF-REQ-003 | Add little delay | The gateway adds less than 5 ms of delay to each modem byte. |

## Security

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-004 | Hold no secrets | The gateway stores no key, certificate, password or modem identifier, and logs no modem bytes. |

## Testability

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-005 | Test the pure logic on a PC | Logic that needs no hardware runs in host tests in CI. This logic is the framing, the CRC, the channels and the flow control. |

## Platform

| ID | Title | Requirement |
|---|---|---|
| NF-REQ-006 | Run on the T-SIM7600 board | The firmware runs on the ESP32 of the LilyGo T-SIM7600 with the hardware in `world.yaml`. |
| NF-REQ-007 | Update over USB only | The gateway firmware is flashed over the USB port of the board. The modem continues to run during the update. |
