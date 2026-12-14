# DEC-007 The frame format: COBS and CRC-16, with a channel byte

## Context

DEC-003 gives `framing` the job of building and checking the frames of the bridge link: each frame names its channel and has a CRC. The format was not chosen. `components/rmx_codec` (now at the tag `gateway-full-final`) had a COBS encoder and decoder, a CRC-16/CCITT-FALSE and a deframer that splits a byte stream at 0x00. They had host tests that ran in CI (`pio test -e native`). They were written for the board-link relay, which the modem bridge replaces. The link runs at 921600 baud, 8N1 (world.yaml), and must add less than 5 ms of delay to each modem byte (NF-REQ-003).

## Decision

The frame format of `components/rmx_codec` stays: COBS, CRC-16/CCITT-FALSE and a deframer that splits the byte stream at 0x00. The code is written new in `framing` (its pure part is `frame_codec.c`, DEC-008), not copied from `rmx_codec`. A frame on the wire is `COBS(channel | payload | CRC-16 little-endian)`, then one 0x00.

- `channel` is one byte: 0x01 for the modem channel, 0x02 for the control channel. Any other value is an unknown channel (F-REQ-008).
- The CRC is CRC-16/CCITT-FALSE over the channel byte and the payload.
- The payload has 1 to 251 bytes. Then the bytes before COBS are at most 254, COBS adds exactly one byte, and a frame on the wire is at most 256 bytes: about 2.8 ms at 921600 baud.
- The relay parts of `rmx_codec` (frame types, relay bodies, reliable delivery, offline queue, heartbeat) and the other full-gateway codecs leave the gateway in the rewrite. The tag `gateway-full-final` keeps them.

The protocol page (wiki Mower-Protocol §14) holds the format and the control messages for both sides. Chosen in issue #134 (2026-12-06), from the developer's request to compare the two options. Issue #142 (2026-12-07) keeps the format and writes the code new, because `rmx_codec` left the repo with the full gateway (#139).

## Alternatives

- A new minimal codec, for example a start byte, a length and a CRC: as small, but new code and new tests, and a damaged length can make the receiver lose frames until it finds the start again. COBS finds the next frame at the next 0x00.
- Keep the relay's frame types as channels: the relay types carry MQTT bodies that the bridge does not have.
- Larger frames (up to the old 4608 bytes): fewer bytes of overhead, but one frame of modem bytes would delay a control frame by up to 50 ms.

## Requirements

F-REQ-007, F-REQ-008, NF-REQ-002, NF-REQ-003, NF-REQ-005
