/* Host tests of the control messages (wiki Mower-Protocol §14.3, F-REQ-008). */
#include "unity.h"
#include "../../components/core/autopilot_link/impl/control_channel/src/control_message.c"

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
    TEST_ASSERT_FALSE(dec(b, 0, &m));
    TEST_ASSERT_FALSE(dec(get2, 2, &m));
    TEST_ASSERT_FALSE(dec(pin2, 2, &m));
    TEST_ASSERT_FALSE(dec(pin4, 4, &m));
    TEST_ASSERT_FALSE(dec(pulse2, 2, &m));
    TEST_ASSERT_FALSE(dec(pulse4, 4, &m));
    TEST_ASSERT_FALSE(dec(led1, 1, &m));
    TEST_ASSERT_FALSE(dec(led3, 3, &m));
    TEST_ASSERT_FALSE(control_message_decode(NULL, 1, &m));
}

static void test_decode_unknown_and_wrong_direction(void)
{
    control_msg_t m;
    /* 0x00 and 0x09 are unknown. 0x01, 0x03, 0x07, 0x08 go gateway -> autopilot: the gateway drops them. */
    static const uint8_t t00[] = {0x00}, t01[] = {0x01}, t03[] = {0x03, 0x00}, t07[] = {0x07}, t08[] = {0x08},
                         t09[] = {0x09}, tff[] = {0xFF};
    TEST_ASSERT_FALSE(dec(t00, 1, &m));
    TEST_ASSERT_FALSE(dec(t01, 1, &m));
    TEST_ASSERT_FALSE(dec(t03, 2, &m));
    TEST_ASSERT_FALSE(dec(t07, 1, &m));
    TEST_ASSERT_FALSE(dec(t08, 1, &m));
    TEST_ASSERT_FALSE(dec(t09, 1, &m));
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

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_decode_valid);
    RUN_TEST(test_decode_ranges);
    RUN_TEST(test_decode_drops);
    RUN_TEST(test_decode_wrong_length);
    RUN_TEST(test_decode_unknown_and_wrong_direction);
    RUN_TEST(test_encode);
    return UNITY_END();
}
