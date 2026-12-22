#include <string.h>
#include "control_message.h"

bool control_message_decode(const uint8_t *p, size_t len, control_msg_t *out)
{
    if (p == NULL || out == NULL || len == 0) {
        return false;
    }
    switch (p[0]) {
    case CONTROL_MSG_STATUS_GET:
    case CONTROL_MSG_VERSION_GET:
        if (len != 1) {
            return false;
        }
        break;
    case CONTROL_MSG_PIN_SET:
        if (len != 3 || p[1] < 1 || p[1] > 3 || p[2] > 1) {
            return false;
        }
        out->pin = p[1];
        out->high = p[2] == 1;
        break;
    case CONTROL_MSG_PWRKEY_PULSE: {
        if (len != 3) {
            return false;
        }
        uint16_t ms = (uint16_t)(p[1] | (p[2] << 8));
        if (ms < 1 || ms > CONTROL_PWRKEY_PULSE_MAX_MS) {
            return false;
        }
        out->ms = ms;
        break;
    }
    case CONTROL_MSG_LED_SET:
        if (len != 2 || p[1] > 1) {
            return false;
        }
        out->high = p[1] == 1;
        break;
    default:
        return false;
    }
    out->type = (control_msg_type_t)p[0];
    return true;
}

size_t control_message_encode_started(uint8_t out[CONTROL_MESSAGE_MAX])
{
    out[0] = CONTROL_MSG_STARTED;
    return 1;
}

size_t control_message_encode_status(uint8_t levels, uint8_t out[CONTROL_MESSAGE_MAX])
{
    out[0] = CONTROL_MSG_STATUS;
    out[1] = levels;
    return 2;
}

size_t control_message_encode_pause(uint8_t out[CONTROL_MESSAGE_MAX])
{
    out[0] = CONTROL_MSG_PAUSE;
    return 1;
}

size_t control_message_encode_resume(uint8_t out[CONTROL_MESSAGE_MAX])
{
    out[0] = CONTROL_MSG_RESUME;
    return 1;
}

size_t control_message_encode_version(const char *text, uint8_t out[CONTROL_VERSION_MESSAGE_MAX])
{
    size_t len = strlen(text);
    out[0] = CONTROL_MSG_VERSION;
    memcpy(out + 1, text, len);
    return 1 + len;
}
