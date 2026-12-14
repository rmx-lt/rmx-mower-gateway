# Organigram

Generated from .espstack/architecture/brief/world.yaml and .espstack/architecture/manifest by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

Who directs whom, from the top down (the headers each component uses). Shared, more than one boss: framing, control_channel, modem_data_driver, modem_channel.

```mermaid
flowchart TD
  n_main["main"]
  subgraph n_controller["controller"]
    subgraph n_modem_bridge["modem bridge"]
      n_flow_control["flow control"]
      n_to_autopilot_buffer["to autopilot buffer"]
      n_to_modem_buffer["to modem buffer"]
    end
    n_led_controller["led controller"]
    n_modem_controller["modem controller"]
  end
  n_modem_data_driver["modem data driver"]
  n_modem_operation_driver["modem operation driver"]
  n_led_driver["led driver"]
  subgraph n_autopilot_driver["autopilot driver"]
    subgraph n_channels["channels"]
      n_control_channel["control channel"]
      n_modem_channel["modem channel"]
    end
    n_framing["framing"]
  end
  n_uart_bridge["UART2"]
  n_gpio_led["GPIO 12"]
  n_uart_modem["UART1"]
  n_gpio_modem["GPIO 4, 25, 32, 34"]
  n_control_channel --> n_framing
  n_flow_control --> n_control_channel
  n_led_controller --> n_led_driver
  n_led_controller --> n_control_channel
  n_main --> n_modem_controller
  n_main --> n_framing
  n_main --> n_led_controller
  n_main --> n_to_modem_buffer
  n_modem_channel --> n_framing
  n_modem_controller --> n_modem_operation_driver
  n_modem_controller --> n_control_channel
  n_to_autopilot_buffer --> n_modem_data_driver
  n_to_autopilot_buffer --> n_modem_channel
  n_to_modem_buffer --> n_modem_channel
  n_to_modem_buffer --> n_modem_data_driver
  n_to_modem_buffer --> n_flow_control
  n_to_modem_buffer --> n_to_autopilot_buffer
  n_framing --> n_uart_bridge
  n_led_driver --> n_gpio_led
  n_modem_data_driver --> n_uart_modem
  n_modem_operation_driver --> n_gpio_modem
  classDef main stroke-width:3px
  class n_main main
  classDef driver stroke:#3fb950,stroke-width:2px
  class n_modem_data_driver,n_modem_operation_driver,n_led_driver driver
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_bridge,n_gpio_led,n_uart_modem,n_gpio_modem bus
  classDef shared stroke:#d98e04,stroke-width:2px
  class n_framing,n_control_channel,n_modem_data_driver,n_modem_channel shared
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class n_controller,n_modem_bridge,n_channels owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class n_autopilot_driver owner_driver
```

| Task | Component | Purpose |
|---|---|---|
| `framing_rx` | framing | Reads UART2, checks the frames and calls the receiver of their channel. |
| `framing_tx` | framing | Sends the frames on UART2, control frames before modem frames. |
| `to_modem` | to_modem_buffer | Writes the to-modem buffer to UART1 and updates the flow control. |
| `to_autopilot` | to_autopilot_buffer | Reads UART1 into the to-autopilot buffer and sends it on the modem channel. |
| `modem_control` | modem_controller | Does the PWRKEY pulses and polls STATUS for changes. |
