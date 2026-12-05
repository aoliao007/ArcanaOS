#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""三种「魔法世界」风格的概念图：锁屏 + 首页，供挑选方向。

中文：插画来自公有领域 / CC0 的古典版画（来源见 PD_SOURCES），文字用 OFL 字体。
全部按墨水屏能显示的 16 级灰量化，插画用误差扩散抖动，和真机观感接近。
这是概念稿，选定后再把对应风格移植进固件。

English: Concept boards for three "magic world" styles (lock + home) to pick a
direction. Illustrations are public-domain / CC0 engravings (see PD_SOURCES);
text uses OFL fonts. Everything is quantized to the panel's 16 grays with
error diffusion for the art. Concept only; the chosen style gets ported later.
"""
import argparse
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont, ImageOps

W, H = 684, 1216
PD_SOURCES = {
    "faust": "Rembrandt, A Scholar in His Study ('Faust'), c.1652, The Met DP814791, CC0",
    "raven24": "Gustave Doré, The Raven (1884), plate 24, public domain",
    "flammarion": "Flammarion engraving (1888), public domain",
    "cellarius": "Andreas Cellarius, Harmonia Macrocosmica (1660), Planisphaerium Arateum, public domain",
}


def quant16(img, dither=True):
    """量化到 16 级灰。/ Quantize to 16 grays."""
    pal = Image.new("P", (1, 1))
    pal.putpalette(sum(([v * 17] * 3 for v in range(16)), []) + [0] * (256 - 16) * 3)
    q = img.convert("RGB").quantize(palette=pal, dither=Image.FLOYDSTEINBERG if dither else Image.NONE)
    return q.convert("L")


def cover(img, w, h, focus=(0.5, 0.5)):
    """等比裁切填满 w×h。/ Crop-to-fill w×h."""
    s = max(w / img.width, h / img.height)
    im = img.resize((int(img.width * s + 0.5), int(img.height * s + 0.5)), Image.LANCZOS)
    x = int((im.width - w) * focus[0])
    y = int((im.height - h) * focus[1])
    return im.crop((x, y, x + w, y + h))


def F(path, px, wght=None):
    f = ImageFont.truetype(str(path), px)
    if wght:
        try:
            f.set_variation_by_axes([wght])
        except Exception:
            pass
    return f


def ctext(d, y, s, font, fill=0, spacing=0, x=None):
    if spacing:
        ws = [d.textlength(c, font=font) for c in s]
        tw = sum(ws) + spacing * (len(s) - 1)
        cx = (W - tw) / 2 if x is None else x - tw / 2
        for c, w_ in zip(s, ws):
            d.text((cx, y), c, font=font, fill=fill)
            cx += w_ + spacing
        return
    tw = d.textlength(s, font=font)
    d.text((((W - tw) / 2) if x is None else x - tw / 2, y), s, font=font, fill=fill)


def gothic_arch(d, box, width=3, fill=0):
    """尖拱窗框。/ Pointed gothic arch frame."""
    x0, y0, x1, y1 = box
    w = x1 - x0
    r = w * 0.62
    d.line([(x0, y1), (x0, y0 + w * 0.55)], fill=fill, width=width)
    d.line([(x1, y1), (x1, y0 + w * 0.55)], fill=fill, width=width)
    import math
    # 两段圆弧在中线相交成尖顶。/ The two arcs meet on the center line to form the point.
    apex = math.degrees(math.acos((w / 2 - r) / r))
    d.arc((x0, y0 + w * 0.55 - r, x0 + 2 * r, y0 + w * 0.55 + r), 180, 360 - apex + 0.5, fill=fill, width=width)
    d.arc((x1 - 2 * r, y0 + w * 0.55 - r, x1, y0 + w * 0.55 + r), 180 + apex - 0.5, 360, fill=fill, width=width)


def star(d, cx, cy, r, fill=0):
    import math
    pts = []
    for i in range(8):
        rr = r if i % 2 == 0 else r * 0.38
        a = math.radians(-90 + i * 45)
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=fill)


def parchment(w, h, base=232, seed=3):
    """羊皮纸底纹：低频噪声 + 边缘压暗，量化后是浅灰斑驳。/ Parchment: low-frequency noise with darkened edges."""
    import random
    random.seed(seed)
    small = Image.new("L", (w // 24 + 2, h // 24 + 2))
    small.putdata([base + random.randint(-14, 8) for _ in range(small.width * small.height)])
    tex = small.resize((w, h), Image.BICUBIC).filter(ImageFilter.GaussianBlur(6))
    vign = Image.new("L", (w, h), 0)
    ImageDraw.Draw(vign).rectangle((40, 40, w - 40, h - 40), fill=255)
    vign = vign.filter(ImageFilter.GaussianBlur(70))
    dark = Image.new("L", (w, h), base - 60)
    return Image.composite(tex, dark, vign)


# ---- A：魔法学院 / Gothic academy ----

def style_a(art, fonts):
    lock = Image.new("L", (W, H), 0)
    scene = cover(ImageOps.autocontrast(art["raven24"].convert("L"), cutoff=1), W, H, (0.5, 0.3))
    lock.paste(quant16(scene), (0, 0))
    d = ImageDraw.Draw(lock)
    # 底部压暗 + 尖拱 + 标题 / dark foot, arch and title
    foot = Image.new("L", (W, 420), 0)
    mask = Image.linear_gradient("L").resize((W, 420))
    lock.paste(foot, (0, H - 420), mask)
    gothic_arch(d, (40, 40, W - 40, H - 40), 4, 230)
    gothic_arch(d, (54, 54, W - 54, H - 54), 1, 200)
    ctext(d, H - 360, "ArcanaOS", fonts["frak"](84), fill=240)
    ctext(d, H - 250, "秘典已合上", fonts["cjk"](52, 800), fill=235, spacing=10)
    ctext(d, H - 170, "按电源键，推开城堡的门", fonts["cjk"](28, 400), fill=200)

    home = Image.new("L", (W, H), 255)
    band = cover(ImageOps.autocontrast(art["raven24"].convert("L"), cutoff=1), W, 300, (0.5, 0.35))
    home.paste(quant16(band), (0, 0))
    d = ImageDraw.Draw(home)
    home.paste(Image.new("L", (W, 120), 0), (0, 180), Image.linear_gradient("L").resize((W, 120)))
    d.text((40, 196), "秘典书房", font=fonts["cjk"](54, 900), fill=245)
    d.text((44, 262), "Academia Litterarum", font=fonts["fellsc"](24), fill=215)
    d.text((40, 20), "ARCANA", font=fonts["fellsc"](26), fill=230)
    d.text((W - 110, 20), "86%", font=fonts["fellsc"](26), fill=230)
    # 继续阅读：尖拱卡片 / continue card with a pointed arch
    gothic_arch(d, (40, 330, W - 40, 760), 3)
    gothic_arch(d, (50, 340, W - 50, 760), 1)
    d.line([(40, 760), (W - 40, 760)], fill=0, width=3)
    ctext(d, 440, "继续阅读", fonts["cjk"](28, 500))
    ctext(d, 486, "西游记", fonts["cjk"](64, 900), spacing=8)
    ctext(d, 578, "第一回 · 灵根孕育源流出", fonts["cjk"](28, 400))
    d.line([(150, 640), (W - 150, 640)], fill=170, width=4)
    d.line([(150, 640), (180, 640)], fill=0, width=6)
    ctext(d, 664, "— 推门而入 —", fonts["cjk"](28, 400))
    for i, (name, sub) in enumerate((("书架", "Library"), ("传书", "Epistula"), ("星盘", "Astrolabe"), ("设置", "Spells"))):
        x = 40 + (i % 2) * 312
        y = 790 + (i // 2) * 205
        gothic_arch(d, (x + 50, y - 10, x + 242, y + 180), 2)
        d.line([(x + 50, y + 180), (x + 242, y + 180)], fill=0, width=2)
        ctext(d, y + 86, name, fonts["cjk"](36, 800), x=x + 146)
        ctext(d, y + 134, sub, fonts["fellsc"](22), x=x + 146)
    return lock, home


# ---- B：星穹秘典 / Celestial grimoire ----

def style_b(art, fonts):
    lock = Image.new("L", (W, H), 255)
    fl = cover(art["flammarion"].convert("L"), W - 60, int((W - 60) * 1608 / 1920) + 300, (0.25, 0.5))
    lock.paste(quant16(ImageOps.autocontrast(fl, cutoff=1)), (30, 150))
    d = ImageDraw.Draw(lock)
    d.rectangle((14, 14, W - 15, H - 15), outline=0, width=3)
    d.rectangle((24, 24, W - 25, H - 25), outline=0, width=1)
    ctext(d, 50, "ARCANA · OS", fonts["fellsc"](40), spacing=4)
    y0 = 150 + fl.height + 40
    ctext(d, y0, "秘 典 已 合 上", fonts["cjk"](48, 800))
    ctext(d, y0 + 80, "天穹之外，还有另一本书", fonts["cjk"](28, 400))
    ctext(d, y0 + 130, "按电源键开启", fonts["cjk"](26, 400)); star(d, W // 2 - 120, y0 + 147, 9); star(d, W // 2 + 120, y0 + 147, 9)

    home = Image.new("L", (W, H), 255)
    chart = art["cellarius"].convert("L")
    side = 900
    c = cover(chart, side, side, (0.62, 0.55))
    c = c.point(lambda v: 255 - int((255 - v) * 0.22))  # 淡化成水印 / fade into a watermark
    home.paste(quant16(c, dither=False), (W - 560, -260))
    d = ImageDraw.Draw(home)
    d.text((40, 20), "上弦月", font=fonts["cjk"](24, 500), fill=0)
    d.ellipse((150, 24, 176, 50), outline=0, width=2); d.pieslice((150, 24, 176, 50), 90, 270, fill=0)
    d.text((W - 130, 20), "86%", font=fonts["fellsc"](26), fill=0)
    d.line([(40, 62), (W - 40, 62)], fill=0, width=1)
    d.text((40, 96), "星穹书房", font=fonts["cjk"](60, 900), fill=0)
    d.text((44, 176), "Planisphaerium Librorum", font=fonts["fellsc"](26), fill=60)
    # 星座连线 / constellation lines
    stars = [(470, 120), (520, 170), (590, 150), (620, 220), (560, 260)]
    d.line(stars, fill=0, width=1)
    for sx, sy in stars:
        d.ellipse((sx - 4, sy - 4, sx + 4, sy + 4), fill=0)
    # 圆形继续阅读 / round continue dial
    cx, cy, r = W // 2, 520, 190
    for k, wd in ((0, 3), (14, 1), (40, 1)):
        d.ellipse((cx - r + k, cy - r + k, cx + r - k, cy + r - k), outline=0, width=wd)
    import math
    for i in range(48):
        a = math.radians(i * 7.5)
        r0 = r - (10 if i % 4 else 18)
        d.line([(cx + r0 * math.cos(a), cy + r0 * math.sin(a)), (cx + r * math.cos(a), cy + r * math.sin(a))], fill=0, width=1)
    d.arc((cx - r + 26, cy - r + 26, cx + r - 26, cy + r - 26), -90, -90 + 360 * 0.37, fill=0, width=8)
    ctext(d, cy - 96, "继续阅读", fonts["cjk"](26, 500))
    ctext(d, cy - 54, "西游记", fonts["cjk"](58, 900), spacing=6)
    ctext(d, cy + 30, "第一回 · 37%", fonts["cjk"](28, 400))
    d.polygon([(cx, cy + 82), (cx + 7, cy + 98), (cx, cy + 114), (cx - 7, cy + 98)], fill=0)
    for i, (name, sub) in enumerate((("书架", "Libri"), ("传书", "Nuntius"), ("星盘", "Astrolabium"), ("设置", "Clavis"))):
        x = 40 + (i % 2) * 312
        y = 760 + (i // 2) * 170
        d.ellipse((x + 20, y + 30, x + 100, y + 110), outline=0, width=2)
        star(d, x + 60, y + 70, 18)
        d.text((x + 118, y + 36), name, font=fonts["cjk"](38, 800), fill=0)
        d.text((x + 120, y + 88), sub, font=fonts["fellsc"](22), fill=60)
    ctext(d, 1110, "— 仰望星空，亦俯读群书 —", fonts["cjk"](26, 400))
    return lock, home


# ---- C：巫师书斋 / Wizard's study ----

def style_c(art, fonts):
    lock = Image.new("L", (W, H), 0)
    sc = cover(ImageOps.autocontrast(art["faust"].convert("L"), cutoff=0.5), W, H, (0.62, 0.35))
    lock.paste(quant16(sc), (0, 0))
    d = ImageDraw.Draw(lock)
    lock.paste(Image.new("L", (W, 380), 0), (0, H - 380), Image.linear_gradient("L").resize((W, 380)))
    ctext(d, H - 320, "Arcana", fonts["frak"](92), fill=245)
    ctext(d, H - 200, "秘 典 已 合 上", fonts["cjk"](46, 800), fill=235)
    ctext(d, H - 130, "魔法阵仍在窗前发光", fonts["cjk"](26, 400), fill=190)

    home = parchment(W, H)
    home = quant16(home, dither=True)
    d = ImageDraw.Draw(home)
    d.text((44, 26), "ARCANA", font=fonts["fellsc"](26), fill=30)
    d.text((W - 130, 26), "86%", font=fonts["fellsc"](26), fill=30)
    ctext(d, 86, "巫师书斋", fonts["cjk"](62, 900), fill=20, spacing=12)
    ctext(d, 170, "~ Liber Magistri ~", fonts["fellsc"](28), fill=50)
    # 窗前魔法盘小插画 / small vignette of the magic disc
    vig = cover(ImageOps.autocontrast(art["faust"].convert("L"), cutoff=0.5), 300, 230, (0.86, 0.28))
    m = Image.new("L", vig.size, 0)
    ImageDraw.Draw(m).ellipse((0, 0, vig.width, vig.height), fill=255)
    m = m.filter(ImageFilter.GaussianBlur(14))
    home.paste(quant16(vig), ((W - 300) // 2, 230), m)
    # 蜡封 + 继续阅读 / wax seal and continue
    d.rectangle((54, 500, W - 54, 800), outline=30, width=2)
    d.rectangle((64, 510, W - 64, 790), outline=90, width=1)
    d.ellipse((W - 150, 470, W - 60, 560), fill=30)
    ctext(d, 490, "A", fonts["frak"](56), fill=220, x=W - 105)
    d.text((96, 540), "继续阅读", font=fonts["cjk"](28, 500), fill=40)
    d.text((96, 586), "西游记", font=fonts["cjk"](64, 900), fill=10)
    d.text((98, 674), "第一回 · 灵根孕育源流出", font=fonts["cjk"](28, 400), fill=40)
    d.line([(98, 740), (W - 98, 740)], fill=140, width=3)
    d.line([(98, 740), (300, 740)], fill=10, width=5)
    for i, (name, sub) in enumerate((("书架", "Bibliotheca"), ("传书", "Epistula"), ("星盘", "Astrolabium"), ("设置", "Grimoire"))):
        x = 54 + i * 146
        y = 850
        d.rectangle((x, y, x + 130, y + 190), outline=30, width=2)
        ctext(d, y + 58, name, fonts["cjk"](36, 800), fill=15, x=x + 65)
        ctext(d, y + 118, sub, fonts["fellsc"](17), fill=50, x=x + 65)
    ctext(d, 1100, "「书页之间，自有秘境。」", fonts["cjk"](28, 400), fill=40)
    return lock, home


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--art", required=True, help="公有领域插画目录 / folder with the PD engravings")
    ap.add_argument("--fonts", required=True, help="字体目录 / fonts folder")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()
    art = {k: Image.open(Path(a.art) / f"{k}.jpg") for k in PD_SOURCES}
    fd = Path(a.fonts)
    fonts = {
        "cjk": lambda px, w=700: F(fd / "NotoSerifSC.ttf", px, w),
        "frak": lambda px: F(fd / "UnifrakturMaguntia-Book.ttf", px),
        "fellsc": lambda px: F(fd / "IMFeENsc28P.ttf", px),
    }
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    boards = []
    for key, fn, name in (("A", style_a, "魔法学院"), ("B", style_b, "星穹秘典"), ("C", style_c, "巫师书斋")):
        lock, home = fn(art, fonts)
        lock.save(out / f"风格{key}-{name}-锁屏.png")
        home.save(out / f"风格{key}-{name}-首页.png")
        boards.append((key, name, lock, home))
    # 总览图 / overview sheet
    sheet = Image.new("L", (3 * (2 * W + 30) + 80, H + 140), 245)
    d = ImageDraw.Draw(sheet)
    for i, (key, name, lock, home) in enumerate(boards):
        x = 40 + i * (2 * W + 30)
        sheet.paste(lock, (x, 110))
        sheet.paste(home, (x + W + 10, 110))
        d.text((x, 20), f"风格 {key} · {name}", font=fonts["cjk"](60, 900), fill=0)
    sheet.resize((sheet.width // 2, sheet.height // 2), Image.LANCZOS).save(out / "三种风格总览.png")
    (out / "插画来源.txt").write_text("\n".join(PD_SOURCES.values()) + "\n", encoding="utf-8")
    print("ok")


if __name__ == "__main__":
    main()
