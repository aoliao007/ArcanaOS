#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""把 sim_demo 输出的帧合成演示视频和截图。

中文：每帧套上一个简单的设备外框，帧之间模拟墨水屏刷新（整页 GC16 是黑白闪
一下，翻页 DU 带一点残影），输出 MP4、GIF 和单张 PNG 截图。

English: Wrap each sim_demo frame in a simple device bezel, simulate e-paper
transitions between frames (GC16 flashes black/white, DU page turns leave a
faint ghost), and write an MP4, a GIF and individual PNG screenshots.

用法 / Usage: py -3.12 tools/sim/make_demo.py <帧目录 / frames dir> <输出目录 / out dir>
"""
import re
import subprocess
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageOps

FPS = 20
SCREEN = (684, 1216)
PAD = 46


def bezel(screen: Image.Image) -> Image.Image:
    w, h = SCREEN[0] + PAD * 2, SCREEN[1] + PAD * 2 + 40
    out = Image.new("RGB", (w + 80, h + 80), (236, 232, 222))
    d = ImageDraw.Draw(out)
    d.rounded_rectangle((40, 40, 40 + w, 40 + h), radius=48, fill=(42, 44, 46))
    d.rounded_rectangle((46, 46, 34 + w, 34 + h), radius=44, outline=(90, 92, 96), width=2)
    # 纸感：轻微偏暖的墨水屏底色。/ Paper feel: a slightly warm panel white.
    tinted = ImageOps.colorize(screen.convert("L"), black=(28, 28, 30), white=(238, 236, 228))
    out.paste(tinted, (40 + PAD, 40 + PAD))
    return out


def parse(frames_dir: Path):
    items = []
    for p in sorted(frames_dir.glob("*.pgm")):
        m = re.match(r"(\d+)_(.+)_(\d+)\.pgm", p.name)
        if m:
            items.append((m.group(2), int(m.group(3)), Image.open(p).convert("L")))
    return items


def main():
    frames_dir, out_dir = Path(sys.argv[1]), Path(sys.argv[2])
    out_dir.mkdir(parents=True, exist_ok=True)
    seq_dir = out_dir / "_seq"
    seq_dir.mkdir(exist_ok=True)
    for old in seq_dir.glob("*.png"):
        old.unlink()
    items = parse(frames_dir)
    n = 0

    def emit(img, count=1):
        nonlocal n
        b = bezel(img)
        for _ in range(count):
            b.save(seq_dir / f"{n:05d}.png")
            n += 1

    prev = None
    for name, hold, img in items:
        if prev is not None:
            page_turn = name.startswith("read_p") and prev[0].startswith("read_p")
            press = name.endswith("_press")
            if page_turn:
                # DU 翻页：新页先出现，旧字留一点残影，随后消退。/ DU turn: new page with a fading ghost.
                for alpha in (0.22, 0.12, 0.05):
                    ghost = ImageChops.darker(img, prev[1].point(lambda v: 255 - int((255 - v) * alpha)))
                    emit(ghost)
            elif not press:
                # GC16 整页刷新：反相 → 全黑 → 全白 → 新画面。/ GC16: invert → black → white → new image.
                emit(ImageOps.invert(prev[1]), 2)
                emit(Image.new("L", SCREEN, 0), 2)
                emit(Image.new("L", SCREEN, 255), 2)
        emit(img, max(1, hold * FPS // 1000))
        img.save(out_dir / f"{name}.png")
        prev = (name, img)

    mp4 = out_dir / "ArcanaOS-演示.mp4"
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", str(FPS), "-i", str(seq_dir / "%05d.png"),
                    "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "20", "-vf", "scale=trunc(iw/2)*2:trunc(ih/2)*2", str(mp4)], check=True)
    gif = out_dir / "ArcanaOS-演示.gif"
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(mp4), "-vf",
                    "fps=10,scale=420:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=32[p];[b][p]paletteuse",
                    str(gif)], check=True)
    for p in seq_dir.glob("*.png"):
        p.unlink()
    seq_dir.rmdir()
    print(mp4)
    print(gif)


if __name__ == "__main__":
    main()
