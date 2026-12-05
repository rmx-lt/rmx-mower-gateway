# Context diagram

Hand-drawn with the context-diagram skill, by its rules; not generated.

```mermaid
flowchart TD
  autopilot[autopilot]
  pc[PC]
  gw[rmx-mower-gateway]
  modem[SIM7600G-H modem]

  autopilot <-- "↓ modem bytes, pin commands,<br>flow control, link version<hr>↑ modem bytes, modem status,<br>flow control, link version,<br>counters, logs" --> gw
  pc <-- "↓ firmware<hr>↑ logs" --> gw
  gw <-- "↓ modem bytes, pin levels<hr>↑ modem bytes, status" --> modem

  classDef subject stroke-width:3px
  classDef device fill:none,stroke:#3fb950,stroke-width:2px
  class gw subject
  class autopilot,pc,modem device
```
