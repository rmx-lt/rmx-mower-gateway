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
  subgraph ctr["controller"]
    subgraph brg["modem bridge"]
      tom[to-modem buffer]
      toa[to-autopilot buffer]
      bflw[flow control]
    end
    mctr[modem controller]
    lctr[LED controller]
  end
  subgraph apd["autopilot driver"]
    subgraph chn["channels"]
      mch[modem channel]
      cch[control channel]
    end
    frm[framing]
  end
  subgraph mdrv["modem driver"]
    mdl[data link]
    mop[operation]
  end
  ldrv[LED driver]
  u2[UART2]
  u1[UART1]
  gm["GPIO 4, 25, 32, 34"]
  gl[GPIO 12]

  mainb --> ctr
  brg --> mdl & mch & cch
  mctr --> mop & cch
  lctr --> ldrv & cch
  mch & cch --> frm
  frm --> u2
  mdl --> u1
  mop --> gm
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
  class ctr,brg,chn owner
  class apd,mdrv owner_driver
```

## Shared boxes

- `control channel` has three users: the modem controller, the LED controller and the modem bridge (its flow control, DEC-002). It has one TX queue.
- `framing` has two users: the modem channel and the control channel. One TX task sends the frames, control frames before modem bytes.
