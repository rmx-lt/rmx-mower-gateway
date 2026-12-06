# Mower-Gateway-Architecture

The structure of the gateway firmware, the modem bridge. The source of truth is [`.esp-architecture/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/.esp-architecture) in this repo. This page is a short guide to it. The repo has no firmware yet: the rewrite is [rmx-mower-gateway#133](https://github.com/rmx-lt/rmx-mower-gateway/issues/133). The structure of the full gateway is at the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Architecture.md).

## 1. Files

| Path | Holds |
|---|---|
| `brief/brief.md` | Purpose, scenarios SC-01 to SC-05, out of scope, glossary |
| `brief/world.yaml` | The board, its buses and pins, the autopilot and the modem, the interfaces |
| `brief/requirements.md` | `F-REQ-nnn` and `NF-REQ-nnn` |
| `draft/` | The five hand-drawn diagrams |
| `manifest/architecture.yaml` | The architecture as code: layers, subsystems, components |
| `diagrams/` | The diagrams generated from the manifest. They match the drafts |
| `design-decisions/` | DEC-001 to DEC-007 |

The esp-architecture tools check the files: `validate_brief.py`, `validate_manifest.py`, `check_records.py`, `generate_diagrams.py` and `compare_diagrams.py`.

## 2. Layers and parts

| Layer | Parts |
|---|---|
| Product functions | The `controller` (DEC-001) with the `modem bridge` (to-modem buffer, to-autopilot buffer, flow control, DEC-002), the `modem controller` and the `LED controller` |
| Drivers | One driver per device (DEC-004): the `modem data driver` (UART1), the `modem operation driver` (modem pins), the `LED driver`, and the `autopilot driver` with its `channels` (modem channel, control channel) and `framing` (DEC-003) |
| Communication | UART1, UART2 and the GPIOs |

There are three layers (DEC-005). The task watchdog of ESP-IDF restarts the gateway when a task stops (DEC-006). The frame format reuses the COBS and CRC-16 code of `components/rmx_codec` (now at the tag `gateway-full-final`) with a channel byte (DEC-007).

## 3. Bridge link

The frames, the channels, the control messages, flow control and the start notice are in [Mower-Protocol §14](Mower-Protocol#14-bridge-link-uart). Both firmwares build against that section.
