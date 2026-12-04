/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 阅读页的外框（页眉、页脚、章首装饰）和一个简单的分行绘制器。
 * 页眉：书名 · 章名，细线；章首：藤蔓分隔、章名、首字下沉；页脚：叶形进度条、
 * 百分比和页码。正文排版在真机上仍由 book_layout 负责，这里的分行器用于章首
 * 段落、关于页和模拟器预览。
 *
 * Chrome for the ArcanaOS reading page (header, footer, chapter opening) and a
 * simple line breaker. Header: book · chapter over a hairline; chapter opening:
 * vine divider, chapter title, drop cap; footer: leaf progress bar, percent and
 * page number. On the device body layout stays in book_layout; this breaker
 * serves chapter openings, the about page and simulator previews.
 *
 * 冻结：只画 fb。/ Frozen: paint only.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "epdiy.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char* book;
    const char* chapter;
    int page;
    int pages;
    int permille;
    int battery_permille;
} arcana_reader_chrome_t;

/// 页眉页脚，返回正文可用区域。/ Header and footer; returns the body area.
EpdRect arcana_reader_chrome(uint8_t* fb, const arcana_reader_chrome_t* c);

/// 章首：藤蔓分隔 + 居中章名。返回下方可用的 y。/ Chapter opening: vine divider and centered title. Returns the next y.
int arcana_reader_chapter_head(uint8_t* fb, EpdRect body, const char* title);

/// 简单分行绘制：按宽度断行（中文逐字、拉丁按词），段首缩进两字。
/// drop_cap 为真时第一段首字下沉三行。返回结束 y；*consumed 返回画掉的字节数。
/// Simple line breaker: CJK per glyph, Latin per word, two-glyph indent per
/// paragraph. With drop_cap the first glyph drops three lines. Returns the end
/// y; *consumed reports the bytes drawn.
int arcana_reader_text(
    uint8_t* fb, EpdRect area, int y, int px, int line_gap, const char* text, bool drop_cap, int* consumed
);

#ifdef __cplusplus
}
#endif
