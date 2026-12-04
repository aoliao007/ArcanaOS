/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 启动健康检查的实现，见 arcana_boot.h。/ Boot health check; see arcana_boot.h.
 *
 * 冻结：只在显示和触摸都就绪之后调用，太早标记会让坏版本躲过回滚。
 * Frozen: call only after display and touch are up; marking too early lets a bad image escape rollback.
 */
#include "arcana_boot.h"

#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"

static const char* TAG = "arcana_boot";

bool arcana_boot_mark_healthy(void) {
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    if (running == NULL || esp_ota_get_state_partition(running, &state) != ESP_OK) return false;
    if (state != ESP_OTA_IMG_PENDING_VERIFY) return false;
    esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
    ESP_LOGI(TAG, "first boot of %s on %s: %s", arcana_boot_version(), running->label, esp_err_to_name(err));
    return err == ESP_OK;
}

const char* arcana_boot_version(void) {
    const esp_app_desc_t* desc = esp_app_get_description();
    return desc ? desc->version : "?";
}
