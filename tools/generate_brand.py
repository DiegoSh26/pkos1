from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "shomaros_lrosa.png"
OUTPUT = ROOT / "firmware_hardware_alpha" / "src" / "pkos_brand.h"

image = Image.open(SOURCE).convert("RGB").resize((128, 128), Image.Resampling.LANCZOS)
pixels = []
for red, green, blue in image.getdata():
    pixels.append(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3))

lines = [
    "#pragma once",
    "#include <Arduino.h>",
    "#define PKOS_LOGO_WIDTH 128",
    "#define PKOS_LOGO_HEIGHT 128",
    "static const uint16_t pkos_logo_rgb565[] PROGMEM = {",
]
for start in range(0, len(pixels), 12):
    values = ", ".join(f"0x{value:04X}" for value in pixels[start:start + 12])
    lines.append(f"  {values},")
lines.extend(["};", ""])
OUTPUT.write_text("\n".join(lines), encoding="utf-8")
print(f"generated {OUTPUT} ({len(pixels) * 2} binary bytes)")
