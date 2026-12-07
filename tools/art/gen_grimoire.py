#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""「秘典开启」主视觉：一本打开的魔法书，C 符印在书页上发光。

中文：书用一个简单的透视模型画出：封皮是平的，两侧书页从书脊向外拱起（正弦
曲面），符印经同一曲面投影，看起来像印在纸上并发着光。光的翻译沿用
gen_emblems：只有全亮线条发光，书页等中间色不发光；最后 16 级灰误差扩散。
全部代码绘制，没有外部图片。

English: Hero art for "the tome opens": an open grimoire with the C sigil glowing
on its pages. A simple perspective model: a flat cover, pages that arch up from
the spine (a sine surface), and the sigil projected through the same surface so
it reads as printed on the paper and glowing. Light follows gen_emblems: only
full-bright lines glow, mid tones such as paper do not; 16-gray error diffusion
at the end. Entirely code-drawn, no external images.
"""
import argparse
import math
import random
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

import gen_emblems as E

W, H = 684, 1216
SS = 3

# 灰度约定 / tone conventions
GLOW = 255      # 发光线 / glowing line
COVER = 22      # 封皮 / cover
COVER_EDGE = 200
PAGE = 92       # 书页（暗处的纸）/ paper in shadow
PAGE_INK = 150  # 书页上的印刷花框 / printed frames on the page
EDGE = 175      # 页块纸边 / page-block edges


class Canvas:
    """整屏画布，坐标单位为屏幕像素（逻辑 684×1216）。/ Full-screen canvas in logical pixels."""

    def __init__(self):
        self.img = Image.new("L", (W * SS, H * SS), 0)
        self.d = ImageDraw.Draw(self.img)

    def line(self, pts, width, fill):
        self.d.line([(x * SS, y * SS) for x, y in pts], fill=fill, width=max(1, int(width * SS)), joint="curve")

    def poly(self, pts, fill, outline=None, width=1):
        self.d.polygon([(x * SS, y * SS) for x, y in pts], fill=fill, outline=outline, width=max(1, int(width * SS)) if outline is not None else 0)

    def disc(self, cx, cy, r, fill):
        self.d.ellipse(((cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS), fill=fill)


class Tee:
    """同时画主画布和金属掩膜：灰度 ≥100 的笔画算金属，暗色笔画（镂空）在掩膜里挖空。
    Draws to the main canvas and the metal mask: strokes ≥100 are metal; dark strokes (piercings) cut the mask."""

    def __init__(self, cv, mask):
        self.cv, self.mask = cv, mask

    @staticmethod
    def m(fill):
        return 255 if fill is not None and fill >= 100 else 0

    def line(self, pts, width, fill):
        self.cv.line(pts, width, fill)
        self.mask.line(pts, width, self.m(fill))

    def poly(self, pts, fill, outline=None, width=1):
        self.cv.poly(pts, fill, outline, width)
        self.mask.poly(pts, self.m(fill), None if outline is None else self.m(outline), width)

    def disc(self, cx, cy, r, fill):
        self.cv.disc(cx, cy, r, fill)
        self.mask.disc(cx, cy, r, self.m(fill))


# ---- 书的透视模型 / Perspective book model ----

class Book:
    def __init__(self, cx=342, top=530, height=330, half_top=196, half_bottom=268, arch=64):
        # 上窄下宽表示从斜上方俯视。/ Narrow top, wide bottom: seen from above and in front.
        self.cx, self.top, self.h = cx, top, height
        self.ht, self.hb, self.arch = half_top, half_bottom, arch

    def page(self, u, v):
        """书页曲面：u∈[-1,1] 横向（0 为书脊），v∈[0,1] 纵向。/ Page surface: u across (0 = spine), v down."""
        half = self.ht + (self.hb - self.ht) * v
        lift = self.arch * abs(math.sin(math.pi * min(1.0, abs(u)))) ** 0.75 * (1 - 0.2 * v)
        return (self.cx + u * half, self.top + v * self.h - lift)

    def flat(self, u, v, drop=0.0):
        half = self.ht + (self.hb - self.ht) * v
        return (self.cx + u * half, self.top + v * self.h + drop)


def page_outline(book, side, n=40):
    top = [book.page(side * i / n, 0) for i in range(n + 1)]
    outer = [book.page(side, i / n) for i in range(1, n + 1)]
    bottom = [book.page(side * (n - i) / n, 1) for i in range(1, n + 1)]
    return top + outer + bottom


def flat_rect(book, u, v0, v1, n=30):
    pts = [book.flat(-u + 2 * u * i / n, v0) for i in range(n)]
    pts += [book.flat(u, v0 + (v1 - v0) * i / n) for i in range(n)]
    pts += [book.flat(u - 2 * u * i / n, v1) for i in range(n)]
    pts += [book.flat(-u, v1 - (v1 - v0) * i / n) for i in range(n)]
    return pts + [pts[0]]


def resample(path, step):
    """沿折线每隔 step 像素取点，返回 (x, y, 切线角)。/ Points every step px along a polyline, with tangent angle."""
    out, carry = [], 0.0
    for (x0, y0), (x1, y1) in zip(path, path[1:]):
        L = math.hypot(x1 - x0, y1 - y0)
        if L == 0:
            continue
        ang = math.degrees(math.atan2(y1 - y0, x1 - x0))
        d = step - carry
        while d <= L:
            t = d / L
            out.append((x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, ang))
            d += step
        carry = L - (d - step)
    return out


def band_unit(cv, x, y, ang, s, fill):
    """纹带单元：菱形 + 两侧顺向小叶。/ Band unit: a lozenge with a leaf on each side."""
    a = math.radians(ang)
    dx, dy, nx, ny = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
    cv.poly([(x + dx * s * 0.5, y + dy * s * 0.5), (x + nx * s * 0.28, y + ny * s * 0.28),
             (x - dx * s * 0.5, y - dy * s * 0.5), (x - nx * s * 0.28, y - ny * s * 0.28)], fill)
    cv.poly(E.leaf_pts(x + dx * s * 0.55, y + dy * s * 0.55, s * 0.9, s * 0.32, ang - 25), fill)
    cv.poly(E.leaf_pts(x - dx * s * 0.55, y - dy * s * 0.55, s * 0.9, s * 0.32, ang + 180 + 25), fill)


def curl(cx_, cy_, r0, turns, start, direction=1, n=80, squash=1.0):
    pts = []
    for i in range(n):
        t = i / (n - 1)
        a = math.radians(start + direction * t * 360 * turns)
        r = r0 * (1 - 0.82 * t)
        pts.append((cx_ + r * math.cos(a), cy_ + r * math.sin(a) * squash))
    return pts


def draw_cover(cv, book):
    """厚封皮：书壳厚度、连续纹带、金属护角、扣环宝石。/ Thick cover: board depth, ornament band, metal corners, clasp gem."""
    U, V0, V1, DROP = 1.17, -0.24, 1.16, 40
    face = flat_rect(book, U, V0, V1)
    # 书壳厚度：下沿和两侧露出的板边。/ Board depth on the bottom and sides.
    side_l = [book.flat(-U, V0), book.flat(-U, V1), book.flat(-U, V1, DROP), book.flat(-U, V0, DROP * 0.25)]
    side_r = [book.flat(U, V0), book.flat(U, V1), book.flat(U, V1, DROP), book.flat(U, V0, DROP * 0.25)]
    front = [book.flat(-U, V1), book.flat(U, V1), book.flat(U, V1, DROP), book.flat(-U, V1, DROP)]
    for poly in (side_l, side_r, front):
        cv.poly(poly, COVER + 14)
    for k in range(1, 4):
        cv.line([book.flat(-U, V1, DROP * k / 4), book.flat(U, V1, DROP * k / 4)], 1, COVER_EDGE - 90)
    cv.line([book.flat(-U, V1, DROP), book.flat(U, V1, DROP)], 2.4, COVER_EDGE)
    cv.poly(face[:-1], COVER)
    cv.line(face, 3.2, COVER_EDGE)
    # 连续纹带：两条边线之间排满纹样单元。/ Ornament band: units packed between two rules.
    cv.line(flat_rect(book, U - 0.035, V0 + 0.022, V1 - 0.022), 1.2, COVER_EDGE)
    cv.line(flat_rect(book, U - 0.105, V0 + 0.07, V1 - 0.07), 1.2, COVER_EDGE)
    for x, y, ang in resample(flat_rect(book, U - 0.07, V0 + 0.046, V1 - 0.046), 22):
        band_unit(cv, x, y, ang, 12, COVER_EDGE - 30)
    # 金属护角：护角片 + 镂空卷须 + 宝石钉。/ Metal corner plates with pierced curls and a stud.
    for su, sv in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
        ox, oy = book.flat(su * U, V0 if sv < 0 else V1)
        L = 96
        plate = [(ox, oy), (ox - su * L, oy), (ox - su * L * 0.72, oy - sv * L * 0.28),
                 (ox - su * L * 0.4, oy - sv * L * 0.4), (ox - su * L * 0.28, oy - sv * L * 0.72), (ox, oy - sv * L)]
        cv.poly(plate, 118)
        cv.line(plate + [plate[0]], 2.4, COVER_EDGE)
        cv.line(curl(ox - su * 38, oy - sv * 38, 22, 1.4, 45 if su * sv > 0 else 135, 1 if su * sv > 0 else -1), 2.2, COVER)
        cv.line(curl(ox - su * 64, oy - sv * 14, 11, 1.2, 0, su), 1.8, COVER)
        cv.line(curl(ox - su * 14, oy - sv * 64, 11, 1.2, 90, -su), 1.8, COVER)
        cv.disc(ox - su * 16, oy - sv * 16, 8, COVER_EDGE)
        cv.disc(ox - su * 16, oy - sv * 16, 4, GLOW)
    # 扣环与宝石 / clasp and gem
    gx, gy = book.flat(0, V1, DROP * 0.55)
    cv.poly([(gx - 52, gy - 26), (gx + 52, gy - 26), (gx + 34, gy + 34), (gx - 34, gy + 34)], 110, COVER_EDGE, 2.4)
    cv.line(curl(gx - 30, gy + 2, 14, 1.2, 0, 1), 1.8, COVER)
    cv.line(curl(gx + 30, gy + 2, 14, 1.2, 180, -1), 1.8, COVER)
    cv.poly([(gx, gy - 20), (gx + 18, gy + 4), (gx, gy + 28), (gx - 18, gy + 4)], GLOW)


def page_path(book, side, pts_uv):
    return [book.page(side * u, v) for u, v in pts_uv]


def page_scroll(book, cv, side, u0, v0, size, flip_u=1, flip_v=1, fill=PAGE_INK, width=1.3):
    """书页上的一组卷草：S 形主茎 + 两端回卷 + 几片叶。/ A page arabesque: an S stem, end curls and leaves."""
    su, sv = size, size * 0.75
    stem = E.bez((u0, v0), (u0 + flip_u * su * 0.6, v0 - flip_v * sv * 0.2),
                 (u0 + flip_u * su * 0.2, v0 - flip_v * sv * 0.9), (u0 + flip_u * su * 0.9, v0 - flip_v * sv), 30)
    end = stem[-1]
    c = curl(end[0] + flip_u * su * 0.12, end[1] + flip_v * sv * 0.1, su * 0.14, 1.3, 180 if flip_u > 0 else 0, flip_u * flip_v, 40, 0.75)
    cv.line(page_path(book, side, stem + c), width, fill)
    c2 = curl(u0 - flip_u * su * 0.12, v0 + flip_v * sv * 0.05, su * 0.11, 1.2, 0 if flip_u > 0 else 180, -flip_u * flip_v, 40, 0.75)
    cv.line(page_path(book, side, [(u0, v0)] + c2), width, fill)
    for t, ang in ((0.35, -50), (0.6, 30), (0.8, -20)):
        i = int(t * (len(stem) - 1))
        x, y = book.page(side * stem[i][0], stem[i][1])
        cv.poly(E.leaf_pts(x, y, 15, 6, (-90 + ang) * flip_v), fill)


def _frame(inset):
    u_in, u_out, v_in, v_out = 0.07 + inset * 0.3, 0.93 - inset * 0.3, inset, 1 - inset
    r = [(u_in + (u_out - u_in) * i / 30, v_in) for i in range(31)]
    r += [(u_out, v_in + (v_out - v_in) * i / 30) for i in range(1, 31)]
    r += [(u_out - (u_out - u_in) * i / 30, v_out) for i in range(1, 31)]
    r += [(u_in, v_out - (v_out - v_in) * i / 30) for i in range(1, 31)]
    return r


def draw_pages(cv, book):
    """页块厚度 + 两页曲面 + 满版卷草花框 + 书签丝带。/ Page block, curved pages, full-page arabesques, ribbons."""
    for side in (-1, 1):
        for k in range(10, 0, -1):
            dy = k * 2.6
            edge = [book.page(side * i / 40, 1) for i in range(41)]
            edge = [(x + side * k * 0.5, y + dy) for x, y in edge]
            outer = [(book.page(side, i / 20)[0] + side * k * 1.4, book.page(side, i / 20)[1] + dy * (i / 20)) for i in range(21)]
            cv.line(outer + edge[::-1], 1.0 if k > 1 else 1.6, EDGE - k * 8)
        cv.poly(page_outline(book, side), PAGE)
        cv.line(page_outline(book, side) + [book.page(0, 0)], 2.2, COVER_EDGE)
        cv.line(page_path(book, side, _frame(0.06)), 1.8, PAGE_INK)
        cv.line(page_path(book, side, _frame(0.105)), 1.0, PAGE_INK)
        for x, y, ang in resample(page_path(book, side, _frame(0.083)), 13):
            cv.poly([(x + 3, y), (x, y + 2.2), (x - 3, y), (x, y - 2.2)], PAGE_INK)
        for (uu, vv, fu, fv) in ((0.15, 0.2, 1, -1), (0.85, 0.2, -1, -1), (0.15, 0.8, 1, 1), (0.85, 0.8, -1, 1)):
            page_scroll(book, cv, side, uu, vv, 0.2, fu, fv)
        page_scroll(book, cv, side, 0.5, 0.86, 0.3, -1, 1, width=1.6)
        page_scroll(book, cv, side, 0.5, 0.86, 0.3, 1, 1, width=1.6)
        x, y = book.page(side * 0.5, 0.86)
        cv.poly(E.star_pts(x, y, 9, 3.5, 6, -90), PAGE_INK)
        for k in range(6):
            x, y = book.page(side * 0.04, 0.15 + k * 0.14)
            cv.poly(E.star_pts(x, y, 4, 1.6, 4, -90), PAGE_INK)
    cv.line([book.page(0, 0), book.page(0, 1)], 3, COVER)
    # 两根书签丝带，从书页底部垂过封皮。/ Two ribbons hanging from the pages over the cover.
    for sx_, wav, val in ((-0.08, 1, 70), (0.05, -1, 110)):
        x0, y0 = book.page(sx_, 1)
        pts = E.bez((x0, y0), (x0 + wav * 10, y0 + 50), (x0 - wav * 16, y0 + 90), (x0 + wav * 6, y0 + 140), 30)
        left = [(x - 7, y) for x, y in pts]
        right = [(x + 7, y) for x, y in pts]
        tail = [(pts[-1][0] + 7, pts[-1][1]), (pts[-1][0], pts[-1][1] - 10), (pts[-1][0] - 7, pts[-1][1])]
        cv.poly(left + tail + right[::-1], val)
        cv.line(left, 1.2, COVER_EDGE)
        cv.line(right, 1.2, COVER_EDGE)


class ProjPen:
    """把符印的单位坐标投影到书页曲面上，接口与 gen_emblems.Pen 相同。
    Projects the sigil's unit coordinates onto the page surface; same API as gen_emblems.Pen."""

    def __init__(self, cv, center, radius, squash=0.86):
        self.cv = cv
        self.cx, self.cy = center
        self.r, self.squash = radius, squash
        self.simple, self.dark = False, True

    def P(self, x, y):
        # 正对观者，纵向略压扁表示微微后仰。/ Facing the viewer, slightly squashed to suggest a backward tilt.
        return (self.cx + x * self.r, self.cy + y * self.r * self.squash)

    def line(self, pts, width=2, fill=255):
        dense = []
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            n = max(1, int(math.hypot(x1 - x0, y1 - y0) * 4))
            dense += [(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n) for i in range(n)]
        dense.append(pts[-1])
        self.cv.line([self.P(*p) for p in dense], width * 0.75, fill)

    def circle(self, r, width=2, fill=255, cx=0, cy=0):
        pts = [(cx + r * math.cos(math.tau * i / 120), cy + r * math.sin(math.tau * i / 120)) for i in range(121)]
        self.line(pts, width, fill)

    def arc(self, r, a0, a1, width=2, fill=255, cx=0, cy=0, n=64):
        pts = [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        self.line(pts, width, fill)

    def disc(self, r, fill=255, cx=0, cy=0):
        pts = [(cx + r * math.cos(math.tau * i / 24), cy + r * math.sin(math.tau * i / 24)) for i in range(24)]
        self.cv.poly([self.P(*p) for p in pts], fill)

    def poly(self, pts, fill=255, outline=None, width=2):
        if fill is not None:
            self.cv.poly([self.P(*p) for p in pts], fill)
        if outline is not None:
            self.line(list(pts) + [pts[0]], width, outline)

    def w(self, px):
        return px


def ribbon(cv, pts, width, fill=GLOW):
    """两头尖的光带。/ Tapered ribbon of light."""
    left, right = [], []
    for i in range(len(pts)):
        x0, y0 = pts[max(0, i - 1)]
        x1, y1 = pts[min(len(pts) - 1, i + 1)]
        dx, dy = x1 - x0, y1 - y0
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L, dx / L
        t = i / (len(pts) - 1)
        w = width * math.sin(math.pi * t) ** 0.8
        left.append((pts[i][0] + nx * w, pts[i][1] + ny * w))
        right.append((pts[i][0] - nx * w * 0.3, pts[i][1] - ny * w * 0.3))
    cv.poly(left + right[::-1], fill)


def sparks(cv, n, box, seed=1):
    rnd = random.Random(seed)
    x0, y0, x1, y1 = box
    for _ in range(n):
        x, y = rnd.uniform(x0, x1), rnd.uniform(y0, y1)
        r = rnd.choice((1.2, 1.6, 2.2, 2.2, 3.0))
        if rnd.random() < 0.12:
            cv.poly(E.star_pts(x, y, r * 4, r * 0.8, 4, -90), GLOW)
        else:
            cv.disc(x, y, r, GLOW)


def compose(seed=7):
    """返回线稿层（未发光）。/ Returns the line-art layer before glow."""
    book = Book()
    back = Canvas()
    # 身后的光束与光带 / rays and a ribbon behind the book
    rnd = random.Random(seed)
    cx, cy = book.page(0, 0.45)
    for i in range(70):
        a = math.radians(-90 - 75 + 150 * i / 69 + rnd.uniform(-0.8, 0.8))
        r1 = rnd.uniform(330, 560)
        back.line([(cx, cy), (cx + r1 * math.cos(a), cy + r1 * math.sin(a))], rnd.uniform(0.6, 1.3), 120)
    ribbon(back, E.bez((70, 860), (-30, 520), (300, 260), (640, 400), 60), 6)
    ribbon(back, E.bez((90, 870), (0, 540), (310, 290), (650, 430), 60), 2)
    cv = back
    metal = Canvas()
    draw_cover(Tee(cv, metal), book)
    draw_pages(cv, book)
    pages = Canvas()
    for side in (-1, 1):
        pages.poly(page_outline(book, side), 255)
    sx, sy = book.page(0, 0.34)
    pen = ProjPen(cv, (sx, sy - 66), 160)
    # 符印下方先铺一层深色圆底，让发光线条压在书页上也看得清。
    # A dark disc under the sigil keeps the glowing lines readable over the pages.
    pen.disc(1.02, 30)
    E.emblem_c(pen, GLOW, PAGE)
    # 书前方的光带与火星 / ribbons and sparks in front
    for k, (p0, p1, p2, p3, wd) in enumerate((
        ((650, 1000), (770, 780), (640, 560), (500, 420), 5.5),
        ((636, 990), (745, 790), (630, 590), (520, 450), 2.2),
        ((30, 700), (-20, 500), (120, 330), (260, 300), 4.5),
        ((48, 720), (0, 520), (140, 360), (270, 330), 1.8),
        ((120, 980), (40, 880), (30, 760), (90, 680), 3.0),
    )):
        ribbon(cv, E.bez(p0, p1, p2, p3, 60), wd)
    sparks(cv, 150, (40, 200, 644, 1000), seed)
    book.light_src = (sx, sy - 66)
    return book, cv.img, metal.img, pages.img


def relief(lines, metal, pages, book):
    """光影：金属按高度图受符印光照出高光与阴影；书页按曲面明暗，书脊处落入阴影。
    Shading: metal is lit from the sigil through a height map (highlights and shadows);
    pages darken with curvature and fall into shadow at the gutter."""
    a = np.asarray(lines, dtype=np.float32)
    hh, ww = a.shape
    ys, xs = np.mgrid[0:hh, 0:ww].astype(np.float32)
    lx, ly = book.light_src[0] * SS, book.light_src[1] * SS
    # 金属：模糊掩膜当高度，梯度点乘指向光源的方向。/ Metal: blurred mask as height, gradient dot light direction.
    m = np.asarray(metal, dtype=np.float32) / 255.0
    hgt = np.asarray(metal.filter(ImageFilter.GaussianBlur(2.2 * SS)), dtype=np.float32) / 255.0
    gy, gx = np.gradient(hgt)
    dx, dy = lx - xs, ly - ys
    dist = np.sqrt(dx * dx + dy * dy) + 1e-3
    lit = -(gx * dx + gy * dy) / dist
    lit = lit / (np.percentile(np.abs(lit[m > 0.5]), 96) + 1e-6)
    att = np.clip(1.25 - dist / (700 * SS), 0.35, 1.0)
    metal_v = np.clip(118 + lit * 120 * att + (att - 0.6) * 60, 18, 245)
    metal_v = np.where(lit * att > 0.78, 255, metal_v)  # 高光闪点会发光 / specular glints will glow
    a = np.where((m > 0.5) & (a < 250), metal_v, a)  # 宝石等发光部件保持原样 / keep glowing parts such as the gem
    # 书页：拱顶亮、书脊与外缘暗。/ Pages: bright on the arch, dark at the gutter and outer edge.
    pm = np.asarray(pages, dtype=np.float32) / 255.0
    v = np.clip((ys / SS - book.top) / book.h, 0, 1)
    half = book.ht + (book.hb - book.ht) * v
    u = (xs / SS - book.cx) / half
    shade = 0.42 + 0.58 * np.abs(np.sin(np.pi * np.clip(np.abs(u), 0, 1))) ** 0.55
    shade *= 1 - 0.55 * np.exp(-(u / 0.045) ** 2)
    a = np.where((pm > 0.5) & (a < 250), a * shade + 18 * (1 - shade), a)
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "L")


def light(lines, book):
    """把线稿变成「发光」的 16 级灰画面。/ Turn line art into a glowing 16-gray image."""
    glow_src = lines.point(lambda v: 255 if v >= 250 else 0)
    halo = glow_src.filter(ImageFilter.GaussianBlur(5 * SS)).point(lambda v: min(255, int(v * 1.7)))
    halo2 = glow_src.filter(ImageFilter.GaussianBlur(26 * SS)).point(lambda v: min(255, int(v * 1.6)))
    # 书页中央被符印照亮的光池 / light pool on the pages under the sigil
    pool = Image.new("L", lines.size, 0)
    cx, cy = book.page(0, 0.48)
    ImageDraw.Draw(pool).ellipse(((cx - 250) * SS, (cy - 190) * SS, (cx + 250) * SS, (cy + 170) * SS), fill=200)
    pool = pool.filter(ImageFilter.GaussianBlur(60 * SS))
    img = ImageChops.lighter(lines, ImageChops.lighter(halo, halo2))
    img = ImageChops.add(img, pool.point(lambda v: int(v * 0.6)))
    img = ImageChops.lighter(img, glow_src)
    # 四周压暗，反衬中心的光。/ Darken the surroundings so the center reads brighter.
    vig = Image.new("L", lines.size, 0)
    ImageDraw.Draw(vig).ellipse((-0.15 * W * SS, 0.12 * H * SS, 1.15 * W * SS, 0.95 * H * SS), fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(90 * SS))
    img = ImageChops.multiply(img, vig.point(lambda v: 90 + int(v * 165 / 255)))
    return E.quant16(img.resize((W, H), Image.LANCZOS), dither=True)


def screen(kind, fonts):
    book, lines, metal, pages = compose()
    img = light(relief(lines, metal, pages, book), book)
    d = ImageDraw.Draw(img)
    cjk = lambda px, w=800: E._font(Path(fonts) / "NotoSerifSC.ttf", px, w)
    lat = lambda px, w=700: E._font(Path(fonts) / "Cinzel.ttf", px, w)
    E._ctext(d, 96, "ARCANA OS", lat(56), 240, W, 12)
    if kind == "lock":
        E._ctext(d, 1052, "秘典已合上", cjk(48), 235, W, 16)
        E._ctext(d, 1128, "按电源键，再次开启", cjk(28, 400), 175, W)
    else:
        E._ctext(d, 1052, "秘 典", cjk(64), 240, W, 30)
        E._ctext(d, 1140, "正在开启秘典……", cjk(28, 400), 175, W)
    return E.quant16(img, dither=False)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", required=True)
    ap.add_argument("--fonts", required=True)
    ap.add_argument("--firmware", action="store_true", help="同时写入固件的开机/锁屏位图 / also write the firmware boot/lock bitmaps")
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    lock, boot = screen("lock", a.fonts), screen("boot", a.fonts)
    lock.save(out / "秘典开启-锁屏.png")
    boot.save(out / "秘典开启-开机.png")
    if a.firmware:
        import gen_arcana_art as A
        assets = Path(__file__).resolve().parents[2] / "main" / "assets"
        (assets / "lock_4bpp.bin").write_bytes(A.to_4bpp(lock))
        (assets / "loading_4bpp.bin").write_bytes(A.to_4bpp(boot))
    print("ok")


if __name__ == "__main__":
    main()
