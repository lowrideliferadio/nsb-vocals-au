import math, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

BASE = "/workspace/nsb-vocals"
img = Image.open(os.path.join(BASE, "ui_preview_v2.png")).convert("RGBA")

FONT_BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
FONT_MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"

def load_font(path, sz):
    return ImageFont.truetype(path, sz)

S = 2
disp_x, disp_y, disp_w, disp_h = 38 * S, 234 * S, 748 * S, 130 * S

d = ImageDraw.Draw(img)
# Deep obsidian smoked-glass interior (0px square corners)
d.rectangle([disp_x + 4, disp_y + 4, disp_x + disp_w - 4, disp_y + disp_h - 4], fill=(7, 10, 14, 255))

# Top telemetry header bar
hdr_y1 = disp_y + 44
d.rectangle([disp_x + 4, disp_y + 4, disp_x + disp_w - 4, hdr_y1], fill=(12, 16, 23, 255))
d.line([(disp_x + 4, hdr_y1), (disp_x + disp_w - 4, hdr_y1)], fill=(34, 42, 56, 255), width=2)

f_title   = load_font(FONT_BOLD, 17)
f_mono_sm = load_font(FONT_MONO, 15)
f_node    = load_font(FONT_BOLD, 14)

d.text((disp_x + 16, disp_y + 13), "VOCAL AI ANALYZER", font=f_title, fill=(86, 198, 238, 255))

ai_telem = "AI AGENT: LOCKED  |  PEAKS -3.6dB  |  HARSH 3.4kHz -2.8dB  |  MUD -3.1dB  |  SIB -3.4dB"
tbb = d.textbbox((0, 0), ai_telem, font=f_mono_sm)
d.text((disp_x + disp_w - 18 - (tbb[2] - tbb[0]), disp_y + 14), ai_telem, font=f_mono_sm, fill=(244, 176, 62, 255))

# Analyzer plot bounds
gx0, gy0 = disp_x + 56, hdr_y1 + 10
gx1, gy1 = disp_x + disp_w - 24, disp_y + disp_h - 32
gw, gh = gx1 - gx0, gy1 - gy0

def freq_to_x(f):
    t = (math.log10(f) - math.log10(30.0)) / (math.log10(20000.0) - math.log10(30.0))
    return gx0 + t * gw

def db_to_y(db):
    t = (12.0 - db) / 36.0
    return gy0 + max(0.0, min(1.0, t)) * gh

# Gridlines: Hz
for f, lbl in [(80, "80Hz"), (250, "250Hz"), (1000, "1k"), (3200, "3.2k"), (7000, "7k"), (12000, "12k")]:
    fx = freq_to_x(f)
    d.line([(fx, gy0), (fx, gy1)], fill=(26, 34, 46, 255), width=2)
    lbb = d.textbbox((0, 0), lbl, font=f_mono_sm)
    d.text((fx - (lbb[2]-lbb[0])*0.5, gy1 + 4), lbl, font=f_mono_sm, fill=(112, 126, 146, 255))

# Gridlines: dB
for db, lbl in [(12, "+12"), (0, "0"), (-12, "-12"), (-24, "-24")]:
    fy = db_to_y(db)
    col = (54, 66, 84, 255) if db == 0 else (24, 31, 42, 255)
    d.line([(gx0, fy), (gx1, fy)], fill=col, width=2 if db == 0 else 1)
    lbb = d.textbbox((0, 0), lbl, font=f_mono_sm)
    d.text((gx0 - 10 - (lbb[2]-lbb[0]), fy - 9), lbl, font=f_mono_sm, fill=(112, 126, 146, 255))

def eval_eq(freq):
    hpf_db   = -24.0 * (1.0 / (1.0 + (freq / 88.0) ** 3.6))
    demud_db = -3.6 * math.exp(-((math.log2(freq / 260.0)) / 0.55) ** 2)
    nasal_db = -1.4 * math.exp(-((math.log2(freq / 1300.0)) / 0.30) ** 2)
    harsh_db = -2.8 * math.exp(-((math.log2(freq / 3400.0)) / 0.26) ** 2)
    pres_db  =  2.2 * math.exp(-((math.log2(freq / 3200.0)) / 0.72) ** 2)
    deess_db = -3.4 * math.exp(-((math.log2(freq / 6800.0)) / 0.28) ** 2)
    air_db   =  2.4 * (1.0 / (1.0 + (9500.0 / freq) ** 2.6))
    return max(-23.5, min(11.5, hpf_db + demud_db + nasal_db + harsh_db + pres_db + deess_db + air_db))

spec_layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
sd = ImageDraw.Draw(spec_layer)
n_pts = 220
pre_poly = [(gx0, gy1)]
post_poly = [(gx0, gy1)]
eq_pts = []

for i in range(n_pts):
    t = i / (n_pts - 1)
    freq = 30.0 * ((20000.0 / 30.0) ** t)
    x = gx0 + t * gw
    eq_db = eval_eq(freq)
    eq_pts.append((x, db_to_y(eq_db)))

    vocal_env = (
        -18.0
        + 13.5 * math.exp(-((math.log2(freq / 190.0)) / 0.65) ** 2)
        + 10.0 * math.exp(-((math.log2(freq / 520.0)) / 0.70) ** 2)
        +  9.5 * math.exp(-((math.log2(freq / 1850.0)) / 0.80) ** 2)
        +  8.2 * math.exp(-((math.log2(freq / 3400.0)) / 0.35) ** 2)
        +  6.8 * math.exp(-((math.log2(freq / 6200.0)) / 0.55) ** 2)
        +  1.4 * math.sin(t * 42.0) + 0.9 * math.cos(t * 89.0)
    )
    pre_db  = max(-23.5, min(9.0, vocal_env + 4.0 * math.exp(-((math.log2(freq / 65.0)) / 0.7)**2) + 3.5 * math.exp(-((math.log2(freq / 250.0)) / 0.5)**2)))
    post_db = max(-23.5, min(9.0, vocal_env + eq_db * 0.45))
    pre_poly.append((x, db_to_y(pre_db)))
    post_poly.append((x, db_to_y(post_db)))

pre_poly.append((gx1, gy1))
post_poly.append((gx1, gy1))

sd.polygon(pre_poly,  fill=(68, 128, 198, 42))
sd.line(pre_poly[1:-1], fill=(86, 152, 224, 95), width=2)
sd.polygon(post_poly, fill=(0, 229, 153, 52))
sd.line(post_poly[1:-1], fill=(0, 229, 153, 150), width=2)

eq_fill = [(gx0, db_to_y(0.0))] + eq_pts + [(gx1, db_to_y(0.0))]
sd.polygon(eq_fill, fill=(242, 162, 48, 34))

glow_curve = Image.new("RGBA", img.size, (0, 0, 0, 0))
gcd = ImageDraw.Draw(glow_curve)
gcd.line(eq_pts, fill=(255, 168, 40, 210), width=10)
glow_curve = glow_curve.filter(ImageFilter.GaussianBlur(7))

# Dynamic HARSH red/magenta glow halo
hx = freq_to_x(3400.0)
hy = db_to_y(eval_eq(3400.0))
harsh_glow = Image.new("RGBA", img.size, (0, 0, 0, 0))
hgd = ImageDraw.Draw(harsh_glow)
hgd.ellipse([hx - 24, hy - 24, hx + 24, hy + 24], fill=(255, 46, 99, 175))
harsh_glow = harsh_glow.filter(ImageFilter.GaussianBlur(9))

img = Image.alpha_composite(img, spec_layer)
img = Image.alpha_composite(img, glow_curve)
img = Image.alpha_composite(img, harsh_glow)
d = ImageDraw.Draw(img)
d.line(eq_pts, fill=(255, 206, 98, 255), width=4)

# Standard curve node dots
for nf, nlbl, ncol, dx, dy in [
    (88,   "AI HPF 88Hz", (86, 198, 238), -52, -30),
    (260,  "DE-MUD",      (242, 162, 48), -26, -30),
    (6800, "DE-ESS",      (255, 150, 72), -26, -30),
]:
    nx_p = freq_to_x(nf)
    best = min(eq_pts, key=lambda p: abs(p[0] - nx_p))
    d.ellipse([best[0]-7, best[1]-7, best[0]+7, best[1]+7], fill=(10, 14, 20, 255), outline=(*ncol, 255), width=3)
    d.text((best[0] + dx, best[1] + dy), nlbl, font=f_node, fill=(*ncol, 245))

# Glowing HARSH dynamic node + crisp 0px square callout tag
d.ellipse([hx - 10, hy - 10, hx + 10, hy + 10], fill=(255, 46, 99, 255), outline=(255, 170, 194, 255), width=3)
d.ellipse([hx - 4, hy - 4, hx + 4, hy + 4], fill=(255, 235, 242, 255))

bw, bh = 192, 28
bx, by = int(hx - bw - 16), int(hy - 34)
d.rectangle([bx, by, bx + bw, by + bh], fill=(24, 10, 18, 235), outline=(255, 46, 99, 240), width=2)
d.text((bx + 10, by + 6), "HARSH 3.4k  -2.8dB", font=f_node, fill=(255, 128, 160, 255))

# Crisp 0px square AI Agent Diagnostic Summary badge (top-right of plot)
diag = "TAMING 3.4kHz HARSH + PEAKS"
dbb = d.textbbox((0, 0), diag, font=f_node)
pw = (dbb[2] - dbb[0]) + 22
px, py = int(gx1 - pw - 4), int(gy0 + 4)
d.rectangle([px, py, px + pw, py + 28], fill=(11, 17, 26, 225), outline=(46, 68, 94, 240), width=2)
d.text((px + 11, py + 6), diag, font=f_node, fill=(86, 198, 238, 255))

# Subtle glass glare streak across display
disp_glare = Image.new("RGBA", img.size, (0, 0, 0, 0))
dgd = ImageDraw.Draw(disp_glare)
dgd.polygon([(disp_x + 4, hdr_y1), (disp_x + 480, hdr_y1), (disp_x + 320, disp_y + disp_h - 4), (disp_x + 4, disp_y + disp_h - 4)],
            fill=(255, 255, 255, 9))
img = Image.alpha_composite(img, disp_glare)

out_path = os.path.join(BASE, "ui_preview_v3.png")
img.convert("RGB").save(out_path, "PNG", optimize=True)
print("Saved", out_path, img.size, os.path.getsize(out_path) // 1024, "KB")
