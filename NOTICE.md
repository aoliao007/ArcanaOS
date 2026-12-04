# 版权与第三方说明 / Notices

## ArcanaOS

Copyright © 2026 aoliao007 及 ArcanaOS 贡献者。

ArcanaOS 整体按 GNU General Public License v3.0 发布，见 [LICENSE](LICENSE)。
"ArcanaOS""秘典"这两个名称和 Logo 不在许可范围内。

## 上游项目：Read Pico Demo Firmware

本项目基于 [MindReset/read_pico_firmware](https://github.com/MindReset/read_pico_firmware) 开发（导入时的上游提交为 `6a247cc`，2026-10-11），完整提交历史都保留在本仓库中。

- Copyright © Shenzhen MindReset Technology Co., Ltd.
- 许可证：Apache License 2.0，全文见 [LICENSES/Apache-2.0.txt](LICENSES/Apache-2.0.txt)
- 来自上游的源文件保留原有的 `SPDX-License-Identifier: Apache-2.0` 文件头。ArcanaOS 修改过的文件会在提交历史中注明。
- 上游 README（含硬件、引脚、驱动说明）原样保存在 [docs/upstream/](docs/upstream/)。

## 第三方组件

| 组件 | 用途 | 许可证 | 说明 |
|---|---|---|---|
| [epdiy](https://github.com/vroland/epdiy) | 墨水屏时序与渲染 | LGPL-3.0-or-later | 上游按本板 LCD 路径裁剪过，见 [components/epdiy/LICENSE](components/epdiy/LICENSE) |
| [stb_truetype](https://github.com/nothings/stb) | 字形光栅化 | 公共领域 / MIT | |
| [pwm_audio](https://github.com/espressif/esp-iot-solution) | 蜂鸣器 PWM 音频 | Apache-2.0 | [components/pwm_audio/LICENSE](components/pwm_audio/LICENSE) |
| e0470 面板波形表 | 墨水屏波形 | Apache-2.0 | [components/e0470_epaper_waveform/LICENSE](components/e0470_epaper_waveform/LICENSE) |
| [pypinyin](https://github.com/mozillazg/python-pinyin) 字表 | 离线拼音搜索 | MIT | [components/read_pico_search/LICENSE.pypinyin](components/read_pico_search/LICENSE.pypinyin) |
| [ChillDuanSans 寒蝉端黑体](https://github.com/Warren2060/ChillDuanSans) | 内置字体和 TF 卡字体 | SIL OFL-1.1 | 见 [sdcard/README.md](sdcard/README.md) |
| 图片解码器 | EPUB 插图 | 见各自说明 | 见 [main/book/vendor/README.md](main/book/vendor/README.md) |
| 其他芯片驱动（cst836u、sc7a20h、fca9555、sy7636a、read_pico、read_pico_pmu、continuous_du） | 板级驱动 | 见各组件目录下的 LICENSE | |

## 生成美术用的字体 / Fonts used to generate artwork

开机画面、锁屏和 Logo 由 [tools/art/gen_arcana_art.py](tools/art/gen_arcana_art.py) 用代码绘制，文字用以下 SIL OFL-1.1 字体渲染成位图（字体文件本身不随固件分发）：
The boot screen, lock screen and logo are drawn in code by tools/art/gen_arcana_art.py; their text is rendered with these SIL OFL-1.1 fonts (the font files are not shipped):

- [Cinzel](https://github.com/google/fonts/tree/main/ofl/cinzel) — Copyright 2012 Natanael Gama
- [Noto Serif SC](https://github.com/google/fonts/tree/main/ofl/notoserifsc) — Copyright 2017 Adobe / Google
