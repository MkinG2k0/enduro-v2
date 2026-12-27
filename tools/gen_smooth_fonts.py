"""
Generate true 8-bit anti-aliased LovyanGFX VLW smooth font C++ arrays
from TrueType (.ttf) fonts for Enduro-v2 (RP2040 16 MB + GC9B72 360x360).

Usage:
  python tools/gen_smooth_fonts.py
"""
import os
import struct
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TTF_DIR = os.path.join(ROOT, "tools", "fonts-ttf")
WIN_FONTS = r"C:\Windows\Fonts"

OUT_H = os.path.join(ROOT, "src", "smooth_fonts.h")
OUT_CPP = os.path.join(ROOT, "src", "smooth_fonts.cpp")

LARGE_CHARS = "0123456789N-"
SMALL_CHARS = " !%+-./0123456789:ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"

FONTS = [
    # (id_suffix, ttf_path, var_weight, large_px, small_px)
    ("RobotoBold",     os.path.join(TTF_DIR, "Roboto-Bold.ttf"),        None, 64, 24),
    ("RobotoMed",      os.path.join(TTF_DIR, "Roboto-Medium.ttf"),      None, 64, 24),
    ("Exo2Bold",       os.path.join(TTF_DIR, "Exo2-Var.ttf"),           700,  64, 24),
    ("ChakraBold",     os.path.join(TTF_DIR, "ChakraPetch-Bold.ttf"),   None, 64, 24),
    ("OrbitronBold",   os.path.join(TTF_DIR, "Orbitron-Var.ttf"),       700,  60, 22),
    ("DinBold",        os.path.join(WIN_FONTS, "bahnschrift.ttf"),      700,  64, 24),
    ("RussoOne",       os.path.join(TTF_DIR, "RussoOne-Regular.ttf"),   None, 62, 23),
    ("MontserratBold", os.path.join(TTF_DIR, "Montserrat-Var.ttf"),     700,  62, 23),
]


def load_ttf(path: str, px: int, weight):
    font = ImageFont.truetype(path, px)
    if weight is not None:
        try:
            axes = font.get_variation_axes()
            vals = []
            for ax in axes:
                tag = ax["name"].decode("ascii", "ignore") if isinstance(ax["name"], bytes) else str(ax["name"])
                if "weight" in tag.lower() or ax.get("tag") == b"wght":
                    vals.append(max(ax["minimum"], min(ax["maximum"], weight)))
                else:
                    vals.append(ax["default"])
            if vals:
                font.set_variation_by_axes(vals)
        except Exception:
            pass
    return font


def build_vlw(ttf_path: str, px: int, weight, chars: str) -> bytes:
    font = load_ttf(ttf_path, px, weight)
    ascent, descent = font.getmetrics()
    codes = sorted(set(ord(c) for c in chars))

    # Measure uniform tabular advance for digits 0-9 so speedometer never jitters!
    digit_advs = []
    for d in "0123456789":
        digit_advs.append(int(round(font.getlength(d))))
    tab_adv = max(digit_advs) if digit_advs else px // 2

    glyphs = []
    max_ascent = ascent
    max_descent = descent

    for code in codes:
        ch = chr(code)
        if ch == " ":
            adv = max(4, int(round(font.getlength(" "))))
            glyphs.append((code, 0, 0, adv, 0, 0, b""))
            continue

        raw_adv = int(round(font.getlength(ch)))
        # Tabular width for digits prevents horizontal jitter on speed/RPM
        adv = tab_adv if ("0" <= ch <= "9") else raw_adv

        # Render onto generous grayscale canvas anchored at (pad, baseline)
        pad = 16
        base_y = ascent + pad
        cw = max(adv, raw_adv, px) + pad * 3
        ch_h = ascent + descent + pad * 3
        img = Image.new("L", (cw, ch_h), 0)
        draw = ImageDraw.Draw(img)

        # Center digit inside tabular box if narrower (e.g. '1')
        x_shift = (adv - raw_adv) // 2 if ("0" <= ch <= "9") else 0
        draw.text((pad + x_shift, base_y), ch, fill=255, font=font, anchor="ls")

        bbox = img.getbbox()
        if not bbox:
            glyphs.append((code, 0, 0, adv, 0, 0, b""))
            continue

        x0, y0, x1, y1 = bbox
        w = x1 - x0
        h = y1 - y0
        if w > 250 or h > 250:
            raise ValueError(f"Glyph {ch!r} too large: {w}x{h}")

        dx = x0 - pad
        dx = max(-120, min(120, dx))
        dy = base_y - y0  # positive above baseline
        max_ascent = max(max_ascent, dy)
        max_descent = max(max_descent, h - dy)

        crop = img.crop(bbox)
        bitmap = crop.tobytes()
        assert len(bitmap) == w * h
        glyphs.append((code, h, w, min(255, max(1, adv)), dy, dx, bitmap))

    y_advance = max_ascent + max_descent
    out = bytearray()
    # 24-byte VLW header
    out += struct.pack(">6I", len(glyphs), 11, y_advance, 0, max_ascent, max_descent)
    # 28-byte glyph table
    for code, h, w, adv, dy, dx, _ in glyphs:
        out += struct.pack(
            ">IIIIiiI",
            code,
            h,
            w,
            adv,
            dy,
            dx,
            0,
        )
    # 8-bit alpha bitmaps
    for _, _, _, _, _, _, bm in glyphs:
        out += bm
    return bytes(out)


def fmt_array(name: str, data: bytes) -> str:
    lines = [f"const uint8_t {name}[{len(data)}] = {{"]
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i : i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    return "\n".join(lines)


def main():
    h_lines = [
        "/**",
        " * Auto-generated 8-bit anti-aliased LovyanGFX VLW smooth fonts.",
        " * Generated by tools/gen_smooth_fonts.py — DO NOT EDIT BY HAND.",
        " */",
        "#pragma once",
        "#include <stdint.h>",
        "",
        "struct SmoothFontPair {",
        "  const uint8_t *largeVlw;  /* ~64px native for Speed / Gear */",
        "  const uint8_t *smallVlw;  /* ~24px native for RPM / Widget / UI */",
        "};",
        "",
        "static constexpr uint8_t SMOOTH_FONT_BASE_ID = 8;",
        f"static constexpr uint8_t SMOOTH_FONT_COUNT = {len(FONTS)};",
        "",
        "const SmoothFontPair *getSmoothFontPair(uint8_t fontId);",
        "const uint8_t *getUiSmoothSmallFont();",
        "",
    ]

    cpp_lines = [
        '#include "smooth_fonts.h"',
        "",
    ]

    total = 0
    table_entries = []
    for name, path, weight, lpx, spx in FONTS:
        if not os.path.exists(path):
            raise FileNotFoundError(f"Missing TTF: {path}")
        l_data = build_vlw(path, lpx, weight, LARGE_CHARS)
        s_data = build_vlw(path, spx, weight, SMALL_CHARS)
        total += len(l_data) + len(s_data)
        print(f"  {name:16s}: large={len(l_data):6d} B ({lpx}px)  small={len(s_data):6d} B ({spx}px)")
        cpp_lines.append(fmt_array(f"kVlw_{name}_L", l_data))
        cpp_lines.append("")
        cpp_lines.append(fmt_array(f"kVlw_{name}_S", s_data))
        cpp_lines.append("")
        table_entries.append(f"  {{kVlw_{name}_L, kVlw_{name}_S}},")

    cpp_lines.append("static const SmoothFontPair kSmoothFonts[SMOOTH_FONT_COUNT] = {")
    cpp_lines.extend(table_entries)
    cpp_lines.append("};")
    cpp_lines.append("")
    cpp_lines.append("const SmoothFontPair *getSmoothFontPair(uint8_t fontId) {")
    cpp_lines.append("  if (fontId < SMOOTH_FONT_BASE_ID) return nullptr;")
    cpp_lines.append("  const uint8_t idx = (uint8_t)(fontId - SMOOTH_FONT_BASE_ID);")
    cpp_lines.append("  if (idx >= SMOOTH_FONT_COUNT) return &kSmoothFonts[0];")
    cpp_lines.append("  return &kSmoothFonts[idx];")
    cpp_lines.append("}")
    cpp_lines.append("")
    cpp_lines.append("const uint8_t *getUiSmoothSmallFont() { return kVlw_RobotoBold_S; }")
    cpp_lines.append("")

    with open(OUT_H, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(h_lines))
    with open(OUT_CPP, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(cpp_lines))

    print(f"Total VLW flash size: {total / 1024:.1f} KB across {len(FONTS)} smooth families.")


if __name__ == "__main__":
    main()
