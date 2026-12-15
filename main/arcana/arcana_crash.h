/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 崩溃记录：开机时若上一次是异常重启（崩溃、看门狗、欠压），记下原因、
 * 固件版本，以及 coredump 分区里的摘要（出错任务、PC、回溯）；等 TF 卡挂载后追加写到
 * /sdcard/arcana/crash.log，写成功才擦除 coredump。用户把这个文件发来，
 * 配合同版本的 ELF 就能还原出错位置。
 *
 * ArcanaOS crash record: if the previous reset was abnormal (panic, watchdog, brownout),
 * capture the reason, firmware version and the core-dump summary (task, PC, backtrace) at
 * boot; once the TF card is mounted append it to /sdcard/arcana/crash.log and erase the core
 * dump only after a successful write. With the matching ELF the location can be decoded.
 *
 * 冻结：开机阶段只读 flash，不碰 TF 卡；写卡只在卡已挂载时由页面调用。
 * Frozen: boot only reads flash and never touches the card; card writes happen only when a page calls flush on a mounted card.
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/// 开机时调用一次：上一次异常重启则把记录留在内存里等待写卡。/ Call once at boot; keeps a record in RAM if the last reset was abnormal.
void arcana_crash_capture(void);
/// 有待写记录且卡已挂载时写卡；返回 true 表示已无待写。/ Write when a record is pending and the card is mounted; true when nothing is pending.
bool arcana_crash_flush(void);

#ifdef __cplusplus
}
#endif
