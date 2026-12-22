# Mower-Gateway-Architecture

The structure of the gateway firmware, the modem bridge. The source of truth is [`.espstack/architecture/`](https://github.com/rmx-lt/rmx-mower-gateway/tree/development/.espstack/architecture) in this repo. This page is a short guide to it. All 12 components and `main/` have code (rmx-mower-gateway#137 and #138). The status and what is verified are in [Mower-Gateway](Mower-Gateway) §1. The structure of the earlier full gateway is at the tag [`gateway-full-final`](https://github.com/rmx-lt/rmx-mower-gateway/blob/gateway-full-final/wiki/Mower-Gateway-Architecture.md).

## 1. Files

| Path | Holds |
|---|---|
| `brief/brief.md` | Purpose, scenarios SC-01 to SC-05, out of scope, glossary |
| `brief/world.yaml` | The board, its buses and pins, the autopilot and the modem, the interfaces |
| `brief/requirements.md` | `F-REQ-nnn` and `NF-REQ-nnn` |
| `draft/` | The five hand-drawn diagrams |
| `manifest/` | The architecture as code: `layers.yaml`, `subsystems.yaml`, `features.yaml`, `aspects.yaml`, `concurrency.yaml` (the tasks, without their numbers) and `components/<id>.yaml` |
| `diagrams/` | The diagrams generated from the manifest. They match the drafts |

The espstack tools check the files: `validate_brief.py`, `validate_manifest.py`, `check_records.py`, `generate_diagrams.py`, `hub_links.py` and `check_architecture.py`. An ID is the name in snake_case, for example the component `modem_controller`.

## 2. Layers and parts

| Layer | Parts |
|---|---|
| Product functions | The `controller` with the `modem_bridge` (`to_modem_buffer`, `to_autopilot_buffer`, `flow_control`), the `modem_controller` and the `led_controller` |
| Drivers | One driver per device: the `modem_data_driver` (UART1), the `modem_operation_driver` (modem pins), the `led_driver`, and the `autopilot_driver` with its `channels` (`modem_channel`, `control_channel`) and `framing` |
| Communication | UART1, UART2 and the GPIOs |

There are three layers. The task watchdog of ESP-IDF restarts the gateway when a task stops. The frame format keeps the COBS and CRC-16 of the old `rmx_codec` (at the tag `gateway-full-final`) with a channel byte, in code written new (the host tests `test/test_frame_codec` cover it).

## 3. Code paths and feature apis

The code is grouped in three features and one core group (`manifest/features.yaml`). The folders come from the manifest:

| Entry | Kind | Requirements | Components | Api headers |
|---|---|---|---|---|
| `autopilot_link` | core | F-REQ-007, F-REQ-008, F-REQ-012 | `framing`, `modem_channel`, `control_channel` | `autopilot_link_data_in.h`, `autopilot_link_data_out.h`, `autopilot_link_flow.h`, `autopilot_link_modem.h`, `autopilot_link_led.h`, `autopilot_link_status.h` |
| `modem_bridge` | feature | F-REQ-001, F-REQ-002 | `to_modem_buffer`, `to_autopilot_buffer`, `flow_control`, `modem_data_driver` | `modem_bridge.h` |
| `modem_control` | feature | F-REQ-003, F-REQ-004, F-REQ-010, F-REQ-011 | `modem_controller`, `modem_operation_driver` | `modem_control.h` |
| `led` | feature | F-REQ-005 | `led_controller`, `led_driver` | `led.h` |

- A component lives in `components/features/<feature>/impl/<id>/` or `components/core/autopilot_link/impl/<id>/`. Its interface headers are in its `include/` folder and only components of the same entry use them.
- The api headers of an entry are in the header-only component `components/<features|core>/<entry>/<entry>_api/include/`. Other entries and `main/` include only those. Each api header has a `<header>_init` that is safe to call twice. The board tools prove it ([Mower-Gateway-Tools](Mower-Gateway-Tools#double-call-checks)).
- The `autopilot_link` api has one header per user and job. The link calls the features only through handlers they register, in its RX task. The control channel holds the STATUS byte. It answers VERSION_GET itself, with a text that the build writes ([Firmware version](Mower-Gateway-Tools#firmware-version)).
- `main/` holds only `app_main`. It calls `modem_control_init`, `led_init`, `modem_bridge_init`, then `modem_control_send_started`.
- The top-level `CMakeLists.txt` finds the folders with the espstack glob and builds only what `main/` requires (`MINIMAL_BUILD`). Each component has a `CMakeLists.txt` whose `REQUIRES` the check compares with the manifest (`idf_requires`, the api components it uses, the components whose interface it uses).
- The frame codec, the control messages and the flow-control thresholds are in files with no ESP-IDF header, for host tests (NF-REQ-005).

## 4. Architecture check in CI

The workflow `.github/workflows/espstack.yml` calls the reusable espstack workflow (`jRmx0/plugins/.github/workflows/espstack.yml@development`, from the plugins repo where espstack lives in `plugins/espstack/`) on every PR, so it always runs the newest checks. `check_architecture.py` compares the code with the manifest. A component with no `.c` file is `missing`, which passes. A violation fails the run: for example an include of a header that the component does not list in `uses`, a header the manifest does not declare, or a function name against the rules. The run prints `12 of 12 components have code, 0 violations`. The check is not a required check yet.

The priority and stack size of every task are in `main/tasks_config.h`, in priority order (RULE-044). `app_main` passes them to `modem_control_init`, `autopilot_link_init` and `modem_bridge_init`, and no component holds its own. `autopilot_link_init` (in `autopilot_link.h`) opens UART2 and starts the link's two tasks. The other `autopilot_link_*_init` functions only take their channel. `app_main` starts the components that own a task first: `autopilot_link_init`, then `modem_control_init` (the safe pins), then `modem_bridge_init`. Then `led_init` and STARTED. The link runs before any task that sends, so no message is lost at start.

`.espstack/plugin-version` holds the espstack version that the gateway follows, one line (0.1.48 since rmx-mower-gateway#150). When the plugin is newer, `/espstack:esp-mode` runs the playbook `arch-upgrade` before any other work: the six checks, a review of the rules against the manifest and the code, the CI caller, the build and the host tests, then the new stamp.

## 5. Bridge link

The frames, the channels, the control messages, flow control and the start notice are in [Mower-Protocol §14](Mower-Protocol#14-bridge-link-uart). Both firmwares build against that section.

## 6. The firmware at run time

The buffers and the polls (rmx-mower-gateway#138):

| Part | Size or time | Why |
|---|---|---|
| To-modem buffer (`to_modem_buffer`) | 8192 bytes, a FreeRTOS stream buffer | PAUSE at 2048 bytes free leaves room for the 1024 bytes the autopilot can still send (§14.4). RESUME at 4096 free leaves 350 ms of modem UART work, so UART1 never runs dry while the autopilot starts to send again. |
| To-autopilot path (`to_autopilot_buffer`) | UART1 RX ring 4096 bytes, reads of up to 512 bytes | The modem cannot be paused. The task waits for the link and drops no byte. |
| STATUS poll (`modem_controller`) | 10 ms | A change of the STATUS input goes out as STATUS within about 10 ms (F-REQ-004). |
| PWRKEY pulse | 1 ms ticks (`CONFIG_FREERTOS_HZ=1000`) | The task `modem_control` times the pulse. STATUS goes out at its end. |

The start log, verified on the board (COM6) on 2026-12-07 with the modem on. The modem stayed on (STATUS 1) across two ESP32 resets, and no task watchdog fired in 65 s:

```
I (1211) main_task: Calling app_main()
I (1216) modem_control: pins: PWRKEY 0, FLIGHT 1, DTR 0; STATUS 1
I (1221) main: started
I (1222) main_task: Returned from app_main()
```

`main: started` comes after STARTED was queued on UART2.

Verified on the board with a mocked autopilot, 2026-12-07 (rmx-mower-gateway#140, [Mower-Gateway-Tools](Mower-Gateway-Tools#board-check-with-a-mocked-autopilot)): STARTED is the first control frame, the control messages and the pins work, modem bytes pass unchanged, and flow control loses no byte. Verified on the real UART2 wire with `tools/wire_test`, 2026-12-15 (rmx-mower-gateway#150, [Mower-Gateway-Tools](Mower-Gateway-Tools#wire-test)): STARTED, the control messages, the drop of damaged frames, flow control, the rate and the delay. Not verified: the real autopilot firmware (rmx-mower-autopilot#16).

`modem_data_driver` sets the receive threshold of UART1 to 16 bytes. With ESP-IDF's default of 120, the first byte of each batch waits 10 ms in a steady stream, which breaks NF-REQ-003.
