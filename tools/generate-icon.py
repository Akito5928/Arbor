#!/usr/bin/env python3
"""Generate Arbor's Windows ICO from its canonical geometric SVG."""
from __future__ import annotations
import argparse
import re
import xml.etree.ElementTree as ET
from pathlib import Path
from PIL import Image, ImageDraw

def parse_path(data: str) -> list[tuple[float, float]]:
    tokens = re.findall(r"[MmLlHhVvZz]|[-+]?(?:\d*\.)?\d+(?:[eE][-+]?\d+)?", data)
    points: list[tuple[float, float]] = []
    i = 0
    command = None
    x = y = 0.0
    start = (0.0, 0.0)
    while i < len(tokens):
        if tokens[i].isalpha():
            command = tokens[i]
            i += 1
            if command in "Zz":
                points.append(start)
                x, y = start
                command = None
                continue
        if command is None:
            raise ValueError("SVG path data is missing a command")
        if command in "MmLl":
            if i + 1 >= len(tokens) or tokens[i].isalpha() or tokens[i + 1].isalpha():
                raise ValueError("SVG coordinate pair is incomplete")
            nx, ny = float(tokens[i]), float(tokens[i + 1])
            i += 2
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

def hex_color(value: str) -> tuple[int,int,int]:
    value=value.lstrip("#")
    return tuple(int(value[i:i+2],16) for i in (0,2,4))

def color_at(stops, t):
    t=max(0.0,min(1.0,t))
    for j in range(1,len(stops)):
        if t<=stops[j][0]:
            a,ca=stops[j-1]; b,cb=stops[j]
            f=0 if b==a else (t-a)/(b-a)
            return tuple(round(ca[k]+(cb[k]-ca[k])*f) for k in range(3))
    return stops[-1][1]

def render(svg_path: Path, size: int) -> Image.Image:
    root=ET.fromstring(svg_path.read_bytes())
    vx,vy,vw,vh=map(float,root.attrib.get("viewBox","0 0 1024 1024").split())
    scale=4; w=h=size*scale
    output=Image.new("RGBA",(w,h),(0,0,0,0))
    gradients={}
    for node in root.findall(".//{*}linearGradient"):
        x1,y1=float(node.get("x1","0")),float(node.get("y1","0"))
        x2,y2=float(node.get("x2","0")),float(node.get("y2","0"))
        stops=[]
        for stop in node.findall("{*}stop"):
            off=float(stop.get("offset","0").rstrip("%"))
            if off>1: off/=100
            stops.append((off,hex_color(stop.get("stop-color","#000000"))))
        gradients[node.get("id")]=(x1,y1,x2,y2,sorted(stops))
    for path in root.findall(".//{*}path"):
        fill=path.get("fill","#000000")
        if fill.startswith("url(#"):
            x1,y1,x2,y2,stops=gradients[fill[5:-1]]
        else:
            x1=y1=x2=y2=0
            stops=[(0,hex_color(fill))]
        points=parse_path(path.get("d",""))
        mask=Image.new("L",(w,h),0)
        coords=[((px-vx)/vw*w,(py-vy)/vh*h) for px,py in points]
        ImageDraw.Draw(mask).polygon(coords,fill=255)
        layer=Image.new("RGBA",(w,h))
        pix=layer.load()
        # SVG linearGradient defaults to objectBoundingBox coordinates.
        # Resolve the gradient against this path's own bounds, not the SVG viewBox.
        min_x=min(p[0] for p in points); max_x=max(p[0] for p in points)
        min_y=min(p[1] for p in points); max_y=max(p[1] for p in points)
        box_w=max(max_x-min_x,1e-9); box_h=max(max_y-min_y,1e-9)
        dx,dy=x2-x1,y2-y1; denom=dx*dx+dy*dy
        for py in range(h):
            ny=vy+(py+0.5)/h*vh
            gy=(ny-min_y)/box_h
            for px in range(w):
                nx=vx+(px+0.5)/w*vw
                gx=(nx-min_x)/box_w
                t=0 if denom==0 else ((gx-x1)*dx+(gy-y1)*dy)/denom
                pix[px,py]=(*color_at(stops,t),255)
        layer.putalpha(mask)
        output.alpha_composite(layer)
    return output.resize((size,size),Image.Resampling.LANCZOS)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--svg",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    a=p.parse_args()
    images=[render(a.svg,n) for n in (16,24,32,48,64,128,256)]
    a.output.parent.mkdir(parents=True,exist_ok=True)
    images[-1].save(a.output,format="ICO",sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])

if __name__=="__main__": main()
