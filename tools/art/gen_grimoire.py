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


# ---- 书的透视模型 / Perspective book model ----

class Book:
    def __init__(self, cx=342, top=600, height=300, half_top=262, half_bottom=300, arch=64):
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


def draw_cover(cv, book):
    """封皮与书壳厚度，四角金属花饰，底部扣环宝石。/ Cover, its thickness, corner filigree, clasp gem."""
    u0, u1, v0, v1 = 1.13, 1.13, -0.10, 1.14
    face = [book.flat(-u0, v0), book.flat(u0, v0), book.flat(u1, v1), book.flat(-u1, v1)]
    thick = [book.flat(-u1, v1), book.flat(u1, v1), book.flat(u1, v1, 26), book.flat(-u1, v1, 26)]
    cv.poly(thick, COVER + 10)
    cv.poly(face, COVER)
    cv.line(face + [face[0]], 3, COVER_EDGE)
    cv.line([book.flat(-u1, v1, 26), book.flat(u1, v1, 26)], 2, COVER_EDGE)
    inner = [book.flat(-1.08, -0.06), book.flat(1.08, -0.06), book.flat(1.08, 1.10), book.flat(-1.08, 1.10)]
    cv.line(inner + [inner[0]], 1.2, COVER_EDGE - 60)
    # 四角花饰：卷须 + 叶 + 尖饰 / corner filigree: curls, leaves, finials
    for su, sv in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
        cu, cvv = su * 1.10, (v0 + 0.03) if sv < 0 else (v1 - 0.03)
        ox, oy = book.flat(cu, cvv)
        for horiz in (True, False):
            pts = []
            for i in range(60):
                t = i / 59
                a = t * 5.0
                r = 34 * (1 - t) + 4
                du = -su * (t * 70 + r * 0.35 * math.cos(a)) if horiz else -su * r * 0.35 * math.sin(a)
                dv = -sv * r * 0.35 * math.sin(a) if horiz else -sv * (t * 56 + r * 0.35 * math.cos(a))
                pts.append((ox + du, oy + dv))
            cv.line(pts, 2.2, COVER_EDGE)
        cv.poly(E.star_pts(ox, oy, 13, 5, 4, -90 + 45), COVER_EDGE)
        cv.disc(ox, oy, 4, COVER)
        base = {(-1, -1): 45, (1, -1): 135, (-1, 1): -45, (1, 1): -135}[(su, sv)]
        cv.poly(E.leaf_pts(ox, oy, 30, 11, base), COVER_EDGE)
    # 扣环与宝石 / clasp and gem
    gx, gy = book.flat(0, v1, 14)
    cv.poly([(gx - 34, gy - 10), (gx + 34, gy - 10), (gx + 22, gy + 30), (gx - 22, gy + 30)], COVER + 20, COVER_EDGE, 2)
    cv.poly([(gx, gy - 4), (gx + 14, gy + 10), (gx, gy + 26), (gx - 14, gy + 10)], GLOW)


def draw_pages(cv, book):
    """页块厚度 + 两页曲面 + 印刷花框。/ Page block, two curved pages and printed frames."""
    for side in (-1, 1):
        # 页块：外侧与底边的多层纸边 / page block: layered edges on the outer side and bottom
        for k in range(7, 0, -1):
            dy = k * 3.2
            edge = [book.page(side * i / 40, 1) for i in range(41)]
            edge = [(x + side * k * 0.6, y + dy) for x, y in edge]
            outer = [(book.page(side, i / 20)[0] + side * k * 1.6, book.page(side, i / 20)[1] + dy * (i / 20)) for i in range(21)]
            cv.line(outer + edge[::-1], 1.0 if k > 1 else 1.6, EDGE - k * 10)
        cv.poly(page_outline(book, side), PAGE)
        cv.line(page_outline(book, side) + [book.page(0, 0)], 2.2, COVER_EDGE)
        # 印刷花框：双线 + 角饰 + 中缝装饰 / printed frame: double rule, corner marks
        for inset, wd in ((0.08, 1.6), (0.11, 0.9)):
            u_in, u_out = 0.08 + inset * 0.3, 0.92 - inset * 0.3
            v_in, v_out = inset, 1 - inset
            rect = [book.page(side * u_in, v_in)]
            rect += [book.page(side * (u_in + (u_out - u_in) * i / 24), v_in) for i in range(1, 25)]
            rect += [book.page(side * u_out, v_in + (v_out - v_in) * i / 24) for i in range(1, 25)]
            rect += [book.page(side * (u_out - (u_out - u_in) * i / 24), v_out) for i in range(1, 25)]
            rect += [book.page(side * u_in, v_out - (v_out - v_in) * i / 24) for i in range(1, 25)]
            cv.line(rect, wd, PAGE_INK)
        for (uu, vv) in ((0.14, 0.15), (0.86, 0.15), (0.14, 0.85), (0.86, 0.85)):
            x, y = book.page(side * uu, vv)
            cv.poly(E.star_pts(x, y, 7, 2.5, 4, -90), PAGE_INK)
    cv.line([book.page(0, 0), book.page(0, 1)], 3, COVER)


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
    draw_cover(cv, book)
    draw_pages(cv, book)
    sx, sy = book.page(0, 0.34)
    pen = ProjPen(cv, (sx, sy - 70), 178)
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
    return book, cv.img


def light(lines, book):
    """把线稿变成「发光」的 16 级灰画面。/ Turn line art into a glowing 16-gray image."""
    glow_src = lines.point(lambda v: 255 if v >= 250 else 0)
    halo = glow_src.filter(ImageFilter.GaussianBlur(5 * SS)).point(lambda v: min(255, int(v * 1.7)))
    halo2 = glow_src.filter(ImageFilter.GaussianBlur(22 * SS)).point(lambda v: min(255, int(v * 1.3)))
    # 书页中央被符印照亮的光池 / light pool on the pages under the sigil
    pool = Image.new("L", lines.size, 0)
    cx, cy = book.page(0, 0.48)
    ImageDraw.Draw(pool).ellipse(((cx - 230) * SS, (cy - 150) * SS, (cx + 230) * SS, (cy + 150) * SS), fill=150)
    pool = pool.filter(ImageFilter.GaussianBlur(60 * SS))
    img = ImageChops.lighter(lines, ImageChops.lighter(halo, halo2))
    img = ImageChops.add(img, pool.point(lambda v: int(v * 0.6)))
    img = ImageChops.lighter(img, glow_src)
    return E.quant16(img.resize((W, H), Image.LANCZOS), dither=True)


def screen(kind, fonts):
    book, lines = compose()
    img = light(lines, book)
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
    a = ap.parse_args()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    screen("lock", a.fonts).save(out / "秘典开启-锁屏.png")
    screen("boot", a.fonts).save(out / "秘典开启-开机.png")
    print("ok")


if __name__ == "__main__":
    main()
