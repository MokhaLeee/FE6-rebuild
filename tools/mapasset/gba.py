"""Read the linked FE6 chapter tables and unpack GBA map graphics."""
import json
import os
import shutil
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BASE = 0x08000000
FIELDS = "img_a img_b palette tsa layout img_anim pal_anim changes".split()


def require(ok, message):
	if not ok:
		raise ValueError(message)


def dump(path, value):
	path.write_text(json.dumps(value, indent=2, ensure_ascii=False) + "\n")


def unpack_lz(data):
	require(data[0] == 0x10, "expected GBA LZ77")
	size = int.from_bytes(data[1:4], "little")
	require(0 < size <= 65536, f"invalid LZ size {size}")
	pos = 4
	out = bytearray()
	while len(out) < size:
		flags = data[pos]
		pos += 1
		for bit in range(7, -1, -1):
			if len(out) == size:
				break
			if flags & (1 << bit):
				code = data[pos] * 256 + data[pos + 1]
				pos += 2
				back = (code & 4095) + 1
				require(back <= len(out), "invalid LZ backreference")
				for _ in range(3 + (code >> 12)):
					out.append(out[-back])
			else:
				out.append(data[pos])
				pos += 1
	return bytes(out[:size])


def compress(out, files):
	for name in files:
		src = out / name
		dst = out / (name + ".lz")
		subprocess.run([ROOT / "tools/gbagfx/gbagfx", src, dst], check=True)
		require(unpack_lz(dst.read_bytes()) == src.read_bytes(), f"LZ mismatch {name}")


class Rom:
	def __init__(self, stem):
		self.data = memoryview(stem.with_suffix(".gba").read_bytes())
		nm = shutil.which("arm-none-eabi-nm") or str(
			Path(os.environ["DEVKITARM"]) / "bin/arm-none-eabi-nm")
		lines = subprocess.check_output([nm, "-S", stem.with_suffix(".elf")], text=True)
		self.tables = {}
		self.names = {}
		for line in lines.splitlines():
			parts = line.split()
			if len(parts) < 3:
				continue
			addr = int(parts[0], 16)
			name = parts[-1]
			self.names[addr] = name
			if name in ("ChapterInfoTable", "ChapterAssets"):
				self.tables[name] = addr, int(parts[1], 16)

	def read(self, address, size):
		i = address - BASE
		require(0 <= i <= len(self.data) - size, f"invalid ROM range {address:#x}+{size}")
		return self.data[i:i+size]

	def table(self, name, index, size):
		start, length = self.tables[name]
		require(0 <= index < length // size, f"{name}[{index}] out of bounds")
		return self.read(start + index * size, size)

	def frames(self, address, image, out):
		# Read the actual copy window, even when consecutive frames overlap.
		result = []
		if not address:
			return result
		for i in range(1024):
			rec = self.read(address + i * 8, 8)
			if image:
				time, size, ptr = struct.unpack("<HHI", rec)
				start = 0x100
				kind = "img"
			else:
				ptr, time, count, start = struct.unpack("<IBBBx", rec)
				size = count * 2
				kind = "pal"
			if not time:
				return result
			if not result:
				first = ptr
			name = f"{kind}-{i:03}.bin"
			(out / name).write_bytes(self.read(ptr, size))
			result.append(dict(file=name, ticks=time + 1, start=start,
					   size=size, source_offset=ptr - first))
		raise ValueError("unterminated animation")

	def extract(self, chapter, out):
		info = self.table("ChapterInfoTable", chapter, 0x44)
		assets = {k: struct.unpack("<I", self.table("ChapterAssets", n, 4))[0]
			  for k, n in zip(FIELDS, info[4:12])}
		meta = dict(chapter=chapter, symbols={k: self.names.get(v, hex(v)) if v else None for k, v in assets.items()})
		for k, name in (("img_a", "Img1.4bpp"), ("img_b", "Img2.4bpp"),
				("tsa", "TsaConf.dmp"), ("layout", "MapTsa.dmp")):
			ptr = assets[k]
			if k == "img_b" and not ptr:
				continue
			self.read(ptr, 4)
			(out / name).write_bytes(unpack_lz(self.data[ptr-BASE:]))
		(out / "Pal.gbapal").write_bytes(self.read(assets["palette"], 320))
		meta["images"] = self.frames(assets["img_anim"], True, out)
		meta["colors"] = self.frames(assets["pal_anim"], False, out)
		meta["changes"] = []
		ptr = assets["changes"]
		if ptr:
			for i in range(256):
				n, x, y, w, h, tiles = struct.unpack("<b4B3xI", self.read(ptr + 12*i, 12))
				if n == -1:
					break
				require(n >= 0, "invalid change ID")
				name = f"change-{i:03}"
				meta["changes"].append(dict(name=name, id=n, x=x, y=y, w=w, h=h))
				(out / (name + ".dmp")).write_bytes(self.read(tiles, w*h*2))
			else:
				raise ValueError("unterminated map changes")
		dump(out / "chapter.json", meta)
