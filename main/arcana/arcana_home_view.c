/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 首页（书房）布局：状态栏、问候、继续阅读卡、四格入口、底部箴言、菜单把手。
 * Home ("study") layout: status bar, greeting, continue card, four entry tiles,
 * footer motto and the menu handle.
 *
 * 冻结：只画 fb，不读硬件、不刷屏。/ Frozen: paint only; no hardware reads, no present.
 */

#include "arcana_home_view.h"

#include <stdio.h>
#include <string.h>

#include "arcana_ornament.h"
#include "ttf_font.h"
#include "ui_kit.h"
#include "ui_menu.h"

#define HOME_GREET_Y 92
#define HOME_CARD_Y 236
#define HOME_CARD_H 360
#define HOME_TILE_Y 628
#define HOME_TILE_H 176
#define HOME_MOTTO_Y 1046

static const char* const s_mottos[] = {
    "书页之间，自有秘境。",
    "每一次翻页，都是一句咒语。",
    "静坐一隅，与古人夜谈。",
    "灯下一卷，胜过万千喧嚣。",
    "叶落知秋，书启知心。",
};

int arcana_home_motto_count(void) {
    return (int)(sizeof(s_mottos) / sizeof(s_mottos[0]));
}

EpdRect arcana_home_rect(arcana_home_hit_t hit) {
    const int x = UI_MARGIN, w = ui_content_width();
    switch (hit) {
        case ARCANA_HOME_HIT_CONTINUE:
            return (EpdRect){ x, HOME_CARD_Y, w, HOME_CARD_H };
        case ARCANA_HOME_HIT_SHELF:
        case ARCANA_HOME_HIT_TRANSFER:
        case ARCANA_HOME_HIT_SYNC:
        case ARCANA_HOME_HIT_SETTINGS: {
            int i = (int)hit - (int)ARCANA_HOME_HIT_SHELF;
            int tw = (w - UI_GAP * 2) / 2;
            return (EpdRect){ x + (i % 2) * (tw + UI_GAP * 2), HOME_TILE_Y + (i / 2) * (HOME_TILE_H + UI_GAP * 2), tw, HOME_TILE_H };
        }
        default:
            return (EpdRect){ 0 };
    }
}

arcana_home_hit_t arcana_home_hit(uint16_t x, uint16_t y) {
    for (int i = 0; i < ARCANA_HOME_HIT_COUNT; ++i) {
        if (ui_rect_hit(arcana_home_rect((arcana_home_hit_t)i), x, y)) return (arcana_home_hit_t)i;
    }
    return ARCANA_HOME_HIT_NONE;
}

static void draw_continue(uint8_t* fb, const arcana_home_model_t* m) {
    EpdRect r = arcana_home_rect(ARCANA_HOME_HIT_CONTINUE);
    arcana_box(fb, r, m->pressed == ARCANA_HOME_HIT_CONTINUE ? ARCANA_BOX_PRESSED : ARCANA_BOX_NORMAL);
    const int pad = 34;
    EpdRect cover = { r.x + pad, r.y + pad + 4, 176, r.height - 2 * pad - 8 };
    int tx = cover.x + cover.width + 30, tr = r.x + r.width - pad;
    int old = ttf_get_weight();
    if (!m->has_book) {
        arcana_cover_placeholder(fb, cover, "秘");
        ui_text(fb, tx, r.y + 56, UI_PX_CAPTION, "尚未开卷", EPD_DRAW_ALIGN_LEFT, false);
        ttf_set_weight(700);
        ui_text(fb, tx, r.y + 100, 44, "放入第一本书", EPD_DRAW_ALIGN_LEFT, false);
        ttf_set_weight(old);
        ui_text(fb, tx, r.y + 172, UI_PX_CAPTION, "把 EPUB / TXT 放进 TF 卡的", EPD_DRAW_ALIGN_LEFT, false);
        ui_text(fb, tx, r.y + 210, UI_PX_CAPTION, "Books 目录，或用「传书」。", EPD_DRAW_ALIGN_LEFT, false);
        return;
    }
    arcana_cover_placeholder(fb, cover, m->title);
    ui_text(fb, tx, r.y + 46, 30, "继续阅读", EPD_DRAW_ALIGN_LEFT, false);
    int lw = arcana_title_width(30, "继续阅读");
    if (lw < 0) lw = ttf_text_width_px(30, "继续阅读");
    arcana_lozenge(fb, tx + lw + 16, r.y + 46 + 20, 6, 5, true, UI_GRAY_BLACK);
    arcana_dots(fb, tx + lw + 28, r.y + 46 + 20, tr - tx - lw - 28, 5, UI_GRAY_BLACK);
    // 书名最多两行，按宽度粗切。/ Title on up to two lines, split by width.
    ttf_set_weight(700);
    const int tpx = 42, max_w = tr - tx;
    char line[2][96] = { { 0 }, { 0 } };
    const char* p = m->title;
    for (int ln = 0; ln < 2 && *p; ++ln) {
        size_t n = 0;
        while (p[n]) {
            unsigned char c = (unsigned char)p[n];
            size_t step = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
            char probe[96];
            if (n + step >= sizeof(probe)) break;
            memcpy(probe, p, n + step);
            probe[n + step] = 0;
            if (ttf_text_width_px(tpx, probe) > max_w) break;
            n += step;
        }
        if (n == 0) break;
        memcpy(line[ln], p, n);
        line[ln][n] = 0;
        p += n;
        if (ln == 1 && *p && n >= 3) strcpy(line[ln] + n - 3, "…");
    }
    ui_text(fb, tx, r.y + 96, tpx, line[0], EPD_DRAW_ALIGN_LEFT, false);
    if (line[1][0]) ui_text(fb, tx, r.y + 150, tpx, line[1], EPD_DRAW_ALIGN_LEFT, false);
    ttf_set_weight(old);
    arcana_progress(fb, (EpdRect){ tx, r.y + 232, tr - tx - 10, 20 }, m->progress_permille);
    ui_text(fb, tx, r.y + 262, UI_PX_CAPTION, m->progress_text, EPD_DRAW_ALIGN_LEFT, false);
    // 「翻开」提示 / "open" hint
    ui_text_vc(fb, tr, r.y + r.height - 52, 30, "翻开秘典  ›", EPD_DRAW_ALIGN_RIGHT, false);
}

static void draw_tile(uint8_t* fb, arcana_home_hit_t hit, arcana_icon_t icon, const char* name, const char* sub, bool pressed, bool dim) {
    EpdRect r = arcana_home_rect(hit);
    arcana_box(fb, r, pressed ? ARCANA_BOX_PRESSED : ARCANA_BOX_NORMAL);
    int cx = r.x + r.width / 2;
    arcana_icon(fb, icon, cx, r.y + 58, 56);
    int old = ttf_get_weight();
    ttf_set_weight(700);
    ui_text(fb, cx, r.y + 96, 38, name, EPD_DRAW_ALIGN_CENTER, false);
    ttf_set_weight(old);
    ui_text(fb, cx, r.y + 140, 24, sub, EPD_DRAW_ALIGN_CENTER, false);
    if (dim) {
        // 未开放：右上角一个小星标。/ Not yet available: a small star at the top-right.
        arcana_star(fb, r.x + r.width - 36, r.y + 34, 9, UI_GRAY_BLACK);
    }
}

void arcana_home_draw(uint8_t* fb, const arcana_home_model_t* m) {
    ui_clear_page(fb);
    arcana_status_bar(fb, &m->status);

    // 左侧 C 符印徽章，右侧衬线标题。/ The C sigil medallion on the left, serif title on the right.
    arcana_sigil(fb, UI_MARGIN + 54, HOME_GREET_Y + 50, 54, true);
    const int title_x = UI_MARGIN + 132;
    int old = ttf_get_weight();
    ttf_set_weight(700);
    ui_text(fb, title_x, HOME_GREET_Y - 4, 56, "秘典书房", EPD_DRAW_ALIGN_LEFT, false);
    ttf_set_weight(old);
    char sub[64];
    if (m->book_count < 0) snprintf(sub, sizeof(sub), "正在清点书卷……");
    else if (m->book_count == 0) snprintf(sub, sizeof(sub), "书架还空着，等你放入第一卷");
    else snprintf(sub, sizeof(sub), "书架上有 %d 卷书", m->book_count);
    ui_text(fb, title_x + 2, HOME_GREET_Y + 72, UI_PX_CAPTION, sub, EPD_DRAW_ALIGN_LEFT, false);
    arcana_flourish(fb, UI_LOCK_WIDTH / 2, HOME_CARD_Y - 18, ui_content_width() / 2);

    draw_continue(fb, m);

    draw_tile(fb, ARCANA_HOME_HIT_SHELF, ARCANA_ICON_BOOK, "书架", "全部书卷", m->pressed == ARCANA_HOME_HIT_SHELF, false);
    draw_tile(fb, ARCANA_HOME_HIT_TRANSFER, ARCANA_ICON_SCROLL, "传书", "Wi-Fi 网页上传", m->pressed == ARCANA_HOME_HIT_TRANSFER, false);
    draw_tile(fb, ARCANA_HOME_HIT_SYNC, ARCANA_ICON_ASTROLABE, "星盘同步", "即将开启", m->pressed == ARCANA_HOME_HIT_SYNC, true);
    draw_tile(fb, ARCANA_HOME_HIT_SETTINGS, ARCANA_ICON_KEY, "设置", "字体 · 睡眠 · 更多", m->pressed == ARCANA_HOME_HIT_SETTINGS, false);

    int mi = m->motto;
    if (mi < 0) mi = 0;
    mi %= arcana_home_motto_count();
    arcana_flourish(fb, UI_LOCK_WIDTH / 2, HOME_MOTTO_Y - 10, 200);
    ui_text(fb, UI_LOCK_WIDTH / 2, HOME_MOTTO_Y + 8, UI_PX_CAPTION, s_mottos[mi], EPD_DRAW_ALIGN_CENTER, false);

    ui_draw_menu_handle(fb, false);
}
