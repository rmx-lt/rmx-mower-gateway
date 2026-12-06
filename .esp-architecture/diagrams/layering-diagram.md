# Layering diagram

Generated from .esp-architecture/brief/world.yaml and .esp-architecture/manifest/architecture.yaml by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

Layers from the top; each box joined to what it uses below.

```mermaid
flowchart TD
  subgraph n_product_functions["product functions"]
    n_brg["modem bridge"]
    n_mctr["modem controller"]
    n_lctr["LED controller"]
  end
  subgraph n_drivers["drivers"]
    n_mdl["modem data driver"]
    n_mop["modem operation driver"]
    n_ldrv["LED driver"]
    n_apd["autopilot driver"]
  end
  subgraph n_communication["communication"]
    n_uart_modem["UART1"]
    n_gpio_modem["GPIO 4, 25, 32, 34"]
    n_gpio_led["GPIO 12"]
    n_uart_bridge["UART2"]
  end
  n_product_functions ~~~ n_drivers
  n_drivers ~~~ n_communication
  n_brg --- n_mdl
  n_brg --- n_apd
  n_mctr --- n_mop
  n_mctr --- n_apd
  n_lctr --- n_ldrv
  n_lctr --- n_apd
  n_mdl --- n_uart_modem
  n_mop --- n_gpio_modem
  n_ldrv --- n_gpio_led
  n_apd --- n_uart_bridge
  classDef layer fill:none,stroke:#888,stroke-dasharray:3 3
  class n_product_functions,n_drivers,n_communication layer
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_modem,n_gpio_modem,n_gpio_led,n_uart_bridge bus
  classDef large stroke-width:4px
  class n_apd large
```

| Layer | Holds |
|---|---|
| `product_functions` | The controller's parts, which do the work the autopilot asks for. |
| `drivers` | One driver per device, which adapts its device to a small interface. |
| `communication` | The buses and pins that go off the processor. |
