/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 崩溃记录的实现，见 arcana_crash.h。/ Crash record; see arcana_crash.h.
 */
#include "arcana_crash.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "arcana_boot.h"
#include "esp_core_dump.h"
#include "esp_log.h"
#include "esp_system.h"
#include "read_pico_sd.h"

static const char* TAG = "arcana_crash";
static char s_record[640];
static bool s_pending;
static bool s_has_dump;

static const char* reason_name(esp_reset_reason_t r) {
    switch (r) {
        case ESP_RST_PANIC: return "panic";
        case ESP_RST_INT_WDT: return "interrupt watchdog";
        case ESP_RST_TASK_WDT: return "task watchdog";
        case ESP_RST_WDT: return "other watchdog";
        case ESP_RST_BROWNOUT: return "brownout";
        default: return NULL;
    }
}

void arcana_crash_capture(void) {
    const char* why = reason_name(esp_reset_reason());
    if (!why) return;
    int n = snprintf(s_record, sizeof(s_record), "---\nfirmware: %s\nreset: %s\n", arcana_boot_version(), why);
    if (esp_core_dump_image_check() == ESP_OK) {
        esp_core_dump_summary_t sum;
        if (esp_core_dump_get_summary(&sum) == ESP_OK) {
            s_has_dump = true;
            n += snprintf(s_record + n, sizeof(s_record) - (size_t)n, "task: %.16s\npc: 0x%08lx\nbacktrace:",
                          sum.exc_task, (unsigned long)sum.exc_pc);
            for (uint32_t i = 0; i < sum.exc_bt_info.depth && i < 16 && n < (int)sizeof(s_record) - 16; ++i)
                n += snprintf(s_record + n, sizeof(s_record) - (size_t)n, " 0x%08lx", (unsigned long)sum.exc_bt_info.bt[i]);
            n += snprintf(s_record + n, sizeof(s_record) - (size_t)n, "%s\nelf_sha256: %.16s\n",
                          sum.exc_bt_info.corrupted ? " (corrupted)" : "", (const char*)sum.app_elf_sha256);
        }
    }
    s_pending = true;
    ESP_LOGW(TAG, "abnormal reset (%s), record pending", why);
}

bool arcana_crash_flush(void) {
    if (!s_pending) return true;
    read_pico_sd_info_t info = {0};
    if (read_pico_sd_get_info(&info) != ESP_OK || !info.mounted) return false;
    mkdir("/sdcard/arcana", 0775);
    FILE* f = fopen("/sdcard/arcana/crash.log", "a");
    if (!f) return false;
    bool ok = fputs(s_record, f) >= 0;
    ok = (fclose(f) == 0) && ok;
    if (!ok) return false;
    // 写卡成功才擦 coredump，免得记录丢失。/ Erase the core dump only after the card write succeeded.
    if (s_has_dump) (void)esp_core_dump_image_erase();
    s_pending = false;
    ESP_LOGI(TAG, "crash record written to /sdcard/arcana/crash.log");
    return true;
}
