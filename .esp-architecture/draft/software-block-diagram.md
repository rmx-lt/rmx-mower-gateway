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
  subgraph usb["<b>USB-UART bridge</b>"]
    uparts["console"]
  end
  subgraph cpu["<b>ESP32-WROVER-E</b>"]
    u1["UART1"]
    gm["GPIO 4, 25,<br/>32, 34"]
    gl["GPIO 12"]
    u0["UART0"]
    mdrv["modem driver"]
    ldrv["LED driver"]
    con["console driver"]
    subgraph brg["<div style='text-align:center'>modem bridge<br/><span style='color:#d29922'>Ⓒ</span> <span style='color:#db61a2'>Ⓦ</span></div>"]
      tom["to-modem buffer"]
      toa["to-autopilot buffer"]
      tom ~~~ toa
    end
    ctl["control handler<br/><span style='color:#d29922'>Ⓒ</span> <span style='color:#db61a2'>Ⓦ</span><hr/>pin commands<br/>LED commands<br/>status reports<br/>start notice<br/>counter reads"]
    cnt["<span style='color:#d29922'>Ⓒ</span> counters<hr/>bad frames<br/>dropped bytes<br/>dropped log lines<br/>pauses"]
    logb["<span style='color:#a371f7'>Ⓛ</span> log<br/><span style='color:#d29922'>Ⓒ</span><hr/>capture<br/>buffer"]
    subgraph esp["<div style='text-align:center'>ESP32 driver<br/><span style='color:#a371f7'>Ⓛ</span></div>"]
      rst["restart"]
      live["<span style='color:#db61a2'>Ⓦ</span> task check"]
      rst ~~~ live
    end
    subgraph apd["<div style='text-align:center'>autopilot driver<br/><span style='color:#d29922'>Ⓒ</span> <span style='color:#a371f7'>Ⓛ</span> <span style='color:#db61a2'>Ⓦ</span></div>"]
      frm["framing"]
      chn["channels"]
      flw["flow control"]
      ver["link version"]
      frm ~~~ flw
      chn ~~~ ver
    end
    u2["UART2"]
  end
  subgraph ap["<b>autopilot board</b>"]
    amsg["messages"]
  end
  mdata --- u1 --- mdrv
  mctl --- gm --- mdrv
  lparts --- gl --- ldrv
  uparts --- u0 --- con
  mdrv --- brg
  mdrv --- ctl
  ldrv --- ctl
  con --- logb
  brg --- apd
  ctl --- apd
  logb --- apd
  apd --- u2 --- amsg
  classDef bus stroke:#58a6ff,stroke-width:2px
  class u1,gm,gl,u0,u2 bus
  classDef driver stroke:#3fb950,stroke-width:2px
  class mdrv,ldrv driver
  classDef system_driver stroke:#3fb950,stroke-width:2px,stroke-dasharray:9 6
  class con system_driver
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  class brg owner
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class apd,esp owner_driver
  classDef shared_1 stroke:#d29922,stroke-width:2px,stroke-dasharray:3 3
  class cnt shared_1
  classDef shared_2 stroke:#a371f7,stroke-width:2px,stroke-dasharray:3 3
  class logb shared_2
  classDef shared_3 stroke:#db61a2,stroke-width:2px,stroke-dasharray:3 3
  class live shared_3
  classDef device fill:none,stroke:#888
  class modem,mctl,mdata,led,lparts,usb,uparts,ap,amsg device
```
