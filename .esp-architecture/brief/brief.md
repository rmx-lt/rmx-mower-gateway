# Brief: rmx-mower-gateway

## Purpose

The gateway is the modem bridge of the robotic mower. It is the ESP32 on a LilyGo T-SIM7600 board, next to the
SIM7600G-H LTE modem. The autopilot (an ESP32-P4) runs all of the mower firmware, the communications included, and
reaches the modem through the gateway. The gateway does these jobs:

- It copies the bytes between the modem and the autopilot unchanged, in both directions.
- It sets the control pins of the modem and the LED, and reports the modem status, when the autopilot asks.
- It sends its log lines to the autopilot.
- It carries all of this over one UART with three channels, so that the autopilot uses only two pins.

The goal is a design that is as close as possible to one ESP board with the modem connected directly. The autopilot
uses the modem as if the modem were connected to it. If the mower later moves to one board, only the transport of
the modem bytes and the driver of the modem pins on the autopilot change, and the gateway goes away.

## Scenarios

### SC-01 Normal start

1. The gateway starts and puts the modem pins in their safe state. It does not pulse PWRKEY.
2. The autopilot opens the link. The gateway and the autopilot make sure that they use the same link version.
3. The autopilot reads the modem status through the control channel.
4. From then on, the gateway copies modem bytes in both directions.

### SC-02 The autopilot turns on the modem

1. The autopilot sends `AT` through the modem channel and gets no answer.
2. The autopilot tells the gateway through the control channel to pulse PWRKEY. The gateway sets the pin.
3. The gateway reports the change of the modem status.
4. The autopilot sends `AT` again, and the modem answers.

### SC-03 Data and modem commands at the same time

1. The autopilot starts CMUX with the modem through the modem channel. It then runs PPP on one modem channel and AT
   commands on another.
2. The gateway copies the bytes unchanged and does not know that CMUX exists.
3. If the autopilot sends faster than the gateway can pass on to the modem, the gateway asks the autopilot through
   the control channel to pause, and then to continue. No byte is lost.
4. The modem cannot be paused: the board has no RTS/CTS, and the gateway does not change the modem bytes. If the
   modem sends faster than the link can carry, the gateway stores the bytes until the link can carry them.

### SC-04 The gateway restarts

1. The gateway restarts, for example after a watchdog reset.
2. The modem continues to run, and its data connection stays up if the modem keeps it.
3. The gateway starts as in SC-01. The autopilot sees the restart and reads the modem status again.

### SC-05 Errors on the link

1. A frame on the link arrives damaged or with an unknown channel.
2. The receiver drops the frame and counts it.
3. The autopilot can read the counters of the gateway through the control channel.
4. The gateway logs the error on the log channel. The autopilot keeps the log line with its own logs.

### SC-06 New gateway firmware over USB

1. A PC connects to the USB port of the T-SIM7600 and flashes new gateway firmware.
2. The modem continues to run during the update.
3. The gateway starts as in SC-01.

## Out of scope

- All mower and communications logic (LTE data connection, MQTT, TLS, NTRIP, OTA, the phone link, identity): the
  autopilot owns it, in the `rmx-mower-autopilot` repository.
- Reading or changing modem bytes: the gateway copies them unchanged, CMUX and PPP included.
- The Wi-Fi and Bluetooth radios of the ESP32: the autopilot has its own Wi-Fi.
- Firmware updates of the gateway over the link: the gateway is updated over USB only.
- Secrets on the gateway: the gateway holds no key, certificate or password.
- SD card, the GPS of the modem, battery and solar measurement: on the board but not used.
- Flash encryption and secure boot: not on until the developer asks for them.

## Glossary

- **Autopilot**: the controller board of the mower (ESP32-P4). It runs all of the mower firmware.
- **Bridge link**: the UART between the gateway and the autopilot, with a modem channel, a control channel and a log
  channel.
- **CMUX**: the 3GPP 27.010 protocol that splits the serial line of the modem into virtual channels.
- **Control channel**: the channel of the bridge link that carries pin commands, the modem status, flow control and
  counters.
- **Flow control**: messages that tell a sender to pause and to continue, so that no buffer overflows.
- **Log channel**: the channel of the bridge link that carries the log lines of the gateway, at the lowest priority.
- **Modem channel**: the channel of the bridge link that carries the modem bytes unchanged.
- **Modem pins**: PWRKEY, FLIGHT and DTR (outputs to the modem) and STATUS (input from the modem).
- **PPP**: the data connection through the modem.
- **Safe state**: the levels of the modem pins that do not change the state of the modem.
