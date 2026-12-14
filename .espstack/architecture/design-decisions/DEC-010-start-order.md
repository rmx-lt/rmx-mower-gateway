# DEC-010 The start order in main

## Context

At start, the modem pins must reach the safe state before anything else happens (F-REQ-011). STARTED tells the autopilot that the gateway is ready again (F-REQ-010, wiki Mower-Protocol §14.5): after it, the autopilot sends STATUS_GET, commands and modem bytes. A frame that arrives before its handler is registered is lost.

## Decision

`app_main` calls, in this order:

1. `modem_control_init`: the modem operation driver opens in the safe state, then the pin-command handlers are registered.
2. `led_init`: the LED driver opens with the LED off, then the LED_SET handler is registered.
3. `modem_bridge_init`: the modem UART, both buffers and the modem channel receiver.
4. `modem_control_send_started`: sends STARTED.

Each `_init` is safe to call twice. The task watchdog comes from the configuration (DEC-006); `app_main` adds no block for it.

## Alternatives

- `modem_control_init` sends STARTED itself: the pins are safe first, but STARTED then goes out before the LED and the bridge can take commands and bytes. Or `modem_control_init` runs last, and the pins wait for the other features.

## Requirements

F-REQ-010, F-REQ-011, NF-REQ-001
