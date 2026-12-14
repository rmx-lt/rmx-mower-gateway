# DEC-002 Flow control is part of the modem bridge

## Context

The layering diagram showed `flow control` (in the autopilot driver) as a layer of one box. Only the modem bridge uses it, and it uses only the control channel. The bridge owns the buffers whose fill level decides when to ask the autopilot to pause and to continue.

## Decision

`flow control` moves out of the autopilot driver into the `modem bridge`. The modem bridge sends the pause and continue messages through the control channel itself.

The developer chose this on 2026-12-06, in the layering diagram session of issue #131.

## Consequences

- The software block diagram and the organigram must follow: remove `flow control` from the autopilot driver, and draw the modem bridge using the control channel directly.
- The control channel still has three users: the modem controller, the LED controller and the modem bridge.
- NF-REQ-005 lists flow control as pure logic for host tests. It stays testable inside the bridge.

## Alternatives

- Keep `flow control` as its own block in the autopilot driver: one extra layer for one user.
- Merge it into the control channel: the channel would then need to know the bridge's buffer levels.

## Requirements

F-REQ-002, NF-REQ-005
