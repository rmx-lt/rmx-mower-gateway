/* Host tests of the frame codec (DEC-007, DEC-008, wiki Mower-Protocol §14.1). The .c file is included so the
 * test needs no build setup for components. */
#include <string.h>
#include "unity.h"
#include "../../components/core/autopilot_link/impl/framing/src/frame_codec.c"

void setUp(void) {}
void tearDown(void) {}

/* Feed `n` bytes; return the result of the last byte. */
static frame_result_t feed(frame_deframer_t *d, const uint8_t *b, size_t n, frame_t *f)
{
    frame_result_t r = FRAME_PENDING;
    for (size_t i = 0; i < n; i++) {
        r = frame_deframer_push(d, b[i], f);
    }
    return r;
}

/* COBS vectors from the COBS paper */
static void test_cobs_vectors(void)
{
    static const uint8_t in1[] = {0x00};
    static const uint8_t out1[] = {0x01, 0x01};
    static const uint8_t in2[] = {0x11, 0x22, 0x00, 0x33};
    static const uint8_t out2[] = {0x03, 0x11, 0x22, 0x02, 0x33};
    static const uint8_t in3[] = {0x11, 0x00, 0x00, 0x00};
    static const uint8_t out3[] = {0x02, 0x11, 0x01, 0x01, 0x01};
    uint8_t out[300];
    uint8_t back[300];

    TEST_ASSERT_EQUAL(2, frame_cobs_encode(in1, 1, out));
    TEST_ASSERT_EQUAL_MEMORY(out1, out, 2);
    TEST_ASSERT_EQUAL(5, frame_cobs_encode(in2, 4, out));
    TEST_ASSERT_EQUAL_MEMORY(out2, out, 5);
    TEST_ASSERT_EQUAL(5, frame_cobs_encode(in3, 4, out));
    TEST_ASSERT_EQUAL_MEMORY(out3, out, 5);

    TEST_ASSERT_EQUAL(4, frame_cobs_decode(out3, 5, back));
    TEST_ASSERT_EQUAL_MEMORY(in3, back, 4);
}

static void test_cobs_roundtrip_all_lengths(void)
{
    uint8_t in[254], out[300], back[300];
    for (size_t len = 1; len <= 254; len++) {
        for (size_t i = 0; i < len; i++) {
            in[i] = (uint8_t)((i * 7 + len) % 5 == 0 ? 0 : (i * 13 + len) | 1);
        }
        size_t n = frame_cobs_encode(in, len, out);
        TEST_ASSERT_EQUAL(len + 1, n); /* exactly one byte added up to 254 bytes (DEC-007) */
        for (size_t i = 0; i < n; i++) {
            TEST_ASSERT_NOT_EQUAL(0, out[i]);
        }
        TEST_ASSERT_EQUAL((int)len, frame_cobs_decode(out, n, back));
        TEST_ASSERT_EQUAL_MEMORY(in, back, len);
    }
}

static void test_cobs_decode_rejects(void)
{
    uint8_t back[300];
    static const uint8_t overrun[] = {0x05, 0x11, 0x22}; /* block longer than the input */
    static const uint8_t has_zero[] = {0x02, 0x00, 0x01};
    TEST_ASSERT_EQUAL(-1, frame_cobs_decode(overrun, 3, back));
    TEST_ASSERT_EQUAL(-1, frame_cobs_decode(has_zero, 3, back));
    TEST_ASSERT_EQUAL(-1, frame_cobs_decode(overrun, 0, back));
}

static void test_crc_check_value(void)
{
    TEST_ASSERT_EQUAL_HEX16(0x29B1, frame_crc16((const uint8_t *)"123456789", 9));
    TEST_ASSERT_EQUAL_HEX16(0xFFFF, frame_crc16((const uint8_t *)"", 0));
}

static void test_encode_known_frame(void)
{
    /* channel 0x02, payload 0x06 0x01 (LED_SET on); CRC over 02 06 01, little-endian */
    static const uint8_t payload[] = {0x06, 0x01};
    uint8_t raw[] = {0x02, 0x06, 0x01, 0, 0};
    uint16_t crc = frame_crc16(raw, 3);
    raw[3] = (uint8_t)crc;
    raw[4] = (uint8_t)(crc >> 8);
    uint8_t want[16];
    size_t wn = frame_cobs_encode(raw, 5, want);
    want[wn++] = 0x00;

    uint8_t wire[FRAME_WIRE_MAX];
    TEST_ASSERT_EQUAL(wn, frame_encode(FRAME_CHANNEL_CONTROL, payload, 2, wire, sizeof wire));
    TEST_ASSERT_EQUAL_MEMORY(want, wire, wn);
}

static void test_encode_limits(void)
{
    uint8_t p[252] = {0};
    uint8_t wire[FRAME_WIRE_MAX];
    TEST_ASSERT_EQUAL(0, frame_encode(FRAME_CHANNEL_MODEM, p, 0, wire, sizeof wire));
    TEST_ASSERT_EQUAL(0, frame_encode(FRAME_CHANNEL_MODEM, p, 252, wire, sizeof wire));
    TEST_ASSERT_EQUAL(0, frame_encode(0x03, p, 1, wire, sizeof wire));
    TEST_ASSERT_EQUAL(0, frame_encode(FRAME_CHANNEL_MODEM, NULL, 1, wire, sizeof wire));
    TEST_ASSERT_EQUAL(0, frame_encode(FRAME_CHANNEL_MODEM, p, 10, wire, 5)); /* output too small */
    /* the largest frame: 251 payload bytes, 255 bytes of COBS and the 0x00 */
    TEST_ASSERT_EQUAL(FRAME_WIRE_MAX, frame_encode(FRAME_CHANNEL_MODEM, p, 251, wire, sizeof wire));
    TEST_ASSERT_EQUAL(256, FRAME_WIRE_MAX);
    TEST_ASSERT_EQUAL(0x00, wire[FRAME_WIRE_MAX - 1]);
}

static void test_deframe_roundtrip(void)
{
    uint8_t wire[FRAME_WIRE_MAX];
    frame_deframer_t d;
    frame_t f;
    for (size_t len = 1; len <= FRAME_PAYLOAD_MAX; len++) {
        uint8_t p[FRAME_PAYLOAD_MAX];
        for (size_t i = 0; i < len; i++) {
            p[i] = (uint8_t)(i * 31 + len); /* includes zeros */
        }
        uint8_t ch = (len & 1) ? FRAME_CHANNEL_MODEM : FRAME_CHANNEL_CONTROL;
        size_t n = frame_encode(ch, p, len, wire, sizeof wire);
        TEST_ASSERT_TRUE(n > 0);
        frame_deframer_init(&d);
        TEST_ASSERT_EQUAL(FRAME_OK, feed(&d, wire, n, &f));
        TEST_ASSERT_EQUAL(ch, f.channel);
        TEST_ASSERT_EQUAL(len, f.len);
        TEST_ASSERT_EQUAL_MEMORY(p, f.payload, len);
    }
}

static void test_deframe_pending_until_zero(void)
{
    static const uint8_t p[] = {0x01, 0x02};
    uint8_t wire[FRAME_WIRE_MAX];
    frame_deframer_t d;
    frame_t f;
    size_t n = frame_encode(FRAME_CHANNEL_MODEM, p, 2, wire, sizeof wire);
    frame_deframer_init(&d);
    TEST_ASSERT_EQUAL(FRAME_PENDING, feed(&d, wire, n - 1, &f));
    TEST_ASSERT_EQUAL(FRAME_OK, frame_deframer_push(&d, 0x00, &f));
}

static void test_deframe_two_frames_and_empty(void)
{
    static const uint8_t a[] = {0xAA};
    static const uint8_t b[] = {0xBB, 0x00};
    uint8_t w1[FRAME_WIRE_MAX], w2[FRAME_WIRE_MAX];
    frame_deframer_t d;
    frame_t f;
    size_t n1 = frame_encode(FRAME_CHANNEL_MODEM, a, 1, w1, sizeof w1);
    size_t n2 = frame_encode(FRAME_CHANNEL_CONTROL, b, 2, w2, sizeof w2);
    frame_deframer_init(&d);
    TEST_ASSERT_EQUAL(FRAME_EMPTY, frame_deframer_push(&d, 0x00, &f)); /* leading 0x00 */
    TEST_ASSERT_EQUAL(FRAME_OK, feed(&d, w1, n1, &f));
    TEST_ASSERT_EQUAL(0xAA, f.payload[0]);
    TEST_ASSERT_EQUAL(FRAME_EMPTY, frame_deframer_push(&d, 0x00, &f)); /* two 0x00 in a row */
    TEST_ASSERT_EQUAL(FRAME_OK, feed(&d, w2, n2, &f));
    TEST_ASSERT_EQUAL(FRAME_CHANNEL_CONTROL, f.channel);
    TEST_ASSERT_EQUAL(2, f.len);
}

static void test_deframe_drops(void)
{
    uint8_t raw[260], enc[300];
    frame_deframer_t d;
    frame_t f;
    size_t n;

    /* bad COBS: block runs past the end */
    static const uint8_t bad_cobs[] = {0x09, 0x01, 0x02, 0x00};
    frame_deframer_init(&d);
    TEST_ASSERT_EQUAL(FRAME_ERR_COBS, feed(&d, bad_cobs, 4, &f));

    /* too short: 3 bytes decoded */
    raw[0] = 0x01; raw[1] = 0x02; raw[2] = 0x03;
    n = frame_cobs_encode(raw, 3, enc); enc[n++] = 0;
    TEST_ASSERT_EQUAL(FRAME_ERR_LENGTH, feed(&d, enc, n, &f));

    /* too long: 255 bytes decoded */
    enc[0] = 0xFF; memset(enc + 1, 0x55, 254); enc[255] = 0x02; enc[256] = 0x55; enc[257] = 0; n = 258;
    TEST_ASSERT_EQUAL(FRAME_ERR_LENGTH, feed(&d, enc, n, &f));

    /* far too long: more bytes than a frame can hold before the 0x00 */
    memset(enc, 0x01, sizeof enc);
    enc[299] = 0;
    TEST_ASSERT_EQUAL(FRAME_ERR_LENGTH, feed(&d, enc, 300, &f));

    /* bad CRC: flip one payload bit */
    static const uint8_t p[] = {0x10, 0x20, 0x30};
    uint8_t wire[FRAME_WIRE_MAX];
    n = frame_encode(FRAME_CHANNEL_MODEM, p, 3, wire, sizeof wire);
    wire[2] ^= 0x01;
    TEST_ASSERT_EQUAL(FRAME_ERR_CRC, feed(&d, wire, n, &f));

    /* unknown channel with a valid CRC */
    raw[0] = 0x03; raw[1] = 0x42;
    uint16_t crc = frame_crc16(raw, 2);
    raw[2] = (uint8_t)crc; raw[3] = (uint8_t)(crc >> 8);
    n = frame_cobs_encode(raw, 4, enc); enc[n++] = 0;
    TEST_ASSERT_EQUAL(FRAME_ERR_CHANNEL, feed(&d, enc, n, &f));
    raw[0] = 0x00;
    crc = frame_crc16(raw, 2);
    raw[2] = (uint8_t)crc; raw[3] = (uint8_t)(crc >> 8);
    n = frame_cobs_encode(raw, 4, enc); enc[n++] = 0;
    TEST_ASSERT_EQUAL(FRAME_ERR_CHANNEL, feed(&d, enc, n, &f));
}

static void test_deframe_recovers_after_drop(void)
{
    static const uint8_t p[] = {0x42};
    uint8_t wire[FRAME_WIRE_MAX];
    uint8_t junk[] = {0x07, 0x11, 0x22, 0x00};
    frame_deframer_t d;
    frame_t f;
    size_t n = frame_encode(FRAME_CHANNEL_MODEM, p, 1, wire, sizeof wire);
    frame_deframer_init(&d);
    TEST_ASSERT_TRUE(feed(&d, junk, 4, &f) != FRAME_OK);
    TEST_ASSERT_EQUAL(FRAME_OK, feed(&d, wire, n, &f));
    TEST_ASSERT_EQUAL(0x42, f.payload[0]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_cobs_vectors);
    RUN_TEST(test_cobs_roundtrip_all_lengths);
    RUN_TEST(test_cobs_decode_rejects);
    RUN_TEST(test_crc_check_value);
    RUN_TEST(test_encode_known_frame);
    RUN_TEST(test_encode_limits);
    RUN_TEST(test_deframe_roundtrip);
    RUN_TEST(test_deframe_pending_until_zero);
    RUN_TEST(test_deframe_two_frames_and_empty);
    RUN_TEST(test_deframe_drops);
    RUN_TEST(test_deframe_recovers_after_drop);
    return UNITY_END();
}
