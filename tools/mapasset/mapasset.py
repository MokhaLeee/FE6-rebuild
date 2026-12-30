#!/usr/bin/env python3
"""Extract, preview and rebuild chapter map assets without modifying the game."""
import argparse
import struct
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw

from compiler import Allocator, export
from gba import ROOT, Rom, dump, require
from model import Map, flip, quads, timeline


def report(m, out):
	used = m.slots
	animated = set(m.anim)
	colors = set()
	tracks = {i: set() for i in used & animated}
	for f in range(-1, len(m.images)):
		tiles = m.graphics(f)
		for i in tracks:
			if f >= 0:
				tracks[i].add(tiles[i])
		for v in m.used_refs:
			colors.update((v >> 12)*16 + p for p in tiles[v%1024])
	stats = dict(chapter=m.meta["chapter"], size=[m.w, m.h], changes=len(m.layers)-1,
		     metatiles=len(m.used), referenced=len(used), static=len(used-animated),
		     animated=len(tracks), varying=sum(len(s) > 1 for s in tracks.values()),
		     reserved=len(animated), free=len(m.tiles)-len(used | animated),
		     free_a=len(set(range(512)) - used - animated) if m.split else None,
		     free_b=len(set(range(512, len(m.tiles))) - used - animated) if m.split else None,
		     palette_indices={i: sorted(p%16 for p in colors if p//16 == i) for i in range(5)},
		     animated_colors=sorted(m.locked), image_frames=len(m.images), color_frames=len(m.colors),
		     compressed_bytes={p.name: p.stat().st_size for p in out.glob("*.lz")})
	dump(out / "report.json", stats)
	print(f"{m.w}x{m.h}, {len(m.used)} metatiles, {len(used)} tiles, "
		      f"{len(tracks)} animated slots, {stats['free']} free")
	img = Image.new("RGB", (32*10, ((len(m.tiles)+31)//32)*10), "#121820")
	draw = ImageDraw.Draw(img)
	for i in range(len(m.tiles)):
		x, y = i%32*10, i//32*10
		color = ("#374151", "#57c7a5", "#b77531", "#ffce54")[(i in used)+2*(i in animated)]
		draw.rectangle((x, y, x+8, y+8), fill=color)
	img.save(out / "vram.png")
	pal = Image.new("RGB", (16*20, 10*20))
	draw = ImageDraw.Draw(pal)
	for i, value in enumerate(struct.iter_unpack("3B", m.palette()+m.palette(fog=True))):
		x, y = i%16*20, i//16*20
		draw.rectangle((x, y, x+19, y+19), fill=value,
			       outline="magenta" if i in m.locked else "white" if i%80 in colors else "black", width=2)
	pal.save(out / "palette.png")


def preview(m, out, ids, fog):
	require(all(0 <= i < len(m.meta["changes"]) for i in ids), "change table index out of range")
	cells = m.state(ids)
	def render(i, p):
		return m.render(m.w, m.h, cells, i, p, fog).convert("RGB")
	base = render(-1, -1)
	base.save(out / "base.png")
	overlay = base.copy()
	draw = ImageDraw.Draw(overlay)
	for j, cell in enumerate(cells):
		for (x, y), ref in zip(quads(j%m.w, j//m.w), m.refs[cell]):
			if ref%1024 in m.anim:
				draw.rectangle((8*x, 8*y, 8*x+7, 8*y+7), outline="#ffce54")
	overlay.save(out / "animated-slots.png")
	# One full cycle of the longer track, keeping both clocks independent.
	stop = max(sum(f["ticks"] for f in seq) for seq in (m.images, m.colors))
	frames, durations = [], []
	tick = 0
	while tick < stop:
		indices = [timeline(seq, tick) for seq in (m.images, m.colors)]
		frames.append(render(*indices))
		end = stop
		for seq, i in zip((m.images, m.colors), indices):
			if seq:
				period = sum(f["ticks"] for f in seq)
				end = min(end, tick - tick%period + sum(f["ticks"] for f in seq[:i+1]))
		durations.append(round(end*1000/59.73) - round(tick*1000/59.73))
		tick = end
	if frames:
		frames[0].save(out / "animation.png", save_all=True, append_images=frames[1:],
			       duration=durations, loop=1)
	for i in range(len(m.images)):
		render(i, -1).save(out / f"img-{i:03}.png")
	for i in range(len(m.colors)):
		render(-1, i).save(out / f"pal-{i:03}.png")


def compare(a, b):
	# Component equality covers any ordered composition of change rectangles,
	# including overlapping changes, and every pairing of independent clocks.
	# Private chapter symbols may differ from the shared source after relinking.
	require({**a.meta, "symbols": None} == {**b.meta, "symbols": None} and
		a.frames == b.frames and a.pal == b.pal, "metadata or animation data changed")
	require(a.layers.keys() == b.layers.keys(), "missing layers")
	pairs = {(i, i) for i in a.pinned}
	for name, (w, h, cells) in a.layers.items():
		bw, bh, other = b.layers[name]
		require((w, h) == (bw, bh), f"{name}: size changed")
		for j, (i, k) in enumerate(zip(cells, other)):
			loc = f"{name} ({j%w},{j//w})"
			if name != "map":
				require(bool(i) == bool(k), f"{loc}: skip mask differs")
				if not i:
					continue
			require(a.terrain[i] == b.terrain[k], f"{loc}: terrain differs")
			pairs.add((i, k))
	for f in range(-1, len(a.images)):
		at, bt = a.graphics(f), b.graphics(f)
		for i, k in pairs:
			for q, (v, u) in enumerate(zip(a.refs[i], b.refs[k])):
				require(v >> 12 == u >> 12 and
					flip(at[v%1024], v & 0xc00) == flip(bt[u%1024], u & 0xc00),
					f"metatile {i}->{k} quadrant {q}, image {f}: pixel indices differ")
	# Also compare rendered normal/fog frames for the base and individual changes.
	count = 0
	states = [[]] + [[i] for i in range(len(a.layers)-1)]
	if len(a.layers) <= 5:
		states = [[i for i in range(len(a.layers)-1) if mask & (1 << i)]
			  for mask in range(1 << (len(a.layers)-1))]
	for ids in states:
		for fog in (False, True):
			for f in range(-1, len(a.images)):
				def picture(m):
					return m.render(m.w, m.h, m.state(ids), f, -1, fog).convert("RGB").tobytes()
				require(picture(a) == picture(b), f"render differs: {ids}, {fog}, {f}")
				count += 1
	files = [p for p in a.path.iterdir() if p.suffix in (".dmp", ".gbapal", ".4bpp", ".bin")]
	different = [p.name for p in files if p.read_bytes() != (b.path / p.name).read_bytes()]
	print(f"Equivalent: {count} renders, {len(pairs)} metatile pairs, all changes and palettes")
	print("Raw files with different bytes:", sorted(different))
	return different


def main():
	parser = argparse.ArgumentParser(description=__doc__)
	sub = parser.add_subparsers(dest="cmd", required=True)
	ex = sub.add_parser("extract")
	ex.add_argument("chapter", type=lambda x: int(x, 0))
	ex.add_argument("--rom", type=Path, default=ROOT / "fe6re", help="paired .elf/.gba stem")
	build = sub.add_parser("build")
	mode = build.add_mutually_exclusive_group()
	mode.add_argument("--compact", action="store_true", help="repack static tiles across the entire atlas")
	mode.add_argument("--repack-tiles", action="store_true", help="repack binary graphics but retain metatile IDs")
	view = sub.add_parser("preview")
	view.add_argument("--changes", type=int, nargs="+", default=[], help="ordered table indices")
	view.add_argument("--fog", action="store_true")
	check = sub.add_parser("compare")

	for p in (build, view, check):
		p.add_argument("project", type=Path)
	check.add_argument("other", type=Path)
	check.add_argument("--exact", action="store_true")
	for p in (ex, build, view):
		p.add_argument("out", type=Path)
	args = parser.parse_args()
	try:
		if args.cmd == "compare":
			different = compare(Map(args.project), Map(args.other))
			require(not args.exact or not different, "raw data differs")
			return
		out = args.out
		out.mkdir(parents=True, exist_ok=False)
		if args.cmd == "extract":
			Rom(args.rom).extract(args.chapter, out)
			m = Map(out)
			export(m)
		elif args.cmd == "build":
			allocator = Allocator(Map(args.project), args.compact or args.repack_tiles)
			allocator.save(out, args.repack_tiles)
			m = Map(out)
		else:
			m = Map(args.project)
			preview(m, out, args.changes, args.fog)
		report(m, out)
	except (ValueError, IndexError, KeyError, OSError, struct.error, subprocess.CalledProcessError) as e:
		parser.error(str(e))


if __name__ == "__main__":
	main()
