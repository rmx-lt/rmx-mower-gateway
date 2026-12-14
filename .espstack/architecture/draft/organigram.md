# Organigram

Hand-drawn with the organigram skill, by its rules; not generated.

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
  elk:
    nodePlacementStrategy: NETWORK_SIMPLEX
---
flowchart TD
  mainb[main]
  subgraph controller["controller"]
    subgraph modem_bridge["modem bridge"]
      to_modem_buffer[to modem buffer]
      to_autopilot_buffer[to autopilot buffer]
      flow_control[flow control]
    end
    modem_controller[modem controller]
    led_controller[led controller]
  end
  subgraph autopilot_driver["autopilot driver"]
    subgraph channels["channels"]
      modem_channel[modem channel]
      control_channel[control channel]
    end
    framing[framing]
  end
  modem_data_driver[modem data driver]
  modem_operation_driver[modem operation driver]
  led_driver[led driver]
  u2[UART2]
  u1[UART1]
  gm["GPIO 4, 25, 32, 34"]
  gl[GPIO 12]

  mainb --> modem_controller & led_controller & to_modem_buffer
  to_modem_buffer --> to_autopilot_buffer & flow_control & modem_data_driver & modem_channel
  to_autopilot_buffer --> modem_data_driver & modem_channel
  flow_control --> control_channel
  modem_controller --> modem_operation_driver & control_channel
  led_controller --> led_driver & control_channel
  modem_channel & control_channel --> framing
  framing --> u2
  modem_data_driver --> u1
  modem_operation_driver --> gm
  led_driver --> gl

  classDef main stroke-width:3px
  classDef driver stroke:#3fb950,stroke-width:2px
  classDef bus stroke:#58a6ff,stroke-width:2px
  classDef shared stroke:#d98e04,stroke-width:2px
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class mainb main
  class modem_data_driver,modem_operation_driver,led_driver driver
  class u1,gm,gl,u2 bus
  class control_channel,framing,modem_channel,modem_data_driver shared
  class controller,modem_bridge,channels owner
  class autopilot_driver owner_driver
```

## Shared boxes

Arrows start and end on components, because each header belongs to one component (DEC-009). `main` starts the three features through their api headers, and the to-modem buffer starts the rest of the modem bridge.

- `control channel` has three users: the modem controller, the LED controller and the modem bridge (its flow control, DEC-002). It has one TX queue.
- `framing` has two users: the modem channel and the control channel. One TX task sends the frames, control frames before modem bytes.
- `modem channel` has two users: the to-modem buffer takes the bytes from the autopilot, the to-autopilot buffer sends the bytes to the autopilot. Each uses one direction only.
- `modem data driver` has two users: the to-autopilot buffer reads UART1, the to-modem buffer writes it. Each uses one direction only; opening it twice does nothing the second time.
