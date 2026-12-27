#!/usr/bin/env python3
"""Render exact 920x520 preview of the N.S.B Vocals boutique hardware AU UI."""
import math
from PIL import Image, ImageDraw, ImageFont, ImageFilter

S = 2  # 2x supersampling for crisp edges
W, H = 920 * S, 520 * S

def load_font(size, bold=True):
    paths = [
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    ]
    for p in paths:
        try:
            return ImageFont.truetype(p, int(size * S))
        except Exception:
            pass
    return ImageFont.load_default()

BG_OUTER = (12, 14, 18, 255)
PANEL_RECESS = (15, 18, 23, 255)
STEEL_BORDER = (46, 52, 64, 255)
STEEL_HI = (70, 79, 94, 255)
AMBER = (240, 160, 48, 255)
EMERALD = (0, 229, 153, 255)
CRIMSON = (255, 59, 59, 255)
CYAN = (56, 189, 248, 255)
TEXT_BRIGHT = (238, 241, 246, 255)
TEXT_DIM = (138, 148, 166, 255)

img = Image.new("RGBA", (W, H), BG_OUTER)
draw = ImageDraw.Draw(img, "RGBA")

# Main brushed gunmetal faceplate (x: 24..896)
for y in range(H):
    t = y / H
    r = int(27 * (1 - t) + 17 * t)
    g = int(31 * (1 - t) + 20 * t)
    b = int(38 * (1 - t) + 25 * t)
    if (y // S) % 6 == 0:
        r, g, b = min(255, r + 4), min(255, g + 4), min(255, b + 5)
    elif (y // S) % 3 == 0:
        r, g, b = max(0, r - 4), max(0, g - 4), max(0, b - 4)
    draw.line([(24 * S, y), (896 * S, y)], fill=(r, g, b, 255))

# Rack ears + hex screws
ear = 24 * S
draw.rectangle([0, 0, ear, H], fill=(11, 13, 17, 255))
draw.rectangle([W - ear, 0, W, H], fill=(11, 13, 17, 255))
draw.line([(ear, 0), (ear, H)], fill=STEEL_BORDER, width=S)
draw.line([(W - ear, 0), (W - ear, H)], fill=STEEL_BORDER, width=S)

def draw_hex_bolt(cx, cy):
    cx, cy = cx * S, cy * S
    r = 6 * S
    draw.ellipse([cx - r - S, cy - r - S, cx + r + S, cy + r + S], fill=(0, 0, 0, 190))
    draw.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(66, 74, 88, 255), outline=(28, 32, 40, 255), width=S)
    pts = [(cx + math.cos(2 * math.pi * i / 6) * 3 * S, cy + math.sin(2 * math.pi * i / 6) * 3 * S) for i in range(6)]
    draw.polygon(pts, fill=(10, 12, 16, 255))

for bx, by in [(12, 28), (12, 492), (908, 28), (908, 492)]:
    draw_hex_bolt(bx, by)
for sx, sy in [(6, 70), (6, 424), (902, 70), (902, 424)]:
    draw.rectangle([sx * S, sy * S, (sx + 12) * S, (sy + 26) * S], fill=(5, 6, 8, 255))

# Header bar
draw.rectangle([24 * S, 0, 896 * S, 76 * S], fill=(15, 18, 23, 255))
draw.rectangle([24 * S, 74 * S, 896 * S, 76 * S], fill=AMBER)

# Embed real NSBZ distressed Old English logo
logo = Image.open("/workspace/nsb-vocals/Assets/nsbz_logo.png").convert("RGBA")
lw, lh = logo.size
target_h = 60 * S
target_w = int(lw * (target_h / lh))
logo_rs = logo.resize((target_w, target_h), Image.Resampling.LANCZOS)
img.alpha_composite(logo_rs, (42 * S, 8 * S))

# Engraved VOCALS lettering beside logo
draw.text((154 * S, 16 * S), "VOCALS", font=load_font(24, True), fill=TEXT_BRIGHT)
draw.text((155 * S, 46 * S), "INSTANT VOCAL CLEANUP // AU", font=load_font(9.5, True), fill=AMBER)

# Preset selector (sharp 0px)
draw.text((386 * S, 12 * S), "PRESET", font=load_font(9, True), fill=TEXT_DIM)
draw.rectangle([386 * S, 28 * S, 584 * S, 60 * S], fill=PANEL_RECESS, outline=STEEL_BORDER, width=S)
draw.text((396 * S, 36 * S), "Instant Clean", font=load_font(12.5, True), fill=TEXT_BRIGHT)
draw.polygon([(565 * S, 41 * S), (573 * S, 41 * S), (569 * S, 47 * S)], fill=AMBER)

# AUTO MODE glowing square hardware switch (ON)
draw.rectangle([598 * S, 22 * S, 744 * S, 60 * S], fill=(0, 229, 153, 52), outline=EMERALD, width=2 * S)
draw.rectangle([605 * S, 34 * S, 619 * S, 48 * S], fill=(0, 229, 153, 85))
draw.rectangle([608 * S, 37 * S, 616 * S, 45 * S], fill=EMERALD)
draw.text((626 * S, 34 * S), "AUTO MODE", font=load_font(12, True), fill=TEXT_BRIGHT)

# BYPASS square hardware switch (OFF)
draw.rectangle([756 * S, 22 * S, 878 * S, 60 * S], fill=(16, 19, 24, 255), outline=STEEL_BORDER, width=S)
draw.rectangle([766 * S, 37 * S, 774 * S, 45 * S], fill=(42, 48, 58, 255))
draw.text((784 * S, 34 * S), "BYPASS", font=load_font(12, True), fill=TEXT_DIM)

# VU Meter Bay Frame
draw.rectangle([40 * S, 88 * S, 732 * S, 250 * S], fill=(18, 21, 27, 255), outline=STEEL_BORDER, width=S)

def draw_vu_meter(x, y, w, h, title, ticks, needle_norm):
    x0, y0, w0, h0 = x * S, y * S, w * S, h * S
    draw.rectangle([x0, y0, x0 + w0, y0 + h0], fill=(9, 11, 14, 255), outline=STEEL_BORDER, width=S)
    gx, gy, gw, gh = x0 + 5 * S, y0 + 5 * S, w0 - 10 * S, h0 - 10 * S

    # Warm-amber backlit bulb radial gradient
    vu_layer = Image.new("RGBA", (gw, gh), (74, 45, 13, 255))
    px = vu_layer.load()
    cx_b, cy_b = gw * 0.5, gh * 0.36
    max_d = math.hypot(gw * 0.62, gh * 0.78)
    for yy in range(gh):
        for xx in range(gw):
            d = min(1.0, math.hypot(xx - cx_b, yy - cy_b) / max_d)
            # center #F5CB7C -> mid #C98F3C -> edge #4A2D0D
            if d < 0.55:
                u = d / 0.55
                r = int(245 * (1 - u) + 201 * u)
                g = int(203 * (1 - u) + 143 * u)
                b = int(124 * (1 - u) + 60 * u)
            else:
                u = (d - 0.55) / 0.45
                r = int(201 * (1 - u) + 74 * u)
                g = int(143 * (1 - u) + 45 * u)
                b = int(60 * (1 - u) + 13 * u)
            px[xx, yy] = (r, g, b, 255)
    img.alpha_composite(vu_layer, (gx, gy))
    draw.rectangle([gx, gy, gx + gw, gy + gh], outline=(0, 0, 0, 95), width=2 * S)

    pivot_x = gx + gw * 0.5
    pivot_y = gy + gh + gh * 0.30
    arc_r = gh * 0.98
    start_a, end_a = -0.68, 0.68
    zero_a = start_a + 0.78 * (end_a - start_a)

    # Arcs
    def arc_pts(a0, a1, steps=40):
        return [(pivot_x + math.cos(a0 + (a1 - a0) * i / steps - math.pi / 2) * arc_r,
                 pivot_y + math.sin(a0 + (a1 - a0) * i / steps - math.pi / 2) * arc_r) for i in range(steps + 1)]

    draw.line(arc_pts(start_a, zero_a), fill=(28, 20, 10, 255), width=int(2.2 * S))
    draw.line(arc_pts(zero_a, end_a, 14), fill=(184, 29, 24, 255), width=int(3.6 * S))

    f_tick = load_font(10, True)
    for norm, lbl, is_red in ticks:
        a = start_a + norm * (end_a - start_a) - math.pi / 2
        col = (184, 29, 24, 255) if is_red else (28, 20, 10, 255)
        draw.line([(pivot_x + math.cos(a) * (arc_r - 5 * S), pivot_y + math.sin(a) * (arc_r - 5 * S)),
                   (pivot_x + math.cos(a) * (arc_r + 6 * S), pivot_y + math.sin(a) * (arc_r + 6 * S))],
                  fill=col, width=int(1.6 * S))
        lx = pivot_x + math.cos(a) * (arc_r + 16 * S)
        ly = pivot_y + math.sin(a) * (arc_r + 16 * S)
        bb = draw.textbbox((0, 0), lbl, font=f_tick)
        draw.text((lx - (bb[2] - bb[0]) / 2, ly - (bb[3] - bb[1]) / 2), lbl, font=f_tick, fill=col)

    f_vu = load_font(18, True)
    bb = draw.textbbox((0, 0), "VU", font=f_vu)
    draw.text((gx + (gw - (bb[2] - bb[0])) / 2, gy + gh * 0.48), "VU", font=f_vu, fill=(35, 23, 11, 225))
    f_t = load_font(9.5, True)
    bb2 = draw.textbbox((0, 0), title, font=f_t)
    draw.text((gx + (gw - (bb2[2] - bb2[0])) / 2, gy + gh - 20 * S), title, font=f_t, fill=(35, 23, 11, 225))

    # Needle clipped inside glass
    na = start_a + needle_norm * (end_a - start_a) - math.pi / 2
    nx = pivot_x + math.cos(na) * (arc_r + 5 * S)
    ny = pivot_y + math.sin(na) * (arc_r + 5 * S)
    # Find intersection with bottom of glass
    t_bot = (gy + gh - pivot_y) / (ny - pivot_y)
    bx0 = pivot_x + (nx - pivot_x) * t_bot
    by0 = gy + gh
    draw.line([(bx0 + 2 * S, by0), (nx + 2 * S, ny + 2 * S)], fill=(0, 0, 0, 75), width=int(2.2 * S))
    draw.line([(bx0, by0), (nx, ny)], fill=(20, 13, 6, 255), width=2 * S)
    tx0 = pivot_x + math.cos(na) * (arc_r - 14 * S)
    ty0 = pivot_y + math.sin(na) * (arc_r - 14 * S)
    draw.line([(tx0, ty0), (nx, ny)], fill=(201, 36, 26, 255), width=2 * S)

    # Bottom pivot cap + glass top glare
    draw.rectangle([gx + gw // 2 - 24 * S, gy + gh - 8 * S, gx + gw // 2 + 24 * S, gy + gh], fill=(18, 21, 26, 255))
    glare = Image.new("RGBA", (gw, int(gh * 0.40)), (255, 255, 255, 0))
    gp = glare.load()
    for yy in range(glare.height):
        a_val = int(40 * (1.0 - yy / glare.height))
        for xx in range(gw):
            gp[xx, yy] = (255, 255, 255, a_val)
    img.alpha_composite(glare, (gx, gy))

gr_ticks = [(0.06, "-16", False), (0.22, "-12", False), (0.38, "-8", False),
            (0.54, "-4", False), (0.66, "-2", False), (0.78, "0", True), (0.92, "+2", True)]
out_ticks = [(0.06, "-20", False), (0.24, "-10", False), (0.40, "-7", False),
             (0.54, "-5", False), (0.66, "-3", False), (0.78, "0", True), (0.92, "+3", True)]

# Show realistic live vocal session readings (-5 dB GR on left VU, -1.5 VU on right VU)
draw_vu_meter(50, 98, 330, 142, "GAIN REDUCTION", gr_ticks, 0.56)
draw_vu_meter(392, 98, 330, 142, "OUTPUT LEVEL", out_ticks, 0.72)

# Telemetry & Activity LED Strip (y: 258..296)
draw.rectangle([40 * S, 258 * S, 732 * S, 296 * S], fill=PANEL_RECESS, outline=STEEL_BORDER, width=S)
leds = [
    (48,  "AUTO LOCK", 1.0,  EMERALD),
    (150, "GATE OPEN", 1.0,  EMERALD),
    (242, "DE-MUD",    0.85, AMBER),
    (320, "DE-ESS",    0.65, AMBER),
    (398, "COMP GR",   0.80, AMBER),
    (480, "ECHO",      0.10, CYAN),
]
f_led = load_font(9.5, True)
for lx, lbl, inten, col in leds:
    x0, y0 = (lx + 4) * S, 273 * S
    if inten > 0.15:
        draw.rectangle([x0 - 3 * S, y0 - 3 * S, x0 + 11 * S, y0 + 11 * S], fill=(col[0], col[1], col[2], int(80 * inten)))
        draw.rectangle([x0, y0, x0 + 8 * S, y0 + 8 * S], fill=col)
    else:
        draw.rectangle([x0, y0, x0 + 8 * S, y0 + 8 * S], fill=(col[0] // 5, col[1] // 5, col[2] // 5, 255))
    draw.rectangle([x0, y0, x0 + 8 * S, y0 + 8 * S], outline=(0, 0, 0, 160), width=S)
    draw.text(((lx + 16) * S, 271 * S), lbl, font=f_led, fill=TEXT_BRIGHT if inten > 0.15 else TEXT_DIM)

draw.line([(550 * S, 264 * S), (550 * S, 290 * S)], fill=STEEL_BORDER, width=S)
draw.text((564 * S, 271 * S), "HPF 85Hz  |  FLOOR -52 dB", font=load_font(10, True), fill=AMBER)

# Section Boxes: CLEANUP STAGE & DYNAMICS & ECHO
def draw_section_box(x, y, w, h, title, bar_col=AMBER):
    draw.rectangle([x * S, y * S, (x + w) * S, (y + h) * S], fill=(19, 22, 28, 255), outline=STEEL_BORDER, width=S)
    draw.rectangle([(x + 1) * S, (y + 1) * S, (x + w - 1) * S, (y + 23) * S], fill=(27, 32, 41, 255))
    draw.rectangle([(x + 1) * S, (y + 1) * S, (x + 4) * S, (y + 23) * S], fill=bar_col)
    draw.text(((x + 10) * S, (y + 6) * S), title, font=load_font(10, True), fill=TEXT_DIM)

draw_section_box(40,  306, 340, 198, "CLEANUP STAGE",   AMBER)
draw_section_box(392, 306, 340, 198, "DYNAMICS & ECHO", AMBER)
draw_section_box(744,  88, 138, 416, "LIGHT METERS",    EMERALD)

# 6 Machined Knurled Rotary Knobs
def draw_knob(cx, top_y, title, norm, val_str):
    f_lbl = load_font(11.5, True)
    bb = draw.textbbox((0, 0), title, font=f_lbl)
    draw.text((cx * S - (bb[2] - bb[0]) / 2, top_y * S), title, font=f_lbl, fill=TEXT_BRIGHT)

    kx, ky = cx * S, (top_y + 66) * S
    rad = 36 * S
    start_a = math.pi * 1.25
    end_a = math.pi * 2.75
    ang = start_a + norm * (end_a - start_a)

    # Radial ticks
    for i in range(21):
        t = i / 20.0
        a = start_a + t * (end_a - start_a) - math.pi / 2
        major = (i % 5 == 0)
        r0 = rad + 4 * S
        r1 = rad + (10 if major else 7) * S
        lit = (t <= norm + 0.001)
        col = AMBER if lit else (70, 79, 94, 175 if major else 100)
        draw.line([(kx + math.cos(a) * r0, ky + math.sin(a) * r0),
                   (kx + math.cos(a) * r1, ky + math.sin(a) * r1)],
                  fill=col, width=int((1.8 if major else 1.1) * S))

    # Value arc
    def k_arc(a0, a1, steps=36):
        return [(kx + math.cos(a0 + (a1 - a0) * i / steps - math.pi / 2) * (rad + 1.5 * S),
                 ky + math.sin(a0 + (a1 - a0) * i / steps - math.pi / 2) * (rad + 1.5 * S)) for i in range(steps + 1)]
    draw.line(k_arc(start_a, end_a), fill=(35, 40, 48, 255), width=int(2.5 * S))
    if norm > 0.001:
        draw.line(k_arc(start_a, ang), fill=(240, 160, 48, 75), width=5 * S)
        draw.line(k_arc(start_a, ang), fill=AMBER, width=int(2.5 * S))

    # Drop shadow + knurled outer ring + brushed cap
    draw.ellipse([kx - rad + 2 * S, ky - rad + 4 * S, kx + rad + 2 * S, ky + rad + 4 * S], fill=(0, 0, 0, 165))
    draw.ellipse([kx - rad, ky - rad, kx + rad, ky + rad], fill=(42, 47, 56, 255), outline=(22, 25, 31, 255), width=S)
    for i in range(28):
        ka = 2 * math.pi * i / 28.0
        col = (0, 0, 0, 115) if i % 2 == 0 else (255, 255, 255, 22)
        draw.line([(kx + math.cos(ka) * rad * 0.80, ky + math.sin(ka) * rad * 0.80),
                   (kx + math.cos(ka) * rad * 0.98, ky + math.sin(ka) * rad * 0.98)], fill=col, width=int(1.2 * S))

    cap_r = rad * 0.76
    draw.ellipse([kx - cap_r, ky - cap_r, kx + cap_r, ky + cap_r], fill=(32, 37, 45, 255), outline=(82, 91, 107, 155), width=S)

    pa = ang - math.pi / 2
    px0, py0 = kx + math.cos(pa) * cap_r * 0.25, ky + math.sin(pa) * cap_r * 0.25
    px1, py1 = kx + math.cos(pa) * cap_r * 0.90, ky + math.sin(pa) * cap_r * 0.90
    draw.line([(px0, py0), (px1, py1)], fill=(240, 160, 48, 95), width=5 * S)
    draw.line([(px0, py0), (px1, py1)], fill=AMBER, width=int(2.4 * S))

    # Sharp 0px digital readout box
    rx, ry, rw, rh = (cx - 34) * S, (top_y + 118) * S, 68 * S, 22 * S
    draw.rectangle([rx, ry, rx + rw, ry + rh], fill=PANEL_RECESS, outline=STEEL_BORDER, width=S)
    f_val = load_font(11, True)
    bbv = draw.textbbox((0, 0), val_str, font=f_val)
    draw.text((rx + (rw - (bbv[2] - bbv[0])) / 2, ry + (rh - (bbv[3] - bbv[1])) / 2 - S), val_str, font=f_val, fill=AMBER)

knobs = [
    (100, "CLEAN",  0.55, "55%"),
    (210, "GATE",   0.35, "35%"),
    (320, "DE-ESS", 0.42, "42%"),
    (452, "COMP",   0.45, "45%"),
    (562, "ECHO",   0.00, "0%"),
    (672, "OUT",    0.50, "0.0 dB"),
]
for cx, title, norm, val_str in knobs:
    draw_knob(cx, 342, title, norm, val_str)

# Dual Tall 28-Segment LED Light Meters (IN & OUT)
def draw_led_bar(x, y, w, h, label, lit_segs, peak_seg):
    f_m = load_font(10.5, True)
    bb = draw.textbbox((0, 0), label, font=f_m)
    draw.text(((x + w / 2) * S - (bb[2] - bb[0]) / 2, y * S), label, font=f_m, fill=TEXT_DIM)

    bx, by, bw, bh = (x + 2) * S, (y + 18) * S, (w - 4) * S, (h - 18) * S
    draw.rectangle([bx, by, bx + bw, by + bh], fill=(8, 10, 13, 255), outline=STEEL_BORDER, width=S)

    ix, iy, iw, ih = bx + 4 * S, by + 4 * S, bw - 8 * S, bh - 8 * S
    num_segs = 28
    gap = 2 * S
    seg_h = (ih - gap * (num_segs - 1)) / num_segs
    for i in range(num_segs):
        sy = iy + ih - (i + 1) * seg_h - i * gap
        col = CRIMSON if i >= 24 else (AMBER if i >= 18 else EMERALD)
        is_lit = (i < lit_segs) or (i == peak_seg)
        if is_lit:
            draw.rectangle([ix - 1.5 * S, sy - S, ix + iw + 1.5 * S, sy + seg_h + S], fill=(col[0], col[1], col[2], 70))
            draw.rectangle([ix, sy, ix + iw, sy + seg_h], fill=col)
        else:
            draw.rectangle([ix, sy, ix + iw, sy + seg_h], fill=(col[0] // 9, col[1] // 9, col[2] // 9, 255))

draw_led_bar(754, 118, 42, 376, "IN",  21, 23)
draw_led_bar(830, 118, 42, 376, "OUT", 24, 26)

# Center dB scale between LED bars
f_sc = load_font(9, True)
for lbl, norm in [("0", 1.0), ("-6", 0.88), ("-12", 0.77), ("-24", 0.55), ("-36", 0.33), ("-48", 0.11)]:
    ly = (136 + (1.0 - norm) * 356 - 5) * S
    bb = draw.textbbox((0, 0), lbl, font=f_sc)
    draw.text((813 * S - (bb[2] - bb[0]) / 2, ly), lbl, font=f_sc, fill=TEXT_DIM)

final_img = img.resize((920, 520), Image.Resampling.LANCZOS)
final_img.save("/workspace/nsb-vocals/ui_preview.png")
print("Saved /workspace/nsb-vocals/ui_preview.png:", final_img.size)
