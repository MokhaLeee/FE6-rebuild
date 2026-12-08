#!/usr/bin/env python3
"""prep-regress 捕获对比（见 tools/emu/prep-regress.sh）。

子命令：
  probes <base.txt> <new.txt>            逐行比较 PROBE（帧号 + 值）
  hashes <base.txt> <new.txt> [budget]   比较逐帧 HASH 序列；budget = 允许的
                                         重同步跳帧总数（P1/P2 用 0，动画拆
                                         子 proc 之后用 2~4）
  shot   <base.png> <new.png>            逐像素比较截图（Pillow）

退出码：0 通过，1 有差异，2 用法错误。
"""

import re
import sys

HASH_RE = re.compile(r"^HASH frame=(\d+) ([0-9a-fA-F]{8})")
PROBE_FRAME_RE = re.compile(r"^PROBE frame=(\d+) ")


def parse_ignore(spec):
    """'16400-16415,17200-17215' -> list of (first, last) frame ranges."""
    ranges = []
    if not spec:
        return ranges
    for part in spec.split(","):
        part = part.strip()
        if not part:
            continue
        a, _, b = part.partition("-")
        ranges.append((int(a), int(b) if b else int(a)))
    return ranges


def ignored(frame, ranges):
    return any(a <= frame <= b for a, b in ranges)


def load_hashes(path, ranges=None):
    out = []
    with open(path, errors="replace") as fp:
        for line in fp:
            m = HASH_RE.match(line)
            if m and not (ranges and ignored(int(m.group(1)), ranges)):
                out.append(m.group(2).lower())
    return out


def load_probes(path, ranges=None):
    """Probe rows with the address stripped.

    The interesting part is the value at a scripted observation point; the
    address moves whenever EWRAM layout changes (e.g. when a group of globals
    is folded into a struct), which is not a behavioural difference.
    """
    out = []
    with open(path, errors="replace") as fp:
        for line in fp:
            if not line.startswith("PROBE "):
                continue
            m = PROBE_FRAME_RE.match(line)
            if m and ranges and ignored(int(m.group(1)), ranges):
                continue
            out.append(re.sub(r"addr=[0-9a-fA-F]+\s+", "", line.strip()))
    return out


def cmp_probes(base, new, ignore_spec=""):
    ranges = parse_ignore(ignore_spec)
    a, b = load_probes(base, ranges), load_probes(new, ranges)
    if not a or not b:
        print("PROBES empty (缺 --stats 或 log)")
        return 1
    if len(a) != len(b):
        print(f"PROBES count {len(a)} != {len(b)}")
        return 1

    bad = 0
    for i, (x, y) in enumerate(zip(a, b)):
        if x != y:
            if bad < 5:
                print(f"PROBES mismatch #{i}: {x}  !=  {y}")
            bad += 1

    if bad:
        print(f"PROBES {bad} mismatched of {len(a)}")
        return 1

    print(f"PROBES ok ({len(a)})")
    return 0


def cmp_hashes(base, new, budget=0, ignore_spec=""):
    ranges = parse_ignore(ignore_spec)
    a, b = load_hashes(base, ranges), load_hashes(new, ranges)
    if not a or not b:
        print("HASHES empty (缺 --hash-every 或 log)")
        return 1

    if a == b:
        print(f"HASHES ok ({len(a)} frames)")
        return 0

    # 重同步：动画拆子 proc 后可能整体晚 1~2 帧。允许在两侧跳过若干帧重新对齐，
    # 跳帧总数不能超过 budget；对不上的帧计入 mismatched。
    skipped = 0
    bad = 0
    i = j = 0
    first = None
    max_jump = 4

    while i < len(a) and j < len(b):
        if a[i] == b[j]:
            i += 1
            j += 1
            continue

        moved = False
        for k in range(1, max_jump + 1):
            if skipped + k > budget:
                break
            # 候选（新）晚 k 帧
            if j + k < len(b) and a[i] == b[j + k]:
                skipped += k
                j += k
                moved = True
                break
        if moved:
            continue

        for k in range(1, max_jump + 1):
            if skipped + k > budget:
                break
            # 候选（新）早 k 帧
            if i + k < len(a) and a[i + k] == b[j]:
                skipped += k
                i += k
                moved = True
                break
        if moved:
            continue

        if first is None:
            first = (i, j, a[i], b[j])
        bad += 1
        i += 1
        j += 1

    if first is not None:
        print(
            "HASHES first mismatch @base#{} new#{}: {} != {}".format(
                first[0], first[1], first[2], first[3]
            )
        )

    print(
        f"HASHES frames={len(a)}/{len(b)} mismatched={bad} "
        f"resync_skip={skipped} budget={budget}"
    )
    return 0 if bad == 0 else 1


def cmp_shot(base, new):
    try:
        from PIL import Image, ImageChops
    except ImportError:
        print("SHOT skipped (没有 Pillow)")
        return 0

    # RGB (not RGBA): Image.getbbox() looks at the alpha channel for RGBA
    # images, which would report "no difference" whenever only RGB differs.
    a = Image.open(base).convert("RGB")
    b = Image.open(new).convert("RGB")
    if a.size != b.size:
        print(f"SHOT size {a.size} != {b.size}")
        return 1

    diff = ImageChops.difference(a, b)
    bbox = diff.getbbox()
    if bbox is None:
        print("SHOT ok (0 px)")
        return 0

    count = sum(1 for px in diff.getdata() if px != (0, 0, 0))
    print(f"SHOT {count} px differ bbox={bbox}")
    return 1


USAGE = """用法：
  prep_regress_cmp.py probes <base.txt> <new.txt> [ignore_ranges]
  prep_regress_cmp.py hashes <base.txt> <new.txt> [budget] [ignore_ranges]
     ignore_ranges: 'a-b,c-d'，这些帧不参与比较（动画窗口）
  prep_regress_cmp.py shot   <base.png> <new.png>
  prep_regress_cmp.py decode <probes.txt>       # 人读：把 gPrepProbe 拆成字段
"""

PROBE_RE = re.compile(r"^PROBE frame=(\d+) addr=(\w+) width=(\d+) value=(\d+)")

PROBE_SCREEN = {
    0: "None",
    1: "MENU",
    2: "UNITLIST",
    3: "ITEM",
    4: "DISCARD",
}


def decode(path):
    frames = {}
    with open(path, errors="replace") as fp:
        for line in fp:
            m = PROBE_RE.match(line)
            if m:
                frames.setdefault(int(m.group(1)), []).append(int(m.group(4)))

    for frame in sorted(frames):
        v = frames[frame]
        if len(v) < 9:
            continue
        w0, w1, w2, w3, w4 = v[:5]
        byte = lambda w, i: (w >> (8 * i)) & 0xFF  # noqa: E731
        print(
            "f={} {:<8} cur={} sub={} urow={} ucnt={} dep={} mode={} act={} "
            "irow={} icol={} scroll={} help={} rows={} total={} kind={} uscr={} "
            "play={} bm={} menu={} ucnt={}".format(
                frame,
                PROBE_SCREEN.get(byte(w0, 0), byte(w0, 0)),
                byte(w0, 1),
                byte(w0, 2),
                byte(w0, 3),
                byte(w1, 0),
                byte(w1, 1),
                byte(w1, 2),
                byte(w1, 3),
                byte(w2, 0),
                byte(w2, 1),
                byte(w2, 2),
                byte(w2, 3),
                w3 & 0xFFFF,
                (w3 >> 16) & 0xFFFF,
                byte(w4, 0),
                byte(w4, 1),
                v[5],
                v[6],
                v[7],
                v[8],
            )
        )
    return 0


def main(argv):
    if len(argv) < 3:
        print(USAGE, file=sys.stderr)
        return 2

    cmd = argv[1]
    if cmd == "decode":
        return decode(argv[2])
    if len(argv) < 4:
        print(USAGE, file=sys.stderr)
        return 2
    if cmd == "probes":
        ignore = argv[4] if len(argv) > 4 else ""
        return cmp_probes(argv[2], argv[3], ignore)
    if cmd == "hashes":
        budget = int(argv[4]) if len(argv) > 4 else 0
        ignore = argv[5] if len(argv) > 5 else ""
        return cmp_hashes(argv[2], argv[3], budget, ignore)
    if cmd == "shot":
        return cmp_shot(argv[2], argv[3])

    print(USAGE, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
