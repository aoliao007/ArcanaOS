<div align="center">

# ArcanaOS · 秘典

**翻页快、不变砖、哪里的书都能读：一个为小纸 Read Pico 打造的开源阅读系统**

*A fast, brick-proof, open-sync reading OS for the MindReset Read Pico e-paper reader.*

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-2f4f3a?style=for-the-badge)](LICENSE)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.1-8a6d3b?style=for-the-badge)
![Target](https://img.shields.io/badge/target-ESP32--S3-8a6d3b?style=for-the-badge)
![Status](https://img.shields.io/badge/status-开发中-555?style=for-the-badge)

</div>

> ⚠️ **项目还在早期开发阶段，暂时没有可以安装的版本。** 想等第一个测试版，可以点右上角的 Watch → Custom → Releases 订阅更新。

## 这是什么

ArcanaOS（秘典）是 [小纸 Read Pico](https://dot.mindreset.tech/docs/read_0) 墨水屏阅读器上的第三方系统，以 [MindReset 官方演示固件](https://github.com/MindReset/read_pico_firmware) 为基础开发。

三个目标：

- **稳**：采用 A/B 双分区 OTA 升级，失败自动回滚，不会刷成砖；一次刷机后，以后都在线升级；大容量 TF 卡也不卡顿。
- **快**：提前排好下一页；翻页延迟实测并公开。
- **开放**：支持 WebDAV、OPDS（Calibre）、KOReader 进度同步，划线笔记导出为 Markdown，不绑定任何阅读平台。

视觉风格是"神秘树叶 · 古典魔法"：黑白木刻、藤蔓花饰、羽毛笔和星盘图标，专为 16 级灰度墨水屏设计。

完整规划见 [docs/ROADMAP.md](docs/ROADMAP.md)。

## 路线图

| 版本 | 内容 | 状态 |
|---|---|---|
| v0.1 | 双分区 OTA 加回滚、后台扫描书库、翻页预排版、电量百分比、安全模式、崩溃日志 | 🔨 进行中 |
| v0.2 | 网页一键刷机、缺字回退、全文搜索、横屏、联网 OTA | 计划中 |
| v0.3 | WebDAV、OPDS、KOReader 同步、笔记导出 | 计划中 |
| v1.0 | 词典、蓝牙翻页器、多语言界面、稳定版 | 计划中 |

## 从源码编译

需要 [ESP-IDF v6.1](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.1/esp32s3/get-started/index.html)。

```sh
git clone https://github.com/aoliao007/ArcanaOS.git
cd ArcanaOS
idf.py set-target esp32s3
idf.py build
idf.py -p <串口> flash monitor     # Windows 例：COM3；macOS 例：/dev/cu.usbmodem*
```

刷写会替换设备上的现有系统。硬件资料、引脚和驱动说明见官方底包的 README：[中文](docs/upstream/README.zh-CN.md) · [English](docs/upstream/README.en.md) · [日本語](docs/upstream/README.ja-JP.md)。

## 许可证

- ArcanaOS 整体以 **[GPL-3.0](LICENSE)** 发布。你可以自由使用、修改和分发；分发修改版时，必须同样以 GPL-3.0 公开源代码。
- 来自官方底包的文件保留原来的 Apache-2.0 许可（见文件头的 SPDX 标记和 [LICENSES/Apache-2.0.txt](LICENSES/Apache-2.0.txt)）。各第三方组件保留各自的许可证，详见 [NOTICE.md](NOTICE.md)。
- **"ArcanaOS""秘典"这两个名称和 Logo 不在开源许可范围内。** 发布修改版时，请换用其他名称。
- 开机画面、主题插画等美术素材另有说明，未经许可不得商用。

## 致谢

感谢 [深圳思维重置科技（MindReset）](https://dot.mindreset.tech) 开放 Read Pico 的硬件资料和演示固件，也感谢 epdiy、stb_truetype、ChillDuanSans 等开源项目的作者。

ArcanaOS 是社区项目，与 MindReset 没有隶属关系，不是官方固件。刷机前请确认你了解保修政策。
