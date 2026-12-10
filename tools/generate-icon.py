#!/usr/bin/env python3
"""Render Arbor's simple SVG icon to a multi-resolution Windows ICO.

The current icon uses only polygonal M/L/H/V/Z path commands and linear
gradients. Rendering those directly keeps the build independent of native
Cairo/GTK installations.
"""
from __future__ import annotations
import argparse
import re
import xml.etree.ElementTree as ET
from io import BytesIO
from pathlib import Path
from PIL import Image, ImageDraw

NUMBER = re.compile(r"[-+]?(?:\\d*\\.)?\\d+(?:[eE][-+]?\\d+)?")
TOKEN = re.compile(r"[MmLlHhVvZz]|[-+]?(?:\\d*\\.)?\\d+(?:[eE][-+]?\\d+)?")

def parse_path(data: str) -> list[tuple[float, float]]:
    tokens = TOKEN.findall(data)
    points: list[tuple[float, float]] = []
    i = 0
    command = ""
    x = y = 0.0
    start = (0.0, 0.0)
    while i < len(tokens):
        if tokens[i].isalpha():
            command = tokens[i]
            i += 1
            if command in "Zz":
                if points and points[-1] != start:
                    points.append(start)
                continue
        if command in "MmLl":
            nx, ny = float(tokens[i]), float(tokens[i + 1]); i += 2
            if command.islower():
                nx, ny = x + nx, y + ny
            x, y = nx, ny
            points.append((x, y))
            if command in "Mm":
                start = (x, y)
                command = "l" if command == "m" else "L"
        elif command in "Hh":
            nx = float(tokens[i]); i += 1
            x = x + nx if command == "h" else nx
            points.append((x, y))
        elif command in "Vv":
            ny = float(tokens[i]); i += 1
            y = y + ny if command == "v" else ny
            points.append((x, y))
        else:
            raise ValueError(f"Unsupported SVG path command: {command}")
    return points

def color_at(stops: list[tuple[float, tuple[int,int,int]]], t: float) -> tuple[int,int,int]:
    t = max(0.0, min(1.0, t))
    for index in range(1, len(stops)):
        if t <= stops[index][0]:
            a, ca = stops[index - 1]
            b, cb = stops[index]
            f = 0.0 if b == a else (t - a) / (b - a)
            return tuple(round(ca[k] + (cb[k] - ca[k]) * f) for k in range(3))
    return stops[-1][1]

def render(svg_path: Path, size: int) -> Image.Image:
    root = ET.fromstring(svg_path.read_bytes())
    view = root.attrib.get("viewBox", "0 0 1024 1024").split()
    vx, vy, vw, vh = map(float, view)
    scale = 4
    w = h = size * scale
    output = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    gradients = {}
    for node in root.findall(".//{*}linearGradient"):
        x1, y1 = float(node.get("x1", "0")), float(node.get("y1", "0"))
        x2, y2 = float(node.get("x2", "0")), float(node.get("y2", "0"))
        stops = []
        for stop in node.findall("{*}stop"):
            offset = float(stop.get("offset", "0").rstrip("%"))
            if offset > 1: offset /= 100
            raw = stop.get("stop-color", "#000000").lstrip("#")
            stops.append((offset, tuple(int(raw[j:j+2],16) for j in (0,2,4))))
        gradients[node.get("id")] = (x1,y1,x2,y2,sorted(stops))
    for path in root.findall(".//{*}path"):
        fill = path.get("fill", "#000000")
        if fill.startswith("url(#"):
            gradient = gradients[fill[5:-1]]
        else:
            raw = fill.lstrip("#")
            gradient = (0,0,0,0,[(0,tuple(int(raw[j:j+2],16) for j in (0,2,4)))])
        x1,y1,x2,y2,stops = gradient
        points = parse_path(path.get("d", ""))
        mask = Image.new("L", (w,h), 0)
        draw = ImageDraw.Draw(mask)
        coords = [((px-vx)/vw*w, (py-vy)/vh*h) for px,py in points]
        draw.polygon(coords, fill=255)
        pixels = Image.new("RGBA", (w,h))
        pix = pixels.load()
        dx,dy=x2-x1,y2-y1
        denom=dx*dx+dy*dy
        for py in range(h):
            ny=vy/vh + (py/h)
            for px in range(w):
                nx=vx/vw + (px/w)
                t=0.0 if denom==0 else ((nx-x1)*dx+(ny-y1)*dy)/denom
                pix[px,py]=(*color_at(stops,t),255)
        pixels.putalpha(mask)
        output.alpha_composite(pixels)
    return output.resize((size,size), Image.Resampling.LANCZOS)

def main() -> None:
    parser=argparse.ArgumentParser()
    parser.add_argument("--svg",type=Path,required=True)
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    images=[render(args.svg, n) for n in (16,24,32,48,64,128,256)]
    args.output.parent.mkdir(parents=True,exist_ok=True)
    images[-1].save(args.output,format="ICO",
        sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])

if __name__ == "__main__":
    main()
