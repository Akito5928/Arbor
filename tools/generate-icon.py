#!/usr/bin/env python3
"""Generate the multi-resolution Windows ICO from the canonical Arbor SVG."""
from pathlib import Path
import argparse
import cairosvg
from PIL import Image
from io import BytesIO

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--svg", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    svg = args.svg.read_bytes()
    images = []
    for size in (16, 24, 32, 48, 64, 128, 256):
        png = cairosvg.svg2png(bytestring=svg, output_width=size, output_height=size)
        images.append(Image.open(BytesIO(png)).convert("RGBA"))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    images[-1].save(args.output, format="ICO",
                    sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])

if __name__ == "__main__":
    main()
