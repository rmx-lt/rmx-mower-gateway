# Hardware block diagram

Hand-drawn with the hardware-block-diagram skill, by its rules; not generated.

The module also has 8 MB PSRAM (4 MB mapped) on SPI0/1. The firmware uses it as plain memory, so it has no box (HWB-02).

```mermaid
---
config:
  theme: redux-dark-color
  look: neo
  layout: elk
---
flowchart LR
  cpu[ESP32-WROVER-E]
  modem[SIM7600G-H modem]
  led[user LED]
  ap[autopilot board]
  usb[USB-UART bridge]
  flash[flash]

  ap ---|UART2| cpu
  usb ---|UART0| cpu
  cpu ---|UART1| modem
  cpu ---|GPIO| modem
  cpu ---|GPIO| led
  cpu ---|SPI0/1| flash

  classDef processor stroke-width:3px
  classDef device fill:none,stroke:#888
  classDef shared fill:none,stroke:#d98e04,stroke-width:2px
  class cpu processor
  class modem,led,ap,usb,flash device
```
