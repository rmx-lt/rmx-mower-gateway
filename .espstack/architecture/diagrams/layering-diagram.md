# Layering diagram

Generated from .espstack/architecture/brief/world.yaml and .espstack/architecture/manifest by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

Layers from the top; each box joined to what it uses below.

```mermaid
flowchart TD
  subgraph n_product_functions["product functions"]
    n_modem_bridge["modem bridge"]
    n_led_controller["led controller"]
    n_modem_controller["modem controller"]
  end
  subgraph n_drivers["drivers"]
    n_autopilot_driver["autopilot driver"]
    n_led_driver["led driver"]
    n_modem_data_driver["modem data driver"]
    n_modem_operation_driver["modem operation driver"]
  end
  subgraph n_communication["communication"]
    n_uart_bridge["UART2"]
    n_gpio_led["GPIO 12"]
    n_uart_modem["UART1"]
    n_gpio_modem["GPIO 4, 25, 32, 34"]
  end
  n_product_functions ~~~ n_drivers
  n_drivers ~~~ n_communication
  n_modem_bridge --- n_autopilot_driver
  n_led_controller --- n_led_driver
  n_led_controller --- n_autopilot_driver
  n_modem_controller --- n_modem_operation_driver
  n_modem_controller --- n_autopilot_driver
  n_modem_bridge --- n_modem_data_driver
  n_autopilot_driver --- n_uart_bridge
  n_led_driver --- n_gpio_led
  n_modem_data_driver --- n_uart_modem
  n_modem_operation_driver --- n_gpio_modem
  classDef layer fill:none,stroke:#888,stroke-dasharray:3 3
  class n_product_functions,n_drivers,n_communication layer
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_bridge,n_gpio_led,n_uart_modem,n_gpio_modem bus
  classDef large stroke-width:4px
  class n_autopilot_driver large
```

| Layer | Holds |
|---|---|
| `product_functions` | The controller's parts, which do the work the autopilot asks for. |
| `drivers` | One driver per device, which adapts its device to a small interface. |
| `communication` | The buses and pins that go off the processor. |
