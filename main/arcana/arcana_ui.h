/*
 * SPDX-FileCopyrightText: 2026 ArcanaOS contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * ArcanaOS「神秘树叶 · 古典魔法」视觉风格的绘制原语：叶子、藤蔓分隔线、
 * 花框卡片、状态栏、电量、进度条和一组线描图标。全部用 epdiy 图元现画，
 * 不带位图，纯绘制、无副作用，真机和电脑模拟器共用同一份代码。
 *
 * Drawing primitives for the ArcanaOS "mystic leaf · classic arcana" look:
 * leaves, vine dividers, framed cards, status bar, battery, progress bar and
 * line icons. Everything is drawn live from epdiy primitives, no bitmaps.
 * Paint only, no side effects; shared by the device and the PC simulator.
 *
 * 冻结：只画 fb，不刷屏、不读硬件。墨水屏友好：线条为主，只用黑、白和
 * UI_GRAY_LIGHT 一档灰，不画大面积渐变。
 * Frozen: paint the fb only; no present, no hardware reads. E-paper friendly:
 * mostly line work, only black, white and UI_GRAY_LIGHT, no large gradients.
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "epdiy.h"

#ifdef __cplusplus
extern "C" {
#endif

/// 状态栏高度（屏幕最上沿）。/ Status bar height at the top edge.
#define ARCANA_STATUS_H 64

/// 一片叶子：从 (x,y) 叶柄沿 angle_deg 方向生长（0=向右，90=向下）。
/// A leaf growing from stem (x,y) along angle_deg (0 = right, 90 = down).
void arcana_leaf(uint8_t* fb, int x, int y, int length, int width, int angle_deg, uint8_t color);
/// 粗线（端点圆头）。/ Thick line with round caps.
void arcana_line(uint8_t* fb, int x0, int y0, int x1, int y1, int width, uint8_t color);
/// 八角小星。/ Small eight-point star.
void arcana_star(uint8_t* fb, int cx, int cy, int r, uint8_t color);
/// 藤蔓分隔线：两侧细双线收向中央三叶。/ Vine divider: twin hairlines into a central trefoil.
void arcana_vine_divider(uint8_t* fb, int cx, int y, int half_width);
/// 花框卡片：外粗内细双线，四角各一片小叶。/ Framed card: thick/thin double rule, a leaf at each corner.
void arcana_card(uint8_t* fb, EpdRect rect, bool selected);
/// 整页花框（锁屏、关于页这类展示页用）。/ Full-page ornamental frame for showcase pages.
void arcana_page_frame(uint8_t* fb);

/// 电量：图标 + 百分比文字，右对齐到 right。permille<0 表示未知。
/// Battery icon plus percent, right-aligned to right. permille < 0 means unknown.
int arcana_battery(uint8_t* fb, int right, int center_y, int permille, bool charging);

typedef struct {
    /// 左侧文字，例如时间 "21:48"；可为 NULL。/ Left text such as "21:48"; may be NULL.
    const char* left;
    /// 电量千分比，<0 未知。/ Battery permille, < 0 unknown.
    int battery_permille;
    bool charging;
    /// 中间小字，例如 "秘典"。/ Small center caption, e.g. "秘典".
    const char* center;
} arcana_status_t;

/// 顶部状态栏，底部一条细线。返回状态栏下沿 y。/ Top status bar with a bottom hairline. Returns its bottom y.
int arcana_status_bar(uint8_t* fb, const arcana_status_t* st);

/// 进度条：细轨道、实心已读段，当前位置一片小叶。/ Progress bar: thin track, solid read part, a leaf at the head.
void arcana_progress(uint8_t* fb, EpdRect rect, int permille);

/// 线描图标。/ Line icons.
typedef enum {
    ARCANA_ICON_BOOK = 0,   ///< 书架 / Shelf
    ARCANA_ICON_QUILL,      ///< 羽毛笔：笔记 / Quill: notes
    ARCANA_ICON_ASTROLABE,  ///< 星盘：同步 / Astrolabe: sync
    ARCANA_ICON_KEY,        ///< 钥匙：设置 / Key: settings
    ARCANA_ICON_HOURGLASS,  ///< 沙漏：阅读时长 / Hourglass: reading time
    ARCANA_ICON_LEAF,       ///< 叶子：书签 / Leaf: bookmark
    ARCANA_ICON_SCROLL,     ///< 卷轴：传书 / Scroll: transfer
} arcana_icon_t;

/// 在 size×size 方框内居中画图标。/ Draw an icon centered in a size×size box.
void arcana_icon(uint8_t* fb, arcana_icon_t icon, int cx, int cy, int size);

/// 首字下沉：带花角方框的大字。返回方框边长。/ Drop cap: a large glyph in a corner-leaf box. Returns the box side.
int arcana_drop_cap(uint8_t* fb, int x, int y, int side, const char* utf8_char);

/// 书脊式封面占位：没有封面图时，用书名首字画一张木刻风格的封面。
/// Placeholder cover when a book has no image: a woodcut-style cover from the title's first glyph.
void arcana_cover_placeholder(uint8_t* fb, EpdRect rect, const char* title);

#ifdef __cplusplus
}
#endif
