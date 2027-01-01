#!/usr/bin/env python3
"""Generates PublicTransportBoard/UiAssets.{h,c}: fonts, weather icons, glyph
icons and vehicle sprites, as plain LVGL 8.3 data (RGB565, LV_COLOR_16_SWAP=0).

    pip install pillow fonttools cairosvg && python build_assets.py
"""
import io
import sys
from pathlib import Path

import cairosvg
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
from skyline import big_cathedral, shadow, skyline, street  # noqa: E402
from vehicles import FRAMES, KINDS, frames  # noqa: E402

HERE = Path(__file__).resolve().parent
OUT = HERE.parent.parent / "PublicTransportBoard"

TEXT = "".join(map(chr, range(32, 127))) + "°·–…"
CYRILLIC = "".join(map(chr, range(0x410, 0x450)))  # for destinations typed by the user
DIGITS = " -0123456789:°–"
FONTS = [("ui_font_13", 13, 650, TEXT + CYRILLIC), ("ui_font_16", 16, 750, TEXT + CYRILLIC),
         ("ui_font_22", 22, 800, TEXT), ("ui_font_30", 30, 800, TEXT),
         ("ui_font_54", 54, 800, DIGITS)]

CLOUD = ('<path fill="{c}" d="M{x} {y}m-18 14a10 10 0 0 1-1-20a14 14 0 0 1 27-5'
         'a11.500 11.500 0 0 1 10 25z"/>')


def cloud(x=33, y=34, c="#AFC0CF"):
    return CLOUD.format(x=x, y=y, c=c)


def rays(cx, cy, r1, r2):
    return "".join(
        f'<line x1="{cx}" y1="{cy - r1}" x2="{cx}" y2="{cy - r2}" stroke="#F5AE3D" '
        f'stroke-width="4.200" stroke-linecap="round" transform="rotate({a} {cx} {cy})"/>'
        for a in range(0, 360, 45))


def moon(cx, cy, s):
    return (f'<path transform="translate({cx} {cy}) scale({s})" fill="#F2CF7E" '
            'd="M6 -19A19 19 0 1 0 19 7A15.500 15.500 0 0 1 6 -19z"/>')


def drops(xs, y, h, c="#4F9BD9"):
    return "".join(f'<line x1="{x}" y1="{y}" x2="{x - h / 3}" y2="{y + h}" stroke="{c}" '
                   'stroke-width="4" stroke-linecap="round"/>' for x in xs)


SUN = '<circle cx="32" cy="32" r="13" fill="#F9BE4B"/>' + rays(32, 32, 20, 26)
SUN_SMALL = '<circle cx="42" cy="22" r="10" fill="#F9BE4B"/>' + rays(42, 22, 15, 19)
FLAKES = "".join(f'<circle cx="{x}" cy="{y}" r="3.400" fill="#7DB9E8"/>'
                 for x, y in ((20, 50), (33, 56), (46, 50)))
WEATHER = {
    "clear_day": SUN,
    "clear_night": moon(31, 33, 1.2),
    "partly_day": SUN_SMALL + cloud(30, 40),
    "partly_night": moon(43, 22, .8) + cloud(30, 40),
    "cloudy": cloud(40, 26, "#8499AD") + cloud(29, 39),
    "fog": cloud(33, 26) + "".join(
        f'<line x1="{a}" y1="{y}" x2="{b}" y2="{y}" stroke="#93A7B8" stroke-width="4" '
        'stroke-linecap="round"/>' for a, b, y in ((14, 50, 47), (20, 44, 56))),
    "drizzle": cloud(33, 27) + drops((26, 42), 49, 6),
    "rain": cloud(33, 25, "#8FA5B9") + drops((22, 34, 46), 46, 11),
    "snow": cloud(33, 25) + FLAKES,
    "thunder": cloud(33, 25, "#8296AA") +
               '<path fill="#F5AE3D" d="M35 36L23 51h8l-4 12L42 46h-8l5-10z"/>',
    "wind": ('<g fill="none" stroke="#7FA3BD" stroke-width="5" stroke-linecap="round">'
             '<path d="M8 25h29a8 8 0 1 0-8-8M8 37h42a8 8 0 1 1-8 8M8 49h19"/></g>'),
    "cold": '<g stroke="#6FB2E5" stroke-width="5" stroke-linecap="round">' + "".join(
        f'<path transform="rotate({a} 32 32)" d="M32 32V9M25 13l7 7 7-7" fill="none"/>'
        for a in range(0, 360, 60)) + "</g>",
}
GLYPHS = {  # alpha-only, tinted at runtime
    "home": ('<path d="M4 12.500L12 5l8 7.500" fill="none" stroke="#000" stroke-width="2.600" '
             'stroke-linecap="round" stroke-linejoin="round"/>'
             '<path d="M6.500 12.500L12 7.500l5.500 5V20h-4v-5h-3v5h-4z"/>', 24),
    "back": ('<path d="M15 5l-7 7 7 7" fill="none" stroke="#000" stroke-width="3" '
             'stroke-linecap="round" stroke-linejoin="round"/>', 24),
    "chevron": ('<path d="M9 6l6 6-6 6" fill="none" stroke="#000" stroke-width="3" '
                'stroke-linecap="round" stroke-linejoin="round"/>', 16),
    "offline": ('<g fill="none" stroke="#000" stroke-width="2.400" stroke-linecap="round">'
                '<path d="M3 9.500a13 13 0 0 1 18 0M7 13.500a7.500 7.500 0 0 1 10 0"/>'
                '<path d="M4 20L20 4"/></g><circle cx="12" cy="18" r="2"/>', 20),
    "gear": ('<path fill-rule="evenodd" d="M12 4.500a7.500 7.500 0 1 0 0 15a7.500 7.500 0 0 0 0-15z'
             'M12 8.700a3.300 3.300 0 1 1 0 6.600a3.300 3.300 0 0 1 0-6.600z"/>' + "".join(
                 f'<rect x="9.800" y="1.500" width="4.400" height="5" rx="1.200" transform="rotate({a} 12 12)"/>'
                 for a in range(0, 360, 45)), 20),
    "drop": ('<path d="M12 3C9 8 6 11 6 15a6 6 0 0 0 12 0c0-4-3-7-6-12z"/>', 16),
    "wind": ('<g fill="none" stroke="#000" stroke-width="2.600" stroke-linecap="round">'
             '<path d="M3 9h10a3 3 0 1 0-3-3M3 14h15a3 3 0 1 1-3 3M3 19h7"/></g>', 16),
}


def svg(body, view, size):
    doc = f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {view} {view}">{body}</svg>'
    png = cairosvg.svg2png(doc.encode(), output_width=size * 4, output_height=size * 4)
    return Image.open(io.BytesIO(png)).convert("RGBA").resize((size, size), Image.LANCZOS)


def carray(data):
    return ",\n".join("  " + ",".join(str(b) for b in data[i:i + 32])
                      for i in range(0, len(data), 32))


def image(name, im, alpha_only=False, opaque=False):
    data = bytearray()
    for r, g, b, a in im.get_flattened_data():
        if not alpha_only:
            v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
            data += v.to_bytes(2, "little")
        if not opaque:
            data.append(a)
    cf = "LV_IMG_CF_ALPHA_8BIT" if alpha_only else "LV_IMG_CF_TRUE_COLOR" if opaque else "LV_IMG_CF_TRUE_COLOR_ALPHA"
    return (f"static const uint8_t {name}_map[] = {{\n{carray(data)}\n}};\n"
            f"const lv_img_dsc_t {name} = {{{{{cf}, 0, 0, {im.width}, {im.height}}}, "
            f"sizeof({name}_map), {name}_map}};\n")


def indexed(name, im):
    """16-colour image: a sixth of the size of a full-colour one."""
    colors = sorted(set(im.get_flattened_data()), key=lambda c: c[3])
    assert len(colors) <= 16, f"{name}: {len(colors)} colours"
    data = bytearray()
    for r, g, b, a in colors + [(0, 0, 0, 0)] * (16 - len(colors)):
        data += bytes((b, g, r, a))
    px = [colors.index(p) for p in im.get_flattened_data()]
    data += bytes(px[i] << 4 | px[i + 1] for i in range(0, len(px), 2))  # width is even
    return (f"static const LV_ATTRIBUTE_MEM_ALIGN uint8_t {name}_map[] = {{\n{carray(data)}\n}};\n",
            f"{{{{LV_IMG_CF_INDEXED_4BIT, 0, 0, {im.width}, {im.height}}}, sizeof({name}_map), {name}_map}}")


def vehicles():
    maps, kinds = "", []
    for k, draw in enumerate(KINDS):
        kinds.append([])
        for night in (0, 1):
            made = [indexed(f"vehicle_{k}_{night}_{f}", im) for f, im in enumerate(frames(draw, night))]
            maps += "".join(data for data, _ in made)
            kinds[-1].append("{" + ",\n    ".join(desc for _, desc in made) + "}")
    table = ",\n  ".join("{" + ",\n   ".join(k) + "}" for k in kinds)
    return f"{maps}const lv_img_dsc_t ui_vehicles[{len(KINDS)}][2][{FRAMES}] = {{\n  {table}\n}};\n"


def font(name, size, weight, chars):
    tt = instantiateVariableFont(TTFont(HERE / "Nunito.ttf"), {"wght": weight})
    buf = io.BytesIO()
    tt.save(buf)
    buf.seek(0)
    f = ImageFont.truetype(buf, size)
    asc, desc = f.getmetrics()
    cps = sorted(map(ord, set(chars)))
    bits, glyphs = bytearray(), ["{0}"]
    for cp in cps:
        ch = chr(cp)
        x0, y0, x1, y1 = f.getbbox(ch, anchor="ls")
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        start = len(bits)
        if w and h:
            im = Image.new("L", (w, h))
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, fill=255, anchor="ls")
            px = [(v + 8) // 17 for v in im.get_flattened_data()]
            px += [0] * (len(px) % 2)
            bits += bytes(px[i] << 4 | px[i + 1] for i in range(0, len(px), 2))
        glyphs.append(f"{{{start}, {round(f.getlength(ch) * 16)}, {w}, {h}, {x0}, {-y1}}}")
    ofs = ",".join(str(c - cps[0]) for c in cps)
    return f"""static const uint8_t {name}_bits[] = {{
{carray(bits)}
}};
static const lv_font_fmt_txt_glyph_dsc_t {name}_glyphs[] = {{
  {", ".join(glyphs)}
}};
static const uint16_t {name}_ofs[] = {{{ofs}}};
static const lv_font_fmt_txt_cmap_t {name}_cmap[] = {{{{
  .range_start = {cps[0]}, .range_length = {cps[-1] - cps[0] + 1}, .glyph_id_start = 1,
  .unicode_list = {name}_ofs, .glyph_id_ofs_list = NULL, .list_length = {len(cps)},
  .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY}}}};
static lv_font_fmt_txt_glyph_cache_t {name}_cache;
static const lv_font_fmt_txt_dsc_t {name}_dsc = {{
  .glyph_bitmap = {name}_bits, .glyph_dsc = {name}_glyphs, .cmaps = {name}_cmap,
  .kern_dsc = NULL, .kern_scale = 0, .cmap_num = 1, .bpp = 4, .kern_classes = 0,
  .bitmap_format = 0, .cache = &{name}_cache}};
const lv_font_t {name} = {{
  .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt, .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
  .line_height = {asc + desc}, .base_line = {desc}, .dsc = &{name}_dsc}};
"""


def main():
    note = "// Generated by tools/assets/build_assets.py - do not edit.\n"
    src, names = [note, '#include "UiAssets.h"\n'], []
    for args in FONTS:
        src.append(font(*args))
    for key, body in WEATHER.items():
        for size in (64, 30):
            names.append(f"ui_wx_{key}_{size}")
            src.append(image(names[-1], svg(body, 64, size)))
    for key, (body, size) in GLYPHS.items():
        names.append(f"ui_icon_{key}")
        src.append(image(names[-1], svg(body, 24, size), alpha_only=True))
    src.append(vehicles())
    for key in ("day", "night"):
        names.append(f"ui_sofia_{key}")
        src.append(image(names[-1], skyline(key == "night").convert("RGBA"), opaque=True))
        names.append(f"ui_street_{key}")
        src.append(image(names[-1], street(key == "night")))
    names += ["ui_city_shadow", "ui_cathedral"]
    src.append(image("ui_city_shadow", shadow(), alpha_only=True))
    src.append(image("ui_cathedral", big_cathedral()))
    (OUT / "UiAssets.c").write_text("\n".join(src))
    decl = [f"extern const lv_font_t {f[0]};" for f in FONTS]
    decl += [f"extern const lv_img_dsc_t {n};" for n in names]
    decl += ["// [VehicleKind][night][frame]: rest, rolling, rest swayed up, doors open, same swayed up",
             f"extern const lv_img_dsc_t ui_vehicles[{len(KINDS)}][2][{FRAMES}];"]
    (OUT / "UiAssets.h").write_text(
        note + "#pragma once\n#include <lvgl.h>\n\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n"
        + "\n".join(decl) + "\n#ifdef __cplusplus\n}\n#endif\n")


if __name__ == "__main__":
    main()
