/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 首页（秘典书房）。开机后的第一页：显示电量、上次读的书和进度，
 * 点卡片直接回到上次读到的位置；四个入口通往书架、传书、同步（待开放）和菜单。
 * 绘制全部交给 arcana_home_view，本文件只负责填数据和处理点击。
 *
 * ArcanaOS home ("study"). First page after boot: battery, the last book and its
 * progress; tapping the card resumes where you left off; four tiles lead to the
 * shelf, transfer, sync (coming) and the menu. Drawing lives in
 * arcana_home_view; this file only fills the model and handles taps.
 *
 * 冻结：render() 纯绘制；读 PMU 与进度只在 on_enter 做。
 * Frozen: render() paints only; PMU and progress reads happen in on_enter.
 */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "app.h"
#include "arcana_crash.h"
#include "arcana_home_view.h"
#include "book_progress.h"
#include "book_store.h"
#include "read_pico_pmu.h"
#include "ui_gesture.h"
#include "ui_kit.h"

extern const app_desc_t app_book;
extern const app_desc_t app_transfer;
extern const app_desc_t arcana_settings;
void app_book_request_direct_resume(void);

static arcana_home_model_t s_model;
static char s_last_path[BOOK_STORE_PATH_MAX];
static int s_visits;

// 由路径取书名：去目录、去扩展名。/ Title from a path: strip directories and extension.
static void title_from_path(char* out, size_t cap, const char* path) {
    const char* base = strrchr(path, '/');
    base = base ? base + 1 : path;
    snprintf(out, cap, "%s", base);
    char* dot = strrchr(out, '.');
    if (dot && dot != out) *dot = 0;
}

static void fill_model(void) {
    memset(&s_model, 0, sizeof(s_model));
    s_model.pressed = ARCANA_HOME_HIT_NONE;
    s_model.status.left = "ARCANA";
    s_model.status.center = "秘典";
    s_model.status.battery_permille = -1;
    const pmu_snapshot_t* pmu = read_pico_pmu_get();
    if (pmu && pmu->status_ok && pmu->soc_permille <= 1000) {
        s_model.status.battery_permille = pmu->soc_permille;
        s_model.status.charging = pmu->charge_state == PMU_CHARGE_CHARGING;
    }
    s_model.book_count = -1;
    s_model.motto = s_visits++ % arcana_home_motto_count();

    s_last_path[0] = 0;
    if (!book_progress_last_path(s_last_path, sizeof(s_last_path))) return;
    struct stat st;
    if (stat(s_last_path, &st) != 0) {
        s_last_path[0] = 0;
        return;
    }
    s_model.has_book = true;
    title_from_path(s_model.title, sizeof(s_model.title), s_last_path);
    book_progress_t p;
    if (book_progress_load(s_last_path, (uint32_t)st.st_size, &p)) {
        s_model.progress_permille = p.pct * 10;
        snprintf(s_model.progress_text, sizeof(s_model.progress_text), "第 %u 章 · 已读 %u%%", (unsigned)p.chapter + 1, (unsigned)p.pct);
    } else {
        snprintf(s_model.progress_text, sizeof(s_model.progress_text), "刚刚放上书架");
    }
}

static void on_enter(app_ctx_t* ctx) {
    (void)ctx;
    fill_model();
}

static void render(app_ctx_t* ctx, uint8_t* fb) {
    (void)ctx;
    arcana_home_draw(fb, &s_model);
}

static app_redraw_t open_hit(app_ctx_t* ctx, arcana_home_hit_t hit) {
    switch (hit) {
        case ARCANA_HOME_HIT_CONTINUE:
            if (s_model.has_book) app_book_request_direct_resume();
            ctx->request_app = &app_book;
            break;
        case ARCANA_HOME_HIT_SHELF:
            ctx->request_app = &app_book;
            break;
        case ARCANA_HOME_HIT_TRANSFER:
            ctx->request_app = &app_transfer;
            break;
        case ARCANA_HOME_HIT_SETTINGS:
            ctx->request_app = &arcana_settings;
            break;
        default:
            break;  // 同步尚未开放。/ Sync is not available yet.
    }
    return APP_REDRAW_NONE;
}

static app_redraw_t on_gesture(app_ctx_t* ctx, const ui_gesture_event_t* ev) {
    arcana_home_hit_t hit = arcana_home_hit(ev->x0, ev->y0);
    switch (ev->type) {
        case UI_GESTURE_PRESS:
            if (hit == ARCANA_HOME_HIT_NONE || hit == ARCANA_HOME_HIT_SYNC) return APP_REDRAW_NONE;
            s_model.pressed = hit;
            return APP_REDRAW_PAGE;
        case UI_GESTURE_TAP:
            s_model.pressed = ARCANA_HOME_HIT_NONE;
            return open_hit(ctx, hit);
        case UI_GESTURE_CANCEL:
        case UI_GESTURE_SWIPE_L:
        case UI_GESTURE_SWIPE_R:
        case UI_GESTURE_SWIPE_U:
        case UI_GESTURE_SWIPE_D:
            if (s_model.pressed == ARCANA_HOME_HIT_NONE) return APP_REDRAW_NONE;
            s_model.pressed = ARCANA_HOME_HIT_NONE;
            return APP_REDRAW_PAGE;
        default:
            return APP_REDRAW_NONE;
    }
}

static app_redraw_t on_tick(app_ctx_t* ctx) {
    // 每 2 秒试一次把崩溃记录写卡，写完就不再试。/ Try the crash record every 2 s until written.
    static int64_t last_ms;
    static bool done;
    if (!done && ctx->now_ms - last_ms >= 2000) {
        last_ms = ctx->now_ms;
        done = arcana_crash_flush();
    }
    return APP_REDRAW_NONE;
}

static app_redraw_t on_key(app_ctx_t* ctx, int key) {
    (void)key;
    // KEY1：继续阅读。/ KEY1: continue reading.
    return open_hit(ctx, ARCANA_HOME_HIT_CONTINUE);
}

const app_desc_t arcana_home = {
    .title = "秘典书房 Home",
    .detail = "继续阅读与常用入口 Continue & entries",
    .enter_full = true,
    .on_enter = on_enter,
    .render = render,
    .on_gesture = on_gesture,
    .on_key = on_key,
    .on_tick = on_tick,
};
