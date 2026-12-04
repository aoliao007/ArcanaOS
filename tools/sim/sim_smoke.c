/* 中文：冒烟测试：画一个页眉和几行。/ English: Smoke test: a header and a few rows. */
#include <stdio.h>
#include "sim_core.h"
#include "ui_kit.h"
int main(int argc, char** argv) {
    uint8_t* fb = sim_fb_new();
    if (sim_font_init(argc > 1 ? argv[1] : NULL) != 0) { puts("font fail"); return 1; }
    int y = ui_draw_header(fb, "ArcanaOS 秘典", "模拟器冒烟测试");
    y = ui_draw_row(fb, y, "电量", "87%");
    y = ui_draw_row(fb, y, "版本", "0.1.0-dev");
    ui_draw_button(fb, ui_bar_rect(0, 2), "继续阅读", false);
    return sim_fb_save_pgm(fb, "build/sim/smoke.pgm");
}
