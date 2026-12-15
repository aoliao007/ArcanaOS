/*
 * SPDX-FileCopyrightText: 2026 mindreset
 * SPDX-License-Identifier: Apache-2.0
 *
 * 刷屏出口：按模式推屏、HV 轨空闲下电、pclk 欠载回退。
 *
 * Present path: push by mode, drop HV rails on idle, fall back pclk on
 * underrun.
 */

#include "display.h"
#include "settings.h"

#include <stdbool.h>
#include <stdint.h>

#include "app_config.h"
#include "e0470_epaper_waveform.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char* TAG = "read_pico";
static bool s_bulk_io;

void display_set_bulk_io(bool active) {
    s_bulk_io = active;
    ESP_LOGI(TAG, "bulk I/O scan margin %s", active ? "on" : "off");
}

// HV 轨道空闲多久才断电。断电要等 500ms 放电，再上电又要几十毫秒，
// 所以连续操作期间一直保持常开，只有真的没人动才关掉省电并卸掉 VCOM。
// How long HV rails stay up when idle. Power-off waits 500 ms to discharge,
// and power-on takes tens of ms, so keep them on during a burst of work and
// drop them — and VCOM — only when nothing is happening.
// ArcanaOS A4：8 s → 30 s，阅读中翻页间隔再长也不必重新上电。/ ArcanaOS A4: 8 s → 30 s so slow readers never pay power-up between turns.
#define RAILS_IDLE_TIMEOUT_MS 30000

// 0 表示轨道已断电；否则是到期时间（ms），到点后主循环断电。
// 0 means the rails are off; otherwise a deadline (ms) after which the loop powers them down.
static int64_t rails_deadline_ms;

void rails_keepalive(void) {
    rails_deadline_ms = esp_timer_get_time() / 1000 + RAILS_IDLE_TIMEOUT_MS;
}

void rails_idle_check(int64_t now_ms) {
    if (rails_deadline_ms != 0 && now_ms >= rails_deadline_ms) {
        rails_deadline_ms = 0;
        epd_poweroff();
    }
}

// 20 相完整/原厂 DU 按厂家时序走 FULL；只有触摸笔迹用的 8 帧跟随 DU 走 FAST。
// 20-phase full / vendor DU uses FULL timing; the 8-frame FOLLOW DU used for ink trails uses FAST.
static void use_scan_for(const EpdWaveform* waveform, enum EpdDrawMode mode) {
    const bool fast = (mode & 0xF) == MODE_DU && waveform == &E0470_FOLLOW_WAVEFORM;
    read_pico_epd_use_scan(fast ? READ_PICO_EPD_SCAN_FAST : READ_PICO_EPD_SCAN_FULL);
    // 高层刷新保持整屏扫描；两条63行可用队列在第127行入队前启动。
    // High-level updates scan the full panel; two 63-slot queues start before line 127 is enqueued.
    epd_lcd_set_prefill_lines(s_bulk_io ? 127 : (fast ? 64 : 32));
}

// 自上次 GC16 以来的差分刷（DU/GL16）次数。
// Soft (DU/GL16) updates since the last GC16.
static int s_soft_refreshes;

// ArcanaOS P7 夜读：推屏前把整个前缓冲取反、推完再取回，页面绘制代码不用改。
// back_fb 记录的是面板上真实的（取反后的）内容，所以差分始终正确。必须整屏取反：
// epdiy 会把区域按 32 像素列对齐放大，只反转区域会让对齐边上的像素被推成错误颜色。
// 「铺白」刷新不取反（s_flip_hold），保证 from_white 系列「面板是白的」这一前提成立。
// ArcanaOS P7 night mode: invert the whole front buffer before a push and restore it after,
// so page drawing code is unchanged. back_fb records the real (inverted) panel contents, so
// diffs stay correct. Invert the whole buffer: epdiy widens areas to 32-pixel columns, and a
// partial inversion would drive those margin pixels to the wrong colour. Wipe-to-white
// pushes are not inverted (s_flip_hold) so the from_white paths keep their "panel is white" premise.
static bool s_flip_hold;
static void night_flip(EpdiyHighlevelState* hl) {
    uint32_t* p = (uint32_t*)hl->front_fb;
    const size_t words = (size_t)epd_width() * epd_height() / 2 / 4;
    for (size_t i = 0; i < words; ++i) p[i] = ~p[i];
}

// 所有按 fb 刷屏的出口都经这里。GL16 必须全像素（白底补 1 帧靠它打到）。
// 差分刷攒够 APP_GC16_EVERY 次就把这一次升为全像素 GC16：区域、fb 都不变，只换模式，
// 屏上内容仍由 fb 决定，不会丢；全像素是为了让未变化像素也过一遍 LUT，否则压不掉灰底。
// 跟随 DU 波形只有 DU 一张表，不计数也不升级。
// Every fb present goes through here. GL16 must be full-pixel (the extra white
// frame depends on that). After APP_GC16_EVERY soft updates, this one is
// promoted to full-pixel GC16: area and fb stay the same, only the mode
// changes, so content is not lost. Full-pixel is so unchanged pixels also run
// the LUT; otherwise the gray floor will not clear. FOLLOW DU has only a DU
// table and does not count or promote.
static enum EpdDrawError hl_update(
    EpdiyHighlevelState* hl, const EpdWaveform* waveform, enum EpdDrawMode mode, bool full,
    const EpdRect* area
) {
    full = full || (mode & 0xF) == MODE_GL16;
    if (waveform != &E0470_FOLLOW_WAVEFORM) {
        if ((mode & 0xF) == MODE_GC16) {
            s_soft_refreshes = 0;
        } else if (app_settings_full_every() > 0 && ++s_soft_refreshes >= app_settings_full_every()) {
            s_soft_refreshes = 0;
            mode = (enum EpdDrawMode)((mode & ~0xF) | MODE_GC16);
            full = true;
            ESP_LOGI(TAG, "promote to GC16 after %d soft refreshes", app_settings_full_every());
        }
    }
    const bool flip = app_settings_night() && !s_flip_hold;
    if (flip) night_flip(hl);
    enum EpdDrawError result;
    if (area != NULL) {
        result = full ? epd_hl_update_area_full(hl, mode, 25, *area)
                      : epd_hl_update_area(hl, mode, 25, *area);
    } else {
        result = full ? epd_hl_update_screen_full(hl, mode, 25) : epd_hl_update_screen(hl, mode, 25);
    }
    if (flip) night_flip(hl);
    return result;
}

enum EpdDrawError update_display_mode(
    EpdiyHighlevelState* hl, enum EpdDrawMode mode
) {
    use_scan_for(&E0470_WAVEFORM, mode);
    epd_poweron();
    enum EpdDrawError result = hl_update(hl, &E0470_WAVEFORM, mode, false, NULL);
    rails_keepalive();
    return result;
}

enum EpdDrawError update_display_from_white_with(
    EpdiyHighlevelState* hl, const EpdWaveform* waveform, enum EpdDrawMode mode
) {
    use_scan_for(waveform, mode);
    epd_poweron();
    epd_hl_waveform(hl, waveform);
    enum EpdDrawError result = epd_hl_update_screen_from_white(hl, mode, 25);
    epd_hl_waveform(hl, &E0470_WAVEFORM);
    s_soft_refreshes = 0;
    rails_keepalive();
    return result;
}

enum EpdDrawError update_display_from_white(EpdiyHighlevelState* hl) {
    return update_display_from_white_with(hl, &E0470_WAVEFORM, MODE_GC16);
}

enum EpdDrawError update_display_white(EpdiyHighlevelState* hl) {
    epd_hl_set_all_white(hl);
    s_flip_hold = true;  // 铺白就是真白，夜读也不取反。/ Wipe-to-white is truly white, even at night.
    enum EpdDrawError result = update_display_full(hl);
    s_flip_hold = false;
    return result;
}

static bool s_white_exit;

void display_hold_white_exit(bool hold) {
    s_white_exit = hold;
}

bool display_take_white_exit(void) {
    const bool hold = s_white_exit;
    s_white_exit = false;
    return hold;
}

enum EpdDrawError update_display_full(EpdiyHighlevelState* hl) {
    use_scan_for(&E0470_WAVEFORM, MODE_GC16);
    epd_poweron();
    enum EpdDrawError result = hl_update(hl, &E0470_WAVEFORM, MODE_GC16, true, NULL);
    rails_keepalive();
    return result;
}

// 指定波形整屏刷一次，刷完把默认波形装回去。用来 A/B 两条灰阶表。
// Present the whole screen with a given waveform, then restore the default. Used to A/B two gray tables.
enum EpdDrawError update_display_with(
    EpdiyHighlevelState* hl, const EpdWaveform* waveform, enum EpdDrawMode mode
) {
    use_scan_for(waveform, mode);
    epd_poweron();
    epd_hl_waveform(hl, waveform);
    enum EpdDrawError result = hl_update(hl, waveform, mode, false, NULL);
    epd_hl_waveform(hl, &E0470_WAVEFORM);
    rails_keepalive();
    return result;
}

enum EpdDrawError update_display_area_with(
    EpdiyHighlevelState* hl, const EpdWaveform* waveform, enum EpdDrawMode mode,
    EpdRect area
) {
    use_scan_for(waveform, mode);
    epd_poweron();
    epd_hl_waveform(hl, waveform);
    enum EpdDrawError result = hl_update(hl, waveform, mode, false, &area);
    epd_hl_waveform(hl, &E0470_WAVEFORM);
    rails_keepalive();
    return result;
}

// 供数不足时的兜底：把频率退回安全值，整屏白一次，让后面的差分刷有干净参考帧。
// Underrun fallback: drop to the safe clock and wipe the panel white so later differentials have a clean reference.
static int s_pclk_mhz = DISPLAY_PCLK_DEFAULT_MHZ;

int display_pclk_mhz(void) { return s_pclk_mhz; }

// ArcanaOS P2：欠载后降到安全频率，连续若干次刷新都正常就试着恢复默认频率；
// 恢复后又欠载，下次需要的正常次数翻倍（上限 480），避免来回抖动。
// ArcanaOS P2: after an underrun drop to the safe clock, then try the default again after a run
// of clean refreshes; each repeat underrun doubles the run needed (capped at 480) to avoid flapping.
static int s_clean_refreshes;
static int s_restore_after = 30;
static bool s_after_restore;

void guard_draw_result(EpdiyHighlevelState* hl, enum EpdDrawError result) {
    if (!(result & EPD_DRAW_EMPTY_LINE_QUEUE)) {
        if (s_pclk_mhz != DISPLAY_PCLK_DEFAULT_MHZ && ++s_clean_refreshes >= s_restore_after) {
            s_clean_refreshes = 0;
            s_pclk_mhz = DISPLAY_PCLK_DEFAULT_MHZ;
            read_pico_epd_set_pclk(DISPLAY_PCLK_DEFAULT_MHZ);
            s_after_restore = true;
            ESP_LOGI(TAG, "pclk restored to %d MHz", DISPLAY_PCLK_DEFAULT_MHZ);
        }
        return;
    }
    if (s_after_restore && s_restore_after < 480) s_restore_after *= 2;
    s_after_restore = false;
    s_clean_refreshes = 0;
    s_pclk_mhz = DISPLAY_PCLK_SAFE_MHZ;
    read_pico_epd_set_pclk(DISPLAY_PCLK_SAFE_MHZ);
    use_scan_for(&E0470_WAVEFORM, MODE_GC16);
    epd_poweron();
    epd_clear();
    // 清物理屏后仅重置旧帧基准，保留目标页；否则局部刷新会留下整页白屏。
    // Reset only the old-frame baseline after clearing; preserving the target prevents blank pages after partial updates.
    epd_hl_update_screen_from_white(hl, MODE_GC16, 25);
    s_soft_refreshes = 0;
    rails_keepalive();
    ESP_LOGW(TAG, "line queue underrun, pclk back to %d MHz", DISPLAY_PCLK_SAFE_MHZ);
}
