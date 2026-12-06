# Hardware block diagram

Generated from .esp-architecture/brief/world.yaml and .esp-architecture/manifest/architecture.yaml by generate_diagrams.py; do not edit. Compare with the hand-drawn draft: compare_diagrams.py.

The processor and the devices it talks to directly, one line per bus or radio.

```mermaid
flowchart LR
  cpu_box["ESP32-WROVER-E"]
  n_sim7600["SIM7600G-H modem"]
  n_user_led["user LED"]
  n_autopilot_board["autopilot board"]
  cpu_box ---|"UART1"| n_sim7600
  cpu_box ---|"GPIO 4, 25, 32, 34"| n_sim7600
  cpu_box ---|"GPIO 12"| n_user_led
  cpu_box ---|"UART2"| n_autopilot_board
  classDef processor stroke-width:3px
  class cpu_box processor
  classDef device fill:none,stroke:#888
  class n_sim7600,n_user_led,n_autopilot_board device
```
