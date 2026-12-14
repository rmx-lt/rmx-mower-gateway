# DEC-009 The autopilot link api: one header per user, registered handlers and one STATUS byte

## Context

The core group `autopilot_link` (framing, modem channel, control channel) serves three features: `modem_bridge`, `modem_control` and `led`. A core group may not call a feature, but the control channel must pass PIN_SET, PWRKEY_PULSE, STATUS_GET and LED_SET to the features, and the modem channel must pass the modem bytes to the bridge. The STATUS message (wiki Mower-Protocol §14.3) holds bits of two features: STATUS, PWRKEY, FLIGHT and DTR of `modem_control`, and the LED of `led`. The architecture check (esp-architecture v0.1.17) needs a `<header>_init` in every api header, and reports a user that does not call every function of a header it uses.

## Decision

- **One api header per user and job.** `autopilot_link_data_in.h` (modem bytes from the autopilot, used by `to_modem_buffer`), `autopilot_link_data_out.h` (modem bytes to the autopilot, `to_autopilot_buffer`), `autopilot_link_flow.h` (PAUSE and RESUME, `flow_control`), `autopilot_link_modem.h` (pin commands and STARTED, `modem_controller`), `autopilot_link_led.h` (LED_SET, `led_controller`) and `autopilot_link_status.h` (STATUS, `modem_controller` and `led_controller`). Each has its own `_init`, safe to call twice, which opens what it needs below. There is no common `autopilot_link.h`: nothing would use only it.
- **Registered handlers.** A feature gives the link a function to call (`_set_receiver`, `_set_handler`, `_set_handlers`). The link calls it in its RX task, with the frame already checked. A handler returns quickly and never blocks: a PWRKEY pulse or a write to the modem UART goes to the feature's own task or buffer.
- **One STATUS byte in the control channel.** `autopilot_link_status_report(mask, levels)` changes the bits under `mask` and sends STATUS. The modem controller reports bits 0 to 3, the LED controller bit 4. On STATUS_GET, the control channel calls the modem controller's `status_get` handler, which reads the pins and reports them. Without that handler it sends the byte it holds.
- **Driver role headers.** The same rule splits the modem data driver: `modem_data_driver.h` (`_open`), `modem_data_driver_rx.h` (`_read`, for `to_autopilot_buffer`) and `modem_data_driver_tx.h` (`_write`, for `to_modem_buffer`). Both role headers include `modem_data_driver.h`, so both users open the driver; the second open does nothing.
- `to_modem_buffer` implements `modem_bridge.h`: `modem_bridge_init` opens the modem data driver, starts the to-modem path and calls `to_autopilot_buffer_start`.

## Alternatives

- One `autopilot_link.h` with every function: every user would include functions it never calls, which the check reports as `unused`.
- The control channel calls the features directly: a core group would use a feature, which the manifest forbids.
- A STATUS sender in `modem_control` that reads the LED from `led.h`: the LED controller must also send STATUS after LED_SET, so `led` and `modem_control` would use each other, a cycle.
- Pull instead of handlers (each feature reads a queue of the link): one more task and one more copy per message, against NF-REQ-003.

## Requirements

F-REQ-001, F-REQ-002, F-REQ-003, F-REQ-004, F-REQ-005, F-REQ-007, F-REQ-008, F-REQ-010, NF-REQ-003
