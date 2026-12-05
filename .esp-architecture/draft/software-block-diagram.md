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
    subgraph mdrv["modem driver"]
      mdl["data link"]
      mop["operation"]
      mdl ~~~ mop
    end
    ldrv["LED driver"]
    subgraph ctr["controller"]
      subgraph brg["modem bridge"]
        tom["to-modem buffer"]
        toa["to-autopilot buffer"]
      end
      mctr["modem controller<hr/>pin commands<br/>status reports<br/>start notice"]
      lctr["LED controller<hr/>LED commands"]
      brg ~~~ mctr
      brg ~~~ lctr
    end
    subgraph apd["autopilot driver"]
      subgraph chn["channels"]
        mch["modem channel"]
        cch["control channel"]
      end
      frm["framing"]
      flw["flow control"]
      chn ~~~ frm
      chn ~~~ flw
    end
    u2["UART2"]
  end
  subgraph ap["<b>autopilot board</b>"]
    amsg["messages"]
  end
  mdata --- u1 --- mdrv
  mctl --- gm --- mdrv
  lparts --- gl --- ldrv
  mdrv --- ctr
  ldrv --- ctr
  ctr --- apd
  apd --- u2 --- amsg
  classDef bus stroke:#58a6ff,stroke-width:2px
  class u1,gm,gl,u2 bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class ldrv driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class ctr,brg,chn owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class apd,mdrv owner_driver
  classDef device fill:none,stroke:#888
  class modem,mctl,mdata,led,lparts,ap,amsg device
```
