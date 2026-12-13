#!/usr/bin/env python3
"""FE6 voicegroup 分析：曲目 -> voicegroup -> 槽位 / 冲突 / 唯一乐器。

用法:
    python3 analyze.py [仓库根 或 data/sounds 目录]     # 默认 ~/fe6

不写任何文件，只打印结果；退出码 0 表示解析成功。
依赖: 只需要 Python 3 标准库。
"""
import collections
import os
import re
import sys

BLANK = "voice_square_1 0, 2, 0, 0, 15, 0"
ENTRY_BYTES = 12
MAX_SLOTS = 128


def normalize(entry):
    return re.sub(r"\s+", " ", entry).strip()


def resolve_sounds_dir(arg):
    path = os.path.abspath(os.path.expanduser(arg or "~/fe6"))
    for cand in (path, os.path.join(path, "data", "sounds")):
        if os.path.isfile(os.path.join(cand, "song_table.s")):
            return cand
    raise SystemExit("找不到 song_table.s: %s" % path)


def read_lines(path):
    with open(path, encoding="utf-8") as handle:
        return handle.read().splitlines()


def parse_song_table(sounds):
    table, index = {}, -1
    for line in read_lines(os.path.join(sounds, "song_table.s")):
        match = re.match(r"\s*song\s+(\w+)\s*,", line)
        if match:
            index += 1
            table[index] = match.group(1)
    return table


def parse_songs(sounds):
    """返回 (song -> voicegroup, song -> VOICE 集合)。

    注意：songs.s 里每首曲子先放 track 数据、后放 header，且 header 标签是
    `song_001:` 而 track 标签是 `song_001_track0:`。抓 header 必须用
    `^song_\\w+:\\s*$`，否则 `song_\\w+` 会把 `song_001_track0` 也吃掉。
    """
    voicegroup_of, voices, song = {}, collections.defaultdict(set), None
    for line in read_lines(os.path.join(sounds, "songs.s")):
        header = re.match(r"^(song_\w+):\s*$", line)
        if header:
            song = header.group(1)
            continue
        track = re.match(r"^(song_\w+?)_track\d+:", line)
        if track:
            song = track.group(1)
            continue
        tone = re.search(r"\.word\s+(voicegroup_\w+)\s+@\s+tone", line)
        if tone and song:
            voicegroup_of[song] = tone.group(1)
            continue
        voice = re.match(r"\s*\.byte VOICE, (\d+)", line)
        if voice and song:
            voices[song].add(int(voice.group(1)))
    return voicegroup_of, voices


def parse_voicegroups(sounds):
    groups, current = collections.OrderedDict(), None
    for line in read_lines(os.path.join(sounds, "voicegroups.s")):
        label = re.match(r"^(voicegroup_\w+):", line)
        if label:
            current = label.group(1)
            groups[current] = []
            continue
        if current is None:
            continue
        text = normalize(line)
        if text.startswith("voice_"):
            groups[current].append(text)
    return groups


def sample_of(entry):
    match = re.search(r"(wav_\w+)", entry)
    return match.group(1) if match else None


def main():
    sounds = resolve_sounds_dir(sys.argv[1] if len(sys.argv) > 1 else None)
    table = parse_song_table(sounds)
    voicegroup_of, voices = parse_songs(sounds)
    groups = parse_voicegroups(sounds)
    print("# data:", sounds)
    print("# voicegroups:", len(groups))

    last = int(sys.argv[2], 0) if len(sys.argv) > 2 else 0x49
    songs = []
    for index in range(1, last + 1):
        name = table.get(index)
        group = voicegroup_of.get(name) if name else None
        if group:
            songs.append((index, name, group))

    # ---- 每首曲子的槽位 ----
    print("\n## 曲目 -> voicegroup -> 槽位")
    print("idx  song        voicegroup           len  used  slots")
    for index, name, group in songs:
        slots = [k for k, e in enumerate(groups[group]) if e != BLANK]
        print("0x%02X %-11s %-21s %3d %5d  %s"
              % (index, name, group, len(groups[group]), len(slots),
                 ",".join("0x%02X" % k for k in slots)))

    # ---- 一致性检查：VOICE 是否落在自己的 voicegroup 内 ----
    print("\n## VOICE 越界检查")
    bad = []
    for index, name, group in songs:
        defined = {k for k, e in enumerate(groups[group]) if e != BLANK}
        missing = voices.get(name, set()) - defined
        if missing:
            bad.append((name, group, sorted(missing), sorted(defined)))
    for name, group, missing, defined in bad:
        print("  %-11s %s 使用但未定义: %s  已定义: %s"
              % (name, group, [hex(x) for x in missing], [hex(x) for x in defined]))
    print("  越界曲目数:", len(bad))

    # ---- 槽位冲突 ----
    slot_entries = collections.defaultdict(lambda: collections.defaultdict(list))
    for index, name, group in songs:
        for k, entry in enumerate(groups[group]):
            if entry != BLANK:
                slot_entries[k][entry].append(name)

    print("\n## 槽位占用")
    print("占用槽位 %d / %d，冲突槽位 %d"
          % (len(slot_entries), MAX_SLOTS,
             sum(1 for v in slot_entries.values() if len(v) > 1)))
    print("空槽:", " ".join("0x%02X" % k for k in range(MAX_SLOTS) if k not in slot_entries))
    print("\nslot  entries  samples  songs  conflict  detail")
    for k in sorted(slot_entries):
        entries = slot_entries[k]
        samples = collections.Counter()
        for entry in entries:
            samples[sample_of(entry) or entry.split()[1]] += 1
        users = {s for names in entries.values() for s in names}
        print("0x%02X %8d %8d %6d %9s  %s"
              % (k, len(entries), len(samples), len(users),
                 "yes" if len(entries) > 1 else "",
                 "; ".join("%s x%d" % (w, c) for w, c in sorted(samples.items()))))

    # ---- 唯一乐器 ----
    all_entries = {e for v in slot_entries.values() for e in v}
    melodic = {sample_of(e) for e in all_entries if sample_of(e)}
    kits = sorted({e for e in all_entries if e.startswith("voice_keysplit")})
    total_occurrences = sum(
        sum(1 for e in groups[group] if e != BLANK) for _, _, group in songs)
    print("\n## 汇总")
    print("曲目数:", len(songs))
    print("非空条目累计:", total_occurrences)
    print("去重条目:", len(all_entries))
    print("旋律采样:", len(melodic))
    print("鼓组:", len(kits), [k.split()[1] for k in kits])
    print("\n采样使用次数(按曲目累加):")
    freq = collections.Counter()
    for _, _, group in songs:
        for entry in groups[group]:
            if entry == BLANK:
                continue
            freq[sample_of(entry) or entry.split()[1] + "(鼓组)"] += 1
    for name, count in freq.most_common():
        print("  %-20s %d" % (name, count))


if __name__ == "__main__":
    main()
