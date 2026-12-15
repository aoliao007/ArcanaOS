/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 秘典设置页：全刷间隔、夜读模式、字体与睡眠入口、版本信息。
 * 每一行点一下就切换或跳转；绘制全部用 ui_kit 公共控件，自动带上「魔法典籍」样式。
 *
 * ArcanaOS settings: full-refresh interval, night mode, font and
 * sleep entries, version. Each row toggles or navigates on tap; drawing uses the shared
 * ui_kit controls and so carries the arcane-tome style.
 *
 * 冻结：render() 纯绘制；改设置只在点按回调里做。/ Frozen: render() paints only; settings change only in tap callbacks.
 */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "app.h"
#include "arcana_boot.h"
#include "arcana_ornament.h"
#include "settings.h"
#include "ttf_font.h"
#include "ui_gesture.h"
#include "ui_kit.h"
#include "ui_menu.h"

extern const app_desc_t app_font_pick;
extern const app_desc_t app_sleep;


// 全刷间隔可选档位（0 = 关闭）。/ Full-refresh interval choices (0 = off).
static const uint8_t k_full_steps[] = { 6, 14, 30, 70, 0 };

typedef enum { ROW_FULL = 0, ROW_NIGHT, ROW_FONT, ROW_SLEEP, ROW_COUNT } row_t;

static int s_pressed = -1;
static EpdRect s_area;

static int row_y(int row) {
    // 前三行在「显示」分组，后两行在「更多」分组。/ First three rows under "Display", last two under "More".
    int y = UI_CONTENT_TOP + UI_SEC_HEAD + 8;
    if (row >= ROW_FONT) y += UI_SEC_HEAD + 24;
    return y + row * (UI_ROW_H + 18);
}

static EpdRect row_rect(int row) {
    return (EpdRect){ UI_MARGIN, row_y(row), ui_content_width(), UI_ROW_H + 8 };
}

static void full_text(char* out, size_t cap) {
    uint8_t n = app_settings_full_every();
    if (n == 0) snprintf(out, cap, "不自动全刷");
    else snprintf(out, cap, "每 %u 次", (unsigned)n);
}

static void draw_row(uint8_t* fb, int row, const char* label, const char* value, const char* hint) {
    EpdRect r = row_rect(row);
    if (s_pressed == row) ui_draw_pressed_round_rect(fb, r, UI_BTN_RADIUS);
    else ui_draw_choice_round_rect(fb, r, UI_BTN_RADIUS, false);
    ui_text_vc(fb, r.x + 28, r.y + r.height / 2 - (hint ? 12 : 0), UI_PX_LABEL, label, EPD_DRAW_ALIGN_LEFT, false);
    if (hint) ui_text_vc(fb, r.x + 28, r.y + r.height / 2 + 24, 22, hint, EPD_DRAW_ALIGN_LEFT, false);
    ui_text_vc(fb, r.x + r.width - 28, r.y + r.height / 2, UI_PX_VALUE, value, EPD_DRAW_ALIGN_RIGHT, false);
}

static void render(app_ctx_t* ctx, uint8_t* fb) {
    (void)ctx;
    ui_clear_page(fb);
    char sub[48];
    snprintf(sub, sizeof(sub), "ArcanaOS %s", arcana_boot_version());
    ui_draw_header(fb, "秘典设置 Settings", sub);
    ui_draw_section(fb, UI_CONTENT_TOP, "显示");
    char v[32];
    full_text(v, sizeof(v));
    draw_row(fb, ROW_FULL, "全刷间隔", v, "次数越少残影越少，但更常闪黑");
    draw_row(fb, ROW_NIGHT, "夜读模式", app_settings_night() ? "开" : "关", "黑底白字；翻页约慢几十毫秒");
    ui_draw_section(fb, row_y(ROW_FONT) - UI_SEC_HEAD - 12, "更多");
    draw_row(fb, ROW_FONT, "阅读字体", "›", NULL);
    draw_row(fb, ROW_SLEEP, "睡眠与锁屏", "›", NULL);
    ui_draw_menu_handle(fb, false);
}

static void on_enter(app_ctx_t* ctx) {
    (void)ctx;
    s_pressed = -1;
}

static int hit_row(uint16_t x, uint16_t y) {
    for (int i = 0; i < ROW_COUNT; ++i)
        if (ui_rect_hit(row_rect(i), x, y)) return i;
    return -1;
}

static app_redraw_t activate(app_ctx_t* ctx, int row) {
    switch (row) {
        case ROW_FULL: {
            uint8_t cur = app_settings_full_every();
            size_t i = 0, n = sizeof(k_full_steps) / sizeof(k_full_steps[0]);
            while (i < n && k_full_steps[i] != cur) ++i;
            app_settings_set_full_every(k_full_steps[(i + 1) % n]);
            return APP_REDRAW_PAGE;
        }
        case ROW_NIGHT:
            app_settings_set_night(!app_settings_night());
            // 切换后整屏全刷，避免黑白反转留下残影。/ Full refresh after toggling so the inversion leaves no ghost.
            return APP_REDRAW_FULL;
        case ROW_FONT:
            ctx->request_app = &app_font_pick;
            return APP_REDRAW_NONE;
        case ROW_SLEEP:
            ctx->request_app = &app_sleep;
            return APP_REDRAW_NONE;
        default:
            return APP_REDRAW_NONE;
    }
}

static app_redraw_t on_gesture(app_ctx_t* ctx, const ui_gesture_event_t* ev) {
    int row = hit_row(ev->x0, ev->y0);
    if (ev->type == UI_GESTURE_PRESS) {
        if (row < 0) return APP_REDRAW_NONE;
        // 按下态只局部快刷这一行。/ The pressed state refreshes only that row, fast.
        s_pressed = row;
        render(ctx, ctx->fb);
        s_area = row_rect(row);
        return APP_REDRAW_AREA;
    }
    int was = s_pressed;
    s_pressed = -1;
    if (ev->type == UI_GESTURE_TAP && row >= 0 && row == hit_row(ev->x, ev->y)) return activate(ctx, row);
    if (was < 0) return APP_REDRAW_NONE;
    render(ctx, ctx->fb);
    s_area = row_rect(was);
    return APP_REDRAW_AREA;
}

static EpdRect area_hint(app_ctx_t* ctx) {
    (void)ctx;
    return s_area;
}

const app_desc_t arcana_settings = {
    .title = "秘典设置 Settings",
    .detail = "全刷间隔、夜读、字体 Refresh, night, fonts",
    .enter_full = true,
    .on_enter = on_enter,
    .render = render,
    .on_gesture = on_gesture,
    .area_hint = area_hint,
};
