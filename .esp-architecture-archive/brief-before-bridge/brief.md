# Brief: rmx-mower-gateway

## Purpose

The gateway is the communications board of the robotic mower. It is a LilyGo T-SIM7600 (ESP32 and SIM7600G-H LTE
modem) next to the autopilot board. The gateway does these jobs:

- It connects the mower to rmx-server over LTE with MQTT over TLS.
- It relays the messages of the autopilot to and from the server.
- It sends RTK corrections from an NTRIP caster to the autopilot.
- It lets a phone near the mower drive the mower live over local Wi-Fi, or carry the server connection of the gateway.
- It gives a PC on USB full control.
- It updates its own firmware over the air.

With the gateway, the autopilot needs no network stack of its own, and the mower continues to work with no person on
site.

## Scenarios

### SC-01 Adding a new mower with a phone

1. A new board starts without a certificate. It starts no LTE server connection and waits for provisioning.
2. The user signs in to the web page of the server on the phone and adds a new mower. The phone joins the Wi-Fi of
   the gateway.
3. The phone opens a server relay between the gateway and the server. The phone knows nothing about provisioning.
4. Through the server relay, the server gets the certificate request of the board. The server issues a certificate
   to the mower of that user and sends the chain back.
5. If the chain matches the own key of the board, the board stores it and starts normal operation (SC-03). If not,
   the board refuses the chain and continues to wait.

### SC-02 Setup from a PC over USB

1. A PC connects over USB to a board that has no certificate.
2. The PC reads the certificate request of the board, gets it signed and sends the chain back.
3. The board stores the chain and starts normal operation (SC-03). The board does not touch its key.
4. The PC can also clear the chain. The board then waits for provisioning again.
5. Later, the server can renew or replace the certificate over any link (LTE, server relay, USB).

### SC-03 Normal start

1. The board starts, counts the boot and makes sure that it has a certificate.
2. It finds out if the modem is already on, turns it on if not, opens the LTE data connection and turns on the LED.
3. It sets its clock from the network. If no time arrives, it starts over and does not wait forever.
4. It connects to the server with MQTT over TLS and announces that it is online. When the server says that it is
   online, the board publishes its state. The state contains the revision of the metric catalogue. If the server does
   not have that revision, it asks the gateway for the catalogue.
5. It starts the board link with the autopilot. If caster settings are stored, it also starts the caster session.

### SC-04 Remote control through the server

1. The user sends a command from the web page of the server (on a phone or a PC) to the gateway or the autopilot.
2. The gateway makes sure that the command is valid (envelope, expiry, lock). It then carries out the command or
   relays it to the autopilot.
3. The gateway sends exactly one final acknowledgment. A repeated command gets the same answer again and does not
   run a second time.
4. While another host drives live, the gateway refuses the command as `locked`. Only a stop goes through, and the
   stop ends live driving.

### SC-05 Live driving from a phone

1. The phone is on the Wi-Fi of the gateway. The user joined it by hand in the phone settings, before or now. The
   user starts live driving on the web page of the server.
2. The phone takes the control lock and drives the mower with setpoints over Wi-Fi. The phone can use only the
   live-driving group (setpoints, blade on and off, stop, end live driving).
3. The gateway refuses each other command from each host as `locked`. The exception is a stop, which any host can
   send.
4. The phone gets the live position directly from the autopilot, with the least delay and also without LTE.
5. All other control and feedback continue to go through the server.
6. When the phone ends live driving or the gateway can no longer reach it, the lock is released. Then all hosts can
   send commands again.

### SC-06 RTK corrections

1. The gateway connects to the caster with the stored settings. It waits until the autopilot sends a GGA with a
   position.
2. It sends GGA sentences to the caster. It sends the bytes from the caster to the autopilot unchanged.
3. The caster can go silent or close the socket, or the data connection can drop. The gateway then connects again
   without help. After repeated failures or a refused login, it waits longer.
4. Corrections continue to flow while the server is down.

### SC-07 Firmware update over the air

1. The server sends `ota`. If the signal is too weak, the gateway refuses it.
2. The gateway downloads the image as MQTT chunks and asks again for a missing chunk. Meanwhile it answers other
   commands with `busy`.
3. Before it changes to the new image, it makes sure that the signature, project, version, size and hash are correct.
   Until then, the running image stays unchanged.
4. The new image keeps itself only if it reaches the server in time. It then sends the final `done`. If it does not
   reach the server in time, the previous image boots again and sends `failed` with `rolled_back`.

### SC-08 Link loss and recovery

1. If the data connection drops, the gateway dials again. If dialing continues to fail, it turns the power of the
   modem off and on.
2. If the data connection is up but the gateway cannot reach the server, it tries the least disruptive step first. It
   restarts the board only as a last step, and it does not act on short outages.
3. While the gateway cannot reach the server, it holds reliable messages from the autopilot for a limited time and
   size.
4. If a task gets stuck, the board restarts and logs the reason. No restart occurs while the gateway writes an image.

### SC-09 Phone as the link to the server

1. The phone of the user is connected to the server. The user joins the phone to the Wi-Fi of the gateway by hand,
   for example when LTE is not available.
2. The phone starts a server relay and carries the server connection of the gateway. The phone does not read the
   connection. The server makes sure that the certificate is valid, end to end.
3. Through the server relay, the server does all that it does over LTE: control, data, firmware and provisioning.
4. When the phone ends the relay or leaves, the gateway goes back to LTE.

### SC-10 Full control over USB

1. A PC connects over USB.
2. The PC can take the control lock at any time, also from a phone that drives live. No other host can take the lock
   from USB.
3. The PC sends commands like the server, drives live like the phone, and gets state, data and live position.
4. When the PC ends the session or the USB cable is disconnected, the lock is released.

## Out of scope

- HTTPS client: all traffic, firmware included, goes over MQTT, so one TLS client is enough.
- Positioning and driving logic: the autopilot owns them. The gateway only carries messages and corrections.
- Reading or changing autopilot payloads: the gateway relays them unchanged.
- The choice of which device behind the server can send commands: the server decides.
- Passwords on the board: the only identity is the client certificate.
- Issuing certificates: the server decides and signs. The board only makes its key and request and stores the chain.
- Control and feedback over the direct phone link, other than live driving and live position: they go through the
  server.
- Joining the Wi-Fi of the gateway from the web page: a browser cannot do this. The user joins by hand in the phone
  settings.
- Flash encryption and secure boot: not on until the developer asks for them.
- SD card, the GPS of the modem, battery and solar measurement: on the board but not used.

## Glossary

- **Autopilot**: the controller board of the mower (ESP32-P4). It drives the mower. The gateway is its link to the
  world.
- **Board link**: the UART link between the gateway and the autopilot.
- **Caster**: the NTRIP server that sends RTK corrections.
- **Command**: a request with an id from a host to the gateway or the autopilot. Acknowledgments answer it.
- **Control lock**: the lock that the host that drives live holds. While a host holds it, the gateway carries out only
  the live-driving group of that host and a stop from any host. Only live driving takes the lock.
- **GGA**: the NMEA sentence with the position of the mower. The caster needs it.
- **Host**: a party that can send commands to the mower: the server (over LTE or the server relay), a phone that
  drives live, or a PC on USB.
- **Live driving**: driving the mower with setpoints from a phone or a PC on USB. It needs the control lock.
- **Live-driving group**: the one named list of commands for live driving: setpoints, blade on and off, stop, end
  live driving.
- **Live position**: the position of the mower directly from the autopilot, for the host that drives live.
- **Metric catalogue**: the list of all values that the gateway measures, each with its period.
- **Monitor**: a short stream of selected values, on demand.
- **Mower-Protocol**: the interface contract between the server, the gateway and the autopilot.
- **NTRIP**: the protocol that sends RTK corrections over the internet.
- **OTA**: firmware update over the air.
- **PPP**: the data connection through the modem.
- **Provisioning**: giving the board its certificate.
- **RTK corrections**: data that lets the GNSS of the autopilot reach centimeter accuracy.
- **Server link**: MQTT is connected and the server announces that it is online.
- **Server relay**: the server connection of the gateway, carried by a phone. The phone starts and ends it and does
  not read it.
- **Setpoint**: the speed and steering that the host that drives live wants. The host sends it several times a
  second.
