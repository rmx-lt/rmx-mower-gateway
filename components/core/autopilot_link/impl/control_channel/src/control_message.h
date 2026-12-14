#pragma once

/* Pure codec of the control messages (wiki Mower-Protocol §14.3). No ESP-IDF header.
 * The first byte of a control payload is the type, the rest its body, numbers little-endian. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CONTROL_MESSAGE_MAX 3 /* the longest message in bytes */
#define CONTROL_PWRKEY_PULSE_MAX_MS 5000

typedef enum {
    CONTROL_MSG_STARTED = 0x01,
    CONTROL_MSG_STATUS_GET = 0x02,
    CONTROL_MSG_STATUS = 0x03,
    CONTROL_MSG_PIN_SET = 0x04,
    CONTROL_MSG_PWRKEY_PULSE = 0x05,
    CONTROL_MSG_LED_SET = 0x06,
    CONTROL_MSG_PAUSE = 0x07,
    CONTROL_MSG_RESUME = 0x08,
} control_msg_type_t;

/** A message from the autopilot. Only the fields of its type are set. */
typedef struct {
    control_msg_type_t type;
    uint8_t pin;  /**< PIN_SET: 1 PWRKEY, 2 FLIGHT, 3 DTR (values of autopilot_link_modem_pin_t; control_channel.c checks them) */
    bool high;    /**< PIN_SET and LED_SET: the level */
    uint16_t ms;  /**< PWRKEY_PULSE: 1 to 5000 */
} control_msg_t;

/**
 * Decode a message the gateway receives: STATUS_GET, PIN_SET, PWRKEY_PULSE or LED_SET. Returns false (drop) for any
 * other type, for a wrong length and for a value out of range.
 */
bool control_message_decode(const uint8_t *payload, size_t len, control_msg_t *out);

/* Encode a message the gateway sends. `out` holds CONTROL_MESSAGE_MAX bytes. Each returns the bytes written. */
size_t control_message_encode_started(uint8_t *out);
size_t control_message_encode_status(uint8_t levels, uint8_t *out);
size_t control_message_encode_pause(uint8_t *out);
size_t control_message_encode_resume(uint8_t *out);
