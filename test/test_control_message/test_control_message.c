/* Host tests of the control messages (wiki Mower-Protocol §14.3). */
#include <string.h>
#include "unity.h"
#include "../../components/core/autopilot_link/impl/control_channel/src/control_message.c"
#include "../../components/core/autopilot_link/impl/framing/src/frame_codec.c"

void setUp(void) {}
void tearDown(void) {}

static bool dec(const uint8_t *p, size_t n, control_msg_t *m)
{
    return control_message_decode(p, n, m);
}

static void test_decode_valid(void)
{
    control_msg_t m;
    static const uint8_t get[] = {0x02};
    static const uint8_t pin[] = {0x04, 0x03, 0x01};
    static const uint8_t pulse[] = {0x05, 0x88, 0x13}; /* 5000 ms little-endian */
    static const uint8_t led[] = {0x06, 0x01};

    TEST_ASSERT_TRUE(dec(get, 1, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_STATUS_GET, m.type);

    TEST_ASSERT_TRUE(dec(pin, 3, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_PIN_SET, m.type);
    TEST_ASSERT_EQUAL(3, m.pin);
    TEST_ASSERT_TRUE(m.high);

    TEST_ASSERT_TRUE(dec(pulse, 3, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_PWRKEY_PULSE, m.type);
    TEST_ASSERT_EQUAL(5000, m.ms);

    TEST_ASSERT_TRUE(dec(led, 2, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_LED_SET, m.type);
    TEST_ASSERT_TRUE(m.high);

    static const uint8_t version_get[] = {0x09};
    TEST_ASSERT_TRUE(dec(version_get, 1, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_VERSION_GET, m.type);
}

static void test_decode_ranges(void)
{
    control_msg_t m;
    for (uint8_t pin = 1; pin <= 3; pin++) {
        for (uint8_t lvl = 0; lvl <= 1; lvl++) {
            const uint8_t b[] = {0x04, pin, lvl};
            TEST_ASSERT_TRUE(dec(b, 3, &m));
            TEST_ASSERT_EQUAL(lvl, m.high);
        }
    }
    const uint8_t lo[] = {0x05, 0x01, 0x00};
    TEST_ASSERT_TRUE(dec(lo, 3, &m));
    TEST_ASSERT_EQUAL(1, m.ms);
    const uint8_t off[] = {0x06, 0x00};
    TEST_ASSERT_TRUE(dec(off, 2, &m));
    TEST_ASSERT_FALSE(m.high);
}

static void test_decode_drops(void)
{
    control_msg_t m;
    static const uint8_t pin0[] = {0x04, 0x00, 0x01};
    static const uint8_t pin4[] = {0x04, 0x04, 0x01};
    static const uint8_t lvl2[] = {0x04, 0x01, 0x02};
    static const uint8_t p0[] = {0x05, 0x00, 0x00};
    static const uint8_t p5001[] = {0x05, 0x89, 0x13};
    static const uint8_t pmax[] = {0x05, 0xFF, 0xFF};
    static const uint8_t led2[] = {0x06, 0x02};
    TEST_ASSERT_FALSE(dec(pin0, 3, &m));
    TEST_ASSERT_FALSE(dec(pin4, 3, &m));
    TEST_ASSERT_FALSE(dec(lvl2, 3, &m));
    TEST_ASSERT_FALSE(dec(p0, 3, &m));
    TEST_ASSERT_FALSE(dec(p5001, 3, &m));
    TEST_ASSERT_FALSE(dec(pmax, 3, &m));
    TEST_ASSERT_FALSE(dec(led2, 2, &m));
}

static void test_decode_wrong_length(void)
{
    control_msg_t m;
    static const uint8_t b[] = {0x00, 0x00, 0x00, 0x00};
    static const uint8_t get2[] = {0x02, 0x00};
    static const uint8_t pin2[] = {0x04, 0x01};
    static const uint8_t pin4[] = {0x04, 0x01, 0x01, 0x00};
    static const uint8_t pulse2[] = {0x05, 0x10};
    static const uint8_t pulse4[] = {0x05, 0x10, 0x00, 0x00};
    static const uint8_t led1[] = {0x06};
    static const uint8_t led3[] = {0x06, 0x01, 0x00};
    static const uint8_t version_get2[] = {0x09, 0x00};
    TEST_ASSERT_FALSE(dec(b, 0, &m));
    TEST_ASSERT_FALSE(dec(get2, 2, &m));
    TEST_ASSERT_FALSE(dec(pin2, 2, &m));
    TEST_ASSERT_FALSE(dec(pin4, 4, &m));
    TEST_ASSERT_FALSE(dec(pulse2, 2, &m));
    TEST_ASSERT_FALSE(dec(pulse4, 4, &m));
    TEST_ASSERT_FALSE(dec(led1, 1, &m));
    TEST_ASSERT_FALSE(dec(led3, 3, &m));
    TEST_ASSERT_FALSE(dec(version_get2, 2, &m));
    TEST_ASSERT_FALSE(control_message_decode(NULL, 1, &m));
}

static void test_decode_unknown_and_wrong_direction(void)
{
    control_msg_t m;
    /* 0x00, 0x7F and 0xFF are unknown. 0x01, 0x03, 0x07, 0x08, 0x0A go gateway -> autopilot: the gateway drops them. */
    static const uint8_t t00[] = {0x00}, t01[] = {0x01}, t03[] = {0x03, 0x00}, t07[] = {0x07}, t08[] = {0x08},
                         t0a[] = {0x0A, 'a'}, t7f[] = {0x7F}, tff[] = {0xFF};
    TEST_ASSERT_FALSE(dec(t00, 1, &m));
    TEST_ASSERT_FALSE(dec(t01, 1, &m));
    TEST_ASSERT_FALSE(dec(t03, 2, &m));
    TEST_ASSERT_FALSE(dec(t07, 1, &m));
    TEST_ASSERT_FALSE(dec(t08, 1, &m));
    TEST_ASSERT_FALSE(dec(t0a, 2, &m));
    TEST_ASSERT_FALSE(dec(t7f, 1, &m));
    TEST_ASSERT_FALSE(dec(tff, 1, &m));
}

static void test_encode(void)
{
    uint8_t out[CONTROL_MESSAGE_MAX];
    TEST_ASSERT_EQUAL(1, control_message_encode_started(out));
    TEST_ASSERT_EQUAL_HEX8(0x01, out[0]);
    TEST_ASSERT_EQUAL(2, control_message_encode_status(0x15, out));
    TEST_ASSERT_EQUAL_HEX8(0x03, out[0]);
    TEST_ASSERT_EQUAL_HEX8(0x15, out[1]);
    TEST_ASSERT_EQUAL(1, control_message_encode_pause(out));
    TEST_ASSERT_EQUAL_HEX8(0x07, out[0]);
    TEST_ASSERT_EQUAL(1, control_message_encode_resume(out));
    TEST_ASSERT_EQUAL_HEX8(0x08, out[0]);
}

/* The example frames of wiki Mower-Protocol §14.3, byte for byte. */
static void test_version_example_frames(void)
{
    static const uint8_t question[] = {0x05, 0x02, 0x09, 0x44, 0xEA, 0x00};
    static const uint8_t answer[] = {
        0x24, 0x02, 0x0A, 0x72, 0x6D, 0x78, 0x2D, 0x6D, 0x6F, 0x77, 0x65, 0x72, 0x2D, 0x67, 0x61, 0x74, 0x65, 0x77, 0x61,
        0x79, 0x2C, 0x31, 0x2E, 0x30, 0x2E, 0x30, 0x2C, 0x31, 0x34, 0x64, 0x30, 0x32, 0x65, 0x65, 0x99, 0xF0, 0x00};
    frame_deframer_t d;
    frame_t f;
    control_msg_t m;
    frame_deframer_init(&d);
    for (size_t i = 0; i < sizeof question - 1; i++) {
        TEST_ASSERT_EQUAL(FRAME_PENDING, frame_deframer_push(&d, question[i], &f));
    }
    TEST_ASSERT_EQUAL(FRAME_OK, frame_deframer_push(&d, question[sizeof question - 1], &f));
    TEST_ASSERT_EQUAL(FRAME_CHANNEL_CONTROL, f.channel);
    TEST_ASSERT_TRUE(dec(f.payload, f.len, &m));
    TEST_ASSERT_EQUAL(CONTROL_MSG_VERSION_GET, m.type);

    uint8_t msg[CONTROL_VERSION_MESSAGE_MAX];
    uint8_t wire[FRAME_WIRE_MAX];
    size_t len = control_message_encode_version("rmx-mower-gateway,1.0.0,14d02ee", msg);
    TEST_ASSERT_EQUAL(sizeof answer, frame_encode(FRAME_CHANNEL_CONTROL, msg, len, wire, sizeof wire));
    TEST_ASSERT_EQUAL_MEMORY(answer, wire, sizeof answer);
}

static void test_encode_version_longest_text(void)
{
    char text[CONTROL_VERSION_TEXT_MAX + 1];
    uint8_t msg[CONTROL_VERSION_MESSAGE_MAX + 1];
    TEST_ASSERT_EQUAL(96, CONTROL_VERSION_TEXT_MAX);
    memset(text, 'a', CONTROL_VERSION_TEXT_MAX);
    text[CONTROL_VERSION_TEXT_MAX] = '\0';
    msg[CONTROL_VERSION_MESSAGE_MAX] = 0x55;
    TEST_ASSERT_EQUAL(97, control_message_encode_version(text, msg));
    TEST_ASSERT_EQUAL_MEMORY(text, msg + 1, CONTROL_VERSION_TEXT_MAX);
    TEST_ASSERT_EQUAL_HEX8(0x55, msg[CONTROL_VERSION_MESSAGE_MAX]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_decode_valid);
    RUN_TEST(test_decode_ranges);
    RUN_TEST(test_decode_drops);
    RUN_TEST(test_decode_wrong_length);
    RUN_TEST(test_decode_unknown_and_wrong_direction);
    RUN_TEST(test_encode);
    RUN_TEST(test_version_example_frames);
    RUN_TEST(test_encode_version_longest_text);
    return UNITY_END();
}
