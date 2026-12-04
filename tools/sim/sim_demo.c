/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 中文：生成演示流程的每一帧（开机 → 书房 → 按下继续阅读 → 阅读页 → 翻页 →
 * 菜单 → 锁屏），每帧一张 PGM，文件名带顺序号和停留毫秒数，由
 * tools/sim/make_demo.py 合成视频。所有画面都由真实固件绘制代码生成。
 * 示例正文取自《西游记》第一回（公有领域）。
 *
 * English: Emit each frame of the demo flow (boot → home → press continue →
 * reading → page turn → menu → lock) as a PGM named with its order and hold
 * time; tools/sim/make_demo.py turns them into a video. Every screen comes from
 * the real firmware drawing code. Sample text: Journey to the West, ch. 1
 * (public domain).
 *
 * 用法 / Usage: sim_demo <输出目录 / out dir> <完整字体 / full font .ttf> <loading.bin> <lock.bin>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcana_home_view.h"
#include "arcana_reader_view.h"
#include "arcana_ui.h"
#include "sim_core.h"
#include "ui_kit.h"
#include "ui_menu.h"
#include "app_registry.h"

static uint8_t* g_fb;
static const char* g_out;
static int g_seq;

static void frame(const char* name, int hold_ms) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%03d_%s_%d.pgm", g_out, g_seq++, name, hold_ms);
    sim_fb_save_pgm(g_fb, path);
}

static uint8_t* load_bin(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    uint8_t* b = malloc(415872);
    size_t n = fread(b, 1, 415872, f);
    fclose(f);
    if (n != 415872) { free(b); return NULL; }
    return b;
}

static const char* const k_text =
    "诗曰：混沌未分天地乱，茫茫渺渺无人见。自从盘古破鸿蒙，开辟从兹清浊辨。覆载群生仰至仁，发明万物皆成善。欲知造化会元功，须看西游释厄传。\n"
    "盖闻天地之数，有十二万九千六百岁为一元。将一元分为十二会，乃子、丑、寅、卯、辰、巳、午、未、申、酉、戌、亥之十二支也。每会该一万八百岁。且就一日而论：子时得阳气，而丑则鸡鸣；寅不通光，而卯则日出；辰时食后，而巳则挨排；日午天中，而未则西蹉；申时晡而日落酉，戌黄昏而人定亥。\n"
    "譬于大数，若到戌会之终，则天地昏蒙而万物否矣。再去五千四百岁，交亥会之初，则当黑暗，而两间人物俱无矣，故曰混沌。又五千四百岁，亥会将终，贞下起元，近子之会，而复逐渐开明。\n"
    "邵康节曰：“冬至子之半，天心无改移。一阳初动处，万物未生时。”到此，天始有根。再五千四百岁，正当子会，轻清上腾，有日，有月，有星，有辰。日、月、星、辰，谓之四象。故曰，天开于子。\n"
    "又经五千四百岁，子会将终，近丑之会，而逐渐坚实。易曰：“大哉乾元！至哉坤元！万物资生，乃顺承天。”至此，地始凝结。再五千四百岁，正当丑会，重浊下凝，有水，有火，有山，有石，有土。水、火、山、石、土，谓之五形。故曰，地辟于丑。\n"
    "又经五千四百岁，丑会终而寅会之初，发生万物。历曰：“天气下降，地气上升；天地交合，群物皆生。”至此，天清地爽，阴阳交合。再五千四百岁，正当寅会，生人，生兽，生禽，正谓天地人，三才定位。故曰，人生于寅。\n";

int main(int argc, char** argv) {
    if (argc < 5) { puts("usage: sim_demo <out> <font> <loading.bin> <lock.bin>"); return 2; }
    g_out = argv[1];
    g_fb = sim_fb_new();
    if (sim_font_init(argv[2]) != 0) { puts("font init failed"); return 1; }
    uint8_t* boot = load_bin(argv[3]);
    uint8_t* lock = load_bin(argv[4]);
    if (!boot || !lock) { puts("bin load failed"); return 1; }

    // 1. 开机画面 / boot screen
    ui_draw_full_image(g_fb, boot);
    frame("boot", 2200);

    // 2. 书房 / home
    arcana_home_model_t m = { 0 };
    m.status = (arcana_status_t){ .left = "ARCANA", .battery_permille = 862, .center = "秘典" };
    m.has_book = true;
    snprintf(m.title, sizeof(m.title), "%s", "西游记");
    m.progress_permille = 12;
    snprintf(m.progress_text, sizeof(m.progress_text), "%s", "第 1 回 · 已读 1%");
    m.book_count = 42;
    m.pressed = -1;
    arcana_home_draw(g_fb, &m);
    frame("home", 2600);
    m.pressed = ARCANA_HOME_HIT_CONTINUE;
    arcana_home_draw(g_fb, &m);
    frame("home_press", 500);

    // 3. 阅读页：章首 + 首字下沉，然后翻到下一页。/ Reading: chapter opening with drop cap, then the next page.
    arcana_reader_chrome_t c = { .book = "西游记", .chapter = "第一回", .page = 1, .pages = 23, .permille = 12, .battery_permille = 862 };
    EpdRect body = arcana_reader_chrome(g_fb, &c);
    int y = arcana_reader_chapter_head(g_fb, body, "灵根孕育源流出");
    int used = 0;
    EpdRect area = { body.x, body.y, body.width, body.height };
    arcana_reader_text(g_fb, area, y, 34, 22, k_text, true, &used);
    frame("read_p1", 3400);

    c.page = 2;
    c.permille = 55;
    body = arcana_reader_chrome(g_fb, &c);
    arcana_reader_text(g_fb, body, body.y, 34, 22, k_text + used, false, NULL);
    frame("read_p2", 3000);

    // 4. 菜单（真实菜单代码）/ menu (real menu code)
    ui_draw_menu_page(g_fb, app_at(1), 0);
    frame("menu", 2200);

    // 5. 锁屏 / lock
    ui_draw_full_image(g_fb, lock);
    frame("lock", 2600);
    return 0;
}
