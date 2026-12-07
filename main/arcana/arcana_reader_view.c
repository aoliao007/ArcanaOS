/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 阅读页外框与简单分行器的实现，见 arcana_reader_view.h。
 * Reading chrome and simple line breaker; see arcana_reader_view.h.
 *
 * 冻结：只画 fb。/ Frozen: paint only.
 */

#include "arcana_reader_view.h"

#include <stdio.h>
#include <string.h>

#include "arcana_ornament.h"
#include "arcana_ui.h"
#include "ttf_font.h"
#include "ui_kit.h"

#define READER_HEAD_H 64
#define READER_FOOT_H 70

EpdRect arcana_reader_chrome(uint8_t* fb, const arcana_reader_chrome_t* c) {
    ui_clear_page(fb);
    char head[160];
    snprintf(head, sizeof(head), "%s  ·  %s", c->book ? c->book : "", c->chapter ? c->chapter : "");
    ui_text_vc(fb, UI_LOCK_WIDTH / 2, READER_HEAD_H / 2 + 4, 24, head, EPD_DRAW_ALIGN_CENTER, false);
    ui_hairline(fb, READER_HEAD_H, UI_MARGIN, ui_content_width(), UI_GRAY_LIGHT);

    const int fy = UI_LOCK_HEIGHT - READER_FOOT_H;
    ui_hairline(fb, fy, UI_MARGIN, ui_content_width(), UI_GRAY_LIGHT);
    char pct[16], pg[32];
    snprintf(pct, sizeof(pct), "%d%%", (c->permille + 5) / 10);
    snprintf(pg, sizeof(pg), "%d / %d", c->page, c->pages);
    const int cy = fy + READER_FOOT_H / 2 + 2;
    ui_text_vc(fb, UI_MARGIN, cy, 24, pct, EPD_DRAW_ALIGN_LEFT, false);
    ui_text_vc(fb, ui_content_right(), cy, 24, pg, EPD_DRAW_ALIGN_RIGHT, false);
    int pl = UI_MARGIN + 80, pr = ui_content_right() - ttf_text_width_px(24, pg) - 40;
    arcana_progress(fb, (EpdRect){ pl, cy - 10, pr - pl, 20 }, c->permille);
    return (EpdRect){ UI_MARGIN + 6, READER_HEAD_H + 28, ui_content_width() - 12, fy - READER_HEAD_H - 48 };
}

int arcana_reader_chapter_head(uint8_t* fb, EpdRect body, const char* title) {
    int y = body.y + 34;
    arcana_flourish(fb, UI_LOCK_WIDTH / 2, y, 200);
    int old = ttf_get_weight();
    ttf_set_weight(700);
    ui_text(fb, UI_LOCK_WIDTH / 2, y + 30, 44, title, EPD_DRAW_ALIGN_CENTER, false);
    ttf_set_weight(old);
    arcana_star(fb, UI_LOCK_WIDTH / 2, y + 112, 7, UI_GRAY_BLACK);
    return y + 140;
}

static size_t utf8_len(unsigned char c) {
    return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
}

// 行首禁止出现的标点。/ Punctuation that must not start a line.
static bool no_line_start(const char* p) {
    static const char* const k[] = { "，", "。", "、", "；", "：", "！", "？", "」", "』", "”", "）", "…" };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        if (!strncmp(p, k[i], strlen(k[i]))) return true;
    }
    return false;
}

int arcana_reader_text(
    uint8_t* fb, EpdRect area, int y, int px, int line_gap, const char* text, bool drop_cap, int* consumed
) {
    const int lh = px + line_gap;
    const char* p = text;
    const int indent = ttf_text_width_px(px, "汉汉");
    int cap_lines = 0, cap_w = 0;
    bool para_start = true;
    while (*p) {
        if (*p == '\n') {
            ++p;
            para_start = true;
            y += line_gap / 2;
            continue;
        }
        if (y + lh > area.y + area.height) break;
        int x0 = area.x;
        int w = area.width;
        if (para_start && drop_cap && p == text) {
            char ch[8] = { 0 };
            size_t n = utf8_len((unsigned char)*p);
            memcpy(ch, p, n);
            int side = lh * 2 - line_gap / 2;
            cap_w = side + 16;
            arcana_drop_cap(fb, area.x, y + 2, side, ch);
            p += n;
            cap_lines = 2;
            para_start = false;
        }
        if (cap_lines > 0) {
            x0 += cap_w;
            w -= cap_w;
            --cap_lines;
        } else if (para_start) {
            x0 += indent;
            w -= indent;
        }
        para_start = false;
        // 逐字累积，超宽就断；下一行首若是禁则标点，把它挤进本行。
        // Accumulate glyphs until too wide; pull a forbidden line-start punctuation into this line.
        char line[512];
        size_t n = 0;
        while (p[n] && p[n] != '\n') {
            size_t step = utf8_len((unsigned char)p[n]);
            if (n + step >= sizeof(line) - 8) break;
            memcpy(line, p, n + step);
            line[n + step] = 0;
            if (ttf_text_width_px(px, line) > w) break;
            n += step;
        }
        while (p[n] && p[n] != '\n' && no_line_start(p + n) && n + 8 < sizeof(line)) n += utf8_len((unsigned char)p[n]);
        memcpy(line, p, n);
        line[n] = 0;
        ui_text(fb, x0, y, px, line, EPD_DRAW_ALIGN_LEFT, false);
        p += n;
        y += lh;
        if (n == 0) break;
    }
    if (consumed) *consumed = (int)(p - text);
    return y;
}
