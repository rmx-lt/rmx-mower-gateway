# DEC-001 One controller with a modem bridge, a modem controller and an LED controller

## Context

The gateway copies modem bytes, sets the modem pins and the LED, and reports the modem status for the autopilot. The software block diagram must show which blocks do this work above the drivers.

## Decision

One `controller` block sits between the drivers and the autopilot driver. It owns three parts:

- `modem bridge`: the to-modem buffer and the to-autopilot buffer.
- `modem controller`: pin commands, status reports and the start notice.
- `LED controller`: LED commands.

The developer chose this on 2026-12-06, in the software block diagram session of issue #131.

## Alternatives

- A modem bridge and one control handler for all pin, LED and status work, as two separate blocks. The control handler mixed two devices in one block.

## Requirements

F-REQ-001, F-REQ-002, F-REQ-003, F-REQ-004, F-REQ-005, F-REQ-010, F-REQ-011
