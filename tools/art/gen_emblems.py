#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ArcanaOS 徽记三选一：A 叶脉 A 入法阵 / B 魔法书与法阵 / C 几何符印。

中文：全部用代码绘制（DESIGN-BRIEF.md 决策 1）。「光」的翻译：线稿层做高斯
模糊当光晕，叠在黑底上，再把清晰线稿压上去，最后按 16 级灰误差扩散量化——
墨水屏上看就是被照亮的线条和一圈细密的灰点光晕。符文是 ArcanaOS 自创的
线段字形，不取自任何现有作品。

English: Three emblem candidates, all drawn in code (DESIGN-BRIEF.md decision
1). Light is translated for e-paper: a blurred copy of the line art becomes a
halo on black, the crisp lines go on top, then everything is error-diffused to
16 grays. Runes are an original ArcanaOS line script, not taken from any work.
"""
import argparse
import math
import random
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

SS = 4  # 超采样 / supersampling


# ---- 基础 / Basics ----

class Pen:
    """以徽记中心为原点、单位半径为 1 的坐标系画线。/ Draw in a unit space centered on the emblem."""

    def __init__(self, size, simple=False, dark=False):
        self.size = size
        self.simple = simple
        self.dark = dark
        self.img = Image.new("L", (size * SS, size * SS), 0)
        self.d = ImageDraw.Draw(self.img)
        self.r = size * SS * 0.46

    def P(self, x, y):
        c = self.size * SS / 2
        return (c + x * self.r, c + y * self.r)

    def w(self, px):
        return max(1, int(px * self.size / 512 * SS))

    def line(self, pts, width=2, fill=255):
        self.d.line([self.P(*p) for p in pts], fill=fill, width=self.w(width), joint="curve")

    def circle(self, r, width=2, fill=255, cx=0, cy=0):
        x0, y0 = self.P(cx - r, cy - r)
        x1, y1 = self.P(cx + r, cy + r)
        self.d.ellipse((x0, y0, x1, y1), outline=fill, width=self.w(width))

    def disc(self, r, fill=255, cx=0, cy=0):
        x0, y0 = self.P(cx - r, cy - r)
        x1, y1 = self.P(cx + r, cy + r)
        self.d.ellipse((x0, y0, x1, y1), fill=fill)

    def poly(self, pts, fill=255, outline=None, width=2):
        self.d.polygon([self.P(*p) for p in pts], fill=fill, outline=outline, width=self.w(width) if outline is not None else 0)

    def arc(self, r, a0, a1, width=2, fill=255, cx=0, cy=0, n=64):
        pts = [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        self.line(pts, width, fill)


def bez(p0, p1, p2, p3, n=40):
    out = []
    for i in range(n + 1):
        t = i / n
        u = 1 - t
        out.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                    u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))
    return out


def star_pts(cx, cy, r_out, r_in, n=8, rot=-90):
    pts = []
    for i in range(n * 2):
        r = r_out if i % 2 == 0 else r_in
        a = math.radians(rot + i * 180 / n)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def leaf_pts(x, y, length, width, ang, n=24):
    a = math.radians(ang)
    dx, dy = math.cos(a), math.sin(a)
    nx, ny = -dy, dx
    pts = []
    for side in (1, -1):
        rng = range(n + 1) if side > 0 else range(n, -1, -1)
        for i in rng:
            t = i / n
            wv = math.sin(math.pi * t ** 0.85) * width / 2
            pts.append((x + dx * t * length + nx * wv * side, y + dy * t * length + ny * wv * side))
    return pts


# ---- ArcanaOS 自创符文 / Original ArcanaOS runes ----
# 每个字形是若干线段，坐标在 0..1 的格子里。/ Each glyph is a set of segments in a 0..1 cell.
RUNES = [
    [((0.5, 0), (0.5, 1)), ((0.5, 0.25), (0.15, 0.05)), ((0.5, 0.25), (0.85, 0.05))],
    [((0.3, 0), (0.3, 1)), ((0.3, 0.2), (0.75, 0.45)), ((0.75, 0.45), (0.3, 0.7))],
    [((0.5, 0), (0.5, 1)), ((0.15, 0.5), (0.85, 0.5)), ((0.15, 0.3), (0.15, 0.7))],
    [((0.2, 1), (0.5, 0)), ((0.5, 0), (0.8, 1)), ((0.35, 0.6), (0.65, 0.6))],
    [((0.5, 0), (0.5, 1)), ((0.5, 0.5), (0.85, 0.2)), ((0.5, 0.5), (0.15, 0.8))],
    [((0.25, 0), (0.25, 1)), ((0.75, 0), (0.75, 1)), ((0.25, 0.3), (0.75, 0.7))],
    [((0.5, 0), (0.85, 0.5)), ((0.85, 0.5), (0.5, 1)), ((0.5, 1), (0.15, 0.5)), ((0.15, 0.5), (0.5, 0))],
    [((0.5, 0), (0.5, 1)), ((0.15, 0.15), (0.85, 0.15)), ((0.25, 0.85), (0.75, 0.85))],
    [((0.3, 0), (0.3, 1)), ((0.3, 0.5), (0.8, 0)), ((0.3, 0.5), (0.8, 1))],
    [((0.5, 0), (0.5, 0.65)), ((0.2, 0.65), (0.8, 0.65)), ((0.5, 0.65), (0.5, 1))],
    [((0.2, 0.1), (0.8, 0.9)), ((0.8, 0.1), (0.2, 0.9)), ((0.5, 0), (0.5, 0.2))],
    [((0.5, 0), (0.5, 1)), ((0.5, 0.15), (0.85, 0.4)), ((0.5, 0.45), (0.85, 0.7))],
]


def rune_ring(pen, r, height, count, width=1.6, seed=7, fill=255):
    """沿圆周排一圈符文，字形底朝圆心。/ A ring of runes, glyph bottoms toward the center."""
    if pen.simple:
        return
    rnd = random.Random(seed)
    for i in range(count):
        g = RUNES[rnd.randrange(len(RUNES))]
        ang = -90 + i * 360 / count
        a = math.radians(ang)
        tx, ty = math.cos(a), math.sin(a)        # 径向 / radial
        nx, ny = -ty, tx                          # 切向 / tangential
        gw = height * 0.55
        for (u0, v0), (u1, v1) in g:
            def m(u, v):
                along = (u - 0.5) * gw
                rad = r + (0.5 - v) * height
                return (tx * rad + nx * along, ty * rad + ny * along)
            pen.line([m(u0, v0), m(u1, v1)], width, fill)


def tick_ring(pen, r, n, long_every=4, lo=0.025, hi=0.05, width=1.4, fill=255):
    if pen.simple:
        return
    for i in range(n):
        a = math.radians(i * 360 / n)
        l = hi if i % long_every == 0 else lo
        pen.line([((r - l) * math.cos(a), (r - l) * math.sin(a)), (r * math.cos(a), r * math.sin(a))], width, fill)


def sparkle(pen, cx, cy, r, fill=255):
    pen.poly(star_pts(cx, cy, r, r * 0.18, 4, -90), fill=fill)


def dust(pen, n, r_min, r_max, seed=3, fill=255, size=(0.004, 0.012)):
    rnd = random.Random(seed)
    for _ in range(n):
        a = rnd.uniform(0, math.tau)
        rr = rnd.uniform(r_min, r_max)
        pen.disc(rnd.uniform(*size), fill, rr * math.cos(a), rr * math.sin(a))


def rays(pen, n, r0, r1, width=1.0, seed=5, fill=255, spread=360, start=-90):
    rnd = random.Random(seed)
    for i in range(n):
        a = math.radians(start - spread / 2 + spread * i / n + rnd.uniform(-1, 1))
        rr1 = r1 * rnd.uniform(0.75, 1.0)
        pen.line([(r0 * math.cos(a), r0 * math.sin(a)), (rr1 * math.cos(a), rr1 * math.sin(a))], width * rnd.uniform(0.6, 1.2), fill)


def magic_circle(pen, outer=1.0, seed=11, fill=255, runes=True):
    """通用法阵外圈：双环 + 刻度 + 符文带 + 两个交错方形组成的八芒星。/ Shared outer circle."""
    pen.circle(outer, 3, fill)
    pen.circle(outer - 0.03, 1.2, fill)
    tick_ring(pen, outer - 0.035, 96, 8, fill=fill)
    if runes:
        pen.circle(outer - 0.17, 1.2, fill)
        rune_ring(pen, outer - 0.115, 0.075, 40, seed=seed, fill=fill)
    pen.circle(outer - 0.2, 2, fill)
    r = outer - 0.2
    if pen.simple:
        pen.circle(outer, 6, fill)
        return
    for rot in (0, 45):
        pts = [(r * math.cos(math.radians(rot + k * 90)), r * math.sin(math.radians(rot + k * 90))) for k in range(4)]
        pen.line(pts + [pts[0]], 1.6, fill)
    for k in range(8):
        a = math.radians(-90 + k * 45)
        pen.disc(0.022, fill, r * math.cos(a), r * math.sin(a))
        pen.circle(0.045, 1.2, fill, r * math.cos(a), r * math.sin(a))


# ---- 三个方案 / The three candidates ----

def emblem_a(pen, fill=255, bg=0):
    """A：叶脉 A 入法阵。/ Leaf-vein A inside a magic circle."""
    magic_circle(pen, 1.0, 11, fill)
    pen.circle(0.62, 1.2, fill)
    # 法阵内圈的小月相 / small moon phases on the inner ring
    for k, ph in enumerate(() if pen.simple else (0.25, 0.5, 0.75, 1.0)):
        a = math.radians(-90 + 45 + k * 90)
        cx, cy = 0.62 * math.cos(a), 0.62 * math.sin(a)
        pen.disc(0.05, fill, cx, cy)
        pen.disc(0.05 * 0.95, bg, cx + 0.1 * (1 - ph), cy)
    # 叶子 / the leaf
    stem = (0, 0.5)
    pen.poly(leaf_pts(stem[0], stem[1], 1.02, 0.66, -90), fill=fill)
    pen.line([stem, (-0.02, 0.6), (-0.06, 0.66)], 5, fill)
    apex, lf, rf = (0, -0.38), (-0.2, 0.36), (0.2, 0.36)
    pen.line(bez(apex, (-0.05, -0.15), (-0.15, 0.12), lf), 8, bg)
    pen.line(bez(apex, (0.05, -0.15), (0.15, 0.12), rf), 8, bg)
    pen.line(bez((-0.13, 0.1), (-0.04, 0.07), (0.04, 0.07), (0.13, 0.1)), 6, bg)
    pen.line([stem, (0, -0.38)], 2.2, bg)
    for k in range(0 if pen.simple else 7):
        y0 = -0.28 + k * 0.1
        span = 0.1 + 0.05 * math.sin(math.pi * (k + 1) / 8)
        for s in (-1, 1):
            pen.line(bez((s * 0.03, y0 + 0.02), (s * 0.08, y0), (s * (0.1 + span), y0 - 0.04), (s * (0.13 + span), y0 - 0.07), 12), 1.3, bg)
    sparkle(pen, 0, -0.62, 0.07, fill)


def emblem_b(pen, fill=255, bg=0):
    """B：打开的魔法书，书页上方浮着法阵，书缝向上放光。/ Open tome with a floating circle and light from the gutter."""
    # 浮空法阵（在上方，小一号）/ floating circle above
    cy = -0.36
    pen.circle(0.5, 2.4, fill, 0, cy)
    pen.circle(0.47, 1, fill, 0, cy)
    rune_ring(pen, 0.0, 0.0, 0)  # 占位，保持随机序列一致 / keeps the RNG sequence stable
    # 法阵符文（围绕偏移圆心）/ runes around the offset center
    rnd = random.Random(21)
    for i in range(0 if pen.simple else 28):
        g = RUNES[rnd.randrange(len(RUNES))]
        a = math.radians(-90 + i * 360 / 28)
        tx, ty = math.cos(a), math.sin(a)
        nx, ny = -ty, tx
        for (u0, v0), (u1, v1) in g:
            def m(u, v):
                along = (u - 0.5) * 0.035
                rad = 0.41 + (0.5 - v) * 0.06
                return (tx * rad + nx * along, cy + ty * rad + ny * along)
            pen.line([m(u0, v0), m(u1, v1)], 1.3, fill)
    pen.circle(0.34, 1.6, fill, 0, cy)
    pen.poly(star_pts(0, cy, 0.3, 0.12, 6, -90), fill=None, outline=fill, width=1.6)
    pen.poly(star_pts(0, cy, 0.3, 0.12, 6, -60), fill=None, outline=fill, width=1.0)
    pen.disc(0.06, fill, 0, cy)
    sparkle(pen, 0, cy, 0.16, fill)
    # 书缝光束 / light fan from the gutter
    for i in range(23):
        a = math.radians(-90 - 38 + 76 * i / 22)
        pen.line([(0, 0.34), (0.95 * math.cos(a), 0.34 + 0.95 * math.sin(a))], 0.9, fill)
    # 书 / the book
    for s in (-1, 1):
        top = bez((0, 0.34), (s * 0.25, 0.22), (s * 0.55, 0.24), (s * 0.86, 0.3))
        bot = bez((s * 0.86, 0.8), (s * 0.55, 0.74), (s * 0.25, 0.74), (0, 0.84))
        # 深色版里书页是被照亮的：浅色纸面、深色字行。/ In the dark version the pages are lit: light paper, dark lines.
        page, ink = (232, 70) if pen.dark else (bg, fill)
        pen.poly(top + bot, fill=page)
        pen.line(top, 3, fill)
        pen.line(bot, 3, fill)
        pen.line([(s * 0.86, 0.3), (s * 0.86, 0.8)], 3, fill)
        for k in range(1, 6):  # 书页文字行 / lines of text
            t = k / 6
            y0 = 0.34 + 0.48 * t
            pen.line(bez((s * 0.1, y0 - 0.03), (s * 0.3, y0 - 0.08), (s * 0.55, y0 - 0.07), (s * 0.74, y0 - 0.03), 16), 1.0, ink)
        for k in range(4):  # 书页厚度 / page edges
            off = 0.02 * (k + 1)
            pen.line(bez((s * 0.0, 0.84 + off), (s * 0.25, 0.75 + off), (s * 0.55, 0.75 + off), (s * (0.86 + off * 0.3), 0.81 + off)), 1.0, fill)
        # 书角花饰 / corner ornament
        pen.poly(leaf_pts(s * 0.86, 0.3, 0.16, 0.06, -90 - s * 40), fill=fill)
        pen.poly(leaf_pts(s * 0.86, 0.8, 0.16, 0.06, 90 + s * 40), fill=fill)
    pen.line([(0, 0.34), (0, 0.84)], 3, 70 if pen.dark else fill)
    # 书签丝带 / ribbon
    pen.line(bez((0.02, 0.84), (0.05, 0.95), (0.12, 0.98), (0.1, 1.08)), 4, fill)
    sparkle(pen, -0.6, -0.15, 0.05, fill)
    sparkle(pen, 0.66, -0.05, 0.04, fill)
    sparkle(pen, 0.5, -0.82, 0.035, fill)


def emblem_c(pen, fill=255, bg=0):
    """C：几何符印。A 由三角与月牙组成，藏在八芒星法阵里。/ Geometric sigil: an A of triangle and crescent inside an octagram circle."""
    magic_circle(pen, 1.0, 31, fill)
    r = 0.62
    pen.circle(r, 2, fill)
    pen.poly(star_pts(0, 0, r, r * 0.42, 8, -90), fill=None, outline=fill, width=1.6)
    pen.circle(r * 0.42, 1.2, fill)
    # A：尖三角 + 横梁 + 底下的月牙 / A: tall triangle, crossbar, crescent beneath
    pen.line([(-0.26, 0.3), (0, -0.46), (0.26, 0.3)], 6, fill)
    pen.line([(-0.15, 0.02), (0.15, 0.02)], 4, fill)
    pen.arc(0.2, 20, 160, 4, fill, 0, 0.18)
    pen.disc(0.04, fill, 0, -0.46)
    sparkle(pen, 0, -0.46, 0.1, fill)
    # 八个方位的小星 / small stars at the eight points
    for k in range(8):
        a = math.radians(-90 + k * 45)
        sparkle(pen, 0.88 * math.cos(a), 0.88 * math.sin(a), 0.03 if k % 2 else 0.045, fill)


# ---- 渲染 / Rendering ----

def quant16(img, dither=True):
    pal = Image.new("P", (1, 1))
    pal.putpalette(sum(([v * 17] * 3 for v in range(16)), []) + [0] * (240 * 3))
    return img.convert("RGB").quantize(palette=pal, dither=Image.FLOYDSTEINBERG if dither else Image.NONE).convert("L")


def render(fn, size, mode, simple=False):
    """mode: dark = 黑底发光；light = 白底黑线。/ dark: glowing on black; light: black on white."""
    pen = Pen(size, simple, mode == "dark")
    fn(pen, 255, 0)
    lines = pen.img
    # 镂空（实心图形里挖出的叶脉等）：用 bg=255 再画一遍，两者之差就是镂空区域。
    # Cut-outs (veins carved from solid shapes): redraw with bg=255; the difference is the cut mask.
    pen2 = Pen(size, simple, mode == "dark")
    fn(pen2, 255, 255)
    cuts = ImageChops.subtract(pen2.img, lines).filter(ImageFilter.MaxFilter(3))
    if mode == "dark":
        dust_pen = Pen(size)
        dust(dust_pen, 160, 0.2, 1.25, seed=9)
        rays(dust_pen, 90, 0.05, 1.3, 0.8, seed=4)
        # 只有纯亮线发光；纸面这类中间色不发光，否则字行会被光晕冲掉。
        # Only full-bright lines glow; mid-tone fills such as paper do not, or the halo washes out the text.
        glow_src = lines.point(lambda v: 255 if v >= 250 else 0)
        halo = glow_src.filter(ImageFilter.GaussianBlur(size * SS / 60)).point(lambda v: min(255, int(v * 1.6)))
        halo2 = glow_src.filter(ImageFilter.GaussianBlur(size * SS / 18)).point(lambda v: int(v * 0.9))
        core = Image.new("L", lines.size, 0)
        ImageDraw.Draw(core).ellipse((lines.width * 0.3, lines.height * 0.3, lines.width * 0.7, lines.height * 0.7), fill=110)
        core = core.filter(ImageFilter.GaussianBlur(size * SS / 8))
        dimrays = dust_pen.img.point(lambda v: int(v * 0.35))
        img = ImageChops.lighter(ImageChops.lighter(ImageChops.lighter(halo2, halo), core), dimrays)
        img = ImageChops.lighter(img, lines)
        img = ImageChops.subtract(img, cuts)  # 镂空保持全黑 / keep cut-outs black
        flat = lines.point(lambda v: 255 if 0 < v < 250 else 0)
        img = Image.composite(lines, img, flat)  # 纸面与墨线原样保留 / keep paper and ink as drawn
        small = img.resize((size, size), Image.LANCZOS)
        return quant16(small, dither=True)
    inv = ImageChops.invert(lines)
    return quant16(inv.resize((size, size), Image.LANCZOS), dither=False)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--fonts", required=True, help="含 NotoSerifSC.ttf、Cinzel.ttf / folder with NotoSerifSC.ttf, Cinzel.ttf")
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    cjk = lambda px, w=800: _font(Path(a.fonts) / "NotoSerifSC.ttf", px, w)
    lat = lambda px, w=700: _font(Path(a.fonts) / "Cinzel.ttf", px, w)

    cands = (("A", "叶脉 A 入法阵", emblem_a), ("B", "魔法书与浮空法阵", emblem_b), ("C", "几何符印", emblem_c))
    rows = []
    for key, name, fn in cands:
        dark = render(fn, 560, "dark")
        light = render(fn, 560, "light")
        smalls = [render(fn, s, "light", simple=s < 128) for s in (128, 64, 32)]
        dark.save(out / f"徽记{key}-深色发光.png")
        light.save(out / f"徽记{key}-浅底.png")
        rows.append((key, name, dark, light, smalls))

    # 对照板：每行一个方案 / board: one candidate per row
    rw, rh = 560 * 2 + 360 + 120, 560 + 120
    board = Image.new("L", (rw, rh * 3 + 140), 240)
    d = ImageDraw.Draw(board)
    d.text((40, 30), "ArcanaOS 徽记三选一（全部代码绘制 · 16 级灰）", font=cjk(52), fill=0)
    for i, (key, name, dark, light, smalls) in enumerate(rows):
        y = 140 + i * rh
        d.text((40, y + 10), f"{key} · {name}", font=cjk(40), fill=0)
        board.paste(dark, (40, y + 70))
        board.paste(light, (40 + 580, y + 70))
        x = 40 + 580 * 2
        d.text((x, y + 80), "小尺寸 / Small", font=cjk(26, 500), fill=60)
        yy = y + 130
        for s in smalls:
            board.paste(s, (x, yy))
            d.text((x + s.width + 16, yy + s.height // 2 - 14), f"{s.width}px", font=cjk(24, 400), fill=80)
            yy += s.height + 24
    board.save(out / "徽记对照板.png")

    # 在锁屏里的样子（深色全出血）/ how each looks on a full-bleed dark lock screen
    W, H = 684, 1216
    locks = []
    for key, name, fn in cands:
        scr = Image.new("L", (W, H), 0)
        em = render(fn, 600, "dark")
        # 圆形渐隐，避免光线在方框边缘被截断。/ Circular fade so rays do not stop at a square edge.
        fade = Image.radial_gradient("L").resize((600, 600)).point(lambda v: 255 if v < 150 else max(0, 255 - (v - 150) * 3))
        scr.paste(em, ((W - 600) // 2, 170), fade)
        dd = ImageDraw.Draw(scr)
        _ctext(dd, 830, "ARCANA OS", lat(54), 235, W, 10)
        _ctext(dd, 920, "秘典已合上", cjk(48), 225, W, 14)
        _ctext(dd, 1000, "按电源键，再次开启", cjk(28, 400), 170, W)
        locks.append(quant16(scr, dither=True))
        locks[-1].save(out / f"徽记{key}-锁屏示意.png")
    sheet = Image.new("L", (W * 3 + 80, H + 100), 240)
    for i, l in enumerate(locks):
        sheet.paste(l, (20 + i * (W + 20), 80))
        ImageDraw.Draw(sheet).text((20 + i * (W + 20), 16), f"{cands[i][0]} · {cands[i][1]}", font=cjk(40), fill=0)
    sheet.save(out / "徽记锁屏对照.png")
    print("ok")


def _font(path, px, w):
    f = ImageFont.truetype(str(path), px)
    try:
        f.set_variation_by_axes([w])
    except Exception:
        pass
    return f


def _ctext(d, y, s, font, fill, W, spacing=0):
    ws = [d.textlength(c, font=font) for c in s]
    tw = sum(ws) + spacing * (len(s) - 1)
    x = (W - tw) / 2
    for c, w_ in zip(s, ws):
        d.text((x, y), c, font=font, fill=fill)
        x += w_ + spacing


if __name__ == "__main__":
    main()
