# Organigram

Generated from .esp-architecture/brief/world.yaml and .esp-architecture/manifest/architecture.yaml by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

Who directs whom, from the top down (`depends_on`). Shared, more than one boss: cch, frm.

```mermaid
flowchart TD
  n_main["main"]
  subgraph n_ctr["controller"]
    subgraph n_brg["modem bridge"]
      n_tom["to-modem buffer"]
      n_toa["to-autopilot buffer"]
      n_bflw["flow control"]
    end
    n_mctr["modem controller"]
    n_lctr["LED controller"]
  end
  n_mdl["modem data driver"]
  n_mop["modem operation driver"]
  n_ldrv["LED driver"]
  subgraph n_apd["autopilot driver"]
    subgraph n_chn["channels"]
      n_mch["modem channel"]
      n_cch["control channel"]
    end
    n_frm["framing"]
  end
  n_uart_modem["UART1"]
  n_gpio_modem["GPIO 4, 25, 32, 34"]
  n_gpio_led["GPIO 12"]
  n_uart_bridge["UART2"]
  n_main --> n_ctr
  n_mctr --> n_mop
  n_mctr --> n_cch
  n_lctr --> n_ldrv
  n_lctr --> n_cch
  n_mch --> n_frm
  n_cch --> n_frm
  n_mdl --> n_uart_modem
  n_mop --> n_gpio_modem
  n_ldrv --> n_gpio_led
  n_frm --> n_uart_bridge
  n_brg --> n_mdl
  n_brg --> n_mch
  n_brg --> n_cch
  classDef main stroke-width:3px
  class n_main main
  classDef driver stroke:#3fb950,stroke-width:2px
  class n_mdl,n_mop,n_ldrv driver
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_modem,n_gpio_modem,n_gpio_led,n_uart_bridge bus
  classDef shared stroke:#d98e04,stroke-width:2px
  class n_cch,n_frm shared
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class n_ctr,n_brg,n_chn owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class n_apd owner_driver
```
