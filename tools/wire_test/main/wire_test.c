/*
 * Plays the autopilot (wiki Mower-Protocol §14) on the real wire to the gateway. Logs no modem byte.
 * With the gateway firmware it runs the modem checks, with tools/wire_loopback the rate and delay checks.
 * Output: "wire_test: PASS (0 failed)" or "FAIL".
 */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "frame_codec.h"

#define LINK_UART UART_NUM_1
#define LINK_TX_GPIO 32
#define LINK_RX_GPIO 33
#define LINK_BAUD 921600
#define MODEM_BAUD 115200

/* Time of n bytes on the wire, 10 bits each */
#define LINK_US(n) ((int64_t)(n) * 10000000 / LINK_BAUD)
#define MODEM_US(n) ((int64_t)(n) * 10000000 / MODEM_BAUD)

#define ST_MODEM 0x01
#define ST_PWRKEY 0x02
#define ST_FLIGHT 0x04
#define ST_DTR 0x08
#define ST_LED 0x10
#define ST_OUTPUTS (ST_PWRKEY | ST_FLIGHT | ST_DTR | ST_LED)

enum {
    MSG_STARTED = 1, MSG_STATUS_GET, MSG_STATUS, MSG_PIN_SET, MSG_PWRKEY_PULSE, MSG_LED_SET, MSG_PAUSE, MSG_RESUME,
    MSG_VERSION_GET, MSG_VERSION
};

static const char *TAG = "wire_test";
static int s_fail;

static void check(const char *name, bool ok)
{
    ESP_LOGI(TAG, "%s: %s", ok ? "ok  " : "FAIL", name);
    if (!ok) {
        s_fail++;
    }
}

typedef struct {
    size_t len;
    uint8_t data[FRAME_PAYLOAD_MAX];
} control_t;

static frame_deframer_t s_deframer;
static uint32_t s_bad_frames;
static control_t s_control[16];
static unsigned s_control_in, s_control_out;
static uint8_t s_m[20480];
static size_t s_m_len;

#define LINES 512
#define HIST_STEP_US 10
#define HIST_STEPS 5000

static struct {
    bool on;
    size_t chunk;
    int64_t line_start[LINES];
    uint32_t sent, got, wrong;
    int64_t first_tx, last_tx, first_rx, last_rx;
    size_t first_rx_len;
    int64_t min, max, sum;
    uint32_t hist[HIST_STEPS];
} s_stream;

static uint8_t stream_byte(uint32_t i)
{
    return (uint8_t)((i * 2654435761u) >> 24);
}

/*
 * The delay of one byte is its arrival here minus the moment a gateway without delay would have had it off the modem
 * UART, minus the wire time of the frame that brought it back. That moment is the end of its frame on the link, then
 * 86.8 us for each byte before it and for itself (line_start, see stream()). So all waiting in the gateway counts, in
 * both directions together, and this chip's own time to send and to read counts too: the true delay is a bit smaller.
 */
static void stream_receive(const uint8_t *data, size_t len, int64_t now)
{
    int64_t left_gateway = now - LINK_US(FRAME_WIRE_SIZE(len));
    if (s_stream.got == 0) {
        s_stream.first_rx = now;
        s_stream.first_rx_len = len;
    }
    s_stream.last_rx = now;
    for (size_t n = 0; n < len; n++) {
        uint32_t i = s_stream.got++;
        if (i >= s_stream.sent || data[n] != stream_byte(i)) {
            s_stream.wrong++;
            continue;
        }
        int64_t delay =
            left_gateway - s_stream.line_start[i / s_stream.chunk % LINES] - MODEM_US(i % s_stream.chunk + 1);
        s_stream.min = delay < s_stream.min ? delay : s_stream.min;
        s_stream.max = delay > s_stream.max ? delay : s_stream.max;
        s_stream.sum += delay;
        int64_t step = delay < 0 ? 0 : delay / HIST_STEP_US;
        s_stream.hist[step < HIST_STEPS ? step : HIST_STEPS - 1]++;
    }
}

static void receive(const frame_t *f, int64_t now)
{
    if (f->channel == FRAME_CHANNEL_CONTROL) {
        control_t *c = &s_control[s_control_in++ % 16];
        c->len = f->len;
        memcpy(c->data, f->payload, f->len);
    } else if (s_stream.on) {
        stream_receive(f->payload, f->len, now);
    } else {
        size_t n = f->len <= sizeof s_m - s_m_len ? f->len : sizeof s_m - s_m_len;
        memcpy(s_m + s_m_len, f->payload, n);
        s_m_len += n;
    }
}

static void pump(void)
{
    uint8_t buf[256];
    int n = uart_read_bytes(LINK_UART, buf, sizeof buf, 0);
    int64_t now = esp_timer_get_time();
    for (int i = 0; i < n; i++) {
        frame_t f;
        frame_result_t r = frame_deframer_push(&s_deframer, buf[i], &f);
        if (r == FRAME_OK) {
            receive(&f, now);
        } else if (r != FRAME_PENDING && r != FRAME_EMPTY) {
            s_bad_frames++;
        }
    }
}

static int64_t now_ms(void)
{
    return esp_timer_get_time() / 1000;
}

static int64_t send_wire(const uint8_t *wire, size_t len)
{
    static int64_t wire_end_us;
    int64_t now = esp_timer_get_time();
    wire_end_us = (now > wire_end_us ? now : wire_end_us) + LINK_US(len);
    uart_write_bytes(LINK_UART, wire, len);
    return wire_end_us;
}

static int64_t send_frame(uint8_t channel, const uint8_t *payload, size_t len)
{
    uint8_t wire[FRAME_WIRE_MAX];
    return send_wire(wire, frame_encode(channel, payload, len, wire, sizeof wire));
}

static void send_modem(const char *text)
{
    send_frame(FRAME_CHANNEL_MODEM, (const uint8_t *)text, strlen(text));
}

#define CONTROL(...) \
    send_frame(FRAME_CHANNEL_CONTROL, (const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))

static bool next_control(control_t *c, uint32_t timeout_ms)
{
    int64_t end = now_ms() + timeout_ms;
    do {
        pump();
        if (s_control_out != s_control_in) {
            *c = s_control[s_control_out++ % 16];
            return true;
        }
    } while (now_ms() < end);
    return false;
}

static void drop_control(uint32_t ms)
{
    control_t c;
    while (next_control(&c, ms)) {
    }
}

static int next_status(uint32_t timeout_ms)
{
    control_t c;
    return next_control(&c, timeout_ms) && c.len == 2 && c.data[0] == MSG_STATUS ? c.data[1] : -1;
}

static void expect_status(const char *name, int levels, uint8_t mask, uint8_t want)
{
    char text[112];
    snprintf(text, sizeof text, "%s: STATUS 0x%02x (want 0x%02x under mask 0x%02x)", name, levels, want, mask);
    check(text, levels >= 0 && (levels & mask) == want);
}

static bool m_has(const char *text)
{
    return memmem(s_m, s_m_len, text, strlen(text)) != NULL;
}

static bool wait_for(const char *text, uint32_t timeout_ms)
{
    int64_t end = now_ms() + timeout_ms;
    do {
        drop_control(0);
        if (m_has(text)) {
            return true;
        }
    } while (now_ms() < end);
    return false;
}

static bool at(const char *cmd, uint32_t timeout_ms)
{
    s_m_len = 0;
    send_modem(cmd);
    return wait_for("OK\r\n", timeout_ms);
}

static void check_started(void)
{
    ESP_LOGW(TAG, ">>> RESET THE GATEWAY NOW (open COM6). Waiting up to 60 s for STARTED.");
    drop_control(0);
    control_t c;
    int64_t end = now_ms() + 60000;
    bool got = false;
    while (!got && now_ms() < end) {
        got = next_control(&c, 100) && c.len == 1 && c.data[0] == MSG_STARTED;
    }
    check("STARTED arrives after a gateway reset", got);
    s_bad_frames = 0;
}

static void check_pins(void)
{
    CONTROL(MSG_PIN_SET, 2, 0);
    expect_status("PIN_SET FLIGHT low", next_status(200), ST_OUTPUTS, 0);
    CONTROL(MSG_PIN_SET, 2, 1);
    expect_status("PIN_SET FLIGHT high", next_status(200), ST_OUTPUTS, ST_FLIGHT);
    CONTROL(MSG_PIN_SET, 3, 1);
    expect_status("PIN_SET DTR high", next_status(200), ST_OUTPUTS, ST_FLIGHT | ST_DTR);
    CONTROL(MSG_PIN_SET, 3, 0);
    expect_status("PIN_SET DTR low", next_status(200), ST_OUTPUTS, ST_FLIGHT);
    CONTROL(MSG_LED_SET, 1);
    expect_status("LED_SET on", next_status(200), ST_OUTPUTS, ST_FLIGHT | ST_LED);
    CONTROL(MSG_LED_SET, 0);
    expect_status("LED_SET off", next_status(200), ST_OUTPUTS, ST_FLIGHT);
}

/* <name>,<version>,<commit> (wiki Mower-Protocol §14.3) */
static bool version_text_ok(const char *text, size_t len)
{
    static const char name[] = "rmx-mower-gateway,";
    if (len > 96 || strlen(text) != len || strncmp(text, name, sizeof name - 1) != 0) {
        return false;
    }
    for (size_t i = 0; i < len; i++) {
        if (text[i] < 0x20 || text[i] > 0x7E) {
            return false;
        }
    }
    const char *version = text + sizeof name - 1;
    const char *comma = strchr(version, ',');
    if (comma == NULL || comma == version) {
        return false;
    }
    const char *commit = comma + 1;
    size_t digits = strspn(commit, "0123456789abcdef");
    return strcmp(commit, "unknown") == 0 ||
           (digits >= 7 && (commit[digits] == '\0' || strcmp(commit + digits, "-dirty") == 0));
}

static void check_version(void)
{
    control_t c;
    char text[FRAME_PAYLOAD_MAX] = "";
    CONTROL(MSG_VERSION_GET);
    bool got = next_control(&c, 1000) && c.len > 1 && c.data[0] == MSG_VERSION;
    if (got) {
        memcpy(text, c.data + 1, c.len - 1);
        ESP_LOGI(TAG, "gateway firmware: %s", text);
    }
    check("VERSION_GET answered with name, version and commit", got && version_text_ok(text, c.len - 1));
    check("one VERSION for one question", !next_control(&c, 100));
}

static void expect_dropped(const char *name)
{
    char text[96];
    control_t c;
    snprintf(text, sizeof text, "dropped with no answer: %s", name);
    check(text, !next_control(&c, 100));
    CONTROL(MSG_STATUS_GET);
    expect_status("then STATUS_GET works, no pin changed", next_status(200), ST_OUTPUTS, ST_FLIGHT);
}

static size_t encode_raw(uint8_t *raw, size_t body, uint16_t crc_error, uint8_t *wire)
{
    uint16_t crc = frame_crc16(raw, body) ^ crc_error;
    raw[body] = (uint8_t)crc;
    raw[body + 1] = (uint8_t)(crc >> 8);
    size_t n = frame_cobs_encode(raw, body + 2, wire);
    wire[n++] = 0x00;
    return n;
}

/* Where a frame can hold a command, it holds PIN_SET FLIGHT low: a gateway that takes it answers and moves the pin. */
static void check_damaged_frames(void)
{
    uint8_t raw[8] = {FRAME_CHANNEL_CONTROL, MSG_PIN_SET, 2, 0};
    uint8_t wire[301];
    size_t n = encode_raw(raw, 4, 0x0001, wire);
    send_wire(wire, n);
    expect_dropped("bad CRC");

    n = encode_raw(raw, 4, 0, wire);
    wire[0] = 0xFF; /* a COBS block longer than the frame */
    send_wire(wire, n);
    expect_dropped("bad COBS");

    n = encode_raw(raw, 1, 0, wire);
    send_wire(wire, n);
    expect_dropped("too short (3 bytes, good CRC)");

    memset(wire, 0x11, sizeof wire);
    wire[sizeof wire - 1] = 0x00;
    send_wire(wire, sizeof wire);
    expect_dropped("too long (300 bytes)");

    raw[0] = 0x03;
    n = encode_raw(raw, 4, 0, wire);
    send_wire(wire, n);
    expect_dropped("unknown channel 0x03");

    CONTROL(0x7F, 2, 0);
    expect_dropped("unknown type 0x7f");
}

static bool wait_modem_on(uint32_t timeout_ms)
{
    int64_t start = now_ms();
    while (now_ms() - start < timeout_ms) {
        CONTROL(MSG_STATUS_GET);
        int st = next_status(1000);
        if (st >= 0 && (st & ST_MODEM)) {
            return true;
        }
        drop_control(500);
    }
    return false;
}

static bool wait_at_ready(uint32_t timeout_ms)
{
    int64_t start = now_ms();
    while (now_ms() - start < timeout_ms) {
        if (at("AT\r", 1000)) {
            ESP_LOGI(TAG, "the modem answers AT after %d ms", (int)(now_ms() - start));
            return true;
        }
    }
    return false;
}

/* The modem sends its start messages for some seconds after the first OK. */
static void wait_quiet(uint32_t quiet_ms, uint32_t max_ms)
{
    int64_t end = now_ms() + max_ms, last = now_ms();
    while (now_ms() < end && now_ms() - last < quiet_ms) {
        s_m_len = 0;
        drop_control(0);
        last = s_m_len > 0 ? now_ms() : last;
    }
}

static bool check_power_on(void)
{
    CONTROL(MSG_STATUS_GET);
    int st = next_status(200);
    if (st >= 0 && !(st & ST_MODEM)) {
        ESP_LOGI(TAG, "the modem is off: PWRKEY_PULSE 500 ms");
        CONTROL(MSG_PWRKEY_PULSE, 500 & 0xFF, 500 >> 8);
        drop_control(700);
        check("STATUS high after PWRKEY_PULSE 500 ms", wait_modem_on(30000));
    }
    bool ready = wait_at_ready(60000);
    check("the modem answers AT with OK", ready);
    if (ready) {
        wait_quiet(5000, 30000);
    }
    return ready;
}

/* Never holds "\r", "OK" or "+CFTRANTX", which the checks search for: printable, and each byte is 7 above the last. */
static uint8_t pattern_byte(size_t i)
{
    return (uint8_t)('!' + (i * 7) % 94);
}

static size_t readback_matches(size_t total)
{
    static const char head[] = "+CFTRANTX: DATA,";
    size_t at_byte = 0;
    const uint8_t *p = s_m, *end = s_m + s_m_len;
    while ((p = memmem(p, (size_t)(end - p), head, sizeof head - 1)) != NULL) {
        p += sizeof head - 1;
        size_t len = 0;
        while (p < end && (*p == ' ' || (*p >= '0' && *p <= '9'))) {
            len = *p == ' ' ? len : len * 10 + (size_t)(*p - '0');
            p++;
        }
        p += 2;
        for (size_t i = 0; i < len && p < end; i++, p++, at_byte++) {
            if (at_byte >= total || *p != pattern_byte(at_byte)) {
                return at_byte;
            }
        }
        if (p >= end) {
            break;
        }
    }
    return at_byte;
}

/* The SIM7600 loses back-to-back AT lines but takes AT+CFTRANRX raw bytes at the full rate:
 * https://github.com/jRmx0/esp-knowledge/blob/main/chips/sim7600.md#power-on-and-off-verified-on-hardware-2026-12-07 */
static void check_flow(void)
{
    const size_t total = 12400;
    check("ATE0 (no echo during the transfer)", at("ATE0\r", 1000));
    s_m_len = 0;
    send_modem("AT+CFTRANRX=\"c:/wire_test.txt\",12400\r");
    bool prompt = wait_for(">", 2000);
    check("AT+CFTRANRX prompt", prompt);
    if (!prompt) {
        return;
    }
    size_t sent = 0, last = 0, after = 0, max_after = 0, first_pause_at = 0;
    int pauses = 0, resumes = 0;
    bool paused = false, ok = false;
    s_m_len = 0;
    int64_t start = now_ms();
    while (now_ms() - start < 30000) {
        control_t c;
        while (next_control(&c, 0)) {
            if (c.data[0] == MSG_PAUSE) {
                pauses++;
                paused = true;
                after = last; /* PAUSE can arrive while the last frame goes out */
                first_pause_at = first_pause_at ? first_pause_at : sent;
            } else if (c.data[0] == MSG_RESUME) {
                resumes++;
                paused = false;
            }
        }
        ok = m_has("OK\r\n");
        if (sent == total && !paused && ok) {
            break;
        }
        size_t n = total - sent;
        n = n < FRAME_PAYLOAD_MAX ? n : FRAME_PAYLOAD_MAX;
        if (paused) {
            /* the most the autopilot can send after a PAUSE (wiki Mower-Protocol §14.4) */
            n = n < 1024 - after ? n : 1024 - after;
        }
        if (n == 0) {
            continue;
        }
        uint8_t data[FRAME_PAYLOAD_MAX];
        for (size_t i = 0; i < n; i++) {
            data[i] = pattern_byte(sent + i);
        }
        send_frame(FRAME_CHANNEL_MODEM, data, n);
        sent += n;
        last = n;
        if (paused) {
            after += n;
            max_after = after > max_after ? after : max_after;
        }
    }
    ESP_LOGI(TAG, "flow: %u bytes in %d ms, %d PAUSE (first after %u bytes), %d RESUME, up to %u bytes after PAUSE",
             (unsigned)sent, (int)(now_ms() - start), pauses, (unsigned)first_pause_at, resumes, (unsigned)max_after);
    check("PAUSE came, then RESUME", pauses >= 1 && resumes == pauses && !paused);
    check("at most 1024 bytes sent after PAUSE", max_after <= 1024);
    check("the modem took all 12400 bytes (OK after the data)", sent == total && ok && !m_has("ERROR"));
    s_m_len = 0;
    send_modem("AT+CFTRANTX=\"c:/wire_test.txt\"\r");
    bool read = wait_for("+CFTRANTX: 0", 10000);
    size_t same = readback_matches(total);
    ESP_LOGI(TAG, "flow: %u of %u bytes read back from the modem's file are the same", (unsigned)same, (unsigned)total);
    check("the file read back is the bytes sent, unchanged", read && same == total);
    check("file deleted", at("AT+FSCD=C:\r", 1000) && at("AT+FSDEL=wire_test.txt\r", 2000));
    check("ATE1 (echo back on)", at("ATE1\r", 1000));
}

static void stream(const char *name, size_t chunk, uint32_t period_us, uint32_t frames, uint32_t status_every)
{
    char text[112];
    uint32_t asked = 0, answered = 0, other = 0;
    int64_t line_free = 0;
    memset(&s_stream, 0, sizeof s_stream);
    s_stream.min = INT64_MAX;
    s_stream.chunk = chunk;
    drop_control(100);
    s_stream.on = true;
    int64_t next = esp_timer_get_time();
    for (uint32_t f = 0; f <= frames; f++) {
        int64_t until = f < frames ? next : next + 500000; /* the last turn only waits for the bytes on the way */
        do {
            control_t c;
            while (next_control(&c, 0)) {
                bool status = c.len == 2 && c.data[0] == MSG_STATUS;
                answered += status;
                other += !status;
            }
        } while (esp_timer_get_time() < until);
        if (f == frames) {
            break;
        }
        next += period_us;
        uint8_t data[FRAME_PAYLOAD_MAX];
        for (size_t i = 0; i < chunk; i++) {
            data[i] = stream_byte(s_stream.sent + i);
        }
        int64_t arrived = send_frame(FRAME_CHANNEL_MODEM, data, chunk);
        int64_t line_start = arrived > line_free ? arrived : line_free;
        line_free = line_start + MODEM_US(chunk);
        s_stream.line_start[f % LINES] = line_start;
        s_stream.first_tx = f == 0 ? arrived : s_stream.first_tx;
        s_stream.last_tx = arrived;
        s_stream.sent += chunk;
        if (status_every > 0 && f % status_every == 0) {
            CONTROL(MSG_STATUS_GET);
            asked++;
        }
    }
    s_stream.on = false;

    ESP_LOGI(TAG, "%s: %" PRIu32 " bytes sent, %" PRIu32 " came back, %" PRIu32 " wrong", name, s_stream.sent,
             s_stream.got, s_stream.wrong);
    bool same = s_stream.got == s_stream.sent && s_stream.wrong == 0;
    snprintf(text, sizeof text, "%s: no byte lost, changed or reordered", name);
    check(text, same);
    if (status_every > 0) {
        int64_t tx_us = s_stream.last_tx - s_stream.first_tx, rx_us = s_stream.last_rx - s_stream.first_rx;
        int out = (int)((int64_t)(s_stream.sent - chunk) * 1000000 / tx_us);
        int back = rx_us > 0 ? (int)((int64_t)(s_stream.got - s_stream.first_rx_len) * 1000000 / rx_us) : 0;
        ESP_LOGI(TAG, "%s: %d B/s to the modem UART, %d B/s back, for %d ms (115200 baud is 11520 B/s)", name, out, back,
                 (int)(tx_us / 1000));
        check("the rate is at least 99 % of 115200 baud in each direction", out >= 11405 && back >= 11405);
        ESP_LOGI(TAG, "%s: %" PRIu32 " STATUS_GET, %" PRIu32 " STATUS, %" PRIu32 " other control frames", name, asked,
                 answered, other);
        check("every STATUS_GET answered during the stream, no PAUSE", answered == asked && other == 0);
    }
    if (!same) {
        check("delay: not measured, because the bytes do not match", false);
        return;
    }
    uint32_t seen = 0;
    int p99 = 0;
    while ((seen += s_stream.hist[p99]) < s_stream.got - s_stream.got / 100) {
        p99++;
    }
    ESP_LOGI(TAG, "%s: delay added by the gateway, BOTH directions together, wire time subtracted: "
             "min %d, average %d, p99 %d, max %d us", name, (int)s_stream.min, (int)(s_stream.sum / s_stream.got),
             (p99 + 1) * HIST_STEP_US, (int)s_stream.max);
    snprintf(text, sizeof text, "%s: max delay below 5000 us, both directions together", name);
    check(text, s_stream.max < 5000);
}

static void run(void)
{
    check_started();
    CONTROL(MSG_STATUS_GET);
    int st = next_status(1000);
    expect_status("STATUS_GET answered, safe state", st, ST_OUTPUTS, ST_FLIGHT);
    if (st < 0) {
        return;
    }
    check_version();
    /* Only the loopback sends back exactly the bytes: the modem adds its answer, and a modem that is off is silent. */
    drop_control(500); /* wire_loopback sets the loopback just after STARTED */
    s_m_len = 0;
    send_modem("AT\r");
    drop_control(500);
    bool loopback = s_m_len == 3 && memcmp(s_m, "AT\r", 3) == 0;
    ESP_LOGI(TAG, "mode: %s", loopback ? "loopback (tools/wire_loopback)" : "modem (gateway firmware)");
    if (loopback) {
        stream("idle", 1, 20000, 500, 0);
        /* 5560 us, not 5555.6 (the time of 64 bytes at 115200 baud): the two crystals differ, and above the gateway's
         * own rate the bytes would pile up there and the delay would grow with the length of the test. */
        stream("load", 64, 5560, 6000, 16);
    } else {
        check_pins();
        check_damaged_frames();
        if (check_power_on()) {
            check_flow();
        }
    }
    drop_control(100);
    CONTROL(MSG_STATUS_GET);
    expect_status("at the end: safe state", next_status(200), ST_OUTPUTS, ST_FLIGHT);
    ESP_LOGI(TAG, "%" PRIu32 " damaged frames from the gateway", s_bad_frames);
    check("no damaged frame from the gateway", s_bad_frames == 0);
}

void app_main(void)
{
    const uart_config_t cfg = {
        .baud_rate = LINK_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(LINK_UART, 8192, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(LINK_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(LINK_UART, LINK_TX_GPIO, LINK_RX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    /* The defaults (120 bytes, 10 byte times) would hold a frame back for up to 1.3 ms and count in the delay. */
    ESP_ERROR_CHECK(uart_set_rx_full_threshold(LINK_UART, 16));
    ESP_ERROR_CHECK(uart_set_rx_timeout(LINK_UART, 2));
    frame_deframer_init(&s_deframer);
    run();
    ESP_LOGI(TAG, "%s (%d failed)", s_fail == 0 ? "PASS" : "FAIL", s_fail);
}
