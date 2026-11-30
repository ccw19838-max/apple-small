#!/usr/bin/env python3
"""Generate cute apple face animations — white background, big round eyes, simple style.

Eye animations: 125x80, auto-mirrored on device.
Mouth animations: 125x60, not mirrored.
White background, dark outline style — cute cartoon face.
"""

from __future__ import annotations

import math
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

from PIL import Image, ImageDraw

from convert_echoear_gif_to_eaf import build_eaf


ROOT = Path(__file__).resolve().parents[1]
GIF_DIR = ROOT / "scripts" / "apple_emotes"
EAF_DIR = ROOT / "main" / "boards" / "echoear" / "assets" / "emoji_large"
PREVIEW_PATH = ROOT / "docs" / "apple_emotes_preview.png"

EYE_W = 125
EYE_H = 80
MOUTH_W = 125
MOUTH_H = 60
FPS = 8
SCALE = 3

# White background, dark outlines
WHITE = (255, 255, 255)
BLACK = (40, 40, 40)
GRAY = (120, 120, 120)
PINK = (255, 130, 150)
BLUE = (100, 180, 255)
RED = (220, 60, 60)

# Eye center
EX = 62
EY = 40

# Mouth center
MX = 62
MY = 30


def ease(v: float) -> float:
    return 0.5 - 0.5 * math.cos(math.pi * max(0.0, min(1.0, v)))

def pingpong(t: float) -> float:
    return 1.0 - abs(2.0 * t - 1.0)

def s(v: float) -> int:
    return int(round(v * SCALE))

def ellipse(draw, x0, y0, x1, y1, fill=None, outline=None, width=1):
    draw.ellipse((s(x0), s(y0), s(x1), s(y1)), fill=fill, outline=outline, width=s(width))

def line(draw, points, fill, width):
    draw.line([(s(x), s(y)) for x, y in points], fill=fill, width=s(width), joint="curve")

def arc(draw, x0, y0, x1, y1, start, end, fill, width):
    draw.arc((s(x0), s(y0), s(x1), s(y1)), start=start, end=end, fill=fill, width=s(width))


# === Eye functions ===

def eye_open_big(draw, cx, cy, r=18):
    """Big round cartoon eye with pupil and highlight"""
    # White sclera with dark outline
    ellipse(draw, cx - r, cy - r, cx + r, cy + r, fill=WHITE, outline=BLACK, width=2)
    # Big dark pupil
    pr = int(r * 0.55)
    ellipse(draw, cx - pr, cy - pr + 2, cx + pr, cy + pr + 2, fill=BLACK)
    # White highlight (top-left)
    hr = int(r * 0.22)
    ellipse(draw, cx - hr - 3, cy - hr - 4, cx + hr - 3, cy + hr - 4, fill=WHITE)

def eye_closed_happy(draw, cx, cy, r=18):
    """Closed happy eye — upside-down U shape"""
    arc(draw, cx - r, cy - r, cx + r, cy + r, 200, 340, BLACK, 3)

def eye_half(draw, cx, cy, r=18):
    """Half-closed eye"""
    # Draw lower half as filled, upper as outline only
    arc(draw, cx - r, cy - r, cx + r, cy + r, 180, 360, BLACK, 2)
    # Eyelid covering top half
    ellipse(draw, cx - r - 2, cy - r - 4, cx + r + 2, cy + 2, fill=WHITE)
    # Small pupil visible at bottom
    pr = int(r * 0.35)
    ellipse(draw, cx - pr, cy + 2, cx + pr, cy + pr + 4, fill=BLACK)

def eye_wink(draw, cx, cy):
    """Winking eye — > shape"""
    line(draw, [(cx - 10, cy - 6), (cx + 8, cy), (cx - 10, cy + 6)], BLACK, 3)

def eye_sad(draw, cx, cy, r=18):
    """Sad eye — slightly smaller, with sad brow"""
    eye_open_big(draw, cx, cy, r - 2)

def eye_angry(draw, cx, cy, r=18):
    """Angry eye"""
    eye_open_big(draw, cx, cy, r - 2)

def brow_sad(draw, cx, cy, w=16):
    """Sad eyebrow — tilted"""
    line(draw, [(cx - w/2, cy - 3), (cx + w/2, cy + 3)], BLACK, 2)

def brow_angry(draw, cx, cy, w=16):
    """Angry eyebrow — V shape"""
    line(draw, [(cx - w/2, cy + 3), (cx, cy - 5), (cx + w/2, cy + 3)], BLACK, 3)

def tear(draw, cx, cy):
    """Tear drop"""
    ellipse(draw, cx - 3, cy, cx + 3, cy + 10, fill=BLUE)

def sparkle(draw, cx, cy, size=6):
    """Sparkle/star"""
    line(draw, [(cx - size, cy), (cx + size, cy)], BLACK, 2)
    line(draw, [(cx, cy - size), (cx, cy + size)], BLACK, 2)

def question_mark(draw, cx, cy):
    """Question mark"""
    arc(draw, cx - 6, cy - 10, cx + 6, cy + 2, 205, 35, BLACK, 3)
    line(draw, [(cx + 1, cy + 2), (cx + 1, cy + 8)], BLACK, 3)
    ellipse(draw, cx - 2, cy + 10, cx + 2, cy + 14, fill=BLACK)

def zzz(draw, cx, cy, offset=0):
    """Sleep Z"""
    z = 7
    line(draw, [(cx, cy + offset), (cx + z, cy + offset), (cx, cy + z + offset), (cx + z, cy + z + offset)], GRAY, 2)


# === Mouth functions ===

def mouth_smile(draw, cx, cy, w=20):
    """Simple smile arc"""
    arc(draw, cx - w/2, cy - 4, cx + w/2, cy + 12, 20, 160, BLACK, 3)

def mouth_frown(draw, cx, cy, w=16):
    """Frown arc"""
    arc(draw, cx - w/2, cy + 4, cx + w/2, cy + 18, 200, 340, BLACK, 3)

def mouth_open(draw, cx, cy, r=6):
    """Open mouth — small circle"""
    ellipse(draw, cx - r, cy - r, cx + r, cy + r, fill=BLACK)

def mouth_tongue(draw, cx, cy, w=20):
    """Smile with tongue"""
    arc(draw, cx - w/2, cy - 4, cx + w/2, cy + 12, 20, 160, BLACK, 3)
    ellipse(draw, cx + 2, cy + 6, cx + 10, cy + 14, fill=PINK)


# === Eye animations ===

def eye_neutral_fn(draw, frame, total):
    t = frame / total
    blink1 = abs(t - 0.25) < 0.10
    blink2 = abs(t - 0.75) < 0.10
    dx = math.sin(t * math.tau) * 1.5
    if blink1 or blink2:
        eye_closed_happy(draw, EX, EY)
    else:
        eye_open_big(draw, EX + dx, EY)

def eye_happy_fn(draw, frame, total):
    t = frame / total
    bounce = math.sin(t * math.tau) * 2
    eye_closed_happy(draw, EX, EY + bounce)

def eye_sad_fn(draw, frame, total):
    t = frame / total
    droop = math.sin(t * math.tau) * 1.5
    brow_sad(draw, EX, EY - 18 + droop)
    eye_sad(draw, EX, EY)
    tear(draw, EX + 16, EY + 10 + 6 * pingpong(t))

def eye_cry_fn(draw, frame, total):
    t = frame / total
    brow_sad(draw, EX, EY - 18)
    eye_closed_happy(draw, EX, EY)
    for i, dy in enumerate((12, 26)):
        ty = EY + dy + ((frame * 3 + i * 8) % 18)
        tear(draw, EX + 14 + i * 5, ty)

def eye_angry_fn(draw, frame, total):
    t = frame / total
    shake = math.sin(t * math.tau * 2) * 2
    brow_angry(draw, EX, EY - 16 + shake)
    eye_angry(draw, EX, EY)

def eye_confused_fn(draw, frame, total):
    t = frame / total
    tilt = math.sin(t * math.tau) * 2
    eye_open_big(draw, EX - tilt, EY, 16)
    question_mark(draw, EX + 24, EY - 14 + math.sin(t * math.tau) * 2)

def eye_shocked_fn(draw, frame, total):
    t = frame / total
    pop = 1 + 0.12 * pingpong(t)
    eye_open_big(draw, EX, EY, int(20 * pop))

def eye_sleepy_fn(draw, frame, total):
    t = frame / total
    breath = math.sin(t * math.tau)
    eye_half(draw, EX, EY + breath)
    zzz(draw, EX + 20, EY - 16 - pingpong(t) * 5)
    zzz(draw, EX + 28, EY - 24 - pingpong((t + 0.3) % 1) * 5)

def eye_wink_fn(draw, frame, total):
    t = frame / total
    eye_closed_happy(draw, EX - 14, EY)
    eye_wink(draw, EX + 14, EY)
    sparkle(draw, EX + 26, EY - 12, 5 + 3 * pingpong(t))

def eye_question_fn(draw, frame, total):
    t = frame / total
    eye_open_big(draw, EX, EY, 16)
    question_mark(draw, EX, EY - 20 + math.sin(t * math.tau) * 2)

def eye_tired_fn(draw, frame, total):
    t = frame / total
    wobble = math.sin(t * math.tau) * 1.5
    line(draw, [(EX - 14, EY - 16 + wobble), (EX - 4, EY - 12 + wobble),
                (EX + 6, EY - 16 + wobble), (EX + 14, EY - 12 + wobble)], GRAY, 2)
    eye_half(draw, EX, EY)

def eye_look_left_fn(draw, frame, total):
    t = frame / total
    dx = -5 + math.sin(t * math.tau) * 1
    eye_open_big(draw, EX + dx, EY)

def eye_look_right_fn(draw, frame, total):
    t = frame / total
    dx = 5 + math.sin(t * math.tau) * 1
    eye_open_big(draw, EX + dx, EY)

def eye_look_around_fn(draw, frame, total):
    t = frame / total
    dx = math.sin(t * math.tau) * 5
    dy = math.sin(t * math.tau * 2) * 2
    eye_open_big(draw, EX + dx, EY + dy)


# === Mouth animations ===

def mouth_smile_fn(draw, frame, total):
    mouth_smile(draw, MX, MY)

def mouth_frown_fn(draw, frame, total):
    t = frame / total
    bob = math.sin(t * math.tau) * 1
    mouth_frown(draw, MX, MY + bob)

def mouth_open_fn(draw, frame, total):
    t = frame / total
    pop = 1 + 0.1 * pingpong(t)
    mouth_open(draw, MX, MY, int(5 * pop))

def mouth_tongue_fn(draw, frame, total):
    t = frame / total
    bob = math.sin(t * math.tau) * 1
    mouth_tongue(draw, MX, MY + bob)


# === Specs ===

@dataclass(frozen=True)
class EyeSpec:
    name: str
    eaf_name: str
    frame_count: int
    draw: Callable

@dataclass(frozen=True)
class MouthSpec:
    name: str
    eaf_name: str
    frame_count: int
    draw: Callable


EYE_SPECS = [
    EyeSpec("neutral",     "eye_neutral.eaf",     48, eye_neutral_fn),
    EyeSpec("happy",       "eye_happy.eaf",       28, eye_happy_fn),
    EyeSpec("sad",         "eye_sad.eaf",          32, eye_sad_fn),
    EyeSpec("cry",         "eye_cry.eaf",          30, eye_cry_fn),
    EyeSpec("angry",       "eye_angry.eaf",        24, eye_angry_fn),
    EyeSpec("confused",    "eye_confused.eaf",     28, eye_confused_fn),
    EyeSpec("shocked",     "eye_shocked.eaf",      20, eye_shocked_fn),
    EyeSpec("sleepy",      "eye_sleepy.eaf",       40, eye_sleepy_fn),
    EyeSpec("wink",        "eye_wink.eaf",         20, eye_wink_fn),
    EyeSpec("question",    "eye_question.eaf",     28, eye_question_fn),
    EyeSpec("tired",       "eye_tired.eaf",        32, eye_tired_fn),
    EyeSpec("look_left",   "eye_look_left.eaf",    22, eye_look_left_fn),
    EyeSpec("look_right",  "eye_look_right.eaf",   22, eye_look_right_fn),
    EyeSpec("look_around", "eye_look_around.eaf",  36, eye_look_around_fn),
]

MOUTH_SPECS = [
    MouthSpec("smile",  "mouth_smile.eaf",  20, mouth_smile_fn),
    MouthSpec("frown",  "mouth_frown.eaf",  24, mouth_frown_fn),
    MouthSpec("open",   "mouth_open.eaf",   20, mouth_open_fn),
    MouthSpec("tongue", "mouth_tongue.eaf", 24, mouth_tongue_fn),
]


def draw_frame(spec, frame, w, h):
    canvas = Image.new("RGB", (w * SCALE, h * SCALE), WHITE)
    draw = ImageDraw.Draw(canvas)
    spec.draw(draw, frame, spec.frame_count)
    return canvas.resize((w, h), Image.Resampling.LANCZOS)


def save_gif(spec, w, h, gif_dir):
    frames = [draw_frame(spec, i, w, h) for i in range(spec.frame_count)]
    gif_dir.mkdir(parents=True, exist_ok=True)
    gif_path = gif_dir / f"{spec.name}.gif"
    frames[0].save(gif_path, save_all=True, append_images=frames[1:],
                   duration=int(1000 / FPS), loop=0, disposal=2, optimize=False)
    return gif_path


def save_preview():
    tile_w, tile_h = EYE_W, EYE_H + MOUTH_H
    cols, rows = 4, 4
    sheet = Image.new("RGB", (tile_w * cols, tile_h * rows), (240, 240, 240))
    for i, spec in enumerate(EYE_SPECS[:cols * rows]):
        eye_frame = draw_frame(spec, max(1, spec.frame_count // 3), EYE_W, EYE_H)
        mouth_spec = MOUTH_SPECS[0]
        mouth_frame = draw_frame(mouth_spec, 1, MOUTH_W, MOUTH_H)
        x = (i % cols) * tile_w
        y = (i // cols) * tile_h
        sheet.paste(eye_frame, (x, y))
        sheet.paste(mouth_frame, (x, y + EYE_H))
    PREVIEW_PATH.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(PREVIEW_PATH)


def main():
    EAF_DIR.mkdir(parents=True, exist_ok=True)
    eye_gif_dir = GIF_DIR / "eyes"
    mouth_gif_dir = GIF_DIR / "mouths"

    print("=== Eye animations ===")
    for spec in EYE_SPECS:
        gif_path = save_gif(spec, EYE_W, EYE_H, eye_gif_dir)
        eaf_path = EAF_DIR / spec.eaf_name
        frames, size = build_eaf(gif_path, eaf_path, EYE_W, EYE_H, 32, "contain", WHITE)
        print(f"  {spec.name:12s} -> {spec.eaf_name:24s} ({frames} frames, {size} bytes)")

    print("\n=== Mouth animations ===")
    for spec in MOUTH_SPECS:
        gif_path = save_gif(spec, MOUTH_W, MOUTH_H, mouth_gif_dir)
        eaf_path = EAF_DIR / spec.eaf_name
        frames, size = build_eaf(gif_path, eaf_path, MOUTH_W, MOUTH_H, 32, "contain", WHITE)
        print(f"  {spec.name:12s} -> {spec.eaf_name:24s} ({frames} frames, {size} bytes)")

    save_preview()
    print(f"\npreview -> {PREVIEW_PATH.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
