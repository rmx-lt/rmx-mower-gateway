/*
 * Board check of the gateway with a mocked autopilot: the real components with a fake `framing`, the real modem
 * on UART1. Logs no modem byte except the Model and Revision lines of ATI.
 * Output: "bridge_mock: PASS (0 failed)" or "FAIL"; a to_modem drop logs "byte(s) from the autopilot lost".
 */
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "autopilot_link_status.h"
#include "fake_framing.h"
#include "led.h"
#include "modem_bridge.h"
#include "modem_control.h"

/* app_main of main/main.c, renamed by CMakeLists.txt */
void gateway_app_main(void);

#define PWRKEY_GPIO 4
#define FLIGHT_GPIO 25
#define DTR_GPIO 32
#define LED_GPIO 12

#define ST_MODEM AUTOPILOT_LINK_STATUS_MODEM_STATUS
#define ST_PWRKEY AUTOPILOT_LINK_STATUS_PWRKEY
#define ST_FLIGHT AUTOPILOT_LINK_STATUS_FLIGHT
#define ST_DTR AUTOPILOT_LINK_STATUS_DTR
#define ST_LED AUTOPILOT_LINK_STATUS_LED

enum {
    MSG_STARTED = 1, MSG_STATUS_GET, MSG_STATUS, MSG_PIN_SET, MSG_PWRKEY_PULSE, MSG_LED_SET, MSG_PAUSE, MSG_RESUME,
    MSG_VERSION_GET, MSG_VERSION
};

static const char *TAG = "bridge_mock";
static int s_fail;

static void check(const char *name, bool ok)
{
    ESP_LOGI(TAG, "%s: %s", ok ? "ok  " : "FAIL", name);
    if (!ok) {
        s_fail++;
    }
}

static int64_t now_ms(void)
{
    return esp_timer_get_time() / 1000;
}

static uint8_t s_m[20480];
static size_t s_m_len;

static void pump_modem(void)
{
    fake_frame_t f;
    while (fake_framing_take(FRAMING_CHANNEL_MODEM, &f, 0)) {
        size_t n = f.len <= sizeof s_m - s_m_len ? f.len : sizeof s_m - s_m_len;
        memcpy(s_m + s_m_len, f.data, n);
        s_m_len += n;
    }
}

static bool m_has(const char *text)
{
    return memmem(s_m, s_m_len, text, strlen(text)) != NULL;
}

static void send_modem(const char *text)
{
    for (size_t off = 0, len = strlen(text); off < len; off += FRAMING_PAYLOAD_MAX) {
        size_t n = len - off < FRAMING_PAYLOAD_MAX ? len - off : FRAMING_PAYLOAD_MAX;
        fake_framing_deliver(FRAMING_CHANNEL_MODEM, (const uint8_t *)text + off, n);
    }
}

static void send_control(const uint8_t *msg, size_t len)
{
    fake_framing_deliver(FRAMING_CHANNEL_CONTROL, msg, len);
}

#define CONTROL(...) send_control((const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__}))

static bool next_control(fake_frame_t *f, uint32_t timeout_ms)
{
    int64_t end = now_ms() + timeout_ms;
    do {
        pump_modem();
        if (fake_framing_take(FRAMING_CHANNEL_CONTROL, f, 1)) {
            return true;
        }
    } while (now_ms() < end);
    return false;
}

static int next_status(uint32_t timeout_ms)
{
    fake_frame_t f;
    if (!next_control(&f, timeout_ms)) {
        return -1;
    }
    return f.len == 2 && f.data[0] == MSG_STATUS ? f.data[1] : -1;
}

static void expect_status(const char *name, int levels, uint8_t mask, uint8_t want)
{
    char text[96];
    snprintf(text, sizeof text, "%s: STATUS 0x%02x (want 0x%02x under mask 0x%02x)", name, levels, want, mask);
    check(text, levels >= 0 && (levels & mask) == want);
}

static bool wait_modem(bool on, uint32_t timeout_ms)
{
    int64_t start = now_ms();
    while (now_ms() - start < timeout_ms) {
        CONTROL(MSG_STATUS_GET);
        int st = next_status(1000);
        if (st >= 0 && ((st & ST_MODEM) != 0) == on) {
            ESP_LOGI(TAG, "STATUS bit 0 is %d after %d ms", on, (int)(now_ms() - start));
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    return false;
}

static bool at(const char *cmd, uint32_t timeout_ms)
{
    s_m_len = 0;
    send_modem(cmd);
    int64_t end = now_ms() + timeout_ms;
    while (now_ms() < end) {
        fake_frame_t f;
        while (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
        }
        pump_modem();
        if (m_has("OK\r\n")) {
            return true;
        }
        if (m_has("ERROR")) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return false;
}

static void wait_quiet(uint32_t quiet_ms, uint32_t max_ms)
{
    int64_t end = now_ms() + max_ms, last = now_ms();
    size_t len = s_m_len = 0;
    while (now_ms() < end && now_ms() - last < quiet_ms) {
        fake_frame_t f;
        while (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
        }
        pump_modem();
        if (s_m_len != len) {
            len = s_m_len;
            last = now_ms();
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static bool wait_at_ready(uint32_t timeout_ms)
{
    int64_t start = now_ms(), end = start + timeout_ms;
    while (now_ms() < end) {
        if (at("AT\r", 1000)) {
            ESP_LOGI(TAG, "the modem answers AT after %d ms", (int)(now_ms() - start));
            wait_quiet(5000, 30000);
            return true;
        }
    }
    return false;
}

static void check_started(void)
{
    fake_frame_t f;
    bool got = next_control(&f, 1000);
    check("STARTED is the first control frame after the start", got && f.len == 1 && f.data[0] == MSG_STARTED);
}

static bool check_status_get(void)
{
    CONTROL(MSG_STATUS_GET);
    int st = next_status(200);
    expect_status("STATUS_GET answered, modem on, safe state", st, 0x1F, ST_MODEM | ST_FLIGHT);
    return st >= 0 && (st & ST_MODEM);
}

static void check_version(void)
{
    static const char name[] = "rmx-mower-gateway,";
    fake_frame_t f;
    CONTROL(MSG_VERSION_GET);
    bool got = next_control(&f, 200) && f.data[0] == MSG_VERSION && f.len > sizeof name && f.len <= 97 &&
               memcmp(f.data + 1, name, sizeof name - 1) == 0;
    if (got) {
        ESP_LOGI(TAG, "gateway firmware: %.*s", (int)f.len - 1, (const char *)f.data + 1);
    }
    check("VERSION_GET answered by VERSION", got);
}

static void check_pins(void)
{
    CONTROL(MSG_PIN_SET, 2, 0);
    expect_status("PIN_SET FLIGHT low", next_status(200), ST_FLIGHT, 0);
    check("FLIGHT pad low", gpio_get_level(FLIGHT_GPIO) == 0);
    CONTROL(MSG_PIN_SET, 2, 1);
    expect_status("PIN_SET FLIGHT high", next_status(200), ST_FLIGHT, ST_FLIGHT);
    check("FLIGHT pad high", gpio_get_level(FLIGHT_GPIO) == 1);
    CONTROL(MSG_PIN_SET, 3, 1);
    expect_status("PIN_SET DTR high", next_status(200), ST_DTR, ST_DTR);
    check("DTR pad high", gpio_get_level(DTR_GPIO) == 1);
    CONTROL(MSG_PIN_SET, 3, 0);
    expect_status("PIN_SET DTR low", next_status(200), ST_DTR, 0);
    check("DTR pad low", gpio_get_level(DTR_GPIO) == 0);
    CONTROL(MSG_LED_SET, 1);
    expect_status("LED_SET on", next_status(200), ST_LED, ST_LED);
    vTaskDelay(pdMS_TO_TICKS(1000));
    CONTROL(MSG_LED_SET, 0);
    expect_status("LED_SET off", next_status(200), ST_LED, 0);
    CONTROL(MSG_STATUS_GET);
    expect_status("back in the safe state", next_status(200), ST_PWRKEY | ST_FLIGHT | ST_DTR | ST_LED, ST_FLIGHT);
}

static void check_second_init(const char *name, esp_err_t err, UBaseType_t tasks_before)
{
    char text[80];
    snprintf(text, sizeof text, "%s twice starts no task and changes no pin", name);
    check(text, err == ESP_OK && uxTaskGetNumberOfTasks() == tasks_before && gpio_get_level(PWRKEY_GPIO) == 0 &&
                    gpio_get_level(FLIGHT_GPIO) == 1 && gpio_get_level(DTR_GPIO) == 1 && gpio_get_level(LED_GPIO) == 1);
}

static void check_inits_twice(void)
{
    const modem_bridge_tasks_t bridge = {
        .to_modem_priority = 11, .to_modem_stack = 3072, .to_autopilot_priority = 11, .to_autopilot_stack = 3072};
    CONTROL(MSG_PIN_SET, 3, 1);
    next_status(200);
    CONTROL(MSG_LED_SET, 1);
    expect_status("DTR and LED on before the second inits", next_status(200), ST_DTR | ST_LED, ST_DTR | ST_LED);
    gpio_input_enable(LED_GPIO);

    UBaseType_t tasks = uxTaskGetNumberOfTasks();
    check_second_init("modem_control_init", modem_control_init(5, 3072), tasks);
    check_second_init("modem_bridge_init", modem_bridge_init(&bridge), tasks);
    check_second_init("led_init", led_init(), tasks);

    CONTROL(MSG_PIN_SET, 3, 0);
    next_status(200);
    CONTROL(MSG_LED_SET, 0);
    expect_status("back in the safe state after the second inits", next_status(200),
                  ST_PWRKEY | ST_FLIGHT | ST_DTR | ST_LED, ST_FLIGHT);
}

static void check_pulse(uint16_t ms, bool send_during, bool modem_on)
{
    fake_frame_t stale;
    while (next_control(&stale, 50)) {
    } /* a STATUS left from wait_modem would count as sent during the pulse */
    CONTROL(MSG_PWRKEY_PULSE, (uint8_t)(ms & 0xFF), (uint8_t)(ms >> 8));
    int64_t t0 = esp_timer_get_time(), rise = -1, fall = -1, status_at = -1;
    int frames_during = 0, status = -1, rises = 0;
    bool sent = false;
    while (esp_timer_get_time() - t0 < (int64_t)(ms + 1500) * 1000) {
        int64_t t = esp_timer_get_time();
        int level = gpio_get_level(PWRKEY_GPIO);
        if (level && (rise < 0 || fall >= 0)) {
            rises++;
            rise = rise < 0 ? t : rise;
        }
        if (!level && rise >= 0 && fall < 0) {
            fall = t;
        }
        if (send_during && !sent && rise >= 0 && t - rise > 100000) {
            CONTROL(MSG_PIN_SET, 1, 0);
            CONTROL(MSG_PWRKEY_PULSE, 100, 0);
            sent = true;
        }
        fake_frame_t f;
        if (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
            if (fall < 0 && rise >= 0 && !gpio_get_level(PWRKEY_GPIO)) {
                fall = esp_timer_get_time(); /* the pad fell between the read above and this frame */
            }
            /* The modem can start while PWRKEY is still high, so this STATUS is allowed during the pulse. */
            bool input_change = f.len == 2 && f.data[0] == MSG_STATUS && ((f.data[1] & ST_MODEM) != 0) != modem_on;
            if (input_change) {
                modem_on = !modem_on;
                ESP_LOGI(TAG, "STATUS input %d, %d ms after PWRKEY rose", modem_on, (int)((esp_timer_get_time() - rise) / 1000));
            }
            if (fall < 0) {
                frames_during += input_change ? 0 : 1;
            } else if (status < 0 && f.len == 2 && f.data[0] == MSG_STATUS) {
                status = f.data[1];
                status_at = esp_timer_get_time();
            }
        }
        pump_modem();
        vTaskDelay(1);
    }
    int high_ms = rise >= 0 && fall >= 0 ? (int)((fall - rise) / 1000) : -1;
    int lag_ms = status_at >= 0 ? (int)((status_at - fall) / 1000) : -1;
    ESP_LOGI(TAG, "PWRKEY_PULSE %u ms: high for %d ms (measured at the pad), STATUS %d ms after the fall", ms, high_ms,
             lag_ms);
    check("PWRKEY high for the pulse time (+-5 ms)", high_ms >= ms - 5 && high_ms <= ms + 5);
    check("during the pulse no control frame but a STATUS input change", frames_during == 0);
    expect_status("STATUS at the end of the pulse", status, ST_PWRKEY, 0);
    check("STATUS within 20 ms after the pulse", lag_ms >= 0 && lag_ms <= 20);
    if (send_during) {
        check("PIN_SET and PWRKEY_PULSE during the pulse dropped (one pulse only)", sent && rises == 1);
    }
}

static void check_pwrkey(bool modem_on)
{
    check_pulse(500, true, modem_on);
    if (!modem_on) {
        check("the 500 ms pulse turned the modem on (STATUS bit 0)", wait_modem(true, 30000));
    } else {
        /* A 500 ms PWRKEY pulse leaves a running SIM7600 on; 3 s turns it off:
         * https://github.com/jRmx0/esp-knowledge/blob/main/chips/sim7600.md#power-on-and-off-verified-on-hardware-2026-12-07 */
        bool off = wait_modem(false, 15000);
        ESP_LOGI(TAG, "500 ms pulse on a running modem: %s", off ? "it turned off" : "no change within 15 s");
        if (!off) {
            check_pulse(3000, false, true);
            check("the 3000 ms pulse turned the modem off (STATUS bit 0)", wait_modem(false, 30000));
        }
        check_pulse(500, false, false);
        check("the 500 ms pulse turned the modem on again (STATUS bit 0)", wait_modem(true, 30000));
    }
    check("the modem answers AT after the power-on", wait_at_ready(40000));
}

static void log_ati_line(const char *key)
{
    const uint8_t *p = memmem(s_m, s_m_len, key, strlen(key));
    if (p == NULL) {
        return;
    }
    const uint8_t *e = memchr(p, '\r', s_m_len - (size_t)(p - s_m));
    ESP_LOGI(TAG, "ATI: %.*s", (int)(e != NULL ? e - p : 0), (const char *)p);
}

static void check_at(void)
{
    static const char want[] = "AT\r\r\nOK\r\n"; /* the echo, then OK */
    bool ok = at("AT\r", 1000);
    check("AT reaches the modem and OK comes back unchanged",
          ok && s_m_len == strlen(want) && memcmp(s_m, want, s_m_len) == 0);
    ok = at("ATI\r", 2000);
    check("ATI answered: echo, Model, Revision, OK",
          ok && s_m_len > 10 && memcmp(s_m, "ATI\r\r\n", 6) == 0 && m_has("\r\nModel: ") && m_has("\r\nRevision: ") &&
              memcmp(s_m + s_m_len - 6, "\r\nOK\r\n", 6) == 0);
    log_ati_line("Model: ");
    log_ati_line("Revision: ");
    s_m_len = 0; /* drop the rest of ATI: it can hold the IMEI */
}

/* Never holds "\r", "OK" or "+CFTRANTX", which the checks search for: printable, and each byte is 7 above the last. */
static uint8_t pattern_byte(size_t i)
{
    return (uint8_t)('!' + (i * 7) % 94);
}

static bool wait_for(const char *text, uint32_t timeout_ms)
{
    int64_t end = now_ms() + timeout_ms;
    while (now_ms() < end) {
        fake_frame_t f;
        while (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
        }
        pump_modem();
        if (m_has(text)) {
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    return false;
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
    }
    return at_byte;
}

/* The SIM7600 loses back-to-back AT lines but takes AT+CFTRANRX raw bytes at the full rate:
 * https://github.com/jRmx0/esp-knowledge/blob/main/chips/sim7600.md#power-on-and-off-verified-on-hardware-2026-12-07 */
static void check_flow(void)
{
    static const char file_cmd[] = "AT+CFTRANRX=\"c:/bridge_mock.txt\",12400\r";
    const size_t total = 12400;
    check("ATE0 (no echo during the transfer)", at("ATE0\r", 1000));
    s_m_len = 0;
    send_modem(file_cmd);
    check("AT+CFTRANRX prompt", wait_for(">", 2000));
    size_t sent = 0, after = 0, max_after = 0, first_pause_at = 0;
    int pauses = 0, resumes = 0;
    bool paused = false, ok = false;
    s_m_len = 0;
    int64_t start = now_ms(), end = start + 30000;
    while (now_ms() < end) {
        fake_frame_t f;
        while (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
            if (f.data[0] == MSG_PAUSE) {
                pauses++;
                paused = true;
                after = 0;
                first_pause_at = first_pause_at ? first_pause_at : sent;
            } else if (f.data[0] == MSG_RESUME) {
                resumes++;
                paused = false;
            }
        }
        pump_modem();
        ok = m_has("OK\r\n");
        if (sent == total && !paused && ok) {
            break;
        }
        size_t n = total - sent;
        n = n < FRAMING_PAYLOAD_MAX ? n : FRAMING_PAYLOAD_MAX;
        if (paused) {
            /* the most the autopilot can send after a PAUSE (wiki Mower-Protocol §14.4) */
            n = n < 1024 - after ? n : 1024 - after;
        }
        if (n > 0) {
            uint8_t frame[FRAMING_PAYLOAD_MAX];
            for (size_t i = 0; i < n; i++) {
                frame[i] = pattern_byte(sent + i);
            }
            fake_framing_deliver(FRAMING_CHANNEL_MODEM, frame, n);
            sent += n;
            if (paused) {
                after += n;
                max_after = after > max_after ? after : max_after;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(3)); /* about the link's rate: a full frame takes 2.8 ms */
    }
    ESP_LOGI(TAG, "flow: %u bytes in %d ms, %d PAUSE (first after %u bytes), %d RESUME, up to %u bytes after PAUSE",
             (unsigned)sent, (int)(now_ms() - start), pauses, (unsigned)first_pause_at, resumes, (unsigned)max_after);
    check("more than 8192 bytes sent", sent == total && total > 8192);
    check("PAUSE came, then RESUME", pauses >= 1 && resumes == pauses && !paused);
    check("the modem took all 12400 bytes (OK after the data)", ok && !m_has("ERROR"));
    s_m_len = 0;
    send_modem("AT+CFTRANTX=\"c:/bridge_mock.txt\"\r");
    bool read = wait_for("+CFTRANTX: 0", 10000);
    size_t same = readback_matches(total);
    ESP_LOGI(TAG, "flow: %u of %u bytes read back from the modem's file are the same", (unsigned)same, (unsigned)total);
    check("the file read back is the bytes sent, unchanged (no byte dropped)", read && same == total);
    s_m_len = 0;
    check("file deleted", at("AT+FSCD=C:\r", 1000) && at("AT+FSDEL=bridge_mock.txt\r", 2000));
    check("ATE1 (echo back on)", at("ATE1\r", 1000));
}

static void check_bad_messages(void)
{
    static const struct {
        const char *name;
        uint8_t len;
        uint8_t msg[4];
    } bad[] = {
        {"unknown type 0x00", 1, {0x00}},
        {"unknown type 0x7f", 1, {0x7F}},
        {"unknown type 0xff", 3, {0xFF, 1, 1}},
        {"STATUS_GET with a body", 2, {MSG_STATUS_GET, 0}},
        {"VERSION_GET with a body", 2, {MSG_VERSION_GET, 0}},
        {"PIN_SET too short", 2, {MSG_PIN_SET, 2}},
        {"PIN_SET too long", 4, {MSG_PIN_SET, 2, 0, 0}},
        {"PWRKEY_PULSE too short", 2, {MSG_PWRKEY_PULSE, 0xF4}},
        {"LED_SET without a body", 1, {MSG_LED_SET}},
        {"LED_SET too long", 3, {MSG_LED_SET, 1, 0}},
        {"PIN_SET pin 0", 3, {MSG_PIN_SET, 0, 1}},
        {"PIN_SET pin 4", 3, {MSG_PIN_SET, 4, 1}},
        {"PIN_SET FLIGHT level 2", 3, {MSG_PIN_SET, 2, 2}},
        {"PIN_SET PWRKEY level 2", 3, {MSG_PIN_SET, 1, 2}},
        {"PWRKEY_PULSE 0 ms", 3, {MSG_PWRKEY_PULSE, 0, 0}},
        {"PWRKEY_PULSE 5001 ms", 3, {MSG_PWRKEY_PULSE, 0x89, 0x13}},
        {"LED_SET level 2", 2, {MSG_LED_SET, 2}},
        {"STARTED (gateway to autopilot)", 1, {MSG_STARTED}},
        {"STATUS (gateway to autopilot)", 2, {MSG_STATUS, 0x1F}},
        {"PAUSE (gateway to autopilot)", 1, {MSG_PAUSE}},
        {"RESUME (gateway to autopilot)", 1, {MSG_RESUME}},
        {"VERSION (gateway to autopilot)", 2, {MSG_VERSION, 'a'}},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        send_control(bad[i].msg, bad[i].len);
        fake_frame_t f;
        bool answered = next_control(&f, 100);
        bool pins_safe = !gpio_get_level(PWRKEY_GPIO) && gpio_get_level(FLIGHT_GPIO) && !gpio_get_level(DTR_GPIO);
        char text[80];
        snprintf(text, sizeof text, "dropped: %s", bad[i].name);
        check(text, !answered && pins_safe);
    }
    CONTROL(MSG_STATUS_GET);
    expect_status("then STATUS_GET works, no level changed", next_status(200), 0x1F, ST_MODEM | ST_FLIGHT);
    CONTROL(MSG_LED_SET, 1);
    expect_status("then LED_SET on works", next_status(200), ST_LED, ST_LED);
    CONTROL(MSG_LED_SET, 0);
    expect_status("then LED_SET off works", next_status(200), ST_LED, 0);
}

static void autopilot_mock(void *arg)
{
    (void)arg;
    check_started();
    bool modem_on = check_status_get();
    check_version();
    check_pins();
    check_inits_twice();
    check_pwrkey(modem_on);
    check_at();
    check_flow();
    check_bad_messages();
    CONTROL(MSG_STATUS_GET);
    expect_status("at the end: modem on, safe state", next_status(200), 0x1F, ST_MODEM | ST_FLIGHT);
    ESP_LOGI(TAG, "%s (%d failed)", s_fail == 0 ? "PASS" : "FAIL", s_fail);
    for (;;) {
        fake_frame_t f;
        while (fake_framing_take(FRAMING_CHANNEL_CONTROL, &f, 0)) {
        }
        pump_modem();
        s_m_len = 0;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void)
{
    gateway_app_main();
    /* The priority of framing_rx, because the mock calls the receivers in its place. */
    xTaskCreate(autopilot_mock, "autopilot_mock", 8192, NULL, 12, NULL);
}
