# ArcanaOS 翻页流畅度：竞品研读与方案

> 2026-12-07。研读了小纸文档上 27 个系统中公开源码的 15 个（克隆在本机 `C:\esp\fw-survey\src\`，只读、未编译、未运行）。闭源的 7 个（EDC Book、Lumi、BrightOS、Folio Book、Just Read、VanOS、AuraReader）只能看公开资料。PageRest 的仓库已不公开。下文每条结论都带出处（仓库内路径:行号）。

## 1. 结论先说

1. **时间几乎全花在驱动屏幕上，不在 CPU。** kiikoread 实测：下一页已预渲染时，翻页函数本身只要约 10.8 ms，推屏要 485 ms（kiikoread `.claude/skills/pico-turn-bench/SKILL.md:79`）。所以想快，只有三条路：**少推几相**、**让人感觉更早开始动**、**保证每次都命中预渲染**。
2. **大家用的都是同一块屏、同一套官方波形**，一帧 11.09 ms、普通翻页 GL16 37 相约 410 ms（我们的底包 `components/e0470_epaper_waveform/include/e0470_epaper_waveform.h`）。没有任何一家真正缩短了每一帧的时间；有作者实测像素时钟、行时序都不改变帧节奏（CPYOS `docs/engineering/refresh-roadmap.md:11`，kiikoread `main/display.h:26-35`）。
3. **EDC Book 闭源**，官网只说「深度优化的波形和渲染、多种显示模式在刷新速度、对比度、字体平滑之间取舍」（edcbook.cn）。没有可核实的数据。从竞品的公开实测看，能做到的上限大致就是下面这些档位。

## 2. 竞品实测数据（只列有出处的）

| 系统 | 模式 | 推屏/翻页时间 | 出处 |
|---|---|---|---|
| kiikoread | 普通（GL16） | 485 ms | `SKILL.md:79` |
| kiikoread | 快速灰阶（8 灰 30 相 + 4 白相） | 392 ms | 同上 |
| kiikoread | 水波纹 | 546 ms（但近端立刻开始动） | 同上 |
| YanReader | 8 灰 GL16 vs 37 相 | 380 vs 466 ms | `screen_reader.cpp:8548-8550` |
| CPYOS | 1-bit DU 快速翻页 | 约 150 ms 推屏（对比 360 ms） | `EpubReaderActivity.cpp:4999-5014` |
| RickyOS | 有缓存 / 无缓存翻页 | 620–680 ms / 约 1.1 s | `docs/rickyos-collaboration.md:145-148` |
| ThingsOS | GC16 整页 | 446–447 ms | `docs/HOME-PERFORMANCE.md:50-64` |
| CrossMux | 一次页面刷新 | 约 400 ms | `docs/engineering/read-pico.md:1707` |

## 3. 我们底包已有的（不用再做）

- 下一页在核心 1 预渲染（`main/apps/app_book.c:582-609`）。
- 高压电轨空闲 8 秒才关（`main/display.c:34`）。
- 前导保持相跳过（`components/read_pico/read_pico_init.c:50`）、预填 32 行（`read_pico_epd_timing.c:144`）。
- 底部三个触摸键按下即触发。

## 4. 我们的短板

- **点按翻页在抬手时才触发**（`app_book.c:1558`），比按下触发多出整段手指停留时间。
- **只预渲染下一页**；往回翻要现画（`app_book.c:607`）。RickyOS 的教训：预渲染会被翻页按键的抬起事件取消，命中率只有 1/40，修好后 10/10（`RickyOS/src/activities/ActivityManager.cpp:144-153`）。
- **只有一种翻页模式**（GL16 37 相），没有快速档。
- 关电轨时 PMIC 阻塞 500 ms（`components/sy7636a`；Folio 改成了非阻塞：`folio/components/sy7636a/sy7636a.c:354-385`）。

## 5. 方案（按风险从低到高）

### A 档：纯软件，不碰波形（可直接做）
| # | 做法 | 预期收益 | 借鉴 |
|---|---|---|---|
| A1 | 阅读区左右两侧**按下即翻页**（滑动仍按抬手判定） | 省掉手指停留，约 80–150 ms 体感 | kiikoread `app_loop.c:815` |
| A2 | **双向预渲染**：按翻页方向预渲染下一页/上一页，并保留刚离开的那页；可中断、可续画；防止被按键抬起取消 | 往回翻也命中缓存 | kiikoread `app_book.c:640-650,4733-4828`；ThingsOS `reader_cache.inc:276-323`；RickyOS `ActivityManager.cpp:144-153` |
| A3 | 推屏期间暂停预渲染任务，避免抢带宽 | 防止扫描欠载、卡顿 | ThingsOS `reader_cache.inc:276-309` |
| A4 | 电轨保持 8 s → 30 s；PMIC 关断改非阻塞 | 阅读中几乎不再有上电延迟 | kiikoread `display.c:76`；Folio `sy7636a.c:354-385` |
| A5 | 进度每翻 8 页或空闲时才写卡；页脚刷新延后到翻页之后 | 翻页那一刻不做杂事 | kiikoread `app_book.c:4986,7620` |
| A6 | **翻页计时器**：记录「触摸 → 开始扫描 → 扫描结束」、缓存是否命中，写到 TF 卡 CSV | 之后每项优化都有实测对比 | kiikoread 的 bench 思路 |

### B 档：显示模式（需要真机验证残影和灰阶）
| # | 模式（暂名） | 做法 | 预期推屏时间 | 借鉴 |
|---|---|---|---|---|
| B1 | **典雅**（默认） | 现有 GL16 37 相；未变化像素保持不动（不闪） | ≈ 410 ms，观感更稳 | ThingsOS `refresh_mask.c:56-71`；RickyOS `patch_rickyos_epdiy.py:1-39` |
| B2 | **迅捷** | 纯文字页用 8 灰 30 相 GL16 + 少量白推；插图页仍用 16 灰 | ≈ 330–390 ms（-15~20%） | kiikoread `display_reader_waveform.c`；YanReader `display.c:445`；Pico Page `platform.cpp:758` |
| B3 | **疾风** | 正文 1-bit + 误差扩散字边，阈值 DU 20 相；按设定间隔 GC16 清屏 | ≈ 150–220 ms | CPYOS `EpubReaderActivity.cpp:4999`；ThingsOS `graphics.c:303-340` |
| B4 | 页脚并入同一次扫描 | 页脚未变化像素保持，不再单独推一次 | 省掉一次页脚推屏 | Pico Page `epdiy-footer-hold.patch` |

### C 档：体感（与「魔法」主题结合）
| # | 做法 | 说明 | 借鉴 |
|---|---|---|---|
| C1 | **法阵涟漪翻页**（可选） | 从手指位置分 8 条带依次开始刷新：近处立刻动、远处随后，总时间多约 60 ms，但「立刻有反应」 | kiikoread、ThingsOS、if-ink 的分带实现 |

## 6. 验收指标（真机，用 A6 的计时器测）

| 指标 | 目标 |
|---|---|
| 触摸到屏幕开始变化（P95） | ≤ 60 ms |
| 典雅模式翻页推屏 | ≤ 420 ms |
| 迅捷模式翻页推屏 | ≤ 360 ms |
| 疾风模式翻页推屏 | ≤ 230 ms |
| 预渲染命中率（前翻、后翻分别统计） | ≥ 95% |
| 连续翻 100 页 | 无欠载、无错位残影 |

## 7. 授权注意

只借鉴思路，代码自己写。确需移植时只取许可兼容的：CrossMux / RickyOS 旧版 / CrossLink（MIT）、Pico Page（GPL-3.0）、if-ink OS、TreaderOS、Glint、XH View OS（Apache-2.0）、ThingsOS（Apache-2.0，epdiy 改动 LGPL-3.0）。**不可移植**：CPYOS（非商业自定许可）、kiikoread rc93 之后标注 `LicenseRef-Kiikoread-Personal-Study` 的文件。

## 8. 进度

### A 档（2026-12-07，已编译通过，未上真机）

| # | 状态 | 实现位置 |
|---|---|---|
| A1 按下即翻页 | ✅ 阅读正文左 30% / 右 30% 按下即翻页；同一次触摸的抬手、滑动、长按不再重复处理；插图、工具栏、确认框照旧 | `main/apps/app_book.c` `press_turn_dir()`、`gesture_event()` |
| A2 双向预渲染 | ✅ 两个预渲染槽按页号命中；翻页方向的相邻页与推屏并行画，反方向的在推屏结束并静候 400 ms 后再画 | `prep_task()`、`prep_one()`、`kick_prep()`、`paint_reading()` |
| A3 推屏时不画反方向页 | ✅ 由 `s_scanning` 标记控制 | `present()` |
| A4 电轨保持 | ✅ 8 s → 30 s；PMIC 关断改非阻塞**未做**（涉及上电时序，需真机验证） | `main/display.c` |
| A5 杂事后移 | 底包已有：进度每 8 页才写卡，页脚单独差分刷 | `turn_page()` |
| A6 翻页计时器 | ✅ 每次翻页记录：页、方向、是否按下触发、是否命中缓存、是否整屏、各段耗时；停翻 3 秒后追加写到 TF 卡 `/sdcard/arcana_turns.csv` | `flush_turn_log()` |

CSV 列：时间 ms、页、方向、按下触发、命中缓存、整屏、翻页逻辑、取页、绘制、扫描、等待预渲染（后 5 项单位 ms）。

真机验证时看：命中缓存列在前翻、后翻都应接近 1；按下触发的翻页「翻页逻辑 + 取页」应在 15 ms 内；「取页」若偶尔很大，说明撞上了反方向预渲染，需要调整 400 ms 的静候时间。
