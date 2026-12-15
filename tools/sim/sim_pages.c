/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 中文：渲染秘典设置页，以及夜读模式下的首页（与固件 display.c 的整缓冲取反相同）。
 * English: Render the settings page, and the home page in night mode (same whole-buffer inversion as display.c).
 * 用法 / Usage: sim_pages <输出目录 / out dir> <完整字体 / full font .ttf>
 */
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "arcana_home_view.h"
#include "epdiy.h"
#include "sim_core.h"
#include "ui_kit.h"

// 固件里的设置与页面，在模拟器里用最小替身。/ Minimal stand-ins for firmware settings and pages.
static uint8_t s_full = 14;
static bool s_night;
uint8_t app_settings_full_every(void) { return s_full; }
void app_settings_set_full_every(uint8_t n) { s_full = n; }
bool app_settings_night(void) { return s_night; }
void app_settings_set_night(bool on) { s_night = on; }
const char* arcana_boot_version(void) { return "0.1.0-dev"; }
const app_desc_t app_font_pick = { .title = "字体 Font" };
const app_desc_t app_sleep = { .title = "睡眠与唤醒 Sleep" };
extern const app_desc_t arcana_settings;

static void save(uint8_t* fb, const char* out, const char* name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.pgm", out, name);
    sim_fb_save_pgm(fb, path);
    printf("%s\n", path);
}

static void invert(uint8_t* fb) {
    size_t n = (size_t)epd_width() * epd_height() / 2;
    for (size_t i = 0; i < n; ++i) fb[i] = (uint8_t)~fb[i];
}

int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "build/sim";
    uint8_t* fb = sim_fb_new();
    if (sim_font_init(argc > 2 ? argv[2] : NULL) != 0) { puts("font init failed"); return 1; }

    app_ctx_t ctx = { .fb = fb };
    arcana_settings.on_enter(&ctx);
    arcana_settings.render(&ctx, fb);
    save(fb, out, "settings");

    s_full = 0;
    s_night = true;
    arcana_settings.render(&ctx, fb);
    save(fb, out, "settings-changed");

    arcana_home_model_t m = { 0 };
    m.status = (arcana_status_t){ .left = "ARCANA", .battery_permille = 862, .center = "秘典" };
    m.has_book = true;
    snprintf(m.title, sizeof(m.title), "%s", "西游记");
    m.progress_permille = 120;
    snprintf(m.progress_text, sizeof(m.progress_text), "%s", "第 3 回 · 已读 12%");
    m.book_count = 42;
    m.pressed = -1;
    arcana_home_draw(fb, &m);
    invert(fb);  // 面板上实际看到的样子 / what the panel actually shows
    save(fb, out, "home-night");
    return 0;
}
