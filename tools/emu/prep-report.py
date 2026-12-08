#!/usr/bin/env python3
"""Build a contact sheet + HTML index for the prep-regress golden shots.

    python3 tools/emu/prep-report.py [--golden DIR] [--out DIR]

The golden tree is what `prep-regress.sh record` writes: one directory per
scenario, each holding `frame_<N>.png` shots plus hashes/probes.  This tool
turns those into

    .build/prep-report/report.html   every shot, grouped per scenario
    .build/prep-report/sheet.png     one row per scenario, up to four shots

so a human can eyeball the whole matrix without hunting through directories.
"""

import argparse
import glob
import html
import os
import re
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def scenario_descs():
    """Pull DESC="..." out of prep-regress.sh without sourcing it."""
    text = open(os.path.join(HERE, 'prep-regress.sh'), encoding='utf-8').read()
    descs = {}
    for m in re.finditer(r'\n\tS(\d+)\)\n(?:.*?\n)*?\t\tDESC="([^"]*)"', text):
        descs['S' + m.group(1)] = m.group(2)
    return descs


def collect(golden):
    """{ 'S01': [(frame, path), ...], ... } in scenario order."""
    out = {}
    for path in glob.glob(os.path.join(golden, 'S*', 'frame_*.png')):
        sid = os.path.basename(os.path.dirname(path))
        m = re.search(r'frame_(\d+)\.png$', path)
        if not m:
            continue
        out.setdefault(sid, []).append((int(m.group(1)), path))
    for sid in out:
        out[sid].sort()
    return dict(sorted(out.items(), key=lambda kv: kv[0]))


def write_html(shots, descs, golden, out_dir):
    rows = []
    for sid, items in shots.items():
        figures = []
        for frame, path in items:
            rel = os.path.relpath(path, out_dir).replace(os.sep, '/')
            figures.append(
                '<figure><a href="%s"><img src="%s"></a>'
                '<figcaption>frame %d</figcaption></figure>' % (rel, rel, frame))
        rows.append(
            '<section><h2>%s &mdash; %s</h2><div class="shots">%s</div></section>'
            % (html.escape(sid), html.escape(descs.get(sid, '')), ''.join(figures)))

    doc = """<!doctype html>
<meta charset="utf-8">
<title>prep 回归截图</title>
<style>
body { font: 14px/1.5 sans-serif; margin: 24px; background: #1b1b1f; color: #ddd; }
h1 { font-size: 18px; }
h2 { font-size: 15px; margin: 28px 0 8px; color: #9cf; }
.grid, .shots { display: flex; flex-wrap: wrap; gap: 12px; }
figure { margin: 0; background: #26262c; padding: 6px; border-radius: 4px; }
img { image-rendering: pixelated; width: 240px; height: 160px; display: block; }
figcaption { font-size: 12px; color: #aaa; margin-top: 4px; }
code { color: #fc9; }
</style>
<h1>prep 回归截图 &mdash; <code>%s</code></h1>
<p>每张图对应 golden 目录里的一次 <code>--shot</code>；点图看原尺寸。</p>
%s
""" % (html.escape(os.path.relpath(golden, ROOT)), '\n'.join(rows))

    path = os.path.join(out_dir, 'report.html')
    with open(path, 'w', encoding='utf-8') as f:
        f.write(doc)
    return path


def write_sheet(shots, out_dir, max_per_row=4, thumb=(240, 160)):
    pad = 8
    label_h = 18
    cell_w = thumb[0] + pad
    cell_h = thumb[1] + pad + label_h

    rows = []
    for sid, items in shots.items():
        imgs = [Image.open(path).convert('RGB') for _, path in items[:max_per_row]]
        frames = [frame for frame, _ in items[:max_per_row]]
        if len(items) > max_per_row:
            frames[-1] = '%d(+%d)' % (frames[-1], len(items) - max_per_row)
        rows.append((sid, frames, imgs))

    width = max_per_row * cell_w + pad
    height = len(rows) * cell_h + pad
    sheet = Image.new('RGB', (width, height), (27, 27, 31))
    draw = ImageDraw.Draw(sheet)

    y = pad
    for sid, frames, imgs in rows:
        draw.text((pad, y + 2), '%s  f%s' % (sid, ','.join(str(f) for f in frames)),
                  fill=(220, 220, 220))
        x = pad
        for im in imgs:
            if im.size != thumb:
                im = im.resize(thumb)
            sheet.paste(im, (x, y + label_h))
            draw.rectangle([x, y + label_h, x + thumb[0] - 1, y + label_h + thumb[1] - 1],
                           outline=(70, 70, 80))
            x += cell_w
        y += cell_h

    path = os.path.join(out_dir, 'sheet.png')
    sheet.save(path)
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--golden', default=os.path.join(HERE, '.build', 'prep-golden'))
    ap.add_argument('--out', default=os.path.join(HERE, '.build', 'prep-report'))
    args = ap.parse_args()

    if not os.path.isdir(args.golden):
        sys.exit('prep-report: no golden at %s (run prep-regress.sh record first)' % args.golden)

    shots = collect(args.golden)
    if not shots:
        sys.exit('prep-report: %s has no frame_*.png' % args.golden)

    os.makedirs(args.out, exist_ok=True)
    descs = scenario_descs()
    html_path = write_html(shots, descs, args.golden, args.out)
    sheet_path = write_sheet(shots, args.out)

    total = sum(len(v) for v in shots.values())
    print('prep-report: %d 场景 / %d 张截图' % (len(shots), total))
    print('  %s' % html_path)
    print('  %s' % sheet_path)


if __name__ == '__main__':
    main()
