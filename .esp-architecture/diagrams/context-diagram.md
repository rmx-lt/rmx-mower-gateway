# Context diagram

Generated from .esp-architecture/brief/world.yaml and .esp-architecture/manifest/architecture.yaml by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

The device and the world around it.

```mermaid
flowchart TD
  n_system["rmx-mower-gateway"]
  n_autopilot["autopilot"]
  n_modem["SIM7600G-H modem"]
  n_autopilot <-- "↓ modem bytes, pin commands,<br/>flow control<hr/>↑ modem bytes, modem status,<br/>flow control" --> n_system
  n_system <-- "↓ modem bytes, pin levels<hr/>↑ modem bytes, status" --> n_modem
  classDef subject stroke-width:3px
  class n_system subject
  classDef device fill:none,stroke:#3fb950,stroke-width:2px
  class n_autopilot,n_modem device
```
