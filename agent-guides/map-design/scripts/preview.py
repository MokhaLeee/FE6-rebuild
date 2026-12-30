#!/usr/bin/env python3
"""用目标图集预览原始布局或十进制草稿。可导出地形 ID 矩阵。"""
import argparse
import csv
import re
import struct
from collections import Counter
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
DEFAULT = ROOT / "contents/tileset/MapAsset01"


def read_grid(path):
	if path.suffix.lower() == ".csv":
		with path.open(encoding="utf-8-sig", newline="") as f:
			rows = [list(map(int, row)) for row in csv.reader(f)]
		if not rows or not rows[0] or any(len(r) != len(rows[0]) for r in rows):
			raise ValueError("CSV 不能为空或缺列")
		return rows
	if path.suffix.lower() not in (".dmp", ".tsa"):
		raise ValueError("输入应为未压缩的 .dmp、.tsa 或十进制 .csv")
	raw = path.read_bytes()
	w, h = raw[:2]
	if not w or not h or len(raw) != 2 + 2*w*h:
		raise ValueError("布局头与文件长度不符")
	cells = struct.unpack_from(f"<{w*h}H", raw, 2)
	if any(v % 4 for v in cells):
		raise ValueError("二进制 cells 须为 4 的倍数")
	return [[v // 4 for v in cells[i:i+w]] for i in range(0, w*h, w)]


def read_lut(folder):
	tsa = folder / "TsaConf.dmp"
	if tsa.exists():
		raw = tsa.read_bytes()
		if len(raw) != 9216:
			raise ValueError("TsaConf.dmp 长度应为 9216")
		return raw[8192:]
	return read_source_lut(folder)


def read_source_lut(folder):
	header = (ROOT / "include/constants/terrains.h").read_text()
	enums = {name: int(value, 0) for name, value in re.findall(
		r"^\s*(TERRAIN_\w+)\s*=\s*(0x[\da-fA-F]+|\d+)", header, re.M)}
	body = (folder / "TsaConf.c").read_text().split(".terrain = {", 1)[1].split("}", 1)[0]
	body = re.sub(r"/\*.*?\*/|//[^\n]*", "", body, flags=re.S)
	lut = bytearray(1024)
	index = 0
	for item in body.split(","):
		if not item.strip():
			continue
		entry = re.fullmatch(r"(?:\[(\d+)\]\s*=\s*)?(.+)", item.strip())
		if entry[1]:
			index = int(entry[1])
		if index >= len(lut):
			raise ValueError(f"地砖编号越界：{index}")
		value = re.sub(r"^TERRAIN\((.+)\)$", r"\1", entry[2])
		lut[index] = enums[value] if value in enums else int(value, 0)
		index += 1
	return bytes(lut)


def ch1_palette(atlas):
	text = (ROOT / "gamedata/maps/Chapter01.S").read_text()
	body = text.split("Pal_Ch1:", 1)[1].split(".incbin", 1)[0]
	words = [int(n, 16) for line in body.splitlines() if line.strip().startswith(".hword")
		 for n in re.findall(r"0x[0-9a-fA-F]+", line.split("@")[0])]
	if len(words) != 80:
		raise ValueError("Pal_Ch1 格式已变，请重新确认日间色来源")
	pal = atlas.getpalette()
	pal[:240] = [((n >> shift) & 31) * 8 for n in words for shift in (0, 5, 10)]
	atlas.putpalette(pal)


def ch1_atlas(folder):
	# Expand the chapter's raw 4bpp indices with the per-reference banks.
	raw = (folder / "TsaConf.dmp").read_bytes()
	parts = [Image.open(folder / name) for name in ("Img1.png", "Img2.png")]
	if any(img.mode != "P" or img.size != (256, 128) for img in parts) or len(raw) != 9216:
		raise ValueError("需要两张 256×128 索引图和 0x2400 字节 TsaConf")
	atlas = Image.new("P", (512, 512))
	atlas.putpalette(bytes(768))
	ch1_palette(atlas)
	for i, (ref,) in enumerate(struct.iter_unpack("<H", raw[:8192])):
		n, q = divmod(i, 4)
		bank, slot = divmod(ref%1024, 512)
		x, y = slot%32*8, slot//32*8
		tile = parts[bank].crop((x, y, x+8, y+8))
		if ref & 0x400:
			tile = tile.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
		if ref & 0x800:
			tile = tile.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
		data = bytes(p + (ref >> 12)*16 for p in tile.tobytes())
		atlas.paste(Image.frombytes("P", (8, 8), data), (n%32*16 + q%2*8, n//32*16 + q//2*8))
	return atlas


def main():
	p = argparse.ArgumentParser(description=__doc__)
	p.add_argument("layout", type=Path)
	p.add_argument("--tileset", type=Path)
	p.add_argument("--ch1-palette", action="store_true")
	p.add_argument("--scale", type=int, default=3)
	p.add_argument("--out", required=True, type=Path)
	p.add_argument("--terrain", type=Path)
	args = p.parse_args()
	if args.scale < 1 or args.out.suffix.lower() != ".png":
		p.error("请指定正整数倍率和 .png 输出")
	if args.terrain and args.terrain.suffix.lower() != ".csv":
		p.error("--terrain 使用 .csv")
	for path in (args.out, args.terrain):
		if path and path.exists():
			p.error(f"输出已存在，请换文件名：{path}")
	rows = read_grid(args.layout)
	w, h = len(rows[0]), len(rows)
	ch1 = ROOT / "contents/maps/Chapter01"
	if args.tileset is None:
		args.tileset = ch1 if args.layout.resolve().parent == ch1 else DEFAULT
	local = args.tileset.resolve() == ch1
	if local and not (ch1 / "TsaConf.dmp").exists():
		p.error("请先 make all 生成第一章 TsaConf.dmp")
	lut = read_lut(args.tileset)
	atlas = ch1_atlas(ch1) if local else Image.open(args.tileset / "ConfImg.png")
	if atlas.size != (512, 512) or atlas.mode != "P":
		p.error("需 512×512 索引色 ConfImg.png")
	if args.ch1_palette and not local:
		if args.tileset.resolve() != DEFAULT:
			p.error("第一章配色仅适用 MapAsset01")
		ch1_palette(atlas)
	out = Image.new("RGB", (w*16, h*16))
	terrain = []
	for y, row in enumerate(rows):
		line = []
		for x, n in enumerate(row):
			if not 0 <= n < 1024:
				p.error(f"({x},{y}) 地砖越界：{n}")
			u, v = n % 32 * 16, n // 32 * 16
			tile = atlas.crop((u, v, u+16, v+16))
			if not lut[n] or tile.getextrema()[1] >= 80:
				print(f"检查 ({x},{y}) 地砖 {n} 的地形或调色板组")
			out.paste(tile.convert("RGB"), (16*x, 16*y))
			line.append(lut[n])
		terrain.append(line)
	if (w+6)*(h+4) > 1976 or w < 15 or h < 10:
		print("仅作局部参考。整图需检查缓冲区或相机尺寸。")
	out.resize((out.width*args.scale, out.height*args.scale),
		   Image.Resampling.NEAREST).save(args.out)
	if args.terrain:
		with args.terrain.open("x", newline="") as f:
			csv.writer(f).writerows(terrain)
	print(f"{w}x{h}", dict(Counter(n for row in terrain for n in row)))


if __name__ == "__main__":
	main()
