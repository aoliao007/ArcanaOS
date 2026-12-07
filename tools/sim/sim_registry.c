/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * 中文：模拟器里的页面表，标题与固件 app_registry.c 的前 7 项一致，用来画菜单。
 * English: Simulator page table; titles match the first 7 entries of the firmware's app_registry.c, for drawing the menu.
 */
#include "app_registry.h"
static const app_desc_t s_sim_apps[] = {
    { .title = "秘典书房 Home", .detail = "继续阅读与常用入口 Continue & entries" },
    { .title = "图书 Books", .detail = "TF 卡 txt / epub 阅读" },
    { .title = "传书 Transfer", .detail = "热点或已有 WiFi，浏览器上传" },
    { .title = "字体 Font", .detail = "选择、排版与基准 Select, Type & Bench" },
    { .title = "睡眠与唤醒 Sleep", .detail = "试睡与锁屏 Try Sleep & Lock" },
    { .title = "概览 Overview", .detail = "设备识别码与状态 Device Info & Status" },
    { .title = "墨水屏刷新 EPD Refresh", .detail = "刷新方式与耗时 Refresh Modes & Timing" },
};
int app_count(void) { return (int)(sizeof(s_sim_apps) / sizeof(s_sim_apps[0])); }
const app_desc_t* app_at(int i) { return (i >= 0 && i < app_count()) ? &s_sim_apps[i] : 0; }
int app_index_of(const app_desc_t* a) { for (int i = 0; i < app_count(); ++i) if (&s_sim_apps[i] == a) return i; return -1; }
const app_desc_t* app_home_page(void) { return &s_sim_apps[0]; }
const app_desc_t* app_selftest_page(void) { return &s_sim_apps[0]; }
