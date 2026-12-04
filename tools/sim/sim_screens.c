/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 中文：渲染 ArcanaOS 各画面的预览图（用真实固件绘制代码 + 示例数据）。
 * 用法：sim_screens <输出目录> [完整字体.ttf]
 *
 * English: Render ArcanaOS screen previews (real firmware drawing code + sample data).
 * Usage: sim_screens <out dir> [full font .ttf]
 */
#include <stdio.h>
#include <string.h>

#include "arcana_home_view.h"
#include "sim_core.h"
#include "ui_kit.h"

static uint8_t* g_fb;
static const char* g_out;

static void save(const char* name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.pgm", g_out, name);
    sim_fb_save_pgm(g_fb, path);
    printf("%s\n", path);
}

static arcana_home_model_t sample_home(void) {
    arcana_home_model_t m = { 0 };
    m.status = (arcana_status_t){ .left = "ARCANA", .battery_permille = 862, .charging = false, .center = "秘典" };
    m.has_book = true;
    snprintf(m.title, sizeof(m.title), "%s", "百年孤独");
    m.progress_permille = 372;
    snprintf(m.progress_text, sizeof(m.progress_text), "%s", "第 7 章 · 已读 37%");
    m.book_count = 42;
    m.motto = 0;
    m.pressed = -1;
    return m;
}

int main(int argc, char** argv) {
    g_out = argc > 1 ? argv[1] : "build/sim";
    g_fb = sim_fb_new();
    if (sim_font_init(argc > 2 ? argv[2] : NULL) != 0) { puts("font init failed"); return 1; }

    arcana_home_model_t m = sample_home();
    arcana_home_draw(g_fb, &m);
    save("home");

    m.pressed = ARCANA_HOME_HIT_CONTINUE;
    arcana_home_draw(g_fb, &m);
    save("home-pressed");

    arcana_home_model_t e = sample_home();
    e.has_book = false;
    e.book_count = 0;
    e.motto = 2;
    e.status.charging = true;
    e.status.battery_permille = 415;
    arcana_home_draw(g_fb, &e);
    save("home-empty");
    return 0;
}
