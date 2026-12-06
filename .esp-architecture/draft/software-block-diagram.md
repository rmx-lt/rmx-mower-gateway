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
    mddrv["modem data driver"]
    modrv["modem operation driver"]
    ldrv["LED driver"]
    subgraph ctr["controller"]
      subgraph brg["modem bridge"]
        tom["to-modem buffer"]
        toa["to-autopilot buffer"]
        bflw["flow control"]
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
      chn ~~~ frm
    end
    u2["UART2"]
  end
  subgraph ap["<b>autopilot board</b>"]
    amsg["messages"]
  end
  mdata --- u1 --- mddrv
  mctl --- gm --- modrv
  lparts --- gl --- ldrv
  mddrv --- ctr
  modrv --- ctr
  ldrv --- ctr
  ctr --- apd
  apd --- u2 --- amsg
  classDef bus stroke:#58a6ff,stroke-width:2px
  class u1,gm,gl,u2 bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class mddrv,modrv,ldrv driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class ctr,brg,chn owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class apd owner_driver
  classDef device fill:none,stroke:#888
  class modem,mctl,mdata,led,lparts,ap,amsg device
```
