#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CONTROL_MESSAGE_MAX 3 /* all but VERSION */
#define CONTROL_VERSION_TEXT_MAX 96
#define CONTROL_VERSION_MESSAGE_MAX (1 + CONTROL_VERSION_TEXT_MAX)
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
    CONTROL_MSG_VERSION_GET = 0x09,
    CONTROL_MSG_VERSION = 0x0A,
} control_msg_type_t;

/** Read only the fields of `type`: the others are not set. */
typedef struct {
    control_msg_type_t type;
    uint8_t pin;
    bool high;
    uint16_t ms;
} control_msg_t;

bool control_message_decode(const uint8_t *payload, size_t len, control_msg_t *out);

size_t control_message_encode_started(uint8_t out[CONTROL_MESSAGE_MAX]);
size_t control_message_encode_status(uint8_t levels, uint8_t out[CONTROL_MESSAGE_MAX]);
size_t control_message_encode_pause(uint8_t out[CONTROL_MESSAGE_MAX]);
size_t control_message_encode_resume(uint8_t out[CONTROL_MESSAGE_MAX]);

/** `text` has at most CONTROL_VERSION_TEXT_MAX characters. */
size_t control_message_encode_version(const char *text, uint8_t out[CONTROL_VERSION_MESSAGE_MAX]);
