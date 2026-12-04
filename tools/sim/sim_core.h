/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * 中文：ArcanaOS 电脑端模拟器的公共部分：分配与真机相同格式的 framebuffer
 * （1216×684、4bpp、竖屏旋转），把它导出成竖屏 PGM 图片。
 *
 * English: Shared ArcanaOS PC simulator core: allocates a framebuffer in the
 * device format (1216×684, 4bpp, portrait rotation) and exports it as a
 * portrait PGM image.
 */
#pragma once
#include <stdint.h>

/// 新建一块白色 framebuffer，并把旋转设成竖屏。/ New white framebuffer, portrait rotation.
uint8_t* sim_fb_new(void);
/// 整块刷白。/ Wipe to white.
void sim_fb_clear(uint8_t* fb);
/// 按竖屏方向导出 684×1216 的 8 位灰度 PGM。/ Export a 684×1216 8-bit portrait PGM.
int sim_fb_save_pgm(const uint8_t* fb, const char* path);
/// 用内置字体初始化字形渲染。/ Init glyph rendering with the builtin font.
int sim_font_init(const char* sd_font_path);
