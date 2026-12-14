# Software block diagram

Generated from .espstack/architecture/brief/world.yaml and .espstack/architecture/manifest by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

From the hardware to the product function.

```mermaid
flowchart TD
  subgraph n_sim7600["SIM7600G-H modem"]
    a_sim7600_uart_modem["data link"]
    a_sim7600_gpio_modem["operation<hr/>power<br/>radio<br/>sleep<br/>status"]
  end
  subgraph n_user_led["user LED"]
    a_user_led_gpio_led["light"]
  end
  subgraph n_autopilot_board["autopilot board"]
    a_autopilot_board_uart_bridge["messages"]
  end
  subgraph cpu_box["ESP32-WROVER-E"]
    n_uart_modem["UART1"]
    n_gpio_modem["GPIO 4, 25, 32, 34"]
    n_gpio_led["GPIO 12"]
    n_uart_bridge["UART2"]
    subgraph n_controller["controller"]
      subgraph n_modem_bridge["modem bridge"]
        n_flow_control["flow control"]
        n_to_autopilot_buffer["to autopilot buffer"]
        n_to_modem_buffer["to modem buffer"]
        p_n_flow_control[" "]
        n_flow_control ~~~ n_to_modem_buffer
        n_to_autopilot_buffer ~~~ p_n_flow_control
      end
      n_led_controller["led controller<hr/>LED commands"]
      n_modem_controller["modem controller<hr/>pin commands<br/>status reports<br/>start notice"]
      p_n_modem_bridge[" "]
      n_modem_bridge ~~~ n_modem_controller
      n_led_controller ~~~ p_n_modem_bridge
    end
    n_modem_data["modem data"]
    n_modem_operation["modem operation"]
    n_led["led"]
    subgraph n_autopilot_driver["autopilot driver"]
      subgraph n_channels["channels"]
        n_control_channel["control channel"]
        n_modem_channel["modem channel"]
        n_control_channel ~~~ n_modem_channel
      end
      n_framing["framing"]
      n_channels ~~~ n_framing
    end
  end
  a_sim7600_uart_modem --- n_uart_modem
  a_sim7600_gpio_modem --- n_gpio_modem
  a_user_led_gpio_led --- n_gpio_led
  a_autopilot_board_uart_bridge --- n_uart_bridge
  n_uart_bridge --- n_autopilot_driver
  n_gpio_led --- n_led
  n_uart_modem --- n_modem_data
  n_gpio_modem --- n_modem_operation
  n_autopilot_driver --- n_controller
  n_controller --- n_led
  n_controller --- n_modem_operation
  n_controller --- n_modem_data
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_modem,n_gpio_modem,n_gpio_led,n_uart_bridge bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class n_modem_data,n_modem_operation,n_led driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class n_controller,n_modem_bridge,n_channels owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class n_autopilot_driver owner_driver
  classDef device fill:none,stroke:#888
  class n_sim7600,a_sim7600_uart_modem,a_sim7600_gpio_modem,n_user_led,a_user_led_gpio_led,n_autopilot_board,a_autopilot_board_uart_bridge device
  classDef pad fill:none,stroke:none
  class p_n_flow_control,p_n_modem_bridge pad
```
