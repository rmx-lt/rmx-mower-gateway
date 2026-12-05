# Organigram

Hand-drawn with the organigram skill, by its rules; not generated.

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
  elk:
    nodePlacementStrategy: NETWORK_SIMPLEX
---
flowchart TD
  mainb[main]
  brg[modem bridge]
  ctl[control handler]
  subgraph apd["autopilot driver"]
    flw[flow control]
    subgraph chn["channels"]
      mch[modem channel]
      cch[control channel]
    end
    frm[framing]
  end
  subgraph mdrv["modem driver"]
    mdat[data link]
    mpin[operation]
  end
  ldrv[LED driver]
  u2[UART2]
  u1[UART1]
  gm["GPIO 4, 25, 32, 34"]
  gl[GPIO 12]

  mainb --> brg & ctl
  brg --> mdat & mch & flw
  ctl --> mpin & ldrv & cch
  flw --> cch
  mch & cch --> frm
  frm --> u2
  mdat --> u1
  mpin --> gm
  ldrv --> gl

  classDef main stroke-width:3px
  classDef driver stroke:#3fb950,stroke-width:2px
  classDef bus stroke:#58a6ff,stroke-width:2px
  classDef shared stroke:#d98e04,stroke-width:2px
  classDef owner fill:#8884,stroke:#aaa,stroke-width:2px
  classDef owner_driver fill:#8884,stroke:#3fb950,stroke-width:2px
  class mainb main
  class ldrv driver
  class u1,gm,gl,u2 bus
  class cch,frm shared
  class chn owner
  class apd,mdrv owner_driver
```
