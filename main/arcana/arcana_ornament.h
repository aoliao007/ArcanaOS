/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 「魔法典籍」花饰部件库：切角饰框、卷草分隔、角饰、菱形、C 符印、衬线标题位图。
 * ui_kit 的公共控件（按钮、菜单行、页眉、分组、键值行）都换用这些部件，所以
 * 所有页面一起换上同一套风格；控件的矩形和命中区与原来完全相同。
 *
 * "Arcane tome" ornament library: chamfered frames, scroll dividers, corner
 * sprigs, lozenges, the C sigil and serif title bitmaps. ui_kit's shared
 * controls (buttons, menu rows, headers, sections, key-value rows) use these,
 * so every page adopts the same style; rectangles and hit areas are unchanged.
 *
 * 冻结：只画 fb；功能页上只用线条和浅灰，不画大面积深色（DESIGN-BRIEF 决策 2）。
 * Frozen: paint only; on functional pages use lines and light gray, no large dark areas (DESIGN-BRIEF decision 2).
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "epdiy.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ARCANA_BOX_NORMAL = 0, ///< 常态 / Normal
    ARCANA_BOX_SELECTED,   ///< 选中：内框加粗 / Selected: thick inner frame
    ARCANA_BOX_PRESSED,    ///< 按下：浅灰底 + 粗内框 / Pressed: light fill and thick inner frame
} arcana_box_state_t;

/// 切角饰框：外粗内细双线、四个切角各一枚小菱形。/ Chamfered frame: thick/thin double rule, a lozenge on each chamfer.
void arcana_box(uint8_t* fb, EpdRect r, arcana_box_state_t state);
/// 实心或空心菱形。/ Filled or outlined lozenge.
void arcana_lozenge(uint8_t* fb, int cx, int cy, int rx, int ry, bool filled, uint8_t color);
/// 卷草分隔线：中央菱形，两侧回卷卷草，再收成细线和圆点。/ Scroll divider: center lozenge, curling scrolls, tapering into hairlines and dots.
void arcana_flourish(uint8_t* fb, int cx, int y, int half_width);
/// 角饰：一枚卷须加两片叶，sx/sy 指向内侧。/ Corner sprig: a curl and two leaves; sx/sy point inward.
void arcana_corner(uint8_t* fb, int x, int y, int sx, int sy, int size);
/// C 符印（矢量版）：双环、刻度、八芒星、三角加月牙组成的 A。/ The C sigil in vector form.
void arcana_sigil(uint8_t* fb, int cx, int cy, int r, bool detailed);
/// 点线（分隔用）。/ Dotted line.
void arcana_dots(uint8_t* fb, int x, int y, int w, int step, uint8_t color);

/// 衬线标题：表里有对应字符串和字号就画位图并返回 true。/ Serif title: draws the bitmap and returns true if the string/size is in the table.
bool arcana_title_draw(uint8_t* fb, int x, int y_top, int px, const char* text, enum EpdFontFlags align, bool inverted);
/// 同上，但以 center_y 为垂直中心。/ Same, vertically centered on center_y.
bool arcana_title_draw_vc(uint8_t* fb, int x, int center_y, int px, const char* text, enum EpdFontFlags align, bool inverted);
/// 位图标题的宽度；表里没有返回 -1。/ Width of a title bitmap, or -1 if absent.
int arcana_title_width(int px, const char* text);

#ifdef __cplusplus
}
#endif
