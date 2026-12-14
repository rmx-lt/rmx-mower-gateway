# Interface diagram

Generated from .espstack/architecture/brief/world.yaml and .espstack/architecture/manifest by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

Each feature and core group with its api headers and its components; an arrow from a user to the header it uses, a dashed arrow from a header to the headers it includes, a thick arrow from the component that implements an api header to it.

```mermaid
flowchart LR
  subgraph e_modem_bridge["modem bridge (feature)"]
    h_modem_bridge["modem_bridge.h"]
    subgraph n_flow_control["flow control"]
      h_flow_control["flow_control.h"]
    end
    subgraph n_modem_data_driver["modem data driver"]
      h_modem_data_driver["modem_data_driver.h"]
      h_modem_data_driver_rx["modem_data_driver_rx.h"]
      h_modem_data_driver_tx["modem_data_driver_tx.h"]
    end
    subgraph n_to_autopilot_buffer["to autopilot buffer"]
      h_to_autopilot_buffer["to_autopilot_buffer.h"]
    end
    n_to_modem_buffer["to modem buffer"]
  end
  subgraph e_modem_control["modem control (feature)"]
    h_modem_control["modem_control.h"]
    n_modem_controller["modem controller"]
    subgraph n_modem_operation_driver["modem operation driver"]
      h_modem_operation_driver["modem_operation_driver.h"]
    end
  end
  subgraph e_led["led (feature)"]
    h_led["led.h"]
    n_led_controller["led controller"]
    subgraph n_led_driver["led driver"]
      h_led_driver["led_driver.h"]
    end
  end
  subgraph e_autopilot_link["autopilot link (core)"]
    h_autopilot_link["autopilot_link.h"]
    h_autopilot_link_data_in["autopilot_link_data_in.h"]
    h_autopilot_link_data_out["autopilot_link_data_out.h"]
    h_autopilot_link_flow["autopilot_link_flow.h"]
    h_autopilot_link_modem["autopilot_link_modem.h"]
    h_autopilot_link_led["autopilot_link_led.h"]
    h_autopilot_link_status["autopilot_link_status.h"]
    n_control_channel["control channel"]
    subgraph n_framing["framing"]
      h_framing["framing.h"]
    end
    n_modem_channel["modem channel"]
  end
  n_main["main"]
  n_control_channel --> h_framing
  n_flow_control --> h_autopilot_link_flow
  n_led_controller --> h_led_driver
  n_led_controller --> h_autopilot_link_led
  n_led_controller --> h_autopilot_link_status
  n_main --> h_modem_control
  n_main --> h_autopilot_link
  n_main --> h_led
  n_main --> h_modem_bridge
  n_modem_channel --> h_framing
  n_modem_controller --> h_modem_operation_driver
  n_modem_controller --> h_autopilot_link_modem
  n_modem_controller --> h_autopilot_link_status
  n_to_autopilot_buffer --> h_modem_data_driver_rx
  n_to_autopilot_buffer --> h_autopilot_link_data_out
  n_to_modem_buffer --> h_autopilot_link_data_in
  n_to_modem_buffer --> h_modem_data_driver_tx
  n_to_modem_buffer --> h_flow_control
  n_to_modem_buffer --> h_to_autopilot_buffer
  n_to_modem_buffer ==>|implements| h_modem_bridge
  n_modem_controller ==>|implements| h_modem_control
  n_led_controller ==>|implements| h_led
  n_framing ==>|implements| h_autopilot_link
  n_modem_channel ==>|implements| h_autopilot_link_data_in
  n_modem_channel ==>|implements| h_autopilot_link_data_out
  n_control_channel ==>|implements| h_autopilot_link_flow
  n_control_channel ==>|implements| h_autopilot_link_modem
  n_control_channel ==>|implements| h_autopilot_link_led
  n_control_channel ==>|implements| h_autopilot_link_status
  h_modem_data_driver_rx -.-> h_modem_data_driver
  h_modem_data_driver_tx -.-> h_modem_data_driver
  classDef entry fill:none,stroke:#888,stroke-dasharray:3 3
  class e_modem_bridge,e_modem_control,e_led,e_autopilot_link entry
  classDef api stroke:#58a6ff,stroke-width:2px
  class h_modem_bridge,h_modem_control,h_led,h_autopilot_link,h_autopilot_link_data_in,h_autopilot_link_data_out,h_autopilot_link_flow,h_autopilot_link_modem,h_autopilot_link_led,h_autopilot_link_status api
  classDef main stroke-width:3px
  class n_main main
```
