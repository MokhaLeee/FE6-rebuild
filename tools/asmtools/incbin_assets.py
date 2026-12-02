#!/usr/bin/env python3
"""Print every file a built .s/.S pulls in with .incbin, for make.

`make all` runs this before compiling so a clean tree can regenerate the
gitignored PNG / banim products that the assembler reads.  Paths are printed
as-is: they are the targets make already knows how to build.
"""

import os
import re

ROOTS = ('src', 'gamedata', 'gameinfo')
INCBIN = re.compile(r'\.incbin\s+"([^"]+)"')


def main():
    targets = set()

    for root in ROOTS:
        for dirpath, _dirnames, filenames in os.walk(root):
            if '/unused/' in dirpath.replace('\\', '/') + '/':
                continue

            for name in filenames:
                if not name.endswith(('.s', '.S')):
                    continue

                path = os.path.join(dirpath, name)

                with open(path, encoding='utf-8', errors='replace') as f:
                    for line in f:
                        m = INCBIN.search(line)

                        if m:
                            targets.add(m.group(1))

    print(' '.join(sorted(targets)))


if __name__ == '__main__':
    main()
