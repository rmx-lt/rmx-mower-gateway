#pragma once

/* Stacks in bytes. Priorities chosen against the ESP-IDF system tasks:
 * https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/performance/speed.html#task-priorities */

#define TASK_FRAMING_RX_PRIORITY 12
#define TASK_FRAMING_RX_STACK 3072
#define TASK_FRAMING_TX_PRIORITY 12
#define TASK_FRAMING_TX_STACK 3072
#define TASK_TO_MODEM_PRIORITY 11
#define TASK_TO_MODEM_STACK 3072
#define TASK_TO_AUTOPILOT_PRIORITY 11
#define TASK_TO_AUTOPILOT_STACK 3072
#define TASK_MODEM_CONTROL_PRIORITY 5
#define TASK_MODEM_CONTROL_STACK 3072
