/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 花饰部件库的实现，见 arcana_ornament.h。/ Ornament library; see arcana_ornament.h.
 *
 * 冻结：只画 fb。/ Frozen: paint only.
 */
#include "arcana_ornament.h"

#include <math.h>
#include <string.h>

#include "arcana_titles_data.h"
#include "arcana_ui.h"
#include "ttf_font.h"
#include "ui_kit.h"

#define PI_F 3.14159265f

/* ---- 基础 / Basics ---- */

void arcana_lozenge(uint8_t* fb, int cx, int cy, int rx, int ry, bool filled, uint8_t color) {
    if (filled) {
        epd_fill_triangle(cx - rx, cy, cx, cy - ry, cx + rx, cy, color, fb);
        epd_fill_triangle(cx - rx, cy, cx, cy + ry, cx + rx, cy, color, fb);
        return;
    }
    epd_draw_line(cx - rx, cy, cx, cy - ry, color, fb);
    epd_draw_line(cx, cy - ry, cx + rx, cy, color, fb);
    epd_draw_line(cx + rx, cy, cx, cy + ry, color, fb);
    epd_draw_line(cx, cy + ry, cx - rx, cy, color, fb);
}

void arcana_dots(uint8_t* fb, int x, int y, int w, int step, uint8_t color) {
    for (int i = 0; i <= w; i += step) {
        epd_draw_pixel(x + i, y, color, fb);
        epd_draw_pixel(x + i + 1, y, color, fb);
    }
}

// 切角多边形的 8 个顶点。/ The 8 vertices of a chamfered rectangle.
static void chamfer_pts(EpdRect r, int c, int xs[8], int ys[8]) {
    int x0 = r.x, y0 = r.y, x1 = r.x + r.width - 1, y1 = r.y + r.height - 1;
    const int px[8] = { x0 + c, x1 - c, x1, x1, x1 - c, x0 + c, x0, x0 };
    const int py[8] = { y0, y0, y0 + c, y1 - c, y1, y1, y1 - c, y0 + c };
    memcpy(xs, px, sizeof(px));
    memcpy(ys, py, sizeof(py));
}

static void chamfer_outline(uint8_t* fb, EpdRect r, int c, int width, uint8_t color) {
    for (int k = 0; k < width; ++k) {
        EpdRect q = ui_inset_rect(r, k);
        int xs[8], ys[8];
        chamfer_pts(q, c > k ? c - k / 2 : 1, xs, ys);
        for (int i = 0; i < 8; ++i) epd_draw_line(xs[i], ys[i], xs[(i + 1) % 8], ys[(i + 1) % 8], color, fb);
    }
}

static void chamfer_fill(uint8_t* fb, EpdRect r, int c, uint8_t color) {
    int xs[8], ys[8];
    chamfer_pts(r, c, xs, ys);
    int cx = r.x + r.width / 2, cy = r.y + r.height / 2;
    for (int i = 0; i < 8; ++i) epd_fill_triangle(cx, cy, xs[i], ys[i], xs[(i + 1) % 8], ys[(i + 1) % 8], color, fb);
}

/* ---- 饰框 / Frames ---- */

void arcana_box(uint8_t* fb, EpdRect r, arcana_box_state_t state) {
    if (!fb || r.width < 24 || r.height < 24) return;
    int c = r.height / 5;
    if (c > 16) c = 16;
    if (c < 6) c = 6;
    if (state == ARCANA_BOX_PRESSED) chamfer_fill(fb, ui_inset_rect(r, 2), c, UI_GRAY_LIGHT);
    chamfer_outline(fb, r, c, 2, UI_GRAY_BLACK);
    EpdRect in = ui_inset_rect(r, 6);
    if (state == ARCANA_BOX_NORMAL) {
        chamfer_outline(fb, in, c - 3, 1, UI_GRAY_LIGHT);
    } else {
        chamfer_outline(fb, in, c - 3, 2, UI_GRAY_BLACK);
    }
    // 四个切角中点各一枚小菱形。/ A small lozenge at the middle of each chamfer.
    int x0 = r.x, y0 = r.y, x1 = r.x + r.width - 1, y1 = r.y + r.height - 1;
    const int mx[4] = { x0 + c / 2 + 1, x1 - c / 2 - 1, x1 - c / 2 - 1, x0 + c / 2 + 1 };
    const int my[4] = { y0 + c / 2 + 1, y0 + c / 2 + 1, y1 - c / 2 - 1, y1 - c / 2 - 1 };
    for (int i = 0; i < 4; ++i) {
        arcana_lozenge(fb, mx[i], my[i], 4, 4, true, UI_GRAY_WHITE);
        arcana_lozenge(fb, mx[i], my[i], 4, 4, false, UI_GRAY_BLACK);
    }
    // 上下边中点的小尖饰。/ Small finials at the middle of the top and bottom edges.
    int cx = r.x + r.width / 2;
    if (r.width > 120) {
        arcana_lozenge(fb, cx, y0, 7, 4, true, UI_GRAY_BLACK);
        arcana_lozenge(fb, cx, y1, 7, 4, true, UI_GRAY_BLACK);
    }
}

static void spiral(uint8_t* fb, float cx, float cy, float r0, float turns, float start_deg, int dir, int width) {
    int px = -1, py = -1;
    for (int i = 0; i <= 40; ++i) {
        float t = (float)i / 40.0f;
        float a = (start_deg + (float)dir * t * 360.0f * turns) * PI_F / 180.0f;
        float r = r0 * (1.0f - 0.8f * t);
        int x = (int)lroundf(cx + r * cosf(a)), y = (int)lroundf(cy + r * sinf(a));
        if (px >= 0) arcana_line(fb, px, py, x, y, width, UI_GRAY_BLACK);
        px = x;
        py = y;
    }
}

void arcana_flourish(uint8_t* fb, int cx, int y, int half) {
    arcana_lozenge(fb, cx, y, 9, 7, true, UI_GRAY_BLACK);
    arcana_lozenge(fb, cx, y, 15, 11, false, UI_GRAY_BLACK);
    for (int s = -1; s <= 1; s += 2) {
        // 菱形两侧各一对回卷卷草 / a pair of returning scrolls beside the lozenge
        int bx = cx + s * 22;
        arcana_line(fb, bx, y, bx + s * 26, y - 8, 2, UI_GRAY_BLACK);
        spiral(fb, (float)(bx + s * 34), (float)(y - 4), 9.0f, 1.1f, s > 0 ? 200.0f : -20.0f, s > 0 ? 1 : -1, 2);
        arcana_line(fb, bx, y, bx + s * 26, y + 8, 2, UI_GRAY_BLACK);
        spiral(fb, (float)(bx + s * 34), (float)(y + 4), 9.0f, 1.1f, s > 0 ? 160.0f : 20.0f, s > 0 ? -1 : 1, 2);
        // 收成细线，中段一枚小菱形，末端圆点 / taper into a hairline with a small lozenge and an end dot
        int x0 = cx + s * 58, x1 = cx + s * half;
        arcana_line(fb, x0, y, x1, y, 1, UI_GRAY_BLACK);
        arcana_line(fb, x0, y - 1, x0 + s * (half - 58) / 2, y - 1, 1, UI_GRAY_BLACK);
        arcana_lozenge(fb, cx + s * (58 + (half - 58) / 2), y, 6, 4, true, UI_GRAY_BLACK);
        epd_fill_circle(x1, y, 3, UI_GRAY_BLACK, fb);
    }
}

void arcana_corner(uint8_t* fb, int x, int y, int sx, int sy, int size) {
    spiral(fb, (float)(x + sx * size / 2), (float)(y + sy * size / 2), (float)size / 2.6f, 1.3f,
           sx * sy > 0 ? 225.0f : 315.0f, sx * sy > 0 ? 1 : -1, 2);
    arcana_line(fb, x, y, x + sx * size, y, 1, UI_GRAY_BLACK);
    arcana_line(fb, x, y, x, y + sy * size, 1, UI_GRAY_BLACK);
    int ang_h = sx > 0 ? 0 : 180, ang_v = sy > 0 ? 90 : -90;
    arcana_leaf(fb, x + sx * size, y, size / 2, size / 6, ang_h + sx * sy * 20, UI_GRAY_BLACK);
    arcana_leaf(fb, x, y + sy * size, size / 2, size / 6, ang_v - sx * sy * 20, UI_GRAY_BLACK);
    arcana_lozenge(fb, x, y, 4, 4, true, UI_GRAY_BLACK);
}

/* ---- C 符印 / The C sigil ---- */

void arcana_sigil(uint8_t* fb, int cx, int cy, int r, bool detailed) {
    for (int k = 0; k < 2; ++k) epd_draw_circle(cx, cy, r - k, UI_GRAY_BLACK, fb);
    epd_draw_circle(cx, cy, r - 5, UI_GRAY_BLACK, fb);
    int ri = r * 80 / 100;
    if (detailed) {
        for (int i = 0; i < 72; ++i) {
            float a = (float)i * 5.0f * PI_F / 180.0f;
            int l = (i % 6 == 0) ? r / 9 : r / 18;
            arcana_line(fb, cx + (int)((r - 6) * cosf(a)), cy + (int)((r - 6) * sinf(a)),
                        cx + (int)((r - 6 - l) * cosf(a)), cy + (int)((r - 6 - l) * sinf(a)), 1, UI_GRAY_BLACK);
        }
    }
    epd_draw_circle(cx, cy, ri, UI_GRAY_BLACK, fb);
    // 两个交错方形 / two interlaced squares
    for (int rot = 0; rot < 2; ++rot) {
        int xs[4], ys[4];
        for (int k = 0; k < 4; ++k) {
            float a = ((float)rot * 45.0f + (float)k * 90.0f) * PI_F / 180.0f;
            xs[k] = cx + (int)lroundf((float)ri * cosf(a));
            ys[k] = cy + (int)lroundf((float)ri * sinf(a));
        }
        for (int k = 0; k < 4; ++k) arcana_line(fb, xs[k], ys[k], xs[(k + 1) % 4], ys[(k + 1) % 4], 1, UI_GRAY_BLACK);
        for (int k = 0; k < 4; ++k) epd_fill_circle(xs[k], ys[k], detailed ? 3 : 2, UI_GRAY_BLACK, fb);
    }
    // 八芒星 / octagram
    int r8 = ri * 78 / 100, r8i = r8 * 42 / 100;
    int prx = 0, pry = 0, fx = 0, fy = 0;
    for (int i = 0; i <= 16; ++i) {
        float a = (-90.0f + (float)i * 22.5f) * PI_F / 180.0f;
        int rr = (i % 2 == 0) ? r8 : r8i;
        int x = cx + (int)lroundf((float)rr * cosf(a)), y = cy + (int)lroundf((float)rr * sinf(a));
        if (i == 0) { fx = x; fy = y; }
        else arcana_line(fb, prx, pry, x, y, 1, UI_GRAY_BLACK);
        prx = x;
        pry = y;
    }
    (void)fx;
    (void)fy;
    epd_draw_circle(cx, cy, r8i, UI_GRAY_BLACK, fb);
    // A：尖三角 + 横梁 + 月牙 / A: tall triangle, crossbar, crescent
    int ah = ri * 92 / 100, aw = ri * 40 / 100;
    int w = r > 60 ? 4 : 3;
    arcana_line(fb, cx - aw, cy + ah * 48 / 100, cx, cy - ah * 72 / 100, w, UI_GRAY_BLACK);
    arcana_line(fb, cx + aw, cy + ah * 48 / 100, cx, cy - ah * 72 / 100, w, UI_GRAY_BLACK);
    arcana_line(fb, cx - aw * 56 / 100, cy + ah * 4 / 100, cx + aw * 56 / 100, cy + ah * 4 / 100, w - 1, UI_GRAY_BLACK);
    int cr = aw * 78 / 100, ccy = cy + ah * 28 / 100;
    int qx = -1, qy = -1;
    for (int i = 0; i <= 20; ++i) {
        float a = (20.0f + 140.0f * (float)i / 20.0f) * PI_F / 180.0f;
        int x = cx + (int)lroundf((float)cr * cosf(a)), y = ccy + (int)lroundf((float)cr * sinf(a));
        if (qx >= 0) arcana_line(fb, qx, qy, x, y, w - 1, UI_GRAY_BLACK);
        qx = x;
        qy = y;
    }
    arcana_star(fb, cx, cy - ah * 72 / 100, r / 9 + 3, UI_GRAY_BLACK);
}

/* ---- 衬线标题位图 / Serif title bitmaps ---- */

static const arcana_title_bmp_t* find_title(int px, const char* text) {
    if (!text || !text[0]) return NULL;
    for (int i = 0; i < arcana_title_count; ++i) {
        const arcana_title_bmp_t* t = &arcana_title_table[i];
        if (t->px == px && strcmp(t->text, text) == 0) return t;
    }
    return NULL;
}

int arcana_title_width(int px, const char* text) {
    const arcana_title_bmp_t* t = find_title(px, text);
    return t ? t->width : -1;
}

static void blit_title(uint8_t* fb, const arcana_title_bmp_t* t, int x0, int y0, bool inverted) {
    uint32_t pos = 0;
    const uint32_t total = (uint32_t)t->width * t->height;
    for (uint32_t i = 0; i < t->len && pos < total; ++i) {
        uint8_t v = t->rle[i] >> 4;
        int run = (t->rle[i] & 0x0F) + 1;
        if (v < 15) {
            uint8_t ink = inverted ? (uint8_t)((15 - v) << 4) : (uint8_t)(v << 4);
            for (int k = 0; k < run && pos + (uint32_t)k < total; ++k) {
                uint32_t p = pos + (uint32_t)k;
                epd_draw_pixel(x0 + (int)(p % t->width), y0 + (int)(p / t->width), ink, fb);
            }
        }
        pos += (uint32_t)run;
    }
}

static int align_x(int x, int w, enum EpdFontFlags align) {
    if (align & EPD_DRAW_ALIGN_RIGHT) return x - w;
    if (align & EPD_DRAW_ALIGN_CENTER) return x - w / 2;
    return x;
}

bool arcana_title_draw(uint8_t* fb, int x, int y_top, int px, const char* text, enum EpdFontFlags align, bool inverted) {
    const arcana_title_bmp_t* t = find_title(px, text);
    if (!t || !fb) return false;
    blit_title(fb, t, align_x(x, t->width, align), y_top + ttf_ascender_px(px) - t->baseline, inverted);
    return true;
}

bool arcana_title_draw_vc(uint8_t* fb, int x, int center_y, int px, const char* text, enum EpdFontFlags align, bool inverted) {
    const arcana_title_bmp_t* t = find_title(px, text);
    if (!t || !fb) return false;
    // 以字身（基线上方约 0.62 字号）为视觉中心。/ Visual center at about 0.62 px above the baseline.
    int baseline_y = center_y + px * 31 / 100;
    blit_title(fb, t, align_x(x, t->width, align), baseline_y - t->baseline, inverted);
    return true;
}
