"""Map geometry, palette indices and independent VSync clocks."""
import json
import struct
from functools import lru_cache

from PIL import Image

from gba import require


def rgb(pal):
	return bytes(((word >> shift) & 31) * 255 // 31
		     for word, in struct.iter_unpack("<H", pal) for shift in (0, 5, 10))


def pixels(raw):
	return bytes(n for b in raw for n in (b & 15, b >> 4))


def pack(tile):
	return bytes(a | b << 4 for a, b in zip(tile[::2], tile[1::2]))


@lru_cache(maxsize=8192)
def flip(tile, flags):
	rows = [tile[i:i+8] for i in range(0, 64, 8)]
	if flags & 0x800:
		rows.reverse()
	if flags & 0x400:
		rows = [row[::-1] for row in rows]
	return b"".join(rows)


def quads(x, y):
	for q in range(4):
		yield 2*x + q % 2, 2*y + q // 2


def decode(raw, count):
	values = struct.unpack(f"<{count}H", raw)
	require(all(v < 4096 and not v % 4 for v in values), "invalid metatile offset")
	return [v // 4 for v in values]


def timeline(frames, tick):
	if frames:
		tick %= sum(f["ticks"] for f in frames)
		for i, f in enumerate(frames):
			if tick < f["ticks"]:
				return i
			tick -= f["ticks"]
	return -1


class Map:
	def __init__(self, path):
		self.path = path
		self.meta = json.loads((path / "chapter.json").read_text())
		self.images = self.meta["images"]
		self.colors = self.meta["colors"]
		self.frames = {}
		for kind, seq in (("img", self.images), ("pal", self.colors)):
			for i, f in enumerate(seq):
				require(f["file"] == f"{kind}-{i:03}.bin", "invalid frame name")
		for f in self.images + self.colors:
			data = (path / f["file"]).read_bytes()
			require(len(data) == f["size"] and f["ticks"] > 1, "bad frame")
			self.frames[f["file"]] = data
		self.locked = set()
		for f in self.colors:
			start = f["start"]
			require(f["size"] % 2 == 0 and 0 <= start < start + f["size"]//2 <= 160, "palette range")
			self.locked.update(range(start, start + f["size"]//2))
		self.end = 256
		for f in self.images:
			require(f["start"] == 256 and f["size"] % 32 == 0 and f["size"] > 0, "image range")
			self.end = max(self.end, 256 + f["size"] // 32)
		self.anim = range(256, self.end)
		self.pal = (path / "Pal.gbapal").read_bytes()
		require(len(self.pal) == 320, "expected ten palette banks")
		a = (path / "Img1.4bpp").read_bytes()
		b = path / "Img2.4bpp"
		self.split = b.exists()
		if self.split:
			require(len(a) == 16384, "split image A must contain 512 tiles")
			a += b.read_bytes()
		require(len(a) % 32 == 0 and len(a) <= 32768 and
			(not self.images or self.end*32 <= len(a)), "invalid image length")
		self.tiles = [pixels(a[i:i+32]) for i in range(0, len(a), 32)]
		conf = (path / "TsaConf.dmp").read_bytes()
		require(len(conf) == 9216, "expected 0x2400 byte TsaConf")
		self.refs = list(struct.iter_unpack("<4H", conf[:8192]))
		self.terrain = conf[8192:]
		layout = (path / "MapTsa.dmp").read_bytes()
		self.w, self.h = layout[:2]
		require(self.w and self.h, "empty layout")
		self.cells = decode(layout[2:], self.w*self.h)
		self.layers = {"map": (self.w, self.h, self.cells)}
		for ordinal, c in enumerate(self.meta["changes"]):
			name, w, h = c["name"], c["w"], c["h"]
			require(name == f"change-{ordinal:03}" and w > 0 and h > 0 and
				0 <= c["x"] <= self.w-w and 0 <= c["y"] <= self.h-h, f"invalid {name}")
			self.layers[name] = w, h, decode((path / (name + ".dmp")).read_bytes(), w*h)
		self.pinned = {182, 183, 214, 215} if self.meta["chapter"] == 0x22 else set()
		self.used = set(self.cells) | self.pinned
		for name, (_, _, cells) in self.layers.items():
			self.used.update(i for i in cells if i)
		self.used_refs = {v for i in self.used for v in self.refs[i]}
		self.slots = {v & 1023 for v in self.used_refs}
		for v in self.used_refs:
			require(v >> 12 < 5 and v % 1024 < len(self.tiles), f"invalid reference {v:#06x}")

	def state(self, ids):
		cells = self.cells.copy()
		for n in ids:
			c = self.meta["changes"][n]
			w, _, values = self.layers[c["name"]]
			for j, v in enumerate(values):
				if v:
					cells[(c["y"] + j//w)*self.w + c["x"] + j%w] = v
		return cells

	def palette(self, index=-1, fog=False):
		buf = bytearray(self.pal)
		for f in self.colors[:index+1]:
			i = f["start"] * 2
			buf[i:i+f["size"]] = self.frames[f["file"]]
		pal = rgb(buf)
		return pal[240:] if fog else pal[:240]

	def graphics(self, index):
		tiles = self.tiles.copy()
		for f in self.images[:index+1]:
			data = self.frames[f["file"]]
			for j in range(0, len(data), 32):
				tiles[256+j//32] = pixels(data[j:j+32])
		return tiles

	def render(self, w, h, cells, image=-1, color=-1, fog=False, skip=False):
		tiles = self.graphics(image)
		out = Image.new("P", (w*16, h*16))
		out.putpalette(self.palette(color, fog))
		cache = {}
		for j, i in enumerate(cells):
			if skip and not i:
				continue
			for (x, y), v in zip(quads(j%w, j//w), self.refs[i]):
				if v not in cache:
					tile = flip(tiles[v%1024], v & 0xc00)
					cache[v] = Image.frombytes("P", (8, 8), bytes((v >> 12)*16+p for p in tile))
				out.paste(cache[v], (x*8, y*8))
		return out
