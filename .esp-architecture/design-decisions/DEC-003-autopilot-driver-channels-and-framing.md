# DEC-003 The autopilot driver: two channels over one framing

## Context

The bridge link carries the modem bytes and the control messages on one UART (UART2), with TX and RX only. Three users send on the control channel: the modem controller, the LED controller and the modem bridge (flow control, DEC-002). Both channels share the UART. The organigram marks the control channel and the framing as shared (ORG-05).

## Decision

The `autopilot driver` owns `channels` (`modem channel`, `control channel`) and `framing`.

- `framing` builds and checks the frames: each frame names its channel and has a CRC. It drops a damaged frame or one with an unknown channel. One TX task sends all frames, control frames before modem bytes.
- `control channel` has one TX queue for its three users.

The developer agreed the contention handling in the organigram session of issue #131 (2026-12-05).

## Alternatives

- Each channel writes UART2 itself, under a mutex: a long run of modem bytes could hold back a pause message, so the to-modem buffer could overflow.
- Each user of the control channel sends its own frames: three writers on one channel, with no order between them.

## Requirements

F-REQ-007, F-REQ-008, F-REQ-002, NF-REQ-002, NF-REQ-003, NF-REQ-005
