#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# 中文：一条命令生成 ArcanaOS 演示截图和视频。/ English: One command for ArcanaOS demo screenshots and video.
# 用法 / Usage: tools/sim/demo.sh [输出目录 / out dir]
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-build/sim/demo}
SIM_EXTRA_SRCS="main/arcana/arcana_ui.c main/arcana/arcana_home_view.c main/arcana/arcana_reader_view.c main/ui/ui_menu.c tools/sim/sim_registry.c" \
    tools/sim/build.sh tools/sim/sim_demo.c build/sim/demo.exe
rm -rf build/sim/frames && mkdir -p build/sim/frames
build/sim/demo.exe build/sim/frames sdcard/fonts/ChillDuanSansVF.ttf main/assets/loading_4bpp.bin main/assets/lock_4bpp.bin
"${PYTHON:-python3}" tools/sim/make_demo.py build/sim/frames "$OUT"
