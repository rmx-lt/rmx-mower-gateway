# Software block diagram

Generated from .esp-architecture/brief/world.yaml and .esp-architecture/manifest/architecture.yaml by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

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
    subgraph n_ctr["controller"]
      subgraph n_brg["modem bridge"]
        n_tom["to-modem buffer"]
        n_toa["to-autopilot buffer"]
        n_bflw["flow control"]
        p_n_tom[" "]
        n_tom ~~~ n_bflw
        n_toa ~~~ p_n_tom
      end
      n_mctr["modem controller<hr/>pin commands<br/>status reports<br/>start notice"]
      n_lctr["LED controller<hr/>LED commands"]
      p_n_brg[" "]
      n_brg ~~~ n_lctr
      n_mctr ~~~ p_n_brg
    end
    n_mdds["modem data driver"]
    n_mods["modem operation driver"]
    n_ldrvs["LED driver"]
    subgraph n_apd["autopilot driver"]
      subgraph n_chn["channels"]
        n_mch["modem channel"]
        n_cch["control channel"]
        n_mch ~~~ n_cch
      end
      n_frm["framing"]
      n_chn ~~~ n_frm
    end
  end
  a_sim7600_uart_modem --- n_uart_modem
  a_sim7600_gpio_modem --- n_gpio_modem
  a_user_led_gpio_led --- n_gpio_led
  a_autopilot_board_uart_bridge --- n_uart_bridge
  n_uart_modem --- n_mdds
  n_gpio_modem --- n_mods
  n_gpio_led --- n_ldrvs
  n_uart_bridge --- n_apd
  n_ctr --- n_mdds
  n_apd --- n_ctr
  n_ctr --- n_mods
  n_ctr --- n_ldrvs
  classDef bus stroke:#58a6ff,stroke-width:2px
  class n_uart_modem,n_gpio_modem,n_gpio_led,n_uart_bridge bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class n_mdds,n_mods,n_ldrvs driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class n_ctr,n_brg,n_chn owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class n_apd owner_driver
  classDef device fill:none,stroke:#888
  class n_sim7600,a_sim7600_uart_modem,a_sim7600_gpio_modem,n_user_led,a_user_led_gpio_led,n_autopilot_board,a_autopilot_board_uart_bridge device
  classDef pad fill:none,stroke:none
  class p_n_tom,p_n_brg pad
```
