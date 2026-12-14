# DEC-005 Three layers: product functions, drivers, communication

## Context

The layering diagram is built from the communication boxes up (LAY-02). Above the buses and pins, each box is either a device driver or a part of the controller.

## Decision

The firmware has three layers, from the top:

- `product functions`: the modem bridge, the modem controller and the LED controller (DEC-001).
- `drivers`: the modem driver's parts, the LED driver and the autopilot driver (DEC-003, DEC-004).
- `communication`: UART1, UART2, the modem pins and GPIO 12.

The developer approved this in the layering diagram session of issue #131 (2026-12-06).

## Alternatives

- A fourth layer for flow control between the drivers and the product functions: one layer for one box, removed by DEC-002.

## Requirements

F-REQ-001, F-REQ-003, F-REQ-005, F-REQ-007, NF-REQ-005
