#!/usr/bin/env python3
"""Convert a GIF into an EchoEar-compatible EAF animation.

This script targets the EAF format consumed by `main/display/emote_display.cc`.
It generates one EAF file containing multiple frames, with each frame stored as:
  - 8-bit indexed color
  - per-frame palette
  - block-based RAW or RLE payload (the smaller one wins per block)

The generated file is suitable for EchoEar eye animations such as `Happy.eaf`.
"""

from __future__ import annotations

import argparse
import math
import struct
from pathlib import Path
from typing import Iterable

from PIL import Image, ImageOps, ImageSequence


CONTAINER_MAGIC = b"\x89EAF"
FRAME_HEAD_MAGIC = b"ZZ"
FRAME_FORMAT = b"_S"
FRAME_RESERVED = b"\x00"
FRAME_VERSION = b"\x00" * 5 + b"\x01"

ENCODING_RLE = 0
ENCODING_RAW = 5
BIT_DEPTH_8 = 8


def _parse_color(value: str) -> tuple[int, int, int]:
    parts = [item.strip() for item in value.split(",")]
    if len(parts) != 3:
        raise argparse.ArgumentTypeError("background must be in R,G,B format")
    try:
        rgb = tuple(int(item) for item in parts)
    except ValueError as exc:
        raise argparse.ArgumentTypeError("background must contain integers") from exc
    if any(channel < 0 or channel > 255 for channel in rgb):
        raise argparse.ArgumentTypeError("background channel must be in 0..255")
    return rgb  # type: ignore[return-value]


def _resample_filter() -> int:
    try:
        return Image.Resampling.LANCZOS  # Pillow >= 9.1
    except AttributeError:
        return Image.LANCZOS


def _quantize_method() -> int:
    quantize = getattr(Image, "Quantize", None)
    if quantize is not None:
        return quantize.MEDIANCUT
    return Image.MEDIANCUT


def _dither_method() -> int:
    dither = getattr(Image, "Dither", None)
    if dither is not None:
        return dither.NONE
    return Image.NONE


def _scale_frame(
    frame: Image.Image,
    width: int,
    height: int,
    resize_mode: str,
    background: tuple[int, int, int],
) -> Image.Image:
    rgba = frame.convert("RGBA")
    canvas = Image.new("RGBA", (width, height), (*background, 255))

    if resize_mode == "cover":
        resized = ImageOps.cover(
            rgba,
            (width, height),
            method=_resample_filter(),
        )
        # Center crop to exact size
        w, h = resized.size
        left = (w - width) // 2
        top = (h - height) // 2
        resized = resized.crop((left, top, left + width, top + height))
        canvas.alpha_composite(resized)
        return canvas.convert("RGB")

    resized = ImageOps.contain(rgba, (width, height), method=_resample_filter())
    x = (width - resized.width) // 2
    y = (height - resized.height) // 2
    canvas.alpha_composite(resized, (x, y))
    return canvas.convert("RGB")


def _image_to_palette_frame(image: Image.Image) -> tuple[bytes, bytes]:
    paletted = image.quantize(colors=256, method=_quantize_method(), dither=_dither_method())
    palette = paletted.getpalette() or []

    palette_bytes = bytearray()
    for index in range(256):
        base = index * 3
        if base + 2 < len(palette):
            red = palette[base]
            green = palette[base + 1]
            blue = palette[base + 2]
            # Background (black) gets alpha=0, others get alpha=255
            brightness = (red + green + blue) / 3
            alpha = 0 if brightness < 10 else 255
        else:
            red = green = blue = 0
            alpha = 0
        # EAF palette stores B, G, R, A.
        palette_bytes.extend((blue, green, red, alpha))

    return paletted.tobytes(), bytes(palette_bytes)


def _encode_rle(data: bytes) -> bytes:
    if not data:
        return b""

    encoded = bytearray()
    index = 0
    length = len(data)
    while index < length:
        value = data[index]
        run = 1
        while index + run < length and data[index + run] == value and run < 255:
            run += 1
        encoded.extend((run, value))
        index += run
    return bytes(encoded)


def _build_blocks(index_bytes: bytes, width: int, height: int, block_height: int) -> list[bytes]:
    blocks: list[bytes] = []
    for block_index in range(math.ceil(height / block_height)):
        start_row = block_index * block_height
        row_count = min(block_height, height - start_row)
        start = start_row * width
        end = start + row_count * width
        raw_block = index_bytes[start:end]
        rle_block = _encode_rle(raw_block)

        if len(rle_block) < len(raw_block):
            blocks.append(bytes([ENCODING_RLE]) + rle_block)
        else:
            blocks.append(bytes([ENCODING_RAW]) + raw_block)
    return blocks


def _build_frame(
    frame: Image.Image,
    width: int,
    height: int,
    block_height: int,
    resize_mode: str,
    background: tuple[int, int, int],
) -> bytes:
    processed = _scale_frame(frame, width, height, resize_mode, background)
    index_bytes, palette_bytes = _image_to_palette_frame(processed)
    blocks = _build_blocks(index_bytes, width, height, block_height)

    frame_body = bytearray()
    frame_body.extend(FRAME_FORMAT)
    frame_body.extend(FRAME_RESERVED)
    frame_body.extend(FRAME_VERSION)
    frame_body.append(BIT_DEPTH_8)
    frame_body.extend(struct.pack("<HHHH", width, height, len(blocks), block_height))
    for block in blocks:
        frame_body.extend(struct.pack("<I", len(block)))
    frame_body.extend(palette_bytes)
    for block in blocks:
        frame_body.extend(block)

    return FRAME_HEAD_MAGIC + bytes(frame_body)


def _frame_iter(image: Image.Image) -> Iterable[Image.Image]:
    for frame in ImageSequence.Iterator(image):
        yield frame.copy()


def build_eaf(
    source_gif: Path,
    output_eaf: Path,
    width: int,
    height: int,
    block_height: int,
    resize_mode: str,
    background: tuple[int, int, int],
) -> tuple[int, int]:
    image = Image.open(source_gif)
    frames = [
        _build_frame(frame, width, height, block_height, resize_mode, background)
        for frame in _frame_iter(image)
    ]

    if not frames:
        raise RuntimeError(f"no frames found in {source_gif}")

    table_bytes = bytearray()
    frame_bytes = bytearray()
    offset = 0
    for frame in frames:
        table_bytes.extend(struct.pack("<II", len(frame), offset))
        frame_bytes.extend(frame)
        offset += len(frame)

    table_and_data = bytes(table_bytes) + bytes(frame_bytes)
    checksum = sum(table_and_data) & 0xFFFFFFFF

    container = bytearray()
    container.extend(CONTAINER_MAGIC)
    container.extend(struct.pack("<I", len(frames)))
    container.extend(struct.pack("<I", checksum))
    container.extend(struct.pack("<I", len(table_and_data)))
    container.extend(table_and_data)

    output_eaf.parent.mkdir(parents=True, exist_ok=True)
    output_eaf.write_bytes(container)
    return len(frames), len(container)


def main() -> None:
    parser = argparse.ArgumentParser(description="Convert a GIF into an EchoEar-compatible EAF animation.")
    parser.add_argument("--input", required=True, type=Path, help="source GIF path")
    parser.add_argument("--output", required=True, type=Path, help="target EAF path")
    parser.add_argument("--width", required=True, type=int, help="target width")
    parser.add_argument("--height", required=True, type=int, help="target height")
    parser.add_argument("--block-height", type=int, default=32, help="EAF block height, default: 32")
    parser.add_argument(
        "--resize-mode",
        choices=("contain", "cover"),
        default="contain",
        help="resize strategy for the GIF frames, default: contain",
    )
    parser.add_argument(
        "--background",
        type=_parse_color,
        default=(0, 0, 0),
        help="background color used after resize, format: R,G,B",
    )
    args = parser.parse_args()

    frame_count, size_bytes = build_eaf(
        source_gif=args.input,
        output_eaf=args.output,
        width=args.width,
        height=args.height,
        block_height=args.block_height,
        resize_mode=args.resize_mode,
        background=args.background,
    )
    print(
        f"Generated {args.output} from {args.input} "
        f"({frame_count} frames, {size_bytes} bytes, {args.width}x{args.height})"
    )


if __name__ == "__main__":
    main()
