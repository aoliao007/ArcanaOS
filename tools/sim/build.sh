#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# 中文：编译 ArcanaOS 电脑端模拟器。需要主机 gcc（Windows 上用 w64devkit）。
# English: Build the ArcanaOS PC simulator. Needs a host gcc (w64devkit on Windows).
# 用法 / Usage: tools/sim/build.sh <入口.c / entry.c> <输出.exe / out>
set -euo pipefail
cd "$(dirname "$0")/../.."
ENTRY=${1:-tools/sim/sim_smoke.c}
OUT=${2:-build/sim/smoke.exe}
mkdir -p build/sim
E=components/epdiy
INC="-Itools/sim/stubs -I$E/src -I$E/include -Imain -Imain/app -Imain/ui -Imain/font -Imain/arcana"
gcc -c tools/sim/builtin_font.S -o build/sim/builtin_font.o
gcc -std=gnu11 -O1 -w -include tools/sim/stubs/sim_compat.h $INC \
    "$ENTRY" tools/sim/sim_core.c tools/sim/epd_sim_draw.c build/sim/builtin_font.o \
    main/ui/ui_kit.c main/ui/datamatrix.c main/font/ttf_font.c \
    main/arcana/arcana_ui.c main/arcana/arcana_ornament.c main/arcana/arcana_titles.c \
    ${SIM_EXTRA_SRCS:-} -lm -o "$OUT"
