# DEC-004 One driver per device, two for the modem

## Context

The gateway uses three devices: the SIM7600G-H modem (UART1 and the modem pins), the user LED (GPIO 12) and the autopilot board (UART2). The modem has two separate jobs: its bytes, which the gateway copies unchanged, and its pins, which the autopilot sets through the control channel. The brief says that on one board only the transport of the modem bytes and the driver of the modem pins change.

## Decision

The LED and the autopilot board each have one driver: `LED driver` and `autopilot driver` (DEC-003). The modem has two drivers, one for each job:

- `modem data driver`: reads and writes the modem bytes on UART1. It does not read, change or log them. Only the modem bridge uses it.
- `modem operation driver`: sets PWRKEY, FLIGHT and DTR, reads STATUS, and puts the pins in the safe state at start. It never pulses PWRKEY by itself. Only the modem controller uses it.

Every driver is then one box with one bus. The developer chose this in the manifest session of issue #131 (2026-12-06).

## Alternatives

- One modem driver with two parts, `data link` and `operation`: the first approved drafts. The two parts have different hardware and different users, so the owner box adds nothing.
- The esp_modem component as the modem driver: it reads and writes AT commands itself, and the gateway must pass the modem bytes unchanged.

## Requirements

F-REQ-001, F-REQ-003, F-REQ-004, F-REQ-005, F-REQ-011, NF-REQ-002, NF-REQ-004
