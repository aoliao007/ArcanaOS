/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 中文：模拟器公共部分的实现，以及字体、设置、计时这些真机接口的替身。
 * English: Simulator core plus shims for the font, settings and timer interfaces.
 */
#include "sim_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "epdiy.h"
#include "settings.h"
#include "ttf_font.h"

int64_t esp_timer_get_time(void) {
    return (int64_t)clock() * (1000000 / CLOCKS_PER_SEC);
}

static const char* s_font_path = NULL;
const char* app_settings_font_path(void) { return s_font_path; }
void app_settings_set_font_path(const char* path) { s_font_path = path; }

uint8_t* sim_fb_new(void) {
    uint8_t* fb = malloc((size_t)epd_width() * epd_height() / 2);
    sim_fb_clear(fb);
    epd_set_rotation(EPD_ROT_PORTRAIT);
    return fb;
}

void sim_fb_clear(uint8_t* fb) {
    memset(fb, 0xFF, (size_t)epd_width() * epd_height() / 2);
}

int sim_fb_save_pgm(const uint8_t* fb, const char* path) {
    FILE* f = fopen(path, "wb");
    if (!f) return -1;
    int w = epd_rotated_display_width(), h = epd_rotated_display_height();
    fprintf(f, "P5\n%d %d\n255\n", w, h);
    // 逐个逻辑像素反查物理位置，和 epd_draw_pixel 的旋转一致。
    // Map each logical pixel back to the physical one, matching epd_draw_pixel's rotation.
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int px = epd_width() - y - 1, py = x;  // EPD_ROT_PORTRAIT
            uint8_t b = fb[py * epd_width() / 2 + px / 2];
            uint8_t v = (px % 2) ? (b >> 4) : (b & 0x0F);
            fputc(v * 17, f);
        }
    }
    fclose(f);
    return 0;
}

int sim_font_init(const char* sd_font_path) {
    ttf_font_init();
    if (sd_font_path && ttf_font_open(sd_font_path) == ESP_OK) return 0;
    return ttf_font_open_builtin() == ESP_OK ? 0 : -1;
}
