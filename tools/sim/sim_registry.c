/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * 中文：模拟器里的页面表，只有标题，用来画菜单。/ English: Simulator page table with titles only, for drawing the menu.
 */
#include "app_registry.h"
static const app_desc_t s_sim_apps[] = {
    { .title = "秘典书房 Home", .detail = "继续阅读与入口 Continue & entries" },
    { .title = "书架 Books", .detail = "TXT / EPUB 书架 Shelf" },
    { .title = "传书 Transfer", .detail = "Wi-Fi 网页上传 Web upload" },
    { .title = "字体 Font", .detail = "TF 卡字体 Card fonts" },
    { .title = "睡眠 Sleep", .detail = "锁屏与休眠 Lock & sleep" },
    { .title = "概览 Overview", .detail = "设备识别码与状态 Device Info & Status" },
    { .title = "刷新 Refresh", .detail = "GC16 / DU 刷新测试" },
};
int app_count(void) { return (int)(sizeof(s_sim_apps) / sizeof(s_sim_apps[0])); }
const app_desc_t* app_at(int i) { return (i >= 0 && i < app_count()) ? &s_sim_apps[i] : 0; }
int app_index_of(const app_desc_t* a) { for (int i = 0; i < app_count(); ++i) if (&s_sim_apps[i] == a) return i; return -1; }
const app_desc_t* app_home_page(void) { return &s_sim_apps[0]; }
const app_desc_t* app_selftest_page(void) { return &s_sim_apps[0]; }
