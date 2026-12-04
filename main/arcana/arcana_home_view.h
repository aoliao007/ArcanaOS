/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 首页（书房）的纯绘制部分：按一份数据模型画整页，并提供命中测试。
 * 真机页面（arcana_home.c）负责从 PMU、阅读进度里填模型；模拟器直接填假数据。
 *
 * Pure view of the ArcanaOS home ("study"): paints the page from a model and
 * hit-tests it. The device page (arcana_home.c) fills the model from the PMU
 * and reading progress; the simulator fills it with sample data.
 *
 * 冻结：只画 fb，不读硬件、不刷屏。/ Frozen: paint only; no hardware reads, no present.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "arcana_ui.h"
#include "epdiy.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    arcana_status_t status;
    /// 有没有上次读过的书。/ Whether a last-read book exists.
    bool has_book;
    char title[96];
    /// 阅读进度千分比。/ Reading progress in permille.
    int progress_permille;
    /// 进度说明，例如 "第 12 章 · 已读 37%"。/ Progress caption, e.g. "Ch. 12 · 37% read".
    char progress_text[64];
    /// 卡上书本数，<0 表示还在扫描。/ Books on the card, < 0 while scanning.
    int book_count;
    /// 首页底部箴言的序号。/ Index of the footer motto.
    int motto;
    /// 当前按下的控件，-1 无。/ Pressed control, -1 none.
    int pressed;
} arcana_home_model_t;

/// 首页上可点的控件。/ Tappable controls on the home page.
typedef enum {
    ARCANA_HOME_HIT_NONE = -1,
    ARCANA_HOME_HIT_CONTINUE = 0, ///< 继续阅读卡片 / Continue-reading card
    ARCANA_HOME_HIT_SHELF,        ///< 书架 / Shelf
    ARCANA_HOME_HIT_TRANSFER,     ///< 传书 / Transfer
    ARCANA_HOME_HIT_SYNC,         ///< 星盘同步（v0.3）/ Sync (v0.3)
    ARCANA_HOME_HIT_SETTINGS,     ///< 设置与更多 / Settings & more
    ARCANA_HOME_HIT_COUNT,
} arcana_home_hit_t;

void arcana_home_draw(uint8_t* fb, const arcana_home_model_t* m);
arcana_home_hit_t arcana_home_hit(uint16_t x, uint16_t y);
/// 控件的屏幕区域，局部刷新用。/ Control rectangle for partial refresh.
EpdRect arcana_home_rect(arcana_home_hit_t hit);
/// 箴言条数。/ Number of mottos.
int arcana_home_motto_count(void);

#ifdef __cplusplus
}
#endif
