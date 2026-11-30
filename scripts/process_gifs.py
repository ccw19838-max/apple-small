"""
Process GIFs: gray background → black, dark/colored pixels → white.
Creates white eye silhouettes on black background.
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
INPUT_DIR = ROOT / "assets" / "eyes"
OUTPUT_DIR = ROOT / "outputs" / "eyes"
THRESHOLD = 128  # luminance threshold: above = background, below = foreground

OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
gif_files = sorted(INPUT_DIR.glob("*.gif"))

for gif_path in gif_files:
    print(f"Processing: {gif_path.name}")
    img = Image.open(gif_path)

    frames = []
    for frame_idx in range(img.n_frames):
        img.seek(frame_idx)
        # Convert to RGBA to preserve transparency info, then to RGB for processing
        frame = img.convert("RGBA")

        # Create a new image with black background and white foreground
        new_frame = Image.new("RGBA", frame.size)
        pixels = frame.load()
        new_pixels = new_frame.load()

        for y in range(frame.height):
            for x in range(frame.width):
                r, g, b, a = pixels[x, y]
                # Calculate perceived luminance
                luminance = 0.299 * r + 0.587 * g + 0.114 * b

                if luminance > THRESHOLD:
                    # Background (gray) → Black
                    new_pixels[x, y] = (0, 0, 0, 255)
                else:
                    # Foreground (dark/colored) → White
                    new_pixels[x, y] = (255, 255, 255, 255)

        frames.append(new_frame)

    # Save as new GIF
    output_path = OUTPUT_DIR / f"processed_{gif_path.name}"

    # Get duration from original
    durations = []
    for frame_idx in range(img.n_frames):
        img.seek(frame_idx)
        try:
            durations.append(img.info['duration'])
        except KeyError:
            durations.append(100)  # default 100ms

    frames[0].save(
        output_path,
        save_all=True,
        append_images=frames[1:],
        duration=durations,
        loop=0,
        disposal=2,
    )
    img.close()
    print(f"  Saved: {output_path.relative_to(ROOT)}")

print("\nDone! All GIFs processed.")
