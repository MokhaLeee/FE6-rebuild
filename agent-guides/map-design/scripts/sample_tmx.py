#!/usr/bin/env python3
"""只读统计同一图集的有限 TMX 主层。支持 CSV、base64、zlib 和 gzip。"""
import argparse
import base64
import gzip
import struct
import xml.etree.ElementTree as ET
import zlib
from collections import Counter
from pathlib import Path


def read_map(path, layer):
	root = ET.parse(path).getroot()
	sets = root.findall("tileset")
	if (len(sets) != 1 or root.get("orientation") != "orthogonal"
	    or root.get("tilewidth") != "16" or root.get("tileheight") != "16"
	    or root.get("infinite", "0") != "0"):
		raise ValueError("仅支持单图集、有限的正交 16×16 地图")
	first = int(sets[0].get("firstgid"))
	layers = root.findall("layer")
	if layer or len(layers) != 1:
		layers = [n for n in layers if n.get("name") == (layer or "Main")]
	if len(layers) != 1:
		raise ValueError(f"未找到唯一主层，请检查 --layer 参数")
	node = layers[0]
	w, h = int(node.get("width")), int(node.get("height"))
	data = node.find("data")
	encoding, compression = data.get("encoding"), data.get("compression", "")
	if encoding == "csv" and not compression:
		ids = [int(n) for n in data.text.strip().rstrip(",").split(",")]
	elif encoding == "base64" and compression in ("", "zlib", "gzip"):
		buf = base64.b64decode(data.text)
		if compression == "zlib":
			buf = zlib.decompress(buf)
		elif compression == "gzip":
			buf = gzip.decompress(buf)
		ids = struct.unpack(f"<{w*h}I", buf)
	else:
		raise ValueError("不支持的数据编码或压缩方式")
	if len(ids) != w*h or any(n and (n < first or n & 0xf0000000) for n in ids):
		raise ValueError("检查格数、翻转标志或 firstgid")
	return [[n-first if n else None for n in ids[i:i+w]] for i in range(0, len(ids), w)]


def main():
	p = argparse.ArgumentParser(description=__doc__)
	p.add_argument("folder", type=Path)
	p.add_argument("--pattern", default="Overworld *01 00 02 03*.tmx")
	p.add_argument("--layer", help="默认读 Main，只有一层时读该层")
	p.add_argument("--tile", type=int, default=784)
	p.add_argument("--direction", choices=["right", "down", "left", "up"], default="right")
	p.add_argument("--examples", type=int, default=2)
	args = p.parse_args()
	dx, dy = {"right": (1, 0), "down": (0, 1), "left": (-1, 0), "up": (0, -1)}[args.direction]
	files = sorted(args.folder.expanduser().rglob(args.pattern))
	if not files:
		p.error("没有匹配的 TMX，请检查目录与文件名")
	count = Counter()
	shown = 0
	for path in files:
		try:
			grid = read_map(path, args.layer)
		except (ValueError, struct.error, zlib.error, ET.ParseError) as err:
			p.error(f"{path}: {err}")
		for y, row in enumerate(grid):
			for x, tile in enumerate(row):
				if tile != args.tile or not (0 <= x+dx < len(row) and 0 <= y+dy < len(grid)):
					continue
				neighbor = grid[y+dy][x+dx]
				if neighbor is None:
					continue
				count[neighbor] += 1
				if shown < args.examples:
					print(path.name, (x, y), "->", neighbor)
					for line in grid[max(0, y-1):y+2]:
						print(line[max(0, x-1):x+2])
					shown += 1
	print(len(files), "maps,", sum(count.values()), "pairs", count.most_common())


if __name__ == "__main__":
	main()
