"""Editable layers and deterministic chapter-local tile allocation."""
import csv
import shutil
import struct

from PIL import Image

from gba import compress, dump, require
from model import flip, pack, quads


def write_grid(path, values, width):
	with path.open("w", newline="") as f:
		writer = csv.writer(f)
		for i in range(0, len(values), width):
			writer.writerow(values[i:i+width])


def grid(path, w, h):
	with path.open(encoding="utf-8-sig") as f:
		rows = [list(map(int, row)) for row in csv.reader(f)]
	require(len(rows) == h and all(len(row) == w for row in rows), f"{path}: expected {w}x{h}")
	return [v for row in rows for v in row]


def export(m):
	for name, (w, h, cells) in m.layers.items():
		path = m.path
		img = m.render(w, h, cells, skip=name != "map")
		img.save(path / (name + ".png"))
		terrain = []
		anim = [-1] * (w*h*4)
		for j, i in enumerate(cells):
			if name != "map" and not i:
				terrain.append(-1)
				continue
			terrain.append(m.terrain[i])
			for (x, y), v in zip(quads(j%w, j//w), m.refs[i]):
				if v%1024 in m.anim:
					anim[y*2*w+x] = v
		write_grid(path / (name + ".terrain.csv"), terrain, w)
		write_grid(path / (name + ".anim.csv"), anim, 2*w)


class Allocator:
	def __init__(self, m, compact):
		self.m = m
		self.compact = compact
		self.tiles = m.tiles.copy()
		self.refs = m.refs.copy()
		self.terrain = bytearray(m.terrain)
		self.rgb = list(struct.iter_unpack("3B", m.palette()))
		self.banks = []
		for bank in range(5):
			table = {}
			for p in range(16*bank+1, 16*bank+16):
				if p not in m.locked and p+80 not in m.locked:
					table.setdefault(self.rgb[p], p)
			self.banks.append(table)
		self.index = {}
		self.meta = {}
		# Preserve shared A. Compact mode rebuilds B and the reachable definitions.
		keep = m.pinned if compact else m.used
		reserved = {v%1024 for i in keep for v in m.refs[i]} | set(m.anim)
		if m.split:
			reserved.update(range(512))
		for i in sorted(reserved):
			if i not in m.anim:
				self.register(i, self.tiles[i])
		for i in sorted(keep):
			self.meta.setdefault((self.refs[i], self.terrain[i]), i)
		free = sorted(set(range(len(self.tiles))) - reserved)
		ids = sorted(set(range(1, 1024)) - keep)
		if compact:
			for i in free:
				self.tiles[i] = bytes(64)
			for i in set(range(1024)) - keep:
				self.refs[i] = (0, 0, 0, 0)
				self.terrain[i] = 0
		self.free = iter(free)
		self.ids = iter(ids)

	def register(self, i, tile):
		for flags in (0, 0x400, 0x800, 0xc00):
			self.index.setdefault(flip(tile, flags), i | flags)

	def assign(self, data, source, old, loc):
		m = self.m
		bank = data[0] // 16
		require(bank < 5 and all(p//16 == bank for p in data), f"{loc}: mixed or invalid palette")
		tile = bytes(p%16 for p in data)
		if source != -1:
			require(0 <= source < 0x5000 and source%1024 in m.anim, f"{loc}: bad animation slot")
			require(bank == source >> 12 and tile == flip(m.tiles[source%1024], source & 0xc00),
				f"{loc}: animation mismatch, restore base pixels or set anim=-1")
			return source
		if old is not None and old%1024 not in m.anim:
			if old >> 12 == bank and flip(m.tiles[old%1024], old & 0xc00) == tile:
				if not self.compact:
					return old
			else:
				old = None
		if old is None or old%1024 in m.anim:
			require(not any(p in m.locked or p+80 in m.locked for p in data), f"{loc}: new static tile uses animated colors")
		if tile not in self.index:
			i = next(self.free, None)
			require(i is not None, f"{loc}: static tile capacity exceeded")
			self.tiles[i] = tile
			self.register(i, tile)
		return bank << 12 | self.index[tile]

	def indices(self, patch, old, source, loc):
		if patch.mode == "P":
			return patch.tobytes()
		# RGB imports retain matching source indices, including duplicate colors.
		values = list(struct.iter_unpack("3B", patch.tobytes()))
		ref = source if source != -1 else old
		banks = list(range(5))
		if ref is not None:
			require(0 <= ref < 0x5000 and ref%1024 < len(self.tiles), f"{loc}: bad reference")
			bank = ref >> 12
			tile = flip(self.m.tiles[ref%1024], ref & 0xc00)
			original = bytes(p + bank*16 for p in tile)
			if all(self.rgb[p] == c for p, c in zip(original, values)):
				return original
			banks.remove(bank)
			banks.insert(0, bank)
		for bank in banks:
			table = self.banks[bank]
			if all(c in table for c in values):
				return bytes(table[c] for c in values)
		raise ValueError(f"{loc}: no single static palette fits {len(set(values))} RGB colors")

	def layer(self, name, w, h, cells):
		m = self.m
		path = m.path
		img = Image.open(path / (name + ".png"))
		require(img.mode in ("P", "RGB") and img.size == (w*16, h*16), f"{name}: expected P or RGB PNG of original size")
		if img.mode == "P":
			require(bytes(img.getpalette()[:240]) == m.palette(), f"{name}: palette indices changed")
		terrain = grid(path / (name + ".terrain.csv"), w, h)
		anim = grid(path / (name + ".anim.csv"), 2*w, 2*h)
		layout = bytearray()
		for j, old in enumerate(cells):
			t = terrain[j]
			loc = f"{name} ({j%w},{j//w})"
			if t == -1 and name != "map":
				layout += bytes(2)
				continue
			require(0 <= t <= 0x32, f"{loc}: invalid terrain")
			refs = []
			for q, (x, y) in enumerate(quads(j%w, j//w)):
				patch = img.crop((x*8, y*8, x*8+8, y*8+8))
				prev = m.refs[old][q] if old or name == "map" else None
				source = anim[y*2*w+x]
				where = f"{loc} quadrant {q}"
				data = self.indices(patch, prev, source, where)
				refs.append(self.assign(data, source, prev, where))
			key = tuple(refs), t
			if not self.compact and (old or name == "map") and key == (m.refs[old], m.terrain[old]):
				i = old
			else:
				i = self.meta.get(key)
				if i is None or (i == 0 and name != "map"):
					i = next(self.ids, None)
					require(i is not None, f"{loc}: metatile capacity exceeded")
					self.meta[key] = i
					self.refs[i], self.terrain[i] = key
			layout += struct.pack("<H", i*4)
		return layout

	def save(self, out):
		m = self.m
		dump(out / "chapter.json", m.meta)
		for name in ["Pal.gbapal", *m.frames]:
			shutil.copyfile(m.path / name, out / name)
		for name, (w, h, cells) in m.layers.items():
			raw = self.layer(name, w, h, cells)
			if name == "map":
				(out / "MapTsa.dmp").write_bytes(bytes([w, h]) + raw)
			else:
				(out / (name + ".dmp")).write_bytes(raw)
		conf = b"".join(struct.pack("<4H", *r) for r in self.refs)
		(out / "TsaConf.dmp").write_bytes(conf + self.terrain)
		raw = b"".join(map(pack, self.tiles))
		files = ["MapTsa.dmp", "TsaConf.dmp", "Img1.4bpp"]
		if m.split:
			(out / "Img2.4bpp").write_bytes(raw[16384:])
			files.append("Img2.4bpp")
			raw = raw[:16384]
		(out / "Img1.4bpp").write_bytes(raw)
		compress(out, files)
