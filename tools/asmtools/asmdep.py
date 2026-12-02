#!/usr/bin/env python3
"""Merge the dependency files of one assembled object.

GCC's -MMD writes the #include graph and GNU as --MD writes the
.include/.incbin graph into two separate files.  The as file also lists the
cpp temporary .s that the GCC driver feeds the assembler and deletes right
after the build, so that entry is dropped here; otherwise make would chase a
file that no longer exists.

Usage:
    asmdep.py merge --out <obj.d> [--cpp <cpp.d>] [--asm <asm.d>] [--keep]
"""

import argparse
import os
import re

# GCC names the preprocessed assembler input cc<6 alnum>.s in TMPDIR.
CPP_TEMP = re.compile(r'[^\s]*\bcc[A-Za-z0-9]{6}\.s\b')


def read(path):
    if not path:
        return ''

    try:
        with open(path, encoding='utf-8') as f:
            return f.read()
    except FileNotFoundError:
        return ''


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('mode', choices=['merge'])
    parser.add_argument('--out', required=True)
    parser.add_argument('--cpp')
    parser.add_argument('--asm', dest='asm_path')
    parser.add_argument('--keep', action='store_true')
    args = parser.parse_args()

    parts = []

    if args.asm_path:
        parts.append(CPP_TEMP.sub('', read(args.asm_path)))

    if args.cpp:
        parts.append(read(args.cpp))

    body = ''.join(p if p.endswith('\n') or not p else p + '\n'
                   for p in parts if p.strip())

    with open(args.out, 'w', encoding='utf-8') as f:
        f.write(body)

    if not args.keep:
        for path in (args.cpp, args.asm_path):
            if path and os.path.exists(path):
                os.remove(path)


if __name__ == '__main__':
    main()
