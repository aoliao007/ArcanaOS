#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ArcanaOS 秘典的开机画面、锁屏和 Logo 生成器。

中文：全部图形用代码画（贝塞尔曲线、多边形），不使用任何外部图片素材，
风格是黑白木刻：一片黑色的叶子，白色叶脉组成字母 A，四周是藤蔓花框。
输出 684×1216 竖屏 PNG 预览，以及固件用的 4bpp 整屏位图（格式同
ui_draw_full_image：逻辑竖屏坐标，每字节两像素，偶数 x 在低 4 位，0=黑 15=白）。

English: Boot screen, lock screen and logo generator for ArcanaOS. Everything is
drawn in code (Béziers, polygons) with no external artwork: a black woodcut
leaf whose white veins form the letter A, inside a vine frame. Outputs 684×1216
portrait PNG previews and 4bpp full-screen bitmaps for the firmware (same
layout as ui_draw_full_image: logical portrait coords, two pixels per byte,
even x in the low nibble, 0=black 15=white).

字体 / Fonts（SIL OFL-1.1，只在生成时使用，不随固件分发 / used at build time only）:
  --latin  Cinzel (https://github.com/google/fonts/tree/main/ofl/cinzel)
  --cjk    Noto Serif SC (https://github.com/google/fonts/tree/main/ofl/notoserifsc)

用法 / Usage:
  py -3.12 tools/art/gen_arcana_art.py --latin Cinzel.ttf --cjk NotoSerifSC.ttf
"""
import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
W, H = 684, 1216
SS = 3  # 超采样倍数 / supersampling factor
BLACK, WHITE = 0, 255


# ---- 几何工具 / Geometry helpers ----

def bezier(p0, p1, p2, p3, n=48):
    pts = []
    for i in range(n + 1):
        t = i / n
        u = 1 - t
        x = u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0]
        y = u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]
        pts.append((x, y))
    return pts


def scale(pts, s=SS):
    return [(x * s, y * s) for x, y in pts]


def leaf_polygon(cx, cy, length, width, angle_deg, bulge=0.55):
    """以 (cx,cy) 为叶柄、沿 angle 方向生长的一片叶子。/ A leaf from stem (cx,cy) growing along angle."""
    a = math.radians(angle_deg)
    dx, dy = math.cos(a), math.sin(a)
    nx, ny = -dy, dx
    tip = (cx + dx * length, cy + dy * length)
    w = width / 2
    c1 = (cx + dx * length * 0.25 + nx * w * 2 * bulge, cy + dy * length * 0.25 + ny * w * 2 * bulge)
    c2 = (cx + dx * length * 0.75 + nx * w * 1.6 * bulge, cy + dy * length * 0.75 + ny * w * 1.6 * bulge)
    c3 = (cx + dx * length * 0.75 - nx * w * 1.6 * bulge, cy + dy * length * 0.75 - ny * w * 1.6 * bulge)
    c4 = (cx + dx * length * 0.25 - nx * w * 2 * bulge, cy + dy * length * 0.25 - ny * w * 2 * bulge)
    return bezier((cx, cy), c1, c2, tip) + bezier(tip, c3, c4, (cx, cy))[1:]


def thick_polyline(draw, pts, width, fill):
    draw.line(scale(pts), fill=fill, width=int(width * SS), joint="curve")
    r = width * SS / 2
    for x, y in (pts[0], pts[-1]):
        draw.ellipse((x * SS - r, y * SS - r, x * SS + r, y * SS + r), fill=fill)


# ---- 图案 / Motifs ----

def draw_emblem(draw, cx, cy, size):
    """主徽记：黑叶 + 白色 A 形叶脉 + 一圈小叶花环。/ Emblem: black leaf, white A veins, small-leaf wreath."""
    # 外圈花环：沿圆周交替排布的小叶，像月桂冠。/ Outer wreath of alternating small leaves, laurel-like.
    ring_r = size * 0.62
    for side in (-1, 1):
        for i in range(11):
            t = i / 10
            ang = math.radians(90 + side * (25 + t * 140))  # 从底部向两侧绕到顶部 / bottom round to top
            px, py = cx + ring_r * math.cos(ang), cy + ring_r * math.sin(ang)
            grow = math.degrees(ang) + side * 90 + side * 35
            leaf = leaf_polygon(px, py, size * 0.16 * (1 - 0.35 * t), size * 0.07 * (1 - 0.3 * t), grow)
            draw.polygon(scale(leaf), fill=BLACK)
        # 花环的藤 / the wreath vine
        arc = []
        for i in range(60):
            ang = math.radians(90 + side * (20 + i / 59 * 148))
            arc.append((cx + ring_r * math.cos(ang), cy + ring_r * math.sin(ang)))
        thick_polyline(draw, arc, 3.2, BLACK)
    # 花环顶部的小星 / small star at the wreath top
    draw_star(draw, cx, cy - ring_r - size * 0.02, size * 0.05)

    # 主叶：叶柄在下，叶尖向上。/ Main leaf: stem down, tip up.
    L = size * 1.0
    stem = (cx, cy + L * 0.48)
    leaf = leaf_polygon(stem[0], stem[1], L, size * 0.78, -90, bulge=0.62)
    draw.polygon(scale(leaf), fill=BLACK)
    # 叶柄 / petiole
    thick_polyline(draw, [stem, (cx - 6, stem[1] + size * 0.10), (cx - 16, stem[1] + size * 0.16)], 5, BLACK)

    # 白色叶脉组成 A：顶点靠近叶尖，两条腿斜向叶基，一条横脉。
    # White veins forming an A: apex near the tip, two legs toward the base, one crossbar.
    apex = (cx, cy - L * 0.40)
    lf = (cx - size * 0.24, cy + L * 0.36)
    rf = (cx + size * 0.24, cy + L * 0.36)
    thick_polyline(draw, bezier(apex, (cx - size * 0.06, cy - L * 0.15), (cx - size * 0.17, cy + L * 0.12), lf), 9, WHITE)
    thick_polyline(draw, bezier(apex, (cx + size * 0.06, cy - L * 0.15), (cx + size * 0.17, cy + L * 0.12), rf), 9, WHITE)
    cb_y = cy + L * 0.10
    thick_polyline(draw, bezier((cx - size * 0.15, cb_y), (cx - size * 0.05, cb_y - 8), (cx + size * 0.05, cb_y - 8), (cx + size * 0.15, cb_y)), 7, WHITE)
    # 主脉从叶基通到 A 顶点 / midrib from base to the A apex
    thick_polyline(draw, [stem, (cx, cy + L * 0.2), apex], 2.6, WHITE)
    # 细侧脉：木刻排线的感觉 / fine side veins for a woodcut hatch
    for k in range(7):
        y0 = cy - L * 0.30 + k * L * 0.10
        span = size * (0.10 + 0.05 * math.sin(math.pi * (k + 1) / 8))
        for side in (-1, 1):
            p0 = (cx + side * size * 0.03, y0 + 6)
            p3 = (cx + side * (size * 0.12 + span), y0 - size * 0.06)
            thick_polyline(draw, bezier(p0, (p0[0] + side * 10, p0[1] - 2), (p3[0] - side * 12, p3[1] + 6), p3, 16), 1.6, WHITE)


def draw_star(draw, cx, cy, r):
    pts = []
    for i in range(8):
        rr = r if i % 2 == 0 else r * 0.32
        a = math.radians(-90 + i * 45)
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    draw.polygon(scale(pts), fill=BLACK)


def draw_vine_frame(draw, margin=26):
    """双线边框 + 四角卷须与叶子 + 上下边中点的小叶簇。/ Double-rule frame, corner tendrils and leaves, edge sprigs."""
    x0, y0, x1, y1 = margin, margin, W - margin, H - margin
    for inset, w in ((0, 3.0), (9, 1.4)):
        draw.rectangle(
            (int((x0 + inset) * SS), int((y0 + inset) * SS), int((x1 - inset) * SS), int((y1 - inset) * SS)),
            outline=BLACK, width=int(w * SS),
        )
    for sx, sy, cxn, cyn in ((1, 1, x0, y0), (-1, 1, x1, y0), (1, -1, x0, y1), (-1, -1, x1, y1)):
        ox, oy = cxn + sx * 20, cyn + sy * 20  # 卷须起点，内框角内 / tendril origin inside the inner corner

        def P(u, v):  # 角的局部坐标 → 画布 / corner-local coords to canvas
            return (ox + sx * u, oy + sy * v)

        # 两条卷须：一条沿横边，一条沿竖边，末端向内打卷。
        # Two tendrils, one along each edge, curling inward at the end.
        for horiz in (True, False):
            def Q(u, v):
                return P(u, v) if horiz else P(v, u)
            stem = bezier(Q(0, 0), Q(40, -2), Q(80, 22), Q(112, 18), 40)
            curl = []
            cx_, cy_ = 112, 34
            for i in range(50):
                t = i / 49
                ang = math.radians(-90 + t * 330)
                r = 16 * (1 - 0.75 * t)
                curl.append(Q(cx_ + r * math.cos(ang), cy_ + r * math.sin(ang)))
            thick_polyline(draw, stem + curl, 2.4 - 0.4 * (not horiz), BLACK)
            # 卷须上的两片叶 / two leaves on the tendril
            for (u, v, a, ln, wd) in ((46, 4, -35, 30, 13), (82, 20, 40, 24, 11)):
                tip_dir = math.degrees(math.atan2(*reversed(tuple(
                    q - p for p, q in zip(Q(u, v), Q(u + math.cos(math.radians(a)), v + math.sin(math.radians(a))))
                ))))
                draw.polygon(scale(leaf_polygon(*Q(u, v), ln, wd, tip_dir)), fill=BLACK)
        draw.ellipse(scale([(ox - 5, oy - 5), (ox + 5, oy + 5)]), fill=BLACK)
    for ey, dir_ in ((y0, 1), (y1, -1)):
        cx = W / 2
        for side in (-1, 1):
            leaf = leaf_polygon(cx + side * 6, ey + dir_ * 6, 30, 12, 90 * dir_ + side * 55 * dir_ * -1 + (0 if dir_ > 0 else 0))
            draw.polygon(scale(leaf), fill=BLACK)
        draw_star(draw, cx, ey + dir_ * 18, 9)


def draw_rule_with_leaf(draw, cy, half=150):
    """分隔线：两边细线收向中间的一片小叶。/ Divider: hairlines tapering into a small central leaf."""
    cx = W / 2
    for side in (-1, 1):
        for k, w in enumerate((2.2, 1.0)):
            y = cy + (k * 6 - 3)
            draw.line(scale([(cx + side * 26, y), (cx + side * (half - k * 30), y)]), fill=BLACK, width=int(w * SS))
        draw.ellipse(scale([(cx + side * half - 3, cy - 3), (cx + side * half + 3, cy + 3)]), fill=BLACK)
    for ang in (-90 - 40, -90 + 40, 90):
        draw.polygon(scale(leaf_polygon(cx, cy, 20, 10, ang)), fill=BLACK)


def text_center(draw, y, text, font, fill=BLACK, spacing=0):
    if spacing:
        widths = [draw.textlength(ch, font=font) for ch in text]
        total = sum(widths) + spacing * SS * (len(text) - 1)
        x = (W * SS - total) / 2
        for ch, w in zip(text, widths):
            draw.text((x, y * SS), ch, font=font, fill=fill)
            x += w + spacing * SS
        return
    tw = draw.textlength(text, font=font)
    draw.text(((W * SS - tw) / 2, y * SS), text, font=font, fill=fill)


def font(path, px, wght=None):
    f = ImageFont.truetype(str(path), int(px * SS))
    if wght is not None:
        try:
            f.set_variation_by_axes([wght])
        except Exception:
            pass
    return f


# ---- 画面 / Screens ----

def canvas():
    img = Image.new("L", (W * SS, H * SS), WHITE)
    return img, ImageDraw.Draw(img)


def finish(img):
    small = img.resize((W, H), Image.LANCZOS)
    # 量化到 16 级灰，墨水屏只有这么多。/ Quantize to the panel's 16 gray levels.
    return small.point(lambda v: (v // 17) * 17)


def boot_screen(latin, cjk):
    img, d = canvas()
    draw_vine_frame(d)
    draw_emblem(d, W / 2, 470, 300)
    text_center(d, 735, "ARCANA OS", font(latin, 64, 700), spacing=6)
    draw_rule_with_leaf(d, 845)
    text_center(d, 880, "秘典", font(cjk, 78, 700), spacing=40)
    text_center(d, 1035, "正在开启秘典……", font(cjk, 30, 400))
    return finish(img)


def lock_screen(latin, cjk):
    img, d = canvas()
    draw_vine_frame(d)
    draw_emblem(d, W / 2, 400, 230)
    text_center(d, 640, "秘典已合上", font(cjk, 56, 700), spacing=6)
    draw_rule_with_leaf(d, 745, half=130)
    text_center(d, 790, "按电源键，再次开启", font(cjk, 32, 400))
    text_center(d, 1060, "ARCANA OS", font(latin, 30, 600), spacing=5)
    return finish(img)


def logo(latin):
    size = 1024
    img = Image.new("L", (size * SS // 2, size * SS // 2), WHITE)
    d = ImageDraw.Draw(img)
    global W, H
    saved = (W, H)
    W, H = size // 2, size // 2
    draw_emblem(d, W / 2, H / 2 + 10, H * 0.62)
    W, H = saved
    return img.resize((512, 512), Image.LANCZOS)


def to_4bpp(img):
    px = img.load()
    out = bytearray(W * H // 2)
    for y in range(H):
        for x in range(0, W, 2):
            lo = px[x, y] // 17
            hi = px[x + 1, y] // 17
            out[(y * W + x) // 2] = (hi << 4) | lo
    return bytes(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--latin", required=True, help="Cinzel TTF")
    ap.add_argument("--cjk", required=True, help="Noto Serif SC TTF")
    ap.add_argument("--preview-only", action="store_true", help="只出 PNG，不覆盖固件位图 / PNGs only")
    a = ap.parse_args()

    out_img = ROOT / "assets" / "image"
    out_img.mkdir(parents=True, exist_ok=True)
    boot = boot_screen(a.latin, a.cjk)
    lock = lock_screen(a.latin, a.cjk)
    boot.save(out_img / "arcana-boot.png")
    lock.save(out_img / "arcana-lock.png")
    logo(a.latin).save(out_img / "arcana-logo.png")
    if not a.preview_only:
        (ROOT / "main" / "assets" / "loading_4bpp.bin").write_bytes(to_4bpp(boot))
        (ROOT / "main" / "assets" / "lock_4bpp.bin").write_bytes(to_4bpp(lock))
    print("ok")


if __name__ == "__main__":
    main()
