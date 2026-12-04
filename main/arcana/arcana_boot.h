/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 启动健康检查：新版本首次启动、屏幕和触摸都正常起来后，把当前
 * OTA 分区标记为有效；做不到这一步就重启时，引导程序会自动回滚到旧版本。
 *
 * ArcanaOS boot health check: once a freshly installed image has brought up the
 * display and touch, mark the running OTA slot valid. If it never gets here,
 * the bootloader rolls back to the previous image on the next reset.
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// 当前分区若处于待验证状态则标记有效。返回 true 表示这次是升级后的首次启动。
/// Mark the running slot valid if it is pending verification. Returns true on the first boot after an update.
bool arcana_boot_mark_healthy(void);

/// 当前运行的固件版本字符串（来自应用描述）。/ Running firmware version string (from the app descriptor).
const char* arcana_boot_version(void);

#ifdef __cplusplus
}
#endif
