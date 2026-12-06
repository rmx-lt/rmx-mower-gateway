# Software block diagram

Hand-drawn with the software-block-diagram skill, by its rules; not generated.

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
  flowchart:
    subGraphTitleMargin:
      top: 10
      bottom: 4
---
flowchart TD
  subgraph modem["<b>SIM7600G-H modem</b>"]
    mctl["operation<hr/>power<br/>radio<br/>sleep<br/>status"]
    mdata["data link"]
  end
  subgraph led["<b>user LED</b>"]
    lparts["light"]
  end
  subgraph cpu["<b>ESP32-WROVER-E</b>"]
    u1["UART1"]
    gm["GPIO 4, 25,<br/>32, 34"]
    gl["GPIO 12"]
    modem_data_driver["modem data"]
    modem_operation_driver["modem operation"]
    led_driver["led"]
    subgraph controller["controller"]
      subgraph modem_bridge["modem bridge"]
        to_modem_buffer["to modem buffer"]
        to_autopilot_buffer["to autopilot buffer"]
        flow_control["flow control"]
      end
      modem_controller["modem controller<hr/>pin commands<br/>status reports<br/>start notice"]
      led_controller["led controller<hr/>LED commands"]
      modem_bridge ~~~ modem_controller
      modem_bridge ~~~ led_controller
    end
    subgraph autopilot_driver["autopilot driver"]
      subgraph channels["channels"]
        modem_channel["modem channel"]
        control_channel["control channel"]
      end
      framing["framing"]
      channels ~~~ framing
    end
    u2["UART2"]
  end
  subgraph ap["<b>autopilot board</b>"]
    amsg["messages"]
  end
  mdata --- u1 --- modem_data_driver
  mctl --- gm --- modem_operation_driver
  lparts --- gl --- led_driver
  modem_data_driver --- controller
  modem_operation_driver --- controller
  led_driver --- controller
  controller --- autopilot_driver
  autopilot_driver --- u2 --- amsg
  classDef bus stroke:#58a6ff,stroke-width:2px
  class u1,gm,gl,u2 bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class modem_data_driver,modem_operation_driver,led_driver driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class controller,modem_bridge,channels owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class autopilot_driver owner_driver
  classDef device fill:none,stroke:#888
  class modem,mctl,mdata,led,lparts,ap,amsg device
```
