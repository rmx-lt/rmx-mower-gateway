# Layering diagram

Hand-drawn with the layering-diagram skill, by its rules; not generated.

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
  elk:
    considerModelOrder: NODES_AND_EDGES
    forceNodeModelOrder: true
    nodePlacementStrategy: NETWORK_SIMPLEX
---
flowchart TD
  subgraph L1["product functions"]
    led_controller[led controller]
    modem_controller[modem controller]
    modem_bridge[modem bridge]
  end
  subgraph L2["drivers"]
    led_driver[led driver]
    modem_operation_driver[modem operation driver]
    autopilot_driver[autopilot driver]
    modem_data_driver[modem data driver]
  end
  subgraph L3["communication"]
    gl[GPIO 12]
    gm["GPIO 4, 25, 32, 34"]
    u2[UART2]
    u1[UART1]
  end

  led_controller --- led_driver
  led_controller --- autopilot_driver
  modem_controller --- modem_operation_driver
  modem_controller --- autopilot_driver
  modem_bridge --- autopilot_driver
  modem_bridge --- modem_data_driver
  led_driver --- gl
  modem_operation_driver --- gm
  autopilot_driver --- u2
  modem_data_driver --- u1

  classDef layer fill:none,stroke:#888,stroke-dasharray:3 3
  classDef bus stroke:#58a6ff,stroke-width:2px
  classDef large stroke-width:4px
  class L1,L2,L3 layer
  class gl,gm,u2,u1 bus
  class autopilot_driver large
```
