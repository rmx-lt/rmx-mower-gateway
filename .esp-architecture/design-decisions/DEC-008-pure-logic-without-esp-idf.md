# DEC-008 Pure logic in files without ESP-IDF headers

## Context

NF-REQ-005 asks for host tests in CI of the logic that needs no hardware: the framing, the CRC, the channels and the flow control. Host tests (`pio test -e native`) build with a PC compiler and have no ESP-IDF, FreeRTOS or driver headers. The components that hold this logic also hold tasks, queues and UART calls.

## Decision

Each component with pure logic keeps it in its own source files that include only the C standard library (`stdint.h`, `stdbool.h`, `stddef.h`, `string.h`). The tasks and the driver calls of the component stay in other files and call the pure files.

| Component | Pure files | Logic |
|---|---|---|
| `framing` | `src/frame_codec.c`, `src/frame_codec.h` | COBS encode and decode, CRC-16/CCITT-FALSE, the deframer that splits a byte stream at 0x00 and checks a frame (DEC-007) |
| `control_channel` | `src/control_message.c`, `src/control_message.h` | Encode and decode the control messages of wiki Mower-Protocol §14.3, with the length and range checks (F-REQ-008) |
| `flow_control` | `src/flow_threshold.c`, `src/flow_threshold.h` | From the buffer size and its free space, decide PAUSE, RESUME or nothing (§14.4) |

- These headers are private (in `src/`, not `include/`), so they are not component interfaces. The host tests in `test/` include them by path.
- The public headers of these components (`framing.h`, `flow_control.h`, the `autopilot_link` api) may use `esp_err.h`; the pure files never do.
- A host test builds the pure `.c` files with `-std=c99 -Wall -Wextra -Werror` (`[env:native]` in `platformio.ini`).

## Alternatives

- One pure-logic component (for example `codec`) shared by the three: it crosses the feature `modem_bridge` and the core group `autopilot_link`, and holds three unrelated parts.
- Mock the ESP-IDF headers in the host build: more code to keep, and the tests then depend on the mocks.

## Requirements

NF-REQ-005, F-REQ-002, F-REQ-007, F-REQ-008
