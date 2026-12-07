/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 衬线标题位图表的数据结构，表本身由 tools/art/gen_titles.py 生成到 arcana_titles.c。
 * Data layout of the serif title bitmap table; the table itself is generated into arcana_titles.c.
 */
#pragma once

#include <stdint.h>

typedef struct {
    const char* text;      ///< 标题字符串 / Title string
    uint8_t px;            ///< 对应的 ui_text 字号 / Matching ui_text size
    uint16_t width;        ///< 位图宽 / Bitmap width
    uint16_t height;       ///< 位图高 / Bitmap height
    int16_t baseline;      ///< 位图顶到基线 / Top of bitmap to baseline
    uint32_t len;          ///< RLE 字节数 / RLE byte count
    const uint8_t* rle;    ///< 高 4 位灰度、低 4 位行程-1 / High nibble gray, low nibble run−1
} arcana_title_bmp_t;

extern const arcana_title_bmp_t arcana_title_table[];
extern const int arcana_title_count;
