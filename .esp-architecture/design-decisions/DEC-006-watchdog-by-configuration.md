# DEC-006 The task watchdog through ESP-IDF configuration, with no block

## Context

NF-REQ-001 asks the gateway to restart when a task stops making progress. Earlier drafts had an ESP32 driver block for this.

## Decision

The task watchdog of ESP-IDF does this job: `CONFIG_ESP_TASK_WDT_PANIC=y`, and each task calls `esp_task_wdt_add` and `esp_task_wdt_reset`. Watchdog feeding is an aspect of each task, so the drafts show no block and no arrow for it.

The developer decided this in the organigram session of issue #131 (2026-12-05).

## Alternatives

- An ESP32 driver block that owns the watchdog: one more box with an arrow from every task, for two calls to ESP-IDF.

## Requirements

NF-REQ-001
