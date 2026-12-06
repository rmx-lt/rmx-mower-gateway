# Layering diagram

Hand-drawn with the layering-diagram skill, by its rules; not generated.

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
  elk:
    considerModelOrder: NODES_AND_EDGES
    forceNodeModelOrder: true
    nodePlacementStrategy: NETWORK_SIMPLEX
---
flowchart TD
  subgraph L1["product functions"]
    lctr[LED controller]
    mctr[modem controller]
    brg[modem bridge]
  end
  subgraph L2["drivers"]
    ldrv[LED driver]
    modrv[modem operation driver]
    apd[autopilot driver]
    mddrv[modem data driver]
  end
  subgraph L3["communication"]
    gl[GPIO 12]
    gm["GPIO 4, 25, 32, 34"]
    u2[UART2]
    u1[UART1]
  end

  lctr --- ldrv
  lctr --- apd
  mctr --- modrv
  mctr --- apd
  brg --- apd
  brg --- mddrv
  ldrv --- gl
  modrv --- gm
  apd --- u2
  mddrv --- u1

  classDef layer fill:none,stroke:#888,stroke-dasharray:3 3
  classDef bus stroke:#58a6ff,stroke-width:2px
  classDef large stroke-width:4px
  class L1,L2,L3 layer
  class gl,gm,u2,u1 bus
  class apd large
```
