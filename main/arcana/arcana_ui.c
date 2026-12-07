/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS 视觉原语的实现。叶子按凸多边形扇形三角化填充；粗线用两个三角形
 * 拼四边形再补圆头。坐标都是逻辑竖屏坐标。
 *
 * Implementation of the ArcanaOS visual primitives. Leaves are convex polygons
 * filled as triangle fans; thick lines are two-triangle quads with round caps.
 * All coordinates are logical portrait coordinates.
 *
 * 冻结：只画 fb，不刷屏、不读硬件。/ Frozen: paint the fb only; no present, no hardware reads.
 */

#include "arcana_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ttf_font.h"
#include "ui_kit.h"

#define PI_F 3.14159265f
#define LEAF_SEG 14

/* ---- 基础图元 / Basic shapes ---- */

void arcana_line(uint8_t* fb, int x0, int y0, int x1, int y1, int width, uint8_t color) {
    if (width <= 1) {
        epd_draw_line(x0, y0, x1, y1, color, fb);
        return;
    }
    float dx = (float)(x1 - x0), dy = (float)(y1 - y0);
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) {
        epd_fill_circle(x0, y0, width / 2, color, fb);
        return;
    }
    float nx = -dy / len * (float)width / 2.0f, ny = dx / len * (float)width / 2.0f;
    int ax = (int)lroundf((float)x0 + nx), ay = (int)lroundf((float)y0 + ny);
    int bx = (int)lroundf((float)x0 - nx), by = (int)lroundf((float)y0 - ny);
    int cx = (int)lroundf((float)x1 - nx), cy = (int)lroundf((float)y1 - ny);
    int ex = (int)lroundf((float)x1 + nx), ey = (int)lroundf((float)y1 + ny);
    epd_fill_triangle(ax, ay, bx, by, cx, cy, color, fb);
    epd_fill_triangle(ax, ay, cx, cy, ex, ey, color, fb);
    if (width >= 3) {
        epd_fill_circle(x0, y0, width / 2, color, fb);
        epd_fill_circle(x1, y1, width / 2, color, fb);
    }
}

// 三次贝塞尔折线。/ Cubic Bézier as a polyline.
static void bezier_line(
    uint8_t* fb, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
    int width, uint8_t color
) {
    int px = (int)x0, py = (int)y0;
    for (int i = 1; i <= 16; ++i) {
        float t = (float)i / 16.0f, u = 1.0f - t;
        float x = u * u * u * x0 + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * x3;
        float y = u * u * u * y0 + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * y3;
        arcana_line(fb, px, py, (int)lroundf(x), (int)lroundf(y), width, color);
        px = (int)lroundf(x);
        py = (int)lroundf(y);
    }
}

void arcana_leaf(uint8_t* fb, int x, int y, int length, int width, int angle_deg, uint8_t color) {
    // 叶形：两条对称的弧，宽度按 sin 分布，靠叶柄一侧略胖。
    // Leaf: two symmetric arcs with a sine width profile, slightly fuller near the stem.
    float a = (float)angle_deg * PI_F / 180.0f;
    float dx = cosf(a), dy = sinf(a), nx = -dy, ny = dx;
    int pts_x[2 * LEAF_SEG + 2], pts_y[2 * LEAF_SEG + 2];
    int n = 0;
    for (int side = 1; side >= -1; side -= 2) {
        for (int i = 0; i <= LEAF_SEG; ++i) {
            int k = side > 0 ? i : LEAF_SEG - i;
            float t = (float)k / LEAF_SEG;
            float w = sinf(PI_F * powf(t, 0.85f)) * (float)width / 2.0f;
            float along = t * (float)length;
            pts_x[n] = (int)lroundf((float)x + dx * along + nx * w * (float)side);
            pts_y[n] = (int)lroundf((float)y + dy * along + ny * w * (float)side);
            if (++n >= 2 * LEAF_SEG + 2) break;
        }
    }
    int cx = (int)lroundf((float)x + dx * (float)length * 0.5f);
    int cy = (int)lroundf((float)y + dy * (float)length * 0.5f);
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        epd_fill_triangle(cx, cy, pts_x[i], pts_y[i], pts_x[j], pts_y[j], color, fb);
    }
}

void arcana_star(uint8_t* fb, int cx, int cy, int r, uint8_t color) {
    for (int i = 0; i < 8; ++i) {
        float a0 = (-90.0f + (float)i * 45.0f) * PI_F / 180.0f;
        float a1 = a0 + 22.5f * PI_F / 180.0f, am = a0 - 22.5f * PI_F / 180.0f;
        float rr = (i % 2 == 0) ? (float)r : (float)r * 0.55f;
        float ri = (float)r * 0.30f;
        int tx = cx + (int)lroundf(rr * cosf(a0)), ty = cy + (int)lroundf(rr * sinf(a0));
        epd_fill_triangle(cx, cy, tx, ty, cx + (int)lroundf(ri * cosf(a1)), cy + (int)lroundf(ri * sinf(a1)), color, fb);
        epd_fill_triangle(cx, cy, tx, ty, cx + (int)lroundf(ri * cosf(am)), cy + (int)lroundf(ri * sinf(am)), color, fb);
    }
}

/* ---- 装饰 / Ornaments ---- */

void arcana_vine_divider(uint8_t* fb, int cx, int y, int half_width) {
    for (int side = -1; side <= 1; side += 2) {
        int x_in = cx + side * 26;
        int x_out = cx + side * half_width;
        arcana_line(fb, x_in, y - 3, x_out, y - 3, 2, UI_GRAY_BLACK);
        arcana_line(fb, x_in + side * 8, y + 3, x_out - side * 34, y + 3, 1, UI_GRAY_BLACK);
        epd_fill_circle(x_out, y - 3, 3, UI_GRAY_BLACK, fb);
        // 线中段一对小叶 / a pair of small leaves mid-line
        int mx = cx + side * (half_width * 3 / 5);
        arcana_leaf(fb, mx, y - 3, 16, 7, side > 0 ? -35 : -145, UI_GRAY_BLACK);
        arcana_leaf(fb, mx + side * 10, y - 3, 13, 6, side > 0 ? 35 : 145, UI_GRAY_BLACK);
    }
    arcana_leaf(fb, cx, y, 20, 10, -90 - 40, UI_GRAY_BLACK);
    arcana_leaf(fb, cx, y, 20, 10, -90 + 40, UI_GRAY_BLACK);
    arcana_leaf(fb, cx, y, 18, 9, 90, UI_GRAY_BLACK);
}

static void corner_sprig(uint8_t* fb, int x, int y, int sx, int sy, int s) {
    // 角上一小枝：一片斜向内的叶 + 一片顺边小叶 + 圆点，保持轻盈。
    // Corner sprig: one inward diagonal leaf, one small edge leaf and a dot, kept light.
    int ang_diag = (sx > 0 ? (sy > 0 ? 45 : -45) : (sy > 0 ? 135 : -135));
    int ang_edge = sx > 0 ? (sy > 0 ? 10 : -10) : (sy > 0 ? 170 : -170);
    arcana_leaf(fb, x + sx * 3, y + sy * 3, s, s * 3 / 10, ang_diag, UI_GRAY_BLACK);
    arcana_leaf(fb, x + sx * 8, y + sy * 2, s * 6 / 10, s / 4, ang_edge, UI_GRAY_BLACK);
    epd_fill_circle(x, y, 2, UI_GRAY_BLACK, fb);
}

void arcana_card(uint8_t* fb, EpdRect r, bool selected) {
    for (int k = 0; k < 2; ++k) {
        epd_draw_rect((EpdRect){ r.x + k, r.y + k, r.width - 2 * k, r.height - 2 * k }, UI_GRAY_BLACK, fb);
    }
    EpdRect in = { r.x + 7, r.y + 7, r.width - 14, r.height - 14 };
    epd_draw_rect(in, selected ? UI_GRAY_BLACK : UI_GRAY_LIGHT, fb);
    if (selected) epd_draw_rect(ui_inset_rect(in, 1), UI_GRAY_BLACK, fb);
    const int s = 22;
    corner_sprig(fb, r.x + 7, r.y + 7, 1, 1, s);
    corner_sprig(fb, r.x + r.width - 8, r.y + 7, -1, 1, s);
    corner_sprig(fb, r.x + 7, r.y + r.height - 8, 1, -1, s);
    corner_sprig(fb, r.x + r.width - 8, r.y + r.height - 8, -1, -1, s);
}

static void tendril(uint8_t* fb, int ox, int oy, int sx, int sy, bool horiz) {
    // 沿边的卷须，末端向内打卷，带两片叶。/ Edge tendril curling inward at the end, with two leaves.
#define TX(u, v) ((float)ox + (float)sx * (float)((horiz) ? (u) : (v)))
#define TY(u, v) ((float)oy + (float)sy * (float)((horiz) ? (v) : (u)))
    bezier_line(fb, TX(0, 0), TY(0, 0), TX(40, -2), TY(40, -2), TX(80, 22), TY(80, 22), TX(110, 18), TY(110, 18), 2, UI_GRAY_BLACK);
    int px = (int)TX(110, 18), py = (int)TY(110, 18);
    for (int i = 1; i <= 24; ++i) {
        float t = (float)i / 24.0f;
        float ang = (-90.0f + t * 330.0f) * PI_F / 180.0f;
        float r = 15.0f * (1.0f - 0.75f * t);
        float u = 110.0f + r * cosf(ang), v = 33.0f + r * sinf(ang);
        int qx = (int)lroundf(TX(u, v)), qy = (int)lroundf(TY(u, v));
        arcana_line(fb, px, py, qx, qy, 2, UI_GRAY_BLACK);
        px = qx;
        py = qy;
    }
    int lx = (int)TX(46, 4), ly = (int)TY(46, 4);
    int a1 = horiz ? (sx > 0 ? -35 : -145) : (sy > 0 ? 125 : -125);
    if (!horiz && sx < 0) a1 = sy > 0 ? 55 : -55;
    if (horiz && sy < 0) a1 = -a1;
    arcana_leaf(fb, lx, ly, 28, 12, a1, UI_GRAY_BLACK);
#undef TX
#undef TY
}

void arcana_page_frame(uint8_t* fb) {
    const int m = 26, w = UI_LOCK_WIDTH, h = UI_LOCK_HEIGHT;
    for (int k = 0; k < 3; ++k) {
        epd_draw_rect((EpdRect){ m + k, m + k, w - 2 * (m + k), h - 2 * (m + k) }, UI_GRAY_BLACK, fb);
    }
    epd_draw_rect((EpdRect){ m + 9, m + 9, w - 2 * (m + 9), h - 2 * (m + 9) }, UI_GRAY_BLACK, fb);
    const int sx[4] = { 1, -1, 1, -1 }, sy[4] = { 1, 1, -1, -1 };
    for (int i = 0; i < 4; ++i) {
        int ox = sx[i] > 0 ? m + 20 : w - m - 21;
        int oy = sy[i] > 0 ? m + 20 : h - m - 21;
        tendril(fb, ox, oy, sx[i], sy[i], true);
        tendril(fb, ox, oy, sx[i], sy[i], false);
        epd_fill_circle(ox, oy, 5, UI_GRAY_BLACK, fb);
    }
    arcana_star(fb, w / 2, m + 18, 9, UI_GRAY_BLACK);
    arcana_star(fb, w / 2, h - m - 19, 9, UI_GRAY_BLACK);
}

/* ---- 状态 / Status ---- */

int arcana_battery(uint8_t* fb, int right, int cy, int permille, bool charging) {
    char txt[8];
    if (permille < 0) {
        snprintf(txt, sizeof(txt), "--%%");
    } else {
        int pct = (permille + 5) / 10;
        if (pct > 100) pct = 100;
        snprintf(txt, sizeof(txt), "%d%%", pct);
    }
    const int px = 28;
    int tw = ttf_text_width_px(px, txt);
    ui_text_vc(fb, right, cy, px, txt, EPD_DRAW_ALIGN_RIGHT, false);
    // 电池外壳 + 正极 + 电量格。/ Battery body, cap and level fill.
    const int bw = 40, bh = 20;
    int bx = right - tw - 10 - bw, by = cy - bh / 2;
    epd_draw_rect((EpdRect){ bx, by, bw, bh }, UI_GRAY_BLACK, fb);
    epd_draw_rect((EpdRect){ bx + 1, by + 1, bw - 2, bh - 2 }, UI_GRAY_BLACK, fb);
    epd_fill_rect((EpdRect){ bx + bw, cy - 4, 4, 8 }, UI_GRAY_BLACK, fb);
    if (permille > 0) {
        int fill = (bw - 8) * (permille > 1000 ? 1000 : permille) / 1000;
        if (fill < 2) fill = 2;
        epd_fill_rect((EpdRect){ bx + 4, by + 4, fill, bh - 8 }, UI_GRAY_BLACK, fb);
    }
    if (charging) {
        // 闪电 / bolt
        int lx = bx - 16;
        epd_fill_triangle(lx + 6, cy - 12, lx - 2, cy + 2, lx + 4, cy + 1, UI_GRAY_BLACK, fb);
        epd_fill_triangle(lx + 2, cy + 12, lx + 10, cy - 2, lx + 4, cy - 1, UI_GRAY_BLACK, fb);
        return lx - 4;
    }
    return bx;
}

int arcana_status_bar(uint8_t* fb, const arcana_status_t* st) {
    const int cy = ARCANA_STATUS_H / 2 + 2;
    if (st->left) ui_text_vc(fb, UI_MARGIN, cy, 28, st->left, EPD_DRAW_ALIGN_LEFT, false);
    arcana_battery(fb, ui_content_right(), cy, st->battery_permille, st->charging);
    if (st->center) {
        ui_text_vc(fb, UI_LOCK_WIDTH / 2, cy, 28, st->center, EPD_DRAW_ALIGN_CENTER, false);
        int half = ttf_text_width_px(28, st->center) / 2;
        arcana_leaf(fb, UI_LOCK_WIDTH / 2 - half - 10, cy, 16, 7, 180, UI_GRAY_BLACK);
        arcana_leaf(fb, UI_LOCK_WIDTH / 2 + half + 10, cy, 16, 7, 0, UI_GRAY_BLACK);
    }
    ui_hairline(fb, ARCANA_STATUS_H, UI_MARGIN, ui_content_width(), UI_GRAY_BLACK);
    return ARCANA_STATUS_H + 1;
}

void arcana_progress(uint8_t* fb, EpdRect r, int permille) {
    if (permille < 0) permille = 0;
    if (permille > 1000) permille = 1000;
    int cy = r.y + r.height / 2;
    epd_fill_rect((EpdRect){ r.x, cy - 1, r.width, 2 }, UI_GRAY_LIGHT, fb);
    int head = r.x + r.width * permille / 1000;
    if (head > r.x) epd_fill_rect((EpdRect){ r.x, cy - 3, head - r.x, 6 }, UI_GRAY_BLACK, fb);
    epd_fill_circle(r.x, cy, 4, UI_GRAY_BLACK, fb);
    epd_fill_circle(r.x + r.width, cy, 3, UI_GRAY_LIGHT, fb);
    arcana_leaf(fb, head, cy, 22, 11, -60, UI_GRAY_BLACK);
    arcana_leaf(fb, head, cy, 18, 9, 60, UI_GRAY_BLACK);
}

/* ---- 图标 / Icons ---- */

static void icon_book(uint8_t* fb, int cx, int cy, int s) {
    // 打开的书：两页弧面 + 书脊。/ Open book: two curved pages and a spine.
    int w = s * 9 / 20, h = s * 6 / 10, top = cy - h / 2;
    for (int side = -1; side <= 1; side += 2) {
        bezier_line(fb, cx, top + 6, cx + side * w / 3, top - 4, cx + side * w * 2 / 3, top - 2, cx + side * w, top + 2, 3, UI_GRAY_BLACK);
        bezier_line(fb, cx, top + h, cx + side * w / 3, top + h - 10, cx + side * w * 2 / 3, top + h - 8, cx + side * w, top + h - 4, 3, UI_GRAY_BLACK);
        arcana_line(fb, cx + side * w, top + 2, cx + side * w, top + h - 4, 3, UI_GRAY_BLACK);
        for (int k = 1; k <= 3; ++k) {
            int yy = top + k * h / 4;
            arcana_line(fb, cx + side * w / 5, yy, cx + side * w * 4 / 5, yy - 3, 1, UI_GRAY_BLACK);
        }
    }
    arcana_line(fb, cx, top + 6, cx, top + h, 3, UI_GRAY_BLACK);
    arcana_leaf(fb, cx, top + h, s / 4, s / 10, 100, UI_GRAY_BLACK);
}

static void icon_quill(uint8_t* fb, int cx, int cy, int s) {
    // 羽毛笔：一片长叶作羽，斜杆作笔尖。/ Quill: a long leaf as the vane, a slanted shaft as the nib.
    int x0 = cx - s * 3 / 10, y0 = cy + s * 4 / 10;
    arcana_leaf(fb, x0 + s / 8, y0 - s / 8, s * 7 / 10, s / 4, -55, UI_GRAY_BLACK);
    arcana_line(fb, x0, y0, x0 + s * 6 / 10, y0 - s * 8 / 10, 2, UI_GRAY_WHITE);
    arcana_line(fb, x0, y0, x0 + s / 6, y0 - s / 5, 3, UI_GRAY_BLACK);
    arcana_line(fb, x0 + s / 5, y0 + 2, x0 + s * 6 / 10, y0 + 2, 2, UI_GRAY_BLACK);
}

static void icon_astrolabe(uint8_t* fb, int cx, int cy, int s) {
    int r = s * 4 / 10;
    for (int k = 0; k < 2; ++k) epd_draw_circle(cx, cy, r - k, UI_GRAY_BLACK, fb);
    epd_draw_circle(cx, cy, r * 6 / 10, UI_GRAY_BLACK, fb);
    for (int i = 0; i < 12; ++i) {
        float a = (float)i * 30.0f * PI_F / 180.0f;
        int r0 = (i % 3 == 0) ? r - 9 : r - 5;
        arcana_line(fb, cx + (int)(r0 * cosf(a)), cy + (int)(r0 * sinf(a)), cx + (int)((r - 1) * cosf(a)), cy + (int)((r - 1) * sinf(a)), 2, UI_GRAY_BLACK);
    }
    arcana_star(fb, cx, cy, r / 2, UI_GRAY_BLACK);
    // 环形同步箭头 / sync arrow on the ring
    arcana_line(fb, cx + r - 2, cy - 4, cx + r + 6, cy - 14, 3, UI_GRAY_BLACK);
    arcana_line(fb, cx + r - 2, cy - 4, cx + r - 12, cy - 10, 3, UI_GRAY_BLACK);
}

static void icon_key(uint8_t* fb, int cx, int cy, int s) {
    // 古典钥匙：左边圆环把手（上饰一叶），横杆，右端两齿。
    // Classic key: ring bow on the left (a leaf on top), a shaft, two bits at the right end.
    int r = s / 5, hx = cx - s * 3 / 10, hy = cy + s / 12;
    for (int k = 0; k < 4; ++k) epd_draw_circle(hx, hy, r - k, UI_GRAY_BLACK, fb);
    epd_fill_circle(hx, hy, 3, UI_GRAY_BLACK, fb);
    arcana_leaf(fb, hx, hy - r, s / 4, s / 10, -120, UI_GRAY_BLACK);
    arcana_leaf(fb, hx, hy - r, s / 4, s / 10, -60, UI_GRAY_BLACK);
    int x1 = cx + s * 4 / 10;
    arcana_line(fb, hx + r, hy, x1, hy, 5, UI_GRAY_BLACK);
    epd_fill_rect((EpdRect){ x1 - s / 6, hy, 6, s / 5 }, UI_GRAY_BLACK, fb);
    epd_fill_rect((EpdRect){ x1 - 4, hy, 6, s / 7 }, UI_GRAY_BLACK, fb);
    epd_fill_rect((EpdRect){ hx + r + s / 10, hy - 4, 4, 8 }, UI_GRAY_BLACK, fb);
}

static void icon_hourglass(uint8_t* fb, int cx, int cy, int s) {
    int w = s * 3 / 10, h = s * 4 / 10;
    arcana_line(fb, cx - w - 4, cy - h, cx + w + 4, cy - h, 4, UI_GRAY_BLACK);
    arcana_line(fb, cx - w - 4, cy + h, cx + w + 4, cy + h, 4, UI_GRAY_BLACK);
    arcana_line(fb, cx - w, cy - h, cx + w, cy + h, 2, UI_GRAY_BLACK);
    arcana_line(fb, cx + w, cy - h, cx - w, cy + h, 2, UI_GRAY_BLACK);
    arcana_line(fb, cx - w, cy - h, cx - w + 2, cy - h + 2, 2, UI_GRAY_BLACK);
    epd_fill_triangle(cx - w / 2, cy + h - 4, cx + w / 2, cy + h - 4, cx, cy + h / 3, UI_GRAY_BLACK, fb);
    epd_fill_triangle(cx - w * 2 / 5, cy - h * 3 / 5, cx + w * 2 / 5, cy - h * 3 / 5, cx, cy - 4, UI_GRAY_BLACK, fb);
}

static void icon_scroll(uint8_t* fb, int cx, int cy, int s) {
    int w = s * 7 / 20, h = s * 4 / 10;
    epd_draw_rect((EpdRect){ cx - w, cy - h + 6, 2 * w, 2 * h - 12 }, UI_GRAY_BLACK, fb);
    epd_draw_rect((EpdRect){ cx - w + 1, cy - h + 7, 2 * w - 2, 2 * h - 14 }, UI_GRAY_BLACK, fb);
    for (int side = -1; side <= 1; side += 2) {
        int yy = cy + side * (h - 6);
        epd_fill_circle(cx - w - 2, yy, 7, UI_GRAY_BLACK, fb);
        epd_fill_circle(cx + w + 2, yy, 7, UI_GRAY_BLACK, fb);
        arcana_line(fb, cx - w, yy, cx + w, yy, 6, UI_GRAY_BLACK);
    }
    // 上传箭头 / upload arrow
    arcana_line(fb, cx, cy + h / 2, cx, cy - h / 2 + 4, 3, UI_GRAY_BLACK);
    epd_fill_triangle(cx - 10, cy - h / 2 + 12, cx + 10, cy - h / 2 + 12, cx, cy - h / 2, UI_GRAY_BLACK, fb);
}

void arcana_icon(uint8_t* fb, arcana_icon_t icon, int cx, int cy, int size) {
    switch (icon) {
        case ARCANA_ICON_BOOK: icon_book(fb, cx, cy, size); break;
        case ARCANA_ICON_QUILL: icon_quill(fb, cx, cy, size); break;
        case ARCANA_ICON_ASTROLABE: icon_astrolabe(fb, cx, cy, size); break;
        case ARCANA_ICON_KEY: icon_key(fb, cx, cy, size); break;
        case ARCANA_ICON_HOURGLASS: icon_hourglass(fb, cx, cy, size); break;
        case ARCANA_ICON_LEAF:
            arcana_leaf(fb, cx - size / 3, cy + size / 3, size * 8 / 10, size * 4 / 10, -45, UI_GRAY_BLACK);
            arcana_line(fb, cx - size / 3, cy + size / 3, cx + size / 6, cy - size / 6, 1, UI_GRAY_WHITE);
            break;
        case ARCANA_ICON_SCROLL: icon_scroll(fb, cx, cy, size); break;
    }
}

/* ---- 文字装饰 / Text ornaments ---- */

int arcana_drop_cap(uint8_t* fb, int x, int y, int side, const char* ch) {
    EpdRect box = { x, y, side, side };
    epd_draw_rect(box, UI_GRAY_BLACK, fb);
    epd_draw_rect(ui_inset_rect(box, 4), UI_GRAY_BLACK, fb);
    int old = ttf_get_weight();
    ttf_set_weight(700);
    ui_text_vc(fb, x + side / 2, y + side / 2, side * 62 / 100, ch, EPD_DRAW_ALIGN_CENTER, false);
    ttf_set_weight(old);
    arcana_leaf(fb, x + 4, y + 4, side / 4, side / 10, 45, UI_GRAY_BLACK);
    arcana_leaf(fb, x + side - 5, y + side - 5, side / 4, side / 10, -135, UI_GRAY_BLACK);
    return side;
}

void arcana_cover_placeholder(uint8_t* fb, EpdRect r, const char* title) {
    // 浅色藏书票式封面：双线框、四角小菱形、深色大字。功能页上不画大面积深色。
    // Light bookplate-style cover: double frame, corner lozenges, a dark letter. No large dark areas on functional pages.
    epd_draw_rect(r, UI_GRAY_BLACK, fb);
    epd_draw_rect(ui_inset_rect(r, 1), UI_GRAY_BLACK, fb);
    EpdRect in = ui_inset_rect(r, 8);
    epd_draw_rect(in, UI_GRAY_BLACK, fb);
    epd_fill_rect(ui_inset_rect(in, 3), 0xE0, fb);
    const int cxs[4] = { in.x, in.x + in.width - 1, in.x, in.x + in.width - 1 };
    const int cys[4] = { in.y, in.y, in.y + in.height - 1, in.y + in.height - 1 };
    for (int i = 0; i < 4; ++i) {
        epd_fill_triangle(cxs[i] - 5, cys[i], cxs[i], cys[i] - 5, cxs[i] + 5, cys[i], UI_GRAY_BLACK, fb);
        epd_fill_triangle(cxs[i] - 5, cys[i], cxs[i], cys[i] + 5, cxs[i] + 5, cys[i], UI_GRAY_BLACK, fb);
    }
    // 取书名的第一个 UTF-8 字符作封面大字。/ First UTF-8 glyph of the title as the cover letter.
    char first[8] = { 0 };
    if (title && title[0]) {
        unsigned char c = (unsigned char)title[0];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        memcpy(first, title, (size_t)n);
    }
    int cx = r.x + r.width / 2;
    arcana_star(fb, cx, r.y + r.height / 5, r.width / 14, UI_GRAY_BLACK);
    if (first[0]) {
        int old = ttf_get_weight();
        ttf_set_weight(700);
        ui_text_vc(fb, cx, r.y + r.height / 2, r.width / 2, first, EPD_DRAW_ALIGN_CENTER, false);
        ttf_set_weight(old);
    }
    int ly = r.y + r.height * 4 / 5;
    arcana_line(fb, cx - r.width / 4, ly, cx + r.width / 4, ly, 1, UI_GRAY_BLACK);
    arcana_leaf(fb, cx, ly, r.width / 8, r.width / 20, -90, UI_GRAY_BLACK);
}
